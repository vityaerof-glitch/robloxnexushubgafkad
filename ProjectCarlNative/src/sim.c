/* PROJECT CARL - native build. Injury model (port of the Unity core simulation). */
#include "pc.h"

#include <stdlib.h>

static const char *g_limb_names[PC_LIMBS] = {
    "Head", "Neck", "Chest", "Abdomen", "Pelvis",
    "Left Upper Arm", "Left Forearm", "Left Hand",
    "Right Upper Arm", "Right Forearm", "Right Hand",
    "Left Thigh", "Left Shin", "Left Foot",
    "Right Thigh", "Right Shin", "Right Foot"
};

static const char *g_organ_names[PC_ORGANS] = {
    "None", "Brain", "Heart", "Lungs", "Liver", "Stomach", "Spleen", "Aorta",
    "Cervical Spine", "Thoracic Spine", "Lumbar Spine", "Left Kidney", "Right Kidney",
    "Left Femur", "Right Femur", "Left Humerus", "Right Humerus",
    "Left Tibia", "Right Tibia", "Left Radius", "Right Radius"
};

static const char *g_layer_names[6] = {
    "Skin", "Dermis", "Subcutaneous Fat", "Muscle", "Bone", "Organ"
};

const char *sim_limb_name(int limb)
{
    if (limb < 0 || limb >= PC_LIMBS) return "Unknown";
    return g_limb_names[limb];
}

const char *sim_organ_name(int organ)
{
    if (organ < 0 || organ >= PC_ORGANS) return "None";
    return g_organ_names[organ];
}

const char *sim_neuro_label(int neuro)
{
    switch (neuro)
    {
        case NEURO_INTACT: return "INTACT";
        case NEURO_CONCUSSED: return "MILD CONCUSSION";
        case NEURO_SEVERE: return "SEVERE CONCUSSION";
        case NEURO_SPINE: return "SPINAL CORD CUT";
        case NEURO_BRAINSTEM: return "BRAINSTEM DESTROYED";
        case NEURO_BRAINDEAD: return "BRAIN DESTROYED";
    }
    return "UNKNOWN";
}

/* anatomy: organs located inside every limb */
int sim_limb_organs(int limb, int *out)
{
    switch (limb)
    {
        case LIMB_HEAD:   out[0] = ORG_BRAIN;     out[1] = ORG_SPINE_C; return 2;
        case LIMB_NECK:   out[0] = ORG_SPINE_C;   out[1] = ORG_AORTA;   return 2;
        case LIMB_TORSO:  out[0] = ORG_HEART;     out[1] = ORG_LUNGS;
                          out[2] = ORG_SPINE_T;   out[3] = ORG_AORTA;   return 4;
        case LIMB_STOMACH:out[0] = ORG_LIVER;     out[1] = ORG_STOMACH;
                          out[2] = ORG_SPLEEN;                        return 3;
        case LIMB_PELVIS: out[0] = ORG_SPINE_L;   out[1] = ORG_KIDNEY_L;
                          out[2] = ORG_KIDNEY_R; out[3] = ORG_AORTA;   return 4;
        case LIMB_LUARM:  out[0] = ORG_HUMERUS_L; return 1;
        case LIMB_RUARM:  out[0] = ORG_HUMERUS_R; return 1;
        case LIMB_LFARM:  out[0] = ORG_RADIUS_L;  return 1;
        case LIMB_RFARM:  out[0] = ORG_RADIUS_R;  return 1;
        case LIMB_LTHIGH: out[0] = ORG_FEMUR_L;   return 1;
        case LIMB_RTHIGH: out[0] = ORG_FEMUR_R;   return 1;
        case LIMB_LSHIN:  out[0] = ORG_TIBIA_L;   return 1;
        case LIMB_RSHIN:  out[0] = ORG_TIBIA_R;   return 1;
        default: return 0;
    }
}

