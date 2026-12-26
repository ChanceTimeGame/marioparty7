#include "dolphin.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/mic.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/printfunc.h"
#include "game/window.h"
#include "math.h"
#include "game/wipe.h"

/*
 * m787: voice recognition (mic) test minigame with a boat ("fune") and up to four players. It is a
 * single-player style demo: it never reports a winner (no MgSeqWinSet, no GwPlayer access), and it
 * ends when the pad exits it. Field names are guesses from use.
 */

extern void *memset(void *dst, int val, u32 n);

#pragma dont_inline on

/* One character motion: a data number to load and the CharMotionShiftSet attr to play it with. */
typedef struct M787CharMot_s {
    /* 0x0 */ u32 dataNum;
    /* 0x4 */ u32 attr;
} M787CHARMOT;

/* Character motion table pointed to by M787Player.charData: 0 = unk C, 2 = unk 10, 3 = wait, 4 = active, 5 = idle. */
typedef struct M787CharData_s {
    /* 0x00 */ M787CHARMOT mot[6];
} M787CHARDATA;

/* Per-player work (size unknown), pointed to by M787Work.players. */
typedef struct M787Player_s {
    /* 0x00 */ s8 active;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 padNo;
    /* 0x04 */ s16 charNo;
    /* 0x06 */ s16 boatModel;
    /* 0x08 */ s16 slot; /* position index along the row of boats */
    /* 0x0A */ s16 hookModel;
    /* 0x0C */ s16 motion[6]; /* same indices as M787CharData.mot */
    /* 0x18 */ s16 scoreBox;
    /* 0x1A */ u8 unk1A[2];
    /* 0x1C */ MGSCORE *score;
    /* 0x20 */ f32 goalScore;
    /* 0x24 */ M787CHARDATA *charData;
} M787PLAYER; /* size 0x28 */

/* Boat/camera work (the object at M787Work.boat). */
typedef struct M787Boat_s {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s8 firstTurn;
    /* 0x03 */ s8 unk3;
    /* 0x04 */ s16 model;
    /* 0x06 */ s16 motion[5];
    /* 0x10 */ u32 (*motionAttr)[2];
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec hullPos;
    /* 0x2C */ Vec hookPos;
    /* 0x38 */ Vec rot; /* also the current move direction (set by fn_1_1BA8) */
    /* 0x44 */ f32 leanY;
    /* 0x48 */ f32 pitchX;
    /* 0x4C */ f32 unk4C;
    /* 0x50 */ Vec vel;
    /* 0x5C */ Vec prevDir;
    /* 0x68 */ f32 unk68;
    /* 0x6C */ f32 unk6C;
    /* 0x70 */ f32 accel;
    /* 0x74 */ f32 radius;
} M787BOAT;

/* One block (obstacle) the boat can hit. */
typedef struct M787Block_s {
    /* 0x00 */ s8 active;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 model;
    /* 0x04 */ f32 x;
    /* 0x08 */ f32 y;
    /* 0x0C */ f32 z;
    /* 0x10 */ Vec rot;
    /* 0x1C */ f32 radius;
} M787BLOCK;

/* Parallax background layer. */
typedef struct M787BgLayer_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ u8 unkC[0x18 - 0xC];
    /* 0x18 */ s16 model[7]; /* layer 0 has 7 models, layer 1 two, layer 2 one */
    /* 0x26 */ u8 unk26[0x58 - 0x26];
} M787BGLAYER;

typedef struct M787Bg_s {
    /* 0x000 */ M787BGLAYER layer[3]; /* layer 0 is not moved by fn_1_6918 */
    /* 0x108 */ u8 unk108[0x120 - 0x108];
    /* 0x120 */ s16 seaLink[30]; /* linked copies of the sea model, 500 apart in depth */
    /* 0x15C */ u8 unk15C[4];
    /* 0x160 */ s16 deco[24]; /* [0],[1] single models, [2..23] linked copies of [2]'s source, 1000 apart */
    /* 0x190 */ u8 unk190[0x1A8 - 0x190];
} M787BG; /* size 0x1A8 */

/* Effect model object (size 0x28): a model with show flags, used for HUD, hint and flag effects. */
typedef struct M787Fx_s {
    /* 0x00 */ s8 hide : 1;
    /* 0x00 */ s8 flag1 : 1;
    /* 0x00 */ s8 flag2 : 1;
    /* 0x00 */ s8 flag3 : 1;
    /* 0x00 */ u8 unk0 : 4;
    /* 0x01 */ s8 count;
    /* 0x02 */ s16 model;
    /* 0x04 */ u8 unk4[2];
    /* 0x06 */ s16 light;
    /* 0x08 */ ANIMDATA *anim; /* particle effects only */
    /* 0x0C */ u8 unkC[4];
    /* 0x10 */ Vec pos;
    /* 0x1C */ f32 rotY;
    /* 0x20 */ f32 timer; /* the x rotation for the deep-sea object */
    /* 0x24 */ f32 rotZ;
} M787FX;
typedef M787FX M787HUD;

/* Flag effect (work->flagObj): a flag model plus two particle effects; the head is shared with M787FX. */
typedef struct M787Flags_s {
    /* 0x00 */ s8 hide : 1;
    /* 0x00 */ s8 flag1 : 1;
    /* 0x00 */ s8 flag2 : 1;
    /* 0x00 */ s8 flag3 : 1;
    /* 0x00 */ u8 unk0 : 4;
    /* 0x01 */ s8 count;
    /* 0x02 */ s16 model;
    /* 0x04 */ s16 partA;
    /* 0x06 */ s16 partB;
    /* 0x08 */ ANIMDATA *animA;
    /* 0x0C */ ANIMDATA *animB;
    /* 0x10 */ Vec pos;
    /* 0x1C */ f32 rotY;
    /* 0x20 */ f32 timer;
    /* 0x24 */ f32 rotZ;
} M787FLAGS; /* size 0x28 */

/* Water surface effect: a screen copy plus two scrolling bump/reflection textures, drawn by a material hook. */
typedef struct M787Water_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ void *texBuf; /* 640x480 RGB565 screen copy */
    /* 0x08 */ f32 scrollX;
    /* 0x0C */ f32 scrollY;
    /* 0x10 */ ANIMDATA *bumpAnim;
    /* 0x14 */ ANIMDATA *reflAnim;
} M787WATER; /* size 0x18 */

typedef struct M787Work_s {
    /* 0x000 */ s8 state;
    /* 0x001 */ s8 playerNum;
    /* 0x002 */ s8 playerNo;
    /* 0x003 */ s8 exitA; /* Set by the A style exit pad/flag. */
    /* 0x004 */ s8 exitB; /* Set by the B style exit pad/flag. */
    /* 0x005 */ u8 unk5;
    /* 0x006 */ s16 lineCount; /* number of filled block cells in lbl_1_bss_8 */
    /* 0x008 */ s16 micCtx[2];
    /* 0x00C */ s16 winId;
    /* 0x00E */ s16 scoreBox;
    /* 0x010 */ MGSCORE *score;
    /* 0x014 */ f32 scoreVal;
    /* 0x018 */ HUMCLISTENER listener[2];
    /* 0x020 */ M787BG *bg;
    /* 0x024 */ M787BOAT *boat;
    /* 0x028 */ M787FX *unk28;
    /* 0x02C */ M787PLAYER *players[4];
    /* 0x03C */ M787BLOCK *blocks[250];
    /* 0x424 */ M787HUD *hud;
    /* 0x428 */ M787FX *unk428;
    /* 0x42C */ M787HUD *hud2;
    /* 0x430 */ M787FX *unk430;
    /* 0x434 */ M787FLAGS *flagObj;
    /* 0x438 */ M787WATER *water;
    /* 0x43C */ OMCAMERAVIEW cam;
    /* 0x458 */ OMCAMERAVIEW camMove;
    /* 0x474 */ OMCAMERAVIEW camSet;
    /* 0x490 */ MGTIMER *timer;
    /* 0x494 */ OMOBJMAN *objman;
} M787WORK; /* size 0x498 */

extern M787WORK *lbl_1_bss_258C;
extern f32 lbl_1_bss_0;
extern s32 lbl_1_bss_4;
extern s32 lbl_1_bss_8[][10];
extern char lbl_1_data_2DC[];
extern char lbl_1_data_314[];
extern char lbl_1_data_34C[];
extern char lbl_1_data_58E[];
extern int fn_1_8CC4(void);
extern char lbl_1_data_384[];
extern char lbl_1_data_3BC[];
extern char lbl_1_data_3F4[];
extern char lbl_1_data_43C[];
extern char lbl_1_data_466[];
extern char lbl_1_data_4A8[];
extern char lbl_1_data_650[];
extern char lbl_1_data_655[];
extern char lbl_1_data_65A[];
extern char lbl_1_data_65F[];
extern char lbl_1_data_667[];
extern char lbl_1_data_66F[];
extern char lbl_1_data_677[];
extern char lbl_1_data_67F[];
extern char lbl_1_data_688[];
extern char lbl_1_data_68E[];
extern char lbl_1_data_697[];
/* gamemes.h clashes with window.h (GMesDispSet), so the score box API is declared here. */
extern s16 MgScoreBoxCreate(s16 sizeX, s16 sizeY);
extern void MgScoreBoxCharColorSet(s16 gid, s16 charNo);
extern void MgScoreBoxTPLvlSet(s16 gid, float tpLvl);
extern void MgScoreBoxPosSet(s16 gid, float posX, float posY);
extern char lbl_1_data_51E[];
extern char lbl_1_data_4E8[];
extern char lbl_1_data_5B3[];
extern char lbl_1_data_5BC[];
extern char lbl_1_data_5C7[];
extern u32 lbl_1_data_180[];
extern u32 lbl_1_data_1E4[];
void fn_1_9CA8(s32 row, s32 col, s32 span);
extern void *HuDataRead(int dataNum);
extern u32 lbl_1_data_58[8];
extern u32 lbl_1_data_15C[3];
extern u32 lbl_1_data_22C[][2];
extern u32 lbl_1_data_24C[][2];
extern M787CHARDATA lbl_1_data_1FC;
extern u32 lbl_1_data_DC[7];
extern u32 lbl_1_data_F8[2];
extern u32 lbl_1_data_100[1];
extern u32 lbl_1_data_104;
extern u32 lbl_1_data_168[1];
extern u32 lbl_1_data_16C[2];
extern u32 lbl_1_data_174[1];
extern u32 lbl_1_data_178[2];
extern f32 lbl_1_data_274[2][3];
extern GXColor lbl_1_rodata_160;
extern void HuSprTexLoad(ANIMDATA *anim, s16 bmpNo, s16 texMapId, GXTexWrapMode wrapS, GXTexWrapMode wrapT,
    GXTexFilter filter);
extern char lbl_1_data_55B[];
extern u16 lbl_1_bss_2588;
extern char lbl_1_data_5D1[];
extern Vec Center;
extern void Hu3DModelHookObjReset(s16 modelId, char *objName);
extern char lbl_1_data_5DC[];
extern char lbl_1_data_617[];

extern u32 lbl_1_data_13C[4][2];
extern char lbl_1_data_28C[];
extern f32 lbl_1_data_88[12];
extern void (*lbl_1_data_B8[9])(void);

void fn_1_A0(void);
void fn_1_AC08(s16 mode, s16 frame);
void fn_1_ACB0(s16 mode, s16 frame);
void fn_1_AF20(s16 mode, s16 frame);
void fn_1_B0E4(s16 mode, s16 frame);
void fn_1_B130(s16 mode, s16 frame);
void fn_1_B134(s16 mode, s16 frame);
void fn_1_B31C(s16 mode, s16 frame);
void fn_1_B458(s16 mode, s16 frame);
void fn_1_B45C(s16 mode, s16 frame);

MGSEQPARAM lbl_1_data_0 = { 0, 0, fn_1_AC08, fn_1_ACB0, fn_1_AF20, fn_1_B0E4, fn_1_B130, fn_1_B134, fn_1_B31C,
    fn_1_B458, fn_1_B45C };

extern void fn_1_E8(void);
extern int fn_1_E44(void);
extern void fn_1_170C(u8 type, s16 playerNo);
extern void fn_1_A870(s16 type);
extern void fn_1_23A8(void);
extern int fn_1_256C(void);
extern int fn_1_7034(void);
extern u32 lbl_1_data_28[];
extern void fn_1_2324(void);
extern void fn_1_2CD0(u8 arg);
extern void fn_1_A6C0(void);
extern void fn_1_55B0(void);
extern void fn_1_A90C(void);
extern void fn_1_6918(void);
extern void fn_1_3C8C(void);
extern void fn_1_377C(void);
extern void fn_1_38E8(void);
extern void fn_1_2DB8(void);
extern void fn_1_19F4(void);
void fn_1_B8C4(void);
void fn_1_44F8(void);
extern void fn_1_1BA8(u16 arg);
extern int fn_1_1E6C(s32 mode);
extern int fn_1_4294(void);
extern void fn_1_565C(void);
extern void fn_1_AABC(MCResponse_s *res);
extern void fn_1_A9A4(MCResponse_s *res);
extern void fn_1_9FF4(void);
extern void fn_1_A0A8(void);
extern void fn_1_6340(void);
void fn_1_46D4(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_4D60(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_5A98(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_5FD8(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_6B70(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
void fn_1_6A14(void);
M787PLAYER *fn_1_3300(s16 playerNo);
extern void fn_1_35F4(void);
extern void fn_1_319C(void);
extern void fn_1_3B3C(void);
extern void fn_1_3EA8(void);
extern void fn_1_74D4(void);
extern void fn_1_147C(void);
extern void fn_1_B800(void);
extern void fn_1_467C(void);

/* Per-frame setup of all subsystems. */
void fn_1_A0(void)
{
    fn_1_E8();
    fn_1_A0A8();
    fn_1_9FF4();
    fn_1_6340();
    fn_1_35F4();
    fn_1_319C();
    fn_1_3B3C();
    fn_1_3EA8();
    fn_1_74D4();
    fn_1_147C();
    fn_1_B800();
}

/* Exit request polling: flags 0x30007/0x30006 or pad buttons. */
void fn_1_E8(void)
{
    if (_CheckFlag(0x30007)) {
        lbl_1_bss_258C->exitA = 1;
    } else if (_CheckFlag(0x30006)) {
        lbl_1_bss_258C->exitB = 1;
    }
    if (HuPadBtn[0] & 0x2000) {
        lbl_1_bss_258C->exitA = 1;
    } else if (HuPadBtn[0] & 0x4000) {
        lbl_1_bss_258C->exitB = 1;
    }
}

/* Selects the camera hook: set the camera mode flag, then advance the sequence. */
void fn_1_DC4(void)
{
    lbl_1_bss_258C->state = 0;
    MgSeqModeNext();
}

void fn_1_DF8(void)
{
    lbl_1_data_B8[lbl_1_bss_258C->state]();
}

void fn_1_44F8(void)
{
    lbl_1_bss_258C->flagObj->hide = 0;
    lbl_1_bss_258C->flagObj->flag1 = 0;
    lbl_1_bss_258C->flagObj->flag2 = 1;
    lbl_1_bss_258C->flagObj->flag3 = 1;
    lbl_1_bss_258C->flagObj->timer = 0.0f;
    lbl_1_bss_258C->flagObj->count = 0;
    fn_1_467C();
}

f32 fn_1_B974(f32 a, f32 b, f32 c)
{
    f32 t = (b - a) / (c - a);
    t = 1.0f - t;
    return t * t;
}

void fn_1_B800(void)
{
    MGTIMER *timer = MgTimerCreate(0);

    if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
        MgTimerParamSet(timer, 1800, 0, 0);
    } else {
        MgTimerParamSet(timer, 3600, 0, 0);
    }
    MgTimerPosSet(timer, 288.0f, 61.0f);
    lbl_1_bss_258C->timer = timer;
}

void fn_1_B8C4(void)
{
    MgTimerModeOnSet(lbl_1_bss_258C->timer, 0);
    if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
        MgTimerParamSet(lbl_1_bss_258C->timer, 1800, 0, 0);
    } else {
        MgTimerParamSet(lbl_1_bss_258C->timer, 3600, 0, 0);
    }
}

void fn_1_A980(void)
{
    HuMCSelWinKill();
    HuMCListenerKill();
}

/* State 0: wait for the wipe, then start listening for the current player. */
void fn_1_1B4(void)
{
    if (!WipeCheckEnd()) {
        if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
            fn_1_170C(0, lbl_1_bss_258C->playerNo);
        } else {
            fn_1_170C(4, lbl_1_bss_258C->playerNo);
        }
        HuMCSessionSet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo);
        fn_1_A870(0);
        lbl_1_bss_258C->state++;
    }
    fn_1_23A8();
    fn_1_B8C4();
}

/* State 1: wait for a button press (or an exit flag) to start the turn. Turn time is 30 s with an exit flag, else 60 s. */
void fn_1_2BC(void)
{
    if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
        MgTimerParamSet(lbl_1_bss_258C->timer, 1800, 0, 0);
    } else {
        MgTimerParamSet(lbl_1_bss_258C->timer, 3600, 0, 0);
    }
    fn_1_23A8();
    if ((lbl_1_bss_2588 | (HuPadBtn[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] & 0x100)) != 0
        || (!lbl_1_bss_258C->exitB && !lbl_1_bss_258C->exitA)) {
        lbl_1_bss_2588 = 0;
        CharMotionShiftSet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->charNo,
            lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->motion[3], 0.0f, 0.0f,
            lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->charData->mot[3].attr);
        fn_1_170C(3, lbl_1_bss_258C->playerNo);
        fn_1_A870(1);
        lbl_1_bss_258C->state++;
        Hu3DModelHookObjReset(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->hookModel, lbl_1_data_28C);
    }
}

