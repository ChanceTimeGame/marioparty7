/* mgkachidll: structs, prototypes and shared globals of the four source files. */
#ifndef _REL_MGKACHIDLL_H
#define _REL_MGKACHIDLL_H

#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgdata.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/thpmain.h"
#include "game/window.h"
#include "game/wipe.h"

/* Structs. */

/* The mode's saved state (lbl_1_bss_244); copied whole to and from MgModeWork[0..0xB] around a minigame. */
typedef struct MgKachiGame_s {
    /* 0x00 */ u8 winGoal; /* 0..2, index into lbl_1_data_24C (3, 5 or 7 wins) */
    /* 0x01 */ u8 teamType; /* 0 = 4 player, 1 = 2 vs 2, 2 = 1 vs 3 */
    /* 0x02 */ u8 teamOrder; /* read as the first cursor of the team picker (fn_1_9A40); row of data_214 / data_22C */
    /* 0x03 */ u8 order[4]; /* player number standing at each place; teams are the first 2 (or 1) places against the rest */
    /* 0x07 */ u8 win[4]; /* minigames won, per player number */
    /* 0x0B */ u8 reachMesF; /* 1 once the "one win left" message of fn_1_803C was shown */
} MGKACHI_GAME; /* size 0xC */

/* One player's actor, in MGKACHI_WORK. */
typedef struct MgKachiPlayer_s {
    /* 0x00 */ HU3D_MODELID mdlId;
    /* 0x02 */ s16 mtnId[9]; /* from lbl_1_data_1BC: 0 idle, 1 fall or jump, 2 land, 3 win, 4 lose, 5 dice hit, 6 run or loser walk, 7 final win, 8 loser stand */
    /* 0x14 */ s16 charNo;
    /* 0x16 */ s16 padNo;
    /* 0x18 */ s16 dif;
    /* 0x1A */ s16 iscom;
    /* 0x1C */ f32 fallSpeed;
    /* 0x20 */ u8 dropF : 1; /* bit 7: entrance fall started */
    /* 0x20 */ u8 landF : 1; /* bit 6: landed */
    /* 0x20 */ u8 unk20_5 : 6;
} MGKACHI_PLAYER; /* size 0x24 */

