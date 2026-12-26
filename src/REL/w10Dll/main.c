#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/board/audio.h"
#include "game/esprite.h"
#include "game/gamework.h"
#include "game/flag.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"
#include "game/board/camera.h"
#include "game/board/guide.h"
#include "game/board/main.h"
#include "game/board/masu.h"
#include "game/board/math.h"
#include "game/board/model.h"
#include "game/board/opening.h"
#include "game/board/sai.h"
#include "game/board/status.h"
#include "game/board/tutorial.h"
#include "game/board/window.h"
void MBEffFadeOutSet(s16 maxTime);
void MBEffFadeCameraSet(u16 cameraBit);
void MBEffFadeCreate(s16 maxTime, u8 targetAlpha);
int MBMgCallExplodeCreate(void);
int MBBoardDataNumGet(int dataNum);
void MBWipeFadeInMain(int duration);

/*
 * w10Dll: the board tutorial. Entered from the board setup (MBObjectSetup board 9); it presents the
 * two lesson sets (4 player, and the 8 player team mode) through the MBTutorial* scene machinery.
 */

typedef struct W10Work_s {
    /* 0x00 */ u8 teamF : 1; /* team (8 player) lessons selected */
    /* 0x00 */ u8 retryF : 1; /* a lesson set just ended; the menu is reopened after it */
    /* 0x00 */ u8 quietF : 1; /* skip the closing wipe-out of the team lesson */
    /* 0x00 */ u8 pad : 5;
    /* 0x02 */ s16 page; /* menu page the cursor was left on */
    /* 0x04 */ s16 cursor; /* menu entry the cursor was left on */
} W10WORK; /* lives inside GwSystem.boardWork, 0x6 bytes used */

/* One lesson menu page: choice window message and up to 8 entries (codes W10MENU_*, or a scene function). */
typedef struct W10MenuPage_s {
    /* 0x00 */ u32 mess;
    /* 0x04 */ u32 item[8]; /* codes below 0xC, or a scene function (called with 0, 1) */
} W10MENUPAGE; /* size 0x24 */

#define W10MENU_NONE 0
#define W10MENU_TOP 1 /* back to the first page */
#define W10MENU_PREV 2
#define W10MENU_NEXT 3
#define W10MENU_RESULT_4P 4 /* ends the menu with this code: 4 player tutorial */
#define W10MENU_RESULT_TEAM 5
#define W10MENU_END 9 /* page entry that closes the whole tutorial */
#define W10MENU_BACK 0xA

/* Per player board state the lessons set up through W10TutorialReset; size 0x1C. */
typedef struct W10PlayerSetup_s {
    /* 0x00 */ s32 masuEvent; /* space chosen by event value, <= 0 picks the start space */
    /* 0x04 */ s32 star;
    /* 0x08 */ s32 coin;
    /* 0x0C */ s32 capsule[3]; /* -1 ends the list */
    /* 0x18 */ s32 unk18;
} W10PLAYERSETUP;

/* Capsule placed on a space by W10TutorialReset; size 0xC. */
typedef struct W10CapsuleMasu_s {
    /* 0x00 */ s32 masuEvent; /* same encoding as W10PlayerSetup.masuEvent; a negative value ends the list */
    /* 0x04 */ s32 param1;
    /* 0x08 */ s32 param0;
} W10CAPSULEMASU;

/* Sprite pair (banner, label) used by the sprite lessons; -1 when unused. */
typedef struct W10SprPair_s {
    /* 0x00 */ s16 sprId[2];
    /* 0x04 */ s16 type; /* minigame call type, index of W10MgCallTypeTbl (fn_1_3DDC only) */
} W10SPRPAIR;

/* MP7 board functions not yet declared by the shared headers. */
extern void MBScrollInit(int mode);
extern int MBCapsuleColCreate(int mode);
extern void MBShopInit(int dataNum);
extern void MBStarMasuNextSet(int masuId);
extern void MBPlayerEarlyTurnHookSet(MBHOOK hook);
extern void MBPlayerLateTurnHookSet(MBHOOK hook);
extern void MBPlayerOrderReturnReset(int playerNo);
extern int MBPlayerGrpFindPlayer(int grpNo, int idx);
extern s16 MBPlayerOtherGet(int playerNo);
extern void MBPlayerStarSet(int playerNo, int star);
extern void MBPlayerCoinSet(int playerNo, int coin);
extern void MBPlayerCapsuleRemoveAll(int playerNo);
extern int MBPlayerCapsuleAdd(int playerNo, int capsuleNo);
extern void MBPlayerPosResetAll(void);
extern BOOL MBPlayerMoveFlagCheck(int playerNo);
extern void MBCapsuleMasuParamSet(s16 masuId, s16 param0, s16 param1);
extern BOOL MBKillCheck(void);
extern OMOBJ *MBKoopaTimeTelopCreate(HuVec2f *pos, float a, float b, int c);
extern void MBKoopaTimeTelopKill(OMOBJ *obj);
extern void MBKoopaTimeTelopTPLvlSet(OMOBJ *obj, float a, float b);
extern void MBKoopaTimeTelopRise(OMOBJ *obj, int n);
extern BOOL MBKoopaTimeTelopCheck(OMOBJ *obj);
extern void MBKoopaTimeTelopFocus(OMOBJ *obj, int n);
extern void MBKoopaTimeTelopDustStart(OMOBJ *obj, int frames);
extern void MBKoopaTimeTelopSprStart(OMOBJ *obj);
extern s16 winPrio;
extern void MBPlayerMotionSpeedSet(int playerNo, float speed);
extern void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
extern void MBPlayerMotionEndWait(int playerNo);
extern void MBWalkNumDispSet(int playerNo, BOOL dispF);
extern void MBPlayerWinLoseVoicePlay(int playerNo, int motNo, int voiceNo);
extern void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
extern void MBPlayerCmdProcCreate(int playerNo);
extern void MBPlayerCmdProcStart(int playerNo);
extern void MBPlayerCmdProcWait(int playerNo);
extern void MBPlayerCmdEnd(int playerNo);
extern void MBPlayerCmdWaitPush(int playerNo, int time);
extern void MBPlayerCmdMoveToVPush(int playerNo, int motNo, int time, HuVecF *pos);
extern void MBPlayerCmdAngleSetPush(int playerNo, float angle);

/* Executor. */
void ObjectSetup(void);

/* Board create/kill hooks and board callbacks. */
void W10BoardCreate(void);
void W10BoardKill(void);
u32 W10MasuEventValueGet(int masuId);
int W10MasuFind(int masuEvent);
void W10Nop730(void);
void W10TutorialReset(int turnPlayerNo, int teamSub, W10PLAYERSETUP *players, W10CAPSULEMASU *capsules);
void W10ObjMain(OMOBJ *obj);
int W10MasuWalkPreHook(int playerNo, int masuId);
int W10MasuWalkPostHook(int playerNo, s16 masuId);
int W10MasuHatenaHook(int playerNo, int masuId);
void W10EarlyTurnHook(void);
void W10LateTurnHook(void);
void W10LightSet(void);
void W10LightReset(void);

/* Guide and camera helpers. */
void W10GuidePosSet(float x, float y, float z);
void W10GuideMove(float x, float y, float z, int time);
void W10GuideWalk(int time, float x, float y, float z);
void W10CameraReset(void);

/* Tutorial main process and the lesson menus. */
void W10TutorialMain(void);
u32 W10MenuExec(W10MENUPAGE *pages);
int W10Menu4P(int unused);
int W10MenuTeam(int unused);
int W10Play4P(int confirmF);
void W10PlayTeam(void);

/* 4 player lessons. */
void fn_1_1BB4(int unused);
int W10TimerStep(int idx);
void W10DiceHelp(void);
void fn_1_2254(int unused0, int unused1);
void fn_1_24A4(int unused0, int unused1);
void fn_1_2A58(int unused0, int unused1);
void fn_1_2D04(OMOBJ *obj);
void fn_1_3028(int unused0, int unused1);
void fn_1_31E0(int unused0, int unused1);
void fn_1_3460(int unused0, int unused1);
void fn_1_361C(int unused0, int unused1);
void fn_1_38CC(int unused0, int unused1);
void fn_1_3930(u32 mess, u8 *colors);
void fn_1_3A04(u32 mess, u8 *layout, int bannerNo, W10SPRPAIR *pair);
void fn_1_3DDC(W10SPRPAIR *pair);
void W10SprPairKill(W10SPRPAIR *pair);
void fn_1_41C8(int dataNo, W10SPRPAIR *pair);
void fn_1_43FC(int unused0, int retryF);
void fn_1_4A58(int unused0, int unused1);
void fn_1_4B9C(u32 mess, int dataNum);
int fn_1_4DEC(int unused0, int unused1);

/* Team (8 player) lessons. */
void fn_1_4E84(int unused0, int unused1);
void fn_1_5180(int unused0, int unused1);
void fn_1_52D0(int unused0, int unused1);
void fn_1_53A8(int unused0, int unused1);
void W10TeamEnd(int unused0, int unused1);

static int W10ModelData[3] = { 0x00F70001, 0, 0 };

