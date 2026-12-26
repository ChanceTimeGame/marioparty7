#include "dolphin.h"
#include "string.h"
#include "game/board/main.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"

/* One selectable Koopa time event; tables end with a NULL func. */
typedef struct KoopaTimeEvent_s {
    void (*func)(s32 arg);
    s32 weight;
} KOOPA_TIME_EVENT;

/* Engine functions from neighbouring board units. */
extern void MBPauseDisableSet(BOOL disableF);
extern void MBPausePadConfigEnableSet(BOOL enableF);
extern void MBPauseMicEnableSet(BOOL enableF);
extern void MBPauseWatchCreate(void);
extern void MBPauseWatchStop(void);
extern void MBBoardDataDirRead(void);
extern void MBBoardARDirClose(void);
extern s32 MBBoardDataNumGet(s32 dataNum);
extern void MBCosTabInit(void);
extern void MBCosTabClose(void);
extern void fn_80156604(void *order, s32 num);
extern u32 MBRandMod(u32 mod);
extern void MBStarFlagInit(void);
extern void MBStarNextNoSet(s32 no);
extern s32 MBStarNoRandGet(void);
extern void MBStarNoSet(s32 no);
extern void MBStarInit(void);
extern void MBStarClose(void);
extern void MBMgCallInit(void);
extern void MBMgCallDataClose(void);
extern s32 MBMgCall(void);
extern void fn_80185378(void);
extern void MBMasuCapsuleReset(void);
extern void fn_801F7D18(void);
extern void MBMasuPrizeReset(s32 playerNo);
extern void MBMasuClose(void);
extern void MBMasuDuelReturnEvent(s32 playerNo);
extern void MBMasuDonkeyReturnEvent(s32 playerNo);
extern void MBMasuKoopaReturnEvent(s32 playerNo);
extern void MBMasuMicReturnEvent(s32 playerNo);
extern void MBKoopaTimeCameraSet(const HuVecF *rot, const HuVecF *pos, float zoom);
extern void MBKoopaTimeEvent(BOOL execF, s32 prevNum, s32 num);
extern void MBOpeningInit(void);
extern void MBOpeningEvent(void);
extern void MBTutorialInit(void);
extern void MBTutorialCreate(void);
extern int MBTutorialCall(s32 no);
extern s32 MBTutorialModeGet(void);
extern s32 MBTutorialExitReqGet(void);
extern void MBTutorialTurnExec(s32 interruptF);
extern void MBCapsuleObjectSetup(void);
extern void MBCapsuleInit(void);
extern s32 MBCapsuleSnapShotEnableGet(void);
extern void MBCapsuleSnapShotEvent(s32 arg);
extern s32 MBShopKoopaCheck(void);
extern void MBShopKoopaTimeEvent(s32 arg);
extern void MBWipeWait(void);
extern s32 MBWipeSpecialStatGet(void);
extern void MBWipeSpecialInit(void);
extern void MBPlayerCoinSet(s32 playerNo, s32 coin);
extern void MBPlayerGrpCoinSet(s32 grpNo, s32 coin);
extern void MBPlayerMotionBackupSet(s32 playerNo, s32 setF, s32 motAttr);
extern s32 MBPlayerMotionBackupGet(s32 playerNo);
extern void MBPlayerCommonMotionClose(s32 playerNo);
extern void MBPlayerMotIdleSet(s32 playerNo);
extern s32 MBPlayerModelGet(s32 playerNo);
extern s32 MBMotionShiftIDGet(s32 modelId);
extern void MBPlayerPosFixSnapSetAll(s32 snapF);
extern void MBPlayerEarlyTurnHookSet(MBHOOK hook);
extern void MBPlayerLateTurnHookSet(MBHOOK hook);
extern void MBPlayerInit(BOOL loadF);
extern void MBPlayerClose(void);
extern void MBPlayerOrderReset(void);
extern void MBStatusInit(void);
extern void MBStatusClose(void);
extern void MBStatusDispForceSetAll(BOOL dispF);
extern void MBStatusColorAllSet(s32 color);
extern void MBTurnExec(s32 interruptF);
extern void MBLast5Event(void);
extern void MBTelopTurnCreate(void);
extern void MBCameraCreate(void);
extern void MBAudInit(void);
extern void MBAudClose(void);
extern s32 MBAudFXPlay(s32 seNo);
extern void MBModelInit(void);
extern void MBModelClose(void);
extern void MBPauseInit(void);
extern void MBWinInit(void);
extern void MBWinClose(void);
extern void MBEffectInit(void);
extern void MBEffectClose(void);
extern void MBEffectOldInit(void);
extern void MBEffectOldClose(void);
extern void MBGateInit(void);
extern void MBGateClose(void);
extern void MBCoinInit(void);
extern void MBCoinClose(void);
extern void MBBranchInit(void);
extern void MBSaiInit(void);
extern void MBSaiClose(void);
extern void MBTauntInit(void);
extern void MBTauntClose(void);
extern void MBScrollClose(void);
extern void MBRedKoopaTypeChange(void);
extern void MBSingleCreate(void);
extern void MBSingleKill(void);
extern void MBSingleConfigSet(void);
extern void fn_8019E9A0(void);