/* State 2: scroll the boat up to its start point. */
void fn_1_534(void)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;

    if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
        MgTimerParamSet(lbl_1_bss_258C->timer, 1800, 0, 0);
    } else {
        MgTimerParamSet(lbl_1_bss_258C->timer, 3600, 0, 0);
    }
    fn_1_256C();
    if (boat->pos.y - boat->radius <= 0.0f) {
        boat->unk6C = 0.0f;
        boat->vel.y = -0.1f;
        boat->unk1 = 1;
        fn_1_2CD0(0);
        lbl_1_bss_258C->state++;
    }
    fn_1_2324();
}

/* State 3: wait until the boat arrives, then start the turn timer and the HUD. */
void fn_1_664(void)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;

    fn_1_256C();
    if (boat->pos.y + boat->radius <= 0.0f) {
        MgTimerModeOnSet(lbl_1_bss_258C->timer, 0);
        lbl_1_bss_258C->hud->hide = 1;
        fn_1_A90C();
        lbl_1_bss_258C->state++;
    } else if (boat->pos.y - boat->radius <= 0.0f) {
        fn_1_55B0();
        boat->pos.z = 0.0f;
    }
    fn_1_A6C0();
}

/* State 4: the playing state. When the turn timer runs out the turn ends (boat->unk3 set). */
void fn_1_760(void)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;

    if (Hu3DMotionEndCheck(lbl_1_bss_258C->hud2->model)) {
        fn_1_565C();
    }
    if (MgTimerDoneCheck(lbl_1_bss_258C->timer)) {
        HuMCListenerKill();
        lbl_1_bss_258C->state++;
        boat->unk3 = 1;
    }
    fn_1_6918();
    fn_1_3C8C();
    fn_1_A6C0();
    fn_1_377C();
    if (fn_1_256C()) {
        lbl_1_bss_258C->state++;
    }
}

/* State 6: end of a turn. Advance to the next player's turn, or finish (state 8) after the last one. */
void fn_1_B54(void)
{
    fn_1_A980();
    if (lbl_1_bss_258C->playerNo < lbl_1_bss_258C->playerNum - 1) {
        WipeCreate(2, 0, 150);
        lbl_1_bss_258C->state++;
    } else {
        lbl_1_bss_258C->state = 8;
    }
}

/* State 7: set up the next player's turn. */
void fn_1_BF4(void)
{
    s32 i = 0;

    if (!WipeCheckEnd()) {
        if (lbl_1_bss_258C->boat->firstTurn == 0) {
            fn_1_44F8();
        }
        omCameraViewSet(&lbl_1_bss_258C->camMove);
        fn_1_170C(5, lbl_1_bss_258C->playerNo);
        WipeCreate(1, 0, 120);
        for (i = lbl_1_bss_258C->playerNo + 1; i < 4; i++) {
            if (lbl_1_bss_258C->players[i] != NULL) {
                lbl_1_bss_258C->playerNo = i;
                break;
            }
        }
        fn_1_B8C4();
        fn_1_170C(4, lbl_1_bss_258C->playerNo);
        fn_1_2DB8();
        fn_1_38E8();
        Hu3DModelPosSet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->boatModel, 0.0f, 0.0f, -150.0f);
        Hu3DMotionOverlaySet(lbl_1_bss_258C->players[i]->hookModel, lbl_1_bss_258C->players[i]->motion[2]);
        lbl_1_bss_258C->state = 0;
    }
}

/*
 * End-of-game sequence, run from PREWIN until it returns 1. Counts the score meters up to each player's
 * goal (bss_0 is the counter) and records the best one with MgSeqRecordSet. There is no winner.
 */
int fn_1_E44(void)
{
    s32 i = 0;
    s32 done = 0;
    s32 count = 0;
    M787PLAYER *player;

    switch (lbl_1_bss_258C->state) {
        case 0:
            MgSeqModeChangeOff();
            WipeCreate(2, 0, 150);
            lbl_1_bss_258C->state++;
            break;
        case 1:
            if (!WipeCheckEnd()) {
                if (lbl_1_bss_258C->boat->firstTurn == 0) {
                    fn_1_44F8();
                }
                omCameraViewSet(&lbl_1_bss_258C->camSet);
                Hu3DModelAttrSet(lbl_1_bss_258C->boat->model, 1);
                if (lbl_1_bss_258C->timer) {
                    MgTimerKill(lbl_1_bss_258C->timer);
                    lbl_1_bss_258C->timer = NULL;
                }
                lbl_1_bss_258C->state++;
            }
            break;
        case 2:
            fn_1_38E8();
            fn_1_19F4();
            for (i = 0; i < 4; i++) {
                if (lbl_1_bss_258C->players[i] != NULL) {
                    if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
                        fn_1_170C(5, i);
                    } else {
                        MgScoreValueSet(lbl_1_bss_258C->players[i]->score, 0.0f);
                    }
                }
            }
            WipeCreate(1, 0, 60);
            if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
                lbl_1_bss_258C->state = 4;
            } else {
                lbl_1_bss_258C->state = 3;
            }
            break;
        case 3:
            if (!WipeCheckEnd()) {
                lbl_1_bss_0 += 0.5f;
                for (i = 0; i < 4; i++) {
                    player = lbl_1_bss_258C->players[i];
                    if (player != NULL) {
                        if (lbl_1_bss_0 < player->goalScore) {
                            MgScoreValueSet(player->score, lbl_1_bss_0);
                        } else {
                            MgScoreValueSet(player->score, player->goalScore);
                            count++;
                        }
                    }
                }
                if (count == lbl_1_bss_258C->playerNum) {
                    for (i = 0; i < 4; i++) {
                        player = lbl_1_bss_258C->players[i];
                        if (player != NULL && lbl_1_bss_258C->scoreVal < player->goalScore) {
                            MgSeqRecordSet((u32)player->goalScore);
                            lbl_1_bss_258C->scoreVal = player->goalScore;
                            player->active = 1;
                        }
                    }
                    lbl_1_bss_258C->state = 4;
                }
            }
            break;
        case 4:
            if (!WipeCheckEnd()) {
                if (lbl_1_bss_258C->players[i] != NULL) {
                    if (lbl_1_bss_258C->players[i]->active) {
                        CharMotionShiftSet(lbl_1_bss_258C->players[i]->charNo,
                            lbl_1_bss_258C->players[i]->motion[4], 0.0f, 0.0f,
                            lbl_1_bss_258C->players[i]->charData->mot[4].attr);
                    } else {
                        CharMotionShiftSet(lbl_1_bss_258C->players[i]->charNo,
                            lbl_1_bss_258C->players[i]->motion[5], 0.0f, 0.0f,
                            lbl_1_bss_258C->players[i]->charData->mot[5].attr);
                    }
                }
                lbl_1_bss_258C->state++;
            }
            break;
        case 5:
            for (i = 0; i < 4; i++) {
                if (lbl_1_bss_258C->players[i] != NULL && Hu3DMotionEndCheck(lbl_1_bss_258C->players[i]->hookModel)) {
                    done++;
                    if (lbl_1_bss_258C->playerNum == done) {
                        lbl_1_bss_258C->state = 6;
                    }
                }
            }
            lbl_1_bss_258C->state = 6;
            break;
        case 6:
            return 1;
    }
    return 0;
}

/* Sequencer hook for ObjectSetup's MgSeqCreate. */
void ObjectSetup(void)
{
    lbl_1_bss_258C = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787WORK), HU_MEMNUM_OVL);
    memset(lbl_1_bss_258C, 0, sizeof(M787WORK));
    lbl_1_bss_258C->objman = omInitObjMan(256, 8192);
    omGameSysInit(lbl_1_bss_258C->objman);
    MgSeqCreate(&lbl_1_data_0);
}

void fn_1_AC08(s16 mode, s16 frame)
{
    OSReport(lbl_1_data_5DC);
    MgSeqModeChangeOff();
    HuMCInit(0);
    HuMCConfThresholdSet(100);
    lbl_1_bss_258C->micCtx[0] = HuMCContextCreate(0);
    lbl_1_bss_258C->micCtx[1] = HuMCContextCreate(0);
    lbl_1_bss_258C->listener[0] = fn_1_AABC;
    lbl_1_bss_258C->listener[1] = fn_1_A9A4;
    fn_1_A0();
    MgSeqModeNext();
}

/* Positions the boat from the hull and hook model nodes. */
void fn_1_ACB0(s16 mode, s16 frame)
{
    M787BOAT *boat;

    MgSeqModeChangeOff();
    boat = lbl_1_bss_258C->boat;
    Hu3DModelObjPosGet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->boatModel,
        (char *)lbl_1_data_13C[lbl_1_bss_258C->playerNo][1], &boat->hullPos);
    Hu3DModelObjPosGet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->hookModel, lbl_1_data_28C, &boat->hookPos);
    boat->pos.x = boat->hullPos.x + boat->hookPos.x;
    boat->pos.y = boat->hullPos.y + boat->hookPos.y;
    if (lbl_1_bss_258C->exitA) {
        boat->pos.y = boat->hullPos.y + boat->hookPos.y
            + lbl_1_data_88[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->charNo];
    } else {
        boat->pos.y = 30.0f + (boat->hullPos.y + boat->hookPos.y);
    }
    boat->pos.z = boat->hullPos.z + boat->hookPos.z;
    Hu3DModelPosSet(boat->model, boat->pos.x, boat->pos.y, boat->pos.z);
    Hu3DModelRotSet(boat->model, boat->rot.x, boat->rot.y, boat->rot.z);
    if (frame == 120.0f) {
        omCameraViewMove(&lbl_1_bss_258C->camMove, 90, 3);
    }
    if (frame >= 300.0f) {
        MgSeqModeNext();
    }
}

void fn_1_AF20(s16 mode, s16 frame)
{
    M787BOAT *boat;

    boat = lbl_1_bss_258C->boat;
    Hu3DModelObjPosGet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->boatModel,
        (char *)lbl_1_data_13C[lbl_1_bss_258C->playerNo][1], &boat->hullPos);
    Hu3DModelObjPosGet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->hookModel, lbl_1_data_28C, &boat->hookPos);
    boat->pos.x = boat->hullPos.x + boat->hookPos.x;
    boat->pos.y = boat->hullPos.y + boat->hookPos.y;
    if (lbl_1_bss_258C->exitA) {
        boat->pos.y = boat->hullPos.y + boat->hookPos.y
            + lbl_1_data_88[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->charNo];
    } else {
        boat->pos.y = 30.0f + (boat->hullPos.y + boat->hookPos.y);
    }
    boat->pos.z = boat->hullPos.z + boat->hookPos.z;
    Hu3DModelPosSet(boat->model, boat->pos.x, boat->pos.y, boat->pos.z);
    Hu3DModelRotSet(boat->model, boat->rot.x, boat->rot.y, boat->rot.z);
}

/* MAIN: run the per-state handler. The states end the minigame via fn_1_DC4. */
void fn_1_B0E4(s16 mode, s16 frame)
{
    lbl_1_data_B8[lbl_1_bss_258C->state]();
}

void fn_1_B130(s16 mode, s16 frame) { }

/* PREWIN: blocks until the end sequence (fn_1_E44) reports done, then shows the final scores. */
void fn_1_B134(s16 mode, s16 frame)
{
    M787PLAYER *player;
    s32 i = 0;

    if (frame == 0) {
        lbl_1_bss_258C->hud->hide = 0;
        while (!fn_1_E44()) {
            HuPrcVSleep();
        }
    }
    if (frame == 90.0f && !lbl_1_bss_258C->exitB && !lbl_1_bss_258C->exitA) {
        for (i = 0; i < 4; i++) {
            player = lbl_1_bss_258C->players[i];
            if (player != NULL && player->active != 0) {
                MgScoreValueSet(lbl_1_bss_258C->score, lbl_1_bss_258C->scoreVal);
                MgScoreBoxDispSet(lbl_1_bss_258C->players[(s16)i]->scoreBox, 0);
                MgScoreDispOff(lbl_1_bss_258C->players[(s16)i]->score);
            }
        }
    }
    if (frame > 180.0f) {
        MgSeqModeNext();
    }
}

/* WINNER: fade out, then go to CLOSE. No winner is reported. */
void fn_1_B31C(s16 mode, s16 frame)
{
    if (frame == 0) {
        MgSeqModeChangeOff();
    }
    if (frame == 45.0f) {
        if (lbl_1_bss_258C->exitB) {
            WipeCreate(2, 0, 120);
        } else if (lbl_1_bss_258C->exitA) {
            WipeCreate(2, 137, 120);
        } else {
            WipeCreate(2, 0, 120);
        }
    }
    if (!WipeCheckEnd() && frame > 45.0f) {
        MgSeqModeChangeOn();
        MgSeqModeSet(MGSEQ_MODE_CLOSE);
    }
}

void fn_1_B458(s16 mode, s16 frame) { }

/* CLOSE: free everything and return to the previous overlay. */
void fn_1_B45C(s16 mode, s16 frame)
{
    s32 i = 0;

    OSReport(lbl_1_data_617);
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_258C->players[i]) {
            HuMemDirectFree(lbl_1_bss_258C->players[i]);
            lbl_1_bss_258C->players[i] = NULL;
        }
    }
    for (i = 0; i < 250; i++) {
        if (lbl_1_bss_258C->blocks[i]) {
            HuMemDirectFree(lbl_1_bss_258C->blocks[i]);
            lbl_1_bss_258C->blocks[i] = NULL;
        }
    }
    if (lbl_1_bss_258C->unk28) {
        HuMemDirectFree(lbl_1_bss_258C->unk28);
        lbl_1_bss_258C->unk28 = NULL;
    }
    if (lbl_1_bss_258C->water) {
        HuMemDirectFree(lbl_1_bss_258C->water);
        lbl_1_bss_258C->water = NULL;
    }
    Hu3DModelKill(lbl_1_bss_258C->hud->model);
    if (lbl_1_bss_258C->flagObj) {
        HuMemDirectFree(lbl_1_bss_258C->flagObj);
        lbl_1_bss_258C->flagObj = NULL;
    }
    if (lbl_1_bss_258C->hud) {
        HuMemDirectFree(lbl_1_bss_258C->hud);
        lbl_1_bss_258C->hud = NULL;
    }
    if (lbl_1_bss_258C->unk428) {
        HuMemDirectFree(lbl_1_bss_258C->unk428);
        lbl_1_bss_258C->unk428 = NULL;
    }
    if (lbl_1_bss_258C->hud2) {
        HuMemDirectFree(lbl_1_bss_258C->hud2);
        lbl_1_bss_258C->hud2 = NULL;
    }
    if (lbl_1_bss_258C->unk430) {
        HuMemDirectFree(lbl_1_bss_258C->unk430);
        lbl_1_bss_258C->unk430 = NULL;
    }
    if (lbl_1_bss_258C->boat) {
        HuMemDirectFree(lbl_1_bss_258C->boat);
        lbl_1_bss_258C->boat = NULL;
    }
    HuMCSessionClose();
    HuMCResponseGet();
    HuMCContextKill(lbl_1_bss_258C->micCtx[0]);
    HuMCContextKill(lbl_1_bss_258C->micCtx[1]);
    HuMCClose();
    if (lbl_1_bss_258C) {
        HuMemDirectFree(lbl_1_bss_258C);
        lbl_1_bss_258C = NULL;
    }
    omOvlReturnEx(1, 1);
}

