/* PROJECT CARL - native build. World rendering and the laboratory HUD. */
#include "game_internal.h"

#include <stdarg.h>
#include <stdlib.h>

static V3 skin_color(int limb, SimSubject *sim)
{
    V3 base = v3(0.78f, 0.78f, 0.80f);
    float burn = sim->limbs[limb].burn;
    V3 charred = v3(0.12f, 0.10f, 0.10f);
    return v3lerp(base, charred, clampf(burn, 0.0f, 1.0f));
}

void game_draw_world(void)
{
    Renderer *r = &g_render;

    for (int i = 0; i < g_static_count; i++)
    {
        Aabb *a = &g_static[i];
        V3 center = v3scale(v3add(a->min, a->max), 0.5f);
        V3 half = v3scale(v3sub(a->max, a->min), 0.5f);
        V3 color = g_static_color[i];
        render_box(r, center, half, qid(), color);
    }

    /* ramp */
    float angle = 18.7f * 3.14159f / 180.0f;
    Quat ramp_rot = qaxis(v3(1, 0, 0), -angle);
    render_box(r, v3(-14.0f, 1.85f, -11.9f), v3(1.6f, 0.15f, 6.23f), ramp_rot, v3(0.42f, 0.45f, 0.49f));

    /* hydraulic press plate */
    render_box(r, v3(12.0f, g_press_height, 3.8f), v3(1.1f, 0.18f, 1.1f), qid(), v3(0.58f, 0.60f, 0.63f));

    /* guillotine blade */
    render_box(r, v3(4.0f, g_guillotine_height, 11.8f), v3(0.9f, 0.75f, 0.06f), qid(), v3(0.75f, 0.77f, 0.80f));

    /* winch hook */
    render_box(r, v3(0.0f, 3.8f, 15.0f), v3(0.12f, 0.12f, 0.12f), qid(), v3(0.85f, 0.72f, 0.25f));

    /* incinerator hood */
    render_box(r, v3(-8.0f, 3.2f, 12.0f), v3(0.5f, 0.2f, 0.5f), qid(), v3(0.35f, 0.36f, 0.39f));
}

static void draw_subject_bodies(int bodies[PC_LIMBS], SimSubject *sim, int zombie)
{
    Renderer *r = &g_render;
    for (int i = 0; i < PC_LIMBS; i++)
    {
        int index = bodies[i];
        if (index < 0) continue;
        Body *b = &g_bodies[index];
        V3 color = skin_color(i, sim);
        if (zombie) color = v3lerp(color, v3(0.32f, 0.42f, 0.30f), 0.6f);

        if (i == LIMB_HEAD)
        {
            render_sphere(r, b->pos, 0.17f, color);
        }
        else
        {
            render_box(r, b->pos, b->half, b->rot, color);
        }

        if (sim->wound_has[i])
        {
            V3 wound = v3add(b->pos, qrot(b->rot, sim->wound_point[i]));
            render_box(r, wound, v3(0.05f, 0.05f, 0.05f), b->rot, v3(0.42f, 0.03f, 0.03f));
        }
    }
}

void game_draw_entities(void)
{
    Renderer *r = &g_render;

    draw_subject_bodies(g_subject_bodies, &g_subject, 0);

    for (int i = 0; i < g_enemy_count; i++)
    {
        if (!g_enemies[i].active) continue;
        draw_subject_bodies(g_enemies[i].bodies, &g_enemies[i].sim, g_enemies[i].zombie);
    }

    for (int i = 0; i < g_prop_count; i++)
    {
        Prop *p = &g_props[i];
        if (!p->active) continue;
        render_box(r, p->center, p->half, p->rot, v3(0.52f, 0.40f, 0.28f));
    }

    /* blood pools */
    for (int i = 0; i < g_pool_count; i++)
    {
        Pool *p = &g_pools[i];
        render_quad(r, v3(p->x, 0.012f, p->z), v3(1, 0, 0), v3(0, 0, 1), p->r * 2.0f, p->r * 2.0f,
                    v3(0.32f, 0.02f, 0.02f), 0.85f);
    }

    /* blood particles */
    for (int i = 0; i < g_particle_count; i++)
    {
        Particle *p = &g_particles[i];
        float fade = clampf(p->life / p->max_life, 0.0f, 1.0f);
        render_particle(r, p->pos, p->size, p->color, fade);
    }

    /* tracers */
    for (int i = 0; i < g_tracer_count; i++)
    {
        render_line3d(r, g_tracers[i].a, g_tracers[i].b, v3(1.0f, 0.85f, 0.45f));
    }
}

