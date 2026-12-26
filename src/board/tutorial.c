/* Coordinates the board tutorial, its guidance windows, and the minigame-type roulette. */
#define MATH_CPLUSPLUS_INLINE
#include "math.h"
#include "string.h"

#include "game/armem.h"
#include "game/board/tutorial.h"
#include "game/esprite.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/memory.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

/* Engine functions from units that are not ported yet. */
typedef struct MBWin_s {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 winId; /* Index into winData, negative when no window is open. */
} MBWIN;

extern HUPROCESS *MBMainProc;
extern OMOBJMAN *MBObjMan;
extern s32 MBSaveNewF;
extern s16 winPrio;

extern int MBWinCreate(int type, int message, int time);
extern int MBWinCreateHelp(int message);
extern MBWIN *MBWinGet(int winNo);
extern BOOL MBWinDoneCheck(s16 winNo);
extern void MBWinWait(s16 winNo);
extern void MBWinKill(s16 winNo);
extern void MBWinDispSet(s16 winNo, BOOL dispF);
extern void MBWinPlayerDisable(s16 winNo, int playerNo);
extern void MBWinMesMaxSizeGet(s16 winNo, HuVec2f *size);
extern void MBWinPosSet(s16 winNo, int x, int y);
extern void MBWinPriSet(s16 winNo, s16 prio);
extern void MBWinAttrSet(s16 winNo, u32 attr);
extern void MBWinScaleSet(s16 winNo, float x, float y);
extern BOOL MBWipeSpecialCheck(void);
extern int MBWipeSpecialStatGet(void);
extern void MBWipeWait(void);
extern void MBPauseDispSet(BOOL dispF);
extern void MBPauseWatchStop(void);
extern void MBMusFadeOutSpeed(int chan, int speed);
extern BOOL MBMusCheck(int chan);
extern void MBAudFXStopAll(int speed);
extern int MBAudFXPlay(int seId);
extern int MBAudGuidePlay(s16 seId);
extern int MBPlayerCapsuleFind(int playerNo, int capsuleNo);
extern s16 MBMasuMoveFlagFindPath(int start, u32 flag);
extern float MBCameraViewZoomGet(int playerNo);
extern void MBCameraMasuViewSet(s16 masuId, Vec *rot, Vec *offset, float zoom, float time,
    int mode);
extern void MBCameraSkipSet(BOOL skipF);
extern s16 MBModelCreate(int dataNum, const int *motFileTbl, BOOL animOffF);
extern void MBModelKill(int modelId);
extern void MBModelDispSet(s16 modelId, BOOL dispF);
extern OMOBJ *MBGuideCreateFlag(void *parent, s8 *motTbl, BOOL screenF, BOOL a, BOOL b);
extern s16 MBGuideModelGet(OMOBJ *obj);
extern void MBGuideMotionNextSet(OMOBJ *obj, int motNo);
extern void MBGuideMotionShiftSet(OMOBJ *obj, int motNo, BOOL loopF);
extern void MBGuideKill(OMOBJ *obj);
extern int MBBoardDataNumGet(u32 dataNum);
extern u32 MBRandMod(int max);
extern BOOL MBKillCheck(void);

typedef struct TutorialCallWork_s {
    /* 0x00 */ int scene; /* Board event scene currently waiting for a tutorial response. */
    /* 0x04 */ int callNum; /* Repeated board-event calls left before the tutorial advances. */
    /* 0x08 */ int result; /* Value returned by the board event after its tutorial call. */
    /* 0x0C */ int stat; /* 0 while a call is pending, positive while ready, negative when ended. */
    /* 0x10 */ int mode; /* Tutorial mode selected by the board setup. */
} TUTORIALCALLWORK;

typedef struct TutorialWinData_s {
    /* 0x00 */ s8 stat; /* 0 while tracking an open window; negative when no window is tracked. */
    /* 0x01 */ s8 delay; /* One-frame transition delay after the window enters its closing state. */
    /* 0x02 */ s16 time; /* Frame count accumulated during the window closing transition. */
} TUTORIALWINDATA;

typedef struct TutorialGuideData_s {
    /* 0x00 */ int message; /* Guide message ID whose voice cue is listed here. */
    /* 0x04 */ int seId; /* Sound effect played when that guide message opens. */
} TUTORIALGUIDEDATA;

