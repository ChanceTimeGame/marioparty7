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
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/thpmain.h"
#include "game/window.h"
#include "game/wipe.h"

/* mggachidll: Minigame Cruise mode "Waterfall Battle" (a line of four players duels in 1-on-1
 * minigames). Functions keep their fn_1_ addresses. */

#define GACHI_PLAYER_MAX 4
#define GACHI_LOSER_MAX 3
#define GACHI_MDL_MAX 7
#define GACHI_CAMERA_MOT_MAX 4
#define GACHI_PLAYER_MOT_MAX 14
#define GACHI_GUIDE_MOT_MAX 7
#define GACHI_MG_MAX 64
#define GACHI_PIC_MAX 5
#define GACHI_NONE 0xFF /* empty slot of GACHI_ORDER */

/* First message of the mode's own message bank; the texts are GACHI_MESS(0) to GACHI_MESS(0xF). */
#define GACHI_MESS(no) (0x220000 + (no))

/* Windows of GACHI_WINWORK.ids. */
enum {
    GACHI_WIN_HELP = 0, /* bottom bar, opened with DispOn instead of ExOpen */
    GACHI_WIN_MESS = 1, /* the only one the mode uses */
    GACHI_WIN_MESS2 = 2
};

/* First argument of fn_1_9590: whose pads work the windows. */
enum {
    GACHI_PAD_HUMAN = 0, /* every human player; 1 does the same */
    GACHI_PAD_COM = 2, /* nobody, windows get COM keys */
    GACHI_PAD_PLAYER = 3 /* the player in the second argument */
};

/* Values of GACHI_WORK.state shared by the three scene functions; the others are in the notes (Flow). */
enum {
    GACHI_STATE_QUIT = 0x64, /* back to the menu overlay */
    GACHI_STATE_START_MG = 0xC8, /* start the minigame */
    GACHI_STATE_SKIP_MG = 0xC9, /* COM against COM: roll the result with fn_1_2F4 */
    GACHI_STATE_CHAMP = 0x12C, /* fn_1_2720 only: three wins in a row */
    GACHI_STATE_CHAMP_QUIT = 0x130,
    GACHI_STATE_CHAMP_RETRY = 0x131
};

/* Structs. */

/* One stage model of lbl_1_data_0. */
typedef struct GachiMdlData_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ HuVecF pos;
    /* 0x10 */ u32 attr;
} GACHI_MDL_DATA; /* size 0x14 */

/* Line-up of the duels (lbl_1_bss_25), kept in MgModeWork[0x00-0x17] while a minigame runs.
 * Every entry is a player index or GACHI_NONE. */
typedef struct GachiOrder_s {
    /* 0x00 */ u8 player[GACHI_PLAYER_MAX]; /* line on the cliff: 0 is the champion so far, 1 the challenger, 2 and 3 wait */
    /* 0x04 */ u8 loser[GACHI_LOSER_MAX]; /* players that fell, in order */
    /* 0x07 */ u8 winCnt; /* wins in a row of player[0]; 3 ends the mode */
    /* 0x08 */ u8 unk8[16]; /* only filled with GACHI_NONE */
} GACHI_ORDER; /* size 0x18 */

/* Window work (lbl_1_bss_80); same code as MDMINI_WINWORK in mdmini7dll. */
typedef struct GachiWinWork_s {
    /* 0x00 */ HUWINID ids[3];
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 msgWin;
    /* 0x0A */ s16 curWin; /* window opened by fn_1_9940/9D40/9FDC, -1 when none */
    /* 0x0C */ s32 msgMess;
    /* 0x10 */ s32 curMess; /* message last set by fn_1_9D40 */
    /* 0x14 */ s32 insertMess[4]; /* insert messages last set by fn_1_9FDC */
    /* 0x24 */ s16 comF; /* 1 when no human works the windows (they get COM keys) */
    /* 0x26 */ s16 unk26;
} GACHI_WINWORK; /* size 0x28 */

/* Minigame roulette (lbl_1_bss_A8): picture sprite that changes at random, then the movie. */
typedef struct GachiPreview_s {
    /* 0x00 */ u8 mgNum;
    /* 0x01 */ u8 mgCur; /* index in mgList of the minigame that gets picked */
    /* 0x02 */ u8 mgList[128]; /* MgDataTbl indices */
    /* 0x82 */ HUSPR_GROUPID grpId; /* member 0 picture, 1 movie, 2 frame */
    /* 0x84 */ s16 state; /* 0 idle, 1 roulette, 2 stop and open the movie, 3 wait for the movie, 4 end */
    /* 0x86 */ s16 time;
    /* 0x88 */ ANIMDATA **anim;
} GACHI_PREVIEW; /* size 0x8C */

/* One player on the scene (GACHI_WORK.player, indexed by player number, not by place in the line). */
typedef struct GachiPlayer_s {
    /* 0x00 */ HU3D_MODELID mdlId;
    /* 0x02 */ HU3D_MOTIONID motId[GACHI_PLAYER_MOT_MAX]; /* loaded from lbl_1_data_12C */
    /* 0x1E */ s16 charNo;
    /* 0x20 */ s16 padNo;
    /* 0x22 */ s16 time; /* frame count of the current move */
    /* 0x24 */ s8 iscom;
    /* 0x25 */ u8 hookF : 1; /* model hangs on its place object of mdlId[3] */
    /* 0x28 */ HuVecF ofs; /* fall offset over the place object (opening) */
    /* 0x34 */ HuVecF startPos;
    /* 0x40 */ HuVecF endPos;
} GACHI_PLAYER; /* size 0x4C */

/* The host character. */
typedef struct GachiGuide_s {
    /* 0x00 */ HU3D_MODELID mdlId;
    /* 0x02 */ HU3D_MOTIONID motId[GACHI_GUIDE_MOT_MAX]; /* loaded from lbl_1_data_C4 */
    /* 0x10 */ HuVecF startPos; /* flight of fn_1_82E0/fn_1_8470 */
    /* 0x1C */ HuVecF endPos;
    /* 0x28 */ f32 height; /* top of the arc */
    /* 0x2C */ s16 timeMax;
    /* 0x2E */ s16 time;
    /* 0x30 */ u8 talkF : 1; /* talk motion runs; fn_1_13A8 goes back to motId[0] at its end */
} GACHI_GUIDE; /* size 0x34 */

/* Scene work (lbl_1_bss_134), cleared by ObjectSetup. */
typedef struct GachiWork_s {
    /* 0x000 */ HU3D_MODELID mdlId[GACHI_MDL_MAX]; /* lbl_1_data_0 order; 3 holds the place objects of lbl_1_data_B0, 4 replaces it
                                                      * in the opening, 5 is the champion effect, 6 the duel start effect */
    /* 0x00E */ HU3D_MODELID cameraMdlId; /* moves camera 1; -1 before the first */
    /* 0x010 */ HU3D_MODELID cameraMdlId2; /* moves camera 2 */
    /* 0x012 */ HU3D_MOTIONID cameraMotId[GACHI_CAMERA_MOT_MAX]; /* 0 opening, 1 scenes B and C, 2 champion, 3 camera 2 */
    /* 0x01A */ s16 state;
    /* 0x01C */ s16 time;
    /* 0x01E */ s16 winNo; /* place in the line (0, 1) of the last winner; the loser is 1 - winNo; -1 for a draw */
    /* 0x020 */ u8 unk20;
    /* 0x021 */ u8 gmesId; /* "winner" banner */
    /* 0x022 */ u8 unk22[2];
    /* 0x024 */ GACHI_PLAYER player[GACHI_PLAYER_MAX];
    /* 0x154 */ GACHI_GUIDE guide;
    /* 0x188 */ s32 unk188;
    /* 0x18C */ s32 bgmNo; /* HuAudBGMPlay handle, -1 when none */
    /* 0x190 */ s32 unk190;
    /* 0x194 */ s32 seNo; /* ambience 0x3CA, HuAudFXPlay handle */
} GACHI_WORK; /* size 0x198 */

/* Function prototypes. */
void fn_1_0(s16 charNo);
void fn_1_C0(s16 type);
void fn_1_124(s16 hisOfs);
void fn_1_1B8(void);
void fn_1_2F4(s16 player1, s16 dif1, s16 player2, s16 dif2);
s32 _prolog(void);
void _epilog(void);
void ObjectSetup(void);
void fn_1_7C4(void);
void fn_1_858(OMOBJ *obj);
void fn_1_934(void);
void fn_1_9F8(void);
void fn_1_BEC(void);
void fn_1_CAC(void);
void fn_1_1114(void);
void fn_1_12D4(void);
void fn_1_1398(OMOBJ *obj);
void fn_1_13A8(OMOBJ *obj);
void fn_1_1474(void);
void fn_1_2720(void);
void fn_1_4438(void);
void fn_1_51A0(void);
void fn_1_5538(void);
void fn_1_59B8(void);
s32 fn_1_59BC(void);
void fn_1_5ACC(void);
void fn_1_5DE8(u8 *list, s16 num);
void fn_1_5ECC(u8 playerNo);
void fn_1_5F20(void);
void fn_1_6034(void);
void fn_1_605C(void);
s32 fn_1_6368(void);
void fn_1_6430(void);
s32 fn_1_69AC(void);
void fn_1_70D0(s16 mode, s16 playerNo);
s32 fn_1_7380(s16 playerNo);
void fn_1_775C(s16 mode, s16 playerNo);
s32 fn_1_7984(s16 playerNo);
s32 fn_1_7FF4(void);
void fn_1_82E0(void);
s32 fn_1_8470(void);
void fn_1_871C(OMOBJ *obj);
void fn_1_87F8(void);
void fn_1_8818(s16 mode);
void fn_1_8924(OMOBJ *obj);
void fn_1_8AA4(void);
s16 fn_1_8CB4(OMOBJMAN *objMan, u8 mgNum, u8 *mgList, u8 mgCur);
void fn_1_8EF4(void);
void fn_1_8F34(s16 state);
f32 fn_1_8F54(f32 start, f32 end, f32 time, f32 timeMax);
f32 fn_1_903C(f32 start, f32 end, f32 time, f32 timeMax);
f32 fn_1_9118(f32 start, f32 end, f32 time, f32 timeMax);
void fn_1_9210(s16 winNo);
void fn_1_9278(s16 winNo);
void fn_1_92E0(s16 winNo);
s16 fn_1_9368(s16 winNo, s16 cancelF, s16 cancelNo);
void fn_1_945C(s16 winNo, s32 mess, s16 speed, s16 align);
void fn_1_9528(s16 winNo, s32 mess, s16 insertNo);
void fn_1_9590(s16 type, s16 playerNo);
void fn_1_9710(void);
void fn_1_9940(s16 winNo);
void fn_1_9A64(void);
s32 fn_1_9B2C(void);
void fn_1_9B90(void);
s16 fn_1_9C3C(s16 cancelF, s16 cancelNo);
void fn_1_9D40(s16 winNo, s32 mess, s16 speed, s16 align, s8 talkF);
void fn_1_9FDC(s16 winNo, s32 mess, s16 insertNo);
void fn_1_A170(s32 pauseF);
void fn_1_A278(void);
void fn_1_A8C4(void);
void fn_1_A92C(s16 enableF);

/* Data. The debug strings (0x198 to 0x252) are literals of the functions that print them. */

/* Stage models of GACHI_WORK.mdlId. */
GACHI_MDL_DATA lbl_1_data_0[GACHI_MDL_MAX] = {
    { 0xBD0000, { 0.0f, 0.0f, 0.0f }, 0x40000040 },
    { 0xBD0001, { 0.0f, 0.0f, 0.0f }, 0x40000040 },
    { 0xBD0002, { 0.0f, 0.0f, 0.0f }, 0x40000001 },
    { 0xBD0003, { 0.0f, 0.0f, 0.0f }, 0x00000001 },
    { 0xBD0004, { 0.0f, 0.0f, 0.0f }, 0x00000000 },
    { 0xBD0005, { 0.0f, 0.0f, 0.0f }, 0x00000001 },
    { 0xBD0006, { 0.0f, 0.0f, 0.0f }, 0x00000001 },
};

/* Place objects of mdlId[3]: the line (GACHI_ORDER.player index), then the champion's place. */
char *lbl_1_data_B0[5] = { "adult", "child1", "child2", "child3", "champ" };

/* Guide motions. */
u32 lbl_1_data_C4[GACHI_GUIDE_MOT_MAX] = { 0xBD0008, 0xBD0009, 0xBD000A, 0xBD000B, 0xBD000D, 0xBD000C, 0xBD000E };

/* Camera motions. */
u32 lbl_1_data_E0[GACHI_CAMERA_MOT_MAX] = { 0xBD000F, 0xBD0010, 0xBD0011, 0xBD0012 };

/* Where the losers stand under the fall, by order of falling. */
HuVecF lbl_1_data_F0[GACHI_LOSER_MAX] = {
    { 450.0f, -1500.0f, 400.0f },
    { 300.0f, -1500.0f, 500.0f },
    { 150.0f, -1500.0f, 450.0f },
};

/* The two ledges a loser jumps to on the way back up (fn_1_775C modes 0 and 1). */
HuVecF lbl_1_data_114[2] = {
    { 350.0f, -1005.0f, 100.0f },
    { 450.0f, -505.0f, 100.0f },
};

/* Character motions of GACHI_PLAYER.motId; the last 0 is not loaded. */
u32 lbl_1_data_12C[GACHI_PLAYER_MOT_MAX + 1] = {
    0xB00000, 0xB00001, 0xB00003, 0xAA006D, 0xB00004, 0xB00015, 0xB00028, 0xB00006,
    0xB0001E, 0xB00016, 0xB0001B, 0xAA008F, 0xAA007D, 0xB0001D, 0,
};

/* Character name messages, by charNo. */
s32 lbl_1_data_168[12] = {
    0x10000, 0x10001, 0x10002, 0x10003, 0x10004, 0x10005, 0x10006, 0x10007, 0x10008, 0x10009, 0x1000A, 0x1000B,
};

/* Globals. */
/* Kept in descending address order. */
s32 lbl_1_bss_2CC; /* omovlevtno: 0 new game (opening), 1 back from a minigame */
GACHI_WORK lbl_1_bss_134;
GACHI_PREVIEW lbl_1_bss_A8;
GACHI_WINWORK lbl_1_bss_80;
u8 lbl_1_bss_3D[GACHI_MG_MAX]; /* shuffled duel minigames as MgDataTbl indices (mgNo - 701) */
GACHI_ORDER lbl_1_bss_25;
u8 lbl_1_bss_22[GACHI_LOSER_MAX]; /* copy of the losers, set by fn_1_5F20 */
u8 lbl_1_bss_21; /* number of losers coming back, set by fn_1_5F20 */
u8 lbl_1_bss_20; /* only cleared */
s32 lbl_1_bss_1C; /* sound 0x3C8 handle */
s32 lbl_1_bss_18; /* roulette sound handle */
s16 lbl_1_bss_14; /* START pause allowed */
s16 lbl_1_bss_12; /* paused */
s16 lbl_1_bss_10; /* opening: the jump sound has played */
OMOBJ *lbl_1_bss_C; /* guide object */
OMOBJ *lbl_1_bss_8; /* roulette sprite object: work[0] mode, work[1] time, work[2] duration, work[3] sprite group */
u8 lbl_1_bss_5; /* current index in lbl_1_bss_3D */
u8 lbl_1_bss_4; /* number of minigames in lbl_1_bss_3D */
OMOBJMAN *lbl_1_bss_0;

