/* m723: interpolation, angles, stick input, sound position and heap helpers. */
#define MATH_CPLUSPLUS_INLINE /* sqrtf as the C++ files of the original have it */
#include "REL/m723dll.h"

extern f32 lbl_1_bss_40;

f32 fn_1_1D90(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}

f32 fn_1_1DF4(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * ((cur + 1) * cur >> 1) / ((max + 1) * max >> 1);
}

f32 fn_1_1E70(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * (cur * (max * 2 - cur + 1) >> 1) / ((max + 1) * max >> 1);
}

/* Quadratic bezier through p0, p1, p2 at t. */
f32 fn_1_1EF4(f32 p0, f32 p1, f32 p2, f32 t)
{
    return p2 * (t * t) + (p0 * ((1.0f - t) * (1.0f - t)) + p1 * (2.0f * (1.0f - t) * t));
}

/* Integrate one step of a falling velocity: returns the new position. */
f32 fn_1_1F58(f32 pos, f32 *vel)
{
    f32 old = *vel;

    *vel = *vel - lbl_1_bss_40;
    old = 0.5f * (old + *vel);
    return pos + old;
}

/* Linear interpolation of two vectors by cur/max. */
void fn_1_1FAC(Vec *out, const Vec *a, const Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_1D90(a->x, b->x, cur, max);
    v.y = fn_1_1D90(a->y, b->y, cur, max);
    v.z = fn_1_1D90(a->z, b->z, cur, max);
    *out = v;
}

/* Ease-in interpolation of two vectors. */
void fn_1_21C8(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_1DF4(a->x, b->x, cur, max);
    v.y = fn_1_1DF4(a->y, b->y, cur, max);
    v.z = fn_1_1DF4(a->z, b->z, cur, max);
    *out = v;
}

/* Ease-out interpolation of two vectors. */
void fn_1_242C(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_1E70(a->x, b->x, cur, max);
    v.y = fn_1_1E70(a->y, b->y, cur, max);
    v.z = fn_1_1E70(a->z, b->z, cur, max);
    *out = v;
}

/* Quadratic bezier of three vectors. */
void fn_1_26A8(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t)
{
    Vec v;

    v.x = fn_1_1EF4(p0->x, p1->x, p2->x, t);
    v.y = fn_1_1EF4(p0->y, p1->y, p2->y, t);
    v.z = fn_1_1EF4(p0->z, p1->z, p2->z, t);
    *out = v;
}

/* Normalize the XZ part of a vector into out (y = 0). */
void fn_1_291C(Vec *in, Vec *out)
{
    f32 mag = sqrtf(in->x * in->x + in->z * in->z);

    if (mag == 0.0f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    } else {
        f32 inv = 1.0f / mag;

        out->x = in->x * inv;
        out->y = 0.0f;
        out->z = in->z * inv;
    }
}

/* Wrap an angle into [0, 360). */
void fn_1_2ACC(f32 *angle)
{
    do {
        if (*angle < 0.0f) {
            *angle += 360.0f;
        } else if (*angle >= 360.0f) {
            *angle -= 360.0f;
        }
    } while (*angle < 0.0f || *angle >= 360.0f);
}

/* Wrap each component of a rotation vector into [0, 360). */
void fn_1_2B6C(Vec *rot)
{
    do {
        if (rot->x < 0.0f) {
            rot->x += 360.0f;
        } else if (rot->x >= 360.0f) {
            rot->x -= 360.0f;
        }
    } while (rot->x < 0.0f || rot->x >= 360.0f);
    do {
        if (rot->y < 0.0f) {
            rot->y += 360.0f;
        } else if (rot->y >= 360.0f) {
            rot->y -= 360.0f;
        }
    } while (rot->y < 0.0f || rot->y >= 360.0f);
    do {
        if (rot->z < 0.0f) {
            rot->z += 360.0f;
        } else if (rot->z >= 360.0f) {
            rot->z -= 360.0f;
        }
    } while (rot->z < 0.0f || rot->z >= 360.0f);
}

f32 fn_1_2D44(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

static inline f32 M723VecLen2D(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

void fn_1_2E78(f32 *x, f32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M723VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

void fn_1_3020(s32 *x, s32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M723VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

void fn_1_3270(f32 *x, f32 *y, f32 max, f32 scale)
{
    f32 vx;
    f32 vy;
    f32 lim;
    f32 mag;

    vy = *y;
    vx = *x;
    lim = mag = fn_1_2D44(vx, vy);
    if (lim != 0.0f) {
        if (lim > max) {
            lim = max;
        }
        scale = scale * (lim / max);
        *x = scale * (*x / mag);
        *y = scale * (*y / mag);
    }
}

/* Transform the XZ direction at `pos` into camera space (used for stereo panning). */
void fn_1_344C(Vec *pos, s32 cam)
{
    Vec n = { 0.0f, 0.0f, 0.0f };
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec v;
    Mtx mtx;
    f32 mag;

    n.x = pos->x;
    n.z = pos->z;
    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(&camTarget, &camPos, &dir);
    fn_1_291C(&dir, &v);
    mag = PSVECMag(&dir);
    camTarget.x = camPos.x - mag * v.x;
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pos->x = n.x;
    pos->y = n.y;
    pos->z = n.z;
}

/* Play sound `seId` panned by where `pos` is relative to camera `cam`; pan is clamped to [minPan, maxPan]. */
void fn_1_36E4(s32 seId, Vec *pos, s32 vol, f32 minPan, f32 maxPan, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;
    f32 pan;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    fn_1_291C(&dir, &n);
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pan = 127.0f * (1.0f + n.x) / 2.0f;
    if (pan < minPan) {
        pan = minPan;
    } else if (pan > maxPan) {
        pan = maxPan;
    }
    HuAudFXPlayVolPan(seId, vol, pan);
}

/* Set the base colour of every material of a model (0..1 per channel). */
void fn_1_39B8(s16 mdl, f32 r, f32 g, f32 b)
{
    HU3DMODEL *model = &Hu3DData[mdl];
    HSF_DATA *hsf = model->hsf;
    HSF_MATERIAL *mat = hsf->material;
    s16 i;

    for (i = 0; i < hsf->materialNum; i++, mat++) {
        mat->color[0] = 255.0f * r;
        mat->color[1] = 255.0f * g;
        mat->color[2] = 255.0f * b;
    }
}

void *fn_1_3A84(s32 size)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
}

void *fn_1_3AB4(u32 size)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
}

void fn_1_3AE4(void *ptr)
{
    HuMemDirectFree(ptr);
}

void fn_1_3B0C(void *ptr)
{
    HuMemDirectFree(ptr);
}

f32 lbl_1_data_F8 = 980.665f;

#pragma cplusplus on
f32 lbl_1_bss_40 = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_F8);
#pragma cplusplus reset
