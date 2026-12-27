/* PROJECT CARL - native build. Shared declarations. */
#ifndef PC_H
#define PC_H

#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

/* ------------------------------------------------------------------ limits */
#define PC_MAX_BODIES      512
#define PC_MAX_STATIC      320
#define PC_MAX_PARTICLES  1200
#define PC_MAX_POOLS       160
#define PC_MAX_TRAUMA       32
#define PC_MAX_ENEMIES       8
#define PC_LIMBS            17
#define PC_ORGANS           21
#define PC_MAX_EVENTS       40
#define PC_FEED_MAX         32
#define PC_MAX_PROPS        48

/* -------------------------------------------------------------------- math */
typedef struct { float x, y, z; } V3;
typedef struct { float w, x, y, z; } Quat;
typedef struct { float m[16]; } M4; /* row major: m[row*4+col] */

V3  v3(float x, float y, float z);
V3  v3add(V3 a, V3 b);
V3  v3sub(V3 a, V3 b);
V3  v3mul(V3 a, V3 b);
V3  v3scale(V3 a, float s);
float v3len(V3 a);
V3  v3norm(V3 a);
V3  v3cross(V3 a, V3 b);
float v3dot(V3 a, V3 b);
V3  v3lerp(V3 a, V3 b, float t);
int   v3equal(V3 a, V3 b);

Quat qid(void);
Quat qmul(Quat a, Quat b);
Quat qaxis(V3 axis, float angle);
Quat qnorm(Quat q);
V3   qrot(Quat q, V3 v);
Quat qslerp(Quat a, Quat b, float t);

M4 m4ident(void);
M4 m4mul(M4 a, M4 b);
M4 m4lookat(V3 eye, V3 target, V3 up);
M4 m4perspective(float fovy, float aspect, float znear, float zfar);
V3 m4apply(M4 m, V3 v);

float clampf(float v, float lo, float hi);
float lerpf(float a, float b, float t);
float randf(void);
float randrange(float a, float b);
int   randi(int n);

/* ---------------------------------------------------------------- renderer */
typedef struct {
    int w, h;
    unsigned char *color; /* RGB888 */
    float *depth;
    M4 view, proj;
    V3 eye;
    V3 fog_color;
    float fog_start, fog_end;
    V3 light_dir;
    V3 ambient;
} Renderer;

int  render_init(Renderer *r, int w, int h);
void render_free(Renderer *r);
void render_clear(Renderer *r, V3 top, V3 bottom);
void render_begin(Renderer *r, V3 eye, V3 target, float fovy);
void render_box(Renderer *r, V3 center, V3 half, Quat rot, V3 color);
void render_sphere(Renderer *r, V3 center, float radius, V3 color);
void render_quad(Renderer *r, V3 center, V3 right, V3 up, float w, float h, V3 color, float alpha);
void render_particle(Renderer *r, V3 pos, float size, V3 color, float alpha);
void render_line3d(Renderer *r, V3 a, V3 b, V3 color);
void render_text(Renderer *r, int x, int y, const char *text, V3 color, int scale);
void render_text_shadow(Renderer *r, int x, int y, const char *text, V3 color, int scale);
int  render_text_width(const char *text, int scale);
void render_panel(Renderer *r, int x, int y, int w, int h, float alpha);
void render_rect(Renderer *r, int x, int y, int w, int h, V3 color, float alpha);
void render_bar(Renderer *r, int x, int y, int w, int h, float value, V3 color);

/* ------------------------------------------------------------------- physics */
enum { BODY_DYNAMIC = 1, BODY_KINEMATIC = 2 };

typedef struct {
    V3 pos, vel, ang_vel;
    Quat rot;
    float inv_mass;
    float radius;
    int limb;      /* limb index or -1 */
    int owner;     /* 0 world, 1 subject, 2 enemy */
    int flags;
    int active;
    V3 half;       /* half extents used for rendering */
} Body;

typedef struct {
    V3 min, max;
    int active;
} Aabb;

typedef struct {
    V3 min, max;     /* xz extent */
    float y0, y1;     /* height at min/max along axis */
    int axis;         /* 0 = x, 2 = z */
    int active;
} Slope;

typedef struct {
    int a, b;         /* body indices */
    V3 local_a, local_b;
    Quat rest_rel;
    int severed;
    int owner;        /* 1 subject, 2 enemy */
} Joint;

extern Body g_bodies[PC_MAX_BODIES];
extern int g_body_count;
extern Aabb g_static[PC_MAX_STATIC];
extern int g_static_count;
extern Slope g_slopes[8];
extern int g_slope_count;
extern Joint g_joints[512];
extern int g_joint_count;