/* Function bodies, in address order. */

/* Voice of a character, by charNo. */
void fn_1_0(s16 charNo)
{
    s32 seId[12] = { 0x20F, 0x1F7, 0x257, 0x2B7, 0x287, 0x1AF, 0x29F, 0x1C7, 0x26F, 0x1DF, 0x227, 0x23F };

    if (charNo < 0 || charNo > 11) {
        return;
    }
    HuAudFXPlay(seId[charNo]);
}

/* Guide voice by type (1 to 3). */
void fn_1_C0(s16 type)
{
    if (type == 1) {
        HuAudFXPlay(0x347);
    }
    if (type == 2) {
        HuAudFXPlay(0x348);
    }
    if (type == 3) {
        HuAudFXPlay(0x349);
    }
}

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

/* Leaves the mode for the overlay hisOfs steps back in the history; does not return. */
void fn_1_124(s16 hisOfs)
{
    OMOVLHIS *his;

    his = omOvlHisGet(0);
    omOvlHisChg(0, his->ovl, 0, 0);
    HuPrcSleep(10);
    fn_1_A92C(FALSE);
    HuPrcSleep(30);
    HuAudFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_87F8();
    omOvlReturnEx(hisOfs, 1);
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Picks the minigame instdll starts, by its number (701 and up). */
static inline void GachiMgNoSet(s32 mgNo)
{
    GWMgUnlockSet(mgNo);
    GwSystem.mgNo = mgNo - 701;
}

/* Starts the picked minigame through instdll (overlay 6); does not return. This overlay comes
 * back with evtno 1. */
void fn_1_1B8(void)
{
    OMOVLHIS *his;

    his = omOvlHisGet(0);
    omOvlHisChg(0, his->ovl, 1, 0);
    fn_1_BEC();
    MgInstExitF = FALSE;
    MgPauseExitF = FALSE;
    MgExitReq = FALSE;
    _SetFlag(0x30001);
    _ClearFlag(0x30002);
    _ClearFlag(0x30003);
    _ClearFlag(0x30004);
    GachiMgNoSet(lbl_1_bss_3D[lbl_1_bss_5] + 701);
    HuPrcSleep(10);
    fn_1_A92C(FALSE);
    HuPrcSleep(30);
    HuAudFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_87F8();
    omOvlCallEx(6, 1, 0, 0);
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Coins of the last minigame; not written while flag 0x10010 is set. */
#define GACHI_MGCOIN_SET(playerNo, coin) \
    if (!_CheckFlag(0x10010)) { \
        GwPlayer[playerNo].mgCoinBonus = (coin); \
    }

/* Rolls the result of a COM against COM duel (higher difficulty rolls a larger range), gives the winner 10 coins and
 * restarts this overlay with evtno 1; does not return. */
void fn_1_2F4(s16 player1, s16 dif1, s16 player2, s16 dif2)
{
    s16 tryNum = 0;
    s16 score1 = 0;
    s16 score2 = 0;
    OMOVLHIS *his;
    s16 range[4] = { 10, 40, 100, 190 };

    his = omOvlHisGet(0);
    omOvlHisChg(0, his->ovl, 1, 0);
    fn_1_BEC();
    HuPrcSleep(10);
    fn_1_A92C(FALSE);
    HuPrcSleep(30);
    GACHI_MGCOIN_SET(0, 0);
    GACHI_MGCOIN_SET(1, 0);
    GACHI_MGCOIN_SET(2, 0);
    GACHI_MGCOIN_SET(3, 0);
    if (dif1 < 0 || dif1 > 3) {
        dif1 = 3;
        dif2 = 3;
    }
    if (dif2 < 0 || dif2 > 3) {
        dif1 = 3;
        dif2 = 3;
    }
    tryNum = 0;
    while (TRUE) {
        score1 = rand8() % range[dif1];
        score2 = rand8() % range[dif2];
        if (score1 != score2) {
            break;
        }
        tryNum++;
        if (tryNum > 255) {
            score1 = 1;
            score2 = 0;
            break;
        }
    }
    OSReport("# --------------------------------------------------\n");
    OSReport("# COM BATTLE!!\n");
    OSReport("# IDX %2d, DIF %2d WIN %3d\n", player1, dif1, score1);
    OSReport("# IDX %2d, DIF %2d WIN %3d\n", player2, dif2, score2);
    OSReport("# --------------------------------------------------\n");
    if (score1 > score2) {
        GACHI_MGCOIN_SET(player1, 10);
    } else if (score1 < score2) {
        GACHI_MGCOIN_SET(player2, 10);
    }
    HuAudFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_87F8();
    omOvlReturnEx(0, 1);
    while (TRUE) {
        HuPrcVSleep();
    }
}

s32 _prolog(void)
{
    const VoidFunc *ctors = _ctors;

    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    ObjectSetup();
    return 0;
}

void _epilog(void)
{
    const VoidFunc *dtors = _dtors;

    while (*dtors != 0) {
        (**dtors)();
        dtors++;
    }
}

/* Module setup: loads everything, restores the line-up and starts the main process fn_1_7C4. */
void ObjectSetup(void)
{
    lbl_1_bss_2CC = omovlevtno;
    lbl_1_bss_0 = omInitObjMan(200, 0x2000);
    memset(&lbl_1_bss_134, 0, sizeof(GACHI_WORK));
    fn_1_CAC();
    fn_1_1114();
    fn_1_12D4();
    fn_1_9710();
    fn_1_A8C4();
    lbl_1_bss_134.cameraMdlId = -1;
    lbl_1_bss_134.bgmNo = -1;
    fn_1_9F8();
    lbl_1_bss_8 = omAddObjEx(lbl_1_bss_0, 0x1000, 32, 16, -1, fn_1_871C);
    lbl_1_bss_C = omAddObjEx(lbl_1_bss_0, 0x1000, 0, 0, -1, fn_1_1398);
    HuPrcChildCreate(fn_1_7C4, 0x3000, 0x3000, 0, lbl_1_bss_0);
}

void fn_1_7C4(void)
{
    s32 result;

    result = fn_1_59BC();
    while (TRUE) {
        if (lbl_1_bss_2CC == 0) {
            fn_1_1474();
        } else {
            switch (result) {
                case 0:
                    fn_1_4438();
                    break;
                case 1:
                    lbl_1_bss_134.winNo = 0;
                    fn_1_2720();
                    break;
                case -1:
                    lbl_1_bss_134.winNo = 1;
                    fn_1_2720();
                    break;
            }
        }
        HuPrcVSleep();
    }
}

/* Older object version of fn_1_7C4; unused. The scene functions take no argument. */
void fn_1_858(OMOBJ *obj)
{
    fn_1_9590(GACHI_PAD_HUMAN, 0);
    if (lbl_1_bss_2CC == 0) {
        obj->objFunc = (OMOBJFUNC)fn_1_1474;
    } else {
        switch (fn_1_59BC()) {
            case 0:
                lbl_1_bss_134.winNo = -1;
                obj->objFunc = (OMOBJFUNC)fn_1_4438;
                break;
            case 1:
                lbl_1_bss_134.winNo = 0;
                obj->objFunc = (OMOBJFUNC)fn_1_2720;
                break;
            case -1:
                lbl_1_bss_134.winNo = 1;
                obj->objFunc = (OMOBJFUNC)fn_1_2720;
                break;
        }
    }
}

/* Resets the saved work and the line-up. */
void fn_1_934(void)
{
    s32 i;

    for (i = 0; i < 256; i++) {
        MgModeWork[i] = 0;
    }
    for (i = 0; i < GACHI_PLAYER_MAX; i++) {
        lbl_1_bss_25.player[i] = i;
    }
    for (i = 0; i < GACHI_LOSER_MAX; i++) {
        lbl_1_bss_25.loser[i] = GACHI_NONE;
    }
    lbl_1_bss_25.winCnt = 0;
    for (i = 0; i < 16; i++) {
        lbl_1_bss_25.unk8[i] = GACHI_NONE;
    }
}

/* Offsets in MgModeWork; the line-up (GACHI_ORDER) is at 0. */
#define GACHI_SAVE_MG_CUR 0x64
#define GACHI_SAVE_MG_NUM 0x65
#define GACHI_SAVE_MG_LIST 0x66

/* New game: resets everything. Back from a minigame: restores the line-up and steps to the next minigame. */
void fn_1_9F8(void)
{
    s32 i;
    s32 ofs;

    if (lbl_1_bss_2CC == 0) {
        fn_1_934();
        fn_1_5ACC();
    } else {
        memcpy(&lbl_1_bss_25, MgModeWork, sizeof(GACHI_ORDER));
        lbl_1_bss_5 = MgModeWork[GACHI_SAVE_MG_CUR];
        lbl_1_bss_4 = MgModeWork[GACHI_SAVE_MG_NUM];
        lbl_1_bss_5++;
        OSReport("%d\n", lbl_1_bss_5);
        if (lbl_1_bss_5 >= lbl_1_bss_4) {
            fn_1_5ACC();
        }
        /* Also overwrites a list fn_1_5ACC just made with the saved one. */
        for (i = 0, ofs = GACHI_SAVE_MG_LIST; i < lbl_1_bss_4; i++) {
            lbl_1_bss_3D[i] = MgModeWork[ofs++];
        }
    }
}

/* Saves the line-up and the minigame list to MgModeWork. */
void fn_1_BEC(void)
{
    s32 i;
    s32 ofs;

    memcpy(MgModeWork, &lbl_1_bss_25, sizeof(GACHI_ORDER));
    MgModeWork[GACHI_SAVE_MG_CUR] = lbl_1_bss_5;
    MgModeWork[GACHI_SAVE_MG_NUM] = lbl_1_bss_4;
    for (i = 0, ofs = GACHI_SAVE_MG_LIST; i < lbl_1_bss_4; i++) {
        MgModeWork[ofs++] = lbl_1_bss_3D[i];
    }
}

#define HU3D_CAM0 1 /* camera bits */
#define HU3D_CAM1 2
#define HU3D_ATTR_DISPOFF 1

/* Cameras, light, shadow, stage models and camera motions. */
void fn_1_CAC(void)
{
    s32 i;
    HU3D_MODELID mdlId;
    HU3D_LIGHTID lightId;
    HuVecF shadowPos = { 0.0f, 3000.0f, 0.0f };
    HuVecF shadowUp = { 0.0f, 1.0f, 0.0f };
    HuVecF shadowTarget = { 0.0f, 0.0f, -1000.0f };
    HuVecF lightPos = { -20.0f, 100.0f, -40.0f };
    HuVecF lightDir = { -0.4f, -0.8f, -0.8f };
    GXColor lightColor = { 192, 192, 192, 192 };

    Hu3DCameraCreate(HU3D_CAM0);
    Hu3DCameraViewportSet(HU3D_CAM0, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraPerspectiveSet(HU3D_CAM0, 20.0f, 60.0f, 25000.0f, 1.2f);
    Hu3DCameraPosSet(HU3D_CAM1, 0.0f, 1000.0f, 5000.0f, 0.0f, 1.0f, 0.0f, 0.0f, 100.0f, -500.0f);
    Hu3DCameraCreate(HU3D_CAM1);
    Hu3DCameraViewportSet(HU3D_CAM1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraPerspectiveSet(HU3D_CAM1, 20.0f, 60.0f, 25000.0f, 1.2f);
    Hu3DCameraPosSet(HU3D_CAM0, 0.0f, 1000.0f, 5000.0f, 0.0f, 1.0f, 0.0f, 0.0f, 100.0f, -500.0f);
    lightId = Hu3DGLightCreateV(&lightPos, &lightDir, &lightColor);
    Hu3DGLightStaticSet(lightId, TRUE);
    Hu3DGLightInfinitytSet(lightId);
    Hu3DShadowCreate(30.0f, 20.0f, 5000.0f);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    for (i = 0; i < GACHI_MDL_MAX; i++) {
        mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_0[i].dataNum, HU_MEMNUM_OVL, 2));
        Hu3DModelPosSetV(mdlId, &lbl_1_data_0[i].pos);
        Hu3DModelAttrSet(mdlId, lbl_1_data_0[i].attr);
        lbl_1_bss_134.mdlId[i] = mdlId;
        Hu3DModelCameraSet(mdlId, HU3D_CAM0);
        if (i == 2) {
            Hu3DMotionSpeedSet(mdlId, 0.1f);
        }
    }
    for (i = 0; i < GACHI_CAMERA_MOT_MAX; i++) {
        lbl_1_bss_134.cameraMotId[i] = Hu3DMotionCreate(HuDataSelHeapReadNum(lbl_1_data_E0[i], HU_MEMNUM_OVL, 2));
    }
}

/* Player models and motions. */
void fn_1_1114(void)
{
    s32 i;
    s16 charNo;
    s32 j;
    HU3D_MODELID mdlId;
    HU3D_MOTIONID motId;

    for (i = 0; i < GACHI_PLAYER_MAX; i++) {
        charNo = GwPlayerConf[i].charNo;
        lbl_1_bss_134.player[i].charNo = charNo;
        if (charNo == 3) {
            mdlId = CharModelCreate(charNo, 8);
            lbl_1_bss_134.player[i].mdlId = mdlId;
        } else if (charNo == 2 || charNo == 5 || charNo == 4) {
            mdlId = CharModelCreate(charNo, 4);
            lbl_1_bss_134.player[i].mdlId = mdlId;
        } else {
            mdlId = CharModelCreate(charNo, 16);
            lbl_1_bss_134.player[i].mdlId = mdlId;
        }
        lbl_1_bss_134.player[i].iscom = GwPlayerConf[i].iscom;
        lbl_1_bss_134.player[i].padNo = GwPlayerConf[i].padNo;
        for (j = 0; j < GACHI_PLAYER_MOT_MAX; j++) {
            lbl_1_bss_134.player[i].motId[j] = motId = CharMotionCreate(charNo, lbl_1_data_12C[j]);
        }
    }
}

/* Guide model and motions. */
void fn_1_12D4(void)
{
    s32 i;
    HU3D_MODELID mdlId;

    mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(0x40000, HU_MEMNUM_OVL, 2));
    lbl_1_bss_134.guide.mdlId = mdlId;
    for (i = 0; i < GACHI_GUIDE_MOT_MAX; i++) {
        lbl_1_bss_134.guide.motId[i] = Hu3DJointMotion(mdlId, HuDataSelHeapReadNum(lbl_1_data_C4[i], HU_MEMNUM_OVL, 2));
    }
    Hu3DModelCameraSet(mdlId, HU3D_CAM0);
    Hu3DMotionSet(mdlId, lbl_1_bss_134.guide.motId[0]);
}

/* Guide object init. */
/* Main process: one scene function per frame, picked by how the overlay was entered and who won. */
void fn_1_1398(OMOBJ *obj)
{
    obj->objFunc = fn_1_13A8;
}

/* Guide object update: back to the idle motion when a talk motion ended. */
void fn_1_13A8(OMOBJ *obj)
{
    if (lbl_1_bss_134.guide.talkF) {
        f32 maxTime = Hu3DMotionMaxTimeGet(lbl_1_bss_134.guide.mdlId);

        if (Hu3DMotionTimeGet(lbl_1_bss_134.guide.mdlId) >= maxTime) {
            Hu3DMotionShiftSet(lbl_1_bss_134.guide.mdlId, lbl_1_bss_134.guide.motId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            lbl_1_bss_134.guide.talkF = FALSE;
        }
    }
}

/* Scene A: opening and first duel. */
void fn_1_1474(void)
{
    s32 i;
    s32 choice;

    switch (lbl_1_bss_134.state) {
        case 0:
            fn_1_51A0();
            WipeCreate(WIPE_MODE_IN, 0, 30);
            lbl_1_bss_134.state++;
            break;
        case 1:
            if (!WipeCheckEnd()) {
                lbl_1_bss_134.seNo = HuAudFXPlay(0x3CA);
                HuAudFXPlay(0x3CC);
                fn_1_A92C(TRUE);
                lbl_1_bss_10 = FALSE;
                lbl_1_bss_134.state++;
            }
            break;
        case 2:
            if (Hu3DMotionEndCheck(lbl_1_bss_134.cameraMdlId)) {
                Hu3DModelAttrSet(lbl_1_bss_134.mdlId[4], HU3D_ATTR_DISPOFF);
                Hu3DModelAttrReset(lbl_1_bss_134.mdlId[3], HU3D_ATTR_DISPOFF);
                Hu3DModelAttrSet(lbl_1_bss_134.mdlId[3], HU3D_MOTATTR_LOOP);
                for (i = 0; i < GACHI_PLAYER_MAX; i++) {
                    CharMotionSet(lbl_1_bss_134.player[i].charNo, lbl_1_bss_134.player[i].motId[2]);
                    Hu3DModelAttrReset(lbl_1_bss_134.player[i].mdlId, HU3D_MOTATTR_LOOP);
                }
                lbl_1_bss_134.state++;
            }
            if (Hu3DMotionTimeGet(lbl_1_bss_134.cameraMdlId) >= 150.0f && !lbl_1_bss_10) {
                lbl_1_bss_10 = TRUE;
                HuAudFXPlay(0x3C7);
                fn_1_82E0();
                for (i = 0; i < GACHI_PLAYER_MAX; i++) {
                    if (lbl_1_bss_134.player[i].iscom == 0) {
                        omVibrate(lbl_1_bss_134.player[i].padNo, 20, 7, 3);
                    }
                }
            }
            if (Hu3DMotionTimeGet(lbl_1_bss_134.cameraMdlId) >= 150.0f) {
                fn_1_8470();
            }
            break;
        case 3:
            fn_1_8470();
            fn_1_605C();
            if (fn_1_6368()) {
                lbl_1_bss_134.state++;
            }
            break;
        case 4: {
            f32 time;

            fn_1_8470();
            time = CharMotionTimeGet(lbl_1_bss_134.player[0].charNo);
            if (CharMotionMaxTimeGet(lbl_1_bss_134.player[0].charNo) <= time) {
                for (i = 0; i < GACHI_PLAYER_MAX; i++) {
                    CharMotionShiftSet(lbl_1_bss_134.player[i].charNo, lbl_1_bss_134.player[i].motId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                }
                lbl_1_bss_134.state++;
            }
            break;
        }
        case 5:
            fn_1_8470();
            if (lbl_1_bss_134.guide.time >= lbl_1_bss_134.guide.timeMax) {
                lbl_1_bss_134.bgmNo = HuAudBGMPlay(0x28);
                fn_1_9590(GACHI_PAD_HUMAN, 0);
                fn_1_C0(1);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(0), 1, 0, 1);
                fn_1_9B90();
                lbl_1_bss_134.state++;
            }
            break;
        case 6:
            fn_1_C0(2);
            fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(1), 1, 0, 1);
            choice = fn_1_9C3C(1, -1);
            if (choice == -1) {
                fn_1_C0(3);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(2), 1, 0, 1);
                choice = fn_1_9C3C(1, 1);
                if (choice == 0) {
                    lbl_1_bss_134.state = GACHI_STATE_QUIT;
                }
            } else if (choice == 0) {
                lbl_1_bss_134.state++;
            } else {
                lbl_1_bss_134.state += 2;
            }
            break;
        case 7:
            fn_1_C0(2);
            fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(0xE), 1, 0, 1);
            fn_1_9B90();
            lbl_1_bss_134.time = 0;
            lbl_1_bss_134.state++;
            break;
        case 8:
            if (++lbl_1_bss_134.time >= 10) {
                for (i = 0; i < GACHI_PLAYER_MAX; i++) {
                    CharMotionSet(lbl_1_bss_134.player[i].charNo, lbl_1_bss_134.player[i].motId[1]);
                    Hu3DMotionSpeedSet(lbl_1_bss_134.player[i].mdlId, 0.2f);
                    Hu3DModelAttrSet(lbl_1_bss_134.player[i].mdlId, HU3D_MOTATTR_LOOP);
                }
                lbl_1_bss_134.state++;
            }
            break;
        case 9:
            fn_1_9FDC(GACHI_WIN_MESS, lbl_1_data_168[lbl_1_bss_134.player[0].charNo], 0);
            fn_1_9FDC(GACHI_WIN_MESS, lbl_1_data_168[lbl_1_bss_134.player[1].charNo], 1);
            fn_1_C0(1);
            fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(3), 1, 0, 1);
            lbl_1_bss_134.state++;
            break;
        case 10:
            if (fn_1_7FF4()) {
                lbl_1_bss_134.state++;
            }
            break;
        case 11:
            fn_1_9B90();
            fn_1_9A64();
            lbl_1_bss_134.state++;
            break;
        case 12:
            for (i = 0; i < 2; i++) {
                CharMotionShiftSet(lbl_1_bss_134.player[i].charNo, lbl_1_bss_134.player[i].motId[12], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                if (lbl_1_bss_134.player[i].iscom == 0) {
                    omVibrate(lbl_1_bss_134.player[i].padNo, 20, 4, 4);
                }
            }
            lbl_1_bss_1C = HuAudFXPlay(0x3C8);
            Hu3DModelAttrReset(lbl_1_bss_134.mdlId[6], HU3D_ATTR_DISPOFF);
            Hu3DModelAttrSet(lbl_1_bss_134.mdlId[6], HU3D_MOTATTR_LOOP);
            Hu3DMotionTimeSet(lbl_1_bss_134.mdlId[6], 0.0f);
            lbl_1_bss_134.state++;
            break;
        case 13:
            if (lbl_1_bss_134.time++ > 60) {
                lbl_1_bss_134.time = 0;
                lbl_1_bss_134.state++;
            }
            break;
        case 14:
            fn_1_9590(GACHI_PAD_HUMAN, 0);
            fn_1_C0(2);
            fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(4), 1, 0, 1);
            fn_1_9B90();
            fn_1_8818(0);
            lbl_1_bss_134.state++;
            break;
        case 15:
            if (lbl_1_bss_134.time++ >= 120) {
                fn_1_8818(2);
                HuPrcSleep(60);
                fn_1_C0(2);
                fn_1_9590(GACHI_PAD_HUMAN, 0);
                fn_1_9FDC(GACHI_WIN_MESS, MgDataTbl[lbl_1_bss_3D[lbl_1_bss_5]].nameMes, 0);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(5), 1, 0, 1);
                fn_1_9B90();
                lbl_1_bss_134.state++;
            }
            break;
        case 16:
            if (lbl_1_bss_134.player[lbl_1_bss_25.player[0]].iscom == 0 || lbl_1_bss_134.player[lbl_1_bss_25.player[1]].iscom == 0) {
                fn_1_9590(GACHI_PAD_HUMAN, 0);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(6), 1, 0, 1);
                choice = fn_1_9C3C(1, -1);
                if (choice == -1 || choice == 1) {
                    fn_1_C0(3);
                    fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(2), 1, 0, 1);
                    choice = fn_1_9C3C(1, -1);
                    if (choice == 0) {
                        lbl_1_bss_134.state = GACHI_STATE_QUIT;
                    }
                } else if (choice == 0) {
                    lbl_1_bss_134.state = GACHI_STATE_START_MG;
                    lbl_1_bss_134.time = 0;
                    GWMgInstDispSet(FALSE);
                    fn_1_9A64();
                    fn_1_8818(1);
                } else {
                    GWMgInstDispSet(TRUE);
                    lbl_1_bss_134.state = GACHI_STATE_START_MG;
                    lbl_1_bss_134.time = 0;
                    fn_1_9A64();
                    fn_1_8818(1);
                }
            } else {
                fn_1_9590(GACHI_PAD_HUMAN, 0);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(0xF), 1, 0, 1);
                choice = fn_1_9C3C(1, -1);
                if (choice == -1 || choice == 1) {
                    fn_1_C0(3);
                    fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(2), 1, 0, 1);
                    choice = fn_1_9C3C(1, -1);
                    if (choice == 0) {
                        lbl_1_bss_134.state = GACHI_STATE_QUIT;
                    }
                } else if (choice == 0) {
                    lbl_1_bss_134.state = GACHI_STATE_START_MG;
                    lbl_1_bss_134.time = 0;
                    GWMgInstDispSet(FALSE);
                    fn_1_9A64();
                    fn_1_8818(1);
                } else {
                    GWMgInstDispSet(FALSE);
                    lbl_1_bss_134.state = GACHI_STATE_SKIP_MG;
                    lbl_1_bss_134.time = 0;
                    fn_1_9A64();
                    fn_1_8818(1);
                }
            }
            break;
        case GACHI_STATE_QUIT:
            fn_1_9A64();
            fn_1_124(1);
            break;
        case GACHI_STATE_SKIP_MG:
            if (lbl_1_bss_134.time++ == 30) {
                for (i = 0; i < GACHI_PLAYER_MAX; i++) {
                    GwPlayerConf[i].grp = 2;
                }
                for (i = 0; i < 2; i++) {
                    fn_1_0(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo);
                    CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo,
                        lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[6], 0.0f, 8.0f, 0);
                    GwPlayerConf[lbl_1_bss_25.player[i]].grp = i;
                }
            }
            if (lbl_1_bss_134.time >= 120) {
                fn_1_2F4(lbl_1_bss_25.player[0], GwPlayerConf[lbl_1_bss_25.player[0]].dif, lbl_1_bss_25.player[1],
                    GwPlayerConf[lbl_1_bss_25.player[1]].dif);
                lbl_1_bss_134.state = 999;
            }
            break;
        case GACHI_STATE_START_MG:
            if (lbl_1_bss_134.time++ == 30) {
                for (i = 0; i < GACHI_PLAYER_MAX; i++) {
                    GwPlayerConf[i].grp = 2;
                }
                for (i = 0; i < 2; i++) {
                    fn_1_0(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo);
                    CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo,
                        lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[6], 0.0f, 8.0f, 0);
                    GwPlayerConf[lbl_1_bss_25.player[i]].grp = i;
                }
            }
            if (lbl_1_bss_134.time >= 120) {
                fn_1_1B8();
            }
            break;
    }
}