static KOOPA_TIME_EVENT *KoopaTimeEventHook;
static MBHOOK KoopaMgReturnHook;
static MBHOOK PostTurnHook;
static MBHOOK PreTurnHook;
static MBHOOK LightResetHook;
static MBHOOK LightSetHook;
static MBHOOK MBKillHook;
static MBHOOK MBCreateHook;
s32 MBSaveNewF;
HUPROCESS *MBMainProc;
OMOBJMAN *MBObjMan;

static Vec lightPos = { -500.0f, 500.0f, 2000.0f };
static Vec lightDir = { 0.5f, -0.5f, -2.0f };

static OMOVL MBOvlNext = -1;
s32 MBUnkParam0 = 20;
s32 MBUnkParam1 = 20;
s32 MBPlayerNum = 4;
s32 MBPlayerTurnNum = 2;
static GXColor lightColor = { 255, 255, 255, 255 };

static inline s32 GWPlayerOrderGet(s32 playerNo)
{
    return GwPlayer[playerNo].grp;
}

static inline s32 GWKoopaTimeCntGet(void)
{
    return GwSystem.koopaTimeCnt;
}

static inline void GWKoopaTimeCntSet(s32 cnt)
{
    GwSystem.koopaTimeCnt = cnt;
}

static inline s32 GWKoopaTimeEventNumGet(void)
{
    return GwSystem.koopaTimeEventNum;
}

static inline void GWKoopaTimeEventNumSet(s32 num)
{
    GwSystem.koopaTimeEventNum = num;
}

static inline void GWMgPackSet(s32 mgPack)
{
    GwSystem.mgPack = mgPack;
}

static void MBObjManDestroy(void);
static void MBMain(void);
static void MBMainDestroy(void);
static void PlayerReset(void);
static void MBCreate(void);
static void MBKill(void);
static void KoopaTimeEventExec(void);

