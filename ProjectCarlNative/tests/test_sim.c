/* PROJECT CARL - native regression tests.
 *
 * These mirror the design assertions from the Unity reference implementation
 * (ProjectCarl/Tools/design_check.py) so both builds agree on the injury model.
 *
 *   zig cc -O2 -o build/tests tests/test_sim.c src/sim.c src/render.c
 */
#include "../src/pc.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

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

static void test_ballistics(void)
{
    const WeaponProfile *pistol = sim_weapon(0);
    const WeaponProfile *ak = sim_weapon(2);
    const WeaponProfile *rifle = sim_weapon(3);

    /* 9mm stops in the thigh bone */
    SimSubject s;
    sim_init(&s, "TEST-9MM");
    HitResult r = sim_bullet(&s, LIMB_LTHIGH, pistol, 0.5f);
    check(r.deepest_layer == LAYER_BONE, "9mm should reach bone in the thigh, got layer %d", r.deepest_layer);
    check(r.organ == ORG_NONE, "9mm should not reach an organ, got %s", sim_organ_name(r.organ));
    check(r.damage > 0.0f, "9mm should deal damage");

    /* AK-47 passes the femur and destroys it */
    sim_init(&s, "TEST-AK");
    r = sim_bullet(&s, LIMB_LTHIGH, ak, 0.5f);
    check(r.deepest_layer == LAYER_ORGAN, "AK-47 should reach the organ cavity, got layer %d", r.deepest_layer);
    check(r.organ == ORG_FEMUR_L, "AK-47 should hit the femur, got %s", sim_organ_name(r.organ));
    check(s.organs[ORG_FEMUR_L].health < 1.0f, "AK-47 should damage the femur");
    /* the femur only breaks once its health is driven to zero */
    r = sim_bullet(&s, LIMB_LTHIGH, ak, 0.5f);
    check(r.fractured == 1, "a second AK-47 round should fracture the femur");

    /* .308 reaches the heart */
    sim_init(&s, "TEST-308");
    r = sim_bullet(&s, LIMB_TORSO, rifle, 0.0f);
    check(r.deepest_layer == LAYER_ORGAN, ".308 should reach organ level, got layer %d", r.deepest_layer);
    check(r.organ == ORG_HEART, ".308 should reach the heart, got %s", sim_organ_name(r.organ));

    /* .308 headshot destroys the brain */
    sim_init(&s, "TEST-HEAD");
    r = sim_bullet(&s, LIMB_HEAD, rifle, 0.0f);
    check(r.organ == ORG_BRAIN, ".308 headshot should hit the brain, got %s", sim_organ_name(r.organ));
    check(r.fatal == 1, ".308 headshot should be fatal");
    check(s.organs[ORG_BRAIN].health <= 0.0f, ".308 headshot should destroy the brain");
}

static void test_layers(void)
{
    SimSubject s;
    sim_init(&s, "TEST-LAYERS");

    /* the tissue stack must match the reference table exactly */
    check(sim_penetration_cost(LAYER_SKIN, LIMB_TORSO) == 2.0f, "skin costs 2.0 mm of penetration");
    check(sim_penetration_cost(LAYER_DERMIS, LIMB_TORSO) == 1.2f, "dermis costs 1.2 mm");
    check(sim_penetration_cost(LAYER_FAT, LIMB_TORSO) == 7.0f, "subcutaneous fat costs 7.0 mm");
    check(sim_penetration_cost(LAYER_MUSCLE, LIMB_TORSO) == 9.0f, "muscle costs 9.0 mm");
    check(sim_penetration_cost(LAYER_BONE, LIMB_HEAD) == 14.0f, "the skull costs 14.0 mm");
    check(sim_penetration_cost(LAYER_BONE, LIMB_TORSO) == 7.0f, "the ribs cost 7.0 mm");
    check(sim_penetration_cost(LAYER_BONE, LIMB_LTHIGH) == 12.0f, "the femur costs 12.0 mm");
    check(sim_penetration_cost(LAYER_BONE, LIMB_LUARM) == 8.0f, "the humerus costs 8.0 mm");

    check(sim_energy_absorption(LAYER_SKIN) == 0.08f, "skin absorbs 8% of the energy");
    check(sim_energy_absorption(LAYER_DERMIS) == 0.05f, "dermis absorbs 5%");
    check(sim_energy_absorption(LAYER_FAT) == 0.07f, "fat absorbs 7%");
    check(sim_energy_absorption(LAYER_MUSCLE) == 0.20f, "muscle absorbs 20%");
    check(sim_energy_absorption(LAYER_BONE) == 0.30f, "bone absorbs 30%");
    check(sim_energy_absorption(LAYER_ORGAN) == 0.30f, "organs absorb 30%");

    check(sim_bleed_contribution(LAYER_SKIN) == 0.0f, "a graze does not bleed");
    check(sim_bleed_contribution(LAYER_DERMIS) == 5.0f, "dermis bleeds 5 ml/min");
    check(sim_bleed_contribution(LAYER_FAT) == 8.0f, "fat bleeds 8 ml/min");
    check(sim_bleed_contribution(LAYER_MUSCLE) == 25.0f, "muscle bleeds 25 ml/min");
    check(sim_bleed_contribution(LAYER_BONE) == 12.0f, "bone bleeds 12 ml/min");

    /* muscle is the wettest layer, skin is not */
    check(sim_bleed_contribution(LAYER_MUSCLE) > sim_bleed_contribution(LAYER_SKIN),
          "muscle must bleed more than skin");
    check(sim_energy_absorption(LAYER_BONE) > sim_energy_absorption(LAYER_SKIN),
          "bone must absorb more energy than skin");

    /* the limb thickness drives the blade dismemberment rule */
    float thigh = sim_limb_thickness(LIMB_LTHIGH);
    check(thigh > 30.0f && thigh < 40.0f, "the thigh is 31.2 mm thick, got %.1f", thigh);
}