typedef struct TutorialMgCallWork_s {
    /* 0x00 */ u8 killF : 1; /* Requests removal of this roulette choice object. */
    u8 slideInF : 1; /* Set until the choice finishes entering from below. */
    u8 state : 3; /* 0 slide-in, 1 idle, 2 selected, 3 8-frame transition, 4 grow, 5 drop. */
    u8 cursorNo : 3; /* This choice's slot in the roulette. */
    /* 0x01 */ u8 dispF : 1; /* Whether its help window is displayed. */
    /* 0x02 */ s16 winNo; /* Help-window handle for this choice. */
    /* 0x04 */ s16 unk04; /* Never read. */
    /* 0x06 */ s16 time; /* Current frame within the active animation. */
    /* 0x08 */ s16 maxTime; /* Last frame of the active animation. */
    /* 0x0C */ int message; /* Minigame type being rolled; selects the final help text. */
    /* 0x10 */ float startY; /* Y the choice slides in from. */
    /* 0x14 */ float endY; /* Y of the choice's roulette slot. */
} TUTORIALMGCALLWORK;

typedef struct TutorialMgCallData_s {
    /* 0x00 */ int active; /* Nonzero while the roulette owns its effects and objects. */
    /* 0x04 */ int unk04; /* Never read. */
    /* 0x08 */ s16 espId[3]; /* Sprite handles for the type icon, frame, and selector. */
    /* 0x0E */ s16 unk0E[3]; /* Never read. */
    /* 0x14 */ OMOBJ *obj[4]; /* The displayed roulette choices. */
} TUTORIALMGCALLDATA;

static s16 TutorialSprId[16];
static s16 TutorialSprGrpId[16];
static s16 TutorialMdlId[32];
static TUTORIALCALLWORK TutorialCallWork;
static TUTORIALWINDATA TutorialWinData[HUWIN_MAX];
static TUTORIALMGCALLDATA TutorialMgCallData;
static HUPROCESS *TutorialWatchProc;
static HUPROCESS *TutorialMainProc;
static BOOL TutorialExitReqF;
static BOOL TutorialExitOnF;
static s16 TutorialMgCallCursorPos;
static TUTORIALMAINFUNC TutorialMain;
static OMOBJ *TutorialGuideObj;

/* The guide voice table has no entries in MP7; the lookups always fall through. */
static TUTORIALGUIDEDATA TutorialGuideSeIdTbl[] = {
    { -1, -1 },
};

static int MgCallTypeFileTbl[] = {
    0x000800A7, 0x000800A9, 0x000800AA, 0x000800AB, 0x000800AE, 0x000800A7,
    0x000800AC, 0x000800AF, 0x000800A8, 0x000800AD, 0x000800A7, 0x000800AD,
};

static int MgCallWinYOfsTbl[5][4] = {
    { 0, 0, 0, 0 },
    { 248, 0, 0, 0 },
    { 224, 272, 0, 0 },
    { 208, 248, 288, 0 },
    { 203, 233, 263, 293 },
};

static void TutorialWatch(void);
static void TutorialSprClose(void);
static void TutorialSprGrpClose(void);
static void TutorialModelKillAll(void);
static void TutorialWinInit(void);
static void TutorialWinUpdate(void);
static void TutorialMgCallUpdate(OMOBJ *obj);
static void TutorialMgCallSlideInSet(OMOBJ *obj);
static void TutorialMgCallWinCreate(OMOBJ *obj);
static BOOL TutorialMgCallSlideInCheck(OMOBJ *obj);
static void TutorialMgCallKill(OMOBJ *obj);

void MBTutorialInit(void)
{
    int i;

    TutorialGuideObj = NULL;
    for (i = 0; i < 16; i++) {
        TutorialSprId[i] = -1;
    }
    for (i = 0; i < 16; i++) {
        TutorialSprGrpId[i] = -1;
    }
    for (i = 0; i < 32; i++) {
        TutorialMdlId[i] = -1;
    }
    MBTutorialMainFuncSet(NULL);
    MBTutorialMgCallInit();
    TutorialExitReqF = FALSE;
    TutorialExitOnF = FALSE;
}

void MBTutorialMainFuncSet(TUTORIALMAINFUNC mainFunc)
{
    TutorialMain = mainFunc;
}

