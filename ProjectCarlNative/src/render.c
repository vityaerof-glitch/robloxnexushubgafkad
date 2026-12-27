/* PROJECT CARL - native build. Software rasterizer, primitives and bitmap text. */
#include "pc.h"
#include "font_data.h"

#include <stdlib.h>

/* ------------------------------------------------------------------- math */

V3 v3(float x, float y, float z) { V3 r; r.x = x; r.y = y; r.z = z; return r; }
V3 v3add(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
V3 v3sub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
V3 v3mul(V3 a, V3 b) { return v3(a.x * b.x, a.y * b.y, a.z * b.z); }
V3 v3scale(V3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
float v3dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 v3cross(V3 a, V3 b)
{
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
float v3len(V3 a) { return sqrtf(v3dot(a, a)); }
V3 v3norm(V3 a)
{
    float l = v3len(a);
    if (l < 0.00001f) return v3(0, 0, 0);
    return v3scale(a, 1.0f / l);
}
V3 v3lerp(V3 a, V3 b, float t) { return v3add(a, v3scale(v3sub(b, a), t)); }
int v3equal(V3 a, V3 b)
{
    return fabsf(a.x - b.x) < 0.0005f && fabsf(a.y - b.y) < 0.0005f && fabsf(a.z - b.z) < 0.0005f;
}

Quat qid(void) { Quat q; q.w = 1; q.x = q.y = q.z = 0; return q; }

Quat qmul(Quat a, Quat b)
{
    Quat r;
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    r.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y;
    r.y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x;
    r.z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w;
    return r;
}

Quat qaxis(V3 axis, float angle)
{
    V3 n = v3norm(axis);
    float s = sinf(angle * 0.5f);
    Quat q; q.w = cosf(angle * 0.5f); q.x = n.x * s; q.y = n.y * s; q.z = n.z * s;
    return q;
}

Quat qnorm(Quat q)
{
    float l = sqrtf(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
    if (l < 0.00001f) return qid();
    q.w /= l; q.x /= l; q.y /= l; q.z /= l;
    return q;
}

V3 qrot(Quat q, V3 v)
{
    V3 u = v3(q.x, q.y, q.z);
    V3 t = v3scale(v3cross(u, v), 2.0f);
    return v3add(v3add(v, v3scale(t, q.w)), v3cross(u, t));
}

Quat qslerp(Quat a, Quat b, float t)
{
    float d = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z;
    if (d < 0) { b.w = -b.w; b.x = -b.x; b.y = -b.y; b.z = -b.z; d = -d; }
    if (d > 0.9995f)
    {
        Quat r;
        r.w = a.w + (b.w - a.w) * t; r.x = a.x + (b.x - a.x) * t;
        r.y = a.y + (b.y - a.y) * t; r.z = a.z + (b.z - a.z) * t;
        return qnorm(r);
    }
    float theta = acosf(d), s = sinf(theta);
    float wa = sinf((1 - t) * theta) / s, wb = sinf(t * theta) / s;
    Quat r;
    r.w = a.w * wa + b.w * wb; r.x = a.x * wa + b.x * wb;
    r.y = a.y * wa + b.y * wb; r.z = a.z * wa + b.z * wb;
    return qnorm(r);
}

M4 m4ident(void)
{
    M4 m; memset(&m, 0, sizeof(m));
    m.m[0] = m.m[5] = m.m[10] = m.m[15] = 1.0f;
    return m;
}

M4 m4mul(M4 a, M4 b)
{
    M4 r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
        {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a.m[i * 4 + k] * b.m[k * 4 + j];
            r.m[i * 4 + j] = s;
        }
    return r;
}

M4 m4lookat(V3 eye, V3 target, V3 up)
{
    V3 f = v3norm(v3sub(target, eye));
    V3 s = v3norm(v3cross(f, up));
    V3 u = v3cross(s, f);
    M4 m = m4ident();
    m.m[0] = s.x;  m.m[1] = s.y;  m.m[2] = s.z;   m.m[3] = -v3dot(s, eye);
    m.m[4] = u.x;  m.m[5] = u.y;  m.m[6] = u.z;   m.m[7] = -v3dot(u, eye);
    m.m[8] = -f.x; m.m[9] = -f.y; m.m[10] = -f.z; m.m[11] = v3dot(f, eye);
    m.m[12] = 0.0f; m.m[13] = 0.0f; m.m[14] = 0.0f; m.m[15] = 1.0f;
    return m;
}

M4 m4perspective(float fovy, float aspect, float znear, float zfar)
{
    M4 m; memset(&m, 0, sizeof(m));
    float f = 1.0f / tanf(fovy * 0.5f);
    m.m[0] = f / aspect;
    m.m[5] = f;
    m.m[10] = (zfar + znear) / (znear - zfar);
    m.m[11] = (2.0f * zfar * znear) / (znear - zfar);
    m.m[14] = -1.0f;
    return m;
}

V3 m4apply(M4 m, V3 v)
{
    V3 r;
    r.x = m.m[0] * v.x + m.m[1] * v.y + m.m[2] * v.z + m.m[3];
    r.y = m.m[4] * v.x + m.m[5] * v.y + m.m[6] * v.z + m.m[7];
    r.z = m.m[8] * v.x + m.m[9] * v.y + m.m[10] * v.z + m.m[11];
    return r;
}

float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
float lerpf(float a, float b, float t) { return a + (b - a) * t; }
float randf(void) { return (float)rand() / (float)RAND_MAX; }
float randrange(float a, float b) { return a + (b - a) * randf(); }
int randi(int n) { if (n <= 0) return 0; return rand() % n; }

/* --------------------------------------------------------------- renderer */

int render_init(Renderer *r, int w, int h)
{
    r->w = w; r->h = h;
    r->color = (unsigned char *)malloc((size_t)w * h * 3);
    r->depth = (float *)malloc((size_t)w * h * sizeof(float));
    if (!r->color || !r->depth) return 0;
    r->fog_color = v3(0.09f, 0.11f, 0.14f);
    r->fog_start = 18.0f;
    r->fog_end = 70.0f;
    r->light_dir = v3norm(v3(0.45f, 0.82f, 0.35f));
    r->ambient = v3(0.30f, 0.32f, 0.36f);
    return 1;
}

void render_free(Renderer *r)
{
    free(r->color); free(r->depth);
    r->color = NULL; r->depth = NULL;
}

static void put_pixel(Renderer *r, int x, int y, V3 color, float alpha)
{
    if (x < 0 || y < 0 || x >= r->w || y >= r->h) return;
    size_t idx = (size_t)y * r->w + x;
    unsigned char *p = r->color + idx * 3;
    if (alpha >= 0.999f)
    {
        p[0] = (unsigned char)(clampf(color.x, 0, 1) * 255.0f);
        p[1] = (unsigned char)(clampf(color.y, 0, 1) * 255.0f);
        p[2] = (unsigned char)(clampf(color.z, 0, 1) * 255.0f);
    }
    else
    {
        p[0] = (unsigned char)(clampf(p[0] * (1 - alpha) + color.x * 255.0f * alpha, 0, 255));
        p[1] = (unsigned char)(clampf(p[1] * (1 - alpha) + color.y * 255.0f * alpha, 0, 255));
        p[2] = (unsigned char)(clampf(p[2] * (1 - alpha) + color.z * 255.0f * alpha, 0, 255));
    }
}

void render_clear(Renderer *r, V3 top, V3 bottom)
{
    for (int y = 0; y < r->h; y++)
    {
        float t = (float)y / (float)(r->h > 1 ? r->h - 1 : 1);
        V3 c = v3lerp(top, bottom, t);
        unsigned char *row = r->color + (size_t)y * r->w * 3;
        for (int x = 0; x < r->w; x++)
        {
            row[x * 3 + 0] = (unsigned char)(clampf(c.x, 0, 1) * 255.0f);
            row[x * 3 + 1] = (unsigned char)(clampf(c.y, 0, 1) * 255.0f);
            row[x * 3 + 2] = (unsigned char)(clampf(c.z, 0, 1) * 255.0f);
        }
    }
    for (int i = 0; i < r->w * r->h; i++) r->depth[i] = 1e30f;
}

void render_begin(Renderer *r, V3 eye, V3 target, float fovy)
{
    float aspect = (float)r->w / (float)r->h;
    r->eye = eye;
    r->view = m4lookat(eye, target, v3(0, 1, 0));
    r->proj = m4perspective(fovy, aspect, 0.05f, 220.0f);
}

typedef struct {
    V3 pos;
    float inv_w;
    float sx, sy, depth;
} ClipVert;

static void project(Renderer *r, V3 view_pos, ClipVert *out)
{
    float x = view_pos.x, y = view_pos.y, z = view_pos.z;
    const float *m = r->proj.m;
    /* the matrices are stored row major (m[row * 4 + col]), so the rows of the
       projection matrix are picked out exactly like m4apply does */
    float cx = m[0] * x + m[1] * y + m[2] * z + m[3];
    float cy = m[4] * x + m[5] * y + m[6] * z + m[7];
    float cz = m[8] * x + m[9] * y + m[10] * z + m[11];
    float cw = m[12] * x + m[13] * y + m[14] * z + m[15];
    if (cw < 0.0001f) cw = 0.0001f;
    out->pos = view_pos;
    out->inv_w = 1.0f / cw;
    out->sx = (cx * out->inv_w * 0.5f + 0.5f) * r->w;
    out->sy = (1.0f - (cy * out->inv_w * 0.5f + 0.5f)) * r->h;
    out->depth = cz * out->inv_w;
}

static V3 shade(Renderer *r, V3 normal, V3 base, float dist)
{
    float ndl = v3dot(normal, r->light_dir);
    if (ndl < 0) ndl = -ndl * 0.35f; /* cheap wrap light for readability */
    float diff = 0.25f + 0.75f * ndl;

    V3 view_dir = v3norm(v3sub(r->eye, base));
    V3 halfv = v3norm(v3add(r->light_dir, view_dir));
    float spec = powf(clampf(v3dot(normal, halfv), 0, 1), 24.0f) * 0.18f;

    float fog = clampf((dist - r->fog_start) / (r->fog_end - r->fog_start), 0.0f, 1.0f);
    V3 lit = v3(base.x * (diff + r->ambient.x) + spec,
                base.y * (diff + r->ambient.y) + spec,
                base.z * (diff + r->ambient.z) + spec);
    return v3lerp(lit, r->fog_color, fog * 0.92f);
}

static void raster_triangle(Renderer *r, ClipVert a, ClipVert b, ClipVert c, V3 normal, V3 color, float alpha)
{
    float area = (b.sx - a.sx) * (c.sy - a.sy) - (c.sx - a.sx) * (b.sy - a.sy);
    if (area >= -0.0001f) return; /* backface */

    int min_x = (int)floorf(fminf(a.sx, fminf(b.sx, c.sx)));
    int max_x = (int)ceilf(fmaxf(a.sx, fmaxf(b.sx, c.sx)));
    int min_y = (int)floorf(fminf(a.sy, fminf(b.sy, c.sy)));
    int max_y = (int)ceilf(fmaxf(a.sy, fmaxf(b.sy, c.sy)));
    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x > r->w - 1) max_x = r->w - 1;
    if (max_y > r->h - 1) max_y = r->h - 1;
    if (min_x > max_x || min_y > max_y) return;

    float dist = (v3len(a.pos) + v3len(b.pos) + v3len(c.pos)) / 3.0f;
    V3 lit = shade(r, normal, color, dist);

    float inv_area = 1.0f / area;
    for (int y = min_y; y <= max_y; y++)
    {
        for (int x = min_x; x <= max_x; x++)
        {
            float px = x + 0.5f, py = y + 0.5f;
            float w0 = ((c.sx - b.sx) * (py - b.sy) - (c.sy - b.sy) * (px - b.sx)) * inv_area;
            float w1 = ((a.sx - c.sx) * (py - c.sy) - (a.sy - c.sy) * (px - c.sx)) * inv_area;
            float w2 = 1.0f - w0 - w1;
            if (w0 < 0 || w1 < 0 || w2 < 0) continue;
            float depth = a.depth * w0 + b.depth * w1 + c.depth * w2;
            size_t idx = (size_t)y * r->w + x;
            if (depth >= r->depth[idx]) continue;
            r->depth[idx] = depth;
            put_pixel(r, x, y, lit, alpha);
        }
    }
}

static void push_tri(Renderer *r, V3 a, V3 b, V3 c, V3 normal, V3 color, float alpha)
{
    /* clip against the near plane in view space */
    const float near_z = -0.06f;
    V3 vp[3];
    vp[0] = m4apply(r->view, a);
    vp[1] = m4apply(r->view, b);
    vp[2] = m4apply(r->view, c);

    int inside[3];
    int count = 0;
    for (int i = 0; i < 3; i++)
    {
        inside[i] = vp[i].z <= near_z;
        if (inside[i]) count++;
    }

    if (count == 3)
    {
        ClipVert cv[3];
        project(r, vp[0], &cv[0]);
        project(r, vp[1], &cv[1]);
        project(r, vp[2], &cv[2]);
        raster_triangle(r, cv[0], cv[1], cv[2], normal, color, alpha);
        return;
    }
    if (count == 0) return;

    V3 clipped[4];
    int n = 0;
    for (int i = 0; i < 3; i++)
    {
        int j = (i + 1) % 3;
        if (inside[i]) clipped[n++] = vp[i];
        if (inside[i] != inside[j])
        {
            float t = (near_z - vp[i].z) / (vp[j].z - vp[i].z);
            clipped[n++] = v3lerp(vp[i], vp[j], t);
        }
    }
    if (n < 3) return;

    ClipVert cv[4];
    for (int i = 0; i < n; i++) project(r, clipped[i], &cv[i]);
    raster_triangle(r, cv[0], cv[1], cv[2], normal, color, alpha);
    if (n == 4) raster_triangle(r, cv[0], cv[2], cv[3], normal, color, alpha);
}

void render_box(Renderer *r, V3 center, V3 half, Quat rot, V3 color)
{
    V3 ax = qrot(rot, v3(half.x, 0, 0));
    V3 ay = qrot(rot, v3(0, half.y, 0));
    V3 az = qrot(rot, v3(0, 0, half.z));

    V3 corner[8];
    for (int i = 0; i < 8; i++)
    {
        float ox = (i & 1) ? 1.0f : -1.0f;
        float oy = (i & 2) ? 1.0f : -1.0f;
        float oz = (i & 4) ? 1.0f : -1.0f;
        corner[i] = v3add(center, v3add(v3add(v3scale(ax, ox), v3scale(ay, oy)), v3scale(az, oz)));
    }

    static const int faces[6][4] = {
        { 4, 5, 7, 6 }, /* +Z */
        { 0, 2, 3, 1 }, /* -Z */
        { 1, 3, 7, 5 }, /* +X */
        { 0, 4, 6, 2 }, /* -X */
        { 2, 6, 7, 3 }, /* +Y */
        { 0, 1, 5, 4 }  /* -Y */
    };
    static const float normals[6][3] = {
        { 0, 0, 1 }, { 0, 0, -1 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }
    };

    for (int f = 0; f < 6; f++)
    {
        V3 n = qrot(rot, v3(normals[f][0], normals[f][1], normals[f][2]));
        int i0 = faces[f][0], i1 = faces[f][1], i2 = faces[f][2], i3 = faces[f][3];
        push_tri(r, corner[i0], corner[i1], corner[i2], n, color, 1.0f);
        push_tri(r, corner[i0], corner[i2], corner[i3], n, color, 1.0f);
    }
}

void render_sphere(Renderer *r, V3 center, float radius, V3 color)
{
    const int seg = 12, rings = 7;
    for (int y = 0; y < rings; y++)
    {
        float t0 = (float)y / rings, t1 = (float)(y + 1) / rings;
        float p0 = t0 * 3.14159f, p1 = t1 * 3.14159f;
        for (int x = 0; x < seg; x++)
        {
            float s0 = (float)x / seg * 6.28318f, s1 = (float)(x + 1) / seg * 6.28318f;
            V3 v00 = v3(sinf(p0) * cosf(s0), cosf(p0), sinf(p0) * sinf(s0));
            V3 v01 = v3(sinf(p0) * cosf(s1), cosf(p0), sinf(p0) * sinf(s1));
            V3 v10 = v3(sinf(p1) * cosf(s0), cosf(p1), sinf(p1) * sinf(s0));
            V3 v11 = v3(sinf(p1) * cosf(s1), cosf(p1), sinf(p1) * sinf(s1));
            V3 a = v3add(center, v3scale(v00, radius));
            V3 b = v3add(center, v3scale(v01, radius));
            V3 c = v3add(center, v3scale(v10, radius));
            V3 d = v3add(center, v3scale(v11, radius));
            V3 n = v3norm(v3add(v3add(v00, v01), v3add(v10, v11)));
            push_tri(r, a, c, d, n, color, 1.0f);
            push_tri(r, a, d, b, n, color, 1.0f);
        }
    }
}

void render_quad(Renderer *r, V3 center, V3 right, V3 up, float w, float h, V3 color, float alpha)
{
    V3 hr = v3scale(right, w * 0.5f);
    V3 hu = v3scale(up, h * 0.5f);
    V3 p0 = v3sub(v3sub(center, hr), hu);
    V3 p1 = v3sub(v3add(center, hr), hu);
    V3 p2 = v3add(v3add(center, hr), hu);
    V3 p3 = v3add(v3sub(center, hr), hu);
    V3 n = v3norm(v3cross(right, up));
    push_tri(r, p0, p1, p2, n, color, alpha);
    push_tri(r, p0, p2, p3, n, color, alpha);
}

void render_particle(Renderer *r, V3 pos, float size, V3 color, float alpha)
{
    V3 to_cam = v3norm(v3sub(r->eye, pos));
    V3 right = v3norm(v3cross(v3(0, 1, 0), to_cam));
    if (v3len(right) < 0.001f) right = v3(1, 0, 0);
    V3 up = v3cross(to_cam, right);
    render_quad(r, pos, right, up, size, size, color, alpha);
}

void render_line3d(Renderer *r, V3 a, V3 b, V3 color)
{
    V3 dir = v3sub(b, a);
    float len = v3len(dir);
    if (len < 0.001f) return;
    V3 f = v3scale(dir, 1.0f / len);
    V3 up = fabsf(f.y) > 0.9f ? v3(1, 0, 0) : v3(0, 1, 0);
    V3 right = v3norm(v3cross(f, up));
    V3 realup = v3cross(right, f);
    float w = 0.02f;
    V3 hu = v3scale(realup, w * 0.5f);
    V3 p0 = v3sub(a, hu), p1 = v3add(a, hu), p2 = v3add(b, hu), p3 = v3sub(b, hu);
    V3 n = v3norm(v3cross(right, realup));
    push_tri(r, p0, p1, p2, n, color, 1.0f);
    push_tri(r, p0, p2, p3, n, color, 1.0f);
}

/* ------------------------------------------------------------------- text */

static const PCGlyph *glyph_for(char c)
{
    int code = (int)(unsigned char)c;
    if (code < PC_FONT_FIRST || code > PC_FONT_LAST) return &PC_FONT[0];
    return &PC_FONT[code - PC_FONT_FIRST];
}

int render_text_width(const char *text, int scale)
{
    int w = 0;
    for (const char *p = text; *p; p++)
    {
        const PCGlyph *g = glyph_for(*p);
        w += (g->w + 2) * scale;
    }
    return w;
}

void render_text(Renderer *r, int x, int y, const char *text, V3 color, int scale)
{
    int cx = x;
    for (const char *p = text; *p; p++)
    {
        const PCGlyph *g = glyph_for(*p);
        for (int row = 0; row < g->h; row++)
        {
            unsigned short bits = g->rows[row];
            for (int col = 0; col < g->w; col++)
            {
                if (!(bits & (1u << col))) continue;
                for (int sy = 0; sy < scale; sy++)
                    for (int sx = 0; sx < scale; sx++)
                        put_pixel(r, cx + col * scale + sx, y + row * scale + sy, color, 1.0f);
            }
        }
        cx += (g->w + 2) * scale;
    }
}

void render_text_shadow(Renderer *r, int x, int y, const char *text, V3 color, int scale)
{
    render_text(r, x + scale, y + scale, text, v3(0.02f, 0.02f, 0.03f), scale);
    render_text(r, x, y, text, color, scale);
}

void render_rect(Renderer *r, int x, int y, int w, int h, V3 color, float alpha)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            put_pixel(r, x + i, y + j, color, alpha);
}

void render_panel(Renderer *r, int x, int y, int w, int h, float alpha)
{
    render_rect(r, x, y, w, h, v3(0.04f, 0.06f, 0.09f), alpha);
    render_rect(r, x, y, w, 1, v3(0.16f, 0.52f, 0.66f), alpha);
    render_rect(r, x, y + h - 1, w, 1, v3(0.10f, 0.20f, 0.26f), alpha);
    render_rect(r, x, y, 1, h, v3(0.10f, 0.20f, 0.26f), alpha);
    render_rect(r, x + w - 1, y, 1, h, v3(0.10f, 0.20f, 0.26f), alpha);
}

void render_bar(Renderer *r, int x, int y, int w, int h, float value, V3 color)
{
    render_rect(r, x, y, w, h, v3(0.12f, 0.14f, 0.18f), 1.0f);
    int fill = (int)(w * clampf(value, 0, 1));
    if (fill > 0) render_rect(r, x, y, fill, h, color, 1.0f);
}
