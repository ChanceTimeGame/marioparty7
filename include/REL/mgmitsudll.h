/* mgmitsudll: structs, enums, prototypes and globals of the panel search cruise mode ("MGM-403 MITSUKETA KAI"). */
#ifndef _REL_MGMITSUDLL_H
#define _REL_MGMITSUDLL_H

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

#define MITSU_PANEL_MAX 17
#define MITSU_LAYOUT_MAX 3
#define MITSU_NEAR_MAX 6
#define MITSU_PLAYER_MAX 4
#define MITSU_WIN_COIN 10 /* lowest coin bonus that counts as a minigame win */
#define MITSU_GOAL 3 /* own faces to find; also how many of each face are hidden */
#define MITSU_PIC_MAX 5 /* pictures in the picker */
#define MITSU_PIC_SCALE_X 0.91f
#define MITSU_PIC_SCALE_Y 0.63f
#define MITSU_PREVIEW_SCALE_Y 0.71f /* unused single preview (fn_1_11DB4, fn_1_11F98) */

/* What lies under a panel (MITSU_PANEL.kind). 0 to 3 = face of that player, three each. */
enum {
    MITSU_KIND_PLAYER0 = 0,
    MITSU_KIND_PLAYER3 = 3,
    MITSU_KIND_PICK1 = 4, /* one more pick (two panels) */
    MITSU_KIND_PICK2 = 5, /* two more picks (one panel) */
    MITSU_KIND_BOMB = 6, /* shows the closed neighbours for a moment (fn_1_8E48) */
    MITSU_KIND_WIND = 7 /* lifts and shuffles all panels (fn_1_9B2C) */
};

/* MITSU_PANEL.moveMode, run by fn_1_7748. The panels leave the floor (0 to 3) and come back (10 to 13). */
enum {
    MITSU_MOVE_UP_INIT = 0,
    MITSU_MOVE_UP_WAIT = 1,
    MITSU_MOVE_UP = 2,
    MITSU_MOVE_UP_END = 3,
    MITSU_MOVE_DOWN_INIT = 10,
    MITSU_MOVE_DOWN_WAIT = 11,
    MITSU_MOVE_DOWN = 12,
    MITSU_MOVE_DOWN_END = 13
};

/* Step of the main flow, a local of fn_1_EACC. */
enum {
    MITSU_STEP_INTRO = 1,
    MITSU_STEP_NEXTMG = 10,
    MITSU_STEP_NOWINNER = 20,
    MITSU_STEP_WINNER = 30,
    MITSU_STEP_PICK = 31,
    MITSU_STEP_GOAL = 40
};

/* Result of fn_1_EACC, handled by fn_1_AF9C. */
enum {
    MITSU_EXIT_QUIT = 0, /* back to the caller overlay */
    MITSU_EXIT_PLAYMG = 1, /* start the chosen minigame */
    MITSU_EXIT_AGAIN = 2 /* start the mode again */
};

/* MITSU_ROULETTE.mode */
enum {
    MITSU_ROULETTE_WAIT = 0,
    MITSU_ROULETTE_SHUFFLE = 1,
    MITSU_ROULETTE_OPEN = 2, /* stop on the chosen game and open its movie */
    MITSU_ROULETTE_LOAD = 3,
    MITSU_ROULETTE_END = 4
};

/* Player motions: index into OMOBJ.mtnId of lbl_1_data_0[], from the list in fn_1_41C8. */
enum {
    MITSU_MTN_IDLE = 0,
    MITSU_MTN_JUMP = 1, /* winner at the chest */
    MITSU_MTN_DAMAGE = 2, /* bomb, or own face found by another player */
    MITSU_MTN_FLY = 3, /* losers of the ceremony */
    MITSU_MTN_WIN = 4,
    MITSU_MTN_LOSE = 5,
    MITSU_MTN_START = 6, /* with voice, before a minigame */
    MITSU_MTN_WIND = 7, /* during fn_1_9B2C */
    MITSU_MTN_WATCH = 8 /* while a panel is picked */
};