/* Starts the watcher and the scripted main process as children of the board main process. */
void MBTutorialCreate(void)
{
    TutorialCallWork.scene = -1;
    TutorialCallWork.callNum = 0;
    TutorialCallWork.result = -1;
    TutorialCallWork.stat = 0;
    if (MBSaveNewF) {
        TutorialCallWork.mode = 0;
    }
    _ClearFlag(0x20001);
    _ClearFlag(0x20003);
    _ClearFlag(0x20004);
    _ClearFlag(0x20000);
    TutorialWatchProc = HuPrcChildCreate(TutorialWatch, 0x2011, 0x2000, 0, MBMainProc);
    HuPrcSetStat(TutorialWatchProc, 0xC);
    TutorialMainProc = HuPrcChildCreate(TutorialMain, 0x2011, 0x2000, 0, MBMainProc);
    HuPrcVSleep();
}

/* Watches for the exit button, then fades out and releases tutorial resources. */
static void TutorialWatch(void)
{
    s16 winNo = -1;
    HuVec2f size;

    HuPrcSleep(60);
    TutorialWinInit();
    while (!TutorialExitReqF) {
        u16 btn = HuPadBtnDown[0];

        TutorialWinUpdate();
        if (winNo >= 0) {
            MBWinDispSet(winNo, TutorialExitOnF);
        } else if (TutorialExitOnF) {
            winNo = MBWinCreateHelp(0xF0051);
            MBWinMesMaxSizeGet(winNo, &size);
            MBWinPosSet(winNo, 288.0f - ((s16)size.x / 2), 400);
            MBWinPriSet(winNo, winPrio + 100);
        }
        if (!MBWipeSpecialCheck() && !MBWipeSpecialStatGet() && (btn & PAD_BUTTON_B)
            && TutorialExitOnF) {
            TutorialExitReqF = TRUE;
            MBTutorialModeSet(1);
            break;
        }
        HuPrcVSleep();
    }
    MBPauseDispSet(TRUE);
    while (HuARDMACheck()) {
        HuPrcVSleep();
    }
    MBMusFadeOutSpeed(0, 500);
    MBAudFXStopAll(500);
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    MBWipeWait();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    if (winNo >= 0) {
        MBWinKill(winNo);
        winNo = -1;
    }
    HuPrcKill(TutorialMainProc);
    TutorialMainProc = NULL;
    TutorialSprClose();
    TutorialSprGrpClose();
    TutorialModelKillAll();
    MBTutorialMgCallClose();
    if (TutorialGuideObj) {
        MBTutorialGuideClose(TutorialGuideObj);
    }
    MBPauseWatchStop();
    HuPrcSleep(-1);
}

/* Serves a board event's request for tutorial guidance and returns its result. */
int MBTutorialCall(int scene)
{
    if (!_CheckFlag(0x1000F)) {
        return -1;
    }
    if (TutorialMainProc == NULL) {
        return -1;
    }
    while (TutorialCallWork.stat == 0) {
        HuPrcVSleep();
    }
    if (TutorialCallWork.stat < 0) {
        return -1;
    }
    if (TutorialCallWork.scene >= 0) {
        if (TutorialCallWork.scene != scene) {
            return -1;
        }
        TutorialCallWork.callNum--;
        if (TutorialCallWork.callNum > 0) {
            return -1;
        }
    }
    TutorialCallWork.callNum = scene;
    TutorialCallWork.result = -1;
    TutorialCallWork.stat = 0;
    while (TutorialCallWork.stat == 0) {
        HuPrcVSleep();
    }
    return TutorialCallWork.result;
}

void MBTutorialCallEnd(void)
{
    TutorialCallWork.stat = -1;
}

/* Sleeps one frame, terminating the caller process after a tutorial exit request. */
void MBTutorialVSleep(void)
{
    if (MBTutorialExitReqGet()) {
        HuPrcSleep(-1);
    }
    HuPrcVSleep();
}

void MBTutorialCallWait(int scene)
{
    TutorialCallWork.scene = scene;
    TutorialCallWork.callNum = 0;
    TutorialCallWork.stat = 1;
    while (TutorialCallWork.stat != 0) {
        MBTutorialVSleep();
    }
}

void MBTutorialMultiCall(int scene, int callNum)
{
    TutorialCallWork.scene = scene;
    TutorialCallWork.callNum = callNum;
    TutorialCallWork.stat = 1;
    while (TutorialCallWork.stat != 0) {
        MBTutorialVSleep();
    }
}

void MBTutorialCallResult(int scene, int result)
{
    TutorialCallWork.scene = scene;
    TutorialCallWork.callNum = 0;
    TutorialCallWork.stat = 1;
    while (TutorialCallWork.stat != 0) {
        MBTutorialVSleep();
    }
    MBTutorialResultSet(result);
}