static GWPLAYERCONF W10PlayerConf[8] = {
    { 0, 0, 0, 0, 1 }, { 2, 0, 0, 1, 1 }, { 3, 0, 0, 2, 1 }, { 4, 0, 0, 3, 1 },
    { 1, 0, 0, 0, 1 }, { 5, 0, 0, 1, 1 }, { 6, 0, 0, 2, 1 }, { 7, 0, 0, 3, 1 },
};
static f32 W10Data5C[6] = { 0.0f, 0.0f, 800.0f, -40.0f, 0.0f, 0.0f }; /* use not yet known */
static HuVecF W10OpeningRot = { -28.0f, 0.0f, 0.0f };
static HuVecF W10OpeningPos = { 0.0f, 0.0f, 0.0f };
static HuVecF W10CameraPos = { 0.0f, 0.0f, 0.0f };
static s8 W10GuideMotTbl[8] = { 1, 2, 3, 4, 5, -1, 0, 0 };

/* 4 player lesson menu: 4 pages (the last one is the closing page), zero page ends the table. */
static W10MENUPAGE W10Menu4PPages[5] = {
    { 0x000F0062, { 4, 7, 8, 0, 0, 0, 0, 0 } },
    { 0x000F0063, { 5, (u32)fn_1_2254, (u32)fn_1_24A4, (u32)fn_1_361C, (u32)fn_1_2A58, (u32)fn_1_3028, 3, 1 } },
    { 0x000F0064, { (u32)fn_1_31E0, (u32)fn_1_3460, (u32)fn_1_38CC, (u32)fn_1_43FC, (u32)fn_1_4A58, 1, 2, 0 } },
    { 0x000F0065, { 9, 0xA, 0, 0, 0, 0, 0, 0 } },
    { 0, { 0, 0, 0, 0, 0, 0, 0, 0 } },
};

/* Team lesson menu. */
static W10MENUPAGE W10MenuTeamPages[4] = {
    { 0x000F0062, { 4, 7, 8, 0, 0, 0, 0, 0 } },
    { 0x000F0067, { 6, (u32)fn_1_4E84, (u32)fn_1_53A8, (u32)fn_1_5180, (u32)fn_1_52D0, 1, 0, 0 } },
    { 0x000F0065, { 9, 0xA, 0, 0, 0, 0, 0, 0 } },
    { 0, { 0, 0, 0, 0, 0, 0, 0, 0 } },
};

static int W10Data1E4[8] = { 9, 7, 5, 2, 0, 0, 0, 0 }; /* per player initial counters of W10DiceHelp */
static u32 W10Data204[3] = { 0x31000000, 0x43900000, 0x43280000 }; /* not yet understood */
static int W10Data210[5] = { 0x00110008, 0x00110004, 0x00110005, 0x0011000F, -1 };
static f32 W10Data224[2] = { 288.0f, 168.0f };
static int W10Data22C[2] = { 0x13, 0x14 };
static int W10MgCallTypeTbl[12] = {
    0x000800A7, 0x000800A9, 0x000800AA, 0x000800AB, 0x000800AE, 0x000800A7,
    0x000800AC, 0x000800AF, 0x000800A8, 0x000800AD, 0x000800A7, 0x000800AD,
};
static u32 W10Data264[20] = {
    0x43300000, 0x42D51EB7, 0x43C80000, 0x42D51EB7, 0x43300000, 0x431A147A, 0x43C80000,
    0x431A147A, 0x43300000, 0x43499999, 0x43C80000, 0x43499999, 0x43300000, 0x43791EB8,
    0x43C80000, 0x43791EB8, 0x43300000, 0x439451EB, 0x43C80000, 0x439451EB,
}; /* 10 (x, y) float pairs */
static u8 W10Data2B4[4] = { 0, 1, 8, 9 };
static u8 W10Data2B8[4] = { 2, 3, 6, 7 };
static u8 W10Data2BC[4] = { 2, 6, 3, 7 };
static u8 W10Data2C0[8] = { 0, 4, 8, 5, 1, 2, 3, 1 };
static u8 W10Data2C8[4] = { 1, 2, 3, 4 };
static u8 W10Data2CC[4] = { 1, 2, 2, 1 };
static u8 W10Data2D0[4] = { 1, 1, 1, 1 };
static u8 W10Data2D4[4] = { 1, 1, 2, 2 };
static u8 W10Data2D8[4] = { 2, 2, 1, 2 };
static u8 W10Data2DC[4] = { 1, 1, 1, 2 };
static u8 W10Data2E0[4] = { 0, 1, 8, 9 };
static u8 W10Data2E4[24] = { 2, 3, 6, 7, 2, 6, 3, 7, 0, 4, 8, 5, 1, 2, 3, 1, 1, 2, 3, 4, 1, 2, 2, 1 };
static u8 W10Data2FC[16] = { 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 1, 2, 1, 1, 1, 2 };

/* .bss (declared in reverse address order) */
s16 W10Unused[3]; /* nothing reads or writes it */
static W10WORK *W10Work;
static s16 W10Mdl[1];
static int W10Counter[8];

void ObjectSetup(void)
{
    BOOL vibrateF;
    int i;

    GWPartySet(TRUE);
    _SetFlag(MB_FLAG_TUTORIAL);
    GwSystem.turnMax = 20;
    GwSystem.tagF = FALSE;
    GwSystem.bonusStarF = FALSE;
    GWMgInstDispSet(TRUE);
    GWMgComDispSet(TRUE);
    GwSystem.mgPack = 0;
    vibrateF = GwCommon.vibrateF;
    GwCommon.vibrateF = vibrateF;
    if (!vibrateF) {
        HuPadRumbleAllStop();
    }
    GWMessSpeedSet(1);
    MBTutorialModeSet(0);
    W10Work = (W10WORK *)GwSystem.boardWork;
    for (i = 0; i < 8; i++) {
        GwPlayerConf[i] = W10PlayerConf[i];
    }
    if (!_CheckFlag(MB_FLAG_SAVE_INIT)) {
        W10Work->teamF = FALSE;
        W10Work->retryF = FALSE;
        W10Work->quietF = FALSE;
        W10Work->page = 0;
        W10Work->cursor = 0;
    }
    if (!W10Work->teamF) {
        GwSystem.tagF = FALSE;
        MBPlayerNum = 4;
        MBPlayerTurnNum = 4;
        GwSystem.team = FALSE;
    } else {
        GwSystem.tagF = TRUE;
        GwSystem.turnParity = FALSE;
        MBPlayerNum = 8;
        MBPlayerTurnNum = 4;
        GwSystem.team = TRUE;
        GwPlayerConf[2].charNo = 4;
        GwPlayerConf[3].charNo = 3;
        GwPlayer[0].coin = 10;
        GwPlayer[1].coin = 10;
        GwPlayer[2].coin = 10;
        GwPlayer[3].coin = 10;
    }
    MBObjectSetup(9, W10BoardCreate, W10BoardKill);
}

/* Board create hook: loads the tutorial board model and installs the board hooks. */
void W10BoardCreate(void)
{
    int i;
    int boardNo;
    s16 *mdl = W10Mdl;

    boardNo = GWBoardNoGet();

    HuAudSndGrpSetSet(8);
    MBMasuInit(0xF70000);
    for (i = 0; i < 1; i++) {
        W10Mdl[i] = MBModelCreate(W10ModelData[i], NULL, FALSE);
        MBModelAttrSet(W10Mdl[i], 0x40000001);
    }
    MBScrollInit(0);
    MBCapsuleColCreate(-1);
    MBLightHookSet(W10LightSet, W10LightReset);
    MBPlayerEarlyTurnHookSet(W10EarlyTurnHook);
    MBPlayerLateTurnHookSet(W10LateTurnHook);
    MBOpeningHelpHookSet(NULL);
    MBOpeningStarHookSet(NULL);
    MBOpeningViewSet(&W10OpeningRot, &W10OpeningPos, 10000.0f);
    MBShopInit(0xF70002);
    MBMasuWalkPostHookSet((MASUEVENTHOOK)W10MasuWalkPostHook);
    MBMasuWalkPreHookSet(W10MasuWalkPreHook);
    MBMasuHatenaHookSet(W10MasuHatenaHook);
    MBStarMasuNextSet(MBMasuTypeFindPath(-1, 7));
    omAddObjEx(MBObjMan, 0x200C, 0, 0, -1, W10ObjMain);
    HuDataDirClose(0xF70000);
    MBTutorialMainFuncSet(W10TutorialMain);
}

void W10BoardKill(void)
{
    int i;

    for (i = 0; i < 1; i++) {
        if (W10Mdl[i] >= 0) {
            MBModelKill(W10Mdl[i]);
            W10Mdl[i] = -1;
        }
    }
}

/* Unused: no caller in the module. */
u32 W10MasuEventValueGet(int masuId)
{
    return MBMasuEventValueGet(MBMasuFlagGet(masuId), 0x1F);
}

/* Space for a W10PlayerSetup.masuEvent value: the start space for <= 0, else the space with that event. */
int W10MasuFind(int masuEvent)
{
    int masuId = 0;

    if (masuEvent <= 0) {
        masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    } else {
        masuId = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(masuEvent, 0x1F), 0x1F);
    }
    return masuId;
}

void W10Nop730(void)
{
}

/* Player number of group entry idx. */
static inline int W10PlayerNoGet(int idx)
{
    return MBPlayerGrpFindPlayer(idx, 0);
}

