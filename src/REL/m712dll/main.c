#include "dolphin.h"
#include "game/frand.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"

/* m712: "Sequence Manager Example" derived minigame. Written in C++ originally: classes with a vtable pointer at +4.
 * The game object, 4 player objects and 4 extra objects are heap-allocated and driven through omObj callbacks. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

typedef void (*M712VFUNC)(void *self);

/* Base object (C++ class with a vtable). */
typedef struct M712Base_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ M712VFUNC *vtbl; /* [2] = update */
    /* 0x08 */ s16 prio;
    /* 0x0A */ u16 mdlcnt;
    /* 0x0C */ u16 mtncnt;
} M712BASE; /* size 0x10 */

/* Game manager object (bss_24). */
typedef struct M712Game_s {
    /* 0x00 */ M712BASE base;
    /* 0x10 */ s16 bgm;
    /* 0x14 */ s32 fxId;
    /* 0x18 */ u8 multi; /* 4 timers instead of a single record timer */
    /* 0x19 */ u8 done[4];
    /* 0x1E */ s16 winner;
    /* 0x20 */ s32 record;
    /* 0x24 */ u8 newRecord;
    /* 0x25 */ u8 timerStarted;
    /* 0x28 */ s32 state;
    /* 0x2C */ u8 unk2C[0x38 - 0x2C];
    /* 0x38 */ u8 running;
    /* 0x39 */ u8 ready;
    /* 0x3C */ f32 scroll[2];
    /* 0x44 */ f32 spawnTimer;
    /* 0x48 */ u8 unk48[0x54 - 0x48];
} M712GAME; /* size 0x54 */

/* Pointer to member function record (CodeWarrior C++ ABI): this-adjust, vtable index (-1 = direct), function. */
typedef struct M712PMF_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vtIdx;
    /* 0x08 */ void *fn;
} M712PMF;

/* Per-player controller object (bss_28[]), size 0x74. `state` is a member function called every update. */
typedef struct M712Player_s {
    /* 0x00 */ M712BASE base;
    /* 0x10 */ M712PMF state; /* current state function */
    /* 0x1C */ s16 no;
    /* 0x1E */ s16 count; /* number of present players up to this one */
    /* 0x20 */ s16 padNo;
    /* 0x22 */ s16 charNo; /* also the value reported to MgSeqWinSet */
    /* 0x24 */ s16 mdl;
    /* 0x26 */ s16 mdl2;
    /* 0x28 */ s16 mot[9];
    /* 0x3A */ s16 curMot;
    /* 0x3C */ s16 light;
    /* 0x3E */ u16 flags; /* 0x100: hit */
    /* 0x40 */ s16 hitCount;
    /* 0x42 */ u8 unk42[2];
    /* 0x44 */ Vec pos;
    /* 0x50 */ u8 unk50[0x54 - 0x50];
    /* 0x54 */ s16 step;
    /* 0x56 */ s16 step2;
    /* 0x58 */ s16 timer;
    /* 0x5A */ s16 act;
    /* 0x5C */ u8 isCom;
    /* 0x5D */ u8 unk5D;
    /* 0x5E */ s16 dif;
    /* 0x60 */ u8 comBtn;
    /* 0x61 */ u8 unk61[3];
    /* 0x64 */ f32 comParam; /* seconds until the next COM press */
    /* 0x68 */ s16 comCount; /* presses in the current burst */
    /* 0x6A */ u8 unk6A[2];
    /* 0x6C */ f32 comTimer;
    /* 0x70 */ u8 unk70[4];
} M712PLAYER;

/* One falling model of an extra object: motion data plus a state function. */
typedef struct M712Slot_s {
    /* 0x00 */ s16 mode; /* 0 idle, 1 settling, 2 falling, 3 gone */
    /* 0x02 */ u8 unk02[2];
    /* 0x04 */ Vec pos;
    /* 0x10 */ f32 wobble; /* x offset from the sway */
    /* 0x14 */ f32 limit; /* resting height */
    /* 0x18 */ Vec vel;
    /* 0x24 */ Vec rot;
    /* 0x30 */ f32 t;
    /* 0x34 */ M712PMF pmf;
} M712SLOT; /* size 0x40 */

/* Extra object (bss_38[]), size 0x3BC. One per player: the visible hazard/effect models. */
typedef struct M712Obj_s {
    /* 0x00 */ M712BASE base;
    /* 0x10 */ M712PMF state; /* intro/outro state function */
    /* 0x1C */ s16 mdlIn[6];
    /* 0x28 */ s16 mdlA[13];
    /* 0x42 */ s16 mdlB[3];
    /* 0x48 */ s16 mdlC[8];
    /* 0x58 */ s16 no;
    /* 0x5A */ u8 unk5A[2];
    /* 0x5C */ Vec pos;
    /* 0x68 */ f32 yOff; /* height offset while sliding in */
    /* 0x6C */ s16 life; /* <= 0: knocked out */
    /* 0x6E */ s16 step;
    /* 0x70 */ u8 swayDir;
    /* 0x71 */ u8 unk71[3];
    /* 0x74 */ f32 sway; /* sway angle in degrees */
    /* 0x78 */ M712SLOT slots[13];
    /* 0x3B8 */ s16 hitIdx; /* next hit marker model */
    /* 0x3BA */ u8 unk3BA[2];
} M712OBJ;

/* Module work (bss_0). */
typedef struct M712Work_s {
    /* 0x00 */ OMOBJMAN *man;
    /* 0x04 */ MGTIMER *timer;
    /* 0x08 */ MGTIMER *recTimer; /* single player record timer */
    /* 0x0C */ MGTIMER *timers[4]; /* multi mode timers */
    /* 0x1C */ s16 boxes[4];
    /* 0x24 */ M712GAME *game;
    /* 0x28 */ M712PLAYER *players[4];
    /* 0x38 */ M712OBJ *objs[4];
} M712WORK; /* size 0x48 */

void fn_1_608(OMOBJ *obj);
M712GAME *fn_1_734(M712GAME *game, s16 del);
void fn_1_8C68(void);
void fn_1_8FA4(M712OBJ *self);
void fn_1_8B14(M712OBJ *self, s32 idx);
void fn_1_8894(M712OBJ *self, s32 idx);
void fn_1_921C(M712OBJ *self);
void fn_1_9290(M712OBJ *self);
void fn_1_9438(void);
void fn_1_8CE4(M712OBJ *obj);
void fn_1_6BCC(M712PLAYER *player);
void fn_1_6FF0(M712PLAYER *player);
void fn_1_751C(M712PLAYER *player);
void fn_1_6B84(M712PLAYER *player);
void fn_1_1E4(s16 mode, s16 frame);
void fn_1_204(s16 mode, s16 frame);
void fn_1_208(s16 mode, s16 frame);
void fn_1_20C(s16 mode, s16 frame);
void fn_1_210(s16 mode, s16 frame);
void fn_1_214(s16 mode, s16 frame);
void fn_1_218(s16 mode, s16 frame);
void fn_1_21C(s16 mode, s16 frame);
void fn_1_220(s16 mode, s16 frame);
void fn_1_1214(M712GAME *game);
M712PLAYER *fn_1_62F0(M712PLAYER *player, s16 del);
M712OBJ *fn_1_7EC8(M712OBJ *obj, s16 del);
void fn_1_3D58(void);
void fn_1_39F8(void);
void fn_1_6564(M712PLAYER *player, s16 dif);
void fn_1_16D8(M712GAME *game);
void fn_1_1AC4(M712GAME *game);
void fn_1_1CC8(M712GAME *game);
void fn_1_4BD0(Vec eye, Vec target);
void fn_1_3644(s32 fx, Vec *pos, f32 a, f32 b, s32 c);
void fn_1_20AC(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_7F4(M712GAME *game);
M712PLAYER *__ct__10M712PlayerFss(M712PLAYER *self, s16 no, s16 count);
M712OBJ *__ct__7M712ObjFsPsP3Vec(M712OBJ *self, s16 no, s16 *mdl, Vec *pos);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, 1, fn_1_1E4, fn_1_204, fn_1_208, fn_1_20C, fn_1_210, fn_1_214, fn_1_218, fn_1_21C, fn_1_220 };
char lbl_1_data_28[] = "******* Sequence Manager Example ObjectSetup *********\n";
char lbl_1_data_88[] = "mg712ef-kare";
M712VFUNC lbl_1_data_98[3] = { NULL, NULL, (M712VFUNC)fn_1_1214 };
M712VFUNC lbl_1_data_A4[3] = { NULL, NULL, NULL };
f32 lbl_1_data_B0[2] = { 980.665f, 0.0f };
u32 lbl_1_data_B8[10] = { 0xB00000, 0xAA0087, 0xB00017, 0xB00018, 0xAA0088, 0xB00007, 0xB00006, 0xAA0040, 0xAA0041, 0 };
f32 lbl_1_data_E0 = 980.665f;
M712PMF lbl_1_data_E4 = { 0, -1, (void *)fn_1_6BCC };
M712PMF lbl_1_data_F0 = { 0, -1, (void *)fn_1_6FF0 };
char lbl_1_data_FC[] = "f-itemhook-r";
M712PMF lbl_1_data_10C = { 0, -1, (void *)fn_1_751C };
M712VFUNC lbl_1_data_118[4] = { NULL, NULL, (M712VFUNC)fn_1_6B84, NULL };
f32 lbl_1_data_128 = 980.665f;
M712PMF lbl_1_data_12C = { 0, -1, (void *)fn_1_8C68 };
M712PMF lbl_1_data_138 = { 0, -1, (void *)fn_1_8FA4 };
M712PMF lbl_1_data_144 = { 0, -1, (void *)fn_1_8B14 };
M712PMF lbl_1_data_150 = { 0, -1, (void *)fn_1_8894 };
M712PMF lbl_1_data_15C = { 0, -1, (void *)fn_1_8894 };
M712PMF lbl_1_data_168 = { 0, -1, (void *)fn_1_8C68 };
M712PMF lbl_1_data_174 = { 0, -1, (void *)fn_1_8C68 };
M712PMF lbl_1_data_180 = { 0, -1, (void *)fn_1_921C };
M712PMF lbl_1_data_18C = { 0, -1, (void *)fn_1_9290 };
M712PMF lbl_1_data_198 = { 0, -1, (void *)fn_1_9438 };
M712VFUNC lbl_1_data_1A4[3] = { NULL, NULL, (M712VFUNC)fn_1_8CE4 };

/* Bss, declared in reverse so it is emitted in address order. */
f32 lbl_1_bss_E8;
f32 lbl_1_bss_E0[2];
Vec lbl_1_bss_D4;
Vec lbl_1_bss_C8;
u8 lbl_1_bss_C4;
f32 lbl_1_bss_C0;
Vec lbl_1_bss_B4;
Vec lbl_1_bss_A8;
f32 lbl_1_bss_A4;
f32 lbl_1_bss_A0;
f32 lbl_1_bss_9C;
s32 lbl_1_bss_98;
s16 lbl_1_bss_94;
s16 lbl_1_bss_92;
s16 lbl_1_bss_90;
s16 lbl_1_bss_70[16];
s16 lbl_1_bss_50[16];
f32 lbl_1_bss_48[2];
M712WORK lbl_1_bss_0;

