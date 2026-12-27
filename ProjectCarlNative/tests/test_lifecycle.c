/* PROJECT CARL - native lifecycle, stress and numerical-stability tests.
 *
 * These exercise the parts of the engine that the injury-model tests in
 * test_sim.c cannot reach:
 *
 *   - repeated subject resets and enemy respawns must not leak body slots,
 *     joints or owner metadata,
 *   - every joint must keep referencing live bodies of its own owner,
 *   - the joint solver must stay numerically bounded (no explosion, no
 *     NaNs, bounded correction per iteration),
 *   - the quaternion error metric used by the angular joint limit must be
 *     correct and convergent,
 *   - long unattended runs must remain stable and finite.
 *
 *   zig cc -O2 -o build/tests_lifecycle tests/test_lifecycle.c \
 *       src/game.c src/hud.c src/sim.c src/render.c src/physics.c
 */
#include "../src/game_internal.h"

#include <math.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* ---- platform stubs: the lifecycle tests drive the game headlessly ---- */
int  game_input_key(int key) { (void)key; return 0; }
int  game_input_mouse(void) { return 0; }
void game_input_mouse_delta(float *dx, float *dy) { *dx = 0.0f; *dy = 0.0f; }
int  game_should_close(void) { return 0; }
void game_request_close(void) { }
void game_screenshot(const char *path) { (void)path; }
void game_set_headless(int headless) { (void)headless; }
int  game_is_headless(void) { return 1; }

static int g_failures = 0;
static int g_checks = 0;

static void check(int condition, const char *fmt, ...)
{
    va_list args;
    g_checks++;
    if (condition) return;
    g_failures++;
    fputs("FAIL: ", stdout);
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    putchar('\n');
}

static int finite_body(int index)
{
    if (index < 0 || index >= g_body_count) return 0;
    Body *b = &g_bodies[index];
    return isfinite(b->pos.x) && isfinite(b->pos.y) && isfinite(b->pos.z) &&
           isfinite(b->vel.x) && isfinite(b->vel.y) && isfinite(b->vel.z) &&
           isfinite(b->rot.w) && isfinite(b->rot.x) && isfinite(b->rot.y) && isfinite(b->rot.z);
}

/* every joint must reference two live bodies, and both bodies must belong to
   the joint owner */
static int joints_are_consistent(int *bad_out)
{
    int bad = 0;
    for (int i = 0; i < g_joint_count; i++)
    {
        Joint *j = &g_joints[i];
        if (j->a < 0 || j->a >= g_body_count || j->b < 0 || j->b >= g_body_count) { bad++; continue; }
        if (!g_bodies[j->a].active || !g_bodies[j->b].active) { bad++; continue; }
        if (g_bodies[j->a].owner != j->owner || g_bodies[j->b].owner != j->owner) bad++;
    }
    if (bad_out) *bad_out = bad;
    return bad == 0;
}

static void test_subject_reset_cycle(void)
{
    game_init();

    int bodies_after_first = g_body_count;
    int joints_after_first = g_joint_count;

    for (int cycle = 0; cycle < 120; cycle++)
    {
        game_reset_subject();

        /* the rig must be rebuilt with the same footprint every time */
        check(g_body_count == bodies_after_first,
              "reset cycle %d changed the body count: %d -> %d",
              cycle, bodies_after_first, g_body_count);
        check(g_joint_count == joints_after_first,
              "reset cycle %d changed the joint count: %d -> %d",
              cycle, joints_after_first, g_joint_count);

        int bad = 0;
        check(joints_are_consistent(&bad),
              "reset cycle %d left %d inconsistent joints", cycle, bad);

        /* the freelist must not overflow */
        check(physics_freelist_count() >= 0 && physics_freelist_count() <= PC_MAX_BODIES,
              "reset cycle %d overflowed the body freelist: %d", cycle, physics_freelist_count());
    }

    /* the freed slots must be recycled rather than accumulated */
    check(g_body_count <= bodies_after_first,
          "body count grew across resets: %d > %d", g_body_count, bodies_after_first);
}