void fn_1_45D0(void)
{
    Hu3DModelPosSet(lbl_1_bss_258C->flagObj->model, lbl_1_bss_258C->boat->pos.x, lbl_1_bss_258C->boat->pos.y,
        lbl_1_bss_258C->boat->pos.z);
    Hu3DModelAttrReset(lbl_1_bss_258C->flagObj->model, 1);
    Hu3DModelAttrReset(lbl_1_bss_258C->flagObj->model, 0x40000002);
}

void fn_1_467C(void)
{
    Hu3DModelAttrSet(lbl_1_bss_258C->flagObj->model, 1);
    Hu3DModelAttrSet(lbl_1_bss_258C->flagObj->model, 0x40000002);
}

void fn_1_565C(void)
{
    Hu3DModelAttrSet(lbl_1_bss_258C->hud2->model, 1);
    Hu3DModelAttrSet(lbl_1_bss_258C->hud2->model, 0x40000002);
    Hu3DMotionTimeSet(lbl_1_bss_258C->hud2->model, 0.0f);
    Hu3DMotionSpeedSet(lbl_1_bss_258C->hud2->model, 1.0f);
}

void fn_1_58BC(void)
{
    Hu3DModelAttrSet(lbl_1_bss_258C->unk430->model, 1);
    Hu3DModelAttrSet(lbl_1_bss_258C->unk430->model, 0x40000002);
}

void fn_1_22D4(void)
{
    if (lbl_1_bss_2588 != 0) {
        fn_1_1BA8(lbl_1_bss_2588);
    }
    lbl_1_bss_2588 = 0;
}

void fn_1_2324(void)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;

    if (boat->pos.z < 0.0f) {
        boat->pos.z = boat->pos.z - -18.75f;
    } else if (boat->pos.z >= 0.0f) {
        boat->pos.z = 0.0f;
    }
}

void fn_1_5810(void)
{
    Hu3DModelPosSet(lbl_1_bss_258C->unk430->model, lbl_1_bss_258C->boat->pos.x, lbl_1_bss_258C->boat->pos.y,
        lbl_1_bss_258C->boat->pos.z);
    Hu3DModelAttrReset(lbl_1_bss_258C->unk430->model, 1);
    Hu3DModelAttrReset(lbl_1_bss_258C->unk430->model, 0x40000002);
}

void fn_1_55B0(void)
{
    Hu3DModelPosSet(lbl_1_bss_258C->hud2->model, lbl_1_bss_258C->hud2->pos.x, lbl_1_bss_258C->hud2->pos.y,
        lbl_1_bss_258C->hud2->pos.z);
    Hu3DModelAttrReset(lbl_1_bss_258C->hud2->model, 1);
    Hu3DModelAttrReset(lbl_1_bss_258C->hud2->model, 0x40000002);
}

extern void fn_1_3ED8(void);
extern void fn_1_5458(void);
extern void fn_1_5914(void);
extern void fn_1_5E88(void);
extern void fn_1_56FC(void);

void fn_1_3EA8(void)
{
    fn_1_3ED8();
    fn_1_5458();
    fn_1_5914();
    fn_1_5E88();
    fn_1_56FC();
}

void fn_1_A820(void)
{
    HuMCSessionClose();
    HuMCResponseGet();
    HuMCContextKill(lbl_1_bss_258C->micCtx[0]);
    HuMCContextKill(lbl_1_bss_258C->micCtx[1]);
    HuMCClose();
}

void fn_1_A90C(void)
{
    HuMCSelWinCreate(-10000.0f, -10002.0f);
    HuMCSelWinItemSet(0, 4, lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo);
}

void fn_1_A870(s16 type)
{
    HuMCListenerKill();
    HuMCListenerCreate(lbl_1_bss_258C->micCtx[type], lbl_1_bss_258C->listener[type],
        lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo);
}

/* Creates the single directional light. */
void fn_1_9FF4(void)
{
    HU3D_LIGHTID light;
    Vec pos = { -2000.0f, 10000.0f, -400.0f };
    Vec dir = { -0.4f, -0.8f, -0.8f };
    GXColor color = { 0xA0, 0xA0, 0xA0, 0 };

    light = Hu3DGLightCreateV(&pos, &dir, &color);
    Hu3DGLightStaticSet(light, 1);
    Hu3DGLightInfinitytSet(light);
}

void fn_1_A794(void)
{
    HuMCInit(0);
    HuMCConfThresholdSet(100);
    lbl_1_bss_258C->micCtx[0] = HuMCContextCreate(0);
    lbl_1_bss_258C->micCtx[1] = HuMCContextCreate(0);
    lbl_1_bss_258C->listener[0] = fn_1_AABC;
    lbl_1_bss_258C->listener[1] = fn_1_A9A4;
}

/* Keeps the camera center above the boat (and at least -4550 when an exit flag is set). */
void fn_1_A6C0(void)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;

    if (boat->pos.y <= 0.0f) {
        Center.y = -150.0f + boat->pos.y;
    }
    if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
        if (Center.y <= -4550.0f) {
            Center.y = -4550.0f;
        }
    }
}

/* Mic listener, yes/no style: result 0 maps to a button-like command 0x100, else 0. Low scores give 100. */
void fn_1_AABC(MCResponse_s *res)
{
    if (res->status != 0 || res->count == 0) {
        return;
    }
    if (res->score < 3000) {
        lbl_1_bss_2588 = 100;
        return;
    }
    lbl_1_bss_2588 = 0;
    switch (res->result[0]) {
        case 0:
            lbl_1_bss_2588 = 0x100;
            break;
        default:
            lbl_1_bss_2588 = 0;
            break;
    }
    OSReport(lbl_1_data_5D1, res->word);
}

/* Mic listener, command style: result 0..3 maps to commands 1..4. Low scores give 100. */
void fn_1_A9A4(MCResponse_s *res)
{
    if (res->status != 0 || res->count == 0) {
        return;
    }
    if (res->score < 3000) {
        lbl_1_bss_2588 = 100;
        return;
    }
    lbl_1_bss_2588 = 0;
    switch (res->result[0]) {
        case 0:
            lbl_1_bss_2588 = 1;
            break;
        case 1:
            lbl_1_bss_2588 = 2;
            break;
        case 2:
            lbl_1_bss_2588 = 3;
            break;
        case 3:
            lbl_1_bss_2588 = 4;
            break;
        default:
            lbl_1_bss_2588 = 0;
            break;
    }
    OSReport(lbl_1_data_5D1, res->word);
}

void fn_1_23A8(void)
{
    M787BOAT *boat;

    boat = lbl_1_bss_258C->boat;
    Hu3DModelObjPosGet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->boatModel,
        (char *)lbl_1_data_13C[lbl_1_bss_258C->playerNo][1], &boat->hullPos);
    Hu3DModelObjPosGet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->hookModel, lbl_1_data_28C, &boat->hookPos);
    boat->pos.x = boat->hullPos.x + boat->hookPos.x;
    boat->pos.y = boat->hullPos.y + boat->hookPos.y;
    if (lbl_1_bss_258C->exitA) {
        boat->pos.y = boat->hullPos.y + boat->hookPos.y
            + lbl_1_data_88[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->charNo];
    } else {
        boat->pos.y = 30.0f + (boat->hullPos.y + boat->hookPos.y);
    }
    boat->pos.z = boat->hullPos.z + boat->hookPos.z;
    Hu3DModelPosSet(boat->model, boat->pos.x, boat->pos.y, boat->pos.z);
    Hu3DModelRotSet(boat->model, boat->rot.x, boat->rot.y, boat->rot.z);
}

/* Shows or hides the turn message window and the score box of a player. */
void fn_1_170C(u8 type, s16 playerNo)
{
    switch (type) {
        case 0:
            HuWinDispOn(lbl_1_bss_258C->winId);
            HuWinMesSet(lbl_1_bss_258C->winId, 0x2A0000);
            HuWinInsertMesSet(lbl_1_bss_258C->winId,
                lbl_1_data_28[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->charNo], 0);
            MgScoreBoxDispSet(lbl_1_bss_258C->players[playerNo]->scoreBox, 1);
            MgScoreDispOn(lbl_1_bss_258C->players[playerNo]->score);
            break;
        case 1:
            HuWinDispOff(lbl_1_bss_258C->winId);
            MgScoreBoxDispSet(lbl_1_bss_258C->players[playerNo]->scoreBox, 0);
            MgScoreDispOff(lbl_1_bss_258C->players[playerNo]->score);
            break;
        case 2:
            HuWinDispOn(lbl_1_bss_258C->winId);
            HuWinMesSet(lbl_1_bss_258C->winId, 0x2A0000);
            break;
        case 3:
            HuWinDispOff(lbl_1_bss_258C->winId);
            break;
        case 4:
            MgScoreBoxDispSet(lbl_1_bss_258C->players[playerNo]->scoreBox, 1);
            MgScoreDispOn(lbl_1_bss_258C->players[playerNo]->score);
            if (!lbl_1_bss_258C->exitB && !lbl_1_bss_258C->exitA) {
                MgScoreBoxDispSet(lbl_1_bss_258C->scoreBox, 1);
                MgScoreDispOn(lbl_1_bss_258C->score);
            }
            break;
        case 5:
            MgScoreBoxDispSet(lbl_1_bss_258C->players[playerNo]->scoreBox, 0);
            MgScoreDispOff(lbl_1_bss_258C->players[playerNo]->score);
            break;
    }
}

/* Applies a direction command (1 up, 2 down, 3 left, 4 right) to the boat. */
void fn_1_1BA8(u16 cmd)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;

    boat->prevDir.x = boat->rot.x;
    boat->prevDir.y = boat->rot.y;
    boat->prevDir.z = boat->rot.z;
    switch (cmd) {
        case 1:
            if (1.0f != boat->rot.y) {
                boat->unk6C = 0.0f;
            }
            boat->rot.x = 0.0f;
            boat->rot.y = 1.0f;
            boat->rot.z = 0.0f;
            break;
        case 2:
            if (-1.0f != boat->rot.y) {
                boat->unk6C = 0.0f;
            }
            boat->rot.x = 0.0f;
            boat->rot.y = -1.0f;
            boat->rot.z = 0.0f;
            break;
        case 3:
            if (-1.0f != boat->rot.x) {
                boat->unk6C = 0.0f;
            }
            boat->rot.x = -1.0f;
            boat->rot.y = 0.0f;
            boat->rot.z = 0.0f;
            break;
        case 4:
            if (1.0f != boat->rot.x) {
                boat->unk6C = 0.0f;
            }
            boat->rot.x = 1.0f;
            boat->rot.y = 0.0f;
            boat->rot.z = 0.0f;
            break;
    }
    boat->prevDir.x = boat->prevDir.x - boat->rot.x;
    boat->prevDir.y = boat->prevDir.y - boat->rot.y;
    boat->prevDir.z = boat->prevDir.z - boat->rot.z;
    if (boat->prevDir.x > 0.0f) {
        boat->vel.x = -0.1f;
    } else if (boat->prevDir.x < 0.0f) {
        boat->vel.x = 0.1f;
    }
    if (boat->prevDir.y > 0.0f) {
        boat->vel.y = -0.1f;
    } else if (boat->prevDir.y < 0.0f) {
        boat->vel.y = 0.1f;
    }
    boat->unk1 = 1;
    lbl_1_bss_2588 = 0;
}

/* Pad direction input for the current player (D-pad bits 0x8 up, 0x4 down, 0x1 left, 0x2 right). */
void fn_1_B9B0(void)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;

    if (HuPadBtnDown[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] & 0x8) {
        fn_1_1BA8(1);
    }
    if (HuPadBtnDown[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] & 0x4) {
        fn_1_1BA8(2);
    }
    if (HuPadBtnDown[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] & 0x1) {
        fn_1_1BA8(3);
    }
    if (HuPadBtnDown[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] & 0x2) {
        fn_1_1BA8(4);
    }
}

/* Boat collision. Returns 1 if the boat hit a side wall, the sea floor or a block (turn over). */
#pragma dont_inline off
int fn_1_7034(void)
{
    s32 i = 0;
    M787BOAT *boat = lbl_1_bss_258C->boat;
    f32 dx;
    f32 dy;
    f32 dist;

    if (boat->pos.x + boat->radius >= 500.0f || boat->pos.x - boat->radius <= -500.0f) {
        boat->firstTurn = 1;
        return 1;
    }
    if (boat->pos.y + boat->radius >= 0.0f) {
        boat->pos.y = -boat->radius;
        boat->vel.y = -0.05f;
        if (boat->pitchX < 0.0f) {
            boat->pitchX = 0.0f;
        }
    }
    if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
        if (boat->pos.y - boat->radius <= -5000.0f) {
            boat->pos.y = -5000.0f;
            boat->vel.y = 0.05f;
            if (boat->pitchX > 0.0f) {
                boat->pitchX = 0.0f;
            }
            lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->active = 1;
            return 1;
        }
    }
    for (i = 0; i < 250; i++) {
        if (lbl_1_bss_258C->blocks[i] != NULL && lbl_1_bss_258C->blocks[i]->active) {
            dx = boat->pos.x - lbl_1_bss_258C->blocks[i]->x;
            dy = boat->pos.y - lbl_1_bss_258C->blocks[i]->y;
            dist = sqrt(dx * dx + dy * dy);
            if (dist <= boat->radius + lbl_1_bss_258C->blocks[i]->radius) {
                boat->firstTurn = 1;
                return 1;
            }
        }
    }
    return 0;
}
#pragma dont_inline on

/* Starts boat motion `type` (0 = hidden idle, others play with their attr). */
void fn_1_2CD0(u8 type)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;

    if (boat != NULL) {
        Hu3DMotionSet(boat->model, boat->motion[type]);
        if (type == 0) {
            Hu3DModelAttrSet(boat->model, 0x40000001);
        } else {
            Hu3DModelAttrReset(boat->model, 0x40000001);
            Hu3DMotionAttrSet(boat->motion[type], (u16)boat->motionAttr[type][1]);
        }
        Hu3DMotionTimeSet(boat->model, 0.0f);
        Hu3DMotionSpeedSet(boat->model, 1.0f);
    }
}

/* Parallax: the two background layers follow the boat depth at 1/4 and 1/2 speed (never above 0). */
void fn_1_6918(void)
{
    M787BG *bg = lbl_1_bss_258C->bg;
    M787BOAT *boat = lbl_1_bss_258C->boat;

    bg->layer[1].pos.y = boat->pos.y / 4.0f;
    if (bg->layer[1].pos.y >= 0.0f) {
        bg->layer[1].pos.y = 0.0f;
    }
    bg->layer[2].pos.y = boat->pos.y / 2.0f;
    if (bg->layer[2].pos.y >= 0.0f) {
        bg->layer[2].pos.y = 0.0f;
    }
    Hu3DModelPosSet(bg->layer[1].model[0], bg->layer[1].pos.x, bg->layer[1].pos.y, bg->layer[1].pos.z);
    Hu3DModelPosSet(bg->layer[2].model[0], bg->layer[2].pos.x, bg->layer[2].pos.y, bg->layer[2].pos.z);
}

