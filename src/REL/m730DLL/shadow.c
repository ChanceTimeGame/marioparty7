#include "dolphin.h"
#include "math.h"
#include "game/hu3d.h"
#include "humath.h"

/*
 * m777: "CShadow", a wrapper around the multi-camera shadow (Hu3DShadowMulti*). One instance
 * owns one camera bit and two 16 entry arrays of 12 byte elements.
 */
typedef struct M730ShadowCfg_s {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ f32 left;
    /* 0x0C */ f32 right;
    /* 0x10 */ f32 top;
    /* 0x14 */ f32 bottom;
    /* 0x18 */ f32 fov; /* radians */
} M730SHADOWCFG; /* size 0x1C */

/* Element of both arrays; first word counts used entries, second is a heap pointer. */
typedef struct M730ShadowSlot_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 num;
    /* 0x8 */ f32 *buf;
} M730SHADOWSLOT; /* size 0xC */

typedef struct M730Shadow_s {
    /* 0x000 */ void *vt;
    /* 0x004 */ u8 base[0xC];
    /* 0x010 */ M730SHADOWCFG cfg;
    /* 0x02C */ u8 pad2C[8];
    /* 0x034 */ u16 camBit;
    /* 0x036 */ u8 enable : 1;
    /* 0x036 */ u8 flags : 7;
    /* 0x038 */ Vec dir;
    /* 0x044 */ M730SHADOWSLOT slotA[16];
    /* 0x104 */ M730SHADOWSLOT slotB[16];
} M730SHADOW; /* size 0x1C4 */

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);

extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);

/* ---- declarations ---- */
extern Vec *fn_1_2D798(const Vec *dir, Vec *up);
extern f32 fn_1_2D834(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov);
extern void fn_1_2D8D8(s16 camBit, Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg);
extern M730SHADOW *fn_1_2DB44(M730SHADOW *s, u16 camBit, Vec *dir, f32 fovDeg);
extern M730SHADOW *fn_1_2DD5C(M730SHADOW *s, s16 del);
extern void fn_1_2DDF0(M730SHADOW *s);
extern void fn_1_2DE04(M730SHADOW *s);
extern void fn_1_2DE18(M730SHADOW *s, u8 lowRes);
extern void fn_1_2DE74(M730SHADOW *s, u8 *rgba);
extern void fn_1_2DF04(M730SHADOW *s, u8 r, u8 g, u8 b, u8 a);
extern void fn_1_2DF98(M730SHADOW *s, f32 tpLvl);
extern void fn_1_2DFD4(M730SHADOW *s, Vec *dir);
/* Zeroes a slot (ctor for the slotB array). */
void fn_1_2EA00(M730SHADOWSLOT *this)
{
    M730SHADOWSLOT *s = this;

    s->unk0 = 0;
    s->num = 0;
    s->buf = 0;
}
extern void fn_1_2EA30(void);
extern void fn_1_1406C(void *ptr);
extern void fn_1_15B34(void);
extern void fn_1_167D0(void *obj);
extern void *fn_1_234D0(void *obj, s32 id);
extern void *fn_1_235AC(void *obj, s32 del);
extern void fn_1_44D4(void *obj, void *ptr, s32 n, void *ref);
extern void fn_1_6100(void);
extern u8 lbl_1_data_1818[];
extern u8 lbl_1_data_181C[];

/* ---- functions without a ported body ---- */
extern void fn_1_2E008();
extern void fn_1_2E1A8();
extern void fn_1_2E258();
extern void fn_1_2E310();
extern void fn_1_2E3BC();
extern void fn_1_2E480();
extern void fn_1_2E620();
extern void fn_1_2E9FC();
extern void fn_1_2EA60();
extern void fn_1_2EF58();
extern void fn_1_2F450();
extern void fn_1_2F4CC();

/* Picks an up vector that is not parallel to dir. */
Vec *fn_1_2D798(const Vec *dir, Vec *up)
{
    if (0.0f == dir->x && 0.0f == dir->z) {
        up->x = 0.0f;
        up->y = 0.0f;
        up->z = 1.0f;
    } else {
        up->x = 0.0f;
        up->y = 1.0f;
        up->z = 0.0f;
    }
    return up;
}

