#include "dolphin.h"
#include "game/frand.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgseq.h"
#include "game/mgactor.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"

/* m754: 2 player versus minigame built on the "Sequence Manager Example" template (same engine code as m712).
 * C++ classes with a vtable pointer at +4 (or +0 for the hook model class). Objects are heap allocated. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

typedef void (*M754VFUNC)(void *self);

typedef struct M754PMF_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vtIdx; /* -1 for a direct function */
    /* 0x08 */ void *fn;
} M754PMF;

/* The module is C++: state calls go through the REL's own __ptmf_scall copy. M754StateFn views an
 * M754PMF as a member function pointer. */
#pragma cplusplus on
struct M754PmfObj;
typedef void (M754PmfObj::*M754StateFn)(void);
#pragma cplusplus reset
#define M754_RUN(self, pmf) ((((struct M754PmfObj *)(self))->*(*(M754StateFn *)&(pmf)))())

/* Assign a state function. */
#define M754_SETSTATE(obj, d) \
    do { \
        M754PMF tmp = (d); \
        (obj)->state = tmp; \
    } while (0)

/* Collision body (inside a stage cell or a player), registered in the 30 slot body list (bss_0.hook). */
typedef struct M754Body_s {
    /* 0x00 */ u8 kind; /* 0 = unused slot */
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ u32 id; /* collision bit of this body */
    /* 0x08 */ u16 shape; /* 0 sphere, 1 segment, 2 flat circle */
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ u32 mask; /* bits of the bodies it collides with */
    /* 0x10 */ u32 hit; /* bits of the bodies it touched this frame */
    /* 0x14 */ u32 block; /* bits of the bodies that block it */
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec end; /* x = radius for circles and spheres; segment end for walls */
    /* 0x30 */ u8 unk30[0x5C - 0x30];
} M754BODY; /* size 0x5C */

/* Body registered with the course (walls push it back). */
typedef struct M754CBody_s {
    /* 0x00 */ u8 kind;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 id; /* last wall segment touched */
    /* 0x04 */ s16 prev;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ Vec *pos;
    /* 0x0C */ Vec push; /* push direction set by the walls (y unused) */
    /* 0x18 */ f32 radius;
} M754CBODY;

/* Base object (C++ class with a vtable); the OMOBJ's work[0] points back at it. */
typedef struct M754Base_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ M754VFUNC *vtbl; /* [2] = update */
    /* 0x08 */ s16 prio;
    /* 0x0A */ u16 mdlcnt;
    /* 0x0C */ u16 mtncnt;
} M754BASE; /* size 0x10 */

/* Hu3D hook model class (vtable at +0); hookData of the model points back at it. */
typedef struct M754Hook_s {
    /* 0x00 */ M754VFUNC *vtbl; /* [2] = draw */
    /* 0x04 */ HU3DMODEL *model;
    /* 0x08 */ s16 mdl;
} M754HOOK; /* size 0xC */

#pragma cplusplus on
/* The original's C++ vector class: it has a user assignment, so assigning one copies field by field (lfs/stfs)
 * and a returned one lands in a temporary first. */
typedef struct M754Vec {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;

    M754Vec &operator=(const M754Vec &o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
} M754Vec;
#pragma cplusplus reset

/* Game manager object (bss_8). */
typedef struct M754Game_s {
    /* 0x00 */ M754BASE base;
    /* 0x10 */ s16 bgm;
    /* 0x12 */ s16 mdlA[20];
    /* 0x3A */ s16 mdlB[30];
    /* 0x76 */ s16 mdlC[4];
    /* 0x7E */ s16 colMdl[55]; /* model ids handed to MgActorColMapInit */
    /* 0xEC */ u8 unkEC[0x27E - 0xEC];
    /* 0x27E */ s16 introState; /* 3 once the intro has finished */
    /* 0x280 */ s32 phase;
    /* 0x284 */ s32 phase2;
    /* 0x288 */ s32 camCnt; /* frames of the winner camera move */
    /* 0x28C */ u8 unk28C[0x290 - 0x28C];
    /* 0x290 */ s16 winner; /* index of the winning player object, -1 for none */
    /* 0x292 */ u8 unk292;
    /* 0x293 */ u8 timerStarted;
    /* 0x294 */ Vec winCamPos; /* camera of the winner when the end sequence starts */
    /* 0x2A0 */ Vec winCamTarget;
} M754GAME; /* size 0x2AC */

/* Module work (bss_0). */
typedef struct M754Work_s {
    /* 0x00 */ OMOBJMAN *man;
    /* 0x04 */ MGTIMER *timer;
    /* 0x08 */ M754GAME *game;
    /* 0x0C */ void *hook; /* 0x7C byte object */
    /* 0x10 */ void *players[2];
    /* 0x18 */ struct M754Stage_s *stage; /* 0x11C4 byte object */
} M754WORK; /* size 0x1C */

void fn_1_1AC(s16 mode, s16 frame);
void fn_1_1CC(s16 mode, s16 frame);
void fn_1_1D0(s16 mode, s16 frame);
void fn_1_1D4(s16 mode, s16 frame);
void fn_1_1D8(s16 mode, s16 frame);
void fn_1_1DC(s16 mode, s16 frame);
void fn_1_1E0(s16 mode, s16 frame);
void fn_1_1E4(s16 mode, s16 frame);
void fn_1_1E8(s16 mode, s16 frame);
void fn_1_41C(OMOBJ *obj);
void fn_1_550(HU3DMODEL *model, Mtx *mtx);
void fn_1_D04(M754GAME *game);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, 0, fn_1_1AC, fn_1_1CC, fn_1_1D0, fn_1_1D4, fn_1_1D8, fn_1_1DC, fn_1_1E0, fn_1_1E4, fn_1_1E8 };
char lbl_1_data_28[] = "******* Sequence Manager Example ObjectSetup *********\n";

/* Bss, declared in reverse so it is emitted in address order. */
M754WORK lbl_1_bss_0;

void *fn_1_3798(u32 size);
void fn_1_37F8(void *ptr);
M754GAME *fn_1_5A0(M754GAME *game);

void fn_1_168(void);

void ObjectSetup(void)
{
    OSReport(lbl_1_data_28);
    memset(&lbl_1_bss_0, 0, sizeof(M754WORK));
    lbl_1_bss_0.man = MgActorObjectSetup();
    fn_1_168();
    lbl_1_bss_0.timer = NULL;
    lbl_1_bss_0.timer = MgTimerCreate(0);
    MgTimerParamSet(lbl_1_bss_0.timer, 0x708, 0, 0);
    MgTimerPosSet(lbl_1_bss_0.timer, 288.0f, 61.0f);
    MgSeqCreate(&lbl_1_data_0);
}

void fn_1_168(void)
{
    M754GAME *game = fn_1_3798(sizeof(M754GAME));

    if (game) {
        game = fn_1_5A0(game);
    }
}

void fn_1_1AC(s16 mode, s16 frame)
{
    MgSeqModeNext();
}

void fn_1_1CC(s16 mode, s16 frame) { }
void fn_1_1D0(s16 mode, s16 frame) { }
void fn_1_1D4(s16 mode, s16 frame) { }
void fn_1_1D8(s16 mode, s16 frame) { }
void fn_1_1DC(s16 mode, s16 frame) { }
void fn_1_1E0(s16 mode, s16 frame) { }
void fn_1_1E4(s16 mode, s16 frame) { }

M754GAME *fn_1_684(M754GAME *game, s16 del);
struct M754Player_s *fn_1_7D00(struct M754Player_s *player, s16 del);
struct M754Stage_s *fn_1_AD54(struct M754Stage_s *stage, s16 del);
void fn_1_3D8C(void);

/* Close phase: delete every object, kill the timer and sound. */
void fn_1_1E8(s16 mode, s16 frame)
{
    void *hook;
    s32 i;

    fn_1_AD54(lbl_1_bss_0.stage, 1);
    for (i = 0; i < 2; i++) {
        fn_1_7D00(lbl_1_bss_0.players[i], 1);
    }
    hook = lbl_1_bss_0.hook;
    if (hook) {
        fn_1_37F8(hook);
    }
    fn_1_684(lbl_1_bss_0.game, 1);
    fn_1_3D8C();
    if (lbl_1_bss_0.timer) {
        MgTimerKill(lbl_1_bss_0.timer);
    }
    GMesClose();
    HuAudAllStop();
}

M754VFUNC lbl_1_data_90[3] = { NULL, NULL, (M754VFUNC)fn_1_D04 };
M754VFUNC lbl_1_data_9C[3] = { NULL, NULL, NULL };
M754VFUNC lbl_1_data_A8[4] = { NULL, NULL, NULL, NULL };

M754BASE *fn_1_2B8(M754BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt)
{
    s32 i;

    self->vtbl = lbl_1_data_A8;
    self->prio = prio;
    self->mdlcnt = mdlcnt;
    self->mtncnt = mtncnt;
    self->obj = omAddObjEx(lbl_1_bss_0.man, prio, mdlcnt, mtncnt, -1, fn_1_41C);
    self->obj->work[0] = (u32)self;
    for (i = 0; i < mdlcnt; i++) {
        self->obj->mdlId[i] = -1;
    }
    return self;
}

M754BASE *fn_1_370(M754BASE *self, s16 del)
{
    s32 i;

    if (self) {
        self->vtbl = lbl_1_data_A8;
        for (i = 0; i < self->mdlcnt; i++) {
            Hu3DModelKill(self->obj->mdlId[i]);
        }
        if (self->obj) {
            omDelObjEx(lbl_1_bss_0.man, self->obj);
        }
        if (del > 0) {
            fn_1_37F8(self);
        }
    }
    return self;
}

/* Object callback shared by all classes: call the virtual update. */
#pragma cplusplus on
/* C++ view of M754BASE: the original class dispatches update() virtually. */
class M754BaseV {
public:
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 vtable */
    virtual void update() = 0;
};

extern "C" void fn_1_41C(OMOBJ *obj)
{
    M754BaseV *self = (M754BaseV *)obj->work[0];

    self->update();
}
#pragma cplusplus reset

M754HOOK *fn_1_464(M754HOOK *self, s16 layer)
{
    self->vtbl = lbl_1_data_9C;
    memset(&self->model, 0, 8);
    self->mdl = Hu3DHookFuncCreate(fn_1_550);
    self->model = &Hu3DData[self->mdl];
    self->model->hookData = self;
    Hu3DModelLayerSet(self->mdl, layer);
    return self;
}

M754HOOK *fn_1_4F0(M754HOOK *self, s16 del)
{
    if (self) {
        self->vtbl = lbl_1_data_9C;
        Hu3DModelKill(self->mdl);
        if (del > 0) {
            fn_1_37F8(self);
        }
    }
    return self;
}

#pragma cplusplus on
/* C++ view of M754HOOK: the original class dispatches draw() virtually. */
class M754HookV {
public:
    /* 0x00 vtable */
    virtual void draw(Mtx *mtx) = 0;
};

extern "C" void fn_1_550(HU3DMODEL *model, Mtx *mtx)
{
    M754HookV *self = (M754HookV *)model->hookData;

    self->draw(mtx);
}
#pragma cplusplus reset

void fn_1_7B0(M754GAME *game);

M754GAME *fn_1_5A0(M754GAME *game)
{
    fn_1_2B8(&game->base, 0x67, 0x12, 0);
    game->base.vtbl = lbl_1_data_90;
    memset(&game->bgm, 0, 0x29c);
    lbl_1_bss_0.game = game;
    fn_1_7B0(game);
    return game;
}

M754GAME *fn_1_684(M754GAME *game, s16 del)
{
    s32 i;
    s32 j;
    s32 k;

    if (game) {
        game->base.vtbl = lbl_1_data_90;
        for (i = 0; i < 20; i++) {
            Hu3DModelKill(game->mdlA[i]);
        }
        for (j = 0; j < 30; j++) {
            Hu3DModelKill(game->mdlB[j]);
        }
        for (k = 0; k < 4; k++) {
            Hu3DModelKill(game->mdlC[k]);
        }
        fn_1_370(&game->base, 0);
        if (del > 0) {
            fn_1_37F8(game);
        }
    }
    return game;
}

/* Split screen animation: start and end rectangles (x, y, w, h) of the scissor and the viewport. */
typedef struct M754ViewAnim_s {
    /* 0x00 */ f32 scStart[4];
    /* 0x10 */ f32 vpStart[4];
    /* 0x20 */ f32 scEnd[4];
    /* 0x30 */ f32 vpEnd[4];
} M754VIEWANIM; /* size 0x40 */

extern const Vec lbl_1_rodata_334[12];
extern const M754VIEWANIM lbl_1_rodata_3C4[2];
extern const M754VIEWANIM *lbl_1_data_60[2];
f32 fn_1_1E44(f32 a, f32 b, s32 cur, s32 max);
#pragma cplusplus on
extern "C" M754Vec fn_1_2060(Vec a, Vec b, s32 cur, s32 max);
#pragma cplusplus reset
void fn_1_5D50(Vec eye, Vec target, s32 cam);

#pragma cplusplus on
/* Game update during the intro (fade in) and the end sequence (winner camera): moves the split screen cameras. */
extern "C" void fn_1_1498(M754GAME *game)
{
    s32 i;
    s32 i3;
    s32 i2;
    s32 frame;

    if (game->unk292 == 0) {
        return;
    }
    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            frame = MgSeqFrameNoGet();
            switch (game->phase2) {
                case 0:
                    if (frame >= 90) {
                        game->phase2++;
                    }
                    break;
                case 1: {
                    M754Vec camPos;
                    M754Vec camTarget;
                    M754Vec shadowPos;
                    Vec shadowTarget;
                    Vec shadowUp;

                    frame -= 90;
                    camPos = fn_1_2060(lbl_1_rodata_334[0], lbl_1_rodata_334[2], frame, 180);
                    camTarget = fn_1_2060(lbl_1_rodata_334[1], lbl_1_rodata_334[3], frame, 180);
                    if (frame >= 90) {
                        shadowPos = fn_1_2060(lbl_1_rodata_334[8], lbl_1_rodata_334[10], frame, 180);
                        shadowUp.x = 0.0f;
                        shadowUp.y = 1.0f;
                        shadowUp.z = 0.0f;
                        shadowTarget.x = shadowPos.x;
                        shadowTarget.y = shadowPos.y;
                        shadowTarget.z = shadowPos.z;
                        shadowTarget.y = 0.0f;
                        shadowTarget.z -= 0.1f;
                        Hu3DShadowMultiPosSet((Vec *)&shadowPos, &shadowUp, &shadowTarget, 3);
                    }
                    for (i = 0; i < 2; i++) {
                        fn_1_5D50(*(Vec *)&camPos, *(Vec *)&camTarget, i);
                    }
                    if (frame >= 180) {
                        Hu3DModelAttrReset(game->base.obj->mdlId[11], 0x40000002);
                        HuAudFXPlay(0x698);
                        game->phase2++;
                    }
                } break;
                case 2: {
                    const M754VIEWANIM *va;
                    s32 mask;
                    f32 x;
                    f32 y;
                    f32 w;
                    f32 h;

                    frame -= 270;
                    for (i3 = 0; i3 < 2; i3++) {
                        mask = 1 << i3;
                        va = &lbl_1_rodata_3C4[i3];
                        x = fn_1_1E44(va->vpStart[0], va->vpEnd[0], frame, 60);
                        y = fn_1_1E44(va->vpStart[1], va->vpEnd[1], frame, 60);
                        w = fn_1_1E44(va->vpStart[2], va->vpEnd[2], frame, 60);
                        h = fn_1_1E44(va->vpStart[3], va->vpEnd[3], frame, 60);
                        Hu3DCameraViewportSet(mask, x, y, w, h, 0.0f, 1.0f);
                        if (i3 == 0) {
                            Hu3DCameraPerspectiveSet(3, 30.0f, 100.0f, 40000.0f, w / h);
                        }
                        x = fn_1_1E44(va->scStart[0], va->scEnd[0], frame, 60);
                        y = fn_1_1E44(va->scStart[1], va->scEnd[1], frame, 60);
                        w = fn_1_1E44(va->scStart[2], va->scEnd[2], frame, 60);
                        h = fn_1_1E44(va->scStart[3], va->scEnd[3], frame, 60);
                        Hu3DCameraScissorSet(mask, (u32)x, (u32)y, (u32)w, (u32)h);
                    }
                    if (frame >= 60) {
                        Hu3DModelAttrSet(game->base.obj->mdlId[11], 0x40000004);
                        Hu3DModelAttrReset(game->base.obj->mdlId[11], 0x40000002);
                        HuAudFXPlay(0x699);
                        game->phase2++;
                    }
                } break;
            }
            break;
        case MGSEQ_MODE_FINISH:
        case MGSEQ_MODE_PREWIN:
            switch (game->phase2) {
                case 0: {
                    Vec pos;
                    Vec target;
                    Vec up;

                    if (game->winner == -1) {
                        game->phase2 = 0x100;
                        break;
                    }
                    Hu3DCameraPosGet(1 << game->winner, &pos, &up, &target);
                    game->winCamPos.x = pos.x;
                    game->winCamPos.y = pos.y;
                    game->winCamPos.z = pos.z;
                    game->winCamTarget.x = target.x;
                    game->winCamTarget.y = target.y;
                    game->winCamTarget.z = target.z;
                    game->phase2++;
                    Hu3DModelAttrReset(game->base.obj->mdlId[13], 0x40000002);
                    Hu3DModelAttrSet(game->base.obj->mdlId[13], 0x40000001);
                } break;
                case 1: {
                    const M754VIEWANIM *va;
                    s32 mask;
                    f32 x;
                    f32 y;
                    f32 w;
                    f32 h;
                    s32 cnt;
                    M754Vec camPos;
                    M754Vec camTarget;

                    game->camCnt++;
                    cnt = game->camCnt;
                    camPos = fn_1_2060(game->winCamPos, lbl_1_rodata_334[6], cnt, 60);
                    camTarget = fn_1_2060(game->winCamTarget, lbl_1_rodata_334[7], cnt, 60);
                    fn_1_5D50(*(Vec *)&camPos, *(Vec *)&camTarget, game->winner);
                    for (i2 = 0; i2 < 2; i2++) {
                        mask = 1 << i2;
                        va = &lbl_1_data_60[game->winner][i2];
                        x = fn_1_1E44(va->vpStart[0], va->vpEnd[0], cnt, 60);
                        y = fn_1_1E44(va->vpStart[1], va->vpEnd[1], cnt, 60);
                        w = fn_1_1E44(va->vpStart[2], va->vpEnd[2], cnt, 60);
                        h = fn_1_1E44(va->vpStart[3], va->vpEnd[3], cnt, 60);
                        Hu3DCameraViewportSet(mask, x, y, w, h, 0.0f, 1.0f);
                        if (i2 == game->winner) {
                            Hu3DCameraPerspectiveSet(3, 30.0f, 100.0f, 40000.0f, w / h);
                        }
                        x = fn_1_1E44(va->scStart[0], va->scEnd[0], cnt, 60);
                        y = fn_1_1E44(va->scStart[1], va->scEnd[1], cnt, 60);
                        w = fn_1_1E44(va->scStart[2], va->scEnd[2], cnt, 60);
                        h = fn_1_1E44(va->scStart[3], va->scEnd[3], cnt, 60);
                        Hu3DCameraViewportSet(mask, x, y, w, h, 0.0f, 1.0f);
                        Hu3DCameraScissorSet(mask, (u32)x, (u32)y, (u32)w, (u32)h);
                    }
                    if (cnt >= 60) {
                        game->phase2++;
                    }
                } break;
            }
            break;
    }
}
#pragma cplusplus reset