float sim_penetration_cost(int layer, int limb)
{
    switch (layer)
    {
        case LAYER_SKIN: return 2.0f;
        case LAYER_DERMIS: return 1.2f;
        case LAYER_FAT: return 7.0f;
        case LAYER_MUSCLE: return 9.0f;
        case LAYER_BONE:
            switch (limb)
            {
                case LIMB_HEAD: return 14.0f;
                case LIMB_TORSO: return 7.0f;
                case LIMB_STOMACH: return 6.0f;
                case LIMB_PELVIS: return 9.0f;
                case LIMB_NECK: return 10.0f;
                case LIMB_LTHIGH: case LIMB_RTHIGH:
                case LIMB_LSHIN: case LIMB_RSHIN: return 12.0f;
                default: return 8.0f;
            }
        default: return 0.0f;
    }
}

float sim_energy_absorption(int layer)
{
    static const float table[6] = { 0.08f, 0.05f, 0.07f, 0.20f, 0.30f, 0.30f };
    return table[layer];
}

float sim_bleed_contribution(int layer)
{
    static const float table[6] = { 0.0f, 5.0f, 8.0f, 25.0f, 12.0f, 0.0f };
    return table[layer];
}

float sim_limb_thickness(int limb)
{
    float sum = 0;
    for (int i = 0; i <= LAYER_BONE; i++) sum += sim_penetration_cost(i, limb);
    return sum;
}

/* ------------------------------------------------------------------ weapons */

static const WeaponProfile g_weapons[] = {
    { "pistol9", "9MM SERVICE PISTOL", "FIREARM", 42.0f, 22.0f, 1.4f, 360.0f, 1, 15, 1.5f, 0, 0.0f },
    { "shotgun12", "12GA PUMP SHOTGUN", "FIREARM", 26.0f, 11.0f, 5.5f, 75.0f, 9, 6, 2.6f, 0, 0.0f },
    { "ak47", "AK-47", "FIREARM", 58.0f, 34.0f, 2.2f, 600.0f, 1, 30, 2.3f, 0, 0.0f },
    { "rifle308", ".308 BOLT RIFLE", "FIREARM", 120.0f, 62.0f, 0.4f, 48.0f, 1, 5, 3.0f, 0, 0.0f },
    { "blade", "SCALPEL / BLADE", "MELEE", 18.0f, 0.0f, 0.0f, 120.0f, 1, 0, 0.0f, 1, 26.0f },
    { "physicsgun", "PHYSICS MANIPULATOR", "TOOL", 0.0f, 0.0f, 0.0f, 60.0f, 1, 0, 0.0f, 0, 0.0f }
};

int sim_weapon_count(void) { return (int)(sizeof(g_weapons) / sizeof(g_weapons[0])); }

const WeaponProfile *sim_weapon(int index)
{
    if (index < 0 || index >= sim_weapon_count()) return &g_weapons[0];
    return &g_weapons[index];
}

/* --------------------------------------------------------------------- log */

void sim_log(SimSubject *s, const char *weapon, int limb, int layer, int organ, const char *desc)
{
    if (!s) return;
    Trauma *t = &s->trauma[s->trauma_count % PC_MAX_TRAUMA];
    s->trauma_count++;
    snprintf(t->text, sizeof(t->text), "%s - %s%s%s", weapon ? weapon : "unknown",
             sim_limb_name(limb),
             organ != ORG_NONE ? " [" : "",
             organ != ORG_NONE ? sim_organ_name(organ) : "");
    if (organ != ORG_NONE)
    {
        size_t len = strlen(t->text);
        snprintf(t->text + len, sizeof(t->text) - len, "]");
    }
    size_t len = strlen(t->text);
    snprintf(t->text + len, sizeof(t->text) - len, " - %s", desc ? desc : "");
}

