/* Board pause menu: fades the board out, shows the turn/rule screen, and gates the config menu. */
#include "dolphin.h"
#include "game/hu3d.h"
#include "humath.h"

#include "game/audio.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"

#define PAUSE_HOOK_MAX 32
#define PAUSE_DATA_DIR 0xA0000
#define PAUSE_OPEN_FRAMES 15u

typedef void (*MBPAUSEHOOK)(BOOL pauseF);

/* Board engine functions defined in other units. */
extern OMOBJMAN *MBObjMan;
extern HUPROCESS *MBMainProc;
extern s32 MBPlayerNum;

extern int MBBoardDataNumGet(int dataNum);
extern void *MBDataRead(int dataNum, int heap);
extern s32 MBDataDirReadAsync(int dataNum);
extern void MBDataAsyncWait(s32 handle);
extern s32 MBLanguageGet(void);
extern int MBAudFXPlay(int seNo);
extern void MBMusPauseSet(BOOL pauseF);
extern void MBPauseFlagSet(void);
extern void MBPauseFlagReset(void);
extern void MBPauseWatchStop(void);
extern int MBPauseConfig(int playerNo);
extern int MBKillCheck(void);
extern void MBPauseDispCopyCreate(void);
extern void MBPauseDispCopyKill(void);
extern BOOL MBEffFadeCheck(void);
extern BOOL MBEffFadeDoneCheck(void);
extern void MBEffFadeCreate(int frames, int alpha);
extern void MBEffFadeOutSet(int frames);
extern BOOL MBWipeSpecialCheck(void);
extern BOOL MBWipeSpecialStatGet(void);
extern void MBPosNormto2D(Vec *pos, Vec *out);
extern float MBSinDeg(float deg);
extern s32 MBWinCreateHelp(u32 mesNo);
extern void MBWinInsertMesSet(s16 winId, u32 mesNo, int insertNo);
extern void MBWinPriSet(s16 winId, int pri);
extern void MBWinCenterGet(s16 winId, HuVec2f *out);
extern void MBWinPosSet(s16 winId, int x, int y);
extern void MBWinKill(s16 winId);
extern void *MBKoopaTimeTelopCreate(HuVec2f *pos, float scale, float alpha, int timeNo);
extern void MBKoopaTimeTelopTPLvlSet(void *telop, float scale, float tpLvl);
extern void MBKoopaTimeTelopDustStart(void *telop, int frames);
extern void MBKoopaTimeTelopKill(void *telop);

BOOL MBPauseProcCheck(void);
BOOL MBPauseDisableGet(void);
void MBPauseSet(BOOL pauseF);

typedef struct pauseWork_s {
    /* 0x00 */ s16 grpId[3]; /* Logo/panel, rule board, and turn counter sprite groups. */
    /* 0x08 */ s32 winId[3]; /* [0] help bar, [1] unused, [2] board rule window. */
} PAUSEWORK;

static MBPAUSEHOOK PauseHook[PAUSE_HOOK_MAX];
static int PausePlayer = -1;
static HuVec2f KoopaTimeTelopPos = { 0.0f, -0.1f };

static HUPROCESS *PauseProc;
static int PauseHookNum;
static void *KoopaTimeTelop;

static const u32 PauseLogoFileTbl[11] = {
    0xA000F, 0xA0010, 0xA0011, 0xA0012, 0xA0013, 0xA0014,
    0xA000F, 0xA000F, 0xA000F, 0xA000F, 0xA000F,
};

static const u32 PauseRuleMesTbl[2][6] = {
    { 0xD001E, 0xD001F, 0xD0020, 0xD0021, 0xD0022, 0xD0023 },
    { 0xD0024, 0xD0025, 0xD0026, 0xD0027, 0xD0028, 0xD0029 },
};

static const u32 PauseHelpMesTbl[2] = { 0xB0006, 0xD0018 };