int  physics_add_body(V3 pos, float radius, float inv_mass, int limb, int owner, int flags);
void physics_release_body(int index);
int  physics_freelist_count(void);      /* free body slots available for reuse */
void physics_release_owner(int owner);      /* frees every body + joint of an owner */
void physics_release_joints_of(int owner);  /* frees the joints of an owner only */
void physics_add_static(V3 min, V3 max);
void physics_add_slope(V3 min, V3 max, int axis, float y0, float y1);
void physics_step(float dt);
void physics_clear(void);
int  physics_sphere_hit(float radius, V3 pos, V3 *normal, V3 *point, float *depth);
int  physics_sphere_hit_dir(float radius, V3 pos, V3 *normal, V3 *point, float *depth, V3 escape);
int  physics_raycast(V3 origin, V3 dir, float max_dist, int owner_filter, int *body_hit, float *body_t,
                      V3 *body_point, V3 *body_normal);
void physics_resolve_player(V3 *pos, float radius, float height);
float physics_slope_height(float x, float z, int *hit);

/* ---------------------------------------------------------------- simulation */
enum {
    LIMB_HEAD = 0, LIMB_NECK, LIMB_TORSO, LIMB_STOMACH, LIMB_PELVIS,
    LIMB_LUARM, LIMB_LFARM, LIMB_LHAND, LIMB_RUARM, LIMB_RFARM, LIMB_RHAND,
    LIMB_LTHIGH, LIMB_LSHIN, LIMB_LFOOT, LIMB_RTHIGH, LIMB_RSHIN, LIMB_RFOOT
};

enum {
    ORG_NONE = 0, ORG_BRAIN, ORG_HEART, ORG_LUNGS, ORG_LIVER, ORG_STOMACH, ORG_SPLEEN,
    ORG_AORTA, ORG_SPINE_C, ORG_SPINE_T, ORG_SPINE_L, ORG_KIDNEY_L, ORG_KIDNEY_R,
    ORG_FEMUR_L, ORG_FEMUR_R, ORG_HUMERUS_L, ORG_HUMERUS_R,
    ORG_TIBIA_L, ORG_TIBIA_R, ORG_RADIUS_L, ORG_RADIUS_R
};

enum { NEURO_INTACT = 0, NEURO_CONCUSSED, NEURO_SEVERE, NEURO_SPINE, NEURO_BRAINSTEM, NEURO_BRAINDEAD };

typedef struct {
    float integrity;
    float cut_depth;
    float blunt;
    float burn;
    float bleed_rate;
    int severed;
} LimbState;

typedef struct { float health; float bleed_rate; } OrganState;

typedef struct {
    char text[72];
} Trauma;

typedef struct {
    char id[16];
    LimbState limbs[PC_LIMBS];
    OrganState organs[PC_ORGANS];
    float blood_ml;
    float external_bleed;
    float internal_bleed;
    float clotting;
    float heart_rate, systolic, diastolic, respiration, consciousness;
    int heart_stopped, breathing_stopped;
    int neuro;
    int dead;
    char cause[48];
    Trauma trauma[PC_MAX_TRAUMA];
    int trauma_count;
    float time;
    /* wound markers belong to the subject they were inflicted on, so a
       hostile keeps its own wounds instead of sharing the player's */
    V3  wound_point[PC_LIMBS];   /* marker offset in the limb's local space */
    int wound_has[PC_LIMBS];
} SimSubject;

typedef struct {
    const char *id;
    const char *name;
    const char *category;
    float energy;
    float penetration;
    float spread;
    float rpm;
    int pellets;
    int magazine;
    float reload_time;
    int is_blade;
    float blade_cut;
} WeaponProfile;

typedef struct {
    int hit;
    int limb;
    int deepest_layer;
    int organ;
    float damage;
    float bleed;
    int fractured;
    int severed;
    int fatal;
    char description[64];
} HitResult;

enum { LAYER_SKIN = 0, LAYER_DERMIS, LAYER_FAT, LAYER_MUSCLE, LAYER_BONE, LAYER_ORGAN };

