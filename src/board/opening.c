// Board introduction: guide welcome, turn order dice, starting coins and the Koopa capsule scene.
#include "game/board/opening.h"
#include "game/board/opening_ext.h"
#include "game/board/comchoice.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/misc.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/wipe.h"
#include "humath.h"
#include "dolphin.h"
#include "string.h"


#define OPENING_PROCESS_PRIORITY 0x200C
#define OPENING_PROCESS_STACK_SIZE 0x4000
#define OPENING_MASU_FLAG_START 0x8000
#define OPENING_MOT_LOOP 0x40000001
#define OPENING_DATADIR 0x2F0000
#define OPENING_KOOPA_DATADIR 0x110000
#define OPENING_MESS(n) (0x110000 + (n))
#define OPENING_CAPSULE_NUM 3
#define OPENING_START_FLAG 0x1000F
#define OPENING_RAND_UNIT (1.0f / 268435456.0f)

typedef struct OpeningSaiData_s {
    /* 0x00 */ s32 dataNum; /* die model, DATANUM(8, 0x23) */
    /* 0x04 */ s16 valueNum;
    /* 0x06 */ s16 color;
    /* 0x08 */ s8 *numTbl; /* dice faces, 1 to 10 */
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
} OPENINGSAIDATA;

typedef struct OpeningEnd_s {
    /* 0x0 */ BOOL skipEnableF; /* the Koopa capsule scene is running, so START may skip it */
    /* 0x4 */ BOOL endF; /* the opening is over, so MBOpeningEventExec may return */
} OPENINGEND;

static inline GWPLAYER *GWPlayerGet(int playerNo)
{
    return &GwPlayer[playerNo];
}

static inline int GWPlayerTagGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

static void OpeningEvent(void);
static u16 OpeningBtnHook(int playerNo);
static void OpeningEventDestroy(void);
static void OpeningPlayerEnter(HuVecF *center);
static void PlayerOrderSet(int *order);
static void OpeningKoopaCreate(void);
static void OpeningKoopaKill(void);


static s16 OpeningGuideMdlId = -1;


static s8 GuideMotIdTbl[12] = { 1, 2, 3, 4, 5, 6, 7, 8, -1 };

static u32 WelcomeMesTbl[] = {
    OPENING_MESS(0), OPENING_MESS(1), OPENING_MESS(2),
    OPENING_MESS(3), OPENING_MESS(4), OPENING_MESS(5)
};

static HuVecF OpeningUnusedA = { 0.0f, 0.0f, 500.0f };
static HuVecF KoopaCapsuleViewAngle = { -10.0f, 0.0f, 0.0f };
static HuVecF OpeningUnusedB = { -35.0f, 0.0f, 0.0f };
static HuVecF OpeningMainViewAngle = { -25.0f, 0.0f, 0.0f };
static s8 OpeningSaiNumTbl[12] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
static const OPENINGSAIDATA OpeningSaiData = { 0x80023, 10, 0, OpeningSaiNumTbl, 0, 1, 0 };
static HuVecF OpeningCameraOfs = { 0.0f, 250.0f, 0.0f };
static float OpeningPlayerPosX[4] = { -250.0f, -100.0f, 100.0f, 250.0f };
static float OpeningPlayer8PPosX[4] = { -320.0f, -170.0f, 100.0f, 250.0f };
static float OpeningPlayerAngle[4] = { -150.0f, -150.0f, 150.0f, 150.0f };
static HuVecF OpeningTeamPlayerOfs[4] = {
    { 70.0f, 0.0f, -90.0f }, { 70.0f, 0.0f, -90.0f },
    { 70.0f, 0.0f, -90.0f }, { 70.0f, 0.0f, -90.0f }
};
static int KoopaMotFileTbl[] = { 0x110001, 0x110005, 0x110006, 0x110009, 0x110008, -1 };
static HuVecF OpeningCameraRestoreRot = { -20.0f, 0.0f, 0.0f };
static HuVecF OpeningCameraRestorePos = { 0.0f, 250.0f, 0.0f };

static HuVecF OpeningRot;
static HuVecF OpeningPos;
static int OpeningPadDelay[8];
static u8 OpeningCoinWork[0x1410]; /* unreferenced in MP7; left over from the MP6 coin shower */

