/* PROJECT CARL - native build. Rigid bodies, joints and static collision. */
#include "pc.h"

#include <stdlib.h>

#define PC_GRAVITY 22.0f

/* the largest distance a single joint pass may move a body */
#define PC_JOINT_MAX_STEP 0.30f

/* How far a joint may deviate from its rest orientation before it starts to
   push back. The range has to be wide enough for the limb to fold: a rig
   whose joints only bend a few degrees stays a standing mannequin instead of
   collapsing. 1.5 rad is about 86 degrees. */
#define PC_JOINT_FREE_ANGLE 1.5f

Body g_bodies[PC_MAX_BODIES];
int g_body_count = 0;
Aabb g_static[PC_MAX_STATIC];
int g_static_count = 0;
Slope g_slopes[8];
int g_slope_count = 0;
Joint g_joints[512];
int g_joint_count = 0;

/* recycled body slots so repeated spawns never exhaust the pool */
static int g_body_freelist[PC_MAX_BODIES];
static int g_body_freelist_count = 0;

int physics_add_body(V3 pos, float radius, float inv_mass, int limb, int owner, int flags)
{
    int index;
    if (g_body_freelist_count > 0)
        index = g_body_freelist[--g_body_freelist_count];
    else
    {
        if (g_body_count >= PC_MAX_BODIES) return -1;
        index = g_body_count++;
    }
    Body *b = &g_bodies[index];
    memset(b, 0, sizeof(*b));
    b->pos = pos;
    b->rot = qid();
    b->radius = radius;
    b->inv_mass = inv_mass;
    b->limb = limb;
    b->owner = owner;
    b->flags = flags;
    b->active = 1;
    return index;
}

void physics_add_static(V3 min, V3 max)
{
    if (g_static_count >= PC_MAX_STATIC) return;
    Aabb *a = &g_static[g_static_count++];
    a->min = min;
    a->max = max;
    a->active = 1;
}

void physics_add_slope(V3 min, V3 max, int axis, float y0, float y1)
{
    if (g_slope_count >= 8) return;
    Slope *s = &g_slopes[g_slope_count++];
    s->min = min;
    s->max = max;
    s->axis = axis;
    s->y0 = y0;
    s->y1 = y1;
    s->active = 1;
}

void physics_clear(void)
{
    g_body_count = 0;
    g_static_count = 0;
    g_slope_count = 0;
    g_joint_count = 0;
    g_body_freelist_count = 0;
}

void physics_release_joints_of(int owner)
{
    int write = 0;
    for (int i = 0; i < g_joint_count; i++)
    {
        if (g_joints[i].owner == owner) continue;
        g_joints[write++] = g_joints[i];
    }
    g_joint_count = write;
}

void physics_release_owner(int owner)
{
    physics_release_joints_of(owner);
    for (int i = 0; i < g_body_count; i++)
    {
        if (g_bodies[i].owner != owner) continue;
        physics_release_body(i);
    }
}

void physics_release_body(int index)
{
    if (index < 0 || index >= g_body_count) return;
    Body *b = &g_bodies[index];
    if (!b->active) return;
    b->active = 0;
    b->inv_mass = 0.0f;
    b->owner = -1;
    b->limb = -1;

    /* drop every joint that referenced this body */
    for (int i = 0; i < g_joint_count; i++)
    {
        if (g_joints[i].a == index || g_joints[i].b == index) g_joints[i].severed = 1;
    }

    for (int i = 0; i < g_body_freelist_count; i++)
        if (g_body_freelist[i] == index) return;
    if (g_body_freelist_count < PC_MAX_BODIES) g_body_freelist[g_body_freelist_count++] = index;
}

int physics_freelist_count(void)
{
    return g_body_freelist_count;
}

float physics_slope_height(float x, float z, int *hit)
{
    if (hit) *hit = 0;
    for (int i = 0; i < g_slope_count; i++)
    {
        Slope *s = &g_slopes[i];
        if (x < s->min.x || x > s->max.x || z < s->min.z || z > s->max.z) continue;
        float t = (s->axis == 0) ? (x - s->min.x) / (s->max.x - s->min.x)
                                 : (z - s->min.z) / (s->max.z - s->min.z);
        if (hit) *hit = 1;
        return lerpf(s->y0, s->y1, t);
    }
    return 0.0f;
}

