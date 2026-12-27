/* PROJECT CARL - native build. World, technician, tools, machinery and simulation glue. */
#include "game_internal.h"

#include <stdarg.h>
#include <stdlib.h>

Renderer g_render;
Player g_player;
SimSubject g_subject;
Particle g_particles[PC_MAX_PARTICLES];
int g_particle_count;
Pool g_pools[PC_MAX_POOLS];
int g_pool_count;
Prop g_props[PC_MAX_PROPS];
int g_prop_count;
Enemy g_enemies[PC_MAX_ENEMIES];
int g_enemy_count;

int g_next_rig_owner = 2;   /* owner 1 is the lab subject, enemies get unique ids */
int g_mode = 0;
int g_show_monitor = 1;
int g_show_help = 0;
int g_ragdoll = 0;
int g_current_weapon = 0;
int g_ammo[8];
float g_reload_timer = 0.0f;
int g_reloading = 0;
int g_wave = 0;
float g_wave_timer = 4.0f;
float g_hit_marker = 0.0f;
char g_feed[PC_FEED_MAX][80];
int g_feed_count;
int g_body_for_limb[PC_LIMBS];

V3 g_subject_root;
int g_subject_bodies[PC_LIMBS];
int g_subject_joints[PC_LIMBS];
int g_subject_joint_count;

Tracer g_tracers[24];
int g_tracer_count;

V3 g_static_color[PC_MAX_STATIC];
int g_static_count_saved;

float g_press_height = 3.4f;
int g_press_state = 0;
int g_burner_on = 0;
V3 g_burner_pos;
float g_guillotine_height = 2.9f;
int g_guillotine_state = 0;
float g_guillotine_hold = 0.0f;
int g_winch_limb = -1;
float g_winch_ratio = 1.0f;
V3 g_winch_rest;
int g_winch_enemy = -1;

float g_fire_cooldown = 0.0f;
float g_demo_timer = 0.0f;
int g_headless = 0;

/* ------------------------------------------------------------------ layout */

const CarlPart PC_PARTS[PC_LIMBS] = {
    /* size              pos                 parent    anchor              locked mass  */
    { { 0.30f, 0.30f, 0.32f }, { 0.00f, 2.13f, 0.00f }, LIMB_TORSO, { 0, -0.16f, 0 }, 0, 5.0f },   /* head */
    { { 0.15f, 0.12f, 0.15f }, { 0.00f, 1.94f, 0.00f }, LIMB_TORSO, { 0, -0.05f, 0 }, 0, 2.0f },   /* neck */
    { { 0.52f, 0.36f, 0.28f }, { 0.00f, 1.70f, 0.00f }, LIMB_PELVIS, { 0, -0.19f, 0 }, 0, 24.0f }, /* chest */
    { { 0.46f, 0.30f, 0.26f }, { 0.00f, 1.37f, 0.00f }, LIMB_TORSO, { 0, 0.16f, 0 }, 0, 14.0f }, /* abdomen */
    { { 0.44f, 0.26f, 0.28f }, { 0.00f, 1.09f, 0.00f }, -1, { 0, 0, 0 }, 0, 16.0f },                 /* pelvis */
    { { 0.13f, 0.34f, 0.13f }, { -0.33f, 1.55f, 0.00f }, LIMB_TORSO, { 0, 0.17f, 0 }, 0, 3.0f }, /* left upper arm */
    { { 0.12f, 0.32f, 0.12f }, { -0.35f, 1.22f, 0.00f }, LIMB_LUARM, { 0, 0.16f, 0 }, 0, 2.0f }, /* left forearm */
    { { 0.11f, 0.14f, 0.08f }, { -0.36f, 0.99f, 0.00f }, LIMB_LFARM, { 0, 0.07f, 0 }, 1, 1.0f }, /* left hand */
    { { 0.13f, 0.34f, 0.13f }, { 0.33f, 1.55f, 0.00f }, LIMB_TORSO, { 0, 0.17f, 0 }, 0, 3.0f }, /* right upper arm */
    { { 0.12f, 0.32f, 0.12f }, { 0.35f, 1.22f, 0.00f }, LIMB_RUARM, { 0, 0.16f, 0 }, 0, 2.0f }, /* right forearm */
    { { 0.11f, 0.14f, 0.08f }, { 0.36f, 0.99f, 0.00f }, LIMB_RFARM, { 0, 0.07f, 0 }, 1, 1.0f }, /* right hand */
    { { 0.17f, 0.45f, 0.17f }, { -0.13f, 0.735f, 0.00f }, LIMB_PELVIS, { 0, 0.225f, 0 }, 0, 9.0f }, /* left thigh */
    { { 0.15f, 0.40f, 0.15f }, { -0.13f, 0.30f, 0.00f }, LIMB_LTHIGH, { 0, 0.20f, 0 }, 0, 5.0f }, /* left shin */
    { { 0.14f, 0.09f, 0.28f }, { -0.13f, 0.045f, 0.06f }, LIMB_LSHIN, { 0, 0.20f, 0 }, 1, 1.5f }, /* left foot */
    { { 0.17f, 0.45f, 0.17f }, { 0.13f, 0.735f, 0.00f }, LIMB_PELVIS, { 0, 0.225f, 0 }, 0, 9.0f }, /* right thigh */
    { { 0.15f, 0.40f, 0.15f }, { 0.13f, 0.30f, 0.00f }, LIMB_RTHIGH, { 0, 0.20f, 0 }, 0, 5.0f }, /* right shin */
    { { 0.14f, 0.09f, 0.28f }, { 0.13f, 0.045f, 0.06f }, LIMB_RSHIN, { 0, 0.20f, 0 }, 1, 1.5f }  /* right foot */
};

Quat qinv(Quat q)
{
    Quat r = q;
    r.x = -q.x; r.y = -q.y; r.z = -q.z;
    return qnorm(r);
}

/* ------------------------------------------------------------------- utils */

void game_log(const char *fmt, ...)
{
    char buf[80];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    if (g_feed_count < PC_FEED_MAX)
    {
        snprintf(g_feed[g_feed_count], sizeof(g_feed[0]), "%s", buf);
        g_feed_count++;
    }
    else
    {
        for (int i = 0; i < PC_FEED_MAX - 1; i++)
            memcpy(g_feed[i], g_feed[i + 1], sizeof(g_feed[0]));
        snprintf(g_feed[PC_FEED_MAX - 1], sizeof(g_feed[0]), "%s", buf);
    }
}