void fn_1_1A0(void);
void fn_1_38C(s16 mode, s16 frame);

void ObjectSetup(void)
{
    M712GAME *game;

    OSReport(lbl_1_data_28);
    memset(&lbl_1_bss_0, 0, sizeof(M712WORK));
    lbl_1_bss_0.man = omInitObjMan(0x100, 0x2000);
    omGameSysInit(lbl_1_bss_0.man);
    fn_1_1A0();
    game = lbl_1_bss_0.game;
    if (!game->multi) {
        lbl_1_bss_0.timer = MgTimerCreate(0);
        MgTimerParamSet(lbl_1_bss_0.timer, 0x708, 0, 0);
        MgTimerPosSet(lbl_1_bss_0.timer, 288.0f, 419.0f);
    }
    MgSeqCreate(&lbl_1_data_0);
    MgSeqModeHookAdd(4, fn_1_38C);
}

void *__nw__FUl(u32 size);
void fn_1_396C(void *ptr);
M712GAME *fn_1_650(M712GAME *game);

void fn_1_1A0(void)
{
    M712GAME *game = __nw__FUl(sizeof(M712GAME));

    if (game) {
        game = fn_1_650(game);
    }
}

void fn_1_1E4(s16 mode, s16 frame)
{
    MgSeqModeNext();
}

void fn_1_204(s16 mode, s16 frame) { }
void fn_1_208(s16 mode, s16 frame) { }
void fn_1_20C(s16 mode, s16 frame) { }
void fn_1_210(s16 mode, s16 frame) { }
void fn_1_214(s16 mode, s16 frame) { }
void fn_1_218(s16 mode, s16 frame) { }
void fn_1_21C(s16 mode, s16 frame) { }

/* Close phase: delete every object, kill the timers and sound. */
void fn_1_220(s16 mode, s16 frame)
{
    M712GAME *game;
    u8 c;
    u8 a;
    u8 b;

    game = lbl_1_bss_0.game;
    a = game->multi;
    b = a;
    c = b;
    {
        s32 i;

        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_0.players[i]) {
                fn_1_62F0(lbl_1_bss_0.players[i], 1);
            }
        }
    }
    {
        s32 i;

        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_0.objs[i]) {
                fn_1_7EC8(lbl_1_bss_0.objs[i], 1);
            }
        }
    }
    fn_1_734(lbl_1_bss_0.game, 1);
    fn_1_3D58();
    if (c == 0) {
        MgTimerKill(lbl_1_bss_0.recTimer);
        if (lbl_1_bss_0.timer) {
            MgTimerKill(lbl_1_bss_0.timer);
        }
    } else {
        s32 i;

        for (i = 0; i < 4; i++) {
            MgTimerKill(lbl_1_bss_0.timers[i]);
        }
    }
    GMesClose();
    HuAudAllStop();
}

/* Mode hook for the end of the START phase: show the timers and score boxes. */
void fn_1_38C(s16 mode, s16 frame)
{
    s32 i;
    s32 frameNo;
    M712GAME *game;

    frameNo = MgSeqFrameNoGet();
    if (frameNo == 0) {
        game = lbl_1_bss_0.game;
        if (!game->multi) {
            MgTimerModeOnSet(lbl_1_bss_0.recTimer, 0);
        } else {
            for (i = 0; i < 4; i++) {
                MgTimerModeOnSet(lbl_1_bss_0.timers[i], 2);
                MgScoreBoxDispSet(lbl_1_bss_0.boxes[i], 1);
            }
        }
    }
}

/* Number of present players among slots 0..max. */
s32 fn_1_44C(s32 max)
{
    s32 count = 0;
    s32 i;

    for (i = 0; i <= max; i++) {
        if (GwPlayerConf[i].grp != 0) {
            count++;
        }
    }
    return count;
}

M712BASE *fn_1_4A4(M712BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt)
{
    s32 i;

    self->vtbl = lbl_1_data_A4;
    self->prio = prio;
    self->mdlcnt = mdlcnt;
    self->mtncnt = mtncnt;
    self->obj = omAddObjEx(lbl_1_bss_0.man, prio, mdlcnt, mtncnt, -1, fn_1_608);
    self->obj->work[0] = (u32)self;
    for (i = 0; i < mdlcnt; i++) {
        self->obj->mdlId[i] = -1;
    }
    return self;
}

M712BASE *fn_1_55C(M712BASE *self, s16 del)
{
    s32 i;

    if (self) {
        self->vtbl = lbl_1_data_A4;
        for (i = 0; i < self->mdlcnt; i++) {
            Hu3DModelKill(self->obj->mdlId[i]);
        }
        if (self->obj) {
            omDelObjEx(lbl_1_bss_0.man, self->obj);
        }
        if (del > 0) {
            fn_1_396C(self);
        }
    }
    return self;
}

/* Object callback shared by all classes: call the virtual update. */
#pragma cplusplus on
/* C++ view of M712BASE: the original class dispatches update() virtually. */
class M712BaseV {
public:
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 vtable */
    virtual void update() = 0;
};

extern "C" void fn_1_608(OMOBJ *obj)
{
    M712BaseV *self = (M712BaseV *)obj->work[0];

    self->update();
}
#pragma cplusplus reset

M712GAME *fn_1_650(M712GAME *game)
{
    fn_1_4A4(&game->base, 0x67, 12, 2);
    game->base.vtbl = lbl_1_data_98;
    memset(&game->bgm, 0, 0x44);
    fn_1_7F4(game);
    lbl_1_bss_0.game = game;
    return game;
}

M712GAME *fn_1_734(M712GAME *game, s16 del)
{
    if (game) {
        game->base.vtbl = lbl_1_data_98;
        fn_1_55C(&game->base, 0);
        if (del > 0) {
            fn_1_396C(game);
        }
    }
    return game;
}

const f32 lbl_1_rodata_F0[8] = { 64.0f, 384.0f, 202.0f, 384.0f, 340.0f, 384.0f, 478.0f, 384.0f };
const f32 lbl_1_rodata_D8[6] = { 0.0f, 350.0f, 0.0f, 500.0f, 30.0f, -200.0f };

/* Number of players up to and including no whose conf field +6 is set. */
static s32 M712PlayerCountGet(s32 no)
{
    s32 count = 0;
    s32 k;

    for (k = 0; k <= no; k++) {
        if (GwPlayerConf[k].grp != 0) {
            count++;
        }
    }
    return count;
}

/* Mark a player as computer controlled. */
static void M712PlayerComSet(M712PLAYER *self)
{
    self->isCom = 1;
}

#pragma cplusplus on
/* C++ views of the player and object classes, for their new-expressions. */
struct M712Player {
    M712PLAYER base;
    M712Player(s16 no, s16 count);
};

struct M712Obj {
    M712OBJ base;
    M712Obj(s16 no, s16 *mdl, Vec *pos);
};

/* new Player(no, count) into the player table. The constructors are the C functions
   __ct__10M712PlayerFss / __ct__7M712ObjFsPsP3Vec below, operator new is __nw__FUl. */
static inline void M712PlayerNew(s32 no, s32 count)
{
    lbl_1_bss_0.players[no] = (M712PLAYER *)new M712Player(no, count);
}

extern "C" {
/* Game setup: timers, lights, models, motions, players and objects. */
void fn_1_7F4(M712GAME *game)
{
    s32 i;
    s32 t;
    s32 k;
    s32 j;
    MGTIMER *timer;
    s32 no;
    s16 box;
    s32 idx;
    s32 n;
    s16 light;
    Vec shadowPos;
    Vec shadowUp;
    Vec shadowTarget;

    game->bgm = -1;
    game->winner = -1;
    game->multi = _CheckFlag(0x30002) != 0;
    game->fxId = -1;
    if (!game->multi) {
        lbl_1_bss_0.recTimer = MgTimerCreate(1);
        game->record = GWMgRecordGet(2);
        MgTimerParamSet(lbl_1_bss_0.recTimer, 0, 0x4650, game->record);
        MgTimerPosSet(lbl_1_bss_0.recTimer, 292.0f, 74.0f);
        MgTimerRecordDispOn(lbl_1_bss_0.recTimer);
    } else {
        for (t = 0; t < 4; t++) {
            timer = MgTimerCreate(2);
            MgTimerPosSet(timer, 22.0f + (17.0f + lbl_1_rodata_F0[t * 2]), 8.0f + (36.0f + lbl_1_rodata_F0[t * 2 + 1]));
            MgTimerParamSet(timer, 0, 0x1518, 0);
            MgScoreBoxDispSet(timer->boxId, 0);
            timer->boxDispF = 0;
            lbl_1_bss_0.timers[t] = timer;
            box = MgScoreBoxCreateChar(0x80, 0x30, GwPlayerConf[t].charNo);
            MgScoreBoxPosSet(box, (s16)lbl_1_rodata_F0[t * 2] + 17, (s16)lbl_1_rodata_F0[t * 2 + 1] + 36);
            MgScoreBoxCharColorSet(box, t);
            MgScoreBoxDispSet(box, 0);
            lbl_1_bss_0.boxes[t] = box;
        }
    }
    fn_1_39F8();
    Hu3DLighInit();
    light = Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, 1.0f, -1.0f, -1.0f, 255, 255, 255);
    Hu3DGLightInfinitytSet(light);
    shadowPos.x = -100.0f;
    shadowPos.y = 8000.0f;
    shadowPos.z = 0.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTarget.x = 0.0f;
    shadowTarget.y = 0.0f;
    shadowTarget.z = -0.1f;
    Hu3DShadowCreate(15.0f, 10.0f, 10000.0f);
    Hu3DShadowTPLvlSet(0.3f);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    Hu3DShadowColSet(16, 16, 16);
    {
        s32 mdlTbl[6] = { 0x5B0000, 0x5B0001, 0x5B0002, 0x5B0003, 0x5B0004, 0x5B0005 };

        for (i = 0; i < 6; i++) {
            k = i;
            game->base.obj->mdlId[k] = Hu3DModelCreate(HuDataSelHeapReadNum(mdlTbl[i], 0x10000000, 2));
            Hu3DModelAttrReset(game->base.obj->mdlId[k], 1);
            Hu3DModelAttrSet(game->base.obj->mdlId[k], 0x40000001);
            Hu3DModelLayerSet(game->base.obj->mdlId[k], 0);
        }
    }
    Hu3DModelShadowMapSet(game->base.obj->mdlId[0]);
    game->scroll[0] = -1.1805556f;
    Hu3DModelPosSet(game->base.obj->mdlId[2], 0.0f, 0.0f, 0.0f);
    game->scroll[1] = -0.6944444f;
    Hu3DModelPosSet(game->base.obj->mdlId[3], 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(game->base.obj->mdlId[4], 0x40000001);
    Hu3DModelAttrSet(game->base.obj->mdlId[4], 0x40000002);
    idx = frand() % 3;
    {
        f32 y = lbl_1_rodata_D8[idx * 2];
        f32 z = lbl_1_rodata_D8[idx * 2 + 1];

        Hu3DModelPosSet(game->base.obj->mdlId[4], 0.0f, y, z);
    }
    Hu3DModelAttrReset(game->base.obj->mdlId[5], 0x40000001);
    Hu3DModelPosSet(game->base.obj->mdlId[5], 0.0f, 0.0f, 350.0f);
    {
        s32 mdlTbl2[6] = { 0x5B0007, 0x5B0008, 0x5B0009, 0x5B000A, 0x5B000C, 0x5B000E };

        for (i = 0; i < 6; i++) {
            k = i + 6;
            game->base.obj->mdlId[k] = Hu3DModelCreate(HuDataSelHeapReadNum(mdlTbl2[i], 0x10000000, 2));
            Hu3DModelAttrSet(game->base.obj->mdlId[k], 1);
        }
    }
    {
        s32 mtnTbl[4] = { 9, 0x5B000B, 10, 0x5B000D };

        for (i = 0; i < 2; i++) {
            k = mtnTbl[i * 2];
            n = i;

            game->base.obj->mtnId[n]
                = Hu3DJointMotion(game->base.obj->mdlId[k], HuDataSelHeapReadNum(mtnTbl[i * 2 + 1], 0x10000000, 2));
            Hu3DMotionSet(game->base.obj->mdlId[k], game->base.obj->mtnId[n]);
        }
    }
    for (j = 0; j < 4; j++) {
        M712PlayerNew(j, M712PlayerCountGet(j));
        if (GwPlayerConf[j].iscom != 0) {
            M712PlayerComSet(lbl_1_bss_0.players[j]);
            fn_1_6564(lbl_1_bss_0.players[j], GwPlayerConf[j].dif);
        }
    }
    {
        f32 objX[4] = { -300.0f, -0.0f, 300.0f, 600.0f };
        s16 objMdl[6] = { 0, 0, 0, 0, 0, 0 };
        Vec objPos;

        objMdl[0] = game->base.obj->mdlId[6];
        objMdl[1] = game->base.obj->mdlId[7];
        objMdl[2] = game->base.obj->mdlId[8];
        objMdl[3] = game->base.obj->mdlId[9];
        objMdl[4] = game->base.obj->mdlId[10];
        objMdl[5] = game->base.obj->mdlId[11];

        for (no = 0; no < 4; no++) {
            objPos.x = objX[no];
            objPos.y = 0.0f;
            objPos.z = 0.0f;
            lbl_1_bss_0.objs[no] = (M712OBJ *)new M712Obj(no, objMdl, &objPos);
        }
    }
    game->running = 1;
}
}
#pragma cplusplus reset