/* Mode work block (lbl_1_bss_114). */
typedef struct MgKachiWork_s {
    /* 0x000 */ HU3D_MODELID mdlId[14]; /* stage models, from lbl_1_data_30; 3 and 4 are the pillar bases that get linked, 12 and 13 the final stage */
    /* 0x01C */ HU3D_MODELID goalMdl; /* extra goal model for winGoal 1 and 2, else -1 */
    /* 0x01E */ HU3D_MODELID baseMdl[4]; /* the pillar each player stands on, by place */
    /* 0x026 */ HU3D_MODELID bannerMdl[7]; /* links of 0xBF0016 behind the flyer, one per win of the goal, else -1 */
    /* 0x034 */ HUSPR_GROUPID grpId; /* setup menu sprites, else -1 */
    /* 0x036 */ u8 unk36[2];
    /* 0x038 */ MGKACHI_PLAYER player[4];
    /* 0x0C8 */ HU3D_MODELID carrierMdl; /* model with the "guide" hook */
    /* 0x0CA */ HU3D_MODELID guideMdl; /* the host character */
    /* 0x0CC */ s16 guideMtn[5]; /* from lbl_1_data_148: 0 idle, 1 and 2 talk, 3 cheer, 4 farewell */
    /* 0x0D6 */ u8 guideTalkF : 1; /* bit 7: a talk motion is playing */
    /* 0x0D6 */ u8 carrierUpF : 1; /* bit 6: carrier is rising to carrierY */
    /* 0x0D6 */ u8 unkD6_5 : 6;
    /* 0x0D7 */ u8 unkD7;
    /* 0x0D8 */ s32 carrierSe; /* handle of the carrier's moving sound */
    /* 0x0DC */ f32 carrierY; /* target height, one of lbl_1_data_260 */
    /* 0x0E0 */ s16 winF[4]; /* 1 when the player won the last minigame (GwPlayer.mgCoinBonus != 0) */
    /* 0x0E8 */ s16 winner[4]; /* player numbers of the last winners, else -1 */
    /* 0x0F0 */ s16 winnerNum;
    /* 0x0F2 */ u8 tieF[4]; /* 0 no tie; 1..4 = dice step of a tied player (fn_1_53E4) */
    /* 0x0F6 */ HU3D_LIGHTID gLightId[2];
    /* 0x0FA */ u8 unkFA[2];
    /* 0x0FC */ f32 teamScale; /* pulsing scale of sprite 10 */
    /* 0x100 */ f32 nameScale[4]; /* sprites 0x17 + n, set to 1.5 when a place changes and eased to 1 */
    /* 0x110 */ f32 arrowScale[2]; /* sprites 7 and 8, set to 1.5 on a cursor move and eased to 1 */
    /* 0x118 */ u8 teamScaleDownF : 1; /* bit 7 */
    /* 0x118 */ u8 finalF : 1; /* bit 6: final ceremony running, stops the eruption effect */
    /* 0x118 */ u8 menuGrpF : 1; /* bit 5: grpId is alive */
    /* 0x118 */ u8 flyerLeftF : 1; /* bit 4: the flyer returns the other way */
    /* 0x118 */ u8 unk118_3 : 4;
    /* 0x119 */ u8 unk119[0x128 - 0x119];
    /* 0x128 */ s32 bgmId; /* else -1 */
    /* 0x12C */ s32 envSe; /* volcano loop (0x3B9), else -1 */
} MGKACHI_WORK; /* size 0x130 */

/* Stage model table entry (lbl_1_data_30). */
typedef struct MgKachiStageMdl_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ HuVecF pos;
    /* 0x10 */ u32 attr;
} MGKACHI_STAGEMDL; /* size 0x14 */

/* Vertex copy of a dice number model, with its height as 0..1 of the model's height (made by fn_1_D75C). */
typedef struct MgKachiDiceVtx_s {
    /* 0x00 */ HuVecF pos;
    /* 0x0C */ f32 ratio;
} MGKACHI_DICEVTX; /* size 0x10 */

/* Unrolling animation of one dice number (lbl_1_bss_2C, 0 to 9). */
typedef struct MgKachiDiceNum_s {
    /* 0x00 */ s16 on;
    /* 0x04 */ f32 time;
    /* 0x08 */ f32 maxTime; /* 30 */
    /* 0x0C */ MGKACHI_DICEVTX *vtx;
} MGKACHI_DICENUM; /* size 0x10 */

/* Minigame picker with movie preview (lbl_1_bss_2C8). */
typedef struct MgKachiRoulette_s {
    /* 0x00 */ u8 mgNum;
    /* 0x01 */ u8 mgIdx; /* chosen entry of mgList */
    /* 0x02 */ u8 mgList[0x80]; /* minigame numbers minus 0x2BD (rows of MgDataTbl) */
    /* 0x82 */ HUSPR_GROUPID grpId;
    /* 0x84 */ s16 mode; /* 0 wait, 1 shuffle pictures, 2 open the movie, 3 wait for it, 4 done */
    /* 0x86 */ s16 time;
    /* 0x88 */ ANIMDATA **anim; /* 5 pictures loaded, room for mgNum */
    /* 0x8C */ u8 unk8C[4];
} MGKACHI_ROULETTE; /* size 0x90 */