/* Host motions: index into OMOBJ.mtnId of lbl_1_bss_8. */
enum {
    MITSU_HOSTMTN_IDLE = 0,
    MITSU_HOSTMTN_WALK = 1,
    MITSU_HOSTMTN_TALK = 2,
    MITSU_HOSTMTN_CHEER = 3,
    MITSU_HOSTMTN_BYE = 4
};

/* Load a model or a motion of a model from the data directories. */
#define MITSU_MODEL_CREATE(dataNum) Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA))
#define MITSU_MOTION_CREATE(modelId, dataNum) Hu3DJointMotion(modelId, HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA))

#define MITSU_ATTR_DISPOFF 0x1 /* Hu3DModelAttrSet: hide the model */
#define MITSU_OBJ_STAT_FREE 0x1
#define MITSU_OBJ_STAT_PAUSE 0x10
#define MITSU_OBJ_STAT_NOPAUSE 0x20

/* One player (lbl_1_bss_53C), copied from GwPlayerConf by fn_1_534. */
typedef struct MitsuPlayer_s {
    /* 0x0 */ s8 no;
    /* 0x1 */ s8 grp;
    /* 0x2 */ s8 iscom;
    /* 0x3 */ s8 dif;
    /* 0x4 */ s8 charNo;
    /* 0x5 */ s8 padNo;
    /* 0x6 */ s8 faceNum; /* own faces found; MITSU_GOAL ends the game. Saved in MgModeWork[1..4] */
} MITSU_PLAYER; /* size 0x7 */

/* One panel (lbl_1_bss_11C). openF and kind are saved in MgModeWork[5..0x26]. */
typedef struct MitsuPanel_s {
    /* 0x00 */ s16 openF;
    /* 0x02 */ s16 kind; /* MITSU_KIND_* */
    /* 0x04 */ s16 moveMode; /* MITSU_MOVE_* */
    /* 0x06 */ s16 time;
    /* 0x08 */ s16 maxTime;
    /* 0x0C */ HuVecF rotSpeed; /* -5 to 4 degrees a frame, while going up */
    /* 0x18 */ u8 unk18[0x3C - 0x18]; /* never touched */
} MITSU_PANEL; /* size 0x3C */

/* COM cursor (lbl_1_bss_518), run by fn_1_5444 and cleared by fn_1_4CAC. */
typedef struct MitsuCom_s {
    /* 0x00 */ s16 mode; /* 0 choose a panel, 1 wait, 2 move there, 3 wait, then pick */
    /* 0x02 */ s16 time;
    /* 0x04 */ s16 maxTime;
    /* 0x06 */ s16 panelNo;
    /* 0x08 */ s16 moveTime; /* distance / 10, in frames */
    /* 0x0C */ HuVecF start;
    /* 0x18 */ HuVecF end;
} MITSU_COM; /* size 0x24 */

/* Camera shake (lbl_1_bss_F0): the camera before the shake and its strength. */
typedef struct MitsuShake_s {
    /* 0x00 */ HuVecF pos;
    /* 0x0C */ HuVecF up;
    /* 0x18 */ HuVecF target;
    /* 0x24 */ f32 power;
    /* 0x28 */ s16 time;
    /* 0x2A */ s16 maxTime;
} MITSU_SHAKE; /* size 0x2C */

/* Timer of a bubble model (lbl_1_bss_8A); written by fn_1_2118, never read. */
typedef struct MitsuBubble_s {
    /* 0x0 */ s16 time;
    /* 0x2 */ s16 maxTime;
} MITSU_BUBBLE; /* size 0x4 */