f32 lbl_1_bss_20[2];

f32 fn_1_1E44(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}

f32 fn_1_1EA8(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * ((cur + 1) * cur >> 1) / ((max + 1) * max >> 1);
}

f32 fn_1_1F24(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * (cur * (max * 2 - cur + 1) >> 1) / ((max + 1) * max >> 1);
}

/* Quadratic bezier through p0, p1, p2 at t. */
f32 fn_1_1FA8(f32 p0, f32 p1, f32 p2, f32 t)
{
    return p2 * (t * t) + (p0 * ((1.0f - t) * (1.0f - t)) + p1 * (2.0f * (1.0f - t) * t));
}

/* Integrate one step of a falling velocity: returns the new position. */
f32 fn_1_200C(f32 pos, f32 *vel)
{
    f32 avg = *vel;

    *vel = *vel - lbl_1_bss_20[0];
    avg = 0.5f * (avg + *vel);
    return pos + avg;
}

/* Linear interpolation of two vectors by cur/max. */
#pragma cplusplus on
extern "C" M754Vec fn_1_2060(Vec a, Vec b, s32 cur, s32 max)
{
    M754Vec v;

    v.x = fn_1_1E44(a.x, b.x, cur, max);
    v.y = fn_1_1E44(a.y, b.y, cur, max);
    v.z = fn_1_1E44(a.z, b.z, cur, max);
    return v;
}
#pragma cplusplus reset

/* Ease-in interpolation of two vectors. */
void fn_1_227C(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_1EA8(a->x, b->x, cur, max);
    v.y = fn_1_1EA8(a->y, b->y, cur, max);
    v.z = fn_1_1EA8(a->z, b->z, cur, max);
    *out = v;
}

/* Ease-out interpolation of two vectors. */
void fn_1_24E0(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_1F24(a->x, b->x, cur, max);
    v.y = fn_1_1F24(a->y, b->y, cur, max);
    v.z = fn_1_1F24(a->z, b->z, cur, max);
    *out = v;
}

/* Quadratic bezier of three vectors. */
void fn_1_275C(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t)
{
    Vec v;

    v.x = fn_1_1FA8(p0->x, p1->x, p2->x, t);
    v.y = fn_1_1FA8(p0->y, p1->y, p2->y, t);
    v.z = fn_1_1FA8(p0->z, p1->z, p2->z, t);
    *out = v;
}

/* Normalize the XZ part of a vector into out (y = 0). */
void fn_1_29D0(Vec *in, Vec *out)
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
#pragma dont_inline on
void fn_1_2B80(f32 *angle)
{
    do {
        if (*angle < 0.0f) {
            *angle += 360.0f;
        } else if (*angle >= 360.0f) {
            *angle -= 360.0f;
        }
    } while (*angle < 0.0f || *angle >= 360.0f);
}
#pragma dont_inline reset

/* Wrap each component of a rotation vector into [0, 360). */
void fn_1_2C20(Vec *rot)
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