static void add_trauma(SimSubject *s, const char *weapon, int limb, int layer, int organ, const char *desc)
{
    if (!s) return;
    Trauma *t = &s->trauma[s->trauma_count % PC_MAX_TRAUMA];
    s->trauma_count++;
    if (organ != ORG_NONE)
        snprintf(t->text, sizeof(t->text), "%s - %s [%s] - %s", weapon, sim_limb_name(limb),
                 sim_organ_name(organ), desc);
    else
        snprintf(t->text, sizeof(t->text), "%s - %s - %s", weapon, sim_limb_name(limb), desc);
    t->text[sizeof(t->text) - 1] = '\0';
}

/* -------------------------------------------------------------------- init */

void sim_init(SimSubject *s, const char *id)
{
    memset(s, 0, sizeof(*s));
    snprintf(s->id, sizeof(s->id), "%s", id ? id : "CARL-01");
    s->blood_ml = 5000.0f;
    s->heart_rate = 72.0f;
    s->systolic = 118.0f;
    s->diastolic = 76.0f;
    s->respiration = 14.0f;
    s->consciousness = 1.0f;
    s->neuro = NEURO_INTACT;
    for (int i = 0; i < PC_LIMBS; i++)
    {
        s->limbs[i].integrity = 1.0f;
    }
    for (int i = 0; i < PC_ORGANS; i++)
    {
        s->organs[i].health = 1.0f;
    }
    memset(s->wound_point, 0, sizeof(s->wound_point));
    memset(s->wound_has, 0, sizeof(s->wound_has));
}

/* ------------------------------------------------------------------ damage */

static int primary_bone(int limb)
{
    switch (limb)
    {
        case LIMB_LTHIGH: return ORG_FEMUR_L;
        case LIMB_RTHIGH: return ORG_FEMUR_R;
        case LIMB_LSHIN: return ORG_TIBIA_L;
        case LIMB_RSHIN: return ORG_TIBIA_R;
        case LIMB_LUARM: return ORG_HUMERUS_L;
        case LIMB_RUARM: return ORG_HUMERUS_R;
        case LIMB_LFARM: return ORG_RADIUS_L;
        case LIMB_RFARM: return ORG_RADIUS_R;
        default: return ORG_NONE;
    }
}

void sim_sever(SimSubject *s, int limb, const char *cause)
{
    LimbState *l = &s->limbs[limb];
    if (l->severed) return;
    l->severed = 1;
    l->integrity = 0.0f;
    l->bleed_rate += 400.0f;
    add_trauma(s, cause ? cause : "severance", limb, LAYER_BONE, ORG_NONE, "complete severance");
}

static void check_sever(SimSubject *s, int limb, HitResult *r)
{
    LimbState *l = &s->limbs[limb];
    if (!l->severed && l->integrity <= 0.0f)
    {
        sim_sever(s, limb, "structural failure");
        r->severed = 1;
    }
}