void MBTutorialMesCall(int scene, int message)
{
    TutorialCallWork.scene = scene;
    TutorialCallWork.callNum = 0;
    TutorialCallWork.stat = 1;
    while (TutorialCallWork.stat != 0) {
        MBTutorialVSleep();
    }
    MBTutorialWinMesExec(message);
}

void MBTutorialMesMasuCall(int scene, int message, int masuId)
{
    TutorialCallWork.scene = scene;
    TutorialCallWork.callNum = 0;
    TutorialCallWork.stat = 1;
    while (TutorialCallWork.stat != 0) {
        MBTutorialVSleep();
    }
    MBTutorialWinMesMasuExec(message, masuId);
}

/* Reports the displayed turn as zero-based. */
void MBTutorialTurnCall(int turn)
{
    TutorialCallWork.scene = 6;
    TutorialCallWork.callNum = 0;
    TutorialCallWork.stat = 1;
    while (TutorialCallWork.stat != 0) {
        MBTutorialVSleep();
    }
    MBTutorialResultSet(turn - 1);
}

void MBTutorialGuideCall(int guideNo)
{
    TutorialCallWork.scene = 14;
    TutorialCallWork.callNum = 0;
    TutorialCallWork.stat = 1;
    while (TutorialCallWork.stat != 0) {
        MBTutorialVSleep();
    }
    MBTutorialResultSet(guideNo);
}

/* Reports the player's capsule slot for the capsule-use scene. */
void MBTutorialCapsuleUseCall(int capsuleNo)
{
    int capsuleIndex;

    TutorialCallWork.scene = 16;
    TutorialCallWork.callNum = 0;
    TutorialCallWork.stat = 1;
    while (TutorialCallWork.stat != 0) {
        MBTutorialVSleep();
    }
    capsuleIndex = MBPlayerCapsuleFind(GwSystem.turnPlayerNo, capsuleNo);
    MBTutorialResultSet(capsuleIndex);
}

void MBTutorialResultSet(int result)
{
    TutorialCallWork.result = result;
}

int MBTutorialSceneGet(void)
{
    return TutorialCallWork.scene;
}

void MBTutorialModeSet(int mode)
{
    TutorialCallWork.mode = mode;
}

int MBTutorialModeGet(void)
{
    return TutorialCallWork.mode;
}

/* Moves the camera to the tutorial board space (flag 0x8000). */
s16 MBTutorialViewSet(void)
{
    Vec rot = { -35.0f, 0.0f, 0.0f };
    Vec offset = { 0.0f, 200.0f, 0.0f };
    int masuId;

    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBCameraMasuViewSet(masuId, &rot, &offset, MBCameraViewZoomGet(0), -1.0f, -1);
    MBCameraSkipSet(FALSE);
    return masuId;
}

void MBTutorialViewMasuSet(s16 masuId)
{
    Vec rot = { -35.0f, 0.0f, 0.0f };
    Vec offset = { 0.0f, 50.0f, 0.0f };

    MBCameraMasuViewSet(masuId, &rot, &offset, MBCameraViewZoomGet(0), -1.0f, -1);
    MBCameraSkipSet(FALSE);
}

s16 MBTutorialSprCreate(unsigned int dataNum)
{
    s16 sprId;
    int i;

    for (i = 0; i < 16; i++) {
        if (TutorialSprId[i] < 0) {
            break;
        }
    }
    sprId = TutorialSprId[i] = espEntry(dataNum, 1500, 0);
    espAttrSet(sprId, HUSPR_ATTR_LINEAR);
    return sprId;
}

/* Creates a centered tutorial sprite and scales it from zero to full size. */
s16 MBTutorialSprDispOn(unsigned int dataNum)
{
    s16 sprId;
    int i;

    sprId = MBTutorialSprCreate(dataNum);
    espPosSet(sprId, 288.0f, 144.0f);
    for (i = 0; i <= 12u; i++) {
        float scale = i / 12.0f;
        espScaleSet(sprId, scale, scale);
        MBTutorialVSleep();
    }
    return sprId;
}

void MBTutorialSprKill(s16 sprId)
{
    int i;
    int index;

    for (i = 0; i < 16; i++) {
        if (sprId == TutorialSprId[i]) {
            break;
        }
    }
    index = i;
    espKill(sprId);
    TutorialSprId[index] = -1;
}