static void test_enemy_respawn_cycle(void)
{
    game_init();

    for (int cycle = 0; cycle < 40; cycle++)
    {
        game_spawn_enemy(cycle & 1);

        int bad = 0;
        check(joints_are_consistent(&bad),
              "enemy cycle %d left %d inconsistent joints", cycle, bad);

        /* kill every enemy through the normal damage path */
        for (int e = 0; e < g_enemy_count; e++)
        {
            if (!g_enemies[e].active) continue;
            g_enemies[e].sim.dead = 1;
            g_enemies[e].sim.heart_stopped = 1;
        }
        game_update_enemies(1.0f / 60.0f);

        int bad2 = 0;
        check(joints_are_consistent(&bad2),
              "enemy reaping cycle %d left %d inconsistent joints", cycle, bad2);

        /* no joint may still point at a released body */
        for (int i = 0; i < g_joint_count; i++)
        {
            Joint *j = &g_joints[i];
            check(j->a >= 0 && j->a < g_body_count && j->b >= 0 && j->b < g_body_count,
                  "enemy cycle %d left a dangling joint index", cycle);
        }
    }

    check(g_joint_count <= 512, "joint table overflowed: %d", g_joint_count);
    check(g_body_count <= PC_MAX_BODIES, "body table overflowed: %d", g_body_count);
}

static void test_body_slot_reuse(void)
{
    physics_clear();

    int a = physics_add_body(v3(0, 5, 0), 0.2f, 1.0f, LIMB_TORSO, 7, BODY_DYNAMIC);
    int b = physics_add_body(v3(0, 6, 0), 0.2f, 1.0f, LIMB_HEAD, 7, BODY_DYNAMIC);
    check(a >= 0 && b >= 0, "could not create the test bodies");

    Joint j;
    memset(&j, 0, sizeof(j));
    j.a = a;
    j.b = b;
    j.owner = 7;
    g_joints[g_joint_count++] = j;

    physics_release_owner(7);

    check(g_joint_count == 0, "releasing an owner must drop its joints, %d left", g_joint_count);
    check(!g_bodies[a].active && !g_bodies[b].active, "releasing an owner must deactivate its bodies");

    /* the very next allocation must reuse the freed slots */
    int c = physics_add_body(v3(0, 5, 0), 0.2f, 1.0f, LIMB_TORSO, 9, BODY_DYNAMIC);
    check(c == a || c == b, "freed body slots were not recycled: got %d, freed %d/%d", c, a, b);
    check(g_bodies[c].owner == 9, "a recycled body must carry its new owner");

    /* the recycled body must not inherit stale joint references */
    for (int i = 0; i < g_joint_count; i++)
    {
        check(g_joints[i].a != c && g_joints[i].b != c,
              "a recycled body is still referenced by a joint");
    }

    physics_clear();
}

/* the joint solver must hold a pair together, stay numerically bounded and
   let the pair come to rest on a floor without sinking through it */
static void test_joint_correction_scale(void)
{
    physics_clear();

    /* a heavy parent and a light child, joined at the same anchor */
    int parent = physics_add_body(v3(0, 3.0f, 0), 0.3f, 0.02f, LIMB_TORSO, 1, BODY_DYNAMIC);
    int child = physics_add_body(v3(0, 3.4f, 0), 0.3f, 0.5f, LIMB_HEAD, 1, BODY_DYNAMIC);
    check(parent >= 0 && child >= 0, "could not create the joint test bodies");

    Joint j;
    memset(&j, 0, sizeof(j));
    j.a = parent;
    j.b = child;
    j.local_a = v3(0, 0.2f, 0);
    j.local_b = v3(0, -0.2f, 0);
    j.rest_rel = qid();
    j.owner = 1;
    g_joints[g_joint_count++] = j;

    /* the floor the pair has to land on */
    physics_add_static(v3(-10, -0.5f, -10), v3(10, 0.0f, 10));

    float worst_move = 0.0f;
    float worst_gap = 0.0f;

    for (int step = 0; step < 600; step++)
    {
        V3 before_parent = g_bodies[parent].pos;
        V3 before_child = g_bodies[child].pos;

        physics_step(1.0f / 60.0f);

        float moved = v3len(v3sub(g_bodies[parent].pos, before_parent)) +
                      v3len(v3sub(g_bodies[child].pos, before_child));

        check(finite_body(parent) && finite_body(child), "joint solve produced a non-finite body");
        check(moved < 1.0f, "joint solve moved a body %.3f m in one step", moved);
        if (moved > worst_move) worst_move = moved;

        V3 pa2 = v3add(g_bodies[parent].pos, qrot(g_bodies[parent].rot, j.local_a));
        V3 pb2 = v3add(g_bodies[child].pos, qrot(g_bodies[child].rot, j.local_b));
        float gap2 = v3len(v3sub(pb2, pa2));
        if (gap2 > worst_gap) worst_gap = gap2;
    }

    check(worst_move < 1.0f, "the largest joint correction was %.3f m", worst_move);
    check(worst_gap < 0.05f, "the joint separated by %.4f m", worst_gap);

    /* the pair must rest on the floor and stay there */
    check(g_bodies[parent].pos.y > 0.0f, "the parent sank through the floor: y=%.3f",
          g_bodies[parent].pos.y);
    check(g_bodies[child].pos.y > 0.0f, "the child sank through the floor: y=%.3f",
          g_bodies[child].pos.y);
    check(g_bodies[parent].pos.y < 1.0f, "the parent did not settle on the floor: y=%.3f",
          g_bodies[parent].pos.y);
    check(v3len(g_bodies[parent].vel) < 0.5f, "the parent never came to rest: |v|=%.3f",
          v3len(g_bodies[parent].vel));
    check(v3len(g_bodies[child].vel) < 0.5f, "the child never came to rest: |v|=%.3f",
          v3len(g_bodies[child].vel));

    physics_clear();
}

