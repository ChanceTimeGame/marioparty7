#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
/* mgactor.h clashes with gamemes.h: declare what is needed */
typedef struct MgPlayer_s MGPLAYER;
u16 MgPlayerModeAttrCheck(MGPLAYER *playerP, u16 attr);

/* Actor creation parameters (MGACTOR_PARAM, mgactor.h clashes with gamemes.h). */
typedef struct M713ActorParam_s {
    /* 0x00 */ f32 height;
    /* 0x04 */ f32 radius;
    /* 0x08 */ s32 param;
    /* 0x0C */ s32 type;
    /* 0x10 */ void *narrowHook;
    /* 0x14 */ u32 attr;
    /* 0x18 */ s32 correctHookParam;
    /* 0x1C */ void *correctHook;
} M713ACTORPARAM;
MGPLAYER *MgPlayerCreate(s16 playerNo, M713ACTORPARAM *param, s16 model, u16 camBit, u32 actionFlag, u32 *motDataNum);
void MgPlayerVibrateCreate(MGPLAYER *playerP);
void MgPlayerDespawn(MGPLAYER *playerP);
void MgActorPosSet(void *actorP, Vec *pos);

/* The parts of the actor and the player that this module reads. */
typedef struct M713Actor_s {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ s32 mdl;
    /* 0x08 */ u8 unk8[0x68 - 8];
    /* 0x68 */ f32 faceAng;
    /* 0x6C */ u8 unk6C[4];
    /* 0x70 */ f32 vy;
} M713ACTOR;

struct MgPlayer_s {
    /* 0x00 */ s16 playerNo;
    /* 0x02 */ s16 charNo;
    /* 0x04 */ s8 padNo;
    /* 0x05 */ u8 unk5;
    /* 0x06 */ u16 camBit;
    /* 0x08 */ OMOBJ *omObj;
    /* 0x0C */ u8 unkC[0x3C - 0xC];
    /* 0x3C */ M713ACTOR *actor;
};
#include "game/memory.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/frand.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

/* m713: minigame built on the "Sequence Manager Example" template (same engine code as m712/m754).
 * C++ classes: every object is tracked in a registry in the module work (bss_0.list). */

typedef void (*M713VFUNC)(void *self);

typedef struct M713Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M713DELEGATE;

typedef struct M713Draw_s M713DRAW;
typedef struct M713FxHost_s M713FXHOST;
typedef struct M713Fx_s M713FX;
typedef struct M713Col_s M713COL;

/* Collision shape tail (position, radius/end point and reserved words), copied as one block. */
typedef struct M713ColBody_s {
    Vec trans;
    Vec rot;
    u8 unk18[0x2C];
} M713COLBODY;

/* Collision shape: position in trans, circle radius in rot.x; for segments the end point is (rot.x, rot.z). */
struct M713Col_s {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 bit; /* own bit in the masks */
    /* 0x04 */ s16 shape; /* 0 circle, 1 wall segment */
    /* 0x06 */ u16 mask; /* bits of the shapes it collides with */
    /* 0x08 */ s16 hit; /* bits of the shapes it hit this frame */
    /* 0x0A */ s16 touched; /* bits already tested this frame */
    /* 0x0C */ Vec trans;
    /* 0x18 */ Vec rot;
    /* 0x24 */ u8 unk24[0x2C];
};

/* Base object: first member is the OMOBJ. */
typedef struct M713Base_s {
    /* 0x00 */ OMOBJ *obj;
} M713BASE;

/* Effect holder class (bss_0.objs[]'s sub object), size 0xEC. */
struct M713Fx_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ M713COL col;
    /* 0x58 */ M713VFUNC *vtbl; /* [2] = init */
    /* 0x5C */ M713DELEGATE state;
    /* 0x68 */ u8 on;
    /* 0x69 */ u8 unk69[3];
    /* 0x6C */ f32 vx; /* width of the sweep (copied from the host) */
    /* 0x70 */ f32 vz; /* offset of the sweep */
    /* 0x74 */ f32 tpLvl; /* model transparency */
    /* 0x78 */ Vec pos;
    /* 0x84 */ u8 unk84[0xE4 - 0x84];
    /* 0xE4 */ s16 a;
    /* 0xE6 */ s16 b;
    /* 0xE8 */ s16 mdl[2];
};

/* Head of M713COL: the effect classes only use the shape header and the position. */
typedef struct M713ColHead_s {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 bit;
    /* 0x04 */ s16 shape;
    /* 0x06 */ u16 mask;
    /* 0x08 */ s16 hit;
    /* 0x0A */ s16 touched;
    /* 0x0C */ Vec trans;
} M713COLHEAD;

/* Effect host (class A's sub object): a bundle of 5 random poly lines swept around the bumper, size 0x488. */
struct M713FxHost_s {
    /* 0x000 */ OMOBJ *obj;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ M713COLHEAD col;
    /* 0x020 */ Mtx mtx;
    /* 0x050 */ u8 unk50[8];
    /* 0x058 */ u8 active; /* burst running */
    /* 0x059 */ u8 draw; /* draw the lines this frame */
    /* 0x05A */ u8 unk5A[2];
    /* 0x05C */ f32 pts[5][16][3]; /* random polyline vertices (x, y, z) */
    /* 0x41C */ Vec base;
    /* 0x428 */ Vec pos; /* y and z are Euler angles in degrees */
    /* 0x434 */ f32 spin; /* added to pos.z each frame */
    /* 0x438 */ s32 frame;
    /* 0x43C */ s32 timer;
    /* 0x440 */ s32 timerEnd;
    /* 0x444 */ u8 unk444[4];
    /* 0x448 */ f32 vx;
    /* 0x44C */ f32 vz;
    /* 0x450 */ f32 unk450;
    /* 0x454 */ s32 unk454;
    /* 0x458 */ f32 alpha;
    /* 0x45C */ u8 color[4];
    /* 0x460 */ u8 unk460[4];
    /* 0x464 */ u8 unk464;
    /* 0x465 */ u8 unk465[3];
    /* 0x468 */ M713DELEGATE state;
    /* 0x474 */ s16 a;
    /* 0x476 */ s16 mdl;
    /* 0x478 */ s16 light;
    /* 0x47A */ u8 unk47A[2];
    /* 0x47C */ HU3DMODEL *model;
    /* 0x480 */ M713FX *fx;
    /* 0x484 */ M713VFUNC *vtbl; /* [2] = init */
};

/* Stage collision registry (bss_0.stage): the list of shapes at +0 and their count at +0xC8. */
typedef struct M713Stage_s {
    /* 0x00 */ M713COL *list[50];
    /* 0xC8 */ s32 listCnt;
} M713STAGE;

/* Textured quad drawn from a Hu3D hook (shadow / glow under objects), size 0x38. */
struct M713Draw_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ ANIMDATA *anim;
    /* 0x0C */ HU3DMODEL *model;
    /* 0x10 */ s16 mdl;
    /* 0x12 */ s16 mode; /* 0 off, 1 alpha quad, 2 dark quad */
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec rot;
    /* 0x2C */ f32 scale;
    /* 0x30 */ f32 alpha;
    /* 0x34 */ f32 size;
    /* 0x38 */ u8 unk38[0];
};

/* Game manager object (bss_0.game), size 0x68. */
typedef struct M713Game_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ ANIMDATA *anim[2];
    /* 0x10 */ s16 bgm; /* BGM stream id, -1 for none */
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 fxId; /* looping effect handle */
    /* 0x18 */ u8 multi; /* 4 timers instead of a single one */
    /* 0x19 */ u8 done[4]; /* multi mode: player has finished */
    /* 0x1D */ u8 unk1D;
    /* 0x1E */ s16 order[4]; /* surviving players, in finishing order */
    /* 0x26 */ s16 winCnt; /* number of survivors */
    /* 0x28 */ s32 state; /* FADEIN sub state */
    /* 0x2C */ s32 introFrame;
    /* 0x30 */ s32 introStep;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ f32 shake[10];
    /* 0x60 */ u8 ready; /* intro camera finished */
    /* 0x61 */ u8 unk61[0x64 - 0x61];
    /* 0x64 */ M713VFUNC *vtbl; /* [2] = init */
} M713GAME;

/* Input/AI state member of the player (0xA4 bytes at player + 0xBC). */
typedef struct M713Sub_s {
    /* 0x00 */ u8 com; /* computer controlled */
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 no; /* character number */
    /* 0x04 */ s16 level; /* AI skill level 0..2 */
    /* 0x06 */ u8 unk6[0x8 - 0x6];
    /* 0x08 */ f32 inStk[2]; /* stick input */
    /* 0x10 */ u8 btn[4];
    /* 0x14 */ s32 curAttr;
    /* 0x18 */ f32 comAng;
    /* 0x1C */ Vec tgt; /* position the AI walks to */
    /* 0x28 */ s16 idx; /* wander point */
    /* 0x2A */ u8 unk2A[2];
    /* 0x2C */ s32 wait;
    /* 0x30 */ u8 trackF;
    /* 0x31 */ u8 tgtF; /* TRUE when the target was reached and a new one is needed */
    /* 0x32 */ u8 swingDir;
    /* 0x33 */ u8 fixed;
    /* 0x34 */ s16 swingCnt;
    /* 0x36 */ u8 unk36[2];
    /* 0x38 */ s32 wait2;
    /* 0x3C */ s32 jump;
    /* 0x40 */ s32 jumpMax;
    /* 0x44 */ s16 follow;
    /* 0x46 */ u8 unk46[2];
    /* 0x48 */ f32 radius;
    /* 0x4C */ f32 swing;
    /* 0x50 */ u16 nearMask;
    /* 0x52 */ u16 dangerMask;
    /* 0x54 */ M713COL col; /* scan shape */
} M713SUB;

/* Player object (bss_0.players[]), size 0x160. */
typedef struct M713Player_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ M713COL col;
    /* 0x58 */ M713DELEGATE state; /* current state function */
    /* 0x64 */ MGPLAYER *mgPlayer;
    /* 0x68 */ s32 idx; /* player slot */
    /* 0x6C */ s32 arg6C;
    /* 0x70 */ s32 charNo; /* value reported to MgSeqWinSet */
    /* 0x74 */ u8 dead; /* eliminated; survivors win */
    /* 0x75 */ u8 unk75;
    /* 0x76 */ s16 mdl;
    /* 0x78 */ s16 light;
    /* 0x7A */ u8 unk7A[0x7C - 0x7A];
    /* 0x7C */ Vec pos;
    /* 0x88 */ Vec prev;
    /* 0x94 */ Vec vel;
    /* 0xA0 */ s32 frame;
    /* 0xA4 */ s16 rank; /* result pose slot */
    /* 0xA6 */ u8 ready; /* result pose finished */
    /* 0xA7 */ u8 unkA7;
    /* 0xA8 */ s16 target; /* player to attack, -1 for none */
    /* 0xAA */ u8 unkAA[0xAC - 0xAA];
    /* 0xAC */ u32 deadMot;
    /* 0xB0 */ u32 winMot;
    /* 0xB4 */ u32 curMot; /* motion id last set by fn_1_3190 */
    /* 0xB8 */ M713VFUNC *vtbl; /* [2] = update */
    /* 0xBC */ M713SUB subBC;
} M713PLAYER;

/* Module work (bss_0), size 0x11C. */
typedef struct M713Work_s {
    /* 0x00 */ void *list[50]; /* every live object, in creation order */
    /* 0xC8 */ s32 listCnt;
    /* 0xCC */ OMOBJMAN *man;
    /* 0xD0 */ MGTIMER *timer;
    /* 0xD4 */ MGTIMER *timers[4]; /* multi mode timers */
    /* 0xE4 */ s16 boxes[4];
    /* 0xEC */ M713GAME *game;
    /* 0xF0 */ M713PLAYER *players[4];
    /* 0x100 */ void *objs[5];
    /* 0x114 */ void *ext;
    /* 0x118 */ M713STAGE *stage;
} M713WORK;

/* Bss, declared in reverse so it is emitted in address order. */
Vec lbl_1_bss_1B4;
Vec lbl_1_bss_1A8;
u8 lbl_1_bss_1A4;
f32 lbl_1_bss_1A0;
Vec lbl_1_bss_194;
Vec lbl_1_bss_188;
f32 lbl_1_bss_184;
f32 lbl_1_bss_180;
f32 lbl_1_bss_17C;
s32 lbl_1_bss_178;
s16 lbl_1_bss_174;
s16 lbl_1_bss_172;
s16 lbl_1_bss_170;
s16 lbl_1_bss_150[16];
s16 lbl_1_bss_130[16];
f32 lbl_1_bss_128[2];
f32 lbl_1_bss_120[2];
M713WORK lbl_1_bss_0;

void fn_1_100(void);
void fn_1_144(s16 mode, s16 frame);
void fn_1_164(s16 mode, s16 frame);
void fn_1_168(s16 mode, s16 frame);
void fn_1_16C(s16 mode, s16 frame);
void fn_1_170(s16 mode, s16 frame);
void fn_1_174(s16 mode, s16 frame);
void fn_1_178(s16 mode, s16 frame);
void fn_1_17C(s16 mode, s16 frame);
void fn_1_180(s16 mode, s16 frame);
void fn_1_31C(s16 mode, s16 frame);
void fn_1_6F4(M713GAME *game);
void *__nw__FUl(u32 size);
void fn_1_A54C(void *ptr);
/* Model holder class (one model at +0x10). */
typedef struct M713Mdl_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ s16 mdl;
} M713MDL;

typedef struct M713ObjA_s M713OBJA;
typedef struct M713ObjB_s M713OBJB;
void *fn_1_2ADC(M713PLAYER *self, s16 del);
void *fn_1_63F0(M713OBJA *self, s16 del);
void *fn_1_7534(M713OBJB *self, s16 del);
M713GAME *fn_1_588(M713GAME *game);
M713GAME *fn_1_628(M713GAME *game, s16 del);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, 2, fn_1_144, fn_1_164, fn_1_168, fn_1_16C, fn_1_170, fn_1_174, fn_1_178, fn_1_17C, fn_1_180 };
char lbl_1_data_28[] = "******* Sequence Manager Example ObjectSetup *********\n";
char lbl_1_data_60[] = "nentotu1_null";
char lbl_1_data_6E[] = "entotu2_null";
char lbl_1_data_7B[] = "entotu2B_null1";
char lbl_1_data_8A[] = "entotu2c_null";
char lbl_1_data_98[16] = "entotu3_null";
M713VFUNC lbl_1_data_D0[4] = { NULL, NULL, (M713VFUNC)fn_1_6F4, NULL };
u32 lbl_1_data_E0[2] = { 0xB00013, 0xB00006 };
f32 lbl_1_data_E8 = 980.665f;
f32 lbl_1_data_140 = 980.665f;

void ObjectSetup(void)
{
    OSReport(lbl_1_data_28);
    memset(&lbl_1_bss_0, 0, sizeof(M713WORK));
    fn_1_100();
    MgSeqCreate(&lbl_1_data_0);
    MgSeqModeHookAdd(MGSEQ_MODE_START_END, fn_1_31C);
}

void fn_1_100(void)
{
    M713GAME *game = __nw__FUl(sizeof(M713GAME));

    if (game) {
        game = fn_1_588(game);
    }
}

void fn_1_144(s16 mode, s16 frame)
{
    MgSeqModeNext();
}

void fn_1_164(s16 mode, s16 frame) { }
void fn_1_168(s16 mode, s16 frame) { }
void fn_1_16C(s16 mode, s16 frame) { }
void fn_1_170(s16 mode, s16 frame) { }
void fn_1_174(s16 mode, s16 frame) { }
void fn_1_178(s16 mode, s16 frame) { }
void fn_1_17C(s16 mode, s16 frame) { }

void fn_1_B3C4(void);

/* Close phase: delete every object, kill the timers and sound. */
void fn_1_180(s16 mode, s16 frame)
{
    M713GAME *game = lbl_1_bss_0.game;
    u8 multi;
    u8 m0;
    u8 m1;
    void *stage;
    s32 i;
    s32 j;
    s32 k;

    m0 = game->multi;
    m1 = m0;
    multi = m1;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_0.players[i]) {
            fn_1_2ADC(lbl_1_bss_0.players[i], 1);
        }
    }
    for (j = 0; j < 5; j++) {
        if (lbl_1_bss_0.objs[j]) {
            fn_1_63F0(lbl_1_bss_0.objs[j], 1);
        }
    }
    if (lbl_1_bss_0.ext) {
        fn_1_7534(lbl_1_bss_0.ext, 1);
    }
    stage = lbl_1_bss_0.stage;
    if (stage) {
        fn_1_A54C(stage);
    }
    fn_1_628(lbl_1_bss_0.game, 1);
    fn_1_B3C4();
    if (lbl_1_bss_0.timer) {
        MgTimerKill(lbl_1_bss_0.timer);
    }
    if (multi) {
        for (k = 0; k < 4; k++) {
            MgTimerKill(lbl_1_bss_0.timers[k]);
        }
    }
    GMesClose();
    HuAudAllStop();
}

/* START_END hook: start the timers once the countdown has finished. */
void fn_1_31C(s16 mode, s16 frame)
{
    s32 f = MgSeqFrameNoGet();
    M713GAME *game;
    s32 i;

    if (f == 0) {
        if (lbl_1_bss_0.timer) {
            MgTimerModeOnSet(lbl_1_bss_0.timer, 1);
        }
        game = lbl_1_bss_0.game;
        if (game->multi) {
            for (i = 0; i < 4; i++) {
                MgTimerModeOnSet(lbl_1_bss_0.timers[i], 2);
                MgScoreBoxDispSet(lbl_1_bss_0.boxes[i], 1);
            }
        }
    }
}

/* Add an object to the registry (50 max). */
void fn_1_3EC(void *obj)
{
    if (lbl_1_bss_0.listCnt < 50) {
        lbl_1_bss_0.list[lbl_1_bss_0.listCnt++] = obj;
    }
}

void *fn_1_53C(void *obj, s16 del);

/* Delete every registered object (newest first) and clear the registry. */
void fn_1_42C(void)
{
    s32 i;

    for (i = lbl_1_bss_0.listCnt - 1; i >= 0; i--) {
        fn_1_53C(lbl_1_bss_0.list[i], 1);
    }
    lbl_1_bss_0.listCnt = 0;
}

/* Number of players with a nonzero group among indices 0..max. */
s32 fn_1_49C(s32 max)
{
    s32 n = 0;
    s32 i;

    for (i = 0; i <= max; i++) {
        if (GwPlayerConf[i].grp != 0) {
            n++;
        }
    }
    return n;
}

/* Base constructor body. */
static inline void M713BaseInit(M713BASE *self)
{
    self->obj = NULL;
    fn_1_3EC(self);
}

/* Base class constructor: registers the object. */
#pragma dont_inline on
void *fn_1_4F4(M713BASE *self)
{
    self->obj = NULL;
    if (lbl_1_bss_0.listCnt < 50) {
        lbl_1_bss_0.list[lbl_1_bss_0.listCnt++] = self;
    }
    return self;
}
#pragma dont_inline reset

/* Base class destructor. */
#pragma dont_inline on
void *fn_1_53C(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_A54C(self);
        }
    }
    return self;
}
#pragma dont_inline reset

static inline void *M713DtorNop(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_A54C(self);
        }
    }
    return self;
}

M713GAME *fn_1_588(M713GAME *game)
{
    M713BaseInit((M713BASE *)game);
    game->vtbl = lbl_1_data_D0;
    memset(&game->anim, 0, 0x5C);
    // MATCH HACK
    asm {
        opword 0x7FE3FB78
        opword 0x81830064
        lwz r12, 8(r12)
        mtctr r12
        bctrl
    }
    return game;
}

M713GAME *fn_1_628(M713GAME *game, s16 del)
{
    s32 i;
    s32 j;

    if (game) {
        game->vtbl = lbl_1_data_D0;
        Hu3DModelHookReset(game->obj->mdlId[10]);
        for (i = 0; i < 313; i++) {
            Hu3DModelKill(game->obj->mdlId[i]);
        }
        for (j = 0; j < 2; j++) {
            HuSprAnimKill(game->anim[j]);
        }
        M713DtorNop(game, 0);
        if (del > 0) {
            fn_1_A54C(game);
        }
    }
    return game;
}

/* Class A object (bss_0.objs[]): owns a sub object, a model holder and three models. */
struct M713ObjA_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ M713DELEGATE state;
    /* 0x14 */ s16 p0;
    /* 0x16 */ s16 p1;
    /* 0x18 */ s16 p2;
    /* 0x1A */ s16 mdl[3];
    /* 0x20 */ s16 mdlIn[3];
    /* 0x26 */ s16 no;
    /* 0x28 */ Vec pos;
    /* 0x34 */ Vec rot;
    /* 0x40 */ Vec vel;
    /* 0x4C */ s16 light;
    /* 0x4E */ u8 unk4E[0x50 - 0x4E];
    /* 0x50 */ f32 scale;
    /* 0x54 */ f32 timer;
    /* 0x58 */ f32 timerEnd;
    /* 0x5C */ void *args[2];
    /* 0x64 */ M713DRAW *holder;
    /* 0x68 */ u8 unk68[4];
    /* 0x6C */ M713FXHOST *sub;
    /* 0x70 */ M713VFUNC *vtbl;
};

/* Class B object (bss_0.ext). */
struct M713ObjB_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ M713COL col;
    /* 0x58 */ M713DELEGATE state;
    /* 0x64 */ Vec pos;
    /* 0x70 */ Vec rot;
    /* 0x7C */ Vec tgt;
    /* 0x88 */ f32 speed;
    /* 0x8C */ s16 sector;
    /* 0x8E */ s16 unk8E;
    /* 0x90 */ s16 mdl;
    /* 0x92 */ s16 mot[2];
    /* 0x96 */ s16 unk96;
    /* 0x98 */ void *anim;
    /* 0x9C */ M713DRAW *holder;
    /* 0xA0 */ M713VFUNC *vtbl;
};

typedef struct M713Plain_s {
    /* 0x00 */ u8 unk0[0x54];
    /* 0x54 */ struct { u8 b[4]; } sub54;
} M713PLAIN;

void fn_1_2B70(M713PLAYER *self);
void fn_1_6490(M713OBJA *self);
void fn_1_75B8(M713OBJB *self);
void *fn_1_D18C(M713DRAW *self, s16 del);
void *fn_1_E0E8(struct M713FxHost_s *self, s16 del);

M713VFUNC lbl_1_data_134[3] = { NULL, NULL, (M713VFUNC)fn_1_2B70 };
M713VFUNC lbl_1_data_204[3] = { NULL, NULL, (M713VFUNC)fn_1_75B8 };
M713VFUNC lbl_1_data_210[4] = { NULL, NULL, (M713VFUNC)fn_1_6490, NULL };