static inline f32 M754VecLen2D(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

f32 fn_1_2DF8(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

/* Scale the 2D vector (x, y) down so its length is at most max. */
#pragma auto_inline off
void fn_1_2F2C(f32 *x, f32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M754VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}
#pragma auto_inline reset

/* Same clamp for an integer vector. */
void fn_1_30D4(s32 *x, s32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M754VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

/* Rescale the 2D vector (x, y) to length scale * min(|v|, max) / max, keeping its direction. */
void fn_1_3324(f32 *x, f32 *y, f32 max, f32 scale)
{
    f32 vx;
    f32 vy;
    f32 len;
    f32 cur;

    vy = *y;
    vx = *x;
    len = M754VecLen2D(vx, vy);
    cur = len;
    if (cur != 0.0f) {
        if (cur > max) {
            cur = max;
        }
        scale = scale * (cur / max);
        *x = scale * (*x / len);
        *y = scale * (*y / len);
    }
}

#pragma dont_inline on
void *fn_1_3798(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void *fn_1_37C8(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void fn_1_37F8(void *ptr)
{
    HuMemDirectFree(ptr);
}

void fn_1_3820(void *ptr)
{
    HuMemDirectFree(ptr);
}
#pragma dont_inline reset

f32 lbl_1_data_B8[2] = { 980.665f, 0.0f };

void fn_1_3848(void)
{
    lbl_1_bss_20[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_B8[0]);
}

/* Per-camera work. Camera `i` renders with camera bit 1 << i. */
typedef struct M754Cam_s {
    /* 0x00 */ s16 mdl[16]; /* camera motion models, one per loaded motion */
    /* 0x20 */ s16 cur; /* playing motion index, -1 for none */
    /* 0x22 */ u8 playing;
    /* 0x24 */ s16 mode; /* 0 none, 1 shake, 2 wobble, 3 offset */
    /* 0x28 */ s32 frames;
    /* 0x2C */ f32 amp;
    /* 0x30 */ f32 step;
    /* 0x34 */ f32 t;
    /* 0x38 */ f32 angle;
    /* 0x3C */ u8 stopAtZero;
    /* 0x40 */ Vec pos;
    /* 0x4C */ Vec target;
    /* 0x58 */ Vec posVel;
    /* 0x64 */ Vec targetVel;
    /* 0x70 */ Vec savedPos;
    /* 0x7C */ Vec savedTarget;
} M754CAM; /* size 0x88 */

typedef struct M754CamWork_s {
    /* 0x00 */ s16 mot[16]; /* loaded camera motions */
    /* 0x20 */ s16 motCnt;
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ M754CAM cam[2];
} M754CAMWORK; /* size 0x134 */

M754CAMWORK lbl_1_bss_28;
f32 lbl_1_bss_160;

void fn_1_3BF4(s32 cam);
void fn_1_3E34(s32 cam);
void fn_1_4BA4(s32 cam);
#pragma cplusplus on
extern "C" M754Vec fn_1_57BC(Vec eye, Vec target);
#pragma cplusplus reset
void fn_1_5D50(Vec eye, Vec target, s32 cam);
void fn_1_5EC4(OMOBJ *obj);

/* Transform the XZ direction at `pos` into camera space (used for stereo panning). */
void fn_1_3500(Vec *pos, s32 cam)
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
    fn_1_29D0(&dir, &v);
    mag = PSVECMag(&dir);
    camTarget.x = camPos.x - mag * v.x;
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pos->x = n.x;
    pos->y = n.y;
    pos->z = n.z;
}

const f32 view[16] = { 2.0f, 2.0f, 636.0f, 476.0f, 636.0f, 2.0f, 0.0f, 0.0f, 636.0f, 476.0f, 0.0f, 0.0f, 636.0f,
    476.0f, 0.0f, 0.0f };
const f32 pose[24] = { -267.0f, 1236.0f, 970.0f, -1228.0f, -50.0f, 2156.0f, -267.0f, 1236.0f, 970.0f, -1228.0f, -50.0f,
    2156.0f, 0.0f, 1577.0f, 1401.0f, 0.0f, 150.0f, 0.0f, 0.0f, 1577.0f, 1401.0f, 0.0f, 150.0f, 0.0f };

void fn_1_3884(void)
{
    s32 i;
    s32 cam;
    s32 j;
    s32 mask;
    s32 k;

    memset(&lbl_1_bss_28, 0, 0x134);
    for (i = 0; i < 16; i++) {
        lbl_1_bss_28.mot[i] = -1;
    }
    lbl_1_bss_28.motCnt = 0;
    for (cam = 0; cam < 2; cam++) {
        fn_1_3BF4(cam);
    }
    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 30.0f, 100.0f, 40000.0f, view[2] / view[3]);
    for (j = 0, mask = 1; j < 2; j++, mask <<= 1) {
        Hu3DCameraViewportSet(mask, view[j * 4], view[j * 4 + 1], view[j * 4 + 2], view[j * 4 + 3], 0.0f, 1.0f);
        Hu3DCameraScissorSet(mask, (u32)view[j * 4], (u32)view[j * 4 + 1], (u32)view[j * 4 + 2],
            (u32)view[j * 4 + 3]);
    }
    omAddObjEx(lbl_1_bss_0.man, 0x7FDA, 0, 0, -1, fn_1_5EC4);
    for (k = 0; k < 2; k++) {
        Vec eye;
        Vec target;

        eye.x = pose[k * 6];
        eye.y = pose[k * 6 + 1];
        eye.z = pose[k * 6 + 2];
        target.x = pose[k * 6 + 3];
        target.y = pose[k * 6 + 4];
        target.z = pose[k * 6 + 5];
        fn_1_5D50(eye, target, k);
    }
}

#define M754_CAM(i) (&lbl_1_bss_28.cam[i])

void fn_1_3BF4(s32 cam)
{
    M754CAM *c = M754_CAM(cam);
    s32 i;

    for (i = 0; i < 16; i++) {
        c->mdl[i] = -1;
    }
    c->cur = -1;
    c->mode = 0;
    c->amp = 0.0f;
    c->pos.x = c->pos.y = c->pos.z = 0.0f;
    c->target.x = c->target.y = c->target.z = 0.0f;
    c->angle = 0.0f;
    c->stopAtZero = 0;
    CRotM[cam].x = 0.0f;
    CRotM[cam].y = 0.0f;
    CRotM[cam].z = 0.0f;
    CenterM[cam].x = 0.0f;
    CenterM[cam].y = 150.0f;
    CenterM[cam].z = 0.0f;
    CZoomM[cam] = 8000.0f;
}

/* Kill all camera motions. */
void fn_1_3D8C(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        fn_1_3E34(i);
    }
    for (j = 0; j < lbl_1_bss_28.motCnt; j++) {
        Hu3DMotionKill(lbl_1_bss_28.mot[j]);
        lbl_1_bss_28.mot[j] = -1;
    }
    lbl_1_bss_28.motCnt = 0;
}

void fn_1_3E34(s32 cam)
{
    M754CAM *c = M754_CAM(cam);
    s32 i;

    for (i = 0; i < lbl_1_bss_28.motCnt; i++) {
        Hu3DModelKill(c->mdl[i]);
        c->mdl[i] = -1;
    }
}

/* Load a camera motion from data number `dataNum` and create its model for both cameras. */
void fn_1_3EB4(s32 dataNum)
{
    M754CAM *c;
    s32 i;

    if (lbl_1_bss_28.motCnt < 16) {
        lbl_1_bss_28.mot[lbl_1_bss_28.motCnt] = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        for (i = 0; i < 2; i++) {
            c = M754_CAM(i);
            c->mdl[lbl_1_bss_28.motCnt] = Hu3DModelCameraCreate(lbl_1_bss_28.mot[lbl_1_bss_28.motCnt], 1 << i);
            Hu3DCameraMotionOff(c->mdl[lbl_1_bss_28.motCnt]);
        }
        lbl_1_bss_28.motCnt++;
    }
}

/* Start camera motion `idx` on camera `cam`, stopping the current one. */
void fn_1_3FC4(s16 idx, s32 cam)
{
    M754CAM *c = M754_CAM(cam);

    if (c->mdl[idx] != -1) {
        if (c->cur != -1) {
            Hu3DCameraMotionOff(c->mdl[c->cur]);
        }
        Hu3DCameraMotionStart(c->mdl[idx], 1 << cam);
        c->cur = idx;
        c->playing = 1;
    }
}

void fn_1_406C(s16 idx, s32 cam)
{
    M754CAM *c = M754_CAM(cam);

    if (c->mdl[idx] != -1) {
        if (c->cur != -1) {
            Hu3DCameraMotionOff(c->mdl[c->cur]);
        }
        Hu3DCameraMotionOn(c->mdl[idx], 1 << cam);
        c->cur = idx;
        c->playing = 1;
    }
}

/* Stop the current camera motion. */
void fn_1_4114(s32 cam)
{
    M754CAM *c = M754_CAM(cam);

    if (c->cur != -1) {
        Hu3DCameraMotionOff(c->mdl[c->cur]);
        c->cur = -1;
        c->playing = 1;
    }
}

/* TRUE once a started camera motion has ended. */
s32 fn_1_4180(s32 cam)
{
    s32 ret = 0;
    u8 ended;
    M754CAM *c = M754_CAM(cam);

    if (c->playing == 0) {
        return ret;
    }
    if (c->playing == 1) {
        ret = 1;
    }
    if (Hu3DMotionEndCheck(c->mdl[c->cur]) == 1) {
        ended = 0;
    } else {
        ended = 1;
    }
    c->playing = ended;
    return ret;
}

/* Start a camera shake of `frames` frames with amplitude `amp`. */
void fn_1_4224(s32 frames, f32 amp, s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M754CAM *c = M754_CAM(cam);

    if (c->cur == -1) {
        if (c->mode != 1) {
            Hu3DCameraPosGet(1 << cam, &pos, &up, &target);
            c->savedPos.x = pos.x;
            c->savedPos.y = pos.y;
            c->savedPos.z = pos.z;
            c->savedTarget.x = target.x;
            c->savedTarget.y = target.y;
            c->savedTarget.z = target.z;
            c->t = 0.0f;
        }
        c->mode = 1;
        c->frames = frames;
        c->amp = amp;
        c->step = 1.0f / frames;
    }
}

/* Per-frame camera shake update. */
static inline void M754VecCopy(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

#pragma cplusplus on
extern "C" void fn_1_4334(s32 cam)
{
    Vec pos;
    Vec target;
    M754Vec up;
    Vec shake;
    Vec dPos;
    Vec dTarget;
    M754CAM *c = M754_CAM(cam);
    s32 bit = 1 << cam;

    Hu3DCameraPosGet(bit, &pos, (Vec *)&up, &target);
    if (--c->frames < 0) {
        c->mode = 0;
        up = fn_1_57BC(c->savedPos, c->savedTarget);
        Hu3DCameraPosSetV(bit, &c->savedPos, (Vec *)&up, &c->savedTarget);
        return;
    }
    c->t += c->step;
    if (c->t > 1.0f) {
        c->t = 1.0f;
    }
    shake.x = -c->amp + (c->amp - -c->amp) * frandf();
    shake.y = -c->amp + (c->amp - -c->amp) * frandf();
    shake.z = 0.0f;
    PSVECScale(&shake, &shake, c->t);
    PSVECAdd(&c->savedPos, &shake, &c->pos);
    PSVECAdd(&c->savedTarget, &shake, &c->target);
    PSVECSubtract(&c->pos, &pos, &dPos);
    PSVECSubtract(&c->target, &target, &dTarget);
    PSVECScale(&dPos, &dPos, 0.5f);
    PSVECScale(&dTarget, &dTarget, 0.5f);
    PSVECAdd(&dPos, &pos, &pos);
    PSVECAdd(&dTarget, &target, &target);
    up = fn_1_57BC(pos, target);
    Hu3DCameraPosSetV(bit, &pos, (Vec *)&up, &target);
}
#pragma cplusplus reset

/* Hold the camera at its current position (wobble mode 2). */
#define M750_CAM(i) (&lbl_1_bss_28.cam[i])
void fn_1_45D4(s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M754CAM *c = M750_CAM(cam);

    if (c->cur == -1) {
        if (c->mode != 2) {
            Hu3DCameraPosGet(1 << cam, &pos, &up, &target);
            c->savedPos.x = pos.x;
            c->savedPos.y = pos.y;
            c->savedPos.z = pos.z;
            c->savedTarget.x = target.x;
            c->savedTarget.y = target.y;
            c->savedTarget.z = target.z;
        }
        c->mode = 2;
    }
}

/* Wobble the camera around the saved position (mode 2 update). */
void fn_1_4680(s32 cam)
{
    M754CAM *c = M754_CAM(cam);
    Vec pos = c->savedPos;
    Vec target = c->savedTarget;
    Vec up;
    M754Vec tmp;
    f32 s;

    c->angle += 0.5f;
    fn_1_2B80(&c->angle);
    s = sin(3.141592653589793 * c->angle / 180.0);
    pos.y += 100.0f * s;
    pos.x += 50.0f * s;
    tmp = fn_1_57BC(pos, target);
    up.x = tmp.x;
    up.y = tmp.y;
    up.z = tmp.z;
    Hu3DCameraPosSetV(1 << cam, &pos, &up, &target);
    fn_1_4BA4(cam);
    if (c->stopAtZero == 1) {
        if (c->angle == 0.0f || c->angle == 180.0f) {
            c->stopAtZero = 0;
            c->mode = 0;
        }
    }
}

/* Start an offset-follow camera (mode 3). */
#pragma auto_inline off
void fn_1_4864(s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M754CAM *c = (&lbl_1_bss_28.cam[cam]);
    Vec *p;
    Vec *q;
    Vec *r;
    Vec *p2;
    Vec *q2;
    Vec *r2;

    if (c->cur == -1) {
        if (c->mode != 3) {
            Hu3DCameraPosGet(1 << cam, &pos, &up, &target);
            c->pos.x = pos.x;
            c->pos.y = pos.y;
            c->pos.z = pos.z;
            p = &c->pos;
            q = p;
            r = q;
            c->savedPos.x = r->x;
            c->savedPos.y = r->y;
            c->savedPos.z = r->z;
            c->target.x = target.x;
            c->target.y = target.y;
            c->target.z = target.z;
            p2 = &c->target;
            q2 = p2;
            r2 = q2;
            c->savedTarget.x = r2->x;
            c->savedTarget.y = r2->y;
            c->savedTarget.z = r2->z;
        }
        c->mode = 3;
    }
}
#pragma auto_inline reset

/* Accumulate the camera offset velocities. */
#pragma dont_inline on
void fn_1_4958(Vec *dPos, Vec *dTarget, s32 cam)
{
    M754CAM *c = M754_CAM(cam);

    PSVECAdd(&c->posVel, dPos, &c->posVel);
    PSVECAdd(&c->targetVel, dTarget, &c->targetVel);
}
#pragma dont_inline reset

/* Offset-follow camera update (mode 3): ease towards the saved position plus the accumulated offset. */
void fn_1_49C0(s32 cam)
{
    M754CAM *c = M754_CAM(cam);
    Vec pos = c->savedPos;
    Vec target = c->savedTarget;
    Vec up;
    Vec dPos;
    Vec dTarget;
    f32 rate = 0.2f;

    pos.x = c->savedPos.x;
    pos.y = c->savedPos.y;
    pos.z = c->savedPos.z;
    target.x = c->savedTarget.x;
    target.y = c->savedTarget.y;
    target.z = c->savedTarget.z;
    PSVECAdd(&c->pos, &c->posVel, &c->pos);
    PSVECSubtract(&c->pos, &pos, &dPos);
    PSVECScale(&dPos, &dPos, rate);
    PSVECAdd(&pos, &dPos, &pos);
    PSVECAdd(&c->target, &c->targetVel, &c->target);
    PSVECSubtract(&c->target, &target, &dTarget);
    PSVECScale(&dTarget, &dTarget, rate);
    PSVECAdd(&target, &dTarget, &target);
    fn_1_5D50(pos, target, cam);
    c->posVel.x = c->posVel.y = c->posVel.z = 0.0f;
    c->targetVel.x = c->targetVel.y = c->targetVel.z = 0.0f;
    if (c->stopAtZero == 1) {
        c->stopAtZero = 0;
        c->mode = 0;
    }
}

/* Derive the orbit camera globals (CenterM/CRotM/CZoomM) from the current camera. */
void fn_1_4BA4(s32 cam)
{
    M754CAM *c = M754_CAM(cam);
    Vec pos;
    Vec target;
    Vec up;
    Vec d;
    f32 dot;
    f32 roll;

    Hu3DCameraPosGet(1 << cam, &pos, &up, &target);
    CenterM[cam].x = target.x;
    CenterM[cam].y = target.y;
    CenterM[cam].z = target.z;
    PSVECSubtract(&pos, &target, &d);
    CRotM[cam].x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / 3.141592653589793);
    CRotM[cam].y = 180.0 * (atan2(d.x, d.z) / 3.141592653589793);
    if (c->cur != -1) {
        Vec worldUp = { 0.0f, 1.0f, 0.0f };
        Vec upc = up;

        dot = PSVECDotProduct(&worldUp, &upc);
        roll = 57.29578f * acosf(dot);
        if (up.y < 0.0f) {
            roll = 360.0f - roll;
        }
        CRotM[cam].z = roll;
    } else {
        CRotM[cam].z = 0.0f;
    }
    CZoomM[cam] = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
}

/* Compute the camera up vector for eye looking at target. */
#pragma cplusplus on
extern "C" M754Vec fn_1_57BC(Vec eye, Vec target)
{
    Vec worldUp = { 0.0f, 1.0f, 0.0f };
    M754Vec up;
    Vec dir;
    Vec right;

    PSVECSubtract(&target, &eye, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECCrossProduct(&worldUp, &dir, &right);
    PSVECNormalize(&right, &right);
    PSVECCrossProduct(&dir, &right, (Vec *)&up);
    PSVECNormalize((Vec *)&up, (Vec *)&up);
    return up;
}
#pragma cplusplus reset

void fn_1_5878(Vec pos, Vec target, s32 cam);

/* Set the camera pose from eye and target. */
void fn_1_5D50(Vec eye, Vec target, s32 cam)
{
    M754Vec up = fn_1_57BC(eye, target);

    Hu3DCameraPosSetV(1 << cam, &eye, (Vec *)&up, &target);
    fn_1_5878(eye, target, cam);
}

/* Remember eye/target and derive the orbit camera globals from them. */
void fn_1_5878(Vec pos, Vec target, s32 cam)
{
    M754CAM *c = M754_CAM(cam);

    c->savedPos.x = pos.x;
    c->savedPos.y = pos.y;
    c->savedPos.z = pos.z;
    c->savedTarget.x = target.x;
    c->savedTarget.y = target.y;
    c->savedTarget.z = target.z;
    fn_1_4BA4(cam);
}

#define M754_D2R(a) (3.141592653589793 * (a) / 180.0)

/* Place the camera from the orbit globals (CenterM/CRotM/CZoomM), rolling the up vector around the view axis. */
void fn_1_663C(s32 cam)
{
    f32 rx = CRotM[cam].x;
    f32 ry = CRotM[cam].y;
    f32 rz = CRotM[cam].z;
    Vec pos;
    Vec target;
    Vec up;
    Vec up0;
    Vec dir;

    pos.x = CenterM[cam].x + CZoomM[cam] * (sin(M754_D2R(ry)) * cos(M754_D2R(rx)));
    pos.y = CenterM[cam].y + CZoomM[cam] * -sin(M754_D2R(rx));
    pos.z = CenterM[cam].z + CZoomM[cam] * (cos(M754_D2R(ry)) * cos(M754_D2R(rx)));
    target.x = CenterM[cam].x;
    target.y = CenterM[cam].y;
    target.z = CenterM[cam].z;
    up0.x = sin(M754_D2R(ry)) * sin(M754_D2R(rx));
    up0.y = cos(M754_D2R(rx));
    up0.z = cos(M754_D2R(ry)) * sin(M754_D2R(rx));
    PSVECSubtract(&pos, &target, &dir);
    PSVECNormalize(&dir, &dir);
    {
        f64 t1;
        f64 t2;

        t1 = dir.y * sin(M754_D2R(rz));
        t2 = up0.z * ((dir.x * dir.z) * (1.0 - cos(M754_D2R(rz))) + t1);
        t1 = dir.z * sin(M754_D2R(rz));
        t1 = up0.y * ((dir.x * dir.y) * (1.0 - cos(M754_D2R(rz))) - t1);
        up.x = up0.x * (dir.x * dir.x + (1.0f - dir.x * dir.x) * cos(M754_D2R(rz))) + t1 + t2;
        t1 = dir.x * sin(M754_D2R(rz));
        t1 = up0.z * ((dir.y * dir.z) * (1.0 - cos(M754_D2R(rz))) - t1);
        t2 = dir.z * sin(M754_D2R(rz));
        t2 = up0.x * ((dir.x * dir.y) * (1.0 - cos(M754_D2R(rz))) + t2);
        up.y = up0.y * (dir.y * dir.y + (1.0f - dir.y * dir.y) * cos(M754_D2R(rz))) + t2 + t1;
        t1 = dir.x * sin(M754_D2R(rz));
        t2 = up0.y * ((dir.y * dir.z) * (1.0 - cos(M754_D2R(rz))) + t1);
        t1 = dir.y * sin(M754_D2R(rz));
        t2 = up0.x * ((dir.x * dir.z) * (1.0 - cos(M754_D2R(rz))) - t1) + t2;
        up.z = up0.z * (dir.z * dir.z + (1.0f - dir.z * dir.z) * cos(M754_D2R(rz))) + t2;
    }
    PSVECNormalize(&up, &up);
    Hu3DCameraPosSetV(1 << cam, &pos, &up, &target);
}

#define M754_D2R(a) (3.141592653589793 * (a) / 180.0)

/* Place the camera from the orbit globals (CenterM/CRotM/CZoomM), rolling the up vector around the view axis. */
void fn_1_5008(s32 cam)
{
    f32 rx = CRotM[cam].x;
    f32 ry = CRotM[cam].y;
    f32 rz = CRotM[cam].z;
    Vec pos;
    Vec target;
    Vec up;
    Vec up0;
    Vec dir;

    pos.x = CenterM[cam].x + CZoomM[cam] * (sin(M754_D2R(ry)) * cos(M754_D2R(rx)));
    pos.y = CenterM[cam].y + CZoomM[cam] * -sin(M754_D2R(rx));
    pos.z = CenterM[cam].z + CZoomM[cam] * (cos(M754_D2R(ry)) * cos(M754_D2R(rx)));
    target.x = CenterM[cam].x;
    target.y = CenterM[cam].y;
    target.z = CenterM[cam].z;
    up0.x = sin(M754_D2R(ry)) * sin(M754_D2R(rx));
    up0.y = cos(M754_D2R(rx));
    up0.z = cos(M754_D2R(ry)) * sin(M754_D2R(rx));
    PSVECSubtract(&pos, &target, &dir);
    PSVECNormalize(&dir, &dir);
    up.x = (up0.x * ((dir.x * dir.x) + ((1.0f - (dir.x * dir.x)) * cos(M754_D2R(rz)))))
        + (up0.y * (((dir.x * dir.y) * (1.0 - cos(M754_D2R(rz)))) - (dir.z * sin(M754_D2R(rz)))))
        + (up0.z * (((dir.x * dir.z) * (1.0 - cos(M754_D2R(rz)))) + (dir.y * sin(M754_D2R(rz)))));
    up.y = (up0.x * (((dir.x * dir.y) * (1.0 - cos(M754_D2R(rz)))) + (dir.z * sin(M754_D2R(rz)))))
        + (up0.y * ((dir.y * dir.y) + ((1.0f - (dir.y * dir.y)) * cos(M754_D2R(rz)))))
        + (up0.z * (((dir.y * dir.z) * (1.0 - cos(M754_D2R(rz)))) - (dir.x * sin(M754_D2R(rz)))));
    up.z = (up0.x * (((dir.x * dir.z) * (1.0 - cos(M754_D2R(rz)))) - (dir.y * sin(M754_D2R(rz)))))
        + (up0.y * (((dir.y * dir.z) * (1.0 - cos(M754_D2R(rz)))) + (dir.x * sin(M754_D2R(rz)))))
        + (up0.z * ((dir.z * dir.z) + ((1.0f - (dir.z * dir.z)) * cos(M754_D2R(rz)))));
    PSVECNormalize(&up, &up);
    Hu3DCameraPosSetV(1 << cam, &pos, &up, &target);
}

/* Per-camera update: follow a playing camera motion, or run the current camera mode. */
void fn_1_5F04(s32 cam)
{
    M754CAM *c = M754_CAM(cam);

    if (c->cur != -1) {
        fn_1_4BA4(cam);
    } else {
        switch (c->mode) {
            case 0:
                fn_1_5008(cam);
                break;
            case 1:
                fn_1_4334(cam);
                break;
            case 2:
                fn_1_4680(cam);
                break;
            case 3:
                fn_1_49C0(cam);
                break;
        }
    }
}

/* Camera object: update both cameras every frame. */
void fn_1_5EC4(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        fn_1_5F04(i);
    }
}

/* Circle overlap test on the XZ plane between two objects (position = trans, radius = rot.x). */
u8 fn_1_675C(M754BODY *a, M754BODY *b)
{
    Vec pa = a->pos;
    Vec pb = b->pos;
    Vec d;
    f32 ra;
    f32 rb;

    pa.y = 0.0f;
    pb.y = 0.0f;
    ra = a->end.x;
    rb = b->end.x;
    PSVECSubtract(&pa, &pb, &d);
    if (PSVECMag(&d) > ra + rb) {
        return 0;
    }
    return 1;
}

/* Sphere overlap test between two objects (position = trans, radius = rot.x). */
u8 fn_1_6838(M754BODY *a, M754BODY *b)
{
    Vec pa = a->pos;
    Vec pb = b->pos;
    Vec d;
    f32 ra = a->end.x;
    f32 rb = b->end.x;

    PSVECSubtract(&pa, &pb, &d);
    if (PSVECMag(&d) > ra + rb) {
        return 0;
    }
    return 1;
}

u8 fn_1_6A18(M754BODY *a, M754BODY *b);

/* Circle test plus a height test: TRUE when `a` is not above `b`. */
u8 fn_1_68F4(M754BODY *a, M754BODY *b)
{
    f32 top;
    f32 diff;

    if (!fn_1_6A18(a, b)) {
        return 0;
    }
    top = a->pos.y - a->end.x;
    diff = top - b->pos.y;
    if (0.0f < diff) {
        return 0;
    }
    return 1;
}

/* TRUE when the XZ point is inside the object's circle (position = trans, radius = rot.x). */
u8 fn_1_699C(Vec *pos, M754BODY *obj)
{
    f32 dx = pos->x - obj->pos.x;
    f32 dz = pos->z - obj->pos.z;
    f32 r = obj->end.x;

    if (dx * dx + dz * dz > r * r) {
        return 0;
    }
    return 1;
}

/* Circle `a` (trans + radius rot.x) against the XZ segment of `b` (trans to rot). */
#pragma inline_max_size(64)
u8 fn_1_6A18(M754BODY *a, M754BODY *b)
{
    f32 cross;
    f32 dist;
    Vec seg;
    Vec ap;
    Vec n;
    Vec nn;
    Vec d;
    Vec hit;

    if (fn_1_699C(&b->pos, a)) {
        return 1;
    }
    if (fn_1_699C(&b->end, a)) {
        return 1;
    }
    cross = 0.0f;
    seg.x = seg.y = seg.z = 0.0f;
    ap.x = ap.y = ap.z = 0.0f;
    n.x = n.y = n.z = 0.0f;
    nn.x = nn.y = nn.z = 0.0f;
    d.x = d.y = d.z = 0.0f;
    hit.x = hit.y = hit.z = 0.0f;
    seg.x = b->end.x - b->pos.x;
    seg.z = b->end.z - b->pos.z;
    ap.x = a->pos.x - b->pos.x;
    ap.z = a->pos.z - b->pos.z;
    cross = seg.x * ap.z + seg.z * ap.x;
    if (cross == 0.0f) {
        hit.x = a->pos.x;
        hit.z = a->pos.z;
    } else {
        n.x = seg.z * cross;
        n.z = -(seg.x * cross);
        fn_1_29D0(&n, &nn);
        d.x = b->pos.x - a->pos.x;
        d.z = b->pos.z - a->pos.z;
        dist = fabsf(nn.x * d.x + nn.z * d.z);
        if (dist > a->end.x) {
            return 0;
        }
        hit.x = a->pos.x + nn.x * dist;
        hit.z = a->pos.z + nn.z * dist;
    }
    if (b->pos.x < hit.x && hit.x < b->end.x) {
        return 1;
    }
    if (b->end.x < hit.x && hit.x < b->pos.x) {
        return 1;
    }
    if (b->pos.z < hit.z && hit.z < b->end.z) {
        return 1;
    }
    if (b->end.z < hit.z && hit.z < b->pos.z) {
        return 1;
    }
    return 0;
}
#pragma inline_max_size(512)

/* Pointer list with 30 slots (bss_0.hook). */
typedef struct M754List_s {
    /* 0x00 */ void *list[30];
    /* 0x78 */ s32 unk78;
} M754LIST; /* size 0x7C */

#pragma dont_inline on
M754LIST *fn_1_6E38(M754LIST *self)
{
    memset(self, 0, sizeof(M754LIST));
    return self;
}
#pragma dont_inline reset

/* Add an item to the first free slot; returns the slot or -1. */
#pragma dont_inline on
s16 fn_1_6E74(M754LIST *self, void *item)
{
    s32 i;

    for (i = 0; i < 30; i++) {
        if (!self->list[i]) {
            break;
        }
    }
    if (i >= 30) {
        return -1;
    }
    self->list[i] = item;
    return i;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_6EC8(M754LIST *self, s16 idx)
{
    if (idx < 0 || idx >= 30) {
        return;
    }
    self->list[idx] = NULL;
}
#pragma dont_inline reset

/* Body collision pass: clear the hit bits, then test every body pair and record which ids touched. */
void fn_1_6EF8(M754LIST *self)
{
    s32 i;
    s32 j;
    M754BODY *a;
    M754BODY *b;

    for (i = 0; i < 30; i++) {
        if (self->list[i]) {
            ((M754BODY *)self->list[i])->block = 0;
            ((M754BODY *)self->list[i])->hit = 0;
        }
    }
    for (i = 0; i < 30; i++) {
        a = self->list[i];
        if (a && a->kind && a->mask) {
            for (j = 0; j < 30; j++) {
                b = self->list[j];
                if (b && !(a->block & b->id) && b->kind && i != j && (a->mask & b->id)) {
                    switch (a->shape) {
                        case 0:
                            switch (b->shape) {
                                case 0:
                                    if (fn_1_6838(a, b) == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                                case 1:
                                    if (fn_1_68F4(a, b) == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                                case 2:
                                    if (fn_1_675C(a, b) == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                            }
                            break;
                        case 1:
                            break;
                        case 2:
                            switch (b->shape) {
                                case 2:
                                    if (fn_1_675C(a, b) == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                            }
                            break;
                    }
                    a->block |= b->id;
                    b->block |= a->id;
                }
            }
        }
    }
}

/* Segment of the course (XZ plane). */
typedef struct M754Seg_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
} M754SEG; /* size 0x18 */

typedef struct M754SegEnt_s {
    /* 0x00 */ M754SEG *seg;
    /* 0x04 */ Vec d; /* a - b (y unused) */
    /* 0x10 */ f32 lenSq;
} M754SEGENT; /* size 0x14 */

/* Course (heap object, 0x1D0 bytes): wall segments plus up to 10 tracked objects. */
typedef struct M754Course_s {
    /* 0x000 */ M754SEG *segs;
    /* 0x004 */ s32 count;
    /* 0x008 */ M754SEGENT ent[20];
    /* 0x198 */ Vec center;
    /* 0x1A4 */ void *objs[10];
    /* 0x1CC */ s32 unk1CC;
} M754COURSE; /* size 0x1D0 */

M754COURSE *fn_1_7390(M754COURSE *self)
{
    memset(self, 0, sizeof(M754COURSE));
    return self;
}

void *fn_1_73CC(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_37F8(self);
        }
    }
    return self;
}

/* Build the per-segment table and the course center. */
void fn_1_7418(M754COURSE *self, M754SEG *seg, s32 count)
{
    M754SEGENT *ent = self->ent;
    Vec sum;
    Vec mid;
    s32 i;

    sum.x = sum.y = sum.z = 0.0f;
    self->segs = seg;
    self->count = count;
    for (i = 0; i < count && i < 20; i++, ent++, seg++) {
        ent->seg = seg;
        ent->d.x = seg->a.x - seg->b.x;
        ent->d.z = seg->a.z - seg->b.z;
        ent->lenSq = ent->d.x * ent->d.x + ent->d.z * ent->d.z;
        mid.x = (seg->a.x + seg->b.x) / 2.0f;
        mid.y = 0.0f;
        mid.z = (seg->a.z + seg->b.z) / 2.0f;
        sum.x += mid.x;
        sum.z += mid.z;
    }
    self->center.x = sum.x / self->count;
    self->center.y = 0.0f;
    self->center.z = sum.z / self->count;
}

/* Add a tracked object to the first free slot; returns the slot or -1. */
s16 fn_1_75A8(M754COURSE *self, void *obj)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        if (!self->objs[i]) {
            break;
        }
    }
    if (i < 10) {
        self->objs[i] = obj;
    } else {
        return -1;
    }
    return i;
}

void fn_1_7608(M754COURSE *self, s16 idx)
{
    if (idx < 0 || idx >= 10) {
        return;
    }
    self->objs[idx] = NULL;
}

void fn_1_7710(M754COURSE *self, s32 obj, s32 seg);

/* Per-frame course update: for every registered solid body, test it against every wall segment. */
void fn_1_763C(M754COURSE *self)
{
    s32 i;
    s32 j;

    for (i = 0; i < 10; i++) {
        if (self->objs[i]) {
            ((M754CBODY *)self->objs[i])->prev = ((M754CBODY *)self->objs[i])->id;
            ((M754CBODY *)self->objs[i])->id = -1;
            if (((M754CBODY *)self->objs[i])->kind == 1) {
                for (j = 0; j < self->count; j++) {
                    fn_1_7710(self, i, j);
                }
            }
        }
    }
}

/* Push body `obj` out of wall segment `seg`: find the closest point of the wall, and if the body overlaps it,
 * move the body to the side of the wall that faces the course center and record the push direction. */
#pragma inline_max_size(64)
void fn_1_7710(M754COURSE *self, s32 obj, s32 seg)
{
    M754CBODY *body = self->objs[obj];
    M754SEGENT *ent = &self->ent[seg];
    M754SEG *wall = ent->seg;
    Vec d = ent->d;
    Vec foot;
    Vec toBody;
    Vec toFoot;
    Vec nrm;
    Vec center;
    f32 lenSq;
    f32 t;
    f32 distBody;
    f32 distFoot;
    f32 q;
    f32 numer;
    f32 dist;

    foot.x = foot.y = foot.z = 0.0f;
    lenSq = ent->lenSq;
    numer = -1.0f * (d.x * (wall->a.x - body->pos->x) + d.z * (wall->a.z - body->pos->z));
    if (lenSq) {
        q = numer / lenSq;
    } else {
        q = 0.0f;
    }
    t = q;
    foot.x = wall->a.x + d.x * t;
    foot.z = wall->a.z + d.z * t;
    d.x = body->pos->x - foot.x;
    d.z = body->pos->z - foot.z;
    dist = fn_1_2DF8(d.x, d.z);
    if (dist < body->radius) {
        center = self->center;
        toBody.x = center.x - body->pos->x;
        toBody.y = 0.0f;
        toBody.z = center.z - body->pos->z;
        distBody = fn_1_2DF8(toBody.x, toBody.z);
        toFoot.x = center.x - foot.x;
        toFoot.y = 0.0f;
        toFoot.z = center.z - foot.z;
        distFoot = fn_1_2DF8(toFoot.x, toFoot.z);
        if (distBody < distFoot) {
            body->push.x = d.x;
            body->push.z = d.z;
        } else if (distBody > distFoot) {
            body->push.x = d.x = -d.x;
            body->push.z = d.z = -d.z;
        } else {
            if (toFoot.x < 0.0f) {
                body->push.x = d.x = -fabsf(ent->d.z);
            } else {
                body->push.x = d.x = fabsf(ent->d.z);
            }
            if (toFoot.z < 0.0f) {
                body->push.z = d.z = -fabsf(ent->d.x);
            } else {
                body->push.z = d.z = fabsf(ent->d.x);
            }
        }
        fn_1_29D0(&d, &nrm);
        body->pos->x = foot.x + nrm.x * body->radius;
        body->pos->z = foot.z + nrm.z * body->radius;
        body->id = seg;
    }
}
#pragma inline_max_size(512)

/* Board cell (20 per stage, 4 columns by 5 rows). */
typedef struct M754StageEnt_s {
    /* 0x00 */ s16 mdl; /* cell model */
    /* 0x02 */ s16 mdl2; /* second linked model */
    /* 0x04 */ s16 colMdl; /* collision model */
    /* 0x06 */ s16 colId; /* collision mask id (cell index + 1) */
    /* 0x08 */ s16 type; /* 0..2, picks the linked models */
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ Vec pos;
    /* 0x18 */ f32 rotY;
    /* 0x1C */ s32 state; /* 0/1 swing, 10 wait, 100 spin, 110 spin wait; starts 0 for type 1, else 100 */
    /* 0x20 */ s32 prevState;
    /* 0x24 */ f32 spin; /* +-table[type], random sign */
    /* 0x28 */ f32 rotAdd; /* added to rotY for the current cell angle */
    /* 0x2C */ s32 angIdx; /* quarter turn index while spinning */
    /* 0x30 */ f32 timer; /* seconds left in a wait state */
    /* 0x34 */ f32 timerInit; /* wait time */
    /* 0x38 */ M754BODY body; /* collision circle of the cell (id = 1 << cell index) */
    /* 0x94 */ s16 listIdx; /* slot in the hook list (bss_0.hook) */
    /* 0x96 */ u8 pad96[2];
} M754STAGEENT; /* size 0x98 */

/* Decoration piece (wall/floor pieces, two linked models). */
typedef struct M754StagePiece_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 mdl2;
    /* 0x04 */ Vec pos;
    /* 0x10 */ f32 rotY;
} M754STAGEPIECE; /* size 0x14 */

/* Border post (collision model plus its place). */
typedef struct M754StagePost_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 colId; /* MgActorColMapMaskSet index */
    /* 0x04 */ Vec pos;
} M754STAGEPOST; /* size 0x10 */

