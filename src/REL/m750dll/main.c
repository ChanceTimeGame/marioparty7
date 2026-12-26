#include "dolphin.h"
#include "game/frand.h"
#include "game/hsfex.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgseq.h"
#include "game/mgactor.h"
#include "game/mgscore.h"
#include "game/mgtimer.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"

/* m750: 4 player turn based minigame built on the "Sequence Manager Example" template (same engine code as m754).
 * C++ classes with a vtable pointer at +4. Objects are heap allocated. Names below are guesses from field use. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

typedef void (*M750VFUNC)(void *self);

/* Assign a state function. */
#define M750_SETSTATE(obj, d) \
    do { \
        M750PMF tmp = (d); \
        (obj)->state = tmp; \
    } while (0)

/* Base object (C++ class with a vtable); the OMOBJ's work[0] points back at it. */
typedef struct M750Base_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ M750VFUNC *vtbl; /* [2] = update */
    /* 0x08 */ s16 prio;
    /* 0x0A */ u16 mdlcnt;
    /* 0x0C */ u16 mtncnt;
} M750BASE; /* size 0x10 */

/* Hu3D hook model class (vtable at +0); hookData of the model points back at it. */
typedef struct M750Hook_s {
    /* 0x00 */ M750VFUNC *vtbl; /* [2] = draw */
    /* 0x04 */ HU3DMODEL *model;
    /* 0x08 */ s16 mdl;
} M750HOOK; /* size 0xC */

/* Pointer to member function (state function). */
typedef struct M750PMF_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vtIdx; /* -1 for a direct function */
    /* 0x08 */ void *fn;
} M750PMF;

/* Game manager object (bss_8). Runs the turn order for the 4 players. */
typedef struct M750Game_s {
    /* 0x00 */ M750BASE base;
    /* 0x10 */ ANIMDATA *anim[3];
    /* 0x1C */ s16 bgm;
    /* 0x1E */ s16 round; /* 0..2 */
    /* 0x20 */ s16 score[4];
    /* 0x28 */ s16 order[4]; /* turn order, one entry per turn */
    /* 0x30 */ s16 turn; /* index into order */
    /* 0x32 */ s16 cur; /* player whose turn it is */
    /* 0x34 */ s16 prev;
    /* 0x36 */ u8 winner[4]; /* 1 for the players that ranked first */
    /* 0x3A */ u8 unk3A[2];
    /* 0x3C */ s32 phase;
    /* 0x40 */ s32 step;
    /* 0x44 */ s32 timer;
    /* 0x48 */ s32 unk48;
    /* 0x4C */ u8 done; /* set once an intro/outro step has finished */
    /* 0x4D */ u8 ready;
    /* 0x4E */ u8 unk4E[2];
} M750GAME; /* size 0x50 */

/* Module work (bss_0). */
typedef struct M750Work_s {
    /* 0x00 */ OMOBJMAN *man;
    /* 0x04 */ MGTIMER *timer;
    /* 0x08 */ M750GAME *game;
    /* 0x0C */ void *players[4];
    /* 0x1C */ void *ui;
    /* 0x20 */ struct M750Board_s *board;
    /* 0x24 */ void *unk24;
    /* 0x28 */ struct M750ScoreUi_s *unk28; /* score panels */
    /* 0x2C */ struct M750Fx_s *unk2C; /* sparkle effect */
} M750WORK; /* size 0x30 */

void fn_1_1C4(s16 mode, s16 frame);
void fn_1_1E4(s16 mode, s16 frame);
void fn_1_1E8(s16 mode, s16 frame);
void fn_1_1EC(s16 mode, s16 frame);
void fn_1_1F0(s16 mode, s16 frame);
void fn_1_1F4(s16 mode, s16 frame);
void fn_1_1F8(s16 mode, s16 frame);
void fn_1_1FC(s16 mode, s16 frame);
void fn_1_200(s16 mode, s16 frame);
void fn_1_460(OMOBJ *obj);
void fn_1_594(HU3DMODEL *model, Mtx *mtx);
void fn_1_FD4(M750GAME *game);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, 0, fn_1_1C4, fn_1_1E4, fn_1_1E8, fn_1_1EC, fn_1_1F0, fn_1_1F4, fn_1_1F8, fn_1_1FC, fn_1_200 };
char lbl_1_data_28[] = "******* Sequence Manager Example ObjectSetup *********\n";

/* Per-camera work. */
typedef struct M750Cam_s {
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
} M750CAM; /* size 0x88 */

typedef struct M750CamWork_s {
    /* 0x00 */ s16 mot[16]; /* loaded camera motions */
    /* 0x20 */ s16 motCnt;
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ M750CAM cam[1];
} M750CAMWORK; /* size 0xAC */

/* Bss, declared in reverse so it is emitted in address order. */
f32 lbl_1_bss_E8;
M750CAMWORK lbl_1_bss_38;
f32 lbl_1_bss_30[2];
M750WORK lbl_1_bss_0;

void *fn_1_4DF8(u32 size);
void fn_1_4E58(void *ptr);
M750GAME *fn_1_5E4(M750GAME *game);

void fn_1_180(void);

void ObjectSetup(void)
{
    OSReport(lbl_1_data_28);
    memset(&lbl_1_bss_0, 0, sizeof(M750WORK));
    lbl_1_bss_0.man = omInitObjMan(0x100, 0x2000);
    omGameSysInit(lbl_1_bss_0.man);
    fn_1_180();
    lbl_1_bss_0.timer = NULL;
    lbl_1_bss_0.timer = MgTimerCreate(0);
    MgTimerParamSet(lbl_1_bss_0.timer, 600, 0, 0);
    MgTimerPosSet(lbl_1_bss_0.timer, 288.0f, 419.0f);
    MgSeqCreate(&lbl_1_data_0);
}

void fn_1_180(void)
{
    M750GAME *game = fn_1_4DF8(sizeof(M750GAME));

    if (game) {
        game = fn_1_5E4(game);
    }
}

void fn_1_1C4(s16 mode, s16 frame)
{
    MgSeqModeNext();
}

void fn_1_1E4(s16 mode, s16 frame) { }
void fn_1_1E8(s16 mode, s16 frame) { }
void fn_1_1EC(s16 mode, s16 frame) { }
void fn_1_1F0(s16 mode, s16 frame) { }
void fn_1_1F4(s16 mode, s16 frame) { }
void fn_1_1F8(s16 mode, s16 frame) { }
void fn_1_1FC(s16 mode, s16 frame) { }

M750GAME *fn_1_6C8(M750GAME *game, s16 del);
void *fn_1_7E4C(void *player, s16 del);
void *fn_1_EFA0(void *self, s16 del);
void *fn_1_9D2C(void *self, s16 del);
void *fn_1_E910(void *self, s16 del);
void *fn_1_A794(struct M750Board_s *self, s16 del);
void *fn_1_96EC(void *self, s16 del);
void fn_1_53DC(void);

/* Close phase: delete every object, kill the timer and sound. */
void fn_1_200(s16 mode, s16 frame)
{
    s32 i;

    fn_1_EFA0(lbl_1_bss_0.unk2C, 1);
    fn_1_9D2C(lbl_1_bss_0.unk28, 1);
    fn_1_E910(lbl_1_bss_0.unk24, 1);
    fn_1_A794(lbl_1_bss_0.board, 1);
    fn_1_96EC(lbl_1_bss_0.ui, 1);
    for (i = 0; i < 4; i++) {
        fn_1_7E4C(lbl_1_bss_0.players[i], 1);
    }
    fn_1_6C8(lbl_1_bss_0.game, 1);
    fn_1_53DC();
    if (lbl_1_bss_0.timer) {
        MgTimerKill(lbl_1_bss_0.timer);
    }
    GMesClose();
    HuAudAllStop();
}

M750VFUNC lbl_1_data_88[3] = { NULL, NULL, (M750VFUNC)fn_1_FD4 };
M750VFUNC lbl_1_data_94[3] = { NULL, NULL, NULL };
M750VFUNC lbl_1_data_A0[4] = { NULL, NULL, NULL, NULL };

M750BASE *fn_1_2FC(M750BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt)
{
    s32 i;

    self->vtbl = lbl_1_data_A0;
    self->prio = prio;
    self->mdlcnt = mdlcnt;
    self->mtncnt = mtncnt;
    self->obj = omAddObjEx(lbl_1_bss_0.man, prio, mdlcnt, mtncnt, -1, fn_1_460);
    self->obj->work[0] = (u32)self;
    for (i = 0; i < mdlcnt; i++) {
        self->obj->mdlId[i] = -1;
    }
    return self;
}

M750BASE *fn_1_3B4(M750BASE *self, s16 del)
{
    s32 i;

    if (self) {
        self->vtbl = lbl_1_data_A0;
        for (i = 0; i < self->mdlcnt; i++) {
            Hu3DModelKill(self->obj->mdlId[i]);
        }
        if (self->obj) {
            omDelObjEx(lbl_1_bss_0.man, self->obj);
        }
        if (del > 0) {
            fn_1_4E58(self);
        }
    }
    return self;
}

/* Object callback shared by all classes: call the virtual update. */
#pragma cplusplus on
/* The objects are C++ classes: data word, then the vtable pointer at 4 (slot 0 at vtable + 8). */
struct M750VObj {
    /* 0x00 */ s32 unk0;
    virtual void Exec(void);
};

void fn_1_460(OMOBJ *obj)
{
    M750VObj *self = (M750VObj *)obj->work[0];

    self->Exec();
}
#pragma cplusplus reset

M750HOOK *fn_1_4A8(M750HOOK *self, s16 layer)
{
    self->vtbl = lbl_1_data_94;
    memset(&self->model, 0, 8);
    self->mdl = Hu3DHookFuncCreate(fn_1_594);
    self->model = &Hu3DData[self->mdl];
    self->model->hookData = self;
    Hu3DModelLayerSet(self->mdl, layer);
    return self;
}

M750HOOK *fn_1_534(M750HOOK *self, s16 del)
{
    if (self) {
        self->vtbl = lbl_1_data_94;
        Hu3DModelKill(self->mdl);
        if (del > 0) {
            fn_1_4E58(self);
        }
    }
    return self;
}

#pragma cplusplus on
/* Hook objects: vtable pointer at 0, draw is slot 0 (vtable + 8). */
struct M750VHook {
    virtual void Draw(Mtx *mtx);
};

void fn_1_594(HU3DMODEL *model, Mtx *mtx)
{
    M750VHook *self = (M750VHook *)model->hookData;

    self->Draw(mtx);
}
#pragma cplusplus reset

void fn_1_7D8(M750GAME *game);

M750GAME *fn_1_5E4(M750GAME *game)
{
    fn_1_2FC(&game->base, 0x6B, 0x19, 4);
    game->base.vtbl = lbl_1_data_88;
    memset(&game->anim, 0, 0x40);
    lbl_1_bss_0.game = game;
    fn_1_7D8(game);
    return game;
}

M750GAME *fn_1_6C8(M750GAME *game, s16 del)
{
    s32 i;

    if (game) {
        game->base.vtbl = lbl_1_data_88;
        for (i = 0; i < 3; i++) {
            if (game->anim[i]) {
                HuSprAnimKill(game->anim[i]);
                game->anim[i] = NULL;
            }
        }
        fn_1_3B4(&game->base, 0);
        if (del > 0) {
            fn_1_4E58(game);
        }
    }
    return game;
}

/* Player object (heap, 0x9C bytes). One per pad. The COM drives it through the com* fields. */
typedef struct M750Player_s {
    /* 0x00 */ M750BASE base;
    /* 0x10 */ M750PMF state; /* state function */
    /* 0x1C */ s16 no; /* GwPlayerConf index */
    /* 0x1E */ s16 slot; /* seat 0..3 */
    /* 0x20 */ s16 padNo;
    /* 0x22 */ s16 chr; /* character */
    /* 0x24 */ s16 mdl; /* character model */
    /* 0x26 */ s16 mdlRef; /* stage model holding the seat locator */
    /* 0x28 */ s16 mot[5]; /* motion ids from CharModelMotListCreate (0 idle, 2 pick, 3 lose, 4 win) */
    /* 0x32 */ s16 curMot; /* motion currently playing */
    /* 0x34 */ s16 light;
    /* 0x36 */ u8 unk36[2];
    /* 0x38 */ f32 stk[2];
    /* 0x40 */ u16 btnDown;
    /* 0x42 */ u16 btn;
    /* 0x44 */ u16 dir; /* bit 0 left, bit 1 right */
    /* 0x46 */ u16 dirPrev;
    /* 0x48 */ u16 dirDown;
    /* 0x4A */ u16 dirRep;
    /* 0x4C */ struct {
        s16 st;
        u16 cnt;
    } dirSt[2];
    /* 0x54 */ Vec pos;
    /* 0x60 */ Vec mdlPos;
    /* 0x6C */ f32 rotY;
    /* 0x70 */ s16 nameBase;
    /* 0x72 */ s16 step;
    /* 0x74 */ u8 isCom;
    /* 0x75 */ u8 unk75;
    /* 0x76 */ s16 dif;
    /* 0x78 */ f32 comStk[2];
    /* 0x80 */ u16 comBtnDown;
    /* 0x82 */ u16 comBtn;
    /* 0x84 */ s32 comState;
    /* 0x88 */ s32 comTarget;
    /* 0x8C */ s32 comIdx;
    /* 0x90 */ f32 comDir;
    /* 0x94 */ f32 comWait;
    /* 0x98 */ f32 comRand;
} M750PLAYER; /* size 0x9C */

/* Model load table entry (rodata, 0x2C bytes). */
typedef struct M750Model_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ s32 layer; /* -1 for none */
    /* 0x08 */ u8 shadowMap;
    /* 0x09 */ u8 shadow;
    /* 0x0C */ u32 attr;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec rot;
    /* 0x28 */ char **shadowObjs;
} M750MODEL; /* size 0x2C */

/* Joint motion load table entry (rodata). */
typedef struct M750JointMot_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ s16 mdl; /* index into the object's model list */
    /* 0x06 */ u8 set; /* start the motion right away */
    /* 0x07 */ u8 pad;
} M750JOINTMOT;

/* Score panel of one player. */
typedef struct M750ScoreRow_s {
    /* 0x00 */ s16 box;
    /* 0x02 */ u8 unk02[2];
    /* 0x04 */ MGSCORE *score;
    /* 0x08 */ s16 grp; /* sprite group: 3 star icons + 3 empty icons */
    /* 0x0A */ u8 unk0A[2];
    /* 0x0C */ Vec pos;
    /* 0x18 */ s32 total;
    /* 0x1C */ s32 cnt; /* number of stars */
} M750SCOREROW; /* size 0x20 */

/* Score panel object (heap, 0x9C bytes). */
typedef struct M750ScoreUi_s {
    /* 0x00 */ M750BASE base;
    /* 0x10 */ M750PMF state;
    /* 0x1C */ M750SCOREROW row[4];
} M750SCOREUI; /* size 0x9C */

/* Card on the board (0x7C bytes, embedded in the board). */
typedef struct M750Card_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ u8 active;
    /* 0x03 */ u8 unk03;
    /* 0x04 */ s16 id; /* card face */
    /* 0x06 */ s16 idx; /* index in the active list */
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec pos2;
    /* 0x20 */ Vec posA;
    /* 0x2C */ Vec posB;
    /* 0x38 */ Vec rot; /* rot.x: turn around the card axis, rot.y: heading, rot.z: roll */
    /* 0x44 */ Mtx mtx;
    /* 0x74 */ u8 unk74[4];
    /* 0x78 */ s32 state;
} M750CARD; /* size 0x7C */

/* Board object (heap, 0x710 bytes): the card board for the current turn. */
typedef struct M750Board_s {
    /* 0x00 */ M750BASE base;
    /* 0x10 */ M750PMF state; /* state function */
    /* 0x1C */ s16 mode; /* 0 once the current action is finished */
    /* 0x1E */ s16 modeTimer;
    /* 0x20 */ s16 unk20;
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ f32 angle;
    /* 0x28 */ u8 moved; /* set when the cursor moved */
    /* 0x29 */ u8 unk29[3];
    /* 0x2C */ s32 layout; /* card layout pattern (index into lbl_1_rodata_8D0) */
    /* 0x30 */ Vec layoutPos; /* camera focus for the layout */
    /* 0x3C */ Vec layoutDir;
    /* 0x48 */ f32 angleFrom;
    /* 0x4C */ f32 angleTo;
    /* 0x50 */ s32 unk50;
    /* 0x54 */ Vec dir;
    /* 0x60 */ Vec camPos;
    /* 0x6C */ Vec camRot;
    /* 0x78 */ s32 cardCnt;
    /* 0x7C */ s32 cursor; /* card under the cursor */
    /* 0x80 */ s32 turnScore; /* score gained by the turn */
    /* 0x84 */ u8 flipped; /* the picked card finished its pull back (mode 3) */
    /* 0x85 */ u8 unk85[3];
    /* 0x88 */ M750CARD slot[13];
    /* 0x6D4 */ M750CARD *list[13]; /* active cards in cursor order */
    /* 0x708 */ u8 lightOn;
    /* 0x709 */ u8 unk709;
    /* 0x70A */ s16 light;
    /* 0x70C */ u8 unk70C[4];
} M750BOARD; /* size 0x710 */

void fn_1_4EE4(void);
void fn_1_18A0(M750GAME *game);
void fn_1_1BE4(M750GAME *game);
void fn_1_1B70(M750GAME *game);
void fn_1_3EDC(s16 mdl, f32 r, f32 g, f32 b);
void fn_1_5504(s32 dataNum);
M750PLAYER *fn_1_7D90(M750PLAYER *self, s16 no, s16 grp);
void *fn_1_9630(void *self, s32 mdl, s16 *mtn);
void *fn_1_A6F0(struct M750Board_s *self, s16 *mdl);
void *fn_1_E89C(void *self, s32 mdl);
void *fn_1_9CC8(void *self);
void *fn_1_EF3C(void *self);

/* Set up the game: lights, shadow, models, motions, the 4 players and the board objects, and the turn order. */
inline void M750_PlayerComSet(s32 idx)
{
    M750PLAYER *pl = lbl_1_bss_0.players[idx];

    pl->isCom = 1;
}

inline void M750_PlayerDifSet(s32 idx, s32 dif)
{
    M750PLAYER *pl = lbl_1_bss_0.players[idx];

    pl->dif = dif;
}