/* Shows the deep-sea object once the boat sinks below -3000. */
void fn_1_3C8C(void)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;
    M787FX *fx = lbl_1_bss_258C->unk28;

    if (!fx->hide && boat->pos.y < -3000.0f) {
        Hu3DModelAttrReset(fx->model, 1);
        Hu3DModelAttrReset(fx->model, 0x40000002);
        Hu3DMotionTimeSet(fx->model, 0.0f);
        Hu3DMotionSpeedSet(fx->model, 1.0f);
        fx->hide = 1;
    }
}

/* Once the hook's wait motion finishes, swap its overlay motion. */
void fn_1_377C(void)
{
    s16 id = Hu3DMotionIDGet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->hookModel);

    if (id == lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->motion[3]
        && Hu3DMotionEndCheck(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->hookModel)) {
        Hu3DMotionOverlayReset(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->hookModel);
        Hu3DMotionOverlaySet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->hookModel,
            lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->motion[0]);
    }
}

/*
 * Eases the boat tilt (leanY, pitchX) toward the pose of its current move direction. mode 0 stops at a
 * 0.5 tilt, mode 1 at 0. Returns 0 once the target pose is reached, else 1.
 */
int fn_1_1E6C(s32 mode)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;

    if (1.0f == boat->rot.y) {
        boat->pitchX -= 0.01f;
        if (mode == 0) {
            if (boat->pitchX < 0.5f) {
                boat->pitchX = 0.5f;
                return 0;
            }
        } else {
            if (boat->pitchX < 0.0f) {
                boat->pitchX = 0.0f;
                return 0;
            }
        }
    } else if (-1.0f == boat->rot.y) {
        boat->pitchX += 0.01f;
        if (mode == 0) {
            if (boat->pitchX > -0.5f) {
                boat->pitchX = -0.5f;
                return 0;
            }
        } else {
            if (boat->pitchX > 0.0f) {
                boat->pitchX = 0.0f;
                return 0;
            }
        }
    } else if (1.0f == boat->rot.x) {
        boat->leanY -= 0.01f;
        boat->pitchX -= 0.01f;
        if (mode == 0) {
            if (boat->leanY < 0.5f) {
                boat->leanY = 0.5f;
            }
            if (boat->pitchX < -0.5f) {
                boat->pitchX = -0.5f;
            }
            if (0.5f == boat->leanY && -0.5f == boat->pitchX) {
                return 0;
            }
        } else {
            if (boat->leanY < 0.0f) {
                boat->leanY = 0.0f;
            }
            if (boat->pitchX < -0.0f) {
                boat->pitchX = -0.0f;
            }
            if (0.0f == boat->leanY && -0.0f == boat->pitchX) {
                return 0;
            }
        }
    } else if (-1.0f == boat->rot.x) {
        boat->leanY += 0.01f;
        boat->pitchX -= 0.01f;
        if (mode == 0) {
            if (boat->leanY > -0.5f) {
                boat->leanY = -0.5f;
            }
            if (boat->pitchX < -0.5f) {
                boat->pitchX = -0.5f;
            }
            if (-0.5f == boat->leanY && -0.5f == boat->pitchX) {
                return 0;
            }
        } else {
            if (boat->leanY > -0.0f) {
                boat->leanY = -0.0f;
            }
            if (boat->pitchX < -0.0f) {
                boat->pitchX = -0.0f;
            }
            if (-0.0f == boat->leanY && -0.0f == boat->pitchX) {
                return 0;
            }
        }
    }
    Hu3DModelRotSet(boat->model, -45.0f * boat->pitchX, 45.0f * boat->leanY, boat->rot.z);
    return 1;
}

/* Boat-lost (flag) intro animation: steps flagObj->count through 0..7 on timed triggers. Returns 0 at the end. */
int fn_1_4294(void)
{
    M787FLAGS *fx = lbl_1_bss_258C->flagObj;
    M787BOAT *boat;

    switch (fx->count) {
        case 0:
            fx->hide = 0;
            fx->flag1 = 0;
            fx->timer = 0.0f;
            fx->flag2 = 1;
            fx->flag3 = 1;
            fn_1_467C();
            fx->count++;
            break;
        case 1:
            fx->hide = 1;
            fx->count++;
            break;
        case 2:
            if (fx->timer > 3.0f) {
                fn_1_45D0();
                fx->count++;
            }
            break;
        case 3:
            if (fx->timer > 20.0f) {
                boat = lbl_1_bss_258C->boat;
                if (boat != NULL) {
                    Hu3DMotionSet(boat->model, boat->motion[1]);
                    Hu3DModelAttrReset(boat->model, 0x40000001);
                    Hu3DMotionAttrSet(boat->motion[1], (u16)boat->motionAttr[1][1]);
                    Hu3DMotionTimeSet(boat->model, 0.0f);
                    Hu3DMotionSpeedSet(boat->model, 1.0f);
                }
                fx->count++;
            }
            break;
        case 4:
            if (fx->timer > 50.0f) {
                fx->flag1 = 1;
                fx->count++;
            }
            break;
        case 5:
            if (fn_1_1E6C(0) == 0) {
                fx->count++;
            }
            break;
        case 6:
            if (fx->timer > 150.0f) {
                fx->count++;
            }
            break;
        case 7:
            return 0;
    }
    if (fx->count > 0) {
        fx->timer += 1.0f;
    }
    return 1;
}

/* State 5: the boat's turn is ending; run the end-of-turn animation, then go to state 6. */
void fn_1_844(void)
{
    s8 done = 0;
    M787BOAT *boat = lbl_1_bss_258C->boat;

    if (!lbl_1_bss_258C->timer->stopF) {
        lbl_1_bss_258C->timer->stopF = 1;
        lbl_1_bss_258C->timer->mode = 1;
    }
    fn_1_3C8C();
    if (lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->active) {
        fn_1_5810();
        boat->vel.y = 0.05f;
        boat->pitchX += boat->vel.y;
        if (boat->pitchX > 0.0f) {
            boat->pitchX = 0.0f;
            lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->goalScore = boat->unk68;
            done = 1;
        }
        boat->firstTurn = boat->unk3 = -1;
        Hu3DModelRotSet(boat->model, -45.0 * boat->pitchX, 45.0f * boat->leanY, boat->rot.z);
    } else if (boat->firstTurn > 0) {
        lbl_1_bss_258C->hud->hide = 0;
        boat->firstTurn = fn_1_4294();
        boat->unk3 = -1;
    } else if (boat->unk3 > 0) {
        if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
            boat->unk3 = fn_1_1E6C(0);
            fn_1_2CD0(3);
            lbl_1_bss_258C->hud->hide = 0;
        } else {
            done = fn_1_1E6C(1) ^ 1;
        }
        boat->firstTurn = -1;
    }
    if ((Hu3DMotionEndCheck(boat->model) && (boat->firstTurn == 0 || boat->unk3 == 0)) || done != 0) {
        lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->goalScore = boat->unk68;
        lbl_1_bss_258C->state++;
    }
}

/* Resets the boat for a new turn: state, tilt, size, start motion and position. */
void fn_1_2DB8(void)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;
    M787BOAT *boat2;

    boat->pos.x = 0.0f;
    boat->pos.y = 0.0f;
    boat->pos.z = 0.0f;
    boat->hullPos.x = 0.0f;
    boat->hullPos.y = 0.0f;
    boat->hullPos.z = 0.0f;
    boat->hookPos.x = 0.0f;
    boat->hookPos.y = 0.0f;
    boat->hookPos.z = 0.0f;
    boat->rot.x = 0.0f;
    boat->rot.y = -1.0f;
    boat->rot.z = 0.0f;
    boat->unk6C = 12.0f;
    boat->unk1 = 2;
    boat->unk3 = 0;
    boat->firstTurn = 0;
    if (lbl_1_bss_258C->exitA) {
        boat->radius = 45.0f;
    } else {
        boat->radius = 30.0f;
    }
    boat->vel.x = 0.0f;
    boat->vel.y = 0.0f;
    boat->vel.z = 0.0f;
    boat->leanY = 0.0f;
    boat->pitchX = 0.0f;
    boat->unk4C = 0.0f;
    boat2 = lbl_1_bss_258C->boat;
    if (boat2 != NULL) {
        Hu3DMotionSet(boat2->model, boat2->motion[0]);
        Hu3DModelAttrSet(boat2->model, 0x40000001);
        Hu3DMotionTimeSet(boat2->model, 0.0f);
        Hu3DMotionSpeedSet(boat2->model, 1.0f);
    }
    Hu3DModelObjPosGet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->boatModel,
        (char *)lbl_1_data_13C[lbl_1_bss_258C->playerNo][1], &boat->hullPos);
    Hu3DModelObjPosGet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->hookModel, lbl_1_data_28C, &boat->hookPos);
    boat->pos.x = boat->hullPos.x + boat->hookPos.x;
    boat->pos.y = boat->hullPos.y + boat->hookPos.y;
    if (lbl_1_bss_258C->exitA) {
        boat->pos.y = boat->hullPos.y + boat->hookPos.y
            + lbl_1_data_88[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->charNo];
    } else {
        boat->pos.y = 30.0f + (boat->hullPos.y + boat->hookPos.y);
    }
    if (lbl_1_bss_258C->exitA) {
        boat->pos.z = -105.0f;
    } else {
        boat->pos.z = -120.0f;
    }
    Hu3DModelPosSet(boat->model, boat->pos.x, boat->pos.y, boat->pos.z);
    Hu3DModelRotSet(boat->model, boat->rot.x, boat->rot.y, boat->rot.z);
}

/* Lays the player boats out in a row and resets their hook/char motion. */
void fn_1_38E8(void)
{
    s32 i = 0;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_258C->players[i] != NULL) {
            Hu3DModelPosSet(lbl_1_bss_258C->players[i]->boatModel,
                1000.0f / (lbl_1_bss_258C->playerNum + 1) * lbl_1_bss_258C->players[i]->slot - 500.0f, 0.0f, -500.0f);
            Hu3DModelRotSet(lbl_1_bss_258C->players[i]->boatModel, 0.0f, 0.0f, 0.0f);
            Hu3DModelRotSet(lbl_1_bss_258C->players[i]->hookModel, 0.0f, 0.0f, 0.0f);
            Hu3DMotionOverlayReset(lbl_1_bss_258C->players[i]->hookModel);
            CharMotionShiftSet(lbl_1_bss_258C->players[i]->charNo, lbl_1_bss_258C->players[i]->motion[0], 0.0f, 0.0f,
                lbl_1_bss_258C->players[i]->charData->mot[0].attr);
        }
    }
}

/* Creates the spot light of the deep-sea object (stored in unk28->light) for a model. */
void fn_1_3D5C(s16 model)
{
    Vec pos = { -2000.0f, 10000.0f, -400.0f };
    Vec dir = { -0.4f, -0.8f, -0.8f };
    GXColor color = { 0x00, 0xFF, 0xFF, 0x00 };

    lbl_1_bss_258C->unk28->light = Hu3DLLightCreateV(model, &pos, &dir, &color);
    Hu3DLLightSpotSet(model, lbl_1_bss_258C->unk28->light, 45.0f, GX_SP_COS);
    Hu3DLLightStaticSet(model, lbl_1_bss_258C->unk28->light, 1);
    Hu3DLLightInfinitytSet(model, lbl_1_bss_258C->unk28->light);
    Hu3DModelAmbSet(model, 0.0f, 1.0f, 1.0f);
}

/* Clears every horizontal run of four filled cells in the block grid (rows x 10 columns). */
void fn_1_7A50(void)
{
    s32 row;
    s32 col;

    for (row = 0; row < lbl_1_bss_4; row++) {
        for (col = 0; col < 10; col++) {
            if (col >= 3 && lbl_1_bss_8[row][col - 3] == 1 && lbl_1_bss_8[row][col - 2] == 1
                && lbl_1_bss_8[row][col - 1] == 1 && lbl_1_bss_8[row][col] == 1) {
                lbl_1_bss_8[row][col] = 0;
                lbl_1_bss_258C->lineCount--;
                OSReport(lbl_1_data_384, col + 1, row + 1);
            }
        }
    }
}

/* Clears every vertical run of four filled cells in the block grid. */
void fn_1_7BA4(void)
{
    s32 row;
    s32 col;

    for (col = 0; col < 10; col++) {
        for (row = 0; row < lbl_1_bss_4; row++) {
            if (row >= 3 && lbl_1_bss_8[row - 3][col] == 1 && lbl_1_bss_8[row - 2][col] == 1
                && lbl_1_bss_8[row - 1][col] == 1 && lbl_1_bss_8[row][col] == 1) {
                lbl_1_bss_8[row][col] = 0;
                lbl_1_bss_258C->lineCount--;
                OSReport(lbl_1_data_3BC, col + 1, row + 1);
            }
        }
    }
}

/*
 * Checks the block layout is balanced between the left (cols 0..4) and right (cols 5..9) half.
 * Returns 1 if the layout is bad and must be regenerated.
 */
int fn_1_7CF8(void)
{
    s32 col;
    s32 row;
    s32 right = 0;
    s32 left = 0;
    f32 leftPct = 0.0f;
    f32 rightPct = 0.0f;

    for (col = 0; col < 10; col++) {
        for (row = 0; row < lbl_1_bss_4; row++) {
            if (lbl_1_bss_8[row][col] != 0) {
                if (col < 5) {
                    left++;
                } else if (col >= 5) {
                    right++;
                }
            }
        }
    }
    leftPct = 100.0f * (left / lbl_1_bss_258C->lineCount);
    rightPct = 100.0f * (right / lbl_1_bss_258C->lineCount);
    OSReport(lbl_1_data_3F4, left, right, lbl_1_bss_258C->lineCount);
    OSReport(lbl_1_data_43C, leftPct, rightPct);
    if (rightPct >= 40.0f && rightPct <= 60.0f) {
        return 0;
    }
    if ((f32)left / (f32)(lbl_1_bss_258C->lineCount / 10) >= 4.0f
        && (f32)left / (f32)(lbl_1_bss_258C->lineCount / 10) <= 6.0f) {
        return 0;
    }
    return 1;
}

/* Fills a random cell in each empty column of the grid band for rows band*25.. (initial block layout). */
void fn_1_8234(void)
{
    s8 found = 0;
    s32 col;
    s32 band;
    s32 i;
    s32 row;

    for (band = 1; band < 8; band++) {
        col = 0;
        while (col < 10) {
            for (i = 0; i < (band + 1) * 25; i++) {
                if (lbl_1_bss_8[band * 25 + i][col] != 0) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                row = abs(frandmod((s32)((band + 1) * 25 / 1.5f) - 11)) + 10;
                lbl_1_bss_8[row][col] = 1;
                lbl_1_bss_258C->lineCount++;
                OSReport(lbl_1_data_466, col, row);
            }
            col += 1;
            found = 0;
        }
    }
}

/* Opens up full rows (0 or 1 empty cell) in the block grid by clearing cells (the "Block Position Error 0/1" messages). */
void fn_1_7678(void)
{
    s32 count;
    s32 row;
    s32 col;
    s32 emptyCol;
    s32 emptyRow;

    emptyCol = 0;
    emptyRow = 0;
    count = 0;
    for (row = 0; row < lbl_1_bss_4; row++) {
        for (col = 0; col < 10; col++) {
            if (lbl_1_bss_8[row][col] == 0) {
                emptyCol = col;
                emptyRow = row;
                count++;
            }
        }
        if (count == 0 || count == 1) {
            switch (count) {
                case 0:
                    count = abs(frandmod(8));
                    lbl_1_bss_8[row][count] = 0;
                    lbl_1_bss_8[row][count + 1] = 0;
                    lbl_1_bss_258C->lineCount -= 2;
                    OSReport(lbl_1_data_2DC, count, row + 1);
                    break;
                case 1:
                    count = (emptyCol == 0) ? emptyCol + 1 : emptyCol - 1;
                    lbl_1_bss_8[row][count] = 0;
                    lbl_1_bss_258C->lineCount--;
                    OSReport(lbl_1_data_314, count, row + 1);
                    break;
            }
        }
        emptyCol = 0;
        emptyRow = 0;
        count = 0;
    }
}