/* Puts the lesson's players (space, star, coin, capsules) and the capsule spaces in their starting state. */
void W10TutorialReset(int turnPlayerNo, int teamSub, W10PLAYERSETUP *players, W10CAPSULEMASU *capsules)
{
    int i;
    int j;
    int playerNo;
    int otherNo;

    GwSystem.turnNo = 1;
    GwSystem.turnPlayerNo = turnPlayerNo;
    GwSystem.turnParity = teamSub;
    MBPlayerOrderReturnReset(teamSub);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        playerNo = W10PlayerNoGet(i);
        otherNo = MBPlayerOtherGet(playerNo);
        GwPlayer[playerNo].masuId = W10MasuFind(players[i].masuEvent);
        if (otherNo >= 0) {
            GwPlayer[otherNo].masuId = W10MasuFind(players[i].masuEvent);
        }
        MBPlayerStarSet(playerNo, players[i].star);
        MBPlayerCoinSet(playerNo, players[i].coin);
        MBPlayerCapsuleRemoveAll(playerNo);
        for (j = 0; j < 3; j++) {
            /* MATCH HACK */
            if (((s32 *)&players[i])[j + 3] < 0) {
                break;
            }
            MBPlayerCapsuleAdd(playerNo, ((s32 *)&players[i])[j + 3]);
        }
    }
    MBPlayerPosResetAll();
    for (i = 1; i < MBMasuNumGet(); i++) {
        if (MBMasuCapsuleGet(i) >= 0) {
            MBMasuCapsuleSet(i, -1);
        }
    }
    if (capsules != NULL) {
        for (i = 0; capsules[i].masuEvent >= 0; i++) {
            MBCapsuleMasuParamSet(W10MasuFind(capsules[i].masuEvent), capsules[i].param0, capsules[i].param1);
        }
    }
}

void W10ObjMain(OMOBJ *obj)
{
    if (MBKillCheck()) {
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
}

int W10MasuWalkPreHook(int playerNo, int masuId)
{
    return 0;
}

int W10MasuWalkPostHook(int playerNo, s16 masuId)
{
    int ret = 0;
    u32 flag = MBMasuFlagGet(masuId);

    return ret;
}

int W10MasuHatenaHook(int playerNo, int masuId)
{
    int ret = 1;

    if (MBPlayerMoveFlagCheck(playerNo)) {
        return 1;
    }
    return ret;
}

void W10EarlyTurnHook(void)
{
}

void W10LateTurnHook(void)
{
}

void W10LightSet(void)
{
    Hu3DModelLightInfoSet(MBModelIDGet(W10Mdl[0]), TRUE);
    Hu3DFogSet(6000.0f, 70000.0f, 200, 200, 200);
}

void W10LightReset(void)
{
}

void W10GuidePosSet(float x, float y, float z)
{
    HuVecF pos;
    OMOBJ *guide;
    int modelId;

    pos.x = x;
    pos.y = y;
    pos.z = z;
    guide = MBTutorialGuideGet();
    modelId = (s16)MBGuideModelGet(guide);
    MBPosNormto3D(&pos, 4, &pos);
    MBModelPosSetV(modelId, &pos);
}

/* Glides the guide in from the left edge to (x, y, z) over time frames, then turns it to face front. */
void W10GuideMove(float x, float y, float z, int time)
{
    HuVecF cur;
    HuVecF start;
    HuVecF end;
    OMOBJ *guide;
    int modelId;
    int i;
    float t;

    guide = MBTutorialGuideGet();
    modelId = (s16)MBGuideModelGet(guide);
    MBGuideMotionSet(guide, 2, FALSE);
    MBModelRotSet(modelId, 0.0f, 90.0f, 0.0f);
    end.x = x;
    end.y = y;
    end.z = z;
    start = end;
    start.x = -1.2f;
    for (i = 0; i <= time; i++) {
        t = (float)i / (float)time;
        PSVECSubtract(&end, &start, &cur);
        PSVECScale(&cur, &cur, t);
        PSVECAdd(&start, &cur, &cur);
        MBPosNormto3D(&cur, 4, &cur);
        MBModelPosSetV(modelId, &cur);
        HuPrcVSleep();
    }
    time = 15;
    for (i = 0; i < time; i++) {
        t = (float)i / (float)time;
        MBModelRotSet(modelId, 0.0f, 90.0f * (1.0f - t), 0.0f);
        HuPrcVSleep();
    }
    MBGuideMotionSet(guide, 1, TRUE);
}

void W10GuideWalk(int time, float x, float y, float z)
{
    HuVecF cur;
    HuVecF start;
    HuVecF end;
    HuVecF rot;
    OMOBJ *guide;
    int modelId;
    int i;
    float t;
    float diff;

    guide = MBTutorialGuideGet();
    modelId = (s16)MBGuideModelGet(guide);
    MBGuideMotionSet(guide, 2, TRUE);
    MBModelPosGet(modelId, &cur);
    MB3DtoPosNorm(&cur, 4, &start);
    end = start;
    end.x = -1.2f;
    for (i = 0; i <= time; i++) {
        t = (float)i / (float)time;
        PSVECSubtract(&end, &start, &cur);
        PSVECScale(&cur, &cur, t);
        PSVECAdd(&start, &cur, &cur);
        MBPosNormto3D(&cur, 4, &cur);
        MBModelPosSetV(modelId, &cur);
        MBModelRotGet(modelId, &rot);
        diff = MBAngleWrap2(-90.0f, rot.y);
        diff = MBAngleWrap2(rot.y + 0.15f * diff, 0.0f);
        MBModelRotSet(modelId, 0.0f, diff, 0.0f);
        HuPrcVSleep();
    }
    MBGuideMotionSet(guide, 1, FALSE);
    MBModelRotSet(modelId, 0.0f, 0.0f, 0.0f);
}

void W10CameraReset(void)
{
    MBCameraFocusReset();
    MBCameraSkipSet(FALSE);
    MBCameraPosTargetSetV(&W10CameraPos);
    MBCameraZoomSet(10000.0f);
    MBCameraRotSet(-40.0f, 0.0f, 0.0f);
}

/* Tutorial process: guide intro, then the lesson menu or a lesson set played directly. */
void W10TutorialMain(void)
{
    int result;

    MBTutorialGuideCreate(W10GuideMotTbl, TRUE);
    W10GuidePosSet(-0.75f, -0.8f, -600.0f);
    MBAudFXPlay(0x391);
    if (!W10Work->retryF) {
        if (!W10Work->teamF) {
            result = W10Menu4P(0);
        } else {
            result = W10MenuTeam(0);
        }
    } else {
        MBTutorialExitOnSet(TRUE);
        W10Work->retryF = FALSE;
        W10Work->quietF = FALSE;
        MBMusBoardPlay();
        if (!W10Work->teamF) {
            if (W10Play4P(1)) {
                W10Work->teamF = TRUE;
                W10Work->retryF = TRUE;
            }
        } else {
            W10Work->teamF = FALSE;
            W10PlayTeam();
        }
        result = 1;
    }
    MBTutorialModeSet(result);
    MBTutorialExitOnSet(FALSE);
    MBTutorialExitSet();
    HuPrcEnd();
}

/* Paged lesson chooser. Returns an item code (W10MENU_RESULT_*, W10MENU_END) or a scene function address. */
/* Entry i of page p counting the message as entry 0 (choice numbers are 1-based). */
#define ITEM(p, i) ((&pages[p].mess)[i])
u32 W10MenuExec(W10MENUPAGE *pages)
{
    int key;
    int choice;
    int tagF;
    int cursor = 0;
    int choiceWin;
    int savedCursor = 0;
    int page = 0;
    int savedPage = 0;
    HuVec2f size;
    int helpWin = -1;
    u32 result = 0;
    int lastPage;

    page = W10Work->page;
    cursor = W10Work->cursor;
    for (lastPage = 0; pages[lastPage].item[0] != W10MENU_END; lastPage++) {
    }
    tagF = GwSystem.tagF;
    key = tagF ? 8 : 7;
    MBTutorialExitOnSet(FALSE);
    if (helpWin < 0) {
        helpWin = MBWinCreateHelp(0xF0052);
        MBWinMesMaxSizeGet(helpWin, &size);
        MBWinPosSet(helpWin, 288.0f - ((s16)size.x / 2), 400);
        MBWinPriSet(helpWin, winPrio + 100);
    }
    result = 0;
    while (result == 0) {
        choiceWin = MBWinCreateChoice(2, pages[page].mess, 0, cursor);
        MBWinPlayerDisable(choiceWin, -1);
        MBWinDispSet(helpWin, TRUE);
        MBWinWait(choiceWin);
        MBWinDispSet(helpWin, FALSE);
        choice = MBWinChoiceGet(choiceWin) + 1;
        if (choice == 0) {
            if (page != lastPage) {
                savedPage = page;
                savedCursor = cursor;
                page = lastPage;
                cursor = 0;
            } else {
                page = savedPage;
                cursor = savedCursor;
            }
        } else if (ITEM(page, choice) == W10MENU_BACK) {
            page = savedPage;
            cursor = savedCursor;
        } else if (ITEM(page, choice) == W10MENU_PREV) {
            page--;
            cursor = 0;
        } else if (ITEM(page, choice) == W10MENU_NEXT) {
            page++;
            cursor = 0;
        } else if (ITEM(page, choice) == W10MENU_TOP) {
            page = 0;
            cursor = 0;
            while (key != ITEM(page, cursor + 1)) {
                cursor++;
            }
        } else if (ITEM(page, choice) != W10MENU_NONE) {
            if (key == ITEM(page, choice)) {
                page++;
                cursor = 0;
            } else {
                cursor = choice - 1;
                result = ITEM(page, choice);
            }
        }
    }
    if (helpWin >= 0) {
        MBWinKill(helpWin);
    }
    W10Work->page = page;
    W10Work->cursor = cursor;
    return result;
}

/* 4 player lesson menu. Returns 1 normally, 0 when the closing page was chosen. */
int W10Menu4P(int unused)
{
    int state = 0;
    int result = 1;
    u32 sel = 0;
    void (*scene)(int, int);

    while (state >= 0) {
        MBTutorialExitOnSet(FALSE);
        MBTutorialCallResult(1, 0);
        W10CameraReset();
        MBStatusDispForceSetAll(FALSE);
        MBStatusColorAllSet(0);
        MBMusFadeOutSpeed(0, 800);
        MBWipeFadeInMain(48);
        sel = W10MenuExec(W10Menu4PPages);
        if (sel == W10MENU_END) {
            state = -1;
        } else if (sel == 8) {
            W10Work->teamF = TRUE;
            W10Work->retryF = FALSE;
            W10Work->page = 1;
            W10Work->cursor = 0;
            state = -2;
        } else if (sel == W10MENU_RESULT_4P) {
            W10Work->teamF = FALSE;
            W10Work->retryF = TRUE;
            W10Work->quietF = FALSE;
            state = -2;
        } else if (sel == W10MENU_RESULT_TEAM) {
            MBWipeFadeOut();
            MBTutorialExitOnSet(TRUE);
            W10Work->quietF = FALSE;
            W10Play4P(0);
        } else if (sel > 0xB) {
            MBWipeFadeOut();
            MBTutorialExitOnSet(TRUE);
            scene = (void (*)(int, int))sel;
            scene(0, 1);
        }
        MBTutorialExitOnSet(FALSE);
    }
    if (state == -1) {
        result = 0;
    }
    return result;
}

/* Team lesson menu. Returns 1 normally, 0 when the closing page was chosen. */
int W10MenuTeam(int unused)
{
    int state = 0;
    int result = 1;
    u32 sel = 0;
    void (*scene)(int, int);

    while (state >= 0) {
        MBTutorialExitOnSet(FALSE);
        MBTutorialCallResult(1, 0);
        W10CameraReset();
        MBStatusDispForceSetAll(FALSE);
        MBStatusColorAllSet(0);
        MBMusFadeOutSpeed(0, 800);
        MBWipeFadeInMain(48);
        sel = W10MenuExec(W10MenuTeamPages);
        if (sel == W10MENU_END) {
            state = -1;
        } else if (sel == 7) {
            W10Work->teamF = FALSE;
            W10Work->retryF = FALSE;
            W10Work->page = 1;
            W10Work->cursor = 0;
            state = -2;
        } else if (sel == W10MENU_RESULT_4P) {
            W10Work->teamF = FALSE;
            W10Work->retryF = TRUE;
            W10Work->quietF = FALSE;
            state = -2;
        } else if (sel == 6) {
            MBWipeFadeOut();
            MBTutorialExitOnSet(TRUE);
            W10Work->quietF = TRUE;
            W10PlayTeam();
        } else if (sel > 0xB) {
            MBWipeFadeOut();
            MBTutorialExitOnSet(TRUE);
            scene = (void (*)(int, int))sel;
            scene(0, 1);
        }
        MBTutorialExitOnSet(FALSE);
    }
    if (state == -1) {
        result = 0;
    }
    return result;
}

/* Plays all 4 player scenes in order; with confirmF asks whether to repeat. Returns the prompt's choice. */
int W10Play4P(int confirmF)
{
    int ret = 0;

    MBMusBoardPlay();
    fn_1_1BB4(0);
    fn_1_2254(0, 0);
    fn_1_361C(0, 0);
    fn_1_24A4(0, 0);
    fn_1_2A58(0, 0);
    fn_1_3028(0, 0);
    fn_1_31E0(0, 0);
    fn_1_3460(0, 0);
    fn_1_38CC(0, 0);
    fn_1_43FC(0, 0);
    fn_1_4A58(0, 0);
    if (confirmF) {
        ret = fn_1_4DEC(0, 0);
    }
    return ret;
}

/* Plays all team scenes in order. */
void W10PlayTeam(void)
{
    MBMusBoardPlay();
    fn_1_4E84(0, 0);
    fn_1_5180(0, 0);
    fn_1_52D0(0, 0);
    fn_1_53A8(0, 0);
    W10TeamEnd(0, 0);
}

/* 4P scene 0: intro and dice lesson. */
void fn_1_1BB4(int unused)
{
    int order[8] = { 3, 0, 2, 1, 0, 0, 0, 0 };
    W10PLAYERSETUP setup[4] = {
        { 0, 0, 0, { -1, -1, -1 }, -1 },
        { 0, 0, 0, { -1, -1, -1 }, -1 },
        { 0, 0, 0, { -1, -1, -1 }, -1 },
        { 0, 0, 0, { -1, -1, -1 }, -1 },
    };
    HuVecF masuPos;
    OMOBJ *guide;
    int masuId;
    int winNo;
    int i;
    int playerNo;

    MBTutorialCallResult(1, 0);
    W10TutorialReset(0, 0, setup, NULL);
    MBTutorialCallResult(1, 0);
    W10GuidePosSet(-1.5f, -0.8f, -600.0f);
    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(masuId, &masuPos);
    masuPos.x -= 300.0f;
    masuPos.y += 500.0f;
    masuPos.z -= 300.0f;
    for (i = 0; i < MBPlayerNum; i++) {
        playerNo = order[i];
        MBPlayerPosFixSnapSet(playerNo, 0);
        MBPlayerPosSetV(playerNo, &masuPos);
        masuPos.x += 200.0f;
        MBPlayerCommonMotionCreate(playerNo, 5);
        MBPlayerCommonMotionCreate(playerNo, 6);
        MBPlayerCommonMotionCreate(playerNo, 7);
        MBPlayerCommonMotionCreate(playerNo, 9);
        MBPlayerDispSet(playerNo, FALSE);
    }
    W10CameraReset();
    MBCameraPosTargetSet(0.0f, 0.0f, 1000.0f);
    MBCameraRotSet(-40.0f, -30.0f, 0.0f);
    MBStatusDispForceSetAll(FALSE);
    MBWipeFadeInMain(60);
    {
        HuVecF camRot = { -20.0f, 0.0f, 0.0f };
        HuVecF camOfs = { 0.0f, 130.0f, 0.0f };

        MBCameraMasuViewSet(masuId, &camRot, &camOfs, MBCameraViewZoomGet(0), -1.0f, 180);
    }
    MBCameraMotionWait();
    MBMasuPosGet(masuId, &masuPos);
    masuPos.x -= 300.0f;
    for (i = 0; i < MBPlayerNum; i++) {
        playerNo = order[i];
        MBPlayerDispSet(playerNo, TRUE);
        MBPlayerCmdProcCreate(playerNo);
        MBPlayerCmdProcStart(playerNo);
        MBPlayerCmdWaitPush(playerNo, i * 20 + 2);
        MBPlayerCmdMoveToVPush(playerNo, 5, 45, &masuPos);
        MBPlayerCmdAngleSetPush(playerNo, 0.0f);
        masuPos.x += 200.0f;
    }
    guide = MBTutorialGuideGet();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerCmdEnd(i);
        MBPlayerCmdProcWait(i);
    }
    winNo = MBTutorialWinCreate(0xF0000);
    MBTutorialWinKeyWait(winNo);
    MBTutorialWinMesExec(0xF0001);
    W10DiceHelp();
    MBTutorialWinMesExec(0xF0007);
    HuPrcSleep(30);
    MBWipeFadeOut();
    MBPlayerPosResetAll();
}