static void add_box(V3 min, V3 max, V3 color)
{
    physics_add_static(min, max);
    int index = g_static_count - 1;
    if (index >= 0 && index < PC_MAX_STATIC) g_static_color[index] = color;
}

/* ------------------------------------------------------------------- world */

void game_build_world(void)
{
    V3 concrete = v3(0.30f, 0.31f, 0.34f);
    V3 wall = v3(0.58f, 0.60f, 0.63f);
    V3 metal = v3(0.42f, 0.45f, 0.49f);
    V3 accent = v3(0.14f, 0.42f, 0.52f);

    add_box(v3(-22, -0.4f, -22), v3(22, 0, 22), concrete);
    add_box(v3(-22, 0, 21.7f), v3(22, 6, 22), wall);
    add_box(v3(-22, 0, -22), v3(22, 6, -21.7f), wall);
    add_box(v3(21.7f, 0, -22), v3(22, 6, 22), wall);
    add_box(v3(-22, 0, -22), v3(-21.7f, 6, 22), wall);

    /* vertical impact test site */
    add_box(v3(-20, 3.6f, -6), v3(-8, 4.0f, 6), concrete);
    add_box(v3(-20, 4.0f, -6.2f), v3(-8, 4.9f, -6.0f), accent);
    physics_add_slope(v3(-15.6f, 0, -17.8f), v3(-12.4f, 0, -6.0f), 2, 0.0f, 4.0f);

    /* lab furniture: the bench sits to the right so the test subject stays visible */
    add_box(v3(2.30f, 0.84f, 1.3f), v3(3.40f, 0.96f, 3.7f), v3(0.62f, 0.63f, 0.66f));
    add_box(v3(2.40f, 0.0f, 1.4f), v3(2.52f, 0.84f, 1.52f), v3(0.42f, 0.45f, 0.49f));
    add_box(v3(3.18f, 0.0f, 1.4f), v3(3.30f, 0.84f, 1.52f), v3(0.42f, 0.45f, 0.49f));
    add_box(v3(2.40f, 0.0f, 3.48f), v3(2.52f, 0.84f, 3.60f), v3(0.42f, 0.45f, 0.49f));
    add_box(v3(3.18f, 0.0f, 3.48f), v3(3.30f, 0.84f, 3.60f), v3(0.42f, 0.45f, 0.49f));

    /* the subject stands on a low test platform in the middle of the room */
    add_box(v3(-1.10f, 0.0f, 1.10f), v3(1.10f, 0.12f, 3.90f), v3(0.34f, 0.35f, 0.38f));
    add_box(v3(-10.1f, 0.90f, -6.5f), v3(-7.9f, 1.0f, -5.5f), v3(0.55f, 0.56f, 0.58f));
    add_box(v3(4.0f, 0, -12.0f), v3(5.1f, 1.1f, -11.0f), accent);
    add_box(v3(5.5f, 0, -12.0f), v3(6.6f, 1.1f, -11.0f), accent);
    add_box(v3(6.9f, 0, -12.0f), v3(8.0f, 1.1f, -11.0f), accent);
    add_box(v3(-4.5f, 0, 8.2f), v3(-3.4f, 2.2f, 8.4f), metal);
    add_box(v3(-0.6f, 0, 8.2f), v3(0.5f, 2.2f, 8.4f), metal);
    add_box(v3(3.3f, 0, 8.2f), v3(4.4f, 2.2f, 8.4f), metal);

    /* hydraulic press frame */
    add_box(v3(10.6f, 0, 3.4f), v3(11.0f, 4.2f, 4.0f), metal);
    add_box(v3(13.0f, 0, 3.4f), v3(13.4f, 4.2f, 4.0f), metal);
    add_box(v3(10.4f, 4.0f, 3.2f), v3(13.6f, 4.4f, 4.2f), metal);

    /* guillotine frame */
    add_box(v3(3.15f, 0, 11.6f), v3(3.55f, 3.2f, 12.0f), metal);
    add_box(v3(4.45f, 0, 11.6f), v3(4.85f, 3.2f, 12.0f), metal);
    add_box(v3(3.0f, 3.0f, 11.5f), v3(5.0f, 3.3f, 12.1f), metal);

    /* winch mast */
    add_box(v3(-2.2f, 0, 14.7f), v3(-1.8f, 4.2f, 15.1f), metal);
    add_box(v3(-2.8f, 0, 14.4f), v3(-1.2f, 0.2f, 15.4f), metal);

    g_burner_pos = v3(-8.0f, 2.6f, 12.0f);
    add_box(v3(-8.5f, 3.0f, 11.5f), v3(-7.5f, 3.4f, 12.5f), metal);

    /* crates and barrels */
    add_box(v3(6.0f, 0, -3.5f), v3(7.0f, 1.0f, -2.5f), metal);
    add_box(v3(7.1f, 0, -4.1f), v3(8.1f, 1.0f, -3.1f), metal);
    add_box(v3(6.3f, 1.0f, -3.7f), v3(7.3f, 2.0f, -2.7f), metal);
    add_box(v3(-7.0f, 0, 4.5f), v3(-6.0f, 1.0f, 5.5f), metal);
    add_box(v3(-8.1f, 0, 3.9f), v3(-7.1f, 1.0f, 4.9f), metal);
    for (int i = 0; i < 4; i++)
    {
        float x = 3.0f + i * 0.9f;
        add_box(v3(x, 0, -8.3f), v3(x + 0.6f, 0.9f, -7.7f), accent);
    }

    /* lighting rigs (visual only) */
    for (int x = -1; x <= 1; x += 2)
        for (int z = -1; z <= 1; z += 2)
        {
            float lx = x * 8.5f, lz = z * 8.5f;
            add_box(v3(lx - 1.6f, 5.4f, lz - 0.55f), v3(lx + 1.6f, 5.52f, lz + 0.55f), v3(0.92f, 0.95f, 1.0f));
        }

    /* props that can be knocked around */
    for (int i = 0; i < 8; i++)
    {
        if (g_prop_count >= PC_MAX_PROPS) break;
        Prop *p = &g_props[g_prop_count];
        float size = randrange(0.5f, 1.0f);

        /* keep the crates out of the technician's face and off the test platform */
        V3 pos = v3(0, 0, 0);
        for (int attempt = 0; attempt < 24; attempt++)
        {
            pos = v3(randrange(-6.0f, 6.0f), size * 0.5f + 0.05f, randrange(-2.0f, 6.0f));
            float dx = pos.x - g_player.pos.x;
            float dz = pos.z - g_player.pos.z;
            if (dx * dx + dz * dz > 36.0f) break;                 /* at least 6 m away */
            if (pos.z > 0.6f && pos.z < 4.4f && fabsf(pos.x) < 1.6f) continue; /* off the platform */
        }
        p->center = pos;
        p->half = v3(size * 0.5f, size * 0.5f, size * 0.5f);
        p->rot = qid();
        p->active = 1;
        p->mass = size * size * size * 220.0f;
        p->vel = v3(0, 0, 0);
        p->ang_vel = v3(0, 0, 0);
        g_prop_count++;
    }
}