/* ---- Job r1g1x1 ---- */
HUPROCESS *MgActorObjectSetup(void);
void MgActorColMapInit(s16 *mdlId, s16 mdlNum, s32 bodyMax);
void fn_1_1AC4(OMOBJ *obj);
void fn_1_B118(void);
void fn_1_B44C(s32 dataNum);
f32 fn_1_9A24(f32 x, f32 y);
/* C bodies of the C++ constructors M713Player::M713Player and M713ObjA::M713ObjA (mangled names, called through new in fn_1_6F4). */
M713PLAYER *__ct__10M713PlayerFlls(M713PLAYER *self, s32 idx, s32 arg, s16 no);
M713OBJA *__ct__8M713ObjAFsPsPsPPvPstruct(M713OBJA *self, s16 no, s16 *param, s16 *mdls, void **args, Vec *pos);

/* Number of grouped players among the first idx + 1. */
static inline s32 M713GrpCount(s32 idx)
{
    s32 n = 0;
    s32 j;

    for (j = 0; j <= idx; j++) {
        if (GwPlayerConf[j].grp != 0) {
            n++;
        }
    }
    return n;
}


extern char lbl_1_data_60[];
extern char lbl_1_data_6E[];
extern char lbl_1_data_7B[];
extern char lbl_1_data_8A[];
extern char lbl_1_data_98[16];
/* Per-player box positions (x, y pairs) for the 4-player score timers. */
static const f32 m713PlayerPosTbl[8] = { 70.0f, 24.0f, 472.0f, 24.0f, 70.0f, 384.0f, 472.0f, 384.0f };

/* Compiled as C++ (like m723dll fn_1_888). */
#pragma cplusplus on
/* C++ views of the objects fn_1_6F4 creates with new. */
struct M713Stage {
    /* 0x00 */ M713STAGE base;

    M713Stage() { base.listCnt = 0; }
};

struct M713Player {
    /* 0x00 */ M713PLAYER base;

    M713Player(s32 idx, s32 arg, s16 no);
};

struct M713ObjA {
    /* 0x00 */ M713OBJA base;

    M713ObjA(s16 no, s16 *param, s16 *mdls, void **args, Vec *pos);
};

static inline void M713PlayerComSet(M713PLAYER *pl)
{
    pl->subBC.com = 1;
}

static inline void M713ObjATimerEndSet(M713OBJA *obj, f32 t)
{
    obj->timerEnd = t;
}

extern "C" {
/* Game init (vtbl[2]): timers, score boxes, lights, the arena models and motions, players and class A objects. */
void fn_1_6F4(M713GAME *game)
{
    s16 box;
    s16 lightId;
    s16 colMdl[1];
    Vec shadowPos;
    Vec shadowUp;
    Vec shadowTgt;
    f32 speed;
    s32 i3;
    s32 i2;
    s32 idx;
    Vec v;
    s32 cnt;
    s32 last;

    lbl_1_bss_0.man = (OMOBJMAN *)MgActorObjectSetup();
    game->obj = omAddObjEx(lbl_1_bss_0.man, 0x6B, 313, 3, -1, fn_1_1AC4);
    game->obj->work[0] = (u32)game;
    lbl_1_bss_0.game = game;
    lbl_1_bss_0.stage = (M713STAGE *)new M713Stage;
    game->bgm = -1;
    game->multi = _CheckFlag(0x30002) != 0;
    if (!game->multi) {
        lbl_1_bss_0.timer = MgTimerCreate(0);
        MgTimerParamSet(lbl_1_bss_0.timer, 1800, 0, 0);
        MgTimerPosSet(lbl_1_bss_0.timer, 524.0f, 61.0f);
    } else {
        s32 i;

        for (i = 0; i < 4; i++) {
            MGTIMER *timer = MgTimerCreate(2);

            MgTimerPosSet(timer, 24.0f + (17.0f + m713PlayerPosTbl[i * 2]), 8.0f + (36.0f + m713PlayerPosTbl[i * 2 + 1]));
            MgTimerParamSet(timer, 0, 3600, 0);
            MgScoreBoxDispSet(timer->boxId, 0);
            timer->boxDispF = 0;
            lbl_1_bss_0.timers[i] = timer;
            box = MgScoreBoxCreateChar(140, 48, GwPlayerConf[i].charNo);
            MgScoreBoxPosSet(box, (s16)m713PlayerPosTbl[i * 2] + 17, (s16)m713PlayerPosTbl[i * 2 + 1] + 36);
            MgScoreBoxCharColorSet(box, i);
            MgScoreBoxDispSet(box, 0);
            lbl_1_bss_0.boxes[i] = box;
        }
        lbl_1_bss_0.timer = MgTimerCreate(0);
        MgTimerParamSet(lbl_1_bss_0.timer, 3600, 0, 0);
        MgTimerPosSet(lbl_1_bss_0.timer, 288.0f, 419.0f);
    }
    fn_1_B118();
    Hu3DLighInit();
    lightId = Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, 0.0f, -1.0f, -1.0f, 128, 128, 128);
    Hu3DGLightInfinitytSet(lightId);
    shadowPos.x = 0.0f;
    shadowPos.y = 10000.0f;
    shadowPos.z = 0.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTgt.x = 0.0f;
    shadowTgt.y = 0.0f;
    shadowTgt.z = -0.1f;
    Hu3DShadowCreate(8.5f, 5000.0f, 13000.0f);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTgt);
    idx = 0;
    game->obj->mdlId[idx] = colMdl[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5C000E, 0x10000000, 2));
    Hu3DModelAttrSet(game->obj->mdlId[idx], 1);
    MgActorColMapInit(colMdl, 1, 40);
    idx = 1;
    game->obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5C0001, 0x10000000, 2));
    Hu3DModelLayerSet(game->obj->mdlId[idx], 2);
    Hu3DModelShadowMapSet(game->obj->mdlId[idx]);
    {
        s32 dataNo[10] = { 0x5C0000, 0x5C0004, 0x5C0005, 0x5C0006, 0x5C0007, 0x5C0008, 0x5C0009, 0x5C000A, 0x5C000C, 0x5C0002 };
        s32 i;

        for (i = 0; i < 10; i++) {
            idx = i + 2;
            game->obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(dataNo[i], 0x10000000, 2));
            Hu3DModelAttrSet(game->obj->mdlId[idx], 0x40000001);
            Hu3DModelLayerSet(game->obj->mdlId[idx], 2);
        }
    }
    idx = 16;
    game->obj->mdlId[idx] = Hu3DModelLink(game->obj->mdlId[8]);
    Hu3DModelAttrSet(game->obj->mdlId[idx], 0x40000001);
    Hu3DModelLayerSet(game->obj->mdlId[idx], 2);
    Hu3DModelPosSet(game->obj->mdlId[idx], 0.0f, 100.0f, 0.0f);
    speed = 0.25f;
    Hu3DMotionSpeedSet(game->obj->mdlId[idx], speed);
    Hu3DModelShadowSet(game->obj->mdlId[10]);
    Hu3DModelPosSet(game->obj->mdlId[10], 0.0f, 0.0f, 5000.0f);
    {
        char *names[5] = { lbl_1_data_60, lbl_1_data_6E, lbl_1_data_7B, lbl_1_data_8A, lbl_1_data_98 };
        s32 counts[5] = { 18, 18, 18, 18, 18 };
        s32 k = 0;
        cnt = 0;
        last = 89;

        idx = 17;
        game->obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5C0019, 0x10000000, 2));
        Hu3DModelAttrSet(game->obj->mdlId[idx], 1);
        for (i3 = 0; i3 <= last; i3++) {
            idx = i3 + 18;
            if (i3 == 0) {
                game->obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5C000D, 0x10000000, 2));
            } else {
                game->obj->mdlId[idx] = Hu3DModelLink(game->obj->mdlId[18]);
            }
            Hu3DModelAttrSet(game->obj->mdlId[idx], 0x40000001);
            Hu3DModelLayerSet(game->obj->mdlId[idx], 2);
            Hu3DModelObjPosGet(game->obj->mdlId[17], names[k], &v);
            Hu3DModelPosSetV(game->obj->mdlId[idx], &v);
            Hu3DMotionTimeSet(game->obj->mdlId[idx], (k * 4 + (i3 % counts[k]) * 180 / counts[k]) % 180);
            if (k == 1 || k == 2 || k == 3) {
                v.z -= 50.0f;
                Hu3DModelPosSetV(game->obj->mdlId[idx], &v);
                Hu3DModelScaleSet(game->obj->mdlId[idx], 2.0f, 2.0f, 2.0f);
            }
            if (++cnt >= counts[k]) {
                k++;
                cnt = 0;
            }
        }
    }
    {
        f32 ang[4] = { -144.0f, -72.0f, 72.0f, 144.0f };
        Mtx mtx;
        s32 i;

        Hu3DModelShadowMapSet(game->obj->mdlId[11]);
        for (i = 0; i < 4; i++) {
            idx = i + 12;
            game->obj->mdlId[idx] = Hu3DModelLink(game->obj->mdlId[11]);
            Hu3DModelAttrSet(game->obj->mdlId[idx], 0x40000001);
            Hu3DModelLayerSet(game->obj->mdlId[idx], 2);
            Hu3DModelShadowMapSet(game->obj->mdlId[idx]);
            PSMTXRotRad(mtx, 'y', 0.017453292f * ang[i]);
            Hu3DModelMtxSet(game->obj->mdlId[idx], &mtx);
        }
    }
    Vec pos;
    {
        s32 dataNo[5] = { 0x5C0013, 0x5C0014, 0x5C000F, 0x5C0003, 0x5C000B };
        s32 i;

        for (i = 0; i < 5; i++) {
            idx = i + 108;
            game->obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(dataNo[i], 0x10000000, 2));
            Hu3DModelAttrSet(game->obj->mdlId[idx], 1);
        }
    }
    {
        s32 i;

        idx = 110;
        i = 0;
        game->obj->mtnId[i] = Hu3DJointMotion(game->obj->mdlId[idx], HuDataSelHeapReadNum(0x5C0010, 0x10000000, 2));
        i = 1;
        game->obj->mtnId[i] = Hu3DJointMotion(game->obj->mdlId[idx], HuDataSelHeapReadNum(0x5C0011, 0x10000000, 2));
        i = 2;
        game->obj->mtnId[i] = Hu3DJointMotion(game->obj->mdlId[idx], HuDataSelHeapReadNum(0x5C0012, 0x10000000, 2));
    }
    {
        f32 baseY[2] = { -3000.0f, 2500.0f };
        s32 total = 200;
        s32 half = total / 2;
        s32 i;

        for (i = 0; i <= total; i++) {
            f32 x;
            f32 y;
            f32 z;
            f32 d;
            f32 tpLvl;
            s32 sel;

            idx = i + 112;
            if (i > 0) {
                game->obj->mdlId[idx] = Hu3DModelLink(game->obj->mdlId[112]);
            }
            Hu3DModelAttrReset(game->obj->mdlId[idx], 1);
            Hu3DModelAttrSet(game->obj->mdlId[idx], 0x40000001);
            Hu3DModelLayerSet(game->obj->mdlId[idx], 2);
            if (i > half) {
                sel = 0;
            } else {
                sel = 1;
            }
            y = baseY[sel] + (-200.0f + 400.0f * frandf());
            do {
                x = -9000.0f + 18000.0f * frandf();
                z = -9000.0f + 18000.0f * frandf();
                d = fn_1_9A24(x, z);
            } while (d > 9000.0f);
            Hu3DModelPosSet(game->obj->mdlId[idx], x, y, z);
            tpLvl = 0.3 + 0.5 * (9000.0f - d) / 9000.0;
        Hu3DModelTPLvlSet(game->obj->mdlId[idx], tpLvl);
        }
    }
    {
        s32 k;

        for (k = 0; k < 10; k++) {
            game->shake[k] = 1.5f * frandf();
        }
    }
    {
        s32 dataNo[2] = { 0x5C0015, 0x5C0016 };
        s32 i;

        for (i = 0; i < 2; i++) {
            game->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(dataNo[i], 0x10000000, 2));
            HuSprAnimLock(game->anim[i]);
        }
    }
    for (i2 = 0; i2 < 4; i2++) {
        s32 n = M713GrpCount(i2);

        lbl_1_bss_0.players[i2] = (M713PLAYER *)new M713Player(i2, n, (s16)GwPlayerConf[i2].dif); // MATCH HACK
        if (GwPlayerConf[i2].iscom != 0) {
            M713PlayerComSet(lbl_1_bss_0.players[i2]);
        }
    }
    {
        f32 ang[5] = { -144.0f, -72.0f, 0.0f, 72.0f, 144.0f };
        s16 param[4] = { 0, 0, 0, 0 };
        s32 i;

        param[0] = game->obj->mdlId[110];
        param[1] = game->obj->mdlId[108];
        param[2] = game->obj->mdlId[109];
        param[3] = game->obj->mdlId[111];
        {
            void *args[2] = { NULL, NULL };

            args[0] = game->anim[0];
            args[1] = game->anim[1];
            for (i = 0; i < 5; i++) {
                f32 sx = -1050.0 * sin(3.141592653589793 * ang[i] / 180.0);
                f32 cx = -1050.0 * cos(3.141592653589793 * ang[i] / 180.0);

                pos.x = sx;
                pos.y = 500.0f;
                pos.z = cx;
                lbl_1_bss_0.objs[i] = (M713OBJA *)new M713ObjA(i, param, game->obj->mtnId, args, &pos);
            }
        }
    }
    {
        f32 start[5] = { 0.0f, 4.0f, 8.0f, 12.0f, 16.0f };
        s32 n = 5;
        s32 sel;
        s32 c;

        for (c = 0; c < 5; c++) {
            f32 t;
            s32 j;

            sel = frand() % n;
            t = start[sel] + 2.0f * frandf();

            M713ObjATimerEndSet((M713OBJA *)lbl_1_bss_0.objs[c], t);
            for (j = sel; j < n - 1; j++) {
                start[j] = start[j + 1];
            }
            n--;
        }
    }
    fn_1_B44C(0x5C0017);
    fn_1_B44C(0x5C0018);
    game->ready = 0;
}

}
#pragma cplusplus reset

/* Player destructor. */
void *fn_1_2ADC(M713PLAYER *self, s16 del)
{
    if (self) {
        self->vtbl = lbl_1_data_134;
        Hu3DLLightKill(self->mdl, self->light);
        if (&self->subBC) {
            M713DtorNop(&self->subBC.col, 0);
        }
        M713DtorNop(&self->col, 0);
        fn_1_53C(self, 0);
        if (del > 0) {
            fn_1_A54C(self);
        }
    }
    return self;
}

void *fn_1_2A84(M713PLAIN *self, s16 del)
{
    if (self) {
        M713DtorNop(&self->sub54, 0);
        if (del > 0) {
            fn_1_A54C(self);
        }
    }
    return self;
}

typedef struct M713Hook_s M713HOOK;
typedef struct M713HookEv_s M713HOOKEV;
u8 fn_1_4134(M713HOOK *self, M713HOOKEV *ev);
extern f32 lbl_1_rodata_278[49][2];
extern f32 lbl_1_rodata_48C[8];
extern s32 lbl_1_rodata_4DC[8];
extern s32 lbl_1_rodata_4FC[4];
void fn_1_3248(OMOBJ *obj);
extern M713DELEGATE lbl_1_data_F8;
extern u32 lbl_1_data_E0[2];

/* Player init (vtbl[2]): object, MGPLAYER, model/light setup, collision shape in the stage list, motions, AI state. */
void fn_1_2B70(M713PLAYER *self)
{
    M713ACTORPARAM param;
    M713COL *col;
    s32 i;

    self->obj = omAddObjEx(lbl_1_bss_0.man, 0x6A, 0, 0, -1, fn_1_3248);
    self->obj->work[0] = (u32)self;
    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = self->arg6C;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = fn_1_4134;
    param.correctHook = NULL;
    self->mgPlayer = MgPlayerCreate(self->idx, &param, 16, 1, -29, NULL);
    self->mdl = self->mgPlayer->actor->mdl;
    self->charNo = self->mgPlayer->charNo;
    MgPlayerVibrateCreate(self->mgPlayer);
    {
        f32 posX[4] = { -300.0f, 300.0f, -300.0f, 300.0f };
        f32 posZ[4] = { -300.0f, -300.0f, 300.0f, 300.0f };

        self->pos.x = posX[self->idx];
        self->pos.y = 1500.0f;
        self->pos.z = posZ[self->idx];
    }
    MgActorPosSet(self->mgPlayer->actor, &self->pos);
    self->prev.x = self->pos.x;
    self->prev.y = self->pos.y;
    self->prev.z = self->pos.z;
    Hu3DModelLayerSet(self->mdl, 0);
    Hu3DModelShadowSet(self->mdl);
    Hu3DModelAmbSet(self->mdl, 0.5f, 0.5f, 0.5f);
    self->light = Hu3DLLightCreate(self->mdl, 0.0f, 1000.0f, 100.0f, 0.0f, 0.0f, 1.0f, 0x88, 0x88, 0x88);
    Hu3DLLightInfinitytSet(self->mdl, self->light);
    Hu3DLLightStaticSet(self->mdl, self->light, 1);
    CharEffectLayerSet(2);
    MgPlayerDespawn(self->mgPlayer);
    {
        f32 posY[4] = { 4800.0f, 4900.0f, 5000.0f, 5100.0f };
        Vec mpos;

        mpos.x = 0.0f;
        mpos.y = 0.0f;
        mpos.z = posY[self->idx];
        Hu3DModelPosSetV(self->mdl, &mpos);
    }
    Hu3DModelRotSet(self->mdl, 0.0f, 180.0f, 0.0f);
    self->col.active = 1;
    self->col.bit = lbl_1_rodata_4FC[self->idx];
    self->col.shape = 0;
    self->col.mask = 0x3F0;
    self->col.hit = 0;
    self->col.rot.x = 40.0f;
    self->col.trans.x = self->pos.x;
    self->col.trans.y = self->pos.y;
    self->col.trans.z = self->pos.z;
    col = (M713COL *)self;
    if (col) {
        col = (M713COL *)((u8 *)col + 8);
    }
    {
        M713COL *p = col;
        M713STAGE *st = lbl_1_bss_0.stage;

        if (st->listCnt < 50) {
            st->list[st->listCnt++] = p;
        }
    }
    self->target = -1;
    for (i = 0; i < 2; i++) {
        (&self->deadMot)[i] = CharMotionCreate(self->charNo, lbl_1_data_E0[i]);
    }
    CharMotionDataClose(self->charNo);
    self->subBC.com = 0;
    self->subBC.level = frand() & 1;
    self->subBC.inStk[0] = self->subBC.inStk[1] = 0.0f;
    self->subBC.btn[0] = self->subBC.btn[0] = 0;
    self->subBC.curAttr = 0;
    self->subBC.trackF = 0;
    self->subBC.tgtF = 0;
    self->subBC.swingDir = 0;
    self->subBC.fixed = 0;
    self->subBC.swingCnt = 0;
    self->subBC.idx = (u32)frand() % 49;
    self->subBC.tgt.x = lbl_1_rodata_278[self->subBC.idx][0];
    self->subBC.tgt.y = 0.0f;
    self->subBC.tgt.z = lbl_1_rodata_278[self->subBC.idx][1];
    self->subBC.wait = lbl_1_rodata_4DC[0] + (u32)frand() % lbl_1_rodata_4DC[1];
    self->subBC.follow = -1;
    self->subBC.wait2 = 0;
    self->subBC.swing = 120.0f;
    self->subBC.nearMask = self->subBC.dangerMask = 0;
    self->subBC.col.rot.x = lbl_1_rodata_48C[self->subBC.no * 2]
        + frandf() * (lbl_1_rodata_48C[self->subBC.no * 2 + 1] - lbl_1_rodata_48C[self->subBC.no * 2]);
    self->subBC.col.trans.x = self->pos.x;
    self->subBC.col.trans.y = self->pos.y;
    self->subBC.col.trans.z = self->pos.z;
    self->subBC.radius = 11.2f + 2.0f * self->subBC.col.rot.x;
    {
        M713DELEGATE next = lbl_1_data_F8;

        self->state = next;
    }
}

/* Switch to motion `mot` (unless already playing and not forced). */
void fn_1_3190(M713PLAYER *self, u32 mot, u8 force, u8 once, f32 shift)
{
    u32 attr;

    if (self->curMot == mot && !force) {
        return;
    }
    CharModelAttrSet(self->charNo, 0x40000002);
    if (!once) {
        attr = 0x40000001;
    } else {
        attr = 0;
    }
    CharMotionShiftSet(self->charNo, mot, 0.0f, shift, attr);
    self->curMot = mot;
}

/* Object with the COM stick state: inStk[2] at 0xC4, comAng at 0xD4. */
typedef struct M713Com_s {
    /* 0x00 */ u8 unk0[0xC4];
    /* 0xC4 */ f32 inStk[2];
    /* 0xCC */ u8 unkCC[0xD4 - 0xCC];
    /* 0xD4 */ f32 comAng;
} M713COM;

void fn_1_9984(f32 *angle);

void *fn_1_63F0(M713OBJA *self, s16 del)
{
    if (self) {
        self->vtbl = lbl_1_data_210;
        fn_1_E0E8(self->sub, 1);
        fn_1_D18C(self->holder, 1);
        Hu3DLLightKill(self->mdl[0], self->light);
        Hu3DModelKill(self->mdl[0]);
        Hu3DModelKill(self->mdl[1]);
        Hu3DModelKill(self->mdl[2]);
        fn_1_53C(self, 0);
        if (del > 0) {
            fn_1_A54C(self);
        }
    }
    return self;
}

void *fn_1_7534(M713OBJB *self, s16 del)
{
    if (self) {
        self->vtbl = lbl_1_data_204;
        fn_1_D18C(self->holder, 1);
        Hu3DModelKill(self->mdl);
        M713DtorNop(&self->col, 0);
        fn_1_53C(self, 0);
        if (del > 0) {
            fn_1_A54C(self);
        }
    }
    return self;
}

/* Small class helpers: object callbacks, hook thunks and destructors. */
typedef struct M713Part_s M713PART;
void fn_1_6994(M713OBJA *self);
void fn_1_78F0(M713OBJB *self);
void fn_1_DD8C(M713PART *self);
void fn_1_E65C(M713FXHOST *self);
void fn_1_FBA0(M713FX *self);
void fn_1_D234(M713DRAW *self, Mtx *mtx);
void fn_1_ECC4(M713FXHOST *self, Mtx *mtx);

/* Object callback: update the class stored in work[0]. */
void fn_1_3284(M713PLAYER *self);

void fn_1_3248(OMOBJ *obj)
{
    M713PLAYER *self = (M713PLAYER *)obj->work[0];

    fn_1_3284(self);
}

void fn_1_6958(OMOBJ *obj)
{
    M713OBJA *self = (M713OBJA *)obj->work[0];

    fn_1_6994(self);
}