void fn_1_7D8(M750GAME *game)
{
    f32 t;
    s32 i;
    s32 cnt;
    s32 j;
    s32 m;
    s32 l;
    s32 k;
    M750PLAYER *p;
    void *ui;
    void *board;
    void *cursor;
    void *scoreUi;
    void *fx;
    s32 n;
    s16 light;
    s16 uiMdl;
    s16 curMdl;

    game->bgm = -1;
    fn_1_4EE4();
    Hu3DLighInit();
    light = Hu3DGLightCreate(0.0f, 1000.0f, 0.0f, 0.0f, -1.0f, 0.0f, 192, 192, 192);
    Hu3DGLightSpotSet(light, 80.0f, GX_SP_COS);
    Hu3DGLightStaticSet(light, 1);
    {
        Vec shadowPos;
        Vec shadowUp;
        Vec shadowTarget;

        shadowPos.x = 0.0f;
        shadowPos.y = 5000.0f;
        shadowPos.z = -180.0f;
        shadowUp.x = 0.0f;
        shadowUp.y = 1.0f;
        shadowUp.z = 0.0f;
        shadowTarget.x = 0.0f;
        shadowTarget.y = 0.0f;
        shadowTarget.z = -180.1f;
        Hu3DShadowCreate(8.5f, 1000.0f, 7000.0f);
        Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    }
    Hu3DShadowSizeSet(0x1E0);
    fn_1_18A0(game);
    fn_1_1BE4(game);
    fn_1_1B70(game);
    {
        s16 tmpA[3] = { 0, 0, 0 };

        tmpA[0] = game->base.obj->mdlId[9];
        tmpA[1] = game->base.obj->mdlId[8];
        tmpA[2] = game->base.obj->mdlId[7];
        t = 0.0f;
        for (l = 0; l < 3; l++, t += 20.0f) {
            Hu3DMotionTimeSet(tmpA[l], t);
        }
    }
    fn_1_3EDC(game->base.obj->mdlId[2], 0.3f, 0.3f, 0.5f);
    fn_1_3EDC(game->base.obj->mdlId[3], 0.3f, 0.3f, 0.5f);
    fn_1_3EDC(game->base.obj->mdlId[4], 0.3f, 0.3f, 0.5f);
    fn_1_3EDC(game->base.obj->mdlId[5], 0.3f, 0.3f, 0.5f);
    for (i = 0; i < 4; i++) {
        p = fn_1_4DF8(sizeof(M750PLAYER));
        if (p) {
            p = fn_1_7D90(p, i, i);
        }
        lbl_1_bss_0.players[i] = p;
        if (GwPlayerConf[i].iscom) {
            M750_PlayerComSet(i);
            M750_PlayerDifSet(i, GwPlayerConf[i].dif);
        }
    }
    uiMdl = game->base.obj->mdlId[23];
    {
        s16 tmpB[4] = { 0, 0, 0, 0 };

        tmpB[0] = game->base.obj->mtnId[0];
        tmpB[1] = game->base.obj->mtnId[1];
        tmpB[2] = game->base.obj->mtnId[2];
        tmpB[3] = game->base.obj->mtnId[3];
        ui = fn_1_4DF8(0x2C);
        if (ui) {
            ui = fn_1_9630(ui, uiMdl, tmpB);
        }
        lbl_1_bss_0.ui = ui;
    }
    {
        s16 tmpC[13] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

        tmpC[0] = game->base.obj->mdlId[10];
        tmpC[1] = game->base.obj->mdlId[11];
        tmpC[2] = game->base.obj->mdlId[12];
        tmpC[3] = game->base.obj->mdlId[13];
        tmpC[4] = game->base.obj->mdlId[14];
        tmpC[5] = game->base.obj->mdlId[15];
        tmpC[6] = game->base.obj->mdlId[16];
        tmpC[7] = game->base.obj->mdlId[17];
        tmpC[8] = game->base.obj->mdlId[18];
        tmpC[9] = game->base.obj->mdlId[19];
        tmpC[10] = game->base.obj->mdlId[20];
        tmpC[11] = game->base.obj->mdlId[21];
        tmpC[12] = game->base.obj->mdlId[22];
        board = fn_1_4DF8(0x710);
        if (board) {
            board = fn_1_A6F0(board, tmpC);
        }
        lbl_1_bss_0.board = board;
    }
    curMdl = game->base.obj->mdlId[24];
    cursor = fn_1_4DF8(0x4C);
    if (cursor) {
        cursor = fn_1_E89C(cursor, curMdl);
    }
    lbl_1_bss_0.unk24 = cursor;
    scoreUi = fn_1_4DF8(0x9C);
    if (scoreUi) {
        scoreUi = fn_1_9CC8(scoreUi);
    }
    lbl_1_bss_0.unk28 = scoreUi;
    fx = fn_1_4DF8(0x24);
    if (fx) {
        fx = fn_1_EF3C(fx);
    }
    lbl_1_bss_0.unk2C = fx;
    {
        s32 level[4] = { 3, 2, 1, 0 };
        s32 list[4];

        n = 0;
        for (k = 0; k < 4 && n < 4; k++) {
            cnt = 0;
            for (j = 0; j < 4; j++) {
                s32 lvl;

                if ((lvl = GwPlayer[j].level) == level[k]) {
                    list[cnt++] = j;
                }
            }
            if (cnt != 0) {
                while (cnt > 0) {
                    s32 r = frand() % cnt;

                    game->order[n++] = list[r];
                    cnt--;
                    for (m = r; m < cnt; m++) {
                        list[m] = list[m + 1];
                    }
                }
            }
        }
    }
    game->prev = 4;
    game->cur = game->order[0];
    fn_1_5504(0x80001C);
    fn_1_5504(0x80001D);
    game->ready = 1;
}

void fn_1_23FC(M750GAME *game);
void fn_1_1CD8(M750GAME *game);
void fn_1_B384(struct M750Board_s *board, s32 player);
void fn_1_B528(struct M750Board_s *board);
void fn_1_B4CC(struct M750Board_s *board);
void fn_1_B97C(struct M750Board_s *board);
void fn_1_B9C8(struct M750Board_s *board, s32 from, s32 to);
void fn_1_8380(M750PLAYER *player);
void fn_1_EB2C(void *self);
f32 fn_1_2668(f32 a, f32 b, s32 cur, s32 max);

#define M750_SIN180(a) ((f32)(-180.0 * sin(3.141592653589793 * (a) / 180.0)))
#define M750_COS180(a) ((f32)(-180.0 * cos(3.141592653589793 * (a) / 180.0)))

extern const f32 lbl_1_rodata_490[5];

/* Stage model id getter. */
inline s16 M750_GameMdlGet(s32 idx)
{
    M750GAME *game = lbl_1_bss_0.game;

    return game->base.obj->mdlId[idx];
}

inline ANIMDATA *M750_GameAnimGet(s32 idx)
{
    M750GAME *game = lbl_1_bss_0.game;

    return game->anim[idx];
}

inline s16 M750_BoardModeGet(void)
{
    M750BOARD *board = lbl_1_bss_0.board;

    return board->mode;
}

inline s32 M750_BoardCursorGet(void)
{
    M750BOARD *board = lbl_1_bss_0.board;

    return board->cursor;
}

inline s32 M750_BoardCursorIdGet(void)
{
    M750BOARD *board = lbl_1_bss_0.board;

    return board->list[board->cursor]->id;
}

inline s32 M750_BoardCardCntGet(void)
{
    M750BOARD *board = lbl_1_bss_0.board;

    return board->cardCnt;
}

inline s32 M750_BoardCardIdGet(s32 idx)
{
    M750BOARD *board = lbl_1_bss_0.board;

    return board->list[idx]->id;
}

inline s32 M750_BoardTurnScoreGet(void)
{
    M750BOARD *board = lbl_1_bss_0.board;

    return board->turnScore;
}

inline s32 M750_PlayerNoGet(M750PLAYER *pl)
{
    return pl->no;
}

/* Write a player's result unless the minigame runs in a mode that keeps it. */
inline void M750_CoinBonusSet(s32 no, s16 rank)
{
    if (!_CheckFlag(0x10010)) {
        GwPlayer[no].mgCoinBonus = rank;
    }
}