static void test_vitals(void)
{
    SimSubject s;
    sim_init(&s, "TEST-VITALS");
    check(s.blood_ml == 5000.0f, "a fresh subject starts with 5000 ml of blood, got %.0f", s.blood_ml);
    check(s.heart_rate == 72.0f, "a fresh subject starts at 72 bpm");
    check(strcmp(sim_status_line(&s), "ALIVE") == 0, "a fresh subject is ALIVE, got %s", sim_status_line(&s));

    /* catastrophic blood loss drives shock then death */
    for (int i = 0; i < 400; i++) sim_tick(&s, 1.0f / 30.0f);
    check(s.dead == 0 || strcmp(sim_status_line(&s), "ALIVE") == 0, "an untouched subject stays alive");

    /* destroy the brain: the subject dies and reports the cause */
    sim_init(&s, "TEST-BRAIN");
    HitResult r = sim_bullet(&s, LIMB_HEAD, sim_weapon(3), 0.0f);
    check(r.fatal == 1, "a destroyed brain is fatal");
    for (int i = 0; i < 200; i++) sim_tick(&s, 1.0f / 30.0f);
    check(s.dead == 1, "the subject must die after a brain shot");
    check(strstr(s.cause, "brain") != NULL, "the cause of death must mention the brain, got '%s'", s.cause);
}

static void test_severance(void)
{
    SimSubject s;
    sim_init(&s, "TEST-SEVER");
    sim_sever(&s, LIMB_LUARM, "scalpel");
    check(s.limbs[LIMB_LUARM].severed == 1, "the upper arm must be severed");
    check(s.limbs[LIMB_LUARM].bleed_rate > 0.0f, "a severed limb bleeds");
    check(s.limbs[LIMB_LFARM].severed == 0, "severing the arm must not sever the forearm");

    /* a severed limb no longer accepts bullets */
    HitResult r = sim_bullet(&s, LIMB_LUARM, sim_weapon(2), 0.5f);
    check(r.hit == 0, "a severed limb cannot be shot again");
}

static void test_burn_and_crush(void)
{
    SimSubject s;
    sim_init(&s, "TEST-BURN");
    int limbs[3] = { LIMB_LUARM, LIMB_LFARM, LIMB_TORSO };
    sim_burn(&s, limbs, 3, 1.0f);
    check(s.limbs[LIMB_LUARM].burn > 0.0f, "burn must char the skin");
    check(s.limbs[LIMB_TORSO].burn > 0.0f, "burn must reach every listed limb");

    sim_init(&s, "TEST-CRUSH");
    sim_crush(&s, LIMB_TORSO, 100.0f);
    check(s.limbs[LIMB_TORSO].integrity < 1.0f, "crushing must break the tissue");

    sim_init(&s, "TEST-STRETCH");
    sim_stretch(&s, LIMB_LUARM, 2.2f);
    check(s.limbs[LIMB_LUARM].severed == 1, "over-stretching a limb must sever it");
}