void fn_1_78B4(OMOBJ *obj)
{
    M713OBJB *self = (M713OBJB *)obj->work[0];

    fn_1_78F0(self);
}

void fn_1_DD50(OMOBJ *obj)
{
    M713PART *self = (M713PART *)obj->work[0];

    fn_1_DD8C(self);
}

void fn_1_E620(OMOBJ *obj)
{
    M713FXHOST *self = (M713FXHOST *)obj->work[0];

    fn_1_E65C(self);
}

void fn_1_FB64(OMOBJ *obj)
{
    void *self = (void *)obj->work[0];

    fn_1_FBA0(self);
}

/* Hu3D hook callbacks: the hook data is the class at model + 0x120. */
void fn_1_D1F0(HU3DMODEL *model, Mtx *mtx)
{
    void *self = model->hookData;

    fn_1_D234(self, mtx);
}

void fn_1_EC80(HU3DMODEL *model, Mtx *mtx)
{
    M713FXHOST *self = model->hookData;

    fn_1_ECC4(self, mtx);
}

/* Destructor of a class with no members of its own. */
void *fn_1_620C(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_A54C(self);
        }
    }
    return self;
}

/* Destructor of a class that owns one model. */
void *fn_1_D18C(M713DRAW *self, s16 del)
{
    if (self) {
        Hu3DModelKill(self->mdl);
        fn_1_53C(self, 0);
        if (del > 0) {
            fn_1_A54C(self);
        }
    }
    return self;
}

/* Empty virtual slot (after the model destructor). */
void fn_1_D1EC(void) { }

/* Empty virtual slots. */
void fn_1_38E8(void) { }
void fn_1_7494(void) { }
void fn_1_EB3C(void) { }

void fn_1_5AEC(M713PLAYER *self);
u8 fn_1_47FC(M713PLAYER *self);
void fn_1_4CD4(M713PLAYER *self);
void fn_1_515C(M713PLAYER *self);
void fn_1_5B54(M713PLAYER *self);
void fn_1_5FD8(M713PLAYER *self);
u8 fn_1_43C4(M713PLAYER *self);
void fn_1_4E58(M713PLAYER *self);
void fn_1_5DAC(M713COM *self);
void fn_1_55B4(M713PLAYER *self);

/* Setters of a big class (size > 0x484): a position, a scale, and a byte flag block. */
typedef struct M713Big_s {
    /* 0x000 */ u8 unk0[0x41C];
    /* 0x41C */ Vec pos;
    /* 0x428 */ u8 unk428[0x434 - 0x428];
    /* 0x434 */ f32 scale;
    /* 0x438 */ u8 unk438[0x45C - 0x438];
    /* 0x45C */ u8 flags[4];
} M713BIG;

void fn_1_EBD4(M713BIG *self, Vec *pos)
{
    self->pos.x = pos->x;
    self->pos.y = pos->y;
    self->pos.z = pos->z;
}

void fn_1_EBF0(M713BIG *self, f32 scale)
{
    self->scale = scale;
}

void fn_1_EC5C(M713BIG *self, u8 *flags)
{
    self->flags[0] = flags[0];
    self->flags[1] = flags[1];
    self->flags[2] = flags[2];
    self->flags[3] = flags[3];
}

typedef struct M713Pos_s {
    /* 0x00 */ u8 unk0[0x78];
    /* 0x78 */ Vec pos;
} M713POS;

#pragma dont_inline on
void fn_1_F5C8(M713POS *self, Vec *pos)
{
    self->pos.x = pos->x;
    self->pos.y = pos->y;
    self->pos.z = pos->z;
}
#pragma dont_inline reset

void fn_1_61D0(void)
{
    lbl_1_bss_120[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_E8);
}

