#define M779DLL_IMPL
#include "game/m779/m779dll.h"
#define STD_DELETE fn_1_13A6C
#define STD_NEW fn_1_1396C
#include "REL/std_views.h"
extern u32 lbl_1_rodata_AB8[2]; /* Mersenne twister mag01 {0, 0x9908B0DF} */

/* DRAFT: adapted from a similar function (REL:fn_1_2580, 89% similar); behavior not verified. */
/* Stage constructor: listener base, singleton pointer lbl_1_bss_20, the two shot model records. */
M779WALLS *fn_1_0(M779WALLS *thisP)
{
    M725LISTENER *b2 = &thisP->base;
    LNODE *node = (LNODE *)b2;
    u8 *self;

    fn_1_1EDB8((M782LNODE *)node);
    b2->vtbl = lbl_1_data_2C;
    b2->phase = 0;
    fn_1_1EE7C((M782LNODE *)b2, (M782LNODE *)lbl_1_bss_4DC);
    self = (u8 *)&thisP->rec[0];
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_20 = self;
    thisP->base.vtbl = lbl_1_data_18;
    fn_1_20704(&thisP->rec[0], 0x9d0005);
    fn_1_20704(&thisP->rec[1], 0x9d0006);
    fn_1_20704(&thisP->rec[2], 0x9d0007);
    fn_1_20704(&thisP->rec[3], 0x9d0008);
    fn_1_20BB0(&thisP->rec[0], 1);
    fn_1_20BB0(&thisP->rec[1], 1);
    fn_1_20BB0(&thisP->rec[2], 1);
    fn_1_20BB0(&thisP->rec[3], 1);
    return thisP;
}

M784MODELREC *fn_1_110(M784MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_20B68((M784MODELREC *)r, -1);
        }
        if (del > 0) {
            fn_1_13A6C(r);
        }
    }
    return r;
}

/* DRAFT: adapted from a similar function (REL:fn_1_76D0, 95% similar); behavior not verified. */
M779WALLS *fn_1_170(M779WALLS *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_18;
        fn_1_640();
        if (&thisP->rec[3] != 0) {
            if (&thisP->rec[3] != 0) {
                fn_1_20B68(&thisP->rec[3], -1);
            }
        }
        if (&thisP->rec[2] != 0) {
            if (&thisP->rec[2] != 0) {
                fn_1_20B68(&thisP->rec[2], -1);
            }
        }
        if (&thisP->rec[1] != 0) {
            if (&thisP->rec[1] != 0) {
                fn_1_20B68(&thisP->rec[1], -1);
            }
        }
        if (&thisP->rec[0] != 0) {
            if (&thisP->rec[0] != 0) {
                fn_1_20B68(&thisP->rec[0], -1);
            }
        }
        if (&thisP->rec[0] != 0) {
            lbl_1_bss_20 = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_2C;
            if (thisP != 0) {
                fn_1_1EDC4(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

void fn_1_2A0(void)
{
    lbl_1_bss_0 = fn_1_1F9F0();
    fn_1_72C();
}


/* Creates a shot from the holder's model handles (+0x10/+0x14, or +0x12/+0x16 when type is 0). */
void fn_1_2D0(u8 *holder, Vec *pos, u8 type)
{
    if (type != 0) {
        M779SHOT *shot = fn_1_1396C(sizeof(M779SHOT));

        if (shot != 0) {
            shot = fn_1_3A0(shot, (M784MODELREC *)(holder + 0x10), holder + 0x14, pos, type);
        }
        return;
    } else {
        M779SHOT *shot = fn_1_1396C(sizeof(M779SHOT));

        if (shot != 0) {
            shot = fn_1_3A0(shot, (M784MODELREC *)(holder + 0x12), holder + 0x16, pos, type);
        }
    }
}

/* Phase handler: every phase finishes at once. */
void fn_1_378(M725FIELD *thisP, s32 phase)
{
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            break;
        case 4:
            break;
    }
}
#pragma dont_inline reset

M779SHOT *fn_1_3A0(M779SHOT *thisP, M784MODELREC *volatile src, void *unused, Vec *pos, u8 type)
{
    M779SHOT *self = thisP;

    fn_1_1EDB8(&self->node);
    thisP->active = 1;
    thisP->dead = 0;
    thisP->type = type;
    thisP->pos = *pos;
    thisP->shadow = 0.0f;
    fn_1_20A04(&thisP->model, src);
    fn_1_1EE7C(&thisP->node, &lbl_1_bss_10);
    fn_1_20F44(&thisP->model, 5);
    fn_1_20BB0(&thisP->model, 0x4000);
    fn_1_20BE8(&thisP->model, 1);
    fn_1_21608(&thisP->model);
    thisP->pos.y = 2000.0f;
    thisP->f24 = 0.0f;
    thisP->speed = 0.0f;
    thisP->f2C = 0.0f;
    thisP->f30 = 0.0f;
    thisP->f34 = 0.0f;
    thisP->f38 = 0.0f;
    thisP->speed = -0.27240694444444447 * SecToFramesF32(2.0f);
    fn_1_105CC(1, 0x78b, &thisP->pos);
    fn_1_7F4(thisP);
    M784_SET_CB(thisP->state, lbl_1_data_0);
    return thisP;
}

void *fn_1_564(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

/* DRAFT: adapted from a similar function (REL:fn_1_1E8E8, 97% similar); behavior not verified. */
void *fn_1_5BC(M779SHOT *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_20B68(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1EDC4(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* Deletes every falling object, last first. */
void fn_1_640(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_10)) {
        LNODE *tmp = lbl_1_bss_10.prev;
        LNODE *tmp2 = tmp;
        M779SHOT *o = (M779SHOT *)tmp2;

        if (o != 0) {
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_20B68(&o->model, -1);
                }
            }
            if (o != 0) {
                fn_1_1EDC4(&o->node, 0);
            }
            fn_1_13A6C(o);
        }
    }
}
#pragma dont_inline reset

void fn_1_72C(void)
{
    fn_1_11E0(&lbl_1_bss_10, fn_1_75C);
}

/* DRAFT: adapted from a similar function (REL:fn_1_394, 97% similar); behavior not verified. */
/* Shot update: runs the state, then syncs the model or deletes the shot once it is dead. */
void fn_1_75C(register M779SHOT *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x8
        bl __ptmf_scall
        nop
    }
    if (thisP->dead == 0) {
        fn_1_7F4(thisP);
    } else if (thisP != 0) {
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_20B68(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1EDC4(&thisP->node, 0);
        }
        fn_1_13A6C(thisP);
    }
}


/* Scales the shadow model to the shot's height. */
void fn_1_7F4(M779SHOT *thisP)
{
    if (thisP->shadow > 0.0f) {
        Vec b = thisP->pos;
        Vec a = *(Vec *)&thisP->f30;
        f32 half = thisP->pos.y / 20.0;
        f32 quarter = thisP->pos.y / 4.0f;

        if (thisP->type == 0) {
            a.z = half;
            b.x = b.x - quarter;
        } else {
            a.z = -half;
            b.x = b.x + quarter;
        }
        fn_1_20F0C(&thisP->model, 1.0f);
        fn_1_20D60(&thisP->model, &a);
        fn_1_20CD0(&thisP->model, &b);
        fn_1_20F0C(&thisP->model, thisP->shadow);
    }
}

void fn_1_91C(M779SHOT *thisP)
{
    thisP->speed = thisP->speed - 0.27240694444444447;
    thisP->pos.y = thisP->pos.y + thisP->speed;
    if (lbl_1_bss_0 != 2) {
        thisP->active = 0;
        thisP->shadow = thisP->shadow - 1.0 / fn_1_11B8(0.5);
    } else {
        thisP->shadow = (2000.0f - thisP->pos.y) / 200.0f;
    }
    if (thisP->pos.y < 0.0f) {
        if (lbl_1_bss_0 == 2) {
            M725FX *fx = fn_1_1396C(0x10);
            void *view;
            void *view2;

            if (fx != 0) {
                fx = fn_1_8A9C(fx, &thisP->pos);
            }
            view = lbl_1_bss_18;
            view2 = view;
            fn_1_9CEC(view2);
            fn_1_105CC(1, 0x78c, &thisP->pos);
        }
        thisP->pos.y = 0.0f;
        fn_1_AE0(thisP);
    }
    if (thisP->shadow > 1.0f) {
        thisP->shadow = 1.0f;
    }
    if (thisP->shadow < 0.0f) {
        thisP->shadow = 0.0f;
    }
}

void fn_1_AE0(M779SHOT *thisP)
{
    fn_1_B9D8();
    thisP->speed = -0.27240694444444447 * SecToFramesF32(0.5f);
    thisP->active = 0;
    M784_SET_CB(thisP->state, lbl_1_data_C);
}

void fn_1_B74(M779SHOT *thisP)
{
    thisP->speed += 0.27240694444444447;
    thisP->pos.y = thisP->pos.y + thisP->speed;
    if (thisP->pos.y < 0.0f) {
        thisP->pos.y = 0.0f;
    }
    if (lbl_1_bss_0 != 2) {
        thisP->active = 0;
        thisP->shadow = thisP->shadow - 1.0 / fn_1_11B8(0.5);
    } else {
        thisP->shadow = (2000.0f - thisP->pos.y) / 200.0f;
    }
    if (thisP->shadow > 1.0f) {
        thisP->shadow = 1.0f;
    }
    if (thisP->shadow < 0.0f) {
        thisP->dead = 1;
    }
}

/* Bumps `pos` off the first live shot just above it (within 180 units, xz plane): spawns the hit effect and returns
   1 with the push direction in `out` (a random heading when `pos` is right below the shot). */
#pragma dont_inline off
static inline f32 VMag(Vec *v)
{
    return PSVECMag(v);
}

u8 fn_1_CB0(Vec *pos, Vec *out)
{
    M779SHOT *it;
    LNODE *end;
    u8 hit;
    LNODE *a;
    LNODE *b;
    M725FX *fx;

    a = lbl_1_bss_10.next;
    b = a;
    it = (M779SHOT *)b;
    end = &lbl_1_bss_10;
    hit = 0;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->active != 0) {
            f32 dy = it->pos.y - pos->y;

            if (dy < 120.0f && dy > 0.0f) {
                Vec d;
                f32 dist2;

                d.x = pos->x - it->pos.x;
                d.y = 0.0f;
                d.z = pos->z - it->pos.z;
                dist2 = VMag(&d);
                if (dist2 < 180.0f) {
                    fx = fn_1_1396C(0x10);
                    if (fx != 0) {
                        fx = fn_1_9074(fx, &it->pos);
                    }
                    fn_1_10B54(1, 0x789, &it->pos);
                    out->x = pos->x - it->pos.x;
                    out->z = pos->z - it->pos.z;
                    out->y = 0.0f;
                    if (fabs(out->x) < 0.1 && fabs(out->z) < 0.1) {
                        Vec fwd;
                        Mtx rot;

                        fwd.x = 0.0f;
                        fwd.y = 0.0f;
                        fwd.z = 1.0f;
                        PSMTXRotRad(rot, 'y', 0.017453292f * (360.0f * fn_1_23358() - 180.0f));
                        PSMTXMultVec(rot, &fwd, out);
                    } else {
                        PSVECNormalize(out, out);
                    }
                    hit = 1;
                }
            }
        }
        next = it->node.next;
        it = (M779SHOT *)next;
    }
    return hit;
}
#pragma dont_inline reset

/* Finds the nearest live shot to `from` within 220 units (xz plane); returns 1 and its position in `out`. */
u8 fn_1_F78(Vec *from, Vec *out)
{
    M779SHOT *it;
    LNODE *end;
    u8 found;
    f32 best;
    LNODE *a;
    LNODE *b;

    a = lbl_1_bss_10.next;
    b = a;
    it = (M779SHOT *)b;
    end = &lbl_1_bss_10;
    found = 0;
    best = 220.0f;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->active != 0) {
            Vec d;
            f32 dist;
            f32 dist2;

            d.x = from->x - it->pos.x;
            d.y = 0.0f;
            d.z = from->z - it->pos.z;
            dist = PSVECMag(&d);
            dist2 = dist;
            if (best > dist2) {
                best = dist2;
                found = 1;
                out->x = it->pos.x;
                out->y = it->pos.y;
                out->z = it->pos.z;
            }
        }
        next = it->node.next;
        it = (M779SHOT *)next;
    }
    return found;
}

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_1094(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_20 = NULL;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* Base object dtor: reset the vtable, unlink from the type list. */
typedef struct M779SObjVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *(*dtor)(void *obj, s16 del);
    /* 0xC */ void (*vf3)(void *obj);
} M779SOBJVTBL;
typedef struct M779Node_s {
    /* 0x0 */ struct M779Node_s *next;
    /* 0x4 */ struct M779Node_s *prev;
} M779NODE;
typedef struct M779SObj_s {
    /* 0x00 */ M779NODE link;
    /* 0x08 */ M779SOBJVTBL *vtbl;
    /* 0x0C */ s32 key;
} M779SOBJ;
void *fn_1_10F0(void *obj, s16 del)
{
#define o ((M779SOBJ *)obj)
    if (o != 0) {
        o->vtbl = &lbl_1_data_2C;
        if (o != 0) {
            fn_1_1EDC4(o, 0);
        }
        if (del > 0) {
            fn_1_13A6C(o);
        }
    }
    return obj;
#undef o
}

void *fn_1_115C(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

void fn_1_11B4(void)
{
}

#pragma dont_inline on
f64 fn_1_11B8(f64 sec)
{
    return 60.0 * sec;
}

#pragma dont_inline on
f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}
#pragma dont_inline reset

void fn_1_11E0(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_1240(tmp2, end, func);
}

void fn_1_1240(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: the item list, destroyed at exit. */
void fn_1_12A0(void)
{
    LNODE *l = &lbl_1_bss_10;
    LNODE *l2;

    fn_1_1EDB8((M782LNODE *)l);
    l2 = l;
    fn_1_1379C(l2, fn_1_12F8, lbl_1_bss_4);
}
#pragma dont_inline off

void *fn_1_12F8(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

#pragma dont_inline off
#pragma auto_inline off
/* fn_1_1350 <- m781DLL:fn_1_360C (100%) */
/* Shortest signed angle difference a - b in radians (angles go through 16 bit units). */
f32 fn_1_1350(f32 a, f32 b)
{
    s32 ia = M781_AngToFix(a);
    s32 ib = M781_AngToFix(b);
    s32 d = M781_FixDiff(ia, ib);

    return M781_FixToAng(d);
}
#pragma auto_inline reset
#pragma dont_inline reset

/* fn_1_1408 <- m781DLL:fn_1_36C4 (100%) */
/* Angle difference a - b clamped to +-limit. */
static inline f32 AngDiff(f32 a, f32 b)
{
    s32 ia = M781_AngToFix(a);
    s32 ib = M781_AngToFix(b);
    s32 d = M781_FixDiff(ia, ib);

    return M781_FixToAng(d);
}

#pragma dont_inline off
#pragma auto_inline off
f32 fn_1_1408(f32 a, f32 b, f32 limit)
{
    f32 d = AngDiff(a, b);
    f32 r;

    if (d < -limit) {
        r = -limit;
    } else if (d > limit) {
        r = limit;
    } else {
        r = d;
    }
    return r;
}
#pragma auto_inline reset
#pragma dont_inline reset
#pragma dont_inline reset

f64 fn_1_156C(Vec *a, Vec *b)
{
    return M725_DOT(a, b);
}
#pragma dont_inline off

/* Projects p onto the line a-b: out = a + t * (b - a), returns t. */
f64 fn_1_159C(Vec *a, Vec *b, Vec *p, Vec *out)
{
    Vec d;
    f64 len2b;
    f64 len2;
    f64 da;
    f64 dp;
    f64 t;

    PSVECSubtract(b, a, &d);
    len2 = M725_DOT(&d, &d);
    len2b = len2;
    da = M725_DOT(a, &d);
    dp = M725_DOT(p, &d);
    t = (dp - da) / len2b;
    PSVECScale(&d, &d, t);
    PSVECAdd(a, &d, out);
    return t;
}

#pragma cplusplus on
static inline Vec &VSub(Vec *a, Vec *b, Vec *out)
{
    PSVECSubtract(a, b, out);
    return *out;
}

static inline Vec &VScale(Vec *in, Vec *out, f32 s)
{
    PSVECScale(in, out, s);
    return *out;
}

static inline Vec &VAdd(Vec *a, Vec *b, Vec *out)
{
    PSVECAdd(a, b, out);
    return *out;
}

static inline f64 VDot(Vec *a, Vec *b)
{
    return M725_DOT(a, b);
}

static inline f64 SegProj(Vec *a, Vec *b, Vec *p, Vec *out)
{
    Vec d;
    f64 len2;
    f64 t;

    VSub(b, a, &d);
    len2 = VDot(&d, &d);
    t = (VDot(p, &d) - VDot(a, &d)) / len2;
    VScale(&d, &d, t);
    VAdd(a, &d, out);
    return t;
}

/* True when the projection of p falls on the segment a-b. */
extern "C" bool fn_1_16EC(Vec *a, Vec *volatile b, Vec *p, Vec *out)
{
    f64 t = SegProj(a, b, p, out);

    return t >= 0.0 && t <= 1.0;
}

/* Distance from p to the segment a-b, or -1 when the projection falls outside it (out = projected point). */
extern "C" f64 fn_1_18DC(Vec *a, Vec *volatile b, Vec *p, Vec *out)
{
    bool onSeg = fn_1_16EC(a, b, p, out);

    if (onSeg) {
        f32 dx = p->x - out->x;
        f32 dy = p->y - out->y;
        f32 dz = p->z - out->z;

        return sqrt((f64)dz * (f64)dz + ((f64)dx * (f64)dx + (f64)dy * (f64)dy));
    }
    return -1.0;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Game constructor: shell, game thread (0x8000 byte stack), event registry and the minigame timer. */
M725GAME *fn_1_1D40(M725GAME *thisP)
{
    fn_1_1FAB0(&thisP->shell);
    fn_1_28144(thisP->thread, 0x8000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_4C;
    *(void **)thisP->thread = lbl_1_data_4C + 0x18;
    fn_1_1C860((M784REG *)&thisP->events);
    fn_1_2A658(&thisP->timer, 0);
    return thisP;
}

M725GAME *Game_Run(M725GAME *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_4C;
        *(void **)thisP->thread = lbl_1_data_4C + 0x18;
        fn_1_2A6F0(&thisP->timer, -1);
        fn_1_1C970(&thisP->events, -1);
        fn_1_281C0(thisP->thread, 0);
        fn_1_1FB34(&thisP->shell, 0);
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* Game thread, setup: creates the stage, camera, effects and the eight players. C++: this caller sees fn_1_AF58's
   mainStick and the timer flag as bool (no narrowing of the compares), while fn_1_AF58 itself takes a u8. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E4C {
extern "C" struct M779Actor_s *fn_1_AF58(struct M779Actor_s *self, u32 player, s32 volatile side, bool mainStick);
/* C++ view of the game object: the timer flag (flag 0x30005) is a bool. */
struct M779GameView {
    /* 0x000 */ u8 base[0x398];
    /* 0x398 */ MGTIMER *timer;
    /* 0x39C */ bool flag;
};
extern "C" void fn_1_1E4C(M779GameView *self)
{
    struct M779HookObj_s *stage;
    M725CAMERA *cam;
    struct M779Pool_s *o3;
    struct M779Ring_s *o4;
    struct M779Walls_s *o5;
    M725FXRES *o6;
    u32 order[8];
    s32 i;

    fn_1_221EC();
    fn_1_232A4(OSGetTick());
    stage = (struct M779HookObj_s *)fn_1_1396C(0x18);
    if (stage != 0) {
        stage = fn_1_9AD8(stage);
    }
    cam = (M725CAMERA *)fn_1_1396C(0x78);
    if (cam != 0) {
        cam = fn_1_7428(cam);
    }
    o3 = (struct M779Pool_s *)fn_1_1396C(0x20);
    if (o3 != 0) {
        o3 = fn_1_3988(o3);
    }
    o4 = (struct M779Ring_s *)fn_1_1396C(0x14);
    if (o4 != 0) {
        o4 = fn_1_2354(o4);
    }
    o5 = (struct M779Walls_s *)fn_1_1396C(0x18);
    if (o5 != 0) {
        o5 = fn_1_0(o5);
    }
    o6 = (M725FXRES *)fn_1_1396C(0x18);
    if (o6 != 0) {
        o6 = fn_1_82DC(o6);
    }
    fn_1_E904(order);
    for (i = 0; i < 8; i++) {
        struct M779Actor_s *p = (struct M779Actor_s *)fn_1_1396C(0xA4);

        if (p != 0) {
            p = fn_1_AF58(p, order[i], i >> 1, (i & 1) == 0);
        }
        printf(lbl_1_data_40, i);
    }
    self->flag = _CheckFlag(0x30005) != 0;
    CharEffectLayerSet(6);
}
}
}
#pragma cplusplus reset

/* fn_1_1FD8 <- m716DLL:fn_1_1DDC (100%) */
/* Game update (vtable data_120 +0x10): runs the script thread, the event hub and the engine objects. */
#pragma dont_inline on
void fn_1_1FD8(M725GAME *thisP)
{
    fn_1_2826C((struct CThread_s *)thisP->thread, 0);
    fn_1_1F8B8();
    fn_1_B498();
    EngineUpdateB();
}

/* DRAFT: adapted from a similar function (REL:fn_1_20EC, 83% similar); behavior not verified. */
/* Game thread body. Phases are broadcast to the listener objects with fn_1_1F794 and the thread waits until
   every object has finished the phase: 0 intro, 1 start message, 2 play (a 30 s countdown that is only switched on after 270 s, so a round lasts
   at most 5 minutes), 3/4 end. */
void fn_1_2014(M725GAME *thisP)
{
    s32 se;
    s32 bgm;

    fn_1_F948(1, 0x30, 0x50, 1.2f);
    fn_1_F918(0x68, 0x7F, 2300.0f, 1250.0f);
    se = fn_1_F8C8(0x78A);
    fn_1_1F794(0);
    fn_1_203CC();
    while (fn_1_1F82C() == 0) {
        fn_1_282F0(thisP->thread, 0);
    }
    bgm = HuAudBGMPlay(0x3A);
    fn_1_1F794(1);
    fn_1_20030();
    while (fn_1_200F0() == 0) {
        fn_1_282F0(thisP->thread, 0);
    }
    fn_1_1F794(2);
    fn_1_2A744(&thisP->timer, fn_1_22C0(30), 0, 0);
    fn_1_2A7FC(&thisP->timer, 1, 0);
    fn_1_2A8EC(&thisP->timer, 1);
    fn_1_27244();
    while (fn_1_2238(thisP) == 0) {
        fn_1_282F0(thisP->thread, 0);
    }
    fn_1_2A9A0(&thisP->timer);
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_2174(thisP);
    fn_1_20424();
    while (1) {
        fn_1_282F0(thisP->thread, -1);
    }
}

/* Game thread, end of play: runs the finish and result sequence. */
void fn_1_2174(M725GAME *thisP)
{
    u8 won;
    s32 jingle;

    fn_1_1F794(3);
    fn_1_B930();
    fn_1_B6E0(thisP->timer.unk4[0]);
    fn_1_20090();
    while (fn_1_200F0() == 0) {
        fn_1_282F0((THREADOBJ *)thisP->thread, 0);
    }
    fn_1_1F794(4);
    won = fn_1_BEC0();
    if (won) {
        jingle = 0x6A;
    } else {
        jingle = 0x68;
    }
    HuAudJinglePlay((s16)jingle);
    fn_1_2016C();
    while (fn_1_200F0() == 0) {
        fn_1_282F0((THREADOBJ *)thisP->thread, 0);
    }
}

/* DRAFT: adapted from a similar function (REL:fn_1_2378, 92% similar); behavior not verified. */
/* The play phase ends when the timer runs out or fn_1_B594 reports the round is decided. */
u8 fn_1_2238(M725GAME *thisP)
{
    u8 done = 1;

    if (fn_1_2AA38(&thisP->timer) == 0 && (u8)fn_1_B594(thisP->timer.unk4[0]) == 0) { // MATCH HACK
        done = 0;
    }
    return done;
}
#pragma dont_inline reset

void fn_1_229C(void)
{
    fn_1_AEB4();
    fn_1_1F928();
}

s32 fn_1_22C0(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset

/* Static initializer: timing constants. */
void fn_1_22C8(void)
{
    lbl_1_bss_28 = 120;
    lbl_1_bss_2C = (s32)fn_1_11B8(3.5);
    lbl_1_bss_30 = (s32)fn_1_11B8(3.5);
}

/* Adjustor thunks of the game object's secondary bases. */
asm void fn_1_2344(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_2014
}

/* Adjustor thunks of the game object's secondary bases. */
asm void fn_1_234C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_Run
}

/* Ring constructor: fills lbl_1_bss_4C with a closed circle of radius 40 (33 points, the last repeats the first). */
M779RING *fn_1_2354(M779RING *thisP)
{
    M725LISTENER *b2 = &thisP->base;
    LNODE *node = (LNODE *)b2;
    u8 *self;
    s32 i;
    f32 deg;
    f32 rad;

    fn_1_1EDB8((M782LNODE *)node);
    b2->vtbl = lbl_1_data_2C;
    b2->phase = 0;
    fn_1_1EE7C((M782LNODE *)b2, (M782LNODE *)lbl_1_bss_4DC);
    self = (u8 *)&thisP->model;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_34 = self;
    thisP->base.vtbl = lbl_1_data_9C;
    fn_1_20704(&thisP->model, 0x9d0004);
    fn_1_20BB0(&thisP->model, 1);
    for (i = 0; i < 33; i++) {
        deg = 360.0f * ((i & 31) / 32.0f) - 180.0f;
        deg += 90.0f;
        if (deg > 180.0f) {
            deg -= 360.0f;
        }
        rad = M_PI * deg / 180.0;
        lbl_1_bss_4C[i].x = 40.0 * cos(rad);
        lbl_1_bss_4C[i].y = 0.0f;
        lbl_1_bss_4C[i].z = 40.0 * sin(rad);
    }
    return thisP;
}

M779RING *fn_1_2564(M779RING *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_9C;
        fn_1_2A90();
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_20B68(&thisP->model, -1);
            }
        }
        if (&thisP->model != 0) {
            lbl_1_bss_34 = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_2C;
            if (thisP != 0) {
                fn_1_1EDC4(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

void fn_1_2628(void)
{
    lbl_1_bss_1D8 = fn_1_1F9F0();
    fn_1_2B84();
}

/* DRAFT: adapted from a similar function (REL:fn_1_2768, 95% similar); behavior not verified. */
/* Launches a shot from the stage's shot model. */
void fn_1_2658(M725STAGE *volatile stage, Vec *volatile pos, f32 volatile rotY)
{
    M725SHOT *shot = fn_1_1396C(0x50);

    if (shot != 0) {
        shot = fn_1_2720(shot, &stage->shotModel, pos, rotY);
    }
}

#pragma dont_inline off
/* Shot constructor: copies the shared shot model, launches it from pos tilted up 60 degrees toward rotY at
   400-1000 units per second, and adds a draw hook. */
M779SHOT *fn_1_2720(M779SHOT *thisP, M784MODELREC *volatile src, Vec *pos, f32 rotY)
{
    LNODE *node = &thisP->node;
    HU3D_MODEL *hm;
    Mtx a;
    Mtx b;
    Vec v;
    M784DELEGATE st;

    fn_1_1EDB8((M782LNODE *)node);
    thisP->active = 1;
    thisP->dead = 0;
    thisP->pos = *pos;
    thisP->shadow = 1.0f;
    thisP->scale = 1.0f;
    fn_1_20A04(&thisP->model, src);
    fn_1_1EE7C((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_1E8);
    Hu3DMotionSet(ModelRecId(&thisP->model), lbl_1_bss_48);
    fn_1_20F44(&thisP->model, 5);
    fn_1_20BB0(&thisP->model, 0x4000);
    fn_1_20BE8(&thisP->model, 1);
    fn_1_20BE8(&thisP->model, 0x40000);
    fn_1_20BE8(&thisP->model, 0x40000002);
    fn_1_20BE8(&thisP->model, 0x40000080);
    fn_1_20F0C(&thisP->model, thisP->shadow);
    fn_1_20EC4(&thisP->model, thisP->scale);
    v.x = v.y = 0.0f;
    v.z = (400.0f + 600.0f * fn_1_23358()) / SecToFramesF32(1.0f);
    PSMTXRotRad(a, 'X', -1.0471976f);
    PSMTXRotRad(b, 'Y', 0.017453292f * rotY);
    PSMTXConcat(b, a, a);
    PSMTXMultVec(a, &v, (Vec *)&thisP->f24);
    thisP->sound = Hu3DHookFuncCreate(fn_1_34A8);
    Hu3DModelLayerSet(thisP->sound, 2);
    hm = &Hu3DData[thisP->sound];
    hm->hookData = thisP;
    thisP->f30 = thisP->f38 = 0.0f;
    thisP->f34 = rotY;
    fn_1_2C54(thisP);
    st = lbl_1_data_78;
    thisP->state = st;
    return thisP;
}
#pragma dont_inline reset

/* Phase handler: phase 3 (end) removes every item. */
void fn_1_26B8(M725ITEMS *thisP, s32 phase)
{
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            fn_1_3400();
            break;
        case 4:
            break;
    }
}
#pragma dont_inline reset

void *fn_1_29AC(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

/* DRAFT: adapted from a similar function (REL:fn_1_1E4, 97% similar); behavior not verified. */
M779SHOT *fn_1_2A04(M779SHOT *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->sound);
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_20B68(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1EDC4(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* DRAFT: adapted from a similar function (REL:fn_1_270, 98% similar); behavior not verified. */
/* Deletes every shot, last first. */
void fn_1_2A90(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_1E8)) {
        LNODE *tmp = lbl_1_bss_1E8.prev;
        LNODE *tmp2 = tmp;
        M779SHOT *o = (M779SHOT *)tmp2;

        if (o != 0) {
            Hu3DModelKill(o->sound);
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_20B68(&o->model, -1);
                }
            }
            if (o != 0) {
                fn_1_1EDC4(&o->node, 0);
            }
            fn_1_13A6C(o);
        }
    }
}

void fn_1_2B84(void)
{
    fn_1_3818(&lbl_1_bss_1E8, fn_1_2BB4);
}

/* DRAFT: adapted from a similar function (REL:fn_1_394, 98% similar); behavior not verified. */
/* Shot update: runs the state, then syncs the model or deletes the shot once it is dead. */
void fn_1_2BB4(register M779SHOT *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x8
        bl __ptmf_scall
        nop
    }
    if (thisP->dead == 0) {
        fn_1_2C54(thisP);
    } else if (thisP != 0) {
        Hu3DModelKill(thisP->sound);
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_20B68(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1EDC4(&thisP->node, 0);
        }
        fn_1_13A6C(thisP);
    }
}


void fn_1_2C54(M779SHOT *thisP)
{
    if (thisP->shadow > 0.0f) {
        thisP->f30 = thisP->f30 + 1000.0f / SecToFramesF32(1.0f);
        if (thisP->f30 > 180.0f) {
            thisP->f30 = thisP->f30 - 360.0f;
        }
        fn_1_20F0C(&thisP->model, thisP->shadow);
        fn_1_20D60(&thisP->model, (Vec *)&thisP->f30);
        fn_1_20CD0(&thisP->model, &thisP->pos);
    }
}

/* Shot flight: grows to double size, falls under gravity, lands inside the 600 radius arena (splash effect)
   or is removed below -2000. Outside play (mode != 2) it is inactive and its shadow fades. */
void fn_1_2D14(M779SHOT *thisP)
{
    f64 x;
    f64 z;
    M725FX *fx;

    thisP->scale += 1.0f / SecToFramesF32(0.5f);
    if (thisP->scale > 2.0f) {
        thisP->scale = 2.0f;
    }
    fn_1_20EC4(&thisP->model, thisP->scale);
    thisP->speed -= 0.27240694444444447;
    thisP->pos.x += thisP->f24;
    thisP->pos.y += thisP->speed;
    thisP->pos.z += thisP->f2C;
    if (lbl_1_bss_1D8 != 2) {
        thisP->active = 0;
        thisP->shadow -= 1.0 / fn_1_11B8(0.5);
    }
    x = thisP->pos.x;
    z = thisP->pos.z;
    if (x * x + z * z < 360000.0) {
        if (thisP->pos.y < 0.0f) {
            fn_1_2F1C(thisP);
            if (thisP->shadow > 0.0f) {
                thisP->shadow = 0.0f;
                fx = fn_1_1396C(0x10);
                if (fx != 0) {
                    fx = fn_1_850C(fx, &thisP->pos);
                }
            }
            thisP->dead = 1;
        }
    } else if (thisP->pos.y < -2000.0f) {
        fn_1_2FBC((M725SHOT *)thisP);
    }
}

void fn_1_2F1C(M779SHOT *thisP)
{
    thisP->active = 0;
    thisP->f24 *= 0.5;
    thisP->speed *= -0.5;
    thisP->f2C *= 0.5;
    M784_SET_CB(thisP->state, lbl_1_data_84);
}

/* Stops the shot: inactive, idle state. */
void fn_1_2FBC(M725SHOT *thisP)
{
    thisP->active = 0;
    M784_SET_CB(thisP->state, lbl_1_data_90);
}
#pragma dont_inline reset

void fn_1_3008(M779SHOT *thisP)
{
    thisP->speed = thisP->speed - 0.27240694444444447;
    thisP->pos.x = thisP->pos.x + thisP->f24;
    thisP->pos.y = thisP->pos.y + thisP->speed;
    thisP->pos.z = thisP->pos.z + thisP->f2C;
    thisP->shadow = thisP->shadow - 1.0 / fn_1_11B8(0.5);
    if (thisP->shadow < 0.0f) {
        thisP->dead = 1;
    }
}

void fn_1_30CC(void)
{
}

/* Hit test against the shots: a live shot 0-120 units above `pos` and within 75 units (xz) bounces off
   (velocity halved, vertical reversed), is deactivated, and its new velocity is returned in `out`. */
u8 fn_1_30D0(Vec *pos, Vec *out)
{
    M779SHOT *it;
    LNODE *end;
    u8 hit;
    LNODE *a;
    LNODE *b;
    M725FX *fx;

    a = lbl_1_bss_1E8.next;
    b = a;
    it = (M779SHOT *)b;
    end = &lbl_1_bss_1E8;
    hit = 0;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->active != 0) {
            f32 dy = it->pos.y - pos->y;

            if (dy < 120.0f && dy > 0.0f) {
                Vec d;
                f32 dist2;
                f32 dist;

                d.x = pos->x - it->pos.x;
                d.y = 0.0f;
                d.z = pos->z - it->pos.z;
                dist = PSVECMag(&d);
                dist2 = dist;
                if (dist2 < 75.0f) {
                    fx = fn_1_1396C(0x10);
                    if (fx != 0) {
                        fx = fn_1_9074(fx, &it->pos);
                    }
                    fn_1_10B54(1, 0x789, &it->pos);
                    it->active = 0;
                    it->f24 *= 0.5;
                    it->speed *= -0.5;
                    it->f2C *= 0.5;
                    {
                        M784DELEGATE st = lbl_1_data_84;

                        it->state = st;
                    }
                    out->x = it->f24;
                    out->y = it->speed;
                    out->z = it->f2C;
                    hit = 1;
                }
            }
        }
        next = it->node.next;
        it = (M779SHOT *)next;
    }
    return hit;
}

/* Finds the nearest live item to `from` within 150 units (xz plane); returns 1 and its position in `out`. */
u8 fn_1_32E4(Vec *from, Vec *out)
{
    M779SHOT *it;
    LNODE *end;
    u8 found;
    f32 best;
    LNODE *a;
    LNODE *b;

    a = lbl_1_bss_1E8.next;
    b = a;
    it = (M779SHOT *)b;
    end = &lbl_1_bss_1E8;
    found = 0;
    best = 150.0f;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->active != 0) {
            Vec d;
            f32 dist;
            f32 dist2;

            d.x = from->x - it->pos.x;
            d.y = 0.0f;
            d.z = from->z - it->pos.z;
            dist = PSVECMag(&d);
            dist2 = dist;
            if (best > dist2) {
                best = dist2;
                found = 1;
                out->x = it->pos.x;
                out->y = it->pos.y;
                out->z = it->pos.z;
            }
        }
        next = it->node.next;
        it = (M779SHOT *)next;
    }
    return found;
}