/* Minigame picker with movie preview (lbl_1_bss_558), same as MGKACHI_ROULETTE. */
typedef struct MitsuRoulette_s {
    /* 0x00 */ u8 mgNum;
    /* 0x01 */ u8 mgIdx; /* chosen entry of mgList; in the unused fn_1_11F00 family the MgDataTbl row itself */
    /* 0x02 */ u8 mgList[0x80]; /* rows of MgDataTbl */
    /* 0x82 */ HUSPR_GROUPID grpId;
    /* 0x84 */ s16 mode; /* MITSU_ROULETTE_* */
    /* 0x86 */ s16 time;
    /* 0x88 */ ANIMDATA **anim; /* 5 pictures loaded, room for mgNum */
} MITSU_ROULETTE; /* size 0x8C */

/* Message windows (lbl_1_bss_5E4), same as MDSEL_WINWORK. Window 0 is the help line, 1 and 2 are talk frames. */
typedef struct MitsuWin_s {
    /* 0x00 */ HUWINID winId[3];
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 helpWin; /* 0 while the help line is open, else -1 */
    /* 0x0A */ s16 curWin; /* open talk window, else -1 */
    /* 0x0C */ s32 helpMess; /* message shown in the help line, else -1 */
    /* 0x10 */ s32 curMess; /* message shown in curWin, else -1 */
    /* 0x14 */ s32 insertMess[4]; /* inserted messages of curWin, else -1 */
    /* 0x24 */ u8 unk24[0x54 - 0x24]; /* never touched */
    /* 0x54 */ s16 comF; /* 1 when no human can answer: windows get COM key presses */
    /* 0x56 */ s16 unk56;
} MITSU_WIN; /* size 0x58 */

/* work[] of the objects. */
#define STAGE_WORK_TIME 0 /* lbl_1_bss_4: frames of fn_1_26A4, shake phase of fn_1_2800 */
#define STAGE_WORK_SHAKETIME 1

#define CHAR_WORK_NO 0 /* lbl_1_data_0[]: player number */
#define CHAR_WORK_CHARNO 1 /* character number; fn_1_3B10 reuses it as flight direction */
#define CHAR_WORK_NEXTMTN 2 /* motion after the current one (fn_1_2FFC, fn_1_32F4) */
#define CHAR_WORK_TIME 0 /* host walk (fn_1_2D90) */
#define FLY_WORK_DIR 1 /* fn_1_3610: 0 right to left, 1 back */
#define FLY_WORK_NO 3 /* fn_1_3610: row of lbl_1_bss_48 and lbl_1_bss_78; 3 = the flyer lbl_1_bss_C */

#define PICKER_WORK_MODE 0 /* lbl_1_bss_10: 0 slide in, 1 slide out */
#define PICKER_WORK_TIME 1
#define PICKER_WORK_MAXTIME 2
#define PICKER_WORK_GRP 3

#define ITEM_WORK_BOMBMDL 0 /* lbl_1_bss_1C: until fn_1_71AC reuses work[] */
#define ITEM_WORK_WINDMDL 1
#define WIND_WORK_MODE 0 /* fn_1_71AC: 0 init, 1 grow, 2 stay, 10 leave init, 11 leave */
#define WIND_WORK_TIME 1
#define WIND_WORK_MAXTIME 2
#define WIND_WORK_MDL 3

#define FISH_WORK_TIME 0
#define FISH_WORK_ROW 1
#define FISH_WORK_ON 2
#define FISH_WORK_WAIT 3

#define EFFECT_WORK_NEXT0 0 /* lbl_1_bss_2C: next model of 0 to 4 */
#define EFFECT_WORK_NEXT1 1 /* next model of 5 to 21, counted from 0 */

/* mdlId[] groups of the panel object lbl_1_bss_18. */
#define PANELMDL_LID 0
#define PANELMDL_SHADOW MITSU_PANEL_MAX
#define PANELMDL_FRAME (MITSU_PANEL_MAX * 2)

/* mdlId[] of the item object lbl_1_bss_1C after the 17 items. */
#define ITEMMDL_BLAST 20
#define ITEMMDL_FUSE 21