int W10TimerStep(int idx)
{
    if (W10Counter[idx] != 0) {
        if (--W10Counter[idx] == 0) {
            return 0x100;
        }
    }
    return 0;
}

/* Dice help: every player rolls a tutorial dice (value from W10Data1E4) with a pad timer, then names are shown. */
void W10DiceHelp(void)
{
    int i;
    int winNo;
    int grp;

    for (i = 0; i < MBPlayerNum; i++) {
        MBSaiTutorialExec(i, 0, NULL, W10Data1E4[i] - 1, FALSE, FALSE, NULL, 0);
        W10Counter[i] = MBRandMod(30) + 30;
        MBSaiPadBtnHookSet(i, (SAIPADBTNHOOK)W10TimerStep);
    }
    while (!MBSaiKillCheckAll()) {
        MBTutorialVSleep();
    }
    winNo = MBWinCreate(1, 0xF0002, 0);
    MBWinPlayerDisable(winNo, -1);
    MBWinWait(winNo);
    for (i = 0; i < MBPlayerNum; i++) {
        winNo = MBWinCreate(1, 0xF0003 + i, 0);
        MBWinInsertMesSet(winNo, MBPlayerNameMesGet(i), 0);
        MBWinPlayerDisable(winNo, -1);
        MBWinWait(winNo);
        MBSaiNumShrinkSet(i);
        grp = GwPlayer[i].grp;
        MBStatusDispSet(grp, TRUE);
        MBPlayerWinLoseVoicePlay(i, 9, 0x201);
        MBPlayerMotionShiftSet(i, 9, 0.0f, 8.0f, 0);
        MBPlayerMotionEndWait(i);
        MBPlayerMotIdleSet(i);
    }
}