/* Resting positions of the three sprite groups (normalized screen space). */
static Vec PauseScreenPos[3] = {
    { -0.7f, 0.58f, -500.0f },
    { 0.6f, -0.3f, -500.0f },
    { -0.6f, -0.3f, -500.0f },
};

static Vec PauseScreenDuelPos[3] = {
    { -0.7f, 0.58f, -500.0f },
    { 0.4f, -0.2f, -500.0f },
    { -0.4f, -0.2f, -500.0f },
};

/* Off-screen positions the groups slide from/to. */
static Vec PauseScreenEndPos[3] = {
    { 1.2f, 0.58f, -500.0f },
    { 1.0f, -0.3f, -500.0f },
    { -1.0f, -0.3f, -500.0f },
};

static s16 PauseScreenSprOfs[7][2] = {
    { -40, -8 }, { -20, -8 }, { 20, -8 }, { 40, -8 }, { 0, -8 }, { 0, 26 }, { 0, 0 },
};

static u32 PauseDataDirTbl[6] = {
    0xA0000, 0xC0000, 0xA0000, 0xA0000, 0xA0000, 0xA0000,
};

static inline void *PauseDataRead(u32 dataNum)
{
    return MBDataRead(dataNum, 2);
}

static inline ANIMDATA *PauseAnimRead(void *data)
{
    return HuSprAnimRead(data);
}

static inline int PauseKoopaTimeCntGet(void)
{
    return GwSystem.koopaTimeCnt;
}

static inline BOOL PauseDuelCheck(void)
{
    return GWPartyGet() == FALSE;
}

static void PauseMain(void);
static void PauseDestroy(void);
static void PauseScreenOpen(PAUSEWORK *work);
static void PauseScreenClose(PAUSEWORK *work);
static int PauseScreenInput(PAUSEWORK *work);

/* Clears hooks and restores the unpaused engine state at board setup. */
void MBPauseInit(void)
{
    int i;
    PauseProc = NULL;
    PauseHookNum = 0;
    KoopaTimeTelop = NULL;
    HuPrcAllPause(FALSE);
    Hu3DPauseSet(FALSE);
    HuSprPauseSet(FALSE);
    for (i = 0; i < PAUSE_HOOK_MAX; i++) {
        PauseHook[i] = NULL;
    }
}

/* Starts the pause process for the player who pressed Start. */
void MBPauseCreate(int playerNo)
{
    PauseProc = HuPrcChildCreate(PauseMain, 0x2012, 0x3800, 0, MBMainProc);
    HuPrcDestructorSet2(PauseProc, PauseDestroy);
    PausePlayer = playerNo;
    HuPrcSetStat(PauseProc, 0xC);
    MBPauseSet(TRUE);
}

/* Returns the player whose Start press should open the menu, or -1. */
int MBPauseStartCheck(void)
{
    int i;
    int padNo;
    if (omUPauseFlag) {
        return -1;
    }
    if (MBPauseProcCheck()) {
        return -1;
    }
    if (MBPauseDisableGet()) {
        return -1;
    }
    if (_CheckFlag(0x1000F)) {
        return -1;
    }
    if (!MBEffFadeCheck()) {
        return -1;
    }
    if (MBWipeSpecialCheck()) {
        return -1;
    }
    if (MBWipeSpecialStatGet()) {
        return -1;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        padNo = GwPlayer[i].padNo;
        if (HuPadStatGet(padNo) == 0 && (HuPadBtnDown[padNo] & PAD_BUTTON_START)) {
            return i;
        }
    }
    return -1;
}

BOOL MBPauseProcCheck(void)
{
    return (PauseProc != NULL) ? TRUE : FALSE;
}

/* Sets or clears the common flag that blocks opening the menu. */
void MBPauseDisableSet(BOOL disableF)
{
    if (disableF) {
        _SetFlag(0x1001F);
    } else {
        _ClearFlag(0x1001F);
    }
}

BOOL MBPauseDisableGet(void)
{
    return _CheckFlag(0x1001F) ? TRUE : FALSE;
}