void MBObjectSetup(s32 boardNo, MBHOOK createHook, MBHOOK killHook)
{
    s32 speed;
    s32 zeroInit = 0; // MATCH HACK
    s32 j;
    MBPlayerNum = 4;
    MBPlayerTurnNum = 4;
    if (GWTeamFGet()) {
        if (GwSystem.team) {
            MBPlayerNum = 8;
            MBPlayerTurnNum = 4;
        } else {
            MBPlayerNum = 4;
            MBPlayerTurnNum = 2;
        }
    } else if (GWPartyGet() == FALSE) {
        MBPlayerNum = 2;
        MBPlayerTurnNum = 2;
        GwSystem.team = FALSE;
    }
    omSysPauseEnable(FALSE);
    MBPauseDisableSet(TRUE);
    MBSaveNewF = !_CheckFlag(MB_FLAG_SAVE_INIT);
    MBBoardDataDirRead();
    MBCosTabInit();
    if (MBSaveNewF) {
        if (!_CheckFlag(MB_FLAG_TUTORIAL)) {
            GWMgInstDispSet(GwCommon.partyMgInstDispF);
            GWMgComDispSet(GwCommon.partyMgComDispF);
            GWMgPackSet(GwCommon.partyMgPack);
            speed = GwCommon.partyMessSpeed;
            GWMessSpeedSet(speed);
            GWSaveModeSet(GwCommon.partySaveMode);
        }
        if (GWTeamFGet()) {
            struct {
                s16 key;
                s16 idx;
            } order[8];
            GWPLAYERCONF conf[8];
            BOOL teamF;
            s32 i;

            for (i = 0; i < MBPlayerNum; i++) {
                teamF = FALSE;
                if (GWTeamFGet() != FALSE && MBPlayerTurnNum == 2) {
                    teamF = TRUE;
                }
                if (teamF) {
                    order[i].key = i | (GwPlayerConf[i].grp << 4);
                } else {
                    order[i].key = i & 3;
                }
                order[i].idx = i;
            }
            fn_80156604(order, MBPlayerNum);
            for (i = 0; i < MBPlayerNum; i++) {
                GwPlayerConf[order[i].idx].grp = i / 2;
            }
            {
                BOOL teamF2 = FALSE;
                if (GWTeamFGet() != FALSE && MBPlayerTurnNum == 2) {
                    teamF2 = TRUE;
                }
                if (teamF2) {
                    for (j = 0; j < MBPlayerNum; j++) {
                        conf[j] = GwPlayerConf[j];
                    }
                    for (j = 0; j < MBPlayerNum; j++) {
                        GwPlayerConf[j] = conf[order[j].idx];
                    }
                }
            }
        } else {
            s32 i;

            for (i = 0; i < MBPlayerNum; i++) {
                GwPlayerConf[i].grp = i & 3;
            }
        }
        _SetFlag(MB_FLAG_SAVE_INIT);
        _ClearFlag(MB_FLAG_BOARD_INIT);
        _ClearFlag(MB_FLAG_EVENT_MG);
        _ClearFlag(MB_FLAG_DUEL_EVENT_MG);
        _ClearFlag(MB_FLAG_DONKEY_EVENT_MG);
        _ClearFlag(MB_FLAG_KOOPA_EVENT_MG);
        _ClearFlag(MB_FLAG_KOOPA_MG_RETURN);
        _ClearFlag(MB_FLAG_MIC_EVENT_MG);
        GwSystem.turnNo = 1;
        GwSystem.turnParity = 0;
        GwSystem.koopaTimeCnt = 0;
        GwSystem.koopaTimeEventNum = 0;
        GwSystem.randSeed = MBRandMod(0x100000);
        GwSystem.unkD_0 = 0;
        MBStarFlagInit();
        MBStarNextNoSet(0);
        GwSystem.starTotal = 0;
        GwSystem.last5Effect = 0;
        _ClearFlag(0x20001);
        _ClearFlag(0x20003);
        _ClearFlag(0x20004);
        _ClearFlag(0x20000);
        _ClearFlag(0x20005);
        _ClearFlag(0x20002);
        _ClearFlag(0x20006);
        _ClearFlag(0x20008);
        _ClearFlag(0x20009);
        _ClearFlag(3);
        MBMgCallInit();
        fn_80185378();
        MBMasuCapsuleReset();
        fn_801F7D18();
        saveExecF = FALSE;
    }
    if (_CheckFlag(0x10023)) {
        MBMgCallInit();
        fn_80185378();
        _ClearFlag(0x10023);
        saveExecF = TRUE;
    }
    MBOvlNext = -1;
    _SetFlag(0x10022);
    _SetFlag(0x10013);
    _ClearFlag(MB_FLAG_CREATED);
    _ClearFlag(0x10016);
    _ClearFlag(MB_FLAG_PAUSE);
    _ClearFlag(0x1001A);
    _ClearFlag(0x1001C);
    _ClearFlag(0x1001D);
    _ClearFlag(MB_FLAG_RETURN_PREV_OVL);
    MBPausePadConfigEnableSet(TRUE);
    MBPauseMicEnableSet(TRUE);
    MBCreateHook = createHook;
    MBKillHook = killHook;
    LightSetHook = LightResetHook = NULL;
    KoopaTimeEventHook = NULL;
    MBKoopaTimeCameraSet(NULL, NULL, 0.0f);
    MBOpeningInit();
    MBTutorialInit();
    MBCapsuleObjectSetup();
    PreTurnHook = PostTurnHook = NULL;
    KoopaMgReturnHook = NULL;
    MBPauseWatchCreate();
    MBObjMan = omInitObjMan(64, 0x2002);
    HuPrcDestructorSet2((HUPROCESS *)MBObjMan, MBObjManDestroy);
    omSystemKeyCheckSetup(MBObjMan);
    MBMainProc = HuPrcChildCreate(MBMain, 0x2010, 0x8000, 0, (HUPROCESS *)MBObjMan);
    HuPrcDestructorSet2(MBMainProc, MBMainDestroy);
    GwSystem.boardNo = boardNo;
}