/* Shrinks a tutorial sprite to zero before removing it. */
void MBTutorialSprDispOff(s16 sprId)
{
    int i;

    for (i = 0; i <= 12u; i++) {
        float scale = 1.0f - (i / 12.0f);
        espScaleSet(sprId, scale, scale);
        MBTutorialVSleep();
    }
    MBTutorialSprKill(sprId);
}

static void TutorialSprClose(void)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (TutorialSprId[i] >= 0) {
            espKill(TutorialSprId[i]);
        }
        TutorialSprId[i] = -1;
    }
}

void MBTutorialSprGrpSet(s16 grpId)
{
    s16 id;
    int i;

    for (i = 0; i < 16; i++) {
        if (TutorialSprGrpId[i] < 0) {
            break;
        }
    }
    id = TutorialSprGrpId[i] = grpId;
}

/* Kills the group but clears the sprite-handle slot at the same index, not the group slot. */
void MBTutorialSprGrpKill(s16 grpId)
{
    int i;
    int index;

    for (i = 0; i < 16; i++) {
        if (grpId == TutorialSprGrpId[i]) {
            break;
        }
    }
    index = i;
    HuSprGrpKill(grpId);
    TutorialSprId[index] = -1;
}

static void TutorialSprGrpClose(void)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (TutorialSprGrpId[i] >= 0) {
            HuSprGrpKill(TutorialSprGrpId[i]);
        }
        TutorialSprGrpId[i] = -1;
    }
}

s16 MBTutorialModelCreate(int dataNum, BOOL linkF)
{
    s16 modelId;
    int i;

    for (i = 0; i < 32; i++) {
        if (TutorialMdlId[i] < 0) {
            break;
        }
    }
    modelId = TutorialMdlId[i] = MBModelCreate(dataNum, NULL, linkF);
    return modelId;
}

void MBTutorialModelKill(int modelId)
{
    int i;
    int modelNo;

    for (i = 0; i < 32; i++) {
        if ((s16)modelId == TutorialMdlId[i]) {
            break;
        }
    }
    modelNo = i;
    MBModelKill(modelId);
    TutorialMdlId[modelNo] = -1;
}

static void TutorialModelKillAll(void)
{
    int i;

    for (i = 0; i < 32; i++) {
        if (TutorialMdlId[i] >= 0) {
            MBModelKill(TutorialMdlId[i]);
        }
        TutorialMdlId[i] = -1;
    }
}

OMOBJ *MBTutorialGuideCreate(s8 *motTbl, BOOL screenF)
{
    TutorialGuideObj = MBGuideCreateFlag(NULL, motTbl, screenF, FALSE, TRUE);
    MBModelDispSet(MBGuideModelGet(TutorialGuideObj), FALSE);
    MBGuideMotionNextSet(TutorialGuideObj, 1);
    MBGuideMotionShiftSet(TutorialGuideObj, 1, FALSE);
    return TutorialGuideObj;
}

void MBTutorialGuideClose(OMOBJ *obj)
{
    MBGuideKill(obj);
    TutorialGuideObj = NULL;
}

OMOBJ *MBTutorialGuideGet(void)
{
    return TutorialGuideObj;
}

BOOL MBTutorialExitReqGet(void)
{
    return TutorialExitReqF;
}

void MBTutorialExitSet(void)
{
    TutorialExitReqF = TRUE;
}

/* Controls whether the watcher shows the exit prompt and accepts the exit button. */
void MBTutorialExitOnSet(BOOL exitOnF)
{
    TutorialExitOnF = exitOnF;
}

static void TutorialWinInit(void)
{
    int i;

    for (i = 0; i < HUWIN_MAX; i++) {
        TutorialWinData[i].delay = TutorialWinData[i].stat = -1;
        TutorialWinData[i].time = -1;
    }
}

/* Advances tutorial-window timers from the shared window state each frame. */
static void TutorialWinUpdate(void)
{
    int i;

    for (i = 0; i < HUWIN_MAX; i++) {
        if (winData[i].grpId != HUSPR_GROUP_NONE) {
            if (TutorialWinData[i].stat < 0) {
                TutorialWinData[i].stat = TutorialWinData[i].time = 0;
                TutorialWinData[i].delay = 0;
            }
            if (winData[i].stat == 2) {
                TutorialWinData[i].stat = 1;
                TutorialWinData[i].delay = 1;
            } else if (winData[i].stat != 0 && TutorialWinData[i].stat != 0) {
                if (TutorialWinData[i].delay != 0) {
                    TutorialWinData[i].delay--;
                } else {
                    TutorialWinData[i].stat = 0;
                    TutorialWinData[i].time++;
                }
            }
        } else {
            TutorialWinData[i].stat = TutorialWinData[i].time = -1;
        }
    }
}