/* -------------------------------------------------------------- the subject */

static void build_subject_bodies(V3 root, int owner, int bodies_out[PC_LIMBS], SimSubject *sim)
{
    for (int i = 0; i < PC_LIMBS; i++)
    {
        V3 pos = v3add(root, PC_PARTS[i].pos);
        float radius = 0.5f * fmaxf(PC_PARTS[i].size.x, fmaxf(PC_PARTS[i].size.y, PC_PARTS[i].size.z));
        int index = physics_add_body(pos, radius, 0.0f, i, owner, BODY_KINEMATIC);
        bodies_out[i] = index;
        if (index >= 0)
        {
            g_bodies[index].half = v3scale(PC_PARTS[i].size, 0.5f);
            g_bodies[index].inv_mass = 1.0f / PC_PARTS[i].mass;
        }
    }

    /* joints */
    int joint_base = g_joint_count;
    for (int i = 0; i < PC_LIMBS; i++)
    {
        int parent = PC_PARTS[i].parent;
        if (parent < 0) continue;
        if (bodies_out[i] < 0 || bodies_out[parent] < 0) continue;

        V3 world_anchor = v3add(g_bodies[bodies_out[i]].pos, PC_PARTS[i].anchor);
        V3 local_a = qrot(qinv(g_bodies[bodies_out[parent]].rot),
                          v3sub(world_anchor, g_bodies[bodies_out[parent]].pos));

        if (g_joint_count < 512)
        {
            Joint *j = &g_joints[g_joint_count++];
            j->a = bodies_out[parent];
            j->b = bodies_out[i];
            j->local_a = local_a;
            j->local_b = PC_PARTS[i].anchor;
            j->rest_rel = qmul(qinv(g_bodies[bodies_out[parent]].rot), g_bodies[bodies_out[i]].rot);
            j->severed = 0;
            j->owner = owner;

            if (owner == 1)
            {
                if (g_subject_joint_count < PC_LIMBS) g_subject_joints[g_subject_joint_count++] = g_joint_count - 1;
            }
        }
    }
    (void)joint_base;
    (void)sim;
}

void game_spawn_subject(void)
{
    sim_init(&g_subject, "CARL-01");
    g_subject_root = v3(0.0f, 0.12f, 2.6f);
    g_ragdoll = 0;

    /* drop the previous rig entirely: bodies and joints are recycled, not leaked */
    physics_release_owner(1);
    g_subject_joint_count = 0;
    build_subject_bodies(g_subject_root, 1, g_subject_bodies, &g_subject);
    for (int i = 0; i < PC_LIMBS; i++) g_body_for_limb[i] = g_subject_bodies[i];
    game_log("Subject CARL-01 ready. Sandbox online.");
}

void game_reset_subject(void)
{
    sim_init(&g_subject, g_subject.id);
    g_ragdoll = 0;

    /* rebuild the rig in place: the old bodies and joints are released first so
       repeated resets cannot exhaust the physics pools */
    physics_release_owner(1);
    g_subject_joint_count = 0;
    build_subject_bodies(g_subject_root, 1, g_subject_bodies, &g_subject);
    for (int i = 0; i < PC_LIMBS; i++) g_body_for_limb[i] = g_subject_bodies[i];
    g_pool_count = 0;
    game_log("Subject reset to baseline.");
}

void game_toggle_ragdoll(void)
{
    if (g_ragdoll)
    {
        game_reset_subject();
        game_log("Subject returned to the rig.");
        return;
    }

    g_ragdoll = 1;
    for (int i = 0; i < PC_LIMBS; i++)
    {
        int index = g_subject_bodies[i];
        if (index < 0) continue;
        Body *b = &g_bodies[index];
        b->flags = BODY_DYNAMIC;
        b->inv_mass = 1.0f / PC_PARTS[i].mass;
        b->vel = v3(0, 0, 0);
        b->ang_vel = v3(0, 0, 0);
    }

    /* The subject loses its balance the moment the restraints come off. A
       perfectly symmetric rig under gravity just stands there on straight
       legs, so the upper body gets a push that topples the whole figure. */
    int torso = g_subject_bodies[LIMB_TORSO];
    if (torso >= 0)
    {
        g_bodies[torso].ang_vel = v3(-0.75f, 0.0f, 0.55f);
        g_bodies[torso].vel = v3(0.10f, 0.0f, -0.35f);
    }
    game_log("Restraints released - ragdoll active.");
}

/* ------------------------------------------------------------------- blood */

void game_spawn_blood(V3 pos, V3 dir, float amount)
{
    int count = (int)(amount * 26.0f);
    if (count < 3) count = 3;
    if (count > 40) count = 40;

    for (int i = 0; i < count; i++)
    {
        if (g_particle_count >= PC_MAX_PARTICLES) break;
        Particle *p = &g_particles[g_particle_count++];
        p->pos = pos;
        p->vel = v3(dir.x * randrange(1.0f, 5.0f) + randrange(-1.4f, 1.4f),
                    randrange(0.6f, 4.2f),
                    dir.z * randrange(1.0f, 5.0f) + randrange(-1.4f, 1.4f));
        p->life = randrange(0.6f, 1.6f);
        p->max_life = p->life;
        p->size = randrange(0.03f, 0.10f);
        p->color = v3(randrange(0.30f, 0.48f), randrange(0.01f, 0.05f), randrange(0.01f, 0.04f));
    }
}