/* closest point on an aabb to p */
static V3 aabb_closest(Aabb *a, V3 p)
{
    V3 c;
    c.x = clampf(p.x, a->min.x, a->max.x);
    c.y = clampf(p.y, a->min.y, a->max.y);
    c.z = clampf(p.z, a->min.z, a->max.z);
    return c;
}

int physics_sphere_hit_dir(float radius, V3 pos, V3 *normal, V3 *point, float *depth_out, V3 escape)
{
    int hit_any = 0;
    V3 best_normal = v3(0, 1, 0);
    V3 best_point = pos;
    float best_depth = 1e9f;

    for (int i = 0; i < g_static_count; i++)
    {
        Aabb *a = &g_static[i];
        if (pos.x + radius < a->min.x || pos.x - radius > a->max.x) continue;
        if (pos.y + radius < a->min.y || pos.y - radius > a->max.y) continue;
        if (pos.z + radius < a->min.z || pos.z - radius > a->max.z) continue;

        V3 closest = aabb_closest(a, pos);
        V3 diff = v3sub(pos, closest);
        float dist = v3len(diff);
        float depth;
        V3 n;

        if (dist > 0.0001f)
        {
            if (dist >= radius) continue;
            depth = radius - dist;
            n = v3scale(diff, 1.0f / dist);
        }
        else
        {
            /* The centre is inside the box. Escape through the face the body
               entered by: the nearest face is wrong for thin slabs such as the
               floor, where the body has to leave through the top again. */
            float dxp = pos.x - a->min.x, dxn = a->max.x - pos.x;
            float dyp = pos.y - a->min.y, dyn = a->max.y - pos.y;
            float dzp = pos.z - a->min.z, dzn = a->max.z - pos.z;

            V3 face[6];
            face[0] = v3(-1, 0, 0); face[1] = v3(1, 0, 0);
            face[2] = v3(0, -1, 0); face[3] = v3(0, 1, 0);
            face[4] = v3(0, 0, -1); face[5] = v3(0, 0, 1);
            float dist[6];
            dist[0] = dxp; dist[1] = dxn;
            dist[2] = dyp; dist[3] = dyn;
            dist[4] = dzp; dist[5] = dzn;

            int best = 0;
            float best_score = -1e9f;
            for (int f = 0; f < 6; f++)
            {
                float score = -dist[f];
                if (escape.x != 0.0f || escape.y != 0.0f || escape.z != 0.0f)
                    score = v3dot(face[f], v3norm(escape)) * 100.0f - dist[f];
                if (score > best_score)
                {
                    best_score = score;
                    best = f;
                }
            }
            n = face[best];
            depth = radius + dist[best];
        }

        if (depth < best_depth)
        {
            best_depth = depth;
            best_normal = n;
            best_point = closest;
            hit_any = 1;
        }
    }

    if (hit_any && normal) *normal = best_normal;
    if (hit_any && point) *point = best_point;
    if (hit_any && depth_out) *depth_out = best_depth;
    return hit_any;
}

int physics_sphere_hit(float radius, V3 pos, V3 *normal, V3 *point, float *depth_out)
{
    V3 none = v3(0, 0, 0);
    return physics_sphere_hit_dir(radius, pos, normal, point, depth_out, none);
}

void physics_resolve_player(V3 *pos, float radius, float height)
{
    V3 centers[2];
    centers[0] = v3(pos->x, pos->y + radius + 0.05f, pos->z);
    centers[1] = v3(pos->x, pos->y + height - radius - 0.05f, pos->z);

    for (int i = 0; i < 2; i++)
    {
        for (int iter = 0; iter < 3; iter++)
        {
            V3 normal, point;
            float depth = 0.0f;
            if (!physics_sphere_hit(radius, centers[i], &normal, &point, &depth)) break;
            V3 push = v3scale(normal, fminf(depth, 0.35f));
            pos->x += push.x;
            pos->z += push.z;
            centers[i].x += push.x;
            centers[i].z += push.z;
            if (normal.y < 0.3f) pos->y += push.y * 0.4f;
        }
    }

    /* slopes act as ground */
    int hit = 0;
    float height_at = physics_slope_height(pos->x, pos->z, &hit);
    if (hit && pos->y < height_at)
    {
        pos->y = height_at;
    }
}

