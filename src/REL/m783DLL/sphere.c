#define MATH_CPLUSPLUS_INLINE
#include "dolphin.h"
#include "math.h"

/* Version strings; each was its own source file in the original. */
const char SphereRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: sphere.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";

/* Sphere/vector collision helpers (PSVEC based). */

/* Sphere: center and radius. */
typedef struct M783Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M783SPHERE2;

s32 fn_1_26360(M783SPHERE2 *a, M783SPHERE2 *b);
s32 fn_1_26408(Vec *a, Vec *b, f32 bias, f32 k);
s32 fn_1_265D8(f32 *tOut, Vec *a0, M783SPHERE2 *a1, Vec *b0, M783SPHERE2 *b1);


/* True when the two spheres overlap. */
s32 fn_1_26360(M783SPHERE2 *a, M783SPHERE2 *b)
{
    Vec d;
    f32 sum;
    f32 rb;
    f32 ra;
    f32 dist;

    PSVECSubtract(&a->pos, &b->pos, &d);
    rb = b->radius;
    ra = a->radius;
    sum = ra + rb;
    dist = PSVECMag(&d);
    return dist < sum;
}

/* Pushes two overlapping spheres apart along their center line. `w` is the share of the push taken by a (b takes 1 - w),
 * `k` scales the overlap. Returns 1 when they overlapped. */
s32 fn_1_26408(Vec *a, Vec *b, f32 bias, f32 k)
{
    Vec dir;
    Vec tmp;
    f32 dist;
    f32 sumR;
    f32 w;
    f32 w2;
    f32 rb = ((f32 *)b)[3];
    f32 ra = ((f32 *)a)[3];
    f32 mag;
    Vec *pa;
    Vec *pb;
    Vec *ta;
    Vec *tb;

    sumR = ra + rb;
    PSVECSubtract(b, a, &dir);
    mag = PSVECMag(&dir);
    dist = mag;
    if (dist >= sumR) {
        return 0;
    }
    w = bias;
    w2 = 1.0f - bias;
    if (dist < 0.0000001f) {
        dir.x = 1.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
        dist = 1.0f;
    }
    PSVECScale(&dir, &dir, k * (sumR - dist) / dist);
    PSVECScale(&dir, &tmp, -w);
    ta = &tmp;
    pa = ta;
    PSVECAdd(pa, a, a);
    PSVECScale(&dir, &tmp, w2);
    tb = &tmp;
    pb = tb;
    PSVECAdd(pb, b, b);
    return 1;
}

/* Time of first contact of two moving spheres (a: a0 -> a1, b: b0 -> b1, unit time); returns 0 when they are
 * not approaching each other (relative speed ~ 0) or never touch, else 1 and the time in *tOut. */
s32 fn_1_265D8(f32 *tOut, Vec *a0, M783SPHERE2 *a1, Vec *b0, M783SPHERE2 *b1)
{
    Vec da;
    Vec db;
    Vec w;
    Vec rel;
    volatile f32 sum;
    f32 disc;
    f32 a;
    f32 b;
    f32 t0;
    f32 t1;
    f32 rb;
    f32 ra;
    f32 sq;
    f32 sq2;
    f32 c;
    f32 bb;

    PSVECSubtract(&a1->pos, a0, &da);
    PSVECSubtract(&b1->pos, b0, &db);
    PSVECSubtract(&da, &db, &rel);
    t0 = PSVECDotProduct(&rel, &rel);
    a = t0;
    if (a > -1e-06f && a < 1e-06f) {
        return 0;
    }
    PSVECSubtract(a0, b0, &w);
    t1 = PSVECDotProduct(&w, &rel);
    b = t1;
    rb = b1->radius;
    ra = a1->radius;
    sum = ra + rb;
    sq = sum * sum;
    sq2 = sq;
    c = PSVECDotProduct(&w, &w);
    bb = b * b;
    disc = bb - a * (c - sq2);
    *tOut = (-b - sqrtf(disc)) / a;
    return 1;
}