void fn_1_1B00(M713GAME *game);
void fn_1_2114(M713GAME *game);
void fn_1_2754(M713GAME *game);
void fn_1_2808(M713GAME *game);
void fn_1_ADBC(M713STAGE *stage);
void fn_1_B53C(s16 idx);
u8 fn_1_B6F8(void);
void fn_1_B694(void);
void fn_1_BAF8(void);
void fn_1_BDC8(Vec eye, Vec target);
void fn_1_8E64(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_9080(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_92E4(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_9560(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t);

/* Object callback of the game manager: run the state machine. */
void fn_1_1AC4(OMOBJ *obj)
{
    M713GAME *game = (M713GAME *)obj->work[0];

    fn_1_1B00(game);
}

/* Game manager update, one branch per sequencer phase. */
/* One intro camera keyframe: eye and look-at paths (start, end) and the control points of the curve type. */
typedef struct M713CamKey_s {
    /* 0x00 */ f32 frames; /* duration */
    /* 0x04 */ s32 type; /* 0 linear, 1 ease in, 2 ease out, 3 bezier */
    /* 0x08 */ Vec eyeA;
    /* 0x14 */ Vec eyeB;
    /* 0x20 */ Vec tgtA;
    /* 0x2C */ Vec tgtB;
    /* 0x38 */ Vec eyeC;
    /* 0x44 */ Vec tgtC;
} M713CAMKEY;

const M713CAMKEY lbl_1_rodata_10[2] = {
    { 300.0f, 0, { 0.0f, 1500.0f, 2000.0f }, { 0.0f, 1500.0f, -2000.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
    { 1500.0f, 3, { 0.0f, 3000.0f, -2000.0f }, { -5000.0f, 100.0f, -5000.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 30.0f, 0.0f }, { 0.0f, -3000.0f, -4000.0f }, { 0.0f, 45.0f, 0.0f } },
};

/* PREWIN camera path: eye start, target start, eye end, target end. */
const Vec lbl_1_rodata_B0[4] = {
    { 0.0f, 1372.2214f, 1960.0459f },
    { 4.88896084f, 202.6667f, 22.222382f },
    { 0.0f, 492.0f, 939.0f },
    { 0.0f, 150.0f, 0.0f },
};

void fn_1_1B00(M713GAME *game)
{
    Vec eye;
    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            switch (game->state) {
                case 0:
                    if (MgSeqFrameNoGet() == 0) {
                        fn_1_B53C(0);
                        MgSeqModeChangeOff();
                        HuAudFXPlay(0x55C);
                        game->state++;
                    }
                    break;
                case 1:
                    if (MgSeqFrameNoGet() == 100) {
                        game->fxId = HuAudFXPlay(0x55D);
                    }
                    if (fn_1_B6F8() == 1) {
                        fn_1_B53C(1);
                        game->ready = 1;
                        HuAudFXPlay(0x568);
                        game->state++;
                    }
                    break;
                case 2:
                    if (fn_1_B6F8() == 1) {
                        fn_1_B694();
                        fn_1_BAF8();
                        game->state = 0;
                        MgSeqModeNext();
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_START:
            if (game->bgm == -1 && MgSeqFrameNoGet() == 3) {
                game->bgm = HuAudBGMPlay(0x38);
            }
            break;
        case MGSEQ_MODE_MAIN:
            fn_1_ADBC(lbl_1_bss_0.stage);
            if (!game->multi) {
                fn_1_2754(game);
            } else {
                fn_1_2808(game);
            }
            break;
        case MGSEQ_MODE_FINISH:
            {
                s32 frame;

                if (game->bgm != -1 && (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10)) {
                    HuAudSStreamFadeOut(game->bgm, 1000);
                    game->unk34 = 0;
                    game->bgm = -1;
                }
                frame = MgSeqFrameNoGet();
                if (frame == 0) {
                    s32 score;

                    if (!game->multi) {
                        s16 win[4];
                        s32 i;
                        s32 j;
                        M713PLAYER *player;

                        game->winCnt = 0;
                        for (i = 0; i < 4; i++) {
                            s32 dead;

                            player = lbl_1_bss_0.players[i];
                            dead = player->dead;
                            if (dead == 0) {
                                s32 charNo;

                                game->order[game->winCnt++] = i;
                                charNo = player->charNo;
                                win[i] = charNo;
                                if (!_CheckFlag(0x10010)) {
                                    GwPlayer[i].mgCoinBonus = 10;
                                }
                            } else {
                                win[i] = -1;
                            }
                        }
                        for (j = 0; j < game->winCnt; j++) {
                            player = lbl_1_bss_0.players[game->order[j]];
                            switch (game->winCnt) {
                                case 1:
                                    player->rank = 0;
                                    break;
                                case 2:
                                    player->rank = j + 1;
                                    break;
                                case 3:
                                    player->rank = j + 3;
                                    break;
                                case 4:
                                    player->rank = j + 6;
                                    break;
                            }
                        }
                        MgSeqWinSet(win[0], win[1], win[2], win[3]);
                    } else {
                        s32 k;

                        for (k = 0; k < 4; k++) {
                            score = MgTimerValueGet(lbl_1_bss_0.timers[k]);
                            GwPlayer[k].mgScore = score;
                        }
                    }
                    if (lbl_1_bss_0.timer && lbl_1_bss_0.timer->stopF == 0) {
                        lbl_1_bss_0.timer->stopF = 1;
                        lbl_1_bss_0.timer->mode = 1;
                    }
                }
            }
            break;
        case MGSEQ_MODE_PREWIN:
            if (game->multi) {
                MgSeqModeNext();
            } else {
                s32 i;
                s32 frame;
                u8 allReady;

                fn_1_ADBC(lbl_1_bss_0.stage);
                if (game->winCnt == 0) {
                    MgSeqModeNext();
                } else {
                    allReady = 1;
                    for (i = 0; i < game->winCnt; i++) {
                        M713PLAYER *player = lbl_1_bss_0.players[game->order[i]];
                        s32 ready = player->ready;

                        if (ready == 0) {
                            allReady = 0;
                            break;
                        }
                    }
                    frame = MgSeqFrameNoGet();
                    if (frame <= 60) {
                        Vec target;

                        {
                            Vec r;
                            Vec a;
                            Vec b;
                            Vec *pb;
                            Vec *pa;

                            b = lbl_1_rodata_B0[2];
                            pb = &b;
                            a = lbl_1_rodata_B0[0];
                            pa = &a;
                            fn_1_8E64(&r, pa, pb, frame, 60);
                            eye.x = r.x;
                            eye.y = r.y;
                            eye.z = r.z;
                        }
                        {
                            Vec r;
                            Vec a;
                            Vec b;
                            Vec *pb;
                            Vec *pa;

                            b = lbl_1_rodata_B0[3];
                            pb = &b;
                            a = lbl_1_rodata_B0[1];
                            pa = &a;
                            fn_1_8E64(&r, pa, pb, frame, 60);
                            target.x = r.x;
                            target.y = r.y;
                            target.z = r.z;
                        }
                        fn_1_BDC8(eye, target);
                    }
                    if (allReady == 1 && frame >= 60) {
                        MgSeqModeNext();
                    }
                }
            }
            break;
        case MGSEQ_MODE_WINNER:
            if (game->multi) {
                MgSeqModeNext();
            }
            break;
        case MGSEQ_MODE_FADEOUT:
            if (MgSeqFrameNoGet() == 0) {
                HuAudFXFadeOut(game->fxId, 60);
            }
            break;
    }
    MgActorExec();
    fn_1_2114(game);
}


/* Intro camera: walks the keyframe table, shakes the arena models and moves the camera model (mdlId[10]). */
void fn_1_2114(M713GAME *game)
{
    Vec pos;
    Vec eye;
    Vec rot;
    const M713CAMKEY *key;

    {
        s32 max = 89;
        s32 i;

        for (i = 0; i <= max; i++) {
            s32 idx = i + 18;

            if (Hu3DMotionTimeGet(game->obj->mdlId[idx]) == 0.0f) {
                Hu3DMotionSpeedSet(game->obj->mdlId[idx], 0.5f + 0.8f * frandf());
            }
        }
    }
    {
        s32 max = 200;
        s32 j;

        for (j = 0; j <= max; j++) {
            s32 idx = j + 112;

            Hu3DModelPosGet(game->obj->mdlId[idx], &pos);
            pos.x += game->shake[j % 10];
            Hu3DModelPosSetV(game->obj->mdlId[idx], &pos);
        }
    }
    if (game->ready && game->introStep < 2) {
        game->introFrame++;
        key = &lbl_1_rodata_10[game->introStep];
        switch (key->type) {
            case 0:
                {
                    Vec r;
                    Vec a;
                    Vec b;
                    Vec *pb;
                    Vec *pa;

                    b = key->eyeB;
                    pb = &b;
                    a = key->eyeA;
                    pa = &a;
                    fn_1_8E64(&r, pa, pb, game->introFrame, (s32)key->frames);
                    eye.x = r.x;
                    eye.y = r.y;
                    eye.z = r.z;
                }
                {
                    Vec r;
                    Vec a;
                    Vec b;
                    Vec *pb;
                    Vec *pa;

                    b = key->tgtB;
                    pb = &b;
                    a = key->tgtA;
                    pa = &a;
                    fn_1_8E64(&r, pa, pb, game->introFrame, (s32)key->frames);
                    rot.x = r.x;
                    rot.y = r.y;
                    rot.z = r.z;
                }
                break;
            case 1:
                {
                    Vec r;
                    Vec a;
                    Vec b;
                    Vec *pb;
                    Vec *pa;

                    b = key->eyeB;
                    pb = &b;
                    a = key->eyeA;
                    pa = &a;
                    fn_1_9080(&r, pa, pb, game->introFrame, (s32)key->frames);
                    eye.x = r.x;
                    eye.y = r.y;
                    eye.z = r.z;
                }
                {
                    Vec r;
                    Vec a;
                    Vec b;
                    Vec *pb;
                    Vec *pa;

                    b = key->tgtB;
                    pb = &b;
                    a = key->tgtA;
                    pa = &a;
                    fn_1_9080(&r, pa, pb, game->introFrame, (s32)key->frames);
                    rot.x = r.x;
                    rot.y = r.y;
                    rot.z = r.z;
                }
                break;
            case 2:
                {
                    Vec r;
                    Vec a;
                    Vec b;
                    Vec *pb;
                    Vec *pa;

                    b = key->eyeB;
                    pb = &b;
                    a = key->eyeA;
                    pa = &a;
                    fn_1_92E4(&r, pa, pb, game->introFrame, (s32)key->frames);
                    eye.x = r.x;
                    eye.y = r.y;
                    eye.z = r.z;
                }
                {
                    Vec r;
                    Vec a;
                    Vec b;
                    Vec *pb;
                    Vec *pa;

                    b = key->tgtB;
                    pb = &b;
                    a = key->tgtA;
                    pa = &a;
                    fn_1_92E4(&r, pa, pb, game->introFrame, (s32)key->frames);
                    rot.x = r.x;
                    rot.y = r.y;
                    rot.z = r.z;
                }
                break;
            case 3: {
                f32 t = (f32)game->introFrame / key->frames;
                {
                    Vec r;
                    Vec p0;
                    Vec p1;
                    Vec p2;
                    Vec *pp2;
                    Vec *pp1;
                    Vec *pp0;

                    p2 = key->eyeB;
                    pp2 = &p2;
                    p1 = key->eyeC;
                    pp1 = &p1;
                    p0 = key->eyeA;
                    pp0 = &p0;
                    fn_1_9560(&r, pp0, pp1, pp2, t);
                    eye.x = r.x;
                    eye.y = r.y;
                    eye.z = r.z;
                }
                {
                    Vec r;
                    Vec p0;
                    Vec p1;
                    Vec p2;
                    Vec *pp2;
                    Vec *pp1;
                    Vec *pp0;

                    p2 = key->tgtB;
                    pp2 = &p2;
                    p1 = key->tgtC;
                    pp1 = &p1;
                    p0 = key->tgtA;
                    pp0 = &p0;
                    fn_1_9560(&r, pp0, pp1, pp2, t);
                    rot.x = r.x;
                    rot.y = r.y;
                    rot.z = r.z;
                }
                break;
            }
        }
        Hu3DModelPosSetV(game->obj->mdlId[10], &eye);
        Hu3DModelRotSetV(game->obj->mdlId[10], &rot);
        if ((f32)game->introFrame >= key->frames) {
            game->introFrame = 0;
            game->introStep++;
        }
    }
}

/* Single mode end check: ends when 3 of 4 players are dead, or the timer ran out. */
void fn_1_2754(M713GAME *game)
{
    s32 dead = 0;
    s32 i;
    M713PLAYER *p;

    for (i = 0; i < 4; i++) {
        p = lbl_1_bss_0.players[i];
        {
            s32 d = p->dead;
            if (d == 1) {
                dead++;
            }
        }
    }
    if (lbl_1_bss_0.timer) {
        if (MgTimerDoneCheck(lbl_1_bss_0.timer)) {
            dead = 4;
        }
    }
    if (dead >= 3) {
        MgSeqModeNext();
    }
}

/* Multi mode end check: each dead player stops its own timer; ends when all are done or the timer ran out. */
void fn_1_2808(M713GAME *game)
{
    s32 done = 0;
    s32 i;
    M713PLAYER *p;

    for (i = 0; i < 4; i++) {
        if (game->done[i]) {
            done++;
        } else {
            p = lbl_1_bss_0.players[i];
            {
                s32 d = p->dead;
                if (d == 1) {
                    if (lbl_1_bss_0.timers[i]->stopF == 0) {
                        lbl_1_bss_0.timers[i]->stopF = 1;
                        lbl_1_bss_0.timers[i]->mode = 1;
                    }
                    game->done[i] = 1;
                    done++;
                }
            }
        }
    }
    if (lbl_1_bss_0.timer && MgTimerDoneCheck(lbl_1_bss_0.timer)) {
        done = 4;
    }
    if (done >= 4) {
        for (i = 0; i < 4; i++) {
            if (!game->done[i]) {
                if (lbl_1_bss_0.timers[i]->stopF == 0) {
                    lbl_1_bss_0.timers[i]->stopF = 1;
                    lbl_1_bss_0.timers[i]->mode = 1;
                }
                game->done[i] = 1;
            }
        }
        MgSeqModeNext();
    }
}

void fn_1_BE60(void);
Vec fn_1_C230(Vec eye, Vec target);

/* ---- Player states and AI ---- */
f32 fn_1_9A24(f32 x, f32 y);
void fn_1_9B58(f32 *x, f32 *y, f32 max);
s32 fn_1_A59C(M713COL *a, M713COL *b);
u8 fn_1_A8B0(M713COL *a, M713COL *b);
s16 lbl_1_rodata_478[3] = { 30, 80, 100 };
s16 lbl_1_rodata_47E[3] = { 20, 50, 100 };
s16 lbl_1_rodata_484[3] = { 50, 70, 100 };
s16 *lbl_1_data_EC[3] = { lbl_1_rodata_478, lbl_1_rodata_47E, lbl_1_rodata_484 };

void fn_1_3DEC(M713PLAYER *self);
void fn_1_41D8(M713PLAYER *self);
void fn_1_4248(M713PLAYER *self);
void fn_1_437C(M713PLAYER *self);
void fn_1_56F8(M713PLAYER *self);
void fn_1_5B54(M713PLAYER *self);
void fn_1_5FD8(M713PLAYER *self);
void fn_1_515C(M713PLAYER *self);
void fn_1_55B4(M713PLAYER *self);
void fn_1_4CD4(M713PLAYER *self);
void fn_1_5AEC(M713PLAYER *self);
void fn_1_4E58(M713PLAYER *self);
void fn_1_5DAC(M713COM *self);
u8 fn_1_43C4(M713PLAYER *self);
u8 fn_1_47FC(M713PLAYER *self);

/* mgactor.h clashes with gamemes.h: only what the player code needs. */
void MgPlayerSpawn(MGPLAYER *playerP, Vec *pos);
BOOL MgPlayerModeSet(MGPLAYER *playerP, int mode);
void MgPlayerPadSet(MGPLAYER *playerP, int stkX, int stkY, int btnDown, int btn);
void MgPlayerDespawn(MGPLAYER *playerP);
void MgPlayerVibrateKill(MGPLAYER *playerP);
void MgPlayerAttrSet(MGPLAYER *playerP, u16 attr);
void MgActorPosGet(M713ACTOR *actorP, Vec *pos);
void MgActorPosSetRaw(M713ACTOR *actorP, Vec *pos);
void MgActorColAttrSet(M713ACTOR *actorP, u32 mask);
extern s8 HuPadStkX[4];
extern s8 HuPadStkY[4];

/* Tables: AI parameters per character, indexed by sub.no. */
f32 lbl_1_rodata_48C[8] = { 100.0f, 200.0f, 120.0f, 180.0f, 130.0f, 130.0f, 150.0f, 150.0f };
f32 lbl_1_rodata_4AC[8] = { 80.0f, 50.0f, 87.0f, 75.0f, 94.5f, 80.0f, 100.0f, 100.0f };
s32 lbl_1_rodata_4CC[4] = { 10, 7, 4, 2 };
s32 lbl_1_rodata_4DC[8] = { 60, 120, 50, 100, 40, 80, 30, 60 };
s32 lbl_1_rodata_4FC[4] = { 1, 2, 4, 8 };
s32 lbl_1_rodata_50C[5] = { 0x10, 0x20, 0x40, 0x80, 0x100 };
f32 lbl_1_rodata_66C = 100000.0f;
f32 lbl_1_rodata_6CC = 1.0f;
f32 lbl_1_rodata_764 = 0.15f;
f32 lbl_1_rodata_76C = 1.0f / 60.0f;
f32 lbl_1_rodata_780 = 5.0f;
f32 lbl_1_rodata_7A0 = 10.0f;
f32 lbl_1_rodata_7A4 = 75.0f;
f32 lbl_1_rodata_768 = 500.0f;
f32 lbl_1_rodata_6D0 = 0.0f;
f32 lbl_1_rodata_758 = 100.0f;
f32 lbl_1_rodata_770 = 90.0f;
f32 lbl_1_rodata_7F4 = 45.0f;
f32 lbl_1_rodata_7F8 = 260.0f;
f32 lbl_1_rodata_7FC = 270.0f;
f32 lbl_1_rodata_800 = 170.0f;
f32 lbl_1_rodata_804 = 60.0f;
f32 lbl_1_rodata_808 = 350.0f;
f32 lbl_1_rodata_80C = 315.0f;
f32 lbl_1_rodata_810 = 280.0f;
f32 lbl_1_rodata_814 = 120.0f;
f32 lbl_1_rodata_824 = 2.0f;
f32 lbl_1_rodata_840 = 360.0f;
f32 lbl_1_rodata_820 = 1.0f;
f32 lbl_1_rodata_844 = 127.0f;
f32 lbl_1_rodata_848 = 0.5f;
f32 lbl_1_rodata_914 = 0.0f;
f32 lbl_1_rodata_980 = 720.0f;
f32 lbl_1_rodata_930 = 100.0f;
f32 lbl_1_rodata_908 = 1.0f;
f32 lbl_1_rodata_9B0 = 0.5f;
f32 lbl_1_rodata_278[49][2] = {
    { 300.0f, 300.0f },
    { 200.0f, 300.0f },
    { 100.0f, 300.0f },
    { 0.0f, 300.0f },
    { -100.0f, 300.0f },
    { -200.0f, 300.0f },
    { -300.0f, 300.0f },
    { 300.0f, 200.0f },
    { 200.0f, 200.0f },
    { 100.0f, 200.0f },
    { 0.0f, 200.0f },
    { -100.0f, 200.0f },
    { -200.0f, 200.0f },
    { -300.0f, 200.0f },
    { 300.0f, 100.0f },
    { 200.0f, 100.0f },
    { 100.0f, 100.0f },
    { 0.0f, 100.0f },
    { -100.0f, 100.0f },
    { -200.0f, 100.0f },
    { -300.0f, 100.0f },
    { 300.0f, 0.0f },
    { 200.0f, 0.0f },
    { 100.0f, 0.0f },
    { 0.0f, 0.0f },
    { -100.0f, 0.0f },
    { -200.0f, 0.0f },
    { -300.0f, 0.0f },
    { 300.0f, -100.0f },
    { 200.0f, -100.0f },
    { 100.0f, -100.0f },
    { 0.0f, -100.0f },
    { -100.0f, -100.0f },
    { -200.0f, -100.0f },
    { -300.0f, -100.0f },
    { 300.0f, -200.0f },
    { 200.0f, -200.0f },
    { 100.0f, -200.0f },
    { 0.0f, -200.0f },
    { -100.0f, -200.0f },
    { -200.0f, -200.0f },
    { -300.0f, -200.0f },
    { 300.0f, -300.0f },
    { 200.0f, -300.0f },
    { 100.0f, -300.0f },
    { 0.0f, -300.0f },
    { -100.0f, -300.0f },
    { -200.0f, -300.0f },
    { -300.0f, -300.0f },
};
f32 lbl_1_rodata_400[15][2] = {
    { 200.0f, 400.0f },
    { 100.0f, 400.0f },
    { 0.0f, 400.0f },
    { -100.0f, 400.0f },
    { -200.0f, 400.0f },
    { 200.0f, 300.0f },
    { 100.0f, 300.0f },
    { 0.0f, 300.0f },
    { -100.0f, 300.0f },
    { -200.0f, 300.0f },
    { 200.0f, 200.0f },
    { 100.0f, 200.0f },
    { 0.0f, 200.0f },
    { -100.0f, 200.0f },
    { -200.0f, 200.0f },
};

void fn_1_3448(M713PLAYER *self);
void fn_1_372C(M713PLAYER *self);
void fn_1_38EC(M713PLAYER *self);
void fn_1_38E8(void);
void fn_1_32CC(M713PLAYER *self);
M713DELEGATE lbl_1_data_F8 = { 0, -1, fn_1_32CC };
M713DELEGATE lbl_1_data_104 = { 0, -1, fn_1_3448 };
M713DELEGATE lbl_1_data_110 = { 0, -1, fn_1_372C };
M713DELEGATE lbl_1_data_11C = { 0, -1, fn_1_38EC };
M713DELEGATE lbl_1_data_128 = { 0, -1, fn_1_38E8 };

/* Spawn and idle states of the player (data_F8, data_104). */
void fn_1_32CC(M713PLAYER *self)
{
    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_START:
            if (MgSeqFrameNoGet() == 0) {
                Vec lpos;
                Vec ldir;

                MgPlayerSpawn(self->mgPlayer, &self->pos);
                MgPlayerModeSet(self->mgPlayer, 1);
                lpos.x = 0.0f;
                lpos.y = 1000.0f;
                lpos.z = 100.0f;
                ldir.x = 0.0f;
                ldir.y = 0.0f;
                ldir.z = -1.0f;
                Hu3DLLightPosSetV(self->mdl, self->light, &lpos, &ldir);
            }
            break;
        case MGSEQ_MODE_MAIN:
            {
                M713DELEGATE next = lbl_1_data_104;

                self->state = next;
            }
            break;
    }
    MgPlayerPadSet(self->mgPlayer, 0, 0, HuPadBtnDown[self->mgPlayer->padNo] & ~0x300,
        HuPadBtn[self->mgPlayer->padNo] & ~0x300);
}

/* Playing state (data_104): AI step, then react to being hit. */
void fn_1_3448(M713PLAYER *self)
{
    if (self->subBC.com == 1) {
        fn_1_41D8(self);
    }
    if (self->col.hit & 0x3F0) {
        self->col.active = 0;
        self->dead = 1;
        self->frame = 0;
        self->vel.x = 0.0f;
        self->vel.y = 70.0f * lbl_1_bss_120[0];
        self->vel.z = 0.0f;
        if (fabsf(self->pos.x) > 400.0f) {
            self->vel.x = (400.0f - fabsf(self->pos.x)) / 45.0f;
            if (self->pos.x < 0.0f) {
                self->vel.x *= -1.0f;
            }
        }
        MgPlayerDespawn(self->mgPlayer);
        MgPlayerVibrateKill(self->mgPlayer);
        Hu3DModelAttrReset(self->mdl, 1);
        MgActorColAttrSet(self->mgPlayer->actor, 0x10);
        MgPlayerAttrSet(self->mgPlayer, 1);
        MgPlayerAttrSet(self->mgPlayer, 0x300);
        {
            u32 mot = self->deadMot;

            if (self->curMot == mot) { mot; } else { // MATCH HACK
                CharModelAttrSet(self->charNo, 0x40000002);
                CharMotionShiftSet(self->charNo, mot, 0.0f, 4.0f, 0x40000001);
                self->curMot = mot;
            }
        }
        {
            M713DELEGATE next = lbl_1_data_110;

            self->state = next;
        }
    } else {
        fn_1_3DEC(self);
        if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
            M713DELEGATE next = lbl_1_data_11C;

            self->state = next;
        }
        self->target = -1;
    }
}

/* Fall off the arena after being hit (data_110). */
void fn_1_372C(M713PLAYER *self)
{
    f32 move;
    s32 mot;

    move = self->vel.y;
    self->vel.y = self->vel.y + -lbl_1_bss_120[0];
    move = 0.5f * (move + self->vel.y);
    self->pos.x += self->vel.x;
    self->pos.z += 20.000002f;
    self->pos.y += move;
    Hu3DModelPosSetV(self->mdl, &self->pos);
    MgActorPosSetRaw(self->mgPlayer->actor, &self->pos);
    MgActorColAttrSet(self->mgPlayer->actor, 0x10);
    if (self->frame == 0) {
        omVibrate(self->idx, 90, 4, 4);
    }
    if (++self->frame >= 120) {
        Hu3DModelAttrSet(self->mdl, 1);
        mot = *(s16 *)(*(u8 **)((u8 *)self->mgPlayer->omObj + 0x48));
        if (self->curMot == mot) { mot; } else { // MATCH HACK
            CharModelAttrSet(self->charNo, 0x40000002);
            CharMotionShiftSet(self->charNo, mot, 0.0f, 4.0f, 0x40000001);
            self->curMot = mot;
        }
        {
            M713DELEGATE next = lbl_1_data_128;

            self->state = next;
        }
    }
}

/* Podium state (data_11C): the survivors walk to their podium slot. */
void fn_1_38EC(M713PLAYER *self)
{
    u32 mot;
    M713GAME *game;

    MgPlayerPadSet(self->mgPlayer, 0, 0, HuPadBtnDown[self->mgPlayer->padNo] & ~0x300,
        HuPadBtn[self->mgPlayer->padNo] & ~0x300);
    game = lbl_1_bss_0.game;
    if (game->multi) {
        return;
    }
    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_PREWIN: {
            Vec d;
            f32 distSq;

            fn_1_3DEC(self);
            if (MgSeqFrameNoGet() == 0) {
                self->subBC.tgtF = 1;
                return;
            }
            fn_1_5AEC(self);
            {
                f32 podium[10][2] = { { 0.0f, 175.0f }, { -100.0f, 175.0f }, { 100.0f, 175.0f }, { -200.0f, 175.0f }, { 0.0f, 175.0f }, { 200.0f, 175.0f }, { -300.0f, 100.0f }, { -100.0f, 100.0f }, { 100.0f, 100.0f }, { 300.0f, 100.0f } };
                s32 zero[2];

                d.x = podium[self->rank][0] - self->pos.x;
                d.y = 0.0f;
                d.z = podium[self->rank][1] - self->pos.z;
                zero[1] = 0;
                zero[0] = 0;
                distSq = d.x * d.x + d.z * d.z;
                if (self->ready == 1 && self->subBC.tgtF == 1) {
                    if (sqrtf(distSq) < 10.0f) {
                        return;
                    }
                }
                self->ready = 0;
                if (self->subBC.tgtF == 1 && sqrtf(distSq) > 10.0f) {
                    d.x = podium[self->rank][0];
                    d.y = 0.0f;
                    d.z = podium[self->rank][1];
                    self->subBC.tgt.x = d.x;
                    self->subBC.tgt.y = d.y;
                    self->subBC.tgt.z = d.z;
                    self->subBC.tgtF = 0;
                    self->subBC.swingDir = 0;
                    self->subBC.fixed = 1;
                    self->subBC.radius = 89.6f;
                    self->subBC.col.rot.x = 42.0f;
                    self->subBC.swing = 100.0f;
                } else if (self->subBC.tgtF == 1) {
                    self->ready = 1;
                    self->mgPlayer->actor->faceAng = 0.0f;
                }
            }
            fn_1_515C(self);
            fn_1_56F8(self);
            fn_1_5B54(self);
            fn_1_5FD8(self);
            break;
        }
        case MGSEQ_MODE_WINNER:
            if (self->idx == MgSeqFrameNoGet()) {
                MgPlayerDespawn(self->mgPlayer);
                mot = self->winMot;
                if (self->curMot == mot) { mot; } // MATCH HACK
                CharModelAttrSet(self->charNo, 0x40000002);
                CharMotionShiftSet(self->charNo, mot, 0.0f, 4.0f, 0);
                self->curMot = mot;
            }
            break;
    }
    self->target = -1;
}

/* Follow the stick input, keep the player inside the arena (radius 640) and sync the collision shapes. */
void fn_1_3DEC(M713PLAYER *self)
{
    f32 ax;
    f32 ay;

    MgActorPosGet(self->mgPlayer->actor, &self->pos);
    if (self->pos.x * self->pos.x + self->pos.z * self->pos.z > 409600.0f) {
        ax = fabsf(HuPadStkX[self->mgPlayer->padNo]);
        ay = fabsf(HuPadStkY[self->mgPlayer->padNo]);

        if (ax > ay) {
            if (self->prev.z > 0.0f) {
                self->prev.z -= 5.0;
            } else if (self->prev.z < 0.0f) {
                self->prev.z += 5.0;
            }
        } else if (ax < ay) {
            if (self->prev.x > 0.0f) {
                self->prev.x -= 5.0;
            } else if (self->prev.x < 0.0f) {
                self->prev.x += 5.0;
            }
        }
        self->prev.y = self->pos.y;
        MgActorPosSetRaw(self->mgPlayer->actor, &self->prev);
        self->pos.x = self->prev.x;
        self->pos.y = self->prev.y;
        self->pos.z = self->prev.z;
        self->subBC.trackF = 1;
    } else {
        self->prev.x = self->pos.x;
        self->prev.y = self->pos.y;
        self->prev.z = self->pos.z;
        self->subBC.trackF = 0;
    }
    self->col.trans.x = self->pos.x;
    self->col.trans.y = self->pos.y;
    self->col.trans.z = self->pos.z;
    self->col.trans.y += self->col.rot.x;
    self->subBC.col.trans.x = self->pos.x;
    self->subBC.col.trans.y = self->pos.y;
    self->subBC.col.trans.z = self->pos.z;
    self->subBC.col.trans.y += self->subBC.col.rot.x;
}

/* Player step in the playing phase: input, movement, then the collision handlers while still alive. */
void fn_1_41D8(M713PLAYER *self)
{
    u8 alive;

    fn_1_5AEC(self);
    alive = fn_1_47FC(self);
    if (!alive) {
        fn_1_4CD4(self);
        fn_1_515C(self);
    }
    fn_1_5B54(self);
    fn_1_5FD8(self);
}

/* Player step for the intro/demo phases. */
void fn_1_4248(M713PLAYER *self)
{
    u8 alive;

    fn_1_43C4(self);
    alive = fn_1_47FC(self);
    if (!alive) {
        fn_1_4CD4(self);
        fn_1_515C(self);
    }
}

/* Player step for the intro: dodge, wander, and sometimes attack. */
void fn_1_42A8(M713PLAYER *self)
{
    u8 aimed = fn_1_43C4(self);
    u8 dodging = fn_1_47FC(self);

    if (!dodging) {
        fn_1_4CD4(self);
        if (self->target != -1) {
            f32 r = 100.0f * frandf();

            if (r < 10.0f) {
                if (!aimed && !dodging) {
                    fn_1_55B4(self);
                }
            } else {
                fn_1_515C(self);
            }
        }
    }
}

void fn_1_437C(M713PLAYER *self)
{
    fn_1_4E58(self);
    fn_1_43C4(self);
    fn_1_47FC(self);
    fn_1_55B4(self);
}

/* AI: aim at the bumper object (class B, bss_0.ext) when it is close; returns TRUE when it is. */
u8 fn_1_43C4(M713PLAYER *self)
{
    u8 isNear;
    M713OBJB *ext;
    Vec tgt;
    Vec out;
    f32 dx;
    f32 dz;
    f32 dist;

    if (!lbl_1_bss_0.ext) {
        return 0;
    }
    isNear = 0;
    ext = lbl_1_bss_0.ext;
    {
        Vec tmp = ext->pos;
        Vec *pt = &tmp;

        tgt = *pt;
    }
    dx = tgt.x - self->pos.x;
    dz = tgt.z - self->pos.z;
    dist = fn_1_9A24(dx, dz);
    if (dist < 300.0f) {
        f32 ang;

        if (fn_1_9A24(self->pos.x, self->pos.z) > 440.0f) {
            if (fabsf(self->pos.x) < fabsf(self->pos.z)) {
                if (self->pos.x < 0.0f) {
                    if (self->pos.z < tgt.z) {
                        ang = 315.0f;
                    } else {
                        ang = 45.0f;
                    }
                } else {
                    if (self->pos.z < tgt.z) {
                        ang = 225.0f;
                    } else {
                        ang = 135.0f;
                    }
                }
            } else {
                if (self->pos.z < 0.0f) {
                    if (self->pos.x < tgt.x) {
                        ang = 135.0f;
                    } else {
                        ang = 45.0f;
                    }
                } else {
                    if (self->pos.x < tgt.x) {
                        ang = 225.0f;
                    } else {
                        ang = 315.0f;
                    }
                }
            }
        } else {
            ang = 90.0f + 57.29578f * atan2f(dz, dx);
            fn_1_9984(&ang);
        }
        dx = 100.0 * cos(3.141592653589793 * ang / 180.0);
        dz = 100.0 * sin(3.141592653589793 * ang / 180.0);
        out.x = self->pos.x + dx;
        out.y = 0.0f;
        out.z = self->pos.z + dz;
        if (self->subBC.tgtF == 1) {
            self->subBC.tgt.x = out.x;
            self->subBC.tgt.y = out.y;
            self->subBC.tgt.z = out.z;
            self->subBC.tgtF = 0;
        }
        if (dist < 200.0f) {
            if (!(self->subBC.curAttr & 0x10)) {
                self->subBC.btn[2] = 1;
            }
            self->subBC.btn[0] = 1;
        }
        isNear = 1;
    }
    return isNear;
}

/* AI: dodge the falling objects (class A effects). Returns TRUE when one is close. */
static inline M713FXHOST *M713ObjASubGet(M713OBJA *obj)
{
    return obj->sub;
}

static inline M713FX *M713HostFxGet(M713FXHOST *host)
{
    return host->fx;
}

static inline u8 M713FxOnGet(M713FX *fx)
{
    return fx->on;
}

u8 fn_1_47FC(M713PLAYER *self)
{
    s32 nHit = 0;
    M713FX *fx;
    s32 k;
    s32 cnt = 0;
    u8 result = 0;
    s32 last;
    s32 hitIdx[5];
    M713COL scan;
    s32 i;

    scan.active = self->subBC.col.active;
    scan.bit = self->subBC.col.bit;
    scan.shape = self->subBC.col.shape;
    scan.mask = self->subBC.col.mask;
    scan.hit = self->subBC.col.hit;
    scan.touched = self->subBC.col.touched;
    *(M713COLBODY *)&scan.trans = *(M713COLBODY *)&self->subBC.col.trans;
    scan.rot.x = 600.0f;
    for (i = 0; i < 5; i++) {
        M713FXHOST *host = M713ObjASubGet(lbl_1_bss_0.objs[i]);
        fx = M713HostFxGet(host);

        if (M713FxOnGet(fx) == 1) {
            M713COL *col = (M713COL *)fx;

            if (col) {
                col = (M713COL *)((u8 *)col + 8);
            }

            if (fn_1_A8B0(&scan, col)) {
                M713COL *col2 = (M713COL *)fx;

                if (col2) {
                    col2 = (M713COL *)((u8 *)col2 + 8);
                }

                if (fn_1_A8B0(&self->subBC.col, col2)) {
                    if (!(self->subBC.nearMask & lbl_1_rodata_50C[i])) {
                        self->subBC.nearMask |= lbl_1_rodata_50C[i];
                        if (100.0f * frandf() < lbl_1_rodata_4AC[self->subBC.no * 2]) {
                            self->subBC.dangerMask |= lbl_1_rodata_50C[i];
                        }
                    }
                    if (self->subBC.dangerMask & lbl_1_rodata_50C[i]) {
                        last = i;
                        nHit++;
                    }
                }
                hitIdx[cnt++] = i;
            }
        } else {
            self->subBC.nearMask &= ~lbl_1_rodata_50C[i];
            self->subBC.dangerMask &= ~lbl_1_rodata_50C[i];
        }
    }
    if (nHit == 0) {
        u8 ret = result; // MATCH HACK

        return ret;
    }
    if (!(self->subBC.curAttr & 0x10)) {
        self->subBC.btn[2] = 1;
        self->subBC.jump = 0;
        self->subBC.jumpMax = lbl_1_rodata_4CC[self->subBC.no];
    } else if (self->subBC.jump < self->subBC.jumpMax) {
        if (cnt > 1) {
            self->subBC.jumpMax = lbl_1_rodata_4CC[0];
        }
        self->subBC.btn[0] = 1;
        self->subBC.jump++;
    }
    if (self->mgPlayer->actor->vy < 0.0f) {
        f32 angTbl[5] = { 374.0f, 317.0f, 270.0f, 228.0f, 176.0f };
        f32 ang = 0.0f;
        f32 cx;
        f32 cz;
        Vec out;

        if (cnt > 1) {
            for (k = 0; k < cnt; k++) {
                ang += angTbl[hitIdx[k]];
            }
            ang /= cnt;
        } else {
            ang = angTbl[last];
        }
        cx = 100.0 * cos(3.141592653589793 * ang / 180.0);
        cz = 100.0 * sin(3.141592653589793 * ang / 180.0);
        out.x = self->pos.x + cx;
        out.y = 0.0f;
        out.z = self->pos.z + cz;
        self->subBC.tgt.x = out.x;
        self->subBC.tgt.y = out.y;
        self->subBC.tgt.z = out.z;
        self->subBC.tgtF = 0;
    } else {
        self->subBC.tgtF = 1;
    }
    result = 1;
    {
        u8 ret = result; // MATCH HACK

        return ret;
    }
}

/* Pick the survivor to chase / a wandering target. */
void fn_1_4CD4(M713PLAYER *self)
{
    if (self->subBC.tgtF == 1) {
        self->subBC.wait--;
        if (!(self->subBC.wait > 0)) {
            switch (self->subBC.no) {
                case 0:
                case 1: {
                    s16 r;

                    do {
                        r = (u32)frand() % 49;
                    } while (r == self->subBC.idx);
                    self->subBC.idx = r;
                    self->subBC.tgt.x = lbl_1_rodata_278[self->subBC.idx][0];
                    self->subBC.tgt.y = 0.0f;
                    self->subBC.tgt.z = lbl_1_rodata_278[self->subBC.idx][1];
                    self->subBC.tgtF = 0;
                    break;
                }
                case 2:
                case 3: {
                    s16 r;

                    do {
                        r = (u32)frand() % 15;
                    } while (r == self->subBC.idx);
                    self->subBC.idx = r;
                    self->subBC.tgt.x = lbl_1_rodata_400[self->subBC.idx][0];
                    self->subBC.tgt.y = 0.0f;
                    self->subBC.tgt.z = lbl_1_rodata_400[self->subBC.idx][1];
                    self->subBC.tgtF = 0;
                    break;
                }
            }
        }
    }
}

/* Player step for the intro: wander or follow another player. */
void fn_1_4E58(M713PLAYER *self)
{
    if (self->subBC.follow != -1) {
        M713PLAYER *o = lbl_1_bss_0.players[self->subBC.follow];
        s32 d = o->dead;

        if (d == 1) {
            self->subBC.wait2 = 0;
        }
    }
    if (--self->subBC.wait2 < 0) {
        s16 list[4];
        s16 n = 0;
        s32 i;

        for (i = 0; i < 4; i++) {
            M713PLAYER *o;
            s32 d;

            if (self->idx == i) {
                continue;
            }
            o = lbl_1_bss_0.players[i];
            d = o->dead;
            if (d == 0) {
                list[n++] = i;
            }
        }
        if (n > 0) {
            self->subBC.follow = list[(u32)frand() % n];
        } else {
            self->subBC.follow = -1;
        }
        self->subBC.wait2 = 300 + (u32)frand() % 180;
    } else if (self->subBC.tgtF == 1) {
        s16 r2;
        s16 r1;

        if (self->subBC.follow != -1) {
            M713PLAYER *o = lbl_1_bss_0.players[self->subBC.follow];
            Vec p = o->pos;

            self->subBC.tgt.x = p.x;
            self->subBC.tgt.y = p.y;
            self->subBC.tgt.z = p.z;
            self->subBC.tgtF = 0;
        } else if (self->subBC.tgtF == 1) {
            self->subBC.wait--;
            if (!(self->subBC.wait > 0)) {
                switch (self->subBC.no) {
                    case 0:
                    case 1: {
                        do {
                            r1 = (u32)frand() % 49;
                        } while (r1 == self->subBC.idx);
                        self->subBC.idx = r1;
                        self->subBC.tgt.x = lbl_1_rodata_278[self->subBC.idx][0];
                        self->subBC.tgt.y = 0.0f;
                        self->subBC.tgt.z = lbl_1_rodata_278[self->subBC.idx][1];
                        self->subBC.tgtF = 0;
                        break;
                    }
                    case 2:
                    case 3: {
                        do {
                            r2 = (u32)frand() % 15;
                        } while (r2 == self->subBC.idx);
                        self->subBC.idx = r2;
                        self->subBC.tgt.x = lbl_1_rodata_400[self->subBC.idx][0];
                        self->subBC.tgt.y = 0.0f;
                        self->subBC.tgt.z = lbl_1_rodata_400[self->subBC.idx][1];
                        self->subBC.tgtF = 0;
                        break;
                    }
                }
            }
        }
    }
}

static inline void M713VecCopy(Vec *dst, Vec src)
{
    dst->x = src.x;
    dst->y = src.y;
    dst->z = src.z;
}

/* Copies a Vec through a by-value parameter (515C/56F8 player position reads). */
static inline Vec M713VecGet(Vec v)
{
    Vec *pv = &v; // MATCH HACK

    return *pv;
}

/* AI: chase / attack the nearest player. */
void fn_1_515C(M713PLAYER *self)
{
    s16 best = -1;
    f32 bestD = lbl_1_rodata_66C;
    s32 i;
    Vec myPos;
    f32 dist;
    f32 radius;
    f32 ang;
    f32 dx;
    f32 dz;
    s32 dead;
    M713PLAYER *o;

    myPos.x = self->pos.x;
    myPos.y = self->pos.y;
    myPos.z = self->pos.z;
    for (i = 0; i < 4; i++) {
        o = lbl_1_bss_0.players[i];
        if (i == self->idx) {
            continue;
        }
        dead = o->dead;
        if (dead == 1) {
            continue;
        }
        if ((u8)fn_1_A59C(&self->subBC.col, &o->subBC.col) == 1) {
            if (!(self->subBC.nearMask & lbl_1_rodata_4FC[i])) {
                self->subBC.nearMask |= lbl_1_rodata_4FC[i];
                if (100.0f * frandf() < lbl_1_rodata_4AC[self->subBC.no * 2 + 1]) {
                    self->subBC.dangerMask |= lbl_1_rodata_50C[i];
                }
            }
            if ((self->subBC.dangerMask & lbl_1_rodata_4FC[i]) || self->target == i) {
                M713PLAYER *t = lbl_1_bss_0.players[i];
                Vec p;
                Vec d;

                M713VecCopy(&p, t->pos);
                PSVECSubtract(&p, &myPos, &d);
                dist = PSVECMag(&d);
                if (bestD > dist) {
                    best = i;
                    bestD = dist;
                }
            }
        } else {
            self->subBC.nearMask &= ~lbl_1_rodata_4FC[i];
            self->subBC.dangerMask &= ~lbl_1_rodata_4FC[i];
        }
    }
    if (best != -1) {
        Vec p;

        o = lbl_1_bss_0.players[best];
        p = M713VecGet(o->pos);
        dx = p.x - self->pos.x;
        dz = p.z - self->pos.z;
        ang = 57.29578f * atan2f(dz, dx);

        if (self->subBC.trackF == 1 || (self->target != -1 && MgSeqModeGet() == MGSEQ_MODE_MAIN)) {
            if (++self->subBC.swingCnt > 5 && !self->subBC.fixed) {
                u8 *dir = &self->subBC.swingDir;
                *dir = *dir ^ 1;
                self->subBC.swingCnt = 0;
            }
        }
        if (!self->subBC.swingDir) {
            ang = ang - self->subBC.swing;
        } else {
            ang = ang + self->subBC.swing;
        }
        fn_1_9984(&ang);
        radius = self->subBC.radius;
        dx = radius * cos(3.141592653589793 * ang / 180.0);
        dz = radius * sin(3.141592653589793 * ang / 180.0);
        self->subBC.tgt.x = p.x + dx;
        self->subBC.tgt.z = p.z + dz;
        self->subBC.tgtF = 0;
    }
}

/* AI: face the player that was hit and press the attack button. */
void fn_1_55B4(M713PLAYER *self)
{
    if (self->target != -1) {
        M713PLAYER *o = lbl_1_bss_0.players[self->target];
        Vec p;
        Vec tmp = o->pos;
        Vec *pp = &tmp;
        f32 dx;
        f32 dz;
        f32 a;
        f32 ang;

        p = *pp;
        dx = p.x - self->pos.x;
        dz = p.z - self->pos.z;
        a = atan2(dz, dx);
        ang = 360.0f - (57.29578f * a - 90.0f);

        fn_1_9984(&ang);
        self->mgPlayer->actor->faceAng = ang;
        self->subBC.btn[3] = 1;
        self->target = -1;
    }
}

/* Podium walk: teleport next to the nearest other player (used in the result scene). */
void fn_1_56F8(M713PLAYER *self)
{
    s32 i;
    s16 best = -1;
    f32 bestD = lbl_1_rodata_66C;
    Vec myPos;
    f32 dist;
    f32 radius;
    f32 ang;
    f32 dx;
    f32 dz;
    s32 dead;
    M713PLAYER *o;

    myPos.x = self->pos.x;
    myPos.y = self->pos.y;
    myPos.z = self->pos.z;
    for (i = 0; i < 4; i++) {
        o = lbl_1_bss_0.players[i];
        if (i == self->idx) {
            continue;
        }
        dead = o->dead;
        if (dead == 1) {
            continue;
        }
        if ((u8)fn_1_A59C(&self->subBC.col, &o->subBC.col) == 1) {
            if (!(self->subBC.nearMask & lbl_1_rodata_4FC[i])) {
                self->subBC.nearMask |= lbl_1_rodata_4FC[i];
                if (100.0f * frandf() < lbl_1_rodata_4AC[self->subBC.no * 2 + 1]) {
                    self->subBC.dangerMask |= lbl_1_rodata_50C[i];
                }
            }
            if ((self->subBC.dangerMask & lbl_1_rodata_4FC[i]) || self->target == i) {
                M713PLAYER *t = lbl_1_bss_0.players[i];
                Vec p;
                Vec d;

                M713VecCopy(&p, t->pos);
                PSVECSubtract(&p, &myPos, &d);
                dist = PSVECMag(&d);
                if (bestD > dist) {
                    best = i;
                    bestD = dist;
                }
            }
        } else {
            self->subBC.nearMask &= ~lbl_1_rodata_4FC[i];
            self->subBC.dangerMask &= ~lbl_1_rodata_4FC[i];
        }
    }
    if (best != -1) {
        Vec p;
        Vec out;

        o = lbl_1_bss_0.players[best];
        p = M713VecGet(o->pos);
        dx = p.x - self->pos.x;
        dz = p.z - self->pos.z;
        ang = 57.29578f * atan2f(dz, dx);
        ang += 180.0f;
        fn_1_9984(&ang);
        radius = self->subBC.radius;
        dx = radius * cos(3.141592653589793 * ang / 180.0);
        dz = radius * sin(3.141592653589793 * ang / 180.0);
        out.x = p.x + dx;
        out.y = 0.0f;
        out.z = p.z + dz;
        MgActorPosSetRaw(self->mgPlayer->actor, &out);
    }
}

void fn_1_5AEC(M713PLAYER *self)
{
    self->subBC.inStk[0] = self->subBC.inStk[1] = 0.0f;
    self->subBC.btn[0] = self->subBC.btn[1] = 0;
    self->subBC.btn[2] = self->subBC.btn[3] = 0;
    self->subBC.curAttr = MgPlayerModeAttrCheck(self->mgPlayer, 0x13);
}

/* AI: steer the stick towards the current target. */
void fn_1_5B54(M713PLAYER *self)
{
    Vec d;
    f32 distSq;

    if (self->subBC.tgtF == 1) {
        return;
    }
    d.x = self->subBC.tgt.x - self->pos.x;
    d.y = 0.0f;
    d.z = self->subBC.tgt.z - self->pos.z;
    distSq = d.x * d.x + d.z * d.z;
    self->subBC.inStk[0] = 5.6f * d.x;
    self->subBC.inStk[1] = -(5.6f * d.z);
    fn_1_9B58(&self->subBC.inStk[0], &self->subBC.inStk[1], 56.0f);
    fn_1_5DAC((struct M713Com_s *)self);
    if (sqrtf(distSq) < 40.0f) {
        self->subBC.wait = lbl_1_rodata_4DC[self->subBC.no * 2]
            + (u32)frand() % (u32)lbl_1_rodata_4DC[self->subBC.no * 2 + 1];
        self->subBC.tgtF = 1;
    }
    if (fn_1_9A24(self->subBC.tgt.x, self->subBC.tgt.z) > 590.0f) {
        self->subBC.wait = 1;
        self->subBC.tgtF = 1;
    }
}

/* Ease the stick direction (inStk) towards its target angle. */
void fn_1_5DAC(M713COM *self)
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
    diff *= 0.5f;
    ang += diff;
    fn_1_9984(&ang);
    self->comAng = ang;
    self->inStk[0] = mag * cos(3.141592653589793 * ang / 180.0);
    self->inStk[1] = mag * sin(3.141592653589793 * ang / 180.0);
}

/* Send the AI's stick and button state to the player actor. */
void fn_1_5FD8(M713PLAYER *self)
{
    s32 btnA = self->subBC.btn[0] ? 0x100 : 0;
    s32 btnB = self->subBC.btn[1] ? 0x200 : 0;
    s32 downA = self->subBC.btn[2] ? 0x100 : 0;
    s32 downB = self->subBC.btn[3] ? 0x200 : 0;

    MgPlayerPadSet(self->mgPlayer, self->subBC.inStk[0], self->subBC.inStk[1],
        (HuPadBtnDown[self->mgPlayer->padNo] & ~0x300) | (downA | downB),
        (HuPadBtn[self->mgPlayer->padNo] & ~0x300) | (btnA | btnB));
}

/* Player skill roll: pick the AI level (0..2) from the per-level thresholds. */
void fn_1_60F8(M713PLAYER *self)
{
    s32 r = frand() % 100U;

    if (r < lbl_1_data_EC[self->subBC.level][0]) {
        self->subBC.level = 0;
    } else if (r < lbl_1_data_EC[self->subBC.level][1]) {
        self->subBC.level = 1;
    } else if (r < lbl_1_data_EC[self->subBC.level][2]) {
        self->subBC.level = 2;
    }
}

void fn_1_8C60(void)
{
    lbl_1_bss_128[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_140);
}

f32 fn_1_8C9C(f32 a, f32 b, s32 cur, s32 max);

void fn_1_7EF4(M713OBJB *self)
{
    f32 a;

    if (self->pos.x >= lbl_1_rodata_6D0) {
        if (self->pos.z >= lbl_1_rodata_6D0) {
            a = fn_1_8C9C(180.0f, lbl_1_rodata_770, (s32)self->pos.x, 690);
        } else {
            a = fn_1_8C9C(lbl_1_rodata_6D0, lbl_1_rodata_770, (s32)self->pos.x, 690);
        }
    } else if (self->pos.z >= lbl_1_rodata_6D0) {
        a = fn_1_8C9C(lbl_1_rodata_6D0, lbl_1_rodata_770, (s32)fabsf(self->pos.x), 690);
        a = fabsf(a - 180.0f);
    } else {
        a = fn_1_8C9C(180.0f, lbl_1_rodata_770, (s32)fabsf(self->pos.x), 690);
        a = fabsf(a - 180.0f);
    }
    if (self->pos.x >= lbl_1_rodata_6D0) {
        if (a >= lbl_1_rodata_7F4) {
            if (self->pos.z >= lbl_1_rodata_6D0) {
                if (self->sector == 1) {
                    return;
                }
            } else if (self->sector == 5) {
                return;
            }
        } else if (self->pos.z >= lbl_1_rodata_6D0) {
            if (self->sector == 2) {
                return;
            }
        } else if (self->sector == 6) {
            return;
        }
        if (self->tgt.y >= lbl_1_rodata_6D0 && self->tgt.y < lbl_1_rodata_770) {
            self->tgt.y = (lbl_1_rodata_840 - self->tgt.y) + lbl_1_rodata_824 * a;
            if (self->pos.z >= lbl_1_rodata_6D0) {
                self->tgt.y = (self->tgt.y > lbl_1_rodata_7F8 ? lbl_1_rodata_7F8 : (self->tgt.y < 180.0f ? 180.0f : self->tgt.y));
            } else {
                self->tgt.y = (self->tgt.y > 180.0f ? 180.0f : (self->tgt.y < lbl_1_rodata_758 ? lbl_1_rodata_758 : self->tgt.y));
            }
        } else if (self->tgt.y >= lbl_1_rodata_770 && self->tgt.y < 180.0f) {
            self->tgt.y = (lbl_1_rodata_840 - self->tgt.y) + lbl_1_rodata_824 * a;
            self->tgt.y = (self->tgt.y > lbl_1_rodata_7FC ? lbl_1_rodata_7FC : (self->tgt.y < lbl_1_rodata_800 ? lbl_1_rodata_800 : self->tgt.y));
        } else if (self->tgt.y >= 180.0f && self->tgt.y < lbl_1_rodata_7FC) {
            self->tgt.y = (lbl_1_rodata_840 - self->tgt.y) + lbl_1_rodata_824 * a;
            self->tgt.y = (self->tgt.y > lbl_1_rodata_800 ? lbl_1_rodata_800 : (self->tgt.y < lbl_1_rodata_770 ? lbl_1_rodata_770 : self->tgt.y));
        } else if (self->tgt.y >= lbl_1_rodata_7FC && self->tgt.y < lbl_1_rodata_840) {
            self->tgt.y = (lbl_1_rodata_840 - self->tgt.y) + lbl_1_rodata_824 * a;
            if (self->pos.z >= lbl_1_rodata_6D0) {
                self->tgt.y = (self->tgt.y > lbl_1_rodata_7FC ? lbl_1_rodata_7FC : (self->tgt.y < 180.0f ? 180.0f : self->tgt.y));
            } else {
                self->tgt.y = (self->tgt.y > 180.0f ? 180.0f : (self->tgt.y < lbl_1_rodata_804 ? lbl_1_rodata_804 : self->tgt.y));
            }
        }
        if (a >= lbl_1_rodata_7F4) {
            if (self->pos.z >= lbl_1_rodata_6D0) {
                self->sector = 1;
            } else {
                self->sector = 5;
            }
        } else if (self->pos.z >= lbl_1_rodata_6D0) {
            self->sector = 2;
        } else {
            self->sector = 6;
        }
        fn_1_9984(&self->tgt.y);
    } else {
        if (a >= lbl_1_rodata_7F4) {
            if (self->pos.z >= lbl_1_rodata_6D0) {
                if (self->sector == 3) {
                    return;
                }
            } else if (self->sector == 7) {
                return;
            }
        } else if (self->pos.z >= lbl_1_rodata_6D0) {
            if (self->sector == 4) {
                return;
            }
        } else if (self->sector == 8) {
            return;
        }
        if (self->tgt.y >= lbl_1_rodata_6D0 && self->tgt.y < lbl_1_rodata_770) {
            self->tgt.y = (lbl_1_rodata_840 - self->tgt.y) + lbl_1_rodata_824 * a;
            self->tgt.y = (self->tgt.y > lbl_1_rodata_808 ? lbl_1_rodata_808 : (self->tgt.y < lbl_1_rodata_80C ? lbl_1_rodata_80C : self->tgt.y));
        } else if (self->tgt.y >= lbl_1_rodata_770 && self->tgt.y < 180.0f) {
            self->tgt.y = (lbl_1_rodata_840 - self->tgt.y) - lbl_1_rodata_824 * a;
            if (self->pos.z >= lbl_1_rodata_6D0) {
                self->tgt.y = (self->tgt.y > lbl_1_rodata_840 ? lbl_1_rodata_840 : (self->tgt.y < lbl_1_rodata_810 ? lbl_1_rodata_810 : self->tgt.y));
            } else {
                self->tgt.y = (self->tgt.y > lbl_1_rodata_758 ? lbl_1_rodata_758 : (self->tgt.y < lbl_1_rodata_6D0 ? lbl_1_rodata_6D0 : self->tgt.y));
            }
        } else if (self->tgt.y >= 180.0f && self->tgt.y < lbl_1_rodata_7FC) {
            self->tgt.y = (lbl_1_rodata_840 - self->tgt.y) - lbl_1_rodata_824 * a;
            if (self->pos.z >= lbl_1_rodata_6D0) {
                self->tgt.y = (self->tgt.y > lbl_1_rodata_840 ? lbl_1_rodata_840 : (self->tgt.y < lbl_1_rodata_810 ? lbl_1_rodata_810 : self->tgt.y));
            } else {
                self->tgt.y = (self->tgt.y > lbl_1_rodata_814 ? lbl_1_rodata_814 : (self->tgt.y < lbl_1_rodata_6D0 ? lbl_1_rodata_6D0 : self->tgt.y));
            }
        } else if (self->tgt.y >= lbl_1_rodata_7FC && self->tgt.y < lbl_1_rodata_840) {
            self->tgt.y = (lbl_1_rodata_840 - self->tgt.y) - lbl_1_rodata_824 * a;
            self->tgt.y = (self->tgt.y > lbl_1_rodata_770 ? lbl_1_rodata_770 : (self->tgt.y < lbl_1_rodata_7A0 ? lbl_1_rodata_7A0 : self->tgt.y));
        }
        if (a >= lbl_1_rodata_7F4) {
            if (self->pos.z >= lbl_1_rodata_6D0) {
                self->sector = 3;
            } else {
                self->sector = 7;
            }
        } else if (self->pos.z >= lbl_1_rodata_6D0) {
            self->sector = 4;
        } else {
            self->sector = 8;
        }
        fn_1_9984(&self->tgt.y);
    }
}

f32 fn_1_8C9C(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}

f32 fn_1_8D00(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * ((cur + 1) * cur >> 1) / ((max + 1) * max >> 1);
}

f32 fn_1_8D7C(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * (cur * (max * 2 - cur + 1) >> 1) / ((max + 1) * max >> 1);
}

f32 fn_1_8E00(f32 p0, f32 p1, f32 p2, f32 t)
{
    return p2 * (t * t) + (p0 * ((1.0f - t) * (1.0f - t)) + p1 * (2.0f * (1.0f - t) * t));
}

void fn_1_8E64(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_8C9C(a->x, b->x, cur, max);
    v.y = fn_1_8C9C(a->y, b->y, cur, max);
    v.z = fn_1_8C9C(a->z, b->z, cur, max);
    *out = v;
}

void fn_1_9080(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_8D00(a->x, b->x, cur, max);
    v.y = fn_1_8D00(a->y, b->y, cur, max);
    v.z = fn_1_8D00(a->z, b->z, cur, max);
    *out = v;
}

void fn_1_92E4(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_8D7C(a->x, b->x, cur, max);
    v.y = fn_1_8D7C(a->y, b->y, cur, max);
    v.z = fn_1_8D7C(a->z, b->z, cur, max);
    *out = v;
}

void fn_1_9560(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t)
{
    Vec v;

    v.x = fn_1_8E00(p0->x, p1->x, p2->x, t);
    v.y = fn_1_8E00(p0->y, p1->y, p2->y, t);
    v.z = fn_1_8E00(p0->z, p1->z, p2->z, t);
    *out = v;
}

void fn_1_97D4(Vec *in, Vec *out)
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

#pragma dont_inline on
void fn_1_7EF4(M713OBJB *self);
extern M713DELEGATE lbl_1_data_1EC;
extern M713DELEGATE lbl_1_data_1F8;

/* Class B state: walk along the heading; turn around at the arena edge. */
void fn_1_7B24(M713OBJB *self)
{
    f32 x;
    f32 z;
    f32 d2;

    if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
        M713DELEGATE next = lbl_1_data_1EC;

        self->state = next;
    } else {
        x = self->pos.x + self->speed * cos(3.141592653589793 * self->tgt.y / 180.0);
        z = self->pos.z + self->speed * sin(3.141592653589793 * self->tgt.y / 180.0);
        d2 = x * x + z * z;
        if (d2 >= 476100.0f) {
            if (self->pos.x > 690.0f) {
                self->pos.x = 690.0f;
            }
            if (self->pos.z > 690.0f) {
                self->pos.z = 690.0f;
            }
            fn_1_7EF4(self);
            self->rot.y = 360.0f - (self->tgt.y - 90.0f);
            fn_1_9984(&self->rot.y);
        }
        self->pos.x = x;
        self->pos.z = z;
    }
}

/* Class B state: leave MAIN, walk back to the centre and stop there. */
void fn_1_7CF0(M713OBJB *self)
{
    struct {
        f32 x;
        f32 z;
    } centre = { 0.0f, -350.0f };
    f32 dx = centre.x - self->pos.x;
    f32 dz = centre.z - self->pos.z;
    f32 dist;
    f32 ang;

    dist = fn_1_9A24(dx, dz);
    if (dist < 10.0f) {
        self->rot.y = 0.0f;
        {
            M713DELEGATE next = lbl_1_data_1F8;

            self->state = next;
        }
    } else {
        ang = 360.0 - (180.0 * (atan2(dx, dz) / 3.141592653589793) - 90.0);
        self->pos.x += 100.0 * (0.1f * cos(3.141592653589793 * ang / 180.0));
        self->pos.z += 100.0 * (0.1f * sin(3.141592653589793 * ang / 180.0));
    }
}

/* Class B state: stopped at the centre. */
void fn_1_7EF0(void) { }

/* Class B: the bumper hit the arena edge at `pos`; pick a new heading (tgt.y) that reflects off the wall.
 * `sector` remembers which of the 8 reflection cases was applied, so it is applied only once per wall contact. */

void fn_1_9984(f32 *angle)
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

static inline f32 M713VecLen2D(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

f32 fn_1_9A24(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

void fn_1_9B58(f32 *x, f32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M713VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

void fn_1_9D00(s32 *x, s32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M713VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

void fn_1_9F50(s32 seId, Vec *pos, s32 vol, f32 minPan, f32 maxPan, s32 cam)
{
    f32 sq;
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
    sq = dir.x * dir.x + dir.z * dir.z;
    mag = sqrtf(sq);
    if (mag == 0.0f) {
        n.x = 0.0f;
        n.y = 0.0f;
        n.z = 0.0f;
    } else {
        inv = lbl_1_rodata_820 / mag;
        n.x = dir.x * inv;
        n.y = 0.0f;
        n.z = dir.z * inv;
    }
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pan = lbl_1_rodata_844 * (lbl_1_rodata_820 + n.x) / 2.0f;
    if (pan < minPan) {
        pan = minPan;
    } else if (pan > maxPan) {
        pan = maxPan;
    }
    HuAudFXPlayVolPan(seId, vol, pan);
}

void fn_1_A224(s32 fxNo, Vec *pos, f32 minPan, f32 maxPan, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;
    f32 sq;
    f32 pan;
    f32 inv;
    f32 mag;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    sq = dir.x * dir.x + dir.z * dir.z;
    mag = sqrtf(sq);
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
    HuAudFXPanning(fxNo, pan);
}

#pragma dont_inline on
void *__nw__FUl(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void *fn_1_A51C(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void fn_1_A54C(void *ptr)
{
    HuMemDirectFree(ptr);
}

void fn_1_A574(void *ptr)
{
    HuMemDirectFree(ptr);
}
#pragma dont_inline reset

u8 fn_1_A8B0(M713COL *a, M713COL *b);

/* Sphere overlap test between two shapes. */
s32 fn_1_A59C(M713COL *a, M713COL *b)
{
    Vec pa = a->trans;
    Vec pb = b->trans;
    Vec d;
    f32 ra = a->rot.x;
    f32 rb = b->rot.x;

    PSVECSubtract(&pa, &pb, &d);
    if (PSVECMag(&d) > ra + rb) {
        return 0;
    }
    return 1;
}

/* Circle test plus a height test: TRUE when `a` is not above `b`. */
s32 fn_1_A658(M713COL *a, M713COL *b)
{
    f32 diff;

    if (!fn_1_A8B0(a, b)) {
        return 0;
    }
    diff = a->trans.y - a->rot.x - b->trans.y;
    if (0.0f < diff) {
        return 0;
    }
    return 1;
}

/* TRUE when the XZ point is inside the shape's circle. */
s32 fn_1_A6F0(Vec *pos, M713COL *obj)
{
    f32 dx = pos->x - obj->trans.x;
    f32 dz = pos->z - obj->trans.z;
    f32 r = obj->rot.x;

    if (dx * dx + dz * dz > r * r) {
        return 0;
    }
    return 1;
}

/* Circle `a` (trans + radius rot.x) against the XZ segment of `b` (trans to rot). */
/* Normalize the XZ part of src into dst (no zero guard). */
void fn_1_A76C(Vec *src, Vec *dst)
{
    f32 inv = 1.0f / sqrtf(src->x * src->x + src->z * src->z);

    dst->x = src->x * inv;
    dst->z = src->z * inv;
}

u8 fn_1_A8B0(M713COL *a, M713COL *b)
{
    u8 in0;
    u8 in1;
    f32 cross;
    f32 dist;
    f32 r0;
    f32 dz0;
    f32 dx0;
    f32 r1;
    f32 dz1;
    f32 dx1;
    Vec seg;
    Vec ap;
    Vec n;
    Vec nn;
    Vec d;
    Vec hit;
    f32 inv;

    dx0 = b->trans.x - a->trans.x;
    dz0 = b->trans.z - a->trans.z;
    r0 = a->rot.x;
    if (dx0 * dx0 + dz0 * dz0 > r0 * r0) {
        in0 = 0;
    } else {
        in0 = 1;
    }
    if (in0) {
        return 1;
    }
    dx1 = b->rot.x - a->trans.x;
    dz1 = b->rot.z - a->trans.z;
    r1 = a->rot.x;
    if (dx1 * dx1 + dz1 * dz1 > r1 * r1) {
        in1 = 0;
    } else {
        in1 = 1;
    }
    if (in1) {
        return 1;
    }
    cross = 0.0f;
    seg.x = seg.y = seg.z = 0.0f;
    ap.x = ap.y = ap.z = 0.0f;
    n.x = n.y = n.z = 0.0f;
    nn.x = nn.y = nn.z = 0.0f;
    d.x = d.y = d.z = 0.0f;
    hit.x = hit.y = hit.z = 0.0f;
    seg.x = b->rot.x - b->trans.x;
    seg.z = b->rot.z - b->trans.z;
    ap.x = a->trans.x - b->trans.x;
    ap.z = a->trans.z - b->trans.z;
    cross = seg.x * ap.z + seg.z * ap.x;
    if (cross == 0.0f) {
        hit.x = a->trans.x;
        hit.z = a->trans.z;
    } else {
        n.x = seg.z * cross;
        n.z = -(seg.x * cross);
        inv = 1.0f / sqrtf(n.x * n.x + n.z * n.z);
        nn.x = n.x * inv;
        nn.z = n.z * inv;
        d.x = b->trans.x - a->trans.x;
        d.z = b->trans.z - a->trans.z;
        dist = fabsf(nn.x * d.x + nn.z * d.z);
        if (dist > a->rot.x) {
            return 0;
        }
        hit.x = a->trans.x + nn.x * dist;
        hit.z = a->trans.z + nn.z * dist;
    }
    if (b->trans.x < hit.x && hit.x < b->rot.x) {
        return 1;
    }
    if (b->rot.x < hit.x && hit.x < b->trans.x) {
        return 1;
    }
    if (b->trans.z < hit.z && hit.z < b->rot.z) {
        return 1;
    }
    if (b->rot.z < hit.z && hit.z < b->trans.z) {
        return 1;
    }
    return 0;
}

void fn_1_B3C4(void)
{
    s32 i;

    for (i = 0; i < lbl_1_bss_170; i++) {
        Hu3DModelKill(lbl_1_bss_150[i]);
        lbl_1_bss_130[i] = lbl_1_bss_150[i] = -1;
    }
}

void fn_1_B44C(s32 dataNum)
{
    if (lbl_1_bss_170 < 16) {
        lbl_1_bss_130[lbl_1_bss_170] = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        lbl_1_bss_150[lbl_1_bss_170] = Hu3DModelCameraCreate(lbl_1_bss_130[lbl_1_bss_170], 1);
        Hu3DCameraMotionOff(lbl_1_bss_150[lbl_1_bss_170]);
        lbl_1_bss_170++;
    }
}

void fn_1_B53C(s16 idx)
{
    if (lbl_1_bss_150[idx] != -1) {
        if (lbl_1_bss_172 != -1) {
            Hu3DCameraMotionOff(lbl_1_bss_150[lbl_1_bss_172]);
        }
        Hu3DCameraMotionStart(lbl_1_bss_150[idx], 1);
        lbl_1_bss_172 = idx;
    }
}

void fn_1_B5E8(s16 idx)
{
    if (lbl_1_bss_150[idx] != -1) {
        if (lbl_1_bss_172 != -1) {
            Hu3DCameraMotionOff(lbl_1_bss_150[lbl_1_bss_172]);
        }
        Hu3DCameraMotionOn(lbl_1_bss_150[idx], 1);
        lbl_1_bss_172 = idx;
    }
}

void fn_1_B694(void)
{
    if (lbl_1_bss_172 != -1) {
        Hu3DCameraMotionOff(lbl_1_bss_150[lbl_1_bss_172]);
        lbl_1_bss_172 = -1;
    }
}

u8 fn_1_B6F8(void)
{
    if (lbl_1_bss_172 == -1) {
        return 1;
    }
    return Hu3DMotionEndCheck(lbl_1_bss_150[lbl_1_bss_172]) != 0;
}

void fn_1_B764(s32 frames, f32 amp)
{
    Vec pos;
    Vec target;
    Vec up;

    if (lbl_1_bss_172 == -1) {
        if (lbl_1_bss_174 == 0) {
            Hu3DCameraPosGet(1, &pos, &up, &target);
            lbl_1_bss_1A8.x = pos.x;
            lbl_1_bss_1A8.y = pos.y;
            lbl_1_bss_1A8.z = pos.z;
            lbl_1_bss_1B4.x = target.x;
            lbl_1_bss_1B4.y = target.y;
            lbl_1_bss_1B4.z = target.z;
            lbl_1_bss_184 = 0.0f;
        }
        lbl_1_bss_174 = 1;
        lbl_1_bss_178 = frames;
        lbl_1_bss_17C = amp;
        lbl_1_bss_180 = 1.0f / frames;
    }
}

void fn_1_B8B0(void)
{
    Vec pos;
    Vec target;
    Vec up;
    Vec shake;
    Vec dPos;
    Vec dTarget;

    Hu3DCameraPosGet(1, &pos, &up, &target);
    if (--lbl_1_bss_178 < 0) {
        lbl_1_bss_174 = 0;
        Hu3DCameraPosSetV(1, &lbl_1_bss_1A8, &up, &lbl_1_bss_1B4);
        return;
    }
    lbl_1_bss_184 += lbl_1_bss_180;
    if (lbl_1_bss_184 > 1.0f) {
        lbl_1_bss_184 = 1.0f;
    }
    shake.x = -lbl_1_bss_17C + (lbl_1_bss_17C - -lbl_1_bss_17C) * frandf();
    shake.y = -lbl_1_bss_17C + (lbl_1_bss_17C - -lbl_1_bss_17C) * frandf();
    shake.z = 0.0f;
    PSVECScale(&shake, &shake, lbl_1_bss_184);
    PSVECAdd(&lbl_1_bss_1A8, &shake, &lbl_1_bss_188);
    PSVECAdd(&lbl_1_bss_1B4, &shake, &lbl_1_bss_194);
    PSVECSubtract(&lbl_1_bss_188, &pos, &dPos);
    PSVECSubtract(&lbl_1_bss_194, &target, &dTarget);
    PSVECScale(&dPos, &dPos, 0.5f);
    PSVECScale(&dTarget, &dTarget, 0.5f);
    PSVECAdd(&dPos, &pos, &pos);
    PSVECAdd(&dTarget, &target, &target);
    Hu3DCameraPosSetV(1, &pos, &up, &target);
}

void fn_1_BAF8(void)
{
    Vec pos;
    Vec target;
    Vec up;

    if (lbl_1_bss_172 == -1) {
        if (lbl_1_bss_174 == 0) {
            Hu3DCameraPosGet(1, &pos, &up, &target);
            lbl_1_bss_1A8.x = pos.x;
            lbl_1_bss_1A8.y = pos.y;
            lbl_1_bss_1A8.z = pos.z;
            lbl_1_bss_1B4.x = target.x;
            lbl_1_bss_1B4.y = target.y;
            lbl_1_bss_1B4.z = target.z;
        }
        lbl_1_bss_174 = 2;
    }
}

void fn_1_BBC0(void)
{
    Vec pos = lbl_1_bss_1A8;
    Vec target = lbl_1_bss_1B4;
    Vec up;
    Vec r;
    f32 s;

    lbl_1_bss_1A0 += 0.5f;
    fn_1_9984(&lbl_1_bss_1A0);
    s = sin(3.141592653589793 * lbl_1_bss_1A0 / 180.0);
    pos.y += 100.0f * s;
    pos.x += 50.0f * s;
    r = fn_1_C230(pos, target);
    up.x = r.x;
    up.y = r.y;
    up.z = r.z;
    Hu3DCameraPosSetV(1, &pos, &up, &target);
    fn_1_BE60();
    if (lbl_1_bss_1A4 == 1) {
        if (lbl_1_bss_1A0 == 0.0f || lbl_1_bss_1A0 == 180.0f) {
            lbl_1_bss_1A4 = 0;
            lbl_1_bss_174 = 0;
        }
    }
}

void fn_1_BDC8(Vec eye, Vec target)
{
    lbl_1_bss_1A8.x = eye.x;
    lbl_1_bss_1A8.y = eye.y;
    lbl_1_bss_1A8.z = eye.z;
    lbl_1_bss_1B4.x = target.x;
    lbl_1_bss_1B4.y = target.y;
    lbl_1_bss_1B4.z = target.z;
    fn_1_BE60();
}

static inline f32 M713Dot(Vec a, Vec b)
{
    return PSVECDotProduct(&a, &b);
}

/* Derive the orbit camera globals (Center/CRot/CZoom) from the current camera. */
void fn_1_BE60(void)
{
    Vec pos;
    Vec target;
    Vec up;
    Vec d;
    f32 dot;
    f32 ang;
    f32 roll;

    Hu3DCameraPosGet(1, &pos, &up, &target);
    Center.x = target.x;
    Center.y = target.y;
    Center.z = target.z;
    PSVECSubtract(&pos, &target, &d);
    CRot.x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / 3.141592653589793);
    CRot.y = 180.0 * (atan2(d.x, d.z) / 3.141592653589793);
    {
        Vec worldUp = { 0.0f, 1.0f, 0.0f };
        Vec upCopy = up;

        dot = PSVECDotProduct(&worldUp, &upCopy);
    }
    ang = acos(dot);
    roll = 57.29578f * ang;
    if (up.y < 0.0f) {
        roll = 360.0f - roll;
    }
    CRot.z = roll;
    CZoom = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
}

/* Same as fn_1_BE60, written with acosf. */
static inline void M713CameraSync(void)
{
    Vec pos;
    Vec target;
    Vec up;
    Vec d;
    f32 dot;
    f32 roll;

    Hu3DCameraPosGet(1, &pos, &up, &target);
    Center.x = target.x;
    Center.y = target.y;
    Center.z = target.z;
    PSVECSubtract(&pos, &target, &d);
    CRot.x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / 3.141592653589793);
    CRot.y = 180.0 * (atan2(d.x, d.z) / 3.141592653589793);
    {
        Vec worldUp = { 0.0f, 1.0f, 0.0f };
        Vec upCopy = up;

        dot = PSVECDotProduct(&worldUp, &upCopy);
    }
    roll = 57.29578f * acosf(dot);
    if (up.y < 0.0f) {
        roll = 360.0f - roll;
    }
    CRot.z = roll;
    CZoom = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
}

/* Compute the camera up vector for eye looking at target. */
Vec fn_1_C230(Vec eye, Vec target)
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

asm void fn_1_FE3C(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_FE5C
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_FE5C:
    mtctr r12
    bctr
}

/* Binds a ptmf to an object adjustment. */
M713DELEGATE *fn_1_FE64(s32 adj, M713DELEGATE *src, M713DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* ---- Job r1p1 ---- */

typedef struct M713Hook_s {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ s32 idx;
} M713HOOK;

typedef struct M713HookEv_s {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;
} M713HOOKEV;

void fn_1_F3D4(M713FX *self);
M713VFUNC lbl_1_data_2A0[3] = { NULL, NULL, (M713VFUNC)fn_1_F3D4 };
void fn_1_E178(M713FXHOST *self);
M713VFUNC lbl_1_data_2AC[3] = { NULL, NULL, (M713VFUNC)fn_1_E178 };

void *fn_1_F338(M713FX *self, s16 del);


void *fn_1_E0E8(M713FXHOST *self, s16 del)
{
    if (self) {
        self->vtbl = lbl_1_data_2AC;
        fn_1_F338(self->fx, 1);
        Hu3DLLightKill(self->mdl, self->light);
        Hu3DModelKill(self->mdl);
        M713DtorNop(&self->col, 0);
        fn_1_53C(self, 0);
        if (del > 0) {
            fn_1_A54C(self);
        }
    }
    return self;
}
void *fn_1_F338(M713FX *self, s16 del)
{
    s32 i;

    if (self) {
        self->vtbl = lbl_1_data_2A0;
        for (i = 0; i < 2; i++) {
            Hu3DModelKill(self->mdl[i]);
        }
        M713DtorNop(&self->col, 0);
        fn_1_53C(self, 0);
        if (del > 0) {
            fn_1_A54C(self);
        }
    }
    return self;
}

/* Stage camera object: every frame rebuild the orbit camera (mode 0), shake it (mode 1) or wobble it (mode 2). */
void fn_1_C2EC(OMOBJ *obj)
{
    f32 rx;
    f32 ry;
    f32 rz;
    Vec eye;
    Vec center;
    Vec up;
    Vec u;
    Vec axis;
    if (lbl_1_bss_172 != -1) {
        M713CameraSync();
    }
    if (lbl_1_bss_174 == 0) {
        rx = CRot.x;
        ry = CRot.y;
        rz = CRot.z;

        eye.x = Center.x + CZoom * (sin(3.141592653589793 * ry / 180.0) * cos(3.141592653589793 * rx / 180.0));
        eye.y = Center.y + CZoom * -sin(3.141592653589793 * rx / 180.0);
        eye.z = Center.z + CZoom * (cos(3.141592653589793 * ry / 180.0) * cos(3.141592653589793 * rx / 180.0));
        center.x = Center.x;
        center.y = Center.y;
        center.z = Center.z;
        u.x = sin(3.141592653589793 * ry / 180.0) * sin(3.141592653589793 * rx / 180.0);
        u.y = cos(3.141592653589793 * rx / 180.0);
        u.z = cos(3.141592653589793 * ry / 180.0) * sin(3.141592653589793 * rx / 180.0);
        PSVECSubtract(&eye, &center, &axis);
        PSVECNormalize(&axis, &axis);
        up.x = u.x * (axis.x * axis.x + (1.0f - axis.x * axis.x) * cos(3.141592653589793 * rz / 180.0)) + u.y * (axis.x * axis.y * (1.0 - cos(3.141592653589793 * rz / 180.0)) - axis.z * sin(3.141592653589793 * rz / 180.0)) + u.z * (axis.x * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) + axis.y * sin(3.141592653589793 * rz / 180.0));
        up.y = u.y * (axis.y * axis.y + (1.0f - axis.y * axis.y) * cos(3.141592653589793 * rz / 180.0)) + u.x * (axis.x * axis.y * (1.0 - cos(3.141592653589793 * rz / 180.0)) + axis.z * sin(3.141592653589793 * rz / 180.0)) + u.z * (axis.y * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) - axis.x * sin(3.141592653589793 * rz / 180.0));
        up.z = u.z * (axis.z * axis.z + (1.0f - axis.z * axis.z) * cos(3.141592653589793 * rz / 180.0)) + (u.x * (axis.x * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) - axis.y * sin(3.141592653589793 * rz / 180.0)) + u.y * (axis.y * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) + axis.x * sin(3.141592653589793 * rz / 180.0)));
        PSVECNormalize(&up, &up);
        Hu3DCameraPosSetV(1, &eye, &up, &center);
    } else if (lbl_1_bss_174 != 0) {
        if (lbl_1_bss_172 == -1) {
            switch (lbl_1_bss_174) {
                case 1:
                    fn_1_B8B0();
                    break;
                case 2:
                    fn_1_BBC0();
                    break;
            }
        }
    }
}

/* Stage camera setup: clears the camera motion tables, creates camera 1 and the stage object. */
void fn_1_B118(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        lbl_1_bss_130[i] = lbl_1_bss_150[i] = -1;
    }
    lbl_1_bss_170 = 0;
    lbl_1_bss_172 = -1;
    lbl_1_bss_174 = 0;
    lbl_1_bss_17C = 0.0f;
    lbl_1_bss_188.x = lbl_1_bss_188.y = lbl_1_bss_188.z = 0.0f;
    lbl_1_bss_194.x = lbl_1_bss_194.y = lbl_1_bss_194.z = 0.0f;
    lbl_1_bss_1A0 = 0.0f;
    lbl_1_bss_1A4 = 0;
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
    omAddObjEx(lbl_1_bss_0.man, 0x7FDA, 0, 0, -1, fn_1_C2EC);
}

#pragma dont_inline on
M713FX *fn_1_F284(M713FX *self, s16 a, s16 b)
{
    fn_1_4F4((M713BASE *)self);
    memset(&self->col, 0, 4);
    self->vtbl = lbl_1_data_2A0;
    self->on = 0;
    self->vx = 0.0f;
    self->vz = 0.0f;
    self->tpLvl = 1.0f;
    self->a = a;
    self->b = b;
    // MATCH HACK
    asm {
        opword 0x7FE3FB78
        opword 0x81830058
        lwz r12, 8(r12)
        mtctr r12
        bctrl
    }
    return self;
}
#pragma dont_inline reset

#pragma dont_inline on
M713FXHOST *fn_1_E034(M713FXHOST *self, s16 a, s16 b)
{
    M713FX *fx;

    fn_1_4F4((M713BASE *)self);
    memset(&self->col, 0, 4);
    self->vtbl = lbl_1_data_2AC;
    self->a = a;
    self->fx = NULL;
    // MATCH HACK
    asm {
        opword 0x7FE3FB78
        opword 0x81830484
        lwz r12, 8(r12)
        mtctr r12
        bctrl
    }
    fx = __nw__FUl(sizeof(M713FX));
    if (fx) {
        fx = fn_1_F284(fx, a, b);
    }
    self->fx = fx;
    return self;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_EBF8(M713FXHOST *self, Vec *pos)
{
    self->pos.x = pos->x;
    self->pos.y = pos->y;
    self->pos.z = pos->z;
    if (self->fx) {
        fn_1_F5C8((M713POS *)self->fx, pos);
    }
}
#pragma dont_inline reset

/* Class A constructor. */
M713OBJA *__ct__8M713ObjAFsPsPsPPvPstruct(M713OBJA *self, s16 no, s16 *param, s16 *mdls, void **args, Vec *pos)
{
    M713FXHOST *sub;
    s32 i;
    s32 j;

    fn_1_4F4((M713BASE *)self);
    self->vtbl = lbl_1_data_210;
    self->p0 = param[0];
    self->p1 = param[2];
    self->p2 = param[3];
    self->no = no;
    self->pos = *pos;
    self->scale = 1.0f;
    for (i = 0; i < 2; i++) {
        self->args[i] = args[i];
    }
    for (j = 0; j < 3; j++) {
        self->mdlIn[j] = mdls[j];
    }
    // MATCH HACK
    asm {
        opword 0x7FE3FB78
        opword 0x81830070
        lwz r12, 8(r12)
        mtctr r12
        bctrl
    }
    {
        f32 height[5] = { 126.0f, 198.0f, 270.0f, 342.0f, 54.0f };
        Vec v;

        sub = __nw__FUl(sizeof(M713FXHOST));
        if (sub) {
            sub = fn_1_E034(sub, no, param[1]);
        }
        self->sub = sub;
        v.x = v.y = v.z = 0.0f;
        v.y = height[no];
        fn_1_EBF8(self->sub, &v);
    }
    return self;
}

/* ptmf helpers */
#pragma dont_inline on
/* MATCH HACK */
asm s32 fn_1_FD40(M713DELEGATE *m)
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

/* Compare two member pointers: 0 when equal. */
asm u8 fn_1_FD70(M713DELEGATE *a, M713DELEGATE *b)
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
#pragma dont_inline reset

/* Member call thunks. */
asm void fn_1_FDAC(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_FDD8
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_FDD8:
    mtctr r12
    bctr
}

asm void fn_1_FDE0(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_FE0C
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_FE0C:
    mtctr r12
    bctr
}

asm void fn_1_FE14(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_FE34
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_FE34:
    mtctr r12
    bctr
}

/* Runs the state delegate of the player. */
void fn_1_3284(register M713PLAYER *thisP)
{
    if (fn_1_FD40(&thisP->state)) {
        // MATCH HACK
        asm {
            opword 0x7FE3FB78
            addi r12, thisP, 0x58
            bl fn_1_FE14
            nop
        }
    }
}

void fn_1_7870(M713OBJB *self, s16 idx)
{
    Hu3DMotionSet(self->mdl, self->mot[idx]);
}

void fn_1_7B20(void) { }

static inline void M713SubInit(M713SUB *sub, s16 no)
{
    memset(&sub->col, 0, 4);
    memset(sub, 0, sizeof(M713SUB));
    sub->no = no;
}

/* Player constructor. */
M713PLAYER *__ct__10M713PlayerFlls(M713PLAYER *self, s32 idx, s32 arg, s16 no)
{
    M713SUB *sub;

    fn_1_4F4((M713BASE *)self);
    memset(&self->col, 0, 4);
    self->vtbl = lbl_1_data_134;
    self->idx = idx;
    self->arg6C = arg;
    self->dead = 0;
    self->ready = 0;
    self->curMot = 2;
    sub = &self->subBC;
    memset(&sub->col, 0, 4);
    memset(&self->subBC, 0, 0xa4);
    self->subBC.no = (s16)no;
    asm {
        opword 0x7FE3FB78
        opword 0x818300B8
        lwz r12, 8(r12)
        mtctr r12
        bctrl
    }
    return self;
}

/* Hook callback: store the player's pose and report whether it may continue (FALSE once finished in WINNER). */
u8 fn_1_4134(M713HOOK *self, M713HOOKEV *ev)
{
    s32 val;
    M713PLAYER *player;

    if (ev->unk8 != 0) {
        return 0;
    }
    val = ev->unk4;
    player = lbl_1_bss_0.players[self->idx];
    player->target = val;
    switch (MgSeqModeGet()) {
        case 7:
            if ((s32)player->ready != 0) {
                return 0;
            }
            break;
    }
    return 1;
}

M713OBJB *fn_1_7498(M713OBJB *self, s16 a, void *b)
{
    fn_1_4F4((M713BASE *)self);
    memset(&self->col, 0, 4);
    self->vtbl = lbl_1_data_204;
    self->speed = 7.0f;
    self->sector = 0;
    self->unk8E = a;
    self->unk96 = 0;
    self->anim = b;
    // MATCH HACK
    asm {
        opword 0x7FE3FB78
        opword 0x818300A0
        lwz r12, 8(r12)
        mtctr r12
        bctrl
    }
    return self;
}

static inline void M713DrawPosSet(M713DRAW *d, Vec pos)
{
    d->pos.x = pos.x;
    d->pos.y = pos.y;
    d->pos.z = pos.z;
}

static inline void M713DrawRotSet(M713DRAW *d, Vec rot)
{
    d->rot.x = rot.x;
    d->rot.y = rot.y;
    d->rot.z = rot.z;
}

static inline void M713DrawScaleSet(M713DRAW *d, f32 scale)
{
    d->scale = scale;
}

static inline void M713DrawAlphaSet(M713DRAW *d, f32 alpha)
{
    d->alpha = alpha;
}

static inline void M713DrawSizeSet(M713DRAW *d, f32 size)
{
    d->size = size;
}

static inline void M713DrawModeSet(M713DRAW *d, s16 mode)
{
    d->mode = mode;
}

void fn_1_D1F0(HU3DMODEL *model, Mtx *mtx);
void fn_1_D328(M713DRAW *self);
void fn_1_D774(M713DRAW *self);

#pragma dont_inline on
M713DRAW *fn_1_D0C0(M713DRAW *self, ANIMDATA *anim, Vec *pos)
{
    fn_1_4F4((M713BASE *)self);
    self->anim = anim;
    self->mode = 0;
    self->pos = *pos;
    self->scale = 1.0f;
    self->alpha = 1.0f;
    self->mdl = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)fn_1_D1F0);
    self->model = &Hu3DData[self->mdl];
    self->model->hookData = self;
    Hu3DModelLayerSet(self->mdl, 2);
    return self;
}
#pragma dont_inline reset