/* Stage data member (inside the stage object at +0x1C). */
typedef struct M754StageData_s {
    /* 0x000 */ s16 mdl[7]; /* source models, handed in by the game setup */
    /* 0x00E */ u8 sfxPlayed; /* a cell sound was started this frame */
    /* 0x00F */ u8 pad0F;
    /* 0x010 */ M754STAGEENT ent[20];
    /* 0xBF0 */ M754STAGEPIECE pieceA[33];
    /* 0xE84 */ M754STAGEPIECE pieceB[16];
    /* 0xFC4 */ M754STAGEPOST post[30]; /* 6 rows by 5 columns of border posts */
    /* 0x11A4 */ s16 variant; /* picks the row of the cell rotation table */
    /* 0x11A6 */ u8 pad11A6[2];
} M754STAGEDATA; /* size 0x11A8 */

/* Stage object (heap, 0x11C4 bytes, bss_0.stage). */
typedef struct M754Stage_s {
    /* 0x00 */ M754BASE base;
    /* 0x10 */ M754PMF state;
    /* 0x1C */ M754STAGEDATA data;
} M754STAGE; /* size 0x11C4 */

/* Player object (heap, 0x1B0 bytes). One per team; the first member of the team creates it. */
typedef struct M754Player_s {
    /* 0x00 */ M754BASE base;
    /* 0x10 */ M754PMF state;
    /* 0x1C */ MGPLAYER *mg;
    /* 0x20 */ s32 no; /* GwPlayerConf index */
    /* 0x24 */ s32 padNo;
    /* 0x28 */ s32 grp; /* team: 0 or 1 */
    /* 0x2C */ s32 winId; /* charNo, reported to MgSeqWinSet */
    /* 0x30 */ f32 stk[2]; /* stick x/y fed to the minigame player */
    /* 0x38 */ u16 btnDown;
    /* 0x3A */ u16 btn;
    /* 0x3C */ s16 mdl;
    /* 0x3E */ s16 light;
    /* 0x40 */ s32 mot[4]; /* idle, lose, win, lose end */
    /* 0x50 */ u32 curMot;
    /* 0x54 */ Vec pos;
    /* 0x60 */ Vec prevPos;
    /* 0x6C */ f32 rotY; /* model rotation while turning */
    /* 0x70 */ u8 unk70[0x7C - 0x70];
    /* 0x7C */ s32 phase; /* step inside the current state */
    /* 0x80 */ u8 unk80[0x84 - 0x80];
    /* 0x84 */ Vec shadowPos; /* shadow camera position */
    /* 0x90 */ Vec shadowTarget;
    /* 0x9C */ s16 floorIdx; /* stage cell the player stands on, -1 for none */
    /* 0x9E */ u8 pad9E[2];
    /* 0xA0 */ f32 floorRot; /* rotation of that cell last frame */
    /* 0xA4 */ u8 padA4[4];
    /* 0xA8 */ M754BODY bodyA; /* detects stage cells (mask 0) */
    /* 0x104 */ s16 bodyAIdx;
    /* 0x106 */ u8 pad106[2];
    /* 0x108 */ u8 isCom;
    /* 0x109 */ u8 unk109;
    /* 0x10A */ s16 dif;
    /* 0x10C */ f32 inStk[2];
    /* 0x114 */ u16 inBtnDown;
    /* 0x116 */ u16 inBtn;
    /* 0x118 */ f32 comAng; /* COM stick direction in degrees */
    /* 0x11C */ u8 comBusy; /* heading for comTarget */
    /* 0x11D */ u8 pad11D[3];
    /* 0x120 */ s32 comTbl; /* path table row (stage variant) */
    /* 0x124 */ s32 side;
    /* 0x128 */ s32 comBase; /* path table column */
    /* 0x12C */ s32 comCur; /* current target cell */
    /* 0x130 */ s32 comPrev;
    /* 0x134 */ s32 comStep; /* index into the path */
    /* 0x138 */ Vec comTarget;
    /* 0x144 */ u8 comWaitA;
    /* 0x145 */ u8 comWaitB;
    /* 0x146 */ u8 pad146[2];
    /* 0x148 */ f32 timerA;
    /* 0x14C */ f32 timerB;
    /* 0x150 */ M754BODY bodyB; /* collides with the stage cells (mask 0xFFFFF) */
    /* 0x1AC */ s16 bodyBIdx;
    /* 0x1AE */ u8 pad1AE[2];
} M754PLAYER; /* size 0x1B0 */

/* Model load table entry (rodata, 0x2C bytes). */
typedef struct M754Model_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ s32 layer; /* -1 for none */
    /* 0x08 */ u8 shadowMap;
    /* 0x09 */ u8 shadow;
    /* 0x0C */ u32 attr;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec rot;
    /* 0x28 */ char **shadowObjs;
} M754MODEL; /* size 0x2C */

const M754MODEL lbl_1_rodata_18[18] = {
    { 0x84000E, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840000, 2, 1, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840001, 2, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840002, 3, 1, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840007, 2, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840008, 2, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840009, 2, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x84000A, 2, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x84000B, 2, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x84000C, 2, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x84000D, 2, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840003, 2, 0, 1, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840004, 2, 0, 1, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840005, 2, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840006, 2, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x84000F, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840010, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x840011, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
};

#pragma dont_inline on
/* Load and set up the 18 stage models. */
void fn_1_10B4(M754GAME *game)
{
    s32 i;
    s32 j;

    for (i = 0; i < 18; i++) {
        game->base.obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_18[i].dataNum, 0x10000000, 2));
        if (lbl_1_rodata_18[i].layer != -1) {
            Hu3DModelLayerSet(game->base.obj->mdlId[i], lbl_1_rodata_18[i].layer);
        }
        if (lbl_1_rodata_18[i].shadowMap) {
            if (!lbl_1_rodata_18[i].shadowObjs) {
                Hu3DModelShadowMapSet(game->base.obj->mdlId[i]);
            } else {
                for (j = 0; lbl_1_rodata_18[i].shadowObjs[j]; j++) {
                    Hu3DModelShadowMapObjSet(game->base.obj->mdlId[i], lbl_1_rodata_18[i].shadowObjs[j]);
                }
            }
        }
        if (lbl_1_rodata_18[i].shadow) {
            Hu3DModelShadowSet(game->base.obj->mdlId[i]);
        }
        if (lbl_1_rodata_18[i].attr) {
            Hu3DModelAttrSet(game->base.obj->mdlId[i], lbl_1_rodata_18[i].attr);
        }
        if (i == 0) {
            omSetTra(game->base.obj, lbl_1_rodata_18[i].pos.x, lbl_1_rodata_18[i].pos.y, lbl_1_rodata_18[i].pos.z);
            omSetRot(game->base.obj, lbl_1_rodata_18[i].rot.x, lbl_1_rodata_18[i].rot.y, lbl_1_rodata_18[i].rot.z);
        } else {
            Hu3DModelPosSetV(game->base.obj->mdlId[i], (Vec *)&lbl_1_rodata_18[i].pos);
            Hu3DModelRotSetV(game->base.obj->mdlId[i], (Vec *)&lbl_1_rodata_18[i].rot);
        }
    }
}

extern const s16 lbl_1_rodata_330[1];