/* Looks for an isolated gap (a lone empty cell with filled neighbours, or a hole) in each row and fills it in. */
void fn_1_7838(void)
{
    s32 gapCol = 0;
    s32 gapRow = 0;
    s32 state = 0;
    s32 row;
    s32 col;

    for (row = 0; row < lbl_1_bss_4; row++) {
        for (col = 0; col < 10; col++) {
            if (col - 1 >= 0 && col + 1 <= 9 && state >= 0) {
                if (lbl_1_bss_8[row][col - 1] == 1 && lbl_1_bss_8[row][col] == 0 && lbl_1_bss_8[row][col + 1] == 1) {
                    gapCol = col;
                    gapRow = row;
                    state++;
                    continue;
                }
                if ((lbl_1_bss_8[row][col - 1] == 0 && lbl_1_bss_8[row][col] == 0)
                    || (lbl_1_bss_8[row][col + 1] == 0 && lbl_1_bss_8[row][col] == 0)) {
                    state = -1;
                    break;
                }
            }
        }
        if (state > 0) {
            lbl_1_bss_8[row][gapCol + 1] = 0;
            lbl_1_bss_258C->lineCount--;
            OSReport(lbl_1_data_34C, gapCol + 1, row + 1);
        }
        gapCol = 0;
        gapRow = 0;
        state = 0;
    }
}

/* Makes sure every column has at least one block, and columns 4 and 5 have one in rows 10..19. */
void fn_1_8014(void)
{
    s8 found = 0;
    s32 col;
    s32 i;
    s32 row;

    col = 0;
    while (col < 10) {
        for (i = 0; i < lbl_1_bss_4; i++) {
            if (lbl_1_bss_8[i][col] != 0) {
                found = 1;
                break;
            }
        }
        if (!found) {
            row = abs(frandmod((s32)(lbl_1_bss_4 / 1.5f) - 11)) + 10;
            lbl_1_bss_8[row][col] = 1;
            lbl_1_bss_258C->lineCount++;
            OSReport(lbl_1_data_466, col, row);
        }
        col += 1;
        found = 0;
    }
    col = 4;
    while (col <= 5) {
        for (i = 10; i < 20; i++) {
            if (lbl_1_bss_8[i][col] != 0) {
                found = 1;
                break;
            }
        }
        if (!found) {
            row = abs(frandmod(10)) + 10;
            lbl_1_bss_8[row][col] = 1;
            lbl_1_bss_258C->lineCount++;
            OSReport(lbl_1_data_466, col, row);
        }
        col += 1;
        found = 0;
    }
}

/* Places block number idx (model of blocks[idx]) at grid cell (row, col) with a random rotation and shows it. */
void fn_1_993C(s32 row, s32 col, s32 idx)
{
    lbl_1_bss_258C->blocks[idx]->x = (50.0f + 100.0f * col) - 500.0f;
    lbl_1_bss_258C->blocks[idx]->y = -1.0f * (50.0f + 100.0f * row);
    lbl_1_bss_258C->blocks[idx]->z = 0.0f;
    lbl_1_bss_258C->blocks[idx]->radius = 30.0f;
    lbl_1_bss_258C->blocks[idx]->active = 1;
    lbl_1_bss_258C->blocks[idx]->rot.x = frandmod(360);
    lbl_1_bss_258C->blocks[idx]->rot.y = frandmod(360);
    lbl_1_bss_258C->blocks[idx]->rot.z = frandmod(360);
    Hu3DModelPosSet(lbl_1_bss_258C->blocks[idx]->model, lbl_1_bss_258C->blocks[idx]->x,
        lbl_1_bss_258C->blocks[idx]->y, lbl_1_bss_258C->blocks[idx]->z);
    Hu3DModelRotSet(lbl_1_bss_258C->blocks[idx]->model, lbl_1_bss_258C->blocks[idx]->rot.x,
        lbl_1_bss_258C->blocks[idx]->rot.y, lbl_1_bss_258C->blocks[idx]->rot.z);
    Hu3DModelAttrReset(lbl_1_bss_258C->blocks[idx]->model, 1);
}

/*
 * Rolls a fresh random block grid until the validators accept it (fn_1_8CC4 returns 0), then places one block
 * model per filled cell (at most 250) and hides the unused block models.
 */
void fn_1_93EC(void)
{
    s32 row = 0;
    s32 col = 0;
    s32 idx = 0;
    s32 pad = 0;
    s32 hitA;
    s32 hitB;

    for (idx = 0; idx < 250; idx++) {
        if (lbl_1_bss_258C->blocks[idx] != NULL) {
            lbl_1_bss_258C->blocks[idx]->x = 0.0f;
            lbl_1_bss_258C->blocks[idx]->y = 0.0f;
            lbl_1_bss_258C->blocks[idx]->z = 0.0f;
            lbl_1_bss_258C->blocks[idx]->radius = 0.0f;
            lbl_1_bss_258C->blocks[idx]->active = 0;
            Hu3DModelPosSet(lbl_1_bss_258C->blocks[idx]->model, lbl_1_bss_258C->blocks[idx]->x,
                lbl_1_bss_258C->blocks[idx]->y, lbl_1_bss_258C->blocks[idx]->z);
            Hu3DModelRotSet(lbl_1_bss_258C->blocks[idx]->model, 0.0f, 0.0f, 0.0f);
            Hu3DModelAttrSet(lbl_1_bss_258C->blocks[idx]->model, 1);
        }
    }
    do {
        lbl_1_bss_258C->lineCount = 0;
        for (row = 0; row < lbl_1_bss_4 - 5; row++) {
            for (col = 0; col < 10; col++) {
                if (!lbl_1_bss_258C->exitB && !lbl_1_bss_258C->exitA) {
                    lbl_1_bss_8[row][col] = abs(frandmod(lbl_1_data_180[0]));
                    if ((u32)lbl_1_bss_8[row][col] >= lbl_1_data_180[row / 10 + 1]) {
                        hitA = 1;
                    } else {
                        hitA = 0;
                    }
                    lbl_1_bss_8[row][col] = hitA;
                } else {
                    lbl_1_bss_8[row][col] = abs(frandmod(lbl_1_data_1E4[0]));
                    if ((u32)lbl_1_bss_8[row][col] >= lbl_1_data_1E4[row / 10 + 1]) {
                        hitB = 1;
                    } else {
                        hitB = 0;
                    }
                    lbl_1_bss_8[row][col] = hitB;
                }
                if (lbl_1_bss_8[row][col] != 0) {
                    lbl_1_bss_258C->lineCount++;
                }
            }
        }
    } while (fn_1_8CC4() != 0);
    OSReport(lbl_1_data_58E, lbl_1_bss_258C->lineCount);
    row = 0;
    idx = 0;
    for (; row < lbl_1_bss_4; row++) {
        for (col = 0; col < 10; col++) {
            if (idx >= 250) {
                break;
            }
            if (lbl_1_bss_8[row][col] != 0) {
                fn_1_993C(row, col, idx);
                idx++;
            }
        }
    }
    row = idx;
    for (; row < 250; row++) {
        if (lbl_1_bss_258C->blocks[row] != NULL) {
            lbl_1_bss_258C->blocks[row]->active = 0;
            Hu3DModelAttrSet(lbl_1_bss_258C->blocks[row]->model, 1);
        }
    }
}

/* Creates the block models (250, the first read from data, the rest linked copies) and the first block grid. */
void fn_1_74D4(void)
{
    s32 i = 0;
    s16 model;

    if (!lbl_1_bss_258C->exitB && !lbl_1_bss_258C->exitA) {
        lbl_1_bss_4 = 240;
    } else {
        lbl_1_bss_4 = 50;
    }
    for (i = 0; i < 250; i++) {
        lbl_1_bss_258C->blocks[i] = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787BLOCK), HU_MEMNUM_OVL);
        memset(lbl_1_bss_258C->blocks[i], 0, sizeof(M787BLOCK));
        if (i == 0) {
            model = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_104, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_258C->blocks[i]->model = model;
            Hu3DModelLayerSet(lbl_1_bss_258C->blocks[i]->model, 0);
        } else {
            lbl_1_bss_258C->blocks[i]->model = Hu3DModelLink(model);
            Hu3DModelLayerSet(lbl_1_bss_258C->blocks[i]->model, 0);
        }
    }
    fn_1_93EC();
}

/* Creates the message window and (in normal mode) the turn score box and score counter, all hidden. */
void fn_1_147C(void)
{
    HuVec2f size;

    HuWinMesMaxSizeGet(HuWinMesMaxNumGet(0x2A0000), &size, 0x2A0000);
    lbl_1_bss_258C->winId = HuWinCreate(-10000.0f, -10000.0f, size.x, size.y, 0);
    HuWinDispOff(lbl_1_bss_258C->winId);
    if (!lbl_1_bss_258C->exitB && !lbl_1_bss_258C->exitA) {
        lbl_1_bss_258C->scoreBox = MgScoreBoxCreate(114, 48);
        MgScoreBoxCharColorSet(lbl_1_bss_258C->scoreBox, lbl_1_bss_258C->playerNo);
        MgScoreBoxTPLvlSet(lbl_1_bss_258C->scoreBox, 1.0f);
        MgScoreBoxDispSet(lbl_1_bss_258C->scoreBox, 0);
        MgScoreBoxPosSet(lbl_1_bss_258C->scoreBox, 81.0f, 61.0f);
        lbl_1_bss_258C->score = MgScoreCreate(0xBA001C, 0xBA0021, 0);
        MgScoreDigitNumSet(lbl_1_bss_258C->score, 4);
        MgScoreValueSet(lbl_1_bss_258C->score, lbl_1_bss_258C->scoreVal);
        MgScoreSpeedSet(lbl_1_bss_258C->score, 1);
        MgScoreTPLvlSet(lbl_1_bss_258C->score, 1.0f);
        MgScoreColorSet(lbl_1_bss_258C->score, 255, 255, 255);
        MgScoreDispOff(lbl_1_bss_258C->score);
        MgScorePosSet(lbl_1_bss_258C->score, 46.0f, 61.0f);
        MgScorePriSet(lbl_1_bss_258C->score, 10);
    }
}

/* Moves each player's score box and score counter to the 2D position of the player's slot on the boat row. */
void fn_1_19F4(void)
{
    s32 i = 0;
    Vec pos;
    Vec screen;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_258C->players[i] != NULL) {
            pos.x = 1000.0f / (lbl_1_bss_258C->playerNum + 1) * lbl_1_bss_258C->players[i]->slot - 500.0f;
            pos.y = 0.0f;
            pos.z = -500.0f;
            Hu3D3Dto2D(&pos, 1, &screen);
            MgScoreBoxPosSet(lbl_1_bss_258C->players[i]->scoreBox, screen.x, screen.y - 240.0f);
            MgScorePosSet(lbl_1_bss_258C->players[i]->score, screen.x - 38.0f, screen.y - 240.0f);
        }
    }
}

/* Ensures the edge columns (0 and 9) hold at most one block: if both are filled, clear and re-place one. */
void fn_1_8394(void)
{
    s32 col;
    s32 row;
    s32 i;
    s32 k;
    s32 newRow;
    s32 count = 0;

    for (col = 0; col < 10; col++) {
        for (row = 0; row < lbl_1_bss_4 && (col == 0 || col == 9); row++) {
            if (lbl_1_bss_8[row][col] != 0) {
                count++;
            }
            if (count > 1) {
                for (i = 0; i < lbl_1_bss_4; i++) {
                    lbl_1_bss_8[i][col] = 0;
                }
                for (k = 0; k < 1; k++) {
                    newRow = abs(frandmod(lbl_1_bss_4 - 16) + 10);
                    OSReport(lbl_1_data_4A8, col, newRow);
                    if (lbl_1_bss_8[newRow][row] == 0) {
                        lbl_1_bss_8[newRow][col] = 1;
                        lbl_1_bss_258C->lineCount++;
                    }
                }
                break;
            }
        }
    }
}

typedef struct M787PathPos_s {
    /* 0x00 */ s32 col;
    /* 0x04 */ s32 row;
} M787PATHPOS;

/*
 * Walks the block grid in bands of 10 rows to check there is a path through it (a wall follower
 * with two backtrack stacks). Returns 1 if the walk gets stuck (bad layout), else 0.
 */
int fn_1_8710(void)
{
    s32 nA = 0;
    s32 nB = 0;
    s32 base;
    s32 row;
    s32 col;
    M787PATHPOS stackA[100];
    M787PATHPOS stackB[100];
    s32 i;

    for (base = 10; base < lbl_1_bss_4; base += 10) {
        for (i = 0; i < 10; i++) {
            if (lbl_1_bss_8[base][i] == 0) {
                break;
            }
        }
        row = base;
        col = i;
        while (1) {
            if (row > base + 11) {
                break;
            }
            if (row + 1 >= lbl_1_bss_4) {
                continue;
            }
            if (lbl_1_bss_8[row + 1][col] == 0 && (lbl_1_bss_8[row][col + 1] == 1 || col + 1 <= 10)
                && (lbl_1_bss_8[row][col - 1] == 1 || col - 1 >= 0) && row <= base + 11) {
                row++;
                continue;
            }
            if (col - 1 >= 0 && lbl_1_bss_8[row][col - 1] == 0 && lbl_1_bss_8[row + 1][col] == 1
                && lbl_1_bss_8[row][col + 1] == 1) {
                col--;
                continue;
            }
            if (col + 1 <= 10 && lbl_1_bss_8[row][col + 1] == 0 && lbl_1_bss_8[row + 1][col] == 1
                && lbl_1_bss_8[row][col - 1] == 1) {
                col++;
                continue;
            }
            if (col - 1 >= 0 && col + 1 <= 10 && lbl_1_bss_8[row][col - 1] == 0 && lbl_1_bss_8[row + 1][col] == 1
                && lbl_1_bss_8[row][col + 1] == 0) {
                stackA[nA].col = col;
                stackA[nA].row = row;
                nA++;
                col--;
                continue;
            }
            if (col - 1 >= 0 && lbl_1_bss_8[row][col - 1] == 0 && lbl_1_bss_8[row + 1][col] == 0
                && lbl_1_bss_8[row][col + 1] == 1) {
                stackB[nB].col = col;
                stackB[nB].row = row;
                nB++;
                row++;
                continue;
            }
            if (col + 1 <= 10 && lbl_1_bss_8[row][col + 1] == 0 && lbl_1_bss_8[row + 1][col] == 0
                && lbl_1_bss_8[row][col - 1] == 1) {
                stackA[nA].col = col;
                stackA[nA].row = row;
                row++;
                continue;
            }
            if (lbl_1_bss_8[row + 1][col] == 1 && lbl_1_bss_8[row][col + 1] == 1 && lbl_1_bss_8[row][col - 1] == 1) {
                if (nB != 0) {
                    col = stackB[nB].col;
                    row = stackB[nB].row;
                    nB--;
                } else if (nA != 0) {
                    col = stackA[nA].col;
                    row = stackA[nA].row;
                    nA--;
                    col++;
                } else {
                    OSReport(lbl_1_data_51E, col + 1, row + 1);
                    return 1;
                }
            }
        }
        OSReport(lbl_1_data_55B, base + 10);
        memset(stackA, 0, sizeof(stackA));
        memset(stackB, 0, sizeof(stackB));
        nA = 0;
        nB = 0;
    }
    return 0;
}