static void MBObjManDestroy(void)
{
    OMOVL currOvl;

    MBKill();
    if (MBOvlNext != -1) {
        omOvlCallEx(MBOvlNext, TRUE, 0, 0);
    } else if (_CheckFlag(MB_FLAG_TUTORIAL) && MBTutorialModeGet()) {
        currOvl = omCurrentOvlGet();
        omOvlGotoEx(currOvl, TRUE, 0, 0);
    } else {
        MBBoardARDirClose();
        _ClearFlag(MB_FLAG_SAVE_INIT);
        if (_CheckFlag(MB_FLAG_RETURN_PREV_OVL)) {
            omOvlReturnEx(1, TRUE);
        } else if (GWPartyGet() == FALSE) {
            omOvlGotoEx(0x68, TRUE, 1, 0);
        } else if (!_CheckFlag(MB_FLAG_TUTORIAL)) {
            omOvlGotoEx(1, TRUE, 0, 0);
        } else {
            omOvlReturnEx(1, TRUE);
        }
    }
}

static void MBMain(void)
{
    s32 i;
    s32 interruptF = FALSE;
    s32 starNo;
    s32 mgOk;

    MBWipeWait();
    if (GwSystem.turnNo > GwSystem.turnMax && !_CheckFlag(MB_FLAG_TUTORIAL)) {
        MBEventMgClear();
        GWPartyGet() == FALSE;
        MBPauseWatchStop();
        HuPrcSleep(-1);
    }
    MBCreate();
    if (!_CheckFlag(MB_FLAG_BOARD_INIT)) {
        if (_CheckFlag(0x20001) && !_CheckFlag(MB_FLAG_TUTORIAL)) {
            starNo = MBStarNoRandGet();
            if (starNo >= 0) {
                MBStarNoSet(starNo);
            }
        } else {
            GwSystem.turnPlayerNo = 0;
            if (!_CheckFlag(MB_FLAG_TUTORIAL)) {
                MBOpeningEvent();
            } else {
                _ClearFlag(0x10022);
                MBTutorialCall(0);
            }
        }
        if (!GWTeamFGet()) {
            for (i = 0; i < MBPlayerNum; i++) {
                MBPlayerCoinSet(i, 10);
            }
        } else {
            for (i = 0; i < MBPlayerTurnNum; i++) {
                MBPlayerGrpCoinSet(i, 10);
            }
        }
        GwSystem.turnPlayerNo = 0;
        _SetFlag(MB_FLAG_BOARD_INIT);
    }
    if (MBEventMgCheck()) {
        if (_CheckFlag(MB_FLAG_EVENT_MG)) {
            _ClearFlag(MB_FLAG_EVENT_MG);
        } else if (_CheckFlag(MB_FLAG_DUEL_EVENT_MG)) {
            MBMasuDuelReturnEvent(GwSystem.turnPlayerNo);
            _ClearFlag(MB_FLAG_DUEL_EVENT_MG);
            interruptF = TRUE;
        } else if (_CheckFlag(MB_FLAG_DONKEY_EVENT_MG)) {
            MBMasuDonkeyReturnEvent(GwSystem.turnPlayerNo);
            _ClearFlag(MB_FLAG_DONKEY_EVENT_MG);
            interruptF = TRUE;
        } else if (_CheckFlag(MB_FLAG_KOOPA_EVENT_MG)) {
            MBMasuKoopaReturnEvent(GwSystem.turnPlayerNo);
            _ClearFlag(MB_FLAG_KOOPA_EVENT_MG);
            interruptF = TRUE;
        } else if (_CheckFlag(MB_FLAG_MIC_EVENT_MG)) {
            MBMasuMicReturnEvent(GwSystem.turnPlayerNo);
            _ClearFlag(MB_FLAG_MIC_EVENT_MG);
            interruptF = TRUE;
        } else if (_CheckFlag(MB_FLAG_KOOPA_MG_RETURN)) {
            _ClearFlag(MB_FLAG_KOOPA_MG_RETURN);
            if (KoopaMgReturnHook != NULL) {
                KoopaMgReturnHook();
            }
            interruptF = TRUE;
        }
    }
    if (interruptF) {
        PlayerReset();
    }
    while (1) {
        if (PreTurnHook && !interruptF) {
            PreTurnHook();
        }
        if (GWPlayerOrderGet(GwSystem.turnPlayerNo) == 0 && !_CheckFlag(MB_FLAG_TUTORIAL) && !interruptF) {
            MBPauseDisableSet(TRUE);
            if (!_CheckFlag(0x20005) && GWPartyGet() != FALSE && GwSystem.turnMax - GwSystem.turnNo >= 4) {
                if (GWKoopaTimeCntGet() > 0) {
                    if (GWKoopaTimeCntGet() < 5) {
                        MBKoopaTimeEvent(FALSE, GWKoopaTimeCntGet() - 1, GWKoopaTimeCntGet());
                    } else {
                        MBKoopaTimeEvent(TRUE, GWKoopaTimeCntGet() - 1, GWKoopaTimeCntGet());
                        KoopaTimeEventExec();
                        GWKoopaTimeEventNumSet(GWKoopaTimeEventNumGet() + 1);
                        GWKoopaTimeCntSet(0);
                    }
                }
                GWKoopaTimeCntSet(GWKoopaTimeCntGet() + 1);
            }
            if (GwSystem.turnMax - GwSystem.turnNo < 4 && !_CheckFlag(3) && GWPartyGet() != FALSE) {
                MBLast5Event();
                _SetFlag(3);
                PlayerReset();
            }
            MBPauseDisableSet(FALSE);
            if (GwSystem.turnMax - GwSystem.turnNo < 5) {
                MBTelopTurnCreate();
            }
        }
        _ClearFlag(0x10022);
        if (_CheckFlag(MB_FLAG_TUTORIAL)) {
            MBTutorialCall(2);
            if (MBTutorialExitReqGet()) {
                HuPrcSleep(-1);
            }
        }
        MBStatusDispForceSetAll(TRUE);
        if (!_CheckFlag(MB_FLAG_TUTORIAL)) {
            MBTurnExec(interruptF);
        } else {
            MBTutorialTurnExec(interruptF);
        }
        if (PostTurnHook) {
            PostTurnHook();
        }
        GwSystem.turnNo++;
        GwSystem.turnPlayerNo = 0;
        if (_CheckFlag(MB_FLAG_TUTORIAL)) {
            MBTutorialCall(3);
            MBStatusColorAllSet(0);
            GwSystem.turnParity = GwSystem.turnParity + 1;
            MBPlayerOrderReset();
            continue;
        }
        if (_CheckFlag(0x20000) && !_CheckFlag(0x20009)) {
            interruptF = FALSE;
            MBStatusColorAllSet(0);
            GwSystem.turnParity = GwSystem.turnParity + 1;
            MBPlayerOrderReset();
            if (GwSystem.turnNo > GwSystem.turnMax) {
                GWPartyGet() == FALSE;
                MBPauseWatchStop();
                HuPrcSleep(-1);
            }
            continue;
        }
        if (GWPartyGet() != FALSE) {
            GwSystem.turnPlayerNo = -1;
            mgOk = MBMgCall();
        } else {
            mgOk = TRUE;
        }
        MBStatusColorAllSet(0);
        GwSystem.turnParity = GwSystem.turnParity + 1;
        MBPlayerOrderReset();
        if (!mgOk) {
            HuPrcSleep(-1);
        } else {
            GwSystem.turnPlayerNo = 0;
            if (GwSystem.turnNo > GwSystem.turnMax) {
                GWPartyGet() == FALSE;
                MBPauseWatchStop();
                HuPrcSleep(-1);
            }
        }
        interruptF = FALSE;
    }
}

