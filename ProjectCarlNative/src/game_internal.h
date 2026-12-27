/* PROJECT CARL - native build. Internal game state shared between game.c and hud.c. */
#ifndef PC_GAME_INTERNAL_H
#define PC_GAME_INTERNAL_H

#include "pc.h"

typedef struct {
    V3 size;      /* full size of the box */
    V3 pos;       /* standing pose position relative to the subject root */
    int parent;   /* parent limb or -1 */
    V3 anchor;    /* joint anchor in the child's local space */
    int locked;   /* 1 = rigid joint */
    float mass;
} CarlPart;

typedef struct {
    V3 a, b;
    float life;
} Tracer;

extern const CarlPart PC_PARTS[PC_LIMBS];

extern V3 g_subject_root;
extern int g_subject_bodies[PC_LIMBS];
extern int g_subject_joints[PC_LIMBS];
extern int g_subject_joint_count;

extern Tracer g_tracers[24];
extern int g_tracer_count;

extern V3 g_static_color[PC_MAX_STATIC];
extern int g_static_count_saved;

extern float g_press_height;
extern int g_press_state;
extern int g_burner_on;
extern V3 g_burner_pos;
extern float g_guillotine_height;
extern int g_guillotine_state;
extern float g_guillotine_hold;
extern int g_winch_limb;
extern float g_winch_ratio;
extern V3 g_winch_rest;
extern int g_winch_enemy;

extern float g_fire_cooldown;
extern float g_demo_timer;
extern int g_headless;

void game_build_world(void);
void game_spawn_enemy(int zombie);
void game_update_enemies(float dt);
void game_draw_world(void);
void game_draw_entities(void);
void game_draw_hud(void);
float game_ground_at(float x, float z, float feet);
V3 game_eye(void);
V3 game_look_dir(void);
Quat qinv(Quat q);

#endif