void MBPauseHookPush(MBPAUSEHOOK hook)
{
    PauseHook[PauseHookNum++] = hook;
}

/* Removes a hook, keeping the order of the rest. */
void MBPauseHookPop(MBPAUSEHOOK hook)
{
    int i;
    for (i = 0; i < PauseHookNum; i++) {
        if (PauseHook[i] == hook) {
            break;
        }
    }
    if (i >= PauseHookNum) {
        return;
    }
    for (; i < PauseHookNum - 1; i++) {
        PauseHook[i] = PauseHook[i + 1];
    }
    PauseHookNum--;
}

/* Pause process: fade out, run the menu loop, then fade back into the board. */
static void PauseMain(void)
{
    int i;
    s32 dataHandle;
    PAUSEWORK pauseWork;
    PAUSEWORK *work = &pauseWork;
    int cancelF = FALSE;
    int result = TRUE;

    HuDataDirClose(MBBoardDataNumGet(0x80000));
    dataHandle = MBDataDirReadAsync(MBBoardDataNumGet(PAUSE_DATA_DIR));
    MBEffFadeCreate(30, 160);
    for (i = 0; i < PauseHookNum; i++) {
        if (PauseHook[i] != NULL) {
            PauseHook[i](FALSE);
        }
    }
    HuPadRumbleAllStop();
    HuPrcSleep(1);
    MBAudFXPlay(0x2A);
    while (!MBEffFadeDoneCheck()) {
        HuPrcVSleep();
    }
    MBPauseDispCopyCreate();
    MBDataAsyncWait(dataHandle);
    while (cancelF == 0 && result != 0) {
        PauseScreenOpen(work);
        result = PauseScreenInput(work);
        PauseScreenClose(work);
        if (result != 0) {
            cancelF = MBPauseConfig(PausePlayer);
        }
    }
    HuDataDirClose(MBBoardDataNumGet(PAUSE_DATA_DIR));
    MBPauseDispCopyKill();
    if (cancelF) {
        MBPauseWatchStop();
        HuPrcSleep(-1);
    }
    dataHandle = MBDataDirReadAsync(MBBoardDataNumGet(0x80000));
    MBEffFadeOutSet(30);
    HuPrcSleep(30);
    MBDataAsyncWait(dataHandle);
    HuPrcEnd();
}

/* Unpauses the board unless it is exiting, then stores the menu settings. */
static void PauseDestroy(void)
{
    int i;
    if (MBKillCheck() == FALSE) {
        for (i = 0; i < PauseHookNum; i++) {
            if (PauseHook[i] != NULL) {
                PauseHook[i](TRUE);
            }
        }
        MBPauseSet(FALSE);
    }
    if (GWMgInstDispGet()) {
        _SetFlag(5);
    } else {
        _ClearFlag(5);
    }
    GwCommon.partyMgInstDispF = GWMgInstDispGet();
    GwCommon.partyMgComDispF = GWMgComDispGet();
    GwCommon.partyMgPack = GWMgPackGet();
    GwCommon.partyMessSpeed = GWMessSpeedGet();
    GwCommon.partySaveMode = GWSaveModeGet();
    PausePlayer = -1;
    PauseProc = NULL;
}