/* Material hook of the water model: draws the screen copy warped by the bump map, tinted by the reflection. */
void fn_1_6B70(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    Mtx modelMatrix;
    Mtx textureMatrix;
    Mtx projectionTextureMatrix;
    Mtx inverseCameraMatrix;
    GXColor color;
    HU3D_CAMERA *camera = &Hu3DCamera[Hu3DCameraNo];

    color = lbl_1_rodata_160;
    Hu3DFbCopyExec(0, 0, 640, 480, GX_TF_RGB565, 0, lbl_1_bss_258C->water->texBuf);
    GXPixModeSync();
    Hu3DTexLoad(lbl_1_bss_258C->water->texBuf, 640, 480, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, 1, GX_TEXMAP0);
    HuSprTexLoad(lbl_1_bss_258C->water->bumpAnim, 0, GX_TEXMAP1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    HuSprTexLoad(lbl_1_bss_258C->water->reflAnim, 0, GX_TEXMAP2, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    C_MTXLightPerspective(projectionTextureMatrix, camera->fov, camera->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXInverse(Hu3DCameraMtx, inverseCameraMatrix);
    PSMTXConcat(inverseCameraMatrix, drawObj->matrix, modelMatrix);
    PSMTXConcat(projectionTextureMatrix, Hu3DCameraMtx, textureMatrix);
    PSMTXConcat(textureMatrix, modelMatrix, textureMatrix);
    GXLoadTexMtxImm(textureMatrix, GX_TEXMTX0, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD2, GX_TEXMAP2, GX_COLOR0);
    GXSetTevColor(GX_TEVREG0, color);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C0, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    PSMTXIdentity(textureMatrix);
    mtxTransCat(textureMatrix, lbl_1_bss_258C->water->scrollX, lbl_1_bss_258C->water->scrollY, 0.0f);
    lbl_1_bss_258C->water->scrollX += 0.0005f;
    lbl_1_bss_258C->water->scrollY += 0.0005f;
    mtxScaleCat(textureMatrix, 0.5f, 0.5f, 0.5f);
    GXLoadTexMtxImm(textureMatrix, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetIndTexMtx(GX_ITM_0, lbl_1_data_274, -1);
    GXSetNumIndStages(1);
    GXSetNumTexGens(3);
    GXSetNumTevStages(2);
    GXSetNumChans(0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
}

/* Creates the water surface effect model, its screen copy buffer and textures. */
void fn_1_6A14(void)
{
    lbl_1_bss_258C->water = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787WATER), HU_MEMNUM_OVL);
    memset(lbl_1_bss_258C->water, 0, sizeof(M787WATER));
    lbl_1_bss_258C->water->model = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_178[0], HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(lbl_1_bss_258C->water->model, 7);
    Hu3DModelMatHookSet(lbl_1_bss_258C->water->model, fn_1_6B70);
    lbl_1_bss_258C->water->texBuf
        = HuMemDirectMallocNum(HEAP_DATA, GXGetTexBufferSize(640, 480, GX_TF_RGB565, 0, 0), HU_MEMNUM_OVL);
    lbl_1_bss_258C->water->bumpAnim = HuSprAnimRead(HuDataSelHeapReadNum(0x2B000A, HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_258C->water->reflAnim = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_178[1], HU_MEMNUM_OVL, HEAP_DATA));
}

/* Creates the background: parallax layers, the sea models and the decoration models. */
void fn_1_6340(void)
{
    s32 i = 0;
    M787BG *bg;
    HU3D_MODELID decoModel;
    HU3D_MODELID seaModel;

    bg = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787BG), HU_MEMNUM_OVL);
    lbl_1_bss_258C->bg = bg;
    memset(lbl_1_bss_258C->bg, 0, sizeof(M787BG));
    for (i = 0; i < 7; i++) {
        bg->layer[0].model[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_DC[i], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelAttrSet(bg->layer[0].model[i], 0x40000001);
        Hu3DModelCameraSet(bg->layer[0].model[i], 1);
    }
    Hu3DModelLayerSet(bg->layer[0].model[0], 2);
    Hu3DModelLayerSet(bg->layer[0].model[1], 3);
    Hu3DModelLayerSet(bg->layer[0].model[2], 3);
    Hu3DModelLayerSet(bg->layer[0].model[3], 4);
    Hu3DModelLayerSet(bg->layer[0].model[4], 4);
    Hu3DModelLayerSet(bg->layer[0].model[5], 4);
    Hu3DModelLayerSet(bg->layer[0].model[6], 4);
    for (i = 0; i < 2; i++) {
        bg->layer[1].model[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_F8[i], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelAttrSet(bg->layer[1].model[i], 0x40000001);
        Hu3DModelLayerSet(bg->layer[1].model[i], 0);
        Hu3DModelCameraSet(bg->layer[1].model[i], 1);
    }
    for (i = 0; i < 1; i++) {
        bg->layer[2].model[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_100[i], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelAttrSet(bg->layer[2].model[i], 0x40000001);
        Hu3DModelLayerSet(bg->layer[2].model[i], 0);
        Hu3DModelCameraSet(bg->layer[2].model[i], 1);
    }
    if (!lbl_1_bss_258C->exitB && !lbl_1_bss_258C->exitA) {
        bg->deco[1] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_16C[1], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelCameraSet(bg->deco[1], 1);
        Hu3DModelLayerSet(bg->deco[1], 1);
    } else {
        bg->deco[1] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_16C[0], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelCameraSet(bg->deco[1], 1);
        Hu3DModelLayerSet(bg->deco[1], 1);
    }
    if (!lbl_1_bss_258C->exitB && !lbl_1_bss_258C->exitA) {
        for (i = 0; i < 30; i++) {
            if (i == 0) {
                seaModel = Hu3DModelCreate(HuDataSelHeapReadNum(0xA50026, HU_MEMNUM_OVL, HEAP_DATA));
                bg->seaLink[0] = seaModel;
                Hu3DModelPosSet(bg->seaLink[0], 0.0f, -21000.0f, 0.0f);
            } else {
                bg->seaLink[i] = Hu3DModelLink(seaModel);
                Hu3DModelLayerSet(bg->seaLink[i], 2);
                Hu3DModelPosSet(bg->seaLink[i], 0.0f, -21000.0f - (f32)(i * 500), 0.0f);
            }
        }
    }
    bg->deco[0] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_168[0], HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(bg->deco[0], 1);
    Hu3DModelLayerSet(bg->deco[0], 4);
    decoModel = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_174[0], HU_MEMNUM_OVL, HEAP_DATA));
    bg->deco[2] = decoModel;
    Hu3DModelPosSet(bg->deco[2], 0.0f, -1000.0f, 0.0f);
    Hu3DModelCameraSet(bg->deco[2], 1);
    Hu3DModelLayerSet(bg->deco[2], 4);
    Hu3DModelAttrSet(bg->deco[2], 0x40000001);
    for (i = 0; i < 22; i++) {
        if (bg->deco[i + 2] == 0) {
            bg->deco[i + 2] = Hu3DModelLink(decoModel);
            Hu3DModelPosSet(bg->deco[i + 2], 0.0f, -1000.0f * (f32)i - 2000.0f, 0.0f);
            Hu3DModelCameraSet(bg->deco[i + 2], 1);
            Hu3DModelAttrSet(bg->deco[i + 2], 0x40000001);
            Hu3DModelLayerSet(bg->deco[i + 2], 4);
        }
    }
    fn_1_6A14();
}

/* Creates the work of player `playerNo`: boat and character models, motions, score box and score. */
M787PLAYER *fn_1_3300(s16 playerNo)
{
    M787PLAYER *player;
    s32 i = 0;

    player = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787PLAYER), HU_MEMNUM_OVL);
    memset(player, 0, sizeof(M787PLAYER));
    player->slot = lbl_1_bss_258C->playerNum;
    player->charNo = GwPlayerConf[playerNo].charNo;
    player->hookModel = CharModelCreate(player->charNo, 4);
    player->boatModel
        = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_13C[player->slot - 1][0], HU_MEMNUM_OVL, HEAP_DATA));
    player->padNo = GwPlayerConf[playerNo].padNo;
    Hu3DModelLayerSet(player->hookModel, 0);
    Hu3DModelAttrSet(player->boatModel, 0x40000001);
    Hu3DModelPosSet(player->boatModel, 0.0f, 0.0f, -150.0f);
    Hu3DModelHookSet(player->boatModel, (char *)lbl_1_data_13C[player->slot - 1][1], player->hookModel);
    Hu3DModelAttrReset(player->boatModel, 1);
    player->charData = &lbl_1_data_1FC;
    player->charData->mot[3].dataNum = lbl_1_data_58[player->charNo];
    for (i = 0; i < 6; i++) {
        player->motion[i] = CharMotionCreate(player->charNo, player->charData->mot[i].dataNum);
    }
    CharMotionShiftSet(player->charNo, player->motion[0], 0.0f, 0.0f, player->charData->mot[0].attr);
    player->scoreBox = MgScoreBoxCreate(0x72, 0x30);
    MgScoreBoxCharColorSet(player->scoreBox, playerNo);
    MgScoreBoxTPLvlSet(player->scoreBox, 1.0f);
    MgScoreBoxDispSet(player->scoreBox, 0);
    MgScoreBoxPosSet(player->scoreBox, 499.0f, 61.0f);
    player->score = MgScoreCreate(0xBA001C, 0xBA0021, 0);
    MgScoreDigitNumSet(player->score, 4);
    MgScoreValueIntSet(player->score, 0);
    MgScoreSpeedSet(player->score, 1);
    MgScoreTPLvlSet(player->score, 1.0f);
    MgScoreColorSet(player->score, 255, 255, 255);
    MgScoreDispOff(player->score);
    MgScorePosSet(player->score, 462.0f, 61.0f);
    MgScorePriSet(player->score, 10);
    return player;
}

/* Creates a work for each connected player and picks the first one as the current player. */
void fn_1_35F4(void)
{
    s32 i = 0;

    for (i = 0; i < 4; i++) {
        if (!omPadDisableChk(GwPlayerConf[i].padNo)) {
            lbl_1_bss_258C->playerNum++;
            lbl_1_bss_258C->players[i] = fn_1_3300(i);
        } else {
            lbl_1_bss_258C->players[i] = NULL;
        }
    }
    fn_1_38E8();
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_258C->players[i] != NULL) {
            lbl_1_bss_258C->playerNo = i;
            Hu3DModelPosSet(lbl_1_bss_258C->players[i]->boatModel, 0.0f, 0.0f, -150.0f);
            Hu3DMotionOverlaySet(lbl_1_bss_258C->players[i]->hookModel, lbl_1_bss_258C->players[i]->motion[2]);
            break;
        }
    }
}

/* Creates the boat work (model and motions; the model differs when exitA is set), then resets it. */
void fn_1_319C(void)
{
    M787PLAYER *player0 = lbl_1_bss_258C->players[0];
    M787BOAT *boat;
    s32 i;

    boat = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787BOAT), HU_MEMNUM_OVL);
    memset(boat, 0, sizeof(M787BOAT));
    if (lbl_1_bss_258C->exitA) {
        boat->model = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_15C[2], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelLayerSet(boat->model, 4);
        boat->motionAttr = lbl_1_data_24C;
    } else {
        boat->model = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_15C[0], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelLayerSet(boat->model, 4);
        boat->motionAttr = lbl_1_data_22C;
    }
    for (i = 0; i < 4; i++) {
        if (boat->motionAttr[i][0] != -1) {
            boat->motion[i]
                = Hu3DJointMotion(boat->model, HuDataSelHeapReadNum(boat->motionAttr[i][0], HU_MEMNUM_OVL, HEAP_DATA));
        }
    }
    lbl_1_bss_258C->boat = boat;
    fn_1_2DB8();
}

/* Creates the deep-sea object (work->unk28): a model that shows up when the boat sinks deep. */
void fn_1_3B3C(void)
{
    M787FX *fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787FX), HU_MEMNUM_OVL);

    lbl_1_bss_258C->unk28 = fx;
    memset(fx, 0, sizeof(M787FX));
    fx->model = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_15C[1], HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(fx->model, 0);
    fx->pos.x = 0.0f;
    fx->pos.y = 0.0f;
    fx->pos.z = 0.0f;
    fx->rotY = 0.0f;
    fx->timer = 0.0f;
    fx->rotZ = 0.0f;
    Hu3DModelPosSet(fx->model, fx->pos.x, fx->pos.y, fx->pos.z);
    Hu3DModelRotSet(fx->model, fx->timer, fx->rotY, fx->rotZ);
    Hu3DModelAttrSet(fx->model, 1);
    Hu3DModelAttrSet(fx->model, 0x40000002);
    Hu3DMotionTimeSet(fx->model, 0.0f);
    Hu3DMotionSpeedSet(fx->model, 1.0f);
}

/* Creates the second HUD model (work->hud2), scaled up when exitA is set. */
void fn_1_5458(void)
{
    M787FX *fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787FX), HU_MEMNUM_OVL);

    memset(fx, 0, sizeof(M787FX));
    fx->model = Hu3DModelCreate(HuDataSelHeapReadNum(0xA5002D, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(fx->model, 5);
    if (lbl_1_bss_258C->exitA) {
        Hu3DModelScaleSet(fx->model, 2.25f, 1.0f, 2.25f);
    } else {
        Hu3DModelScaleSet(fx->model, 1.5f, 1.0f, 1.5f);
    }
    Hu3DModelAttrSet(fx->model, 1);
    Hu3DModelAttrSet(fx->model, 0x40000002);
    fx->pos.x = 0.0f;
    fx->pos.y = 0.0f;
    fx->pos.z = 20.0f;
    Hu3DModelPosSet(fx->model, fx->pos.x, fx->pos.y, fx->pos.z);
    lbl_1_bss_258C->hud2 = fx;
}

/* Creates the first HUD particle effect (work->hud); fn_1_5A98 animates it. */
void fn_1_5914(void)
{
    M787FX *fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787FX), HU_MEMNUM_OVL);

    memset(fx, 0, sizeof(M787FX));
    fx->anim = HuSprAnimRead(HuDataRead(0xA50030));
    fx->model = Hu3DParticleCreate(fx->anim, 5);
    Hu3DModelPosSet(fx->model, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(fx->model, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(fx->model, 5);
    Hu3DParticleColSet(fx->model, 255, 255, 255);
    Hu3DParticleTPLvlSet(fx->model, 1.0f);
    if (lbl_1_bss_258C->exitA) {
        Hu3DParticleScaleSet(fx->model, 30.0f);
    } else {
        Hu3DParticleScaleSet(fx->model, 20.0f);
    }
    Hu3DParticleAttrSet(fx->model, 1);
    Hu3DModelCameraSet(fx->model, 1);
    Hu3DParticleBlendModeSet(fx->model, 1);
    Hu3DParticleHookSet(fx->model, fn_1_5A98);
    lbl_1_bss_258C->hud = fx;
}

/* Creates the second particle effect (work->unk428); fn_1_5FD8 animates it. */
void fn_1_5E88(void)
{
    M787FX *fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787FX), HU_MEMNUM_OVL);

    memset(fx, 0, sizeof(M787FX));
    fx->anim = HuSprAnimRead(HuDataRead(0xA50031));
    fx->model = Hu3DParticleCreate(fx->anim, 300);
    Hu3DModelPosSet(fx->model, 0.0f, -22000.0f, 0.0f);
    Hu3DModelScaleSet(fx->model, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(fx->model, 5);
    Hu3DParticleColSet(fx->model, 0, 0, 0);
    Hu3DParticleTPLvlSet(fx->model, 1.0f);
    Hu3DParticleScaleSet(fx->model, 40.0f);
    Hu3DParticleAttrSet(fx->model, 1);
    Hu3DModelCameraSet(fx->model, 1);
    Hu3DParticleBlendModeSet(fx->model, 1);
    Hu3DParticleHookSet(fx->model, fn_1_5FD8);
    lbl_1_bss_258C->unk428 = fx;
}