/* Scene B: back from a minigame with a winner. The loser falls, the line moves up and the next duel starts;
 * a champion change first lets the older losers climb back, three wins in a row end the mode. One frame per call. */
void fn_1_2720(void)
{
    u8 winPlayer = lbl_1_bss_25.player[lbl_1_bss_134.winNo];
    u8 losePlayer = lbl_1_bss_25.player[1 - lbl_1_bss_134.winNo];
    s32 choice;
    s32 i;

    switch (lbl_1_bss_134.state) {
        case 0:
            fn_1_5538();
            WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
            while (WipeCheckEnd()) {
                HuPrcVSleep();
            }
            lbl_1_bss_134.seNo = HuAudFXPlay(0x3CA);
            HuAudFXPlay(0x3B3);
            fn_1_A92C(TRUE);
            OSReport("win:%d lose:%d\n", winPlayer, losePlayer);
            CharMotionShiftSet(lbl_1_bss_134.player[winPlayer].charNo, lbl_1_bss_134.player[winPlayer].motId[13], 0.0f, 8.0f, 0);
            CharMotionShiftSet(
                lbl_1_bss_134.player[losePlayer].charNo, lbl_1_bss_134.player[losePlayer].motId[11], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            lbl_1_bss_134.state++;
            /* fallthrough */
        case 1:
            fn_1_9590(GACHI_PAD_PLAYER, lbl_1_bss_25.player[lbl_1_bss_134.winNo]);
            fn_1_9FDC(GACHI_WIN_MESS, lbl_1_data_168[lbl_1_bss_134.player[lbl_1_bss_25.player[lbl_1_bss_134.winNo]].charNo], 0);
            fn_1_C0(1);
            fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(7), 1, 0, TRUE);
            fn_1_9B90();
            fn_1_9A64();
            for (i = 0; i < GACHI_PLAYER_MAX; i++) {
                CharModelVoiceVolSet(lbl_1_bss_134.player[i].charNo, 0x7F);
            }
            lbl_1_bss_134.state++;
            break;
        case 2:
            if (CharMotionTimeGet(lbl_1_bss_134.player[winPlayer].charNo)
                < CharMotionMaxTimeGet(lbl_1_bss_134.player[winPlayer].charNo)) {
                break;
            }
            CharMotionShiftSet(
                lbl_1_bss_134.player[losePlayer].charNo, lbl_1_bss_134.player[losePlayer].motId[10], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId, 1.0f);
            Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId2, 1.0f);
            fn_1_70D0(0, losePlayer);
            lbl_1_bss_134.state++;
            break;
        case 3:
            if (fn_1_7380(losePlayer)) {
                fn_1_70D0(1, losePlayer);
                lbl_1_bss_134.state++;
            }
            break;
        case 4:
            if (fn_1_7380(losePlayer)) {
                CharMotionShiftSet(
                    lbl_1_bss_134.player[losePlayer].charNo, lbl_1_bss_134.player[losePlayer].motId[5], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                CharMotionShiftSet(
                    lbl_1_bss_134.player[winPlayer].charNo, lbl_1_bss_134.player[winPlayer].motId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                if (lbl_1_bss_134.winNo == 1 && lbl_1_bss_25.winCnt != 0) {
                    fn_1_5F20();
                }
                lbl_1_bss_134.time = 0;
                lbl_1_bss_134.state++;
            }
            break;
        case 5:
            if (Hu3DMotionTimeGet(lbl_1_bss_134.cameraMdlId) == 120.0f) {
                Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId, 0.0f);
                Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId2, 0.0f);
                if (lbl_1_bss_134.winNo == 1 && lbl_1_bss_25.winCnt != 0) {
                    if (lbl_1_bss_134.time++ > 20) {
                        lbl_1_bss_134.state++;
                        lbl_1_bss_134.time = 0;
                    }
                } else if (lbl_1_bss_134.time++ > 60) {
                    fn_1_5ECC(losePlayer);
                    Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId, 1.0f);
                    Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId2, 1.0f);
                    lbl_1_bss_134.state = 0x14;
                }
            }
            break;
        case 6:
            lbl_1_bss_134.state++;
            break;
        /* 7 to 11: the older losers (one or two) jump back up to the end of the line. */
        case 7:
            fn_1_775C(0, lbl_1_bss_25.loser[0]);
            lbl_1_bss_134.state++;
            break;
        case 8:
            if (fn_1_7984(lbl_1_bss_25.loser[0])) {
                fn_1_775C(1, lbl_1_bss_25.loser[0]);
                if (lbl_1_bss_21 > 1) {
                    fn_1_775C(0, lbl_1_bss_25.loser[1]);
                } else {
                    Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId, 1.5f);
                    Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId2, 1.5f);
                }
                lbl_1_bss_134.state++;
            }
            break;
        case 9:
            if (lbl_1_bss_21 > 1) {
                fn_1_7984(lbl_1_bss_25.loser[1]);
            }
            if (fn_1_7984(lbl_1_bss_25.loser[0])) {
                fn_1_775C(2, lbl_1_bss_25.loser[0]);
                if (lbl_1_bss_21 > 1) {
                    fn_1_775C(1, lbl_1_bss_25.loser[1]);
                    Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId, 1.5f);
                    Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId2, 1.5f);
                }
                lbl_1_bss_134.state++;
            }
            break;
        case 10:
            if (lbl_1_bss_21 > 1) {
                fn_1_7984(lbl_1_bss_25.loser[1]);
            }
            if (fn_1_7984(lbl_1_bss_25.loser[0])) {
                if (lbl_1_bss_21 > 1) {
                    CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.loser[0]].charNo,
                        lbl_1_bss_134.player[lbl_1_bss_25.loser[0]].motId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    fn_1_775C(2, lbl_1_bss_25.loser[1]);
                    lbl_1_bss_134.state++;
                } else {
                    for (i = 0; i < GACHI_LOSER_MAX; i++) {
                        lbl_1_bss_25.loser[i] = GACHI_NONE;
                    }
                    lbl_1_bss_25.winCnt = 0;
                    fn_1_5ECC(losePlayer);
                    lbl_1_bss_134.state = 0x14;
                }
            }
            break;
        case 11:
            if (fn_1_7984(lbl_1_bss_25.loser[1])) {
                for (i = 0; i < GACHI_LOSER_MAX; i++) {
                    lbl_1_bss_25.loser[i] = GACHI_NONE;
                }
                lbl_1_bss_25.winCnt = 0;
                fn_1_5ECC(losePlayer);
                lbl_1_bss_134.state = 0x14;
            }
            break;
        case 0x14:
            if (Hu3DMotionMaxTimeGet(lbl_1_bss_134.cameraMdlId) <= Hu3DMotionTimeGet(lbl_1_bss_134.cameraMdlId)) {
                if (lbl_1_bss_25.winCnt >= 2 && lbl_1_bss_134.winNo == 0) {
                    /* third win in a row */
                    fn_1_A92C(FALSE);
                    Hu3DMotionShiftSet(lbl_1_bss_134.guide.mdlId, lbl_1_bss_134.guide.motId[3], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    fn_1_9590(GACHI_PAD_HUMAN, 0);
                    fn_1_C0(2);
                    fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(0xB), 1, 0, FALSE);
                    fn_1_9B90();
                }
                fn_1_6430();
                lbl_1_bss_134.state++;
            }
            break;
        case 0x15:
            if (fn_1_69AC()) {
                if (lbl_1_bss_25.winCnt >= 3) {
                    fn_1_9A64();
                    lbl_1_bss_134.state = GACHI_STATE_CHAMP;
                } else {
                    lbl_1_bss_134.state++;
                }
            }
            break;
        case 0x16:
            for (i = 0; i < 2; i++) {
                CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo,
                    lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[12], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                if (lbl_1_bss_134.player[lbl_1_bss_25.player[i]].iscom == 0) {
                    omVibrate(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].padNo, 20, 4, 4);
                }
            }
            lbl_1_bss_1C = HuAudFXPlay(0x3C8);
            Hu3DModelAttrReset(lbl_1_bss_134.mdlId[6], 1); /* show */
            Hu3DModelAttrSet(lbl_1_bss_134.mdlId[6], HU3D_MOTATTR_LOOP);
            Hu3DMotionTimeSet(lbl_1_bss_134.mdlId[6], 0.0f);
            fn_1_9590(GACHI_PAD_HUMAN, 0);
            fn_1_9FDC(GACHI_WIN_MESS, lbl_1_data_168[lbl_1_bss_134.player[lbl_1_bss_25.player[0]].charNo], 0);
            fn_1_9FDC(GACHI_WIN_MESS, lbl_1_data_168[lbl_1_bss_134.player[lbl_1_bss_25.player[1]].charNo], 1);
            fn_1_C0(1);
            fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(9), 1, 0, TRUE);
            fn_1_9B90();
            if (lbl_1_bss_25.winCnt >= 2) {
                fn_1_C0(1);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(0xA), 1, 0, TRUE);
                fn_1_9B90();
            }
            fn_1_9A64();
            lbl_1_bss_134.time = 0;
            lbl_1_bss_134.state++;
            break;
        case 0x17:
            if (lbl_1_bss_134.time++ > 60) {
                lbl_1_bss_134.time = 0;
                fn_1_9590(GACHI_PAD_HUMAN, 0);
                fn_1_C0(2);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(4), 1, 0, TRUE);
                fn_1_9B90();
                fn_1_8818(0);
                lbl_1_bss_134.state++;
            }
            break;
        case 0x18:
            if (lbl_1_bss_134.time++ >= 120) {
                fn_1_8818(2);
                HuPrcSleep(60);
                fn_1_C0(2);
                fn_1_9590(GACHI_PAD_HUMAN, 0);
                fn_1_9FDC(GACHI_WIN_MESS, MgDataTbl[lbl_1_bss_3D[lbl_1_bss_5]].nameMes, 0);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(5), 1, 0, TRUE);
                fn_1_9B90();
                lbl_1_bss_134.state++;
            }
            break;
        case 0x19:
            if (lbl_1_bss_134.player[lbl_1_bss_25.player[0]].iscom == 0 || lbl_1_bss_134.player[lbl_1_bss_25.player[1]].iscom == 0) {
                fn_1_C0(2);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(6), 1, 0, TRUE);
                choice = fn_1_9C3C(TRUE, -1);
                if (choice == -1 || choice == 1) {
                    fn_1_C0(3);
                    fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(2), 1, 0, TRUE);
                    choice = fn_1_9C3C(TRUE, -1);
                    if (choice == 0) {
                        lbl_1_bss_134.state = GACHI_STATE_QUIT;
                    }
                } else if (choice == 0) {
                    lbl_1_bss_134.state = GACHI_STATE_START_MG;
                    lbl_1_bss_134.time = 0;
                    GWMgInstDispSet(FALSE);
                    fn_1_9A64();
                    fn_1_8818(1);
                } else {
                    GWMgInstDispSet(TRUE);
                    lbl_1_bss_134.state = GACHI_STATE_START_MG;
                    lbl_1_bss_134.time = 0;
                    fn_1_9A64();
                    fn_1_8818(1);
                }
            } else {
                fn_1_9590(GACHI_PAD_HUMAN, 0);
                fn_1_9FDC(GACHI_WIN_MESS, MgDataTbl[lbl_1_bss_3D[lbl_1_bss_5]].nameMes, 0);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(0xF), 1, 0, TRUE);
                choice = fn_1_9C3C(TRUE, -1);
                if (choice == -1 || choice == 1) {
                    fn_1_C0(3);
                    fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(2), 1, 0, TRUE);
                    choice = fn_1_9C3C(TRUE, -1);
                    if (choice == 0) {
                        lbl_1_bss_134.state = GACHI_STATE_QUIT;
                    }
                } else if (choice == 0) {
                    lbl_1_bss_134.state = GACHI_STATE_START_MG;
                    lbl_1_bss_134.time = 0;
                    GWMgInstDispSet(FALSE);
                    fn_1_9A64();
                    fn_1_8818(1);
                } else {
                    GWMgInstDispSet(FALSE);
                    lbl_1_bss_134.state = GACHI_STATE_SKIP_MG;
                    lbl_1_bss_134.time = 0;
                    fn_1_9A64();
                    fn_1_8818(1);
                }
            }
            break;
        case GACHI_STATE_QUIT:
            fn_1_9A64();
            fn_1_124(1);
            break;
        case GACHI_STATE_SKIP_MG:
            if (lbl_1_bss_134.time++ == 30) {
                for (i = 0; i < GACHI_PLAYER_MAX; i++) {
                    GwPlayerConf[i].grp = 2;
                }
                for (i = 0; i < 2; i++) {
                    fn_1_0(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo);
                    CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo,
                        lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[6], 0.0f, 8.0f, 0);
                    GwPlayerConf[lbl_1_bss_25.player[i]].grp = i;
                }
            }
            if (lbl_1_bss_134.time >= 120) {
                fn_1_2F4(lbl_1_bss_25.player[0], GwPlayerConf[lbl_1_bss_25.player[0]].dif, lbl_1_bss_25.player[1],
                    GwPlayerConf[lbl_1_bss_25.player[1]].dif);
                lbl_1_bss_134.state = 999;
            }
            break;
        case GACHI_STATE_START_MG:
            if (lbl_1_bss_134.time++ == 30) {
                for (i = 0; i < GACHI_PLAYER_MAX; i++) {
                    GwPlayerConf[i].grp = 2;
                }
                for (i = 0; i < 2; i++) {
                    fn_1_0(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo);
                    CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo,
                        lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[6], 0.0f, 8.0f, 0);
                    GwPlayerConf[lbl_1_bss_25.player[i]].grp = i;
                }
            }
            if (lbl_1_bss_134.time >= 120) {
                fn_1_1B8();
            }
            break;
        case GACHI_STATE_CHAMP:
            Hu3DModelAttrReset(lbl_1_bss_134.mdlId[5], 1); /* show */
            Hu3DMotionTimeSet(lbl_1_bss_134.mdlId[5], 0.0f);
            Hu3DModelKill(lbl_1_bss_134.cameraMdlId);
            lbl_1_bss_134.cameraMdlId = Hu3DModelCameraCreate(lbl_1_bss_134.cameraMotId[2], 1);
            HuAudSStreamFadeOut(lbl_1_bss_134.bgmNo, 500);
            Hu3DCameraMotionStart(lbl_1_bss_134.cameraMdlId, 1);
            HuAudFXPlay(0x3CB);
            lbl_1_bss_134.time = 0;
            lbl_1_bss_134.state++;
            break;
        case 0x12D:
            if (Hu3DMotionTimeGet(lbl_1_bss_134.mdlId[5]) >= Hu3DMotionMaxTimeGet(lbl_1_bss_134.mdlId[5])) {
                omVibrate(lbl_1_bss_134.player[lbl_1_bss_25.player[0]].padNo, 20, 20, 0);
                lbl_1_bss_134.gmesId = GMesCreate(4, 3, lbl_1_bss_134.player[lbl_1_bss_25.player[0]].charNo, -1, -1, -1, -1, -1, -1, -1);
                CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[0]].charNo,
                    lbl_1_bss_134.player[lbl_1_bss_25.player[0]].motId[7], 0.0f, 8.0f, 0);
                fn_1_9FDC(GACHI_WIN_MESS, lbl_1_data_168[lbl_1_bss_134.player[lbl_1_bss_25.player[0]].charNo], 0);
                fn_1_C0(1);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(0xC), 1, 0, FALSE);
                lbl_1_bss_134.bgmNo = HuAudBGMPlay(0x30);
                fn_1_9B90();
                lbl_1_bss_134.state++;
            }
            break;
        case 0x12E:
            lbl_1_bss_134.state++;
            break;
        case 0x12F:
            if (Hu3DMotionTimeGet(lbl_1_bss_134.mdlId[5]) >= Hu3DMotionMaxTimeGet(lbl_1_bss_134.mdlId[5])
                && GMesStatGet(lbl_1_bss_134.gmesId) == 0) {
                fn_1_9590(GACHI_PAD_HUMAN, 0);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(0xD), 1, 0, TRUE);
                choice = fn_1_9C3C(TRUE, -1);
                if (choice == 0) {
                    lbl_1_bss_134.state += 2; /* GACHI_STATE_CHAMP_RETRY */
                } else {
                    Hu3DMotionSet(lbl_1_bss_134.guide.mdlId, lbl_1_bss_134.guide.motId[6]);
                    Hu3DModelAttrSet(lbl_1_bss_134.guide.mdlId, HU3D_MOTATTR_LOOP);
                    lbl_1_bss_134.state++; /* GACHI_STATE_CHAMP_QUIT */
                }
                fn_1_9A64();
            }
            break;
        case GACHI_STATE_CHAMP_QUIT:
            fn_1_124(1);
            break;
        case GACHI_STATE_CHAMP_RETRY:
            fn_1_124(0);
            break;
    }
}