/* Builds the pause sprites and rule window, sliding them in over 15 frames. */
static void PauseScreenOpen(PAUSEWORK *work)
{
    int i;
    int j;
    int bank;
    int turn;
    int lang;
    float t;
    HuVec2f center;
    Vec pos;
    Vec pos2d;
    Vec *screenPos;
    int grp;
    ANIMDATA *anim;

    lang = MBLanguageGet();
    screenPos = PauseScreenPos;
    if (GWPartyGet() == FALSE) {
        screenPos = PauseScreenDuelPos;
    }
    if (KoopaTimeTelop == NULL && GWPartyGet() != FALSE) {
        i = PauseKoopaTimeCntGet() - 1;
        if (i < 0) {
            i = 0;
        }
        KoopaTimeTelop = MBKoopaTimeTelopCreate(&KoopaTimeTelopPos, 0.8f, 1.0f, i);
    }

    work->grpId[0] = grp = HuSprGrpCreate(2);
    HuSprGrpMemberSet(grp, 0,
        HuSprCreate(HuSprAnimRead(PauseDataRead(PauseLogoFileTbl[GWBoardNoGet()])), 100, 0));
    HuSprAttrSet(grp, 0, HUSPR_ATTR_LINEAR);
    HuSprPosSet(grp, 0, 0.0f, -10.0f);
    HuSprGrpMemberSet(grp, 1, HuSprCreate(HuSprAnimRead(PauseDataRead(PAUSE_DATA_DIR)), 101, 0));
    HuSprAttrSet(grp, 1, HUSPR_ATTR_LINEAR | HUSPR_ATTR_INVCOL);
    HuSprColorSet(grp, 1, 160, 160, 160);
    HuSprPosSet(grp, 1, 320.0f, 0.0f);

    grp = HuSprGrpCreate(1);
    work->grpId[1] = grp;
    HuSprGrpMemberSet(grp, 0, HuSprCreate(HuSprAnimRead(PauseDataRead(0xA0018)), 100, 0));
    HuSprAttrSet(grp, 0, HUSPR_ATTR_LINEAR);
    bank = 0;
    if (GWTeamFGet()) {
        bank++;
        if (GwSystem.team) {
            bank++;
        }
    } else if (GWPartyGet() == FALSE) {
        bank = 3;
    }
    HuSprBankSet(grp, 0, bank);

    grp = HuSprGrpCreate(7);
    work->grpId[2] = grp;
    anim = HuSprAnimRead(PauseDataRead(0xA0016));
    HuSprGrpMemberSet(grp, 0, HuSprCreate(anim, 100, 0));
    HuSprGrpMemberSet(grp, 1, HuSprCreate(anim, 100, 0));
    HuSprGrpMemberSet(grp, 2, HuSprCreate(anim, 100, 0));
    HuSprGrpMemberSet(grp, 3, HuSprCreate(anim, 100, 0));
    HuSprGrpMemberSet(grp, 4, HuSprCreate(anim, 100, 0));
    HuSprGrpMemberSet(grp, 5, HuSprCreate(HuSprAnimRead(PauseDataRead(0xA0017)), 100, 0));
    HuSprGrpMemberSet(grp, 6, HuSprCreate(HuSprAnimRead(PauseDataRead(0xA0015)), 101, 0));
    for (i = 0; i < 7; i++) {
        HuSprAttrSet(grp, i, HUSPR_ATTR_LINEAR);
        HuSprPosSet(grp, i, PauseScreenSprOfs[i][0], PauseScreenSprOfs[i][1]);
    }
    turn = GwSystem.turnNo;
    if (turn > 99) {
        turn = 99;
    }
    if (turn >= 10) {
        HuSprBankSet(grp, 0, turn / 10);
    } else {
        HuSprAttrSet(grp, 0, HUSPR_ATTR_DISPOFF);
    }
    HuSprBankSet(grp, 1, turn % 10);
    turn = GwSystem.turnMax;
    if (turn > 99) {
        turn = 99;
    }
    if (turn >= 10) {
        HuSprBankSet(grp, 2, turn / 10);
    } else {
        HuSprAttrSet(grp, 2, HUSPR_ATTR_DISPOFF);
    }
    HuSprBankSet(grp, 3, turn % 10);
    HuSprBankSet(grp, 4, 10);

    for (i = 0; i < 3; i++) {
        MBPosNormto2D(&screenPos[i], &pos2d);
        HuSprGrpPosSet(work->grpId[i], pos2d.x, pos2d.y);
    }

    i = PauseDuelCheck() ? TRUE : FALSE;
    work->winId[2] = MBWinCreateHelp(PauseRuleMesTbl[i][GWBoardNoGet()]);
    MBWinInsertMesSet(work->winId[2], (u32)"20", 0);
    MBWinPriSet(work->winId[2], 90);

    for (i = 1; i <= PAUSE_OPEN_FRAMES; i++) {
        t = i / (float)PAUSE_OPEN_FRAMES;
        if (KoopaTimeTelop) {
            MBKoopaTimeTelopTPLvlSet(KoopaTimeTelop, 0.8f, t);
        }
        for (j = 0; j < 3; j++) {
            PSVECSubtract(&screenPos[j], &PauseScreenEndPos[j], &pos);
            PSVECScale(&pos, &pos, t);
            PSVECAdd(&PauseScreenEndPos[j], &pos, &pos);
            MBPosNormto2D(&pos, &pos2d);
            HuSprGrpPosSet(work->grpId[j], pos2d.x, pos2d.y);
        }
        HuSprGrpScaleSet(work->grpId[1], 1.0f, MBSinDeg(90.0f * t));
        HuSprGrpScaleSet(work->grpId[2], 1.0f, MBSinDeg(90.0f * t));
        PSVECSubtract(screenPos, &PauseScreenEndPos[0], &pos);
        PSVECScale(&pos, &pos, t);
        PSVECAdd(&PauseScreenEndPos[0], &pos, &pos);
        MBPosNormto2D(&pos, &pos2d);
        pos2d.x += 64.0f;
        pos2d.y -= 44.0f;
        MBWinPosSet(work->winId[2], pos2d.x, pos2d.y);
        HuPrcVSleep();
    }
    work->winId[0] = work->winId[1] = -1;
    work->winId[0] = MBWinCreateHelp(PauseHelpMesTbl[0]);
    MBWinCenterGet(work->winId[0], &center);
    MBWinPosSet(work->winId[0], center.x, 376);
    HuPrcVSleep();
}