/* Game manager update: runs the 4 turns of 3 rounds. The result is only written to GwPlayer (mgCoinBonus). */
void fn_1_FD4(M750GAME *game)
{
    s16 tmp[4];
    s32 frame;
    s16 rank;
    s32 k;
    s32 i;
    s32 j;
    s32 p;
    s32 q;
    s16 cur;
    f32 from;
    f32 to;
    f32 ang;
    Vec pos;
    Vec up;
    Vec target;

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            switch (game->phase) {
                case 0:
                    MgSeqModeChangeOff();
                    game->phase++;
                    break;
                case 1:
                    if (game->done == 1) {
                        game->phase = 0;
                        MgSeqModeNext();
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_START:
            if (game->bgm == -1) {
                if (MgSeqFrameNoGet() == 0) {
                    game->bgm = HuAudBGMPlay(0x3E);
                    game->phase = game->step = 0;
                }
            }
            break;
        case MGSEQ_MODE_MAIN:
            switch (game->phase) {
                case 0:
                    cur = game->order[game->turn];
                    fn_1_B384(lbl_1_bss_0.board, cur);
                    game->cur = cur;
                    game->phase++;
                    break;
                case 1:
                    if (M750_BoardModeGet() == 0) {
                        s16 cur1 = game->cur;

                        fn_1_B528(lbl_1_bss_0.board);
                        fn_1_8380(lbl_1_bss_0.players[cur1]);
                        if (lbl_1_bss_0.timer) {
                            MgTimerParamSet(lbl_1_bss_0.timer, 600, 0, 0);
                            MgTimerModeOnSet(lbl_1_bss_0.timer, 1);
                        }
                        game->phase++;
                    }
                    break;
                case 2:
                    if (M750_BoardModeGet() == 0) {
                        if (lbl_1_bss_0.timer) {
                            if (lbl_1_bss_0.timer->stopF == 0) {
                                lbl_1_bss_0.timer->stopF = 1;
                                lbl_1_bss_0.timer->mode = 1;
                            }
                        }
                        fn_1_B97C(lbl_1_bss_0.board);
                        fn_1_EB2C(lbl_1_bss_0.unk24);
                        game->phase++;
                    }
                    break;
                case 3:
                    if (M750_BoardModeGet() == 0) {
                        s32 cur3 = game->cur;
                        s32 score = game->score[cur3];
                        u8 end = 0;

                        score += M750_BoardTurnScoreGet();
                        {
                            M750SCOREUI *ui = lbl_1_bss_0.unk28;

                            ui->row[cur3].total = score;
                            ui->row[cur3].cnt++;
                        }
                        game->score[cur3] = score;
                        if (++game->turn >= 4) {
                            game->turn = 0;
                            if (++game->round >= 3) {
                                end = 1;
                            } else {
                                fn_1_23FC(game);
                            }
                        }
                        if (end) {
                            game->phase = 0xFF;
                            game->step = 0;
                            game->unk48 = 0;
                        } else {
                            game->phase++;
                        }
                        fn_1_B4CC(lbl_1_bss_0.board);
                    }
                    break;
                case 4:
                    if (M750_BoardModeGet() == 0) {
                        game->prev = game->cur;
                        game->cur = game->order[game->turn];
                        fn_1_B9C8(lbl_1_bss_0.board, game->prev, game->cur);
                        game->step = 0;
                        game->phase++;
                    }
                    break;
                case 5:
                    from = lbl_1_rodata_490[game->prev];
                    to = lbl_1_rodata_490[game->cur];
                    ang = fn_1_2668(from, to, ++game->step, 30);
                    CRotM[0].y = ang;
                    pos.x = 0.0f;
                    pos.y = 2000.0f;
                    pos.z = 0.0f;
                    up.x = 0.0f;
                    up.y = 1.0f;
                    up.z = 0.0f;
                    target.x = M750_SIN180(ang);
                    target.y = 49.0f;
                    target.z = M750_COS180(ang);
                    Hu3DShadowPosSet(&pos, &up, &target);
                    if (game->step >= 30) {
                        game->step = 0;
                        game->phase++;
                    }
                    break;
                case 6:
                    if (M750_BoardModeGet() == 0) {
                        game->phase = game->step = 0;
                    }
                    break;
                case 0xFF:
                    if (++game->step >= 30) {
                        game->step = 0;
                        MgSeqModeNext();
                        game->phase++;
                    }
                    break;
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
                rank = 0;
                for (k = 0; k < 4; k++) {
                    tmp[k] = game->score[k];
                }
                for (i = 0; i < 3; i++) {
                    for (j = i + 1; j < 4; j++) {
                        if (tmp[i] < tmp[j]) {
                            s16 swap = tmp[i];

                            tmp[i] = tmp[j];
                            tmp[j] = swap;
                        }
                    }
                }
                for (p = 0; p < 4; p++) {
                    if (p > 0 && tmp[p] == tmp[p - 1]) {
                        continue;
                    }
                    for (q = 0; q < 4; q++) {
                        if (game->score[q] == tmp[p]) {
                            M750PLAYER *pl = lbl_1_bss_0.players[q];

                            M750_CoinBonusSet(M750_PlayerNoGet(pl), rank);
                            if (p == 0) {
                                game->winner[q] = 1;
                            } else {
                                game->winner[q] = 0;
                            }
                        }
                    }
                    rank++;
                }
                game->phase = game->step = 0;
                game->done = 0;
            }
            break;
        case MGSEQ_MODE_PREWIN:
            if (game->done) {
                MgSeqModeNext();
            }
            break;
        case MGSEQ_MODE_WINNER:
            if (MgSeqFrameNoGet() == 0) {
                HuAudJinglePlay(0x68);
            }
            break;
        case MGSEQ_MODE_FADEOUT:
            break;
    }
    MgActorExec();
    fn_1_1CD8(game);
}

const M750MODEL lbl_1_rodata_18[25] = {
    { 0x800000, 2, 1, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x800001, 2, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x800002, 2, 1, 0, 0x40000001, { 0.0f, -500.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x800003, 2, 1, 0, 0x40000001, { 0.0f, -500.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x800004, 2, 1, 0, 0x40000001, { 0.0f, -500.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x800005, 2, 1, 0, 0x40000001, { 0.0f, -500.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x800006, 2, 0, 0, 0x40000002, { 0.0f, -3.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x800007, 3, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x800008, 3, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x800009, 3, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x80000A, 2, 0, 0, 0x40000001, { -50.0f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x80000B, 2, 0, 0, 0x40000001, { -42.307693f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x80000C, 2, 0, 0, 0x40000001, { -34.615387f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x80000D, 2, 0, 0, 0x40000001, { -26.923077f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x80000E, 2, 0, 0, 0x40000001, { -19.23077f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x80000F, 2, 0, 0, 0x40000001, { -11.538464f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x800010, 2, 0, 0, 0x40000001, { -3.8461533f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x800011, 2, 0, 0, 0x40000001, { 3.8461533f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x800012, 2, 0, 0, 0x40000001, { 11.53846f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x800013, 2, 0, 0, 0x40000001, { 19.230766f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x800014, 2, 0, 0, 0x40000001, { 26.923073f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x800015, 2, 0, 0, 0x40000001, { 34.61538f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x800016, 2, 0, 0, 0x40000001, { 42.307693f, 50.0f, -180.0f }, { 0.0f, 0.0f, 182.0f }, NULL },
    { 0x800017, 2, 0, 0, 0x40000001, { 0.0f, 20.0f, 0.0f }, { 0.0f, 180.0f, 0.0f }, NULL },
    { 0x800021, 2, 0, 0, 0x40000001, { 0.0f, 100.0f, -100.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
};

const M750JOINTMOT lbl_1_rodata_464[4] = {
    { 0x800018, 0x17, 0, 0 },
    { 0x800019, 0x17, 0, 0 },
    { 0x80001A, 0x17, 0, 0 },
    { 0x80001B, 0x17, 1, 0 },
};

const u32 lbl_1_rodata_484[3] = { 0x80001E, 0x80001F, 0x800020 };

const f32 lbl_1_rodata_490[5] = { 59.6f, 20.0f, -20.0f, -59.6f, 0.0f };

#pragma dont_inline on
/* Load and set up the 25 stage models. */
void fn_1_18A0(M750GAME *game)
{
    s32 i;
    s32 j;

    for (i = 0; i < 25; i++) {
        game->base.obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_18[i].dataNum, 0x10000000, 2));
        if (lbl_1_rodata_18[i].layer != -1) {
            Hu3DModelLayerSet(game->base.obj->mdlId[i], lbl_1_rodata_18[i].layer);
        }
        if (lbl_1_rodata_18[i].shadowMap) {
            if (lbl_1_rodata_18[i].shadowObjs == 0) {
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

/* Load the 3 sprite animations. */
void fn_1_1B70(M750GAME *game)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        game->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_484[i], 0x10000000, 2));
    }
}

/* Load the 4 joint motions and attach them to the models. */
void fn_1_1BE4(M750GAME *game)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        game->base.obj->mtnId[i] = Hu3DJointMotion(
            game->base.obj->mdlId[lbl_1_rodata_464[i].mdl], HuDataSelHeapReadNum(lbl_1_rodata_464[i].dataNum, 0x10000000, 2));
        if (lbl_1_rodata_464[i].set) {
            Hu3DMotionSet(game->base.obj->mdlId[lbl_1_rodata_464[i].mdl], game->base.obj->mtnId[i]);
        }
    }
}
#pragma dont_inline reset

void fn_1_5614(s16 idx, s32 cam);
u8 fn_1_57D0(s32 cam);
void fn_1_5764(s32 cam);

/* Per-frame intro/outro sequencing driven by the sequencer mode. */
void fn_1_1CD8(M750GAME *game)
{
    s32 frame;

    if (game->ready) {
        switch (MgSeqModeGet()) {
            case MGSEQ_MODE_FADEIN:
                frame = MgSeqFrameNoGet();
                switch (game->step) {
                    case 0:
                        if (frame == 0) {
                            HuAudFXPlay(0x677);
                        }
                        if (frame >= 100) {
                            Hu3DModelAttrReset(game->base.obj->mdlId[6], 0x40000002);
                            HuAudFXPlay(0x678);
                            game->step++;
                        }
                        break;
                    case 1:
                        if (frame >= 240) {
                            fn_1_5614(0, 0);
                            game->step++;
                        }
                        break;
                    case 2:
                        if (fn_1_57D0(0) == 1) {
                            HU3D_SHADOW *shadow;
                            Vec pos;
                            Vec up;
                            Vec target;

                            fn_1_5764(0);
                            shadow = &Hu3DShadowBuf[0];
                            shadow->near = 10.0f;
                            shadow->far = 2500.0f;
                            pos.x = 0.0f;
                            pos.y = 2000.0f;
                            pos.z = 0.0f;
                            up.x = 0.0f;
                            up.y = 1.0f;
                            up.z = 0.0f;
                            target.x = 0.0f;
                            target.y = 0.0f;
                            target.z = -180.0f;
                            Hu3DShadowPosSet(&pos, &up, &target);
                            fn_1_B9C8(lbl_1_bss_0.board, game->prev, game->cur);
                            game->step++;
                        }
                        break;
                    case 3: {
                        f32 from;
                        f32 to;
                        f32 ang;
                        Vec pos;
                        Vec up;
                        Vec target;

                        from = lbl_1_rodata_490[game->prev];
                        to = lbl_1_rodata_490[game->cur];
                        ang = fn_1_2668(from, to, ++game->timer, 30);
                        CRotM[0].y = ang;
                        pos.x = 0.0f;
                        pos.y = 2000.0f;
                        pos.z = 0.0f;
                        up.x = 0.0f;
                        up.y = 1.0f;
                        up.z = 0.0f;
                        target.x = M750_SIN180(ang);
                        target.y = 49.0f;
                        target.z = M750_COS180(ang);
                        Hu3DShadowPosSet(&pos, &up, &target);
                        if (game->timer >= 30) {
                            game->timer = 0;
                            game->step++;
                        }
                        break;
                    }
                    case 4:
                        if (M750_BoardModeGet() == 0) {
                            game->done = 1;
                            game->step++;
                        }
                        break;
                }
                break;
            case MGSEQ_MODE_PREWIN:
                switch (game->step) {
                    case 0:
                        if (M750_BoardModeGet() == 0) {
                            fn_1_B9C8(lbl_1_bss_0.board, game->cur, 4);
                            game->step++;
                        }
                        break;
                    case 1: {
                        f32 from;
                        f32 to;
                        f32 ang;

                        from = lbl_1_rodata_490[game->cur];
                        to = 0.0f;
                        ang = fn_1_2668(from, to, ++game->timer, 30);
                        CRotM[0].y = ang;
                        if (game->timer >= 30) {
                            HU3D_SHADOW *shadow;
                            Vec pos;
                            Vec up;
                            Vec target;

                            game->timer = 0;
                            shadow = &Hu3DShadowBuf[0];
                            shadow->near = 1000.0f;
                            shadow->far = 7000.0f;
                            pos.x = 0.0f;
                            pos.y = 5000.0f;
                            pos.z = -180.0f;
                            up.x = 0.0f;
                            up.y = 1.0f;
                            up.z = 0.0f;
                            target.x = 0.0f;
                            target.y = 0.0f;
                            target.z = -180.1f;
                            Hu3DShadowPosSet(&pos, &up, &target);
                            fn_1_5614(1, 0);
                            game->step++;
                        } else {
                            Vec pos;
                            Vec up;
                            Vec target;

                            pos.x = 0.0f;
                            pos.y = 2000.0f;
                            pos.z = 0.0f;
                            up.x = 0.0f;
                            up.y = 1.0f;
                            up.z = 0.0f;
                            target.x = M750_SIN180(ang);
                            target.y = 49.0f;
                            target.z = M750_COS180(ang);
                            Hu3DShadowPosSet(&pos, &up, &target);
                        }
                        break;
                    }
                    case 2:
                        if (fn_1_57D0(0) == 1) {
                            fn_1_5764(0);
                            game->step++;
                        }
                        break;
                    case 3:
                        if (++game->timer >= 60) {
                            game->done = 1;
                            game->step++;
                        }
                        break;
                }
                break;
        }
    }
}

typedef struct M750Rank_s {
    s32 id;
    s32 val;
} M750RANK;

/* Sort the turn order by ascending score (lowest score plays first in the next round). */
void fn_1_23FC(M750GAME *game)
{
    s32 i;
    s32 j;
    s32 k;
    M750RANK t[4] = { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 } };
    M750RANK tmp;

    t[0].val = game->score[0];
    t[1].val = game->score[1];
    t[2].val = game->score[2];
    t[3].val = game->score[3];
    for (i = 0; i < 4; i++) {
        for (j = i + 1; j < 4; j++) {
            if (t[i].val > t[j].val) {
                tmp.id = t[i].id;
                tmp.val = t[i].val;
                t[i].id = t[j].id;
                t[i].val = t[j].val;
                t[j].id = tmp.id;
                t[j].val = tmp.val;
            }
        }
    }
    for (k = 0; k < 4; k++) {
        game->order[k] = t[k].id;
    }
}

/* The interpolation helpers are bl everywhere except in the vector versions below. */
#pragma auto_inline off
f32 fn_1_2588(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}

f32 fn_1_25EC(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * ((cur + 1) * cur >> 1) / ((max + 1) * max >> 1);
}

f32 fn_1_2668(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * (cur * (max * 2 - cur + 1) >> 1) / ((max + 1) * max >> 1);
}
#pragma auto_inline reset

static inline f32 M750_LerpInl(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}

static inline f32 M750_EaseInInl(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * ((cur + 1) * cur >> 1) / ((max + 1) * max >> 1);
}

static inline f32 M750_EaseOutInl(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * (cur * (max * 2 - cur + 1) >> 1) / ((max + 1) * max >> 1);
}

/* Quadratic bezier through p0, p1, p2 at t. */
f32 fn_1_26EC(f32 p0, f32 p1, f32 p2, f32 t)
{
    return p2 * (t * t) + (p0 * ((1.0f - t) * (1.0f - t)) + p1 * (2.0f * (1.0f - t) * t));
}


/* Integrate one step of a falling velocity: returns the new position. */
f32 fn_1_2750(f32 pos, f32 *vel)
{
    f32 old = *vel;

    *vel = *vel - lbl_1_bss_30[0];
    old = 0.5f * (old + *vel);
    return pos + old;
}

/* Linear interpolation of two vectors by cur/max. */
void fn_1_27A4(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = M750_LerpInl(a->x, b->x, cur, max);
    v.y = M750_LerpInl(a->y, b->y, cur, max);
    v.z = M750_LerpInl(a->z, b->z, cur, max);
    *out = v;
}

#pragma cplusplus on
/* The original's C++ vector class. */
typedef struct M750Vec {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;

    M750Vec &operator=(const M750Vec &o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
} M750Vec;
#pragma cplusplus reset

/* Ease-in interpolation of two vectors (bl from its only caller fn_1_BCDC). */
#pragma cplusplus on
#pragma auto_inline off
extern "C" M750Vec fn_1_29C0(Vec a, Vec b, s32 cur, s32 max)
{
    M750Vec v;

    v.x = M750_EaseInInl(a.x, b.x, cur, max);
    v.y = M750_EaseInInl(a.y, b.y, cur, max);
    v.z = M750_EaseInInl(a.z, b.z, cur, max);
    return v;
}

#pragma auto_inline reset
#pragma cplusplus reset

#pragma cplusplus on
extern "C" M750Vec fn_1_2C24(Vec a, Vec b, s32 cur, s32 max);
#pragma cplusplus reset

/* Quadratic bezier of three vectors. */
void fn_1_2EA0(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t)
{
    Vec v;

    v.x = fn_1_26EC(p0->x, p1->x, p2->x, t);
    v.y = fn_1_26EC(p0->y, p1->y, p2->y, t);
    v.z = fn_1_26EC(p0->z, p1->z, p2->z, t);
    *out = v;
}

/* Normalize the XZ part of a vector into out (y = 0). */
void fn_1_3114(Vec *in, Vec *out)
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
void fn_1_32C4(f32 *angle)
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
void fn_1_3364(Vec *rot)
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

static inline f32 M750VecLen2D(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

f32 fn_1_353C(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

void fn_1_3670(f32 *x, f32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M750VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

void fn_1_3818(s32 *x, s32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M750VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

/* Scale the 2D vector (x, y) to a length of scale * min(len, max) / max. */
void fn_1_3A68(f32 *x, f32 *y, f32 max, f32 scale)
{
    f32 vx;
    f32 vy;
    f32 mag;
    f32 len;

    vy = *y;
    vx = *x;
    mag = M750VecLen2D(vx, vy);
    len = mag;
    if (0.0f != len) {
        if (len > max) {
            len = max;
        }
        scale = scale * (len / max);
        *x = scale * (*x / mag);
        *y = scale * (*y / mag);
    }
}

/* Transform the XZ direction at `pos` into camera space (used for stereo panning). */
void fn_1_3C44(Vec *pos, s32 cam)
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
    fn_1_3114(&dir, &v);
    mag = PSVECMag(&dir);
    camTarget.x = camPos.x - mag * v.x;
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pos->x = n.x;
    pos->y = n.y;
    pos->z = n.z;
}

/* Set the base colour of every material of a model (0..1 per channel). */
void fn_1_3EDC(s16 mdl, f32 r, f32 g, f32 b)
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

void *fn_1_4DF8(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void *fn_1_4E28(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void fn_1_4E58(void *ptr)
{
    HuMemDirectFree(ptr);
}

void fn_1_4E80(void *ptr)
{
    HuMemDirectFree(ptr);
}

f32 lbl_1_data_B0[2] = { 980.665f, 0.0f };

void fn_1_4EA8(void)
{
    lbl_1_bss_30[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_B0[0]);
}

void fn_1_5244(s32 cam);
void fn_1_7384(Vec eye, Vec target, s32 cam);
void fn_1_74F8(OMOBJ *obj);

const f32 lbl_1_rodata_5B0[16] = { 0.0f, 0.0f, 640.0f, 480.0f, 322.0f, 2.0f, 316.0f, 476.0f, 636.0f, 476.0f, 0.0f, 0.0f,
    636.0f, 476.0f, 0.0f, 0.0f };
const f32 lbl_1_rodata_5F0[24] = { 0.0f, 1192.09f, -645.96f, 0.0f, 120.158f, -142.74f, 0.0f, 1577.0f, 1401.0f, 0.0f,
    150.0f, 0.0f, 0.0f, 1577.0f, 1401.0f, 0.0f, 150.0f, 0.0f, 0.0f, 1577.0f, 1401.0f, 0.0f, 150.0f, 0.0f };

void fn_1_4EE4(void)
{
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 mask;

    memset(&lbl_1_bss_38, 0, sizeof(M750CAMWORK));
    for (i = 0; i < 16; i++) {
        lbl_1_bss_38.mot[i] = -1;
    }
    lbl_1_bss_38.motCnt = 0;
    for (j = 0; j < 1; j++) {
        fn_1_5244(j);
    }
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 41.0f, 100.0f, 40000.0f, 1.2f);
    for (k = 0, mask = 1; k < 1; k++, mask <<= 1) {
        Hu3DCameraViewportSet(mask, lbl_1_rodata_5B0[k * 4], lbl_1_rodata_5B0[k * 4 + 1], lbl_1_rodata_5B0[k * 4 + 2],
            lbl_1_rodata_5B0[k * 4 + 3], 0.0f, 1.0f);
        Hu3DCameraScissorSet(mask, (u32)lbl_1_rodata_5B0[k * 4], (u32)lbl_1_rodata_5B0[k * 4 + 1],
            (u32)lbl_1_rodata_5B0[k * 4 + 2], (u32)lbl_1_rodata_5B0[k * 4 + 3]);
    }
    omAddObjEx(lbl_1_bss_0.man, 0x7FDA, 0, 0, -1, fn_1_74F8);
    for (l = 0; l < 1; l++) {
        Vec eye;
        Vec target;

        eye.x = lbl_1_rodata_5F0[l * 6];
        eye.y = lbl_1_rodata_5F0[l * 6 + 1];
        eye.z = lbl_1_rodata_5F0[l * 6 + 2];
        target.x = lbl_1_rodata_5F0[l * 6 + 3];
        target.y = lbl_1_rodata_5F0[l * 6 + 4];
        target.z = lbl_1_rodata_5F0[l * 6 + 5];
        fn_1_7384(eye, target, l);
    }
}

#define M750_CAM(i) (&lbl_1_bss_38.cam[i])

void fn_1_5484(s32 cam);
void fn_1_6EAC(Vec savePos, Vec saveTarget, s32 cam);
void fn_1_61D8(s32 cam);
#pragma cplusplus on
extern "C" M750Vec fn_1_6DF0(Vec eye, Vec target);
#pragma cplusplus reset
void fn_1_663C(s32 cam);
void fn_1_5968(s32 cam);
void fn_1_5CB4(s32 cam);
void fn_1_5FF4(s32 cam);

void fn_1_5244(s32 cam)
{
    M750CAM *c = M750_CAM(cam);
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
    CenterM[cam].y = 0.0f;
    CenterM[cam].z = 0.0f;
    CZoomM[cam] = 0.0f;
}

/* Kill all camera motions. */
void fn_1_53DC(void)
{
    s32 i;
    s32 j;

    for (j = 0; j < 1; j++) {
        fn_1_5484(j);
    }
    for (i = 0; i < lbl_1_bss_38.motCnt; i++) {
        Hu3DMotionKill(lbl_1_bss_38.mot[i]);
        lbl_1_bss_38.mot[i] = -1;
    }
    lbl_1_bss_38.motCnt = 0;
}

void fn_1_5484(s32 cam)
{
    M750CAM *c = M750_CAM(cam);
    s32 i;

    for (i = 0; i < lbl_1_bss_38.motCnt; i++) {
        Hu3DModelKill(c->mdl[i]);
        c->mdl[i] = -1;
    }
}

/* Load a camera motion from data number `dataNum` and create its model for the camera. */
void fn_1_5504(s32 dataNum)
{
    M750CAM *c;
    s32 i;

    if (lbl_1_bss_38.motCnt < 16) {
        lbl_1_bss_38.mot[lbl_1_bss_38.motCnt] = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        for (i = 0; i < 1; i++) {
            c = M750_CAM(i);
            c->mdl[lbl_1_bss_38.motCnt] = Hu3DModelCameraCreate(lbl_1_bss_38.mot[lbl_1_bss_38.motCnt], 1 << i);
            Hu3DCameraMotionOff(c->mdl[lbl_1_bss_38.motCnt]);
        }
        lbl_1_bss_38.motCnt++;
    }
}

/* Start camera motion `idx` on camera `cam`, stopping the current one. */
void fn_1_5614(s16 idx, s32 cam)
{
    M750CAM *c = M750_CAM(cam);

    if (c->mdl[idx] != -1) {
        if (c->cur != -1) {
            Hu3DCameraMotionOff(c->mdl[c->cur]);
        }
        Hu3DCameraMotionStart(c->mdl[idx], 1 << cam);
        c->cur = idx;
        c->playing = 1;
    }
}

void fn_1_56BC(s16 idx, s32 cam)
{
    M750CAM *c = M750_CAM(cam);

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
void fn_1_5764(s32 cam)
{
    M750CAM *c = M750_CAM(cam);

    if (c->cur != -1) {
        Hu3DCameraMotionOff(c->mdl[c->cur]);
        c->cur = -1;
        c->playing = 0;
    }
}

/* TRUE once a started camera motion has ended (or none is playing). */
u8 fn_1_57D0(s32 cam)
{
    u8 ended;
    M750CAM *c = M750_CAM(cam);

    if (c->playing == 0) {
        return 1;
    }
    if (Hu3DMotionEndCheck(c->mdl[c->cur]) == 1) {
        ended = 0;
    } else {
        ended = 1;
    }
    c->playing = ended;
    return 0;
}

/* Start a camera shake of `frames` frames with amplitude `amp`. */
void fn_1_5858(s32 frames, f32 amp, s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M750CAM *c = M750_CAM(cam);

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
#pragma cplusplus on
extern "C" void fn_1_5968(s32 cam)
{
    Vec pos;
    Vec target;
    M750Vec up;
    Vec shake;
    Vec dPos;
    Vec dTarget;
    M750CAM *c = M750_CAM(cam);
    s32 bit = 1 << cam;

    Hu3DCameraPosGet(bit, &pos, (Vec *)&up, &target);
    if (--c->frames < 0) {
        c->mode = 0;
        up = fn_1_6DF0(c->savedPos, c->savedTarget);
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
    up = fn_1_6DF0(pos, target);
    Hu3DCameraPosSetV(bit, &pos, (Vec *)&up, &target);
}
#pragma cplusplus reset

/* Hold the camera at its current position (wobble mode 2). */
void fn_1_5C08(s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M750CAM *c = M750_CAM(cam);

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
void fn_1_5CB4(s32 cam)
{
    M750CAM *c = M750_CAM(cam);
    Vec pos = c->savedPos;
    Vec target = c->savedTarget;
    Vec up;
    M750Vec tmp;
    f32 s;

    c->angle += 0.5f;
    fn_1_32C4(&c->angle);
    s = sin(3.141592653589793 * c->angle / 180.0);
    pos.y += 100.0f * s;
    pos.x += 50.0f * s;
    tmp = fn_1_6DF0(pos, target);
    up.x = tmp.x;
    up.y = tmp.y;
    up.z = tmp.z;
    Hu3DCameraPosSetV(1 << cam, &pos, &up, &target);
    fn_1_61D8(cam);
    if (c->stopAtZero == 1) {
        if (c->angle == 0.0f || c->angle == 180.0f) {
            c->stopAtZero = 0;
            c->mode = 0;
        }
    }
}

/* Start an offset-follow camera (mode 3). */
void fn_1_5E98(s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M750CAM *c = (&lbl_1_bss_38.cam[cam]);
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

/* Accumulate the camera offset velocities. */
void fn_1_5F8C(Vec *dPos, Vec *dTarget, s32 cam)
{
    M750CAM *c = M750_CAM(cam);

    PSVECAdd(&c->posVel, dPos, &c->posVel);
    PSVECAdd(&c->targetVel, dTarget, &c->targetVel);
}

/* Offset-follow camera update (mode 3): ease towards the saved position plus the accumulated offset. */
void fn_1_5FF4(s32 cam)
{
    M750CAM *c = M750_CAM(cam);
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
    fn_1_7384(pos, target, cam);
    c->posVel.x = c->posVel.y = c->posVel.z = 0.0f;
    c->targetVel.x = c->targetVel.y = c->targetVel.z = 0.0f;
    if (c->stopAtZero == 1) {
        c->stopAtZero = 0;
        c->mode = 0;
    }
}

/* Derive the orbit camera globals (CenterM/CRotM/CZoomM) from the current camera. */
void fn_1_61D8(s32 cam)
{
    M750CAM *c = M750_CAM(cam);
    Vec pos;
    Vec target;
    Vec up;
    Vec d;
    f32 len;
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
        Vec u = up;

        dot = PSVECDotProduct(&worldUp, &u);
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

#define M750_D2R(a) (3.141592653589793 * (a) / 180.0)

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

    pos.x = CenterM[cam].x + CZoomM[cam] * (sin(M750_D2R(ry)) * cos(M750_D2R(rx)));
    pos.y = CenterM[cam].y + CZoomM[cam] * -sin(M750_D2R(rx));
    pos.z = CenterM[cam].z + CZoomM[cam] * (cos(M750_D2R(ry)) * cos(M750_D2R(rx)));
    target.x = CenterM[cam].x;
    target.y = CenterM[cam].y;
    target.z = CenterM[cam].z;
    up0.x = sin(M750_D2R(ry)) * sin(M750_D2R(rx));
    up0.y = cos(M750_D2R(rx));
    up0.z = cos(M750_D2R(ry)) * sin(M750_D2R(rx));
    PSVECSubtract(&pos, &target, &dir);
    PSVECNormalize(&dir, &dir);
    up.x = up0.x * (dir.x * dir.x + (1.0f - dir.x * dir.x) * cos(M750_D2R(rz)))
         + up0.y * ((dir.x * dir.y) * (1.0 - cos(M750_D2R(rz))) - dir.z * sin(M750_D2R(rz)))
         + up0.z * ((dir.x * dir.z) * (1.0 - cos(M750_D2R(rz))) + dir.y * sin(M750_D2R(rz)));
    up.y = up0.y * (dir.y * dir.y + (1.0f - dir.y * dir.y) * cos(M750_D2R(rz)))
         + up0.x * ((dir.x * dir.y) * (1.0 - cos(M750_D2R(rz))) + dir.z * sin(M750_D2R(rz)))
         + up0.z * ((dir.y * dir.z) * (1.0 - cos(M750_D2R(rz))) - dir.x * sin(M750_D2R(rz)));
    up.z = up0.z * (dir.z * dir.z + (1.0f - dir.z * dir.z) * cos(M750_D2R(rz)))
         + (up0.x * ((dir.x * dir.z) * (1.0 - cos(M750_D2R(rz))) - dir.y * sin(M750_D2R(rz)))
            + up0.y * ((dir.y * dir.z) * (1.0 - cos(M750_D2R(rz))) + dir.x * sin(M750_D2R(rz))));
    PSVECNormalize(&up, &up);
    Hu3DCameraPosSetV(1 << cam, &pos, &up, &target);
}

/* Compute the camera up vector for eye looking at target. */
#pragma cplusplus on
extern "C" M750Vec fn_1_6DF0(Vec eye, Vec target)
{
    Vec worldUp = { 0.0f, 1.0f, 0.0f };
    M750Vec up;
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

/* Set the camera pose from eye and target. */
void fn_1_7384(Vec eye, Vec target, s32 cam)
{
    M750Vec up = fn_1_6DF0(eye, target);

    Hu3DCameraPosSetV(1 << cam, &eye, (Vec *)&up, &target);
    fn_1_6EAC(eye, target, cam);
}

/* Remember eye/target and derive the orbit camera globals from them. */
void fn_1_6EAC(Vec savePos, Vec saveTarget, s32 cam)
{
    M750CAM *c = M750_CAM(cam);

    c->savedPos.x = savePos.x;
    c->savedPos.y = savePos.y;
    c->savedPos.z = savePos.z;
    c->savedTarget.x = saveTarget.x;
    c->savedTarget.y = saveTarget.y;
    c->savedTarget.z = saveTarget.z;
    fn_1_61D8(cam);
}

void fn_1_7538(s32 cam);

/* Camera object: update the camera every frame. */
void fn_1_74F8(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        fn_1_7538(i);
    }
}

/* Per-camera update: follow a playing camera motion, or run the current camera mode. */
#pragma inline_max_size(530)
void fn_1_7538(s32 cam)
{
    M750CAM *c = M750_CAM(cam);

    if (c->cur != -1) {
        fn_1_61D8(cam);
    } else {
        switch (c->mode) {
            case 0:
                fn_1_663C(cam);
                break;
            case 1:
                fn_1_5968(cam);
                break;
            case 2:
                fn_1_5CB4(cam);
                break;
            case 3:
                fn_1_5FF4(cam);
                break;
        }
    }
}
#pragma inline_max_size(512)

extern int __ptmf_test(M750PMF *pmf);
extern void __ptmf_scall(void);

/* Motion data numbers handed to CharModelMotListCreate (data_B8). */
u32 lbl_1_data_B8[6] = { 0xB00000, 0xB00001, 0xAA008E, 0xB00007, 0xB00006, 0 };
f32 lbl_1_data_D0 = 980.665f;

char lbl_1_data_D4[] = "null1";
char lbl_1_data_DA[] = "null2";
char lbl_1_data_E0[] = "null3";
char lbl_1_data_E6[] = "null4";
char lbl_1_data_EC[] = "null5";
char lbl_1_data_F2[] = "null6";
char lbl_1_data_F8[] = "null7";
char lbl_1_data_FE[] = "null8";
char lbl_1_data_104[] = "null9";
char lbl_1_data_10A[] = "null10";
char lbl_1_data_111[] = "null11";
char lbl_1_data_118[] = "null12";
char *lbl_1_data_120[12] = { lbl_1_data_D4, lbl_1_data_DA, lbl_1_data_E0, lbl_1_data_E6, lbl_1_data_EC, lbl_1_data_F2,
    lbl_1_data_F8, lbl_1_data_FE, lbl_1_data_104, lbl_1_data_10A, lbl_1_data_111, lbl_1_data_118 };

const s32 lbl_1_rodata_6D0[4] = { 2, 3, 4, 5 };
const s32 lbl_1_rodata_6E0[12] = { 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0 };
const f32 lbl_1_rodata_710[12] = { -16.0f, -23.0f, -30.0f, -10.0f, -9.0f, -30.0f, -40.0f, 4.0f, 0.0f, 4.0f, -13.0f, -5.0f };

/* COM behaviour tables. */
const f32 lbl_1_rodata_740[4] = { 40.0f, 70.0f, 90.0f, 100.0f };
const f32 lbl_1_rodata_750[4] = { 30.0f, 60.0f, 90.0f, 100.0f };
const f32 lbl_1_rodata_760[4] = { 20.0f, 50.0f, 85.0f, 100.0f };
const f32 lbl_1_rodata_770[4] = { 10.0f, 40.0f, 80.0f, 100.0f };
const s32 lbl_1_rodata_780[5] = { 4, 0, 1, 2, 3 };
const s32 lbl_1_rodata_794[5] = { 4, 4, 5, 6, 7 };
const s32 lbl_1_rodata_7A8[5] = { 4, 8, 9, 10, 11 };
const s32 lbl_1_rodata_7BC[2] = { 1, 12 };
const s32 lbl_1_rodata_7C4[4] = { 0, 1, 2, 3 };
const s32 lbl_1_rodata_7D4[4] = { 0, 1, 2, 3 };
const s32 lbl_1_rodata_7E4[4] = { 3, 2, 1, 0 };
const s32 lbl_1_rodata_7F4[4] = { 3, 2, 1, 0 };

const f32 *lbl_1_data_150[4] = { lbl_1_rodata_740, lbl_1_rodata_750, lbl_1_rodata_760, lbl_1_rodata_770 };
const s32 *lbl_1_data_160[4] = { lbl_1_rodata_780, lbl_1_rodata_794, lbl_1_rodata_7A8, lbl_1_rodata_7BC };
const s32 *lbl_1_data_170[4] = { lbl_1_rodata_7C4, lbl_1_rodata_7D4, lbl_1_rodata_7E4, lbl_1_rodata_7F4 };

void fn_1_84BC(M750PLAYER *self);
void fn_1_87D4(M750PLAYER *self);
void fn_1_8D58(M750PLAYER *self);
void fn_1_8C94(M750PLAYER *self);
void fn_1_8DCC(M750PLAYER *self);
void fn_1_8474(M750PLAYER *self);

M750PMF lbl_1_data_180 = { 0, -1, fn_1_84BC };
M750PMF lbl_1_data_18C = { 0, -1, fn_1_87D4 };
M750PMF lbl_1_data_198 = { 0, -1, fn_1_8D58 };
M750PMF lbl_1_data_1A4 = { 0, -1, fn_1_8C94 };
M750PMF lbl_1_data_1B0 = { 0, -1, fn_1_8DCC };
M750PMF lbl_1_data_1BC = { 0, -1, fn_1_8D58 };
M750PMF lbl_1_data_1C8 = { 0, -1, fn_1_8DCC };
M750VFUNC lbl_1_data_1D4[3] = { NULL, NULL, (M750VFUNC)fn_1_8474 };

void fn_1_7EC4(M750PLAYER *self);

#pragma dont_inline on
M750PLAYER *fn_1_7D90(M750PLAYER *self, s16 no, s16 grp)
{
    fn_1_2FC(&self->base, 0x65, 0, 0);
    self->base.vtbl = lbl_1_data_1D4;
    memset(&self->no, 0, 0x58);
    memset(&self->isCom, 0, 0x28);
    self->no = (s16)no;
    self->slot = (s16)grp;
    self->padNo = GwPlayerConf[no].padNo;
    self->curMot = 5;
    fn_1_7EC4(self);
    return self;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_7E4C(void *self, s16 del)
{
    if (self) {
        ((M750BASE *)self)->vtbl = lbl_1_data_1D4;
        Hu3DLLightKill(*(s16 *)((u8 *)self + 0x24), *(s16 *)((u8 *)self + 0x34));
        Hu3DModelKill(*(s16 *)((u8 *)self + 0x24));
        fn_1_3B4((M750BASE *)self, 0);
        if (del > 0) {
            fn_1_4E58(self);
        }
    }
    return self;
}
#pragma dont_inline reset

void fn_1_81DC(M750PLAYER *self, u32 mot, u8 force, u8 loop, f32 speed);

/* Set up the player's model: character, motion list, position, light. */
void fn_1_7EC4(M750PLAYER *self)
{
    f32 ang;

    self->chr = GwPlayerConf[self->no].charNo;
    self->mdl = CharModelMotListCreate(self->chr, 1, lbl_1_data_B8, (HU3D_MOTIONID *)self->mot);
    self->mdlRef = M750_GameMdlGet(lbl_1_rodata_6D0[self->slot]);
    self->nameBase = lbl_1_rodata_6E0[self->chr];
    {
        f32 rotTab[4] = { -62.0f, -20.0f, 20.0f, 62.0f };
        Vec pos;
        ang = rotTab[self->slot];
        Hu3DModelObjPosGet(self->mdlRef, lbl_1_data_120[self->nameBase + self->slot * 3], &pos);
        Hu3DModelPosSetV(self->mdl, &pos);
        Hu3DModelRotSet(self->mdl, 0.0f, -ang, 0.0f);
        self->pos.x = pos.x;
        self->pos.y = pos.y;
        self->pos.z = pos.z;
        self->rotY = -ang;
        self->light = Hu3DLLightCreate(self->mdl, 0.0f, 100.0f, 0.0f, (f32)sin(3.141592653589793 * ang / 180.0), 0.0f,
            (-cos(3.141592653589793 * ang / 180.0)), 0, 0, 0);
        Hu3DLLightInfinitytSet(self->mdl, self->light);
        Hu3DLLightStaticSet(self->mdl, self->light, 1);
        fn_1_81DC(self, self->mot[0], 1, 0, 4.0f);
        Hu3DModelAttrSet(self->mdl, 0x40000001);
        Hu3DModelLayerSet(self->mdl, 2);
        Hu3DModelShadowSet(self->mdl);
        Hu3DModelAmbSet(self->mdl, 0.0f, 0.0f, 0.0f);
        CharEffectLayerSet(3);
        self->comRand = 1.0f;
        M750_SETSTATE(self, lbl_1_data_180);
    }
}

/* Switch to motion `mot` (unless already playing and not forced). */
void fn_1_81DC(M750PLAYER *self, u32 mot, u8 force, u8 loop, f32 speed)
{
    if (self->curMot != mot || force) {
        CharModelAttrSet(self->chr, 0x40000002);
        CharMotionShiftSet(self->chr, mot, 0.0f, speed, !loop ? 0x40000001 : 0);
        self->curMot = mot;
    }
}

/* Read the pad into the player's input state. */
void fn_1_8290(M750PLAYER *self)
{
    memset(&self->stk, 0, 0xC);
    self->btnDown = HuPadBtnDown[self->padNo];
    self->btn = HuPadBtn[self->padNo];
    self->stk[0] = HuPadStkX[self->padNo];
    self->stk[1] = HuPadStkY[self->padNo];
}

/* Start of the player's turn: wiggle the COM aim, play the grab motion. */
void fn_1_8380(M750PLAYER *self)
{
    u32 mot;

    if (self->isCom) {
        self->comState = 0;
        self->comWait = self->comRand + frandf();
    }
    mot = self->mot[2];
    fn_1_81DC(self, mot, 1, 0, 10.0f);
    omVibrate(self->no, 20, 7, 3);
    M750_SETSTATE(self, lbl_1_data_18C);
}

void fn_1_8474(register M750PLAYER *self)
{
    if (__ptmf_test(&self->state)) {
        asm {
            mr r3, self
            addi r12, self, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_9060(M750PLAYER *self);
void fn_1_C100(struct M750Board_s *board, s32 move);
void fn_1_B970(struct M750Board_s *board);
const Vec lbl_1_rodata_A1C = { 0.0f, 100.0f, 0.0f };
const Vec lbl_1_rodata_A28 = { 0.0f, 0.0f, 0.0f };

#pragma dont_inline on
/* Intro: the player model drops in from above, then the stage light fades up. */
void fn_1_84BC(M750PLAYER *self)
{
    s32 frame;
    s32 t;
    f32 amb;
    u8 col;
    f32 g;
    f32 b;
    Vec pos;

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
        case MGSEQ_MODE_START:
            frame = MgSeqFrameNoGet();
            switch (self->step) {
                case 0:
                    if (frame >= 60) {
                        Hu3DModelPosGet(self->mdlRef, &self->mdlPos);
                        self->step++;
                    }
                    break;
                case 1:
                    frame -= 60;
                    self->mdlPos.y = fn_1_2668(-500.0f, 0.0f, frame, 180);
                    Hu3DModelPosSetV(self->mdlRef, &self->mdlPos);
                    if (frame >= 60 && frame <= 120) {
                        t = frame - 60;
                        amb = fn_1_2588(0.0f, 0.7f, t, 60);
                        Hu3DModelAmbSet(self->mdl, amb, amb, amb);
                        col = fn_1_2588(0.0f, 192.0f, t, 60);
                        Hu3DLLightColorSet(self->mdl, self->light, col, col, col, col);
                        g = fn_1_2588(0.3f, 1.0f, t, 60);
                        b = fn_1_2588(0.5f, 1.0f, t, 60);
                        fn_1_3EDC(self->mdlRef, g, g, b);
                    }
                    if (frame >= 180) {
                        self->step++;
                    }
                    break;
                case 2:
                    if (frame >= 352) {
                        self->mdlPos.y = lbl_1_rodata_710[self->chr];
                        Hu3DModelPosSetV(self->mdlRef, &self->mdlPos);
                        Hu3DModelShadowReset(self->mdl);
                        self->step++;
                    }
                    break;
            }
            Hu3DModelObjPosGet(self->mdlRef, lbl_1_data_120[self->nameBase + self->slot * 3], &pos);
            Hu3DModelPosSetV(self->mdl, &pos);
            self->pos.x = pos.x;
            self->pos.y = pos.y;
            self->pos.z = pos.z;
            break;
        case MGSEQ_MODE_MAIN:
            self->step = 0;
            M750_SETSTATE(self, lbl_1_data_198);
            break;
    }
}

#pragma dont_inline reset

/* Player's turn: read the input, move the board cursor, pick a card. */
void fn_1_87D4(M750PLAYER *self)
{
    s32 i;
    u8 end = 0;

    if (self->isCom == 1) {
        fn_1_9060(self);
    } else {
        memset(&self->stk, 0, 0xC);
        self->btnDown = HuPadBtnDown[self->padNo];
        self->btn = HuPadBtn[self->padNo];
        self->stk[0] = HuPadStkX[self->padNo];
        self->stk[1] = HuPadStkY[self->padNo];
    }
    self->dirPrev = self->dir;
    self->dir = self->dirDown = self->dirRep = 0;
    if (self->stk[0] < -10.0f) {
        self->dir |= 1;
    } else if (self->stk[0] > 10.0f) {
        self->dir |= 2;
    }
    for (i = 0; i < 2; i++) {
        switch (self->dirSt[i].st) {
            case 0:
                if ((self->dir & (1 << i)) && !(self->dirPrev & (1 << i))) {
                    self->dirSt[i].cnt = 0;
                    self->dirDown |= 1 << i;
                    self->dirSt[i].st++;
                }
                break;
            case 1:
                if (!(self->dir & (1 << i))) {
                    self->dirSt[i].st = 0;
                } else if (++self->dirSt[i].cnt >= 20) {
                    self->dirSt[i].cnt = 0;
                    self->dirRep |= 1 << i;
                    self->dirSt[i].st++;
                }
                break;
            case 2:
                if (!(self->dir & (1 << i))) {
                    self->dirSt[i].st = 0;
                } else if (++self->dirSt[i].cnt >= 5) {
                    self->dirSt[i].cnt = 0;
                    self->dirRep |= 1 << i;
                }
                break;
        }
    }
    if ((self->dirDown & 1) || (self->dirRep & 1)) {
        fn_1_C100(lbl_1_bss_0.board, 1);
    } else if ((self->dirDown & 2) || (self->dirRep & 2)) {
        fn_1_C100(lbl_1_bss_0.board, M750_BoardCardCntGet() - 1);
    }
    if (self->btnDown & PAD_BUTTON_A) {
        omVibrate(self->no, 20, 7, 3);
        end = 1;
    }
    if (lbl_1_bss_0.timer) {
        if (MgTimerDoneCheck(lbl_1_bss_0.timer)) {
            end = 1;
        }
    }
    if (end) {
        fn_1_B970(lbl_1_bss_0.board);
        self->step = 0;
        HuAudFXPlay(0x27);
        M750_SETSTATE(self, lbl_1_data_1A4);
    } else if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
        self->step = 0;
        M750_SETSTATE(self, lbl_1_data_1B0);
    }
}

void fn_1_8C94(M750PLAYER *self)
{
    u32 mot;

    self->step = 0;
    mot = self->mot[0];
    fn_1_81DC(self, mot, 1, 0, 10.0f);
    M750_SETSTATE(self, lbl_1_data_1BC);
}

void fn_1_8D58(M750PLAYER *self)
{
    if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
        self->step = 0;
        M750_SETSTATE(self, lbl_1_data_1C8);
    }
}

/* End of the game. */
void fn_1_8DCC(M750PLAYER *self)
{
    M750GAME *game;
    s32 no;
    f32 rot;
    Vec pos;

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_PREWIN:
            if (MgSeqFrameNoGet() >= 57) {
                self->mdlPos.y = 0.0f;
                Hu3DModelPosSetV(self->mdlRef, &self->mdlPos);
                Hu3DModelObjPosGet(self->mdlRef, lbl_1_data_120[self->nameBase + self->slot * 3], &pos);
                Hu3DModelPosSetV(self->mdl, &pos);
                self->pos.x = pos.x;
                self->pos.y = pos.y;
                self->pos.z = pos.z;
                rot = 180.0f;
                Hu3DModelRotSet(self->mdl, 0.0f, rot, 0.0f);
                Hu3DLLightPosSet(self->mdl, self->light, 0.0f, 100.0f, 0.0f, (f32)sin(3.141592653589793 * -rot / 180.0),
                    0.0f, (-cos(3.141592653589793 * -rot / 180.0)));
                self->rotY = rot;
                Hu3DModelShadowSet(self->mdl);
            }
            break;
        case MGSEQ_MODE_WINNER:
            if (MgSeqFrameNoGet() == 0) {
                no = self->no;
                game = lbl_1_bss_0.game;
                if (game->winner[no]) {
                    fn_1_81DC(self, self->mot[4], 1, 1, 4.0f);
                } else {
                    fn_1_81DC(self, self->mot[3], 1, 1, 4.0f);
                }
            }
            break;
    }
}


void fn_1_959C(M750PLAYER *self);
void fn_1_95D0(M750PLAYER *self);
void fn_1_9254(M750PLAYER *self);
void fn_1_9510(M750PLAYER *self);
s32 fn_1_93F4(M750PLAYER *self, s32 grp);

/* COM controller: walk the board cursor to the wanted card, then press A. */
void fn_1_9060(M750PLAYER *self)
{
    s32 d;

    fn_1_959C(self);
    switch (self->comState) {
        case 0:
            if ((self->comWait -= 1.0f / 60.0f) < 0.0f) {
                d = M750_BoardCursorGet();
                fn_1_9254(self);
                d -= self->comIdx;
                if (d < 0) {
                    self->comDir = -20.0f;
                } else {
                    self->comDir = 20.0f;
                }
                self->comState++;
            }
            break;
        case 1:
            if (self->comTarget == M750_BoardCursorIdGet()) {
                self->comWait = 1.0f;
                self->comState = 10;
            } else {
                self->comStk[0] = self->comDir;
                self->comWait = 1.0f / 6.0f;
                self->comState++;
            }
            break;
        case 2:
            if ((self->comWait -= 1.0f / 60.0f) < 0.0f) {
                self->comState--;
            }
            break;
        case 10:
            if ((self->comWait -= 1.0f / 60.0f) < 0.0f) {
                self->comBtnDown |= 0x100;
                self->comState++;
            }
            break;
    }
    fn_1_95D0(self);
}

/* The COM chooses which card to go for, depending on its level. */
void fn_1_9254(M750PLAYER *self)
{
    f32 roll = 100.0f * frandf();
    s32 dif = self->dif;
    u8 tried[4] = { 0, 0, 0, 0 };
    s32 i;
    s32 n;
    s32 g;

    for (i = 0; i < 3; i++) {
        if (roll < lbl_1_data_150[dif][i]) {
            break;
        }
    }
    n = fn_1_93F4(self, i);
    if (n != -1) {
        self->comTarget = n;
        fn_1_9510(self);
        return;
    }
    tried[i] = 1;
    for (i = 0; i < 4; i++) {
        g = lbl_1_data_170[dif][i];
        if (tried[g]) {
            continue;
        }
        n = fn_1_93F4(self, g);
        if (n != -1) {
            break;
        }
    }
    if (n == -1) {
        i = frand() % M750_BoardCardCntGet();
        n = M750_BoardCardIdGet(i);
    }
    self->comTarget = n;
    fn_1_9510(self);
}

/* Clear the COM's input. */
void fn_1_959C(M750PLAYER *self)
{
    memset(&self->comStk, 0, 0xC);
}

/* Hand the COM's input to the player's input state. */
void fn_1_95D0(M750PLAYER *self)
{
    self->stk[0] = self->comStk[0];
    self->stk[1] = self->comStk[1];
    self->btnDown = self->comBtnDown;
    self->btn = self->comBtn;
}

/* Find the board slot of the card the COM is looking for. */
void fn_1_9510(M750PLAYER *self)
{
    s32 cnt;
    s32 i;

    cnt = M750_BoardCardCntGet();
    for (i = 0; i < cnt; i++) {
        if (self->comTarget == M750_BoardCardIdGet(i)) {
            self->comIdx = i;
            break;
        }
    }
}

/* Pick one of the cards in group `grp` that is on the board, or -1. */
s32 fn_1_93F4(M750PLAYER *self, s32 grp)
{
    s32 i;
    s32 j;
    s32 n = 0;
    s32 ids[14];
    s32 cnt;
    s32 id;

    cnt = M750_BoardCardCntGet();
    for (i = 0; i < cnt; i++) {
        id = M750_BoardCardIdGet(i);
        for (j = 0; j < lbl_1_data_160[grp][0]; j++) {
            if (id == lbl_1_data_160[grp][j + 1]) {
                ids[n++] = id;
                break;
            }
        }
    }
    if (n > 0) {
        return ids[(u32)frand() % (u32)n];
    }
    return -1;
}


/* Host character object (heap, 0x2C bytes): the mascot that presents the game. */
typedef struct M750Host_s {
    /* 0x00 */ M750BASE base;
    /* 0x10 */ M750PMF state;
    /* 0x1C */ s16 mdl;
    /* 0x1E */ s16 mot[4];
    /* 0x26 */ s16 curMot;
    /* 0x28 */ s16 step;
    /* 0x2A */ u8 unk2A[2];
} M750HOST; /* size 0x2C */

void fn_1_9894(M750HOST *self);
void fn_1_98DC(M750HOST *self);
void fn_1_9B04(M750HOST *self);
void fn_1_9B78(M750HOST *self);
void fn_1_9750(M750HOST *self);

M750PMF lbl_1_data_1E0 = { 0, -1, fn_1_98DC };
M750PMF lbl_1_data_1EC = { 0, -1, fn_1_9B04 };
M750PMF lbl_1_data_1F8 = { 0, -1, fn_1_9B78 };
M750VFUNC lbl_1_data_204[3] = { NULL, NULL, (M750VFUNC)fn_1_9894 };

const f32 lbl_1_rodata_880[8] = { 0.0f, 0.0f, 382.0f, 0.0f, 0.0f, 360.0f, 382.0f, 360.0f };

#pragma dont_inline on
void *fn_1_9630(void *obj, s32 mdl, s16 *mtn)
{
    s32 i;

    fn_1_2FC(obj, 0x66, 0, 0);
    ((M750BASE *)obj)->vtbl = lbl_1_data_204;
    memset((u8 *)obj + 0x1C, 0, 0xE);
    *(s16 *)((u8 *)obj + 0x1C) = mdl;
    for (i = 0; i < 4; i++) {
        *(s16 *)((u8 *)obj + 0x1E + i * 2) = (s16)mtn[i];
    }
    *(s16 *)((u8 *)obj + 0x26) = 4;
    fn_1_9750(obj);
    return obj;
}

void *fn_1_96EC(void *obj, s16 del)
{
    if (obj) {
        ((M750BASE *)obj)->vtbl = lbl_1_data_204;
        fn_1_3B4((M750BASE *)obj, 0);
        if (del > 0) {
            fn_1_4E58(obj);
        }
    }
    return obj;
}
#pragma dont_inline reset

void fn_1_9750(M750HOST *self)
{
    Hu3DModelAttrReset(self->mdl, 1);
    Hu3DModelAttrSet(self->mdl, 0x40000001);
    Hu3DModelLayerSet(self->mdl, 2);
    Hu3DModelShadowSet(self->mdl);
    M750_SETSTATE(self, lbl_1_data_1E0);
}

/* Switch the host to motion `mot` (unless already playing and not forced). */
void fn_1_97E0(M750HOST *self, u32 mot, u8 force, u8 loop, f32 speed)
{
    if (self->curMot != mot || force) {
        Hu3DModelAttrSet(self->mdl, 0x40000002);
        Hu3DMotionShiftSet(self->mdl, mot, 0.0f, speed, !loop ? 0x40000001 : 0);
        self->curMot = mot;
    }
}

void fn_1_9894(register M750HOST *self)
{
    if (__ptmf_test(&self->state)) {
        asm {
            mr r3, self
            addi r12, self, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

/* Host intro: plays the greeting motions at fixed frames. */
void fn_1_98DC(M750HOST *self)
{
    s32 frame;

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            frame = MgSeqFrameNoGet();
            switch (self->step) {
                case 0:
                    fn_1_97E0(self, self->mot[2], 1, 0, 4.0f);
                    self->step++;
                    break;
                case 1:
                    if (frame >= 220) {
                        fn_1_97E0(self, self->mot[3], 1, 0, 4.0f);
                        HuAudFXPlay(0x679);
                        self->step++;
                    }
                    break;
                case 2:
                    if (frame >= 280) {
                        fn_1_97E0(self, self->mot[0], 1, 0, 4.0f);
                        self->step++;
                    }
                    break;
                case 3:
                    if (frame == 352) {
                        Hu3DModelAttrSet(self->mdl, 1);
                        self->step++;
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_MAIN:
            self->step = 0;
            M750_SETSTATE(self, lbl_1_data_1EC);
            break;
    }
}

void fn_1_9B04(M750HOST *self)
{
    if (MgSeqModeGet() == MGSEQ_MODE_FINISH) {
        self->step = 0;
        M750_SETSTATE(self, lbl_1_data_1F8);
    }
}

/* Host outro. */
void fn_1_9B78(M750HOST *self)
{
    s32 frame = MgSeqFrameNoGet();

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_PREWIN:
            switch (self->step) {
                case 0:
                    if (frame >= 57) {
                        Hu3DModelAttrReset(self->mdl, 1);
                        fn_1_97E0(self, self->mot[0], 1, 0, 4.0f);
                        Hu3DModelShadowSet(self->mdl);
                        self->step++;
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_WINNER:
            if (frame == 0) {
                fn_1_97E0(self, self->mot[1], 1, 1, 4.0f);
            }
            break;
    }
}

void fn_1_9CC4(void) { }


void fn_1_A438(M750SCOREUI *self);
void fn_1_A480(M750SCOREUI *self);
void fn_1_A5E0(M750SCOREUI *self);
void fn_1_9DDC(M750SCOREUI *self);

M750PMF lbl_1_data_210 = { 0, -1, fn_1_A480 };
M750PMF lbl_1_data_21C = { 0, -1, fn_1_A5E0 };
M750VFUNC lbl_1_data_228[4] = { NULL, NULL, (M750VFUNC)fn_1_A438, NULL };

#pragma dont_inline on
void *fn_1_9CC8(void *self)
{
    fn_1_2FC(self, 0x6A, 0, 0);
    ((M750BASE *)self)->vtbl = lbl_1_data_228;
    memset((u8 *)self + 0x1C, 0, 0x80);
    fn_1_9DDC(self);
    return self;
}

void *fn_1_9D2C(void *obj, s16 del)
{
    s32 i;

    if (obj) {
        ((M750SCOREUI *)obj)->base.vtbl = lbl_1_data_228;
        for (i = 0; i < 4; i++) {
            MgScoreBoxKill(((M750SCOREUI *)obj)->row[i].box);
            HuSprGrpKill(((M750SCOREUI *)obj)->row[i].grp);
            MgScoreKill(((M750SCOREUI *)obj)->row[i].score);
        }
        fn_1_3B4(&((M750SCOREUI *)obj)->base, 0);
        if (del > 0) {
            fn_1_4E58(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
inline s32 M750_PlayerNoChrGet(s32 i)
{
    M750PLAYER *pl = lbl_1_bss_0.players[i];

    return pl->chr;
}

/* Field-wise Vec copy. */
inline void M750_VecSet(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* Create the score boxes, star icons and score counters of the 4 players. */
void fn_1_9DDC(M750SCOREUI *self)
{
    f32 tbl[4][2] = { { 0.0f, 0.0f }, { 382.0f, 0.0f }, { 0.0f, 360.0f }, { 382.0f, 360.0f } };
    s32 i;
    s32 j;
    s16 box;
    s16 grp;
    MGSCORE *score;
    s16 chr;
    ANIMDATA *animStar;
    ANIMDATA *animEmpty;
    Vec pos;

    animStar = M750_GameAnimGet(1);
    animEmpty = M750_GameAnimGet(2);

    for (i = 0; i < 4; i++) {
        chr = M750_PlayerNoChrGet(i);
        box = MgScoreBoxCreateChar(160, 48, chr);
        MgScoreBoxCharColorSet(box, i);
        pos.x = 80.0f + (17.0f + tbl[i][0]);
        pos.y = 24.0f + (36.0f + tbl[i][1]);
        pos.z = 0.0f;
        MgScoreBoxPosSet(box, pos.x, pos.y);
        MgScoreBoxDispSet(box, 0);
        self->row[i].box = box;
        M750_VecSet(&self->row[i].pos, &pos);
        grp = HuSprGrpCreate(6);
        HuSprGrpPosSet(grp, pos.x - 30.0f, pos.y);
        for (j = 0; j < 3; j++) {
            HuSprGrpMemberSet(grp, j, HuSprCreate(animStar, 0, 0));
            HuSprPosSet(grp, j, 24.0f * j, 0.0f);
            HuSprPriSet(grp, j, 99);
            HuSprGrpMemberSet(grp, j + 3, HuSprCreate(animEmpty, 0, 0));
            HuSprPosSet(grp, j + 3, 24.0f * j, 0.0f);
            HuSprPriSet(grp, j + 3, 99);
        }
        HuSprGrpAttrSet(grp, 4);
        self->row[i].grp = grp;
        score = MgScoreCreate(0xBA001B, -1, 1);
        MgScoreDigitNumSet(score, 2);
        MgScoreSpeedSet(score, 0);
        MgScoreTPLvlSet(score, 1.0f);
        MgScoreDigitWidthSet(score, 21.0f);
        MgScorePosSet(score, 72.0f + (48.0f + (17.0f + tbl[i][0])), 24.0f + (36.0f + tbl[i][1]));
        MgScoreColorSet(score, 255, 216, 21);
        MgScoreDispOff(score);
        self->row[i].score = score;
    }
    M750_SETSTATE(self, lbl_1_data_210);
}

/* Show/hide the star icons of one row and set its counter. */
#define M750_ROW_REFRESH(self, i) \
    do { \
        s16 box = (self)->row[i].box; \
        s16 grp = (self)->row[i].grp; \
        MGSCORE *score = (self)->row[i].score; \
        s16 cnt = (self)->row[i].cnt; \
        s32 j; \
        MgScoreBoxDispSet(box, 1); \
        for (j = 0; j < 3; j++) { \
            if (cnt > j) { \
                HuSprAttrReset(grp, j, 4); \
                HuSprAttrSet(grp, j + 3, 4); \
            } else { \
                HuSprAttrSet(grp, j, 4); \
                HuSprAttrReset(grp, j + 3, 4); \
            } \
        } \
        MgScoreValueIntSet(score, (self)->row[i].total); \
        MgScoreDispOn(score); \
    } while (0)

/* Show the panels of all players. */
void fn_1_A240(M750SCOREUI *self)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        M750_ROW_REFRESH(self, i);
    }
}

/* Refresh the star icons and counters. */
void fn_1_A34C(M750SCOREUI *self)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        s16 grp;
        s16 cnt;
        MGSCORE *score;
        s32 j;

        grp = self->row[i].grp;
        score = self->row[i].score;
        cnt = self->row[i].cnt;

        for (j = 0; j < 3; j++) {
            if (cnt > j) {
                HuSprAttrReset(grp, j, 4);
                HuSprAttrSet(grp, j + 3, 4);
            } else {
                HuSprAttrSet(grp, j, 4);
                HuSprAttrReset(grp, j + 3, 4);
            }
        }
        MgScoreValueIntSet(score, self->row[i].total);
    }
}

void fn_1_A438(register M750SCOREUI *self)
{
    if (__ptmf_test(&self->state)) {
        asm {
            mr r3, self
            addi r12, self, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

/* Show the panels once the game starts. */
void fn_1_A480(M750SCOREUI *self)
{
    s32 j;
    s32 i;

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_MAIN:
            for (i = 0; i < 4; i++) {
                s16 cnt;
                s16 box;
                MGSCORE *score;
                s16 grp;

                box = self->row[i].box;
                grp = self->row[i].grp;
                score = self->row[i].score;
                cnt = self->row[i].cnt;

                MgScoreBoxDispSet(box, 1);
                for (j = 0; j < 3; j++) {
                    if (cnt > j) {
                        HuSprAttrReset(grp, j, 4);
                        HuSprAttrSet(grp, j + 3, 4);
                    } else {
                        HuSprAttrSet(grp, j, 4);
                        HuSprAttrReset(grp, j + 3, 4);
                    }
                }
                MgScoreValueIntSet(score, self->row[i].total);
                MgScoreDispOn(score);
            }
            M750_SETSTATE(self, lbl_1_data_21C);
            break;
        case MGSEQ_MODE_FADEIN:
            break;
    }
}

void fn_1_A5E0(M750SCOREUI *self)
{
    s32 j;
    s32 i;

    for (i = 0; i < 4; i++) {
        s16 cnt;
        s16 box;
        MGSCORE *score;
        s16 grp;

        box = self->row[i].box;
        grp = self->row[i].grp;
        score = self->row[i].score;
        cnt = self->row[i].cnt;

        MgScoreBoxDispSet(box, 1);
        for (j = 0; j < 3; j++) {
            if (cnt > j) {
                HuSprAttrReset(grp, j, 4);
                HuSprAttrSet(grp, j + 3, 4);
            } else {
                HuSprAttrSet(grp, j, 4);
                HuSprAttrReset(grp, j + 3, 4);
            }
        }
        MgScoreValueIntSet(score, self->row[i].total);
        MgScoreDispOn(score);
    }
}

void fn_1_A6EC(void) { }

/* Remove card `idx` from the board's active list. */
void fn_1_C044(M750BOARD *board, s32 idx)
{
    M750CARD *card = board->list[idx];
    s32 i;

    card->active = 0;
    Hu3DModelAttrSet(card->mdl, 1);
    for (i = idx; i < board->cardCnt - 1; i++) {
        board->list[i] = board->list[i + 1];
        board->list[i]->idx = i;
    }
    board->cardCnt--;
}

/* Move the board cursor by `move` cards (wrapping around the active cards). */
void fn_1_C100(M750BOARD *board, s32 move)
{
    s32 cnt = board->cardCnt;
    s32 i;

    for (i = 0; i < cnt; i++) {
        if (board->list[i]->state == 10) {
            break;
        }
    }
    if (i != cnt) {
        board->cursor += move;
        board->cursor = board->cursor % board->cardCnt;
        board->moved = 1;
    }
}

extern int __ptmf_test(M750PMF *pmf);

/* Board update: run the state function, then place the lights and cards. */
#pragma cplusplus on
struct M750VBoard;
typedef void (M750VBoard::*M750VBoardPmf)(void);

extern "C" void fn_1_C180(M750BOARD *board)
{
    s32 i;
    f32 ang;
    Vec pos;
    Vec dir;
    M750CARD *card;
    s16 mdl;

    if (*(M750VBoardPmf *)&board->state) {
        (((M750VBoard *)board)->*(*(M750VBoardPmf *)&board->state))();
    }
    if (board->lightOn) {
        ang = board->angle;
        pos = lbl_1_rodata_A1C;
        dir = lbl_1_rodata_A28;
        dir.x = -sin(3.141592653589793 * ang / 180.0);
        dir.z = -cos(3.141592653589793 * ang / 180.0);
        Hu3DLLightPosSetV(board->slot[0].mdl, board->light, &pos, &dir);
    }
    for (i = 0; i < board->cardCnt; i++) {
        card = board->list[i];
        if (card->active) {
            mdl = card->mdl;
            Hu3DModelPosSetV(mdl, &card->pos);
            Hu3DModelMtxSet(mdl, &card->mtx);
        }
    }
}
#pragma cplusplus reset

/* Cursor object (heap, 0x4C bytes): the marker that moves between the players' seats. */
typedef struct M750Cursor_s {
    /* 0x00 */ M750BASE base;
    /* 0x10 */ M750PMF state;
    /* 0x1C */ s16 mdl;
    /* 0x1E */ u8 unk1E[2];
    /* 0x20 */ s32 step; /* grow/shrink animation frame */
    /* 0x24 */ s32 timer; /* move animation frame */
    /* 0x28 */ Vec cur;
    /* 0x34 */ Vec prev;
    /* 0x40 */ Vec target;
} M750CURSOR; /* size 0x4C */

void fn_1_E974(M750CURSOR *self);
void fn_1_EC10(M750CURSOR *self);
void fn_1_EC58(M750CURSOR *self);
void fn_1_EE18(M750CURSOR *self);

extern M750PMF lbl_1_data_704;
extern M750PMF lbl_1_data_710;
extern M750PMF lbl_1_data_71C;
extern M750VFUNC lbl_1_data_728[3];

#pragma dont_inline on
void *fn_1_E89C(void *self, s32 mdl)
{
    fn_1_2FC(self, 0x68, 0, 0);
    ((M750BASE *)self)->vtbl = lbl_1_data_728;
    memset((u8 *)self + 0x1C, 0, 0x30);
    *(s16 *)((u8 *)self + 0x1C) = (s16)mdl;
    fn_1_E974(self);
    return self;
}

void *fn_1_E910(void *self, s16 del)
{
    if (self) {
        ((M750BASE *)self)->vtbl = lbl_1_data_728;
        fn_1_3B4((M750BASE *)self, 0);
        if (del > 0) {
            fn_1_4E58(self);
        }
    }
    return self;
}
#pragma dont_inline reset

void fn_1_E974(M750CURSOR *self)
{
    s16 mdl = self->mdl;

    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelTPLvlSet(mdl, 0.0f);
    Hu3DModelLayerSet(mdl, 2);
    M750_SETSTATE(self, lbl_1_data_704);
}

/* Put the cursor at `to` and start its pop-in. */

inline void M750_VecCopyP(Vec *dst, Vec *src)
{
    Vec *p = src;

    dst->x = p->x;
    dst->y = p->y;
    dst->z = p->z;
}

inline void M750_VecCopy(Vec *dst, Vec *src)
{
    Vec *p = src;

    M750_VecCopyP(dst, p);
}

void fn_1_EA1C(M750CURSOR *self, Vec to)
{
    Vec *p2;
    Vec *p1;

    to.y = 85.0f;
    M750_VecSet(&self->target, &to);
    {
        Vec *s1 = &self->target;
        Vec *s2 = s1;
        p1 = s2;
        self->cur.x = p1->x;
        self->cur.y = p1->y;
        self->cur.z = p1->z;
    }
    {
        Vec *s1 = &self->cur;
        Vec *s2 = s1;
        p2 = s2;
        self->prev.x = p2->x;
        self->prev.y = p2->y;
        self->prev.z = p2->z;
    }
    self->timer = 10;
    self->step = 0;
    Hu3DMotionTimeSet(self->mdl, 0.0f);
    Hu3DModelAttrSet(self->mdl, 0x40000001);
    M750_SETSTATE(self, lbl_1_data_710);
}

/* Start the cursor's pop-out. */
void fn_1_EB2C(void *obj)
{
    Hu3DModelAttrReset(((M750CURSOR *)obj)->mdl, 0x40000001);
    ((M750CURSOR *)obj)->step = 0;
    M750_SETSTATE((M750CURSOR *)obj, lbl_1_data_71C);
}

#pragma dont_inline on
/* Retarget the cursor when the seat changes. */
void fn_1_EBA4(M750CURSOR *self, Vec to)
{
    if (to.x != self->cur.x || to.z != self->cur.z) {
        to.y = 85.0f;
        self->cur.x = to.x;
        self->cur.y = to.y;
        self->cur.z = to.z;
        self->prev.x = self->target.x;
        self->prev.y = self->target.y;
        self->prev.z = self->target.z;
        self->timer = 0;
    }
}
#pragma dont_inline reset

void fn_1_EC10(register M750CURSOR *self)
{
    if (__ptmf_test(&self->state)) {
        asm {
            mr r3, self
            addi r12, self, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

#pragma dont_inline on
/* Cursor popping in / moving. */
void fn_1_EC58(M750CURSOR *self)
{
    s16 mdl = self->mdl;
    s32 n;
    f32 sx;
    f32 sy;
    f32 tp;

    if (self->timer < 10) {
        s32 t = ++self->timer;
        M750Vec pos = fn_1_2C24(self->prev, self->cur, t, 10);

        self->target.x = pos.x;
        self->target.y = pos.y;
        self->target.z = pos.z;
    }
    if (self->step < 15) {
        n = ++self->step;
        sx = fn_1_2588(0.01f, 0.5f, n, 15);
        sy = fn_1_2588(1.0f, 0.5f, n, 15);
        tp = fn_1_2588(0.0f, 1.0f, n, 15);
        Hu3DModelScaleSet(mdl, sx, sy, 1.0f);
        Hu3DModelTPLvlSet(mdl, tp);
    }
    Hu3DModelPosSetV(mdl, &self->target);
}

/* Cursor popping out. */
void fn_1_EE18(M750CURSOR *self)
{
    s32 n;
    f32 sx;
    f32 sy;
    f32 tp;
    s16 mdl;

    if (self->step < 15) {
        n = ++self->step;
        sx = fn_1_2588(0.5f, 0.01f, n, 15);
        sy = fn_1_2588(0.5f, 1.0f, n, 15);
        tp = fn_1_2588(1.0f, 0.0f, n, 15);
        mdl = self->mdl;
        Hu3DModelScaleSet(mdl, sx, sy, 1.0f);
        Hu3DModelTPLvlSet(mdl, tp);
    }
}
#pragma dont_inline reset

char *lbl_1_data_5A4[52] = {
    "750_cards-null1",
    "750_cards-null2",
    "750_cards-null3",
    "750_cards-null4",
    "750_cards-null5",
    "750_cards-null6",
    "750_cards-null7",
    "750_cards-null8",
    "750_cards-null9",
    "750_cards-null10",
    "750_cards-null11",
    "750_cards-null12",
    "750_cards-null13",
    "750_cards-null14",
    "750_cards-null15",
    "750_cards-null16",
    "750_cards-null17",
    "750_cards-null18",
    "750_cards-null19",
    "750_cards-null20",
    "750_cards-null21",
    "750_cards-null22",
    "750_cards-null23",
    "750_cards-null24",
    "750_cards-null25",
    "750_cards-null26",
    "750_cards-null27",
    "750_cards-null28",
    "750_cards-null29",
    "750_cards-null30",
    "750_cards-null31",
    "750_cards-null32",
    "750_cards-null33",
    "750_cards-null34",
    "750_cards-null35",
    "750_cards-null36",
    "750_cards-null37",
    "750_cards-null38",
    "750_cards-null39",
    "750_cards-null40",
    "750_cards-null41",
    "750_cards-null42",
    "750_cards-null43",
    "750_cards-null44",
    "750_cards-null45",
    "750_cards-null46",
    "750_cards-null47",
    "750_cards-null48",
    "750_cards-null49",
    "750_cards-null50",
    "750_cards-null51",
    "750_cards-null52",
};

void fn_1_C300(M750BOARD *board);
void fn_1_CC84(M750BOARD *board);
void fn_1_E2E8(M750BOARD *board);
void fn_1_D1F4(M750BOARD *board);
void fn_1_DC38(M750BOARD *board);
void fn_1_E6A8(M750BOARD *board);
void fn_1_D1F0(M750BOARD *board);
void fn_1_A828(M750BOARD *board);
void fn_1_F3B8(void);

M750PMF lbl_1_data_674 = { 0, -1, fn_1_C300 };
M750PMF lbl_1_data_680 = { 0, -1, fn_1_CC84 };
M750PMF lbl_1_data_68C = { 0, -1, fn_1_E2E8 };
M750PMF lbl_1_data_698 = { 0, -1, fn_1_D1F4 };
M750PMF lbl_1_data_6A4 = { 0, -1, fn_1_DC38 };
M750PMF lbl_1_data_6B0 = { 0, -1, fn_1_E6A8 };
M750PMF lbl_1_data_6BC = { 0, -1, fn_1_D1F0 };
M750PMF lbl_1_data_6C8 = { 0, -1, fn_1_D1F0 };
M750PMF lbl_1_data_6D4 = { 0, -1, fn_1_D1F0 };
M750PMF lbl_1_data_6E0 = { 0, -1, fn_1_D1F0 };
M750PMF lbl_1_data_6EC = { 0, -1, fn_1_D1F0 };
M750PMF lbl_1_data_6F8 = { 0, -1, fn_1_D1F0 };
M750PMF lbl_1_data_704 = { 0, -1, fn_1_EE18 };
M750PMF lbl_1_data_710 = { 0, -1, fn_1_EC58 };
M750PMF lbl_1_data_71C = { 0, -1, fn_1_EE18 };
M750VFUNC lbl_1_data_728[3] = { NULL, NULL, (M750VFUNC)fn_1_EC10 };
M750VFUNC lbl_1_data_734[3] = { NULL, NULL, (M750VFUNC)fn_1_C180 };
M750VFUNC lbl_1_data_740[3] = { NULL, NULL, (M750VFUNC)fn_1_F3B8 };

/* Card layout pattern (3 of them, picked at random each deal). */
typedef struct M750Layout_s {
    /* 0x00 */ u8 spread; /* spin the cards around the axis by 360 / cardCnt each */
    /* 0x01 */ u8 unk01[3];
    /* 0x04 */ f32 focusZ;
    /* 0x08 */ f32 radius;
    /* 0x0C */ f32 zAdd;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 height;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8 unk1C[4];
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 unk24;
} M750LAYOUT; /* size 0x28 */

const M750LAYOUT lbl_1_rodata_8D0[3] = {
    { 1, { 0, 0, 0 }, -30.0f, -200.0f, -500.0f, 3.0f, 1200.0f, 360.0f, { 1, 1, 0, 0 }, 15.0f, 4.0f },
    { 1, { 0, 0, 0 }, -30.0f, -1000.0f, -700.0f, 10.0f, 2500.0f, 1080.0f, { 1, 1, 1, 1 }, 15.0f, 10.0f },
    { 0, { 0, 0, 0 }, -30.0f, -200.0f, -1100.0f, 3.0f, 3500.0f, 0.0f, { 1, 1, 0, 0 }, 15.0f, 4.0f },
};

const f32 lbl_1_rodata_948[5] = { 59.6f, 20.0f, -20.0f, -59.6f, 0.0f };

void *fn_1_A6F0(struct M750Board_s *self, s16 *mdl);

/* Start a turn for `player`: aim the board and the camera at the seat. */
void fn_1_B384(M750BOARD *board, s32 player)
{
    f32 ang = lbl_1_rodata_948[player];
    Vec d;

    board->angle = ang;
    d.x = (f32)(-100.0 * sin(3.141592653589793 * ang / 180.0));
    d.y = 49.0f;
    d.z = (f32)(-100.0 * cos(3.141592653589793 * ang / 180.0));
    board->dir.x = d.x;
    board->dir.y = d.y;
    board->dir.z = d.z;
    board->mode = 1;
    board->modeTimer = 0;
    board->unk50 = 0;
    M750_SETSTATE(board, lbl_1_data_680);
}

/* Turn finished: go to the idle state. */
void fn_1_B4CC(M750BOARD *board)
{
    board->mode = 5;
    board->modeTimer = 0;
    board->unk50 = 0;
    M750_SETSTATE(board, lbl_1_data_68C);
}

void fn_1_B970(M750BOARD *board)
{
    board->mode = 3;
}

void fn_1_B97C(M750BOARD *board)
{
    board->mode = 4;
    M750_SETSTATE(board, lbl_1_data_6A4);
}

/* Turn the board from seat `from` to seat `to`. */
void fn_1_B9C8(M750BOARD *board, s32 from, s32 to)
{
    board->angleFrom = lbl_1_rodata_948[from];
    board->angleTo = lbl_1_rodata_948[to];
    board->mode = 6;
    board->unk20 = (s16)to;
    board->modeTimer = 0;
    board->unk50 = 0;
    M750_SETSTATE(board, lbl_1_data_6B0);
}

/* The original's state member-function-pointer assignment. */
inline void M750_StateSet(M750BOARD *obj, M750PMF d)
{
    obj->state = d;
}

#pragma inline_max_size(16)
void fn_1_B528(M750BOARD *board)
{
    f32 rx;
    f32 ry;
    f32 rz;
    s32 i;
    M750CARD *card;
    Vec v;

    for (i = 0; i < board->cardCnt; i++) {
        card = board->list[i];
        card->state = 0;
        card->unk03 = 0;
        card->pos2.x = card->pos.x;
        card->pos2.y = card->pos.y;
        card->pos2.z = card->pos.z;
        v.x = (f32)(-50.0 * sin(3.141592653589793 * card->rot.y / 180.0));
        v.y = 0.0f;
        v.z = (f32)(-50.0 * cos(3.141592653589793 * card->rot.y / 180.0));
        PSVECAdd(&v, &board->dir, &card->posA);
        v.x = (f32)(-100.0 * sin(3.141592653589793 * card->rot.y / 180.0));
        v.y = 0.0f;
        v.z = (f32)(-100.0 * cos(3.141592653589793 * card->rot.y / 180.0));
        PSVECAdd(&v, &board->dir, &card->posB);
    }
    rx = CRotM[0].x;
    ry = CRotM[0].y;
    rz = CRotM[0].z;
    board->camPos.x = CenterM[0].x - 150.0 * (sin(3.141592653589793 * ry / 180.0) * cos(3.141592653589793 * rx / 180.0));
    board->camPos.y = -10.0 + (CenterM[0].y - 150.0 * -sin(3.141592653589793 * rx / 180.0));
    board->camPos.z = CenterM[0].z - 150.0 * (cos(3.141592653589793 * ry / 180.0) * cos(3.141592653589793 * rx / 180.0));
    board->camRot.x = 90.0f + rx;
    board->camRot.y = ry;
    board->camRot.z = 0.0f;
    board->cursor = board->cardCnt / 2;
    board->mode = 2;
    board->modeTimer = 0;
    board->unk50 = 0;
    fn_1_EA1C(lbl_1_bss_0.unk24, board->list[board->cursor]->posB);
    board->moved = 1;
    M750_StateSet(board, lbl_1_data_698);
}
#pragma inline_max_size(512)

#pragma dont_inline on
void *fn_1_A6F0(M750BOARD *self, s16 *mdl)
{
    s32 i;

    fn_1_2FC(&self->base, 0x67, 0, 0);
    self->base.vtbl = lbl_1_data_734;
    memset((u8 *)self + 0x1C, 0, 0x6F4);
    for (i = 0; i < 13; i++) {
        self->slot[i].mdl = (s16)mdl[i]; // MATCH HACK
    }
    fn_1_A828(self);
    return self;
}

void *fn_1_A794(M750BOARD *self, s16 del)
{
    s32 i;

    if (self) {
        self->base.vtbl = lbl_1_data_734;
        for (i = 0; i < 13; i++) {
            Hu3DLLightKill(self->slot[i].mdl, self->light);
        }
        fn_1_3B4(&self->base, 0);
        if (del > 0) {
            fn_1_4E58(self);
        }
    }
    return self;
}
#pragma dont_inline reset

/* Place the 13 cards for a deal in one of three random layouts and set the camera focus for it. */
void fn_1_AE04(M750BOARD *board)
{
    const M750LAYOUT *lay;
    Vec focus;
    Vec pos;
    Mtx rotY;
    Mtx rotZ;
    f32 ang;
    f32 step;
    s32 i;
    s32 pat;
    M750CARD *card;

    pat = (u32)frand() % 3;
    ang = lbl_1_rodata_948[4];
    step = (lbl_1_rodata_8D0[pat].spread != 0) ? 360.0f / board->cardCnt : 0.0f;
    focus.x = (f32)(-180.0 * sin(3.141592653589793 * ang / 180.0));
    focus.y = 0.0f;
    focus.z = (f32)(-180.0 * cos(3.141592653589793 * ang / 180.0) - lbl_1_rodata_8D0[pat].focusZ);
    for (i = 0; i < board->cardCnt; i++, ang += step) {
        card = board->list[i];
        switch (pat) {
            case 0:
                pos.x = lbl_1_rodata_8D0[pat].radius * sin(3.141592653589793 * ang / 180.0);
                pos.y = lbl_1_rodata_8D0[pat].height;
                pos.z = lbl_1_rodata_8D0[pat].zAdd + lbl_1_rodata_8D0[pat].radius * cos(3.141592653589793 * ang / 180.0);
                PSVECAdd(&pos, &focus, &pos);
                card->state = 0;
                break;
            case 1:
                pos.x = lbl_1_rodata_8D0[pat].radius * sin(3.141592653589793 * ang / 180.0);
                pos.y = lbl_1_rodata_8D0[pat].height;
                pos.z = lbl_1_rodata_8D0[pat].zAdd + lbl_1_rodata_8D0[pat].radius * cos(3.141592653589793 * ang / 180.0);
                PSVECAdd(&pos, &focus, &pos);
                card->state = (board->cardCnt - i) * 12;
                break;
            case 2:
                pos.x = lbl_1_rodata_8D0[pat].radius * (-1.0f + 2.0f * frandf());
                pos.y = lbl_1_rodata_8D0[pat].height;
                pos.z = lbl_1_rodata_8D0[pat].zAdd + lbl_1_rodata_8D0[pat].radius * (-1.0f + 2.0f * frandf());
                PSVECAdd(&pos, &focus, &pos);
                card->pos2.x = pos.x;
                card->pos2.y = pos.y;
                card->pos2.z = pos.z;
                card->state = (board->cardCnt - i) * 6;
                break;
        }
        PSMTXRotRad(rotY, 'Y', 0.017453292f * ang);
        PSMTXRotRad(rotZ, 'Z', 0.034906585f);
        PSMTXConcat(rotY, rotZ, rotY);
        Hu3DModelPosSetV(card->mdl, &pos);
        Hu3DModelMtxSet(card->mdl, &rotY);
        card->pos.x = pos.x;
        card->pos.y = pos.y;
        card->pos.z = pos.z;
        PSMTXCopy(rotY, card->mtx);
        card->rot.y = ang;
    }
    board->layout = pat;
    switch (pat) {
        case 0:
        case 1:
            board->layoutPos.x = focus.x;
            board->layoutPos.y = lbl_1_rodata_8D0[pat].height;
            board->layoutPos.z = focus.z + lbl_1_rodata_8D0[pat].zAdd;
            break;
    }
    board->layoutDir.x = focus.x;
    board->layoutDir.y = 49.0f;
    board->layoutDir.z = focus.z;
}

/* Particle colour ramp: start colour, end colour and fade speed per particle type. */
typedef struct M750Ramp_s {
    /* 0x00 */ u8 from[4];
    /* 0x04 */ u8 to[4];
    /* 0x08 */ f32 rate;
} M750RAMP; /* size 0xC */

const M750RAMP lbl_1_rodata_AC8[6] = {
    { { 0xFF, 0x00, 0x00, 0xFF }, { 0xFF, 0x00, 0x00, 0xFF }, 0.02f },
    { { 0x00, 0xFF, 0x00, 0xFF }, { 0x00, 0xFF, 0x00, 0xFF }, 0.02f },
    { { 0x00, 0x00, 0xFF, 0xFF }, { 0x00, 0x00, 0xFF, 0xFF }, 0.02f },
    { { 0xFF, 0x80, 0x80, 0x80 }, { 0xFF, 0x00, 0x00, 0x80 }, 0.01f },
    { { 0x80, 0xFF, 0x80, 0x80 }, { 0x00, 0xFF, 0x00, 0x80 }, 0.01f },
    { { 0x80, 0x80, 0xFF, 0x80 }, { 0x00, 0x00, 0xFF, 0x80 }, 0.01f },
};

/* Particle effect object (heap, 0x24 bytes): two sparkle layers. */
typedef struct M750Fx_s {
    /* 0x00 */ M750BASE base;
    /* 0x10 */ ANIMDATA *anim;
    /* 0x14 */ struct {
        HU3D_PARTICLE *part;
        s16 mdl;
        s16 idx; /* next particle to recycle */
    } layer[2];
} M750FX; /* size 0x24 */

#pragma dont_inline on
/* Particle update hook (layer 0): fade and tint every live particle. */
void fn_1_F3BC(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d;
    s16 c;
    HU3D_PARTICLE_DATA *q;
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;

    if (p->count == 0) {
        for (q = p->data; q != end; q++) {
            q->scale = 0.0f;
        }
    }
    for (d = p->data; d != end; d++) {
        if (d->scale <= 0.0f) {
            continue;
        }
        d->vel.x *= 0.95f;
        d->vel.y *= 0.95f;
        d->vel.z *= 0.95f;
        PSVECAdd(&d->vel, &d->pos, &d->pos);
        c = d->color.r + lbl_1_rodata_AC8[d->time].rate * (lbl_1_rodata_AC8[d->time].to[0] - lbl_1_rodata_AC8[d->time].from[0]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.r = c;
        c = d->color.g + lbl_1_rodata_AC8[d->time].rate * (lbl_1_rodata_AC8[d->time].to[1] - lbl_1_rodata_AC8[d->time].from[1]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.g = c;
        c = d->color.b + lbl_1_rodata_AC8[d->time].rate * (lbl_1_rodata_AC8[d->time].to[2] - lbl_1_rodata_AC8[d->time].from[2]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.b = c;
        c = fn_1_25EC(255.0f, 0.0f, ++d->parManId, 60);
        if (c < 1) {
            d->scale = 0.0f;
        }
        d->color.a = c;
        if (d->scale) {
            d->scale = d->scaleBase;
            d->scaleBase += 0.01f;
            if (d->scaleBase <= 0.01f) {
                d->scale = 0.0f;
            }
        }
    }
    DCStoreRangeNoSync(p->data, p->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Particle update hook (layer 1): same update. */
void fn_1_F804(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d;
    s16 c;
    HU3D_PARTICLE_DATA *q;
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;

    if (p->count == 0) {
        for (q = p->data; q != end; q++) {
            q->scale = 0.0f;
        }
    }
    for (d = p->data; d != end; d++) {
        if (d->scale <= 0.0f) {
            continue;
        }
        d->vel.x *= 0.95f;
        d->vel.y *= 0.95f;
        d->vel.z *= 0.95f;
        PSVECAdd(&d->vel, &d->pos, &d->pos);
        c = d->color.r + lbl_1_rodata_AC8[d->time].rate * (lbl_1_rodata_AC8[d->time].from[0] - lbl_1_rodata_AC8[d->time].to[0]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.r = c;
        c = d->color.g + lbl_1_rodata_AC8[d->time].rate * (lbl_1_rodata_AC8[d->time].from[1] - lbl_1_rodata_AC8[d->time].to[1]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.g = c;
        c = d->color.b + lbl_1_rodata_AC8[d->time].rate * (lbl_1_rodata_AC8[d->time].from[2] - lbl_1_rodata_AC8[d->time].to[2]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.b = c;
        c = fn_1_25EC(255.0f, 0.0f, ++d->parManId, 60);
        if (c < 1) {
            d->scale = 0.0f;
        }
        d->color.a = c;
        if (d->scale) {
            d->scale = d->scaleBase;
            d->scaleBase += 0.01f;
            if (d->scaleBase <= 0.01f) {
                d->scale = 0.0f;
            }
        }
    }
    DCStoreRangeNoSync(p->data, p->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}
#pragma dont_inline reset

void fn_1_F3B8(void) { }

void fn_1_F044(M750FX *self);

#pragma dont_inline on
void *fn_1_EF3C(void *obj)
{
    fn_1_2FC(obj, 0x69, 0, 0);
    ((M750FX *)obj)->base.vtbl = lbl_1_data_740;
    memset(&((M750FX *)obj)->anim, 0, 0x14);
    fn_1_F044(obj);
    return obj;
}

void *fn_1_EFA0(void *obj, s16 del)
{
    s32 i;

    if (obj) {
        ((M750FX *)obj)->base.vtbl = lbl_1_data_740;
        for (i = 0; i < 2; i++) {
            ((M750FX *)obj)->layer[i].part->work = NULL;
            Hu3DModelKill(((M750FX *)obj)->layer[i].mdl);
        }
        fn_1_3B4(&((M750FX *)obj)->base, 0);
        if (del > 0) {
            fn_1_4E58(obj);
        }
    }
    return obj;
}

/* Create the two particle layers. */
#pragma dont_inline reset
void fn_1_F044(M750FX *self)
{
    s32 i;
    s16 id;
    HU3D_PARTICLE *part;

    self->anim = M750_GameAnimGet(0);
    for (i = 0; i < 2; i++) {
        id = Hu3DParticleCreate(self->anim, 0x400);
        part = Hu3DData[id].hookData;
        part->work = self;
        Hu3DModelPosSet(id, 0.0f, 0.0f, 0.0f);
        Hu3DModelLayerSet(id, 3);
        Hu3DModelCameraSet(id, 1);
        Hu3DParticleScaleSet(id, 0.0f);
        Hu3DParticleTPLvlSet(id, 0.0f);
        switch (i) {
            case 0:
                Hu3DParticleBlendModeSet(id, 1);
                Hu3DParticleHookSet(id, fn_1_F3BC);
                break;
            case 1:
                Hu3DParticleBlendModeSet(id, 0);
                Hu3DParticleHookSet(id, fn_1_F804);
                break;
        }
        self->layer[i].mdl = id;
        self->layer[i].part = part;
    }
}

const f32 lbl_1_rodata_B14[2] = { 1.0f, 0.5f };

/* Emit one particle in each layer at pos with the given velocity. */
void fn_1_F1A8(M750FX *self, Vec pos, Vec vel, f32 scale)
{
    f32 rate[2] = { 1.0f, 0.5f };
    HU3D_PARTICLE_DATA *d;
    s32 idx;
    s32 n;
    f32 sc;
    s32 i;

    for (i = 0; i < 2; i++) {
        d = self->layer[i].part->data;
        idx = self->layer[i].idx;
        n = idx;
        while (n > 0) {
            d++;
            n--;
        }
        sc = scale * rate[i];
        d->pos.x = pos.x;
        d->pos.y = pos.y;
        d->pos.z = pos.z;
        d->vel.x = vel.x;
        d->vel.y = vel.y;
        d->vel.z = vel.z;
        d->scale = (1.2f * sc - 0.8f * sc) * frandf() + 0.8f * sc;
        d->time = frand() % 3 + i * 3;
        d->parManId = 0;
        d->color.r = lbl_1_rodata_AC8[d->time].from[0];
        d->color.g = lbl_1_rodata_AC8[d->time].from[1];
        d->color.b = lbl_1_rodata_AC8[d->time].from[2];
        d->color.a = lbl_1_rodata_AC8[d->time].from[3];
        d->speedDecay = pos.x;
        d->scaleBase = d->scale;
        idx++;
        idx &= 0x3FF;
        self->layer[i].idx = idx;
    }
}

#pragma dont_inline on
/* Turn the board to the new seat, fanning the cards along the way. */
void fn_1_E6A8(M750BOARD *board)
{
    f32 ang;
    s32 i;
    M750CARD *card;
    Vec dir;
    Mtx m;

    ang = fn_1_2668(board->angleFrom, board->angleTo, ++board->unk50, 30);
    dir.x = (f32)(-180.0 * sin(3.141592653589793 * ang / 180.0));
    dir.y = 49.0f;
    dir.z = (f32)(-180.0 * cos(3.141592653589793 * ang / 180.0));
    PSMTXRotRad(m, 'Y', 0.017453292f * ang);
    for (i = 0; i < board->cardCnt; i++) {
        card = board->list[i];
        if (card->active) {
            card->pos.x = dir.x;
            card->pos.y = dir.y;
            card->pos.z = dir.z;
            card->rot.y = ang;
            PSMTXCopy(m, card->mtx);
            dir.y += 1.0f;
        }
    }
    board->angle = ang;
    if (board->unk50 >= 30) {
        board->dir.x = dir.x;
        board->dir.y = dir.y;
        board->dir.z = dir.z;
        board->unk50 = 0;
        board->modeTimer = 0;
        board->mode = 0;
        M750_SETSTATE(board, lbl_1_data_6F8);
    }
}

/* Deal animation: swing the cards out and back around the board. */
void fn_1_E2E8(M750BOARD *board)
{
    f32 a;
    f32 b;

    switch (board->modeTimer) {
        case 0:
            HuAudFXPlay(0x67B);
            board->modeTimer++;
            break;
        case 1: {
            s32 i;
            M750CARD *card;
            Vec v;
            Mtx m;

            a = board->angle + fn_1_2588(55.0f, -55.0f, ++board->unk50, 30);
            v.x = (f32)(-80.0 * sin(3.141592653589793 * a / 180.0));
            v.y = 0.0f;
            v.z = (f32)(-80.0 * cos(3.141592653589793 * a / 180.0));
            PSVECAdd(&v, &board->dir, &v);
            PSMTXRotRad(m, 'Y', 0.017453292f * a);
            for (i = 0; i < board->cardCnt; i++) {
                card = board->list[i];
                if (a <= card->rot.y) {
                    card->pos.x = v.x;
                    card->pos.y = v.y;
                    card->pos.z = v.z;
                    PSMTXCopy(m, card->mtx);
                    v.y += 1.0f;
                }
            }
            if (board->unk50 >= 30) {
                board->unk50 = 0;
                board->modeTimer++;
            }
            break;
        }
        case 2: {
            s32 i;
            M750CARD *card;
            Vec w;
            Mtx n;

            b = board->angle + fn_1_2668(-55.0f, 0.0f, ++board->unk50, 30);
            w.x = (f32)(-80.0 * sin(3.141592653589793 * b / 180.0));
            w.y = 0.0f;
            w.z = (f32)(-80.0 * cos(3.141592653589793 * b / 180.0));
            PSVECAdd(&w, &board->dir, &w);
            PSMTXRotRad(n, 'Y', 0.017453292f * b);
            for (i = 0; i < board->cardCnt; i++) {
                card = board->list[i];
                if (card->active) {
                    card->pos.x = w.x;
                    card->pos.y = w.y;
                    card->pos.z = w.z;
                    card->rot.y = b;
                    PSMTXCopy(n, card->mtx);
                    w.y += 1.0f;
                }
            }
            if (board->unk50 >= 30) {
                board->unk50 = 0;
                board->modeTimer = 0;
                board->mode = 0;
                M750_SETSTATE(board, lbl_1_data_6EC);
            }
            break;
        }
    }
}

/* Build the card's transform from its rotation (axis rotation, then Y, then Z). */
#define M750_CARD_MTX(rot, m, mx, my, mz, axis) \
    do { \
        if ((rot).x != 0.0f) { \
            axis.x = cos(3.141592653589793 * (rot).y / 180.0); \
            axis.y = 0.0f; \
            axis.z = -sin(3.141592653589793 * (rot).y / 180.0); \
            PSVECNormalize(&axis, &axis); \
            PSMTXRotAxisRad(mx, &axis, 0.017453292f * (rot).x); \
        } else { \
            PSMTXIdentity(mx); \
        } \
        if ((rot).y != 0.0f) { \
            PSMTXRotRad(my, 'Y', 0.017453292f * (rot).y); \
        } else { \
            PSMTXIdentity(my); \
        } \
        if ((rot).z != 0.0f) { \
            PSMTXRotRad(mz, 'Z', 0.017453292f * (rot).z); \
        } else { \
            PSMTXIdentity(mz); \
        } \
        PSMTXConcat(mx, my, mx); \
        PSMTXConcat(mx, mz, mx); \
        PSMTXCopy(mx, (m)); \
    } while (0)

void fn_1_3FA8(s32 fx, Vec pos, f32 volA, f32 volB, f32 panMin, f32 panMax, s32 cam);


/* Card move animation (10 frames): slide the card from its start to its target. */
void fn_1_BA5C(M750BOARD *board, s32 idx)
{
    M750CARD *card = board->list[idx];
    s32 t = card->state;
    Mtx mx;
    Mtx my;
    Mtx mz;
    Vec rot;
    Vec axis;
    M750Vec pos;

    if (t > 10) {
        t = 10;
        card->state = t;
    }
    pos = fn_1_2C24(card->pos2, card->posB, t, 10);
    card->pos.x = pos.x;
    card->pos.y = pos.y;
    card->pos.z = pos.z;
    rot.x = card->rot.x;
    rot.y = card->rot.y;
    rot.z = card->rot.z;
    if (card->state <= 10) {
        Hu3DModelShadowMapSet(card->mdl);
        Hu3DModelShadowReset(card->mdl);
    } else {
        Hu3DModelShadowMapReset(card->mdl);
        Hu3DModelShadowSet(card->mdl);
    }
    M750_CARD_MTX(rot, card->mtx, mx, my, mz, axis);
}

inline void fn_1_BA5C_inl(M750BOARD *board, s32 idx)
{
    M750CARD *card = board->list[idx];
    s32 t = card->state;
    Mtx mx;
    Mtx my;
    Mtx mz;
    Vec rot;
    Vec axis;
    M750Vec pos;

    if (t > 10) {
        card->state = t = 10;
    }
    pos = fn_1_2C24(card->pos2, card->posB, t, 10);
    M750_VecSet(&card->pos, (Vec *)&pos);
    M750_VecSet(&rot, &card->rot);
    if (card->state <= 10) {
        Hu3DModelShadowMapSet(card->mdl);
        Hu3DModelShadowReset(card->mdl);
    } else {
        Hu3DModelShadowMapReset(card->mdl);
        Hu3DModelShadowSet(card->mdl);
    }
    M750_CARD_MTX(rot, card->mtx, mx, my, mz, axis);
}

#pragma dont_inline reset
#pragma cplusplus on
/* Copy a returned M750Vec into a plain Vec field by field. */
inline void M750_VecCopyR(Vec *dst, const M750Vec &src)
{
    dst->x = src.x;
    dst->y = src.y;
    dst->z = src.z;
}

/* Card flip animation (20 frames): move out, then turn towards the camera. */
extern "C" void fn_1_BCDC(M750BOARD *board, s32 idx)
{
    M750CARD *card = board->list[idx];
    s32 t = card->state;
    Mtx mx;
    Mtx my;
    Mtx mz;
    Vec rot;
    Vec axis;

    if (t > 20) {
        card->state = t = 20;
    }
    if (t <= 10) {
        M750_VecCopyR(&card->pos, fn_1_2C24(card->pos2, card->posA, t, 10));
        rot.x = card->rot.x;
        rot.y = card->rot.y;
        rot.z = card->rot.z;
    } else {
        s32 n;

        t -= 10;
        t++;
        n = 10;
        M750_VecCopyR(&card->pos, fn_1_2C24(card->posA, board->camPos, t, n));
        M750_VecCopyR(&rot, fn_1_29C0(card->rot, board->camRot, t, n));
    }
    if (card->state <= 10) {
        Hu3DModelShadowMapSet(card->mdl);
        Hu3DModelShadowReset(card->mdl);
    } else {
        Hu3DModelShadowMapReset(card->mdl);
        Hu3DModelShadowSet(card->mdl);
    }
    M750_CARD_MTX(rot, card->mtx, mx, my, mz, axis);
}

#pragma cplusplus reset


void fn_1_D1F0(M750BOARD *board) { }


/* Cursor move: the cards under the old cursor sink back, the new one rises; in mode 3 the picked card flips. */
void fn_1_D1F4(M750BOARD *board)
{
    u8 settled = 1;
    u8 idle = 1;
    s32 i;
    M750CARD *card;

    for (i = 0; i < board->cardCnt; i++) {
        card = board->list[i];
        if (card->idx == board->cursor) {
            continue;
        }
        if (card->state == 0) {
            continue;
        }
        if (board->moved && card->state == 10) {
            fn_1_3FA8(0x67C, card->pos, 104.0f, 127.0f, 48.0f, 80.0f, 1);
        }
        board->moved = 0;
        if (--card->state < 0) {
            card->state = 0;
            Hu3DModelShadowMapSet(card->mdl);
            Hu3DModelShadowReset(card->mdl);
            break;
        }
        fn_1_BA5C_inl(board, i);
        settled = 0;
        idle = 0;
        break;
    }
    if (idle) {
        card = board->list[board->cursor];
        if (board->mode != 3) {
            if (board->moved && card->state == 0) {
                fn_1_3FA8(0x67C, card->pos, 104.0f, 127.0f, 48.0f, 80.0f, 1);
                board->moved = 0;
            }
            if (++card->state > 10) {
                card->state = 10;
            } else {
                fn_1_BA5C_inl(board, board->cursor);
            }
            settled = 0;
        } else if (!board->flipped) {
            if (--card->state <= 0) {
                board->flipped = 1;
                card->state = 0;
            }
            fn_1_BA5C_inl(board, board->cursor);
            settled = 0;
        } else {
            if (++card->state > 20) {
                card->state = 20;
            } else {
                fn_1_BCDC(board, board->cursor);
                settled = 0;
            }
        }
        fn_1_EBA4(lbl_1_bss_0.unk24, card->posB);
    }
    if (board->mode == 3 && settled) {
        board->unk50 = 0;
        board->modeTimer = 0;
        board->flipped = 0;
        board->mode = 0;
        M750_StateSet(board, lbl_1_data_6D4);
    }
}

#pragma cplusplus on
extern "C" M750Vec fn_1_2C24(Vec a, Vec b, s32 cur, s32 max)
{
    M750Vec v;

    v.x = M750_EaseOutInl(a.x, b.x, cur, max);
    v.y = M750_EaseOutInl(a.y, b.y, cur, max);
    v.z = M750_EaseOutInl(a.z, b.z, cur, max);
    return v;
}
#pragma cplusplus reset

/* Second gravity constant (same as fn_1_4EA8). */
void fn_1_95F4(void)
{
    lbl_1_bss_E8 = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_D0);
}

/* Viewport-relative screen x (0..1 of the 640-wide screen). */
inline f32 M750_ScrRatio(f32 base, f32 scale, s32 x)
{
    return base + x * scale / 640.0f;
}

/* Play a sound with panning and volume taken from a world position (volume from the screen height). */
void fn_1_3FA8(s32 fx, Vec pos, f32 volA, f32 volB, f32 panMin, f32 panMax, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec v;
    Mtx mtx;
    f32 pan;
    f32 vol = volB - volA;
    s32 i;
    u32 bit;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(&pos, &camPos, &dir);
    dir.y = 0.0f;
    fn_1_3114(&dir, &v);
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &v, &v);
    pan = 127.0f * (1.0f + v.x) / 2.0f;
    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (cam & bit) {
            HU3D_CAMERA *c = &Hu3DCamera[i];
            f32 x0 = M750_ScrRatio(0.0f, 1.0f, c->scissorX);
            f32 w = M750_ScrRatio(0.0f, 1.0f, c->scissorX + c->scissorW) - x0;

            pan = 127.0f * (x0 + pan * w);
            break;
        }
    }
    if (pan < panMin) {
        pan = panMin;
    } else if (pan > panMax) {
        pan = panMax;
    }
    Hu3D3Dto2D(&pos, cam, &v);
    if (v.y < 0.0f) {
        v.y = 0.0f;
    } else if (v.y > 480.0f) {
        v.y = 480.0f;
    }
    vol = volA + v.y / 480.0f * vol;
    HuAudFXPlayVolPan(fx, vol, pan);
}

/* Play a sound with a fixed volume and a panning taken from a world position. */
void fn_1_44A4(s32 fx, Vec *pos, s32 vol, f32 panMin, f32 panMax, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec v;
    Mtx mtx;
    f32 pan;
    s32 i;
    u32 bit;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    fn_1_3114(&dir, &v);
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &v, &v);
    pan = 127.0f * (1.0f + v.x) / 2.0f;
    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (cam & bit) {
            HU3D_CAMERA *c = &Hu3DCamera[i];
            f32 x0 = M750_ScrRatio(0.0f, 1.0f, c->scissorX);
            f32 w = M750_ScrRatio(0.0f, 1.0f, c->scissorX + c->scissorW) - x0;

            pan = 127.0f * (x0 + pan * w);
            break;
        }
    }
    if (pan < panMin) {
        pan = panMin;
    } else if (pan > panMax) {
        pan = panMax;
    }
    HuAudFXPlayVolPan(fx, vol, pan);
}

/* Update panning and volume of a playing sound from a world position. */
void fn_1_4904(s32 fx, Vec *pos, f32 volA, f32 volB, f32 panMin, f32 panMax, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec v;
    Mtx mtx;
    f32 pan;
    f32 vol = volB - volA;
    s32 i;
    u32 bit;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    fn_1_3114(&dir, &v);
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &v, &v);
    pan = (1.0f + v.x) / 2.0f;
    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (cam & bit) {
            HU3D_CAMERA *c = &Hu3DCamera[i];
            f32 x0 = M750_ScrRatio(0.0f, 1.0f, c->scissorX);
            f32 w = M750_ScrRatio(0.0f, 1.0f, c->scissorX + c->scissorW) - x0;

            pan = 127.0f * (x0 + pan * w);
            break;
        }
    }
    if (pan < panMin) {
        pan = panMin;
    } else if (pan > panMax) {
        pan = panMax;
    }
    Hu3D3Dto2D(pos, cam, &v);
    if (v.y < 0.0f) {
        v.y = 0.0f;
    } else if (v.y > 480.0f) {
        v.y = 480.0f;
    }
    vol = volA + v.y / 480.0f * vol;
    HuAudFXPanning(fx, pan);
    HuAudFXVolSet(fx, vol);
}

void fn_1_AE04(M750BOARD *board);

/* Set up the 13 card models: shuffle their order, stack them, give them a light. */
#pragma inline_max_size(16)
void fn_1_A828(M750BOARD *board)
{
    s16 order[13] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
    Vec pos;
    Vec dir;
    Mtx m;
    f32 ang;
    s32 i;
    s16 mdl;
    s32 j;
    HU3DMODEL *model;
    s32 k;
    s32 p;
    s32 q;
    s16 light;
    s16 n;
    s16 face;
    s16 r;

    n = 13;
    ang = lbl_1_rodata_948[4];

    dir.x = (f32)(-180.0 * sin(3.141592653589793 * ang / 180.0));
    dir.y = 49.0f;
    dir.z = (f32)(-180.0 * cos(3.141592653589793 * ang / 180.0));
    PSMTXRotRad(m, 'Y', 0.017453292f * ang);
    for (i = 0; i < 13; i++) {
        r = (s16)((u32)frand() % n);
        face = order[r];
        n--;
        for (k = (s16)r; k < n; k++) {
            order[k] = order[k + 1];
        }
        pos.x = dir.x;
        pos.y = dir.y;
        pos.z = dir.z;
        pos.y += face;
        mdl = board->slot[i].mdl;
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelLayerSet(mdl, 2);
        Hu3DModelPosSetV(mdl, &pos);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelMtxSet(mdl, &m);
        Hu3DModelShadowMapReset(mdl);
        Hu3DModelShadowReset(mdl);
        model = &Hu3DData[mdl];
        if (i == 0) {
            light = Hu3DLLightCreate(mdl, 0.0f, 100.0f, 0.0f, 0.0f, -1.0f, 0.0f, 255, 255, 255);
            Hu3DLLightInfinitytSet(mdl, light);
            Hu3DLLightStaticSet(mdl, light, 1);
            *(s16 *)((u8 *)board + 0x70C) = *(s16 *)((u8 *)model + 0x38 + light * 2);
            *(s16 *)((u8 *)board + 0x70A) = light;
        } else {
            for (j = 0; j < 8; j++) {
                if (*(s16 *)((u8 *)model + 0x38 + j * 2) == -1) {
                    break;
                }
            }
            if (j < 8) {
                *(s16 *)((u8 *)model + 0x38 + j * 2) = *(s16 *)((u8 *)board + 0x70C);
                model->attr = model->attr | 0x1000;
            }
        }
        board->slot[i].mdl = mdl;
        board->slot[i].active = 1;
        board->slot[i].id = i;
        board->slot[i].idx = face;
        board->slot[i].pos.x = pos.x;
        *(f32 *)((u8 *)&board->slot[i].pos + 4) = pos.y;
        *(f32 *)((u8 *)&board->slot[i].pos + 8) = pos.z;
        board->slot[i].rot.x = 0.0f;
        board->slot[i].rot.y = ang;
        board->slot[i].rot.z = 0.0f;
        PSMTXCopy(m, board->slot[i].mtx);
    }
    for (p = 0; p < 13; p++) {
        for (q = 0; q < 13; q++) {
            if (board->slot[q].idx == p) {
                board->list[p] = &board->slot[q];
                break;
            }
        }
    }
    board->angle = ang;
    dir.x = (f32)(-100.0 * sin(3.141592653589793 * ang / 180.0));
    dir.y = 49.0f;
    dir.z = (f32)(-100.0 * cos(3.141592653589793 * ang / 180.0));
    board->dir.x = dir.x;
    board->dir.y = dir.y;
    board->dir.z = dir.z;
    board->cardCnt = 13;
    fn_1_AE04(board);
    M750_StateSet(board, lbl_1_data_674);
}
#pragma inline_max_size(512)

void fn_1_F1A8(M750FX *self, Vec pos, Vec vel, f32 scale);

const Vec lbl_1_rodata_A74 = { 0.0f, 0.0f, 0.0f };
const Vec lbl_1_rodata_AA0 = { 0.0f, 0.0f, 0.0f };
const s32 lbl_1_rodata_95C[13] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 };

inline void M750_VecSetV(Vec *d, Vec s)
{
    d->x = s.x;
    d->y = s.y;
    d->z = s.z;
}

/* Card pick: spin the card, spray sparkles, then fly it to the player's score panel. */
#pragma cplusplus on
#pragma inline_max_size(128)
extern "C" void fn_1_DC38(M750BOARD *board)
{
    s32 idx;
    M750CARD *card = board->list[board->cursor];

    switch (board->modeTimer) {
        case 0: {
            Mtx m;
            Vec axis;
            Vec p;
            Vec vel;
            f32 ang;
            s32 i;

            ang = 6.0000005f;
            axis.x = 0.0f;
            axis.y = 0.0f;
            axis.z = -1.0f;
            PSVECNormalize(&axis, &axis);
            PSMTXRotAxisRad(m, &axis, 0.017453292f * ang);
            PSMTXConcat(card->mtx, m, m);
            PSMTXCopy(m, card->mtx);
            if (board->unk50 % 6 == 0) {
                vel = lbl_1_rodata_A74;
                for (i = 0; i < 4; i++) {
                    Hu3DModelObjPosGet(card->mdl, lbl_1_data_5A4[card->id * 4 + i], &p);
                    vel.x = -0.2f + 0.4f * frandf();
                    vel.z = -0.2f + 0.4f * frandf();
                    fn_1_F1A8(lbl_1_bss_0.unk2C, p, vel, 4.0f);
                }
            }
            if (++board->unk50 >= 90) {
                board->unk50 = 0;
                board->modeTimer++;
            }
            break;
        }
        case 1:
            if (++board->unk50 >= 60) {
                Vec to;
                Vec out;
                f32 off[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
                s32 seat = board->unk20;
                M750SCOREUI *ui = lbl_1_bss_0.unk28;

                M750_VecSetV(&to, ui->row[seat].pos);
                to.x += off[board->unk20];
                to.z = -card->pos.z;
                Hu3D2Dto3D(&to, 1, &out);
                card->pos2.x = card->pos.x;
                card->pos2.y = card->pos.y;
                card->pos2.z = card->pos.z;
                card->posA.x = out.x;
                card->posA.y = out.y;
                card->posA.z = out.z;
                board->unk50 = 0;
                board->modeTimer++;
            }
            break;
        case 2: {
            f32 scl[4] = { 0.2f, 0.3f, 0.3f, 0.2f };
            Vec p;
            Vec vel;
            f32 sc;
            f32 tp;
            s32 i;

            ++board->unk50;
            M750_VecCopyR(&card->pos, fn_1_2C24(card->pos2, card->posA, board->unk50, 30));
            tp = fn_1_2668(1.0f, 0.0f, board->unk50, 30);
            Hu3DModelTPLvlSet(card->mdl, tp);
            sc = fn_1_2668(1.0f, scl[board->unk20], board->unk50, 30);
            Hu3DModelScaleSet(card->mdl, sc, sc, sc);
            if (board->unk50 % 4 == 0) {
                vel = lbl_1_rodata_AA0;
                for (i = 0; i < 4; i++) {
                    Hu3DModelObjPosGet(card->mdl, lbl_1_data_5A4[card->id * 4 + i], &p);
                    vel.x = -0.1f + 0.2f * frandf();
                    vel.z = -0.1f + 0.2f * frandf();
                    fn_1_F1A8(lbl_1_bss_0.unk2C, p, vel, 2.0f);
                }
            }
            if (board->unk50 >= 30) {
                board->turnScore = lbl_1_rodata_95C[card->id];
                idx = board->cursor;
                fn_1_C044(board, idx);
                board->mode = 0;
                board->unk50 = 0;
                board->modeTimer = 0;
                M750_StateSet(board, lbl_1_data_6E0);
            }
            break;
        }
    }
}
#pragma cplusplus reset
#pragma inline_max_size(512)
const Vec lbl_1_rodata_A34 = { 0.0f, 0.0f, 0.0f };

/* Deal intro: the cards fly into the layout and the board sets up, then the light turns on. */
#pragma cplusplus on
#pragma inline_max_size(36)
extern "C" void fn_1_C300(M750BOARD *board)
{
    s32 frame;

    frame = MgSeqFrameNoGet();
    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            switch (board->modeTimer) {
                case 0: {
                    M750CARD *card;
                    s32 pat;
                    s32 i;
                    s32 j;
                    f32 ang0;
                    f32 sc;
                    f32 rad;
                    f32 step;
                    f32 spd;
                    f32 ang;
                    Vec p;
                    Vec pos;
                    Vec objPos;
                    Vec vel;
                    Mtx m;
                    Mtx m2;

                    pat = board->layout;
                    ang0 = 0.0f;
                    step = (lbl_1_rodata_8D0[pat].spread != 0) ? 360.0f / board->cardCnt : 0.0f;
                    for (i = 0; i < board->cardCnt;) {
                        card = board->list[i];
                        if (card->state >= 240) {
                            goto next;
                        }
                        card->state++;
                        switch (pat) {
                            case 0:
                            case 1:
                                M750_VecCopyR(&p, fn_1_2C24(board->layoutPos, board->layoutDir, card->state, 240));
                                rad = fn_1_2668(lbl_1_rodata_8D0[pat].radius, lbl_1_rodata_8D0[pat].focusZ, card->state, 240);
                                ang = ang0 + fn_1_2588(0.0f, lbl_1_rodata_8D0[pat].unk18, card->state, 240);
                                fn_1_32C4(&ang);
                                pos.x = rad * sin(3.141592653589793 * ang / 180.0);
                                pos.y = 0.0f;
                                pos.z = rad * cos(3.141592653589793 * ang / 180.0);
                                PSVECAdd(&pos, &p, &pos);
                                PSMTXRotRad(m, 'Y', 0.017453292f * ang);
                                PSMTXRotRad(m2, 'Z', 0.034906585f);
                                PSMTXConcat(m, m2, m);
                                break;
                            case 2:
                                M750_VecCopyR(&pos, fn_1_2C24(card->pos2, board->layoutDir, card->state, 240));
                                pos.z += fn_1_2668(lbl_1_rodata_8D0[pat].radius, lbl_1_rodata_8D0[pat].focusZ, card->state, 240);
                                ang = 0.0f;
                                pos.y += (f32)i;
                                PSMTXRotRad(m, 'Y', 0.017453292f * ang);
                                break;
                        }
                        card->pos.x = pos.x;
                        card->pos.y = pos.y;
                        card->pos.z = pos.z;
                        PSMTXCopy(m, card->mtx);
                        card->rot.y = ang;
                        sc = fn_1_2668(lbl_1_rodata_8D0[pat].unk10, 1.0f, card->state, 240);
                        Hu3DModelScaleSet(card->mdl, sc, sc, sc);
                        if ((card->state + i) % 4 == 0) {
                            vel = lbl_1_rodata_A34;
                            spd = fn_1_25EC(lbl_1_rodata_8D0[pat].unk20, lbl_1_rodata_8D0[pat].unk24, card->state, 240);
                            for (j = 0; j < 4; j++) {
                                if (lbl_1_rodata_8D0[pat].unk1C[j] != 0) {
                                    Hu3DModelObjPosGet(card->mdl, lbl_1_data_5A4[card->id * 4 + j], &objPos);
                                    vel.x = -0.2f + 0.4f * frandf() + sin(3.141592653589793 * ang / 180.0);
                                    vel.z = -0.2f + 0.4f * frandf() + cos(3.141592653589793 * ang / 180.0);
                                    fn_1_F1A8(lbl_1_bss_0.unk2C, objPos, vel, spd);
                                }
                            }
                        }
                    next:
                        i++;
                        ang0 += step;
                    }
                    if (frame >= 240) {
                        board->unk50 = 0;
                        switch (pat) {
                            case 0:
                            case 1:
                                board->modeTimer++;
                                break;
                            case 2:
                                board->modeTimer += 2;
                                break;
                        }
                    }
                    break;
                }
                case 1: {
                    f32 t;
                    f32 step;
                    f32 end;
                    M750CARD *card;
                    s32 i;
                    s32 pat;
                    Vec pos;
                    Mtx m;

                    step = 360.0f / board->cardCnt;
                    end = step * (board->cardCnt - 1);
                    t = fn_1_2588(end, 0.0f, ++board->unk50, 30);
                    pat = board->layout;
                    pos.x = lbl_1_rodata_8D0[pat].focusZ * sin(3.141592653589793 * t / 180.0);
                    pos.y = 49.0f;
                    pos.z = lbl_1_rodata_8D0[pat].focusZ * cos(3.141592653589793 * t / 180.0);
                    pos.z += -180.0f - lbl_1_rodata_8D0[pat].focusZ;
                    PSMTXRotRad(m, 'Y', 0.017453292f * t);
                    for (i = 0; i < board->cardCnt; i++) {
                        card = board->list[i];
                        if (t <= card->rot.y) {
                            card->pos.x = pos.x;
                            card->pos.y = pos.y;
                            card->pos.z = pos.z;
                            PSMTXCopy(m, card->mtx);
                            pos.y += 1.0f;
                        }
                    }
                    if (board->unk50 >= 30) {
                        board->unk50 = 0;
                        board->modeTimer++;
                    }
                    break;
                }
            }
            break;
        case MGSEQ_MODE_MAIN:
            board->lightOn = 1;
            M750_StateSet(board, lbl_1_data_6BC);
            break;
    }
}
#pragma cplusplus reset
#pragma inline_max_size(512)


/* Turn start: sweep the cards out of the stack and fan them around the board. */
#pragma dont_inline on
void fn_1_CC84(M750BOARD *board)
{
    f32 b;
    f32 ang;
    f32 a;
    f32 step;

    switch (board->modeTimer) {
        case 0:
            HuAudFXPlay(0x67E);
            board->modeTimer++;
            break;
        case 1: {
            s32 i;
            M750CARD *card;
            Vec v;
            Mtx ma;

            ang = board->angle + fn_1_2668(0.0f, -55.0f, ++board->unk50, 30);
            v.x = (f32)(-80.0 * sin(3.141592653589793 * ang / 180.0));
            v.y = 0.0f;
            v.z = (f32)(-80.0 * cos(3.141592653589793 * ang / 180.0));
            PSVECAdd(&v, &board->dir, &v);
            PSMTXRotRad(ma, 'Y', 0.017453292f * ang);
            for (i = 0; i < board->cardCnt; i++) {
                card = board->list[i];
                if (card->active) {
                    card->pos.x = v.x;
                    card->pos.y = v.y;
                    card->pos.z = v.z;
                    card->rot.y = ang;
                    PSMTXCopy(ma, card->mtx);
                    v.y += 1.0f;
                }
            }
            if (board->unk50 >= 30) {
                HuAudFXPlay(0x67A);
                board->unk50 = 0;
                board->modeTimer++;
            }
            break;
        }
        case 2: {
            s32 i;
            M750CARD *card;
            Vec v;
            Vec w;
            Mtx ma;
            Mtx mb;
            Mtx mz;

            a = board->angle + fn_1_2588(-55.0f, 55.0f, ++board->unk50, 30);
            step = 110.0f / board->cardCnt;
            b = (-55.0f + board->angle) + step / 2.0f;
            v.x = (f32)(-80.0 * sin(3.141592653589793 * a / 180.0));
            v.y = 0.0f;
            v.z = (f32)(-80.0 * cos(3.141592653589793 * a / 180.0));
            PSVECAdd(&v, &board->dir, &v);
            PSMTXRotRad(ma, 'Y', 0.017453292f * a);
            for (i = 0; i < board->cardCnt;) {
                card = board->list[i];
                if (card->unk03 == 0) {
                    if (a >= b) {
                        w.x = (f32)(-80.0 * sin(3.141592653589793 * b / 180.0));
                        w.y = 0.0f;
                        w.z = (f32)(-80.0 * cos(3.141592653589793 * b / 180.0));
                        PSVECAdd(&w, &board->dir, &w);
                        PSMTXRotRad(mb, 'Y', 0.017453292f * b);
                        PSMTXRotRad(mz, 'Z', 0.034906585f);
                        PSMTXConcat(mb, mz, mb);
                        card->unk03 = 1;
                        card->pos.x = w.x;
                        card->pos.y = w.y;
                        card->pos.z = w.z;
                        card->rot.y = b;
                        card->rot.z = 2.0f;
                        PSMTXCopy(mb, card->mtx);
                    } else {
                        card->pos.x = v.x;
                        card->pos.y = v.y;
                        card->pos.z = v.z;
                        PSMTXCopy(ma, card->mtx);
                        v.y += 1.0f;
                    }
                }
                i++;
                b += step;
            }
            if (board->unk50 >= 30) {
                board->unk50 = 0;
                board->mode = 0;
                M750_SETSTATE(board, lbl_1_data_6C8);
            }
            break;
        }
    }
}
#pragma dont_inline reset