/* a free falling pair must stay together: the joint may not let the two
   bodies drift apart while gravity acts on them */
static void test_joint_holds_in_freefall(void)
{
    physics_clear();

    int parent = physics_add_body(v3(0, 20.0f, 0), 0.3f, 0.05f, LIMB_TORSO, 1, BODY_DYNAMIC);
    int child = physics_add_body(v3(0, 20.4f, 0), 0.3f, 0.4f, LIMB_HEAD, 1, BODY_DYNAMIC);
    check(parent >= 0 && child >= 0, "could not create the freefall test bodies");

    Joint j;
    memset(&j, 0, sizeof(j));
    j.a = parent;
    j.b = child;
    j.local_a = v3(0, 0.2f, 0);
    j.local_b = v3(0, -0.2f, 0);
    j.rest_rel = qid();
    j.owner = 1;
    g_joints[g_joint_count++] = j;

    float worst_gap = 0.0f;
    for (int step = 0; step < 300; step++)
    {
        physics_step(1.0f / 60.0f);

        V3 pa = v3add(g_bodies[parent].pos, qrot(g_bodies[parent].rot, j.local_a));
        V3 pb = v3add(g_bodies[child].pos, qrot(g_bodies[child].rot, j.local_b));
        float gap = v3len(v3sub(pb, pa));
        if (gap > worst_gap) worst_gap = gap;

        check(finite_body(parent) && finite_body(child), "freefall produced a non-finite body");
    }

    check(worst_gap < 0.02f, "the joint drifted apart in freefall: %.4f m", worst_gap);
    check(g_bodies[parent].pos.y > -50.0f, "the pair fell out of the world: y=%.2f",
          g_bodies[parent].pos.y);

    physics_clear();
}

/* the quaternion error used by the angular joint limit must be the true
   rotation angle and must converge to zero */