/* Scene C, back from a minigame that ended in a draw: message 8, then the same two players duel again.
 * State machine on GACHI_WORK.state, run once per frame by fn_1_7C4. */
void fn_1_4438(void)
{
    s32 i;
    s32 choice;

    switch (lbl_1_bss_134.state) {
        case 0:
            fn_1_5538();
            HuAudFXPlay(0x3B2);
            for (i = 0; i < 2; i++) {
                CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo,
                    lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[8], 0.0f, 8.0f, 0);
                Hu3DModelRotSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].mdlId, 0.0f, 90.0f - (180.0f * i), 0.0f);
            }
            WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
            while (WipeCheckEnd()) {
                HuPrcVSleep();
            }
            fn_1_A92C(TRUE);
            lbl_1_bss_134.seNo = HuAudFXPlay(0x3CA);
            lbl_1_bss_134.state++;
            break;
        case 1:
            fn_1_9590(GACHI_PAD_HUMAN, 0);
            fn_1_C0(3);
            fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(8), 1, 0, 1);
            fn_1_9B90();
            fn_1_9A64();
            lbl_1_bss_134.state++;
            break;
        case 2:
            /* Both duelists get ready, with the duel start effect. */
            if (lbl_1_bss_134.time++ >= 30) {
                for (i = 0; i < 2; i++) {
                    CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo,
                        lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[12], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    if (lbl_1_bss_134.player[lbl_1_bss_25.player[i]].iscom == 0) {
                        omVibrate(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].padNo, 20, 4, 4);
                    }
                }
                lbl_1_bss_1C = HuAudFXPlay(0x3C8);
                Hu3DModelAttrReset(lbl_1_bss_134.mdlId[6], 1);
                Hu3DModelAttrSet(lbl_1_bss_134.mdlId[6], HU3D_MOTATTR_LOOP);
                Hu3DMotionTimeSet(lbl_1_bss_134.mdlId[6], 0.0f);
                lbl_1_bss_134.state++;
                lbl_1_bss_134.time = 0;
            }
            break;
        case 3:
            if (lbl_1_bss_134.time++ > 60) {
                lbl_1_bss_134.time = 0;
                lbl_1_bss_134.state++;
            }
            break;
        case 4:
            fn_1_C0(2);
            fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(4), 1, 0, 1);
            fn_1_9B90();
            fn_1_8818(0);
            lbl_1_bss_134.state++;
            break;
        case 5:
            /* The roulette stops on the minigame. */
            if (lbl_1_bss_134.time++ >= 120) {
                fn_1_8818(2);
                HuAudFXPlay(0x3AC);
                HuPrcSleep(60);
                fn_1_C0(2);
                fn_1_9590(GACHI_PAD_HUMAN, 0);
                fn_1_9FDC(GACHI_WIN_MESS, MgDataTbl[lbl_1_bss_3D[lbl_1_bss_5]].nameMes, 0);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(5), 1, 0, 1);
                fn_1_9B90();
                lbl_1_bss_134.state++;
            }
            break;
        case 6:
            /* Last choice: play. */
            if (lbl_1_bss_134.player[lbl_1_bss_25.player[0]].iscom == 0 || lbl_1_bss_134.player[lbl_1_bss_25.player[1]].iscom == 0) {
                fn_1_C0(2);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(6), 1, 0, 1);
                choice = fn_1_9C3C(TRUE, -1);
                if (choice == -1 || choice == 1) {
                    fn_1_C0(3);
                    fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(2), 1, 0, 1);
                    choice = fn_1_9C3C(TRUE, -1);
                    if (choice == 0) {
                        lbl_1_bss_134.state = GACHI_STATE_QUIT;
                    }
                } else if (choice == 0) {
                    lbl_1_bss_134.state = GACHI_STATE_START_MG;
                    lbl_1_bss_134.time = 0;
                    GwSystem.mgInstDispF = FALSE;
                    fn_1_9A64();
                    fn_1_8818(1);
                } else {
                    GwSystem.mgInstDispF = TRUE;
                    lbl_1_bss_134.state = GACHI_STATE_START_MG;
                    lbl_1_bss_134.time = 0;
                    fn_1_9A64();
                    fn_1_8818(1);
                }
            } else {
                fn_1_9590(GACHI_PAD_HUMAN, 0);
                fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(0xF), 1, 0, 1);
                choice = fn_1_9C3C(TRUE, -1);
                if (choice == -1 || choice == 1) {
                    fn_1_C0(3);
                    fn_1_9D40(GACHI_WIN_MESS, GACHI_MESS(2), 1, 0, 1);
                    choice = fn_1_9C3C(TRUE, -1);
                    if (choice == 0) {
                        lbl_1_bss_134.state = GACHI_STATE_QUIT;
                    }
                } else if (choice == 0) {
                    lbl_1_bss_134.state = GACHI_STATE_START_MG;
                    lbl_1_bss_134.time = 0;
                    GwSystem.mgInstDispF = FALSE;
                    fn_1_9A64();
                    fn_1_8818(1);
                } else {
                    GwSystem.mgInstDispF = FALSE;
                    lbl_1_bss_134.state = GACHI_STATE_SKIP_MG;
                    lbl_1_bss_134.time = 0;
                    fn_1_9A64();
                    fn_1_8818(1);
                }
            }
            break;
        case GACHI_STATE_QUIT:
            fn_1_9A64();
            fn_1_124(1);
            break;
        case GACHI_STATE_SKIP_MG:
            if (lbl_1_bss_134.time++ == 30) {
                for (i = 0; i < 2; i++) {
                    fn_1_0(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo);
                    CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo,
                        lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[6], 0.0f, 8.0f, 0);
                }
            }
            if (lbl_1_bss_134.time >= 120) {
                fn_1_2F4(lbl_1_bss_25.player[0], GwPlayerConf[lbl_1_bss_25.player[0]].dif, lbl_1_bss_25.player[1],
                    GwPlayerConf[lbl_1_bss_25.player[1]].dif);
                lbl_1_bss_134.state = 999;
            }
            break;
        case GACHI_STATE_START_MG:
            if (lbl_1_bss_134.time++ == 30) {
                for (i = 0; i < 2; i++) {
                    fn_1_0(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo);
                    CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo,
                        lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[6], 0.0f, 8.0f, 0);
                }
            }
            if (lbl_1_bss_134.time >= 120) {
                fn_1_1B8();
            }
            break;
    }
}