/* Collect the collision model ids and register them with the actor system. */
void fn_1_1384(M754GAME *game)
{
    s32 k;
    s32 i;
    s32 j;
    s32 m;

    for (k = 0; k < 1; k++) {
        game->colMdl[k] = game->base.obj->mdlId[lbl_1_rodata_330[k]];
    }
    i = 0;
    while (i < 20) {
        game->colMdl[k] = game->mdlA[i];
        i++;
        k++;
    }
    j = 0;
    while (j < 30) {
        game->colMdl[k] = game->mdlB[j];
        j++;
        k++;
    }
    m = 0;
    while (m < 4) {
        game->colMdl[k] = game->mdlC[m];
        m++;
        k++;
    }
    MgActorColMapInit(game->colMdl, k, 2);
}
#pragma dont_inline reset

void fn_1_6EF8(M754LIST *list);
void fn_1_1498(M754GAME *game);

/* Give player `no` the minigame coin bonus (not in the mode with flag 0x10010). */
static inline void M754CoinBonusSet(s32 no, s16 coin)
{
    if (!_CheckFlag(0x10010)) {
        GwPlayer[no].mgCoinBonus = coin;
    }
}

static inline s32 M754PlayerNoGet(M754PLAYER *q)
{
    return q->no;
}

/* Give the winner (player `no`) its coin bonus; returns its charNo for MgSeqWinSet. */
static inline s32 M754WinnerReward(M754PLAYER *q, s32 no)
{
    M754CoinBonusSet(no, 10);
    return q->winId;
}