#define PC_MAX_SPEED 60.0f
#define PC_MAX_SPIN  40.0f
#define PC_MAX_WORLD 400.0f

static void integrate_body(Body *b, float dt)
{
    if (!(b->flags & BODY_DYNAMIC)) return;
    b->vel.y -= PC_GRAVITY * dt;

    /* hard speed ceiling: one bad frame can never launch a limb into orbit */
    float speed = v3len(b->vel);
    if (speed > PC_MAX_SPEED) b->vel = v3scale(b->vel, PC_MAX_SPEED / speed);

    b->pos = v3add(b->pos, v3scale(b->vel, dt));

    float spin = v3len(b->ang_vel);
    if (spin > PC_MAX_SPIN) b->ang_vel = v3scale(b->ang_vel, PC_MAX_SPIN / spin);
    if (spin > 0.0001f)
    {
        V3 axis = v3scale(b->ang_vel, 1.0f / spin);
        b->rot = qnorm(qmul(qaxis(axis, spin * dt), b->rot));
    }

    /* every body stays inside the laboratory volume */
    b->pos.x = clampf(b->pos.x, -PC_MAX_WORLD, PC_MAX_WORLD);
    b->pos.y = clampf(b->pos.y, -40.0f, PC_MAX_WORLD);
    b->pos.z = clampf(b->pos.z, -PC_MAX_WORLD, PC_MAX_WORLD);
}

/* contact skin: without it a body that settles exactly on the surface fails the
   strict "distance >= radius" test on the next frame and falls through */
#define PC_CONTACT_SKIN 0.02f

static void collide_body(Body *b)
{
    for (int iter = 0; iter < 2; iter++)
    {
        V3 normal, point;
        float pen = 0.0f;
        V3 escape = v3scale(b->vel, -1.0f);
        if (!physics_sphere_hit_dir(b->radius + PC_CONTACT_SKIN, b->pos, &normal, &point, &pen, escape)) break;
        if (pen <= 0.0f) break;

        b->pos = v3add(b->pos, v3scale(normal, pen));

        float vn = v3dot(b->vel, normal);
        if (vn < 0.0f)
        {
            b->vel = v3sub(b->vel, v3scale(normal, vn * 1.15f));
            b->vel = v3scale(b->vel, 0.86f); /* friction */
            b->ang_vel = v3scale(b->ang_vel, 0.8f);
        }
    }

    int hit = 0;
    float ground = physics_slope_height(b->pos.x, b->pos.z, &hit);
    if (hit && b->pos.y - b->radius < ground)
    {
        b->pos.y = ground + b->radius;
        if (b->vel.y < 0.0f) b->vel.y = 0.0f;
    }
}