/* Stage setup of scene A: opening models on, the players 550 above their place objects, camera motion 0. */
void fn_1_51A0(void)
{
    s32 i;
    HuVecF pos;

    Hu3DModelAttrSet(lbl_1_bss_134.mdlId[5], 1);
    Hu3DModelAttrReset(lbl_1_bss_134.mdlId[4], 1);
    Hu3DMotionTimeSet(lbl_1_bss_134.mdlId[4], 0.0f);
    Hu3DModelAttrSet(lbl_1_bss_134.mdlId[3], 1);
    Hu3DModelHookReset(lbl_1_bss_134.mdlId[3]);
    Hu3DModelHookSet(lbl_1_bss_134.mdlId[4], "guide", lbl_1_bss_134.guide.mdlId);
    Hu3DMotionSet(lbl_1_bss_134.guide.mdlId, lbl_1_bss_134.guide.motId[4]);
    Hu3DModelAttrSet(lbl_1_bss_134.guide.mdlId, HU3D_MOTATTR_LOOP);
    Hu3DModelPosSet(lbl_1_bss_134.guide.mdlId, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(lbl_1_bss_134.guide.mdlId, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < GACHI_PLAYER_MAX; i++) {
        Hu3DModelCameraSet(lbl_1_bss_134.player[i].mdlId, 3);
        CharMotionSet(lbl_1_bss_134.player[i].charNo, lbl_1_bss_134.player[i].motId[0]);
        Hu3DModelAttrReset(lbl_1_bss_134.player[i].charNo, HU3D_MOTATTR_LOOP);
        Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i], &pos);
        Hu3DModelPosSet(lbl_1_bss_134.player[i].mdlId, pos.x, 550.0f, 0.0f);
        lbl_1_bss_134.player[i].ofs.x = 0.0f;
        lbl_1_bss_134.player[i].ofs.y = 550.0f;
        lbl_1_bss_134.player[i].ofs.z = 0.0f;
        lbl_1_bss_134.player[i].time = 0;
        lbl_1_bss_134.player[i].hookF = FALSE;
    }
    lbl_1_bss_134.cameraMdlId != -1;
    Hu3DModelAttrSet(lbl_1_bss_134.mdlId[0], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(lbl_1_bss_134.mdlId[1], HU3D_MOTATTR_LOOP);
    lbl_1_bss_134.cameraMdlId = Hu3DModelCameraCreate(lbl_1_bss_134.cameraMotId[0], 1);
    Hu3DCameraMotionStart(lbl_1_bss_134.cameraMdlId, 1);
    lbl_1_bss_134.cameraMdlId2 = Hu3DModelCameraCreate(lbl_1_bss_134.cameraMotId[3], 2);
    Hu3DCameraMotionStart(lbl_1_bss_134.cameraMdlId2, 2);
    Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId2, 0.0f);
}

/* Stage setup of the two return scenes: the line on its place objects, the losers under the fall. */
void fn_1_5538(void)
{
    f32 rotY[GACHI_PLAYER_MAX] = { 0.0f, 0.0f, -90.0f, -90.0f };
    s32 i;

    Hu3DModelAttrSet(lbl_1_bss_134.mdlId[3], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(lbl_1_bss_134.mdlId[3], 1);
    Hu3DModelAttrSet(lbl_1_bss_134.mdlId[4], 1);
    Hu3DMotionSet(lbl_1_bss_134.guide.mdlId, lbl_1_bss_134.guide.motId[0]);
    Hu3DModelAttrSet(lbl_1_bss_134.guide.mdlId, HU3D_MOTATTR_LOOP);
    Hu3DModelPosSet(lbl_1_bss_134.guide.mdlId, -480.0f, 5.0f, -250.0f);
    Hu3DModelRotSet(lbl_1_bss_134.guide.mdlId, 0.0f, 30.0f, 0.0f);
    for (i = 0; i < GACHI_PLAYER_MAX; i++) {
        if (lbl_1_bss_25.player[i] != GACHI_NONE) {
            lbl_1_bss_134.player[lbl_1_bss_25.player[i]].hookF = TRUE;
            Hu3DModelHookSet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i], lbl_1_bss_134.player[lbl_1_bss_25.player[i]].mdlId);
            CharMotionSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo, lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[0]);
            Hu3DModelRotSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].mdlId, 0.0f, rotY[i], 0.0f);
        }
    }
    for (i = 0; i < GACHI_PLAYER_MAX; i++) {
        Hu3DModelCameraSet(lbl_1_bss_134.player[i].mdlId, 2);
    }
    for (i = 0; i < GACHI_LOSER_MAX; i++) {
        if (lbl_1_bss_25.loser[i] != GACHI_NONE) {
            Hu3DModelCameraSet(lbl_1_bss_134.player[lbl_1_bss_25.loser[i]].mdlId, 1);
            CharModelVoiceVolSet(lbl_1_bss_134.player[lbl_1_bss_25.loser[i]].charNo, 0);
            CharMotionSet(lbl_1_bss_134.player[lbl_1_bss_25.loser[i]].charNo, lbl_1_bss_134.player[lbl_1_bss_25.loser[i]].motId[5]);
            Hu3DModelAttrSet(lbl_1_bss_134.player[lbl_1_bss_25.loser[i]].mdlId, HU3D_MOTATTR_LOOP);
            Hu3DModelPosSetV(lbl_1_bss_134.player[lbl_1_bss_25.loser[i]].mdlId, &lbl_1_data_F0[i]);
        }
    }
    lbl_1_bss_134.cameraMdlId = Hu3DModelCameraCreate(lbl_1_bss_134.cameraMotId[1], 1);
    Hu3DCameraMotionStart(lbl_1_bss_134.cameraMdlId, 1);
    Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId, 0.0f);
    lbl_1_bss_134.cameraMdlId2 = Hu3DModelCameraCreate(lbl_1_bss_134.cameraMotId[3], 2);
    Hu3DCameraMotionStart(lbl_1_bss_134.cameraMdlId2, 2);
    Hu3DMotionSpeedSet(lbl_1_bss_134.cameraMdlId2, 0.0f);
    lbl_1_bss_134.bgmNo = HuAudBGMPlay(0x28);
}

void fn_1_59B8(void)
{
}

/* Coins of the last minigame, by player number. */
static inline s16 GachiCoinBonusGet(s32 playerNo)
{
    return GwPlayer[playerNo].mgCoinBonus;
}

/* Result of the last duel: 1 when player[0] won, -1 when player[1] won, 0 for a draw or an empty
 * place. Holding up or down on pad 0 forces a win. */
s32 fn_1_59BC(void)
{
    s32 bonus1;
    s32 bonus2;

    if (HuPadBtn[0] & PAD_BUTTON_UP) {
        return 1;
    }
    if (HuPadBtn[0] & PAD_BUTTON_DOWN) {
        return -1;
    }
    if (lbl_1_bss_25.player[0] == GACHI_NONE || lbl_1_bss_25.player[1] == GACHI_NONE) {
        return 0;
    }
    bonus1 = GachiCoinBonusGet(lbl_1_bss_25.player[0]);
    bonus2 = GachiCoinBonusGet(lbl_1_bss_25.player[1]);
    if (bonus1 == bonus2) {
        return 0;
    }
    if (bonus1 > bonus2) {
        return 1;
    }
    return -1;
}

/* MGDATA.flag bits that keep a minigame out of the mode. */
#define GACHI_MGFLAG_40 0x40
#define GACHI_MGFLAG_NO_BOARD 0x80
#define GACHI_MGFLAG_MIC_ONLY 0x200
#define GACHI_MGDATA_MAX 100
#define GACHI_MGNO_BASE 701 /* minigame number of MgDataTbl[0] */

/* Makes the shuffled list of duel minigames: the unlocked ones, or all of them when none is unlocked. */
void fn_1_5ACC(void)
{
    u8 list[GACHI_MG_MAX];
    s16 i;

    lbl_1_bss_5 = 0;
    lbl_1_bss_4 = 0;
    for (i = 0; i < GACHI_MGDATA_MAX; i++) {
        if (MgDataTbl[i].ovl == 0xFFFF) {
            break;
        }
        if (MgDataTbl[i].flag & GACHI_MGFLAG_40) {
            continue;
        }
        if (MgDataTbl[i].flag & GACHI_MGFLAG_MIC_ONLY) {
            continue;
        }
        if (MgDataTbl[i].flag & GACHI_MGFLAG_NO_BOARD) {
            continue;
        }
        if (MgDataTbl[i].type == MG_TYPE_KETTOU && GWMgUnlockGet(i + GACHI_MGNO_BASE)) {
            list[lbl_1_bss_4] = i;
            lbl_1_bss_4++;
        }
    }
    if (lbl_1_bss_4 == 0) {
        OSReport("# --------------------------------------------------\n");
        OSReport("# MINIGAME SELECT :: ERROR!!\n");
        OSReport("# --------------------------------------------------\n");
        lbl_1_bss_5 = 0;
        lbl_1_bss_4 = 0;
        for (i = 0; i < GACHI_MGDATA_MAX; i++) {
            if (MgDataTbl[i].ovl == 0xFFFF) {
                break;
            }
            if (MgDataTbl[i].flag & GACHI_MGFLAG_40) {
                continue;
            }
            if (MgDataTbl[i].flag & GACHI_MGFLAG_MIC_ONLY) {
                continue;
            }
            if (MgDataTbl[i].flag & GACHI_MGFLAG_NO_BOARD) {
                continue;
            }
            if (MgDataTbl[i].type == MG_TYPE_KETTOU) {
                list[lbl_1_bss_4] = i;
                lbl_1_bss_4++;
            }
        }
    }
    for (i = 0; i < 32; i++) {
        fn_1_5DE8(list, lbl_1_bss_4);
    }
    for (i = 0; i < lbl_1_bss_4; i++) {
        lbl_1_bss_3D[i] = list[i];
    }
}

/* Shuffles a list of up to GACHI_MG_MAX entries. */
void fn_1_5DE8(u8 *list, s16 num)
{
    u8 copy[GACHI_MG_MAX];
    s16 i;
    s16 no;

    for (i = 0; i < num; i++) {
        copy[i] = list[i];
    }
    for (i = 0; i < num; i++) {
        no = rand8() % (num - i);
        list[i] = copy[no];
        copy[no] = copy[num - 1 - i];
    }
}