static const HuVec2f PauseCloseWinOfs = { 48.0f, 0.0f };

/* Slides the pause sprites back out and frees them. */
static void PauseScreenClose(PAUSEWORK *work)
{
    int i;
    int j;
    float t;
    Vec pos;
    Vec pos2d;
    Vec *screenPos;

    screenPos = PauseScreenPos;
    if (GWPartyGet() == FALSE) {
        screenPos = PauseScreenDuelPos;
    }
    if (work->winId[0] != -1) {
        MBWinKill(work->winId[0]);
        work->winId[0] = -1;
    }
    for (i = 1; i <= PAUSE_OPEN_FRAMES; i++) {
        t = i / (float)PAUSE_OPEN_FRAMES;
        t = 1.0f - t;
        if (KoopaTimeTelop) {
            MBKoopaTimeTelopTPLvlSet(KoopaTimeTelop, 0.8f, t);
        }
        for (j = 0; j < 3; j++) {
            PSVECSubtract(&screenPos[j], &PauseScreenEndPos[j], &pos);
            PSVECScale(&pos, &pos, t);
            PSVECAdd(&PauseScreenEndPos[j], &pos, &pos);
            MBPosNormto2D(&pos, &pos2d);
            HuSprGrpPosSet(work->grpId[j], pos2d.x, pos2d.y);
        }
        HuSprGrpScaleSet(work->grpId[1], 1.0f, MBSinDeg(90.0f * t));
        HuSprGrpScaleSet(work->grpId[2], 1.0f, MBSinDeg(90.0f * t));
        PSVECSubtract(screenPos, &PauseScreenEndPos[0], &pos);
        PSVECScale(&pos, &pos, t);
        PSVECAdd(&PauseScreenEndPos[0], &pos, &pos);
        MBPosNormto2D(&pos, &pos2d);
        pos2d.x += PauseCloseWinOfs.x;
        pos2d.y -= PauseCloseWinOfs.x;
        MBWinPosSet(work->winId[2], pos2d.x, pos2d.y);
        HuPrcVSleep();
    }
    if (work->winId[2] >= 0) {
        MBWinKill(work->winId[2]);
        work->winId[2] = -1;
    }
    for (i = 0; i < 3; i++) {
        if (work->grpId[i] >= 0) {
            HuSprGrpKill(work->grpId[i]);
        }
        work->grpId[i] = -1;
    }
    if (KoopaTimeTelop) {
        MBKoopaTimeTelopKill(KoopaTimeTelop);
        KoopaTimeTelop = NULL;
    }
}