static void solve_joints(void)
{
    for (int pass = 0; pass < 4; pass++)
    {
        for (int i = 0; i < g_joint_count; i++)
        {
            Joint *j = &g_joints[i];
            if (j->severed) continue;
            if (j->a < 0 || j->a >= g_body_count || j->b < 0 || j->b >= g_body_count) continue;
            Body *a = &g_bodies[j->a];
            Body *b = &g_bodies[j->b];
            if (!a->active || !b->active) continue;

            V3 pa = v3add(a->pos, qrot(a->rot, j->local_a));
            V3 pb = v3add(b->pos, qrot(b->rot, j->local_b));
            V3 err = v3sub(pb, pa);
            float len = v3len(err);
            if (len < 0.0005f) continue;

            float wa = a->inv_mass, wb = b->inv_mass;
            float total = wa + wb;
            if (total < 0.00001f) continue;

            /* Close 65% of the gap per pass. The correction is scaled by the
               inverse masses, so the two bodies together cover exactly that
               65% - clamping the correction itself instead would make the
               convergence quadratic for small errors and leave a visible gap.
               No single pass may move a body more than PC_JOINT_MAX_STEP. */
            V3 correction = v3scale(err, 0.65f / total);
            float move_a = v3len(correction) * wa;
            float move_b = v3len(correction) * wb;
            if (move_a > PC_JOINT_MAX_STEP) correction = v3scale(correction, PC_JOINT_MAX_STEP / move_a);
            if (move_b > PC_JOINT_MAX_STEP) correction = v3scale(correction, PC_JOINT_MAX_STEP / move_b);
            a->pos = v3add(a->pos, v3scale(correction, wa));
            b->pos = v3sub(b->pos, v3scale(correction, wb));

            /* The constraint has to hold in velocity space as well. Without this
               the positional pull is invisible to the integrator, so a stretched
               rig keeps the separating speed and releases it as a jolt the
               moment the limb is severed. Only a separating speed is removed,
               so the joint still folds freely under gravity. */
            V3 dir = v3scale(err, 1.0f / len);
            float sep = v3dot(v3sub(b->vel, a->vel), dir);
            if (sep > 0.0f)
            {
                V3 dv = v3scale(dir, sep / total);
                a->vel = v3add(a->vel, v3scale(dv, wa));
                b->vel = v3sub(b->vel, v3scale(dv, wb));
            }

            /* Rotate the child so its anchor points at the parent's anchor.
               A pure translation can only slide a limb along the constraint;
               it can never fold it, so a rig whose joints cannot rotate stays
               a standing mannequin instead of collapsing under gravity. */
            V3 arm = v3sub(pb, b->pos);
            V3 want = v3sub(pa, b->pos);
            float arm_len = v3len(arm);
            float want_len = v3len(want);
            if (arm_len > 0.0001f && want_len > 0.0001f)
            {
                V3 cur_dir = v3scale(arm, 1.0f / arm_len);
                V3 want_dir = v3scale(want, 1.0f / want_len);
                float cos_a = clampf(v3dot(cur_dir, want_dir), -1.0f, 1.0f);
                V3 axis = v3cross(cur_dir, want_dir);
                float axis_len = v3len(axis);
                if (axis_len > 0.0001f && cos_a < 0.99999f)
                {
                    axis = v3scale(axis, 1.0f / axis_len);
                    float ang = atan2f(axis_len, cos_a);
                    /* the lighter body does most of the rotating */
                    float share = wb / total;
                    Quat turn = qaxis(axis, ang * share);
                    b->rot = qnorm(qmul(turn, b->rot));
                }
            }

            /* soft angular limit: keep the child close to its rest orientation */
            if (b->inv_mass > 0.0f)
            {
                Quat desired = qnorm(qmul(a->rot, j->rest_rel));
                /* the inverse of a unit quaternion is its conjugate: only the
                   vector part changes sign. Negating w as well would yield the
                   negated quaternion, which is a different rotation entirely
                   and made the angular limit push the limb the wrong way. */
                Quat inverse_b = qnorm(b->rot);
                inverse_b.x = -inverse_b.x;
                inverse_b.y = -inverse_b.y;
                inverse_b.z = -inverse_b.z;
                Quat delta = qnorm(qmul(desired, inverse_b));
                float dot = delta.w;
                if (dot < 0.0f)
                {
                    delta.w = -delta.w;
                    delta.x = -delta.x;
                    delta.y = -delta.y;
                    delta.z = -delta.z;
                    dot = -dot;
                }
                float angle = 2.0f * acosf(clampf(dot, -1.0f, 1.0f));

                /* A joint is free inside its range and only pushes back past
                   the limit. Pulling the limb towards the rest orientation at
                   all times turns the rig into a stiff mannequin that stands
                   up under its own weight instead of collapsing. */
                float excess = angle - PC_JOINT_FREE_ANGLE;
                if (excess > 0.02f)
                {
                    V3 axis = v3(delta.x, delta.y, delta.z);
                    float l = v3len(axis);
                    if (l > 0.0001f)
                    {
                        axis = v3scale(axis, 1.0f / l);
                        float limit = fminf(excess, 0.55f);
                        b->rot = qnorm(qmul(qaxis(axis, limit * 0.35f), b->rot));
                    }
                }
            }
        }
    }
}