/* Consumes a tracked close-transition tick and reports whether it was pending. */
BOOL MBTutorialWinWait(int winNo)
{
    MBWIN *win;
    BOOL waitF = FALSE;

    while (TRUE) {
        MBTutorialVSleep();
        if (MBWinDoneCheck(winNo)) {
            break;
        }
        win = MBWinGet(winNo);
        if (win->winId < 0) {
            break;
        }
        if (TutorialWinData[win->winId].stat < 0) {
            break;
        }
        if (TutorialWinData[win->winId].time > 0) {
            TutorialWinData[win->winId].time--;
            waitF = TRUE;
            break;
        }
    }
    return waitF;
}

void MBTutorialWinClose(int winNo)
{
    MBWIN *win;

    if (!MBWinDoneCheck(winNo)) {
        win = MBWinGet(winNo);
        if (win->winId >= 0 && TutorialWinData[win->winId].stat >= 0) {
            TutorialWinData[win->winId].stat = TutorialWinData[win->winId].time = 0;
        }
    }
}

/* Creates a guide window, plays its mapped cue, and waits for its close transition. */
void MBTutorialWinMesExec(int message)
{
    int winNo;
    int i;

    winNo = MBWinCreate(1, message, 0);
    MBWinPlayerDisable(winNo, -1);
    for (i = 0; TutorialGuideSeIdTbl[i].message >= 0; i++) {
        if (message == TutorialGuideSeIdTbl[i].message) {
            MBAudGuidePlay(TutorialGuideSeIdTbl[i].seId);
            break;
        }
    }
    do {
        OMOBJ *guideObj = TutorialGuideObj;

        MBGuideMotionShiftSet(guideObj, 3, TRUE);
    } while (MBTutorialWinWait(winNo));
    MBWinWait(winNo);
}

void MBTutorialWinMesMasuExec(int message, int masuId)
{
    int winNo;
    int sprId;
    int i;

    winNo = MBWinCreate(1, message, 0);
    MBWinPlayerDisable(winNo, -1);
    for (i = 0; TutorialGuideSeIdTbl[i].message >= 0; i++) {
        if (message == TutorialGuideSeIdTbl[i].message) {
            MBAudGuidePlay(TutorialGuideSeIdTbl[i].seId);
            break;
        }
    }
    MBGuideMotionShiftSet(MBTutorialGuideGet(), 3, TRUE);
    sprId = MBTutorialSprDispOn(masuId);
    while (MBTutorialWinWait(winNo)) {
        MBGuideMotionShiftSet(MBTutorialGuideGet(), 3, TRUE);
    }
    MBWinWait(winNo);
    MBTutorialSprDispOff(sprId);
}

int MBTutorialWinCreate(int message)
{
    int winNo;
    int i;

    winNo = MBWinCreate(1, message, 0);
    MBWinPlayerDisable(winNo, -1);
    for (i = 0; TutorialGuideSeIdTbl[i].message >= 0; i++) {
        if (message == TutorialGuideSeIdTbl[i].message) {
            MBAudGuidePlay(TutorialGuideSeIdTbl[i].seId);
            break;
        }
    }
    {
        OMOBJ *guideObj = TutorialGuideObj;

        MBGuideMotionShiftSet(guideObj, 3, TRUE);
    }
    return winNo;
}

void MBTutorialWinKeyWait(int winNo)
{
    while (MBTutorialWinWait(winNo)) {
        OMOBJ *guideObj = TutorialGuideObj;

        MBGuideMotionShiftSet(guideObj, 3, TRUE);
    }
    MBWinWait(winNo);
}