/* Message windows (lbl_1_bss_2A0). Window 0 is the help line (HuWinDispOn/Off), 1 and 2 are talk frames (HuWinExOpen/Close). */
typedef struct MgKachiWin_s {
    /* 0x00 */ HUWINID winId[3];
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ s16 helpWin; /* 0 while the help line is open, else -1 */
    /* 0x0A */ s16 curWin; /* open talk window, else -1 */
    /* 0x0C */ s32 helpMess; /* message shown in the help line, else -1 */
    /* 0x10 */ s32 curMess; /* message shown in curWin, else -1 */
    /* 0x14 */ s32 insertMess[4]; /* inserted messages of curWin, else -1 */
    /* 0x24 */ s16 comF; /* 1 when no human can answer: windows get COM key presses */
    /* 0x26 */ u8 unk26[2];
} MGKACHI_WIN; /* size 0x28 */

/* Confetti emitter (lbl_1_bss_358). */
typedef struct MgKachiConfetti_s {
    /* 0x00 */ HU3D_MODELID mdlId;
    /* 0x02 */ HU3D_MODELID hookMdlId; /* hook model that draws every piece (fn_1_111D4) */
    /* 0x04 */ f32 floorY;
    /* 0x08 */ s32 num; /* live pieces */
} MGKACHI_CONFETTI; /* size 0xC */

/* One piece of confetti (lbl_1_bss_364, 300 pieces). */
typedef struct MgKachiConfettiPiece_s {
    /* 0x00 */ s32 on;
    /* 0x04 */ s32 landF;
    /* 0x08 */ HuVecF pos;
    /* 0x14 */ HuVecF vel;
    /* 0x20 */ HuVecF rot;
    /* 0x2C */ HuVecF rotVel;
    /* 0x38 */ GXColor color;
    /* 0x3C */ s32 landTime;
} MGKACHI_CONFETTI_PIECE; /* size 0x40 */

#define MGKACHI_CONFETTI_MAX 300

/* work[] of the four OMOBJ in lbl_1_bss_CC (tie-break dice, fn_1_E584). mdlId[0..9] are the numbers, mdlId[10] the block. */
#define DICE_WORK_NO 0
#define DICE_WORK_MODE 1 /* DICE_MODE_* */
#define DICE_WORK_NUM 2 /* number shown, 1 to 9; all four differ */
#define DICE_WORK_TIME 3

enum {
    DICE_MODE_NONE = 0,
    DICE_MODE_SHOW = 1,
    DICE_MODE_WAIT = 2,
    DICE_MODE_HIT = 3,
    DICE_MODE_OPEN = 4,
    DICE_MODE_NUM = 5,
    DICE_MODE_STOP = 6,
    DICE_MODE_CLOSE = 7
};

/* work[] of the minigame picker object lbl_1_bss_18 (fn_1_F698 then fn_1_F8AC). */
#define ROULETTE_WORK_MODE 0 /* 0 drop in, 1 slide out */
#define ROULETTE_WORK_TIME 1
#define ROULETTE_WORK_MAXTIME 2
#define ROULETTE_WORK_GRP 3