HitResult sim_bullet(SimSubject *s, int limb, const WeaponProfile *w, float organ_bias)
{
    HitResult r;
    memset(&r, 0, sizeof(r));
    r.limb = limb;
    r.deepest_layer = LAYER_SKIN;

    if (s->limbs[limb].severed)
    {
        r.description[0] = 0;
        return r;
    }

    float remaining = w->penetration;
    float pool = w->energy;

    for (int layer = 0; layer <= LAYER_BONE; layer++)
    {
        float cost = sim_penetration_cost(layer, limb);
        if (remaining >= cost)
        {
            remaining -= cost;
            r.damage += pool * sim_energy_absorption(layer);
            r.deepest_layer = layer;
            r.bleed += sim_bleed_contribution(layer);

            if (layer == LAYER_BONE)
            {
                int bone = primary_bone(limb);
                if (bone != ORG_NONE)
                {
                    s->organs[bone].health -= (pool * sim_energy_absorption(layer)) / 45.0f;
                    if (s->organs[bone].health <= 0.0f)
                    {
                        s->organs[bone].health = 0.0f;
                        s->limbs[limb].integrity -= 0.45f;
                        r.fractured = 1;
                        add_trauma(s, w->name, limb, layer, bone, "fracture");
                    }
                }
                s->limbs[limb].integrity -= 0.12f;
            }
        }
        else
        {
            r.damage += pool * sim_energy_absorption(layer) * 0.55f;
            r.bleed += sim_bleed_contribution(layer) * 0.4f;
            r.deepest_layer = layer;
            char desc[64];
            snprintf(desc, sizeof(desc), "round stopped in %s",
                     g_layer_names[layer]);
            for (int i = 0; desc[i]; i++)
                if (desc[i] >= 'A' && desc[i] <= 'Z') desc[i] = (char)(desc[i] + 32);
            add_trauma(s, w->name, limb, layer, ORG_NONE, desc);
            s->limbs[limb].bleed_rate += r.bleed;
            r.hit = 1;
            return r;
        }
    }

    int organs[4];
    int count = sim_limb_organs(limb, organs);
    if (count > 0)
    {
        float bias = clampf(organ_bias, 0.0f, 1.0f);
        int index = (int)(bias * (count - 1) + 0.5f);
        int organ = organs[index];
        float organ_damage = pool * 0.55f;
        s->organs[organ].health -= organ_damage / 40.0f;
        r.organ = organ;
        r.deepest_layer = LAYER_ORGAN;
        r.damage += organ_damage;
        r.bleed += 60.0f;
        s->organs[organ].bleed_rate += 90.0f;

        if (s->organs[organ].health <= 0.0f)
        {
            s->organs[organ].health = 0.0f;
            r.fatal = (organ == ORG_BRAIN || organ == ORG_HEART);
            add_trauma(s, w->name, limb, LAYER_ORGAN, organ, "organ destroyed");
        }
        else
        {
            add_trauma(s, w->name, limb, LAYER_ORGAN, organ, "organ trauma");
        }
    }

    s->limbs[limb].bleed_rate += r.bleed;
    r.hit = 1;
    check_sever(s, limb, &r);
    return r;
}

HitResult sim_cut(SimSubject *s, int limb, float depth_mm, const char *tool)
{
    HitResult r;
    memset(&r, 0, sizeof(r));
    r.limb = limb;
    r.hit = 1;

    LimbState *l = &s->limbs[limb];
    if (l->severed) return r;

    float thickness = sim_limb_thickness(limb);
    l->cut_depth = l->cut_depth + depth_mm;
    if (l->cut_depth > thickness) l->cut_depth = thickness;
    r.damage = depth_mm * 0.6f;

    float reached = 0.0f;
    int deepest = LAYER_SKIN;
    for (int i = 0; i <= LAYER_BONE; i++)
    {
        float cost = sim_penetration_cost(i, limb);
        if (l->cut_depth >= reached + cost)
        {
            reached += cost;
            deepest = i;
        }
    }
    r.deepest_layer = deepest;

    float bleed = 6.0f + l->cut_depth * 0.9f;
    l->bleed_rate += bleed;
    r.bleed = bleed;

    if (l->cut_depth >= thickness * 0.98f)
    {
        sim_sever(s, limb, tool);
        r.severed = 1;
    }
    else
    {
        add_trauma(s, tool, limb, deepest, ORG_NONE, "incised wound");
    }
    return r;
}

HitResult sim_burn(SimSubject *s, const int *limbs, int count, float heat)
{
    HitResult r;
    memset(&r, 0, sizeof(r));
    r.hit = 1;
    for (int i = 0; i < count; i++)
    {
        int limb = limbs[i];
        LimbState *l = &s->limbs[limb];
        l->burn = clampf(l->burn + heat, 0.0f, 1.0f);
        l->integrity -= heat * 0.25f;
        l->bleed_rate += heat * 12.0f;
        r.damage += heat * 40.0f;
        r.bleed += heat * 12.0f;
        r.limb = limb;
        check_sever(s, limb, &r);
    }
    add_trauma(s, "incinerator", LIMB_TORSO, LAYER_SKIN, ORG_NONE, "thermal burn");
    return r;
}