static void update_particles(float dt)
{
    for (int i = 0; i < g_particle_count; i++)
    {
        Particle *p = &g_particles[i];
        p->life -= dt;
        p->vel.y -= 16.0f * dt;
        p->pos = v3add(p->pos, v3scale(p->vel, dt));
        if (p->pos.y < 0.02f)
        {
            p->pos.y = 0.02f;
            p->vel = v3(p->vel.x * 0.3f, 0.0f, p->vel.z * 0.3f);
        }
    }

    int write = 0;
    for (int i = 0; i < g_particle_count; i++)
    {
        if (g_particles[i].life > 0.0f) g_particles[write++] = g_particles[i];
    }
    g_particle_count = write;
}

static void spawn_pool(V3 pos, float amount)
{
    if (g_pool_count >= PC_MAX_POOLS) return;
    Pool *p = &g_pools[g_pool_count++];
    p->x = pos.x;
    p->z = pos.z;
    p->r = clampf(amount * 0.012f, 0.25f, 1.4f);
    p->life = 120.0f;
}

/* ------------------------------------------------------------------ player */

float game_ground_at(float x, float z, float feet)
{
    float ground = 0.0f;
    for (int i = 0; i < g_static_count; i++)
    {
        Aabb *a = &g_static[i];
        if (x < a->min.x || x > a->max.x || z < a->min.z || z > a->max.z) continue;
        if (a->max.y > feet + 0.7f) continue;
        if (a->max.y > ground) ground = a->max.y;
    }
    int hit = 0;
    float slope = physics_slope_height(x, z, &hit);
    if (hit && slope > ground) ground = slope;
    return ground;
}

V3 game_eye(void)
{
    return v3(g_player.pos.x, g_player.pos.y + 1.62f, g_player.pos.z);
}

V3 game_look_dir(void)
{
    float cp = cosf(g_player.pitch);
    return v3(sinf(g_player.yaw) * cp, sinf(g_player.pitch), cosf(g_player.yaw) * cp);
}

static void update_player(float dt)
{
    if (g_player.dead)
    {
        g_player.respawn_timer -= dt;
        if (g_player.respawn_timer <= 0.0f)
        {
            g_player.dead = 0;
            g_player.health = 100.0f;
            g_player.pos = v3(0.0f, 0.3f, -4.2f);
            g_player.velocity = v3(0, 0, 0);
        }
        return;
    }

    float dx, dy;
    game_input_mouse_delta(&dx, &dy);
    g_player.yaw += dx * 0.0022f;
    g_player.pitch -= dy * 0.0022f;
    if (g_player.pitch > 1.48f) g_player.pitch = 1.48f;
    if (g_player.pitch < -1.48f) g_player.pitch = -1.48f;

    V3 forward = v3(sinf(g_player.yaw), 0.0f, cosf(g_player.yaw));
    V3 right = v3(cosf(g_player.yaw), 0.0f, -sinf(g_player.yaw));

    float speed = 4.6f;
    if (game_input_key(PC_KEY_SHIFT)) speed = 7.4f;
    if (game_input_key(PC_KEY_CTRL)) speed = 2.1f;

    V3 wish = v3(0, 0, 0);
    if (game_input_key(PC_KEY_W)) wish = v3add(wish, forward);
    if (game_input_key(PC_KEY_S)) wish = v3sub(wish, forward);
    if (game_input_key(PC_KEY_D)) wish = v3add(wish, right);
    if (game_input_key(PC_KEY_A)) wish = v3sub(wish, right);
    if (v3len(wish) > 0.001f) wish = v3norm(wish);

    float ground = game_ground_at(g_player.pos.x, g_player.pos.z, g_player.pos.y);

    if (game_input_key(PC_KEY_SPACE) && g_player.on_ground)
    {
        g_player.velocity.y = 7.4f;
        g_player.on_ground = 0;
    }

    g_player.velocity.y -= 22.0f * dt;
    if (g_player.velocity.y < -40.0f) g_player.velocity.y = -40.0f;

    V3 next = g_player.pos;
    next.x += wish.x * speed * dt;
    next.z += wish.z * speed * dt;
    next.y += g_player.velocity.y * dt;

    physics_resolve_player(&next, 0.35f, 1.8f);

    ground = game_ground_at(next.x, next.z, next.y + 0.2f);
    if (next.y <= ground + 0.001f)
    {
        next.y = ground;
        if (g_player.velocity.y < 0.0f) g_player.velocity.y = 0.0f;
        g_player.on_ground = 1;
    }
    else
    {
        g_player.on_ground = 0;
    }

    if (next.y < -5.0f)
    {
        next = v3(0.0f, 0.5f, -6.0f);
        g_player.velocity = v3(0, 0, 0);
    }

    g_player.pos = next;
    if (g_player.damage_flash > 0.0f)
        g_player.damage_flash -= dt * 1.6f;
    if (g_hit_marker > 0.0f) g_hit_marker -= dt;
}

static void damage_player(float amount, const char *source)
{
    if (g_player.dead) return;
    g_player.health -= amount;
    g_player.damage_flash = fminf(1.0f, g_player.damage_flash + amount / 45.0f);
    game_log("Technician hit (%s) -%d", source, (int)amount);
    if (g_player.health <= 0.0f)
    {
        g_player.dead = 1;
        g_player.respawn_timer = 3.0f;
        game_log("TECHNICIAN DOWN - respawning");
    }
}

/* ----------------------------------------------------------------- weapons */

static void add_tracer(V3 a, V3 b)
{
    if (g_tracer_count >= 24) return;
    Tracer *t = &g_tracers[g_tracer_count++];
    t->a = a;
    t->b = b;
    t->life = 0.06f;
}

static int limb_of_body(int body_index)
{
    if (body_index < 0 || body_index >= g_body_count) return -1;
    return g_bodies[body_index].limb;
}

static SimSubject *sim_of_body(int body_index)
{
    int limb = limb_of_body(body_index);
    if (limb < 0) return NULL;
    int owner = g_bodies[body_index].owner;
    if (owner == 1) return &g_subject;
    if (owner >= 2)
    {
        for (int i = 0; i < g_enemy_count; i++)
            if (g_enemies[i].active)
                for (int l = 0; l < PC_LIMBS; l++)
                    if (g_enemies[i].bodies[l] == body_index) return &g_enemies[i].sim;
    }
    return NULL;
}