static float OpeningZoom;
static float OpeningNear;
static float OpeningFar;
static MBMODELID OpeningKoopaMdlId;
static OPENINGEND OpeningEndF;
static BOOL OpeningCancelF;
static void (*OpeningHelpHook)(void);
static void (*OpeningStarHook)(void);
static HUPROCESS *OpeningEventProc;

// Never called. The linker strips them, but compiling them first pools these constants ahead of
// the opening constants in .sdata2, in the order the original layout has: 0.0f, the signed
// int-to-float magic, then 1.0f and 2.0f.
static void OpeningDummyZero(void)
{
    float zeroValue = 0.0f;
}

static void OpeningDummyFloat(int inputValue)
{
    float convertedValue = inputValue;
}

static void OpeningDummyTwo(void)
{
    float oneValue = 1.0f;
    float twoValue = 2.0f;
}

void MBOpeningInit(void)
{
    OpeningHelpHook = NULL;
    OpeningStarHook = NULL;
    OpeningNear = 10.0f;
    OpeningFar = 30000.0f;
    OpeningCancelF = FALSE;
}

void MBOpeningEvent(void)
{
    MBOpeningEventExec();
}

// Starts the opening process and waits for it, letting a human skip the Koopa scene with START.
void MBOpeningEventExec(void)
{
    OPENINGEND *end = &OpeningEndF;
    int i;

    if (!_CheckFlag(OPENING_START_FLAG)) {
        OpeningEventProc = HuPrcChildCreate(OpeningEvent, OPENING_PROCESS_PRIORITY,
                                            OPENING_PROCESS_STACK_SIZE, 0, MBMainProc);
    }
    HuPrcDestructorSet2(OpeningEventProc, OpeningEventDestroy);
    end->endF = end->skipEnableF = FALSE;
    do {
        if (end->skipEnableF && MBTelopCheck()) {
            for (i = 0; i < MBPlayerNum; i++) {
                if (!GwPlayer[i].comF && (HuPadBtnDown[GwPlayer[i].padNo] & PAD_BUTTON_START)) {
                    end->endF = TRUE;
                    OpeningCancelF = TRUE;
                    MBCapsuleLaunchFadeSet(OpeningCancelF);
                    break;
                }
            }
        }
        HuPrcVSleep();
    } while (!end->endF);
    while (OpeningEventProc != NULL) {
        HuPrcVSleep();
    }
}