/* 4P scene: turn order and space types. */
void fn_1_2254(int unused, int mode)
{
    int winNo;

    W10GuidePosSet(-0.75f, -0.8f, -600.0f);
    {
        W10PLAYERSETUP setup[4] = {
            { 0, 0, 10, { -1, -1, -1 }, -1 },
            { 0, 0, 10, { -1, -1, -1 }, -1 },
            { 0, 0, 10, { -1, -1, -1 }, -1 },
            { 0, 0, 10, { -1, -1, -1 }, -1 },
        };

        MBTutorialCallResult(1, 1);
        W10TutorialReset(0, 0, setup, NULL);
    }
    MBTutorialTurnCall(1);
    MBTutorialWinMesExec(0xF0008);
    MBTutorialCallWait(7);
    winNo = MBTutorialWinCreate(0xF0009);
    MBWinInsertMesSet(winNo, (u32)W10Data204, 0);
    MBWinInsertMesSet(winNo, (u32)W10Data204, 1);
    MBTutorialWinKeyWait(winNo);
    MBTutorialCallWait(0xB);
    MBTutorialWinMesExec(0xF000A);
    MBTutorialWinMesMasuExec(0xF000B, 0xF70003);
    MBTutorialTurnCall(2);
    MBTutorialMesMasuCall(0xB, 0xF000C, 0xF70004);
    MBTutorialTurnCall(3);
    MBTutorialMesMasuCall(5, 0xF000D, 0xF70005);
    MBTutorialTurnCall(4);
    MBTutorialMesMasuCall(5, 0xF000E, 0xF70006);
    if (mode == 0) {
        MBTutorialCallWait(3);
        W10CameraReset();
        MBWipeDissolveFadeIn();
        MBTutorialWinMesExec(0xF000F);
        MBWipeDissolveFadeOut();
    } else {
        MBMusFadeOutSpeed(0, 1000);
    }
}

/* 4P scene: board spaces (blue, red, happening) with player motions and sound effects. */
void fn_1_24A4(int unused0, int unused1)
{
    W10PLAYERSETUP setup[4] = {
        { 1, 0, 13, { -1, -1, -1 }, -1 },
        { 2, 0, 7, { -1, -1, -1 }, -1 },
        { 3, 0, 10, { -1, -1, -1 }, -1 },
        { 4, 0, 10, { -1, -1, -1 }, -1 },
    };
    HuVecF pos;
    int mdl;
    int winNo;
    int steps;
    int i;
    int remain;
    float t;

    MBTutorialCallResult(1, 1);
    W10TutorialReset(0, 1, setup, NULL);
    MBTutorialTurnCall(4);
    MBTutorialMesMasuCall(5, 0xF0010, 0xF70007);
    MBTutorialTurnCall(4);
    MBTutorialMesMasuCall(5, 0xF0011, 0xF70008);
    MBTutorialTurnCall(4);
    MBTutorialCallWait(5);
    MBPlayerCommonMotionCreate(2, 0xB);
    MBPlayerCommonMotionCreate(2, 0x14);
    MBPlayerCommonMotionCreate(2, 0xE);
    MBPlayerMotionShiftSet(2, 0x14, 0.0f, 16.0f, 0x40000001);
    mdl = (s16)MBModelCreate(0x110000, W10Data210, FALSE);
    HuDataDirClose(0x110000);
    MBMotionSet(mdl, 2, 0);
    MBMotionTimeSet(mdl, 35.0f);
    MBMotionSpeedSet(mdl, 0.0f);
    MBModelDispSet(mdl, FALSE);
    MBCameraPlayerViewNextSet(2, 0);
    MBTutorialWinMesMasuExec(0xF0012, 0xF70009);
    HuPrcSleep(60);
    MBModelDispSet(mdl, TRUE);
    MBPlayerPosGet(2, &pos);
    steps = 30;
    for (i = 1; i <= steps; i++) {
        remain = steps - i;
        t = (float)remain / (float)steps;
        MBModelPosSet(mdl, pos.x, pos.y + MBSinDeg(70.0f * t) * 8.0f * 100.0f, pos.z);
        if (remain == 10) {
            MBMotionSpeedSet(mdl, 1.0f);
        }
        if (remain == 10) {
            MBPlayerMotionSet(2, 0xE, 0);
        }
        HuPrcVSleep();
    }
    MBPlayerMotionSpeedSet(2, 0.0f);
    MBAudFXPlay(0x34C);
    MBCameraQuakeSet(30, 400.0f);
    HuPrcSleep(30);
    MBMotionShiftSet(mdl, 3, 0.0f, 16.0f, 0);
    MBAudFXPlay(0x34D);
    winNo = MBWinCreate(1, 0xF0013, 7);
    MBWinPlayerDisable(winNo, -1);
    MBWinWait(winNo);
    MBMotionShiftSet(mdl, 1, 110.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x34F);
    winNo = MBWinCreate(1, 0xF0014, 7);
    MBWinPlayerDisable(winNo, -1);
    MBWinWait(winNo);
    MBMotionShiftSet(mdl, 3, 0.0f, 16.0f, 0);
    MBAudFXPlay(0x352);
    winNo = MBWinCreate(1, 0xF0015, 7);
    MBWinPlayerDisable(winNo, -1);
    MBWinWait(winNo);
    MBMotionShiftSet(mdl, 2, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(20);
    MBAudFXPlay(0x350);
    MBModelPosGet(mdl, &pos);
    steps = 30;
    for (i = 0; i <= steps; i++) {
        t = (float)i / (float)steps;
        MBModelPosSet(mdl, pos.x, pos.y + MBSinDeg(70.0f * t) * 8.0f * 100.0f, pos.z);
        if (i >= 15) {
            MBMotionSpeedSet(mdl, 0.0f);
        }
        HuPrcVSleep();
    }
    MBModelKill(mdl);
    MBPlayerMotionSpeedSet(2, 1.0f);
    MBPlayerMotionEndWait(2);
    MBPlayerMotionShiftSet(2, 0xB, 0.0f, 16.0f, 0x40000001);
    MBTutorialWinMesExec(0xF0016);
    MBPlayerMotIdleSet(2);
    HuPrcSleep(18);
    MBPlayerCommonMotionKill(2, 0xB);
    MBPlayerCommonMotionKill(2, 0x14);
    MBPlayerCommonMotionKill(2, 0xE);
}

/* Work of the status sprite object created by fn_1_2A58. */
typedef struct W10StatusWork_s {
    /* 0x00 */ u8 initF : 1;
    /* 0x00 */ u8 killF : 1;
    /* 0x02 */ s16 playerNo;
    /* 0x04 */ s16 grpId;
    /* 0x06 */ s16 timer;
    /* 0x08 */ s16 frame;
} W10STATUSWORK;

/* 4P scene: capsules (MBTutorialCapsuleUseCall); creates the status sprite object fn_1_2D04. */
void fn_1_2A58(int unused0, int fadeF)
{
    HuVecF pos;
    int winNo;
    OMOBJ *obj;
    W10STATUSWORK *work;

    if (unused0 == 0) {
        W10PLAYERSETUP setup[4] = {
            { 5, 0, 13, { 11, -1, -1 }, -1 },
            { 6, 0, 7, { 15, -1, -1 }, -1 },
            { 7, 0, 10, { 21, -1, -1 }, -1 },
            { 4, 0, 10, { 0, -1, -1 }, -1 },
        };
        W10CAPSULEMASU capsules[3] = {
            { 9, 3, 10 },
            { 12, 0, 20 },
            { -1, -1, -1 },
        };
        MBTutorialCallResult(1, 1);
        W10TutorialReset(3, 1, setup, capsules);
        MBTutorialCallWait(4);
        MBMusBoardPlay();
        if (fadeF == 0) {
            MBTutorialWinMesExec(0xF001A);
        } else {
            MBTutorialWinMesExec(0xF006A);
        }
        MBTutorialCapsuleUseCall(0);
        MBTutorialCallWait(0x11);
        winNo = MBTutorialWinCreate(0xF001B);
        MBWinInsertMesSet(winNo, MBPlayerNameMesGet(3), 0);
        MBTutorialWinKeyWait(winNo);
        MBTutorialCallWait(6);
        MBTutorialResultSet(1);
        MBStatusPosGet(3, &pos);
        MBStatusMoveTo(3, NULL, (HuVecF *)W10Data224);
        while (!MBStatusOffCheckAll()) {
            HuPrcVSleep();
        }
        obj = omAddObjEx(MBObjMan, 0x100, 0, 0, -1, fn_1_2D04);
        work = (W10STATUSWORK *)&obj->work[0];
        memset(work, 0, sizeof(*work));
        work->playerNo = 3;
        MBTutorialWinMesExec(0xF001C);
        work->killF = TRUE;
        MBStatusMoveTo(3, NULL, &pos);
        while (!MBStatusOffCheckAll()) {
            HuPrcVSleep();
        }
        MBStatusDispForceSetAll(TRUE);
        MBTutorialTurnCall(4);
        MBTutorialGuideCall(8);
        MBTutorialCallResult(0x16, 0);
        MBTutorialMesCall(0x17, 0xF001D);
        MBTutorialCallResult(0x14, 1);
        MBTutorialWinMesExec(0xF001E);
        MBTutorialCallWait(0x15);
        MBTutorialResultSet(0x17);
        MBTutorialWinMesExec(0xF001F);
        MBTutorialCallWait(5);
        if (fadeF != 0) {
            MBMusFadeOutSpeed(0, 1000);
        }
    }
}


/* Object callback: pulsing status sprite pair next to player 3's status panel. */
void fn_1_2D04(OMOBJ *obj)
{
    W10STATUSWORK *work = (W10STATUSWORK *)&obj->work[0];
    HuVec2f pos0;
    HuVec2f pos1;
    int i;
    int sprId;
    float scale;

    if (MBKillCheck()) {
        work->killF = TRUE;
    }
    if (work->killF) {
        if (work->initF && work->grpId >= 0) {
            HuSprGrpKill(work->grpId);
            work->grpId = -1;
        }
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (!work->initF) {
        work->initF = TRUE;
        work->grpId = HuSprGrpCreate(2);
        for (i = 0; i < 2; i++) {
            sprId = HuSprCreate(MBStatusAnimGet(work->playerNo, W10Data22C[i]), MBStatusSprPriGet(work->playerNo, W10Data22C[i]) - 10, 0);
            HuSprGrpMemberSet(work->grpId, i, sprId);
            HuSprAttrSet(work->grpId, i, 8);
            HuSprBankSet(work->grpId, i, MBStatusBankGet(work->playerNo, W10Data22C[i]));
        }
        MBStatusSprPosGet(work->playerNo, W10Data22C[0], &pos0);
        MBStatusSprPosGet(work->playerNo, W10Data22C[1], &pos1);
        pos1.x -= pos0.x;
        pos1.y -= pos0.y;
        HuSprGrpPosSet(work->grpId, pos0.x, pos0.y);
        HuSprPosSet(work->grpId, 1, pos1.x, pos1.y);
        HuSprGrpScaleSet(work->grpId, 2.0f, 2.0f);
    }
    scale = work->timer / 30.0f;
    scale = 1.0f + 0.5f * MBSinDeg(180.0f * scale);
    HuSprGrpScaleSet(work->grpId, scale, scale);
    HuSprBankSet(work->grpId, 1, work->frame);
    if (work->frame == 0) {
        HuSprAttrSet(work->grpId, 1, 4);
    } else {
        HuSprAttrReset(work->grpId, 1, 4);
    }
    if (++work->timer >= 30U) {
        work->timer = 0;
        if (++work->frame >= 3) {
            work->frame = 0;
        }
    }
}

/* 4P scene: capsule effect lesson (capsule 11, path to a happening space, then the camera view). */
void fn_1_3028(int unused0, int unused1)
{
    W10PLAYERSETUP setup[4] = {
        { 5, 0, 13, { 11, -1, -1 }, -1 },
        { 6, 0, 7, { 15, -1, -1 }, -1 },
        { 7, 0, 10, { 21, -1, -1 }, -1 },
        { 16, 0, 8, { 0, 23, -1 }, -1 },
    };
    W10CAPSULEMASU capsules[3] = {
        { 9, 3, 10 },
        { 12, 0, 20 },
        { -1, -1, -1 },
    };

    MBTutorialCallResult(1, 1);
    W10TutorialReset(0, 1, setup, capsules);
    MBTutorialCapsuleUseCall(11);
    MBTutorialMesCall(0x11, 0xF0020);
    MBTutorialCallResult(0x12, (s16)MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(8, 0x1F), 0x1F));
    MBTutorialWinMesExec(0xF0021);
    MBTutorialMesCall(0x13, 0xF0022);
    MBTutorialTurnCall(4);
    MBTutorialGuideCall(4);
    MBTutorialCallWait(5);
    MBWipeDissolveFadeOut();
    MBCameraViewWarp(GwSystem.turnPlayerNo, 0);
    MBWipeDissolveFadeIn();
    MBTutorialWinMesExec(0xF0023);
    MBTutorialCapsuleUseCall(15);
    MBTutorialCallResult(0x12, (s16)MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(8, 0x1F), 0x1F));
    MBTutorialMesCall(0x13, 0xF0024);
    MBTutorialTurnCall(2);
    MBTutorialGuideCall(4);
    MBTutorialMesCall(11, 0xF0025);
}