void MBTutorialMgCallInit(void)
{
    int i;

    memset(&TutorialMgCallData, 0, sizeof(TutorialMgCallData));
    for (i = 0; i < 3; i++) {
        TutorialMgCallData.espId[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        TutorialMgCallData.obj[i] = NULL;
    }
}

void MBTutorialMgCallClose(void)
{
    int i;

    if (TutorialMgCallData.active != 0) {
        for (i = 0; i < 3; i++) {
            if (TutorialMgCallData.espId[i] >= 0) {
                espKill(TutorialMgCallData.espId[i]);
            }
            TutorialMgCallData.espId[i] = -1;
        }
        for (i = 0; i < 4; i++) {
            if (TutorialMgCallData.obj[i]) {
                TutorialMgCallKill(TutorialMgCallData.obj[i]);
            }
            TutorialMgCallData.obj[i] = NULL;
        }
        TutorialMgCallData.active = 0;
    }
}

/* Rolls a three-slot roulette for the minigame type and highlights the result. */
void MBTutorialMgCallExec(int type)
{
    TUTORIALMGCALLDATA *data = NULL;
    int unused = 0;
    OMOBJ *obj[4];
    TUTORIALMGCALLWORK *work;
    int nextMaxTime;
    int delay;
    int nextDelay;
    int listNum;
    int delayOfs;
    int nextTime;
    int result;
    int speed;
    int i;
    float weight;
    float sinValue;

    data = &TutorialMgCallData;
    MBTutorialMgCallInit();
    TutorialMgCallData.active = TRUE;
    listNum = 3;

    data->espId[0] = espEntry(MBBoardDataNumGet(MgCallTypeFileTbl[type]), 100, 0);
    espPosSet(data->espId[0], 288.0f, 240.0f);
    espDrawNoSet(data->espId[0], 32);
    espDispOff(data->espId[0]);
    data->espId[1] = espEntry(MBBoardDataNumGet(0x800B0), 200, 0);
    espPosSet(data->espId[1], 288.0f, 240.0f);
    espDrawNoSet(data->espId[1], 32);
    espDispOff(data->espId[1]);
    data->espId[2] = espEntry(MBBoardDataNumGet(0x800B1), 100, 0);
    espPosSet(data->espId[2], 288.0f, 256.0f);
    espDrawNoSet(data->espId[2], 32);
    espTPLvlSet(data->espId[2], 0.5f);
    espDispOff(data->espId[2]);
    for (i = 0; i < 4; i++) {
        obj[i] = NULL;
    }
    for (i = 0; i < listNum; i++) {
        TUTORIALMGCALLWORK *mem;
        data->obj[i] = obj[i] = omAddObjEx(MBObjMan, 257, 0, 0, -1, TutorialMgCallUpdate);
        mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(TUTORIALMGCALLWORK), HU_MEMNUM_OVL);
        work = obj[i]->data = mem;
        memset(work, 0, sizeof(TUTORIALMGCALLWORK));
        work->dispF = TRUE;
        work->cursorNo = i;
        work->startY = 240.0f;
        work->endY = MgCallWinYOfsTbl[listNum][i];
        obj[i]->trans.x = 288.0f;
        obj[i]->trans.y = MgCallWinYOfsTbl[listNum][i];
        work->winNo = MBWinCreateHelp(0xF0041);
        MBWinAttrSet(work->winNo, 0x800);
        MBWinPriSet(work->winNo, 90);
        work->message = type;
        TutorialMgCallSlideInSet(obj[i]);
    }
    espDispOn(data->espId[1]);
    espDispOn(data->espId[0]);
    for (i = 1; i <= 30u; i++) {
        weight = i / 30.0f;
        sinValue = sin((M_PI * (90.0f * weight)) / 180.0);
        espScaleSet(data->espId[1], sinValue, sinValue);
        espScaleSet(data->espId[0], sinValue, sinValue);
        espPosSet(data->espId[0], 288.0f, 240.0f - (90.0f * sinValue));
        HuPrcVSleep();
    }
    TutorialMgCallCursorPos = -1;
    while (!TutorialMgCallSlideInCheck(obj[0])) {
        HuPrcVSleep();
    }

    TutorialMgCallCursorPos = 0;
    result = MBRandMod(listNum);
    delay = MBRandMod(30) + 90;
    delayOfs = (int)((-7.0f + sqrtf((delay * 8.0f) + 49.0f)) / 2.0f);
    speed = (result - delayOfs) % listNum;
    if (speed < 0) {
        speed += listNum;
    }
    nextDelay = (listNum * 4) + (speed * 4);
    nextTime = nextMaxTime = 4;
    for (i = 0; i < nextDelay + delay; i++) {
        if (--nextTime == 0) {
            TutorialMgCallCursorPos = (TutorialMgCallCursorPos + 1) % listNum;
            if (i > nextDelay) {
                nextMaxTime++;
                nextTime = nextMaxTime;
            } else {
                nextTime = nextMaxTime;
            }
            espPosSet(data->espId[2], 288.0f, obj[TutorialMgCallCursorPos]->trans.y);
            espDispOn(data->espId[2]);
            MBAudFXPlay(0x42B);
        }
        HuPrcVSleep();
    }
    TutorialMgCallCursorPos = result;
    espPosSet(data->espId[2], 288.0f, obj[TutorialMgCallCursorPos]->trans.y);
    TutorialMgCallWinCreate(obj[TutorialMgCallCursorPos]);
    MBAudFXPlay(0x42C);
    HuPrcSleep(120);
}