/* Puts a player in the first free loser slot. */
void fn_1_5ECC(u8 playerNo)
{
    s32 i;

    for (i = 0; i < GACHI_LOSER_MAX; i++) {
        if (lbl_1_bss_25.loser[i] == GACHI_NONE) {
            lbl_1_bss_25.loser[i] = playerNo;
            break;
        }
    }
}

/* Scene B: notes the losers that come back up and starts their climb motion. */
void fn_1_5F20(void)
{
    s32 i;

    lbl_1_bss_21 = 0;
    lbl_1_bss_20 = 0;
    for (i = 0; i < GACHI_LOSER_MAX; i++) {
        if (lbl_1_bss_25.loser[i] != GACHI_NONE) {
            CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.loser[i]].charNo, lbl_1_bss_134.player[lbl_1_bss_25.loser[i]].motId[9], 0.0f,
                8.0f, 0);
            lbl_1_bss_22[i] = lbl_1_bss_25.loser[i];
            lbl_1_bss_21++;
        }
    }
}

void fn_1_6034(void)
{
    s32 i;

    for (i = 0; i < GACHI_LOSER_MAX; i++) {
    }
}

/* Opening: the players fall onto their place objects and get hooked to them 25 frames after the landing. */
void fn_1_605C(void)
{
    HuVecF pos;
    s32 i;

    for (i = 0; i < GACHI_PLAYER_MAX; i++) {
        Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i], &pos);
        pos.x += lbl_1_bss_134.player[i].ofs.x;
        pos.y += lbl_1_bss_134.player[i].ofs.y;
        pos.z += lbl_1_bss_134.player[i].ofs.z;
        Hu3DModelPosSetV(lbl_1_bss_134.player[i].mdlId, &pos);
        if (lbl_1_bss_134.player[i].ofs.y > 0.0f) {
            lbl_1_bss_134.player[i].time++;
            lbl_1_bss_134.player[i].ofs.y -= 4.0f * lbl_1_bss_134.player[i].time;
            if (lbl_1_bss_134.player[i].ofs.y <= 0.0f) {
                lbl_1_bss_134.player[i].ofs.y = 0.0f;
                CharMotionShiftSet(lbl_1_bss_134.player[i].charNo, lbl_1_bss_134.player[i].motId[3], 0.0f, 8.0f, 0);
                lbl_1_bss_134.player[i].time = 0;
            }
        } else if (++lbl_1_bss_134.player[i].time >= 25) {
            Hu3DModelPosSet(lbl_1_bss_134.player[i].mdlId, 0.0f, 0.0f, 0.0f);
            Hu3DModelHookSet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i], lbl_1_bss_134.player[i].mdlId);
            Hu3DModelCameraSet(lbl_1_bss_134.player[i].mdlId, 2);
            lbl_1_bss_134.player[i].hookF = TRUE;
        }
    }
}

/* Opening: TRUE when all players hang on their places and their landing motions ended. */
s32 fn_1_6368(void)
{
    s32 i;
    s32 num = 0;

    for (i = 0; i < GACHI_PLAYER_MAX; i++) {
        if (lbl_1_bss_134.player[i].hookF && CharMotionMaxTimeGet(lbl_1_bss_134.player[i].charNo) <= CharMotionTimeGet(lbl_1_bss_134.player[i].charNo)) {
            num++;
        }
    }
    if (num >= GACHI_PLAYER_MAX) {
        return TRUE;
    }
    return FALSE;
}

/* Scene B: takes the players that move up off their places and shifts the line. */
void fn_1_6430(void)
{
    HuVecF pos;
    s32 i;

    if (lbl_1_bss_134.winNo == 0) {
        for (i = 2; i < GACHI_PLAYER_MAX; i++) {
            if (lbl_1_bss_25.player[i] != GACHI_NONE) {
                Hu3DModelHookObjReset(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i]);
                Hu3DModelCameraSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].mdlId, 3);
                lbl_1_bss_134.player[lbl_1_bss_25.player[i]].hookF = FALSE;
                lbl_1_bss_134.player[lbl_1_bss_25.player[i]].time = 0;
                Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i], &pos);
                Hu3DModelPosSetV(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].mdlId, &pos);
                CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo, lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[1], 0.0f, 8.0f,
                    HU3D_MOTATTR_LOOP);
            }
        }
        lbl_1_bss_25.player[1] = lbl_1_bss_25.player[2];
        lbl_1_bss_25.player[2] = lbl_1_bss_25.player[3];
        lbl_1_bss_25.player[3] = GACHI_NONE;
        lbl_1_bss_25.winCnt++;
        OSReport("win cnt %d\n", lbl_1_bss_25.winCnt);
        if (lbl_1_bss_25.winCnt == 3) {
            Hu3DModelCameraSet(lbl_1_bss_134.player[lbl_1_bss_25.player[0]].mdlId, 3);
            Hu3DModelHookObjReset(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[0]);
            Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[0], &pos);
            Hu3DModelPosSetV(lbl_1_bss_134.player[lbl_1_bss_25.player[0]].mdlId, &pos);
            lbl_1_bss_134.player[lbl_1_bss_25.player[0]].hookF = FALSE;
            lbl_1_bss_134.player[lbl_1_bss_25.player[0]].time = 0;
            CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[0]].charNo, lbl_1_bss_134.player[lbl_1_bss_25.player[0]].motId[1], 0.0f,
                8.0f, HU3D_MOTATTR_LOOP);
        }
    } else {
        for (i = 1; i < GACHI_PLAYER_MAX; i++) {
            if (lbl_1_bss_25.player[i] != GACHI_NONE) {
                Hu3DModelCameraSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].mdlId, 3);
                Hu3DModelHookObjReset(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i]);
                lbl_1_bss_134.player[lbl_1_bss_25.player[i]].hookF = FALSE;
                lbl_1_bss_134.player[lbl_1_bss_25.player[i]].time = 0;
                Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i], &pos);
                Hu3DModelPosSetV(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].mdlId, &pos);
                CharMotionShiftSet(lbl_1_bss_134.player[lbl_1_bss_25.player[i]].charNo, lbl_1_bss_134.player[lbl_1_bss_25.player[i]].motId[1], 0.0f, 8.0f,
                    HU3D_MOTATTR_LOOP);
            }
        }
        for (i = 0; i < GACHI_PLAYER_MAX - 1; i++) {
            lbl_1_bss_25.player[i] = lbl_1_bss_25.player[i + 1];
        }
        lbl_1_bss_25.player[3] = GACHI_NONE;
        lbl_1_bss_25.winCnt = 1;
    }
}

/* Scene B: walks the line one place forward, or after three wins the champion to the "champ" place. TRUE when done. */
s32 fn_1_69AC(void)
{
    HuVecF start;
    HuVecF end;
    HuVecF dir;
    HuVecF rot;
    GACHI_PLAYER *player;
    s32 i;
    s32 num = 0;

    if (lbl_1_bss_25.winCnt < 3) {
        for (i = 0; i < GACHI_PLAYER_MAX - 1; i++) {
            if (lbl_1_bss_25.player[i] != GACHI_NONE) {
                player = &lbl_1_bss_134.player[lbl_1_bss_25.player[i]];
                if (!player->hookF) {
                    Hu3DModelRotGet(player->mdlId, &rot);
                    if (rot.y > -90.0f) {
                        rot.y -= 30.0f;
                        Hu3DModelRotSetV(player->mdlId, &rot);
                    } else if (rot.y < -90.0f) {
                        rot.y = -90.0f;
                        Hu3DModelRotSetV(player->mdlId, &rot);
                    }
                    player->time++;
                    Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i], &start);
                    Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i + 1], &end);
                    dir.x = start.x - end.x;
                    dir.y = start.y - end.y;
                    dir.z = start.z - end.z;
                    end.x += (dir.x / 30.0f) * player->time;
                    end.y += (dir.y / 30.0f) * player->time;
                    end.z += (dir.z / 30.0f) * player->time;
                    Hu3DModelPosSetV(player->mdlId, &end);
                    if (player->time >= 30.0f) {
                        CharMotionShiftSet(player->charNo, player->motId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                        Hu3DModelHookSet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i], player->mdlId);
                        Hu3DModelPosSet(player->mdlId, 0.0f, 0.0f, 0.0f);
                        Hu3DModelCameraSet(player->mdlId, 2);
                        player->hookF = TRUE;
                    }
                } else {
                    Hu3DModelRotGet(player->mdlId, &rot);
                    if (i == 0) {
                        if (rot.y >= 90.0f) {
                            num++;
                        } else {
                            rot.y += 10.0f;
                            Hu3DModelRotSetV(player->mdlId, &rot);
                        }
                    } else {
                        if (rot.y <= -90.0f) {
                            num++;
                        } else {
                            rot.y -= 10.0f;
                            Hu3DModelRotSetV(player->mdlId, &rot);
                        }
                    }
                }
            }
        }
        if (num >= 4 - lbl_1_bss_25.winCnt) {
            return TRUE;
        }
    } else {
        player = &lbl_1_bss_134.player[lbl_1_bss_25.player[0]];
        Hu3DModelRotGet(player->mdlId, &rot);
        if (!player->hookF) {
            if (rot.y < 90.0f) {
                rot.y += 30.0f;
            }
            Hu3DModelRotSetV(player->mdlId, &rot);
            Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[0], &start);
            Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[4], &end);
            dir.x = end.x - start.x;
            dir.y = end.y - start.y;
            dir.z = end.z - start.z;
            start.x += (dir.x / 90.0f) * player->time;
            start.y += (dir.y / 90.0f) * player->time;
            start.z += (dir.z / 90.0f) * player->time;
            Hu3DModelPosSetV(player->mdlId, &start);
            if (++player->time >= 90) {
                player->hookF = TRUE;
                Hu3DModelHookSet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[4], player->mdlId);
                Hu3DModelPosSet(player->mdlId, 0.0f, 0.0f, 0.0f);
            }
        } else if (rot.y > 0.0f) {
            rot.y -= 10.0f;
            Hu3DModelRotSetV(player->mdlId, &rot);
        } else {
            CharMotionShiftSet(player->charNo, player->motId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            return TRUE;
        }
    }
    return FALSE;
}

/* Starts a fall of a loser: mode 0 from his place on the cliff to the first ledge, mode 1 on to his spot under the fall. */
void fn_1_70D0(s16 mode, s16 playerNo)
{
    HuVecF pos;

    lbl_1_bss_134.player[playerNo].time = 0;
    if (mode != 0) {
        lbl_1_bss_134.player[playerNo].endPos.x = lbl_1_data_F0[lbl_1_bss_25.winCnt].x;
        lbl_1_bss_134.player[playerNo].endPos.y = lbl_1_data_F0[lbl_1_bss_25.winCnt].y;
        lbl_1_bss_134.player[playerNo].endPos.z = lbl_1_data_F0[lbl_1_bss_25.winCnt].z;
        Hu3DModelPosGet(lbl_1_bss_134.player[playerNo].mdlId, &pos);
    } else {
        Hu3DModelHookObjReset(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[1 - lbl_1_bss_134.winNo]);
        lbl_1_bss_134.player[playerNo].hookF = FALSE;
        Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[1 - lbl_1_bss_134.winNo], &pos);
        lbl_1_bss_134.player[playerNo].endPos.x = -80.0f;
        lbl_1_bss_134.player[playerNo].endPos.y = -660.0f;
        lbl_1_bss_134.player[playerNo].endPos.z = 300.0f;
    }
    Hu3DModelCameraSet(lbl_1_bss_134.player[playerNo].mdlId, 3);
    Hu3DModelPosSetV(lbl_1_bss_134.player[playerNo].mdlId, &pos);
    lbl_1_bss_134.player[playerNo].startPos.x = pos.x;
    lbl_1_bss_134.player[playerNo].startPos.y = pos.y;
    lbl_1_bss_134.player[playerNo].startPos.z = pos.z;
}

/* One frame of the fall started by fn_1_70D0; TRUE at the landing. */
s32 fn_1_7380(s16 playerNo)
{
    HuVecF delta;
    HuVecF pos;
    f32 accel;

    delta.x = lbl_1_bss_134.player[playerNo].endPos.x - lbl_1_bss_134.player[playerNo].startPos.x;
    delta.y = lbl_1_bss_134.player[playerNo].endPos.y - lbl_1_bss_134.player[playerNo].startPos.y;
    delta.z = lbl_1_bss_134.player[playerNo].endPos.z - lbl_1_bss_134.player[playerNo].startPos.z;
    Hu3DModelPosGet(lbl_1_bss_134.player[playerNo].mdlId, &pos);
    pos.x += (lbl_1_bss_134.player[playerNo].endPos.x - lbl_1_bss_134.player[playerNo].startPos.x) / 50.0f;
    pos.z += (lbl_1_bss_134.player[playerNo].endPos.z - lbl_1_bss_134.player[playerNo].startPos.z) / 50.0f;
    accel = (lbl_1_bss_134.player[playerNo].endPos.y - lbl_1_bss_134.player[playerNo].startPos.y) / 2500.0f;
    pos.y = lbl_1_bss_134.player[playerNo].startPos.y
        + accel * (lbl_1_bss_134.player[playerNo].time * lbl_1_bss_134.player[playerNo].time);
    Hu3DModelPosSetV(lbl_1_bss_134.player[playerNo].mdlId, &pos);
    if (++lbl_1_bss_134.player[playerNo].time >= 50) {
        if (lbl_1_bss_134.player[playerNo].iscom == 0) {
            omVibrate(lbl_1_bss_134.player[playerNo].padNo, 20, 7, 3);
        }
        CharModelLandDustCreate(lbl_1_bss_134.player[playerNo].charNo, &lbl_1_bss_134.player[playerNo].endPos);
        HuAudFXPlay(0x3C9);
        Hu3DModelPosSetV(lbl_1_bss_134.player[playerNo].mdlId, &lbl_1_bss_134.player[playerNo].endPos);
        return TRUE;
    }
    if ((lbl_1_bss_134.player[playerNo].time % 4) == 0) {
        CharModelCryCreate(lbl_1_bss_134.player[playerNo].charNo, 1.0f, 1.0f);
    }
    return FALSE;
}

/* Starts a jump of a returning loser: modes 0 and 1 to the ledges, mode 2 to the last place of the line. */
void fn_1_775C(s16 mode, s16 playerNo)
{
    lbl_1_bss_134.player[playerNo].time = 0;
    switch (mode) {
        case 0:
        case 1:
            lbl_1_bss_134.player[playerNo].endPos.x = lbl_1_data_114[mode].x;
            lbl_1_bss_134.player[playerNo].endPos.y = lbl_1_data_114[mode].y;
            lbl_1_bss_134.player[playerNo].endPos.z = lbl_1_data_114[mode].z;
            break;
        case 2:
            Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[3], &lbl_1_bss_134.player[playerNo].endPos);
            lbl_1_bss_134.player[playerNo].endPos.y = 4.0f;
            break;
    }
    Hu3DModelPosGet(lbl_1_bss_134.player[playerNo].mdlId, &lbl_1_bss_134.player[playerNo].startPos);
    CharMotionShiftSet(lbl_1_bss_134.player[playerNo].charNo, lbl_1_bss_134.player[playerNo].motId[2], 0.0f, 4.0f, 0);
    if (lbl_1_bss_134.player[playerNo].iscom == 0) {
        omVibrate(lbl_1_bss_134.player[playerNo].padNo, 20, 4, 4);
    }
}