// Child process: guide welcome, turn order dice, starting coins, star preview, then the Koopa
// capsule scene in party mode.
static void OpeningEvent(void)
{
    int capsuleId[OPENING_CAPSULE_NUM];
    HuVecF playerPos;
    HuVecF masuPos;
    HuVecF guidePos;
    HuVecF cameraPos;
    HuVecF koopaPos;
    HuVecF playerDir;
    int capsuleTime[OPENING_CAPSULE_NUM];
    int coinAdd[4];
    char buf[16];
    HuVecF padPos[4];
    float rotStart[8];
    float rotDiff[8];
    HuVecF capsulePos[OPENING_CAPSULE_NUM];
    HuVecF capsuleVel[OPENING_CAPSULE_NUM];
    int orderTbl[10];
    int playerOrder[8];
    s16 masuId;
    int winId;
    s16 angle;
    s16 capsuleMasu;
    void *guide;
    int comNum;
    int other;
    int playerNo;
    int randA;
    int randB;
    int allComF;
    int swapValue;
    int jingleId;
    float t;
    int i;
    int j;
    OPENINGEND *end = &OpeningEndF;
    GWPLAYER *playerP;
    u8 *playerWorkP;

    MBCameraNearFarSet(OpeningNear, OpeningFar);
    for (i = 0; i < MBPlayerNum; i++) {
        MBModelDispSet(MBPlayerModelGet(i), FALSE);
        if (MBPlayerMoveFlagTeamCheck(i)) {
            MBPlayerCommonMotionCreate(i, 7);
        }
        MBPlayerCommonMotionCreate(i, 12);
        MBPlayerCommonMotionCreate(i, 9);
    }
    GwSystem.turnPlayerNo = -1;
    comNum = 0;
    for (i = 0; i < MBPlayerNum; i++) {
        if (GwPlayerConf[i].iscom) {
            comNum++;
        } else {
            playerNo = i;
        }
    }
    if (comNum >= MBPlayerNum) {
        allComF = TRUE;
    } else {
        allComF = FALSE;
    }

    MBCameraZoomSet(OpeningZoom);
    MBCameraRotSetV(&OpeningRot);
    MBCameraPosTargetSetV(&OpeningPos);

    HuDataDirRead(OPENING_DATADIR);
    masuId = MBMasuMoveFlagFindPath(-1, OPENING_MASU_FLAG_START);
    MBMasuPosGet(masuId, &masuPos);
    guidePos = masuPos;
    guidePos.z -= 200.0f;
    guide = MBGuideCreateFlag(&guidePos, GuideMotIdTbl, FALSE, FALSE, TRUE);
    OpeningGuideMdlId = MBGuideModelGet(guide);
    MBMotionShiftSet(OpeningGuideMdlId, 1, 0.0f, 8.0f, OPENING_MOT_LOOP);
    MBModelRotYSet(OpeningGuideMdlId, 0.0f);
    HuDataDirClose(OPENING_DATADIR);
    MBStarObjModelDispSetAll(FALSE);

    MBWipeFadeIn();
    MBTelopCreate(-1, GWBoardNoGet() + 12, FALSE);
    jingleId = MBMusJinglePlay(99);
    HuPrcSleep(72);

    cameraPos = masuPos;
    cameraPos.y -= 50.0f;
    MBCameraPosViewSet(&cameraPos, &OpeningMainViewAngle, &OpeningCameraOfs, 1500.0f, -1.0f,
                       180);
    MBCameraMotionWait();

    playerPos.x = masuPos.x;
    playerPos.y = masuPos.y;
    playerPos.z = 750.0f + masuPos.z;
    HuPrcSleep(30);
    OpeningPlayerEnter(&playerPos);

    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerPosGet(i, &playerPos);
        rotStart[i] = MBPlayerRotYGet(i);
        VECSubtract(&guidePos, &playerPos, &playerDir);
        angle = 90.0 - (180.0 * (atan2(playerDir.z, playerDir.x) / M_PI));
        rotDiff[i] = rotStart[i] - angle;
        MBPlayerMotionShiftSet(i, 2, 0.0f, 4.0f, OPENING_MOT_LOOP);
    }
    for (i = 0; i < 48U; i++) {
        t = i / 48.0f;
        for (j = 0; j < MBPlayerNum; j++) {
            angle = rotStart[j] - t * rotDiff[j];
            MBPlayerRotYSet(j, angle);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerMotionShiftSet(i, 1, 0.0f, 4.0f, OPENING_MOT_LOOP);
    }
    HuPrcSleep(10);
    MBMusJingleWait(jingleId);
    if (GWPartyGet() == FALSE) {
        MBMusPlay(0, 32, 127, 0);
    } else {
        MBMusPlay(0, 9, 127, 0);
    }

    MBMotionShiftSet(OpeningGuideMdlId, 3, 0.0f, 8.0f, OPENING_MOT_LOOP);
    MBAudFXPlay(0x348);
    winId = MBWinCreate(1, WelcomeMesTbl[GWBoardNoGet()], 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);

    winId = MBWinCreateChoice(1, OPENING_MESS(9), 0, 0);
    MBWinPlayerDisable(winId, -1);
    if (allComF) {
        GwSystem.turnPlayerNo = 0;
        MBComChoiceDownSet();
    }
    MBWinWait(winId);
    if (MBWinChoiceGet(winId) == 0 && OpeningHelpHook != NULL) {
        OpeningHelpHook();
    }

    MBMotionShiftSet(OpeningGuideMdlId, 3, 0.0f, 8.0f, OPENING_MOT_LOOP);
    MBAudFXPlay(0x348);
    winId = MBWinCreate(1, OPENING_MESS(10), 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMotionShiftSet(OpeningGuideMdlId, 1, 0.0f, 8.0f, OPENING_MOT_LOOP);

    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerRotateStart(i, 0, 30);
    }
    while (!MBPlayerRotateCheckAll()) {
        HuPrcVSleep();
    }

    for (i = 0; i < 10; i++) {
        orderTbl[i] = i;
    }
    for (i = 0; i < 100; i++) {
        randA = MBRandMod(10);
        randB = MBRandMod(10);
        swapValue = orderTbl[randA];
        orderTbl[randA] = orderTbl[randB];
        orderTbl[randB] = swapValue;
    }

    for (i = 0; i < MBPlayerTurnNum; i++) {
        playerNo = MBPlayerGrpPlayerGet(i);
        MBPlayerPosGet(playerNo, &padPos[i]);
        MBSaiExec(playerNo, &OpeningSaiData, 0, orderTbl[i], 0);
        if (GwPlayer[playerNo].comF) {
            OpeningPadDelay[playerNo] = MBRandMod(15) + 15;
            MBSaiPadBtnHookSet(playerNo, OpeningBtnHook);
        }
    }
    comNum = 0;
    while (comNum < MBPlayerTurnNum) {
        comNum = 0;
        for (i = 0; i < MBPlayerTurnNum; i++) {
            playerNo = MBPlayerGrpPlayerGet(i);
            if (MBSaiKillCheck(playerNo)) {
                comNum++;
            }
        }
        HuPrcVSleep();
    }

    memcpy(playerOrder, orderTbl, MBPlayerTurnNum * sizeof(int));
    PlayerOrderSet(playerOrder);
    MBStatusReset();

    MBMotionShiftSet(OpeningGuideMdlId, 3, 0.0f, 8.0f, OPENING_MOT_LOOP);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        playerNo = MBPlayerGrpPlayerGet(i);
        other = MBPlayerOtherGet(playerNo);
        if (i == 0) {
            MBAudFXPlay(0x348);
        }
        if (other >= 0) {
            winId = MBWinCreate(1, OPENING_MESS(15) + i, 0);
            MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
            MBWinInsertMesSet(winId, MBPlayerNameMesGet(other), 1);
            MBWinInsertMesSet(winId, MBPlayerTagNameMesGet(GWPlayerTagGet(playerNo)), 2);
        } else {
            winId = MBWinCreate(1, OPENING_MESS(11) + i, 0);
            MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
        }
        if (GwPlayer[playerNo].comF || HuPadStatGet(GwPlayer[playerNo].padNo) != 0) {
            MBWinPlayerDisable(winId, -1);
        } else {
            MBWinPlayerDisable(winId, playerNo);
        }
        MBWinWait(winId);

        playerP = GWPlayerGet(playerNo);
        playerWorkP = MBPlayerWorkGet(playerNo);
        MBSaiNumShrinkSet(playerP->playerNo);
        playerP->playerNo = playerWorkP[4] = playerNo;
        MBStatusDispSet(i, TRUE);
        MBPlayerMotionShiftSet(playerNo, 9, 0.0f, 8.0f, 0);
        CharFXPlay(GwPlayer[playerNo].charNo, 0x201);
        omVibrate(playerNo, 20, 20, 0);
        if (other >= 0) {
            MBPlayerMotionShiftSet(other, 9, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[other].charNo, 0x201);
            omVibrate(other, 20, 20, 0);
        }
        HuPrcSleep(8);
        while (!MBPlayerMotionEndCheck(playerNo)) {
            HuPrcVSleep();
        }
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, OPENING_MOT_LOOP);
        if (other >= 0) {
            MBPlayerMotionShiftSet(other, 1, 0.0f, 8.0f, OPENING_MOT_LOOP);
        }
    }
    MBMotionShiftSet(OpeningGuideMdlId, 1, 0.0f, 4.0f, OPENING_MOT_LOOP);
    HuPrcSleep(18);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerMotIdleSet(i);
    }
    HuPrcSleep(18);

    MBMotionShiftSet(OpeningGuideMdlId, 3, 0.0f, 8.0f, OPENING_MOT_LOOP);
    MBAudFXPlay(0x348);
    winId = MBWinCreate(1, OPENING_MESS(19), 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMotionShiftSet(OpeningGuideMdlId, 5, 0.0f, 8.0f, 0);
    HuPrcSleep(40);
    for (i = 0; i < 4; i++) {
        coinAdd[i] = 10;
    }
    MBCoinAddAllExec(0, coinAdd, coinAdd, 0, 0, 1, 0, 0);
    HuPrcSleep(30);
    MBMotionShiftSet(OpeningGuideMdlId, 1, 0.0f, 8.0f, OPENING_MOT_LOOP);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerMotionSet(i, 9, 0);
        CharFXPlay(GwPlayer[i].charNo, 0x201);
    }
    while (!MBPlayerMotionEndCheckAll()) {
        HuPrcVSleep();
    }
    HuPrcSleep(20);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerMotionShiftSet(i, 1, 0.0f, 8.0f, OPENING_MOT_LOOP);
    }
    HuPrcSleep(30);

    OpeningZoom = MBCameraZoomGet();
    MBCameraRotGet(&OpeningRot);
    MBCameraPosTargetGet(&OpeningPos);
    if (OpeningStarHook != NULL) {
        OpeningStarHook();
    } else {
        MBStarMapViewEvent();
    }

    MBMotionShiftSet(OpeningGuideMdlId, 3, 0.0f, 8.0f, OPENING_MOT_LOOP);
    MBAudFXPlay(0x347);
    if (GWPartyGet() == FALSE) {
        winId = MBWinCreate(1, OPENING_MESS(21), 0);
        MBWinPlayerDisable(winId, -1);
        MBWinWait(winId);
    } else {
        winId = MBWinCreate(1, OPENING_MESS(20), 0);
        MBWinPlayerDisable(winId, -1);
        MBWinWait(winId);
    }
    MBMotionShiftSet(OpeningGuideMdlId, 1, 0.0f, 8.0f, OPENING_MOT_LOOP);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerMotionShiftSet(i, 9, 0.0f, 8.0f, 0);
        CharFXPlay(GwPlayer[i].charNo, 0x201);
    }
    while (!MBPlayerMotionEndCheckAll()) {
        HuPrcVSleep();
    }
    HuPrcSleep(30);

    if (GWPartyGet() != FALSE) {
        MBWipeSpecialFadeInCreate(3, 30);
        MBMusPauseFadeOut(0, TRUE, 1000);
        MBStatusDispForceSetAll(FALSE);
        MBCameraPosViewSet(&cameraPos, &KoopaCapsuleViewAngle, &OpeningCameraOfs, 1200.0f,
                           -1.0f, -1);
        MBGuideKill(guide);
        OpeningGuideMdlId = -1;
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, FALSE);
        }
        OpeningKoopaCreate();
        koopaPos = masuPos;
        MBModelPosSetV(OpeningKoopaMdlId, &koopaPos);
        for (i = 0; i < OPENING_CAPSULE_NUM; i++) {
            capsuleId[i] = MBCapsuleMdlCreate(40, 0);
            capsulePos[i].x = koopaPos.x
                + 100.0f * MBCosDeg(360.0f * (OPENING_RAND_UNIT * MBRandMod(0x10000000)));
            capsulePos[i].y = 100.0f + koopaPos.y;
            capsulePos[i].z = koopaPos.z
                + 100.0f * MBSinDeg(360.0f * (OPENING_RAND_UNIT * MBRandMod(0x10000000)));
            capsuleVel[i].x =
                100.0f * (2.0f * MBCosDeg(360.0f * (OPENING_RAND_UNIT * MBRandMod(0x10000000))));
            capsuleVel[i].y = 700.0f;
            capsuleVel[i].z =
                100.0f * (2.0f * MBSinDeg(360.0f * (OPENING_RAND_UNIT * MBRandMod(0x10000000))));
            MBModelPosSetV(capsuleId[i], &capsulePos[i]);
            MBModelScaleSet(capsuleId[i], 0.0f, 0.0f, 0.0f);
            MBModelDispSet(capsuleId[i], FALSE);
            capsuleTime[i] = i * 10 * -1 - 1;
        }
        MBWipeSpecialFadeOutCreate(3, 30);
        HuPrcSleep(10);
        MBMusPlay(1, 23, 127, 0);
        MBMotionShiftPlay(OpeningKoopaMdlId, 4, 0.0f, 8.0f, 0);
        MBAudFXPlay(0x34E);
        winId = MBWinCreate(1, OPENING_MESS(22), 7);
        MBWinPlayerDisable(winId, -1);
        MBWinWait(winId);
        HuPrcSleep(30);
        MBMotionShiftSet(OpeningKoopaMdlId, 3, 0.0f, 8.0f, 0);
        MBAudFXPlay(0x34F);
        while (!MBMotionEndCheck(OpeningKoopaMdlId)) {
            HuPrcVSleep();
        }
        HuPrcSleep(10);
        for (i = 0; i < OPENING_CAPSULE_NUM; i++) {
            MBModelDispSet(capsuleId[i], TRUE);
        }
        comNum = 0;
        while (comNum < OPENING_CAPSULE_NUM) {
            for (i = 0; i < OPENING_CAPSULE_NUM; i++) {
                capsuleTime[i]++;
                if (capsuleTime[i] >= 0 && (u32)capsuleTime[i] <= 30) {
                    t = capsuleTime[i] / 30.0f;
                    playerPos.x = capsulePos[i].x;
                    playerPos.y = capsulePos[i].y + t * capsuleVel[i].y;
                    playerPos.z = capsulePos[i].z;
                    MBModelPosSetV(capsuleId[i], &playerPos);
                    MBModelScaleSet(capsuleId[i], 1.2f * t, 1.2f * t, 1.2f * t);
                    if (t >= 1.0f) {
                        comNum++;
                    }
                }
            }
            HuPrcVSleep();
        }
        HuPrcSleep(20);
        for (i = 0; i < OPENING_CAPSULE_NUM; i++) {
            if (capsuleId[i] != -1) {
                MBCapsuleMdlKill(capsuleId[i]);
            }
        }
        MBCameraPush();
        MBWipeDissolveFadeOut();
        MBCameraRotSet(-35.0f, 0.0f, 0.0f);
        end->skipEnableF = TRUE;
        winId = MBWinCreateHelp(0xB000A);
        MBWinPosSet(winId, 228, 408);
        for (i = 0; i < OPENING_CAPSULE_NUM; i++) {
            capsuleMasu = MBCapsulePlace(-1, -1);
            MBCapsuleLandCreate2(-1, capsuleMasu, 40, 0, OpeningCancelF, 0);
            if (!(u8)WipeStatGet() && OpeningCancelF) {
                MBWipeFadeOut();
            }
        }
        end->skipEnableF = FALSE;
        end->endF = TRUE;
        MBWinKill(winId);
        MBCameraPop(TRUE);
        MBCameraMotionWait();
        MBWipeDissolveFadeIn();
        MBMotionShiftPlay(OpeningKoopaMdlId, 2, 0.0f, 8.0f, 0);
        MBAudFXPlay(0x352);
        sprintf(buf, "%d", OPENING_CAPSULE_NUM);
        winId = MBWinCreate(1, OPENING_MESS(23), 7);
        MBWinInsertMesSet(winId, (u32)buf, 0);
        MBWinPlayerDisable(winId, -1);
        MBWinWait(winId);
        MBMotionShiftSet(OpeningKoopaMdlId, 5, 40.0f, 8.0f, 0);
        MBAudFXPlay(0x352);
        winId = MBWinCreate(1, OPENING_MESS(24), 7);
        MBWinPlayerDisable(winId, -1);
        MBWinWait(winId);
        while (!MBMotionEndCheck(OpeningKoopaMdlId)) {
            HuPrcVSleep();
        }
        HuPrcSleep(30);
        WipeColorSet(0, 0, 0);
        WipeCreate(2, 0, 21);
        MBMusFadeOutSpeed(1, 1000);
        MBMusFadeOutSpeed(0, 1000);
        for (i = 0; i < 60 || WipeCheckEnd(); i++) {
            HuPrcVSleep();
        }
        MBStatusDispForceSetAll(TRUE);
        OpeningKoopaKill();
    } else {
        end->endF = TRUE;
        MBMusFadeOutSpeed(0, 1000);
        WipeColorSet(0, 0, 0);
        WipeCreate(2, 0, 21);
        for (i = 0; i < 60 || WipeCheckEnd(); i++) {
            HuPrcVSleep();
        }
        MBGuideKill(guide);
        OpeningGuideMdlId = -1;
    }

    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
        MBPlayerMotionSet(i, 1, OPENING_MOT_LOOP);
        if (MBPlayerMoveFlagTeamCheck(i)) {
            MBPlayerCommonMotionKill(i, 7);
        }
        MBPlayerCommonMotionKill(i, 12);
        MBPlayerCommonMotionKill(i, 9);
    }
    playerNo = MBPlayerGrpPlayerGet(0);
    other = MBPlayerOtherGet(playerNo);
    MBPlayerCommonMotionCreate(playerNo, 7);
    MBPlayerCommonMotionCreate(playerNo, 9);
    if (other >= 0) {
        MBPlayerCommonMotionCreate(other, 7);
        MBPlayerCommonMotionCreate(other, 9);
    }
    MBCameraNearFarSet(100.0f, 20000.0f);
    MBMusBoardPlay();
    HuPrcEnd();
}