HitResult sim_crush(SimSubject *s, int limb, float force)
{
    HitResult r;
    memset(&r, 0, sizeof(r));
    r.hit = 1;
    r.limb = limb;

    LimbState *l = &s->limbs[limb];
    l->integrity -= force / 40.0f;
    l->blunt = 1.0f;
    l->bleed_rate += 140.0f;
    r.damage = force;
    r.bleed = 140.0f;

    int organs[4];
    int count = sim_limb_organs(limb, organs);
    for (int i = 0; i < count; i++)
    {
        s->organs[organs[i]].health -= 0.6f;
        if (s->organs[organs[i]].health <= 0.0f)
        {
            s->organs[organs[i]].health = 0.0f;
            if (organs[i] == ORG_BRAIN || organs[i] == ORG_HEART) r.fatal = 1;
            add_trauma(s, "hydraulic press", limb, LAYER_ORGAN, organs[i], "organ destroyed");
        }
    }
    check_sever(s, limb, &r);
    return r;
}

HitResult sim_stretch(SimSubject *s, int limb, float ratio)
{
    HitResult r;
    memset(&r, 0, sizeof(r));
    r.hit = 1;
    r.limb = limb;

    if (ratio <= 1.25f) return r;

    LimbState *l = &s->limbs[limb];
    float over = ratio - 1.25f;
    l->integrity -= over * 1.4f;
    r.damage = over * 100.0f;
    l->bleed_rate += over * 120.0f;
    r.bleed = over * 120.0f;

    if (ratio >= 1.85f)
    {
        sim_sever(s, limb, "winch");
        r.severed = 1;
    }
    else
    {
        add_trauma(s, "winch", limb, LAYER_MUSCLE, ORG_NONE, "tissue stretching");
    }
    check_sever(s, limb, &r);
    return r;
}

/* -------------------------------------------------------------------- tick */