/* One frame of the jump started by fn_1_775C: 9 frames wait, then a 40 frame arc with a turn to the target.
 * A jump up to the line (mode 2) puts the player in its first free place. TRUE at the landing. */
s32 fn_1_7984(s16 playerNo)
{
    HuVecF delta;
    HuVecF pos;
    HuVecF placePos;
    HuVecF rot;
    GACHI_PLAYER *player = &lbl_1_bss_134.player[playerNo];
    s32 time;
    s32 i;
    f32 angle;
    f32 work; /* angle left to turn, then the arc's acceleration */

    player->time++;
    time = player->time - 9;
    if (time < 0) {
        return FALSE;
    }
    Hu3DModelRotGet(player->mdlId, &rot);
    delta.x = player->endPos.x - player->startPos.x;
    delta.y = player->endPos.y - player->startPos.y;
    delta.z = player->endPos.z - player->startPos.z;
    angle = 180.0 * (atan2(delta.x, delta.z) / M_PI);
    if (angle != rot.y) {
        work = angle - rot.y;
        while (work < -180.0f) {
            work += 360.0f;
        }
        while (work >= 180.0f) {
            work -= 360.0f;
        }
        if (work > 30.0f) {
            rot.y += 30.0f;
        } else if (work < -30.0f) {
            rot.y -= 30.0f;
        } else {
            rot.y = angle;
        }
        Hu3DModelRotSet(player->mdlId, 0.0f, rot.y, 0.0f);
    }
    work = -delta.y / 800.0f;
    if ((f32)time <= 40.0f) {
        pos.x = player->startPos.x + (delta.x / 40.0f) * time;
        pos.z = player->startPos.z + (delta.z / 40.0f) * time;
    } else {
        pos.x = player->endPos.x;
        pos.z = player->endPos.z;
    }
    pos.y = player->endPos.y + work * ((time - 30) * (time - 30));
    if (time >= 30 && pos.y < player->endPos.y && player->endPos.y < -100.0f) {
        pos.y = player->endPos.y;
    }
    if (pos.y < player->startPos.y) {
        pos.y = player->startPos.y;
    }
    Hu3DModelPosSetV(player->mdlId, &pos);
    if (time == 38 && player->endPos.y < -100.0f) {
        CharMotionShiftSet(lbl_1_bss_134.player[playerNo].charNo, lbl_1_bss_134.player[playerNo].motId[3], 0.0f, 2.0f, 0);
    }
    if (time == 38 && lbl_1_bss_134.player[playerNo].endPos.y > -100.0f) {
        CharMotionShiftSet(lbl_1_bss_134.player[playerNo].charNo, lbl_1_bss_134.player[playerNo].motId[3], 0.0f, 4.0f, 0);
    }
    if (lbl_1_bss_134.player[playerNo].endPos.y > -100.0f) {
        if (time >= 30) {
            Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[3], &placePos);
            if (placePos.y >= pos.y) {
                for (i = 0; i < GACHI_PLAYER_MAX; i++) {
                    if (lbl_1_bss_25.player[i] == GACHI_NONE) {
                        break;
                    }
                }
                CharMotionShiftSet(lbl_1_bss_134.player[playerNo].charNo, lbl_1_bss_134.player[playerNo].motId[3], 0.0f, 4.0f, 0);
                Hu3DModelHookSet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i], lbl_1_bss_134.player[playerNo].mdlId);
                lbl_1_bss_25.player[i] = (u8)playerNo;
                Hu3DModelPosSet(lbl_1_bss_134.player[playerNo].mdlId, 0.0f, 0.0f, 0.0f);
                lbl_1_bss_134.player[playerNo].hookF = TRUE;
                return TRUE;
            }
            return FALSE;
        }
    } else if (time >= 40) {
        Hu3DModelPosSetV(lbl_1_bss_134.player[playerNo].mdlId, &lbl_1_bss_134.player[playerNo].endPos);
        return TRUE;
    }
    return FALSE;
}

/* Opening: turns player 0 to the others and the others to him, 5 degrees a frame; at the end hooks all of them
 * on their places again and returns TRUE. */
s32 fn_1_7FF4(void)
{
    HuVecF rot;
    HuVecF pos;
    s32 i;

    for (i = 0; i < GACHI_PLAYER_MAX; i++) {
        Hu3DModelCameraSet(lbl_1_bss_134.player[i].mdlId, 3);
        Hu3DModelRotGet(lbl_1_bss_134.player[i].mdlId, &rot);
        Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i], &pos);
        Hu3DModelHookObjReset(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i]);
        Hu3DModelPosSetV(lbl_1_bss_134.player[i].mdlId, &pos);
        if (i != 0) {
            rot.y -= 5.0f;
            if (rot.y <= -90.0f) {
                CharMotionShiftSet(lbl_1_bss_134.player[i].charNo, lbl_1_bss_134.player[i].motId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            }
        } else {
            rot.y += 5.0f;
            if (rot.y >= 90.0f) {
                CharMotionShiftSet(lbl_1_bss_134.player[i].charNo, lbl_1_bss_134.player[i].motId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            }
        }
        Hu3DModelRotSetV(lbl_1_bss_134.player[i].mdlId, &rot);
    }
    /* rot is still the one of the last player */
    if (rot.y <= -90.0f) {
        for (i = 0; i < GACHI_PLAYER_MAX; i++) {
            Hu3DModelPosSet(lbl_1_bss_134.player[i].mdlId, 0.0f, 0.0f, 0.0f);
            Hu3DModelHookSet(lbl_1_bss_134.mdlId[3], lbl_1_data_B0[i], lbl_1_bss_134.player[i].mdlId);
            lbl_1_bss_134.player[i].hookF = TRUE;
            Hu3DModelCameraSet(lbl_1_bss_134.player[i].mdlId, 2);
        }
        return TRUE;
    }
    return FALSE;
}

/* Opening: takes the guide off the opening model and starts his flight (fn_1_8470). */
void fn_1_82E0(void)
{
    HuVecF pos;

    pos.x = pos.y = pos.z = 0.0f;
    Hu3DModelHookReset(lbl_1_bss_134.mdlId[4]);
    Hu3DModelObjPosGet(lbl_1_bss_134.mdlId[4], "guide", &pos);
    Hu3DModelPosSetV(lbl_1_bss_134.guide.mdlId, &pos);
    Hu3DModelRotSet(lbl_1_bss_134.guide.mdlId, 0.0f, 30.0f, 0.0f);
    Hu3DMotionShiftSet(lbl_1_bss_134.guide.mdlId, lbl_1_bss_134.guide.motId[2], 0.0f, 8.0f, 0);
    lbl_1_bss_134.guide.startPos.x = pos.x;
    lbl_1_bss_134.guide.startPos.y = pos.y;
    lbl_1_bss_134.guide.startPos.z = pos.z;
    lbl_1_bss_134.guide.endPos.x = -480.0f;
    lbl_1_bss_134.guide.endPos.y = 5.0f;
    lbl_1_bss_134.guide.endPos.z = -250.0f;
    lbl_1_bss_134.guide.height = 200.0f;
    lbl_1_bss_134.guide.timeMax = 60;
    lbl_1_bss_134.guide.time = 0;
}

/* One frame of the guide's flight: straight line plus a sine arc; TRUE at the end. */
s32 fn_1_8470(void)
{
    HuVecF pos;

    VECSubtract(&lbl_1_bss_134.guide.endPos, &lbl_1_bss_134.guide.startPos, &pos);
    pos.x /= lbl_1_bss_134.guide.timeMax;
    pos.y /= lbl_1_bss_134.guide.timeMax;
    pos.z /= lbl_1_bss_134.guide.timeMax;
    pos.x *= lbl_1_bss_134.guide.time;
    pos.y *= lbl_1_bss_134.guide.time;
    pos.z *= lbl_1_bss_134.guide.time;
    VECAdd(&lbl_1_bss_134.guide.startPos, &pos, &pos);
    Hu3DModelPosSet(lbl_1_bss_134.guide.mdlId, pos.x,
        pos.y + lbl_1_bss_134.guide.height * sin((M_PI * ((lbl_1_bss_134.guide.time * 180) / lbl_1_bss_134.guide.timeMax)) / 180.0),
        pos.z);
    if (++lbl_1_bss_134.guide.time >= lbl_1_bss_134.guide.timeMax) {
        Hu3DModelPosSetV(lbl_1_bss_134.guide.mdlId, &lbl_1_bss_134.guide.endPos);
        return TRUE;
    }
    return FALSE;
}

/* Roulette object init: the preview's sprite group plus its frame, hidden until fn_1_8818(0). */
void fn_1_871C(OMOBJ *obj)
{
    HUSPR_GROUPID grpId;
    HUSPRID sprId;
    ANIMDATA *anim;

    grpId = fn_1_8CB4(lbl_1_bss_0, lbl_1_bss_4, lbl_1_bss_3D, lbl_1_bss_5);
    obj->work[3] = grpId;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xBD0013, HU_MEMNUM_OVL, HEAP_DATA));
    sprId = HuSprCreate(anim, 100, 0);
    HuSprGrpMemberSet(grpId, 2, sprId);
    HuSprGrpAttrSet(grpId, HUSPR_ATTR_DISPOFF);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Ends the roulette movie before the overlay changes. */
void fn_1_87F8(void)
{
    fn_1_8EF4();
}

/* Roulette command: 0 slide in and spin, 1 slide out, 2 stop on the picked minigame and play its movie. */
void fn_1_8818(s16 mode)
{
    OMOBJ *obj = lbl_1_bss_8;

    if (obj != NULL) {
        if (mode == 0) {
            fn_1_8F34(1);
            lbl_1_bss_18 = HuAudFXPlay(0x3AE);
        }
        if (mode == 2) {
            HuAudFXPlay(0x3AF);
            fn_1_8F34(2);
            HuAudFXStop(lbl_1_bss_18);
        } else {
            HuAudFXPlay(0x3B0);
            obj->work[0] = mode;
            obj->work[1] = 0;
            obj->work[2] = 30;
            obj->objFunc = fn_1_8924;
            if (mode == 0) {
                HuSprGrpAttrReset(obj->work[3], HUSPR_ATTR_DISPOFF);
                HuSprGrpPosSet(obj->work[3], 288.0f, -500.0f);
            }
        }
    }
}

/* Roulette object update: slides the group in from the top (0) or out to the left (1), then stops itself. */
void fn_1_8924(OMOBJ *obj)
{
    f32 pos;

    switch ((s32)obj->work[0]) {
        case 0:
            pos = fn_1_8F54(-380.0f, 220.0f, obj->work[1], obj->work[2]);
            HuSprGrpPosSet(obj->work[3], 288.0f, pos);
            break;
        case 1:
            pos = fn_1_9118(288.0f, -312.0f, obj->work[1], obj->work[2]);
            HuSprGrpPosSet(obj->work[3], pos, 220.0f);
            break;
    }
    if (++obj->work[1] > obj->work[2]) {
        obj->objFunc = NULL;
    }
}

/* Size of the roulette picture and movie on the screen. */
#define GACHI_PREVIEW_SCALE_X 0.91f
#define GACHI_PREVIEW_SCALE_Y 0.63f

/* Preview process: changes the picture every 4 frames, then opens the movie of the picked minigame. */
void fn_1_8AA4(void)
{
    GACHI_PREVIEW *preview = &lbl_1_bss_A8;
    HUSPRID sprId;

    do {
        HuPrcVSleep();
        switch (preview->state) {
            case 0:
                break;
            case 1:
                if (++preview->time > 3) {
                    preview->time = 0;
                    HuSprGrpMemberKill(preview->grpId, 0);
                    sprId = HuSprCreate(preview->anim[rand8() % GACHI_PIC_MAX], 200, 0);
                    HuSprGrpMemberSet(preview->grpId, 0, sprId);
                    HuSprScaleSet(preview->grpId, 0, GACHI_PREVIEW_SCALE_X, GACHI_PREVIEW_SCALE_Y);
                }
                break;
            case 2:
                HuTHPClose();
                if (!HuTHPProcCheck()) {
                    HuSprGrpMemberKill(preview->grpId, 0);
                    /* anim[0] is the picture of mgList[mgCur], see fn_1_8CB4 */
                    sprId = HuSprCreate(preview->anim[0], 200, 0);
                    HuSprGrpMemberSet(preview->grpId, 0, sprId);
                    sprId = HuTHPSprCreateVol(MgDataTbl[preview->mgList[preview->mgCur]].movie[0][0], 1, 300, 0.0f);
                    HuSprGrpMemberSet(preview->grpId, 1, sprId);
                    preview->state = 3;
                    HuSprScaleSet(preview->grpId, 0, GACHI_PREVIEW_SCALE_X, GACHI_PREVIEW_SCALE_Y);
                    HuSprScaleSet(preview->grpId, 1, GACHI_PREVIEW_SCALE_X, GACHI_PREVIEW_SCALE_Y);
                }
                break;
            case 3:
                if (HuTHPStartCheck()) {
                    HuSprAttrSet(preview->grpId, 0, HUSPR_ATTR_DISPOFF);
                    preview->state = 4;
                }
                break;
        }
    } while (preview->state != 4);
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

s16 fn_1_8CB4(OMOBJMAN *objMan, u8 mgNum, u8 *mgList, u8 mgCur)
{
    GACHI_PREVIEW *preview = &lbl_1_bss_A8;
    s16 picNo[GACHI_PIC_MAX];
    s16 i;
    s16 no;
    void *dir;
    HUSPRID sprId;

    preview->mgNum = mgNum;
    preview->mgCur = mgCur;
    preview->anim = HuMemDirectMallocNum(HEAP_SYSTEM, mgNum * sizeof(ANIMDATA *), HU_MEMNUM_OVL);
    no = mgCur;
    for (i = 0; i < GACHI_PIC_MAX; i++) {
        picNo[i] = no;
        OSReport("# %d -> %d\n", i, picNo[i]);
        no++;
        if (no >= mgNum) {
            no = 0;
        }
    }
    for (i = 0; i < mgNum; i++) {
        preview->mgList[i] = mgList[i];
    }
    dir = HuDataDVDDirOpen(0x320001, HU_MEMNUM_OVL);
    for (i = 0; i < GACHI_PIC_MAX; i++) {
        preview->anim[i]
            = HuSprAnimRead(HuDataDVDDirFileRead(MgDataTbl[mgList[picNo[i]]].instPic[0][0], dir, HU_MEMNUM_OVL, HEAP_DATA));
        HuSprAnimLock(preview->anim[i]);
    }
    HuDataDVDDirClose(dir);
    preview->grpId = HuSprGrpCreate(10);
    sprId = HuSprCreate(preview->anim[rand8() % GACHI_PIC_MAX], 200, 0);
    HuSprGrpMemberSet(preview->grpId, 0, sprId);
    HuPrcChildCreate(fn_1_8AA4, 0x3000, 0x3000, 0, objMan);
    preview->time = 0;
    preview->state = 0;
    HuSprScaleSet(preview->grpId, 0, GACHI_PREVIEW_SCALE_X, GACHI_PREVIEW_SCALE_Y);
    return preview->grpId;
}

/* Ends the preview process and waits until the movie is closed. */
void fn_1_8EF4(void)
{
    fn_1_8F34(4);
    HuTHPClose();
    while (HuTHPProcCheck()) {
        HuPrcVSleep();
        HuTHPClose();
    }
}

/* Sets the preview state. */
void fn_1_8F34(s16 state)
{
    GACHI_PREVIEW *preview = &lbl_1_bss_A8;

    preview->state = state;
}

f32 fn_1_8F54(f32 start, f32 end, f32 time, f32 timeMax)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= timeMax) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / timeMax * time) / 180.0);
}