static void test_weapon_table(void)
{
    check(sim_weapon_count() == 6, "there must be six tools, got %d", sim_weapon_count());
    check(strcmp(sim_weapon(0)->id, "pistol9") == 0, "slot 0 is the 9mm");
    check(strcmp(sim_weapon(4)->id, "blade") == 0, "slot 4 is the scalpel");
    check(strcmp(sim_weapon(5)->id, "physicsgun") == 0, "slot 5 is the physics manipulator");
    check(sim_weapon(4)->is_blade == 1, "the scalpel is a blade");
    check(sim_weapon(2)->magazine == 30, "the AK-47 holds 30 rounds");
    check(sim_weapon(3)->magazine == 5, "the .308 holds 5 rounds");
}

static void test_limb_names(void)
{
    check(strcmp(sim_limb_name(LIMB_HEAD), "Head") == 0, "limb 0 is the head, got %s", sim_limb_name(LIMB_HEAD));
    check(strcmp(sim_limb_name(LIMB_LTHIGH), "Left Thigh") == 0, "limb 11 is the left thigh, got %s",
          sim_limb_name(LIMB_LTHIGH));
    check(strcmp(sim_organ_name(ORG_BRAIN), "Brain") == 0, "organ 1 is the brain, got %s", sim_organ_name(ORG_BRAIN));
}

static void test_physics_stability(void)
{
    /* build a world, drop a body on the floor and make sure it settles */
    physics_clear();
    physics_add_static(v3(-50, -1, -50), v3(50, 0, 50));
    int b = physics_add_body(v3(0, 5, 0), 0.3f, 1.0f, 0, 1, BODY_DYNAMIC);
    check(b >= 0, "a body must be created");

    for (int i = 0; i < 600; i++) physics_step(1.0f / 60.0f);

    Body *body = &g_bodies[b];
    check(body->pos.y > 0.25f && body->pos.y < 0.4f, "the body must rest on the floor, y=%.3f", body->pos.y);
    check(fabsf(body->pos.x) < 1.0f && fabsf(body->pos.z) < 1.0f, "the body must not drift, x=%.3f z=%.3f",
          body->pos.x, body->pos.z);
    check(v3len(body->vel) < 0.5f, "the body must come to rest, speed=%.3f", v3len(body->vel));

    /* releasing a body must free its slot for reuse */
    physics_release_body(b);
    check(g_bodies[b].active == 0, "a released body must be inactive");
    int again = physics_add_body(v3(0, 1, 0), 0.3f, 1.0f, 0, 1, BODY_DYNAMIC);
    check(again == b, "a released slot must be recycled, got %d want %d", again, b);
    physics_clear();
}

static void test_joint_chain(void)
{
    /* a two link chain must not explode or stretch under gravity */
    physics_clear();
    physics_add_static(v3(-50, -1, -50), v3(50, 0, 50));
    int a = physics_add_body(v3(0, 3, 0), 0.2f, 1.0f, 0, 1, BODY_DYNAMIC);
    int c = physics_add_body(v3(0, 2.4f, 0), 0.2f, 1.0f, 1, 1, BODY_DYNAMIC);

    Joint j;
    j.a = a; j.b = c;
    j.local_a = v3(0, -0.2f, 0);
    j.local_b = v3(0, 0.2f, 0);
    j.rest_rel = qid();
    j.severed = 0;
    j.owner = 1;
    g_joints[g_joint_count++] = j;

    for (int i = 0; i < 600; i++) physics_step(1.0f / 60.0f);

    float dist = v3len(v3sub(g_bodies[c].pos, g_bodies[a].pos));
    check(dist < 1.0f, "the joint must hold the chain together, separation=%.3f", dist);
    check(fabsf(g_bodies[c].pos.z) < 1.0f, "the chain must not explode, z=%.3f", g_bodies[c].pos.z);
    check(fabsf(g_bodies[c].pos.x) < 1.0f, "the chain must not explode, x=%.3f", g_bodies[c].pos.x);
    physics_clear();
}

int main(void)
{
    printf("PROJECT CARL - native regression tests\n\n");

    test_ballistics();
    test_layers();
    test_vitals();
    test_severance();
    test_burn_and_crush();
    test_weapon_table();
    test_limb_names();
    test_physics_stability();
    test_joint_chain();

    printf("\n%d checks, %d failures\n", g_checks, g_failures);
    if (g_failures == 0) printf("ALL TESTS PASSED\n");
    return g_failures == 0 ? 0 : 1;
}