static void MBMainDestroy(void)
{
    MBMainProc = NULL;
}

static void PlayerReset(void)
{
    s32 i;

    if (MBWipeSpecialStatGet()) {
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerMotionBackupSet(i, TRUE, 0x40000001);
            MBPlayerCommonMotionClose(i);
        }
    } else {
        for (i = 0; i < MBPlayerNum; i++) {
            if (MBPlayerMotionBackupGet(i) != 1) {
                MBPlayerMotIdleSet(i);
            }
        }
        for (i = 0; i < MBPlayerNum; i++) {
            while (MBMotionShiftIDGet(MBPlayerModelGet(i)) >= 0) {
                HuPrcVSleep();
            }
        }
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerCommonMotionClose(i);
        }
    }
}

void MBOvlCall(OMOVL ovl)
{
    MBOvlNext = ovl;
    MBPauseWatchStop();
}

BOOL MBEventMgCheck(void)
{
    if (_CheckFlag(MB_FLAG_EVENT_MG) || _CheckFlag(MB_FLAG_DUEL_EVENT_MG) || _CheckFlag(MB_FLAG_KOOPA_EVENT_MG)
        || _CheckFlag(MB_FLAG_MIC_EVENT_MG) || _CheckFlag(MB_FLAG_KOOPA_MG_RETURN)
        || _CheckFlag(MB_FLAG_DONKEY_EVENT_MG)) {
        return TRUE;
    }
    return FALSE;
}