/* Sine hump: start to end and back to start. */
f32 fn_1_903C(f32 start, f32 end, f32 time, f32 timeMax)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= timeMax) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (180.0f / timeMax * time) / 180.0);
}

/* Cosine ease from start to end: slow first, fast at the end. */
f32 fn_1_9118(f32 start, f32 end, f32 time, f32 timeMax)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= timeMax) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / timeMax * time) / 180.0));
}

/* Opens a window. */
/* Sine ease from start to end: fast first, slow at the end. */
void fn_1_9210(s16 winNo)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;

    if (winNo == GACHI_WIN_HELP) {
        HuWinDispOn(work->ids[winNo]);
    } else {
        HuWinExOpen(work->ids[winNo]);
    }
}

/* Closes a window. */
void fn_1_9278(s16 winNo)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;

    if (winNo == GACHI_WIN_HELP) {
        HuWinDispOff(work->ids[winNo]);
    } else {
        HuWinExClose(work->ids[winNo]);
    }
}

void fn_1_92E0(s16 winNo)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;
    s16 i;

    if (work->comF == 1) {
        for (i = 0; i < 8; i++) {
            HuWinComKeyWait(PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, 10);
        }
    }
    HuWinMesWait(work->ids[winNo]);
    HuWinComKeyReset();
}

/* Runs the choice of a window. cancelF 0 forbids cancelling; a cancel returns cancelNo. */
s16 fn_1_9368(s16 winNo, s16 cancelF, s16 cancelNo)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;
    s16 choice;
    s32 i;

    if (cancelF != 0) {
        HuWinAttrReset(work->ids[winNo], HUWIN_ATTR_NOCANCEL);
    } else {
        HuWinAttrSet(work->ids[winNo], HUWIN_ATTR_NOCANCEL);
    }
    if (work->comF == 1) {
        for (i = 0; i < 8; i++) {
            _HuWinComKeySet(PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, 10);
        }
    }
    choice = HuWinChoiceGet(work->ids[winNo], -1);
    HuWinComKeyReset();
    if (choice == -1) {
        return cancelNo;
    }
    return choice;
}

/* Sets the message, text speed and alignment (0 center, 1 right, else left) of a window. */
void fn_1_945C(s16 winNo, s32 mess, s16 speed, s16 align)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;

    HuWinAttrReset(work->ids[winNo], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
    if (align == 0) {
        HuWinAttrSet(work->ids[winNo], HUWIN_ATTR_ALIGN_CENTER);
    } else if (align == 1) {
        HuWinAttrSet(work->ids[winNo], HUWIN_ATTR_ALIGN_RIGHT);
    }
    HuWinMesSet(work->ids[winNo], mess);
    HuWinMesSpeedSet(work->ids[winNo], speed);
}

/* Sets an insert message of a window. */
/* Waits for the message of a window; COM keys press it on when no human works the windows. */
void fn_1_9528(s16 winNo, s32 mess, s16 insertNo)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;

    HuWinHomeClear(work->ids[winNo]);
    HuWinInsertMesSet(work->ids[winNo], mess, insertNo);
}

/* Picks the pads that work the windows (GACHI_PAD_*); playerNo is only read for GACHI_PAD_PLAYER. */
void fn_1_9590(s16 type, s16 playerNo)
{
    s16 mask = 0;
    s16 i;
    GACHI_WINWORK *work = &lbl_1_bss_80;

    work->comF = 0;
    OSReport("type:%d\n", type);
    switch (type) {
        case GACHI_PAD_HUMAN:
        case 1:
            for (i = 0; i < GACHI_PLAYER_MAX; i++) {
                if (GwPlayerConf[i].iscom == 0) {
                    mask |= 1 << GwPlayerConf[i].padNo;
                }
            }
            if (mask == 0) {
                work->comF = 1;
            }
            break;
        case GACHI_PAD_COM:
            work->comF = 1;
            break;
        case GACHI_PAD_PLAYER:
            mask = 1 << GwPlayerConf[playerNo].padNo;
            if (GwPlayerConf[playerNo].iscom == 1) {
                work->comF = 1;
            }
            break;
    }
    for (i = 0; i < 3; i++) {
        HuWinActivePadSet(work->ids[i], mask);
    }
}

/* Creates the three windows, all closed, and gives them to the human players. */
void fn_1_9710(void)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;
    s16 i;

    HuWinInit(0);
    work->ids[GACHI_WIN_HELP] = HuWinExCreateFrame(16.0f, 345.0f, 544, 32, -1, 0);
    work->ids[GACHI_WIN_MESS] = HuWinExCreateFrame(16.0f, 380.0f, 544, 64, -1, 7);
    work->ids[GACHI_WIN_MESS2] = HuWinExCreateFrame(80.0f, 380.0f, 544, 64, -1, 7);
    HuWinDispOff(work->ids[GACHI_WIN_HELP]);
    HuWinDispOff(work->ids[GACHI_WIN_MESS]);
    HuWinDispOff(work->ids[GACHI_WIN_MESS2]);
    HuWinAttrSet(work->ids[GACHI_WIN_HELP], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(work->ids[GACHI_WIN_MESS], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(work->ids[GACHI_WIN_MESS2], HUWIN_ATTR_UPAUSE);
    HuWinBGTPLvlSet(work->ids[GACHI_WIN_HELP], 0.0f);
    work->curWin = -1;
    work->msgWin = -1;
    work->curMess = -1;
    work->msgMess = -1;
    for (i = 0; i < 4; i++) {
        work->insertMess[i] = -1;
    }
    fn_1_9590(GACHI_PAD_HUMAN, 0);
}

/* Makes a window the current one: closes the previous one, opens this one and forgets its messages. */
void fn_1_9940(s16 winNo)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;
    s16 i;

    if (work->curWin != -1 && work->curWin != winNo) {
        fn_1_9278(work->curWin);
    }
    if (work->curWin == -1 || work->curWin != winNo) {
        fn_1_9210(winNo);
        work->curWin = winNo;
        work->curMess = -1;
        for (i = 0; i < 4; i++) {
            work->insertMess[i] = -1;
        }
    }
}

/* Closes the current window and forgets its messages. */
void fn_1_9A64(void)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;
    s16 i;

    if (work->curWin != -1) {
        fn_1_9278(work->curWin);
    }
    work->curWin = -1;
    work->curMess = -1;
    for (i = 0; i < 4; i++) {
        work->insertMess[i] = -1;
    }
}

/* TRUE while the current window has a status. */
s32 fn_1_9B2C(void)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;
    HUWIN *win;

    if (work->curWin == -1) {
        return FALSE;
    }
    win = &winData[work->curWin];
    if (win->stat == HUWIN_STAT_NONE) {
        return FALSE;
    }
    return TRUE;
}

/* Waits for the message of the current window. */
void fn_1_9B90(void)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;

    if (work->curWin != -1) {
        fn_1_92E0(work->curWin);
    }
}

/* Runs the choice of the current window (see fn_1_9368); 0 when no window is open. */
s16 fn_1_9C3C(s16 cancelF, s16 cancelNo)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;

    if (work->curWin != -1) {
        return fn_1_9368(work->curWin, cancelF, cancelNo);
    }
    return 0;
}

/* Makes a window the current one and sets its message once. talkF starts one of the guide's two talk motions. */
void fn_1_9D40(s16 winNo, s32 mess, s16 speed, s16 align, s8 talkF)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;

    if (!lbl_1_bss_134.guide.talkF && talkF) {
        if ((u32)frandmod(2) != 0) {
            Hu3DMotionShiftSet(lbl_1_bss_134.guide.mdlId, lbl_1_bss_134.guide.motId[1], 0.0f, 8.0f, 0);
        } else {
            Hu3DMotionShiftSet(lbl_1_bss_134.guide.mdlId, lbl_1_bss_134.guide.motId[5], 0.0f, 8.0f, 0);
        }
        lbl_1_bss_134.guide.talkF = TRUE;
    }
    fn_1_9940(winNo);
    if (work->curMess != mess) {
        fn_1_945C(winNo, mess, speed, align);
        work->curMess = mess;
    }
}

/* Makes a window the current one and sets one of its insert messages once. */
void fn_1_9FDC(s16 winNo, s32 mess, s16 insertNo)
{
    GACHI_WINWORK *work = &lbl_1_bss_80;

    fn_1_9940(winNo);
    if (work->insertMess[insertNo] != mess) {
        fn_1_9528(winNo, mess, insertNo);
        work->curMess = -1;
        work->insertMess[insertNo] = mess;
    }
}

/* OMOBJ.stat bits, as omAllPause uses them. */
#define GACHI_OBJ_STAT_FREE 0x1
#define GACHI_OBJ_STAT_PAUSE 0x10
#define GACHI_OBJ_STAT_NOPAUSE 0x20

/* Pauses or resumes everything but the pause process: objects, processes, 3D, sprites, windows and sound. */
void fn_1_A170(s32 pauseF)
{
    OMOBJWORK *objWork = lbl_1_bss_0->property;
    s16 i;

    for (i = 0; i < objWork->objMax; i++) {
        if ((objWork->objData[i].stat & (GACHI_OBJ_STAT_FREE | GACHI_OBJ_STAT_NOPAUSE)) == 0) {
            if (pauseF) {
                omSetStatBit(&objWork->objData[i], GACHI_OBJ_STAT_PAUSE);
            } else {
                omResetStatBit(&objWork->objData[i], GACHI_OBJ_STAT_PAUSE);
            }
        }
    }
    HuPrcAllPause(pauseF);
    Hu3DPauseSet(pauseF);
    HuSprPauseSet(pauseF);
    HuWinPauseSet(pauseF);
    HuAudFXPauseAll(pauseF);
    HuAudSeqPauseAll(pauseF);
    HuAudSStreamPauseAll(pauseF);
    HuPadRumbleAllStop();
    lbl_1_bss_12 = pauseF;
}

/* Pause process: START of a human player pauses the mode, shows the pause picture and asks whether to quit.
 * Choice 0 returns to the menu overlay, anything else resumes. */
void fn_1_A278(void)
{
    ANIMDATA *anim = NULL;
    HUSPR_GROUPID grpId;
    HUSPRID sprId;
    HUWINID winId;
    s16 choice;
    s16 i;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xBD0014, HU_MEMNUM_OVL, HEAP_DATA));
    grpId = HuSprGrpCreate(1);
    sprId = HuSprCreate(anim, 5, 0);
    HuSprGrpMemberSet(grpId, 0, sprId);
    HuSprPosSet(grpId, 0, 288.0f, 240.0f);
    HuSprScaleSet(grpId, 0, 1.0f, 1.0f);
    HuSprZRotSet(grpId, 0, 0.0f);
    HuSprTPLvlSet(grpId, 0, 0.0f);
    HuSprGrpAttrSet(grpId, HUSPR_ATTR_DISPOFF);
    winId = HuWinExCreateFrame(16.0f, 380.0f, 160, 64, -1, 7);
    HuWinDispOff(winId);
    HuWinPriSet(winId, 0);
    HuWinActivePadSet(winId, 1);
    while (TRUE) {
        HuPrcVSleep();
        while (TRUE) {
            HuPrcVSleep();
            if (!lbl_1_bss_14) {
                continue;
            }
            if ((HuPadBtnDown[0] & PAD_BUTTON_START) && GwPlayerConf[0].iscom == 0) {
                HuWinActivePadSet(winId, 1 << 0);
                break;
            }
            if ((HuPadBtnDown[1] & PAD_BUTTON_START) && GwPlayerConf[1].iscom == 0) {
                HuWinActivePadSet(winId, 1 << 1);
                break;
            }
            if ((HuPadBtnDown[2] & PAD_BUTTON_START) && GwPlayerConf[2].iscom == 0) {
                HuWinActivePadSet(winId, 1 << 2);
                break;
            }
            if ((HuPadBtnDown[3] & PAD_BUTTON_START) && GwPlayerConf[3].iscom == 0) {
                HuWinActivePadSet(winId, 1 << 3);
                break;
            }
        }
        fn_1_A170(TRUE);
        HuPrcSleep(5);
        HuAudFXPlay(0x2A);
        HuSprTPLvlSet(grpId, 0, 0.0f);
        HuSprGrpAttrReset(grpId, HUSPR_ATTR_DISPOFF);
        for (i = 0; i <= 30; i++) {
            HuPrcVSleep();
            HuSprTPLvlSet(grpId, 0, (1.0f / 30.0f) * i);
        }
        HuSprTPLvlSet(grpId, 0, 1.0f);
        HuPrcSleep(30);
        HuWinExOpen(winId);
        HuWinAttrSet(winId, HUWIN_ATTR_ALIGN_CENTER);
        HuWinMesSet(winId, GACHI_MESS(2));
        choice = HuWinChoiceGet(winId, -1);
        HuWinExClose(winId);
        HuPrcSleep(30);
        if (choice == 0) {
            break;
        }
        for (i = 30; i >= 0; i--) {
            HuPrcVSleep();
            HuSprTPLvlSet(grpId, 0, (1.0f / 30.0f) * i);
        }
        HuSprGrpAttrSet(grpId, HUSPR_ATTR_DISPOFF);
        HuSprTPLvlSet(grpId, 0, 0.0f);
        HuPrcSleep(5);
        fn_1_A170(FALSE);
    }
    HuAudFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_A170(FALSE);
    fn_1_87F8();
    omOvlReturnEx(1, 1);
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Starts the pause process with pausing off. */
void fn_1_A8C4(void)
{
    HUPROCESS *process;

    process = HuPrcChildCreate(fn_1_A278, 0x3000, 0x3000, 0, lbl_1_bss_0);
    HuPrcSetStat(process, 0xC);
    lbl_1_bss_14 = FALSE;
}

/* Allows (1) or forbids (0) the START pause. */
void fn_1_A92C(s16 enableF)
{
    lbl_1_bss_14 = enableF;
}