/* 4P scene: capsule effect lesson with several effect targets (MBTutorialMultiCall) and camera views. */
void fn_1_31E0(int unused0, int unused1)
{
    W10PLAYERSETUP setup[4] = {
        { 9, 0, 3, { -1, -1, -1 }, -1 },
        { 8, 0, 12, { -1, -1, -1 }, -1 },
        { 7, 0, 10, { 21, -1, -1 }, -1 },
        { 16, 0, 18, { 0, 23, -1 }, -1 },
    };
    W10CAPSULEMASU capsules[4] = {
        { 8, 1, 15 },
        { 9, 3, 10 },
        { 12, 0, 20 },
        { -1, -1, -1 },
    };

    MBTutorialCallResult(1, 1);
    W10TutorialReset(2, 1, setup, capsules);
    MBTutorialCapsuleUseCall(21);
    MBTutorialMesCall(0x11, 0xF0026);
    MBTutorialCallResult(0x12, (s16)MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(10, 0x1F), 0x1F));
    MBTutorialMesCall(0x13, 0xF0027);
    MBTutorialTurnCall(7);
    MBTutorialGuideCall(4);
    MBTutorialMultiCall(10, 3);
    MBPlayerMotIdleSet(GwSystem.turnPlayerNo);
    MBTutorialWinMesExec(0xF0028);
    MBCameraPush();
    MBCameraMasuViewSet(MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(12, 0x1F), 0x1F), NULL, NULL, -1.0f, -1.0f, 60);
    MBCameraMotionWait();
    MBTutorialWinMesExec(0xF0029);
    MBCameraPop(40);
    MBCameraMotionWait();
    MBTutorialMultiCall(10, 3);
    MBPlayerMotIdleSet(GwSystem.turnPlayerNo);
    MBTutorialWinMesExec(0xF002A);
    MBWalkNumDispSet(GwSystem.turnPlayerNo, FALSE);
    MBCameraPush();
    MBCameraMasuViewSet(MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(12, 0x1F), 0x1F), NULL, NULL, -1.0f, -1.0f, 30);
    MBCameraMotionWait();
    MBTutorialWinMesExec(0xF002B);
    MBCameraPop(20);
    MBCameraMotionWait();
    MBWalkNumDispSet(GwSystem.turnPlayerNo, TRUE);
}

/* 4P scene: capsule effect lesson ending in a choice (fadeF skips the closing camera shot). */
void fn_1_3460(int unused0, int fadeF)
{
    W10PLAYERSETUP setup[4] = {
        { 9, 0, 3, { -1, -1, -1 }, -1 },
        { 8, 0, 12, { -1, -1, -1 }, -1 },
        { 21, 0, 3, { -1, -1, -1 }, -1 },
        { 16, 0, 18, { 0, 23, -1 }, -1 },
    };
    W10CAPSULEMASU capsules[4] = {
        { 8, 1, 15 },
        { 9, 3, 10 },
        { 10, 2, 21 },
        { -1, -1, -1 },
    };

    MBTutorialCallResult(1, 1);
    W10TutorialReset(3, 1, setup, capsules);
    MBTutorialTurnCall(2);
    MBTutorialCallResult(0x16, 40);
    MBTutorialCallResult(0x12, (s16)MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(13, 0x1F), 0x1F));
    MBTutorialMesMasuCall(5, 0xF002E, 0xF7000A);
    if (fadeF == 0) {
        MBTutorialCallWait(3);
        W10CameraReset();
        MBStatusDispForceSetAll(FALSE);
        MBWipeFadeInMain(30);
        MBTutorialWinMesExec(0xF002F);
        MBWipeFadeOut();
    } else {
        MBMusFadeOutSpeed(0, 1000);
    }
}

/* 4P scene: Koopa time telop (Koopa Time rules). */
void fn_1_361C(int unused0, int fadeF)
{
    HuVec2f ofs = { 0.0f, 0.0f };
    OMOBJ *telop;
    u32 i;
    float lvl;

    MBTutorialCallResult(1, 0);
    MBStatusDispForceSetAll(FALSE);
    telop = MBKoopaTimeTelopCreate(&ofs, 1.0f, 0.0f, 0);
    MBWipeFadeInMain(30);
    for (i = 1; i <= 30; i++) {
        lvl = (int)i / 30.0f;
        MBKoopaTimeTelopTPLvlSet(telop, 1.0f, lvl);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x355);
    MBKoopaTimeTelopRise(telop, 1);
    while (!MBKoopaTimeTelopCheck(telop)) {
        HuPrcVSleep();
    }
    MBKoopaTimeTelopDustStart(telop, 18);
    while (!MBKoopaTimeTelopCheck(telop)) {
        HuPrcVSleep();
    }
    MBMusBoardPlay();
    if (fadeF == 0) {
        MBTutorialWinMesExec(0xF0017);
    } else {
        MBTutorialWinMesExec(0xF0069);
    }
    MBKoopaTimeTelopRise(telop, 2);
    while (!MBKoopaTimeTelopCheck(telop)) {
        HuPrcVSleep();
    }
    MBKoopaTimeTelopDustStart(telop, 18);
    while (!MBKoopaTimeTelopCheck(telop)) {
        HuPrcVSleep();
    }
    MBTutorialWinMesExec(0xF0018);
    MBKoopaTimeTelopRise(telop, 3);
    while (!MBKoopaTimeTelopCheck(telop)) {
        HuPrcVSleep();
    }
    MBKoopaTimeTelopRise(telop, 5);
    while (!MBKoopaTimeTelopCheck(telop)) {
        HuPrcVSleep();
    }
    MBKoopaTimeTelopFocus(telop, 3);
    while (!MBKoopaTimeTelopCheck(telop)) {
        HuPrcVSleep();
    }
    MBKoopaTimeTelopDustStart(telop, 120);
    while (!MBKoopaTimeTelopCheck(telop)) {
        HuPrcVSleep();
    }
    MBKoopaTimeTelopSprStart(telop);
    while (!MBKoopaTimeTelopCheck(telop)) {
        HuPrcVSleep();
    }
    MBTutorialWinMesExec(0xF0019);
    if (fadeF != 0) {
        MBMusFadeOutSpeed(0, 1000);
    }
    MBWipeFadeOut();
    MBKoopaTimeTelopKill(telop);
}