/* Deactivates every active falling object (switches it to the data_90 state). */
void fn_1_3400(void)
{
    M779SHOT *it;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = lbl_1_bss_1E8.next;
    tmp2 = tmp;
    it = (M779SHOT *)tmp2;
    end = &lbl_1_bss_1E8;

    while ((LNODE *)it != end) {
        if (it->active != 0) {
            it->active = 0;
            M784_SET_CB(it->state, lbl_1_data_90);
        }
        {
            LNODE *next = it->node.next;

            it = (M779SHOT *)next;
        }
    }
}

/* Shot draw hook: draws its shadow. */
void fn_1_34A8(HU3D_MODEL *model, Mtx *volatile mtx)
{
    void *hook;

    Hu3DModelObjDrawInit();
    hook = model->hookData;
    fn_1_34F0(hook, mtx);
}

void fn_1_34F0(M779SHOT *thisP, Mtx *mtx)
{
    fn_1_3520(thisP, mtx);
}

#pragma dont_inline off
/* Shot shadow: a dark fan on the floor (y -2) under the shot on the radius 40 ring, alpha 128 * shadow. */
void fn_1_3520(M779SHOT *thisP, Mtx *volatile mtx)
{
    s32 i;
    s32 alpha;

    if (thisP->shadow < 0.0f) {
        return;
    }
    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    GXSetNumTevStages(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetCullMode(GX_CULL_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetZMode(GX_TRUE, GX_GEQUAL, GX_FALSE);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    alpha = 128.0f * thisP->shadow;
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 34);
    GXPosition3f32(thisP->pos.x, -2.0f, thisP->pos.z);
    GXColor4u8(0, 0, 0, alpha);
    for (i = 0; i < 33; i++) {
        GXPosition3f32(thisP->pos.x + lbl_1_bss_4C[i].x, -2.0f, thisP->pos.z + lbl_1_bss_4C[i].z);
        GXColor4u8(0, 0, 0, 0);
    }
}
#pragma dont_inline reset

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_37BC(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_34 = NULL;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

void fn_1_3818(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_3878(tmp2, end, func);
}

void fn_1_3878(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: the item list, destroyed at exit. */
void fn_1_38D8(void)
{
    LNODE *l = &lbl_1_bss_1E8;
    LNODE *l2;

    fn_1_1EDB8((M782LNODE *)l);
    l2 = l;
    fn_1_1379C(l2, fn_1_3930, lbl_1_bss_1DC);
}
#pragma dont_inline off

void *fn_1_3930(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

/* Second ring constructor: circle of radius 50 in lbl_1_bss_1FC, four children at the corners, a 2-7 s timer. */
M779POOL *fn_1_3988(M779POOL *thisP)
{
    static const Vec corners[4] = {
        { -490.0f, 1085.0f, 630.0f },
        { 490.0f, 1085.0f, 630.0f },
        { -490.0f, 1085.0f, -630.0f },
        { 490.0f, 1085.0f, -630.0f },
    };
    M725LISTENER *b2 = &thisP->base;
    LNODE *node = (LNODE *)b2;
    u8 *self;
    s32 i;
    s32 j;
    void *child;
    f32 deg;
    f32 rad;

    fn_1_1EDB8((M782LNODE *)node);
    b2->vtbl = lbl_1_data_2C;
    b2->phase = 0;
    fn_1_1EE7C((M782LNODE *)b2, (M782LNODE *)lbl_1_bss_4DC);
    self = (u8 *)&thisP->model;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_38 = self;
    thisP->base.vtbl = lbl_1_data_140;
    fn_1_20704(&thisP->model, 0x9d0003);
    fn_1_20BB0(&thisP->model, 1);
    for (i = 0; i < 33; i++) {
        deg = 360.0f * ((i & 31) / 32.0f) - 180.0f;
        deg += 90.0f;
        if (deg > 180.0f) {
            deg -= 360.0f;
        }
        rad = M_PI * deg / 180.0;
        lbl_1_bss_1FC[i].x = 50.0 * cos(rad);
        lbl_1_bss_1FC[i].y = 0.0f;
        lbl_1_bss_1FC[i].z = 50.0 * sin(rad);
    }
    for (j = 0; j < 4; j++) {
        child = fn_1_1396C(0xC0);
        if (child != 0) {
            child = fn_1_4B4C(child, &thisP->model, &corners[j], j);
        }
    }
    thisP->unk14 = 0;
    thisP->unk18 = 0;
    thisP->timer = fn_1_23358() * SecToFramesF32(5.0f) + SecToFramesF32(2.0f);
    lbl_1_bss_388[0] = lbl_1_bss_388[1] = lbl_1_bss_388[2] = lbl_1_bss_388[3] = lbl_1_bss_38C[0] = lbl_1_bss_38C[1] =
        lbl_1_bss_38C[2] = lbl_1_bss_38C[3] = 0;
    return thisP;
}

M779POOL *fn_1_3CA8(M779POOL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_140;
        fn_1_51BC();
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_20B68(&thisP->model, -1);
            }
        }
        if (&thisP->model != 0) {
            lbl_1_bss_38 = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_2C;
            if (thisP != 0) {
                fn_1_1EDC4(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* Random point on the floor: up to 440 units from the center in a random direction. */
void fn_1_3D6C(Vec *volatile out)
{
    Vec v;
    Mtx m;

    v.x = v.y = 0.0f;
    v.z = 440.0 * fn_1_23358();
    PSMTXRotRad(m, 'Y', 0.017453292f * (fn_1_232D4() * 360 - 180.0f));
    PSMTXMultVec(m, &v, out);
}

#pragma dont_inline off
static inline void *WallsInstance(void)
{
    return lbl_1_bss_20;
}

static inline u8 *WallsGet(void)
{
    return (u8 *)WallsInstance();
}

/* Places the two walls: random points up to 440 from the center, left one at x <= -1, right one at x >= 1,
   pushed apart symmetrically to at least 400 units. */
void fn_1_3E24(void)
{
    Mtx m1;
    Mtx m2;
    Vec a;
    Vec b;
    Vec v1;
    Vec v2;
    f64 dx;
    f64 dz;
    f64 nx;
    f64 nz;
    f64 dist;
    f64 mx;
    f64 mz;

    v1.x = v1.y = 0.0f;
    v1.z = 440.0 * fn_1_23358();
    PSMTXRotRad(m1, 'Y', 0.017453292f * (fn_1_232D4() * 360 - 180.0f));
    PSMTXMultVec(m1, &v1, &a);
    v2.x = v2.y = 0.0f;
    v2.z = 440.0 * fn_1_23358();
    PSMTXRotRad(m2, 'Y', 0.017453292f * (fn_1_232D4() * 360 - 180.0f));
    PSMTXMultVec(m2, &v2, &b);
    a.x = -M779Absf(a.x);
    b.x = M779Absf(b.x);
    if (a.x > -1.0f) {
        a.x = -1.0f;
    }
    if (b.x < 1.0f) {
        b.x = 1.0f;
    }
    dx = a.x - b.x;
    dz = a.z - b.z;
    dist = sqrt(dx * dx + dz * dz);
    if (dist < 400.0) {
        nx = 400.0 * dx / dist;
        nz = 400.0 * dz / dist;
        mx = 0.5 * (a.x + b.x);
        mz = 0.5 * (a.z + b.z);
        nx *= 0.5;
        nz *= 0.5;
        b.x = mx - nx;
        b.z = mz - nz;
        a.x = mx + nx;
        a.z = mz + nz;
    }
    fn_1_2D0(WallsGet(), &a, 0);
    fn_1_2D0(WallsGet(), &b, 1);
}

static inline void PlaceWalls(void)
{
    Mtx m2;
    Mtx m1;
    Vec v2;
    Vec v1;
    Vec a;
    Vec b;
    f64 dx;
    f64 dz;
    f64 nx;
    f64 nz;
    f64 dist;
    f64 mx;
    f64 mz;

    v1.x = v1.y = 0.0f;
    v1.z = 440.0 * fn_1_23358();
    PSMTXRotRad(m1, 'Y', 0.017453292f * (fn_1_232D4() * 360 - 180.0f));
    PSMTXMultVec(m1, &v1, &a);
    v2.x = v2.y = 0.0f;
    v2.z = 440.0 * fn_1_23358();
    PSMTXRotRad(m2, 'Y', 0.017453292f * (fn_1_232D4() * 360 - 180.0f));
    PSMTXMultVec(m2, &v2, &b);
    a.x = -M779Absf(a.x);
    b.x = M779Absf(b.x);
    if (a.x > -1.0f) {
        a.x = -1.0f;
    }
    if (b.x < 1.0f) {
        b.x = 1.0f;
    }
    dx = a.x - b.x;
    dz = a.z - b.z;
    dist = sqrt(dx * dx + dz * dz);
    if (dist < 400.0) {
        nx = 400.0 * dx / dist;
        nz = 400.0 * dz / dist;
        mx = 0.5 * (a.x + b.x);
        mz = 0.5 * (a.z + b.z);
        nx *= 0.5;
        nz *= 0.5;
        b.x = mx - nx;
        b.z = mz - nz;
        a.x = mx + nx;
        a.z = mz + nz;
    }
    fn_1_2D0(WallsGet(), &a, 0);
    fn_1_2D0(WallsGet(), &b, 1);
}

/* Pool update during play: after the timer, raises every item box (bss_388), waits until all are up and
   then until all are back (bss_38C), moves the walls, and after 2 s restarts with a 5-10 s timer. */
void fn_1_43B4(M779POOL *thisP)
{
    s32 mode;

    mode = fn_1_1F9F0();
    if (mode == 2) {
        switch (thisP->unk14) {
        case 0:
            thisP->unk18++;
            if (thisP->unk18 > thisP->timer) {
                lbl_1_bss_388[0] = lbl_1_bss_388[1] = lbl_1_bss_388[2] = lbl_1_bss_388[3] = 1;
                thisP->unk14 = 1;
            }
            break;
        case 1:
            if (!lbl_1_bss_388[0] && !lbl_1_bss_388[1] && !lbl_1_bss_388[2] && !lbl_1_bss_388[3]) {
                thisP->unk14 = 2;
            }
            break;
        case 2:
            if (lbl_1_bss_38C[0] && lbl_1_bss_38C[1] && lbl_1_bss_38C[2] && lbl_1_bss_38C[3]) {
                thisP->unk18 = 0;
                thisP->unk14 = 3;
                PlaceWalls();
            }
            break;
        case 3:
            thisP->unk18++;
            if (thisP->unk18 > SecToFramesF32(2.0f)) {
                thisP->unk14 = 0;
                thisP->unk18 = 0;
                thisP->timer = fn_1_23358() * SecToFramesF32(5.0f) + SecToFramesF32(5.0f);
                lbl_1_bss_38C[0] = lbl_1_bss_38C[1] = lbl_1_bss_38C[2] = lbl_1_bss_38C[3] = 0;
            }
            break;
        }
    }
    fn_1_5350();
}
#pragma dont_inline reset

/* Phase handler: every phase finishes at once. */
void fn_1_4B24(M725FIELD *thisP, s32 phase)
{
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            break;
        case 4:
            break;
    }
}
#pragma dont_inline reset

/* Vector buffer owners: free the buffer, then the object itself. */
M784INTVEC *fn_1_4EB0(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_13A6C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

M784INTVEC *fn_1_4F44(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_13A6C(d);
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* DRAFT: adapted from a similar function (REL:fn_1_76D0, 65% similar); behavior not verified. */
#pragma dont_inline off

/* Item box constructor: models, hooks to the body's hands, motions, draw hook, faces the arena center. */
M779ITEMBOX *fn_1_4B4C(M779ITEMBOX *thisP, M784MODELREC *src, const Vec *pos, s32 idx)
{
    static const s32 lidData[4] = { 0x9d000b, 0x9d000c, 0x9d0009, 0x9d000a };
    LNODE *node = &thisP->node;
    M784S16VEC *mv;
    M784S16VEC *v;
    HU3D_MODEL *hm;
    M784DELEGATE st;
    f32 ang;

    fn_1_1EDB8((M782LNODE *)node);
    mv = &thisP->motions;
    v = mv;
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    fn_1_20704(&thisP->part[0], 0x9d000d);
    fn_1_20A04(&thisP->part[1], src);
    fn_1_20A04(&thisP->part[2], src);
    fn_1_20704(&thisP->part[3], lidData[idx]);
    thisP->idx = idx;
    thisP->pos = *pos;
    thisP->phase = idx * 90;
    thisP->unk70 = 0;
    thisP->unk78 = 1;
    thisP->scale = 1.0f;
    fn_1_1EE7C((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_39C);
    thisP->motNo = -1;
    fn_1_20F44(&thisP->part[0], 4);
    fn_1_20BE8(&thisP->part[0], 1);
    fn_1_20BE8(&thisP->part[0], 0x40000);
    fn_1_20F44(&thisP->part[1], 4);
    fn_1_20BE8(&thisP->part[1], 1);
    fn_1_20F44(&thisP->part[2], 4);
    fn_1_20BE8(&thisP->part[2], 1);
    fn_1_20F44(&thisP->part[3], 1);
    fn_1_20BB0(&thisP->part[3], 0x40000001);
    fn_1_20BB0(&thisP->part[3], 0x40000040);
    Hu3DModelHookSet(ModelRecId(&thisP->part[0]), lbl_1_data_BC, ModelRecId(&thisP->part[1]));
    Hu3DModelHookSet(ModelRecId(&thisP->part[0]), lbl_1_data_C7, ModelRecId(&thisP->part[2]));
    thisP->motions.count = 0;
    fn_1_707C(&thisP->motions, 3);
    fn_1_5124((M779CHAR *)thisP, 0x9d000e);
    fn_1_5124((M779CHAR *)thisP, 0x9d000f);
    fn_1_5124((M779CHAR *)thisP, 0x9d0010);
    thisP->model = Hu3DHookFuncCreate(fn_1_6818);
    Hu3DModelLayerSet(thisP->model, 2);
    hm = &Hu3DData[thisP->model];
    hm->hookData = thisP;
    ang = M725_RAD2DEG(atan2(thisP->pos.x, -thisP->pos.z));
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0 - ang;
    thisP->rot.z = 0.0f;
    thisP->ang = -ang;
    thisP->offset.x = 0.0f;
    thisP->offset.y = 0.0f;
    thisP->offset.z = 0.0f;
    fn_1_55B8((struct M779MotObj_s *)thisP, 0, 0);
    st = lbl_1_data_B0;
    thisP->state = st;
    return thisP;
}
#pragma dont_inline reset

/* Item box destructor. */
M779ITEMBOX *fn_1_4FD0(M779ITEMBOX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (&thisP->part[3] != 0) {
            if (&thisP->part[3] != 0) {
                fn_1_20B68(&thisP->part[3], -1);
            }
        }
        if (&thisP->part[2] != 0) {
            if (&thisP->part[2] != 0) {
                fn_1_20B68(&thisP->part[2], -1);
            }
        }
        if (&thisP->part[1] != 0) {
            if (&thisP->part[1] != 0) {
                fn_1_20B68(&thisP->part[1], -1);
            }
        }
        if (&thisP->part[0] != 0) {
            if (&thisP->part[0] != 0) {
                fn_1_20B68(&thisP->part[0], -1);
            }
        }
        if (&thisP->motions != 0) {
            if (&thisP->motions != 0) {
                if (&thisP->motions != 0) {
                    u16 *const *p = &thisP->motions.data;

                    if (*p != 0) {
                        u16 **q = &thisP->motions.data;
                        u16 *d = *q;

                        fn_1_13A6C(d);
                    }
                }
            }
        }
        if (thisP != 0) {
            fn_1_1EDC4(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}


static inline u8 ItemBoxListEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

/* Deletes every item box. */
#pragma dont_inline off
void fn_1_51BC(void)
{
    while (!ItemBoxListEmpty(&lbl_1_bss_39C)) {
        u16 *d;
        LNODE *t1 = lbl_1_bss_39C.prev;
        LNODE *node = t1;
        M779ITEMBOX *it = (M779ITEMBOX *)node;

        if (it != 0) {
            Hu3DModelKill(it->model);
            if (&it->part[3] != 0) {
                if (&it->part[3] != 0) {
                    fn_1_20B68(&it->part[3], -1);
                }
            }
            if (&it->part[2] != 0) {
                if (&it->part[2] != 0) {
                    fn_1_20B68(&it->part[2], -1);
                }
            }
            if (&it->part[1] != 0) {
                if (&it->part[1] != 0) {
                    fn_1_20B68(&it->part[1], -1);
                }
            }
            if (&it->part[0] != 0) {
                if (&it->part[0] != 0) {
                    fn_1_20B68(&it->part[0], -1);
                }
            }
            if (&it->motions != 0) {
                if (&it->motions != 0) {
                    if (&it->motions != 0) {
                        u16 **p = &it->motions.data;

                        if (*p != 0) {
                            u16 **q = &it->motions.data;
                            d = *q;

                            fn_1_13A6C(d);
                        }
                    }
                }
            }
            if (it != 0) {
                fn_1_1EDC4(&it->node, 0);
            }
            fn_1_13A6C(it);
        }
    }
}
#pragma dont_inline reset

/* Loads a joint motion from a data file and appends it to the model's motion list. */
s16 fn_1_5124(M779CHAR *thisP, s32 volatile dataNum)
{
    s16 model = (s16)(s32)thisP->model;
    s16 mot = Hu3DJointMotion(model, HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    u16 **dp = &thisP->motions.data;
    u16 *at = *dp + thisP->motions.count;

    fn_1_6CCC(&thisP->motions, at, 1, (u16 *)&mot);
    return mot;
}

void fn_1_5350(void)
{
    fn_1_71FC(&lbl_1_bss_39C, fn_1_5380);
}

/* Item box model sync: bobs the body up and down, places the lid below it, grows the held items to full size. */
void fn_1_53CC(M779ITEMBOX *thisP)
{
    f32 rad;
    Vec lid;

    thisP->drawPos.x = thisP->pos.x;
    thisP->drawPos.y = thisP->pos.y;
    thisP->drawPos.z = thisP->pos.z;
    thisP->phase += 90.0f / SecToFramesF32(1.0f);
    if (thisP->phase > 180.0f) {
        thisP->phase -= 360.0f;
    }
    rad = M_PI * thisP->phase / 180.0;
    thisP->drawPos.y += 50.0 * sin(rad);
    thisP->drawPos.x += thisP->offset.x;
    thisP->drawPos.z += thisP->offset.z;
    fn_1_20D60(&thisP->part[0], &thisP->rot);
    fn_1_20CD0(&thisP->part[0], &thisP->drawPos);
    lid = thisP->offset;
    lid.y = thisP->drawPos.y - 85.0f;
    fn_1_20CD0(&thisP->part[3], &lid);
    if (thisP->unk78) {
        thisP->scale += 1.0 / fn_1_11B8(0.2);
        if (thisP->scale > 1.0f) {
            thisP->scale = 1.0f;
        }
        fn_1_20F0C(&thisP->part[1], thisP->scale);
        fn_1_20F0C(&thisP->part[2], thisP->scale);
    }
}

/* DRAFT: adapted from a similar function (REL:fn_1_150A4, 85% similar); behavior not verified. */
/* Item update: runs the state, then syncs the model. */
#pragma dont_inline on
void fn_1_5380(register M779ITEMBOX *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x14
        bl __ptmf_scall
        nop
    }
    fn_1_53CC(thisP);
    asm { /* MATCH HACK */
        lwz r3, thisP->unk70
        addi r0, r3, 1
        stw r0, thisP->unk70
    }
}

/* Motion owner (small variant): blends the model to motion motIdx, looping unless loop is 0. */
typedef struct M779MotObj_s {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ M784S16VEC motions;
    /* 0x14 */ M784DELEGATE state;
    /* 0x20 */ s32 motNo;
    /* 0x24 */ M784MODELREC model;
    /* 0x28 */ u8 pad28[0x1C];
    /* 0x44 */ f32 height;
    /* 0x48 */ u8 pad48[0x14];
    /* 0x5C */ f32 ang;
    /* 0x60 */ u8 pad60[4];
    /* 0x64 */ f32 target;
    /* 0x68 */ u8 pad68[0x18];
    /* 0x80 */ s32 unk80;
    /* 0x84 */ s32 timer;
    /* 0x88 */ f32 turn;
} M779MOTOBJ;

static inline s16 MotObjModel(M779MOTOBJ *k)
{
    return (s16)(s32)k->model.model; // MATCH HACK
}

#pragma dont_inline off
static void fn_1_20BE8_55B8(s16 model, s32 attr)
{
    Hu3DModelAttrReset(model, attr);
}

void fn_1_55B8(M779MOTOBJ *thisP, s32 motIdx, u8 loop)
{
    if (thisP->motNo != motIdx) {
        s16 model = MotObjModel(thisP);
        s16 *m = (s16 *)fn_1_6C54(&thisP->motions, motIdx);
        s16 mot = *m;
        u32 attr;

        fn_1_20BE8_55B8(model, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        Hu3DMotionShiftSet(model, mot, 0.0f, 8.0f, attr);
        thisP->motNo = motIdx;
    }
}

/* Idle state: sinks to height 85, waits for game mode 2 to start the timer and switch to the data_D4 state,
   and returns to motion 0. */
void fn_1_5674(M779MOTOBJ *thisP)
{
    s32 mode;
    M784DELEGATE st;

    thisP->height = thisP->height - 1000.0 / fn_1_11B8(4.0);
    if (thisP->height < 85.0) {
        thisP->height = 85.0f;
    }
    mode = fn_1_1F9F0();
    if (mode == 2) {
        thisP->unk80 = 1;
        thisP->timer = fn_1_23358() * SecToFramesF32(1.0f) + SecToFramesF32(0.25f);
        st = lbl_1_data_D4;
        thisP->state = st;
    }
    if (thisP->motNo != 0) {
        s16 model = MotObjModel(thisP);
        s16 *m = (s16 *)fn_1_6C54(&thisP->motions, 0);
        s16 mot = *m;

        fn_1_20BE8_55B8(model, 0x40000002);
        Hu3DMotionShiftSet(model, mot, 0.0f, 8.0f, 0x40000001);
        thisP->motNo = 0;
    }
}

/* Picks the next idle action: hide at game end (mode 3), react to a hit flag, else wait or turn toward a
   target (fn_1_BB14 or fn_1_BA60) or a random nearby yaw. */
void fn_1_580C(M779ITEMBOX *thisP)
{
    s32 mode;
    Vec to;
    f32 dx;
    f32 dz;

    mode = fn_1_1F9F0();
    if (mode == 3) {
        fn_1_20BE8(&thisP->part[1], 1);
        fn_1_20BE8(&thisP->part[2], 1);
        thisP->scale = 1.0f;
        {
            M784DELEGATE st = lbl_1_data_E0;

            thisP->state = st;
        }
    } else if (lbl_1_bss_388[thisP->idx]) {
        thisP->timer = 0;
        lbl_1_bss_388[thisP->idx] = 0;
        {
            M784DELEGATE st = lbl_1_data_EC;

            thisP->state = st;
        }
    } else {
        switch (thisP->mode) {
        case 0:
            thisP->mode = (fn_1_232D4() & 1) + 1;
            break;
        case 1:
            thisP->mode = (fn_1_232D4() & 1) * 2;
            break;
        case 2:
            thisP->mode = fn_1_232D4() & 1;
            break;
        }
        switch (thisP->mode) {
        case 0:
            thisP->timer = 0;
            thisP->unk74 = 0;
            {
                M784DELEGATE st = lbl_1_data_F8;

                thisP->state = st;
            }
            break;
        case 1:
            thisP->timer = fn_1_23358() * SecToFramesF32(0.75f) + SecToFramesF32(0.5f);
            {
                M784DELEGATE st = lbl_1_data_104;

                thisP->state = st;
            }
            break;
        case 2:
            if (fn_1_BB14(&to, &thisP->pos)) {
                dx = to.x - thisP->pos.x;
                dz = to.z - thisP->pos.z;
                thisP->target = M725_RAD2DEG(atan2(dx, dz));
            } else if ((fn_1_232D4() & 3) == 0) {
                fn_1_BA60(&to);
                dx = to.x - thisP->pos.x;
                dz = to.z - thisP->pos.z;
                thisP->target = M725_RAD2DEG(atan2(dx, dz));
            } else {
                thisP->target = thisP->ang + (70.0f * fn_1_23358() - 35.0f);
            }
            thisP->timer = fn_1_23358() * SecToFramesF32(1.0f) + SecToFramesF32(0.25f);
            thisP->turn = (1.0 / 60.0) * (50.0 + 400.0 * fn_1_23358());
            {
                M784DELEGATE st = lbl_1_data_110;

                thisP->state = st;
            }
            break;
        }
    }
}

/* Counts the timer down (running fn_1_580C when it runs out) and returns to motion 0 if not already there. */
void fn_1_5C58(M779MOTOBJ *thisP)
{
    if (--thisP->timer < 0) {
        fn_1_580C(thisP);
    }
    if (thisP->motNo != 0) {
        s16 model = MotObjModel(thisP);
        s16 *m = (s16 *)fn_1_6C54(&thisP->motions, 0);
        s16 mot = *m;

        fn_1_20BE8_55B8(model, 0x40000002);
        Hu3DMotionShiftSet(model, mot, 0.0f, 8.0f, 0x40000001);
        thisP->motNo = 0;
    }
}

/* Turns ang toward target, then runs fn_1_580C once the remaining difference is small or the timer ends. */
void fn_1_5D14(M779MOTOBJ *thisP)
{
    thisP->ang = thisP->ang + fn_1_1408(thisP->target, thisP->ang, thisP->turn);
    if (fabs(fn_1_1350(thisP->target, thisP->ang)) < 1.0 || --thisP->timer < 0) {
        fn_1_580C(thisP);
    }
    if (thisP->motNo != 0) {
        s16 model = MotObjModel(thisP);
        s16 *m = (s16 *)fn_1_6C54(&thisP->motions, 0);
        s16 mot = *m;

        fn_1_20BE8_55B8(model, 0x40000002);
        Hu3DMotionShiftSet(model, mot, 0.0f, 8.0f, 0x40000001);
        thisP->motNo = 0;
    }
}
/* Slides the box outward along its corner direction (speeding up) until offset.x reaches 1000, then flags
   the corner in lbl_1_bss_38C. */
void fn_1_5E48(M779ITEMBOX *thisP)
{
    static const Vec dirs[4] = {
        { -1.0f, 0.0f, 1.0f },
        { 1.0f, 0.0f, 1.0f },
        { -1.0f, 0.0f, -1.0f },
        { 1.0f, 0.0f, -1.0f },
    };
    s32 mode;
    f32 x;
    f32 speed;
    f32 dist;

    mode = fn_1_1F9F0();
    if (mode == 3) {
        fn_1_20BE8(&thisP->part[1], 1);
        fn_1_20BE8(&thisP->part[2], 1);
        thisP->scale = 1.0f;
        {
            M784DELEGATE st = lbl_1_data_11C;

            thisP->state = st;
        }
        return;
    }
    x = thisP->offset.x;
    if (x < 0.0f) {
        dist = -x;
    } else {
        dist = x;
    }
    if (dist < 1000.0f) {
        thisP->timer++;
        speed = 100.0f * thisP->timer / fn_1_11B8(1.0);
        thisP->offset.x += speed * dirs[thisP->idx].x;
        thisP->offset.z += speed * dirs[thisP->idx].z;
    } else {
        lbl_1_bss_38C[thisP->idx] = 1;
        {
            M784DELEGATE st = lbl_1_data_128;

            thisP->state = st;
        }
    }
    if (thisP->motNo != 0) {
        s16 model = MotObjModel((M779MOTOBJ *)thisP);
        s16 *m = (s16 *)fn_1_6C54(&thisP->motions, 0);
        s16 mot = *m;

        fn_1_20BE8_55B8(model, 0x40000002);
        Hu3DMotionShiftSet(model, mot, 0.0f, 8.0f, 0x40000001);
        thisP->motNo = 0;
    }
}

/* Slides the box back to its corner (offset decays by a quarter second time constant); once home, picks
   the next action. */
void fn_1_60C4(M779ITEMBOX *thisP)
{
    s32 mode;
    f32 x;
    f32 z;
    f32 ax;
    f32 az;

    mode = fn_1_1F9F0();
    if (mode == 3) {
        fn_1_20BE8(&thisP->part[1], 1);
        fn_1_20BE8(&thisP->part[2], 1);
        thisP->scale = 1.0f;
        {
            M784DELEGATE st = lbl_1_data_134;

            thisP->state = st;
        }
    } else if (lbl_1_bss_38C[thisP->idx] == 0) {
        thisP->offset.x -= thisP->offset.x / SecToFramesF32(0.25f);
        thisP->offset.z -= thisP->offset.z / SecToFramesF32(0.25f);
        x = thisP->offset.x;
        if (x < 0.0f) {
            ax = -x;
        } else {
            ax = x;
        }
        if (ax < 1.0f) {
            z = thisP->offset.z;
            if (z < 0.0f) {
                az = -z;
            } else {
                az = z;
            }
            if (az < 1.0f) {
                thisP->offset.x = thisP->offset.z = 0.0f;
                fn_1_580C(thisP);
            }
        }
        if (thisP->motNo != 0) {
            s16 model = MotObjModel((M779MOTOBJ *)thisP);
            s16 *m = (s16 *)fn_1_6C54(&thisP->motions, 0);
            s16 mot = *m;

            fn_1_20BE8_55B8(model, 0x40000002);
            Hu3DMotionShiftSet(model, mot, 0.0f, 8.0f, 0x40000001);
            thisP->motNo = 0;
        }
    }
}

static inline void *RingInstance(void)
{
    return lbl_1_bss_34;
}

static inline M725STAGE *RingGet(void)
{
    return (M725STAGE *)RingInstance();
}

/* Throw: fires a shot from the right hand after 20 frames and from the left hand after 34, then returns
   to idle when the motion ends. */
void fn_1_6308(M779ITEMBOX *thisP)
{
    Vec l;
    Vec r;

    fn_1_22088(&thisP->part[0]);
    fn_1_21A14(&thisP->part[0], lbl_1_data_BC, &l);
    fn_1_21A14(&thisP->part[0], lbl_1_data_C7, &r);
    switch (thisP->unk74) {
    case 0:
        thisP->prevL.x = l.x;
        thisP->prevL.y = l.y;
        thisP->prevL.z = l.z;
        thisP->prevR.x = r.x;
        thisP->prevR.y = r.y;
        thisP->prevR.z = r.z;
        thisP->unk8C = thisP->unk8D = 0;
        thisP->unk74++;
        break;
    case 1:
        if (thisP->timer > fn_1_11B8(20.0 / 60.0)) {
            fn_1_20BB0(&thisP->part[2], 1);
            fn_1_2658(RingGet(), &r, thisP->rot.y);
            fn_1_10B54(1, 0x788, &r);
            thisP->unk74++;
        }
        break;
    case 2:
        if (thisP->timer > fn_1_11B8(34.0 / 60.0)) {
            fn_1_20BB0(&thisP->part[1], 1);
            fn_1_2658(RingGet(), &l, thisP->rot.y);
            fn_1_10B54(1, 0x788, &l);
            thisP->unk74++;
        }
        break;
    case 3:
        if (Hu3DMotionEndCheck(ModelRecId(&thisP->part[0]))) {
            fn_1_20BE8(&thisP->part[1], 1);
            fn_1_20BE8(&thisP->part[2], 1);
            thisP->scale = 1.0f;
            thisP->scale = 0.0f;
            fn_1_580C(thisP);
        }
        break;
    }
    thisP->curL.x = l.x;
    thisP->curL.y = l.y;
    thisP->curL.z = l.z;
    thisP->curR.x = r.x;
    thisP->curR.y = r.y;
    thisP->curR.z = r.z;
    thisP->timer++;
    if (thisP->motNo != 1) {
        s16 model = MotObjModel((M779MOTOBJ *)thisP);
        s16 *m = (s16 *)fn_1_6C54(&thisP->motions, 1);
        s16 mot = *m;

        fn_1_20BE8_55B8(model, 0x40000002);
        Hu3DMotionShiftSet(model, mot, 0.0f, 8.0f, 0);
        thisP->motNo = 1;
    }
}

/* Settles the box back to its corner after being hit, playing motion 2 once home. */

void fn_1_65F8(M779ITEMBOX *thisP)
{
    s16 model;
    s16 model2;
    s16 *m;
    s16 *m2;
    s16 mot;
    s16 mot2;

    thisP->offset.x -= thisP->offset.x / SecToFramesF32(0.25f);
    thisP->offset.z -= thisP->offset.z / SecToFramesF32(0.25f);
    if (M779Absf(thisP->offset.x) < 1.0f && M779Absf(thisP->offset.z) < 1.0f) {
        thisP->offset.x = thisP->offset.z = 0.0f;
        if (thisP->motNo != 2) {
            model = MotObjModel((M779MOTOBJ *)thisP);
            m = (s16 *)fn_1_6C54(&thisP->motions, 2);
            mot = *m;
            fn_1_20BE8_55B8(model, 0x40000002);
            Hu3DMotionShiftSet(model, mot, 0.0f, 8.0f, 0x40000001);
            thisP->motNo = 2;
        }
    } else if (thisP->motNo != 0) {
        model2 = MotObjModel((M779MOTOBJ *)thisP);
        m2 = (s16 *)fn_1_6C54(&thisP->motions, 0);
        mot2 = *m2;
        fn_1_20BE8_55B8(model2, 0x40000002);
        Hu3DMotionShiftSet(model2, mot2, 0.0f, 8.0f, 0x40000001);
        thisP->motNo = 0;
    }
}
#pragma dont_inline reset

void fn_1_6818(HU3D_MODEL *model, Mtx *volatile mtx)
{
    void *hook;

    Hu3DModelObjDrawInit();
    hook = model->hookData;
    fn_1_6860(hook, mtx);
}

void fn_1_6860(M779ITEMBOX *thisP, Mtx *mtx)
{
    fn_1_6890(thisP, mtx);
}

#pragma dont_inline off
/* Draws the box's shadow: a black fan (alpha 160 in the middle, 0 at the rim) on the radius 50 ring. */
void fn_1_6890(M779ITEMBOX *thisP, Mtx *volatile mtx)
{
    s32 i;

    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    GXSetNumTevStages(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetCullMode(GX_CULL_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetZMode(GX_TRUE, GX_LESS, GX_FALSE);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 34);
    GXPosition3f32(thisP->drawPos.x, 15.0f + thisP->drawPos.y, thisP->drawPos.z);
    GXColor4u8(0, 0, 0, 160);
    for (i = 0; i < 33; i++) {
        GXPosition3f32(thisP->drawPos.x + lbl_1_bss_1FC[i].x, 15.0f + thisP->drawPos.y, thisP->drawPos.z + lbl_1_bss_1FC[i].z);
        GXColor4u8(0, 0, 0, 0);
    }
}
#pragma dont_inline reset

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_6B1C(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_38 = NULL;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

M784INTVEC *fn_1_6B78(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_13A6C(d);
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

void *fn_1_6BFC(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

/* vector<s16>::at(idx) (motion table of a player). */
s16 *fn_1_6C54(M784S16VEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    {
        s16 **dp = (s16 **)&thisP->data;

        return *dp + idx;
    }
}
#pragma dont_inline off

/* vector<s16>::insert(pos, n, value). */
#pragma cplusplus on
namespace std {
namespace __fn_1_6CCC {
extern "C" char lbl_1_data_18F[];
extern "C" char lbl_1_data_172[];
extern "C" void fn_1_6CCC(__vector<u16, lbl_1_data_18F> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_172);
        }
        if (self->size_ + count <= self->capacity()) {
            u16 *last = self->end();
            u32 tail = last - position;
            const u16 *source = &value;
            if (last - (tail - count) <= source && source < last) {
                source += count;
            }
            if (tail != 0) {
                copy_backward(position, last, last + count);
            }
            fill_n(position, count, *source);
            self->size_ += count;
        } else {
            u32 index = position - self->begin();
            u16 *old = self->storage_ref();
            u32 newSize = self->size_ + count;
            u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
            while (newSize > newCapacity) {
                if (newCapacity < limit / 2) {
                    newCapacity *= 2;
                } else {
                    newCapacity = limit;
                }
            }
            self->storage_ref() = self->allocator_ref().allocate(newCapacity);
            fill_n(self->storage_ref() + index, count, value);
            if (old) {
                copy(old, old + index, self->storage_ref());
                copy(old + index, old + self->size_, self->storage_ref() + index + count);
                self->allocator_ref().deallocate(old, self->capacity_ref());
            }
            self->size_ = newSize;
            self->capacity_ref() = newCapacity;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<u16>::reserve(n) for the motion table. */
#pragma cplusplus on
namespace std {
namespace __fn_1_707C {
extern "C" char lbl_1_data_1A9[];
extern "C" void fn_1_707C(__vector<u16, __fn_1_6CCC::lbl_1_data_18F> *self, u32 n)
{
    if (n > self->capacity_ref()) {
        if (n > self->max_size()) {
            __msl_error(lbl_1_data_1A9);
        }
        u16 *old = self->storage_ref();
        self->storage_ref() = self->allocator_ref().allocate(n);
        if (old) {
            copy(old, old + self->size_, self->storage_ref());
            self->allocator_ref().deallocate(old, self->capacity_ref());
        }
        self->capacity_ref() = n;
    }
}
}
}
#pragma cplusplus reset

void *fn_1_71A4(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

void fn_1_71FC(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_725C(tmp2, end, func);
}

void fn_1_725C(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* DRAFT: adapted from a similar function (REL:fn_1_BC60, 92% similar); behavior not verified. */
/* Static initializer: player timing constants, the player list and the rise speed. */
void fn_1_72BC(void)
{
    LNODE *l;
    LNODE *l2;

    lbl_1_bss_1F0 = fn_1_22C0(2);
    lbl_1_bss_1F4 = 210;
    lbl_1_bss_1F8 = 210;
    l = &lbl_1_bss_39C;
    fn_1_1EDB8((M782LNODE *)l);
    l2 = l;
    fn_1_1379C(l2, fn_1_71A4, lbl_1_bss_390);
}

void ObjectSetup(void)
{
    M725GAME *game = fn_1_1396C(sizeof(M725GAME));
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_1D40(game);
    }
    shell = &game->shell;
    fn_1_1FC3C(shell, 1, 0x2000);
}

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_73A8(void)
{
    lbl_1_bss_3A8 = fn_1_22C0(2);
    lbl_1_bss_3AC = (s32)fn_1_11B8(3.5);
    lbl_1_bss_3B0 = (s32)fn_1_11B8(3.5);
}

/* DRAFT: adapted from a similar function (REL:fn_1_29C0, 97% similar); behavior not verified. */
/* Camera ctor: registers the listener, sets up camera 1 and the shadow caster. */
M725CAMERA *fn_1_7428(M725CAMERA *thisP)
{
    M725LISTENER *b2 = &thisP->base;
    LNODE *node = (LNODE *)b2;
    u8 *self;
    void *shadow;

    fn_1_1EDB8((M782LNODE *)node);
    b2->vtbl = lbl_1_data_2C;
    b2->phase = 0;
    fn_1_1EE7C((M782LNODE *)b2, (M782LNODE *)lbl_1_bss_4DC);
    self = (u8 *)&thisP->look;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_3C = (M725CAMERA *)self;
    thisP->base.vtbl = lbl_1_data_204;
    thisP->time = 0;
    thisP->state = lbl_1_data_1C8;
    thisP->unk44 = 0;
    thisP->camModel = -1;
    fn_1_16FDC(&thisP->shadowLook);
    Hu3DCameraCreate(1);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_16354(&thisP->shadowLook.look, (M784POSE *)&lbl_1_rodata_310);
    shadow = fn_1_1396C(0x1C4);
    if (shadow != 0) {
        shadow = fn_1_24224(shadow, 1, (Vec *)&lbl_1_rodata_32C, 5.0f);
    }
    thisP->shadow = shadow;
    return thisP;
}

#pragma cplusplus on
/* C++ view of a listed object with a vtable after its list node: `delete` gives the virtual deleting dtor call. */
class M779VObj {
public:
    void *link[2];
    virtual ~M779VObj() = 0;
};
#pragma cplusplus reset
#pragma cplusplus on
extern "C" M725CAMERA *fn_1_755C(M725CAMERA *self, s16 del)
{
    if (self != 0) {
        self->base.vtbl = lbl_1_data_204;
        delete (M779VObj *)self->shadow;
        if (&self->look != 0) {
            lbl_1_bss_3C = NULL;
        }
        if (self != 0) {
            self->base.vtbl = lbl_1_data_2C;
            if (self != 0) {
                fn_1_1EDC4(&self->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_13A6C(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Intro state: when the camera motion ends, keeps its final view and goes idle (phase 0 done). */
void fn_1_7628(M725CAMERA *thisP)
{
    if (Hu3DMotionEndCheck(thisP->camModel)) {
        fn_1_7DCC(thisP);
        fn_1_1460C((M784CAMENT *)&thisP->look, 1);
        thisP->look.up.x = 0.0f;
        thisP->look.up.y = 1.0f;
        thisP->look.up.z = 0.0f;
        M784_SET_CB(thisP->state, lbl_1_data_1D4);
        thisP->base.phase &= ~1;
    }
}

static inline s32 *FocusListEnd(M781INTVEC *v)
{
    return v->data + v->count;
}

static inline void FocusListFree(s32 *data)
{
    fn_1_13A6C(data);
}

/* DRAFT: adapted from a similar function (REL:fn_1_2C90, 85% similar); behavior not verified. */
/* Unused variant of the camera update: refits the shadow to the four corner focus points. */
void fn_1_76E8(M725CAMERA *thisP)
{
    M741VPORT vp;
    M781INTVEC list;
    M781INTVEC *lp0;
    M781INTVEC *lp;
    M725FOCUS *f;
    s32 i;

    fn_1_155F4((M784VPORT *)&vp);
    fn_1_15700((M784VPORT *)&vp, 1);
    lp0 = &list;
    lp = lp0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    {
        Vec pts[8] = {
            { 700.0f, 0.0f, 0.0f }, { -700.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -700.0f }, { 0.0f, 0.0f, 700.0f },
            { 700.0f, 2500.0f, 0.0f }, { -700.0f, 2500.0f, 0.0f }, { 0.0f, 2500.0f, -700.0f }, { 0.0f, 2500.0f, 700.0f },
        };

        for (i = 0; i < 8; i++) {
            M725FOCUS *focus2;
            M725FOCUS *focus1;
            M725FOCUS *focus3;
            M725FOCUS *focus4;

            f = &lbl_1_bss_3B8[i];
            focus1 = f;
            focus2 = focus1;
            focus3 = focus2;
            focus3->pos.x = pts[i].x;
            focus3->pos.y = pts[i].y;
            focus3->pos.z = pts[i].z;
            focus4 = f;
            focus4->radius = 300.0f;
            VecInsert((M784INTVEC *)&list, FocusListEnd(&list), 1, (s32 *)&f);
        }
    }
    fn_1_246E8((M781SHADOW *)thisP->shadow, &list, 1);
    if (list.data != 0) {
        FocusListFree(list.data);
    }
}

/* Vector buffer owners: free the buffer, then the object itself. */
M784INTVEC *fn_1_7844(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_13A6C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

M784INTVEC *fn_1_78D8(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_13A6C(d);
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

void fn_1_7964(void)
{
}

void fn_1_7968(void)
{
}

/* Pan state: moves the camera 10% of the way to the overview each frame. */
void fn_1_796C(M725CAMERA *thisP)
{
    M784POSE from;
    M784POSE to;
    M784LOOK goal;
    static const Vec pos = { 0.0f, 900.0f, 1200.0f };
    static const Vec at = { 0.0f, 0.0f, 0.0f };

    goal.pos.x = pos.x;
    goal.pos.y = pos.y;
    goal.pos.z = pos.z;
    goal.target.x = at.x;
    goal.target.y = at.y;
    goal.target.z = at.z;
    goal.up.x = 0.0f;
    goal.up.y = 1.0f;
    goal.up.z = 0.0f;
    fn_1_163F4(&thisP->look, &from);
    fn_1_163F4(&goal, &to);
    fn_1_16458(&thisP->look, &from, &to, 0.1f);
    fn_1_145CC((M784CAMENT *)&thisP->look, 1);
}

/* fn_1_7A64 <- m784DLL:fn_1_AD80 (100%) */
void fn_1_7A64(M725CAMERA *thisP)
{
    M784_SET_CB(thisP->state, lbl_1_data_1E0);
}

/* DRAFT: adapted from a similar function (REL:fn_1_308C, 92% similar); behavior not verified. */
/* Phase handler: 0 plays the intro camera motion, 2 holds, 4 pans to the overview. */
void fn_1_7AA8(M725CAMERA *thisP, s32 phase)
{
    switch (phase) {
        case 0:
            fn_1_7D58(thisP);
            M784_SET_CB(thisP->state, lbl_1_data_1EC);
            break;
        case 1:
            thisP->base.phase &= ~(1L << phase);
            break;
        case 2:
            M784_SET_CB(thisP->state, lbl_1_data_1F8);
            thisP->base.phase &= ~(1L << phase);
            break;
        case 3:
            thisP->base.phase &= ~(1L << phase);
            break;
        case 4:
            thisP->base.phase &= ~(1L << phase);
            break;
    }
}

/* DRAFT: adapted from a similar function (REL:fn_1_31FC, 86% similar); behavior not verified. */
/* Per frame: refits the shadow to the four corner focus points, runs the state, updates the shadow view. */
#pragma cplusplus on
/* The state delegate is a C++ pointer to member function. */
class M779PtmfObj {};
typedef void (M779PtmfObj::*M779STATEFN)();
extern "C" void fn_1_7BE0(M725CAMERA *self)
{
    M741VPORT vp;
    M781INTVEC list;
    Vec *pt;
    M781INTVEC *lp0;
    M781INTVEC *lp;
    M725FOCUS *f;
    s32 i;

    fn_1_155F4((M784VPORT *)&vp);
    fn_1_15700((M784VPORT *)&vp, 1);
    lp0 = &list;
    lp = lp0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    {
        Vec pts[8] = {
            { 700.0f, 0.0f, 0.0f }, { -700.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -700.0f }, { 0.0f, 0.0f, 700.0f },
            { 700.0f, 2500.0f, 0.0f }, { -700.0f, 2500.0f, 0.0f }, { 0.0f, 2500.0f, -700.0f }, { 0.0f, 2500.0f, 700.0f },
        };

        for (i = 0; i < 8; i++) {
            M725FOCUS *focus2;
            M725FOCUS *focus1;
            M725FOCUS *focus3;
            M725FOCUS *focus4;

            f = &lbl_1_bss_3B8[i];
            pt = &pts[i];
            focus1 = f;
            focus2 = focus1;
            focus3 = focus2;
            focus3->pos.x = pt->x;
            focus3->pos.y = pt->y;
            focus3->pos.z = pt->z;
            focus4 = f;
            focus4->radius = 300.0f;
            VecInsert((M784INTVEC *)&list, FocusListEnd(&list), 1, (s32 *)&f);
        }
    }
    fn_1_246E8((M781SHADOW *)self->shadow, &list, 1);
    if (list.data != 0) {
        FocusListFree(list.data);
    }
    if (*(M779STATEFN *)&self->state) {
        (((M779PtmfObj *)self)->*(*(M779STATEFN *)&self->state))();
    }
    fn_1_17040(&self->shadowLook, 0, 1);
}
#pragma cplusplus reset

/* DRAFT: adapted from a similar function (REL:fn_1_33B0, 93% similar); behavior not verified. */
/* Starts the intro camera motion on camera 1. */
void fn_1_7D58(M725CAMERA *thisP)
{
    s16 mot;

    mot = Hu3DMotionCreate(HuDataSelHeapReadNum(0x9d0002, 0x10000000, 2));

    thisP->camModel = Hu3DModelCameraCreate(mot, 1);
    Hu3DModelLayerSet(thisP->camModel, 0);
    Hu3DCameraMotionStart(thisP->camModel, 1);
}

void fn_1_7DCC(M725CAMERA *thisP)
{
    Hu3DModelKill(thisP->camModel);
    thisP->camModel = -1;
}

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_7E04(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_3C = NULL;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

M784INTVEC *fn_1_7E60(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_13A6C(d);
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void VecInsert(M784INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
{
    /* stack objects, highest slot first */
    volatile u32 after;
    volatile u32 newCount;
    s32 **volatile pdn;
    M784INTVEC *volatile vq;
    s32 *volatile buf2;
    s32 *volatile buf;
    volatile u32 k2;
    s32 *volatile dst0;
    s32 *volatile srcEnd2;
    s32 *volatile dst2v;
    s32 *volatile cbSrc;
    s32 *volatile cbDst;
    M784INTVEC *volatile v58;
    volatile u32 m54;
    volatile u32 m50;
    volatile u32 m4c;
    M784INTVEC *volatile v48;
    volatile u32 capv;
    s32 **volatile pd40;
    s32 *volatile endv;
    s32 **volatile pd38;
    s32 *volatile d34;
    s32 **volatile pd30;
    M784INTVEC *volatile v2c;
    M784INTVEC *volatile v28;
    volatile u32 cap24;
    M784INTVEC *volatile v20;
    s32 **volatile pd1c;
    s32 **volatile pd18;
    s32 **volatile pd14;
    M784INTVEC *volatile v10;
    u32 cap;
    s32 *val2;
    s32 *old;
    s32 *end;
    s32 *src1;
    s32 *src2;
    u32 max;
    s32 idx;
    s32 *p;
    s32 *fdst;
    s32 *dst1;
    s32 *dst2;
    u32 k;

    if (n == 0) {
        return;
    }
    v58 = vec;
    m54 = 0x3FFFFFFF;
    m50 = m54;
    m4c = m50;
    max = m4c;
    if (n > max || (u32)vec->count > max - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    v48 = vec;
    capv = v48->unk0;
    if (vec->count + n <= capv) {
        pd40 = &vec->data;
        endv = *pd40 + vec->count;
        end = endv;
        after = end - pos;
        val2 = val;
        if (end - (after - n) <= val2 && val2 < end) {
            val2 += n;
        }
        if (after != 0) {
            cbDst = end + n;
            cbSrc = end;
            while (cbSrc > pos) {
                *--cbDst = *--cbSrc;
            }
        }
        k = n;
        p = pos;
        while (k != 0) {
            *p = *val2;
            p++;
            k--;
        }
        vec->count += n;
        return;
    }
    pd38 = &vec->data;
    d34 = *pd38;
    idx = pos - d34;
    pd30 = &vec->data;
    old = *pd30;
    newCount = vec->count + n;
    v2c = vec;
    if ((u32)v2c->unk0 != 0) {
        v28 = vec;
        cap24 = v28->unk0;
    } else {
        cap24 = 1;
    }
    cap = cap24;
    while (newCount > cap) {
        if (cap < (max >> 1)) {
            cap <<= 1;
        } else {
            cap = max;
        }
    }
    pdn = &vec->data;
    v20 = vec;
    vq = v20;
    buf = fn_1_1396C(cap * 4);
    if (buf == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    buf2 = buf;
    *pdn = buf2;
    k2 = n;
    pd1c = &vec->data;
    fdst = *pd1c + idx;
    while (k2 != 0) {
        *fdst = *val;
        fdst++;
        k2--;
    }
    if (old != 0) {
        pd18 = &vec->data;
        dst0 = *pd18;
        dst1 = dst0;
        src1 = old;
        while (src1 < old + idx) {
            *dst1 = *src1;
            src1++;
            dst1++;
        }
        pd14 = &vec->data;
        dst2v = *pd14 + idx + n;
        srcEnd2 = old + vec->count;
        dst2 = dst2v;
        src2 = old + idx;
        while (src2 < srcEnd2) {
            *dst2 = *src2;
            src2++;
            dst2++;
        }
        fn_1_13A6C(old);
    }
    vec->count = newCount;
    v10 = vec;
    v10->unk0 = cap;
}

/* DRAFT: adapted from a similar function (REL:fn_1_38F4, 93% similar); behavior not verified. */
/* Static initializer: constructs the four camera focus entries. */
void fn_1_829C(void)
{
    __construct_array(lbl_1_bss_3B8, fn_1_82D8, NULL, 0x10, 8);
}

void fn_1_82D8(void)
{
}

/* DRAFT: adapted from a similar function (REL:fn_1_3934, 98% similar); behavior not verified. */
/* Effect resources ctor: registers the listener, publishes the singleton and loads the particle textures. */
M725FXRES *fn_1_82DC(M725FXRES *thisP)
{
    s32 i;
    M725LISTENER *b2 = &thisP->base;
    u8 *self;
    LNODE *node = (LNODE *)b2;

    fn_1_1EDB8((M782LNODE *)node);
    b2->vtbl = lbl_1_data_2C;
    b2->phase = 0;
    fn_1_1EE7C((M782LNODE *)b2, (M782LNODE *)lbl_1_bss_4DC);
    self = (u8 *)thisP->anim;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_1C = (M725FXRES *)self;
    thisP->base.vtbl = lbl_1_data_274;
    for (i = 0; i < 2; i++) {
        thisP->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_3C8[i], 0x10000000, 2));
        HuSprAnimLock(thisP->anim[i]);
    }
    return thisP;
}

/* DRAFT: adapted from a similar function (REL:fn_1_3A18, 96% similar); behavior not verified. */
M725FXRES *fn_1_83C0(M725FXRES *thisP, s16 del)
{
    s32 i;

    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_274;
        fn_1_86C0();
        fn_1_8C50();
        fn_1_922C();
        for (i = 0; i < 2; i++) {
            HuSprAnimKill(thisP->anim[i]);
        }
        if (thisP->anim != 0) {
            lbl_1_bss_1C = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_2C;
            if (thisP != 0) {
                fn_1_1EDC4(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline off

ANIMDATA *fn_1_8494(s32 idx)
{
    M725FXRES *tmp = lbl_1_bss_1C;
    M725FXRES *res = tmp;

    return res->anim[idx];
}

/* Listener: marks the phase as finished. */
void fn_1_84CC(M725LISTENER *thisP, s32 phase)
{
    thisP->phase &= ~(1L << phase);
}

void fn_1_84E4(void)
{
    fn_1_8790();
    fn_1_8D20();
    fn_1_92FC();
}

/* Spawns a burst particle effect at pos. */
M725FX *fn_1_850C(M725FX *thisP, Vec *pos)
{
    ANIMDATA *a2;
    LNODE *node = &thisP->node;
    M725FXRES *t1;
    M725FXRES *t2;
    ANIMDATA *a;
    Vec p;

    fn_1_1EDB8((M782LNODE *)node);
    fn_1_1EE7C((M782LNODE *)&thisP->node, (M782LNODE *)&lbl_1_bss_444);
    t1 = lbl_1_bss_1C;
    t2 = t1;
    a = t2->anim[0];
    a2 = a;
    thisP->model = Hu3DParticleCreate(a2, 30);
    p = *pos;
    p.y = 0.0f; /* flattened copy, but the original passes pos itself */
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 6);
    Hu3DParticleHookSet(thisP->model, fn_1_8844);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->time = 0;
    return thisP;
}

void *fn_1_8600(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

M725FX *fn_1_8658(M725FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1EDC4(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* Deletes every burst effect, last first. */
void fn_1_86C0(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_444)) {
        LNODE *tmp = lbl_1_bss_444.prev;
        LNODE *tmp2 = tmp;
        M725FX *fx = (M725FX *)tmp2;

        fn_1_8658(fx, 1);
    }
}

void fn_1_8790(void)
{
    fn_1_96E0(&lbl_1_bss_444, fn_1_87C0);
}

/* Deletes the effect once its particle hook has flagged it finished. */
void fn_1_87C0(M725FX *thisP)
{
    HU3D_PARTICLE *p = (HU3D_PARTICLE *)Hu3DData[thisP->model].hookData;

    if (p->dataCnt < 0 && thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1EDC4(&thisP->node, 0);
        }
        fn_1_13A6C(thisP);
    }
}

/* DRAFT: adapted from a similar function (REL:fn_1_449C, 80% similar); behavior not verified. */
/* Spark: 300 units per second in a random direction, random yellow tone, fades out over time. */
void fn_1_8844(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    s32 a;
    s32 n;
    HU3D_PARTICLE_DATA *end;
    Vec v;
    Mtx rot;
    Mtx rotY;

    end = &part->data[part->maxCnt];
    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            if (lbl_1_bss_44C == 0) {
                lbl_1_data_250.z = 400.0 / fn_1_11B8(1.0);
                lbl_1_bss_44C = 1;
            }
            PSMTXRotRad(rot, 'X', 0.017453292f * (90.0f * -fn_1_23358()));
            PSMTXRotRad(rotY, 'Y', 0.017453292f * (360.0f * fn_1_23358() - 180.0f));
            PSMTXConcat(rotY, rot, rot);
            PSMTXMultVec(rot, &lbl_1_data_250, &v);
            p->vel.x = v.x;
            p->vel.y = v.y;
            p->vel.z = v.z;
            p->pos.x = p->pos.y = p->pos.z = 0.0f;
            p->color.r = 0xFF;
            p->color.g = 0xFF;
            p->color.b = 0xFF;
            p->color.a = 0x80;
            p->scale = 20.0f + 30.0f * fn_1_23358();
        }
    }
    n = 0;
    for (q = part->data; q != end; q++) {
        PSVECScale(&q->vel, &q->vel, 0.9f);
        PSVECAdd(&q->vel, &q->pos, &q->pos);
        a = q->color.a;
        a -= 5;
        if (a <= 0) {
            q->scale = 0.0f;
            part->dataCnt = -1;
            a = 0;
        }
        q->color.a = a;
        n++;
    }
    part->emitCnt = n;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Spawns a burst particle effect at pos. */
M725FX *fn_1_8A9C(M725FX *thisP, Vec *pos)
{
    ANIMDATA *a2;
    LNODE *node = &thisP->node;
    M725FXRES *t1;
    M725FXRES *t2;
    ANIMDATA *a;
    Vec p;

    fn_1_1EDB8((M782LNODE *)node);
    fn_1_1EE7C((M782LNODE *)&thisP->node, (M782LNODE *)&lbl_1_bss_45C);
    t1 = lbl_1_bss_1C;
    t2 = t1;
    a = t2->anim[0];
    a2 = a;
    thisP->model = Hu3DParticleCreate(a2, 30);
    p = *pos;
    p.y = 0.0f; /* flattened copy, but the original passes pos itself */
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 6);
    Hu3DParticleHookSet(thisP->model, fn_1_8DD4);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->time = 0;
    return thisP;
}

void *fn_1_8B90(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

M725FX *fn_1_8BE8(M725FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1EDC4(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* Deletes every burst effect, last first. */
void fn_1_8C50(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_45C)) {
        LNODE *tmp = lbl_1_bss_45C.prev;
        LNODE *tmp2 = tmp;
        M725FX *fx = (M725FX *)tmp2;

        fn_1_8658(fx, 1);
    }
}

void fn_1_8D20(void)
{
    fn_1_9740(&lbl_1_bss_45C, fn_1_8D50);
}

/* Deletes the effect once its particle hook has flagged it finished. */
void fn_1_8D50(M725FX *thisP)
{
    HU3D_PARTICLE *p = (HU3D_PARTICLE *)Hu3DData[thisP->model].hookData;

    if (p->dataCnt < 0 && thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1EDC4(&thisP->node, 0);
        }
        fn_1_13A6C(thisP);
    }
}

/* DRAFT: adapted from a similar function (REL:fn_1_449C, 75% similar); behavior not verified. */
/* Spark: 300 units per second in a random direction, random yellow tone, fades out over time. */
void fn_1_8DD4(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    s32 a;
    s32 n;
    HU3D_PARTICLE_DATA *end;
    Vec v;
    Mtx rot;
    Mtx rotY;

    end = &part->data[part->maxCnt];
    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            if (lbl_1_bss_464 == 0) {
                lbl_1_data_25C.z = 400.0 / fn_1_11B8(1.0);
                lbl_1_bss_464 = 1;
            }
            PSMTXRotRad(rot, 'X', 0.017453292f * (30.0f * -fn_1_23358()));
            PSMTXRotRad(rotY, 'Y', 0.017453292f * (360.0f * fn_1_23358() - 180.0f));
            PSMTXConcat(rotY, rot, rot);
            PSMTXMultVec(rot, &lbl_1_data_25C, &v);
            p->vel.x = v.x;
            p->vel.y = v.y;
            p->vel.z = v.z;
            p->pos.x = v.x * fn_1_11B8(0.5);
            p->pos.y = v.y * fn_1_11B8(0.5);
            p->pos.z = v.z * fn_1_11B8(0.5);
            p->color.r = 0xFF;
            p->color.g = 0xFF;
            p->color.b = 0xFF;
            p->color.a = 0x80;
            p->scale = 50.0f + 100.0f * fn_1_23358();
        }
    }
    n = 0;
    for (q = part->data; q != end; q++) {
        PSVECScale(&q->vel, &q->vel, 0.9f);
        PSVECAdd(&q->vel, &q->pos, &q->pos);
        a = q->color.a;
        a -= 5;
        if (a <= 0) {
            q->scale = 0.0f;
            part->dataCnt = -1;
            a = 0;
        }
        q->color.a = a;
        n++;
    }
    part->emitCnt = n;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* DRAFT: adapted from a similar function (REL:fn_1_4160, 98% similar); behavior not verified. */
/* Spawns a spark particle effect at pos. */
M725FX *fn_1_9074(M725FX *thisP, Vec *volatile pos)
{
    ANIMDATA *a2;
    LNODE *node = &thisP->node;
    M725FXRES *t1;
    M725FXRES *t2;
    ANIMDATA *a;

    fn_1_1EDB8((M782LNODE *)node);
    fn_1_1EE7C((M782LNODE *)&thisP->node, (M782LNODE *)&lbl_1_bss_474);
    t1 = lbl_1_bss_1C;
    t2 = t1;
    a = t2->anim[1];
    a2 = a;
    thisP->model = Hu3DParticleCreate(a2, 10);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 6);
    Hu3DParticleScaleSet(thisP->model, 20.0f + 30.0f * fn_1_23358());
    Hu3DParticleHookSet(thisP->model, fn_1_93B0);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->time = 0;
    return thisP;
}

void *fn_1_916C(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

M725FX *fn_1_91C4(M725FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1EDC4(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* Deletes every burst effect, last first. */
void fn_1_922C(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_474)) {
        LNODE *tmp = lbl_1_bss_474.prev;
        LNODE *tmp2 = tmp;
        M725FX *fx = (M725FX *)tmp2;

        fn_1_8658(fx, 1);
    }
}

void fn_1_92FC(void)
{
    fn_1_97A0(&lbl_1_bss_474, fn_1_932C);
}

/* Deletes the effect once its particle hook has flagged it finished. */
void fn_1_932C(M725FX *thisP)
{
    HU3D_PARTICLE *p = (HU3D_PARTICLE *)Hu3DData[thisP->model].hookData;

    if (p->dataCnt < 0 && thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1EDC4(&thisP->node, 0);
        }
        fn_1_13A6C(thisP);
    }
}

/* Spark: 300 units per second in a random direction, random yellow tone, fades out over time. */
void fn_1_93B0(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    u8 *c;
    HU3D_PARTICLE_DATA *end = &part->data[part->maxCnt];
    Vec v;
    Mtx rot;
    Mtx rotY;

    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            if (lbl_1_bss_47C == 0) {
                lbl_1_data_268.z = 300.0 / fn_1_11B8(1.0);
                lbl_1_bss_47C = 1;
            }
            PSMTXRotRad(rot, 'X', 0.017453292f * (180.0f * fn_1_23358() - 90.0f));
            PSMTXRotRad(rotY, 'Y', 0.017453292f * (360.0f * fn_1_23358() - 180.0f));
            PSMTXConcat(rotY, rot, rot);
            PSMTXMultVec(rot, &lbl_1_data_268, &v);
            p->vel.x = v.x;
            p->vel.y = v.y;
            p->vel.z = v.z;
            p->pos.x = p->pos.y = p->pos.z = 0.0f;
            c = (u8 *)&lbl_1_rodata_418[fn_1_232D4() & 7];
            p->color.r = c[0];
            p->color.g = c[1];
            p->color.b = c[2];
            p->color.a = c[3];
            p->zRot = (M_PI * (360.0f * fn_1_23358()) / 180.0);
        }
    }
    for (q = part->data; q != end; q++) {
        s32 a;

        PSVECAdd(&q->vel, &q->pos, &q->pos);
        a = q->color.a;
        a -= part->emitCnt;
        if (a < 0) {
            a = 0;
            q->scale = 0.0f;
            part->dataCnt = -1;
        }
        q->color.a = a;
        q->zRot = (M_PI * (5.0 + (180.0 * ((q->zRot) / M_PI))) / 180.0);
    }
    part->emitCnt++;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_9684(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1C = NULL;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

void fn_1_96E0(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_98C0(tmp2, end, func);
}

void fn_1_9740(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_9860(tmp2, end, func);
}

void fn_1_97A0(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_9800(tmp2, end, func);
}

void fn_1_9800(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_9860(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_98C0(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: the three object lists, destroyed at exit. */
void fn_1_9920(void)
{
    LNODE *l1 = &lbl_1_bss_444;
    LNODE *l2;
    LNODE *l3;
    LNODE *l1b;
    LNODE *l2b;
    LNODE *l3b;

    fn_1_1EDB8(l1);
    l1b = l1;
    fn_1_1379C(l1b, fn_1_9A80, lbl_1_bss_438);
    l2 = &lbl_1_bss_45C;
    fn_1_1EDB8(l2);
    l2b = l2;
    fn_1_1379C(l2b, fn_1_9A28, lbl_1_bss_450);
    l3 = &lbl_1_bss_474;
    fn_1_1EDB8(l3);
    l3b = l3;
    fn_1_1379C(l3b, fn_1_99D0, lbl_1_bss_468);
}
#pragma dont_inline off

void *fn_1_99D0(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

void *fn_1_9A28(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

void *fn_1_9A80(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

/* DRAFT: adapted from a similar function (REL:fn_1_2580, 75% similar); behavior not verified. */
/* Listener constructor: singleton pointer lbl_1_bss_18, the hook and model records. */
M779HOOKOBJ *fn_1_9AD8(M779HOOKOBJ *thisP)
{
    M725LISTENER *b2 = &thisP->base;
    LNODE *node = (LNODE *)b2;
    u8 *self;

    fn_1_1EDB8((M782LNODE *)node);
    b2->vtbl = lbl_1_data_2C;
    b2->phase = 0;
    fn_1_1EE7C((M782LNODE *)b2, (M782LNODE *)lbl_1_bss_4DC);
    self = (u8 *)&thisP->hook;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_18 = self;
    thisP->base.vtbl = lbl_1_data_288;
    fn_1_20704(&thisP->hook, 0x9d0000);
    fn_1_20704(&thisP->model, 0x9d0001);
    thisP->timer = 0;
    fn_1_20F44(&thisP->hook, 3);
    fn_1_20BB0(&thisP->hook, 0x40000001);
    fn_1_20BB0(&thisP->hook, 0x40000040);
    fn_1_21068(&thisP->hook, 0);
    fn_1_20F44(&thisP->model, 1);
    fn_1_20BB0(&thisP->model, 0x40000001);
    fn_1_20BB0(&thisP->model, 0x40000040);
    fn_1_21730(&thisP->model);
    return thisP;
}

M779HOOKOBJ *fn_1_9C08(M779HOOKOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_288;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_20B68(&thisP->model, -1);
            }
        }
        if (&thisP->hook != 0) {
            if (&thisP->hook != 0) {
                fn_1_20B68(&thisP->hook, -1);
            }
        }
        if (&thisP->hook != 0) {
            lbl_1_bss_18 = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_2C;
            if (thisP != 0) {
                fn_1_1EDC4(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}


void fn_1_9CEC(M779TIMER *thisP)
{
    thisP->frames = (s32)SecToFramesF32(1.0f);
}

void fn_1_9D34(M779TIMER *thisP)
{
    if (thisP->frames > 0) {
        Vec v;

        thisP->frames = thisP->frames - 1;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        if (thisP->frames & 1) {
            v.y = -25.0 * ((f32)thisP->frames / SecToFramesF32(1.0f));
        }
        fn_1_20CD0(&thisP->modelA, &v);
        fn_1_20CD0(&thisP->modelB, &v);
    }
}

/* Phase handler: every phase finishes at once. */
void fn_1_9E20(M725FIELD *thisP, s32 phase)
{
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            break;
        case 4:
            break;
    }
}
#pragma dont_inline reset

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_9E48(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = NULL;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}


M779STAGE *fn_1_9EA4(M779STAGE *thisP, s32 volatile arg)
{
    M779STAGE *self = thisP;

    fn_1_1C718(self, 1);
    fn_1_1ECAC((M784HOOK *)((u8 *)self + 0x10));
    self->vtbl = lbl_1_data_2C4;
    self->vtbl2 = lbl_1_data_2C4 + 0x10;
    thisP->vtbl = lbl_1_data_2A0;
    thisP->vtbl2 = lbl_1_data_2A0 + 0x10;
    thisP->ready = 0;
    thisP->timer = 0x78;
    thisP->fF84 = 8.333333f;
    thisP->fF88 = 0.0f;
    thisP->fF8C = 0.0f;
    thisP->kind = 9;
    thisP->fF94 = 0.0f;
    thisP->fF98 = 0.0f;
    thisP->anim = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_480[arg], 0x10000000, 2));
    HuSprAnimLock(thisP->anim);
    thisP->a.x = 0.0f;
    thisP->a.y = 0.0f;
    thisP->a.z = 0.0f;
    thisP->b.x = 0.0f;
    thisP->b.y = 0.0f;
    thisP->b.z = 0.0f;
    thisP->scaleX = 2.0f * ((f32)thisP->anim->bmp->sizeX / 256.0f);
    thisP->scaleY = 0.0f;
    thisP->scaleZ = 2.0f * ((f32)thisP->anim->bmp->sizeY / 256.0f);
    fn_1_20F44((M784MODELREC *)((u8 *)thisP + 0x10), 4);
    fn_1_A598(thisP);
    return thisP;
}

/* DRAFT: adapted from a similar function (REL:fn_1_20D8, 94% similar); behavior not verified. */
M779STAGE *fn_1_A0F4(M779STAGE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2A0;
        thisP->vtbl2 = lbl_1_data_2A0 + 0x10;
        if (thisP->anim != 0) {
            HuSprAnimKill(thisP->anim);
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_2C4;
            thisP->vtbl2 = lbl_1_data_2C4 + 0x10;
            fn_1_1ED00((struct M784Hook_s *)((u8 *)thisP + 0x10), 0);
            fn_1_1C7F4(thisP, 0);
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}


void fn_1_A6BC(M779STAGE *thisP);

/* Stage update: drifts along the direction vector with a sine sway and stops once far enough out. */
void fn_1_A1AC(M779STAGE *thisP)
{
    if (thisP->ready != 0) {
        if (--thisP->timer <= 0) {
            f32 speed;
            Vec move;

            (void)(thisP->timer == 0);
            speed = thisP->fF84;
            PSVECScale(&thisP->dir, &move, speed);
            PSVECAdd(&thisP->a, &move, &thisP->a);
            thisP->fF8C += 4.5;
            thisP->fF88 = 100.0 * (2.0 * sin(3.141592653589793 * thisP->fF8C / 180.0));
            fn_1_A6BC(thisP);
            if (fabs(thisP->a.x) >= 2000.0) {
                thisP->ready = 0;
            }
        }
    }
}

void fn_1_A854(M779STAGE *thisP);

/* Draw (hook callback, secondary base): when the wave is active builds the model matrix (rotation about y, translation with the sway) and draws the textured grid with additive blending. */
void fn_1_A304(M779STAGE *thisP, Mtx cam)
{
    Mtx m2;
    Mtx rot;

    if (thisP->ready != 0) {
        PSMTXRotRad(rot, 'y', 0.017453292f * thisP->b.y);
        PSMTXTrans(m2, thisP->a.x, thisP->a.y, thisP->a.z + thisP->fF88);
        PSMTXConcat(m2, rot, m2);
        PSMTXConcat(cam, m2, m2);
        GXLoadPosMtxImm(m2, 0);
        HuSprTexLoad(thisP->anim, 0, 0, 0, 0, 1);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXSetZCompLoc(GX_TRUE);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        {
            GXColor color = { 0xFF, 0xFF, 0xFF, 0x80 };

            GXSetTevColor(GX_TEVREG0, color);
        }
        GXSetNumChans(0);
        GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_NONE);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetCullMode(GX_CULL_NONE);
        fn_1_A854(thisP);
    }
}

/* Fills the 18x18 vertex grid on the ground plane. */
void fn_1_A598(M779STAGE *thisP)
{
    Vec *v = &thisP->grid[0][0];
    s32 j;
    s32 i;

    for (j = 0; j < 18; j++) {
        for (i = 0; i < 18; i++, v++) {
            v->x = thisP->scaleX * (209.99998f * (0.0625f * i - 0.5f));
            v->y = 1.0f;
            v->z = thisP->scaleZ * (209.99998f * (0.0625f * j - 0.5f));
        }
    }
}

/* Wave animation: after a short countdown ripples the grid heights along z with a growing amplitude. */
void fn_1_A6BC(M779STAGE *thisP)
{
    Vec *v;
    s32 j;
    s32 i;
    f32 y;

    if (thisP->kind-- <= 0) {
        v = &thisP->grid[0][0];
        for (j = 0; j < 18; j++) {
            y = thisP->fF94 * sin(3.141592653589793 * (thisP->fF98 + 1440.0f * j / 18.0f) / 180.0);
            for (i = 0; i < 18;) {
                v->y = y;
                i++;
                v++;
            }
        }
        if (thisP->fF94 < 4.0f) {
            thisP->fF94 += 0.06666666666666667;
        }
        thisP->fF98 += 6.0;
        if (thisP->fF98 >= 360.0f) {
            thisP->fF98 = thisP->fF98 - 360.0f;
        }
    }
}

/* Draws one 17x17 grid of textured quads. */
void fn_1_A854(M779STAGE *thisP)
{
    s32 j;
    s32 i;
    f32 v0;
    f32 v1;
    f32 u0;
    f32 u1;

    GXBegin(GX_QUADS, GX_VTXFMT0, 0x484);
    for (j = 0; j < 17; j++) {
        v0 = 0.05882353f * j;
        v1 = 0.05882353f * (j + 1);
        for (i = 0; i < 17; i++) {
            u0 = 0.05882353f * i;
            u1 = 0.05882353f * (i + 1);
            GXPosition3f32(thisP->grid[j][i].x, thisP->grid[j][i].y, thisP->grid[j][i].z);
            GXTexCoord2f32(u0, v0);
            GXPosition3f32(thisP->grid[j][i + 1].x, thisP->grid[j][i + 1].y, thisP->grid[j][i + 1].z);
            GXTexCoord2f32(u1, v0);
            GXPosition3f32(thisP->grid[j + 1][i + 1].x, thisP->grid[j + 1][i + 1].y, thisP->grid[j + 1][i + 1].z);
            GXTexCoord2f32(u1, v1);
            GXPosition3f32(thisP->grid[j + 1][i].x, thisP->grid[j + 1][i].y, thisP->grid[j + 1][i].z);
            GXTexCoord2f32(u0, v1);
        }
    }
}

/* Sets the two vectors once and derives the unit direction from the side of the x axis. */
#pragma dont_inline on
void fn_1_AC4C(M779STAGE *thisP, Vec *a, Vec *b)
{
    if (thisP->ready != 1) {
        thisP->a.x = a->x;
        thisP->a.y = a->y;
        thisP->a.z = a->z;
        thisP->b.x = b->x;
        thisP->b.y = b->y;
        thisP->b.z = b->z;
        thisP->ready = 1;
        thisP->a.y = 0.0f;
        if (thisP->a.x > 0.0) {
            thisP->dir.x = 0.7f;
            thisP->dir.y = 0.3f;
            thisP->dir.z = 0.0f;
        } else {
            thisP->dir.x = -0.7f;
            thisP->dir.y = 0.3f;
            thisP->dir.z = 0.0f;
        }
        PSVECNormalize(&thisP->dir, &thisP->dir);
    }
}
#pragma dont_inline reset

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_AD68(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_AD80
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_AD70(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A304
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_AD78(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A0F4
}

/* Base of the marker class: only the vtable pointers and the sub object are torn down. */
M784MARK *fn_1_AD80(M784MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2C4;
        thisP->vtbl14 = lbl_1_data_2C4 + 0x10;
        fn_1_1ED00((struct M784Hook_s *)thisP->sub10, 0);
        fn_1_1C7F4(thisP, 0);
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}


/* Spawn point of slot idx: 0.8 times one of eight table positions around the arena. */
void fn_1_AE00(Vec *out, s32 idx)
{
    Vec tbl[8] = {
        {-400.0f, 0.0f, -250.0f}, {-250.0f, 0.0f, -400.0f}, {250.0f, 0.0f, -400.0f}, {400.0f, 0.0f, -250.0f},
        {-400.0f, 0.0f, 250.0f},  {-250.0f, 0.0f, 400.0f},  {250.0f, 0.0f, 400.0f},  {400.0f, 0.0f, 250.0f},
    };
    f64 x;
    f64 z;

    z = 0.8 * tbl[idx].z;
    x = 0.8 * tbl[idx].x;

    out->x = x;
    out->y = 0.0f;
    out->z = z;
}

/* Deletes every player, last first. */
void fn_1_AEB4(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_498)) {
        LNODE *tmp = lbl_1_bss_498.prev;
        LNODE *tmp2 = tmp;

        fn_1_B318((M725PLAYER *)tmp2, 1);
    }
}

extern M784DELEGATE lbl_1_data_2E8;

/* Actor constructor: `player` gives the character and COM difficulty (GwPlayerConf), `side` the pad slot and, with
   `mainStick`, the start corner (scaled by 0.8). Loads the six motions, lets a COM pick its first mode, creates the
   controller and enters state data_2E8. */
#pragma dont_inline on
#pragma cplusplus on
namespace std {
namespace __fn_1_AF58 {
/* mainStick is a C++ bool: callers pass the raw compare, the store needs no narrowing. */
extern "C" M779ACTOR *fn_1_AF58(M779ACTOR *self, u32 player, s32 volatile side, u8 mainStick)
{
    s32 idx;
    f64 x;
    f64 z;

    {
        LNODE *node = (LNODE *)self;

        fn_1_1EDB8(node);
    }
    self->playerNo = player;
    self->side = side;
    self->mainStick = mainStick;
    self->turn = 0.0f;
    self->wait = 0;
    fn_1_208F0(&self->model, GwPlayerConf[player].charNo, 4);
    self->hidden = 0;
    self->shown = 0;
    self->stopped = 0;
    self->aiTimer = 0;
    self->idle = 0;
    self->stun = 0;
    self->unk90 = 0;
    {
        M784S16VEC *mv = &self->motions;
        M784S16VEC *v = mv;

        v->unk0 = 0;
        v->count = 0;
        v->data = 0;
    }
    self->ctrl = 0;
    fn_1_1EE7C((LNODE *)self, &lbl_1_bss_498);
    self->team = GwPlayerConf[self->playerNo].charNo;
    self->dif = GwPlayerConf[self->playerNo].dif;
    self->padNo = GwPlayerConf[self->playerNo].iscom != 0 ? -1 : GwPlayerConf[self->side].padNo;
    self->motNo = -1;
    self->motions.count = 0;
    fn_1_707C(&self->motions, 6);
    fn_1_B41C(self, 0xB00000);
    fn_1_B41C(self, 0xB00001);
    fn_1_B41C(self, 0xB00002);
    fn_1_B41C(self, 0xB0001B);
    fn_1_B41C(self, 0xB00006);
    fn_1_B41C(self, 0xAA0031);
    CharMotionDataClose(self->team);
    idx = (self->side << 1) + (u8)(mainStick == 0);
    {
        struct {
            Vec v[8];
        } start = { {
            { -400.0f, 0.0f, -250.0f },
            { -250.0f, 0.0f, -400.0f },
            { 250.0f, 0.0f, -400.0f },
            { 400.0f, 0.0f, -250.0f },
            { -400.0f, 0.0f, 250.0f },
            { -250.0f, 0.0f, 400.0f },
            { 250.0f, 0.0f, 400.0f },
            { 400.0f, 0.0f, 250.0f },
        } };

        z = 0.8 * start.v[idx].z;
        x = 0.8 * start.v[idx].x;
    }
    self->pos.x = x;
    self->pos.y = 0.0f;
    self->pos.z = z;
    fn_1_20F44(&self->model, 4);
    fn_1_20F7C(&self->model, 1);
    fn_1_20CD0(&self->model, &self->pos);
    fn_1_21608(&self->model);
    self->targetYaw = self->yaw = 0.0f;
    fn_1_D890(self);
    {
        M779CTRL *ctrl = (M779CTRL *)fn_1_1396C(0xFA0);

        if (ctrl != 0) {
            ctrl = (M779CTRL *)fn_1_9EA4((M779STAGE *)ctrl, self->team);
        }
        {
            M779CTRL *c = ctrl;

            if (self->ctrl != c) {
                delete (M779VObj *)self->ctrl;
                self->ctrl = c;
            }
        }
    }
    self->rot.x = self->rot.y = self->rot.z = 1.0f;
    M784_SET_CB(self->state, lbl_1_data_2E8);
    return self;
}
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* DRAFT: adapted from a similar function (REL:fn_1_A320, 87% similar); behavior not verified. */
/* Loads a character motion and appends it to the player's motion table. */
s16 fn_1_B41C(M779ACTOR *thisP, s32 volatile dataNum)
{
    s16 mot = CharMotionCreate(thisP->team, dataNum);
    u16 **dp = &thisP->motions.data;
    u16 *at = *dp + thisP->motions.count;

    fn_1_6CCC(&thisP->motions, at, 1, (u16 *)&mot);
    return mot;
}

/* Per frame: runs every player (state, AI/input, vehicle), then rotates the list so the update order changes. */
void fn_1_B498(void)
{
    LNODE *first;
    LNODE *f2;
    LNODE *f3;

    fn_1_E4FC(&lbl_1_bss_498, fn_1_C03C);
    fn_1_E4FC(&lbl_1_bss_498, (void (*)(M725PLAYER *))fn_1_B544);
    fn_1_E4FC(&lbl_1_bss_498, fn_1_B56C);
    first = lbl_1_bss_498.next;
    f2 = first;
    f3 = f2;
    if (f3 != &lbl_1_bss_498) {
        fn_1_1EE28((M782LNODE *)f3);
        fn_1_1EE7C((M782LNODE *)f3, (M782LNODE *)&lbl_1_bss_498);
    }
}

void fn_1_B544(void *volatile thisP)
{
    fn_1_C13C(thisP);
}

/* Fade-out state. */
void fn_1_B56C(M784MARK *thisP)
{
    fn_1_C094(thisP);
}

/* Round-end check: mode 0 counts live players per slot (decided when all 8 are out or at most one slot is left), else 7 of 8 shown. */
s32 fn_1_B594(u8 mode)
{
    M779ACTOR *p;
    s32 n;
    s32 i;
    s32 alive;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = lbl_1_bss_498.next;
    tmp2 = tmp;
    p = (M779ACTOR *)tmp2;
    end = &lbl_1_bss_498;
    n = 0;
    if (mode == 0) {
        s32 counts[4] = { 0, 0, 0, 0 };
        LNODE *next;

        while ((LNODE *)p != end) {
            if (p->shown == 0) {
                counts[p->side]++;
            } else {
                n++;
            }
            next = *(LNODE **)p;
            p = (M779ACTOR *)next;
        }
        if (n == 8) {
            return 1;
        }
        alive = 0;
        for (i = 0; i < 4; i++) {
            if (counts[i] != 0) {
                alive++;
            }
        }
        return alive <= 1;
    } else {
        LNODE *next;

        while ((LNODE *)p != end) {
            if (p->shown == 1) {
                n++;
            }
            next = *(LNODE **)p;
            p = (M779ACTOR *)next;
        }
        return n >= 7;
    }
}


#pragma dont_inline on
/* Round end: marks the winners (teams that still have a player, or in the solo game the players still in)
   and moves the camera to the result view; nothing happens on a draw. */
void fn_1_B6E0(u8 volatile solo)
{
    M779PLAYER *it;
    s32 j;
    s32 m;
    s32 n;
    s32 i;
    s32 k;
    LNODE *end;
    LNODE *a;
    LNODE *b;
    M779PLAYER *list[8];

    a = lbl_1_bss_498.next;
    b = a;
    it = (M779PLAYER *)b;
    end = &lbl_1_bss_498;
    if (solo == 0) {
        struct {
            s32 n[4];
        } count = { 0 };

        i = 0;
        while ((LNODE *)it != end) {
            LNODE *next;

            list[i] = it;
            if (it->gone == 0) {
                count.n[it->team] += 1;
            }
            i++;
            next = it->node.next;
            it = (M779PLAYER *)next;
        }
        if ((count.n[0] == 0 && count.n[1] == 0 && count.n[2] == 0 && count.n[3] == 0)
            || (count.n[0] != 0 && count.n[1] != 0 && count.n[2] != 0 && count.n[3] != 0)) {
            return;
        }
        for (j = 0; j < 8; j++) {
            if (count.n[list[j]->team] != 0) {
                list[j]->won = 1;
                fn_1_1FF48(list[j]->playerNo);
            }
        }
    } else {
        k = 0;
        n = 0;
        while ((LNODE *)it != end) {
            LNODE *next;

            list[k] = it;
            if (it->gone != 0) {
                n++;
            }
            k++;
            next = it->node.next;
            it = (M779PLAYER *)next;
        }
        if (n == 8 || n == 0) {
            return;
        }
        for (m = 0; m < 8; m++) {
            if (list[m]->gone == 0) {
                list[m]->won = 1;
                fn_1_1FF48(list[m]->playerNo);
            }
        }
    }
    {
        void *c = lbl_1_bss_3C;
        struct M725Camera_s *cam = c;

        fn_1_7A64(cam);
    }
}
#pragma dont_inline reset

void fn_1_B9D8(void)
{
    M779PLAYER *it;
    LNODE *end;
    LNODE *a;
    LNODE *b;

    a = lbl_1_bss_498.next;
    b = a;
    it = (M779PLAYER *)b;
    end = &lbl_1_bss_498;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->gone == 0) {
            it->delay = (s32)SecToFramesF32(1.0f);
        }
        next = it->node.next;
        it = (M779PLAYER *)next;
    }
}

static inline LNODE *NodeNext(LNODE *n)
{
    return n->next;
}

static inline M779PLAYER *PlayerNext(M779PLAYER *p)
{
    return (M779PLAYER *)NodeNext(&p->node);
}

/* Target for an item box at pos: a player settled for 2.5 s inside its 490 x 630 area (returns 1), else the
   first player still in (returns 0), else the origin. */
u8 fn_1_BB14(Vec *out, Vec *pos)
{
    M779PLAYER *it;
    M779PLAYER *it2;
    Vec *p;
    M779PLAYER *cur;
    LNODE *end;
    LNODE *end2;
    LNODE *a;
    LNODE *b;
    LNODE *next;
    LNODE *a2;
    LNODE *b2;

    a = lbl_1_bss_498.next;
    b = a;
    it = (M779PLAYER *)b;
    end = &lbl_1_bss_498;
    while ((LNODE *)it != end) {
        if (it->time > SecToFramesF32(2.5f) && it->gone == 0 && M779Absf(it->pos.x - pos->x) < 490.0f
            && M779Absf(it->pos.z - pos->z) < 630.0f) {
            out->x = it->pos.x;
            out->y = it->pos.y;
            out->z = it->pos.z;
            return 1;
        }
        next = it->node.next;
        it = (M779PLAYER *)next;
    }
    a2 = lbl_1_bss_498.next;
    b2 = a2;
    it2 = (M779PLAYER *)b2;
    end2 = &lbl_1_bss_498;
    while ((LNODE *)it2 != end2) {
        if (it2->gone == 0) {
            p = &it2->pos;
            out->x = p->x;
            out->y = p->y;
            out->z = p->z;
            goto done;
        }
        cur = it2;
        it2 = PlayerNext(cur);
    }
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
done:
    return 0;
}

/* Position of the first player still in the game, or the origin. */
void fn_1_BA60(Vec *out)
{
    M779PLAYER *it;
    LNODE *end;
    LNODE *a;
    LNODE *b;

    a = lbl_1_bss_498.next;
    b = a;
    it = (M779PLAYER *)b;
    end = &lbl_1_bss_498;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->gone == 0) {
            out->x = it->pos.x;
            out->y = it->pos.y;
            out->z = it->pos.z;
            return;
        }
        next = it->node.next;
        it = (M779PLAYER *)next;
    }
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
}


/* Controller turn update: eases the heading by the shortest angle and switches the motion. */
void fn_1_BD3C(M779ACTOR *thisP)
{
    f32 diff = fn_1_1408(0.0f, thisP->yaw, 13.666667f);
    f32 mag;

    thisP->yaw = thisP->yaw + diff;
    if (diff < 0.0f) {
        mag = -diff;
    } else {
        mag = diff;
    }
    if (mag < 0.01f) {
        fn_1_C4CC((M779ACTOR *)thisP, 0, 0);
    } else {
        s32 wait = SecToFramesF32(0.3f);

        thisP->wait = wait;
        fn_1_C4CC((M779ACTOR *)thisP, 1, 0);
    }
    thisP->turn = 0.0f;
}

/* Actor idle state: switches to the data_300 state once the game is in play (mode 2); always plays motion 0. */
void fn_1_BE44(M779ACTOR *thisP)
{
    if (fn_1_1F9F0() == 2) {
        M784_SET_CB(thisP->state, lbl_1_data_300);
    }
    fn_1_C4CC(thisP, 0, 0);
}

/* DRAFT: adapted from a similar function (REL:fn_1_A7C4, 96% similar); behavior not verified. */
/* Result poses: winners cheer, the others are sad. Returns 1 when nobody won (draw). */
u8 fn_1_BEC0(void)
{
    M779ACTOR *p;
    u8 draw;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    LNODE *next;

    tmp = lbl_1_bss_498.next;
    tmp2 = tmp;
    p = (M779ACTOR *)tmp2;
    end = &lbl_1_bss_498;
    draw = 1;
    while ((LNODE *)p != end) {
        if (p->hidden == 0) {
            if (p->stopped != 0) {
                fn_1_BF98(p);
                draw = 0;
            } else {
                fn_1_BF54(p);
            }
        }
        next = *(LNODE **)p;
        p = (M779ACTOR *)next;
    }
    return draw;
}

/* DRAFT: adapted from a similar function (REL:fn_1_1824, 82% similar); behavior not verified. */
/* Sets the state delegate (lbl_1_data_30C is the no-op state). */
void fn_1_BF54(M779ACTOR *thisP)
{
    M784_SET_CB(thisP->state, lbl_1_data_30C);
}

/* DRAFT: adapted from a similar function (REL:fn_1_1824, 82% similar); behavior not verified. */
/* Sets the state delegate (lbl_1_data_318 is the no-op state). */
void fn_1_BF98(M779ACTOR *thisP)
{
    M784_SET_CB(thisP->state, lbl_1_data_318);
}

void fn_1_BFDC(M725PLAYER *volatile thisP)
{
    fn_1_C4CC((M779ACTOR *)thisP, 4, 1);
}

void fn_1_C00C(M725PLAYER *volatile thisP)
{
    fn_1_C4CC((M779ACTOR *)thisP, 5, 1);
}

/* DRAFT: adapted from a similar function (REL:fn_1_5820, 88% similar); behavior not verified. */
/* Per-frame update of a player: run the state function, then the sibling update. */
#pragma cplusplus on
extern "C" void fn_1_C03C(M779ACTOR *p)
{
    (((M779PtmfObj *)p)->*(*(M779STATEFN *)&p->state))();
    (void)(fn_1_1F9F0() == 2);
    p->unk90 = p->unk90 + 1;
}
#pragma cplusplus reset
/* for_each over every player: calls the member function pointer `f` on each. */
#pragma dont_inline off

void fn_1_C094(M779ACTOR *thisP)
{
    f64 s = thisP->yaw;
    Vec v;

    v.x = 0.0f;
    v.y = s;
    v.z = 0.0f;
    fn_1_20D60(&thisP->model, &v);
    fn_1_20CD0(&thisP->model, &thisP->pos);
    fn_1_20E7C(&thisP->model, &thisP->rot);
    fn_1_1161C(1, thisP->team, &thisP->pos);
    fn_1_11A7C(1, thisP->team, &thisP->pos);
}

/* Pushes this player and every other visible player apart so their centers are at least 130 apart (xz). */
void fn_1_C13C(M779PLAYER *thisP)
{
    M779PLAYER *it;
    LNODE *end;
    LNODE *a;
    LNODE *b;
    f64 dx;
    f64 dz;
    f64 dist;
    f64 nx;
    f64 nz;
    f64 mx;
    f64 mz;

    if (thisP->gone == 0) {
        a = lbl_1_bss_498.next;
        b = a;
        it = (M779PLAYER *)b;
        end = &lbl_1_bss_498;
        while ((LNODE *)it != end) {
            LNODE *next;

            if (thisP != it && it->gone == 0) {
                dx = it->pos.x - thisP->pos.x;
                dz = it->pos.z - thisP->pos.z;
                dist = sqrt(dx * dx + dz * dz);
                if (!(dist > 130.0) && dist != 0.0) {
                    nx = 130.0 * dx / dist;
                    nz = 130.0 * dz / dist;
                    mx = 0.5 * (it->pos.x + thisP->pos.x);
                    mz = 0.5 * (it->pos.z + thisP->pos.z);
                    nx *= 0.5;
                    nz *= 0.5;
                    thisP->pos.x = mx - nx;
                    thisP->pos.z = mz - nz;
                    it->pos.x = mx + nx;
                    it->pos.z = mz + nz;
                }
            }
            next = it->node.next;
            it = (M779PLAYER *)next;
        }
    }
}

/* DRAFT: adapted from a similar function (REL:fn_1_15328, 80% similar); behavior not verified. */

/* DRAFT: adapted from a similar function (REL:fn_1_AE80, 88% similar); behavior not verified. */
/* Blends to motion motIdx (looping unless loop is 0... the engine flag is set when loop == 0). */
void fn_1_C4CC(M779ACTOR *thisP, s32 motIdx, u8 loop)
{
    s16 *m = (s16 *)fn_1_6C54(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        u32 attr;

        fn_1_20BE8(&thisP->model, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(thisP->team, mot, 0.0f, 8.0f, attr);
        thisP->motNo = motIdx;
    }
}

/* Actor state entry: finishes a pending motion reset (back to motion 0, looping) and arms the next state. */
extern M784DELEGATE lbl_1_data_324;

#pragma dont_inline on
void fn_1_C580(M779ACTOR *thisP)
{
    s16 *m = (s16 *)fn_1_6C54(&thisP->motions, 0);
    s16 mot = *m;

    if (thisP->motNo != 0) {
        fn_1_20BE8(&thisP->model, 0x40000002);
        CharMotionShiftSet(thisP->team, mot, 0.0f, 8.0f, 0x40000001);
        thisP->motNo = 0;
    }
    M784_SET_CB(thisP->state, lbl_1_data_324);
}
#pragma dont_inline reset

extern M784DELEGATE lbl_1_data_330;
extern M784DELEGATE lbl_1_data_33C;
extern M784DELEGATE lbl_1_data_348;

/* Actor main state: walks with the stick (motion 1, or 2 when tilted past half; motion 0 when idle). Leaving the
   600-unit arena drops it (data_330). A shot hit (fn_1_30D0) knocks it away with the shot's push scaled to 1000
   units per 2 seconds (data_33C); a shot it walks under (fn_1_CB0) bounces it up and stuns it for 2 seconds while
   the controller reacts (data_348). */
#pragma dont_inline off
#pragma auto_inline off
void fn_1_C658(M779ACTOR *thisP)
{
    u8 unused = 0;
    Vec stick;
    Vec pos;
    Vec rot;
    s32 sel;
    s16 *m;
    s16 *m2;
    s32 motIdx;
    s16 mot;
    s16 mot2;

    fn_1_D71C(thisP, &stick);
    if (fn_1_D4D8(thisP, &stick)) {
        if (CharMotionShiftIDGet(thisP->team) < 0) {
            if (thisP->turn > 0.5f) {
                sel = 2;
            } else {
                sel = 1;
            }
            motIdx = sel;
            m = fn_1_6C54(&thisP->motions, motIdx);
            mot = *m;

            if (thisP->motNo != motIdx) {
                fn_1_20BE8(&thisP->model, 0x40000002);
                CharMotionShiftSet(thisP->team, mot, 0.0f, 8.0f, 0x40000001);
                thisP->motNo = motIdx;
            }
        }
        thisP->idle = 0;
    } else {
        if (CharMotionShiftIDGet(thisP->team) < 0) {
            m2 = fn_1_6C54(&thisP->motions, 0);
            mot2 = *m2;

            if (thisP->motNo != 0) {
                fn_1_20BE8(&thisP->model, 0x40000002);
                CharMotionShiftSet(thisP->team, mot2, 0.0f, 8.0f, 0x40000001);
                thisP->motNo = 0;
            }
        }
        thisP->idle++;
    }
    {
        f64 x = thisP->pos.x;
        f64 z = thisP->pos.z;
        f64 len = sqrt(x * x + z * z);

        if (len > 600.0) {
            thisP->hidden = 1;
            thisP->shown = 1;
            thisP->vel.y = 0.0f;
            M784_SET_CB(thisP->state, lbl_1_data_330);
        }
    }
    {
        pos = thisP->pos;
        if (fn_1_30D0(&pos, &thisP->vel)) {
            f64 len;

            thisP->hidden = 1;
            thisP->shown = 1;
            len = sqrt(thisP->vel.x * thisP->vel.x + thisP->vel.z * thisP->vel.z);
            thisP->vel.x = 1000.0 * (thisP->vel.x / len) / SecToFramesF32(2.0f);
            thisP->vel.z = 1000.0 * (thisP->vel.z / len) / SecToFramesF32(2.0f);
            thisP->vel.y = 1000.0f / SecToFramesF32(1.0f);
            M784_SET_CB(thisP->state, lbl_1_data_33C);
        } else if (fn_1_CB0(&pos, &thisP->vel)) {
            thisP->hidden = 1;
            thisP->vel.x *= 1000.0f / SecToFramesF32(2.0f);
            thisP->vel.z *= 1000.0f / SecToFramesF32(2.0f);
            thisP->vel.y = 1000.0f / SecToFramesF32(1.0f);
            thisP->timer = SecToFramesF32(2.0f);
            {
                f64 yaw = thisP->yaw;
                Vec posArg;
                Vec rotArg;
                Vec *pRot;
                Vec *pPos;
                M779STAGE *wave;

                rot.x = 0.0f;
                rot.y = yaw;
                rot.z = 0.0f;
                rotArg = rot;
                pRot = &rotArg;
                posArg = thisP->pos;
                pPos = &posArg;
                wave = (M779STAGE *)thisP->ctrl;
                fn_1_AC4C(wave, pPos, pRot);
            }
            M784_SET_CB(thisP->state, lbl_1_data_348);
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

extern M784DELEGATE lbl_1_data_36C;

extern M784DELEGATE lbl_1_data_354;

/* Blown-away state: slides out toward 700 units from the arena center along the current direction, falls under
   gravity and switches to the next state (data_354) below y = -2000; plays motion 3. */
#pragma dont_inline off
void fn_1_CE50(M779ACTOR *thisP)
{
    f64 x = thisP->pos.x;
    f64 z = thisP->pos.z;
    f64 len = sqrt(x * x + z * z);
    f64 tx = 700.0 * x / len;
    f64 tz = 700.0 * z / len;
    s16 *m;
    s16 mot;

    thisP->pos.x += (tx - thisP->pos.x) / fn_1_11B8(0.1);
    thisP->pos.z += (tz - thisP->pos.z) / fn_1_11B8(0.1);
    thisP->vel.y -= 0.27240694444444447;
    thisP->pos.y += thisP->vel.y;
    if (thisP->pos.y < -2000.0f) {
        M784_SET_CB(thisP->state, lbl_1_data_354);
    }
    m = fn_1_6C54(&thisP->motions, 3);
    mot = *m;
    if (thisP->motNo != 3) {
        fn_1_20BE8(&thisP->model, 0x40000002);
        CharMotionShiftSet(thisP->team, mot, 0.0f, 8.0f, 0x40000001);
        thisP->motNo = 3;
    }
}
#pragma dont_inline reset

/* Actor idle update: when the timer runs out shows the actor and arms the next state; finishes a pending motion reset. */
#pragma dont_inline on
void fn_1_D36C(M779ACTOR *thisP)
{
    s16 *m;
    s16 mot;
    f64 s;
    Vec v;

    fn_1_20BB0(&thisP->model, 1);
    if (--thisP->timer < 0) {
        thisP->shown = 1;
        s = thisP->yaw;
        v.x = 0.0f;
        v.y = s;
        v.z = 0.0f;
        M784_SET_CB(thisP->state, lbl_1_data_36C);
    }
    m = (s16 *)fn_1_6C54(&thisP->motions, 0);
    mot = *m;
    if (thisP->motNo != 0) {
        fn_1_20BE8(&thisP->model, 0x40000002);
        CharMotionShiftSet(thisP->team, mot, 0.0f, 8.0f, 0x40000001);
        thisP->motNo = 0;
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* Moves the actor with the stick: motion speed follows the stick (doubled below half tilt), the yaw turns
   toward the stick at up to 13.7 degrees a frame, and the actor walks along its facing. Returns 0 when idle. */
u8 fn_1_D4D8(M779ACTOR *thisP, Vec *stick)
{
    f32 k;
    f32 speed;
    f32 rad;
    f64 dot;
    f64 s;
    f64 c;
    Vec dir;
    Vec mv;

    thisP->turn = PSVECMag(stick);
    if (thisP->turn < 0.01f) {
        Hu3DMotionSpeedSet(ModelRecId(&thisP->model), 1.0f);
        return 0;
    }
    speed = thisP->turn;
    if (thisP->turn < 0.5) {
        speed = 2.0f * thisP->turn;
    }
    Hu3DMotionSpeedSet(ModelRecId(&thisP->model), speed);
    thisP->targetYaw = M725_RAD2DEG(atan2(stick->x, stick->z));
    thisP->yaw += fn_1_1408(thisP->targetYaw, thisP->yaw, 13.666667f);
    rad = M725_DEG2RAD(thisP->yaw);
    c = cos(rad);
    s = sin(rad);
    dir.x = s;
    dir.y = 0.0f;
    dir.z = c;
    dot = PSVECDotProduct(&dir, stick);
    k = 7.0f;
    k *= 100.0 / 60.0 * dot;
    PSVECScale(&dir, &mv, k * thisP->turn);
    PSVECAdd(&mv, &thisP->pos, &thisP->pos);
    return 1;
}
#pragma dont_inline reset

void fn_1_E078(M779ACTOR *thisP, Vec *out);

/* Reads the stick of this actor's pad into out (x, 0, -y) while the game runs; a COM goes through fn_1_E078. */
void fn_1_D71C(M779ACTOR *thisP, Vec *out)
{
    f32 sx;
    f32 sy;

    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    if (fn_1_1F9F0() == 2) {
        if (thisP->stun > 0) {
            thisP->stun--;
        } else {
            sx = 0.0f;
            sy = 0.0f;
            if (thisP->padNo < 0) {
                fn_1_E078(thisP, out);
            } else {
                if (thisP->mainStick != 0) {
                    sx = HuPadStkXf[thisP->padNo];
                    sy = HuPadStkYf[thisP->padNo];
                } else {
                    sx = HuPadSubStkXf[thisP->padNo];
                    sy = HuPadSubStkYf[thisP->padNo];
                }
                out->x = (f64)sx; // MATCH HACK
                out->y = 0.0f;
                out->z = -(f64)sy; // MATCH HACK
            }
        }
    }
}

/* Actor destructor: deletes the controller, the motion vector and the model, then the base. */
#pragma cplusplus on
extern "C" M779ACTOR *fn_1_B318(M779ACTOR *self, s16 del)
{
    if (self != 0) {
        if (&self->ctrl != 0) {
            delete (M779VObj *)self->ctrl;
        }
        if (&self->motions != 0) {
            if (&self->motions != 0) {
                if (&self->motions != 0) {
                    u16 **p = &self->motions.data;

                    if (*p != 0) {
                        u16 **q = &self->motions.data;
                        u16 *d = *q;

                        fn_1_13A6C(d);
                    }
                }
            }
        }
        if (&self->model != 0) {
            if (&self->model != 0) {
                fn_1_20B68(&self->model, -1);
            }
        }
        if (self != 0) {
            fn_1_1EDC4((LNODE *)self, 0);
        }
        if (del > 0) {
            fn_1_13A6C(self);
        }
    }
    return self;
}
#pragma cplusplus reset

extern M784DELEGATE lbl_1_data_2F4;

/* Puts every visible actor into its next state (data_2F4) with the wait counter at 1. */
void fn_1_B930(void)
{
    M779ACTOR *it;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_498.next;
    f2 = first;
    it = (M779ACTOR *)f2;
    end = &lbl_1_bss_498;

    while ((LNODE *)it != end) {
        if (it->hidden == 0) {
            M784_SET_CB(it->state, lbl_1_data_2F4);
            it->wait = 1;
        }
        {
            LNODE *next = ((LNODE *)it)->next;

            it = (M779ACTOR *)next;
        }
    }
}

/* DRAFT: adapted from a similar function (REL:fn_1_B34C, 87% similar); behavior not verified. */
/* Knocked-out state: flies up 5000 units in 1.5 seconds, then hides. */
static inline void M779_MotionSet(M779ACTOR *thisP, s32 motIdx, u8 loop)
{
    s16 *m = (s16 *)fn_1_6C54(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        fn_1_20BE8(&thisP->model, 0x40000002);
        CharMotionShiftSet(thisP->team, mot, 0.0f, 8.0f, loop == 0 ? 0x40000001 : 0);
        thisP->motNo = motIdx;
    }
}

void fn_1_D1F8(M779ACTOR *thisP)
{
    thisP->rot.y += 1.0f / SecToFramesF32(0.5f);
    if (thisP->rot.y > 1.0f) {
        thisP->rot.y = 1.0f;
    }
    thisP->pos.x += thisP->vel.x;
    thisP->pos.y += thisP->vel.y;
    thisP->pos.z += thisP->vel.z;
    if (thisP->pos.y > 3000.0f) {
        M784_SET_CB(thisP->state, lbl_1_data_360);
    }
    M779_MotionSet(thisP, 3, 0);
}

void fn_1_D4A8(u8 *volatile thisP)
{
    fn_1_20BB0((M784MODELREC *)(thisP + 0x68), 1);
}

/* COM decision: picks a mode from the difficulty table (odd modes also get a random target up to 550 units
   away) and a 0.5-2.5 second timer. */
void fn_1_D890(M779ACTOR *thisP)
{
    thisP->aiMode = lbl_1_data_378[thisP->dif][fn_1_232D4() & 15];
    if (thisP->aiMode & 1) {
        Vec fwd;
        Mtx rot;

        fwd.x = 0.0f;
        fwd.y = 0.0f;
        fwd.z = 550.0f * fn_1_23358();
        PSMTXRotRad(rot, 'y', 0.017453292f * (360.0f * fn_1_23358() - 180.0f));
        PSMTXMultVec(rot, &fwd, &thisP->aiDir);
    }
    thisP->aiTimer = SecToFramesF32(0.5f) + SecToFramesF32(2.0f) * fn_1_23358();
}

/* COM steering. From mode 2 on, a shot right above the actor (lists 1E8 and 10) makes it pick a target 100 units
   away from the shot (mode 3). The target is kept inside the 550-unit arena; out = the direction to it (pulled back
   toward the center for a hard COM outside the arena). Returns 1 with out = 0 when the target is reached. */
#pragma dont_inline off
u8 fn_1_D9CC(M779ACTOR *thisP, Vec *out)
{
    f64 len;
    f32 r2;

    if (thisP->aiMode >= 2) {
        Vec shot;

        if (fn_1_32E4(&thisP->pos, &shot)) {
            out->x = thisP->pos.x - shot.x;
            out->z = thisP->pos.z - shot.z;
            if (fabs(out->x) < 0.1 && fabs(out->z) < 0.1) {
                Vec fwd;
                Mtx rot;

                fwd.x = 0.0f;
                fwd.y = 0.0f;
                fwd.z = 1.0f;
                PSMTXRotRad(rot, 'y', 0.017453292f * (360.0f * fn_1_23358() - 180.0f));
                PSMTXMultVec(rot, &fwd, out);
            } else {
                PSVECNormalize(out, out);
            }
            thisP->aiDir.x = thisP->pos.x + 100.0f * out->x;
            thisP->aiDir.z = thisP->pos.z + 100.0f * out->z;
            thisP->aiMode = 3;
        }
    }
    if (thisP->aiMode >= 2) {
        Vec shot;

        if (fn_1_F78(&thisP->pos, &shot)) {
            out->x = thisP->pos.x - shot.x;
            out->z = thisP->pos.z - shot.z;
            if (fabs(out->x) < 0.1 && fabs(out->z) < 0.1) {
                Vec fwd;
                Mtx rot;

                fwd.x = 0.0f;
                fwd.y = 0.0f;
                fwd.z = 1.0f;
                PSMTXRotRad(rot, 'y', 0.017453292f * (360.0f * fn_1_23358() - 180.0f));
                PSMTXMultVec(rot, &fwd, out);
            } else {
                PSVECNormalize(out, out);
            }
            thisP->aiDir.x = thisP->pos.x + 100.0f * out->x;
            thisP->aiDir.z = thisP->pos.z + 100.0f * out->z;
            thisP->aiMode = 3;
        }
    }
    len = sqrt(thisP->aiDir.x * thisP->aiDir.x + thisP->aiDir.z * thisP->aiDir.z);
    if (len > 550.0) {
        thisP->aiDir.x = 550.0 * (thisP->aiDir.x / len);
        thisP->aiDir.z = 550.0 * (thisP->aiDir.z / len);
    }
    out->x = thisP->aiDir.x - thisP->pos.x;
    out->z = thisP->aiDir.z - thisP->pos.z;
    out->y = 0.0f;
    if (thisP->dif >= 2) {
        r2 = thisP->pos.x * thisP->pos.x + thisP->pos.z * thisP->pos.z;
        if (r2 > 302500.0) {
            out->x -= thisP->pos.x;
            out->z -= thisP->pos.z;
        }
    }
    if (fabs(out->x) < 25.0 && fabs(out->z) < 25.0) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        return 1;
    }
    PSVECNormalize(out, out);
    return 0;
}

/* COM brain: modes 0 and 2 hold position, 1 and 3 walk to the target and pick a new mode on arrival. */
void fn_1_E078(M779ACTOR *thisP, Vec *out)
{
    if (--thisP->aiTimer < 0) {
        fn_1_D890(thisP);
    }
    switch (thisP->aiMode) {
    case 0:
    case 2:
        thisP->aiDir.x = thisP->pos.x;
        thisP->aiDir.y = thisP->pos.y;
        thisP->aiDir.z = thisP->pos.z;
        fn_1_D9CC(thisP, out);
        break;
    case 1:
    case 3:
        if (fn_1_D9CC(thisP, out)) {
            fn_1_D890(thisP);
        }
        break;
    }
}
#pragma dont_inline reset

/* fn_1_E344 <- m716DLL:fn_1_A75C (99%) */
/* Controller holder dtor: virtual delete of the controller, then itself. */
#pragma cplusplus on
namespace std {
namespace __fn_1_E344 {
struct ScoreDisplay {
    void *link[2];
    virtual ~ScoreDisplay();
};
struct ScoreDisplaySlot {
    ScoreDisplay *display;
};
extern "C" ScoreDisplaySlot *fn_1_E344(ScoreDisplaySlot *self, s16 mode)
{
    if (self) {
        delete self->display;
        if (mode > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

void *fn_1_E3C0(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

/* DRAFT: adapted from a similar function (REL:fn_1_BC60, 92% similar); behavior not verified. */
/* Static initializer: player timing constants, the player list and the rise speed. */
void fn_1_E418(void)
{
    LNODE *l;
    LNODE *l2;

    lbl_1_bss_480 = fn_1_22C0(2);
    lbl_1_bss_484 = 210;
    lbl_1_bss_488 = 210;
    l = &lbl_1_bss_498;
    fn_1_1EDB8((M782LNODE *)l);
    l2 = l;
    fn_1_1379C(l2, fn_1_E4A4, lbl_1_bss_48C);
}

void *fn_1_E4A4(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

void fn_1_E4FC(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_E55C(tmp2, end, func);
}

void fn_1_E55C(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_E5BC(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_E9C0(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* Same for the 4 players, keeps the first 2. */
void fn_1_E670(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_E9C0(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* Same, keeps all 4 (two identical copies). */
void fn_1_E74C(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_E9C0(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Same, keeps all 4 (two identical copies). */
void fn_1_E828(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_E9C0(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Sorts all 8 players in place (the world setup uses it to get the slot order). */
void fn_1_E904(u32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_E9C0((s32 *)out, (s32 *)out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_158. */
#pragma cplusplus on
namespace std {
namespace __fn_1_E9C0 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
inline void iter_swap(s32 *a, s32 *b)
{
    s32 saved = *a;
    *a = *b;
    *b = saved;
}
extern "C" void fn_1_F428(s32 *first, s32 *last);
extern "C" void fn_1_EC24(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_ED14(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_F040(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_4A0;
extern "C" s8 lbl_1_bss_4A4;
extern "C" void fn_1_E9C0(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_F428(first, last);
            return;
        }
        if (!lbl_1_bss_4A4) { /* the static sample offset is set on the first use */
            lbl_1_bss_4A0 = -4;
            lbl_1_bss_4A4 = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_4A0 % 5);
        if (++lbl_1_bss_4A0 >= 5) {
            lbl_1_bss_4A0 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_4A0 % cycle);
        if (++lbl_1_bss_4A0 >= 5) {
            lbl_1_bss_4A0 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_EC24(left, right, pivot);
        sort_less before;
        left = fn_1_ED14(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_F040(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_E9C0(first, left);
            first = left;
        } else {
            fn_1_E9C0(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_EC24(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M777_ISWAP(a, b);
        } else {
            if (*b < *a) {
                M777_ISWAP(a, b);
            }
            if ((u8)ac) {
                M777_ISWAP(b, c);
            } else {
                M777_ISWAP(a, c);
            }
        }
    }
}
#pragma dont_inline off
static inline u8 M777_ILt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static inline u8 M777_ILt1(M777ICMP *c, s32 *a)
{
    return M777_ILt0(a, c->piv);
}

static inline u8 M777_IGt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static inline u8 M777_IGt1(M777ICMP *c, s32 *a)
{
    return M777_IGt0(c->piv, a);
}


/* Partition with the predicate x < *piv. */
#pragma cplusplus on
namespace std {
namespace __fn_1_ED14 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
struct random_access_tag {
    random_access_tag() {}
};
inline void iter_swap(s32 *a, s32 *b)
{
    swap(*a, *b);
}
template <class Predicate>
inline s32 *__partition_guarded(s32 *first, s32 *last, const Predicate &pred, random_access_tag)
{
    for (;;) {
        while (pred(*first)) {
            ++first;
        }
        while (!pred(*--last)) {
        }
        if (first < last) {
            iter_swap(first, last);
            ++first;
        } else {
            return first;
        }
    }
}
template <class Predicate> inline s32 *partition(s32 *first, s32 *last, const Predicate &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
extern "C" s32 *fn_1_ED14(s32 *first, s32 *last, const before_pivot &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Same partition with the predicate !(*piv < x). */
#pragma cplusplus on
namespace std {
namespace __fn_1_F040 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
struct random_access_tag {
    random_access_tag() {}
};
inline void iter_swap(s32 *a, s32 *b)
{
    swap(*a, *b);
}
template <class Predicate>
inline s32 *__partition_guarded(s32 *first, s32 *last, const Predicate &pred, random_access_tag)
{
    for (;;) {
        while (pred(*first)) {
            ++first;
        }
        while (!pred(*--last)) {
        }
        if (first < last) {
            iter_swap(first, last);
            ++first;
        } else {
            return first;
        }
    }
}
template <class Predicate> inline s32 *partition(s32 *first, s32 *last, const Predicate &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
extern "C" s32 *fn_1_F040(s32 *first, s32 *last, const not_after_pivot &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Selection sort. */
void fn_1_F428(s32 *first, s32 *last)
{
    s32 *end;
    s32 *i;
    s32 *min;
    s32 *m2;
    s32 *m3;

    if (first != last) {
        end = last - 1;
        for (; first < end;) {
            i = first;
            min = i;
            if (i != last) {
                i++;
                for (; i != last;) {
                    if (*i < *min) {
                        min = i;
                    }
                    i++;
                }
            }
            m2 = min;
            m3 = m2;
            if (m3 != first) {
                M777_ISWAP(m3, first);
            }
            first++;
        }
    }
}

/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_F4C8(u16 mask)
{
    s32 i;
    HU3D_CAMERA *c;

    c = Hu3DCamera;
    for (i = 0; i < 16; i++, c++) {
        if (mask & (1u << i)) {
            return c;
        }
    }
    return Hu3DCamera;
}

M784SNDVIEW *fn_1_F52C(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_4F0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_4F0;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_F590(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    h = t * fabs(tmp.z);
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}

/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_F6E4(f32 dist)
{
    M784RANGE *r = &lbl_1_data_5B0;
    f32 t;
    s32 v;

    if (dist < r->near) {
        dist = r->near;
    }
    if (dist > r->far) {
        dist = r->far;
    }
    t = 1.0 - (dist - r->near) / (r->far - r->near);
    t = t * t;
    v = (s32)((f32)r->lo + t * (f32)(r->hi - r->lo));
    return v;
}

/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_F7D8(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

/* Fade-out state. */
s32 fn_1_F8C8(s32 id)
{
    return HuAudFXPlay(id);
}

/* Fade-out state. */
void fn_1_F8F0(s32 id)
{
    HuAudFXStop(id);
}

/* Sets the distance range table (data_710). */
void fn_1_F918(s32 lo, s32 hi, f32 far, f32 near)
{
    M784RANGE *r = &lbl_1_data_5B0;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

void fn_1_F944(void)
{
}

/* Sets the view entries of every camera bit in mask. */
void fn_1_F948(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M784SNDVIEW *v;
    s32 i;

    v = lbl_1_data_4F0;
    i = 0;
    while (i < 16) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
        i++;
        v++;
    }
}

/* View layouts by player count / split mode. */
void fn_1_F9A8(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_F948(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_F948(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_F948(1, 0x30, 0x40, 0.59999996f);
        fn_1_F948(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_F948(5, 0x30, 0x40, 1.2f);
        fn_1_F948(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_F948(1, 0x30, 0x38, 0.29999998f);
        fn_1_F948(2, 0x38, 0x40, 0.29999998f);
        fn_1_F948(4, 0x40, 0x48, 0.29999998f);
        fn_1_F948(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_FDD0(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_F4C8(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_F6E4(PSVECMag(&d));
}

typedef struct M753SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M779SNDVIEW;

f32 M784_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M779SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    h = t * fabs(tmp.z);
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}
s16 fn_1_FF54(u16 mask, Vec *pos)
{
    M779SNDVIEW *view = (M779SNDVIEW *)fn_1_F52C(mask);
    Vec out;

    M784_Proj(pos, &out, (HU3D_CAMERA *)fn_1_F4C8(mask), view);
    return fn_1_F7D8(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_101EC(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M779SNDVIEW *view;
    Vec out;
    f32 dist;

    view = (M779SNDVIEW *)fn_1_F52C(mask);
    dist = M784_Proj(pos, &out, (HU3D_CAMERA *)fn_1_F4C8(mask), view);
    *vol = (s16)fn_1_F6E4(dist);
    *pan = fn_1_F7D8(&out.x, (s32 *)view);
}

void fn_1_105CC(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_FF54(mask, pos));
}

void fn_1_1088C(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_FF54(mask, pos), delay);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_10B54 {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_4F0[16];
extern "C" SoundVolumeCurve lbl_1_data_5B0;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_4F0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_4F0;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_5B0;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" s32 HuAudFXPlayVolPan(s32 id, s16 volume, s32 pan);
extern "C" void fn_1_10B54(u16 mask, s32 id, const Vec *source)
{
    s16 volume;
    s32 pan;
    soundVolumeAndPan(mask, source, &volume, &pan);
    HuAudFXPlayVolPan(id, volume, pan);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_10F4C {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_4F0[16];
extern "C" SoundVolumeCurve lbl_1_data_5B0;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_4F0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_4F0;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_5B0;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" s32 HuAudFXPlayDelayVolPan(s32 id, s16 volume, s32 pan, u16 delay);
extern "C" void fn_1_10F4C(u16 mask, s32 id, const Vec *source, u16 delay)
{
    s16 volume;
    s32 pan;
    soundVolumeAndPan(mask, source, &volume, &pan);
    HuAudFXPlayDelayVolPan(id, volume, pan, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

s16 fn_1_1134C(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_FF54(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_1161C(u16 mask, s32 id, Vec *pos)
{
    CharModelVoicePanSet(id, fn_1_FF54(mask, pos));
}

s32 fn_1_118DC(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_F4C8(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_F6E4(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_11A7C(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_F4C8(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_F6E4(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_11C14 {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_4F0[16];
extern "C" SoundVolumeCurve lbl_1_data_5B0;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_4F0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_4F0;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_5B0;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" void CharModelVoicePanSet(s32 character, s16 pan);
extern "C" void CharModelVoiceVolSet(s32 character, s16 volume);
inline s16 soundPanAt(u16 mask, const Vec *source)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    soundProject(source, &projected, soundCamera(mask), param);
    return soundPan(&projected.x, param);
}
inline s16 soundVolumeAt(u16 mask, const Vec *source)
{
    HU3D_CAMERA *camera = soundCamera(mask);
    Vec difference;
    PSVECSubtract(&camera->pos, source, &difference);
    return soundVolume(PSVECMag(&difference));
}
extern "C" void fn_1_11C14(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
s32 fn_1_12060(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}
#pragma dont_inline off

#pragma dont_inline on
void fn_1_12098(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;
    u8 cmp[2];

    m = lbl_1_bss_4A8;
    if (m == 0) {
        n = fn_1_1396C(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_4A8 = self;
            base = self;
            fn_1_12E44(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline off

SPRCACHE *fn_1_12118(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_129D8(m, *q);
            }
        }
        if (del > 0) {
            fn_1_13A6C(m);
        }
    }
    return m;
}
#pragma dont_inline off

void fn_1_1219C(void)
{
    SPRCACHE *t = lbl_1_bss_4A8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_129D8(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_4A8 = NULL;
        }
        fn_1_13A6C(m);
    }
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_12238(s32 id)
{
    SPRNODE *e;
    SPRCACHE *a = lbl_1_bss_4A8;
    SPRCACHE *b = a;
    SPRCACHE *m = b;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    ANIMDATA *anim;
    SPRPAIR *pp;

    fn_1_128CC(&it.n, m, &id);
    cur = it;
    e = (SPRNODE *)SprRoot(m);
    end.n = e;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        return (ANIMDATA *)pp->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    {
        ANIMDATA **vp = (ANIMDATA **)&fn_1_127A4(m, &id)->val;

        *vp = anim;
    }
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
void fn_1_122F8(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;
    u8 cmp[2];

    m = lbl_1_bss_4A8;
    if (m == 0) {
        n = fn_1_1396C(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_4A8 = self;
            base = self;
            fn_1_12E44(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline off

void fn_1_12378(void)
{
    SPRCACHE *t = lbl_1_bss_4A8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_129D8(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_4A8 = NULL;
        }
        fn_1_13A6C(m);
    }
}

void fn_1_12414(s32 *ids, s32 volatile count)
{
    s32 *end = ids + count;

    while (ids != end) {
        SPRITER e;
        SPRITER it;
        SPRITER cur;
        s32 k;
        SPRCACHE *m;
        SPRCACHE *m3;
        SPRCACHE *m2;
        SPRCACHE *em;
        SPRNODE **er2;
        SPRCACHE *a;
        SPRCACHE *b;
        SPRNODE **er;
        SPRPAIR *pp;

        k = *ids++;
        a = lbl_1_bss_4A8;
        b = a;
        m = b;
        m2 = m;
        fn_1_128CC(&it.n, m2, &k);
        cur = it;
        em = m;
        er = &em->root;
        er2 = er;
        e.n = (SPRNODE *)er2;
        if (cur.n != e.n) {
            pp = &cur.n->pair;

            (void)pp;
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            ANIMDATA **vp;
            ANIMDATA **vp2;

            m3 = m;
            vp = (ANIMDATA **)&fn_1_127A4(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}
#pragma dont_inline off

ANIMDATA *fn_1_12504(s32 id)
{
    SPRITER end;
    SPRITER it;
    SPRITER cur;
    s32 k = id;
    ANIMDATA *anim;
    SPRCACHE *m;
    ANIMDATA *ret;
    SPRPAIR *pp;
    ANIMDATA **vp2;
    SPRCACHE *m3;
    SPRCACHE *m2;
    SPRCACHE *e;
    SPRNODE *en;

    {
        SPRCACHE *a = lbl_1_bss_4A8;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_128CC(&it.n, m2, &k);
    cur = it;
    e = m;
    {
        SPRNODE **er = &e->root;

        en = (SPRNODE *)er;
    }
    end.n = en;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = (ANIMDATA *)pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = (ANIMDATA **)&fn_1_127A4(m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}
/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite's range). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_125E0 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_128CC(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_127A4(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_128CC(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_127A4(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_4A8;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_4A8;
}
inline __anim_entry &__anim_of(const __iterator &p)
{
    return static_cast<__anim_map::node *>(const_cast<__node_base *>(p.position))->value;
}
inline ANIMDATA *readAnim(s32 id)
{
    AnimCache *cache = animCache();
    __iterator position = cache->find(id);
    if (!(position == cache->end())) {
        return __anim_of(position).second;
    }
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, 2));
    (*cache)[id] = anim;
    HuSprAnimLock(anim);
    return anim;
}
extern "C" void fn_1_125E0(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline off

SPRCACHE *fn_1_12728(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_129D8(m, *q);
        }
        if (del > 0) {
            fn_1_13A6C(m);
        }
    }
    return m;
}
/* Key comparator (std::less<int>). */
#pragma dont_inline off
#pragma dont_inline on
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_127A4 {
extern "C" __int_map::node *fn_1_12E84(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_127A4(__int_map *self, const s32 &key)
{
    __int_map::node *before = 0;
    __int_map::node *parent = reinterpret_cast<__int_map::node *>(&self->node_root.second());
    __int_map::node *p = static_cast<__int_map::node *>(self->root());
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(key, p->value)) {
            p = static_cast<__int_map::node *>(p->left);
            left = true;
        } else {
            before = parent;
            p = static_cast<__int_map::node *>(p->right);
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(before->value, key)) {
        return fn_1_12E84(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_128CC {
extern "C" __iterator fn_1_128CC(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_129D8(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_129D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_129D8(m, (c)->right);      }      fn_1_13648(fn_1_12E40(m), &(c)->pair);      fn_1_13620(fn_1_12E38((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_129D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_129D8(m, (c)->right);      }      fn_1_13648(fn_1_12E40(m), &(c)->pair);      fn_1_13620(fn_1_12E38((SPRCACHE *)m), (c), 1);      }      fn_1_12E40(m);      fn_1_12E38((SPRCACHE *)m);      fn_1_13A6C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_129D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_129D8(m, (c)->right);      }      fn_1_13648(fn_1_12E40(m), &(c)->pair);      fn_1_13620(fn_1_12E38((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_129D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_129D8(m, (c)->right);      }      fn_1_13648(fn_1_12E40(m), &(c)->pair);      fn_1_13620(fn_1_12E38((SPRCACHE *)m), (c), 1);      }      fn_1_12E40(m);      fn_1_12E38((SPRCACHE *)m);      fn_1_13A6C(b);      }      fn_1_1361C(m);      fn_1_13618(&m->root);      fn_1_13A6C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_129D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_129D8(m, (c)->right);      }      fn_1_13648(fn_1_12E40(m), &(c)->pair);      fn_1_13620(fn_1_12E38((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_129D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_129D8(m, (c)->right);      }      fn_1_13648(fn_1_12E40(m), &(c)->pair);      fn_1_13620(fn_1_12E38((SPRCACHE *)m), (c), 1);      }      fn_1_12E40(m);      fn_1_12E38((SPRCACHE *)m);      fn_1_13A6C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_129D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_129D8(m, (c)->right);      }      fn_1_13648(fn_1_12E40(m), &(c)->pair);      fn_1_13620(fn_1_12E38((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_129D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_129D8(m, (c)->right);      }      fn_1_13648(fn_1_12E40(m), &(c)->pair);      fn_1_13620(fn_1_12E38((SPRCACHE *)m), (c), 1);      }      fn_1_12E40(m);      fn_1_12E38((SPRCACHE *)m);      fn_1_13A6C(b);      }      fn_1_1361C(m);      fn_1_13618(&m->root);      fn_1_13A6C(a);
    }
    (void)n;
    fn_1_13A6C(n);
}

void *fn_1_12E38(SPRCACHE *m)
{
    return &m->root;
}

extern void *fn_1_12E40(void *a)
{
}

void fn_1_12E44(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}
#pragma dont_inline off

/* Allocates a node under `parent`, links it and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_12E84 {
extern "C" char lbl_1_data_5DB[];
extern "C" void fn_1_12FEC(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_5C0[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_5DB> __map_lbl_1_data_5DB;
extern "C" __map_lbl_1_data_5DB::node *fn_1_12E84(__map_lbl_1_data_5DB *self, __map_lbl_1_data_5DB::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_5C0);
    }
    __map_lbl_1_data_5DB::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12FEC(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_12FEC {
extern "C" void fn_1_134F4(__node_base *p, __node_base *&root);
extern "C" void fn_1_1342C(__node_base *p, __node_base *&root);
extern "C" void fn_1_12FEC(__node_base *p, __node_base *root)
{
    p->set_color(red);
    while (p != root && p->parent->color() == red) {
        if (p->parent == p->parent->parent->left) {
            __node_base *uncle = p->parent->parent->right;
            if (uncle && uncle->color() == red) {
                p->parent->set_color(black);
                uncle->set_color(black);
                p = p->parent->parent;
                p->set_color(red);
            } else {
                if (p == p->parent->right) {
                    p = p->parent;
                    fn_1_134F4(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_1342C(p->parent->parent, root);
            }
        } else {
            __node_base *uncle = p->parent->parent->left;
            if (uncle && uncle->color() == red) {
                p->parent->set_color(black);
                uncle->set_color(black);
                p = p->parent->parent;
                p->set_color(red);
            } else {
                if (p == p->parent->left) {
                    p = p->parent;
                    fn_1_1342C(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_134F4(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline off

/* Right rotation: the left child moves up. */
#pragma dont_inline on
void fn_1_1342C(SPRNODE *x, SPRNODE **root)
{
    SPRNODE *y = x->left;

    if (*root == x) {
        *root = y;
    }
    x->left = y->right;
    if (y->right != 0) {
        u32 *pf = &y->right->parent;

        *pf = (u32)x | (*pf & 1);
    }
    y->parent = (x->parent & ~1) | (y->parent & 1);
    {
        SPRNODE *p1 = SPR_PARR(x);

        if (x == p1->left) {
            SPRNODE *p2 = SPR_PARR(x);

            p2->left = y;
        } else {
            SPRNODE *p3 = SPR_PARR(x);

            p3->right = y;
        }
    }
    y->right = x;
    x->parent = (u32)y | (x->parent & 1);
}

/* Left rotation: the right child moves up. */
void fn_1_134F4(SPRNODE *x, SPRNODE **root)
{
    SPRNODE *y = x->right;

    if (*root == x) {
        *root = y;
    }
    x->right = y->left;
    if (y->left != 0) {
        u32 *pf = &y->left->parent;

        *pf = (u32)x | (*pf & 1);
    }
    y->parent = (x->parent & ~1) | (y->parent & 1);
    {
        SPRNODE *p1 = SPR_PARR(x);

        if (x == p1->left) {
            SPRNODE *p2 = SPR_PARR(x);

            p2->left = y;
        } else {
            SPRNODE *p3 = SPR_PARR(x);

            p3->right = y;
        }
    }
    y->left = x;
    x->parent = (u32)y | (x->parent & 1);
}

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_135BC(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_4A8 = NULL;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

extern void fn_1_13618(void *a)
{
}

extern void fn_1_1361C(void *a)
{
}

/* operator delete(allocator, ptr). */
void fn_1_13620(void *alloc, void *p, s32 n)
{
    fn_1_13A6C(p);
}

extern void fn_1_13648(void *alloc, void *p)
{
}

/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_1364C(s32 size)
{
    void *p;

    switch (lbl_1_rodata_750) {
        case 0:
            p = HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
            break;
        case 1:
        default:
            p = HuMemDirectMallocNum(HEAP_DATA, size, 0x10000000);
            break;
    }
    return p;
}

/* Creates the operator new heap (0x20000 bytes) on first use. */
void fn_1_136D0(void)
{
    if (lbl_1_bss_4B0 == 0) {
        s32 size = lbl_1_rodata_748;
        void *mem;

        switch (lbl_1_rodata_750) {
            case 0:
                mem = HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
                break;
            case 1:
            default:
                mem = HuMemDirectMallocNum(HEAP_DATA, size, 0x10000000);
                break;
        }
        {
            void *m2;
            void *m1;

            m1 = mem;
            m2 = m1;
            lbl_1_bss_4B0 = fn_1_13BC8(m2, size);
        }
    }
}

/* MSL __register_global_object. */
void fn_1_1379C(void *object, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_4B8;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_4B8 = regmem;
}

/* Runs the global destructor chain (MSL __destroy_global_chain). */
void fn_1_137C4(void)
{
    void **node;

    while ((node = lbl_1_bss_4B8) != 0) {
        lbl_1_bss_4B8 = (void **)node[0];
        ((void (*)(void *, s32))node[1])(node[2], -1);
    }
}

/* ---- ptmf helpers ---- */

#pragma optimization_level 4
/* __ptmf_test: nonzero when the member-function pointer is set. */
asm u8 __ptmf_test(M784DELEGATE *m)
{
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 4(r3)
    lwz r7, 8(r3)
    li r3, 1
    cmpwi r5, 0
    cmpwi cr6, r6, 0
    cmpwi cr7, r7, 0
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}

/* __ptmf_cmpr: nonzero when the two member-function pointers differ. */
asm u8 fn_1_13854(M784DELEGATE *a, M784DELEGATE *b)
{
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 0(r4)
    lwz r7, 4(r3)
    lwz r8, 4(r4)
    lwz r9, 8(r3)
    lwz r10, 8(r4)
    li r3, 1
    cmpw r5, r6
    cmpw cr6, r7, r8
    cmpw cr7, r9, r10
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}
#pragma optimization_level reset

/* Pointer-to-member call thunks (runtime). */
asm void fn_1_13890(void)
{
    nofralloc
    lwz r0, 0x0(r12)
    lwz r11, 0x4(r12)
    lwz r12, 0x8(r12)
    cmpwi r11, 0x0
    add r3, r3, r0
    blt skip
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 0x4(r12)
    lwz r12, 0x0(r12)
    add r3, r3, r0
skip:
    mtctr r12
    bctr
}

asm void fn_1_138C4(void)
{
    nofralloc
    lwz r0, 0x0(r12)
    lwz r11, 0x4(r12)
    lwz r12, 0x8(r12)
    cmpwi r11, 0x0
    add r4, r4, r0
    blt skip
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 0x4(r12)
    lwz r12, 0x0(r12)
    add r4, r4, r0
skip:
    mtctr r12
    bctr
}

asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0x0(r12)
    lwz r11, 0x4(r12)
    lwz r12, 0x8(r12)
    add r3, r3, r0
    cmpwi r11, 0x0
    blt skip
    lwzx r12, r3, r12
    lwzx r12, r12, r11
skip:
    mtctr r12
    bctr
}

asm void fn_1_13920(void)
{
    nofralloc
    lwz r0, 0x0(r12)
    lwz r11, 0x4(r12)
    lwz r12, 0x8(r12)
    add r4, r4, r0
    cmpwi r11, 0x0
    blt skip
    lwzx r12, r4, r12
    lwzx r12, r12, r11
skip:
    mtctr r12
    bctr
}

/* Binds a ptmf to an object adjustment. */
M784DELEGATE *fn_1_13948(s32 adj, M784DELEGATE *src, M784DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* ---- operator new / delete on the free-list heap ---- */

void *fn_1_1396C(u32 size)
{
    void *p;

    if (lbl_1_bss_4B0 == 0) {
        fn_1_136D0();
    }
    p = fn_1_13DB8(lbl_1_bss_4B0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_5F8, lbl_1_data_604, 0x20);
    return p;
}

/* ---- operator new / delete on the free-list heap ---- */

void *fn_1_139EC(u32 size)
{
    void *p;

    if (lbl_1_bss_4B0 == 0) {
        fn_1_136D0();
    }
    p = fn_1_13DB8(lbl_1_bss_4B0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_5F8, lbl_1_data_604, 0x20);
    return p;
}

void fn_1_13A6C(void *ptr)
{
    lbl_1_bss_4B0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_60C, lbl_1_data_604, 0x26);
    fn_1_13C18(lbl_1_bss_4B0, ptr);
}

void fn_1_13AD0(void *ptr)
{
    lbl_1_bss_4B0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_60C, lbl_1_data_604, 0x26);
    fn_1_13C18(lbl_1_bss_4B0, ptr);
}

/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_13B34(OPHEAP *h, HEAPBLK *blk, s32 size)
{
    s32 rem;
    HEAPBLK *nb;

    if (blk == 0) {
        return NULL;
    }
    rem = blk->size - size;
    if (rem < 0x20) {
        blk->size = -blk->size;
        return (u8 *)blk + 0x20;
    }
    nb = (HEAPBLK *)((u8 *)blk + size);
    nb->prev = blk->prev;
    nb->next = blk;
    blk->prev->next = nb;
    blk->prev = nb;
    blk->size = -size;
    nb->size = rem;
    nb->nextFree = h->freeHead;
    h->freeHead = nb;
    h->count++;
    return (u8 *)blk + 0x20;
}

OPHEAP *fn_1_13BC8(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_13D40(h, (u8 *)h + 0xC, size);
    return h;
}

/* Frees a block and merges it with free neighbours. */
void fn_1_13C18(OPHEAP *h, void *p)
{
    HEAPBLK *b0;
    HEAPBLK *blk;
    HEAPBLK *prev;
    HEAPBLK *next;

    if (p == 0) {
        return;
    }
    b0 = (HEAPBLK *)((u8 *)p - 0x20);
    blk = b0;
    blk->size = -blk->size;
    blk->nextFree = h->freeHead;
    h->freeHead = blk;
    prev = blk->prev;
    if (prev->size > 0 && prev > blk) {
        blk->size += prev->size;
        blk->prev = prev->prev;
        prev->prev->next = blk;
        fn_1_13CFC(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_13CFC(h, blk);
    }
}

/* Unlinks a block from the free list. */
void fn_1_13CFC(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_13D40(OPHEAP *h, void *base0, s32 size)
{
    void *volatile base = base0;
    HEAPBLK *volatile blk = (HEAPBLK *)(((u32)base + 0x1F) & ~0x1F);

    size -= (u32)blk - (u32)base;
    size &= ~0x1F;
    h->freeHead = blk;
    h->count = 1;
    h->last = blk;
    blk->prev = blk;
    blk->next = blk;
    blk->size = size;
    blk->nextFree = NULL;
}

void *fn_1_13DB8(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_13B34(h, fn_1_13E20(h, n), n);
}

/* First fit search of the free list. */
HEAPBLK *fn_1_13E20(OPHEAP *h, s32 size)
{
    HEAPBLK **link = &h->freeHead;

    while (*link != 0) {
        HEAPBLK *b = *link;

        if ((u32)b->size >= (u32)size) {
            *link = b->nextFree;
            return b;
        }
        link = &b->nextFree;
    }
    return NULL;
}

/* ---- Camera look-at helpers (M784LOOK: pos, up, target) ---- */

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_13E78(M784LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1425C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}
#pragma dont_inline reset

void fn_1_13F3C(M784LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1425C(look, &x, &y, &z);
    pitch = 0.017453292f * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

/* Rolls the up vector around the view direction. */
#pragma dont_inline on
void fn_1_14194(M784LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_14200(M784LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1425C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_1425C(M784LOOK *look, Vec *x, Vec *y, Vec *z)
{
    Mtx m;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    x->x = m[0][0];
    x->y = m[0][1];
    x->z = m[0][2];
    y->x = m[1][0];
    y->y = m[1][1];
    y->z = m[1][2];
    z->x = m[2][0];
    z->y = m[2][1];
    z->z = m[2][2];
}

/* Camera to world matrix. */
void fn_1_14304(M784LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* Moves the camera by v given in view space. */
void fn_1_14358(M784LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_143C0(look, &d);
}

/* Translates position and target by d. */
void fn_1_143C0(M784LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_14414(void *p)
{
#define LK ((M784LOOK *)p)
    LK->up.x = lbl_1_rodata_7E8;
    LK->up.y = lbl_1_rodata_7EC;
    LK->up.z = lbl_1_rodata_7E8;
    LK->pos.x = lbl_1_rodata_7E8;
    LK->pos.y = lbl_1_rodata_7E8;
    LK->pos.z = lbl_1_rodata_7F0;
    LK->target.x = lbl_1_rodata_7E8;
    LK->target.y = lbl_1_rodata_7E8;
    LK->target.z = lbl_1_rodata_7E8;
#undef LK
}

/* Moves the camera to pos, dragging the target along. */
void fn_1_144A8(M784LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_14514(M784LOOK *look, Vec *a, Vec *b, f32 t)
{
    Vec q;
    Vec p;
    Vec d;

    PSVECScale(a, &q, 1.0f - t);
    PSVECScale(b, &p, t);
    PSVECAdd(&q, &p, &p);
    PSVECSubtract(&p, &look->pos, &d);
    look->pos.x = p.x;
    look->pos.y = p.y;
    look->pos.z = p.z;
    PSVECAdd(&look->target, &d, &look->target);
}

void fn_1_145CC(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_1460C(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_1464C(M784LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_14684(M784LOOK *look, void *b, M784VEC *list)
{
    M784SOLVE s;
    M784SOLVE *sp = &s;
    M784VEC *va = &sp->a;
    M784VEC *va2 = va;
    M784VEC *vb;
    M784VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_14A78(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_13A6C(d);
    }
    fn_1_162B0(&s.a, 0);
    return res;
}

M784SOLVE *fn_1_14750(M784SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_13A6C(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_162B0(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_13A6C(s);
        }
    }
    return s;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M784INTVEC *fn_1_1481C(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_13A6C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

M784INTVEC *fn_1_148B0(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_13A6C(d);
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* Single target version of fn_1_14684. */
f32 fn_1_1493C(M784LOOK *look, void *b, void *target)
{
    M784SOLVE s;
    M784VEC list;
    M784VEC *lp = &list;
    M784VEC *lp2;
    M784SOLVE *sp;
    M784VEC *va;
    M784VEC *va2;
    M784VEC *vb;
    M784VEC *vb2;
    void *d2;
    void *d;
    f32 ret;
    f32 res2;
    f32 res;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_15810(lp2, 1, (s32 *)&target);
    sp = &s;
    va = &sp->a;
    va2 = va;
    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_14A78(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;
        fn_1_13A6C(d);
    }
    fn_1_162B0(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;
        fn_1_13A6C(d2);
    }
    return ret;
}

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_14A78(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr)
{
    if (fn_1_14B08(s, look, arr) > 0) {
        fn_1_14CD0(s, b);
        fn_1_14E70(s);
        fn_1_15148(s);
        fn_1_1521C(s, b);
        fn_1_1552C(s, look);
    }
}

/* Collects the sphere centers and radii into the solver and moves them into view space. */
typedef struct M779Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M779SPHERE;
typedef struct M779IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M779INTVEC;
s32 fn_1_14B08(M784SOLVE *s, M784LOOK *look, M784VEC *arr)
{
    f32 r;
    M779SPHERE **volatile ptmp;
    Vec *volatile dstA;
    f32 *volatile dstB;
    s32 volatile ccount;
    void *volatile dstv;
    void *volatile srcv;
    void *volatile dstw;
    void *volatile srcw;
    s32 n;
    s32 cnt;
    s32 i;
    M779SPHERE *sp;
    M779SPHERE ***pd;
    M779SPHERE **pp;
    Vec **pa;
    f32 **pb;
    Vec **pa1;
    Vec **pa2;
    Vec **pa3;
    Vec **pa4;
    f32 rr;

    n = arr->count;
    cnt = n;
    if (cnt <= 0) {
        return 0;
    }
    C_MTXLookAt(s->mtx, &look->pos, &look->up, &look->target);
    fn_1_16254(&s->a);
    s->b.count = 0;
    fn_1_16030(&s->a, cnt);
    fn_1_15908(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M779SPHERE ***)&arr->data;
        ptmp = (M779SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_834) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_15A3C(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M779INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
    }
    ccount = s->a.count;
    cnt = ccount;
    if (cnt <= 0) {
        return 0;
    }
    if (cnt > 1) {
        pa1 = (Vec **)&s->a.data;
        dstv = *pa1;
        pa2 = (Vec **)&s->a.data;
        srcv = *pa2;
        PSMTXMultVecArraySR(s->mtx, srcv, dstv, cnt);
    } else {
        pa3 = (Vec **)&s->a.data;
        dstw = *pa3;
        pa4 = (Vec **)&s->a.data;
        srcw = *pa4;
        PSMTXMultVecSR(s->mtx, srcw, dstw);
    }
    return cnt;
}
#pragma dont_inline off

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_14CD0 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_838; /* one half */
template <class T> inline T cameraMin(T first, T second) { return first < second ? first : second; }
struct CameraPerspective {
    f32 width;
    f32 height;
    f32 marginLeft;
    f32 marginRight;
    f32 marginTop;
    f32 marginBottom;
    f32 fovRadians;
};
template <class T> struct CameraList {
    u32 capacity;
    u32 count;
    T *data;
    u32 size() const { return count; }
    T *&storage_ref() { return data; }
    T &operator[](u32 index) { return storage_ref()[index]; }
};
/* The library keeps vectors of words in one shared class. */
struct FloatList {
    CameraList<u32> words;
    f32 &operator[](u32 index) { return reinterpret_cast<f32 &>(words[index]); }
};
struct CameraFitter {
    f32 distance;
    f32 view[3][4];
    CameraList<__vec3> centers;
    FloatList radii;
    f32 targetDepth;
    f32 aspect;
    f32 halfFovTangent;
    f32 horizontalSlope;
    f32 verticalSlope;
};
extern "C" void fn_1_14CD0(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_838);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Bounding box (in view space at the nearest depth) of all spheres. */
#pragma optimization_level 0
#pragma optimization_level reset
#pragma cplusplus on
namespace std {
namespace __fn_1_14E70 {
struct Vec3 {
    f32 x;
    f32 y;
    f32 z;
};
template <class T> struct __span {
    u32 capacity;
    u32 size_;
    T *data;
    T *&storage() { return data; }
    u32 size() const { return size_; }
    T &operator[](u32 index) { return storage()[index]; }
};
struct __float_span : __span<u32> {
    f32 &operator[](u32 index) { return reinterpret_cast<f32 &>(__span<u32>::operator[](index)); }
};
struct CameraFitter {
    f32 distance;
    f32 view[3][4];
    __span<Vec3> centers;
    __float_span radii;
    f32 targetDepth;
    f32 aspect;
    f32 halfFovTangent;
    f32 horizontalSlope;
    f32 verticalSlope;
    f32 left;
    f32 right;
    f32 top;
    f32 bottom;
};
template <class T> inline T cameraMin(T first, T second) { return first < second ? first : second; }
template <class T> inline T cameraMax(T first, T second) { return first > second ? first : second; }
extern "C" void fn_1_14E70(CameraFitter *self)
{
    s32 centerCount = self->centers.size();
    self->left = self->centers[0].x;
    self->right = self->centers[0].x;
    self->top = self->centers[0].y;
    self->bottom = self->centers[0].y;
    for (s32 index = 0; index < centerCount; ++index) {
        Vec3 &center = self->centers[index];
        f32 depth = center.z - self->targetDepth;
        if (!(depth < 0.0f)) {
            f32 horizontalRadius = self->horizontalSlope * depth + self->radii[index];
            f32 verticalRadius = self->verticalSlope * depth + self->radii[index];
            self->left = cameraMin(self->left, center.x - horizontalRadius);
            self->right = cameraMax(self->right, center.x + horizontalRadius);
            self->top = cameraMax(self->top, center.y + verticalRadius);
            self->bottom = cameraMin(self->bottom, center.y - verticalRadius);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma optimization_level 0
#pragma optimization_level reset

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
static f32 M782_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}
static f32 M782_Max2(f32 a, f32 b)
{
    return M782_Max1(a, b);
}
void fn_1_15148(M784SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M782_Max2(s->sx, s->sy);
}
#pragma dont_inline off

/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_1521C(M784SOLVE *s, void *b)
{
#define vp ((M784VPORT *)b)
    f32 *ml = &vp->mLeft;
    f32 *mr = &vp->mRight;
    f32 *mt = &vp->mTop;
    f32 *mb = &vp->mBottom;
    f32 mx = vp->w - (*ml + *mr);
    f32 my = vp->h - (*mt + *mb);

    if (s->sx > s->sy) {
        f32 extra;
        f32 k;

        s->sx = s->xmax - s->xmin;
        s->sy = s->sx * (my / mx);
        extra = s->sy - (s->ymax - s->ymin);
        k = M784_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M784_Clamp01(vp->biasX);
        s->xmin = s->xmin - k * extra;
        s->xmax = s->xmax + (1.0 - k) * extra;
    }
    s->xmin = s->xmin - s->sx * (*ml / mx);
    s->xmax = s->xmax + s->sx * (*mr / mx);
    s->ymax = s->ymax + s->sy * (*mt / my);
    s->ymin = s->ymin - s->sy * (*mb / my);
#undef vp
}

/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
#pragma dont_inline on
void fn_1_1552C(M784SOLVE *s, M784LOOK *look)
{
    look->target.x = (s->xmin + s->xmax) / 2;
    look->target.y = (s->ymax + s->ymin) / 2;
    look->target.z = s->zmin;
    look->pos.x = look->target.x;
    look->pos.y = look->target.y;
    look->pos.z = look->target.z + s->result;
    PSMTXTranspose(s->mtx, s->mtx);
    PSMTXMultVecSR(s->mtx, &look->target, &look->target);
    PSMTXMultVecSR(s->mtx, &look->pos, &look->pos);
}

/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_155F4(M784VPORT *v)
{
    v->w = lbl_1_rodata_848;
    v->h = lbl_1_rodata_84C;
    v->mLeft = lbl_1_rodata_850;
    v->mRight = lbl_1_rodata_850;
    v->mTop = lbl_1_rodata_854;
    v->mBottom = lbl_1_rodata_854;
    v->fov = lbl_1_rodata_858;
    v->biasX = lbl_1_rodata_838;
    v->biasY = lbl_1_rodata_838;
}

/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_15688(M784VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_85C * v->fov, near, far, v->w / v->h);
}

/* Reads the camera fov into the layout, converted to radians. */
void fn_1_15700(M784VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_860 * v->fov;
}
#pragma dont_inline off

void *fn_1_15758(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_162B0(v, 0);
        }
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

void *fn_1_157B8(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_162B0(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

/* vector<T*>(n, value): n copies of *valp. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15810 {
extern "C" char lbl_1_data_635[];
extern "C" char lbl_1_data_620[];
extern "C" void fn_1_15810(__vector<u32, lbl_1_data_635> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_620);
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = self->size_ = count;
        u32 *out;
        u32 remaining = count;
        out = self->storage_ref();
        for (; remaining != 0; ++out, --remaining) {
            *out = value;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15908 {
extern "C" char lbl_1_data_635[];
extern "C" char lbl_1_data_66C[];
extern "C" void fn_1_15908(__vector<u32, lbl_1_data_635> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_66C);
    }
    u32 *old = self->storage_ref();
    self->storage_ref() = self->allocator_ref().allocate(count);
    if (old) {
        copy(old, old + self->size_, self->storage_ref());
        self->allocator_ref().deallocate(old, self->capacity_ref());
    }
    self->capacity_ref() = count;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15A3C {
extern "C" char lbl_1_data_635[];
extern "C" char lbl_1_data_64F[];
extern "C" void fn_1_15A3C(__vector<__vec3, lbl_1_data_635> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_64F);
        }
        if (self->size_ + count <= self->capacity()) {
            __vec3 *last = self->end();
            u32 tail = last - position;
            const __vec3 *source = &value;
            if (count > tail) {
                __vec3 *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                __vec3 *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                __vec3 *in = last - count;
                __vec3 *out = last;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
                if (last - (tail - count) <= source && source < last) {
                    source += count;
                }
                copy_backward(position, position + (tail - count), last);
            }
            fill_n(position, count, *source);
        } else {
            __vector<__vec3, lbl_1_data_635> temporary(self->allocator_ref());
            u32 newSize = self->size_ + count;
            u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
            while (newSize > newCapacity) {
                if (newCapacity < limit / 2) {
                    newCapacity *= 2;
                } else {
                    newCapacity = limit;
                }
            }
            temporary.storage_ref() = temporary.allocator_ref().allocate(newCapacity);
            temporary.capacity_ref() = newCapacity;
            __vec3 *out = temporary.storage_ref();
            __vec3 *in = self->begin();
            __vec3 *last = self->end();
            while (in < position) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            while (count != 0) {
                temporary.allocator_ref().construct(out, value);
                ++out;
                --count;
                ++temporary.size_;
            }
            while (in < last) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            temporary.swap(*self);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* vector<Vec>::reserve(n). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_16030 {
extern "C" char lbl_1_data_635[];
extern "C" char lbl_1_data_66C[];
extern "C" void fn_1_16030(__vector<__vec3, lbl_1_data_635> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_66C);
        }
        __vector<__vec3, lbl_1_data_635> temporary(self->allocator_ref());
        temporary.data_ = temporary.allocator_ref().allocate(count);
        temporary.capacity_ref() = count;
        __vec3 *out = temporary.storage_ref();
        __vec3 *first = self->begin();
        __vec3 *last = self->end();
        while (first < last) {
            temporary.allocator_ref().construct(out, *first);
            ++first;
            ++out;
            ++temporary.size_;
        }
        temporary.swap(*self);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline off

/* vector<Vec>::clear (Vec has no destructor). */
#pragma cplusplus on
namespace std {
namespace __fn_1_16254 {
extern "C" void fn_1_16254(__vector<__vec3> *self)
{
    __vec3 *first = self->storage_ref();
    __vec3 *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
#pragma cplusplus on
namespace std {
namespace __fn_1_162B0 {
extern "C" __vector<__vec3> *fn_1_162B0(__vector<__vec3> *self, s16 flags)
{
    if (self) {
        self->clear();
        if (self->storage_ref()) {
            self->allocator_ref().deallocate(self->storage_ref(), self->capacity_ref());
        }
        if (flags > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */
void fn_1_16354(M784LOOK *look, M784POSE *pose)
{
    Mtx m;

    PSMTXQuat(m, &pose->q);
    look->up.x = m[0][1];
    look->up.y = m[1][1];
    look->up.z = m[2][1];
    look->pos.x = pose->pos.x;
    look->pos.y = pose->pos.y;
    look->pos.z = pose->pos.z;
    look->target.x = pose->pos.x - m[0][2];
    look->target.y = pose->pos.y - m[1][2];
    look->target.z = pose->pos.z - m[2][2];
}
#pragma dont_inline off

/* Pose of a look. */
void fn_1_163F4(M784LOOK *look, M784POSE *pose)
{
    Mtx m;

    fn_1_14304(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */
void fn_1_16458(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_8A4 - t);
    PSVECScale(&b->pos, &s2, t);
    PSVECAdd(&s1, &s2, &p);
    PSMTXQuat(m, &q);
    out->up.x = m[0][1];
    out->up.y = m[1][1];
    out->up.z = m[2][1];
    out->pos.x = p.x;
    out->pos.y = p.y;
    out->pos.z = p.z;
    out->target.x = p.x - m[0][2];
    out->target.y = p.y - m[1][2];
    out->target.z = p.z - m[2][2];
}
#pragma dont_inline off

/* Blends two looks. */
void fn_1_16568(M784LOOK *out, M784LOOK *a, M784LOOK *b, f32 t)
{
    M784POSE pa;
    M784POSE pb;

    fn_1_163F4(a, &pa);
    fn_1_163F4(b, &pb);
    M784_BlendLook(out, &pa, &pb, t);
}

/* ---- Camera focus nodes (camera targets collected by fn_1_169C0) ---- */

#pragma dont_inline on
M777FOCUS *fn_1_166D8(M777FOCUS *p, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    fn_1_16B40((u8 *)p);
    p->w = lbl_1_rodata_8A8;
    return p;
}

/* Copy constructor. */
M777FOCUS *fn_1_16750(M777FOCUS *p, M777FOCUS *src)
{
    fn_1_168C4(p, src);
    fn_1_16B40((u8 *)p);
    return p;
}

M777FOCUS *fn_1_16794(M777FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->w = ((f32 *)pos)[3];
    fn_1_16B40((u8 *)p);
    return p;
}

M777FOCUS *fn_1_16828(M777FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    fn_1_16B40((u8 *)p);
    p->w = lbl_1_rodata_8A8;
    return p;
}

void fn_1_168C4(M777FOCUS *dst, M777FOCUS *src)
{
    dst->pos.x = src->pos.x;
    dst->pos.y = src->pos.y;
    dst->pos.z = src->pos.z;
    dst->w = src->w;
    dst->val = src->val;
    dst->flagA = (u8)src->flagA;
    dst->flagB = (u8)src->flagB;
}
#pragma dont_inline off

void fn_1_1692C(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

void fn_1_16950(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

void *fn_1_1696C(void *p, s16 del)
{
    if (p != 0) {
        fn_1_16B60(p);
        if (del > 0) {
            fn_1_13A6C(p);
        }
    }
    return p;
}

/* Appends every active focus node with the given id to the list. */
void fn_1_169C0(M777VEC *list, s32 idx)
{
    M777FOCUS *it = lbl_1_bss_4C0;

    while (it != 0) {
        if (it->flagA && it->val == idx) {
            void ***pd = &list->data;
            void **end = *pd + list->count;

            VecInsert(list, end, 1, (void **)&it);
        }
        it = it->next;
    }
}

void fn_1_16A80(M777VEC *list, s32 idx)
{
    M777FOCUS *it = lbl_1_bss_4C0;

    while (it != 0) {
        if (it->flagB && it->val == idx) {
            void ***pd = &list->data;
            void **end = *pd + list->count;

            VecInsert(list, end, 1, (void **)&it);
        }
        it = it->next;
    }
}

void fn_1_16B40(u8 *p)
{
    *(void **)(p + 0x18) = lbl_1_bss_4C0;
    lbl_1_bss_4C0 = p;
}

/* Unlinks a node from the focus list. */
#pragma dont_inline on
void fn_1_16B60(M777FOCUS *p)
{
    M777FOCUS **link = (M777FOCUS **)&lbl_1_bss_4C0;

    while (*link != p) {
        link = &(*link)->next;
    }
    *link = p->next;
}

void fn_1_16B9C(M777FLAGS *p, u32 v)
{
    p->val = v;
}

void fn_1_16BAC(M777FLAGS *p)
{
    p->flagA = 0;
}

void fn_1_16BC0(M777FLAGS *p)
{
    p->flagA = 1;
}

void fn_1_16BD4(M777FLAGS *p)
{
    p->flagB = 0;
}

void fn_1_16BE8(M777FLAGS *p)
{
    p->flagB = 1;
}

/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
#pragma dont_inline on
M784CAMMOTION *fn_1_16BFC(M784CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1C718(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_6C8;
    thisP->vtbl = lbl_1_data_6C8 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_16D24(thisP, bit);
    fn_1_20BB0((M784MODELREC *)thisP, 0x40000002);
    return thisP;
}

M784CAMMOTION *fn_1_16C94(M784CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_6C8;
        thisP->vtbl = lbl_1_data_6C8 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_1C7F4(thisP->base, 0);
        if (thisP != 0) {
            fn_1_20B68((M784MODELREC *)thisP, -1);
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

void fn_1_16D24(M784CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_20B68((M784MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_20F44((M784MODELREC *)thisP, 0);
    fn_1_21D0C((M784MODELREC *)thisP, lbl_1_rodata_8B0, 1);
}

typedef struct M751ModelRec_s {
    /* 0x00 */ s16 model;
} M779MODELREC;

void fn_1_16DB0(M784CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_16E60(thisP)) {
        s16 m = (s16)(s32)((M779MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_16E0C(M784CAMMOTION *thisP)
{
    if ((u8)fn_1_16E60(thisP)) {
        s16 m = (s16)(s32)((M779MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}

s32 fn_1_16E60(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_16E94(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_8B4;
    }
    return fn_1_21B84((M784MODELREC *)thisP) / fn_1_21C70((M784MODELREC *)thisP);
}

/* Releases the model once the motion is done. */
void fn_1_16F0C(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_21EB4((M784MODELREC *)thisP)) {
        fn_1_20B68((M784MODELREC *)thisP, -1);
    }
}

/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */

asm void fn_1_16F6C(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_16F0C
}

/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */

asm void fn_1_16F74(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_16C94
}

M784MODELREC *fn_1_16F7C(M784MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_20B68((M784MODELREC *)thisP, -1);
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

void fn_1_16FD4(void)
{
}

void fn_1_16FD8(void)
{
}

/* Look holder ctor: flags 0/0/1 and the default look. */
void *fn_1_16FDC(void *p)
{
#define P ((M784LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_14414(p);
    return p;
#undef P
}

void fn_1_17040(void *look, s32 a, s32 b)
{
}

/* Look copy. */
void fn_1_17044(M784LOOK *dst, M784LOOK *src)
{
    M784LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
void *fn_1_170A4(M784EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    M784EVHUB *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_191C0((SPRCACHE *)&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1C130(&p->queue, &t2, &vec);
    fn_1_1B6AC(&vec, 0);
    lbl_1_bss_4C8 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_928;
    return p;
}
#pragma dont_inline off

void *fn_1_1715C(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1B6AC(p, 0);
            }
        }
        if (del > 0) {
            fn_1_13A6C(p);
        }
    }
    return p;
}

void *fn_1_171C4(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1B6AC(v, 0);
        }
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

void *fn_1_17224(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1B6AC(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

SPRCACHE *fn_1_1727C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1888C(m, *q);
            }
        }
        if (del > 0) {
            fn_1_13A6C(m);
        }
    }
    return m;
}

/* World/event class dtor. */
u8 *fn_1_17300(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_4C8 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_1B6AC((M784VEC *)(p + 0x10), 0);
                }
            }
        }
        if (p != 0) {
            if (p != 0) {
                void **r = (void **)p + 1;
                void **r1 = r;

                if (*r1 != 0) {
                    void **q = (void **)p + 1;
                    void **q1 = q;

                    fn_1_1888C((struct M784EvMap_s *)p, (struct M784EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            fn_1_13A6C(p);
        }
    }
    return p;
}
#pragma dont_inline reset

/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_173CC {
extern "C" void fn_1_19200(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_198A0(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_1979C(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_19660(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_198A0(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_1979C(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_19200(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_19660(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_1B2FC(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_186C8(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1906C(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_186C8(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_1906C(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_173CC(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_1B2FC(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

/* map<s32, set>::value_type dtor (two identical copies). */
#pragma dont_inline on
EVPAIR *fn_1_17578(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_19200(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_13A6C(p);
        }
    }
    return p;
}

/* map<s32, set>::value_type dtor (two identical copies). */
#pragma dont_inline on
EVPAIR *fn_1_1760C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_19200(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_13A6C(p);
        }
    }
    return p;
}

/* Remove a listener functor from every key's set. */
void fn_1_176A0(EVMAP *m, M784FUNCTOR *f)
{
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    EVNODE *e0;
    EVPAIR *pr;

    bp = &m->begin;
    b0 = *bp;
    b = b0;
    it = b;
    e0 = (EVNODE *)&m->root;
    e2 = e0;
    e1 = e2;
    end = e1;
    while (it != end) {
        pr = &it->pair;
        s = &pr->set;
        fn_1_1862C(s, &f);
        fn_1_187D4(&it);
    }
}

/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_17730(void *self)
{
    M784EVHUB *hub;

    lbl_1_bss_4CC = self;
    hub = fn_1_1396C(sizeof(M784EVHUB));
    if (hub != 0) {
        M784EVHUB *h = hub;
        M784VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M784VEC *v2;
        M784EVHUB *h3;
        M784EVHUB *h2;
        M784VEC *v;

        h2 = h;
        fn_1_191C0(h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1C130(&h->queue, &t2, &vec);
        fn_1_1B6AC(&vec, 0);
        lbl_1_bss_4C8 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_928;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* Hub holder dtor. */
void *fn_1_17804(void *self, s16 del)
{
    if (self != 0) {
        M784EVHUB *tmp = lbl_1_bss_4C8;
        M784EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_4C8 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1B6AC(&hub->queue, 0);
                    }
                }
            }
            if (hub != 0) {
                if (hub != 0) {
                    EVNODE **r = &hub->map.root;
                    EVNODE **r1 = r;

                    if (*r1 != 0) {
                        EVNODE **q = &hub->map.root;
                        EVNODE **q1 = q;

                        fn_1_1888C((struct M784EvMap_s *)hub, *q1);
                    }
                }
            }
            fn_1_13A6C(hub);
        }
        if (self != 0) {
            lbl_1_bss_4CC = NULL;
        }
        if (del > 0) {
            fn_1_13A6C(self);
        }
    }
    return self;
}

/* Per-frame: advance the hub clock and fire every queued event that is due. */
void EngineUpdateA(void)
{
    M784EVHUB *tmp = lbl_1_bss_4C8;
    M784EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M784VEC *q;

        t = fn_1_1B48C((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M784QENT *e1 = (M784QENT *)*dp;
            M784QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_179D8(hub, (M784EVMSG *)e);
            fn_1_1C018(q);
        }
    }
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_179D8 {
extern "C" void fn_1_187D4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17BA0(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_6E8[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_187D4(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    __vector<EventEntry> queue;
    s32 compare;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_186C8(__channel_map *self, const s32 &key);
extern "C" void fn_1_179D8(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_186C8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17BA0), packet));
            return;
        }
    }
    printf(lbl_1_data_6E8, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M779FunctorV {
public:
    virtual ~M779FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" s32 fn_1_17BA0(M784FUNCTOR *f, void *arg)
{
    ((M779FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off
#pragma dont_inline on

/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17BE0 {
extern "C" void fn_1_187D4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17BA0(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_6E8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1C09C(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_4C8;
extern "C" const f32 lbl_1_rodata_928;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_187D4(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    EventQueue queue;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_186C8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_186C8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17BA0), packet));
            return;
        }
    }
    printf(lbl_1_data_6E8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_4C8; }
extern "C" void fn_1_17BE0(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_928) {
            fn_1_1C09C(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_17E5C(void *p)
{
    *(void **)p = &lbl_1_data_730;
    *(void **)p = &lbl_1_data_720;
}

/* Listener base dtor: unregister from every key. */
#pragma push
#pragma dont_inline on
void *fn_1_17E78(void *p, s16 del)
{
#define self ((M784FUNCTOR *)p)
    M784EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M784EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;

    if (self != 0) {

        self->vtbl = (void *)&lbl_1_data_720;
        tmp = lbl_1_bss_4C8;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M784FUNCTOR *fp;

            fp = self;
            bp = &hub->map.begin;
            b0 = *bp;
            b = b0;
            it = b;
            e0 = (EVNODE *)&hub->map.root;
            e2 = e0;
            e1 = e2;
            end = e1;
            while (it != end) {
                pr = &it->pair;
                s = &pr->set;
                fn_1_1862C(s, &fp);
                fn_1_187D4(&it);
            }
        }
        if (self != 0) {
            self->vtbl = (void *)&lbl_1_data_730;
        }
        if (del > 0) {
            fn_1_13A6C(self);
        }
    }
    return p;
#undef self
}
#pragma pop

/* Register functor f for event key on the hub. */
void fn_1_17F64(void *f, s32 key)
{
    M784EVHUB *hub;
    M784EVHUB *tmp;

    tmp = lbl_1_bss_4C8;
    hub = tmp;
    fn_1_173CC(&hub->map, key, f);
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17FB8 {
extern "C" void fn_1_187D4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17BA0(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_6E8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1C09C(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_4C8;
extern "C" const f32 lbl_1_rodata_928;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_187D4(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    EventQueue queue;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_186C8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_186C8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17BA0), packet));
            return;
        }
    }
    printf(lbl_1_data_6E8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_4C8; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_928) {
            fn_1_1C09C(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_17FB8(s32 channel, u32 value, void *context, f32 delay)
{
    EventPacket packet = {};
    packet.channel = channel;
    packet.type = value;
    packet.context = context;
    sendEvent(packet, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __SeqLog {
extern "C" void fn_1_187D4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17BA0(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_6E8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1C09C(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_4C8;
extern "C" const f32 lbl_1_rodata_928;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_187D4(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    EventQueue queue;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_186C8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_186C8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17BA0), packet));
            return;
        }
    }
    printf(lbl_1_data_6E8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_4C8; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_928) {
            fn_1_1C09C(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void SeqLog(s32 channel, u32 value, f32 delay)
{
    EventPacket packet = {};
    packet.channel = channel;
    packet.type = value;
    sendEvent(packet, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_18534(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1888C(m, *q);
        }
        if (del > 0) {
            fn_1_13A6C(m);
        }
    }
    return m;
}
/* Key comparator (std::less<int>). */
#pragma dont_inline off

SPRCACHE *fn_1_185B0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_19200(m, *q);
        }
        if (del > 0) {
            fn_1_13A6C(m);
        }
    }
    return m;
}
/* Key comparator (std::less<int>). */
#pragma dont_inline off

/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_1862C(FNSET *s, M784FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_198E0(&tmp, s, key);
    it = tmp;
    rp = &s->root;
    rp2 = rp;
    end = (FNNODE *)rp2;
    if (it == end) {
        return 0;
    }
    {
        FNNODE *x = it;
        FNNODE **px = &x;

        fn_1_1A3E0(s, px);
    }
    return 1;
}
#pragma dont_inline off

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_186C8 {
extern "C" __iterator fn_1_186C8(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Tree iterator ++ (works for both node types). */
typedef struct SprNode_s_781 SPRNODE_781;

typedef struct SprPair_s_781 {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} SPRPAIR_781;

struct SprNode_s_781 {
    /* 0x00 */ SPRNODE_781 *left;
    /* 0x04 */ SPRNODE_781 *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ SPRPAIR_781 pair;
};

void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_187D4(void *itp)
{
    if ((*(SPRNODE_781 **)itp)->right != 0) {
        SPRNODE_781 *x = (*(SPRNODE_781 **)itp)->right;
        SPRNODE_781 *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *(SPRNODE_781 **)itp = y;
    } else {
        u32 *pp;
        SPRNODE_781 *a;
        SPRNODE_781 *b;
        u32 *pq;
        SPRNODE_781 *g;
        u32 *pe;
        SPRNODE_781 *h;
        SPRNODE_781 *e;
        SPRNODE_781 *f;

        goto test;
    body:
        pp = &(*(SPRNODE_781 **)itp)->parent;
        a = (SPRNODE_781 *)(*pp & ~1);
        b = a;
        *(SPRNODE_781 **)itp = b;
    test:
        pq = &(*(SPRNODE_781 **)itp)->parent;
        g = (SPRNODE_781 *)(*pq & ~1);
        h = g;
        if (*(SPRNODE_781 **)itp != h->left) {
            goto body;
        }
        pe = &(*(SPRNODE_781 **)itp)->parent;
        e = (SPRNODE_781 *)(*pe & ~1);
        f = e;
        *(SPRNODE_781 **)itp = f;
    }
}

/* EVMAP subtree erase (post order). */
#define EVF_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_19200(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_19200(s, (c)->right); \
    } \
    fn_1_1B4E0(fn_1_1905C(s), &(c)->key); \
    fn_1_1B4B8(fn_1_19054(s), (c), 1);

/* MATCH HACK */
#define EVF_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EVF_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EVF_ERASE3(C1) \
    } \
    fn_1_1905C(s); \
    (void)(b); \
    fn_1_19054(s); \
    fn_1_13A6C(b);

#define EVF_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EVF_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EVF_ERASE2(B1, C2, C3) \
    } \
    fn_1_1B4A8(s); \
    (void)(a); \
    fn_1_1B4A4(&s->root); \
    fn_1_13A6C(a);

#define EVE_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_19068(m); \
    fn_1_17578(&(b)->pair, -1); \
    fn_1_19060(m); \
    fn_1_13A6C(b);

#define EVE_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EVE_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EVE_ERASE2(B1, C2, C3) \
    } \
    fn_1_1B4B4(m); \
    if (&(a)->pair != 0) { \
        fn_1_1B354(&(a)->pair.set, -1); \
    } \
    fn_1_1B4B0(&m->root); \
    fn_1_13A6C(a);

#define s (&n->pair.set)
void fn_1_1888C(EVMAP *m, EVNODE *n)
{
    EVNODE *volatile rc0;
    EVNODE *volatile rc1;
    EVNODE *volatile rc2;
    EVNODE *volatile rc3;
    FNNODE *volatile fc0;
    FNNODE *volatile fc1;
    FNNODE *volatile fc2;
    FNNODE *volatile fc3;
    EVMAP *volatile t18;
    FNNODE **volatile t14;
    FNNODE **volatile t10;
    void *volatile tc;
    FNNODE **volatile t8;
    FNNODE *root;
    FNNODE *fb0;
    FNNODE *fb1;
    EVNODE *lb0;
    EVNODE *lb1;
    EVNODE *rb0;
    EVNODE *rb1;
    EVNODE *lc0;
    EVNODE *lc1;
    EVNODE *lc2;
    EVNODE *lc3;

    if (n->left != 0) {
        EVNODE *a = n->left;
        EVE_ERASE1(a, lb0, lb1, lc0, lc1, lc2, lc3)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        EVE_ERASE1(a, rb0, rb1, rc0, rc1, rc2, rc3)
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                t14 = &(&n->pair.set)->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_1B4AC(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    EVF_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    fn_1_13A6C(n);
}
#undef s
#undef EVF_ERASE1
#undef EVF_ERASE2
#undef EVF_ERASE3
#undef EVE_ERASE1
#undef EVE_ERASE2

void *fn_1_19054(SPRCACHE *m)
{
    return &m->root;
}

extern void *fn_1_1905C(void *a)
{
}

void *fn_1_19060(SPRCACHE *m)
{
    return &m->root;
}

extern void *fn_1_19068(void *p)
{
}

#pragma cplusplus on
namespace std {
namespace __fn_1_1906C {
extern "C" const bool lbl_1_data_742;
extern "C" const bool lbl_1_data_743;
extern "C" __int_map::node *fn_1_199C8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1906C(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_199C8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_742);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_743);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_191C0(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}
#pragma dont_inline off

#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_1B4A8(m); \
    fn_1_1B4A4(&m->root); \
    fn_1_13A6C(a);
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_1905C(m); \
    fn_1_19054(m); \
    fn_1_13A6C(b);
#undef SPR_ERASE3
/* Child deleters of the tree erase. */
#pragma dont_inline on
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_19200(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_19200(m, (c)->right); \
    } \
    fn_1_1905C(m); \
    fn_1_1B4E0(m, &(c)->pair); \
    fn_1_1B4B8(fn_1_19054(m), (c), 1);
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_19200(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19200(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19200(m, (c)->right);      }      fn_1_1B4E0(fn_1_1905C(m), &(c)->pair);      fn_1_1B4B8(fn_1_19054((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19200(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19200(m, (c)->right);      }      fn_1_1B4E0(fn_1_1905C(m), &(c)->pair);      fn_1_1B4B8(fn_1_19054((SPRCACHE *)m), (c), 1);      }      fn_1_1905C(m);      fn_1_19054((SPRCACHE *)m);      fn_1_13A6C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19200(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19200(m, (c)->right);      }      fn_1_1B4E0(fn_1_1905C(m), &(c)->pair);      fn_1_1B4B8(fn_1_19054((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19200(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19200(m, (c)->right);      }      fn_1_1B4E0(fn_1_1905C(m), &(c)->pair);      fn_1_1B4B8(fn_1_19054((SPRCACHE *)m), (c), 1);      }      fn_1_1905C(m);      fn_1_19054((SPRCACHE *)m);      fn_1_13A6C(b);      }      fn_1_1B4A8(m);      fn_1_1B4A4(&m->root);      fn_1_13A6C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19200(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19200(m, (c)->right);      }      fn_1_1B4E0(fn_1_1905C(m), &(c)->pair);      fn_1_1B4B8(fn_1_19054((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19200(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19200(m, (c)->right);      }      fn_1_1B4E0(fn_1_1905C(m), &(c)->pair);      fn_1_1B4B8(fn_1_19054((SPRCACHE *)m), (c), 1);      }      fn_1_1905C(m);      fn_1_19054((SPRCACHE *)m);      fn_1_13A6C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19200(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19200(m, (c)->right);      }      fn_1_1B4E0(fn_1_1905C(m), &(c)->pair);      fn_1_1B4B8(fn_1_19054((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19200(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19200(m, (c)->right);      }      fn_1_1B4E0(fn_1_1905C(m), &(c)->pair);      fn_1_1B4B8(fn_1_19054((SPRCACHE *)m), (c), 1);      }      fn_1_1905C(m);      fn_1_19054((SPRCACHE *)m);      fn_1_13A6C(b);      }      fn_1_1B4A8(m);      fn_1_1B4A4(&m->root);      fn_1_13A6C(a);
    }
    (void)n;
    fn_1_13A6C(n);
}
#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_1361C(m); \
    fn_1_13618(&m->root); \
    fn_1_13A6C(a);
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_12E40(m); \
    fn_1_12E38(m); \
    fn_1_13A6C(b);
#undef SPR_ERASE3
/* Child deleters of the tree erase. */
#pragma dont_inline on
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_129D8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_129D8(m, (c)->right); \
    } \
    fn_1_12E40(m); \
    fn_1_13648(m, &(c)->pair); \
    fn_1_13620(fn_1_12E38(m), (c), 1);

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19660 {
extern "C" const bool lbl_1_data_740;
extern "C" const bool lbl_1_data_741;
extern "C" __ptr_set::node *fn_1_19B08(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_19660(__ptr_set *self, const u32 &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__ptr_set::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__ptr_set::node *>(before)->value, value)) {
        p = fn_1_19B08(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_740);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_741);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1979C {
extern "C" __ptr_set::node *fn_1_19C54(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_1979C(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_19C54(self, other.root());
        self->root()->parent = reinterpret_cast<__node_base *>(&self->tail());
        self->front() = static_cast<__ptr_set::node *>(__leftmost(self->root()));
    } else {
        self->front() = reinterpret_cast<__ptr_set::node *>(&self->tail());
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_198A0(FNSET *s, u8 *a, u8 *b)
{
    s->size = 0;
    s->root = NULL;
    *(u8 *)&s->begin = *a;
    {
        FNNODE *r = (FNNODE *)&s->root;
        FNNODE **bp = &s->begin;

        *bp = r;
    }
}
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_198E0 {
extern "C" __iterator fn_1_198E0(__ptr_set *self, const u32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__ptr_set::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__ptr_set::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_199C8 {
extern "C" char lbl_1_data_759[];
extern "C" void fn_1_12FEC(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_773[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_1B538(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_759> __map_lbl_1_data_759;
extern "C" __map_lbl_1_data_759::node *fn_1_199C8(__map_lbl_1_data_759 *self, __map_lbl_1_data_759::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_773);
    }
    __map_lbl_1_data_759::node *added = self->node_alloc().allocate(1);
    fn_1_1B538(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12FEC(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19B08 {
extern "C" char lbl_1_data_759[];
extern "C" void fn_1_12FEC(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_773[];
typedef __tree<u32, less<u32>, lbl_1_data_759> __set_lbl_1_data_759;
extern "C" __set_lbl_1_data_759::node *fn_1_19B08(__set_lbl_1_data_759 *self, __set_lbl_1_data_759::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_773);
    }
    __set_lbl_1_data_759::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12FEC(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

typedef struct M779Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M779PTMF;
typedef struct M779Bound_s {
    /* 0x0 */ M779PTMF mfn;
    /* 0xC */ void *obj;
} M779BOUND;
typedef struct M779Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M779BOUND bound;
} M779FUNCTOR;
FNNODE *fn_1_19C54(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M779FUNCTOR **volatile vb0;
    FNNODE *volatile vac;
    FNNODE *volatile va8;
    FNNODE **volatile va4;
    FNNODE *volatile va0;
    FNNODE *volatile v9c;
    FNNODE *volatile v98;
    u32 *volatile v94;
    u32 volatile v90;
    FNNODE *volatile v8c;
    u32 *volatile v88;
    u32 volatile v84;
    M779FUNCTOR **volatile v80;
    M779FUNCTOR **volatile v7c;
    FNNODE *volatile v78;
    FNNODE **volatile v74;
    FNNODE *volatile v70;
    FNNODE *volatile v6c;
    FNNODE *volatile v68;
    u32 *volatile v64;
    u32 volatile v60;
    FNNODE *volatile v5c;
    u32 *volatile v58;
    u32 volatile v54;
    M779FUNCTOR **volatile v50;
    M779FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M779FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M779FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M779FUNCTOR **volatile v10;
    u8 volatile v0c;
    u8 volatile v0b;
    u8 volatile v0a;
    u8 volatile v09;
    u8 volatile v08;
    FNNODE *top;
    FNNODE *s2a;
    FNNODE *s2b;
    FNNODE *p2a;
    FNNODE *p2b;
    FNNODE *c3a;
    FNNODE *c3b;
    FNNODE *c3c;
    FNNODE *c3d;
    FNNODE *ls1;
    FNNODE *ls2;
    FNNODE *ls3;
    FNNODE *ls4;

    v44 = &dst->root;
    vc4 = v44;
    vbc = fn_1_1396C(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_759);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = fn_1_1396C(0x10);
        if (v9c == 0) {
            fn_1_1C6DC(lbl_1_data_759);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1B648(fn_1_19054((SPRCACHE *)dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_19C54(dst, ls1->left);
                fn_1_1A3CC(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_19C54(dst, ls1->right);
                fn_1_1A3CC(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1B614(fn_1_1905C(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1A370(c3a, fn_1_1A39C(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1B648(fn_1_19054((SPRCACHE *)dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_19C54(dst, ls2->left);
                fn_1_1A3CC(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_19C54(dst, ls2->right);
                fn_1_1A3CC(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1B614(fn_1_1905C(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1A370(c3b, fn_1_1A39C(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1905C(dst);
        if ((v80 = fn_1_1C6D4(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M779FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_1A39C(s2a);
        v2c = v78 = p2a;
        fn_1_1A344(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = fn_1_1396C(0x10);
        if (v6c == 0) {
            fn_1_1C6DC(lbl_1_data_759);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1B648(fn_1_19054((SPRCACHE *)dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_19C54(dst, ls3->left);
                fn_1_1A3CC(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_19C54(dst, ls3->right);
                fn_1_1A3CC(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1B614(fn_1_1905C(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1A370(c3c, fn_1_1A39C(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1B648(fn_1_19054((SPRCACHE *)dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_19C54(dst, ls4->left);
                fn_1_1A3CC(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_19C54(dst, ls4->right);
                fn_1_1A3CC(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1B614(fn_1_1905C(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1A370(c3d, fn_1_1A39C(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1905C(dst);
        if ((v50 = fn_1_1C6D4(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M779FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_1A39C(s2b);
        v14 = v48 = p2b;
        fn_1_1A344(&v48->parent, v0a != 0);
        va8 = p2b;
        top->right = va8;
        vb4 = &top->right->parent;
        *vb4 = (u32)top | (*vb4 & 1);
    }
    v10 = &top->key;
    if ((vb0 = v10) != 0) {
        *vb0 = src->key;
    } else {
        (void)top;
    }
    v09 = (u8)((src->parent & 1) != 0);
    v08 = (u8)(v09 & 0xFF);
    v0c = v08;
    if (v0c != 0) {
        top->parent |= 1;
    } else {
        top->parent &= ~1;
    }
    return top;
}

void fn_1_1A344(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_1A370(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

u8 fn_1_1A39C(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

void fn_1_1A3CC(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A3E0 {
extern "C" void fn_1_1A51C(__node_base *removed, __node_base *root);
extern "C" void fn_1_1A3E0(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1A51C(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A51C {
extern "C" void fn_1_1A51C(__node_base *removed, __node_base *root)
{
    __node_base *moved = removed;
    if (removed->left && removed->right) __increment(const_cast<const __node_base *&>(moved));
    __node_base *child = moved->left ? moved->left : moved->right;
    __node_base *parent = moved->parent;
    if (child) child->parent = parent;
    bool left;
    if (moved == moved->parent->left) {
        moved->parent->left = child;
        left = true;
    }
    else {
        moved->parent->right = child;
        left = false;
    }
    bool repair = moved->color() == black;
    if (moved != removed) {
        moved->parent = removed->parent;
        if (removed == moved->parent->left) moved->parent->left = moved;
        else moved->parent->right = moved;
        moved->left = removed->left;
        if (moved->left) moved->left->parent = moved;
        else parent = moved;
        moved->right = removed->right;
        if (moved->right) moved->right->parent = moved;
        else parent = moved;
        moved->set_color(removed->color());
        if (root == removed) root = moved;
    } else if (!child && removed == root) repair = false;
    if (repair) {
        while (child != root && (!child || child->color() == black)) {
            if (left) {
                __node_base *sibling = parent->right;
                if (sibling->color() == red) {
                    sibling->set_color(black);
                    parent->set_color(red);
                    __rotate_left(parent, root);
                    sibling = parent->right;
                }
                if ((!sibling->left || sibling->left->color() == black)
                    && (!sibling->right || sibling->right->color() == black)) {
                    sibling->set_color(red);
                    child = parent;
                    parent = child->parent;
                    left = child == parent->left;
                } else {
                    if (!sibling->right || sibling->right->color() == black) {
                        sibling->left->set_color(black);
                        sibling->set_color(red);
                        __rotate_right(sibling, root);
                        sibling = parent->right;
                    }
                    sibling->set_color(parent->color());
                    parent->set_color(black);
                    sibling->right->set_color(black);
                    __rotate_left(parent, root);
                    child = root;
                }
            } else {
                __node_base *sibling = parent->left;
                if (sibling->color() == red) {
                    sibling->set_color(black);
                    parent->set_color(red);
                    __rotate_right(parent, root);
                    sibling = parent->left;
                }
                if ((!sibling->left || sibling->left->color() == black)
                    && (!sibling->right || sibling->right->color() == black)) {
                    sibling->set_color(red);
                    child = parent;
                    parent = child->parent;
                    left = child == parent->left;
                } else {
                    if (!sibling->left || sibling->left->color() == black) {
                        sibling->right->set_color(black);
                        sibling->set_color(red);
                        __rotate_left(sibling, root);
                        sibling = parent->left;
                    }
                    sibling->set_color(parent->color());
                    parent->set_color(black);
                    sibling->left->set_color(black);
                    __rotate_right(parent, root);
                    child = root;
                }
            }
        }
        if (child) child->set_color(black);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

EVPAIR *fn_1_1B2FC(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1979C(dst, set);
    return self;
}
#pragma dont_inline off

SPRCACHE *fn_1_1B354(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_19200(m, *q);
            }
        }
        if (del > 0) {
            fn_1_13A6C(m);
        }
    }
    return m;
}
#pragma dont_inline off

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_1B3D8(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_4CC = NULL;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* Functor base dtor: restores the base vtable. */
void *fn_1_1B434(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_730;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

f32 fn_1_1B48C(f32 x)
{
    return lbl_1_rodata_950 * x;
}

extern void fn_1_1B4A4(void *a)
{
}

extern void fn_1_1B4A8(void *a)
{
}

extern void *fn_1_1B4AC(void *p)
{
}

extern void fn_1_1B4B0(void *p)
{
}

extern void fn_1_1B4B4(void *p)
{
}

/* operator delete(allocator, ptr). */
void fn_1_1B4B8(void *alloc, void *p, s32 n)
{
    fn_1_13A6C(p);
}

extern void fn_1_1B4E0(void *alloc, void *p)
{
}

/* operator delete(allocator, ptr). */
void fn_1_1B4E4(void *alloc, void *p, s32 n)
{
    fn_1_13A6C(p);
}

void fn_1_1B50C(void *alloc, void *elem)
{
    fn_1_17578(elem, -1);
}

void fn_1_1B538(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1B58C(p, srcv);
    }
}

EVPAIR *fn_1_1B58C(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1B5D8(&dst->set, &src->set);
    return dst;
}

FNSET *fn_1_1B5D8(FNSET *dst, FNSET *src)
{
    fn_1_1979C(dst, src);
    return dst;
}

void fn_1_1B614(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

void *fn_1_1B648(void *alloc, u32 n, void *hint)
{
    void *p = fn_1_1396C(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_759);
        fn_800F6464();
    }
    return p;
}

/* vector<M784MOTENT> dtor shape: clear, free the buffer, free the object. */
typedef struct M779Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M779VEC;
M784VEC *fn_1_1B6AC(M784VEC *v, s16 del)
{
#define v ((M779VEC *)v)
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1B738(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_13A6C(d);
        }
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
#undef v
}
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1B738 {
extern "C" void fn_1_1B738(__vector<__words<4> > *self)
{
    __words<4> *first = self->storage_ref();
    __words<4> *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline off

/* vector<M784QENT> range construction: allocate and copy [first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1B794 {
extern "C" char lbl_1_data_744[];
extern "C" char lbl_1_data_759[];
extern "C" void fn_1_1B794(__vector<EventEntry, lbl_1_data_759> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_744);
    }
    if (count != 0) {
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = count;
        EventEntry *out;
        out = self->begin();
        for (; first != last; ++first) {
            self->allocator_ref().construct(out, *first);
            ++out;
            ++self->size_;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<M784QENT>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1B914 {
extern "C" char lbl_1_data_759[];
extern "C" char lbl_1_data_78E[];
extern "C" void fn_1_1B914(__vector<EventEntry, lbl_1_data_759> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_78E);
        }
        if (self->size_ + count <= self->capacity()) {
            EventEntry *last = self->end();
            u32 tail = last - position;
            const EventEntry *source = &value;
            if (count > tail) {
                EventEntry *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                EventEntry *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                EventEntry *in = last - count;
                EventEntry *out = last;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
                if (last - (tail - count) <= source && source < last) {
                    source += count;
                }
                copy_backward(position, position + (tail - count), last);
            }
            fill_n(position, count, *source);
        } else {
            __vector<EventEntry, lbl_1_data_759> temporary(self->allocator_ref());
            u32 newSize = self->size_ + count;
            u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
            while (newSize > newCapacity) {
                if (newCapacity < limit / 2) {
                    newCapacity *= 2;
                } else {
                    newCapacity = limit;
                }
            }
            temporary.storage_ref() = temporary.allocator_ref().allocate(newCapacity);
            temporary.capacity_ref() = newCapacity;
            EventEntry *out = temporary.storage_ref();
            EventEntry *in = self->begin();
            EventEntry *last = self->end();
            while (in < position) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            while (count != 0) {
                temporary.allocator_ref().construct(out, value);
                ++out;
                --count;
                ++temporary.size_;
            }
            while (in < last) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            temporary.swap(*self);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* pop: pop_heap then drop the last element. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1C018 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1C33C(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_1C018(__queue *self)
{
    fn_1_1C33C(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* push: append at the end, then push_heap. */
void fn_1_1C09C(M784VEC *qv, M784QENT *volatile ent)
{
#define Q ((M784PQ *)qv)
    M784QENT **pd = &Q->data;
    M784QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M784QENT **pd2;
    M784QENT *last;
    M784QENT **pd3;
    M784QENT *first;

    fn_1_1B914(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_1C214(first, last, pc);
#undef Q
}

/* priority_queue ctor from a vector: copy the elements, then make_heap. */
#pragma dont_inline on
M784PQ *fn_1_1C130(M784PQ *v, u8 *volatile cmp, M784PQ *src)
{
    M784QENT **pd1;
    M784QENT **pd2;
    M784QENT **pd3;
    M784QENT **pd4;
    M784PQ *self = v;
    M784PQ *self2 = self;
    M784PQ *srcv = src;
    M784PQ *volatile src2 = srcv;
    u8 *pc1;
    M784QENT *last;
    M784QENT *first;
    u8 *pc2;
    M784QENT *mlast;
    M784QENT *mfirst;
    u8 c2;
    u8 al1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1;
    pc1 = &c1;
    pd1 = &src->data;
    last = *pd1 + src->count;
    pd2 = &src->data;
    first = *pd2;
    fn_1_1B794(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1C460(mfirst, mlast, pc2);
    return v;
}

/* push_heap. */
#pragma dont_inline off
void fn_1_1C214(M784QENT *first, M784QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M784QENT *pp;
    M784QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M784QENT tmp;

            QENT_TMP(tmp, cp)
            do {
                QENT_COPY(cp, pp)
                cp = pp;
                if (cp == first) {
                    break;
                }
                parent--;
                parent /= 2;
                pp = first + parent;
            } while (QEntGt(pp, &tmp));
            QENT_COPY(cp, &tmp)
        }
    }
}

/* pop_heap. */
void fn_1_1C33C(M784QENT *first, M784QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M784QENT t2;
    M784QENT t1;
    u8 *pc;

    if (n >= 2) {
        last--;
        if (n == 2) {
            QENT_TMP(t1, first)
            QENT_COPY(first, last)
            QENT_COPY(last, &t1)
        } else {
            n--;
            QENT_TMP(t2, last)
            QENT_COPY(last, first)
            c = *cmp;
            pc = &c;
            fn_1_1C5E8(first, n, 0, &t2, pc);
        }
    }
}

/* adjust_heap (sift down) with the comparator passed by value. */
static inline void M779HeapAdjust(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1C5E8(first, len, hole, val, pc);
}

/* make_heap. */
void fn_1_1C460(M784QENT *first, M784QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M784QENT *pp;
    M784QENT *cr;
    M784QENT *cl;
    s32 ci;
    s32 child;
    M784QENT *cp;

    if (n >= 2) {
        parent = (n - 2) / 2;
        pp = first + parent;
        ci = (parent + 1) * 2;
        cr = first + ci;
        cl = cr - 1;
        child = ci;
        cp = cr;
        if (ci == n || QEntGt(cr, cl)) {
            child--;
            cp = cl;
        }
        for (;;) {
            if (QEntGt(pp, cp)) {
                M784QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M779HeapAdjust(first, n, child, &tmp, *cmp);
            }
            if (parent-- == 0) {
                break;
            }
            pp--;
            ci -= 2;
            cr -= 2;
            cl -= 2;
            child = ci;
            cp = cr;
            if (QEntGt(cr, cl)) {
                child--;
                cp = cl;
            }
        }
    }
}

/* adjust_heap (sift down), the comparator is unused. */
void fn_1_1C5E8(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 *cmp)
{
    M784QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M784QENT *cp;

    while (child <= len) {
        cp = first + child;
        if (child == len || QEntGt(cp, cp - 1)) {
            child--;
            cp--;
        }
        if (QEntGt(val, cp)) {
            QENT_COPY(dst, cp)
            dst = cp;
            child++;
            child *= 2;
        } else {
            break;
        }
    }
    QENT_COPY(dst, val)
}

void *fn_1_1C6D4(s32 size, void *p)
{
    return p;
}

/* Print the message and abort (allocation failure). */
void fn_1_1C6DC(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

/* Base object ctor: list node, vtable (data_1508), type; registers itself under its type. */
M784OBJ *fn_1_1C718(M784OBJ *thisP, s32 volatile type)
{
    M784OBJ *base = thisP;
    M784REG *tmp;
    M784REG *reg;

    fn_1_1EDB8((LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_7B0;
    thisP->type = type;
    tmp = lbl_1_bss_40;
    reg = tmp;
    fn_1_1CB9C(reg, thisP);
    return thisP;
}

void *fn_1_1C79C(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_1C7F4(void *obj, s16 del)
{
#define o ((M779SOBJ *)obj)
    if (o != 0) {
        o->vtbl = &lbl_1_data_7B0;
        if (o != 0) {
            fn_1_1EDC4(o, 0);
        }
        if (del > 0) {
            fn_1_13A6C(o);
        }
    }
    return obj;
#undef o
}

/* Registry ctor: becomes the singleton, builds the three maps. */
void *fn_1_1C860(struct M784Reg_s *thisP)
{
    M784REG *self;
    void *pre;
    void *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_40 = thisP;
    self = thisP;
    fn_1_1E054(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1E654(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1E654(post, &postCmp[0], &postCmp[1]);
    return thisP;
}
#pragma dont_inline off

SPRCACHE *fn_1_1C8EC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1E094(m, *q);
            }
        }
        if (del > 0) {
            fn_1_13A6C(m);
        }
    }
    return m;
}
#pragma dont_inline off

/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C970 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C740(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C4D4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C5FC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D2B8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C740(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C4D4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_40;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_40;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_187D4(const __node_base *&position);
extern "C" void fn_1_1EDC4(Node *self, s16 mode);
extern "C" void fn_1_1E094(__hook_map *self, void *node);
extern "C" void fn_1_1DA94(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1C970(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_187D4(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1EDC4(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1E094(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1E094(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1DA94(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_40 = 0;
        }
        if (mode > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline off

typedef struct M779RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

/* Add an object to the list of its type; creates the list (and map entry) the first time. */
#pragma dont_inline on
void fn_1_1CB9C(M784REG *reg, M784OBJ *obj)
{
    REGINS ins;
    REGPAIR pair;
    REGITER it;
    REGITER found;
    s32 key;
    REGNODE *volatile end;
    volatile s32 tmpk;
    LNODE *volatile hv;
    REGINS *pi;
    LNODE *head;
    LNODE *h2;
    REGPAIR *pp;
    LNODE *lst;
    s32 kt2;
    LNODE *h3;
    REGNODE *e2;
    s32 kt;
    REGNODE **e1;

    kt = obj->type;
    key = kt;
    fn_1_1D610(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = fn_1_1396C(8);
        if (head != 0) {
            h2 = head;
            fn_1_1EDB8(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1DF00(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_1EE7C((LNODE *)obj, lst);
}

/* for_each callback: runs the object update (vtable +0xC). */
#pragma cplusplus on
class M779ObjV {
public:
    void *link[2];
    virtual ~M779ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_1CC84(void *obj)
{
    ((M779ObjV *)obj)->update();
}
#pragma cplusplus off
#pragma dont_inline on

/* Tick one type: pre hook, update of every object of the type, post hook. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1CCB8 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
struct GroupMap {
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1D988(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1D71C(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1D844(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1E500(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1E500(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1D988(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1D71C(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_40;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_40;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" s32 fn_1_1D270(s32 category);
extern "C" void fn_1_1CC84(void *object);
extern "C" void fn_1_1EAFC(GameObjectGroup *group, void (*callback)(void *));
extern "C" void fn_1_1CCB8(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1D270(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1EAFC(entry.second, fn_1_1CC84);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Per-frame engine tick: runs fn_1_1CCB8 for every type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __EngineUpdateB {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" void fn_1_187D4(const __node_base **position); /* tree iterator increment */
struct __group_iterator {
    const __node_base *position;
    __group_iterator(const __node_base *p) : position(p) {}
    __group_entry &operator*() const
    {
        return static_cast<__group_map::node *>(const_cast<__node_base *>(position))->value;
    }
    __group_iterator &operator++()
    {
        fn_1_187D4(&position);
        return *this;
    }
    bool operator!=(const __group_iterator &other) const { return position != other.position; }
};
/* The tree's own begin/end return the iterator by value; the map forwards them (two nested returns). */
struct GroupTree : __group_map {
    __group_iterator begin() { return front(); }
    __group_iterator end() { return reinterpret_cast<__node_base *>(&node_root.second()); }
};
struct GroupMap {
    GroupTree entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __group_iterator begin() { return entries.begin(); }
    __group_iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1D988(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1D71C(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1D844(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1E500(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1E500(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1D988(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1D71C(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
    void updateGroup(const __group_entry &entry);
};
extern "C" GameObjectManager *lbl_1_bss_40;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_40;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
template <class S, class T, class A> class mem_fun1_t {
public:
    typedef T *first_argument_type;
    typedef A second_argument_type;
    typedef S result_type;
    explicit mem_fun1_t(S (T::*p)(A)) : pm(p) {}
    S operator()(T *p, A x) const { return (p->*pm)(x); }
private:
    S (T::*pm)(A);
};
template <class S, class T, class A> inline mem_fun1_t<S, T, A> mem_fun(S (T::*f)(A)) { return mem_fun1_t<S, T, A>(f); }
template <class Op> class binder1st {
public:
    binder1st(const Op &x, typename Op::first_argument_type y) : op(x), value(y) {}
    typename Op::result_type operator()(typename Op::second_argument_type x) const { return op(value, x); }
protected:
    Op op;
    typename Op::first_argument_type value;
};
template <class Op, class T> inline binder1st<Op> bind1st(const Op &op, const T &x)
{
    return binder1st<Op>(op, typename Op::first_argument_type(x));
}
typedef void (GameObjectManager::*GroupUpdate)(const __group_entry &entry);
extern "C" GroupUpdate lbl_1_data_7C0; /* &GameObjectManager::updateGroup (fn_1_1CCB8) */
/* Per-frame engine tick: runs fn_1_1CCB8 for every type. */
extern "C" void EngineUpdateB(void)
{
    GameObjectManager *manager = GameObjectManager::instance();
    for_each(manager->groups.begin(), manager->groups.end(), bind1st(mem_fun(lbl_1_data_7C0), manager));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Set (fn != 0) or clear the pre hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1CFD4 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1D988(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1D71C(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1D844(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1E500(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1E500(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1D988(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1D71C(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_40;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_40;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1CFD4(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1D844(&manager->preUpdate, category);
        return;
    }
    if (manager->preUpdate.count(category) == 0) {
        manager->preUpdate.insert(make_pair(category, hook));
        return;
    }
    manager->preUpdate[category] = hook;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Set (fn != 0) or clear the post hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1D0DC {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1D988(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1D71C(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1D844(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1E500(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1E500(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1D988(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1D71C(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_40;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_40;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1D0DC(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1D844(&manager->postUpdate, category);
        return;
    }
    if (manager->postUpdate.count(category) == 0) {
        manager->postUpdate.insert(make_pair(category, hook));
        return;
    }
    manager->postUpdate[category] = hook;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* The list head of a type, or NULL. */
LNODE *fn_1_1D1E4(s32 key)
{
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;
    M784REG *reg;
    REGPAIR *pp;
    REGNODE *e2;
    M784REG *tmp;
    M784REG *tmp2;
    REGNODE *e1;

    tmp = lbl_1_bss_40;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_1D610(&found, &reg->types, &key);
    it = found;
    e1 = (REGNODE *)&reg->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        return NULL;
    }
    pp = &it->pair;
    return (LNODE *)pp->val;
}

/* Number of live objects of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1D270 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1D610(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1D610(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C740(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C4D4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C5FC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D2B8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C740(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C4D4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_40;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_40;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
inline GameObjectGroup *findGameObjectGroup(s32 category)
{
    GameObjectManager *manager = GameObjectManager::instance();
    __iterator position = manager->groups.find(category);
    if (position == manager->groups.end()) {
        return 0;
    }
    return __group_of(position).second;
}
extern "C" s32 fn_1_1D270(s32 category)
{
    GameObjectGroup *group = findGameObjectGroup(category);
    if (group == 0) {
        return 0;
    }
    return group->size();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Collects the objects of a type into out (a vector of pointers). */
#pragma dont_inline on
void fn_1_1D364(s32 key, M784INTVEC *out)
{
    struct { LNODE *n; } cur;
    REGNODE *volatile end;
    REGNODE *found;
    REGNODE *volatile it;
    s32 keyc;
    LNODE *volatile t1;
    LNODE *volatile t2;
    LNODE *volatile hd;
    s32 *volatile pos;
    LNODE *volatile t1b;
    LNODE *volatile t2b;
    LNODE *q;
    LNODE *lst;
    LNODE *head;
    M784REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M784REG *reg;
    M784REG *r23;
    REGNODE *e2;
    M784REG *tmp;
    M784REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_40;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1D610((SPRNODE * *)(&found), (SPRCACHE *)(&reg->types), &keyc);
    it = found;
    r23 = tmp3;
    e1 = (REGNODE *)&r23->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        head = NULL;
    } else {
        pp = &it->pair;
        head = (LNODE *)pp->val;
    }
    lst = head;
    if (lst != 0) {
        q = lst;
        t1 = q->next;
        t2 = t1;
        cur.n = t2;
        hd = q;
        hd2 = hd;
        while (cur.n != hd2) {
            pd = &out->data;
            pos = *pd + out->count;
            VecInsert(out, pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}
#pragma dont_inline off

SPRCACHE *fn_1_1D494(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1E094(m, *q);
        }
        if (del > 0) {
            fn_1_13A6C(m);
        }
    }
    return m;
}
/* Key comparator (std::less<int>). */
#pragma dont_inline off

SPRCACHE *fn_1_1D510(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1DA94(m, *q);
            }
        }
        if (del > 0) {
            fn_1_13A6C(m);
        }
    }
    return m;
}
#pragma dont_inline off

SPRCACHE *fn_1_1D594(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1DA94(m, *q);
        }
        if (del > 0) {
            fn_1_13A6C(m);
        }
    }
    return m;
}
/* Key comparator (std::less<int>). */
#pragma dont_inline off

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D610 {
extern "C" __iterator fn_1_1D610(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D71C {
extern "C" __int_map::node *fn_1_1E7FC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1D71C(__int_map *self, const s32 &key)
{
    __int_map::node *before = 0;
    __int_map::node *parent = reinterpret_cast<__int_map::node *>(&self->node_root.second());
    __int_map::node *p = static_cast<__int_map::node *>(self->root());
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(key, p->value)) {
            p = static_cast<__int_map::node *>(p->left);
            left = true;
        } else {
            before = parent;
            p = static_cast<__int_map::node *>(p->right);
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(before->value, key)) {
        return fn_1_1E7FC(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* map::erase(key): returns 1 if the key was present. */

u8 fn_1_1D844(REGMAP *m, s32 *key)
{
    REGITER res2;
    REGITER res;
    REGITER endit;
    REGITER it;
    REGNODE *cur;
    REGNODE *best;
    s32 *ka;
    s32 *kb;
    REGNODE **rp;
    REGNODE *best2;
    REGNODE *e4;
    REGNODE *e2;
    REGNODE **ra;
    REGNODE **ba;
    u8 *cp;
    REGNODE **ea;
    u8 *cp2;
    u8 *volatile c;
    u8 *volatile c2;
    REGNODE *volatile e;
    REGNODE *volatile e3;
    REGITER *volatile pit;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (REGNODE *)ba;
    while (cur != 0) {
        ka = &cur->pair.key;
        cp = &m->cmp;
        c = cp;
        if ((u8)(*ka < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (REGNODE *)ea || (kb = &best->pair.key, cp2 = &m->cmp, c2 = cp2, (u8)(*key < *kb) != 0)) {
        e = (REGNODE *)&m->root;
        e2 = e;
        res.n = e2;
    } else {
        best2 = best;
        res.n = best2;
    }
    res2 = res;
    e3 = (REGNODE *)&m->root;
    e4 = e3;
    endit.n = e4;
    if (res2.n == endit.n) {
        return 0;
    }
    it = res2;
    pit = &it;
    fn_1_1E964(m, &pit->n);
    return 1;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D988 {
extern "C" __iterator fn_1_1D988(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_1EC48(m); \
    fn_1_1EC44(&m->root); \
    fn_1_13A6C(a);
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_1DEFC(m); \
    fn_1_1DEF4(m); \
    fn_1_13A6C(b);
#undef SPR_ERASE3
/* Child deleters of the tree erase. */
#pragma dont_inline on
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1DA94(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1DA94(m, (c)->right); \
    } \
    fn_1_1DEFC(m); \
    fn_1_1EC7C(m, &(c)->pair); \
    fn_1_1EC54(fn_1_1DEF4(m), (c), 1);
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1DA94(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DA94(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DA94(m, (c)->right);      }      fn_1_1EC7C(fn_1_1DEFC(m), &(c)->pair);      fn_1_1EC54(fn_1_1DEF4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DA94(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DA94(m, (c)->right);      }      fn_1_1EC7C(fn_1_1DEFC(m), &(c)->pair);      fn_1_1EC54(fn_1_1DEF4((SPRCACHE *)m), (c), 1);      }      fn_1_1DEFC(m);      fn_1_1DEF4((SPRCACHE *)m);      fn_1_13A6C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DA94(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DA94(m, (c)->right);      }      fn_1_1EC7C(fn_1_1DEFC(m), &(c)->pair);      fn_1_1EC54(fn_1_1DEF4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DA94(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DA94(m, (c)->right);      }      fn_1_1EC7C(fn_1_1DEFC(m), &(c)->pair);      fn_1_1EC54(fn_1_1DEF4((SPRCACHE *)m), (c), 1);      }      fn_1_1DEFC(m);      fn_1_1DEF4((SPRCACHE *)m);      fn_1_13A6C(b);      }      fn_1_1EC48(m);      fn_1_1EC44(&m->root);      fn_1_13A6C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DA94(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DA94(m, (c)->right);      }      fn_1_1EC7C(fn_1_1DEFC(m), &(c)->pair);      fn_1_1EC54(fn_1_1DEF4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DA94(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DA94(m, (c)->right);      }      fn_1_1EC7C(fn_1_1DEFC(m), &(c)->pair);      fn_1_1EC54(fn_1_1DEF4((SPRCACHE *)m), (c), 1);      }      fn_1_1DEFC(m);      fn_1_1DEF4((SPRCACHE *)m);      fn_1_13A6C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DA94(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DA94(m, (c)->right);      }      fn_1_1EC7C(fn_1_1DEFC(m), &(c)->pair);      fn_1_1EC54(fn_1_1DEF4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DA94(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DA94(m, (c)->right);      }      fn_1_1EC7C(fn_1_1DEFC(m), &(c)->pair);      fn_1_1EC54(fn_1_1DEF4((SPRCACHE *)m), (c), 1);      }      fn_1_1DEFC(m);      fn_1_1DEF4((SPRCACHE *)m);      fn_1_13A6C(b);      }      fn_1_1EC48(m);      fn_1_1EC44(&m->root);      fn_1_13A6C(a);
    }
    (void)n;
    fn_1_13A6C(n);
}
#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_1361C(m); \
    fn_1_13618(&m->root); \
    fn_1_13A6C(a);
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_12E40(m); \
    fn_1_12E38(m); \
    fn_1_13A6C(b);
#undef SPR_ERASE3
/* Child deleters of the tree erase. */
#pragma dont_inline on
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_129D8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_129D8(m, (c)->right); \
    } \
    fn_1_12E40(m); \
    fn_1_13648(m, &(c)->pair); \
    fn_1_13620(fn_1_12E38(m), (c), 1);

void *fn_1_1DEF4(SPRCACHE *m)
{
    return &m->root;
}

extern void *fn_1_1DEFC(void *a)
{
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1DF00 {
extern "C" const bool lbl_1_data_7CE;
extern "C" const bool lbl_1_data_7CF;
extern "C" __int_map::node *fn_1_1E694(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1DF00(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_1E694(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_7CE);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_7CF);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

void fn_1_1E054(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}
#pragma dont_inline off

#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_1EC50(m); \
    fn_1_1EC4C(&m->root); \
    fn_1_13A6C(a);
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_1E4FC(m); \
    fn_1_1E4F4(m); \
    fn_1_13A6C(b);
#undef SPR_ERASE3
/* Child deleters of the tree erase. */
#pragma dont_inline on
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1E094(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1E094(m, (c)->right); \
    } \
    fn_1_1E4FC(m); \
    fn_1_1ECA8(m, &(c)->pair); \
    fn_1_1EC80(fn_1_1E4F4(m), (c), 1);
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1E094(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1E094(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E094(m, (c)->right);      }      fn_1_1ECA8(fn_1_1E4FC(m), &(c)->pair);      fn_1_1EC80(fn_1_1E4F4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1E094(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E094(m, (c)->right);      }      fn_1_1ECA8(fn_1_1E4FC(m), &(c)->pair);      fn_1_1EC80(fn_1_1E4F4((SPRCACHE *)m), (c), 1);      }      fn_1_1E4FC(m);      fn_1_1E4F4((SPRCACHE *)m);      fn_1_13A6C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1E094(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E094(m, (c)->right);      }      fn_1_1ECA8(fn_1_1E4FC(m), &(c)->pair);      fn_1_1EC80(fn_1_1E4F4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1E094(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E094(m, (c)->right);      }      fn_1_1ECA8(fn_1_1E4FC(m), &(c)->pair);      fn_1_1EC80(fn_1_1E4F4((SPRCACHE *)m), (c), 1);      }      fn_1_1E4FC(m);      fn_1_1E4F4((SPRCACHE *)m);      fn_1_13A6C(b);      }      fn_1_1EC50(m);      fn_1_1EC4C(&m->root);      fn_1_13A6C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1E094(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E094(m, (c)->right);      }      fn_1_1ECA8(fn_1_1E4FC(m), &(c)->pair);      fn_1_1EC80(fn_1_1E4F4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1E094(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E094(m, (c)->right);      }      fn_1_1ECA8(fn_1_1E4FC(m), &(c)->pair);      fn_1_1EC80(fn_1_1E4F4((SPRCACHE *)m), (c), 1);      }      fn_1_1E4FC(m);      fn_1_1E4F4((SPRCACHE *)m);      fn_1_13A6C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1E094(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E094(m, (c)->right);      }      fn_1_1ECA8(fn_1_1E4FC(m), &(c)->pair);      fn_1_1EC80(fn_1_1E4F4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1E094(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E094(m, (c)->right);      }      fn_1_1ECA8(fn_1_1E4FC(m), &(c)->pair);      fn_1_1EC80(fn_1_1E4F4((SPRCACHE *)m), (c), 1);      }      fn_1_1E4FC(m);      fn_1_1E4F4((SPRCACHE *)m);      fn_1_13A6C(b);      }      fn_1_1EC50(m);      fn_1_1EC4C(&m->root);      fn_1_13A6C(a);
    }
    (void)n;
    fn_1_13A6C(n);
}
#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_1361C(m); \
    fn_1_13618(&m->root); \
    fn_1_13A6C(a);
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_12E40(m); \
    fn_1_12E38(m); \
    fn_1_13A6C(b);
#undef SPR_ERASE3
/* Child deleters of the tree erase. */
#pragma dont_inline on
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_129D8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_129D8(m, (c)->right); \
    } \
    fn_1_12E40(m); \
    fn_1_13648(m, &(c)->pair); \
    fn_1_13620(fn_1_12E38(m), (c), 1);

void *fn_1_1E4F4(SPRCACHE *m)
{
    return &m->root;
}

extern void *fn_1_1E4FC(void *a)
{
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1E500 {
extern "C" const bool lbl_1_data_7CC;
extern "C" const bool lbl_1_data_7CD;
extern "C" __int_map::node *fn_1_1E7FC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1E500(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_1E7FC(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_7CC);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_7CD);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

void fn_1_1E654(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}
#pragma dont_inline off

/* Allocates a node under `parent`, links it and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E694 {
extern "C" char lbl_1_data_7ED[];
extern "C" void fn_1_12FEC(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_807[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_7ED> __map_lbl_1_data_7ED;
extern "C" __map_lbl_1_data_7ED::node *fn_1_1E694(__map_lbl_1_data_7ED *self, __map_lbl_1_data_7ED::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_807);
    }
    __map_lbl_1_data_7ED::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12FEC(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline off

/* Allocates a node under `parent`, links it and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E7FC {
extern "C" char lbl_1_data_7ED[];
extern "C" void fn_1_12FEC(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_807[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_7ED> __map_lbl_1_data_7ED;
extern "C" __map_lbl_1_data_7ED::node *fn_1_1E7FC(__map_lbl_1_data_7ED *self, __map_lbl_1_data_7ED::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_807);
    }
    __map_lbl_1_data_7ED::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12FEC(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline off

/* Erases the node at *it (advances *it to the successor when it is the begin node). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E964 {
extern "C" void fn_1_1A51C(__node_base *removed, __node_base *root);
extern "C" void fn_1_1E964(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1A51C(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_1EAA0(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_40 = NULL;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
static u8 LEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}
void fn_1_1EAFC(LNODE *list, void (*fn)(void *obj))
{
    if (!LEmpty(list)) {
        LNODE tmp;

        LNODE *tp = &tmp;

        fn_1_1EDB8(tp);
        fn_1_1EEAC(list, &tmp);
        while (!LEmpty(&tmp)) {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_1EE28(n);
            fn_1_1EE7C(n, list);
            fn(n);
        }
        fn_1_1EDC4((LNODE *)(&tmp), 0);
    }
}

void *fn_1_1EBEC(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

extern void fn_1_1EC44(void *a)
{
}

extern void fn_1_1EC48(void *a)
{
}

extern void fn_1_1EC4C(void *a)
{
}

extern void fn_1_1EC50(void *a)
{
}

/* operator delete(allocator, ptr). */
void fn_1_1EC54(void *alloc, void *p, s32 n)
{
    fn_1_13A6C(p);
}

extern void fn_1_1EC7C(void *alloc, void *p)
{
}

/* operator delete(allocator, ptr). */
void fn_1_1EC80(void *alloc, void *p, s32 n)
{
    fn_1_13A6C(p);
}

extern void fn_1_1ECA8(void *alloc, void *p)
{
}

void *fn_1_1ECAC(M784HOOK *thisP)
{

    fn_1_207E8((M784MODELREC *)thisP, fn_1_1ED74);
    thisP->vtbl = lbl_1_data_828;
    fn_1_210F0((M784MODELREC *)thisP, thisP);
    return thisP;
}

void *fn_1_1ED00(M784HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_828;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_20B68((M784MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* Hu3D hook callback: forwards to the owner's virtual draw (vtbl +0xC). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1ED74 {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_1ED74(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_1EDB8(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

/* Unlink (and optionally delete). */
void *fn_1_1EDC4(LNODE *n, s16 del)
{
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            fn_1_13A6C(n);
        }
    }
    return n;
}

/* Unlink and self-link. */
void fn_1_1EE28(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n after pos. */
void fn_1_1EE4C(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Insert n before pos. */
void fn_1_1EE7C(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* Moves every node of `this` before `other`. */
void fn_1_1EEAC(LNODE *thisP, LNODE *other)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LNODE *o = other;
        LNODE *first = thisP->next;
        LNODE *last = thisP->prev;

        thisP->next = thisP;
        thisP->prev = thisP;
        first->prev = o->prev;
        last->next = o;
        o->prev->next = first;
        o->prev = last;
    }
}

/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_1EF34(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1EFEC(cmp, (LSN *)thisP->next);
        thisP->next = (LNODE *)n;
        p = thisP;
        while (n != 0) {
            ((LNODE *)n)->prev = p;
            p = (LNODE *)n;
            n = n->next;
        }
        thisP->prev = p;
        p->next = thisP;
    }
}

LSN *fn_1_1EFEC(LSNCMP cmp, LSN *head)
{
    LSN *first;
    LSN *second;

    if (head == 0) {
        return 0;
    }
    if (((LSN *)head)->next == 0) {
        return head;
    }
    first = head;
    second = fn_1_1F694(first);
    first = fn_1_1EFEC(cmp, first);
    second = fn_1_1EFEC(cmp, second);
    return fn_1_1F6E8(cmp, first, second);
}

/* Splits the chain in half: returns the second half and terminates the first. */
#pragma dont_inline on
LSN *fn_1_1F694(LSN *a)
{
    LSN *fast = a->next;

    if (fast != 0) {
        fast = fast->next;
    }
    while (fast != 0) {
        a = a->next;
        fast = fast->next;
        if (fast != 0) {
            fast = fast->next;
        }
    }
    fast = a->next;
    a->next = NULL;
    return fast;
}

#pragma dont_inline on
LSN *fn_1_1F6E8(LSNCMP cmp, LSN *a, LSN *b)
{
    struct { LSN *next; s32 pad[3]; } head; // MATCH HACK
    LSN **tail = &head.next;

    while (a != 0 && b != 0) {
        if (cmp(a, b) != 0) {
            *tail = a;
            tail = &a->next;
            a = a->next;
        } else {
            *tail = b;
            tail = &b->next;
            b = b->next;
        }
    }
    if (a == 0) {
        *tail = b;
    } else {
        *tail = a;
    }
    return head.next;
}
#pragma dont_inline reset

/* fn_1_1F794 <- m741DLL:fn_1_1DFD0 (99%) */
/* Tells every listener object which camera bit is active and calls its vtable +0xC with it. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1F794 {
struct Node {
    Node *link0;
    Node *link4;
};
struct RequestObject : Node {
    virtual ~RequestObject();
    virtual void flagEnabled(s32 request);
    virtual void update();
    u32 flags;
    RequestObject *next() { return static_cast<RequestObject *>(link0); }
};
struct RequestList : Node {
    Node *first_node() { return link0; }
    RequestObject *front() { return static_cast<RequestObject *>(first_node()); }
    Node *end_node() { return this; }
};
extern "C" RequestList lbl_1_bss_4DC;
extern "C" u32 lbl_1_bss_4E4;
extern "C" void fn_1_1F794(s32 request)
{
    RequestObject *object = lbl_1_bss_4DC.front();
    Node *end = lbl_1_bss_4DC.end_node();
    lbl_1_bss_4E4 = request;
    for (; object != end; object = object->next()) {
        object->flags |= 1U << request;
        object->flagEnabled(request);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* True when no listener object still has the current phase bit set (every object finished the phase). */
u8 fn_1_1F82C(void)
{
    M741LST *it;
    M741LST *end;
    s32 bit;
    LNODE_741 *tmp;
    LNODE_741 *tmp2;
    M741LST *next;

    tmp = (LNODE_741 *)lbl_1_bss_4DC[0];
    tmp2 = tmp;
    it = (M741LST *)tmp2;
    end = (M741LST *)lbl_1_bss_4DC;
    while (it != end) {
        bit = lbl_1_bss_4E4;
        if ((it->type & (1 << bit)) != 0) {
            return 0;
        }
        next = (M741LST *)it->node.next;
        it = next;
    }
    return 1;
}

/* fn_1_1F8B8 <- m741DLL:fn_1_1E0F4 (98%) */
/* Per-frame update of every listener object (vtable +0x10). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1F8B8 {
struct Node {
    Node *link0;
    Node *link4;
};
struct RequestObject : Node {
    virtual ~RequestObject();
    virtual void flagEnabled(s32 request);
    virtual void update();
    u32 flags;
    RequestObject *next() { return static_cast<RequestObject *>(link0); }
};
struct RequestList : Node {
    Node *first_node() { return link0; }
    RequestObject *front() { return static_cast<RequestObject *>(first_node()); }
    Node *end_node() { return this; }
};
extern "C" RequestList lbl_1_bss_4DC;
extern "C" void fn_1_1F8B8(void)
{
    RequestObject *object = lbl_1_bss_4DC.front();
    Node *end = lbl_1_bss_4DC.end_node();
    for (; object != end; object = object->next()) {
        object->update();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Deletes every listener object, last first, until the list is empty. */
#pragma dont_inline off
static inline u8 M779_ListIsEmpty(void)
{
    u8 empty = 0;

    if ((void *)lbl_1_bss_4DC[0] == (void *)lbl_1_bss_4DC && (void *)lbl_1_bss_4DC[0] == (void *)lbl_1_bss_4DC[1]) {
        empty = 1;
    }
    return empty;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_1F928 {
struct Node {
    Node *link0;
    Node *link4;
    bool empty() const
    {
        bool result = false;
        if (link0 == this && link0 == link4) {
            result = true;
        }
        return result;
    }
};
struct RequestObject : Node {
    virtual ~RequestObject();
};
struct RequestList : Node {
    Node *last_node() { return link4; }
    RequestObject *back() { return static_cast<RequestObject *>(last_node()); }
};
extern "C" RequestList lbl_1_bss_4DC;
extern "C" void fn_1_1F928(void)
{
    while (!lbl_1_bss_4DC.empty()) {
        delete lbl_1_bss_4DC.back();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

s32 fn_1_1F9F0(void)
{
    return lbl_1_bss_4E4;
}

#pragma dont_inline on
/* Static initializer: the item list, destroyed at exit. */
void fn_1_1FA00(void)
{
    LNODE *l = &lbl_1_bss_4DC;
    LNODE *l2;

    fn_1_1EDB8((M782LNODE *)l);
    l2 = l;
    fn_1_1379C(l2, fn_1_1FA58, lbl_1_bss_4D0);
}
#pragma dont_inline off

#pragma dont_inline on
void *fn_1_1FA58(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EDC4(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}
#pragma dont_inline reset

GAMESHELL *fn_1_1FAB0(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_44 = thisP;
    thisP->vtbl = &lbl_1_data_838;
    thisP->mode = 0;
    thisP->retHis = 1;
    fn_1_2811C();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}

GAMESHELL *fn_1_1FB34(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_838;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = lbl_1_bss_44;
            GAMESHELL *b = a;
            GAMESHELL *shell = b;
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = shell->winner[i];

                if (player >= 0 && !_CheckFlag(GAME_FLAG_BATTLE_MG)) {
                    GwPlayer[player].mgCoinBonus = 10;
                }
            }
        }
        if (thisP != 0) {
            lbl_1_bss_44 = NULL;
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1FC3C {
struct OMOBJ;
struct OMOBJMAN;
extern "C" u8 lbl_1_bss_FC;
class MinigameCore {
public:
    virtual ~MinigameCore();
    virtual void setupObjects(OMOBJMAN *manager) = 0;
    virtual void updateGame();
    virtual void finishGame() = 0;
    s32 winners[4];
    u32 pad14[4];
    s32 returnHistory;
    s32 messageId;
    s32 messageFrames;
    s32 decrementMessageFrames()
    {
        s32 expired = 0;
        if (messageFrames > 0) {
            if ((messageFrames -= 1) == 0) {
                expired = 1;
            }
        }
        return expired;
    }
    s32 returnLevel() { if (lbl_1_bss_FC == 0) { return 1; } return returnHistory; }
};
extern "C" OMOBJMAN *omInitObjMan(s16 objMax, int prio);
extern "C" void omGameSysInit(OMOBJMAN *manager);
extern "C" OMOBJ *omAddObjEx(OMOBJMAN *manager, s16 prio, u16 modelCount, u16 motionCount, s16 group, void (*callback)(OMOBJ *));
extern "C" void fn_1_1FD3C(OMOBJ *object);
extern "C" void fn_1_1FC3C(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, fn_1_1FD3C);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma cplusplus on
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void fn_1_1FCC0(GAMESHELL *shell)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, fn_1_1FD3C);
}
#pragma cplusplus off

void fn_1_1FD28(void)
{
    lbl_1_bss_4F5 = 1;
}

void fn_1_1FD3C(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        fn_1_203F8();
        if (lbl_1_bss_4F5 == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = fn_1_1FE4C;
    } else {
        GAMESHELL *shell;
        GAMESHELL *s;

        s = lbl_1_bss_44;
        shell = s;
        fn_1_1FDE0(shell);
    }
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1FDE0 {
struct OMOBJMAN;
class MinigameCore {
public:
    virtual ~MinigameCore();
    virtual void setupObjects(OMOBJMAN *manager) = 0;
    virtual void updateGame();
    virtual void finishGame() = 0;
    s32 winners[4];
    u32 pad14[4];
    s32 returnHistory;
    s32 messageId;
    s32 messageFrames;
    s32 decrementMessageFrames()
    {
        s32 expired = 0;
        if (messageFrames > 0) {
            if ((messageFrames -= 1) == 0) {
                expired = 1;
            }
        }
        return expired;
    }
};
extern "C" void fn_1_1FDE0(MinigameCore *self)
{
    self->updateGame();
    self->decrementMessageFrames();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
/* C++ view of the shell vtable. */
class M779ShellV {
public:
    virtual ~M779ShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
    virtual void update() = 0;
    virtual void end() = 0;
};
/* Inlinable copy of fn_1_1FDE0 for the exit path. */
static s32 ShellTick(GAMESHELL *shell)
{
    s32 done;

    ((M779ShellV *)shell)->update();
    done = 0;
    if (shell->mode > 0) {
        if (--shell->mode == 0) {
            done = 1;
        }
    }
    (void)done; /* MATCH HACK */
    return done;
}
/* Overlay return level: 1 unless the result window ran. */
static s32 ShellReturnLevel(GAMESHELL *shell)
{
    if (lbl_1_bss_4F4 == 0) {
        return 1;
    }
    return shell->retHis;
}
extern "C" void fn_1_1FE4C(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();

    if (WipeCheckEnd()) {
        ShellTick(shell);
        return;
    }
    ((M779ShellV *)shell)->end();
    delete (M779ShellV *)shell;
    CharModelKill(-1);
    omOvlReturnEx(ShellReturnLevel(shell), 1);
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_1FF48(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_44;
    s2 = s;
    shell = s2;
    winner = shell->winner;

    for (i = 0; i < 8; i++) {
        if (winner[i] < 0) {
            winner[i] = player;
            break;
        }
    }
}

s32 fn_1_1FFBC(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_44;
    s2 = s;
    shell = s2;
    winner = shell->winner;

    for (i = 0; i < 8; i++) {
        if (player == winner[i]) {
            return 1;
        }
    }
    return 0;
}

void fn_1_20030(void)
{
    GAMESHELL *a = lbl_1_bss_44;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

void fn_1_20090(void)
{
    GAMESHELL *a = lbl_1_bss_44;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

u8 fn_1_200F0(void)
{
    GAMESHELL *a = lbl_1_bss_44;
    GAMESHELL *b = a;
    GAMESHELL *shell = b;
    u8 done = 0;

    if (!GMesStatGet(-1)) {
        s32 idle = (shell->mode <= 0);

        if ((u8)idle) {
            done = 1;
        }
    }
    return done;
}

struct M777Game_s;

typedef struct M777GameVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M777Game_s *(*dtor)(struct M777Game_s *, s16);
    /* 0xC */ void (*init)(struct M777Game_s *, OMOBJMAN *);
    /* 0x10 */ void (*update)(struct M777Game_s *);
    /* 0x14 */ void (*fini)(struct M777Game_s *);
} M777GAMEVT;

typedef struct M777Game_s {
    /* 0x00 */ M777GAMEVT *vt;
    /* 0x04 */ s32 winner[8];
    /* 0x24 */ s32 exitHis; /* history offset passed to omOvlReturnEx */
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mesTimer; /* frames left on the winners message */
} M777GAME;

void fn_1_2016C(void)
{
    s32 tmp;
    M777GAME *shell;
    M777GAME *s;
    M777GAME *s2;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;

    s = lbl_1_bss_44;
    s2 = s;
    shell = s2;
    shell->mesTimer = lbl_1_bss_4EC;
    winner = shell->winner;
    for (n = 0; n < 8; n++) {
        if (winner[n] < 0) {
            break;
        }
        winner[n] |= GwPlayerConf[winner[n]].grp << 16;
    }
    if (n == 0) {
        GMesCreate(2, 2);
        return;
    }
    for (i = 1; i < n; i++) {
        for (j = i; j >= 1 && winner[j - 1] > winner[j]; j--) {
            tmp = winner[j - 1];
            winner[j - 1] = winner[j];
            winner[j] = tmp;
        }
    }
    for (k = 0; k < n; k++) {
        winner[k] &= 0xFFFF;
    }
    for (m = 0; m < 8; m++) {
        chr[m] = winner[m] < 0 ? -1 : GwPlayerConf[winner[m]].charNo;
    }
    GMesCreate(4, 3, chr[0], chr[1], chr[2], chr[3], chr[4], chr[5], chr[6], chr[7]);
}

struct M779Game_s;
typedef struct M779GameVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M779Game_s *(*dtor)(struct M779Game_s *, s16);
    /* 0xC */ void (*init)(struct M779Game_s *, OMOBJMAN *);
    /* 0x10 */ void (*update)(struct M779Game_s *);
    /* 0x14 */ void (*fini)(struct M779Game_s *);
} M779GAMEVT;
typedef struct M779Game_s {
    /* 0x00 */ M779GAMEVT *vt;
    /* 0x04 */ s32 winner[8];
    /* 0x24 */ s32 exitHis; /* history offset passed to omOvlReturnEx */
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mesTimer; /* frames left on the winners message */
} M779GAME;
void fn_1_2034C(s32 record)
{
    if (!_CheckFlag(0x10010)) {
        M779GAME *a = lbl_1_bss_44;
        M779GAME *b = a;
        M779GAME *game = b;

        game->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

void fn_1_203CC(void)
{
    WipeCreate(1, 5, 60);
}

void fn_1_203F8(void)
{
    WipeCreate(2, 0, 60);
}

void fn_1_20424(void)
{
    lbl_1_bss_4F4 = 1;
    omSysExitReq = 1;
}

void fn_1_20448(void)
{
}

void fn_1_2044C(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        fn_1_282F0(thread, 0);
    }
}

void fn_1_204AC(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        fn_1_282F0(thread, 0);
    }
}

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_2050C(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_44 = NULL;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_20568(void)
{
    lbl_1_bss_4E8 = fn_1_22C0(2);
    lbl_1_bss_4EC = (s32)fn_1_11B8(3.5);
    lbl_1_bss_4F0 = (s32)fn_1_11B8(3.5);
}

void fn_1_205E8(void)
{
}

/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_205EC(M784MODELREC *thisP)
{
    if (lbl_1_bss_4F8 != 0) {
        fn_1_20BB0(thisP, 0x4000);
    }
    if (lbl_1_bss_4F9 != 0) {
        fn_1_20BB0(thisP, 0x40000040);
        fn_1_20BB0(thisP, 0x40000001);
    }
}

M784MODELREC *fn_1_20668(M784MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_205EC(thisP);
    return thisP;
}

M784MODELREC *fn_1_20704(M784MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_20748(thisP, dataNum);
    return thisP;
}

void fn_1_20748(M784MODELREC *thisP, s32 dataNum)
{
    fn_1_20B68(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_205EC(thisP);
}

M784MODELREC *fn_1_207E8(M784MODELREC *thisP, void *data)
{
    s16 id = Hu3DHookFuncCreate(data);

    thisP->model = id;
    fn_1_205EC(thisP);
    return thisP;
}

/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_20884(s32 n)
{
    s32 flag = 0;

    switch (n) {
    case 0:
        flag = 1;
        break;
    case 1:
        flag = 2;
        break;
    case 2:
        flag = 4;
        break;
    case 3:
        flag = 8;
        break;
    case 4:
        flag = 0x10;
        break;
    }
    return flag;
}

M784MODELREC *fn_1_208F0(M784MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_20884(kind));

    thisP->model = id;
    fn_1_205EC(thisP);
    return thisP;
}

/* Copy constructor: link to the source model. */
M784MODELREC *fn_1_20A04(M784MODELREC *thisP, M784MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_205EC(thisP);
    return thisP;
}

M784MODELREC *fn_1_20AB4(M784MODELREC *thisP, M784MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_205EC(thisP);
    return thisP;
}

/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_20B68(M784MODELREC *thisP, s16 id)
{
    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

void fn_1_20BB0(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_20BE8(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

u32 fn_1_20C20(M784MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_20C54(M784MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_20CD0(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_20D18(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_20D60(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_20DA8(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* Y rotation only. */
void fn_1_20DF0(M784MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

f32 fn_1_20E40(M784MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_20E7C(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_20EC4(M784MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_20F0C(M784MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_20F44(M784MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_20F7C(M784MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_20FB4(M784MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_21000(M784MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_21068(M784MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

/* Ambient colour (R, B, G order as stored). */
void fn_1_210AC(M784MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *md = &Hu3DData[thisP->model];

    md->ambR = v->x;
    md->ambG = v->y;
    md->ambB = v->z;
}

void fn_1_210F0(M784MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_21110(M784MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_21130(M784MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_21198(M784MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M784NODE *fn_1_211DC(M784MODELREC *thisP, const char *name)
{
    M784NODE *obj = (M784NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_21228(M784MODELREC *thisP, M784VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M784INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}

void fn_1_212D4(M784MODELREC *thisP, M784VEC *out, char *name)
{
    M784VEC tmp;
    M784VEC *a = &tmp;
    M784VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_15810(b, 1, (s32 *)&name);
    fn_1_2148C(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        fn_1_13A6C(d);
    }
}

/* Vector buffer owners: free the buffer, then the object itself. */
M784INTVEC *fn_1_2136C(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_13A6C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

M784INTVEC *fn_1_21400(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_13A6C(d);
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_2148C {
struct HSF_OBJECT {
    char *name;
    u8 pad4[0x140];
};
struct HSF_DATA {
    u8 pad0[0x4C];
    HSF_OBJECT *object;
    u8 pad50[0x1C];
    s16 objectNum;
};
struct HU3D_MODEL {
    u8 pad0[0xC4];
    HSF_DATA *hsf;
    u8 padC8[0x6C];
};
extern "C" HU3D_MODEL *Hu3DData;
extern "C" int strcmp(const char *a, const char *b);
template <class T> struct PointerList {
    u32 capacity;
    u32 count;
    T *data;
    T *&storage_ref() { return data; }
    u32 size() const { return count; }
    bool empty() const { return count == 0; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
    T &operator[](u32 index) { return storage_ref()[index]; }
    void clear() { count = 0; }
    void push_back(const T &value);
};
typedef PointerList<u32> WordList;
extern "C" void VecInsert(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_22214(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { VecInsert(this, end(), 1, value); }
struct NameList {
    WordList words;
    typedef char **iterator;
    iterator begin() { return reinterpret_cast<iterator>(words.begin()); }
    iterator end() { return reinterpret_cast<iterator>(words.end()); }
    u32 size() const { return words.size(); }
    bool empty() const { return words.empty(); }
    char *&operator[](u32 index) { return reinterpret_cast<char *&>(words[index]); }
    void clear() { words.clear(); }
    void push_back(char *const &name)
    {
        const u32 &word = reinterpret_cast<const u32 &>(name);
        VecInsert(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_22214(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_2148C(s16 *model, NameList *found, NameList *names)
{
    u32 n;
    found->clear();
    if (*model >= 0) {
        HSF_DATA *hsf = Hu3DData[*model].hsf;
        s32 i;
        HSF_OBJECT *object = hsf->object;
        for (i = 0; i < hsf->objectNum; i++, object++) {
            found->push_back(object->name);
        }
    }
    if (!found->empty() && !names->empty()) {
        for (n = 0; n < names->size(); n++) {
            for (NameList::iterator it = found->begin(); it != found->end(); ++it) {
                if (strcmp((*names)[n], *it) == 0) {
                    it = found->erase(it) - 1;
                }
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_21608(M784MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

/* Object visibility bits live in the const data (+8) flags. */
void fn_1_21638(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_2169C(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_21700(M784MODELREC *thisP)
{

    Hu3DModelShadowReset(thisP->model);
}

void fn_1_21730(M784MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_21760(M784MODELREC *thisP, char *objName)
{

    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_21798(M784MODELREC *thisP)
{

    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_217C8(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_2182C(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_2188C(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_218EC(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags |= 0x400;
    t = &obj->mesh.base;
    t->scale.x = 0.0f;
    t->scale.y = 0.0f;
    t->scale.z = 0.0f;
}

void fn_1_21980(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags &= ~0x400;
    t = &obj->mesh.base;
    t->scale.x = 1.0f;
    t->scale.y = 1.0f;
    t->scale.z = 1.0f;
}

Vec *fn_1_21A14(M784MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_21A64(M784MODELREC *thisP, f32 lvl)
{
    Hu3DMotionTimeSet(thisP->model, lvl);
}

void fn_1_21A9C(M784MODELREC *thisP, f32 lvl)
{
    Hu3DMotionOverlayTimeSet(thisP->model, lvl);
}

void fn_1_21AD4(M784MODELREC *thisP, f32 lvl)
{
    Hu3DMotionShapeTimeSet(thisP->model, lvl);
}

/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_21B0C(M784MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_21B84(M784MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

f32 fn_1_21C08(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_21C3C(M784MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_21C70(M784MODELREC *thisP)
{
    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_21CA4(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_21CD8(M784MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_21D0C(M784MODELREC *thisP, f32 speed, u8 inFrames)
{
    f64 s;
    f32 sf;
    s32 i;

    if (inFrames != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    sf = s;
    Hu3DMotionSpeedSet(thisP->model, sf);
    Hu3DMotionShiftSpeedSet(thisP->model, sf);
    for (i = 0; i < 4; i++) {
        if (Hu3DData[thisP->model].motIdCluster[i] >= 0) {
            Hu3DMotionClusterSpeedSet(thisP->model, i, sf);
        }
    }
}

void fn_1_21E14(M784MODELREC *thisP, f32 speed, u8 inFrames)
{
    f64 s;

    if (inFrames != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    {
        s16 id = (s16)thisP->model;

        Hu3DMotionShapeSpeedSet(id, s);
    }
}

u8 fn_1_21EB4(M784MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* Shape motion finished? (1 when there is none) */
s32 fn_1_21F1C(M784MODELREC *thisP)
{
    u32 attr;
    f32 t;
    f32 mx;
    f32 t0;
    f32 mx0;

    if (Hu3DMotionShapeIDGet((s16)thisP->model) < 0) {
        return 1;
    }
    attr = Hu3DModelMotionAttrGet((s16)thisP->model) & ~0x40000000;
    if (attr & 0x40000040) {
        return 0;
    }
    t0 = Hu3DMotionShapeTimeGet((s16)thisP->model);
    t = t0;
    if (attr & 0x40000100) {
        return t <= 0.0f;
    }
    mx0 = Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
    mx = mx0;
    return t >= mx;
}

u8 fn_1_22044(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_22088(M784MODELREC *thisP)
{

    Hu3DMotionCalc(thisP->model);
}

void fn_1_220B8(M784MODELREC *thisP)
{

    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_220E8(M784MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_22128(M784MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_22168(M784MODELREC *thisP)
{

    Hu3DModelHookReset(thisP->model);
}

/* Moves model `dst` to the position of an object of this model. */
void fn_1_22198(M784MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

void fn_1_221EC(void)
{
    lbl_1_bss_4F8 = 1;
}

void fn_1_22200(void)
{
    lbl_1_bss_4F9 = 1;
}

void **fn_1_22214(M784VEC *v, void **it)
{
    void **end;
    void **dst;
    void **src;
    void ***pd;
    u32 n;
    void **e0;

    pd = (void ***)&v->data;
    e0 = *pd + v->count;
    end = e0;
    n = (end - it) - 1;
    if (n != 0) {
        dst = it;
        for (src = it + 1; src < end;) {
            *dst = *src;
            src++;
            dst++;
        }
    }
    v->count = v->count - 1;
    return it;
}

/* init_genrand. */
void fn_1_222A4(M784MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* init_by_array. */
void fn_1_22318(M784MT *r, u32 *key, u32 len)
{
    u32 i;
    u32 j;
    u32 k;

    r->mt[0] = 19650218;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
    i = 1;
    j = 0;
    k = 624 > len ? 624 : len;
    for (; k != 0; k--) {
        r->mt[i] = ((r->mt[i] ^ (1664525U * (r->mt[i - 1] ^ (r->mt[i - 1] >> 30)))) + key[j]) + j;
        i++;
        j++;
        if (i >= 624) {
            r->mt[0] = r->mt[623];
            i = 1;
        }
        if (j >= len) {
            j = 0;
        }
    }
    for (k = 623; k != 0; k--) {
        r->mt[i] = (r->mt[i] ^ (1566083941U * (r->mt[i - 1] ^ (r->mt[i - 1] >> 30)))) - i;
        i++;
        if (i >= 624) {
            r->mt[0] = r->mt[623];
            i = 1;
        }
    }
    r->mt[0] = 0x80000000;
}
/* genrand_int32. */
#pragma dont_inline off

u32 fn_1_224DC(M784MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_AB8[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_AB8[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_AB8[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* genrand_int31: the tempered word >> 1. */
u32 fn_1_22668(M784MT *r)
{
    return fn_1_224DC(r) >> 1;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_22800(M784MT *r)
{
    return fn_1_224DC(r) * 2.3283064e-10f;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_229C4(M784MT *r)
{
    return fn_1_224DC(r) * 2.3283064e-10f;
}

f32 fn_1_22B88(M784MT *r)
{
    return (0.5f + fn_1_224DC(r)) * 2.3283064e-10f;
}

f64 fn_1_22D5C(M784MT *r)
{
    u32 a = fn_1_224DC(r) >> 5;
    u32 b = fn_1_224DC(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_230D4(M784MT *r)
{
    u32 v = fn_1_224DC(r) >> 9;

    return v * 1.1920929e-7f;
}

/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
#pragma dont_inline on
void fn_1_232A4(u32 seed)
{
    fn_1_222A4(&lbl_1_bss_500, seed);
}

s32 fn_1_232D4(void)
{
    return fn_1_22668(&lbl_1_bss_500);
}

/* Random integer in 0..n-1 (0 when n == 0). */
s32 fn_1_232FC(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_22668(&lbl_1_bss_500) % n;
    }
    return r;
}

f32 fn_1_23358(void)
{
    return fn_1_230D4(&lbl_1_bss_500);
}

f32 fn_1_23380(f32 scale)
{
    return scale * fn_1_22D5C(&lbl_1_bss_500);
}

/* Random float in [a, b). */
f32 fn_1_233B8(f32 a, f32 b)
{
    return a + (b - a) * fn_1_22800(&lbl_1_bss_500);
}

void fn_1_23408(void)
{
    fn_1_222A4(&lbl_1_bss_500, 5489);
}
#pragma dont_inline reset