static void sever_limb(int body_index, const char *cause)
{
    int limb = limb_of_body(body_index);
    if (limb < 0) return;
    SimSubject *sim = sim_of_body(body_index);
    if (!sim) return;

    sim_sever(sim, limb, cause);
    V3 pos = g_bodies[body_index].pos;
    game_spawn_blood(pos, v3(0, 1, 0), 1.4f);
    game_log("Severance: %s", sim_limb_name(limb));

    /* drop the joint so the limb falls away */
    for (int i = 0; i < g_joint_count; i++)
    {
        if (g_joints[i].b == body_index && !g_joints[i].severed)
        {
            g_joints[i].severed = 1;
            break;
        }
    }

    /* the severed limb becomes a free-falling body */
    {
        Body *b = &g_bodies[body_index];
        int limb = b->limb;
        if (limb >= 0 && limb < PC_LIMBS)
        {
            b->flags = BODY_DYNAMIC;
            b->inv_mass = 1.0f / PC_PARTS[limb].mass;
        }
    }
}

void game_select_weapon(int index)
{
    if (index < 0 || index >= sim_weapon_count()) return;
    g_current_weapon = index;
}

void game_start_reload(void)
{
    const WeaponProfile *w = sim_weapon(g_current_weapon);
    if (w->is_blade || w->magazine <= 0) return;
    if (g_reloading) return;
    if (g_ammo[g_current_weapon] >= w->magazine) return;
    g_reloading = 1;
    g_reload_timer = w->reload_time;
}

static void update_weapons(float dt)
{
    if (g_fire_cooldown > 0.0f) g_fire_cooldown -= dt;

    if (g_reloading)
    {
        g_reload_timer -= dt;
        if (g_reload_timer <= 0.0f)
        {
            const WeaponProfile *w = sim_weapon(g_current_weapon);
            g_ammo[g_current_weapon] = w->magazine;
            g_reloading = 0;
        }
    }

    for (int i = 0; i < g_tracer_count; i++) g_tracers[i].life -= dt;
    int write = 0;
    for (int i = 0; i < g_tracer_count; i++)
        if (g_tracers[i].life > 0.0f) g_tracers[write++] = g_tracers[i];
    g_tracer_count = write;

    /* props */
    for (int i = 0; i < g_prop_count; i++)
    {
        Prop *p = &g_props[i];
        if (!p->active) continue;
        p->vel.y -= 22.0f * dt;
        p->center = v3add(p->center, v3scale(p->vel, dt));
        if (p->center.y < p->half.y)
        {
            p->center.y = p->half.y;
            p->vel = v3(p->vel.x * 0.6f, 0.0f, p->vel.z * 0.6f);
        }
        float spin = v3len(p->ang_vel);
        if (spin > 0.0001f)
            p->rot = qnorm(qmul(qaxis(v3scale(p->ang_vel, 1.0f / spin), spin * dt), p->rot));
    }
}

int game_fire_weapon(void)
{
    const WeaponProfile *w = sim_weapon(g_current_weapon);
    if (g_fire_cooldown > 0.0f) return 0;
    if (g_reloading) return 0;

    V3 origin = game_eye();
    V3 dir = game_look_dir();

    if (w->is_blade)
    {
        g_fire_cooldown = 60.0f / w->rpm;
        int body_hit = -1;
        float t = 0;
        V3 point, normal;
        physics_raycast(origin, dir, 0.95f, -1, &body_hit, &t, &point, &normal);
        if (body_hit >= 0 && t < 0.95f)
        {
            SimSubject *sim = sim_of_body(body_hit);
            int limb = limb_of_body(body_hit);
            if (sim && limb >= 0)
            {
                HitResult r = sim_cut(sim, limb, w->blade_cut * 0.22f, w->name);
                game_spawn_blood(point, normal, 0.6f);
                sim->wound_has[limb] = 1;
                sim->wound_point[limb] = v3sub(point, g_bodies[body_hit].pos);
                g_hit_marker = 0.25f;
                game_log("Blade: %s - %s", sim_limb_name(limb), r.severed ? "SEVERED" : "incised");
                if (r.severed) sever_limb(body_hit, w->name);
            }
        }
        return 1;
    }

    if (w->id && strcmp(w->id, "physicsgun") == 0)
    {
        g_fire_cooldown = 60.0f / w->rpm;
        int body_hit = -1;
        float t = 0;
        V3 point, normal;
        physics_raycast(origin, dir, 40.0f, -1, &body_hit, &t, &point, &normal);
        if (body_hit >= 0)
        {
            Body *b = &g_bodies[body_hit];
            b->flags = BODY_DYNAMIC;
            b->inv_mass = 1.0f / 4.0f;
            b->vel = v3add(b->vel, v3scale(dir, 22.0f));
            game_log("Physics manipulator: impulse applied");
        }
        return 1;
    }

    /* firearms */
    if (g_ammo[g_current_weapon] <= 0)
    {
        game_start_reload();
        return 0;
    }
    g_ammo[g_current_weapon]--;
    g_fire_cooldown = 60.0f / w->rpm;

    for (int pellet = 0; pellet < w->pellets; pellet++)
    {
        V3 d = dir;
        if (w->spread > 0.0f)
        {
            float a = randrange(0.0f, 6.28318f);
            float r = tanf(w->spread * 0.0174533f) * randrange(0.0f, 1.0f);
            V3 right = v3norm(v3cross(v3(0, 1, 0), d));
            V3 up = v3cross(d, right);
            d = v3norm(v3add(d, v3add(v3scale(right, cosf(a) * r), v3scale(up, sinf(a) * r))));
        }

        int body_hit = -1;
        float t = 0;
        V3 point, normal;
        physics_raycast(origin, d, 120.0f, -1, &body_hit, &t, &point, &normal);

        if (body_hit >= 0)
        {
            SimSubject *sim = sim_of_body(body_hit);
            int limb = limb_of_body(body_hit);
            if (sim && limb >= 0 && !sim->dead)
            {
                HitResult r = sim_bullet(sim, limb, w, randf());
                float severity = clampf(r.damage / 90.0f, 0.15f, 1.5f);
                game_spawn_blood(point, normal, severity);
                sim->wound_has[limb] = 1;
                sim->wound_point[limb] = v3sub(point, g_bodies[body_hit].pos);
                g_hit_marker = 0.25f;
                game_log("%s - %s", w->name, sim_limb_name(limb));
                if (r.severed) sever_limb(body_hit, w->name);
                if (!g_ragdoll && r.damage > 55.0f) game_toggle_ragdoll();
            }
            else
            {
                game_spawn_blood(point, normal, 0.2f);
            }
        }
        else if (t < 100.0f)
        {
            game_spawn_blood(point, normal, 0.08f);
        }

        add_tracer(v3add(origin, v3scale(d, 0.4f)), point);
    }

    return 1;
}