void fn_1_D234(M713DRAW *self, Mtx *mtx)
{
    Mtx m;

    if (self->mode != 0) {
        PSMTXTrans(m, self->pos.x, self->pos.y, self->pos.z);
        mtxScaleCat(m, self->scale, self->scale, self->scale);
        mtxRotCat(m, self->rot.x, self->rot.y, self->rot.z);
        PSMTXConcat(*mtx, m, m);
        GXLoadPosMtxImm(m, 0);
        GXSetCullMode(GX_CULL_NONE);
        GXSetZMode(GX_TRUE, GX_LESS, GX_FALSE);
        HuSprTexLoad(self->anim, 0, 0, GX_CLAMP, GX_CLAMP, GX_TRUE);
        switch (self->mode) {
            case 1:
                fn_1_D328(self);
                break;
            case 2:
                fn_1_D774(self);
                break;
        }
    }
}

void fn_1_D328(M713DRAW *self)
{
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    {
        GXColor base = { 0x00, 0x00, 0x40, 0x80 };

        base.a = base.a * self->alpha;
        GXSetTevColor(GX_TEVREG0, base);
    }
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT0, GX_DF_CLAMP, GX_AF_SPOT);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(-self->size, 0.0f, 0.6f * -self->size);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(self->size, 0.0f, 0.6f * -self->size);
    GXTexCoord2f32(0.0f, 1.0f);
    GXPosition3f32(self->size, 0.0f, 0.6f * self->size);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(-self->size, 0.0f, 0.6f * self->size);
    GXTexCoord2f32(1.0f, 0.0f);
}