/* 4P scene: star space view. */
void fn_1_38CC(int unused0, int unused1)
{
    MBTutorialCallResult(1, 0);
    MBMusBoardPlay();
    MBTutorialViewMasuSet(MBMasuTypeFindPath(-1, 7));
    MBTutorialVSleep();
    MBCameraZoomSet(MBCameraViewZoomGet(1));
    MBWipeFadeInMain(30);
    MBTutorialWinMesExec(0xF0044);
    MBWipeDissolveFadeOut();
}

/* Shows a message window while cycling every turn player's status rainbow colors. */
void fn_1_3930(u32 mess, u8 *colors)
{
    int winNo = -1;
    int frame;
    int i;

    if (mess != 0) {
        winNo = MBTutorialWinCreate(mess);
    }
    for (frame = 0; frame <= 36U; frame++) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            MBStatusRainbowSet(i, (float)frame / 36.0f, colors[i]);
        }
        MBTutorialVSleep();
    }
    if (winNo >= 0) {
        MBTutorialWinKeyWait(winNo);
    }
}

/* Moves the status panels to the layout, shows a message and optionally a banner sprite.
 * The banner is faded out and killed, or handed to pair when pair is given. */
void fn_1_3A04(u32 mess, u8 *layout, int bannerNo, W10SPRPAIR *pair)
{
    HuVecF pos;
    int winNo = -1;
    int banner = -1;
    int label = -1;
    int i;
    float t;
    float fade;
    float xScale;
    float yScale;
    float slide;

    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusPosGet(i, &pos);
        MBStatusMoveTo(i, &pos, (HuVecF *)((u8 *)W10Data264 + layout[i] * 8));
    }
    while (!MBStatusOffCheckAll()) {
        MBTutorialVSleep();
    }
    if (mess != 0) {
        winNo = MBTutorialWinCreate(mess);
    }
    if (bannerNo >= 0) {
        banner = MBTutorialSprCreate(MBBoardDataNumGet(0x800A6));
        espPriSet(banner, 90);
        espPosSet(banner, 288.0f, 0.7f * 288.0f);
        espScaleSet(banner, 0.5f, 0.5f);
        MBAudFXPlay(0x45B);
        MBAudFXDelaySet(5);
        MBAudFXPlay(0x45C);
        for (i = 1; i <= 20; i++) {
            t = i / 20.0f;
            xScale = 0.5f * MBSinDeg(90.0f * t) + 0.5f * MBSinDeg(180.0f * t);
            yScale = 0.5f * MBSinDeg(90.0f * t) + 0.5f * MBSinDeg(180.0f * t);
            espScaleSet(banner, xScale, yScale);
            MBTutorialVSleep();
        }
        for (i = 1; i <= 20; i++) {
            slide = i / 20.0f;
        }
    }
    if (winNo >= 0) {
        MBTutorialWinKeyWait(winNo);
    }
    if (bannerNo >= 0) {
        if (pair == NULL) {
            for (i = 0; i < 12U; i++) {
                fade = i / 12.0f;
                espScaleSet(banner, 0.5f * (1.0f - fade), 0.5f * (1.0f - fade));
                espTPLvlSet(banner, 1.0f - fade);
                espTPLvlSet(label, 1.0f - fade);
                MBTutorialVSleep();
            }
            MBTutorialSprKill(banner);
            label = -1;
            banner = label;
        } else {
            pair->sprId[0] = banner;
            pair->sprId[1] = -1;
        }
    }
}
/* Helper: creates the minigame type sprite for pair->type, zooms it in, sends the
   status sprites off screen, then spins the banner sprId[0] away with an explosion. */
void fn_1_3DDC(W10SPRPAIR *pair)
{
    HuVecF banner;
    HuVecF pos;
    float t;
    int unusedSpr = -1;
    int spr = -1;
    int i;
    float deadScale;

    if (pair == NULL) {
        return;
    }
    spr = pair->sprId[1] = MBTutorialSprCreate(MBBoardDataNumGet(W10MgCallTypeTbl[pair->type]));
    espPriSet(spr, 0x55);
    espPosSet(spr, 288.0f, 0.7f * 288.0f);
    espScaleSet(spr, 1.0f, 1.0f);
    for (i = 1; i <= 30U; i++) {
        t = i / 30.0f;
        espTPLvlSet(spr, t);
        espScaleSet(spr, 3.0f - 2.0f * t, 3.0f - 2.0f * t);
        MBTutorialVSleep();
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusPosGet(i, &pos);
        if (pos.x >= 288.0f) {
            pos.x = 704.0f;
        } else {
            pos.x = -128.0f;
        }
        if (pos.y > 0.7f * 288.0f + 16.0f) {
            pos.y += 128.0f;
        } else if (pos.y < 0.7f * 288.0f - 16.0f) {
            pos.y -= 128.0f;
        }
        MBStatusMoveSet(i, NULL, &pos, 1, 15);
    }
    MBAudFXPlay(0x45D);
    MBMgCallExplodeCreate();
    espPosGet(pair->sprId[0], &banner.x, &banner.y);
    for (i = 1; i <= 30U; i++) {
        t = i / 30.0f;
        espScaleSet(spr, 1.0f - t, 1.0f - t);
        deadScale = 0.1f + 3.0f * MBSinDeg(90.0f * t);
        espZRotSet(pair->sprId[0], 720.0f * t);
        espPosSet(pair->sprId[0], banner.x + (1.4f * 288.0f) * t, banner.y - 192.0f * MBSinDeg(70.0f * t));
        MBTutorialVSleep();
    }
    espDispOff(pair->sprId[0]);
}


void W10SprPairKill(W10SPRPAIR *pair)
{
    if (pair->sprId[1] >= 0) {
        MBTutorialSprKill(pair->sprId[1]);
    }
    if (pair->sprId[0] >= 0) {
        MBTutorialSprKill(pair->sprId[0]);
    }
    pair->sprId[1] = pair->sprId[0] = -1;
}

/* Slides in the next minigame call label sprite for dataNo and scrolls the old one (pair->sprId[1]) away. */
void fn_1_41C8(int dataNo, W10SPRPAIR *pair)
{
    int exitFrame;
    int unusedSpr = -1;
    int i;
    int spr = -1;
    float t;

    spr = MBTutorialSprCreate(MBBoardDataNumGet(W10MgCallTypeTbl[dataNo]));
    espPriSet(spr, 100);
    espPosSet(spr, 288.0f, -0.7f * 288.0f);
    espScaleSet(spr, 1.0f, 1.0f);
    for (i = 1; i <= 50; i++) {
        if (i <= 20) {
            t = (float)i / 20.0f;
            espPosSet(spr, 288.0f, 108.0f * t - 30.0f);
        }
        exitFrame = i - 6;
        if (exitFrame >= 0 && exitFrame <= 30) {
            t = (float)exitFrame / 30.0f;
            if (pair->sprId[1] >= 0) {
                espPosSet(pair->sprId[1], 288.0f, 78.0f + 250.0f * t);
                espZRotSet(pair->sprId[1], 40.0f * t);
                espTPLvlSet(pair->sprId[1], 1.0f - t);
            }
        }
        MBTutorialVSleep();
    }
    if (pair->sprId[1] >= 0) {
        espDispOff(pair->sprId[1]);
        MBTutorialSprKill(pair->sprId[1]);
    }
    pair->sprId[1] = spr;
}

#define W10RAINBOW(mess, colors) \
    { \
        int winNo = -1; \
        int frame; \
        int i; \
        winNo = MBTutorialWinCreate(mess); \
        for (frame = 0; frame <= 36U; frame++) { \
            for (i = 0; i < MBPlayerTurnNum; i++) { \
                MBStatusRainbowSet(i, (float)frame / 36.0f, (colors)[i]); \
            } \
            MBTutorialVSleep(); \
        } \
        if (winNo >= 0) { \
            MBTutorialWinKeyWait(winNo); \
        } \
    }

/* 4 player scene 4: minigame lesson (status rainbow per player, type sprite, MgCallExec 1).
 * retryF (arg1) picks the opening message. */