void physics_step(float dt)
{
    for (int i = 0; i < g_body_count; i++)
    {
        if (!g_bodies[i].active) continue;
        integrate_body(&g_bodies[i], dt);
    }

    /* joints and contacts alternate: a joint that pulls a limb into the floor
       must not be able to win over the contact resolution */
    for (int iteration = 0; iteration < 3; iteration++)
    {
        solve_joints();
        for (int i = 0; i < g_body_count; i++)
        {
            if (!g_bodies[i].active) continue;
            collide_body(&g_bodies[i]);
        }
    }
}

static int ray_aabb(V3 origin, V3 dir, Aabb *a, float max_dist, float *out_t)
{
    float tmin = 0.0f, tmax = max_dist;
    float o[3] = { origin.x, origin.y, origin.z };
    float d[3] = { dir.x, dir.y, dir.z };
    float lo[3] = { a->min.x, a->min.y, a->min.z };
    float hi[3] = { a->max.x, a->max.y, a->max.z };

    for (int i = 0; i < 3; i++)
    {
        if (fabsf(d[i]) < 0.000001f)
        {
            if (o[i] < lo[i] || o[i] > hi[i]) return 0;
            continue;
        }
        float inv = 1.0f / d[i];
        float t1 = (lo[i] - o[i]) * inv;
        float t2 = (hi[i] - o[i]) * inv;
        if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        if (tmin > tmax) return 0;
    }
    if (tmin < 0.0f) return 0;
    *out_t = tmin;
    return 1;
}

int physics_raycast(V3 origin, V3 dir, float max_dist, int owner_filter, int *body_hit, float *body_t,
                     V3 *body_point, V3 *body_normal)
{
    float best_t = max_dist;
    int best_body = -1;
    V3 best_point = v3(0, 0, 0);
    V3 best_normal = v3(0, 1, 0);

    for (int i = 0; i < g_static_count; i++)
    {
        float t;
        if (!ray_aabb(origin, dir, &g_static[i], best_t, &t)) continue;
        best_t = t;
        best_body = -1;
        best_point = v3add(origin, v3scale(dir, t));
        best_normal = v3norm(v3sub(best_point, v3(
            (best_point.x < g_static[i].min.x) ? g_static[i].min.x :
            (best_point.x > g_static[i].max.x) ? g_static[i].max.x : best_point.x,
            (best_point.y < g_static[i].min.y) ? g_static[i].min.y :
            (best_point.y > g_static[i].max.y) ? g_static[i].max.y : best_point.y,
            (best_point.z < g_static[i].min.z) ? g_static[i].min.z :
            (best_point.z > g_static[i].max.z) ? g_static[i].max.z : best_point.z)));
    }

    for (int i = 0; i < g_body_count; i++)
    {
        Body *b = &g_bodies[i];
        if (!b->active) continue;
        if (owner_filter >= 0 && b->owner != owner_filter) continue;

        V3 oc = v3sub(origin, b->pos);
        float bq = v3dot(oc, dir);
        float c = v3dot(oc, oc) - b->radius * b->radius;
        if (c > 0.0f && bq > 0.0f) continue;
        float disc = bq * bq - c;
        if (disc < 0.0f) continue;
        float t = -bq - sqrtf(disc);
        if (t < 0.0f) t = 0.0f;
        if (t >= best_t) continue;

        best_t = t;
        best_body = i;
        best_point = v3add(origin, v3scale(dir, t));
        best_normal = v3norm(v3sub(best_point, b->pos));
    }

    if (body_hit) *body_hit = best_body;
    if (body_t) *body_t = best_t;
    if (body_point) *body_point = best_point;
    if (body_normal) *body_normal = best_normal;
    return best_body >= 0;
}