void fn_1_D774(M713DRAW *self)
{
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_RASA, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(-self->size, 0.0f, -self->size);
    GXColor4u8(0, 0, 0, 0xD0);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(self->size, 0.0f, -self->size);
    GXColor4u8(0, 0, 0, 0xD0);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(self->size, 0.0f, self->size);
    GXColor4u8(0, 0, 0, 0xD0);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(-self->size, 0.0f, self->size);
    GXColor4u8(0, 0, 0, 0xD0);
    GXTexCoord2f32(0.0f, 1.0f);
}

/* Effect object: a particle burst that deletes itself when all particles are gone, size 0x14. */
struct M713Part_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ ANIMDATA *anim;
    /* 0x0C */ HU3D_PARTICLE *part;
    /* 0x10 */ s16 mdl;
};

void fn_1_DD50(OMOBJ *obj);
void fn_1_DE08(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);

#pragma dont_inline on
M713PART *fn_1_DBC4(M713PART *self, ANIMDATA *anim, Vec *pos)
{
    fn_1_4F4((M713BASE *)self);
    self->anim = anim;
    self->obj = omAddObjEx(lbl_1_bss_0.man, 0x67, 0, 0, -1, fn_1_DD50);
    self->obj->work[0] = (u32)self;
    self->mdl = Hu3DParticleCreate(self->anim, 0x20);
    self->part = Hu3DData[self->mdl].hookData;
    self->part->work = self;
    Hu3DParticleBlendModeSet(self->mdl, 0);
    Hu3DModelPosSetV(self->mdl, pos);
    Hu3DModelLayerSet(self->mdl, 5);
    Hu3DParticleScaleSet(self->mdl, 0.0f);
    Hu3DParticleTPLvlSet(self->mdl, 0.0f);
    Hu3DParticleHookSet(self->mdl, fn_1_DE08);
    return self;
}
#pragma dont_inline reset