/* --------------------------------------------------------------------- HUD */

static void draw_text(char *buf, int size, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, size, fmt, args);
    va_end(args);
}

void game_draw_hud(void)
{
    Renderer *r = &g_render;
    int w = r->w, h = r->h;
    char buf[160];

    /* crosshair */
    int cx = w / 2, cy = h / 2;
    render_rect(r, cx - 9, cy - 1, 6, 2, v3(0.85f, 0.95f, 1.0f), 0.85f);
    render_rect(r, cx + 3, cy - 1, 6, 2, v3(0.85f, 0.95f, 1.0f), 0.85f);
    render_rect(r, cx - 1, cy - 9, 2, 6, v3(0.85f, 0.95f, 1.0f), 0.85f);
    render_rect(r, cx - 1, cy + 3, 2, 6, v3(0.85f, 0.95f, 1.0f), 0.85f);
    if (g_hit_marker > 0.0f)
    {
        float a = clampf(g_hit_marker * 4.0f, 0.0f, 1.0f);
        render_rect(r, cx - 12, cy - 12, 6, 2, v3(1.0f, 0.35f, 0.3f), a);
        render_rect(r, cx + 6, cy - 12, 6, 2, v3(1.0f, 0.35f, 0.3f), a);
        render_rect(r, cx - 12, cy + 10, 6, 2, v3(1.0f, 0.35f, 0.3f), a);
        render_rect(r, cx + 6, cy + 10, 6, 2, v3(1.0f, 0.35f, 0.3f), a);
    }

    /* damage vignette */
    if (g_player.damage_flash > 0.0f)
    {
        float a = clampf(g_player.damage_flash, 0.0f, 1.0f) * 0.35f;
        render_rect(r, 0, 0, w, 6, v3(0.6f, 0.0f, 0.0f), a);
        render_rect(r, 0, h - 6, w, 6, v3(0.6f, 0.0f, 0.0f), a);
        render_rect(r, 0, 0, 6, h, v3(0.6f, 0.0f, 0.0f), a);
        render_rect(r, w - 6, 0, 6, h, v3(0.6f, 0.0f, 0.0f), a);
    }

    /* subject card */
    render_panel(r, 16, 16, 260, 96, 0.78f);
    render_text(r, 26, 22, "SUBJECT", v3(0.35f, 0.85f, 1.0f), 2);
    draw_text(buf, sizeof(buf), "%s", g_subject.id);
    render_text(r, 26, 44, buf, v3(0.88f, 0.93f, 0.98f), 1);
    draw_text(buf, sizeof(buf), "STATUS: %s", sim_status_line(&g_subject));
    render_text(r, 26, 58, buf, v3(0.88f, 0.93f, 0.98f), 1);
    draw_text(buf, sizeof(buf), "HR %d bpm    BP %d/%d", (int)g_subject.heart_rate,
              (int)g_subject.systolic, (int)g_subject.diastolic);
    render_text(r, 26, 72, buf, v3(0.88f, 0.93f, 0.98f), 1);
    draw_text(buf, sizeof(buf), "BLOOD %d ml   RESP %d/min", (int)g_subject.blood_ml,
              (int)g_subject.respiration);
    render_text(r, 26, 86, buf, v3(0.88f, 0.93f, 0.98f), 1);
    render_bar(r, 26, 100, 240, 7, g_subject.blood_ml / 5000.0f, v3(0.85f, 0.20f, 0.22f));

    /* weapon card */
    const WeaponProfile *wp = sim_weapon(g_current_weapon);
    render_panel(r, 16, h - 92, 320, 76, 0.78f);
    render_text(r, 26, h - 86, wp->name, v3(0.35f, 0.85f, 1.0f), 1);
    if (wp->is_blade)
        draw_text(buf, sizeof(buf), "AMMO  MELEE");
    else if (wp->magazine > 0)
        draw_text(buf, sizeof(buf), "AMMO  %d / %d", g_ammo[g_current_weapon], wp->magazine);
    else
        draw_text(buf, sizeof(buf), "AMMO  UNLIMITED");
    render_text(r, 26, h - 66, buf, v3(0.88f, 0.93f, 0.98f), 1);
    draw_text(buf, sizeof(buf), "TECH HP %d      %s", (int)g_player.health,
              g_mode == 1 ? "SURVIVAL" : "SANDBOX");
    render_text(r, 26, h - 50, buf, v3(0.68f, 0.76f, 0.84f), 1);
    if (g_reloading) render_text(r, 26, h - 36, "RELOADING", v3(1.0f, 0.75f, 0.3f), 1);

    /* event feed */
    render_panel(r, w - 340, 16, 324, 130, 0.72f);
    render_text(r, w - 330, 22, "EVENT LOG", v3(0.35f, 0.85f, 1.0f), 1);
    int count = g_feed_count < 6 ? g_feed_count : 6;
    for (int i = 0; i < count; i++)
    {
        int index = g_feed_count - count + i;
        render_text(r, w - 330, 40 + i * 15, g_feed[index], v3(0.68f, 0.76f, 0.84f), 1);
    }

    /* medical monitor */
    if (g_show_monitor)
    {
        int mx = w - 340, my = 158;
        render_panel(r, mx, my, 324, 430, 0.88f);
        render_text(r, mx + 10, my + 8, "MEDICAL MONITOR", v3(0.35f, 0.85f, 1.0f), 2);

        int y = my + 34;
        draw_text(buf, sizeof(buf), "ID: %s", g_subject.id);
        render_text(r, mx + 10, y, buf, v3(0.88f, 0.93f, 0.98f), 1); y += 16;
        draw_text(buf, sizeof(buf), "STATE: %s", sim_status_line(&g_subject));
        render_text(r, mx + 10, y, buf, v3(0.88f, 0.93f, 0.98f), 1); y += 22;

        render_text(r, mx + 10, y, "HEART RATE", v3(0.68f, 0.76f, 0.84f), 1);
        draw_text(buf, sizeof(buf), "%d bpm", (int)g_subject.heart_rate);
        render_text(r, mx + 200, y, buf, v3(0.88f, 0.93f, 0.98f), 1); y += 14;
        render_bar(r, mx + 10, y, 300, 7, g_subject.heart_rate / 180.0f, v3(0.95f, 0.35f, 0.35f)); y += 16;

        render_text(r, mx + 10, y, "BLOOD PRESSURE", v3(0.68f, 0.76f, 0.84f), 1);
        draw_text(buf, sizeof(buf), "%d/%d", (int)g_subject.systolic, (int)g_subject.diastolic);
        render_text(r, mx + 200, y, buf, v3(0.88f, 0.93f, 0.98f), 1); y += 14;
        render_bar(r, mx + 10, y, 300, 7, g_subject.systolic / 160.0f, v3(0.45f, 0.80f, 1.0f)); y += 16;

        render_text(r, mx + 10, y, "CIRCULATING VOLUME", v3(0.68f, 0.76f, 0.84f), 1);
        draw_text(buf, sizeof(buf), "%d ml", (int)g_subject.blood_ml);
        render_text(r, mx + 200, y, buf, v3(0.88f, 0.93f, 0.98f), 1); y += 14;
        render_bar(r, mx + 10, y, 300, 7, g_subject.blood_ml / 5000.0f, v3(0.80f, 0.20f, 0.25f)); y += 16;

        render_text(r, mx + 10, y, "RESPIRATION", v3(0.68f, 0.76f, 0.84f), 1);
        draw_text(buf, sizeof(buf), "%d/min", (int)g_subject.respiration);
        render_text(r, mx + 200, y, buf, v3(0.88f, 0.93f, 0.98f), 1); y += 14;
        render_bar(r, mx + 10, y, 300, 7, g_subject.respiration / 40.0f, v3(0.40f, 0.90f, 0.70f)); y += 16;

        render_text(r, mx + 10, y, "CONSCIOUSNESS", v3(0.68f, 0.76f, 0.84f), 1);
        draw_text(buf, sizeof(buf), "%d%%", (int)(g_subject.consciousness * 100.0f));
        render_text(r, mx + 200, y, buf, v3(0.88f, 0.93f, 0.98f), 1); y += 14;
        render_bar(r, mx + 10, y, 300, 7, g_subject.consciousness, v3(0.75f, 0.85f, 1.0f)); y += 20;

        draw_text(buf, sizeof(buf), "NEURO: %s", sim_neuro_label(g_subject.neuro));
        render_text(r, mx + 10, y, buf, v3(0.88f, 0.93f, 0.98f), 1); y += 18;
        draw_text(buf, sizeof(buf), "EXTERNAL BLEED %d ml/min", (int)g_subject.external_bleed);
        render_text(r, mx + 10, y, buf, v3(0.68f, 0.76f, 0.84f), 1); y += 15;
        draw_text(buf, sizeof(buf), "INTERNAL BLEED %d ml/min", (int)g_subject.internal_bleed);
        render_text(r, mx + 10, y, buf, v3(0.68f, 0.76f, 0.84f), 1); y += 20;

        render_text(r, mx + 10, y, "TRAUMA LOG", v3(0.68f, 0.76f, 0.84f), 1); y += 16;
        int start = g_subject.trauma_count - 7;
        if (start < 0) start = 0;
        for (int i = start; i < g_subject.trauma_count && i < PC_MAX_TRAUMA; i++)
        {
            render_text(r, mx + 10, y, g_subject.trauma[i % PC_MAX_TRAUMA].text, v3(0.62f, 0.70f, 0.78f), 1);
            y += 14;
        }
    }

    /* help overlay */
    if (g_show_help)
    {
        int hx = w / 2 - 250, hy = 90;
        render_panel(r, hx, hy, 500, 320, 0.92f);
        render_text(r, hx + 14, hy + 10, "CONTROLS", v3(0.35f, 0.85f, 1.0f), 2);
        const char *lines[] = {
            "WASD move   SHIFT sprint   CTRL crouch   SPACE jump",
            "LMB fire    RMB alternate  1-6 tools     R reload",
            "M medical monitor   H help   Z survival   ESC cursor",
            "",
            "Tools: 9mm pistol / 12ga shotgun / AK-47 / .308 rifle /",
            "       scalpel / physics manipulator",
            "",
            "Every projectile walks the tissue stack:",
            "skin > dermis > fat > muscle > bone > organ.",
            "A 9mm stops in the thigh, an AK breaks the",
            "femur, a .308 reaches the heart.",
            "",
            "Lab: E press   F incinerator   G guillotine",
            "     C winch   N new subject   X reset   V props",
            "     B ragdoll release"
        };
        const int line_count = (int)(sizeof(lines) / sizeof(lines[0]));
        for (int i = 0; i < line_count; i++)
            render_text(r, hx + 14, hy + 40 + i * 15, lines[i], v3(0.70f, 0.78f, 0.86f), 1);
    }
}

void game_render(void)
{
    Renderer *r = &g_render;
    V3 eye = game_eye();
    V3 dir = game_look_dir();

    render_clear(r, v3(0.10f, 0.12f, 0.16f), v3(0.05f, 0.05f, 0.07f));
    render_begin(r, eye, v3add(eye, dir), 1.15f);

    game_draw_world();
    game_draw_entities();
    game_draw_hud();
}