/* Distance along dir needed so a view of the given half extent subtends fov; writes the offset to out. */
f32 fn_1_2D834(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
{
    f32 dist;
    Vec *o1;
    Vec *o2;
    Vec *o3;

    dist = extent / tan(fov);
    PSVECScale(dir, out, dist);
    o1 = out;
    o2 = o1;
    o3 = o2;
    PSVECSubtract(target, o3, o3);
    return dist;
}

/* Builds a shadow camera looking at target from along dir. */
void fn_1_2D8D8(s16 camBit, Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg)
{
    Vec up;
    Vec n;
    Vec pos;
    f32 fov;
    f32 dist;
    f32 near;
    f32 far;

    fov = 3.141592653589793 * (fovDeg * 0.5f) / 180.0;
    extent *= 0.5f;
    range *= 0.5f;
    PSVECNormalize(dir, &n);
    fn_1_2D798(&n, &up);
    dist = extent / tan(fov);
    PSVECScale(&n, &pos, dist);
    PSVECSubtract(target, &pos, &pos);
    near = dist - range;
    far = dist + range;
    Hu3DShadowMultiCreate(fovDeg, near, far, camBit);
    Hu3DShadowMultiPosSet(&pos, &up, target, camBit);
    Hu3DShadowMultiSizeSet(0x1E0, camBit);
    Hu3DShadowMultiTPLvlSet(0.4f, camBit);
}

/* CShadow constructor. */
M730SHADOW *fn_1_2DB44(M730SHADOW *s, u16 camBit, Vec *dir, f32 fovDeg)
{
    M730SHADOWCFG *cfg;
    s32 i;

    fn_1_234D0(s, 0x3E9);
    fn_1_167D0(&s->cfg);
    s->camBit = camBit;
    s->enable = 1;
    __construct_array(s->slotA, fn_1_2EA30, fn_1_6100, 0xC, 0x10);
    __construct_array(s->slotB, fn_1_2EA00, fn_1_15B34, 0xC, 0x10);
    cfg = &s->cfg;
    cfg->bottom = cfg->top = cfg->right = cfg->left = 8.0f;
    cfg->fov = 3.141592653589793 * fovDeg / 180.0;
    PSVECNormalize(dir, &s->dir);
    Hu3DShadowMultiCreate(180.0 * (cfg->fov / 3.141592653589793), 0.1f, 1.0f, camBit);
    Hu3DShadowMultiSizeSet(0x1E0, camBit);
    Hu3DShadowMultiTPLvlSet(0.4f, camBit);
    for (i = 0; i < 16; i++) {
        s->slotA[i].num = 0;
        if (camBit & (1 << i)) {
            f32 *p = s->slotA[i].buf + s->slotA[i].num;

            fn_1_44D4(&s->slotA[i], p, 1, lbl_1_data_1818);
        }
        s->slotB[i].num = 0;
    }
    return s;
}

/* CShadow destructor. */
M730SHADOW *fn_1_2DD5C(M730SHADOW *s, s16 del)
{
    if (s != NULL) {
        __destroy_arr(s->slotB, fn_1_15B34, 0xC, 0x10);
        __destroy_arr(s->slotA, fn_1_6100, 0xC, 0x10);
        fn_1_235AC(s, 0);
        if (del > 0) {
            fn_1_1406C(s);
        }
    }
    return s;
}

void fn_1_2DDF0(M730SHADOW *s)
{
    s->enable = 1;
}

void fn_1_2DE04(M730SHADOW *s)
{
    s->enable = 0;
}

/* Low resolution (0xF0) when lowRes is set, else 0x1E0. */
void fn_1_2DE18(M730SHADOW *s, u8 lowRes)
{
    u32 size;

    if (lowRes) {
        size = 0xF0;
    } else {
        size = 0x1E0;
    }
    Hu3DShadowMultiSizeSet(size, s->camBit);
}

/* rgba: shadow color in rgb, opacity in alpha. */
void fn_1_2DE74(M730SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(rgba[0], rgba[1], rgba[2], s->camBit);
    Hu3DShadowMultiTPLvlSet(rgba[3] / 255.0f, s->camBit);
}

void fn_1_2DF04(M730SHADOW *s, u8 r, u8 g, u8 b, u8 a)
{
    Hu3DShadowMultiColSet(r, g, b, s->camBit);
    Hu3DShadowMultiTPLvlSet(a / 255.0f, s->camBit);
}

void fn_1_2DF98(M730SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

void fn_1_2DFD4(M730SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}