// Registered as the dice pad hook so COM players press A after a random delay.
static u16 OpeningBtnHook(int playerNo)
{
    if (OpeningPadDelay[playerNo] != 0 && --OpeningPadDelay[playerNo] == 0) {
        return PAD_BUTTON_A;
    }
    return 0;
}

static void OpeningEventDestroy(void)
{
    OpeningEventProc = NULL;
}

// Saves the camera values used when the opening starts; a negative zoom leaves zoom unchanged.
void MBOpeningViewSet(HuVecF *rot, HuVecF *pos, float zoom)
{
    if (rot) {
        OpeningRot = *rot;
    }
    if (pos) {
        OpeningPos = *pos;
    }
    if (zoom >= 0.0f) {
        OpeningZoom = zoom;
    }
}

void MBOpeningNearFarSet(float near, float far)
{
    OpeningNear = near;
    OpeningFar = far;
}

static float OpeningTeamPosX[2] = { -170.0f, 100.0f };
static float OpeningDuelPosX[2] = { -170.0f, 170.0f };
static float OpeningTeamStartPosX[2] = { -150.0f, 150.0f };

// Walks every team (one or two players each) from behind the start space onto it in sequence.
static void OpeningPlayerEnter(HuVecF *center)
{
    int grpPlayer[4][2];
    int grpNum[4];
    int timer[4];
    HuVecF endPos[4][2];
    HuVecF delta[4][2];
    HuVecF startPos[4][2];
    HuVecF curPos;
    int doneNum;
    float t;
    int i;
    int j;

    for (i = 0; i < MBPlayerTurnNum; i++) {
        grpPlayer[i][0] = MBPlayerGrpPlayerGet(i);
        grpPlayer[i][1] = MBPlayerGrpPlayerGetOther(i);
        if (grpPlayer[i][1] == -1) {
            grpNum[i] = 1;
        } else {
            grpNum[i] = 2;
        }
        timer[i] = i * 20 * -1 - 1;
        for (j = 0; j < grpNum[i]; j++) {
            startPos[i][j].y = center->y;
            startPos[i][j].z = center->z;
            if (GWTeamFGet()) {
                if (MBPlayerTurnNum == 2) {
                    startPos[i][j].x = center->x + OpeningTeamStartPosX[i];
                    startPos[i][j].x += OpeningTeamPosX[i];
                    endPos[i][j].x = center->x + OpeningTeamPosX[i];
                } else if (MBPlayerTurnNum == 4) {
                    startPos[i][j].x = center->x + OpeningPlayerAngle[i];
                    startPos[i][j].x += OpeningPlayer8PPosX[i];
                    endPos[i][j].x = center->x + OpeningPlayer8PPosX[i];
                }
            } else {
                int partyF = GwSystem.partyF;

                if (!partyF) {
                    startPos[i][j].x = center->x + OpeningTeamStartPosX[i];
                    startPos[i][j].x += OpeningDuelPosX[i];
                    endPos[i][j].x = center->x + OpeningDuelPosX[i];
                } else {
                    startPos[i][j].x = center->x + OpeningPlayerAngle[i];
                    startPos[i][j].x += OpeningPlayerPosX[i];
                    endPos[i][j].x = center->x + OpeningPlayerPosX[i];
                }
            }
            endPos[i][j].y = startPos[i][j].y;
            endPos[i][j].z = startPos[i][j].z - 750.0f;
            if (j == 1) {
                VECAdd(&endPos[i][j], &OpeningTeamPlayerOfs[i], &endPos[i][j]);
                VECAdd(&startPos[i][j], &OpeningTeamPlayerOfs[i], &startPos[i][j]);
            }
            VECSubtract(&endPos[i][j], &startPos[i][j], &delta[i][j]);
            MBPlayerPosSetV(grpPlayer[i][j], &startPos[i][j]);
            MBPlayerDispSet(grpPlayer[i][j], TRUE);
            MBPlayerRotYSet(grpPlayer[i][j], 180.0f);
            MBPlayerCommonMotionCreate(grpPlayer[i][j], 5);
        }
    }

    doneNum = 0;
    while (doneNum < MBPlayerTurnNum) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            timer[i]++;
            if (timer[i] >= 0 && (u32)timer[i] <= 36) {
                t = timer[i] / 36.0f;
                for (j = 0; j < grpNum[i]; j++) {
                    if (timer[i] == 0) {
                        MBPlayerMotionShiftSet(grpPlayer[i][j], 5, 0.0f, 8.0f, 0);
                    }
                    curPos.x = startPos[i][j].x + t * delta[i][j].x;
                    curPos.y = startPos[i][j].y + t * delta[i][j].y
                        + 100.0f * (3.3f * MBSinDeg(180.0f * t));
                    curPos.z = startPos[i][j].z + t * delta[i][j].z;
                    MBPlayerPosSetV(grpPlayer[i][j], &curPos);
                }
                if (t >= 1.0f) {
                    for (j = 0; j < grpNum[i]; j++) {
                        MBPlayerMotionShiftSet(grpPlayer[i][j], 1, 0.0f, 8.0f, OPENING_MOT_LOOP);
                    }
                    doneNum++;
                }
            }
        }
        HuPrcVSleep();
    }
    HuPrcSleep(10);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        for (j = 0; j < grpNum[i]; j++) {
            MBPlayerCommonMotionKill(grpPlayer[i][j], 5);
        }
    }
}