/* Prototypes, address order. */
void fn_1_0(s16 charNo);
void fn_1_C0(s16 voice);
s32 fn_1_124(HU3D_MODELID modelId, s32 seId);
void fn_1_208(HU3D_MODELID modelId, s32 seNo);
int _prolog(void);
void _epilog(void);
void ObjectSetup(void);
void fn_1_55C(void);
void fn_1_794(void);
void fn_1_DC4(void);
void fn_1_F8C(void);
void fn_1_2FC4(void);
void fn_1_3160(f32 y);
void fn_1_3320(OMOBJ *obj);
void fn_1_3C7C(OMOBJ *obj);
void fn_1_3F70(OMOBJ *obj);
void fn_1_4244(void);
void fn_1_4298(void);
void fn_1_4340(void);
void fn_1_4514(void);
void fn_1_45D4(void);
void fn_1_4B04(void);
s32 fn_1_5190(void);
s32 fn_1_51FC(void);
s32 fn_1_530C(void);
void fn_1_53E4(void);
void fn_1_58F0(void);
void fn_1_5BE0(void);
void fn_1_60F4(void);
void fn_1_64C4(void);
void fn_1_75B8(void);
void fn_1_7770(void);
void fn_1_803C(void);
void fn_1_858C(void);
void fn_1_87A8(void);
void fn_1_907C(s32 instDispF);
void fn_1_9278(void);
s32 fn_1_963C(void);
s16 fn_1_9A40(void);
void fn_1_A2E4(void);
s16 fn_1_A56C(void);
void fn_1_A924(void);
void fn_1_AA70(void);
void fn_1_ADDC(void);
void fn_1_B198(s16 level);
void fn_1_B234(void);
void fn_1_B5E8(void);
void fn_1_BB7C(s16 orderNo, f32 x);
void fn_1_BFB4(OMOBJ *obj);
void fn_1_D07C(OMOBJ *obj);
void fn_1_D55C(void);
f32 fn_1_D5A0(f32 start, f32 end, f32 time, f32 maxTime);
f32 fn_1_D688(f32 start, f32 peak, f32 time, f32 maxTime);
void fn_1_D75C(OMOBJ *obj);
void fn_1_D938(OMOBJ *obj);
void fn_1_DEA4(void);
void fn_1_DF3C(void);
void fn_1_E43C(s16 playerNo, HuVecF pos);
void fn_1_E4B0(s16 playerNo, HuVecF *pos, f32 *radius);
void fn_1_E518(s16 playerNo);
void fn_1_E53C(s16 playerNo);
s16 fn_1_E560(s16 playerNo);
void fn_1_E584(OMOBJ *obj);
void fn_1_E970(BOOL pauseF);
void fn_1_EA78(void);
void fn_1_F09C(void);
void fn_1_F104(s16 enableF);
void fn_1_F114(u8 teamType);
void fn_1_F5B4(u8 *list, s16 num);
void fn_1_F698(OMOBJ *obj);
void fn_1_F774(void);
void fn_1_F794(s16 mode);
void fn_1_F8AC(OMOBJ *obj);
void fn_1_FA2C(void);
s16 fn_1_FC3C(HUPROCESS *parent, u8 mgNum, u8 *mgList, u8 mgIdx);
void fn_1_FE7C(void);
void fn_1_FEBC(s16 mode);
f32 fn_1_FEDC(f32 start, f32 end, f32 time, f32 maxTime);
f32 fn_1_FFC4(f32 start, f32 peak, f32 time, f32 maxTime);
f32 fn_1_100A0(f32 start, f32 end, f32 time, f32 maxTime);
void fn_1_10198(s16 win);
void fn_1_10200(s16 win);
void fn_1_10268(s16 win);
s16 fn_1_102F0(s16 win, s16 cancelF, s16 cancelChoice);
void fn_1_103E4(s16 win, u32 mess, s16 speed, s16 align);
void fn_1_104B0(s16 win, u32 mess, s16 insertNo);
void fn_1_10518(s16 mode, s16 playerNo);
void fn_1_10694(void);
void fn_1_108B0(s16 win);
void fn_1_109D4(void);
void fn_1_10A9C(void);
s16 fn_1_10B48(s16 cancelF, s16 cancelChoice);
void fn_1_10C4C(s16 win, s32 mess, s16 speed, s16 align, s16 arg4);
void fn_1_10ED4(s16 win, s32 mess, s16 insertNo);
void fn_1_11068(s32 mess, s16 align);
void fn_1_11140(void);
void fn_1_111D4(HU3D_MODEL *modelP, Mtx *mtx);
void fn_1_1132C(void);
void fn_1_11458(void);
void fn_1_11574(void);
void fn_1_115B0(HuVecF *pos, s32 num);

/* main.c */
extern MGKACHI_WORK lbl_1_bss_114;
extern OMOBJ *lbl_1_bss_18;
extern OMOBJMAN *lbl_1_bss_0;

/* mgpicker.c */
extern u8 lbl_1_bss_260[0x40];
extern u8 lbl_1_bss_259;
extern u8 lbl_1_bss_258;

#endif