/* Destructor of the particle effect object. */
void *fn_1_DCD0(M713PART *self, s16 del)
{
    if (self) {
        self->part->work = NULL;
        Hu3DModelKill(self->mdl);
        omDelObjEx(lbl_1_bss_0.man, self->obj);
        fn_1_53C(self, 0);
        if (del > 0) {
            fn_1_A54C(self);
        }
    }
    return self;
}

void fn_1_DD8C(M713PART *self)
{
    if (self->part->dataCnt < 0 && self) {
        self->part->work = NULL;
        Hu3DModelKill(self->mdl);
        omDelObjEx(lbl_1_bss_0.man, self->obj);
        fn_1_53C(self, 0);
        fn_1_A54C(self);
    }
}

/* Particle hook: ring of particles that fly outwards and fade out. */
void fn_1_DE08(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    HU3D_PARTICLE_DATA *end;
    f32 ang;
    s32 a;
    s32 n;

    end = particle->data + particle->maxCnt;
    if (particle->count == 0) {
        for (p = particle->data; p != end; p++) {
            ang = -3.141592653589793 + 6.283185307179586 * frandf();
            p->vel.x = cos(ang);
            p->vel.y = 0.0f;
            p->vel.z = sin(ang);
            p->pos.x = 100.0f * p->vel.x;
            p->pos.y = 50.0f;
            p->pos.z = 100.0f * p->vel.z;
            p->vel.x *= 10.0f;
            p->vel.z *= 10.0f;
            p->color.a = 0x40;
            p->scale = 100.0f;
        }
    }
    n = 0;
    for (q = particle->data; q != end; q++) {
        if (q->scale <= 0.0f) {
            continue;
        }
        PSVECAdd(&q->vel, &q->pos, &q->pos);
        q->vel.x *= 0.95f;
        q->vel.y += 0.2f;
        q->vel.z *= 0.95f;
        a = q->color.a;
        a -= 2;
        if (a < 0) {
            a = 0;
            q->scale = 0.0f;
            particle->dataCnt = -1;
        }
        q->color.a = a;
        n++;
    }
    particle->emitCnt = n;
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

static inline void M713FxAlphaSet(M713FX *fx, f32 v)
{
    fx->vx = v;
}

static inline void M713FxAlphaTgtSet(M713FX *fx, f32 v)
{
    fx->vz = v;
}

/* Effect host states (delegates of M713FXHOST). */
void fn_1_FC18(M713FX *self);
void fn_1_FCAC(M713FX *self);
void fn_1_E77C(M713FXHOST *self);
void fn_1_E7CC(M713FXHOST *self);
void fn_1_E918(M713FXHOST *self);
void fn_1_EB40(M713FXHOST *self);

M713DELEGATE lbl_1_data_220 = { 0, -1, fn_1_E77C };
M713DELEGATE lbl_1_data_22C = { 0, -1, fn_1_E7CC };
M713DELEGATE lbl_1_data_238 = { 0, -1, fn_1_E77C };
M713DELEGATE lbl_1_data_244 = { 0, -1, fn_1_E918 };
M713DELEGATE lbl_1_data_250 = { 0, -1, fn_1_E77C };

M713DELEGATE lbl_1_data_25C = { 0, -1, fn_1_FC18 };
M713DELEGATE lbl_1_data_288 = { 0, -1, fn_1_FCAC };
M713DELEGATE lbl_1_data_294 = { 0, -1, fn_1_FC18 };
u8 lbl_1_rodata_944[4] = { 0x50, 0x50, 0xB4, 0xA0 };

/* Effect host init (vtbl[2]): update object, draw hook, light, the 5 random poly lines. */
void fn_1_E178(M713FXHOST *self)
{
    s32 i;
    s32 j;
    Vec p;

    self->obj = omAddObjEx(lbl_1_bss_0.man, 0x68, 0, 0, -1, fn_1_E620);
    self->obj->work[0] = (u32)self;
    self->mdl = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)fn_1_EC80);
    self->model = &Hu3DData[self->mdl];
    self->model->hookData = self;
    Hu3DModelLayerSet(self->mdl, 3);
    self->light = Hu3DLLightCreate(self->mdl, 0.0f, 0.0f, 500.0f, 0.0f, 1.0f, -0.4f, 0xFF, 0xFF, 0xFF);
    Hu3DLLightInfinitytSet(self->mdl, self->light);
    Hu3DLLightStaticSet(self->mdl, self->light, 1);
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 16; j++) {
            p.x = -30.000002f + 60.000004f * frandf();
            p.y = -30.000002f + 60.000004f * frandf();
            p.z = 0.0f;
            if (j == 0 || j == 15) {
                p.y = 0.0f;
            }
            self->pts[i][j][0] = p.x;
            *(f32 *)((u8 *)&self->pts[i][j][0] + 4) = p.y;
            *(f32 *)((u8 *)&self->pts[i][j][0] + 8) = p.z;
        }
    }
    self->base.x = 0.0f;
    self->base.y = 80.0f;
    self->base.z = 0.0f;
    self->pos.x = self->pos.y = self->pos.z = 0.0f;
    self->spin = 0.0f;
    self->frame = 0;
    self->timer = 0;
    self->timerEnd = 180;
    self->vx = 0.0f;
    self->vz = 0.0f;
    self->color[0] = lbl_1_rodata_944[0];
    self->color[1] = lbl_1_rodata_944[1];
    self->color[2] = lbl_1_rodata_944[2];
    self->color[3] = lbl_1_rodata_944[3];
    self->unk450 = 0.0f;
    self->unk454 = 0;
    self->alpha = 1.0f;
    self->unk464 = 0;
    self->active = self->draw = 0;
    {
        M713DELEGATE next = lbl_1_data_220;

        self->state = next;
    }
}

#pragma dont_inline on
void fn_1_E4DC(M713FXHOST *self)
{
    Vec p;
    f32 ang;

    self->active = 1;
    ang = 0.0f;
    self->vx = 2.0 * (7.199999809265137 * sin(ang));
    self->vz = 100.0 * (-7.199999809265137 * cos(ang));
    p = self->base;
    p.x += self->vz;
    p.y = 0.0f;
    self->col.trans.x = p.x;
    self->col.trans.y = p.y;
    self->col.trans.z = p.z;
    {
        f32 v = self->vx;
        M713FX *f = self->fx;

        f->vx = v;
    }
    {
        f32 v = self->vz;
        M713FX *f = self->fx;

        f->vz = v;
    }
}
#pragma dont_inline reset

/* Effect host update: run the state, spin and place the lines. */
void fn_1_E65C(register M713FXHOST *thisP)
{
    Vec v;
    Mtx tr;
    Mtx rot;
    f32 zoff;

    if (fn_1_FD40(&thisP->state)) {
        asm {
            opword 0x7FE3FB78 // MATCH HACK
            addi r12, thisP, 0x468
            bl fn_1_FE14
            nop
        }
    }
    thisP->pos.z += thisP->spin;
    zoff = lbl_1_rodata_980;
    PSMTXTrans(tr, thisP->base.x + thisP->vz, thisP->base.y, thisP->base.z - zoff);
    PSMTXRotRad(rot, 'y', 0.017453292f * thisP->pos.y);
    PSMTXConcat(tr, rot, thisP->mtx);
    v = thisP->base;
    v.x += thisP->vz;
    v.y = lbl_1_rodata_914;
    thisP->col.trans.x = v.x;
    thisP->col.trans.y = v.y;
    thisP->col.trans.z = v.z;
    thisP->frame++;
}

/* Effect host state: idle until switched on. */
void fn_1_E77C(M713FXHOST *self)
{
    if (self->active == 1) {
        M713DELEGATE next = lbl_1_data_22C;

        self->state = next;
    }
}

void fn_1_E7CC(M713FXHOST *self)
{
    s32 sec;
    M713FX *fx;

    switch (MgSeqModeGet()) {
        default:
            self->active = 0;
            {
                M713DELEGATE next = lbl_1_data_238;

                self->state = next;
            }
            break;
        case MGSEQ_MODE_MAIN:
        case MGSEQ_MODE_FADEIN:
            if (++self->timer > 20) {
                sec = (u32)MgSeqTimerValueGet() / 60;
                if (sec >= 20) {
                    self->timerEnd = 160;
                } else if (sec >= 10) {
                    self->timerEnd = 140;
                } else if (sec >= 0) {
                    self->timerEnd = 120;
                }
                self->timer = 0;
                fx = self->fx;
                fx->on = 1;
                self->col.active = 1;
                {
                    M713DELEGATE next = lbl_1_data_244;

                    self->state = next;
                }
            }
            break;
    }
}

/* Effect host state: sweep the burst (vx/vz follow a half sine), then switch off. */
void fn_1_E918(M713FXHOST *self)
{
    f32 ang;

    ang = 3.141592653589793 * ((180.0f * self->timer) / self->timerEnd) / 180.0;
    self->vx = 2.0 * (7.199999809265137 * sin(ang));
    self->vz = 100.0 * (-7.199999809265137 * cos(ang));
    self->draw = 1;
    {
        f32 v = self->vx;
        M713FX *f = self->fx;

        f->vx = v;
    }
    {
        f32 v = self->vz;
        M713FX *f = self->fx;

        f->vz = v;
    }
    if (self->timer >= self->timerEnd) {
        M713FX *fx;

        self->timer = 0;
        self->active = 0;
        fx = self->fx;
        fx->on = 0;
        self->col.active = 0;
        {
            M713DELEGATE next = lbl_1_data_250;

            self->state = next;
        }
    } else {
        self->timer++;
        switch (MgSeqModeGet()) {
            case MGSEQ_MODE_FADEIN:
            case MGSEQ_MODE_START:
            case MGSEQ_MODE_MAIN:
                break;
            default:
                fn_1_EB40(self);
                break;
        }
    }
}

/* Effect host: fade the glow out. */
void fn_1_EB40(M713FXHOST *self)
{
    self->alpha -= 0.02f;
    {
        f32 v = self->alpha;
        M713FX *f = self->fx;

        f->tpLvl = v;
    }
    if (!(self->alpha > 0.0f)) {
        self->alpha = 0.0f;
        {
            f32 v = self->alpha;
            M713FX *f = self->fx;

            f->tpLvl = v;
        }
    }
}

/* Effect host draw hook: a bundle of 5 additive line strips swept by vx/vz. */
void fn_1_ECC4(M713FXHOST *self, Mtx *mtx)
{
    Mtx rotY;
    Mtx rotZ;
    Mtx tr;
    GXColor col;
    s32 n;
    s32 i;
    s32 j;
    s32 idx;
    Vec v;

    if (self->draw == 1) {
        self->draw = 0;
        PSMTXRotRad(rotZ, 'z', 0.017453292f * self->pos.z);
        PSMTXRotRad(rotY, 'y', 0.017453292f * self->pos.y);
        PSMTXTrans(tr, self->base.x, self->base.y, self->base.z);
        PSMTXConcat(*mtx, tr, tr);
        PSMTXConcat(tr, rotY, rotY);
        PSMTXConcat(rotY, rotZ, rotZ);
        GXLoadPosMtxImm(rotZ, 0);
        GXSetCullMode(GX_CULL_NONE);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetNumTexGens(0);
        col.r = self->color[0];
        col.g = self->color[1];
        col.b = self->color[2];
        col.a = self->color[3];
        col.a = col.a * self->alpha;
        GXSetTevColor(GX_TEVREG0, col);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetLineWidth(0x18, GX_TO_ZERO);
        n = (s32)(self->vx / 0.96f) + 1;
        n = n % 17;
        if (n < 2) {
            n = 2;
        }
        for (i = 0; i < 5; i++) {
            GXBegin(GX_LINESTRIP, GX_VTXFMT0, n);
            v.x = self->pts[i][0][0];
            v.y = *(f32 *)((u8 *)&self->pts[i][0][0] + 4);
            v.z = *(f32 *)((u8 *)&self->pts[i][0][0] + 8);
            v.z = lbl_1_rodata_930 * -self->vx / 2.0f;
            GXPosition3f32(v.x + self->vz, v.y, v.z);
            for (j = 0; j < n - 2; j++) {
                idx = (u32)(j + ((u32)self->frame >> 1)) % (u32)(n - 2) + 1;
                v.x = self->pts[i][idx][0];
                v.y = *(f32 *)((u8 *)&self->pts[i][idx][0] + 4);
                v.z = *(f32 *)((u8 *)&self->pts[i][idx][0] + 8);
                v.z = lbl_1_rodata_930 * (0.96f * (j + 1)) - lbl_1_rodata_930 * self->vx / 2.0f;
                GXPosition3f32(v.x + self->vz, v.y, v.z);
            }
            v.x = self->pts[i][15][0];
            v.y = *(f32 *)((u8 *)&self->pts[i][15][0] + 4);
            v.z = *(f32 *)((u8 *)&self->pts[i][15][0] + 8);
            v.z = lbl_1_rodata_930 * self->vx / 2.0f;
            GXPosition3f32(v.x + self->vz, v.y, v.z);
        }
    }
}

static inline void M713StageAdd(M713COL *c)
{
    M713STAGE *stage = lbl_1_bss_0.stage;

    if (stage->listCnt < 50) {
        stage->list[stage->listCnt++] = c;
    }
}

/* Effect class (wall segments): init (vtbl[2]): two models, the wall shape in the stage list. */
void fn_1_F3D4(M713FX *self)
{
    s32 i;
    M713COL *col;

    self->obj = omAddObjEx(lbl_1_bss_0.man, 0x69, 0, 0, -1, fn_1_FB64);
    self->obj->work[0] = (u32)self;
    for (i = 0; i < 2; i++) {
        self->mdl[i] = Hu3DModelLink(self->b);
        Hu3DModelAttrSet(self->mdl[i], 0x40000001);
        Hu3DModelAttrReset(self->mdl[i], 1);
        Hu3DModelLayerSet(self->mdl[i], 2);
    }
    self->pos.x = self->pos.y = self->pos.z = 0.0f;
    {
        s16 bits[5] = { 0x10, 0x20, 0x40, 0x80, 0x100 };

        self->col.active = 0;
        self->col.bit = (s16)bits[self->a];
    }
    self->col.shape = 1;
    self->col.mask = 0;
    self->col.hit = 0;
    self->col.trans.x = self->col.trans.y = self->col.trans.z = 0.0f;
    self->col.rot.x = self->col.rot.y = self->col.rot.z = 0.0f;
    col = (M713COL *)self;
    if (col) {
        col = (M713COL *)((u8 *)col + 8);
    }
    {
        M713COL *p = col;
        M713STAGE *st = lbl_1_bss_0.stage;

        if (st->listCnt < 50) {
            st->list[st->listCnt++] = p;
        }
    }
    {
        M713DELEGATE next = lbl_1_data_25C;

        self->state = next;
    }
}

/* Effect class: place the two wall segments and models next to the host, in the direction of pos.y. */
void fn_1_F5E4(M713FX *self)
{
    f32 tbl[2] = { -1.0f, 1.0f };
    f32 len;
    f32 off;
    s32 sect;
    f32 sx;
    f32 cz;
    f32 ox;
    f32 oz;
    f32 x;
    f32 z;
    s32 i;

    len = lbl_1_rodata_930 * self->vx / 2.0f;
    off = 0.97f * self->vz;
    sect = (s32)self->pos.y / 45;
    sx = len * sin(3.141592653589793 * self->pos.y / 180.0);
    cz = len * cos(3.141592653589793 * self->pos.y / 180.0);
    switch (sect) {
        case 0:
            ox = off * -cos(3.141592653589793 * self->pos.y / 180.0);
            oz = off * sin(3.141592653589793 * self->pos.y / 180.0);
            break;
        case 1:
            ox = off * -cos(3.141592653589793 * self->pos.y / 180.0);
            oz = off * sin(3.141592653589793 * self->pos.y / 180.0);
            break;
        case 2:
            ox = off * -cos(3.141592653589793 * self->pos.y / 180.0);
            oz = off * sin(3.141592653589793 * self->pos.y / 180.0);
            break;
        case 3:
            ox = off * -cos(3.141592653589793 * self->pos.y / 180.0);
            oz = off * -sin(3.141592653589793 * self->pos.y / 180.0);
            break;
        case 4:
            ox = off * -cos(3.141592653589793 * self->pos.y / 180.0);
            oz = off * sin(3.141592653589793 * self->pos.y / 180.0);
            break;
        case 5:
            ox = off * -cos(3.141592653589793 * self->pos.y / 180.0);
            oz = off * sin(3.141592653589793 * self->pos.y / 180.0);
            break;
        case 6:
            ox = off * cos(3.141592653589793 * self->pos.y / 180.0);
            oz = off * sin(3.141592653589793 * self->pos.y / 180.0);
            break;
        case 7:
            ox = off * -cos(3.141592653589793 * self->pos.y / 180.0);
            oz = off * sin(3.141592653589793 * self->pos.y / 180.0);
            break;
    }
    for (i = 0; i < 2; i++) {
        x = sx * tbl[i] - ox;
        z = cz * tbl[i] - oz;
        Hu3DModelPosSet(self->mdl[i], x, 80.0f, z);
        (&self->col.trans)[i].x = x;
        (&self->col.trans)[i].y = 60.000004f;
        (&self->col.trans)[i].z = z;
    }
}