/* Per-winner camera lerp: [0..2] eye from, [3..5] target from, [6..8] eye to, [9..11] target to. */
static const f32 winCamTbl[4][12] = {
    { 0.0f, 360.0f, 1520.0f, 125.0f, 350.0f, 0.0f, -479.0f, 181.0f, 971.0f, -400.0f, 175.0f, 0.0f },
    { 0.0f, 360.0f, 1520.0f, 125.0f, 350.0f, 0.0f, -179.0f, 181.0f, 971.0f, -100.0f, 175.0f, 0.0f },
    { 0.0f, 360.0f, 1520.0f, 125.0f, 350.0f, 0.0f, 120.0f, 181.0f, 971.0f, 200.0f, 175.0f, 0.0f },
    { 0.0f, 360.0f, 1520.0f, 125.0f, 350.0f, 0.0f, 420.0f, 181.0f, 971.0f, 500.0f, 175.0f, 0.0f },
};

/* Game update (vtable slot 2): drives per-phase logic. */
void fn_1_1214(M712GAME *game)
{
    s32 frame;
    s32 score;
    s32 charNo;
    s16 win[4];

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            switch (game->state) {
                case 0:
                    MgSeqModeChangeOff();
                    game->state++;
                    break;
                case 1:
                    if (game->ready == 1) {
                        game->state = 0;
                        MgSeqModeNext();
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_START:
            if (game->bgm == -1 && MgSeqFrameNoGet() == 3) {
                game->bgm = HuAudBGMPlay(0x35);
                game->running = 1;
            }
            break;
        case MGSEQ_MODE_MAIN:
            if (!game->multi) {
                fn_1_1AC4(game);
            } else {
                fn_1_1CC8(game);
            }
            break;
        case MGSEQ_MODE_FINISH: {
            if (game->bgm != -1 && (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10)) {
                HuAudSStreamFadeOut(game->bgm, 1000);
                game->bgm = -1;
            }
            frame = MgSeqFrameNoGet();
            if (frame == 0) {
                if (!game->multi) {
                    s32 i;

                    for (i = 0; i < 4; i++) {
                        if (game->winner == i) {
                            M712PLAYER *p;

                            p = lbl_1_bss_0.players[i];
                            charNo = p->charNo;
                            win[i] = charNo;
                            if (!_CheckFlag(0x10010)) {
                                GwPlayer[i].mgCoinBonus = 10;
                            }
                        } else {
                            win[i] = -1;
                        }
                    }
                    MgSeqWinSet(win[0], win[1], win[2], win[3]);
                    if (lbl_1_bss_0.timer && game->timerStarted != 0 && lbl_1_bss_0.timer->stopF == 0) {
                        lbl_1_bss_0.timer->stopF = 1;
                        lbl_1_bss_0.timer->mode = 1;
                    }
                    MgTimerModeOffSet(lbl_1_bss_0.recTimer);
                } else {
                    s32 j;

                    for (j = 0; j < 4; j++) {
                        score = MgTimerValueGet(lbl_1_bss_0.timers[j]);
                        GwPlayer[j].mgScore = score;
                    }
                }
            }
            break;
        }
        case MGSEQ_MODE_PREWIN: {
            u8 recordShown = 0;
            s32 frame;

            if (game->multi) {
                MgSeqModeNext();
            } else {
                frame = MgSeqFrameNoGet();
                if (game->winner == -1) {
                    if (frame >= 0x78) {
                        MgSeqModeNext();
                    }
                } else if (frame >= 0x1E && frame <= 0x5A) {
                    Vec eye;
                    Vec tgt;
                    Vec eyeOut;
                    Vec eye1;
                    Vec eye0;
                    Vec tgtOut;
                    Vec tgt1;
                    Vec tgt0;
                    Vec *pEye0;
                    Vec *pEye1;
                    Vec *pTgt0;
                    Vec *pTgt1;

                    frame -= 0x1E;
                    eye0 = *(Vec *)&winCamTbl[game->winner][6];
                    pEye0 = &eye0;
                    eye1 = *(Vec *)&winCamTbl[game->winner][0];
                    pEye1 = &eye1;
                    fn_1_20AC(&eyeOut, pEye1, pEye0, frame, 60);
                    eye.x = eyeOut.x;
                    eye.y = eyeOut.y;
                    eye.z = eyeOut.z;
                    tgt0 = *(Vec *)&winCamTbl[game->winner][9];
                    pTgt0 = &tgt0;
                    tgt1 = *(Vec *)&winCamTbl[game->winner][3];
                    pTgt1 = &tgt1;
                    fn_1_20AC(&tgtOut, pTgt1, pTgt0, frame, 60);
                    tgt.x = tgtOut.x;
                    tgt.y = tgtOut.y;
                    tgt.z = tgtOut.z;
                    fn_1_4BD0(eye, tgt);
                    if (frame >= 0x3C) {
                        if (game->newRecord == 1) {
                            recordShown = 1;
                        } else {
                            MgSeqModeNext();
                        }
                    }
                }
                if (recordShown == 1 && game->newRecord == 1) {
                    MgTimerRecordSet(lbl_1_bss_0.recTimer, -1);
                }
            }
            break;
        }
        case MGSEQ_MODE_WINNER:
            if (game->multi) {
                MgSeqModeNext();
            }
            break;
        case 9:
            break;
    }
    fn_1_16D8(game);
    frand();
}

/* Scroll the two background strips; spawn and animate the passing obstacle. */
void fn_1_16D8(M712GAME *game)
{
    s32 i;
    s32 frame;
    Vec pos;
    Vec pos2;
    Vec pos2D;

    for (i = 0; i < 2; i++) {
        s32 k = i + 2;

        Hu3DModelPosGet(game->base.obj->mdlId[k], &pos);
        pos.x += game->scroll[i];
        Hu3DModelPosSetV(game->base.obj->mdlId[k], &pos);
    }
    if (game->running) {
        game->spawnTimer -= 1.0f / 60.0f;
        if (game->spawnTimer < 0.0f) {
            s32 idx;
            f32 y;
            f32 z;

            idx = frand() % 3;
            y = lbl_1_rodata_D8[idx * 2];
            z = lbl_1_rodata_D8[idx * 2 + 1];
            Hu3DModelPosSet(game->base.obj->mdlId[4], 0.0f, y, z);
            Hu3DMotionTimeSet(game->base.obj->mdlId[4], 0.0f);
            Hu3DModelAttrReset(game->base.obj->mdlId[4], 0x40000002);
            Hu3DModelPosSet(game->base.obj->mdlId[5], 0.0f, 0.0f, 350.0f);
            Hu3DMotionTimeSet(game->base.obj->mdlId[5], 0.0f);
            game->spawnTimer = 20.0f + 10.0f * frandf();
            if (frand() % 20 == 0) {
                game->spawnTimer *= 2.0f;
            }
            HuAudFXPlay(0x54F);
        }
        if (Hu3DMotionEndCheck(game->base.obj->mdlId[4])) {
            Hu3DModelAttrSet(game->base.obj->mdlId[4], 0x40000002);
            HuAudFXStop(game->fxId);
            game->fxId = -1;
        }
        if (Hu3DModelMotionAttrGet(game->base.obj->mdlId[4]) != 0x40000002) {
            Hu3DMotionCalc(game->base.obj->mdlId[4]);
            Hu3DModelObjPosGet(game->base.obj->mdlId[4], lbl_1_data_88, &pos2);
            if (game->fxId == -1) {
                Vec p1;
                Vec *pp;

                Hu3D3Dto2D(&pos2, 1, &pos2D);
                if (pos2D.x >= -5.0f) {
                    game->fxId = HuAudFXPlay(0x550);
                    p1 = pos2;
                    pp = &p1;
                    fn_1_3644(game->fxId, pp, 48.0f, 80.0f, 1);
                }
            } else {
                Vec p2;
                Vec *pp;

                p2 = pos2;
                pp = &p2;
                fn_1_3644(game->fxId, pp, 48.0f, 80.0f, 1);
            }
        }
        switch (MgSeqModeGet()) {
            case MGSEQ_MODE_FADEIN:
                frame = MgSeqFrameNoGet();

                switch (frame) {
                    case 0xF1:
                        HuAudFXPlay(0x559);
                        break;
                    case 0x137:
                        HuAudFXPlay(0x55A);
                        break;
                }
                break;
        }
    }
}

/* Single player main phase: wait for the timer, then pick a winner among the knocked out players. */
void fn_1_1AC4(M712GAME *game)
{
    s32 count = 0;
    s32 list[4];
    s32 i;

    for (i = 0; i < 4; i++) {
        M712OBJ *o = lbl_1_bss_0.objs[i];
        s16 life = o->life;
        s16 lf = life;

        if (lf <= 0) {
            list[count++] = i;
        }
    }
    if (MgSeqFrameNoGet() == 0x3F48 && lbl_1_bss_0.timer) {
        MgTimerModeOnSet(lbl_1_bss_0.timer, 1);
        game->timerStarted = 1;
    }
    if (lbl_1_bss_0.timer && MgTimerDoneCheck(lbl_1_bss_0.timer)) {
        game->running = 0;
        MgSeqModeNext();
    }
    if (count > 0) {
        s32 t;

        game->winner = list[frand() % count];
        MgTimerModeOffSet(lbl_1_bss_0.recTimer);
        if (!_CheckFlag(0x10010) && GwPlayerConf[game->winner].iscom == 0) {
            t = MgTimerValueGet(lbl_1_bss_0.recTimer);
            if (t < game->record) {
                game->record = t;
                game->newRecord = 1;
                MgSeqRecordSet(t);
                GWMgRecordSet(2, t);
            }
        }
        game->running = 0;
        for (i = 0; i < 4; i++) {
            M712OBJ *o = lbl_1_bss_0.objs[i];
            s16 life = o->life;
            s16 lf = life;

            if (lf > 0) {
                break;
            }
        }
        (void)(i != 4); // MATCH HACK
        MgSeqModeNext();
    }
}

/* Stop a timer the first time it is told to. */
void M712TimerStop(MGTIMER *timer)
{
    if (timer->stopF == 0) {
        timer->stopF = 1;
        timer->mode = 0;
    }
}

/* Multi player main phase: stop each player's timer when they go down; finish when all are. */
void fn_1_1CC8(M712GAME *game)
{
    s32 count = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (game->done[i]) {
            count++;
        } else {
            M712OBJ *o = lbl_1_bss_0.objs[i];
            s16 a = o->life;
            s16 b = a;

            if (b <= 0) {
                if (((s32 *)lbl_1_bss_0.timers[i])[5] == 0) {
                    ((s32 *)lbl_1_bss_0.timers[i])[5] = 1;
                    ((s32 *)lbl_1_bss_0.timers[i])[0] = 1;
                }
                game->done[i] = 1;
                count++;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (MgTimerDoneCheck(lbl_1_bss_0.timers[i])) {
            count = 4;
            break;
        }
    }
    if (count >= 4) {
        for (i = 0; i < 4; i++) {
            if (!game->done[i]) {
                if (((s32 *)lbl_1_bss_0.timers[i])[5] == 0) {
                    ((s32 *)lbl_1_bss_0.timers[i])[5] = 1;
                    ((s32 *)lbl_1_bss_0.timers[i])[0] = 1;
                }
                game->done[i] = 1;
            }
        }
        game->running = 0;
        MgSeqModeNext();
    }
}

/* Same lerp as fn_1_1E90, kept inlinable for the vector version (fn_1_1E90 itself must stay a call for the player states). */
static f32 lerpInl(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}

#pragma dont_inline on
f32 fn_1_1E90(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}
#pragma dont_inline reset

f32 fn_1_1EF4(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * (((cur + 1) * cur) >> 1) / (((max + 1) * max) >> 1);
}

f32 fn_1_1F70(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * ((cur * (max * 2 - cur + 1)) >> 1) / (((max + 1) * max) >> 1);
}

/* Quadratic bezier through p0, p1, p2 at t. */
f32 fn_1_1FF4(f32 p0, f32 p1, f32 p2, f32 t)
{
    return p2 * (t * t) + (p0 * ((1.0f - t) * (1.0f - t)) + (2.0f * (1.0f - t)) * t * p1);
}

/* Integrate one step of a falling velocity: returns the new position. */
f32 fn_1_2058(f32 pos, f32 *vel)
{
    f32 old = *vel;

    *vel = *vel - lbl_1_bss_48[0];
    old = 0.5f * (old + *vel);
    return pos + old;
}

/* Linear interpolation of two vectors by cur/max. */
void fn_1_20AC(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = lerpInl(a->x, b->x, cur, max);
    v.y = lerpInl(a->y, b->y, cur, max);
    v.z = lerpInl(a->z, b->z, cur, max);
    *out = v;
}

/* Same as fn_1_1EF4 but with the triangular sums as shifts (the products are even), kept inlinable. */
static f32 easeInInl(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * (((cur + 1) * cur) >> 1) / (((max + 1) * max) >> 1);
}

/* Ease-in interpolation of two vectors. */
void fn_1_22C8(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = easeInInl(a->x, b->x, cur, max);
    v.y = easeInInl(a->y, b->y, cur, max);
    v.z = easeInInl(a->z, b->z, cur, max);
    *out = v;
}

/* Same as fn_1_1F70 but with the triangular sums as shifts (the products are even), kept inlinable. */
static f32 easeOutInl(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * ((cur * (max * 2 - cur + 1)) >> 1) / (((max + 1) * max) >> 1);
}

/* Ease-out interpolation of two vectors. */
void fn_1_252C(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = easeOutInl(a->x, b->x, cur, max);
    v.y = easeOutInl(a->y, b->y, cur, max);
    v.z = easeOutInl(a->z, b->z, cur, max);
    *out = v;
}

/* Quadratic bezier of three vectors. */
void fn_1_27A8(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t)
{
    Vec v;

    v.x = fn_1_1FF4(p0->x, p1->x, p2->x, t);
    v.y = fn_1_1FF4(p0->y, p1->y, p2->y, t);
    v.z = fn_1_1FF4(p0->z, p1->z, p2->z, t);
    *out = v;
}

/* Normalize the XZ part of a vector into out (y = 0). */
void fn_1_2A1C(Vec *in, Vec *out)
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
void fn_1_2BCC(f32 *angle)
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
void fn_1_2C6C(Vec *rot)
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

static inline f32 M712VecLen2D(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

f32 fn_1_2E44(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

void fn_1_2F78(f32 *x, f32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M712VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

void fn_1_3120(s32 *x, s32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M712VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

/* Play a sound with its pan derived from the position relative to the camera. */
void fn_1_3370(s32 seId, Vec *pos, s32 vol, f32 minPan, f32 maxPan, s32 cam)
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
    fn_1_2A1C(&dir, &n);
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pan = 127.0f * (1.0f + n.x) / 2.0f;
    if (pan < minPan) {
        pan = minPan;
    } else if (pan > maxPan) {
        pan = maxPan;
    }
    HuAudFXPlayVolPan(seId, vol, (s16)pan);
}

/* Update the pan of a playing sound from its position relative to the camera. */
void fn_1_3644(s32 fxNo, Vec *pos, f32 minPan, f32 maxPan, s32 cam)
{
    f32 dot;
    f32 pan;
    f32 inv;
    f32 mag;
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    dot = dir.x * dir.x + dir.z * dir.z;
    mag = sqrtf(dot);
    if (mag == 0.0f) {
        n.x = 0.0f;
        n.y = 0.0f;
        n.z = 0.0f;
    } else {
        inv = 1.0f / mag;
        n.x = dir.x * inv;
        n.y = 0.0f;
        n.z = dir.z * inv;
    }
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pan = 127.0f * (1.0f + n.x) / 2.0f;
    if (pan < minPan) {
        pan = minPan;
    } else if (pan > maxPan) {
        pan = maxPan;
    }
    HuAudFXPanning(fxNo, (s16)pan);
}

void *__nw__FUl(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void *fn_1_393C(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void fn_1_396C(void *ptr)
{
    HuMemDirectFree(ptr);
}

void fn_1_3994(void *ptr)
{
    HuMemDirectFree(ptr);
}

void fn_1_39BC(void)
{
    lbl_1_bss_48[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_B0[0]);
}

/* Camera object: see fn_1_5008. */
void fn_1_5008(OMOBJ *obj);

void fn_1_39F8(void)
{
    s32 i;
    Vec eye;
    Vec target;

    for (i = 0; i < 16; i++) {
        lbl_1_bss_50[i] = lbl_1_bss_70[i] = -1;
    }
    lbl_1_bss_90 = 0;
    lbl_1_bss_92 = -1;
    lbl_1_bss_94 = 0;
    lbl_1_bss_9C = 0.0f;
    lbl_1_bss_A8.x = lbl_1_bss_A8.y = lbl_1_bss_A8.z = 0.0f;
    lbl_1_bss_B4.x = lbl_1_bss_B4.y = lbl_1_bss_B4.z = 0.0f;
    lbl_1_bss_C0 = 0.0f;
    lbl_1_bss_C4 = 0;
    CRot.x = -20.0f;
    CRot.y = 0.0f;
    CRot.z = 0.0f;
    Center.x = 0.0f;
    Center.y = 150.0f;
    Center.z = 0.0f;
    CZoom = 8000.0f;
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 20.0f, 60000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    omAddObjEx(lbl_1_bss_0.man, 0x7FDA, 0, 0, -1, fn_1_5008);
    eye.x = 0.0f;
    eye.y = 360.0f;
    eye.z = 1520.0f;
    target.x = 125.0f;
    target.y = 350.0f;
    target.z = 0.0f;
    fn_1_4BD0(eye, target);
}

/* Kill all loaded camera motion models. */
void fn_1_3D58(void)
{
    s32 i;

    for (i = 0; i < lbl_1_bss_90; i++) {
        Hu3DModelKill(lbl_1_bss_70[i]);
        lbl_1_bss_50[i] = lbl_1_bss_70[i] = -1;
    }
}

/* Load a camera motion from data number `dataNum`. */
void fn_1_3DE0(s32 dataNum)
{
    if (lbl_1_bss_90 < 16) {
        lbl_1_bss_50[lbl_1_bss_90] = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        lbl_1_bss_70[lbl_1_bss_90] = Hu3DModelCameraCreate(lbl_1_bss_50[lbl_1_bss_90], 1);
        Hu3DCameraMotionOff(lbl_1_bss_70[lbl_1_bss_90]);
        lbl_1_bss_90++;
    }
}

/* Start camera motion `idx`, stopping the current one. */
void fn_1_3ED0(s16 idx)
{
    if (lbl_1_bss_70[idx] != -1) {
        if (lbl_1_bss_92 != -1) {
            Hu3DCameraMotionOff(lbl_1_bss_70[lbl_1_bss_92]);
        }
        Hu3DCameraMotionStart(lbl_1_bss_70[idx], 1);
        lbl_1_bss_92 = idx;
    }
}

void fn_1_3F7C(s16 idx)
{
    if (lbl_1_bss_70[idx] != -1) {
        if (lbl_1_bss_92 != -1) {
            Hu3DCameraMotionOff(lbl_1_bss_70[lbl_1_bss_92]);
        }
        Hu3DCameraMotionOn(lbl_1_bss_70[idx], 1);
        lbl_1_bss_92 = idx;
    }
}

/* Stop the current camera motion. */
void fn_1_4028(void)
{
    if (lbl_1_bss_92 != -1) {
        Hu3DCameraMotionOff(lbl_1_bss_70[lbl_1_bss_92]);
        lbl_1_bss_92 = -1;
    }
}

/* TRUE when no camera motion is running or it has ended. */
u8 fn_1_408C(void)
{
    if (lbl_1_bss_92 == -1) {
        return 1;
    }
    return Hu3DMotionEndCheck(lbl_1_bss_70[lbl_1_bss_92]) != 0;
}

/* Start a camera shake of `frames` frames with amplitude `amp`. */
void fn_1_40F8(s32 frames, f32 amp)
{
    Vec pos;
    Vec target;
    Vec up;

    if (lbl_1_bss_92 == -1) {
        if (lbl_1_bss_94 == 0) {
            Hu3DCameraPosGet(1, &pos, &up, &target);
            lbl_1_bss_C8.x = pos.x;
            lbl_1_bss_C8.y = pos.y;
            lbl_1_bss_C8.z = pos.z;
            lbl_1_bss_D4.x = target.x;
            lbl_1_bss_D4.y = target.y;
            lbl_1_bss_D4.z = target.z;
            lbl_1_bss_A4 = 0.0f;
        }
        lbl_1_bss_94 = 1;
        lbl_1_bss_98 = frames;
        lbl_1_bss_9C = amp;
        lbl_1_bss_A0 = 1.0f / frames;
    }
}

/* Per-frame camera shake update. */
void fn_1_4244(void)
{
    Vec pos;
    Vec target;
    Vec up;
    Vec shake;
    Vec dPos;
    Vec dTarget;

    Hu3DCameraPosGet(1, &pos, &up, &target);
    if (--lbl_1_bss_98 < 0) {
        lbl_1_bss_94 = 0;
        Hu3DCameraPosSetV(1, &lbl_1_bss_C8, &up, &lbl_1_bss_D4);
        return;
    }
    lbl_1_bss_A4 += lbl_1_bss_A0;
    if (lbl_1_bss_A4 > 1.0f) {
        lbl_1_bss_A4 = 1.0f;
    }
    shake.x = -lbl_1_bss_9C + (lbl_1_bss_9C - -lbl_1_bss_9C) * frandf();
    shake.y = -lbl_1_bss_9C + (lbl_1_bss_9C - -lbl_1_bss_9C) * frandf();
    shake.z = 0.0f;
    PSVECScale(&shake, &shake, lbl_1_bss_A4);
    PSVECAdd(&lbl_1_bss_C8, &shake, &lbl_1_bss_A8);
    PSVECAdd(&lbl_1_bss_D4, &shake, &lbl_1_bss_B4);
    PSVECSubtract(&lbl_1_bss_A8, &pos, &dPos);
    PSVECSubtract(&lbl_1_bss_B4, &target, &dTarget);
    PSVECScale(&dPos, &dPos, 0.5f);
    PSVECScale(&dTarget, &dTarget, 0.5f);
    PSVECAdd(&dPos, &pos, &pos);
    PSVECAdd(&dTarget, &target, &target);
    Hu3DCameraPosSetV(1, &pos, &up, &target);
}

/* Hold the camera at its current position (shake mode 2). */
void fn_1_448C(void)
{
    Vec pos;
    Vec target;
    Vec up;

    if (lbl_1_bss_92 == -1) {
        if (lbl_1_bss_94 == 0) {
            Hu3DCameraPosGet(1, &pos, &up, &target);
            lbl_1_bss_C8.x = pos.x;
            lbl_1_bss_C8.y = pos.y;
            lbl_1_bss_C8.z = pos.z;
            lbl_1_bss_D4.x = target.x;
            lbl_1_bss_D4.y = target.y;
            lbl_1_bss_D4.z = target.z;
        }
        lbl_1_bss_94 = 2;
    }
}

void fn_1_47F4(void);
Vec fn_1_4B14(Vec eye, Vec target);

/* MATCH HACK */
static inline void M712InlineArg(int unused)
{
}

/* Component-wise Vec copy. */
static inline void M712VecCopy(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* Wobble the camera around the saved position (shake mode 2 update). */
void fn_1_4554(void)
{
    Vec pos = lbl_1_bss_C8;
    Vec target = lbl_1_bss_D4;
    Vec up;
    Vec tmp;
    f32 s;

    lbl_1_bss_C0 += 0.5f;
    fn_1_2BCC(&lbl_1_bss_C0);
    s = sin(3.141592653589793 * lbl_1_bss_C0 / 180.0);
    pos.y += 100.0f * s;
    pos.x += 50.0f * s;
    M712InlineArg((tmp = fn_1_4B14(pos, target), 0)); // MATCH HACK
    M712VecCopy(&up, &tmp);
    Hu3DCameraPosSetV(1, &pos, &up, &target);
    fn_1_47F4();
    if (lbl_1_bss_C4 == 1) {
        if (lbl_1_bss_C0 == 0.0f || lbl_1_bss_C0 == 180.0f) {
            lbl_1_bss_C4 = 0;
            lbl_1_bss_94 = 0;
        }
    }
}

/* Set the camera to look from eye at target. */
void fn_1_475C(Vec eye, Vec target)
{
    lbl_1_bss_C8.x = eye.x;
    lbl_1_bss_C8.y = eye.y;
    lbl_1_bss_C8.z = eye.z;
    lbl_1_bss_D4.x = target.x;
    lbl_1_bss_D4.y = target.y;
    lbl_1_bss_D4.z = target.z;
    fn_1_47F4();
}

/* Derive the orbit camera globals (Center/CRot/CZoom) from the current camera. */
void fn_1_47F4(void)
{
    Vec pos;
    Vec target;
    Vec up;
    Vec d;

    Hu3DCameraPosGet(1, &pos, &up, &target);
    M712VecCopy(&Center, &target);
    PSVECSubtract(&pos, &target, &d);
    CRot.x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / M_PI);
    CRot.y = 180.0 * (atan2(d.x, d.z) / M_PI);
    CRot.z = 0.0f;
    CZoom = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
}

/* Compute the camera up vector for eye looking at target. */
Vec fn_1_4B14(Vec eye, Vec target)
{
    Vec worldUp = { 0.0f, 1.0f, 0.0f };
    Vec up;
    Vec dir;
    Vec right;

    PSVECSubtract(&target, &eye, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECCrossProduct(&worldUp, &dir, &right);
    PSVECNormalize(&right, &right);
    PSVECCrossProduct(&dir, &right, &up);
    PSVECNormalize(&up, &up);
    return up;
}

/* Look-at camera set: the same as fn_1_475C but also uploads the camera. */
void fn_1_4BD0(Vec eye, Vec target)
{
    Vec up = fn_1_4B14(eye, target);

    Hu3DCameraPosSetV(1, &eye, &up, &target);
    fn_1_47F4();
}

/* Camera object update: orbit camera from Center/CRot/CZoom (mode 0), shake (1) or wobble (2). */
void fn_1_5008(OMOBJ *obj)
{
    Vec pos;
    Vec target;
    Vec up;
    Vec d;
    Vec eye;
    Vec ctr;
    Vec res;
    Vec upBase;
    Vec dir;
    f32 len;
    f32 rx;
    f32 ry;
    f32 rz;

    if (lbl_1_bss_92 != -1) {
        fn_1_47F4();
    }
    if (lbl_1_bss_94 == 0) {
        rx = CRot.x;
        ry = CRot.y;
        rz = CRot.z;
        eye.x = Center.x + CZoom * (sin(M_PI * ry / 180.0) * cos(M_PI * rx / 180.0));
        eye.y = Center.y + CZoom * -sin(M_PI * rx / 180.0);
        eye.z = Center.z + CZoom * (cos(M_PI * ry / 180.0) * cos(M_PI * rx / 180.0));
        ctr.x = Center.x;
        ctr.y = Center.y;
        ctr.z = Center.z;
        upBase.x = sin(M_PI * ry / 180.0) * sin(M_PI * rx / 180.0);
        upBase.y = cos(M_PI * rx / 180.0);
        upBase.z = cos(M_PI * ry / 180.0) * sin(M_PI * rx / 180.0);
        PSVECSubtract(&eye, &ctr, &dir);
        PSVECNormalize(&dir, &dir);
        res.x = upBase.x * (dir.x * dir.x + (1.0f - dir.x * dir.x) * cos(M_PI * rz / 180.0))
            + upBase.y * (dir.x * dir.y * (1.0 - cos(M_PI * rz / 180.0)) - dir.z * sin(M_PI * rz / 180.0))
            + upBase.z * (dir.x * dir.z * (1.0 - cos(M_PI * rz / 180.0)) + dir.y * sin(M_PI * rz / 180.0));
        res.y = upBase.y * (dir.y * dir.y + (1.0f - dir.y * dir.y) * cos(M_PI * rz / 180.0))
            + upBase.x * (dir.x * dir.y * (1.0 - cos(M_PI * rz / 180.0)) + dir.z * sin(M_PI * rz / 180.0))
            + upBase.z * (dir.y * dir.z * (1.0 - cos(M_PI * rz / 180.0)) - dir.x * sin(M_PI * rz / 180.0));
        res.z = upBase.x * (dir.x * dir.z * (1.0 - cos(M_PI * rz / 180.0)) - dir.y * sin(M_PI * rz / 180.0))
            + upBase.y * (dir.y * dir.z * (1.0 - cos(M_PI * rz / 180.0)) + dir.x * sin(M_PI * rz / 180.0))
            + upBase.z * (dir.z * dir.z + (1.0f - dir.z * dir.z) * cos(M_PI * rz / 180.0));
        PSVECNormalize(&res, &res);
        Hu3DCameraPosSetV(1, &eye, &res, &ctr);
    } else if (lbl_1_bss_94 != 0 && lbl_1_bss_92 == -1) {
        switch (lbl_1_bss_94) {
            case 1:
                fn_1_4244();
                break;
            case 2:
                fn_1_4554();
                break;
        }
    }
}

void fn_1_6370(M712PLAYER *self);
void fn_1_6630(M712PLAYER *self, u32 mot, u8 force, u8 once, f32 shift);
void fn_1_8314(M712OBJ *obj);
void fn_1_8754(M712OBJ *obj);
s32 fn_1_9478(M712PMF *pmf);
void __ptmf_scall(void);

#pragma inline_depth(0)
/* Player controller constructor. */
M712PLAYER *__ct__10M712PlayerFss(M712PLAYER *self, s16 no, s16 count)
{
    fn_1_4A4(&self->base, 0x66, 0, 0);
    self->base.vtbl = lbl_1_data_118;
    memset(&self->no, 0, 0x40);
    memset(&self->isCom, 0, 0x18);
    self->no = (s16)no;
    self->count = (s16)count;
    self->padNo = GwPlayerConf[no].padNo;
    self->curMot = 9;
    fn_1_6370(self);
    return self;
}

/* Player controller destructor. */
M712PLAYER *fn_1_62F0(M712PLAYER *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_118;
        Hu3DLLightKill(self->mdl, self->light);
        Hu3DModelKill(self->mdl);
        Hu3DModelKill(self->mdl2);
        fn_1_55C(&self->base, 0);
        if (del > 0) {
            fn_1_396C(self);
        }
    }
    return self;
}

/* Create the character model, its light and the initial state. */
void fn_1_6370(M712PLAYER *self)
{
    struct M712Start {
        f32 v[4];
    };
    extern struct M712Start lbl_1_rodata_2F0;

    self->charNo = GwPlayerConf[self->no].charNo;
    self->mdl = CharModelMotListCreate(self->charNo, 4, lbl_1_data_B8, self->mot);
    {
        struct M712Start startX = lbl_1_rodata_2F0;

        self->pos.x = startX.v[self->no];
    }
    self->pos.y = 0.0f;
    self->pos.z = 0.0f;
    Hu3DModelPosSetV(self->mdl, &self->pos);
    fn_1_6630(self, self->mot[0], 1, 0, 4.0f);
    Hu3DModelAttrSet(self->mdl, 0x40000001);
    Hu3DModelLayerSet(self->mdl, 0);
    Hu3DModelShadowSet(self->mdl);
    Hu3DModelAmbSet(self->mdl, 0.5f, 0.5f, 0.5f);
    self->light = Hu3DLLightCreate(self->mdl, 0.0f, 1000.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0x80, 0x80, 0x80);
    Hu3DLLightInfinitytSet(self->mdl, self->light);
    Hu3DLLightStaticSet(self->mdl, self->light, 1);
    CharEffectLayerSet(2);
    {
        M712PMF init = lbl_1_data_E4;

        self->state = init;
    }
}

extern const f32 lbl_1_rodata_2B0[4][4];

/* Set the COM difficulty and roll the reaction parameter. */
void fn_1_6564(M712PLAYER *self, s16 dif)
{
    self->dif = dif;
    self->comParam = ((const f32 *)lbl_1_rodata_2B0)[dif * 4]
        + (((const f32 *)lbl_1_rodata_2B0)[dif * 4 + 2]
            + frandf() * (((const f32 *)lbl_1_rodata_2B0)[dif * 4 + 3] - ((const f32 *)lbl_1_rodata_2B0)[dif * 4 + 2]));
}

/* Switch the character motion; no-op if already playing unless forced. */
void fn_1_6630(M712PLAYER *self, u32 mot, u8 force, u8 once, f32 shift)
{
    if (self->curMot != mot || force) {
        CharModelAttrSet(self->charNo, 0x40000002);
        CharMotionShiftSet(self->charNo, mot, 0.0f, shift, once == 0 ? 0x40000001 : 0);
        self->curMot = mot;
    }
}

/* React to being hit. */
void fn_1_66E4(M712PLAYER *self)
{
    if (self->flags & 0x100) {
        CharMotionSet(self->charNo, self->mot[4]);
        CharModelAttrReset(self->charNo, 0x40000001);
        self->act = 5;
        if (++self->hitCount >= 5) {
            fn_1_8314(lbl_1_bss_0.objs[self->no]);
            omVibrate(self->no, 20, 20, 0);
            self->hitCount = 0;
        } else {
            fn_1_8754(lbl_1_bss_0.objs[self->no]);
            omVibrate(self->no, 4, 4, 4);
        }
    }
}

#pragma inline_depth(2)
/* Hit / recover action state machine. */
void fn_1_67C4(M712PLAYER *self)
{
    f32 time;

    switch (self->act) {
        case 0:
            break;
        case 1:
            if (self->curMot == self->mot[4]) {
                if (self->timer == 20) {
                    fn_1_8314(lbl_1_bss_0.objs[self->no]);
                    self->timer++;
                    omVibrate(self->no, 20, 20, 0);
                } else if (self->timer < 20) {
                    self->timer++;
                }
                time = CharMotionTimeGet(self->charNo);
                if (time >= CharMotionMaxTimeGet(self->charNo)) {
                    fn_1_6630(self, self->mot[1], 1, 0, 4.0f);
                    CharMotionSpeedSet(self->charNo, 1.0f);
                    Hu3DMotionShiftSpeedSet(self->mdl, 1.0f);
                    self->act = 0;
                }
                CharModelAttrReset(self->charNo, 0x40000002);
            }
            break;
        case 5:
            if (CharMotionEndCheck(self->charNo)) {
                CharModelAttrReset(self->charNo, 0x40000004);
                CharModelAttrSet(self->charNo, 0x40000001);
                CharMotionSet(self->charNo, self->mot[1]);
                CharMotionSpeedSet(self->charNo, 1.0f);
                Hu3DMotionShiftSpeedSet(self->mdl, 1.0f);
                self->act = 0;
            }
            break;
    }
}

/* Multi mode finish animation: turn the character toward the camera and pose. */
void fn_1_69C4(M712PLAYER *self)
{
    M712GAME *game = lbl_1_bss_0.game;

    if (game->multi) {
        switch (self->step2) {
            case 0:
                if (self->curMot == self->mot[1]) {
                    fn_1_6630(self, self->mot[8], 1, 0, 4.0f);
                    self->step2++;
                }
                break;
            case 1: {
                f32 ang = fn_1_1E90(90.0f, 0.0f, ++self->timer, 60);

                Hu3DModelRotSet(self->mdl, 0.0f, ang, 0.0f);
                if (self->timer >= 60) {
                    fn_1_6630(self, self->mot[7], 1, 0, 4.0f);
                    self->step2++;
                }
                break;
            }
        }
    }
}

#pragma inline_depth(0)
/* Player update (vtable slot 2): run the current state function. */
void fn_1_6B84(register M712PLAYER *self)
{
    if (fn_1_9478(&self->state)) {
        asm {
            mr r3, self
            addi r12, self, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

#pragma inline_depth(2)
/* Player intro state, used until the MAIN phase starts. Reports ready to the game at the end. */
void fn_1_6BCC(M712PLAYER *self)
{
    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            switch (self->step) {
                case 0: {
                    s32 frame = MgSeqFrameNoGet();

                    if (frame == 0xF5) {
                        fn_1_6630(self, self->mot[2], 1, 0, 4.0f);
                    } else if (frame == 0x136) {
                        fn_1_6630(self, self->mot[3], 1, 1, 4.0f);
                        omVibrate(self->no, 20, 20, 0);
                        self->step++;
                    }
                    break;
                }
                case 1: {
                    f32 cur = CharMotionTimeGet(self->charNo);
                    f32 rot = 90.0f * cur / CharMotionMaxTimeGet(self->charNo);

                    Hu3DModelRotSet(self->mdl, 0.0f, rot, 0.0f);
                    if (CharMotionEndCheck(self->charNo) == 1) {
                        fn_1_6630(self, self->mot[0], 1, 0, 4.0f);
                        self->step++;
                    }
                    break;
                }
                case 2: {
                    s32 frame = MgSeqFrameNoGet();

                    if (frame >= 0x186) {
                        Vec hook;

                        fn_1_6630(self, self->mot[1], 1, 0, 4.0f);
                        Hu3DModelObjPosGet(self->mdl, lbl_1_data_FC, &hook);
                        hook.z += 120.0f;
                        hook.y += 60.0f;
                        CharEffectSmokeCreateScale(1, &hook, 1.0f);
                        self->timer = 0;
                        omVibrate(self->no, 20, 7, 3);
                        if (self->no == 0) {
                            HuAudFXPlay(0x55B);
                        }
                        self->step++;
                    }
                    break;
                }
                case 3:
                    if (++self->timer >= 5) {
                        self->mdl2 = Hu3DModelCreate(HuDataSelHeapReadNum(0x5B0006, 0x10000000, 2));
                        Hu3DModelHookSet(self->mdl, lbl_1_data_FC, self->mdl2);
                        Hu3DModelShadowSet(self->mdl2);
                        self->timer = 0;
                        self->step++;
                    }
                    break;
                case 4:
                    if (++self->timer >= 90) {
                        M712GAME *game = lbl_1_bss_0.game;

                        game->ready = 1;
                        self->step++;
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_MAIN:
            self->timer = 0;
            {
                M712PMF next = lbl_1_data_F0;

                self->state = next;
            }
            break;
    }
}

void fn_1_7B6C(M712PLAYER *self);
void fn_1_7D68(M712PLAYER *self);
void fn_1_7D7C(M712PLAYER *self);

#pragma inline_depth(2)
/* Player main play state: read input (or COM), hit reactions, and switch to the finish state after MAIN. */
void fn_1_6FF0(M712PLAYER *self)
{
    M712OBJ *obj;
    M712OBJ *obj2;
    M712PMF next;
    s16 tmp;
    s16 life;
    s16 tmp2;
    s16 life2;

    if (self->isCom == 1) {
        fn_1_7B6C(self);
    } else {
        self->flags = HuPadBtnDown[self->padNo];
    }
    obj = lbl_1_bss_0.objs[self->no];
    tmp = obj->life;
    life = tmp;
    if (life > 0) {
        fn_1_66E4(self);
        fn_1_67C4(self);
    } else {
        fn_1_69C4(self);
    }
    if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
        self->step = 0;
        obj2 = lbl_1_bss_0.objs[self->no];
        tmp2 = obj2->life;
        life2 = tmp2;
        if (life2 > 0) {
            omVibrate(self->no, 20, 7, 3);
        }
        next = lbl_1_data_10C;
        self->state = next;
    }
}

#pragma inline_depth(smart)
void fn_1_7518(void) { }

/* Multi mode finish: turn to the camera and play the end motion. */
static void M712PlayerFinishMulti(M712PLAYER *self)
{
    f32 lerp;

    M712GAME *game2 = lbl_1_bss_0.game;

    if (game2->multi) {
        switch (self->step2) {
            case 0:
                if (self->curMot == self->mot[1]) {
                    fn_1_6630(self, self->mot[8], 1, 0, 4.0f);
                    self->step2++;
                }
                break;
            case 1:
                lerp = fn_1_1E90(90.0f, 0.0f, ++self->timer, 60);
                Hu3DModelRotSet(self->mdl, 0.0f, lerp, 0.0f);
                if (self->timer >= 60) {
                    fn_1_6630(self, self->mot[7], 1, 0, 4.0f);
                    self->step2++;
                }
                break;
        }
    }
}

#pragma inline_depth(3)
/* Player finish state: pose and spin the character for the end of the minigame. */
void fn_1_751C(M712PLAYER *self)
{
    s16 gameWinner;
    s32 frame;
    f32 t;
    f32 lerp;
    M712GAME *game;
    Vec pos;
    M712GAME *game3;
    s16 winner;

    game = lbl_1_bss_0.game;
    if (game->multi) {
        M712PlayerFinishMulti(self);
        return;
    }
    switch (MgSeqModeGet()) {
        case 6:
            if (MgSeqFrameNoGet() == 60) {
                omVibrate(self->no, 20, 7, 3);
                Hu3DModelHookReset(self->mdl);
                Hu3DModelAttrSet(self->mdl2, 1);
                Hu3DModelShadowReset(self->mdl2);
                Hu3DModelObjPosGet(self->mdl, lbl_1_data_FC, &pos);
                pos.z += 120.0f;
                pos.y += 60.0f;
                CharEffectSmokeCreateScale(1, &pos, 1.0f);
                if (self->step == 2) {
                    fn_1_6630(self, self->mot[0], 1, 0, 4.0f);
                } else {
                    fn_1_6630(self, self->mot[8], 1, 0, 4.0f);
                    self->step = 11;
                }
                if (self->no == 0) {
                    HuAudFXPlay(0x55B);
                }
            }
        case 7:
            switch (self->step) {
                case 0:
                    fn_1_6630(self, self->mot[8], 1, 0, 4.0f);
                    self->step++;
                    break;
                case 1:
                case 11:
                    frame = MgSeqFrameNoGet();
                    t = (90.0f * frame) / 40.0f;
                    if (frame >= 40) {
                        if (self->step == 1) {
                            fn_1_6630(self, self->mot[7], 1, 0, 4.0f);
                        } else {
                            fn_1_6630(self, self->mot[0], 1, 0, 4.0f);
                        }
                        Hu3DModelRotSet(self->mdl, 0.0f, 0.0f, 0.0f);
                        self->step++;
                    } else {
                        Hu3DModelRotSet(self->mdl, 0.0f, 90.0f - t, 0.0f);
                    }
                    break;
            }
            break;
        case 8:
            if (MgSeqFrameNoGet() == 0) {
                game3 = lbl_1_bss_0.game;
                gameWinner = game3->winner;
                winner = gameWinner;

                if (self->no == winner) {
                    fn_1_6630(self, self->mot[6], 1, 1, 4.0f);
                } else {
                    fn_1_6630(self, self->mot[5], 1, 1, 4.0f);
                }
            }
            break;
    }
}

#pragma inline_depth(smart)

/* COM input: press in bursts of 5 with a random reaction time between them. */
void fn_1_7B6C(M712PLAYER *self)
{
    fn_1_7D68(self);
    self->comTimer += 1.0f / 60.0f;
    if (self->comCount < 5) {
        if (self->comTimer >= self->comParam) {
            self->comTimer = 0.0f;
            self->comBtn = 1;
            if (++self->comCount >= 5) {
                self->comParam = ((const f32 *)lbl_1_rodata_2B0)[self->dif * 4 + 1]
                    + (((const f32 *)lbl_1_rodata_2B0)[self->dif * 4 + 2]
                        + frandf() * (((const f32 *)lbl_1_rodata_2B0)[self->dif * 4 + 3] - ((const f32 *)lbl_1_rodata_2B0)[self->dif * 4 + 2]));
            }
        }
    } else {
        if (self->comTimer >= self->comParam) {
            self->comTimer = 0.0f;
            self->comCount = 0;
            self->comParam = ((const f32 *)lbl_1_rodata_2B0)[self->dif * 4]
                + (((const f32 *)lbl_1_rodata_2B0)[self->dif * 4 + 2]
                    + frandf() * (((const f32 *)lbl_1_rodata_2B0)[self->dif * 4 + 3] - ((const f32 *)lbl_1_rodata_2B0)[self->dif * 4 + 2]));
        }
    }
    fn_1_7D7C(self);
}

/* Clear the COM button state. */
void fn_1_7D68(M712PLAYER *self)
{
    self->flags = 0;
    self->comBtn = 0;
}

/* Convert the COM decision into a button press. */
void fn_1_7D7C(M712PLAYER *self)
{
    u32 btn;
    u16 flags;

    if (self->comBtn) {
        btn = 0x100;
    } else {
        btn = 0;
    }
    flags = btn;
    self->flags = flags;
}

void fn_1_7DB8(void) { }

void fn_1_7DBC(void)
{
    lbl_1_bss_E0[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_E0);
}

void fn_1_7FB0(M712OBJ *self);

#pragma inline_depth(0)
/* Extra object constructor. */
M712OBJ *__ct__7M712ObjFsPsP3Vec(M712OBJ *self, s16 no, s16 *mdl, Vec *pos)
{
    s32 i;

    fn_1_4A4(&self->base, 0x65, 0, 0);
    self->base.vtbl = lbl_1_data_1A4;
    memset(&self->mdlIn, 0, 0x3A0);
    self->no = no;
    for (i = 0; i < 6; i++) {
        self->mdlIn[i] = mdl[i];
    }
    self->pos.x = pos->x;
    self->pos.y = pos->y;
    self->pos.z = pos->z;
    fn_1_7FB0(self);
    return self;
}

/* Extra object destructor. */
M712OBJ *fn_1_7EC8(M712OBJ *self, s16 del)
{
    s32 i;
    s32 j;
    s32 k;

    if (self) {
        self->base.vtbl = lbl_1_data_1A4;
        for (i = 0; i < 13; i++) {
            Hu3DModelKill(self->mdlA[i]);
        }
        for (j = 0; j < 3; j++) {
            Hu3DModelKill(self->mdlB[j]);
        }
        for (k = 0; k < 8; k++) {
            Hu3DModelKill(self->mdlC[k]);
        }
        fn_1_55C(&self->base, 0);
        if (del > 0) {
            fn_1_396C(self);
        }
    }
    return self;
}


/* Extra object setup: link the stack of 13 models, 3 + 8 marker models and start in the intro state. */
void fn_1_7FB0(M712OBJ *self)
{
    s32 i;
    s32 j;
    s32 k;
    f32 y;
    M712PMF pmf;
    M712PMF pmf2;

    for (i = 0; i < 13; i++) {
        if (i == 0) {
            self->mdlA[i] = Hu3DModelLink(self->mdlIn[0]);
        } else {
            self->mdlA[i] = Hu3DModelLink(self->mdlIn[1]);
        }
        Hu3DModelAttrReset(self->mdlA[i], 1);
        Hu3DModelAttrSet(self->mdlA[i], 0x40000001);
        Hu3DModelLayerSet(self->mdlA[i], 0);
        y = 90.0f * (12 - i);
        Hu3DModelPosSet(self->mdlA[i], self->pos.x, self->pos.y + y, self->pos.z);
        self->slots[i].pos.x = 0.0f;
        self->slots[i].pos.y = y;
        self->slots[i].pos.z = 0.0f;
        self->slots[i].mode = 0;
        pmf = lbl_1_data_12C;
        self->slots[i].pmf = pmf;
    }
    for (j = 0; j < 3; j++) {
        self->mdlB[j] = Hu3DModelLink(self->mdlIn[j + 2]);
        Hu3DModelAttrSet(self->mdlB[j], 1);
        Hu3DModelAttrReset(self->mdlB[j], 0x40000001);
        Hu3DModelAttrSet(self->mdlB[j], 0x40000002);
        Hu3DMotionTimeSet(self->mdlB[j], 0.0f);
        Hu3DModelLayerSet(self->mdlB[j], 0);
    }
    for (k = 0; k < 8; k++) {
        self->mdlC[k] = Hu3DModelLink(self->mdlIn[5]);
        Hu3DModelAttrSet(self->mdlC[k], 1);
        Hu3DModelAttrReset(self->mdlC[k], 0x40000001);
        Hu3DModelAttrSet(self->mdlC[k], 0x40000002);
        Hu3DMotionTimeSet(self->mdlC[k], 0.0f);
        Hu3DModelLayerSet(self->mdlC[k], 0);
    }
    self->sway = 0.0f;
    self->yOff = -1260.0f;
    self->life = 13;
    pmf2 = lbl_1_data_138;
    self->state = pmf2;
}

static const f32 lbl_1_rodata_338[4] = { 0.0f, -3.5f, -7.0f, -10.5f };
static const s32 lbl_1_rodata_348[4] = { 0x551, 0x552, 0x553, 0x554 };
static const s32 lbl_1_rodata_358[4] = { 0x555, 0x556, 0x557, 0x558 };

/* A hit: drop one model off the top of the stack (it falls away with a random velocity) and play the hit marker. */
/* Set the state function of one slot. */
static void M712ObjSlotStateSet(M712OBJ *self, s32 idx, M712PMF pmf)
{
    self->slots[idx].pmf = pmf;
}

#pragma inline_depth(2)
void fn_1_8314(M712OBJ *self)
{
    if (self->life > 0) {
        f32 sideVel[4] = { -8.0f, 2.0f, 4.0f, 16.0f };
        s32 i;

        self->life--;
        self->slots[self->life].mode = 2;
        self->slots[self->life].vel.x = 10.0f + sideVel[self->no] + 2.0f * frandf();
        self->slots[self->life].vel.y = lbl_1_bss_E8 * (150.0f + 30.0f * frandf());
        self->slots[self->life].vel.z = 50.000004f + (1.0f / 60.0f) * (100.0f * (-5.0f + 10.0f * frandf()));
        self->slots[self->life].t = 0.0f;
        M712ObjSlotStateSet(self, self->life, lbl_1_data_144);
        for (i = 0; i < self->life; i++) {
            self->slots[i].limit = 90.0f * (self->life - 1 - i);
            if (i == 0) {
                self->slots[i].limit -= 1.0f;
            }
            if (self->slots[self->life - 1].mode != 1) {
                self->slots[i].vel.x = 0.0f;
                self->slots[i].vel.y = 10.0f * -lbl_1_bss_E8;
                self->slots[i].vel.z = 0.0f;
                self->slots[i].t = 0.0f;
            }
        }
        if (self->life > 0) {
            self->slots[self->life - 1].mode = 1;
            M712ObjSlotStateSet(self, self->life - 1, lbl_1_data_150);
        }
        {
            Vec v = { 0.0f, 0.0f, 0.0f };

            v.x = self->pos.x + lbl_1_rodata_338[self->no];
            v.y = 80.0f + self->pos.y;
            v.z = 55.0f + self->pos.z;
            Hu3DModelAttrReset(self->mdlB[2], 1);
            Hu3DModelAttrReset(self->mdlB[2], 0x40000002);
            Hu3DMotionTimeSet(self->mdlB[2], 0.0f);
            Hu3DModelPosSetV(self->mdlB[2], &v);
            HuAudFXPlay(lbl_1_rodata_358[self->no]);
        }
    }
}
#pragma inline_depth(0)

/* Show the next of 8 round markers above the object (cycling) and play its sound. */
void fn_1_8754(M712OBJ *self)
{
    Vec v = { 0.0f, 0.0f, 0.0f };

    v.x = self->pos.x + lbl_1_rodata_338[self->no];
    v.y = 70.0f + self->pos.y;
    v.z = 55.0f + self->pos.z;
    Hu3DModelAttrReset(self->mdlC[self->hitIdx], 1);
    Hu3DModelAttrReset(self->mdlC[self->hitIdx], 0x40000002);
    Hu3DMotionTimeSet(self->mdlC[self->hitIdx], 0.0f);
    Hu3DModelPosSetV(self->mdlC[self->hitIdx], &v);
    HuAudFXPlay(lbl_1_rodata_348[self->no]);
    self->hitIdx++;
    self->hitIdx &= 7;
}

/* Slot state 1/2: a model settling onto the stack. */
void fn_1_8894(M712OBJ *self, s32 idx)
{
    M712PMF pmf;
    M712PMF pmf2;
    s32 next;
    f32 d;

    self->slots[idx].pos.y = fn_1_2058(self->slots[idx].pos.y, &self->slots[idx].vel.y);
    self->slots[idx].t += 1.0f / 60.0f;
    if (self->slots[idx].t >= 0.050000005f && idx > 0) {
        self->slots[idx - 1].mode = 1;
        pmf = lbl_1_data_15C;
        self->slots[idx - 1].pmf = pmf;
    }
    next = idx + 1;
    if (next < 13 && self->slots[next].mode != 2) {
        d = self->slots[idx].pos.y - self->slots[next].pos.y;
        if (d < 90.0f) {
            self->slots[idx].pos.y = 90.0f + self->slots[next].pos.y;
            self->slots[idx].vel.x = 0.0f;
            self->slots[idx].vel.y = 10.0f * -lbl_1_bss_E8;
            self->slots[idx].vel.z = 0.0f;
        }
    }
    if (self->slots[idx].pos.y <= self->slots[idx].limit) {
        self->slots[idx].pos.y = self->slots[idx].limit;
        self->slots[idx].mode = 0;
        pmf2 = lbl_1_data_168;
        self->slots[idx].pmf = pmf2;
    }
}

/* Slot state: a knocked-off model tumbling away; hidden once it falls out of view. */
void fn_1_8B14(M712OBJ *self, s32 idx)
{
    M712PMF pmf;

    self->slots[idx].pos.y = fn_1_2058(self->slots[idx].pos.y, &self->slots[idx].vel.y);
    self->slots[idx].pos.x += self->slots[idx].vel.x;
    self->slots[idx].pos.z -= self->slots[idx].vel.z;
    self->slots[idx].rot.y += 30.000002f;
    fn_1_2C6C(&self->slots[idx].rot);
    if (self->slots[idx].pos.y < -500.0f) {
        self->slots[idx].mode = 3;
        Hu3DModelAttrSet(self->mdlA[idx], 1);
        pmf = lbl_1_data_174;
        self->slots[idx].pmf = pmf;
    }
}

#pragma inline_depth(smart)
void fn_1_8C68(void) { }

/* The module is C++: state PMFs are called through the REL's own __ptmf_scall copy. */
#pragma cplusplus on
struct M712PmfObj;
typedef void (M712PmfObj::*M712StateFn)(void);
typedef void (M712PmfObj::*M712SlotFn)(s32 idx);
#pragma cplusplus reset
#define M712_RUN(self, pmf) ((((struct M712PmfObj *)(self))->*(*(M712StateFn *)&(pmf)))())
#define M712_RUN_SLOT(self, pmf, idx) ((((struct M712PmfObj *)(self))->*(*(M712SlotFn *)&(pmf)))(idx))

#pragma cplusplus on
extern "C" {
/* Extra object update (vtable slot 2): run every slot's state function. */
void fn_1_8C6C(M712OBJ *self)
{
    s32 i;

    for (i = 0; i < 13; i++) {
        if (fn_1_9478(&self->slots[i].pmf)) {
            M712_RUN_SLOT(self, self->slots[i].pmf, i);
        }
    }
}
}
#pragma cplusplus reset

const f32 lbl_1_rodata_3E4[1] = { 3.0f };
const f32 lbl_1_rodata_3E8[1] = { 1.5f };
const f64 lbl_1_rodata_3F0[1] = { 10.0 };
const f64 lbl_1_rodata_3F8[1] = { 3.141592653589793 };
const f64 lbl_1_rodata_400[1] = { 180.0 };

#pragma inline_depth(0)
#pragma cplusplus on
extern "C" {
/* Extra object update (vtable slot 2): intro/outro state, slot states, sway, then position the models. */
void fn_1_8CE4(M712OBJ *self)
{
    s32 i;
    s32 k;
    s32 j;
    f32 ang;

    if (fn_1_9478(&self->state)) {
        M712_RUN(self, self->state);
    }
    self->swayDir = 1;
    for (i = 0; i < 13; i++) {
        if (fn_1_9478(&self->slots[i].pmf)) {
            M712_RUN_SLOT(self, self->slots[i].pmf, i);
        }
    }
    if (self->swayDir == 1) {
        self->sway += lbl_1_rodata_3E4[0];
    } else {
        self->sway += lbl_1_rodata_3E8[0];
    }
    fn_1_2BCC(&self->sway);
    for (j = 0; j < self->life; j++) {
        if (j & 1) {
            ang = self->sway;
        } else {
            ang = -self->sway;
        }
        self->slots[j].wobble = lbl_1_rodata_3F0[0] * sin(lbl_1_rodata_3F8[0] * ang / lbl_1_rodata_400[0]);
    }
    for (k = 0; k < 13; k++) {
        switch (self->slots[k].mode) {
            case 0:
            case 1:
            case 3:
                Hu3DModelPosSet(self->mdlA[k], self->slots[k].wobble + (self->pos.x + self->slots[k].pos.x),
                    self->yOff + (self->pos.y + self->slots[k].pos.y), self->pos.z + self->slots[k].pos.z);
                Hu3DModelRotSetV(self->mdlA[k], &self->slots[k].rot);
                break;
            case 2:
                Hu3DModelPosSet(self->mdlA[k], self->slots[k].wobble + (self->pos.x + self->slots[k].pos.x),
                    self->pos.y + self->slots[k].pos.y, self->pos.z + self->slots[k].pos.z);
                Hu3DModelRotSetV(self->mdlA[k], &self->slots[k].rot);
                break;
        }
    }
}
}
#pragma cplusplus reset

/* Intro: the stack slides in from below once FADEIN is over, then the two start markers appear. */
void fn_1_8FA4(M712OBJ *self)
{
    s32 f;
    s32 i;
    s32 g;
    M712PMF pmf;

    switch (self->step) {
        case 0:
            if (MgSeqFrameNoGet() >= 0xF0) {
                self->step++;
            }
            break;
        case 1:
            f = MgSeqFrameNoGet() - 0xF0;
            self->yOff = fn_1_1F70(-1260.0f, -1110.0f, f, 5);
            if (f == 1) {
                Hu3DModelAttrReset(self->mdlB[1], 1);
                Hu3DModelAttrReset(self->mdlB[1], 0x40000002);
                Hu3DMotionTimeSet(self->mdlB[1], 0.0f);
                Hu3DModelPosSet(self->mdlB[1], self->pos.x, self->pos.y, 55.0f + self->pos.z);
            } else if (f == 3) {
                for (i = 0; i < 13; i++) {
                    Hu3DModelShadowSet(self->mdlA[i]);
                }
            } else if (f >= 5) {
                self->step++;
            }
            break;
        case 2:
            if (MgSeqFrameNoGet() >= 0x136) {
                self->step++;
            }
            break;
        case 3:
            g = MgSeqFrameNoGet() - 0x136;
            self->yOff = fn_1_1F70(-1110.0f, 0.0f, g, 60);
            if (g == 1) {
                Hu3DModelAttrReset(self->mdlB[0], 1);
                Hu3DModelAttrReset(self->mdlB[0], 0x40000002);
                Hu3DMotionTimeSet(self->mdlB[0], 0.0f);
                Hu3DMotionSpeedSet(self->mdlB[0], 2.0f);
                Hu3DModelPosSet(self->mdlB[0], self->pos.x, self->pos.y, 55.0f + self->pos.z);
            } else if (g >= 60) {
                self->step++;
            }
            break;
    }
    if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        pmf = lbl_1_data_180;
        self->state = pmf;
    }
}

/* Wait for FINISH, then start the outro state. */
void fn_1_921C(M712OBJ *self)
{
    M712PMF pmf;

    if (MgSeqModeGet() == MGSEQ_MODE_FINISH) {
        self->step = 0;
        pmf = lbl_1_data_18C;
        self->state = pmf;
    }
}

/* Outro: slide the stack down out of view, hide the shadows and show one of the end markers. */
void fn_1_9290(M712OBJ *self)
{
    M712PMF pmf;
    s32 i;

    self->step++;
    if (self->life > 0) {
        self->yOff = fn_1_1EF4(0.0f, -1260.0f, self->step, 60);
        if (self->step == 1) {
            if (self->life >= 5) {
                Hu3DModelAttrReset(self->mdlB[0], 1);
                Hu3DModelAttrReset(self->mdlB[0], 0x40000002);
                Hu3DMotionTimeSet(self->mdlB[0], 0.0f);
                Hu3DModelPosSet(self->mdlB[0], self->pos.x, self->pos.y, 55.0f + self->pos.z);
            } else {
                Hu3DModelAttrReset(self->mdlB[1], 1);
                Hu3DModelAttrReset(self->mdlB[1], 0x40000002);
                Hu3DMotionTimeSet(self->mdlB[1], 0.0f);
                Hu3DModelPosSet(self->mdlB[1], self->pos.x, self->pos.y, 55.0f + self->pos.z);
            }
            for (i = 0; i < self->life; i++) {
                Hu3DModelShadowReset(self->mdlA[i]);
            }
        }
    }
    if (self->step >= 60) {
        self->step = 0;
        pmf = lbl_1_data_198;
        self->state = pmf;
    }
}
#pragma inline_depth(smart)

void fn_1_9438(void) { }

void fn_1_943C(void)
{
    lbl_1_bss_E8 = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_128);
}

const f32 lbl_1_rodata_2B0[4][4] = {
    { 0.14705881f, 0.6f, -0.035714287f, 0.035714287f },
    { 0.11111111f, 0.46f, -0.033333335f, 0.033333335f },
    { 0.0625f, 0.38f, -0.029411765f, 0.029411765f },
    { 0.055555556f, 0.25f, -0.027777778f, 0.027777778f },
};

/* Pointer to member function helpers. */
/* Both compare three words and return 0 only if all match (not reproducible in C: the scheduler splits cr6/cr7). */
asm s32 fn_1_9478(M712PMF *pmf)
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

asm u8 fn_1_94A8(M712PMF *a, M712PMF *b)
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
asm void fn_1_94E4(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_9510
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_9510:
    mtctr r12
    bctr
}

asm void fn_1_9518(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_9544
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_9544:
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
    blt lbl_956C
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_956C:
    mtctr r12
    bctr
}

asm void fn_1_9574(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_9594
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_9594:
    mtctr r12
    bctr
}

/* Binds a pmf to an object adjustment. */
M712PMF *fn_1_959C(s32 adj, M712PMF *src, M712PMF *dst)
{
    dst->adj = src->adj + adj;
    dst->vtIdx = src->vtIdx;
    dst->fn = src->fn;
    return dst;
}