void   sim_init(SimSubject *s, const char *id);
void   sim_tick(SimSubject *s, float dt);
HitResult sim_bullet(SimSubject *s, int limb, const WeaponProfile *w, float organ_bias);
HitResult sim_cut(SimSubject *s, int limb, float depth_mm, const char *tool);
HitResult sim_burn(SimSubject *s, const int *limbs, int count, float heat);
HitResult sim_crush(SimSubject *s, int limb, float force);
HitResult sim_stretch(SimSubject *s, int limb, float ratio);
void   sim_sever(SimSubject *s, int limb, const char *cause);
void   sim_log(SimSubject *s, const char *weapon, int limb, int layer, int organ, const char *desc);
const char *sim_limb_name(int limb);
const char *sim_organ_name(int organ);
const char *sim_neuro_label(int neuro);
const char *sim_status_line(SimSubject *s);
float  sim_penetration_cost(int layer, int limb);
float  sim_energy_absorption(int layer);
float  sim_bleed_contribution(int layer);
float  sim_limb_thickness(int limb);
int    sim_limb_organs(int limb, int *out);
const WeaponProfile *sim_weapon(int index);
int    sim_weapon_count(void);

/* --------------------------------------------------------------------- game */
typedef struct {
    V3 pos;
    float yaw, pitch;
    float v_yaw, v_pitch;
    V3 velocity;
    int on_ground;
    float health;
    int dead;
    float respawn_timer;
    float damage_flash;
} Player;

typedef struct {
    V3 pos, vel;
    float life, max_life, size;
    V3 color;
} Particle;

typedef struct {
    float x, z, r;
    float life;
} Pool;

typedef struct {
    V3 center, half;
    Quat rot;
    int active;
    float mass;
    V3 vel, ang_vel;
} Prop;

typedef struct {
    SimSubject sim;
    V3 root;
    int bodies[PC_LIMBS];
    int active;
    int zombie;
    int ragdoll;
    int rig_owner;    /* unique physics owner id for this rig */
    float speed;
    float attack_range;
    float attack_damage;
    float timer;
    float accuracy;
} Enemy;

extern Renderer g_render;
extern Player g_player;
extern SimSubject g_subject;
extern Particle g_particles[PC_MAX_PARTICLES];
extern int g_particle_count;
extern Pool g_pools[PC_MAX_POOLS];
extern int g_pool_count;
extern Prop g_props[PC_MAX_PROPS];
extern int g_prop_count;
extern Enemy g_enemies[PC_MAX_ENEMIES];
extern int g_enemy_count;

extern int g_mode;          /* 0 sandbox, 1 survival */
extern int g_show_monitor;
extern int g_show_help;
extern int g_ragdoll;
extern int g_current_weapon;
extern int g_ammo[8];
extern float g_reload_timer;
extern int g_reloading;
extern int g_wave;
extern float g_wave_timer;
extern float g_hit_marker;
extern char g_feed[PC_FEED_MAX][80];
extern int g_feed_count;
extern int g_body_for_limb[PC_LIMBS];

void game_init(void);
void game_update(float dt);
void game_render(void);
void game_log(const char *fmt, ...);
void game_spawn_blood(V3 pos, V3 dir, float amount);
void game_spawn_subject(void);
void game_reset_subject(void);
void game_spawn_enemy(int zombie);
void game_clear_enemies(void);
void game_toggle_ragdoll(void);
void game_spawn_props(void);
void game_trigger_press(void);
void game_toggle_incinerator(void);
void game_trigger_guillotine(void);
void game_hook_winch(void);
void game_toggle_mode(void);
int  game_fire_weapon(void);
void game_alt_fire(void);
void game_start_reload(void);
void game_select_weapon(int index);
int  game_input_key(int key);       /* platform layer */
int  game_input_mouse(void);         /* mouse buttons bitmask */
void game_input_mouse_delta(float *dx, float *dy);
int  game_should_close(void);
void game_request_close(void);
void game_screenshot(const char *path);
void game_set_headless(int headless);
int  game_is_headless(void);
void game_demo_step(float dt);

/* input keys shared by every platform layer */
enum {
    PC_KEY_W = 1, PC_KEY_A, PC_KEY_S, PC_KEY_D, PC_KEY_SPACE, PC_KEY_SHIFT, PC_KEY_CTRL,
    PC_KEY_R, PC_KEY_M, PC_KEY_H, PC_KEY_Z, PC_KEY_1, PC_KEY_2, PC_KEY_3, PC_KEY_4,
    PC_KEY_5, PC_KEY_6, PC_KEY_ESC, PC_KEY_F1, PC_KEY_E, PC_KEY_F, PC_KEY_G, PC_KEY_C,
    PC_KEY_N, PC_KEY_X, PC_KEY_V, PC_KEY_B, PC_KEY_F12
};

#endif /* PC_H */