/* Creates the third model effect (work->unk430), scaled up when exitA is set. */
void fn_1_56FC(void)
{
    M787FX *fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787FX), HU_MEMNUM_OVL);

    memset(fx, 0, sizeof(M787FX));
    fx->model = Hu3DModelCreate(HuDataSelHeapReadNum(0xA5002F, HU_MEMNUM_OVL, HEAP_DATA));
    if (lbl_1_bss_258C->exitA) {
        Hu3DModelScaleSet(fx->model, 1.5f, 1.5f, 1.5f);
    } else {
        Hu3DModelScaleSet(fx->model, 1.0f, 1.0f, 1.0f);
    }
    Hu3DModelLayerSet(fx->model, 5);
    Hu3DModelAttrSet(fx->model, 1);
    Hu3DModelAttrSet(fx->model, 0x40000002);
    lbl_1_bss_258C->unk430 = fx;
}

/* Creates the flag effect (work->flagObj): the flag model and two particle effects (fn_1_46D4, fn_1_4D60). */
void fn_1_3ED8(void)
{
    M787FLAGS *fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M787FLAGS), HU_MEMNUM_OVL);

    memset(fx, 0, sizeof(M787FLAGS));
    fx->model = Hu3DModelCreate(HuDataSelHeapReadNum(0xA5002E, HU_MEMNUM_OVL, HEAP_DATA));
    if (lbl_1_bss_258C->exitA) {
        Hu3DModelScaleSet(fx->model, 1.5f, 1.5f, 1.5f);
    } else {
        Hu3DModelScaleSet(fx->model, 1.0f, 1.0f, 1.0f);
    }
    Hu3DModelLayerSet(fx->model, 5);
    Hu3DModelPosSet(fx->model, 0.0f, 0.0f, 0.0f);
    Hu3DModelTPLvlSet(fx->model, 1.0f);
    Hu3DMotionSpeedSet(fx->model, 0.3f);
    Hu3DModelAttrSet(fx->model, 1);
    Hu3DModelAttrSet(fx->model, 0x40000001);
    if (!lbl_1_bss_258C->exitA) {
        fx->animA = HuSprAnimRead(HuDataRead(0xA50032));
    } else {
        fx->animA = HuSprAnimRead(HuDataRead(0xA50033));
    }
    fx->partA = Hu3DParticleCreate(fx->animA, 10);
    Hu3DModelPosSet(fx->partA, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(fx->partA, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(fx->partA, 5);
    Hu3DParticleColSet(fx->partA, 255, 255, 255);
    Hu3DParticleTPLvlSet(fx->partA, 0.0f);
    if (lbl_1_bss_258C->exitA) {
        Hu3DParticleScaleSet(fx->partA, 40.0f);
    } else {
        Hu3DParticleScaleSet(fx->partA, 20.0f);
    }
    Hu3DParticleAttrSet(fx->partA, 1);
    Hu3DModelCameraSet(fx->partA, 1);
    Hu3DParticleHookSet(fx->partA, fn_1_46D4);
    fx->animB = HuSprAnimRead(HuDataRead(0xA50030));
    fx->partB = Hu3DParticleCreate(fx->animB, 400);
    Hu3DModelPosSet(fx->partB, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(fx->partB, 5);
    Hu3DParticleColSet(fx->partB, 255, 255, 255);
    Hu3DParticleTPLvlSet(fx->partB, 1.0f);
    if (lbl_1_bss_258C->exitA) {
        Hu3DParticleScaleSet(fx->partB, 40.0f);
    } else {
        Hu3DParticleScaleSet(fx->partB, 20.0f);
    }
    Hu3DParticleAttrSet(fx->partB, 1);
    Hu3DModelCameraSet(fx->partB, 1);
    Hu3DParticleBlendModeSet(fx->partB, 1);
    Hu3DParticleHookSet(fx->partB, fn_1_4D60);
    lbl_1_bss_258C->flagObj = fx;
}

/* Particle hook of the HUD effect (work->hud): bubbles spawn at the boat and drift up while it is visible. */
void fn_1_5A98(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data;
    s32 i = 0;
    f32 scaleStep;
    f32 angle;
    f32 speed;

    if (particleP->count == 0) {
        data = particleP->data;
        for (i = 0; i < particleP->maxCnt;) {
            data->time = 0;
            data->scale = 0.0f;
            i++;
            data++;
        }
    }
    data = particleP->data;
    if (lbl_1_bss_258C->exitA) {
        scaleStep = -0.125f;
    } else {
        scaleStep = -1.0f / 12.0f;
    }
    for (i = 0; i < particleP->maxCnt;) {
        switch (data->time) {
            case 0:
                data->scale = 0.0f;
                data->vel.x = 0.0f;
                data->vel.y = 0.0f;
                data->vel.z = 0.0f;
                data->color.r = 255;
                data->color.g = 255;
                data->color.b = 255;
                data->pos.x = lbl_1_bss_258C->boat->pos.x;
                data->pos.y = lbl_1_bss_258C->boat->pos.y;
                data->pos.z = lbl_1_bss_258C->boat->pos.z;
                if (abs(frandmod(400)) >= 395) {
                    if (lbl_1_bss_258C->hud->hide) {
                        data->time = 1;
                    }
                }
                break;
            case 1:
                data->vel.y = 5.0f;
                if (lbl_1_bss_258C->exitA) {
                    data->scale = 30.0f * frandmod(2);
                } else {
                    data->scale = 20.0f * frandmod(2);
                }
                data->time = 2;
                break;
            case 2:
                data->scale += scaleStep;
                speed = frandmod(3);
                angle = frandmod(360);
                data->vel.x = speed * sin(3.141592653589793 * angle / 180.0);
                PSVECAdd(&data->vel, &data->pos, &data->pos);
                data->vel.x *= 0.999f;
                if (data->scale <= 0.0f) {
                    data->time = 3;
                }
                break;
            case 3:
                data->time = 0;
                break;
        }
        if (data->pos.y >= 0.0f) {
            data->pos.z = -3000.0f;
        }
        i++;
        data++;
    }
}

/* Particle hook of the deep-sea effect (work->unk428): dark bubbles that fall and fade in. */
void fn_1_5FD8(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data;
    s32 i = 0;
    f32 scaleStep;
    f32 colorStep;

    if (particleP->count == 0) {
        data = particleP->data;
        for (i = 0; i < particleP->maxCnt;) {
            data->time = 0;
            data->scale = 0.0f;
            i++;
            data++;
        }
    }
    data = particleP->data;
    scaleStep = -1.0f / 24.0f;
    colorStep = 17.0f / 3.0f;
    for (i = 0; i < particleP->maxCnt;) {
        switch (data->time) {
            case 0:
                data->scale = 0.0f;
                data->vel.x = 0.0f;
                data->vel.y = 0.0f;
                data->vel.z = 0.0f;
                data->color.r = 0;
                data->color.g = 0;
                data->color.b = 0;
                data->pos.x = frandmod(1000) - 500.0f;
                data->pos.y = frandmod(6000) - 500.0f;
                data->pos.z = 0.0f;
                if (abs(frandmod(400)) >= 395) {
                    data->time = 1;
                }
                break;
            case 1:
                data->vel.y = -1.25f;
                data->scale = 20.0f * frandmod(2);
                data->time = 2;
                break;
            case 2:
                data->scale += scaleStep;
                PSVECAdd(&data->vel, &data->pos, &data->pos);
                if (data->color.r < 0xF0) {
                    data->color.r = data->color.r + colorStep;
                    data->color.g = data->color.g + colorStep;
                    data->color.b = data->color.b + colorStep;
                }
                if (data->scale <= 0.0f) {
                    data->time = 3;
                }
                break;
            case 3:
                data->time = 0;
                break;
        }
        i++;
        data++;
    }
}

/*
 * Clears and then re-rolls the block cells of rows (row - span)..row (clamped to rows 10..bss_4 - 5), keeping
 * lineCount in step. The roll threshold table depends on the band (row / 10) and on exitA/exitB.
 */
void fn_1_9CA8(s32 row, s32 col, s32 span)
{
    s32 start;
    s32 c;
    s32 end;
    s32 hitA;
    s32 hitB;

    start = row - span;
    end = row;
    if (row - span < 10) {
        start = 10;
    }
    if (end >= lbl_1_bss_4 - 5) {
        end = lbl_1_bss_4 - 5;
    }
    OSReport(lbl_1_data_5B3);
    for (; start <= end; start++) {
        for (c = 0; c < 10; c++) {
            if (lbl_1_bss_8[start][c] != 0) {
                lbl_1_bss_258C->lineCount--;
                lbl_1_bss_8[start][c] = 0;
                OSReport(lbl_1_data_5BC, start, c);
            }
        }
    }
    start = row - span;
    if (row - span < 10) {
        start = 10;
    }
    OSReport(lbl_1_data_5C7);
    for (; start <= end; start++) {
        for (c = 0; c < 10; c++) {
            if (!lbl_1_bss_258C->exitB && !lbl_1_bss_258C->exitA) {
                lbl_1_bss_8[start][c] = abs(frandmod(lbl_1_data_180[0]));
                if ((u32)lbl_1_bss_8[start][c] >= lbl_1_data_180[start / 10 + 1]) {
                    hitA = 1;
                } else {
                    hitA = 0;
                }
                lbl_1_bss_8[start][c] = hitA;
            } else {
                lbl_1_bss_8[start][c] = abs(frandmod(lbl_1_data_1E4[0]));
                if ((u32)lbl_1_bss_8[start][c] >= lbl_1_data_1E4[start / 10 + 1]) {
                    hitB = 1;
                } else {
                    hitB = 0;
                }
                lbl_1_bss_8[start][c] = hitB;
            }
            if (lbl_1_bss_8[start][c] != 0) {
                lbl_1_bss_258C->lineCount++;
                OSReport(lbl_1_data_5BC, start, c);
            }
        }
    }
}

/*
 * Checks the block density of each 10 row band (bands 1..4 must hold 1..2, 5..7 and 4..5 blocks per row
 * respectively); a band that is out of range is re-rolled with fn_1_9CA8 and checked again.
 */
void fn_1_8524(void)
{
    s32 count = 0;
    s32 row;
    s32 col;

    for (row = 10; row < lbl_1_bss_4; row++) {
        for (col = 0; col < 10; col++) {
            if (lbl_1_bss_8[row][col] == 1) {
                count++;
            }
        }
        if (row % 10 == 9) {
            switch (row / 10) {
                case 1:
                    if (count >= 1 && count < 3) {
                        break;
                    }
                    OSReport(lbl_1_data_4E8, row / 10, count);
                    fn_1_9CA8(row, col, 9);
                    row -= 10;
                    break;
                case 2:
                case 3:
                    if (count >= 5 && count <= 7) {
                        break;
                    }
                    OSReport(lbl_1_data_4E8, row / 10, count);
                    fn_1_9CA8(row, col, 9);
                    row -= 10;
                    break;
                case 4:
                    if (count > 3 && count <= 5) {
                        break;
                    }
                    OSReport(lbl_1_data_4E8, row / 10, count);
                    fn_1_9CA8(row, col, 9);
                    row -= 10;
                    break;
            }
            count = 0;
        }
    }
}

/*
 * Validates and repairs the freshly rolled block grid. Returns 1 when the left/right block balance is bad and the
 * grid must be re-rolled, else 0.
 */
int fn_1_8CC4(void)
{
    s8 found;
    s32 bad;
    s32 rowNew;
    s32 band;
    s32 col1;
    s32 row1;
    s32 col2;
    s32 row2;
    s32 col3;
    s32 left;
    s32 col4;
    s32 i;
    s32 right;
    s32 row4;
    f32 leftPct;
    f32 rightPct;

    if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
        fn_1_8524();
    }
    for (row1 = 0; row1 < lbl_1_bss_4; row1++) {
        for (col1 = 0; col1 < 10; col1++) {
            if (col1 >= 3 && lbl_1_bss_8[row1][col1 - 3] == 1 && lbl_1_bss_8[row1][col1 - 2] == 1
                && lbl_1_bss_8[row1][col1 - 1] == 1 && lbl_1_bss_8[row1][col1] == 1) {
                lbl_1_bss_8[row1][col1] = 0;
                lbl_1_bss_258C->lineCount--;
                OSReport(lbl_1_data_384, col1 + 1, row1 + 1);
            }
        }
    }
    fn_1_7678();
    fn_1_7838();
    for (col2 = 0; col2 < 10; col2++) {
        for (row2 = 0; row2 < lbl_1_bss_4; row2++) {
            if (row2 >= 3 && lbl_1_bss_8[row2 - 3][col2] == 1 && lbl_1_bss_8[row2 - 2][col2] == 1
                && lbl_1_bss_8[row2 - 1][col2] == 1 && lbl_1_bss_8[row2][col2] == 1) {
                lbl_1_bss_8[row2][col2] = 0;
                lbl_1_bss_258C->lineCount--;
                OSReport(lbl_1_data_3BC, col2 + 1, row2 + 1);
            }
        }
    }
    if (lbl_1_bss_258C->exitB || lbl_1_bss_258C->exitA) {
        fn_1_8014();
    } else {
        found = 0;
        for (band = 1; band < 8; band++) {
            col3 = 0;
            while (col3 < 10) {
                for (i = 0; i < (band + 1) * 25; i++) {
                    if (lbl_1_bss_8[i + band * 25][col3] != 0) {
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    rowNew = abs(frandmod((s32)((f32)((band + 1) * 25) / 1.5f) - 11)) + 10;
                    lbl_1_bss_8[rowNew][col3] = 1;
                    lbl_1_bss_258C->lineCount++;
                    OSReport(lbl_1_data_466, col3, rowNew);
                }
                col3 += 1;
                found = 0;
            }
        }
    }
    right = 0;
    left = 0;
    leftPct = 0.0f;
    rightPct = 0.0f;
    for (col4 = 0; col4 < 10; col4++) {
        for (row4 = 0; row4 < lbl_1_bss_4; row4++) {
            if (lbl_1_bss_8[row4][col4] != 0) {
                if (col4 < 5) {
                    left++;
                } else if (col4 >= 5) {
                    right++;
                }
            }
        }
    }
    leftPct = 100.0f * (left / lbl_1_bss_258C->lineCount);
    rightPct = 100.0f * (right / lbl_1_bss_258C->lineCount);
    OSReport(lbl_1_data_3F4, left, right, lbl_1_bss_258C->lineCount);
    OSReport(lbl_1_data_43C, leftPct, rightPct);
    if (rightPct >= 40.0f && rightPct <= 60.0f) {
        bad = 0;
    } else if ((f32)left / (f32)(lbl_1_bss_258C->lineCount / 10) >= 4.0f
        && (f32)left / (f32)(lbl_1_bss_258C->lineCount / 10) <= 6.0f) {
        bad = 0;
    } else {
        bad = 1;
    }
    if (bad) {
        return 1;
    }
    return 0;
}

/* Per-frame boat update for the turn: pad input, steering/lean easing, movement, depth score.
 * Returns 1 when the boat crashed (turn over). */
int fn_1_256C(void)
{
    M787BOAT *boat = lbl_1_bss_258C->boat;

    if (lbl_1_bss_258C->state > 3) {
        fn_1_B9B0();
        if (lbl_1_bss_2588 != 0) {
            fn_1_1BA8(lbl_1_bss_2588);
        }
        lbl_1_bss_2588 = 0;
    }
    switch ((s8)boat->unk1) {
        case 1:
            boat->accel = 0.2f;
            boat->unk6C += boat->accel;
            boat->leanY += boat->vel.x;
            boat->pitchX += boat->vel.y;
            if (boat->leanY >= 1.0f) {
                boat->leanY = 1.0f;
            } else if (boat->leanY <= -1.0f) {
                boat->leanY = -1.0f;
            } else if (0.0f == boat->rot.x && boat->prevDir.x >= 0.0f && boat->leanY <= 0.0f) {
                boat->leanY = 0.0f;
            } else if (0.0f == boat->rot.x && boat->prevDir.x <= 0.0f && boat->leanY >= 0.0f) {
                boat->leanY = 0.0f;
            }
            if (boat->pitchX >= 1.0f) {
                boat->pitchX = 1.0f;
            } else if (boat->pitchX <= -1.0f) {
                boat->pitchX = -1.0f;
            } else if (0.0f == boat->rot.y && boat->prevDir.y >= 0.0f && boat->pitchX <= 0.0f) {
                boat->pitchX = 0.0f;
            } else if (0.0f == boat->rot.y && boat->prevDir.y <= 0.0f && boat->pitchX >= 0.0f) {
                boat->pitchX = 0.0f;
            }
            if (boat->unk6C >= 6.0f) {
                boat->unk6C = 6.0f;
            }
            break;
        case 2:
            boat->accel = 0.4f;
            boat->unk6C += boat->accel;
            boat->leanY += boat->vel.x;
            boat->pitchX += boat->vel.y;
            if (boat->leanY >= 1.0f) {
                boat->leanY = 1.0f;
            } else if (boat->leanY <= -1.0f) {
                boat->leanY = -1.0f;
            } else if (0.0f == boat->rot.x && boat->prevDir.x >= 0.0f && boat->leanY <= 0.0f) {
                boat->leanY = 0.0f;
            } else if (0.0f == boat->rot.x && boat->prevDir.x <= 0.0f && boat->leanY >= 0.0f) {
                boat->leanY = 0.0f;
            }
            if (boat->pitchX >= 1.0f) {
                boat->pitchX = 1.0f;
            } else if (boat->pitchX <= -1.0f) {
                boat->pitchX = -1.0f;
            } else if (0.0f == boat->rot.y && boat->prevDir.y >= 0.0f && boat->pitchX <= 0.0f) {
                boat->pitchX = 0.0f;
            } else if (0.0f == boat->rot.y && boat->prevDir.y <= 0.0f && boat->pitchX >= 0.0f) {
                boat->pitchX = 0.0f;
            }
            if (boat->unk6C >= 12.0f) {
                boat->unk6C = 12.0f;
            }
            break;
    }
    boat->pos.x += boat->unk6C * boat->rot.x;
    boat->pos.y += boat->unk6C * boat->rot.y;
    boat->pos.z += boat->unk6C * boat->rot.z;
    Hu3DModelPosSet(boat->model, boat->pos.x, boat->pos.y, boat->pos.z);
    Hu3DModelRotSet(boat->model, -45.0 * boat->pitchX, 45.0f * boat->leanY, boat->rot.z);
    boat->unk68 = (boat->pos.y - boat->radius) / -100.0f;
    if (boat->unk68 >= 0.0f) {
        MgScoreValueSet(lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->score, boat->unk68);
    }
    if (lbl_1_bss_258C->state > 3 && fn_1_7034()) {
        MgTimerModeOffSet(lbl_1_bss_258C->timer);
        return 1;
    }
    return 0;
}

/* Creates camera 1 (45 degree fov, full screen) and sets up the three camera presets:
 * cam (the start view, much deeper in exit modes), camMove (the moving view) and camSet (the
 * view behind the boat, which is the one set at once). Only cam is applied here. */
void fn_1_A0A8(void)
{
    Vec tc, tr;

    Hu3DCameraCreate(1);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraPerspectiveSet(1, 45.0f, 60.0f, 25000.0f, 1.2f);
    omAddObjEx(lbl_1_bss_258C->objman, 0x7FDA, 0, 0, -1, omOutView);
    if (!lbl_1_bss_258C->exitB && !lbl_1_bss_258C->exitA) {
        Vec center;
        Vec rot;

        tc.x = 0.0f;
        tc.y = -150.0f;
        tc.z = 250.0f;
        tr.x = -10.0f;
        tr.y = 0.0f;
        tr.z = 0.0f;
        rot = tr;
        center = tc;

        if (lbl_1_bss_258C != NULL) {
            lbl_1_bss_258C->cam.center.x = center.x;
            lbl_1_bss_258C->cam.center.y = center.y;
            lbl_1_bss_258C->cam.center.z = center.z;
            lbl_1_bss_258C->cam.rot.x = rot.x;
            lbl_1_bss_258C->cam.rot.y = rot.y;
            lbl_1_bss_258C->cam.rot.z = rot.z;
            lbl_1_bss_258C->cam.zoom = 1000.0f;
        }
    } else {
        Vec center;
        Vec rot;

        tc.x = 0.0f;
        tc.y = -4550.0f;
        tc.z = 250.0f;
        tr.x = -10.0f;
        tr.y = 0.0f;
        tr.z = 0.0f;
        rot = tr;
        center = tc;

        if (lbl_1_bss_258C != NULL) {
            lbl_1_bss_258C->cam.center.x = center.x;
            lbl_1_bss_258C->cam.center.y = center.y;
            lbl_1_bss_258C->cam.center.z = center.z;
            lbl_1_bss_258C->cam.rot.x = rot.x;
            lbl_1_bss_258C->cam.rot.y = rot.y;
            lbl_1_bss_258C->cam.rot.z = rot.z;
            lbl_1_bss_258C->cam.zoom = 1000.0f;
        }
    }
    {
        Vec center;
        Vec rot;

        tc.x = 0.0f;
        tc.y = -150.0f;
        tc.z = 250.0f;
        tr.x = -10.0f;
        tr.y = 0.0f;
        tr.z = 0.0f;
        rot = tr;
        center = tc;

        if (lbl_1_bss_258C != NULL) {
            lbl_1_bss_258C->camMove.center.x = center.x;
            lbl_1_bss_258C->camMove.center.y = center.y;
            lbl_1_bss_258C->camMove.center.z = center.z;
            lbl_1_bss_258C->camMove.rot.x = rot.x;
            lbl_1_bss_258C->camMove.rot.y = rot.y;
            lbl_1_bss_258C->camMove.rot.z = rot.z;
            lbl_1_bss_258C->camMove.zoom = 1000.0f;
        }
    }
    {
        Vec center;
        Vec rot;

        tc.x = 0.0f;
        tc.y = 150.0f;
        tc.z = -900.0f;
        tr.x = 0.0f;
        tr.y = 0.0f;
        tr.z = 0.0f;
        rot = tr;
        center = tc;

        if (lbl_1_bss_258C != NULL) {
            lbl_1_bss_258C->camSet.center.x = center.x;
            lbl_1_bss_258C->camSet.center.y = center.y;
            lbl_1_bss_258C->camSet.center.z = center.z;
            lbl_1_bss_258C->camSet.rot.x = rot.x;
            lbl_1_bss_258C->camSet.rot.y = rot.y;
            lbl_1_bss_258C->camSet.rot.z = rot.z;
            lbl_1_bss_258C->camSet.zoom = 1000.0f;
        }
    }
    omCameraViewSet(&lbl_1_bss_258C->cam);
}

/* Particle hook of the flag trail (work->flagObj->partA): while the flag is shown, a puff of
 * 'dataCnt' particles spawns at the boat, bursts outward in random directions and fades out. */
void fn_1_46D4(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data;
    s32 i = 0;

    if (lbl_1_bss_258C->flagObj->flag2 || particleP->count == 0) {
        data = particleP->data;
        lbl_1_bss_258C->flagObj->flag2 = 0;
        for (i = 0; i < particleP->maxCnt;) {
            data->time = 0;
            if (lbl_1_bss_258C->exitA) {
                data->scale = 60.0f;
            } else {
                data->scale = 40.0f;
            }
            data->zRot = 0.0f;
            i++;
            data++;
        }
    }
    data = particleP->data;
    if (data->time == 1) {
        lbl_1_bss_258C->flagObj->rotZ = lbl_1_bss_258C->flagObj->timer;
    }
    for (i = 0; i < particleP->maxCnt;) {
        switch (data->time) {
            case 0:
                if (lbl_1_bss_258C->flagObj->hide) {
                    data->time++;
                }
                data->vel.x = 0.0f;
                data->vel.y = 0.0f;
                data->vel.z = 0.0f;
                data->accel.x = 0.0f;
                data->accel.y = 0.0f;
                data->accel.z = 0.0f;
                data->effectDirection.x = 0.0f;
                data->effectDirection.y = 0.0f;
                data->effectDirection.z = 0.0f;
                data->pos.x = lbl_1_bss_258C->boat->pos.x;
                data->pos.y = lbl_1_bss_258C->boat->pos.y;
                data->pos.z = 50.0f + lbl_1_bss_258C->boat->pos.z;
                break;
            case 1:
                data->color.r = 255;
                data->color.g = 255;
                data->color.b = 255;
                data->parManId = frandmod(360);
                if (lbl_1_bss_258C->exitA) {
                    data->accel.x = 1.0f + 1.3f * (frand() & 0x18);
                    data->accel.z = 1.0f + 1.5f * (frand() & 5);
                } else {
                    data->accel.x = 1.0f + (frand() & 0x18);
                    data->accel.z = (frand() & 5) + 1;
                }
                data->accel.y = data->accel.x;
                data->accel.z /= 10.0f;
                data->time++;
                break;
            case 2: {
                f32 diff = lbl_1_bss_258C->flagObj->timer - lbl_1_bss_258C->flagObj->rotZ;

                if (diff <= 45.0f) {
                    data->accel.x = data->accel.y * fn_1_B974(0.0f, diff, 45.0f);
                } else if (diff > 45.0f) {
                    data->accel.x = 0.0f;
                    data->accel.y = 0.0f;
                }
                data->vel.x = data->accel.x * sin(3.141592653589793 * data->parManId / 180.0);
                data->vel.y = data->accel.x * cos(3.141592653589793 * data->parManId / 180.0);
                PSVECAdd(&data->vel, &data->pos, &data->pos);
                data->zRot += data->accel.z;
                if (particleP->dataCnt <= 0) {
                    data->time++;
                }
                break;
            }
            case 3:
                break;
        }
        i++;
        data++;
    }
    data = particleP->data;
    if (data->time == 2) {
        particleP->dataCnt--;
    } else if (data->time == 1) {
        particleP->dataCnt = 100;
    } else if (data->time < 1 || data->time > 2 || particleP->dataCnt <= 0) {
        particleP->dataCnt = 0;
    }
    Hu3DParticleTPLvlSet(lbl_1_bss_258C->flagObj->partA, particleP->dataCnt / 100.0f);
}

/* Particle hook of the flag sparkles (work->flagObj->partB): particles spawn around the boat, rise
 * with a small sideways wobble, grow and fade out. flag1 lets new ones spawn, flag3 resets all. */
void fn_1_4D60(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data;
    s32 i = 0;
    f32 scaleStep;
    f32 angle;
    f32 wobble;
    f32 alphaStep;

    if (lbl_1_bss_258C->flagObj->flag3 || particleP->count == 0) {
        data = particleP->data;
        lbl_1_bss_258C->flagObj->flag3 = 0;
        for (i = 0; i < particleP->maxCnt;) {
            data->time = 0;
            data->scale = 0.0f;
            i++;
            data++;
        }
    }
    data = particleP->data;
    if (lbl_1_bss_258C->exitA) {
        scaleStep = 0.125f;
    } else {
        scaleStep = 1.0f / 12.0f;
    }
    alphaStep = 2.0f;
    for (i = 0; i < particleP->maxCnt;) {
        switch (data->time) {
            case 0:
                if (lbl_1_bss_258C->flagObj->flag1) {
                    if (particleP->count > i - 1) {
                        data->time = 1;
                    }
                } else {
                    particleP->count = 0;
                }
                data->scale = 0.0f;
                data->vel.x = 0.0f;
                data->vel.y = 0.0f;
                data->vel.z = 0.0f;
                data->color.r = 255;
                data->color.g = 255;
                data->color.b = 255;
                data->color.a = 255;
                if (lbl_1_bss_258C->exitA) {
                    data->pos.x = lbl_1_bss_258C->boat->pos.x + (frand() & 0x2D) - 22.0f;
                    data->pos.y = lbl_1_bss_258C->boat->pos.y + (frand() & 0x2D) - 45.0f;
                    data->pos.z = 10.0f;
                } else {
                    data->pos.x = lbl_1_bss_258C->boat->pos.x + (frand() & 0x1E) - 15.0f;
                    data->pos.y = lbl_1_bss_258C->boat->pos.y + (frand() & 0x1E) - 30.0f;
                }
                if (i % 2) {
                    data->pos.z = 60.0f + lbl_1_bss_258C->boat->pos.z;
                } else {
                    data->pos.z = lbl_1_bss_258C->boat->pos.z - 20.0f;
                }
                break;
            case 1:
                data->vel.y = frand() & 3;
                data->vel.y = 1.5f + data->vel.y / 10.0f;
                if (lbl_1_bss_258C->exitA) {
                    data->scale = 30.0f + (frand() & 0x10);
                } else {
                    data->scale = 20.0f + (frand() & 0x10);
                }
                data->time = 2;
                break;
            case 2:
                data->scale += scaleStep;
                wobble = frand() & 3;
                angle = frand() & 0x168;
                data->vel.x = wobble * sin(3.141592653589793 * angle / 180.0);
                PSVECAdd(&data->vel, &data->pos, &data->pos);
                data->vel.x *= 0.999f;
                data->color.a = data->color.a - alphaStep;
                if (data->color.a <= 3.0f) {
                    data->color.r = 0;
                    data->color.g = 0;
                    data->color.b = 0;
                    data->color.a = 0;
                    data->scale = 0.0f;
                    data->time = 3;
                }
                break;
            case 3:
                data->color.a = 0;
                data->scale = 0.0f;
                break;
        }
        if (data->pos.y >= 0.0f) {
            data->pos.z = -3000.0f;
        }
        i++;
        data++;
    }
}

/*
 * Debug camera/status overlay: the current player's pad moves the shared debug camera (CZoom with buttons
 * 0x400/0x800, CRot with the C stick, Center with the main stick and buttons 0x8/0x4) and prints the camera,
 * boat position, scores and the mic mode name. Nothing calls it in the shipped game.
 */
void fn_1_BB40(void)
{
    s32 i = 0;

    if (HuPadBtn[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] & 0x400) {
        CZoom += 5.0f;
    }
    if (HuPadBtn[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] & 0x800) {
        CZoom -= 5.0f;
    }
    if (HuPadSubStkY[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] > 0x20) {
        CRot.x += 1.0f;
    }
    if (HuPadSubStkY[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] < -0x20) {
        CRot.x -= 1.0f;
    }
    if (HuPadSubStkX[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] > 0x20) {
        CRot.y += 1.0f;
    }
    if (HuPadSubStkX[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] < -0x20) {
        CRot.y -= 1.0f;
    }
    if (HuPadStkX[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] > 5
        || HuPadStkX[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] < -5) {
        Center.x += HuPadStkX[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo];
    }
    if (HuPadStkY[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] > 5
        || HuPadStkY[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] < -5) {
        Center.z -= HuPadStkY[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo];
    }
    if (HuPadBtn[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] & 0x8) {
        Center.y += 10.0f;
    }
    if (HuPadBtn[lbl_1_bss_258C->players[lbl_1_bss_258C->playerNo]->padNo] & 0x4) {
        Center.y -= 10.0f;
    }
    print8(100, 300, 1.8f, lbl_1_data_650, Center.x);
    print8(100, 316, 1.8f, lbl_1_data_655, Center.y);
    print8(100, 332, 1.8f, lbl_1_data_65A, Center.z);
    print8(100, 348, 1.8f, lbl_1_data_65F, CZoom);
    print8(100, 364, 1.8f, lbl_1_data_667, lbl_1_bss_258C->boat->pos.x);
    print8(100, 380, 1.8f, lbl_1_data_66F, lbl_1_bss_258C->boat->pos.y);
    print8(100, 396, 1.8f, lbl_1_data_677, lbl_1_bss_258C->boat->pos.z);
    print8(200, 100, 1.8f, lbl_1_data_67F, lbl_1_bss_258C->boat->unk68);
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_258C->players[i] != NULL) {
            print8(200, i * 16 + 0x74, 1.8f, lbl_1_data_67F, lbl_1_bss_258C->players[i]->goalScore);
        }
    }
    if (lbl_1_bss_258C->exitB) {
        print8(50, 100, 1.8f, lbl_1_data_688);
    } else if (lbl_1_bss_258C->exitA) {
        print8(50, 100, 1.8f, lbl_1_data_68E);
    } else {
        print8(50, 50, 1.8f, lbl_1_data_697);
    }
}