void MBEventMgClear(void)
{
    _ClearFlag(MB_FLAG_EVENT_MG);
    _ClearFlag(MB_FLAG_DUEL_EVENT_MG);
    _ClearFlag(MB_FLAG_KOOPA_EVENT_MG);
    _ClearFlag(MB_FLAG_MIC_EVENT_MG);
    _ClearFlag(MB_FLAG_KOOPA_MG_RETURN);
    _ClearFlag(MB_FLAG_DONKEY_EVENT_MG);
}

static void MBCreate(void)
{
    if (SLSaveFlagGet() == FALSE) {
        GwSystem.saveMode = 1;
    }
    if (GWMgInstDispGet()) {
        _SetFlag(5);
    } else {
        _ClearFlag(5);
    }
    if (!MBEventMgCheck()) {
        _ClearFlag(MB_FLAG_EVENT_MG);
        _ClearFlag(MB_FLAG_DUEL_EVENT_MG);
        _ClearFlag(MB_FLAG_KOOPA_EVENT_MG);
        _ClearFlag(MB_FLAG_DONKEY_EVENT_MG);
        _ClearFlag(MB_FLAG_KOOPA_MG_RETURN);
        _ClearFlag(MB_FLAG_MIC_EVENT_MG);
    }
    if (MBEventMgCheck()) {
        MBMgCallDataClose();
    }
    HuSprExecLayerCameraSet(0x20, 2, 7);
    HuSprExecLayerCameraSet(0x30, 4, 5);
    HuSprExecLayerCameraSet(0x40, 4, 3);
    MBCameraCreate();
    MBAudInit();
    MBModelInit();
    MBPauseInit();
    MBWinInit();
    MBEffectInit();
    MBEffectOldInit();
    MBWipeSpecialInit();
    MBGateInit();
    MBCapsuleInit();
    MBCoinInit();
    MBBranchInit();
    MBStarInit();
    MBPlayerEarlyTurnHookSet(NULL);
    MBPlayerLateTurnHookSet(NULL);
    MBCreateHook();
    MBRedKoopaTypeChange();
    MBPlayerInit(!MBEventMgCheck());
    MBStatusInit();
    MBSaiInit();
    MBLightSet();
    CharModelDataClose(-1);
    MBTauntInit();
    Hu3DReflectNoSet(0);
    if (GWPartyGet() == FALSE) {
        MBSingleCreate();
    }
    if (_CheckFlag(MB_FLAG_TUTORIAL)) {
        MBTutorialCreate();
    }
    _SetFlag(MB_FLAG_CREATED);
}

static void MBKill(void)
{
    HuMemHeapDump(HuMemHeapPtrGet(HEAP_DVD), -1);
    if (!_CheckFlag(MB_FLAG_CREATED)) {
        MBDataClose();
        MBCosTabClose();
    } else {
        if (GWPartyGet() == FALSE) {
            MBSingleKill();
        }
        MBTauntClose();
        MBAudClose();
        HuAudAllStop();
        MBSaiClose();
        MBStatusClose();
        MBMasuClose();
        MBStarClose();
        MBGateClose();
        fn_8019E9A0();
        MBScrollClose();
        MBPlayerClose();
        if (MBKillHook) {
            MBKillHook();
        }
        MBCoinClose();
        MBEffectOldClose();
        MBEffectClose();
        MBModelClose();
        MBWinClose();
        MBDataClose();
        MBCreateHook = MBKillHook = NULL;
        PreTurnHook = NULL;
        PostTurnHook = NULL;
        _SetFlag(0x10022);
        _SetFlag(0x10013);
        _SetFlag(0x10016);
        MBCosTabClose();
    }
}