/* Per-frame callback of one roulette choice; animates it and keeps its help window in step. */
static void TutorialMgCallUpdate(OMOBJ *obj)
{
    TUTORIALMGCALLWORK *work = obj->data;
    HuVec2f size;
    float weight;
    float sinValue;

    if (work->killF || MBKillCheck()) {
        MBWinKill(work->winNo);
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (work->dispF) {
        MBWinDispSet(work->winNo, TRUE);
    } else {
        MBWinDispSet(work->winNo, FALSE);
    }
    switch (work->state) {
        case 0:
            if (work->time > work->maxTime) {
                work->slideInF = FALSE;
                work->state = 1;
            } else {
                weight = (float)work->time++ / work->maxTime;
                sinValue = sin((M_PI * (90.0f * weight)) / 180.0);
                obj->trans.x = 288.0f;
                obj->trans.y = work->startY + (sinValue * (work->endY - work->startY));
                obj->scale.y = obj->scale.x = sinValue;
            }
            break;
        case 1:
            if (work->cursorNo == TutorialMgCallCursorPos) {
                work->state = 2;
            }
            break;
        case 2:
            if (work->cursorNo != TutorialMgCallCursorPos) {
                work->state = 3;
                work->time = 0;
                work->maxTime = 8;
            }
            break;
        case 3:
            if (work->time > work->maxTime) {
                work->state = 1;
            } else {
                weight = (float)work->time++ / work->maxTime;
            }
            break;
        case 4:
            if (work->time <= work->maxTime) {
                weight = (float)work->time++ / work->maxTime;
                obj->scale.x = obj->scale.y =
                    1.0 + (0.2f * sin((M_PI * (720.0f * (1.0f - weight))) / 180.0));
            }
            break;
        case 5:
            if (work->time <= work->maxTime) {
                weight = (float)work->time++ / work->maxTime;
                obj->trans.y = obj->rot.y + (weight * (96.0f - obj->rot.y));
                obj->scale.x = obj->scale.y =
                    0.5 + (0.5 * cos((M_PI * (90.0f * weight)) / 180.0));
            }
            break;
    }
    MBWinScaleSet(work->winNo, obj->scale.x, obj->scale.y);
    MBWinMesMaxSizeGet(work->winNo, &size);
    MBWinPosSet(work->winNo, -4.0f + obj->trans.x - ((size.x / 2.0f) * obj->scale.x),
        obj->trans.y - ((size.y / 2.0f) * obj->scale.y));
}

static void TutorialMgCallSlideInSet(OMOBJ *obj)
{
    TUTORIALMGCALLWORK *work = obj->data;

    work->slideInF = TRUE;
    work->state = 0;
    work->time = 0;
    work->maxTime = 30;
}

/* Starts the selected choice's grow animation and swaps in its final help text. */
static void TutorialMgCallWinCreate(OMOBJ *obj)
{
    TUTORIALMGCALLWORK *work = obj->data;

    work->state = 4;
    work->time = 0;
    work->maxTime = 90;
    MBWinKill(work->winNo);
    if (work->message == 1) {
        work->winNo = MBWinCreateHelp(0x30014);
    } else {
        work->winNo = MBWinCreateHelp(0x3004E);
    }
    MBWinAttrSet(work->winNo, 0x800);
    MBWinPriSet(work->winNo, 90);
}

static BOOL TutorialMgCallSlideInCheck(OMOBJ *obj)
{
    TUTORIALMGCALLWORK *work = obj->data;

    if (work->slideInF) {
        return FALSE;
    }
    return TRUE;
}

static void TutorialMgCallKill(OMOBJ *obj)
{
    TUTORIALMGCALLWORK *work = obj->data;

    work->killF = TRUE;
}