// Sorts the dice results in descending order.
static void PlayerOrderSet(int *order)
{
    int swapValue;
    int i;
    int j;

    MBPlayerPosFixSnapSetAll(FALSE);
    for (i = 0; i < MBPlayerTurnNum - 1; i++) {
        for (j = i + 1; j < MBPlayerTurnNum; j++) {
            if (order[i] < order[j]) {
                swapValue = order[i];
                order[i] = order[j];
                order[j] = swapValue;
                MBTeamSwap(i, j);
            }
        }
    }
    HuPrcVSleep();
}

static void OpeningKoopaCreate(void)
{
    HuDataDirRead(OPENING_KOOPA_DATADIR);
    OpeningKoopaMdlId = MBModelCreate(OPENING_KOOPA_DATADIR, KoopaMotFileTbl, FALSE);
    MBMotionSet(OpeningKoopaMdlId, 1, OPENING_MOT_LOOP);
    MBMotionIdleSet(OpeningKoopaMdlId, 1);
    HuDataDirClose(OPENING_KOOPA_DATADIR);
}

static void OpeningKoopaKill(void)
{
    if (OpeningKoopaMdlId != -1) {
        MBModelKill(OpeningKoopaMdlId);
    }
}

// The single-player opening was removed in MP7; the symbol survives as an empty function.
void MBOpeningEventSingle(void)
{
}