void game_alt_fire(void)
{
    const WeaponProfile *w = sim_weapon(g_current_weapon);
    V3 origin = game_eye();
    V3 dir = game_look_dir();
    int body_hit = -1;
    float t = 0;
    V3 point, normal;

    if (w->is_blade)
    {
        physics_raycast(origin, dir, 1.1f, -1, &body_hit, &t, &point, &normal);
        if (body_hit >= 0 && t < 1.1f)
        {
            SimSubject *sim = sim_of_body(body_hit);
            int limb = limb_of_body(body_hit);
            if (sim && limb >= 0)
            {
                HitResult r = sim_cut(sim, limb, w->blade_cut * 0.08f, w->name);
                game_spawn_blood(point, normal, 0.4f);
                game_log("Shave: %s", sim_limb_name(limb));
                if (r.severed) sever_limb(body_hit, w->name);
            }
        }
        return;
    }

    /* physics manipulator: grab the closest body part and hold it in front */
    physics_raycast(origin, dir, 35.0f, -1, &body_hit, &t, &point, &normal);
    if (body_hit < 0) return;

    Body *b = &g_bodies[body_hit];
    b->flags = BODY_DYNAMIC;
    b->inv_mass = 1.0f / 4.0f;
    b->vel = v3(0, 0, 0);
    b->ang_vel = v3(0, 0, 0);
    game_log("Physics manipulator: object grabbed");
}

/* --------------------------------------------------------------- machinery */

void game_trigger_press(void)
{
    if (g_press_state == 0) g_press_state = 1;
    game_log("Hydraulic press engaged.");
}

void game_toggle_incinerator(void)
{
    g_burner_on = !g_burner_on;
    game_log(g_burner_on ? "Incinerator lit." : "Incinerator off.");
}

void game_trigger_guillotine(void)
{
    if (g_guillotine_state == 0) g_guillotine_state = 1;
    game_log("Guillotine released.");
}

void game_hook_winch(void)
{
    /* hook the most damaged limb of the current subject */
    int worst = LIMB_LUARM;
    float worst_value = -1.0f;
    for (int i = 0; i < PC_LIMBS; i++)
    {
        if (i == LIMB_HEAD || i == LIMB_TORSO) continue;
        LimbState *l = &g_subject.limbs[i];
        float value = l->bleed_rate + (1.0f - l->integrity) * 40.0f;
        if (value > worst_value) { worst_value = value; worst = i; }
    }
    g_winch_limb = worst;
    g_winch_enemy = -1;
    g_winch_ratio = 1.0f;
    int body = g_subject_bodies[worst];
    if (body >= 0)
    {
        g_winch_rest = v3sub(v3(0.0f, 3.8f, 0.0f), g_bodies[body].pos);
        Body *b = &g_bodies[body];
        b->flags = BODY_DYNAMIC;
        b->inv_mass = 1.0f / PC_PARTS[worst].mass;
    }
    game_log("Winch: hooked %s", sim_limb_name(worst));
}