static void test_quaternion_error(void)
{
    Quat q = qnorm(qaxis(v3(0, 1, 0), 0.7f));

    float dot = q.w;
    if (dot < 0.0f)
    {
        q.w = -q.w; q.x = -q.x; q.y = -q.y; q.z = -q.z;
        dot = -dot;
    }
    float angle = 2.0f * acosf(clampf(dot, -1.0f, 1.0f));
    check(fabsf(angle - 0.7f) < 0.01f, "quaternion error metric is wrong: %.4f != 0.7", angle);

    /* the identity must report no error */
    Quat id = qid();
    float id_angle = 2.0f * acosf(clampf(id.w, -1.0f, 1.0f));
    check(id_angle < 0.0001f, "the identity quaternion must report zero error, got %.5f", id_angle);

    /* the conjugate must be the true inverse */
    Quat conj = q;
    conj.x = -q.x; conj.y = -q.y; conj.z = -q.z;
    Quat product = qnorm(qmul(q, conj));
    check(fabsf(product.w - 1.0f) < 0.001f && fabsf(product.x) < 0.001f &&
          fabsf(product.y) < 0.001f && fabsf(product.z) < 0.001f,
          "the conjugate must be the inverse: %f %f %f %f", product.w, product.x, product.y, product.z);

    /* q and -q describe the same rotation */
    Quat neg = q;
    neg.w = -neg.w; neg.x = -neg.x; neg.y = -neg.y; neg.z = -neg.z;
    float ndot = neg.w;
    if (ndot < 0.0f) ndot = -ndot;
    float nangle = 2.0f * acosf(clampf(ndot, -1.0f, 1.0f));
    check(fabsf(nangle - angle) < 0.01f, "q and -q must give the same error: %.4f vs %.4f", nangle, angle);

    /* a child driven back to the rest orientation must converge */
    Quat child = qnorm(qaxis(v3(1, 0, 0), 1.4f));
    float last = 1e9f;
    for (int i = 0; i < 60; i++)
    {
        Quat desired = qnorm(qmul(q, qid()));
        /* the inverse of a unit quaternion is its conjugate */
        Quat inverse = qnorm(child);
        inverse.x = -inverse.x; inverse.y = -inverse.y; inverse.z = -inverse.z;
        Quat delta = qnorm(qmul(desired, inverse));
        float d = delta.w;
        if (d < 0.0f) { delta.w = -delta.w; delta.x = -delta.x; delta.y = -delta.y; delta.z = -delta.z; d = -d; }
        float a = 2.0f * acosf(clampf(d, -1.0f, 1.0f));
        check(a <= last + 0.0001f, "the orientation error must not grow: %.4f -> %.4f", last, a);
        last = a;

        V3 axis = v3(delta.x, delta.y, delta.z);
        float l = v3len(axis);
        if (l > 0.0001f)
        {
            axis = v3scale(axis, 1.0f / l);
            child = qnorm(qmul(qaxis(axis, fminf(a, 0.55f) * 0.35f), child));
        }
    }
    check(last < 0.05f, "the orientation error did not converge: %.4f", last);
}

/* a long unattended run must stay finite and bounded */
static int g_long_frames = 3600;

static void test_long_run_stability(void)
{
    game_init();

    int nan_seen = 0;
    int out_of_range = 0;

    for (int frame = 0; frame < g_long_frames; frame++)
    {
        float dt = 1.0f / 60.0f;

        /* exercise the systems that create and destroy bodies */
        if (frame % 37 == 0) game_toggle_ragdoll();
        if (frame % 211 == 0) game_spawn_enemy(frame % 2);
        if (frame % 173 == 0) game_trigger_press();
        if (frame % 149 == 0) game_toggle_incinerator();
        if (frame % 97 == 0)  game_fire_weapon();

        game_update(dt);

        for (int i = 0; i < g_body_count; i++)
        {
            if (!g_bodies[i].active) continue;
            if (!finite_body(i)) nan_seen++;
            if (fabsf(g_bodies[i].pos.y) > 500.0f) out_of_range++;
        }
    }

    check(nan_seen == 0, "the long run produced %d non-finite bodies", nan_seen);
    check(out_of_range == 0, "the long run produced %d bodies outside the world", out_of_range);
    check(g_body_count <= PC_MAX_BODIES, "the long run overflowed the body table: %d", g_body_count);
    check(g_joint_count <= 512, "the long run overflowed the joint table: %d", g_joint_count);

    int bad = 0;
    check(joints_are_consistent(&bad), "the long run left %d inconsistent joints", bad);

    /* the subject must still be somewhere sensible */
    int torso = g_subject_bodies[LIMB_TORSO];
    check(torso >= 0 && torso < g_body_count, "the subject lost its torso body");
    check(fabsf(g_bodies[torso].pos.y) < 100.0f, "the subject ended up at y=%.2f",
          g_bodies[torso].pos.y);
}