/* Waits for A (open config, returns 1) or Start (resume, returns 0). */
static int PauseScreenInput(PAUSEWORK *work)
{
    int dustTimer = 0;
    int result;
    int padNo;

    while (1) {
        HuPrcVSleep();
        if (KoopaTimeTelop) {
            dustTimer++;
            if (dustTimer >= 180) {
                int timeNo = GwSystem.koopaTimeCnt;
                MBKoopaTimeTelopDustStart(KoopaTimeTelop, timeNo * 10 + 2);
                dustTimer = 0;
            }
        }
        padNo = GwPlayer[PausePlayer].padNo;
        if (HuPadStatGet(padNo) != 0) {
            continue;
        }
        if (HuPadBtnDown[padNo] & PAD_BUTTON_A) {
            result = 1;
            MBAudFXPlay(0x27);
            break;
        }
        if (HuPadBtnDown[padNo] & PAD_BUTTON_START) {
            MBAudFXPlay(0x2A);
            result = 0;
            break;
        }
    }
    return result;
}

/* Pauses (or resumes) board objects, processes, sprites, 3D and audio. */
void MBPauseSet(BOOL pauseF)
{
    OMOBJWORK *objWork = MBObjMan->property;
    int i;
    if (pauseF) {
        for (i = 0; i < objWork->objMax; i++) {
            if ((objWork->objData[i].stat & 0x21) == 0) {
                omSetStatBit(&objWork->objData[i], 0x10);
            }
        }
        MBPauseFlagSet();
    } else {
        for (i = 0; i < objWork->objMax; i++) {
            if ((objWork->objData[i].stat & 0x21) == 0) {
                omResetStatBit(&objWork->objData[i], 0x10);
            }
        }
        MBPauseFlagReset();
    }
    HuPrcAllPause(pauseF);
    Hu3DPauseSet(pauseF);
    HuSprPauseSet(pauseF);
    HuAudFXPauseAll(pauseF);
    HuAudSeqPauseAll(pauseF);
    MBMusPauseSet(pauseF);
}

/* Same as MBPauseSet without touching audio. */
void MBPauseDispSet(BOOL pauseF)
{
    OMOBJWORK *objWork = MBObjMan->property;
    int i;
    if (pauseF) {
        for (i = 0; i < objWork->objMax; i++) {
            if ((objWork->objData[i].stat & 0x21) == 0) {
                omSetStatBit(&objWork->objData[i], 0x10);
            }
        }
        MBPauseFlagSet();
    } else {
        for (i = 0; i < objWork->objMax; i++) {
            if ((objWork->objData[i].stat & 0x21) == 0) {
                omResetStatBit(&objWork->objData[i], 0x10);
            }
        }
        MBPauseFlagReset();
    }
    HuPrcAllPause(pauseF);
    Hu3DPauseSet(pauseF);
    HuSprPauseSet(pauseF);
}

int MBPauseDataDirGet(int type)
{
    if (type < 0) {
        type = 0;
    }
    return PauseDataDirTbl[type];
}

/* Swaps the default pause data directory for the language variant. */
int MBPauseDataNumGet(int dataNum)
{
    int lang = MBLanguageGet();
    if ((dataNum & 0xFFFF0000) != PAUSE_DATA_DIR) {
        return dataNum;
    }
    if (lang < 0) {
        lang = 0;
    }
    return (dataNum & 0xFFFF) | MBPauseDataDirGet(lang);
}