static void update_machinery(float dt)
{
    /* hydraulic press */
    if (g_press_state == 1)
    {
        g_press_height -= 1.15f * dt;
        if (g_press_height < 0.45f)
        {
            g_press_height = 0.45f;
            g_press_state = 2;
        }
        /* crush whatever is underneath */
        V3 origin = v3(12.0f, g_press_height + 0.2f, 3.8f);
        int body_hit = -1;
        float t = 0;
        V3 point, normal;
        physics_raycast(origin, v3(0, -1, 0), 6.0f, -1, &body_hit, &t, &point, &normal);
        if (body_hit >= 0)
        {
            SimSubject *sim = sim_of_body(body_hit);
            int limb = limb_of_body(body_hit);
            if (sim && limb >= 0)
            {
                HitResult r = sim_crush(sim, limb, 55.0f);
                if (r.hit) game_log("Press crushed %s", sim_limb_name(limb));
                if (r.severed) sever_limb(body_hit, "hydraulic press");
            }
        }
    }
    else if (g_press_state == 2)
    {
        g_press_height += 0.8f * dt;
        if (g_press_height >= 3.4f) { g_press_height = 3.4f; g_press_state = 0; }
    }

    /* incinerator */
    if (g_burner_on)
    {
        for (int i = 0; i < PC_MAX_PARTICLES; i++)
        {
            if (g_particle_count >= PC_MAX_PARTICLES) break;
            Particle *p = &g_particles[g_particle_count++];
            p->pos = v3(g_burner_pos.x + randrange(-0.5f, 0.5f), g_burner_pos.y - randrange(0.0f, 1.6f),
                         g_burner_pos.z + randrange(-0.5f, 0.5f));
            p->vel = v3(randrange(-0.3f, 0.3f), randrange(1.5f, 3.5f), randrange(-0.3f, 0.3f));
            p->life = randrange(0.4f, 0.9f);
            p->max_life = p->life;
            p->size = randrange(0.12f, 0.30f);
            p->color = v3(1.0f, randrange(0.35f, 0.65f), 0.08f);
        }

        int limbs[PC_LIMBS];
        for (int i = 0; i < PC_LIMBS; i++) limbs[i] = i;

        if (v3len(v3sub(g_subject_root, g_burner_pos)) < 2.6f)
            sim_burn(&g_subject, limbs, PC_LIMBS, dt * 0.45f);
        for (int e = 0; e < g_enemy_count; e++)
            if (g_enemies[e].active && v3len(v3sub(g_enemies[e].root, g_burner_pos)) < 2.6f)
                sim_burn(&g_enemies[e].sim, limbs, PC_LIMBS, dt * 0.45f);
    }

    /* guillotine */
    if (g_guillotine_state == 1)
    {
        g_guillotine_height -= 9.0f * dt;
        if (g_guillotine_height <= 0.75f)
        {
            g_guillotine_height = 0.75f;
            g_guillotine_state = 2;
            g_guillotine_hold = 2.5f;
        }
        /* sever the neck if it is under the blade */
        int body = g_subject_bodies[LIMB_NECK];
        if (body >= 0)
        {
            V3 neck = g_bodies[body].pos;
            float dx = neck.x - 4.0f, dz = neck.z - 11.8f;
            if (dx * dx + dz * dz < 1.0f && neck.y < g_guillotine_height + 0.4f)
            {
                sever_limb(body, "guillotine");
                int head = g_subject_bodies[LIMB_HEAD];
                if (head >= 0) sever_limb(head, "guillotine");
                game_log("Guillotine: cervical severance");
            }
        }
    }
    else if (g_guillotine_state == 2)
    {
        g_guillotine_hold -= dt;
        if (g_guillotine_hold <= 0.0f) g_guillotine_state = 3;
    }
    else if (g_guillotine_state == 3)
    {
        g_guillotine_height += 3.2f * dt;
        if (g_guillotine_height >= 2.9f) { g_guillotine_height = 2.9f; g_guillotine_state = 0; }
    }

    /* winch */
    if (g_winch_limb >= 0 && g_winch_enemy < 0)
    {
        int body = g_subject_bodies[g_winch_limb];
        if (body >= 0)
        {
            Body *b = &g_bodies[body];
            b->vel.y = 2.4f;
            float current = v3len(v3sub(v3(0.0f, 3.8f, 0.0f), b->pos));
            float baseline = v3len(g_winch_rest);
            if (baseline > 0.05f)
            {
                g_winch_ratio = fmaxf(1.0f, current / baseline);
                HitResult r = sim_stretch(&g_subject, g_winch_limb, g_winch_ratio);
                if (r.severed)
                {
                    sever_limb(body, "winch");
                    g_winch_limb = -1;
                    game_log("Winch: joint torn apart");
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ enemies */

void game_spawn_enemy(int zombie)
{
    if (g_enemy_count >= PC_MAX_ENEMIES) return;
    Enemy *e = &g_enemies[g_enemy_count];
    memset(e, 0, sizeof(*e));
    float angle = randrange(0.0f, 6.28318f);
    float radius = randrange(8.0f, 15.0f);
    e->root = v3(cosf(angle) * radius, 0.0f, sinf(angle) * radius);
    e->active = 1;
    e->zombie = zombie;
    e->rig_owner = g_next_rig_owner++;
    e->speed = zombie ? 1.7f : 1.2f;
    e->attack_range = zombie ? 1.6f : 9.0f;
    e->attack_damage = zombie ? 17.0f : 11.0f;
    e->accuracy = zombie ? 0.4f : 0.7f;
    e->timer = randrange(0.5f, 1.5f);
    char id[16];
    snprintf(id, sizeof(id), "HOSTILE-%02d", g_enemy_count + 1);
    sim_init(&e->sim, id);
    build_subject_bodies(e->root, e->rig_owner, e->bodies, &e->sim);
    g_enemy_count++;
}

/* release the physics rig of one enemy */
static void release_enemy(Enemy *e)
{
    if (e->rig_owner >= 2) physics_release_owner(e->rig_owner);
    e->rig_owner = 0;
    for (int i = 0; i < PC_LIMBS; i++) e->bodies[i] = -1;
    e->active = 0;
}

/* remove every enemy and free their bodies */
void game_clear_enemies(void)
{
    for (int i = 0; i < g_enemy_count; i++) release_enemy(&g_enemies[i]);
    g_enemy_count = 0;
}

/* reap the dead hostiles and keep the survivor list compact */
static void reap_dead_enemies(void)
{
    int write = 0;
    for (int i = 0; i < g_enemy_count; i++)
    {
        if (g_enemies[i].active && g_enemies[i].sim.dead)
        {
            release_enemy(&g_enemies[i]);
            continue;
        }
        if (write != i) g_enemies[write] = g_enemies[i];
        write++;
    }
    g_enemy_count = write;
}

static void update_enemy(Enemy *e, float dt)
{
    if (!e->active) return;
    V3 to_player = v3sub(g_player.pos, e->root);
    to_player.y = 0.0f;
    float distance = v3len(to_player);

    if (distance > 0.2f)
        e->root = v3add(e->root, v3scale(v3norm(to_player), e->speed * dt));

    e->timer -= dt;
    if (distance < e->attack_range && e->timer <= 0.0f)
    {
        e->timer = e->zombie ? 1.1f : 1.6f;
        if (e->zombie)
        {
            damage_player(e->attack_damage, "zombie CARL");
        }
        else
        {
            /* armed CARL shoots at the technician */
            V3 origin = v3add(e->root, v3(0.0f, 1.4f, 0.0f));
            V3 target = game_eye();
            V3 dir = v3norm(v3sub(target, origin));
            V3 spread = v3(randrange(-1, 1), randrange(-1, 1), randrange(-1, 1));
            dir = v3norm(v3add(dir, v3scale(spread, (1.0f - e->accuracy) * 0.35f)));
            int body_hit = -1;
            float t = 0;
            V3 point, normal;
            physics_raycast(origin, dir, 60.0f, -1, &body_hit, &t, &point, &normal);
            int self_hit = 0;
            if (body_hit >= 0)
                for (int l = 0; l < PC_LIMBS; l++)
                    if (e->bodies[l] == body_hit) { self_hit = 1; break; }
            if (!self_hit)
                damage_player(e->attack_damage, "armed CARL");
        }
    }
}

void game_update_enemies(float dt)
{
    for (int i = 0; i < g_enemy_count; i++) update_enemy(&g_enemies[i], dt);
}

/* ------------------------------------------------------------------- modes */

void game_toggle_mode(void)
{
    g_mode = g_mode == 0 ? 1 : 0;
    if (g_mode == 1)
    {
        g_wave = 0;
        g_wave_timer = 3.0f;
        game_clear_enemies();
        game_log("Survival protocol: hostile CARLs inbound.");
    }
    else
    {
        game_clear_enemies();
        game_log("Sandbox protocol restored.");
    }
}

void game_spawn_props(void)
{
    V3 dir = game_look_dir();
    V3 origin = game_eye();
    int added = 0;
    for (int i = 0; i < 6; i++)
    {
        if (g_prop_count >= PC_MAX_PROPS) break;
        Prop *p = &g_props[g_prop_count];
        float size = randrange(0.4f, 0.9f);
        p->center = v3add(origin, v3scale(dir, randrange(4.0f, 8.0f)));
        p->center.y = size * 0.5f + 0.05f;
        p->half = v3(size * 0.5f, size * 0.5f, size * 0.5f);
        p->rot = qaxis(v3(0, 1, 0), randrange(0.0f, 6.28f));
        p->active = 1;
        p->mass = size * size * size * 220.0f;
        p->vel = v3(0, 0, 0);
        p->ang_vel = v3(0, 0, 0);
        g_prop_count++;
        added++;
    }
    game_log("%d props deployed.", added);
}

/* ------------------------------------------------------------------ update */

void game_update(float dt)
{
    if (dt > 0.1f) dt = 0.1f;

    update_player(dt);
    update_weapons(dt);
    update_machinery(dt);
    update_particles(dt);
    game_update_enemies(dt);

    /* keep the standing subject in the pose */
    if (!g_ragdoll)
    {
        float sway = sinf(g_subject.time * 0.8f) * 0.03f;
        for (int i = 0; i < PC_LIMBS; i++)
        {
            int index = g_subject_bodies[i];
            if (index < 0) continue;
            V3 pos = v3add(g_subject_root, PC_PARTS[i].pos);
            if (i == LIMB_HEAD) pos.x += sway * 0.4f;
            g_bodies[index].pos = pos;
            g_bodies[index].rot = qid();
        }
    }

    /* blood pools from heavy bleeding */
    float bleed = g_subject.external_bleed;
    if (bleed > 25.0f)
    {
        int worst = -1;
        float worst_rate = 0.0f;
        for (int i = 0; i < PC_LIMBS; i++)
            if (g_subject.limbs[i].bleed_rate > worst_rate)
            {
                worst_rate = g_subject.limbs[i].bleed_rate;
                worst = i;
            }
        if (worst >= 0 && g_subject_bodies[worst] >= 0)
        {
            V3 p = g_bodies[g_subject_bodies[worst]].pos;
            spawn_pool(v3(p.x, 0.02f, p.z), worst_rate * 0.02f);
        }
    }

    sim_tick(&g_subject, dt * 3.0f);
    if (g_subject.dead && !g_ragdoll) game_toggle_ragdoll();

    for (int i = 0; i < g_enemy_count; i++)
        if (g_enemies[i].active) sim_tick(&g_enemies[i].sim, dt * 3.0f);

    reap_dead_enemies();

    physics_step(dt);

    /* survival waves */
    if (g_mode == 1)
    {
        int alive = 0;
        for (int i = 0; i < g_enemy_count; i++) if (g_enemies[i].active && !g_enemies[i].sim.dead) alive++;
        if (alive == 0)
        {
            g_wave_timer -= dt;
            if (g_wave_timer <= 0.0f)
            {
                g_wave++;
                int count = 2 + g_wave;
                if (count > 8) count = 8;
                for (int i = 0; i < count; i++) game_spawn_enemy(i % 2 == 0);
                game_log("Wave %d - %d hostile subjects.", g_wave, count);
                g_wave_timer = 12.0f;
            }
        }
    }

    /* hotkeys */
    if (game_input_key(PC_KEY_M)) g_show_monitor = !g_show_monitor;
    if (game_input_key(PC_KEY_H)) g_show_help = !g_show_help;
    if (game_input_key(PC_KEY_Z)) game_toggle_mode();
    if (game_input_key(PC_KEY_R)) game_start_reload();
    if (game_input_key(PC_KEY_E)) game_trigger_press();
    if (game_input_key(PC_KEY_F)) game_toggle_incinerator();
    if (game_input_key(PC_KEY_G)) game_trigger_guillotine();
    if (game_input_key(PC_KEY_C)) game_hook_winch();
    if (game_input_key(PC_KEY_N)) game_spawn_subject();
    if (game_input_key(PC_KEY_X)) game_reset_subject();
    if (game_input_key(PC_KEY_V)) game_spawn_props();
    if (game_input_key(PC_KEY_B)) game_toggle_ragdoll();
    for (int i = 0; i < 6; i++)
    {
        int key = PC_KEY_1 + i;
        if (game_input_key(key)) game_select_weapon(i);
    }
}

void game_init(void)
{
    srand(12345);
    physics_clear();
    g_static_count_saved = 0;
    g_subject_joint_count = 0;
    g_tracer_count = 0;
    g_feed_count = 0;
    g_particle_count = 0;
    g_pool_count = 0;
    g_prop_count = 0;
    g_enemy_count = 0;
    g_current_weapon = 0;
    g_show_monitor = 1;
    g_show_help = 0;
    g_mode = 0;
    g_winch_limb = -1;
    g_press_height = 3.4f;
    g_press_state = 0;
    g_burner_on = 0;
    g_guillotine_height = 2.9f;
    g_guillotine_state = 0;

    for (int i = 0; i < 8; i++) g_ammo[i] = sim_weapon(i)->magazine;

    g_player.pos = v3(0.0f, 0.3f, -4.2f);
    g_player.health = 100.0f;
    g_player.yaw = 0.0f;
    g_player.pitch = 0.0f;

    game_build_world();
    game_spawn_subject();
}

/* -------------------------------------------------------------------- demo */

void game_demo_step(float dt)
{
    /* Scripted sequence used by the headless screenshot mode. Every action is
       edge triggered so it fires exactly once instead of once per frame. */
    g_demo_timer += dt;
    int step = (int)(g_demo_timer * 60.0f);

    /* frame 0-24: swing the camera onto the subject */
    if (step < 24)
    {
        g_player.yaw += dt * 0.25f;
    }
    else if (step == 24)
    {
        g_player.yaw = 0.0f;
        g_player.pitch = -0.06f;
    }

    /* frame 30-84: .308 rifle into the chest */
    else if (step >= 30 && step < 84)
    {
        game_select_weapon(3);
        if (g_fire_cooldown <= 0.0f) game_fire_weapon();
    }
    /* frame 90-144: AK-47 */
    else if (step >= 90 && step < 144)
    {
        game_select_weapon(2);
        if (g_fire_cooldown <= 0.0f) game_fire_weapon();
    }
    /* frame 150-180: 12 gauge */
    else if (step >= 150 && step < 180)
    {
        game_select_weapon(1);
        if (g_fire_cooldown <= 0.0f) game_fire_weapon();
    }
    /* frame 190: release the restraints, the subject drops */
    else if (step == 190)
    {
        if (!g_ragdoll) game_toggle_ragdoll();
    }
    /* frame 210: engage the hydraulic press */
    else if (step == 210)
    {
        game_trigger_press();
    }
    /* frame 230: the scalpel, close work */
    else if (step >= 230 && step < 260)
    {
        game_select_weapon(4);
        if (g_fire_cooldown <= 0.0f) game_fire_weapon();
    }
    /* frame 280: look down at the fallen subject for the final frame */
    else if (step == 280)
    {
        g_player.pitch = -0.13f;
        g_player.yaw = 0.0f;
    }
}