/* Effect class update: run the state, fade the models with tpLvl. */
void fn_1_FBA0(register M713FX *thisP)
{
    if (fn_1_FD40(&thisP->state)) {
        asm {
            opword 0x7FE3FB78 // MATCH HACK
            addi r12, thisP, 0x5c
            bl fn_1_FE14
            nop
        }
    }
    if (lbl_1_rodata_908 != thisP->tpLvl) {
        Hu3DModelTPLvlSet(thisP->mdl[0], thisP->tpLvl);
        Hu3DModelTPLvlSet(thisP->mdl[1], thisP->tpLvl);
    }
}

/* Effect class state: while switched on, show and place the walls; switch off hides them. */
void fn_1_FC18(M713FX *self)
{
    if (self->on == 1) {
        M713DELEGATE next;

        fn_1_F5E4(self);
        next = lbl_1_data_288;
        self->state = next;
    }
    self->col.active = 0;
    Hu3DModelAttrSet(self->mdl[0], 1);
    Hu3DModelAttrSet(self->mdl[1], 1);
}

void fn_1_FCAC(M713FX *self)
{
    if (self->on == 0) {
        M713DELEGATE next = lbl_1_data_294;

        self->state = next;
    }
    fn_1_F5E4(self);
    self->col.active = 1;
    Hu3DModelAttrReset(self->mdl[0], 1);
    Hu3DModelAttrReset(self->mdl[1], 1);
}

/* Class A states (delegates of M713OBJA). */
void fn_1_6A6C(M713OBJA *self);
void fn_1_6B48(M713OBJA *self);
void fn_1_6C34(M713OBJA *self);
void fn_1_6CD8(M713OBJA *self);
void fn_1_6E2C(M713OBJA *self);
void fn_1_6F84(M713OBJA *self);
void fn_1_72E0(M713OBJA *self);
void fn_1_7A4C(M713OBJB *self);
void fn_1_7B24(M713OBJB *self);
void fn_1_7CF0(M713OBJB *self);
void fn_1_7EF0(void);

M713DELEGATE lbl_1_data_144 = { 0, -1, fn_1_6A6C };
M713DELEGATE lbl_1_data_150 = { 0, -1, fn_1_6C34 };
M713DELEGATE lbl_1_data_15C = { 0, -1, fn_1_72E0 };
M713DELEGATE lbl_1_data_168 = { 0, -1, fn_1_7494 };
M713DELEGATE lbl_1_data_174 = { 0, -1, fn_1_6C34 };
M713DELEGATE lbl_1_data_180 = { 0, -1, fn_1_6CD8 };
M713DELEGATE lbl_1_data_18C = { 0, -1, fn_1_6E2C };
M713DELEGATE lbl_1_data_198 = { 0, -1, fn_1_6F84 };
M713DELEGATE lbl_1_data_1A4 = { 0, -1, fn_1_72E0 };
M713DELEGATE lbl_1_data_1B0 = { 0, -1, fn_1_6B48 };
M713DELEGATE lbl_1_data_1BC = { 0, -1, fn_1_6A6C };
M713DELEGATE lbl_1_data_1C8 = { 0, -1, fn_1_7494 };
M713DELEGATE lbl_1_data_1D4 = { 0, -1, fn_1_7A4C };
M713DELEGATE lbl_1_data_1E0 = { 0, -1, fn_1_7B24 };
M713DELEGATE lbl_1_data_1EC = { 0, -1, fn_1_7CF0 };
M713DELEGATE lbl_1_data_1F8 = { 0, -1, fn_1_7EF0 };

s32 lbl_1_rodata_690[5] = { 0x55E, 0x55F, 0x560, 0x561, 0x562 };
s32 lbl_1_rodata_6A4[5] = { 0x563, 0x564, 0x565, 0x566, 0x567 };

void fn_1_6A6C(M713OBJA *self)
{

    if (self->no == 0 && MgSeqModeGet() == MGSEQ_MODE_FADEIN) {
        if (MgSeqFrameNoGet() == 245) {
            Hu3DModelAttrReset(self->mdl[0], 0x40000002);
            {
                M713DELEGATE next = lbl_1_data_150;
                self->state = next;
            }
        }
    } else if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        {
            M713DELEGATE next = lbl_1_data_15C;
            self->state = next;
        }
    }
}

void fn_1_6B48(M713OBJA *self)
{
    if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
        {
            M713DELEGATE next = lbl_1_data_168;
            self->state = next;
        }
    }
    if (!((self->timer += lbl_1_rodata_76C) < self->timerEnd)) {
        Hu3DMotionSpeedSet(self->mdl[0], 2.0f);
        Hu3DModelAttrReset(self->mdl[0], 0x40000002);
        {
            M713DELEGATE next = lbl_1_data_174;
            self->state = next;
        }
    }
}

void fn_1_6C34(M713OBJA *self)
{

    if (!(Hu3DMotionTimeGet(self->mdl[0]) < 90.0f)) {
        f32 speed = 1.0f / 3.0f;

        Hu3DMotionSpeedSet(self->mdl[0], speed);
        {
            M713DELEGATE next = lbl_1_data_180;
            self->state = next;
        }
    }
}

void fn_1_6CD8(M713OBJA *self)
{
    f32 old = self->vel.y;
    f32 move;

    self->vel.y = self->vel.y + 4.0f * -lbl_1_bss_128[0];
    move = 0.5f * (old + self->vel.y);
    self->pos.y += move;
    if (!(self->pos.y > 100.0f)) {
        self->timer = 0.0f;
        self->pos.y = 100.0f;
        self->vel.x = self->vel.y = self->vel.z = 0.0f;
        Hu3DMotionSpeedSet(self->mdl[0], 1.0f);
        HuAudFXPlay(lbl_1_rodata_690[self->no]);
        {
            M713DELEGATE next = lbl_1_data_18C;
            self->state = next;
        }
    }
}

void fn_1_6E2C(M713OBJA *self)
{
    M713PART *fx;
    Vec p;
    Vec *pp;

    fx = __nw__FUl(0x14);
    if (fx) {
        p = self->pos;
        pp = &p;
        fx = fn_1_DBC4(fx, self->args[1], pp);
    }
    fn_1_E4DC(self->sub);
    Hu3DModelAttrReset(self->mdl[1], 0x40000002);
    Hu3DModelAttrReset(self->mdl[1], 1);
    Hu3DMotionTimeSet(self->mdl[1], 0.0f);
    Hu3DModelAttrReset(self->mdl[2], 0x40000002);
    Hu3DModelAttrReset(self->mdl[2], 1);
    Hu3DMotionTimeSet(self->mdl[2], 0.0f);
    self->timer = 0.0f;
    Hu3DModelAttrReset(self->mdl[0], 0x40000002);
    HuAudFXPlay(lbl_1_rodata_6A4[self->no]);
    {
        M713DELEGATE next = lbl_1_data_198;
        self->state = next;
    }
}

void fn_1_6F84(M713OBJA *self)
{
    s32 secs;
    M713GAME *game;

    self->timer += 1.0f / 60.0f;
    if (self->timer > 1.0f) {
        if (self->mdlIn[0] != Hu3DMotionIDGet(self->mdl[0])) {
            Hu3DMotionShiftSet(self->mdl[0], self->mdlIn[0], 0.0f, 4.0f, 0x40000001);
            Hu3DMotionTimeSet(self->mdl[0], 0.0f);
            Hu3DMotionSpeedSet(self->mdl[0], 1.0f);
        }
    }
    if (!(self->timer < 2.0f)) {
        secs = 0;
        if (lbl_1_bss_0.timer) {
            secs = MgTimerValueGet(lbl_1_bss_0.timer) / 60;
        }
        if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
            game = lbl_1_bss_0.game;
            if (!game->multi) {
                if (secs >= 20) {
                    self->timerEnd = 4.0f + 1.5f * frandf();
                } else if (secs >= 10) {
                    self->timerEnd = 2.0f + 0.5f * frandf();
                } else if (secs >= 5) {
                    self->timerEnd = 1.5f + 0.5f * frandf();
                }
            } else {
                if (secs >= 50) {
                    self->timerEnd = 5.0f + 2.0f * frandf();
                } else if (secs >= 40) {
                    self->timerEnd = 4.0f + 1.5f * frandf();
                } else if (secs >= 30) {
                    self->timerEnd = 2.5f + 0.5f * frandf();
                } else if (secs >= 25) {
                    self->timerEnd = 1.5f + 0.5f * frandf();
                } else if (secs >= 15) {
                    self->timerEnd = 0.5f + 0.5f * frandf();
                } else if (secs >= 0) {
                    self->timerEnd = 0.1f + 0.5f * frandf();
                }
            }
        }
        {
            M713DELEGATE next = lbl_1_data_1A4;
            self->state = next;
        }
    }
}

void fn_1_72E0(M713OBJA *self)
{

    self->pos.y += 15.000001f;
    if (!(self->pos.y < 600.0f)) {
        self->pos.y = 600.0f;
        self->timer = 0.0f;
        Hu3DMotionShiftSet(self->mdl[0], self->mdlIn[2], 0.0f, 4.0f, 0x40000002);
        Hu3DMotionTimeSet(self->mdl[0], 0.0f);
        Hu3DModelAttrSet(self->mdl[0], 0x40000002);
        Hu3DMotionSpeedSet(self->mdl[0], 2.0f);
        switch (MgSeqModeGet()) {
            case MGSEQ_MODE_MAIN:
                {
                    M713DELEGATE next = lbl_1_data_1B0;
                    self->state = next;
                }
                break;
            case MGSEQ_MODE_FADEIN:
            case MGSEQ_MODE_START:
                {
                    M713DELEGATE next = lbl_1_data_1BC;
                    self->state = next;
                }
                break;
            default:
                {
                    M713DELEGATE next = lbl_1_data_1C8;
                    self->state = next;
                }
                break;
        }
    }
}

/* Class A update: run the state, then place the models and the shadow. */
void fn_1_6994(register M713OBJA *thisP)
{
    f32 s;

    if (fn_1_FD40(&thisP->state)) {
        asm {
            opword 0x7FE3FB78 // MATCH HACK
            addi r12, thisP, 0x8
            bl fn_1_FE14
            nop
        }
    }
    Hu3DModelPosSetV(thisP->mdl[0], &thisP->pos);
    Hu3DModelRotSetV(thisP->mdl[0], &thisP->rot);
    s = lbl_1_rodata_6CC + lbl_1_rodata_764 * (thisP->pos.y / lbl_1_rodata_768);
    M713DrawScaleSet(thisP->holder, s);
    M713DrawAlphaSet(thisP->holder, thisP->scale);
}

/* Class A init (vtbl[2]): create the models, the light, the shadow and the effect host. */
void fn_1_6490(M713OBJA *self)
{
    M713DRAW *holder;

    self->obj = omAddObjEx(lbl_1_bss_0.man, 0x66, 0, 0, -1, fn_1_6958);
    self->obj->work[0] = (u32)self;
    self->mdl[0] = Hu3DModelLink(self->p0);
    Hu3DModelScaleSet(self->mdl[0], 1.0f, 1.0f, 1.0f);
    Hu3DModelTPLvlSet(self->mdl[0], self->scale);
    {
        Vec amb = { 0.8f, 0.8f, 0.8f };

        Hu3DModelAmbSet(self->mdl[0], amb.x, amb.y, amb.z);
    }
    Hu3DModelAttrSet(self->mdl[0], 0x40000002);
    Hu3DModelAttrReset(self->mdl[0], 1);
    Hu3DMotionTimeSet(self->mdl[0], 0.0f);
    Hu3DModelShadowMapSet(self->mdl[0]);
    Hu3DModelLayerSet(self->mdl[0], 0);
    Hu3DMotionSpeedSet(self->mdl[0], 2.0f);
    Hu3DMotionSet(self->mdl[0], self->mdlIn[2]);
    self->timer = 0.0f;
    {
        f32 startT[4] = { 0.0f, 2.0f, 2.0f, 4.0f };

        self->timerEnd = startT[self->no] + 0.5f * frandf();
    }
    self->pos.y += 100.0f;
    self->rot.x = self->rot.y = self->rot.z = 0.0f;
    self->vel.x = self->vel.y = self->vel.z = 0.0f;
    {
        f32 rotY[5] = { -144.0f, -72.0f, 0.0f, 72.0f, 144.0f };

        self->rot.y = rotY[self->no];
    }
    self->mdl[1] = Hu3DModelLink(self->p1);
    Hu3DModelAttrSet(self->mdl[1], 0x40000002);
    Hu3DModelAttrSet(self->mdl[1], 1);
    Hu3DMotionTimeSet(self->mdl[1], 0.0f);
    Hu3DModelRotSetV(self->mdl[1], &self->rot);
    Hu3DModelLayerSet(self->mdl[1], 2);
    self->mdl[2] = Hu3DModelLink(self->p2);
    Hu3DModelAttrSet(self->mdl[2], 0x40000002);
    Hu3DModelAttrReset(self->mdl[2], 1);
    Hu3DMotionTimeSet(self->mdl[2], 0.0f);
    Hu3DModelRotSetV(self->mdl[2], &self->rot);
    Hu3DModelLayerSet(self->mdl[2], 2);
    {
        Vec lightPos = { 0.0f, 1000.0f, 0.0f };
        Vec lightDir[5] = {
            { 0.0f, -1.0f, 1.0f },
            { 1.0f, -1.0f, 0.0f },
            { 0.0f, -1.0f, -1.0f },
            { -1.0f, -1.0f, 0.0f },
            { 0.0f, -1.0f, 1.0f },
        };
        GXColor lightColor = { 0xC0, 0xC0, 0xC0, 0xFF };

        self->light = Hu3DLLightCreateV(self->mdl[0], &lightPos, &lightDir[self->no], &lightColor);
    }
    Hu3DLLightStaticSet(self->mdl[0], self->light, 1);
    Hu3DLLightInfinitytSet(self->mdl[0], self->light);
    {
        Vec shadowPos;

        shadowPos.x = 0.0f;
        shadowPos.y = 110.0f;
        shadowPos.z = -1050.0f;
        holder = __nw__FUl(sizeof(M713DRAW));
        if (holder) {
            holder = fn_1_D0C0(holder, self->args[0], &shadowPos);
        }
    }
    self->holder = holder;
    {
        Vec rot = self->rot;
        M713DRAW *h = self->holder;

        h->rot.x = rot.x;
        h->rot.y = rot.y;
        h->rot.z = rot.z;
    }
    {
        M713DRAW *h = self->holder;

        h->size = 100.0f;
    }
    {
        M713DRAW *h = self->holder;

        h->mode = 1;
    }
    {
        M713DELEGATE next = lbl_1_data_144;

        self->state = next;
    }
}

/* Class B states and update. */
void fn_1_78B4(OMOBJ *obj);

void fn_1_7A4C(M713OBJB *self)
{
    if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        self->tgt.x = 0.0f;
        self->tgt.y = 360.0f * frandf();
        self->tgt.z = 0.0f;
        self->rot.y = 360.0f - (self->tgt.y - 90.0f);
        fn_1_9984(&self->rot.y);
        {
            M713DELEGATE next = lbl_1_data_1E0;

            self->state = next;
        }
    }
}


void fn_1_75B8(M713OBJB *self)
{
    M713DRAW *holder;
    M713COL *col;

    self->obj = omAddObjEx(lbl_1_bss_0.man, 0x66, 0, 0, -1, fn_1_78B4);
    self->obj->work[0] = (u32)self;
    self->mdl = Hu3DModelLink(self->unk8E);
    Hu3DModelAttrSet(self->mdl, 0x40000001);
    Hu3DModelAttrReset(self->mdl, 1);
    Hu3DMotionTimeSet(self->mdl, 0.0f);
    Hu3DModelLayerSet(self->mdl, 2);
    self->rot.x = self->rot.y = self->rot.z = 0.0f;
    self->pos.x = 0.0f;
    self->pos.y = 0.0f;
    self->pos.z = 0.0f;
    Hu3DModelPosSetV(self->mdl, &self->pos);
    Hu3DModelRotSetV(self->mdl, &self->rot);
    {
        Vec shadowPos;

        shadowPos.x = 0.0f;
        shadowPos.y = 5.0f;
        shadowPos.z = 0.0f;
        holder = __nw__FUl(sizeof(M713DRAW));
        if (holder) {
            holder = fn_1_D0C0(holder, self->anim, &shadowPos);
        }
    }
    self->holder = holder;
    {
        Vec rot = self->rot;
        M713DRAW *h = self->holder;

        h->rot.x = rot.x;
        h->rot.y = rot.y;
        h->rot.z = rot.z;
    }
    {
        M713DRAW *h = self->holder;

        h->size = 60.000004f;
    }
    {
        Vec pos = self->pos;
        M713DRAW *h = self->holder;

        h->pos.x = pos.x;
        h->pos.y = pos.y;
        h->pos.z = pos.z;
    }
    {
        M713DRAW *h = self->holder;

        h->mode = 2;
    }
    self->col.active = 1;
    self->col.bit = 0x200;
    self->col.shape = 0;
    self->col.mask = 0x1F0;
    self->col.hit = 0;
    self->col.rot.x = 50.0f;
    self->col.trans.x = self->pos.x;
    self->col.trans.y = self->pos.y;
    self->col.trans.z = self->pos.z;
    col = (M713COL *)self;
    if (col) {
        col = (M713COL *)((u8 *)col + 8);
    }
    {
        M713COL *p = col;
        M713STAGE *st = lbl_1_bss_0.stage;

        if (st->listCnt < 50) {
            st->list[st->listCnt++] = p;
        }
    }
    {
        M713DELEGATE next = lbl_1_data_1D4;

        self->state = next;
    }
}

void fn_1_78F0(register M713OBJB *thisP)
{
    f32 y;
    f32 z;

    if (fn_1_FD40(&thisP->state)) {
        // MATCH HACK
        asm {
            opword 0x7FE3FB78
            addi r12, thisP, 0x58
            bl fn_1_FE14
            nop
        }
    }
    z = thisP->pos.z + lbl_1_rodata_7A0 * frandf();
    y = lbl_1_rodata_7A4 + thisP->pos.y + lbl_1_rodata_7A0 * frandf();
    Hu3DModelPosSet(thisP->mdl, thisP->pos.x + lbl_1_rodata_7A0 * frandf(), y, z);
    Hu3DModelRotSetV(thisP->mdl, &thisP->rot);
    thisP->col.trans.x = thisP->pos.x;
    thisP->col.trans.y = thisP->pos.y;
    thisP->col.trans.z = thisP->pos.z;
    {
        Vec v;

        v.x = thisP->pos.x;
        v.y = lbl_1_rodata_780;
        v.z = thisP->pos.z;
        M713DrawPosSet(thisP->holder, v);
    }
}

static inline u8 M713ColCircle(M713COL *a, M713COL *b)
{
    Vec pa = a->trans;
    Vec pb = b->trans;
    Vec d;
    f32 ra = a->rot.x;
    f32 rb = b->rot.x;

    PSVECSubtract(&pa, &pb, &d);
    if (PSVECMag(&d) > ra + rb) {
        return 0;
    }
    return 1;
}

static inline u8 M713ColWall(M713COL *a, M713COL *b)
{
    f32 diff;

    if (!fn_1_A8B0(a, b)) {
        return 0;
    }
    diff = a->trans.y - a->rot.x - b->trans.y;
    if (0.0f < diff) {
        return 0;
    }
    return 1;
}

/* Stage collision pass: clears the hit flags, then tests every active pair of shapes. */
void fn_1_ADBC(M713STAGE *stage)
{
    s32 i;
    s32 j;

    for (i = 0; i < stage->listCnt; i++) {
        stage->list[i]->touched = 0;
        stage->list[i]->hit = 0;
    }
    for (i = 0; i < stage->listCnt; i++) {
        if (stage->list[i]->active && stage->list[i]->mask) {
            for (j = 0; j < stage->listCnt; j++) {
                if (!(stage->list[i]->touched & stage->list[j]->bit) && stage->list[j]->active && i != j
                    && (stage->list[i]->mask & stage->list[j]->bit)) {
                    if (stage->list[i]->shape == 0 && stage->list[j]->shape == 0) {
                        M713COL *a;
                        M713COL *b;
                        Vec d;
                        Vec pb;
                        Vec pa;
                        f32 rb;
                        f32 ra;
                        u8 hit;

                        b = stage->list[j];
                        a = stage->list[i];
                        pa = a->trans;
                        pb = b->trans;
                        ra = a->rot.x;
                        rb = b->rot.x;

                        PSVECSubtract(&pa, &pb, &d);
                        if (PSVECMag(&d) > ra + rb) {
                            hit = 0;
                        } else {
                            hit = 1;
                        }
                        if (hit == 1) {
                            stage->list[i]->hit |= stage->list[j]->bit;
                            stage->list[j]->hit |= stage->list[i]->bit;
                        }
                    } else if (stage->list[i]->shape == 0 && stage->list[j]->shape == 1) {
                        M713COL *a;
                        u8 hit;
                        M713COL *b;
                        f32 diff;

                        b = stage->list[j];
                        a = stage->list[i];
                        if (!fn_1_A8B0(a, b)) {
                            hit = 0;
                        } else {
                            diff = a->trans.y - a->rot.x - b->trans.y;
                            if (0.0f < diff) {
                                hit = 0;
                            } else {
                                hit = 1;
                            }
                        }
                        if (hit == 1) {
                            stage->list[i]->hit |= stage->list[j]->bit;
                            stage->list[j]->hit |= stage->list[i]->bit;
                        }
                    }
                    stage->list[i]->touched |= stage->list[j]->bit;
                    stage->list[j]->touched |= stage->list[i]->bit;
                }
            }
        }
    }
}