float MBOpeningZoomGet(void)
{
    return OpeningZoom;
}

void MBOpeningRotGet(HuVecF *rot)
{
    *rot = OpeningRot;
}

void MBOpeningPosGet(HuVecF *pos)
{
    *pos = OpeningPos;
}

void MBOpeningHelpHookSet(void (*hook)(void))
{
    OpeningHelpHook = hook;
}

void MBOpeningStarHookSet(void (*hook)(void))
{
    OpeningStarHook = hook;
}

s16 MBOpeningGuideMdlIdGet(void)
{
    return OpeningGuideMdlId;
}

// Puts the guide back beside the start space with its idle motion.
void MBOpeningGuidePosRestore(void)
{
    s16 masuId;
    HuVecF masuPos;
    HuVecF guidePos;

    masuId = MBMasuMoveFlagFindPath(-1, OPENING_MASU_FLAG_START);
    MBMasuPosGet(masuId, &masuPos);
    guidePos = masuPos;
    guidePos.z -= 200.0f;
    MBModelPosSetV(OpeningGuideMdlId, &guidePos);
    MBMotionShiftSet(OpeningGuideMdlId, 1, 0.0f, 8.0f, OPENING_MOT_LOOP);
}

static float OpeningCameraRestoreZoom = 1500.0f;

// Moves the camera back to the party opening view over the start space.
void MBOpeningCameraPosRestore(void)
{
    s16 masuId;
    HuVecF masuPos;
    HuVecF cameraPos;

    masuId = MBMasuMoveFlagFindPath(-1, OPENING_MASU_FLAG_START);
    MBMasuPosGet(masuId, &masuPos);
    cameraPos = masuPos;
    cameraPos.y -= 50.0f;
    MBCameraPosViewSet(&cameraPos, &OpeningCameraRestoreRot, &OpeningCameraRestorePos,
                       OpeningCameraRestoreZoom, -1.0f, 0);
}