void MBDataClose(void)
{
    HuDataDirCloseAll();
}

void MBLightHookSet(MBHOOK lightSetHook, MBHOOK lightResetHook)
{
    LightSetHook = lightSetHook;
    LightResetHook = lightResetHook;
}

void MBLightSet(void)
{
    s32 lightId;

    Hu3DBGColorSet(0, 0, 0);
    if (LightSetHook) {
        LightSetHook();
    }
    lightId = Hu3DGLightCreateV(&lightPos, &lightDir, &lightColor);
    Hu3DGLightStaticSet(lightId, FALSE);
    Hu3DGLightInfinitytSet(lightId);
}

void MBLightReset(void)
{
    if (LightResetHook) {
        LightResetHook();
    }
    Hu3DBGColorSet(0, 0, 0);
    Hu3DFogClear();
    Hu3DReflectNoSet(0);
}

void MBPauseFlagSet(void)
{
    _SetFlag(MB_FLAG_PAUSE);
}

void MBPauseFlagReset(void)
{
    _ClearFlag(MB_FLAG_PAUSE);
}

BOOL MBPauseFlagCheck(void)
{
    BOOL ret;

    if (_CheckFlag(MB_FLAG_PAUSE)) {
        ret = TRUE;
    } else {
        ret = FALSE;
    }
    return ret;
}

s32 MBDataDirReadAsync(s32 dataNum)
{
    return HuDataDirReadAsync(dataNum);
}

void MBDataAsyncWait(s32 statId)
{
    if (statId == -1) {
        return;
    }
    while (HuDataGetAsyncStat(statId) == 0) {
        HuPrcVSleep();
    }
}

void *MBDataRead(s32 dataNum, s32 heap)
{
    BOOL inAram = FALSE;
    BOOL inMem = FALSE;

    dataNum = MBBoardDataNumGet(dataNum);
    if ((void *)HuARDirCheck(dataNum) != NULL) {
        inAram = TRUE;
    }
    if (HuDataReadChk(dataNum) >= 0) {
        inMem = TRUE;
    }
    if (inAram && !inMem) {
        return HuAR_ARAMtoMRAMFileRead(dataNum, 0x10000000, heap);
    } else if (heap == 2) {
        return HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    } else {
        return HuDataReadNum(dataNum, 0x10000000);
    }
}

void MBPreTurnHookSet(MBHOOK hook)
{
    PreTurnHook = hook;
}

void MBPostTurnHookSet(MBHOOK hook)
{
    PostTurnHook = hook;
}

void MBKoopaMgReturnHookSet(MBHOOK hook)
{
    KoopaMgReturnHook = hook;
}

void fn_80152E4C(s32 value)
{
    MBUnkParam0 = value;
}

void fn_80152E54(s32 value)
{
    MBUnkParam1 = value;
}

s32 fn_80152E5C(void)
{
    return MBUnkParam0;
}

s32 fn_80152E64(void)
{
    return MBUnkParam1;
}

void MBKoopaTimeEventHookSet(void *table)
{
    KoopaTimeEventHook = table;
}

/* Picks an index of list weighted by KOOPA_TIME_EVENT.weight from GwSystem.randSeed, or -1 if empty. */
static inline s32 KoopaTimeEventPick(KOOPA_TIME_EVENT *list)
{
    KOOPA_TIME_EVENT *ev;
    s32 total;
    s32 idx;
    s32 pick;
    float rand;

    ev = list;
    total = 0;
    for (; ev->func; ev++) {
        if (ev->weight > 0) {
            total += ev->weight;
        }
    }
    if (total <= 0) {
        return -1;
    }
    rand = (1.0f / 0x100000) * GwSystem.randSeed;
    pick = rand * total;
    if (pick >= total) {
        pick = total - 1;
    }
    ev = list;
    total = 0;
    idx = 0;
    for (; ev->func; idx++, ev++) {
        if (ev->weight > 0) {
            total += ev->weight;
            if (pick < total) {
                break;
            }
        }
    }
    return idx;
}