void sim_tick(SimSubject *s, float dt)
{
    s->time += dt;

    float external = 0.0f;
    for (int i = 0; i < PC_LIMBS; i++)
    {
        LimbState *l = &s->limbs[i];
        if (l->severed && l->bleed_rate < 400.0f) l->bleed_rate = 400.0f;
        external += l->bleed_rate;
        if (!l->severed && l->bleed_rate > 0.0f)
            l->bleed_rate = l->bleed_rate > dt * 1.5f ? l->bleed_rate - dt * 1.5f : 0.0f;
    }

    float internal = 0.0f;
    for (int i = 1; i < PC_ORGANS; i++)
        if (s->organs[i].health > 0.0f) internal += s->organs[i].bleed_rate;

    s->clotting = clampf(s->clotting + dt * 0.012f, 0.0f, 1.0f);
    float coag = 1.0f - s->clotting * 0.6f;
    s->external_bleed = external * coag;
    s->internal_bleed = internal * coag;

    /* blood volume */
    float loss = (s->external_bleed + s->internal_bleed) * (dt / 60.0f);
    s->blood_ml -= loss;
    if (s->blood_ml < 0.0f) s->blood_ml = 0.0f;

    float fraction = s->blood_ml / 5000.0f;
    float shock = 0.0f;
    if (fraction < 0.55f) shock = (0.55f - fraction) / 0.55f;
    if (shock > 1.0f) shock = 1.0f;

    int heart_destroyed = s->organs[ORG_HEART].health <= 0.0f;
    int brain_destroyed = s->organs[ORG_BRAIN].health <= 0.0f;
    int brainstem = s->organs[ORG_SPINE_C].health <= 0.35f;
    int lungs_destroyed = s->organs[ORG_LUNGS].health <= 0.0f;

    if (heart_destroyed || s->blood_ml <= 700.0f)
    {
        s->heart_stopped = 1;
        s->heart_rate = s->heart_rate > dt * 18.0f ? s->heart_rate - dt * 18.0f : 0.0f;
        if (s->blood_ml <= 700.0f)
        {
            s->dead = 1;
            if (s->cause[0] == 0) snprintf(s->cause, sizeof(s->cause), "exsanguination");
        }
        if (heart_destroyed)
        {
            s->dead = 1;
            snprintf(s->cause, sizeof(s->cause), "cardiac arrest");
        }
    }
    else
    {
        float target = 72.0f + shock * 70.0f + s->external_bleed * 0.012f;
        if (brain_destroyed || brainstem) target = 0.0f;
        float step = dt * 12.0f;
        s->heart_rate += (target - s->heart_rate > step) ? step : (target - s->heart_rate < -step ? -step : target - s->heart_rate);
    }

    float pressure_scale = 0.35f + 0.65f * fraction;
    float ts = 118.0f * pressure_scale + shock * 15.0f;
    float td = 76.0f * pressure_scale;
    float pstep = dt * 22.0f;
    s->systolic += (ts - s->systolic > pstep) ? pstep : (ts - s->systolic < -pstep ? -pstep : ts - s->systolic);
    s->diastolic += (td - s->diastolic > pstep) ? pstep : (td - s->diastolic < -pstep ? -pstep : td - s->diastolic);

    if (lungs_destroyed || brainstem)
    {
        s->breathing_stopped = 1;
        s->respiration = s->respiration > dt * 14.0f ? s->respiration - dt * 14.0f : 0.0f;
    }
    else
    {
        s->breathing_stopped = 0;
        float target = 14.0f + shock * 16.0f;
        if (s->organs[ORG_LUNGS].health < 0.6f) target += 8.0f;
        float step = dt * 6.0f;
        s->respiration += (target - s->respiration > step) ? step : (target - s->respiration < -step ? -step : target - s->respiration);
    }

    float brain_health = s->organs[ORG_BRAIN].health;
    float head_trauma = 1.0f - brain_health;
    float target_conscious = clampf(1.0f - head_trauma * 1.3f - shock * 0.6f, 0.0f, 1.0f);
    if (brainstem || brain_destroyed) target_conscious = 0.0f;
    float cstep = dt * 0.6f;
    s->consciousness += (target_conscious - s->consciousness > cstep) ? cstep
                      : (target_conscious - s->consciousness < -cstep ? -cstep : target_conscious - s->consciousness);

    if (brain_destroyed)
    {
        s->neuro = NEURO_BRAINDEAD;
        s->dead = 1;
        if (s->cause[0] == 0) snprintf(s->cause, sizeof(s->cause), "brain destroyed");
    }
    else if (brainstem)
    {
        s->neuro = NEURO_BRAINSTEM;
    }
    else if (s->organs[ORG_SPINE_C].health <= 0.0f || s->organs[ORG_SPINE_T].health <= 0.0f ||
             s->organs[ORG_SPINE_L].health <= 0.0f)
    {
        s->neuro = NEURO_SPINE;
    }
    else if (head_trauma > 0.55f)
    {
        s->neuro = NEURO_SEVERE;
    }
    else if (head_trauma > 0.12f)
    {
        s->neuro = NEURO_CONCUSSED;
    }
    else
    {
        s->neuro = NEURO_INTACT;
    }

    if (shock >= 0.99f && s->blood_ml <= 900.0f)
    {
        s->dead = 1;
        if (s->cause[0] == 0) snprintf(s->cause, sizeof(s->cause), "hypovolaemic shock");
    }
}

const char *sim_status_line(SimSubject *s)
{
    if (s->dead)
    {
        static char buf[96];
        snprintf(buf, sizeof(buf), "DECEASED - %s", s->cause[0] ? s->cause : "VITAL FAILURE");
        for (int i = 0; buf[i]; i++) if (buf[i] >= 'a' && buf[i] <= 'z') buf[i] = (char)(buf[i] - 32);
        return buf;
    }
    if (s->heart_stopped) return "CARDIAC ARREST";
    if (s->neuro == NEURO_SPINE) return "PARALYSED";
    if (s->blood_ml / 5000.0f < 0.45f) return "SHOCK";
    if (s->consciousness < 0.4f) return "UNCONSCIOUS";
    return "ALIVE";
}