/* the wound markers must belong to the subject they were inflicted on */
static void test_per_subject_wounds(void)
{
    game_init();

    /* sim_init must clear the wound state */
    SimSubject fresh;
    sim_init(&fresh, "WOUND-TEST");
    for (int i = 0; i < PC_LIMBS; i++)
        check(fresh.wound_has[i] == 0, "sim_init left a wound marker on limb %d", i);

    game_spawn_enemy(0);
    check(g_enemy_count == 1, "the enemy did not spawn");

    int torso = g_enemies[0].bodies[LIMB_TORSO];
    check(torso >= 0, "the enemy has no torso body");

    /* aim the player straight at the hostile's torso and pull the trigger */
    V3 target = g_bodies[torso].pos;
    V3 eye = game_eye();
    V3 dir = v3norm(v3sub(target, eye));
    g_player.yaw = atan2f(dir.x, dir.z);
    g_player.pitch = asinf(clampf(dir.y, -1.0f, 1.0f));

    game_select_weapon(3); /* .308 rifle */
    g_ammo[3] = 10;
    g_fire_cooldown = 0.0f;
    int fired = game_fire_weapon();
    check(fired, "the weapon did not fire");

    /* the hostile must carry the wound marker, the subject must not */
    int enemy_marked = 0;
    for (int i = 0; i < PC_LIMBS; i++) if (g_enemies[0].sim.wound_has[i]) enemy_marked++;
    int subject_marked = 0;
    for (int i = 0; i < PC_LIMBS; i++) if (g_subject.wound_has[i]) subject_marked++;

    check(enemy_marked > 0, "the hostile took a round but carries no wound marker");
    check(subject_marked == 0, "the wound marker leaked onto the player subject (%d marked)",
          subject_marked);

    /* resetting the subject must clear its own markers only */
    int marked_limb = -1;
    for (int i = 0; i < PC_LIMBS; i++)
        if (g_enemies[0].sim.wound_has[i]) { marked_limb = i; break; }
    check(marked_limb >= 0, "the hostile carries no wound marker to preserve");

    g_subject.wound_has[LIMB_TORSO] = 1;
    game_reset_subject();
    check(g_subject.wound_has[LIMB_TORSO] == 0, "resetting the subject left its wound markers");
    if (marked_limb >= 0)
        check(g_enemies[0].sim.wound_has[marked_limb] == 1,
              "resetting the subject cleared the hostile's wound markers");
}


/* releasing the restraints has to produce a collapse, not a mannequin that
   keeps standing on straight legs */
static void test_ragdoll_collapses(void)
{
    game_init();

    int torso = g_subject_bodies[LIMB_TORSO];
    check(torso >= 0, "the subject has no torso body");
    float standing_y = g_bodies[torso].pos.y;

    game_toggle_ragdoll();
    check(g_ragdoll == 1, "the ragdoll did not engage");

    for (int i = 0; i < 300; i++) game_update(1.0f / 60.0f);

    float fallen_y = g_bodies[torso].pos.y;
    check(fallen_y < standing_y - 0.35f,
          "the subject did not collapse: torso y went %.2f -> %.2f", standing_y, fallen_y);
    check(g_bodies[torso].pos.y > 0.0f, "the subject sank through the platform: y=%.2f", fallen_y);
    check(finite_body(torso), "the collapse produced a non-finite body");

    /* the rig must come to rest instead of drifting or jittering forever */
    V3 before = g_bodies[torso].pos;
    for (int i = 0; i < 120; i++) game_update(1.0f / 60.0f);
    float drift = v3len(v3sub(g_bodies[torso].pos, before));
    check(drift < 0.25f, "the collapsed subject never settled, it moved %.3f m", drift);

    /* the whole rig has to stay inside the laboratory */
    for (int i = 0; i < PC_LIMBS; i++)
    {
        int b = g_subject_bodies[i];
        if (b < 0) continue;
        check(fabsf(g_bodies[b].pos.y) < 50.0f, "limb %d left the world: y=%.2f", i, g_bodies[b].pos.y);
    }
}

int main(int argc, char **argv)
{
    if (argc > 1)
    {
        int frames = atoi(argv[1]);
        if (frames > 0) g_long_frames = frames;
    }
    printf("PROJECT CARL - native lifecycle and stress tests\n\n");
    printf("  long run: %d frames (%.0f s of simulated time)\n\n",
           g_long_frames, (double)g_long_frames / 60.0);

    test_body_slot_reuse();
    test_joint_correction_scale();
    test_joint_holds_in_freefall();
    test_quaternion_error();
    test_per_subject_wounds();
    test_ragdoll_collapses();
    test_subject_reset_cycle();
    test_enemy_respawn_cycle();
    test_long_run_stability();

    printf("\n%d checks, %d failures\n", g_checks, g_failures);
    if (g_failures == 0) printf("ALL TESTS PASSED\n");
    return g_failures == 0 ? 0 : 1;
}