/* Game manager update: runs the minigame phases. */
void fn_1_D04(M754GAME *game)
{
    s16 list[2];
    s32 i;
    s16 n;
    M754PLAYER *q;
    s16 win;
    s32 frame2;
    M754PLAYER *p;
    s32 frame;

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            switch (game->phase) {
                case 0:
                    MgSeqModeChangeOff();
                    game->phase++;
                    break;
                case 1:
                    if (game->introState == 3) {
                        game->phase = 0;
                        MgSeqModeNext();
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_START:
            if (game->bgm == -1) {
                if (MgSeqFrameNoGet() == 4) {
                    game->bgm = HuAudBGMPlay(0x3C);
                }
            }
            break;
        case MGSEQ_MODE_MAIN:
            n = 0;
            for (i = 0; i < 2; i++) {
                Vec pos;
                Vec ent;

                p = lbl_1_bss_0.players[i];
                ent = p->pos;
                pos.x = ent.x;
                pos.y = ent.y;
                pos.z = ent.z;
                if (pos.z > 2000.0f) {
                    list[n++] = i;
                }
            }
            if (MgSeqFrameNoGet() == 16200) {
                if (lbl_1_bss_0.timer) {
                    MgTimerModeOnSet(lbl_1_bss_0.timer, 1);
                    game->timerStarted = 1;
                }
            }
            if (lbl_1_bss_0.timer) {
                if (MgTimerDoneCheck(lbl_1_bss_0.timer)) {
                    game->phase = 0;
                    game->phase2 = 0;
                    MgSeqModeNext();
                }
            }
            if (n != 0) {
                game->winner = list[frand() % n];
                Hu3DModelAttrReset(game->base.obj->mdlId[12], 0x40000002);
                HuAudFXPlay(0x698);
                game->phase = 0;
                game->phase2 = 0;
                MgSeqModeNext();
            }
            break;
        case MGSEQ_MODE_FINISH:
            if (game->bgm != -1) {
                if (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10) {
                    HuAudSStreamFadeOut(game->bgm, 1000);
                    game->bgm = -1;
                }
            }
            frame = MgSeqFrameNoGet();
            if (frame == 0) {
                win = -1;
                if (game->winner != -1) {
                    q = lbl_1_bss_0.players[game->winner];
                    win = M754WinnerReward(q, M754PlayerNoGet(q));
                }
                if (lbl_1_bss_0.timer) {
                    if (game->timerStarted) {
                        if (lbl_1_bss_0.timer->stopF == 0) {
                            lbl_1_bss_0.timer->stopF = 1;
                            lbl_1_bss_0.timer->mode = 1;
                        }
                    }
                }
                MgSeqWinSet(win, -1, -1, -1);
            }
            break;
        case MGSEQ_MODE_PREWIN:
            frame2 = MgSeqFrameNoGet();
            if (game->winner != -1) {
                if (frame2 >= 90) {
                    MgSeqModeNext();
                }
            } else if (frame2 >= 60) {
                MgSeqModeNext();
            }
            break;
        case MGSEQ_MODE_FADEOUT:
            break;
    }
    MgActorExec();
    fn_1_6EF8(lbl_1_bss_0.hook);
    fn_1_1498(game);
}

M754PLAYER *fn_1_7B68(M754PLAYER *self, s32 no, s32 grp);
void fn_1_7DA8(M754PLAYER *self);
void fn_1_3884(void);
void fn_1_10B4(M754GAME *game);
void fn_1_1384(M754GAME *game);
/* Collision id bit of the two teams. */
const s32 lbl_1_rodata_1110[2] = { 0x100000, 0x200000 };

/* COM behaviour per difficulty: chance to hesitate (percent), hesitation time base and arrival distance. */
const s32 lbl_1_rodata_720[4] = { 30, 40, 50, 60 };
const f32 lbl_1_rodata_730[4] = { 2.5f, 2.0f, 1.5f, 1.0f };
const f32 lbl_1_rodata_740[4] = { 20.0f, 30.0f, 40.0f, 60.0f };

/* COM paths: cell numbers (4 columns by 5 rows) visited in order, -1 ends the path. */
const s32 lbl_1_rodata_750[10] = { 3, 7, 6, 5, 9, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_778[12] = { 3, 7, 6, 10, 14, 15, 14, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_7A8[14] = { 3, 7, 11, 15, 14, 13, 9, 5, 4, 8, 12, 16, 20, -1 };
const s32 lbl_1_rodata_7E0[16] = { 3, 2, 6, 7, 11, 10, 14, 15, 19, 18, 17, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_820[10] = { 3, 2, 6, 10, 14, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_848[12] = { 3, 2, 1, 0, 4, 5, 9, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_878[14] = { 3, 7, 6, 2, 1, 0, 4, 5, 9, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_8B0[16] = { 3, 7, 11, 10, 6, 2, 1, 0, 4, 5, 9, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_8F0[10] = { 3, 7, 11, 10, 14, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_918[12] = { 3, 7, 11, 10, 14, 15, 19, 18, 17, 16, 20, -1 };
const s32 lbl_1_rodata_948[14] = { 3, 2, 6, 7, 11, 10, 14, 15, 19, 18, 17, 16, 20, -1 };
const s32 lbl_1_rodata_980[16] = { 3, 7, 6, 2, 1, 5, 9, 13, 14, 15, 19, 18, 17, 16, 20, -1 };
const s32 lbl_1_rodata_9C0[10] = { 3, 2, 1, 5, 9, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_9E8[12] = { 3, 2, 1, 0, 4, 5, 9, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_A18[14] = { 3, 7, 6, 2, 1, 0, 4, 5, 9, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_A50[16] = { 3, 7, 11, 7, 6, 2, 1, 5, 9, 10, 14, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_A90[10] = { 3, 2, 1, 5, 9, 8, 12, 16, 20, -1 };
const s32 lbl_1_rodata_AB8[12] = { 3, 7, 11, 10, 9, 8, 12, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_AE8[14] = { 3, 7, 11, 10, 9, 5, 4, 8, 12, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_B20[16] = { 3, 7, 11, 15, 19, 18, 14, 10, 9, 8, 12, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_B60[10] = { 3, 7, 11, 10, 14, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_B88[12] = { 3, 2, 1, 5, 9, 10, 14, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_BB8[14] = { 3, 2, 1, 5, 4, 8, 9, 10, 14, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_BF0[16] = { 3, 7, 6, 2, 1, 5, 4, 8, 9, 10, 14, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_C30[10] = { 3, 2, 6, 10, 14, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_C58[12] = { 3, 2, 6, 5, 4, 5, 9, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_C88[14] = { 3, 7, 11, 15, 14, 10, 6, 5, 4, 8, 12, 16, 20, -1 };
const s32 lbl_1_rodata_CC0[16] = { 3, 7, 6, 2, 1, 0, 4, 5, 9, 8, 12, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_D00[10] = { 3, 7, 6, 5, 9, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_D28[12] = { 3, 7, 6, 10, 14, 15, 19, 18, 17, 16, 20, -1 };
const s32 lbl_1_rodata_D58[14] = { 3, 7, 6, 10, 14, 15, 19, 18, 17, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_D90[16] = { 3, 7, 6, 10, 14, 15, 19, 18, 17, 13, 9, 8, 12, 16, 20, -1 };
const s32 lbl_1_rodata_DD0[10] = { 3, 7, 6, 5, 9, 8, 12, 16, 20, -1 };
const s32 lbl_1_rodata_DF8[12] = { 3, 2, 1, 0, 4, 5, 9, 8, 12, 16, 20, -1 };
const s32 lbl_1_rodata_E28[14] = { 3, 2, 1, 0, 4, 5, 9, 8, 12, 13, 17, 16, 20, -1 };
const s32 lbl_1_rodata_E60[16] = { 3, 2, 1, 0, 4, 5, 6, 10, 14, 18, 17, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_EA0[10] = { 3, 7, 6, 10, 14, 18, 17, 16, 20, -1 };
const s32 lbl_1_rodata_EC8[12] = { 3, 7, 6, 10, 14, 15, 19, 18, 17, 16, 20, -1 };
const s32 lbl_1_rodata_EF8[14] = { 3, 7, 6, 10, 14, 15, 19, 18, 17, 13, 12, 16, 20, -1 };
const s32 lbl_1_rodata_F30[16] = { 3, 7, 6, 5, 9, 10, 14, 18, 17, 13, 12, 8, 12, 16, 20, -1 };
const s32 lbl_1_rodata_F70[10] = { 3, 7, 11, 10, 14, 18, 17, 16, 20, -1 };
const s32 lbl_1_rodata_F98[12] = { 3, 2, 6, 7, 11, 10, 9, 8, 12, 16, 20, -1 };
const s32 lbl_1_rodata_FC8[14] = { 3, 2, 6, 7, 11, 15, 14, 10, 9, 8, 12, 16, 20, -1 };
const s32 lbl_1_rodata_1000[16] = { 3, 2, 6, 7, 11, 10, 9, 5, 1, 0, 4, 8, 12, 16, 20, -1 };
const s32 lbl_1_rodata_1040[10] = { 3, 2, 6, 5, 9, 8, 12, 16, 20, -1 };
const s32 lbl_1_rodata_1068[12] = { 3, 2, 6, 5, 9, 10, 14, 18, 17, 16, 20, -1 };
const s32 lbl_1_rodata_1098[14] = { 3, 2, 6, 5, 9, 10, 11, 15, 14, 18, 17, 16, 20, -1 };
const s32 lbl_1_rodata_10D0[16] = { 3, 2, 6, 5, 9, 10, 11, 15, 14, 18, 17, 13, 12, 16, 20, -1 };

const s32 lbl_1_rodata_1438[20] = { 0x1, 0x2, 0x4, 0x8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000,
    0x2000, 0x4000, 0x8000, 0x10000, 0x20000, 0x40000, 0x80000 };

/* Motion data numbers handed to CharMotionCreate (idle, lose, win, lose end). */
u32 lbl_1_data_C0[4] = { 0xB00000, 0xB00001, 0xB00006, 0xAA0031 };
f32 lbl_1_data_D0 = 980.665f;
const s32 *lbl_1_data_D4[8] = { lbl_1_rodata_750, lbl_1_rodata_778, lbl_1_rodata_7A8, lbl_1_rodata_7E0, lbl_1_rodata_820, lbl_1_rodata_848, lbl_1_rodata_878, lbl_1_rodata_8B0 };
const s32 *lbl_1_data_F4[8] = { lbl_1_rodata_8F0, lbl_1_rodata_918, lbl_1_rodata_948, lbl_1_rodata_980, lbl_1_rodata_9C0, lbl_1_rodata_9E8, lbl_1_rodata_A18, lbl_1_rodata_A50 };
const s32 *lbl_1_data_114[8] = { lbl_1_rodata_A90, lbl_1_rodata_AB8, lbl_1_rodata_AE8, lbl_1_rodata_B20, lbl_1_rodata_B60, lbl_1_rodata_B88, lbl_1_rodata_BB8, lbl_1_rodata_BF0 };
const s32 *lbl_1_data_134[8] = { lbl_1_rodata_C30, lbl_1_rodata_C58, lbl_1_rodata_C88, lbl_1_rodata_CC0, lbl_1_rodata_D00, lbl_1_rodata_D28, lbl_1_rodata_D58, lbl_1_rodata_D90 };
const s32 *lbl_1_data_154[8] = { lbl_1_rodata_DD0, lbl_1_rodata_DF8, lbl_1_rodata_E28, lbl_1_rodata_E60, lbl_1_rodata_EA0, lbl_1_rodata_EC8, lbl_1_rodata_EF8, lbl_1_rodata_F30 };
const s32 *lbl_1_data_174[8] = { lbl_1_rodata_F70, lbl_1_rodata_F98, lbl_1_rodata_FC8, lbl_1_rodata_1000, lbl_1_rodata_1040, lbl_1_rodata_1068, lbl_1_rodata_1098, lbl_1_rodata_10D0 };
const s32 **lbl_1_data_194[6] = { lbl_1_data_D4, lbl_1_data_F4, lbl_1_data_114, lbl_1_data_134, lbl_1_data_154, lbl_1_data_174 };

void fn_1_8EC8(M754PLAYER *self);
void fn_1_9294(M754PLAYER *self);
void fn_1_95EC(M754PLAYER *self);
void fn_1_8D10(M754PLAYER *self);
void fn_1_C630(M754STAGE *self);
void fn_1_C6A4(void *self);
void fn_1_C5E8(struct M754Stage_s *self);

/* Player state functions: first the idle/main states, then the player update. */
M754PMF lbl_1_data_1AC = { 0, -1, (void *)fn_1_8EC8 };
M754PMF lbl_1_data_1B8 = { 0, -1, (void *)fn_1_9294 };
M754PMF lbl_1_data_1C4 = { 0, -1, (void *)fn_1_95EC };
M754VFUNC lbl_1_data_1D0[4] = { NULL, NULL, (M754VFUNC)fn_1_8D10, NULL };
/* Stage state functions and vtable. */
M754PMF lbl_1_data_1E0 = { 0, -1, (void *)fn_1_C630 };
M754PMF lbl_1_data_1EC = { 0, -1, (void *)fn_1_C6A4 };
M754VFUNC lbl_1_data_1F8[3] = { NULL, NULL, (M754VFUNC)fn_1_C5E8 };
struct M754Stage_s *fn_1_AB8C(struct M754Stage_s *stage, s16 *mdl);

const s16 lbl_1_rodata_330[1] = { 0 };

/* Camera poses (eye/target pairs: 0..3 intro, 6 and 7 end, 8 and 10 shadow). */
const Vec lbl_1_rodata_334[12] = {
    { -267.0f, 1236.0f, 970.0f },
    { -1228.0f, -50.0f, 2156.0f },
    { 1912.0f, 1162.0f, -3487.0f },
    { 951.0f, -125.0f, -2301.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { -1125.0f, 374.0f, 1209.0f },
    { -1125.0f, -125.0f, 3167.0f },
    { -1228.0f, 10000.0f, 2156.0f },
    { 0.0f, 0.0f, 0.0f },
    { 1125.0f, 10000.0f, -2525.0f },
    { 0.0f, 0.0f, 0.0f },
};


const M754VIEWANIM lbl_1_rodata_3C4[2] = {
    {
        { 0.0f, 0.0f, 640.0f, 480.0f },
        { 0.0f, 0.0f, 640.0f, 480.0f },
        { 0.0f, 0.0f, 319.0f, 480.0f },
        { 0.0f, 0.0f, 336.0f, 480.0f },
    },
    {
        { 642.0f, 0.0f, 0.0f, 480.0f },
        { 640.0f, 0.0f, 0.0f, 480.0f },
        { 321.0f, 0.0f, 319.0f, 480.0f },
        { 304.0f, 0.0f, 336.0f, 480.0f },
    },
};

const M754VIEWANIM lbl_1_rodata_444[2] = {
    {
        { 0.0f, 0.0f, 319.0f, 480.0f },
        { 0.0f, 0.0f, 336.0f, 480.0f },
        { 0.0f, 0.0f, 640.0f, 480.0f },
        { 0.0f, 0.0f, 640.0f, 480.0f },
    },
    {
        { 321.0f, 0.0f, 319.0f, 480.0f },
        { 304.0f, 0.0f, 336.0f, 480.0f },
        { 642.0f, 0.0f, 0.0f, 480.0f },
        { 640.0f, 0.0f, 0.0f, 480.0f },
    },
};

const M754VIEWANIM lbl_1_rodata_4C4[2] = {
    {
        { 0.0f, 0.0f, 319.0f, 480.0f },
        { 0.0f, 0.0f, 336.0f, 480.0f },
        { -2.0f, 0.0f, 0.0f, 480.0f },
        { 0.0f, 0.0f, 0.0f, 480.0f },
    },
    {
        { 321.0f, 0.0f, 319.0f, 480.0f },
        { 304.0f, 0.0f, 336.0f, 480.0f },
        { 0.0f, 0.0f, 640.0f, 480.0f },
        { 0.0f, 0.0f, 640.0f, 480.0f },
    },
};

const M754VIEWANIM *lbl_1_data_60[2] = { lbl_1_rodata_444, lbl_1_rodata_4C4 };


#pragma dont_inline reset

static inline void M754PlayerComSet(M754PLAYER *p, u8 isCom)
{
    p->isCom = isCom;
}

static inline void M754PlayerDifSet(M754PLAYER *p, s32 dif)
{
    p->dif = dif;
}

static inline void M754PlayerSideSet(M754PLAYER *p, s32 side)
{
    p->side = side;
}

/* Set up the game: lights, shadow, models, course objects and the two team objects. */
void fn_1_7B0(M754GAME *game)
{
    s16 light;
    Vec shadowPos;
    Vec shadowUp;
    Vec shadowTarget;
    s32 grp;
    s16 mdl;
    s32 i;
    s32 j;
    s32 i1;
    s32 i2;
    s32 i3;
    s32 n;
    s32 k;
    M754LIST *list;
    void *stage;
    M754PLAYER *p;
    s32 r;

    game->bgm = -1;
    game->winner = -1;
    fn_1_3884();
    Hu3DLighInit();
    light = Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, 0.0f, -1.0f, -1.0f, 255, 255, 255);
    Hu3DGLightInfinitytSet(light);
    shadowPos.x = -1228.0f;
    shadowPos.y = 10000.0f;
    shadowPos.z = 2156.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTarget.x = -1228.0f;
    shadowTarget.y = 0.0f;
    shadowTarget.z = 2155.9f;
    Hu3DShadowMultiCreate(8.5f, 7000.0f, 11000.0f, 3);
    Hu3DShadowMultiTPLvlSet(0.5f, 3);
    Hu3DShadowMultiPosSet(&shadowPos, &shadowUp, &shadowTarget, 3);
    Hu3DShadowMultiColSet(0, 0, 0, 3);
    fn_1_10B4(game);
    for (i1 = 0; i1 < 20; i1++) {
        mdl = Hu3DModelLink(game->base.obj->mdlId[15]);
        Hu3DModelAttrSet(mdl, 1);
        game->mdlA[i1] = mdl;
    }
    for (i2 = 0; i2 < 30; i2++) {
        mdl = Hu3DModelLink(game->base.obj->mdlId[16]);
        Hu3DModelAttrSet(mdl, 1);
        game->mdlB[i2] = mdl;
    }
    for (i3 = 0; i3 < 4; i3++) {
        mdl = Hu3DModelLink(game->base.obj->mdlId[17]);
        Hu3DModelAttrSet(mdl, 1);
        game->mdlC[i3] = mdl;
    }
    fn_1_1384(game);
    list = fn_1_3798(sizeof(M754LIST));
    if (list) {
        list = fn_1_6E38(list);
    }
    lbl_1_bss_0.hook = list;
    {
    s16 mdlList[7] = { 0, 0, 0, 0, 0, 0, 0 };
    mdlList[0] = game->base.obj->mdlId[4];
    mdlList[1] = game->base.obj->mdlId[7];
    mdlList[2] = game->base.obj->mdlId[9];
    mdlList[3] = game->base.obj->mdlId[6];
    mdlList[4] = game->base.obj->mdlId[5];
    mdlList[5] = game->base.obj->mdlId[8];
    mdlList[6] = game->base.obj->mdlId[10];
    stage = fn_1_3798(0x11C4);
    if (stage) {
        stage = fn_1_AB8C(stage, mdlList);
    }
    lbl_1_bss_0.stage = stage;
    }
    {
    s32 order[2] = { 0, 1 };
    s32 pick[2];

    n = 2;
    for (k = 0; k < 2; k++, n--) {
        r = frand() % n;
        pick[k] = order[r];
        for (j = r; j < n - 1; j++) {
            order[j] = order[j + 1];
        }
    }
    for (i = 0; i < 4; i++) {
        grp = GwPlayerConf[i].grp;
        if (grp >= 0 && grp < 2 && !lbl_1_bss_0.players[grp]) {
            p = fn_1_3798(sizeof(M754PLAYER));
            if (p) {
                p = fn_1_7B68(p, i, grp);
            }
            lbl_1_bss_0.players[grp] = p;
            if (GwPlayerConf[i].iscom) {
                M754PlayerComSet(lbl_1_bss_0.players[grp], 1);
                M754PlayerDifSet(lbl_1_bss_0.players[grp], GwPlayerConf[i].dif);
                M754PlayerSideSet(lbl_1_bss_0.players[grp], pick[grp]);
            }
        }
    }
    }
    game->unk292 = 1;
}

#pragma dont_inline on
M754PLAYER *fn_1_7B68(M754PLAYER *self, s32 no, s32 grp)
{
    u8 *a; /* embedded members at 0x1C and 0x108 */
    u8 *b;

    fn_1_2B8(&self->base, 0x65, 0, 0);
    self->base.vtbl = lbl_1_data_1D0;
    a = (u8 *)self + 0x1C;
    memset(a + 0x8C, 0, 4);
    b = (u8 *)self + 0x108;
    memset(b + 0x48, 0, 4);
    memset((u8 *)self + 0x1C, 0, 0xEC);
    memset((u8 *)self + 0x108, 0, 0xA8);
    self->no = no;
    self->grp = grp;
    self->padNo = GwPlayerConf[no].padNo;
    self->curMot = 4;
    fn_1_7DA8(self);
    return self;
}
#pragma dont_inline reset

static inline void *M754DtorNop(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_37F8(self);
        }
    }
    return self;
}

void *fn_1_7C50(void *self, s16 del)
{
    if (self) {
        M754DtorNop((char *)self + 0x48, 0); /* destructor of the member at 0x48 (empty body) */
        if (del > 0) {
            fn_1_37F8(self);
        }
    }
    return self;
}

void *fn_1_7CA8(void *self, s16 del)
{
    if (self) {
        M754DtorNop((char *)self + 0x8c, 0); /* destructor of the member at 0x8C (empty body) */
        if (del > 0) {
            fn_1_37F8(self);
        }
    }
    return self;
}

#pragma inline_max_size(64)
M754PLAYER *fn_1_7D00(M754PLAYER *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_1D0;
        Hu3DLLightKill(self->mdl, self->light);
        Hu3DModelKill(self->mdl);
        fn_1_7C50((char *)self + 0x108, 0); /* member destructors */
        fn_1_7CA8((char *)self + 0x1C, 0);
        fn_1_370(&self->base, 0);
        if (del > 0) {
            fn_1_37F8(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

extern void __ptmf_scall(void);
s32 fn_1_C6A8(M754PMF *pmf);
void fn_1_9B84(M754PLAYER *self);
void fn_1_9BDC(M754PLAYER *self);
void fn_1_9D3C(M754PLAYER *self);
void fn_1_9D70(M754PLAYER *self);
void fn_1_A1AC(M754PLAYER *self);
void fn_1_A5CC(M754PLAYER *self);
void fn_1_AAE0(M754PLAYER *self);
s32 fn_1_9B7C(void);

/* Player setup: minigame player, models, light, motions and collision bodies. */
void fn_1_7DA8(M754PLAYER *self)
{
    MGACTOR_PARAM param;
    s32 i;

    param.height = 150.0f;
    param.radius = 50.0f;
    param.param = self->grp;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = (void *)fn_1_9B7C;
    param.correctHook = NULL;
    self->mg = MgPlayerCreate(self->no, &param, 0x10, 1, -0x1F, NULL);
    self->mdl = self->mg->actor->mdlId;
    self->winId = self->mg->charNo;
    MgPlayerVibrateCreate(self->mg);
    Hu3DModelCameraSet(self->mdl, 1 << self->grp);
    MgActorColMaskSet(self->mg->actor, 1 << self->grp);
    self->pos.x = 1125.0f;
    self->pos.y = 0.0f;
    self->pos.z = -2525.0f;
    MgActorPosSet(self->mg->actor, &self->pos);
    self->prevPos.x = self->pos.x;
    self->prevPos.y = self->pos.y;
    self->prevPos.z = self->pos.z;
    Hu3DModelLayerSet(self->mdl, 0);
    Hu3DModelShadowSet(self->mdl);
    Hu3DModelAmbSet(self->mdl, 0.5f, 0.5f, 0.5f);
    self->light = Hu3DLLightCreate(self->mdl, 0.0f, 1000.0f, 100.0f, 0.0f, 0.0f, 1.0f, 0x88, 0x88, 0x88);
    Hu3DLLightInfinitytSet(self->mdl, self->light);
    Hu3DLLightStaticSet(self->mdl, self->light, 1);
    CharEffectLayerSet(4);
    self->bodyA.kind = 1;
    self->bodyA.id = lbl_1_rodata_1110[self->grp];
    self->bodyA.shape = 2;
    self->bodyA.mask = 0;
    self->bodyA.hit = 0;
    self->bodyA.end.x = 50.0f;
    self->bodyA.pos.x = self->pos.x;
    self->bodyA.pos.y = self->pos.y;
    self->bodyA.pos.z = self->pos.z;
    self->bodyAIdx = fn_1_6E74((M754LIST *)lbl_1_bss_0.hook, &self->bodyA);
    for (i = 0; i < 4; i++) {
        self->mot[i] = CharMotionCreate(self->winId, lbl_1_data_C0[i]);
    }
    CharMotionDataClose(self->winId);
    self->isCom = 0;
    self->comCur = self->comPrev = 3;
    self->bodyB.kind = 1;
    self->bodyB.id = lbl_1_rodata_1110[self->grp];
    self->bodyB.shape = 2;
    self->bodyB.mask = 0xFFFFF;
    self->bodyB.hit = 0;
    self->bodyB.end.x = 70.0f;
    self->bodyB.pos.x = self->pos.x;
    self->bodyB.pos.y = self->pos.y;
    self->bodyB.pos.z = self->pos.z;
    self->bodyBIdx = fn_1_6E74((M754LIST *)lbl_1_bss_0.hook, &self->bodyB);
    M754_SETSTATE(self, lbl_1_data_1AC);
}

/* Switch to motion `mot` (unless already playing and not forced). */
void fn_1_8154(M754PLAYER *self, u32 mot, u8 force, u8 once, f32 shift)
{
    if (self->curMot == mot && !force) {
        return;
    }
    CharModelAttrSet(self->winId, 0x40000002);
    CharMotionShiftSet(self->winId, mot, 0.0f, shift, !once ? 0x40000001 : 0);
    self->curMot = mot;
}

void fn_1_841C(M754PLAYER *self);

/* Remember the previous position, read the actor position and follow the floor cell under it. */
void fn_1_820C(M754PLAYER *self)
{
    self->prevPos.x = self->pos.x;
    self->prevPos.y = self->pos.y;
    self->prevPos.z = self->pos.z;
    MgActorPosGet(self->mg->actor, &self->pos);
    self->bodyA.pos.x = self->pos.x;
    self->bodyA.pos.y = self->pos.y;
    self->bodyA.pos.z = self->pos.z;
    fn_1_841C(self);
}

/* Read the pad of this player into the stick/button state. */
void fn_1_827C(M754PLAYER *self)
{
    memset(&self->stk, 0, 0xC);
    self->btnDown = HuPadBtnDown[self->padNo];
    self->btn = HuPadBtn[self->padNo];
    self->stk[0] = HuPadStkX[self->padNo];
    self->stk[1] = HuPadStkY[self->padNo];
}

/* Feed the stick/button state to the minigame player. */
void fn_1_836C(M754PLAYER *self)
{
    MgPlayerPadSet(self->mg, (s8)(s32)self->stk[0], (s8)(s32)self->stk[1],
        self->btnDown | (HuPadBtnDown[self->mg->padNo] & ~0x300), self->btn | (HuPadBtn[self->mg->padNo] & ~0x300));
}

/* Current rotation of stage cell i, wrapped to 0..360. */
static inline f32 M754EntAngleGet(s32 i)
{
    M754STAGE *stage = lbl_1_bss_0.stage;
    f32 ang = stage->data.ent[i].rotY + stage->data.ent[i].rotAdd;

    fn_1_2B80(&ang);
    return ang;
}

/* When standing on a stage cell, turn the player with the cell. */
void fn_1_841C(M754PLAYER *self)
{
    s16 idx = self->mg->actor->colMesh;
    f32 rot;
    f32 diff;
    f32 cur;

    if (idx < 1 || idx >= 21) {
        self->floorIdx = -1;
        return;
    }
    idx--;
    cur = M754EntAngleGet(idx);
    if (idx != self->floorIdx) {
        self->floorIdx = idx;
        self->floorRot = cur;
        return;
    }
    diff = cur - self->floorRot;
    MgActorRotYGet(self->mg->actor, &rot);
    rot += diff;
    fn_1_2B80(&rot);
    MgActorRotYSet(self->mg->actor, rot);
    self->floorIdx = idx;
    self->floorRot = cur;
}

static const Vec M754ShadowUp = { 0.0f, 1.0f, 0.0f };

/* Move the shadow camera along with the player. */
void fn_1_8570(M754PLAYER *self)
{
    Vec d;
    Vec pos;
    Vec target;
    Vec up;
    Vec *pa;
    Vec *pb;

    PSVECSubtract(&self->pos, &self->prevPos, &d);
    d.y = 0.0f;
    {
        Vec dB;
        Vec dA = d;

        pa = &dA;
        dB = d;
        pb = &dB;
    }
    fn_1_4958(pb, pa, self->grp);
    pos = self->shadowPos;
    target = self->shadowTarget;
    up = M754ShadowUp;
    PSVECAdd(&pos, &d, &pos);
    PSVECAdd(&target, &d, &target);
    Hu3DShadowMultiPosSet(&pos, &up, &target, 1 << self->grp);
    self->shadowPos.x = pos.x;
    self->shadowPos.y = pos.y;
    self->shadowPos.z = pos.z;
    self->shadowTarget.x = target.x;
    self->shadowTarget.y = target.y;
    self->shadowTarget.z = target.z;
}

static inline void M754ShadowFollow(M754PLAYER *self)
{
    Vec d;
    Vec pos;
    Vec target;
    Vec up;
    Vec *pb; /* MATCH HACK */
    Vec *pa;

    PSVECSubtract(&self->pos, &self->prevPos, &d);
    d.y = 0.0f;
    {
        Vec dB;
        Vec dA = d;

        pa = &dA;
        dB = d;
        pb = &dB;
    }
    fn_1_4958(pb, pa, self->grp);
    pos = self->shadowPos;
    target = self->shadowTarget;
    up = M754ShadowUp;
    PSVECAdd(&pos, &d, &pos);
    PSVECAdd(&target, &d, &target);
    Hu3DShadowMultiPosSet(&pos, &up, &target, 1 << self->grp);
    self->shadowPos.x = pos.x;
    self->shadowPos.y = pos.y;
    self->shadowPos.z = pos.z;
    self->shadowTarget.x = target.x;
    self->shadowTarget.y = target.y;
    self->shadowTarget.z = target.z;
}

/* Keep the player above the kill height. */
void fn_1_86D0(M754PLAYER *self)
{
    if (self->pos.z < -2030.0f) {
        self->pos.z = -2030.0f;
        MgActorPosSetRaw(self->mg->actor, &self->pos);
    }
}

/* Push the player away from the stage cell its collision body touches (when it is clearly not facing it). */
void fn_1_8730(M754PLAYER *self)
{
    Vec pos;
    Vec cp;
    Vec d;
    Vec n;
    Vec t;
    Vec ent;
    f32 ang;
    f32 a2;
    f32 dist;
    f32 diff;
    s32 i;
    M754STAGE *stage;

    if (self->bodyA.hit & 0xFFFFF) {
        pos = self->pos;
        for (i = 0; i < 20; i++) {
            if (self->bodyA.hit & lbl_1_rodata_1438[i]) {
                break;
            }
        }
        a2 = M754EntAngleGet(i);
        fn_1_2B80(&a2);
        stage = lbl_1_bss_0.stage;
        ent = stage->data.ent[i].pos;
        cp.x = ent.x;
        cp.y = ent.y;
        cp.z = ent.z;
        PSVECSubtract(&pos, &cp, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        PSVECNormalize(&d, &n);
        ang = 57.29578f * atan2f(n.x, n.z);
        fn_1_2B80(&ang);
        diff = ang - a2;
        if (diff > 180.0f) {
            diff -= 360.0f;
        } else if (diff < -180.0f) {
            diff += 360.0f;
        }
        if (!(diff >= -22.0f && diff <= 22.0f)) {
            if (dist > 170.0f) {
                PSVECScale(&n, &t, 250.0f);
                PSVECAdd(&cp, &t, &pos);
                PSVECSubtract(&pos, &self->prevPos, &d);
                dist = PSVECMag(&d);
                if (dist > 5.6f) {
                    PSVECNormalize(&d, &n);
                    PSVECScale(&n, &t, 5.6f);
                    PSVECAdd(&self->prevPos, &t, &pos);
                }
            } else if (dist > 2.0f && dist <= 170.0f) {
                PSVECScale(&n, &t, 2.0f);
                PSVECAdd(&cp, &t, &pos);
                PSVECSubtract(&pos, &self->prevPos, &d);
                dist = PSVECMag(&d);
                if (dist > 5.6f) {
                    PSVECNormalize(&d, &n);
                    PSVECScale(&n, &t, 5.6f);
                    PSVECAdd(&self->prevPos, &t, &pos);
                }
            }
        }
        MgActorPosSetRaw(self->mg->actor, &pos);
        self->pos.x = pos.x;
        self->pos.y = pos.y;
        self->pos.z = pos.z;
    }
}

/* Turn the model towards `target` by `step` degrees; TRUE once it got there. */
u8 fn_1_8B5C(M754PLAYER *self, f32 target, f32 step)
{
    f32 rot = self->rotY;
    f32 diff;
    f32 absd;
    u8 done;

    diff = target - rot;
    absd = fabsf(diff);
    done = 0;
    if (absd > 180.0f) {
        absd = 360.0f - absd;
        if (diff > 0.0f) {
            absd *= -1.0f;
        }
        diff = absd;
    }
    if (diff > 0.0f) {
        diff -= step;
        if (diff < 0.0f) {
            rot = target;
            done = 1;
        } else {
            rot += step;
        }
    } else {
        diff += step;
        if (diff > 0.0f) {
            rot = target;
            done = 1;
        } else {
            rot -= step;
        }
    }
    fn_1_2B80(&rot);
    Hu3DModelRotSet(self->mdl, 0.0f, rot, 0.0f);
    self->rotY = rot;
    return done;
}

/* Player update (vtable slot 2): track the position, then run the state function. */
#pragma cplusplus on
extern "C" void fn_1_8D10(M754PLAYER *self)
{
    fn_1_820C(self);
    if (fn_1_C6A8(&self->state)) {
        M754_RUN(self, self->state);
    }
}
#pragma cplusplus reset

/* Layout variant of the current stage. */
static inline s32 M754StageVariantGet(void)
{
    M754STAGE *stage = lbl_1_bss_0.stage;

    return stage->data.variant;
}

/* Mark player group `grp` as having reached its start spot. */
static inline void M754IntroDoneSet(s32 grp)
{
    M754GAME *game = lbl_1_bss_0.game;

    game->introState |= 1 << grp;
}

/* Intro state: wait, walk to the start spot, then (mode 5) pick the COM plan and go to the main state. */
void fn_1_8EC8(M754PLAYER *self)
{
    s32 frame;
    Vec pos;
    Vec up;
    Vec target;

    frame = MgSeqFrameNoGet();
    MgPlayerPadSet(self->mg, 0, 0, HuPadBtnDown[self->mg->padNo] & ~0x300, HuPadBtn[self->mg->padNo] & ~0x300);
    switch (MgSeqModeGet()) {
        case 2:
            switch (self->phase) {
                case 0:
                    if (frame > 270) {
                        Hu3DCameraPosGet(1 << self->grp, &pos, &up, &target);
                        fn_1_4864(self->grp);
                        MgPlayerComStkOn(self->mg);
                        self->shadowPos.x = 1125.0f;
                        self->shadowPos.y = 10000.0f;
                        self->shadowPos.z = -2525.0f;
                        self->shadowTarget.x = 1125.0f;
                        self->shadowTarget.y = 0.0f;
                        self->shadowTarget.z = -2525.1f;
                        self->phase++;
                    }
                    break;
                case 1: {
                    Vec dest = { 1125.0f, 0.0f, -2000.0f };

                    if (MgActorVecChase(self->mg, &dest, 6.0f, 5.0f) == 1) {
                        MgPlayerComStkOff(self->mg);
                        MgActorRotYSet(self->mg->actor, 0.0f);
                        M754IntroDoneSet(self->grp);
                        self->phase++;
                    }
                    M754ShadowFollow(self);
                    break;
                }
            }
            break;
        case 5:
            if (self->isCom) {
                s32 sideTab[2] = { 0, 4 };
                s32 base = sideTab[self->side];

                self->comTbl = M754StageVariantGet();
                self->comBase = base + (3 - self->dif);
            }
            M754_SETSTATE(self, lbl_1_data_1B8);
            break;
    }
}

/* Main state: COM or pad input, kill height, wall push, shadow camera, feed the minigame player. */
void fn_1_9294(M754PLAYER *self)
{
    if (self->isCom == 1) {
        fn_1_9B84(self);
    } else {
        fn_1_827C(self);
    }
    fn_1_86D0(self);
    fn_1_8730(self);
    M754ShadowFollow(self);
    fn_1_836C(self);
    if (MgSeqModeGet() != 5) {
        self->phase = 0;
        M754_SETSTATE(self, lbl_1_data_1C4);
    }
}

void fn_1_95E8(void) { }

static inline void M754CamStopSet(s32 cam)
{
    lbl_1_bss_28.cam[cam].stopAtZero = 1;
}

static inline s16 M754WinnerGet(void)
{
    M754GAME *game = lbl_1_bss_0.game;

    return game->winner;
}

/* Finish state: walk to the podium, turn to the camera, then play the win or lose motion. */
void fn_1_95EC(M754PLAYER *self)
{
    memset(&self->stk, 0, 0xC);
    fn_1_836C(self);
    switch (MgSeqModeGet()) {
        case 6:
        case 7:
            switch (self->phase) {
                case 0: {
                    if (self->grp == M754WinnerGet()) {
                        MgPlayerComStkOn(self->mg);
                        self->phase++;
                    } else {
                        MgPlayerDespawn(self->mg);
                        fn_1_8154(self, self->mot[1], 1, 0, 4.0f);
                        self->rotY = self->mg->actor->rotY;
                        fn_1_2B80(&self->rotY);
                        self->phase = 0x100;
                    }
                    M754CamStopSet(self->grp);
                    break;
                }
                case 1: {
                    Vec dest = { -1125.0f, 0.0f, 2268.0f };

                    if (MgActorVecChase(self->mg, &dest, 6.0f, 5.0f) == 1) {
                        MgPlayerComStkOff(self->mg);
                        MgActorRotYSet(self->mg->actor, 180.0f);
                        self->phase++;
                    }
                    break;
                }
                case 0x100:
                    if (fn_1_8B5C(self, 180.0f, 3.0f)) {
                        fn_1_8154(self, self->mot[0], 1, 0, 4.0f);
                        self->phase++;
                    }
                    break;
            }
            break;
        case 8:
            if (MgSeqFrameNoGet() == 0) {
                MgPlayerDespawn(self->mg);
                if (self->grp == M754WinnerGet()) {
                    fn_1_8154(self, self->mot[2], 1, 1, 4.0f);
                } else {
                    fn_1_8154(self, self->mot[3], 1, 1, 4.0f);
                }
            }
            break;
    }
}

s32 fn_1_9B7C(void)
{
    return 1;
}

/* Player step: input, movement, collisions, then the input copy. */
void fn_1_9B84(M754PLAYER *self)
{
    fn_1_9D3C(self);
    fn_1_9D70(self);
    fn_1_9BDC(self);
    fn_1_A5CC(self);
    fn_1_A1AC(self);
    fn_1_AAE0(self);
}

/* COM: when idle, take the next cell of the planned path as the new target. */
void fn_1_9BDC(M754PLAYER *self)
{
    s16 sel;

    if (!self->comBusy) {
        sel = lbl_1_data_194[self->comTbl][self->comBase][self->comStep];
        if (sel != -1) {
            Vec tmp = { 0.0f, 0.0f, 0.0f };

            tmp.x = -1125.0f + 750.0f * (sel % 4);
            tmp.z = -1500.0f + 750.0f * (sel / 4);
            self->comTarget.x = tmp.x;
            self->comTarget.y = tmp.y;
            self->comTarget.z = tmp.z;
            self->comPrev = self->comCur;
            self->comCur = sel;
            self->comBusy = 1;
        }
    }
}

void fn_1_9D3C(M754PLAYER *self)
{
    memset(&self->inStk, 0, 0xC);
}

/* COM: tick the timers and advance the path when the target is reached. */
void fn_1_9D70(M754PLAYER *self)
{
    self->bodyB.pos.x = self->pos.x;
    self->bodyB.pos.y = self->pos.y;
    self->bodyB.pos.z = self->pos.z;
    if (self->timerA > 0.0f) {
        if ((self->timerA -= 1.0f / 60.0f) < 0.0f) {
            self->timerA = 0.0f;
        }
    }
    if (self->timerB > 0.0f) {
        if ((self->timerB -= 1.0f / 60.0f) < 0.0f) {
            self->timerB = 0.0f;
        }
    }
    if (self->comBusy) {
        Vec p = self->pos;
        Vec t = self->comTarget;
        Vec d;

        p.y = 0.0f;
        PSVECSubtract(&t, &p, &d);
        if (lbl_1_rodata_740[self->dif] > PSVECMag(&d)) {
            self->comBusy = 0;
            self->comStep++;
            if (self->timerB <= 0.0f) {
                if (lbl_1_rodata_720[self->dif] < frand() % 100) {
                    self->timerB += lbl_1_rodata_730[self->dif] + frandf();
                }
            }
            self->comWaitB = self->comWaitA = 0;
        }
    }
}

/* COM: ease the stick direction (inStk) towards its target angle. */
void fn_1_9F80(M754PLAYER *self)
{
    Vec v = { 0.0f, 0.0f, 0.0f };
    f32 ang;
    f32 target;
    f32 diff;
    f32 absd;
    f32 mag;

    v.x = self->inStk[0];
    v.z = self->inStk[1];
    ang = self->comAng;
    target = 57.29578f * atan2f(v.z, v.x);
    diff = target - ang;
    absd = fabsf(diff);
    mag = PSVECMag(&v);
    if (absd > 180.0f) {
        absd = 360.0f - absd;
        if (diff > 0.0f) {
            absd *= -1.0f;
        }
        diff = absd;
    }
    diff *= 0.2f;
    ang += diff;
    fn_1_2B80(&ang);
    self->comAng = ang;
    self->inStk[0] = mag * cos(3.141592653589793 * ang / 180.0);
    self->inStk[1] = mag * sin(3.141592653589793 * ang / 180.0);
}

/* COM: while heading for the target, turn the direction into stick input relative to the camera. */
void fn_1_A1AC(M754PLAYER *self)
{
    Vec d;
    Vec n;
    f32 a;
    f32 dist;

    if (self->comBusy && !(self->timerA > 0.0f)) {
        PSVECSubtract(&self->comTarget, &self->pos, &d);
        d.y = 0.0f;
        PSVECNormalize(&d, &n);
        a = 57.29578f * atan2f(n.x, n.z);
        dist = PSVECMag(&d);
        a += CRotM[self->grp].y;
        fn_1_2B80(&a);
        d.x = dist * cos(3.141592653589793 * a / 180.0);
        d.z = dist * sin(3.141592653589793 * a / 180.0);
        self->inStk[0] = 5.6f * d.x;
        self->inStk[1] = 5.6f * d.z;
        if (self->timerB > 0.0f) {
            fn_1_2F2C(&self->inStk[0], &self->inStk[1], 33.600002f);
        } else {
            fn_1_2F2C(&self->inStk[0], &self->inStk[1], 56.0f);
        }
        fn_1_9F80(self);
    }
}

/* COM: when the body touches a stage cell, decide whether to keep going, wait or steer around it. */
void fn_1_A5CC(M754PLAYER *self)
{
    Vec p;
    Vec cp;
    Vec d;
    Vec n;
    Vec ent;
    f32 a;
    f32 a1;
    f32 diff;
    f32 dist;
    s32 i;
    M754STAGE *stage;

    if (self->comBusy && !(self->timerA > 0.0f) && (self->bodyB.hit & 0xFFFFF)) {
        for (i = 0; i < 20; i++) {
            if (self->bodyB.hit & lbl_1_rodata_1438[i]) {
                break;
            }
        }
        stage = lbl_1_bss_0.stage;
        ent = stage->data.ent[i].pos;
        cp.x = ent.x;
        cp.y = ent.y;
        cp.z = ent.z;
        PSVECSubtract(&self->comTarget, &cp, &d);
        if ((dist = PSVECMag(&d)) < 10.0f) {
            p.x = self->pos.x;
            p.y = self->pos.y;
            p.z = self->pos.z;
            PSVECSubtract(&p, &cp, &d);
            d.y = 0.0f;
            if (PSVECMag(&d) < 170.0f) {
                return;
            }
        } else {
            p.x = self->pos.x;
            p.y = self->pos.y;
            p.z = self->pos.z;
            PSVECSubtract(&p, &cp, &d);
            d.y = 0.0f;
            if (PSVECMag(&d) > 170.0f) {
                if (!self->comWaitA) {
                    if (self->timerB <= 0.0f) {
                        if ((f32)lbl_1_rodata_720[self->dif] < 100.0f * frandf()) {
                            self->timerB += lbl_1_rodata_730[self->dif] + frandf();
                        }
                    }
                    self->comWaitA = 1;
                }
                return;
            } else {
                p.x = self->comTarget.x;
                p.y = self->comTarget.y;
                p.z = self->comTarget.z;
                PSVECSubtract(&p, &cp, &d);
                d.y = 0.0f;
            }
        }
        PSVECNormalize(&d, &n);
        a = 57.29578f * atan2f(n.x, n.z);
        fn_1_2B80(&a);
        a1 = M754EntAngleGet(i);
        fn_1_2B80(&a1);
        diff = a - a1;
        if (diff > 180.0f) {
            diff -= 360.0f;
        } else if (diff < -180.0f) {
            diff += 360.0f;
        }
        if (!(diff >= -50.0f && diff <= 50.0f)) {
            if (!self->comWaitB) {
                if (self->timerB <= 0.0f) {
                    if ((f32)lbl_1_rodata_720[self->dif] < 100.0f * frandf()) {
                        self->timerB += lbl_1_rodata_730[self->dif] + frandf();
                    }
                }
                self->comWaitB = 1;
            } else {
                self->timerA += 1.0f / 60.0f;
            }
        }
    }
}

/* Copy the raw input into the player's input state. */
void fn_1_AAE0(M754PLAYER *self)
{
    self->stk[0] = self->inStk[0];
    self->stk[1] = self->inStk[1];
    self->btnDown = self->inBtnDown;
    self->btn = self->inBtn;
}

void fn_1_AB04(void)
{
    lbl_1_bss_160 = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_D0);
}

void *fn_1_AB40(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_37F8(self);
        }
    }
    return self;
}


extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);

M754STAGEENT *fn_1_AD18(M754STAGEENT *self);
M754STAGEENT *fn_1_ACC0(M754STAGEENT *self, s16 del);
void fn_1_AE60(M754STAGE *self);

#pragma dont_inline on
M754STAGE *fn_1_AB8C(M754STAGE *self, s16 *mdl)
{
    M754STAGEDATA *data;
    s32 i;

    fn_1_2B8(&self->base, 0x66, 0, 0);
    self->base.vtbl = lbl_1_data_1F8;
    data = &self->data;
    __construct_array(data->ent, fn_1_AD18, fn_1_ACC0, sizeof(M754STAGEENT), 20);
    memset(&self->data, 0, sizeof(M754STAGEDATA));
    for (i = 0; i < 7; i++) {
        self->data.mdl[i] = (s16)mdl[i];
    }
    fn_1_AE60(self);
    return self;
}
#pragma dont_inline reset

/* Stage data destructor. */
M754STAGEDATA *fn_1_AC5C(M754STAGEDATA *self, s16 del)
{
    if (self) {
        __destroy_arr(self->ent, fn_1_ACC0, sizeof(M754STAGEENT), 20);
        if (del > 0) {
            fn_1_37F8(self);
        }
    }
    return self;
}

M754STAGEENT *fn_1_ACC0(M754STAGEENT *self, s16 del)
{
    if (self) {
        M754DtorNop((char *)self + 0x38, 0); /* destructor of the member at 0x38 (empty body) */
        if (del > 0) {
            fn_1_37F8(self);
        }
    }
    return self;
}

M754STAGEENT *fn_1_AD18(M754STAGEENT *self)
{
    memset(&self->body, 0, 4);
    return self;
}

#pragma dont_inline on
M754STAGE *fn_1_AD54(M754STAGE *self, s16 del)
{
    s32 i;
    s32 j;
    s32 k;

    if (self) {
        self->base.vtbl = lbl_1_data_1F8;
        for (i = 0; i < 20; i++) {
            Hu3DModelKill(self->data.ent[i].mdl);
        }
        for (j = 0; j < 33; j++) {
            Hu3DModelKill(self->data.pieceA[j].mdl);
        }
        for (k = 0; k < 16; k++) {
            Hu3DModelKill(self->data.pieceB[k].mdl);
        }
        if (&self->data) {
            __destroy_arr(self->data.ent, fn_1_ACC0, sizeof(M754STAGEENT), 20);
        }
        fn_1_370(&self->base, 0);
        if (del > 0) {
            fn_1_37F8(self);
        }
    }
    return self;
}
#pragma dont_inline reset

/* Cell rotation per stage variant (6 rows of 20). */
const f32 lbl_1_rodata_1258[6][20] = {
    { 90.0f, 0.0f, 0.0f, 270.0f, 90.0f, 0.0f, 90.0f, 270.0f, 180.0f, 90.0f, 90.0f, 90.0f, 90.0f, 180.0f, 180.0f, 270.0f, 90.0f, 180.0f, 90.0f, 270.0f },
    { 90.0f, 0.0f, 0.0f, 270.0f, 180.0f, 270.0f, 0.0f, 270.0f, 90.0f, 90.0f, 0.0f, 270.0f, 0.0f, 270.0f, 180.0f, 0.0f, 90.0f, 0.0f, 180.0f, 270.0f },
    { 90.0f, 0.0f, 0.0f, 270.0f, 90.0f, 270.0f, 0.0f, 270.0f, 90.0f, 180.0f, 0.0f, 270.0f, 90.0f, 90.0f, 270.0f, 270.0f, 90.0f, 270.0f, 180.0f, 180.0f },
    { 90.0f, 270.0f, 0.0f, 270.0f, 90.0f, 0.0f, 0.0f, 270.0f, 270.0f, 270.0f, 270.0f, 0.0f, 90.0f, 270.0f, 180.0f, 270.0f, 90.0f, 180.0f, 180.0f, 270.0f },
    { 90.0f, 0.0f, 180.0f, 270.0f, 180.0f, 0.0f, 90.0f, 180.0f, 90.0f, 180.0f, 270.0f, 270.0f, 90.0f, 180.0f, 90.0f, 0.0f, 90.0f, 180.0f, 180.0f, 270.0f },
    { 0.0f, 0.0f, 90.0f, 270.0f, 90.0f, 90.0f, 270.0f, 270.0f, 90.0f, 180.0f, 0.0f, 270.0f, 90.0f, 180.0f, 90.0f, 270.0f, 90.0f, 180.0f, 180.0f, 270.0f },
};


/* Cell model kind for each board cell (row major, 4 columns by 5 rows). */
const s32 lbl_1_rodata_1208[20] = { 1, 2, 1, 2, 1, 1, 2, 1, 2, 1, 1, 2, 1, 2, 1, 1, 2, 1, 2, 1 };

static s16 M754ColMdl(s32 idx)
{
    M754GAME *game = lbl_1_bss_0.game;

    return game->colMdl[idx];
}

void fn_1_B510(M754STAGE *self, s32 type, s32 x, s32 z);
void fn_1_B9FC(M754STAGE *self, s32 idx, s32 idx2, f32 x, f32 z, f32 rotY);

/* Stage init: pick the variant, place the 20 cells and the decoration, then the border posts and the four corner models. */
void fn_1_AE60(M754STAGE *self)
{
    s32 cntA; // MATCH HACK
    s32 cntB;
    s32 cntC;
    s32 n;
    s32 m;
    s32 cntD;
    s32 cntE;
    s32 z;
    s32 x;
    s32 row;
    s32 col;
    s32 i;

    self->data.variant = (u32)frand() % 6;
    cntA = 0;
    cntB = 0;
    cntC = 0;
    n = 0;
    m = 0;
    cntD = 0;
    cntE = 0;
    for (z = 0; z < 5; z++) {
        for (x = 0; x < 4; x++) {
            fn_1_B510(self, lbl_1_rodata_1208[z * 4 + x], x, z);
            if (x > 0) {
                fn_1_B9FC(self, n++, m++, -1500.0f + 750.0f * x, -1500.0f + 750.0f * z, 180.0f);
            }
            if (z > 0) {
                fn_1_B9FC(self, n++, m++, -1125.0f + 750.0f * x, -1875.0f + 750.0f * z, 90.0f);
            }
            if (z == 0 && x == 3) {
                fn_1_B9FC(self, n++, m++, -1125.0f + 750.0f * x, -1875.0f + 750.0f * z, 90.0f);
            }
            if (z == 4 && x == 0) {
                fn_1_B9FC(self, n++, m++, -1125.0f + 750.0f * x, -1875.0f + 750.0f * (z + 1), 90.0f);
            }
        }
    }
    for (row = 0; row <= 5; row++) {
        for (col = 0; col <= 4; col++) {
            s32 idx;
            s32 colId = row * 5 + 21 + col;
            s32 mdl;
            Vec pos;

            mdl = M754ColMdl(colId);
            pos.x = -1500.0f + 750.0f * col;
            pos.y = 0.0f;
            pos.z = -1875.0f + 750.0f * row;
            MgActorColMapMaskSet(colId, 3);
            Hu3DModelPosSetV(mdl, &pos);
            Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
            idx = col + row * 5;
            self->data.post[idx].mdl = mdl;
            self->data.post[idx].colId = colId;
            M754VecCopy(&self->data.post[idx].pos, &pos);
        }
    }
    {
        Vec cornerPos[4] = { { -1500.0f, 0.0f, -1575.0f }, { -1200.0f, 0.0f, 0.0f }, { 1500.0f, 0.0f, 1575.0f }, { 1200.0f, 0.0f, 0.0f } };
        f32 cornerRot[4] = { 0.0f, 90.0f, 180.0f, 270.0f };
    for (i = 0; i < 4; i++) {
        s32 colId = i + 51;
        s32 mdl = M754ColMdl(colId);

        MgActorColMapMaskSet(colId, 3);
        Hu3DModelPosSetV(mdl, &cornerPos[i]);
        Hu3DModelRotSet(mdl, 0.0f, cornerRot[i], 0.0f);
    }
    }
    M754_SETSTATE(self, lbl_1_data_1E0);
}

/* Place cell (x, z) of the 4 by 5 grid: link its models, set up the collision model and register it. */
void fn_1_B510(M754STAGE *self, s32 type, s32 x, s32 z)
{
    s32 idx = x + z * 4;

    if (idx < 20) {
        s16 order[3] = { 0, 1, 2 };
        Vec pos = { 0.0f, 0.0f, 0.0f };
        f32 rotY;
        s16 mdl;
        s16 colId;

        pos.x = -1125.0f + 750.0f * x;
        pos.z = -1500.0f + 750.0f * z;
        mdl = Hu3DModelLink(self->data.mdl[order[type]]);
        rotY = lbl_1_rodata_1258[self->data.variant][idx];
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelLayerSet(mdl, 2);
        Hu3DModelPosSetV(mdl, &pos);
        Hu3DModelRotSet(mdl, 0.0f, rotY, 0.0f);
        Hu3DModelCameraSet(mdl, 3);
        self->data.ent[idx].type = type;
        self->data.ent[idx].mdl = mdl;
        mdl = Hu3DModelLink(self->data.mdl[order[type] + 4]);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelLayerSet(mdl, 2);
        Hu3DModelPosSetV(mdl, &pos);
        Hu3DModelRotSet(mdl, 0.0f, rotY, 0.0f);
        Hu3DModelCameraSet(mdl, 3);
        self->data.ent[idx].mdl2 = mdl;
        colId = idx + 1;
        mdl = M754ColMdl(colId);
        MgActorColMapMaskSet(colId, 3);
        Hu3DModelPosSetV(mdl, &pos);
        Hu3DModelRotSet(mdl, 0.0f, rotY, 0.0f);
        Hu3DModelCameraSet(mdl, 3);
        self->data.ent[idx].colMdl = mdl;
        self->data.ent[idx].colId = colId;
        M754VecCopy(&self->data.ent[idx].pos, &pos);
        self->data.ent[idx].rotY = rotY;
        {
            f32 spinTab[3] = { 0.0f, 3.0f, 3.0f };
            f32 spin;

            if ((frand() & 1) == 0) {
                spin = -spinTab[type];
            } else {
                spin = spinTab[type];
            }
            self->data.ent[idx].spin = spin;
        }
        {
            f32 f34Tab[3] = { 0.0f, 0.5f, 0.5f };

            self->data.ent[idx].timerInit = f34Tab[type];
        }
        self->data.ent[idx].state = (type == 1) ? 0 : 100;
        self->data.ent[idx].body.kind = 1;
        self->data.ent[idx].body.id = lbl_1_rodata_1438[idx];
        self->data.ent[idx].body.shape = 2;
        self->data.ent[idx].body.mask = 0x300000;
        self->data.ent[idx].body.hit = 0;
        self->data.ent[idx].body.end.x = 200.0f;
        M754VecCopy(&self->data.ent[idx].body.pos, &pos);
        self->data.ent[idx].listIdx = fn_1_6E74((M754LIST *)lbl_1_bss_0.hook, (void *)&self->data.ent[idx].body);
    }
}

/* Place piece `idx` of the first decoration group. */
void fn_1_B9FC(M754STAGE *self, s32 idx, s32 idx2, f32 x, f32 z, f32 rotY)
{
    if (idx < 33) {
        Vec pos = { 0.0f, 0.0f, 0.0f };
        s16 mdl;

        pos.x = x;
        pos.z = z;
        mdl = Hu3DModelLink(self->data.mdl[0]);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelLayerSet(mdl, 2);
        Hu3DModelPosSetV(mdl, &pos);
        Hu3DModelRotSet(mdl, 0.0f, rotY, 0.0f);
        Hu3DModelCameraSet(mdl, 3);
        self->data.pieceA[idx].mdl = mdl;
        mdl = Hu3DModelLink(self->data.mdl[4]);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelLayerSet(mdl, 2);
        Hu3DModelPosSetV(mdl, &pos);
        Hu3DModelRotSet(mdl, 0.0f, rotY, 0.0f);
        Hu3DModelCameraSet(mdl, 3);
        self->data.pieceA[idx].mdl2 = mdl;
        M754VecCopy(&self->data.pieceA[idx].pos, &pos);
        self->data.pieceA[idx].rotY = rotY;
    }
}

/* Place piece `idx` of the second decoration group. */
void fn_1_BBC8(M754STAGE *self, s32 idx, f32 x, f32 z, f32 rotY)
{
    s16 mdl;

    if (idx < 33) {
        mdl = Hu3DModelLink(self->data.mdl[3]);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelLayerSet(mdl, 2);
        {
            Vec pos = { 0.0f, 0.0f, 0.0f };

            pos.x = x;
            pos.z = z;
            Hu3DModelPosSetV(mdl, &pos);
            Hu3DModelRotSet(mdl, 0.0f, rotY, 0.0f);
            Hu3DModelCameraSet(mdl, 3);
            self->data.pieceB[idx].mdl = mdl;
            M754VecCopy(&self->data.pieceB[idx].pos, &pos);
            self->data.pieceB[idx].rotY = rotY;
        }
    }
}

/* Stage per-frame update: swing and spin the 20 board cells, and enable the models and collision of the cells and
 * posts near the two players. */
void fn_1_BD18(M754STAGE *self)
{
    Vec playerPos[2];
    Vec diff;
    f32 ang;
    f32 dist;
    s32 i;
    s32 j;
    u32 camMask;
    u32 hitMask;
    s32 k;
    s32 idx;

    for (k = 0; k < 2; k++) {
        M754PLAYER *player = lbl_1_bss_0.players[k];
        Vec p = player->pos;

        playerPos[k].x = p.x;
        playerPos[k].y = p.y;
        playerPos[k].z = p.z;
    }
    self->data.sfxPlayed = 0;
    for (i = 0; i < 20; i++) {
        switch (self->data.ent[i].state) {
            case 0:
                ang = self->data.ent[i].rotAdd + self->data.ent[i].spin;
                if (ang >= 90.0f) {
                    ang = 90.0f;
                    self->data.ent[i].timer = self->data.ent[i].timerInit;
                    self->data.ent[i].prevState = self->data.ent[i].state;
                    self->data.ent[i].state = 10;
                } else if (ang <= -90.0f) {
                    ang = -90.0f;
                    self->data.ent[i].timer = self->data.ent[i].timerInit;
                    self->data.ent[i].prevState = self->data.ent[i].state;
                    self->data.ent[i].state = 10;
                }
                self->data.ent[i].rotAdd = ang;
                break;
            case 1:
                ang = self->data.ent[i].rotAdd + self->data.ent[i].spin;
                if ((self->data.ent[i].spin < 0.0f && ang <= 0.0f) || (self->data.ent[i].spin > 0.0f && ang >= 0.0f)) {
                    ang = 0.0f;
                    self->data.ent[i].timer = self->data.ent[i].timerInit;
                    self->data.ent[i].prevState = self->data.ent[i].state;
                    self->data.ent[i].state = 10;
                }
                self->data.ent[i].rotAdd = ang;
                break;
            case 10:
                if ((self->data.ent[i].timer -= 1.0f / 60.0f) < 0.0f) {
                    if (self->data.ent[i].prevState == 0) {
                        self->data.ent[i].spin *= -1.0f;
                    }
                    self->data.ent[i].state = self->data.ent[i].prevState ^ 1;
                    if (self->data.sfxPlayed == 0) {
                        HuAudFXPlay(0x69A);
                        self->data.sfxPlayed = 1;
                    }
                }
                break;
            case 100:
                ang = self->data.ent[i].rotAdd + self->data.ent[i].spin;
                if (ang <= -360.0f) {
                    ang += 360.0f;
                } else if (ang >= 360.0f) {
                    ang -= 360.0f;
                }
                idx = (s32)ang / 90;
                if (idx != self->data.ent[i].angIdx) {
                    ang = 90.0f * idx;
                    self->data.ent[i].timer = self->data.ent[i].timerInit;
                    self->data.ent[i].prevState = self->data.ent[i].state;
                    self->data.ent[i].state = 110;
                }
                self->data.ent[i].rotAdd = ang;
                self->data.ent[i].angIdx = idx;
                break;
            case 110:
                if ((self->data.ent[i].timer -= 1.0f / 60.0f) < 0.0f) {
                    self->data.ent[i].state = 100;
                    if (self->data.sfxPlayed == 0) {
                        HuAudFXPlay(0x679);
                        self->data.sfxPlayed = 1;
                    }
                }
                break;
        }
        ang = self->data.ent[i].rotY + self->data.ent[i].rotAdd;
        fn_1_2B80(&ang);
        Hu3DModelRotSet(self->data.ent[i].mdl, 0.0f, ang, 0.0f);
        Hu3DModelRotSet(self->data.ent[i].mdl2, 0.0f, ang, 0.0f);
        Hu3DModelRotSet(self->data.ent[i].colMdl, 0.0f, ang, 0.0f);
        camMask = hitMask = 0;
        for (j = 0; j < 2; j++) {
            dist = fabsf(playerPos[j].x - self->data.ent[i].pos.x);
            if (dist < 2625.0f) {
                camMask |= 1 << j;
            }
            PSVECSubtract(&playerPos[j], &self->data.ent[i].pos, &diff);
            if (PSVECMag(&diff) < 375.0f) {
                hitMask |= 1 << j;
            }
        }
        Hu3DModelCameraSet(self->data.ent[i].mdl, (u16)camMask);
        Hu3DModelCameraSet(self->data.ent[i].mdl2, (u16)camMask);
        MgActorColMapMaskSet(self->data.ent[i].colId, hitMask);
    }
    for (i = 0; i < 33; i++) {
        camMask = 0;
        for (j = 0; j < 2; j++) {
            dist = fabsf(playerPos[j].x - self->data.pieceA[i].pos.x);
            if (dist < 2625.0f) {
                camMask |= 1 << j;
            }
        }
        Hu3DModelCameraSet(self->data.pieceA[i].mdl, (u16)camMask);
        Hu3DModelCameraSet(self->data.pieceA[i].mdl2, (u16)camMask);
    }
    for (i = 0; i < 30; i++) {
        hitMask = 0;
        for (j = 0; j < 2; j++) {
            PSVECSubtract(&playerPos[j], &self->data.post[i].pos, &diff);
            if (PSVECMag(&diff) < 562.5f) {
                hitMask |= 1 << j;
            }
        }
        MgActorColMapMaskSet(self->data.post[i].colId, hitMask);
    }
}

s32 fn_1_C6A8(M754PMF *pmf);
void __ptmf_scall(void);

/* Stage update: run the state function when one is set. */
#pragma cplusplus on
extern "C" void fn_1_C5E8(M754STAGE *self)
{
    if (fn_1_C6A8(&self->state)) {
        M754_RUN(self, self->state);
    }
}
#pragma cplusplus reset

/* Stage state: run the stage logic, go idle when the mode reaches 6. */
void fn_1_C630(M754STAGE *stage)
{
    fn_1_BD18(stage);
    if (MgSeqModeGet() == 6) {
        M754_SETSTATE(stage, lbl_1_data_1EC);
    }
}

void fn_1_C6A4(void *self) { }

/* Runtime ptmf helpers (__ptmf_test / __ptmf_cmpr). */
asm s32 fn_1_C6A8(M754PMF *pmf)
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

/* C equivalent: return !(a->adj == b->adj && a->vtIdx == b->vtIdx && a->fn == b->fn). */
asm s32 fn_1_C6D8(M754PMF *a, M754PMF *b)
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

/* Member call thunks. */
asm void fn_1_C714(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_C740
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_C740:
    mtctr r12
    bctr
}

asm void fn_1_C748(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_C774
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_C774:
    mtctr r12
    bctr
}

asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_C79C
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_C79C:
    mtctr r12
    bctr
}

asm void fn_1_C7A4(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_C7C4
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_C7C4:
    mtctr r12
    bctr
}

/* Binds a ptmf to an object adjustment. */
M754PMF *fn_1_C7CC(s32 adj, M754PMF *src, M754PMF *dst)
{
    dst->adj = src->adj + adj;
    dst->vtIdx = src->vtIdx;
    dst->fn = src->fn;
    return dst;
}