/* lbl_1_data_420: stream handles; lbl_1_data_434: sound handles; -1 = none. */
#define MITSU_BGM_MAIN 0 /* 0x27 */
#define MITSU_BGM_GOAL 1 /* 0x30 */
#define MITSU_SE_ROULETTE 0 /* 0x3AE */
#define MITSU_SE_ENV 1 /* 0x3C4 */
#define MITSU_SE_FLYER 4 /* 0x3C3 */

/* Coin bonus of a player in the last minigame. */
static inline s16 PlayerMgCoinBonusGet(s16 playerNo)
{
    return GwPlayer[playerNo].mgCoinBonus;
}

/* Prototypes, address order. */
s32 fn_1_0(HU3D_MODELID modelId, s32 seId);
void fn_1_E4(HU3D_MODELID modelId, s32 seNo);
void fn_1_1D4(s16 charNo);
void fn_1_270(s16 voice);
void fn_1_2D4(void);
void fn_1_534(void);
void fn_1_810(void);
void fn_1_918(void);
void fn_1_AF8(void);
void fn_1_CDC(void);
void fn_1_11C4(void);
void fn_1_13CC(void);
void fn_1_1460(void);
void fn_1_1504(OMOBJ *obj);
void fn_1_16A8(f32 power, s16 maxTime);
void fn_1_1728(s16 mode);
void fn_1_1890(OMOBJ *obj);
void fn_1_196C(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_1C04(s16 onF, HuVecF *pos);
void fn_1_1CC4(OMOBJ *obj);
void fn_1_1DEC(HU3D_MODELID modelId, f32 ofsY);
void fn_1_1EFC(HU3D_MODELID modelId, f32 ofsY);
void fn_1_2010(OMOBJ *obj);
void fn_1_2118(OMOBJ *obj);
void fn_1_22C0(s16 onF);
void fn_1_22D8(OMOBJ *obj);
void fn_1_24A4(void);
void fn_1_258C(OMOBJ *obj);
void fn_1_26A4(OMOBJ *obj);
void fn_1_2760(void);
void fn_1_2800(OMOBJ *obj);
void fn_1_2908(s16 onF);
void fn_1_29B0(void);
void fn_1_2A10(s16 dispF);
void fn_1_2A74(OMOBJ *obj);
void fn_1_2D90(OMOBJ *obj);
void fn_1_2F84(void);
void fn_1_2FFC(OMOBJ *obj);
void fn_1_3084(s16 mtnNo, f32 shiftTime, u32 attr, s16 nextMtnNo);
void fn_1_311C(OMOBJ *obj);
void fn_1_32F4(OMOBJ *obj);
void fn_1_337C(s16 playerNo, s16 mtnNo, f32 shiftTime, u32 attr, s16 nextMtnNo);
void fn_1_34D0(s16 winnerNo);
void fn_1_3610(OMOBJ *obj);
void fn_1_3B10(s16 winnerNo);
void fn_1_41C8(OMOBJ *obj);
void fn_1_4358(OMOBJ *obj);
void fn_1_4454(OMOBJ *obj);
void fn_1_45D4(s16 mode);
void fn_1_46E8(OMOBJ *obj);
void fn_1_47C4(void);
void fn_1_47E4(OMOBJ *obj);
void fn_1_4CAC(HuVecF *pos);
void fn_1_4EEC(HuVecF *pos);
void fn_1_4F9C(OMOBJ *obj);
s16 fn_1_51E4(s16 playerNo);
s16 fn_1_5444(s16 playerNo);
void fn_1_5E4C(OMOBJ *obj);
void fn_1_6114(OMOBJ *obj);
void fn_1_62CC(OMOBJ *obj);
void fn_1_67DC(s16 panelNo, s16 time, s16 maxTime, s16 inF);
void fn_1_69D8(s16 panelNo);
void fn_1_6B50(s16 panelNo);
void fn_1_6BDC(s16 panelNo, s16 time, s16 maxTime);
void fn_1_6D5C(s16 panelNo, s16 time, s16 maxTime);
void fn_1_6ED4(s16 panelNo);
void fn_1_71AC(OMOBJ *obj);
void fn_1_766C(s16 panelNo, s16 endF);
void fn_1_7748(OMOBJ *obj);
void fn_1_7F50(s16 downF);
void fn_1_7FFC(s16 panelNo);
void fn_1_84B8(s16 panelNo);
s16 fn_1_8780(s16 panelNo);
void fn_1_879C(s16 panelNo);
void fn_1_8E48(s16 panelNo);
void fn_1_9B2C(s16 panelNo);
void fn_1_A7B4(BOOL pauseF);
void fn_1_A8BC(void);
void fn_1_AF04(void);
void fn_1_AF6C(s16 enableF);
void fn_1_AF7C(void);
void fn_1_AF9C(void);
void fn_1_B39C(void);
void ObjectSetup(void);
int _prolog(void);
void _epilog(void);
s16 fn_1_C2C8(void);
s16 fn_1_C4A4(void);
s16 fn_1_C80C(void);
s16 fn_1_CC50(void);
s16 fn_1_CDF0(void);
s16 fn_1_CFE8(void);
s16 fn_1_E430(void);
s16 fn_1_EACC(void);

/* Second source file of the original. */
f32 fn_1_F138(f32 start, f32 control, f32 end, f32 t);
f32 fn_1_F194(f32 cur, f32 target, s16 frames);
f32 fn_1_F21C(f32 start, f32 end, f32 time, f32 maxTime);
f32 fn_1_F260(f32 start, f32 end, f32 time, f32 maxTime);
f32 fn_1_F348(f32 start, f32 peak, f32 time, f32 maxTime);
f32 fn_1_F424(f32 start, f32 peak, f32 time, f32 maxTime);
f32 fn_1_F500(f32 start, f32 end, f32 time, f32 maxTime);
void fn_1_F5F8(s16 *list, s16 num);
void fn_1_F6F4(HU3D_MODELID modelId, HuVecF *start, HuVecF *end, f32 time, f32 maxTime);
void fn_1_F9E8(HU3D_MODELID modelId, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 maxTime);
void fn_1_FDB4(HU3D_MODELID modelId, f32 rotY);
void fn_1_FEF8(HU3D_MODELID modelId, HuVecF *start, HuVecF *end, f32 time, f32 maxTime, f32 rotY);
void fn_1_10318(HU3D_MODELID modelId, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 maxTime, f32 rotY);
void fn_1_10820(s16 win);
void fn_1_10888(s16 win);
void fn_1_108F0(s16 win);
s16 fn_1_10978(s16 win, s16 cancelF, s16 cancelChoice);
void fn_1_10A70(s16 win, u32 mess, s16 speed, s16 align);
void fn_1_10B3C(s16 win, u32 mess, s16 insertNo);
void fn_1_10BA4(s16 mode, s16 playerNo);
void fn_1_10D78(s16 prio);
void fn_1_10DDC(s16 win, s16 x, s16 y, s16 w, s16 h);
void fn_1_10E58(s16 prio);
void fn_1_11010(s32 mess, s16 align);
void fn_1_110E8(void);
void fn_1_1117C(s16 win);
void fn_1_112BC(void);
void fn_1_11384(void);
s16 fn_1_11430(s16 cancelF, s16 cancelChoice);
void fn_1_11538(s16 win, s32 mess, s16 speed, s16 align);
void fn_1_1173C(s16 win, s32 mess, s16 insertNo);
void fn_1_11904(void);
s16 fn_1_11B14(HUPROCESS *parent, u8 mgNum, u8 *mgList, u8 mgIdx);
void fn_1_11D54(void);
void fn_1_11D94(s16 mode);
void fn_1_11DB4(void);
s16 fn_1_11F00(HUPROCESS *parent);
void fn_1_11F98(s16 mgNo);
void fn_1_120BC(void);

/* Globals of the second source file. */
extern MITSU_WIN lbl_1_bss_5E4;
extern MITSU_ROULETTE lbl_1_bss_558;

#endif