void fn_1_43FC(int unused0, int retryF)
{
    W10SPRPAIR pair;
    int winNo;
    int i;

    MBTutorialCallResult(1, 0);
    W10CameraReset();
    MBWipeFadeInMain(30);
    MBMusBoardPlay();
    if (retryF == 0) {
        MBTutorialWinMesExec(0xF0030);
    } else {
        MBTutorialWinMesExec(0xF006B);
    }
    MBEffFadeCreate(16, 96);
    MBEffFadeCameraSet(2);
    MBStatusColorAllSet(0);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusLayoutSet(i, 0);
    }
    MBStatusDispSetAll(TRUE);
    fn_1_3A04(0xF0031, W10Data2B4, -1, NULL);
    W10RAINBOW(0xF0032, W10Data2C8)
    W10RAINBOW(0xF0033, W10Data2CC)
    W10RAINBOW(0xF0034, W10Data2D0)
    fn_1_3A04(0xF0035, W10Data2B8, 0, NULL);
    W10RAINBOW(0xF0036, W10Data2D4)
    fn_1_3A04(0xF0037, W10Data2BC, 2, NULL);
    W10RAINBOW(0xF0038, W10Data2D8)
    W10RAINBOW(0xF0039, W10Data2DC)
    pair.type = 1;
    fn_1_3A04(0xF003A, W10Data2C0, 1, &pair);
    MBTutorialWinMesExec(0xF003B);
    fn_1_3DDC(&pair);
    MBTutorialMgCallExec(1);
    winNo = MBTutorialWinCreate(0xF003C);
    MBTutorialWinKeyWait(winNo);
    winNo = MBTutorialWinCreate(0xF003D);
    MBTutorialWinKeyWait(winNo);
    winNo = MBTutorialWinCreate(0xF003E);
    MBTutorialWinKeyWait(winNo);
    MBTutorialWinMesExec(0xF003F);
    MBWipeDissolveFadeOut();
    MBEffFadeOutSet(1);
    MBStatusDispForceSetAll(FALSE);
    MBTutorialMgCallClose();
    W10SprPairKill(&pair);
}
/* 4P scene: closing explanation of the space types. */
void fn_1_4A58(int unused0, int fadeF)
{
    MBTutorialCallResult(1, 0);
    W10CameraReset();
    MBWipeFadeInMain(30);
    MBMusBoardPlay();
    if (fadeF == 0) {
        MBTutorialWinMesExec(0xF0045);
    } else {
        MBTutorialWinMesExec(0xF006C);
    }
    MBTutorialWinMesMasuExec(0xF0046, 0xF7000B);
    MBTutorialWinMesMasuExec(0xF0047, 0xF7000C);
    MBTutorialWinMesMasuExec(0xF0048, 0xF7000D);
    MBTutorialWinMesMasuExec(0xF0049, 0xF7000E);
    MBTutorialWinMesMasuExec(0xF004A, 0xF7000F);
    MBTutorialWinMesMasuExec(0xF004B, 0xF70010);
    MBTutorialWinMesExec(0xF004C);
    MBTutorialWinMesExec(0xF004D);
    MBWipeDissolveFadeOut();
}
/* Shows a message window with a tutorial board model spinning in and out of view. */
void fn_1_4B9C(u32 mess, int dataNum)
{
    HuVecF world;
    HuVecF norm = { 0.0f, 0.2f, -650.0f };
    int winNo;
    int model;
    int i;
    float t;

    winNo = MBTutorialWinCreate(mess);
    model = MBTutorialModelCreate(dataNum, FALSE);
    MBModelCameraSet(model, 4);
    MBPosNormto3D(&norm, 4, &world);
    MBModelPosSetV(model, &world);
    for (i = 0; i <= 30U; i++) {
        t = (float)i / 30.0f;
        MBModelScaleSet(model, 2.0f * t, 2.0f, 2.0f * t);
        MBModelRotSet(model, 0.0f, -720.0f * (1.0f - t), 0.0f);
        MBTutorialVSleep();
    }
    MBTutorialWinKeyWait(winNo);
    for (i = 0; i <= 12U; i++) {
        t = (float)i / 12.0f;
        MBModelScaleSet(model, 2.0f * (1.0f - t), 2.0f, 2.0f * (1.0f - t));
        MBModelRotSet(model, 0.0f, 720.0f * t, 0.0f);
        MBTutorialVSleep();
    }
    MBTutorialModelKill((s16)model);
}


/* Repeat prompt (choice window). Returns 1 when the first choice is picked. */
int fn_1_4DEC(int unused0, int unused1)
{
    int ret = 0;
    int winNo;
    int choice;

    MBTutorialCallResult(1, 0);
    MBWipeFadeInMain(30);
    winNo = MBWinCreateChoice(1, 0xF004E, 0, 0);
    MBWinPlayerDisable(winNo, -1);
    MBWinWait(winNo);
    choice = MBWinChoiceGet(winNo);
    if (choice == 0) {
        ret = 1;
    }
    return ret;
}

/* Team scene 0: turn order, then the capsule space lesson. */
void fn_1_4E84(int unused0, int fadeF)
{
    W10PLAYERSETUP setup[4] = {
        { 0, 0, 10, { -1, -1, -1 }, -1 },
        { 0, 0, 10, { -1, -1, -1 }, -1 },
        { 0, 0, 10, { -1, -1, -1 }, -1 },
        { 0, 0, 10, { -1, -1, -1 }, -1 },
    };
    W10CAPSULEMASU capsules[5] = {
        { 13, 8, 40 }, { 8, 1, 15 }, { 9, 3, 10 }, { 10, 2, 21 }, { -1, -1, -1 },
    };
    int unusedView;

    MBTutorialCallResult(1, 1);
    W10TutorialReset(0, 0, setup, capsules);
    unusedView = MBTutorialViewSet();
    MBTutorialVSleep();
    MBCameraOffsetSet(0.0f, 130.0f, 0.0f);
    MBCameraRotSet(-20.0f, 0.0f, 0.0f);
    MBWipeFadeInMain(30);
    MBMusBoardPlay();
    if (fadeF == 0 && !W10Work->quietF) {
        MBTutorialWinMesExec(0xF0053);
    }
    MBTutorialWinMesExec(0xF0054);
    MBWipeFadeOut();
    {
        W10PLAYERSETUP setup2[4] = {
            { 3, 0, 10, { -1, -1, -1 }, -1 },
            { 26, 0, 10, { -1, -1, -1 }, -1 },
            { 13, 0, 10, { 11, -1, -1 }, -1 },
            { 11, 0, 10, { 32, -1, -1 }, -1 },
        };
        W10CAPSULEMASU capsules2[5] = {
            { 13, 8, 40 }, { 8, 1, 15 }, { 9, 3, 10 }, { 10, 2, 21 }, { -1, -1, -1 },
        };

        W10TutorialReset(0, 0, setup2, capsules2);
    }
    MBTutorialCallWait(6);
    MBTutorialResultSet(6);
    MBTutorialWinMesExec(0xF0055);
    MBTutorialMesCall(7, 0xF0056);
    MBTutorialMultiCall(10, 2);
    MBPlayerMotIdleSet(0);
    MBTutorialWinMesExec(0xF0057);
    MBTutorialGuideCall(8);
    MBTutorialCallResult(0x16, 0);
    MBTutorialCallResult(0x14, 1);
    MBTutorialWinMesExec(0xF0058);
    MBTutorialCallResult(0x15, 0x17);
    MBTutorialTurnCall(3);
    MBTutorialMesCall(5, 0xF0059);
}

/* Team scene 1: capsule lesson for the first team. */
void fn_1_5180(int unused0, int unused1)
{
    W10PLAYERSETUP setup[4] = {
        { 16, 0, 8, { 0, 23, -1 }, -1 },
        { 3, 0, 10, { -1, -1, -1 }, -1 },
        { 13, 0, 10, { 11, -1, -1 }, -1 },
        { 11, 0, 10, { 32, -1, -1 }, -1 },
    };
    W10CAPSULEMASU capsules[5] = {
        { 13, 8, 40 }, { 8, 1, 15 }, { 9, 3, 10 }, { 10, 2, 21 }, { -1, -1, -1 },
    };

    MBTutorialCallResult(1, 1);
    W10TutorialReset(2, 0, setup, capsules);
    MBTutorialCapsuleUseCall(11);
    MBTutorialMesCall(0x11, 0xF005A);
    MBTutorialCallResult(0x12, MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(0x17, 0x1F), 0x1F));
    MBTutorialMesCall(0x13, 0xF005B);
    MBTutorialTurnCall(3);
    MBTutorialMesCall(11, 0xF005C);
}

/* Team scene 2: capsule lesson for the second team. */
void fn_1_52D0(int unused0, int fadeF)
{
    W10PLAYERSETUP setup[4] = {
        { 16, 0, 8, { 0, 23, -1 }, -1 },
        { 3, 0, 10, { -1, -1, -1 }, -1 },
        { 23, 0, 15, { -1, -1, -1 }, -1 },
        { 11, 0, 10, { 32, -1, -1 }, -1 },
    };
    W10CAPSULEMASU capsules[6] = {
        { 13, 8, 40 }, { 23, 2, 11 }, { 8, 1, 15 }, { 9, 3, 10 }, { 10, 2, 21 }, { -1, -1, -1 },
    };

    MBTutorialCallResult(1, 1);
    W10TutorialReset(3, 0, setup, capsules);
    MBTutorialCapsuleUseCall(32);
    MBTutorialMesCall(0x11, 0xF005D);
    MBTutorialTurnCall(3);
    MBTutorialCallWait(5);
    if (fadeF) {
        MBMusFadeOutSpeed(0, 1000);
    }
}

/* Team scene 3: minigame lesson (type sprite banner, status rainbow, MgCallExec 8). */
void fn_1_53A8(int unused0, int unused1)
{
    W10SPRPAIR pair;
    int i;

    MBTutorialCallResult(1, 0);
    W10CameraReset();
    MBWipeFadeInMain(30);
    MBEffFadeCreate(16, 96);
    MBEffFadeCameraSet(2);
    MBStatusColorAllSet(0);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusLayoutSet(i, 0);
    }
    MBStatusDispSetAll(TRUE);
    MBMusBoardPlay();
    fn_1_3A04(0xF005E, W10Data2E0, -1, NULL);
    fn_1_3930(0, W10Data2FC);
    pair.type = 8;
    fn_1_3A04(0xF005F, W10Data2E4, 8, &pair);
    fn_1_3DDC(&pair);
    MBTutorialMgCallExec(8);
    MBTutorialWinMesExec(0xF0060);
    MBWipeDissolveFadeOut();
    MBEffFadeOutSet(1);
    MBStatusDispForceSetAll(FALSE);
    MBTutorialMgCallClose();
    W10SprPairKill(&pair);
}

void W10TeamEnd(int unused0, int unused1)
{
    MBWipeFadeInMain(30);
    MBTutorialWinMesExec(0xF0061);
    if (W10Work->quietF) {
        MBWipeFadeOut();
    }
}