static void KoopaTimeEventExec(void)
{
    KOOPA_TIME_EVENT list[11];
    KOOPA_TIME_EVENT *ev;
    s32 num;
    s32 first;
    s32 i;
    s32 next;

    MBAudFXPlay(0x435);
    num = 0;
    if (KoopaTimeEventHook != NULL) {
        for (ev = KoopaTimeEventHook; ev->func; ev++) {
            if (ev->weight > 0) {
                list[num].func = ev->func;
                list[num].weight = ev->weight;
                num++;
            }
        }
    }
    if (MBCapsuleSnapShotEnableGet()) {
        list[num].func = MBCapsuleSnapShotEvent;
        list[num].weight = 100;
        num++;
    }
    if (MBShopKoopaCheck()) {
        list[num].func = MBShopKoopaTimeEvent;
        list[num].weight = 100;
        num++;
    }
    list[num].func = NULL;
    list[num].weight = 0;
    first = KoopaTimeEventPick(list);
    if (first >= 0) {
        MBPlayerPosFixSnapSetAll(TRUE);
        ev = &list[first];
        ev->func(0);
        PlayerReset();
    }
    for (i = 0; i < 10; i++) {
        GwSystem.randSeed = MBRandMod(0x100000);
        next = KoopaTimeEventPick(list);
        OSReport("nextEvent = %d\n", next);
        if (next != first) {
            break;
        }
    }
}

void MBSaveInit(s32 boardNo)
{
    s32 i;
    s32 j;
    s32 handicap;

    GwSystem.boardNo = boardNo;
    _ClearFlag(MB_FLAG_SAVE_INIT);
    _ClearFlag(MB_FLAG_PRACTICE);
    GwSystem.mgNo = 0;
    GwSystem.mgPlayers = 0;
    GwSystem.unk18 = 0;
    memset(&GwSystem.boardWork, 0, sizeof(GwSystem.boardWork));
    GwSystem.turnNo = 1;
    for (i = 0; i < 8; i++) {
        GwPlayer[i].coin = 0;
        if (_CheckFlag(MB_FLAG_TUTORIAL)) {
            GwPlayer[i].star = 0;
            GwSystem.tagF = FALSE;
        } else {
            handicap = GwPlayer[i].handicap;
            GwPlayer[i].star = handicap;
        }
        MBMasuPrizeReset(i);
        GwPlayer[i].coinTotalMg = 0;
        GwPlayer[i].coinTotal = 0;
        GwPlayer[i].coinMax = 0;
        GwPlayer[i].starMax = 0;
        GwPlayer[i].coinBattle = 0;
        GwPlayer[i].mgCoin = 0;
        GwPlayer[i].mgCoinBonus = 0;
        GwPlayer[i].capsuleUseNum = 0;
        GwPlayer[i].walkTotal = 0;
        GwPlayer[i].unk3E = 0;
        for (j = 0; j < 6; j++) {
            GwPlayer[i].capsule[j] = -1;
        }
    }
}

void MBStoryConfigSet(void)
{
    MBSingleConfigSet();
}

void MBPartyConfigSet(BOOL teamF, BOOL bonusStarF, s32 mgPack, s32 turnMax, s32 handicap0, s32 handicap1,
    s32 handicap2, s32 handicap3)
{
    GwSystem.partyF = TRUE;
    GwSystem.tagF = teamF;
    GwSystem.unk1 = 0;
    GwSystem.bonusStarF = bonusStarF;
    GwSystem.mgPack = mgPack;
    GwSystem.turnMax = turnMax;
    GwPlayer[0].handicap = handicap0;
    GwPlayer[1].handicap = handicap1;
    GwPlayer[2].handicap = handicap2;
    GwPlayer[3].handicap = handicap3;
    _ClearFlag(MB_FLAG_TUTORIAL);
    _SetFlag(5);
    _SetFlag(0x1000E);
    _ClearFlag(0x10011);
    _ClearFlag(0x30002);
}

void fn_801536E0(void)
{
}

void fn_801536E4(void)
{
}
