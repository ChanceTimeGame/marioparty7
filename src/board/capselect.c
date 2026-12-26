/* Board capsule selection menu, capsule pickup events and capsule space objects. */
#include "dolphin.h"
#define MATH_CPLUSPLUS_INLINE
#include "math.h"
#include "string.h"

#include "humath.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/flag.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/wipe.h"

/* Board engine functions defined in other units (no MP7 board headers yet). */
extern OMOBJMAN *MBObjMan;
extern HUPROCESS *MBMainProc;
extern s32 MBPlayerNum;

s16 MBModelCreate(s32 dataNum, void *motTbl, s32 hookF);
void MBModelDispSet(s16 model, s32 disp);
void MBModelAttrSet(s16 model, u32 attr);
void MBModelLayerSet(s16 model, s16 layer);
void MBModelCameraSet(s16 model, u16 camera);
void MBModelPosGet(s16 model, Vec *pos);
void MBModelPosSet(s16 model, float x, float y, float z);
void MBModelPosSetV(s16 model, Vec *pos);
void MBModelScaleSet(s16 model, float x, float y, float z);
void MBModelScaleGet(s16 model, Vec *scale);
void MBMotionSpeedSet(s16 model, float speed);
void MBMotionTimeSet(s16 model, float time);
s32 MBMotionShiftIDGet(s16 model);
s32 MBCapsuleMdlCreate(s32 capsule, s32 flag);
void MBCapsuleMdlKill(s32 model);
s32 MBCapsuleUseMesGet(s32 capsule);
s16 MBCapsuleUseModeGet(s16 capsule);
s32 MBCapsuleUse(s32 player, s32 capsule);
s32 MBCapsuleNextGet(s32 player);
void MBCapsuleNumInc(s32 capsule, s32 flag);
void MBCapsulePlayerTake(s32 player, s32 capsule);
s32 MBCapsuleSelectComGet(s32 player, s32 *capsule, s32 num);
s32 MBCapsuleRemoveComGet(s32 player, s32 *capsule, s32 num);
s32 MBCapsuleDescWinCreate(s32 capsule);
void MBCapsuleExplodeEffKill(OMOBJ *obj);
OMOBJ *MBCapsuleExplodeEffCreate(void);
void MBCapsuleDustExplodeAdd(OMOBJ *obj, Vec *pos);
s32 MBCapsuleExplodeEffAnimGet(OMOBJ *obj);
s32 MBPlayerCapsuleNumGet(s32 player);
s32 MBPlayerCapsuleMaxGet(void);
s8 MBPlayerCapsuleGet(s32 player, s32 index);
int MBPlayerCapsuleAdd(s32 player, s32 capsule);
void MBPlayerCapsuleRemove(s32 player, s32 index);
void MBPlayerPosGet(s32 player, Vec *pos);
BOOL MBPlayerBlackoutGet(void);
void MBPlayerBlackoutSet(BOOL set);
void MBPlayerRotateStart(s32 player, s16 mode, s16 time);
BOOL MBPlayerRotateCheck(s32 player);
void MBPlayerMotionShiftSet(s32 player, s32 motion, float start, float time, u32 attr);
BOOL MBPlayerMotionEndCheck(s32 player);
s16 MBPlayerModelGet(s32 player);
void MBPlayerWinLoseVoicePlay(s32 player, s32 type, s32 seId);
void MBStatusDispSetAll(BOOL disp);
BOOL MBStatusOffCheckAll(void);
void MBStatusDispFocusSet(s32 grp, BOOL focus);
void MBCameraViewWarp(s32 player, s16 view);
void MBCameraViewSet(s32 player, s16 view);
void MBCameraMotionWait(void);
void MBWipeWait(void);
void MBScrollExec(s32 player, BOOL flag);
s32 MBWinCreate(s32 type, s32 messNo, s32 speaker);
s32 MBWinCreateChoice(s32 type, s32 messNo, s32 speaker, s32 choice);
s32 MBWinCreateHelp(s32 messNo);
void MBWinKill(s16 id);
void MBWinWait(s16 id);
void MBWinPosGet(s16 id, HuVec2f *pos);
void MBWinPosSet(s16 id, s32 x, s32 y);
void MBWinAttrSet(s16 id, u32 attr);
void MBWinPadTrigInsertMesSet(s16 id, s32 padType, s32 index);
void MBTopWinInsertMesSet(s32 messNo, s32 index);
s32 MBTopWinChoiceGet(void);
s32 MBPadStkTypeGet(s32 player);
u16 MBPadBtnDown(s32 pad);
BOOL MBPauseProcCheck(void);
BOOL MBKillCheck(void);
int MBAudFXPlay(s16 seId);
s32 MBTutorialCall(s32 no);
void MBMasuPosGet(s16 masuId, Vec *pos);
s32 MBMasuTypeGet(s16 masuId);
s32 MBMasuRawNumGet(void);
void MBComChoiceLeftSet(void);

#define M_PI 3.141592653589793

typedef struct CapsuleSelWork_s {
    /* 0x00 */ s32 capsuleNum; /* choices shown in the ring */
    /* 0x04 */ s32 selectNo; /* highlighted choice */
    /* 0x08 */ s32 comSelectNo; /* CPU target choice, -1 cancel, -2 undecided */
    /* 0x0C */ s32 playerNo;
    /* 0x10 */ s32 descWinIndex; /* 0 or 1, which description window is current */
    /* 0x14 */ s16 winId[3]; /* help window, then two description windows */
    /* 0x1A */ s16 mdlId[6]; /* capsule model per choice */
    /* 0x26 */ s16 unk26[2];
    /* 0x2A */ s16 pulseAngle;
    /* 0x2C */ s16 comDelay; /* frames until the CPU presses a button */
    /* 0x2E */ s16 comTimeout; /* frames before a tutorial forces the CPU press */
    /* 0x30 */ float scale[6]; /* base scale per choice */
    /* 0x48 */ s32 extraCapsule; /* extra capsule appended to the list, -1 if none */
    /* 0x4C */ s32 removeF; /* TRUE when picking a capsule to discard */
} CAPSULESELWORK;

typedef struct CapsuleEscapeWork_s {
    /* 0x00 */ s32 playerNo;
    /* 0x04 */ s32 keepMdlId; /* chosen model that stays with the player */
    /* 0x08 */ s32 num;
    /* 0x0C */ s16 mdlId[6];
    /* 0x18 */ float angle[6]; /* ring angle of each model */
    /* 0x30 */ Vec center[6]; /* ring center (same for all) */
} CAPSULEESCAPEWORK;

typedef struct CapsuleMasuWork_s {
    /* 0x00 */ s32 objNo;
    /* 0x04 */ s32 masuId;
    /* 0x08 */ s32 mdlId;
    /* 0x0C */ s32 angle;
    /* 0x10 */ s32 playerNo;
    /* 0x14 */ s32 hideF;
    /* 0x18 */ float scale;
    /* 0x1C */ Vec pos;
} CAPSULEMASUWORK;

static HUPROCESS *CapsuleEscapeProc[8] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
static s32 CapsuleSelResultMdlId[8];
static s32 CapsuleSelResultValue[8];
static s32 CapsuleSelType[8];
static OMOBJ *CapsuleMasuObj[16];
static s8 CapsuleSelValue[8];
static s32 CapsuleSelMdlId;
static s32 CapsuleMasuDispF;
static s32 CapsuleSelStoryF;

static void CapsuleSelectEvent(CAPSULESELWORK *work);
static s32 CapsuleSelResultUpdate(CAPSULESELWORK *work);
static u16 CapsuleSelBtnGet(CAPSULESELWORK *work);
static void CapsuleEscapeCreate(s32 playerNo, s32 keepMdlId, CAPSULESELWORK *work, Vec *center, float *angle);
static void CapsuleEscapeUpdate(void);
static void CapsuleEscapeKill(void);
void MBCapsuleSelResultSet(s32 playerNo, s32 mdlId, s32 value);
void MBCapsuleSelResultGet(s32 playerNo, s32 *mdlId, s32 *value);
BOOL MBCapsuleEscapeCheck(s32 playerNo);
static void CapsuleSelStoryFSet(s32 storyF);
static void CapsuleSelTypeSet(s32 playerNo, s32 type);
static s32 CapsuleSelTypeGet(s32 playerNo, s32 index);
static s32 CapsuleSelNumGet(s32 playerNo);
static s32 CapsuleSelComResultGet(s32 playerNo, s32 removeF);
static s32 CapsuleHelpWinCreate(s32 playerNo, s32 capsule, s32 num, s32 removeF);
static void CapsuleMasuObjUpdate(OMOBJ *obj);
void MBCapsuleMasuObjCreateAll(void);
void MBCapsuleMasuObjCreate(s32 masuId);
float MBCapsuleSelectSizeSet(Vec *center, float angle, s16 mdlId, float weight, float baseScale);

/* Opens the capsule menu for the turn player and returns the chosen action. */
s32 MBCapsuleSelect(void)
{
    CAPSULESELWORK *work;
    CAPSULESELWORK *allocatedWork;
    s32 playerNo = GwSystem.turnPlayerNo;
    s32 mdlId;
    s32 value;

    MBCapsuleSelResultSet(playerNo, -1, -1);
    CapsuleSelMdlId = -1;
    MBStatusDispSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    for (;;) {
        while (!MBCapsuleEscapeCheck(playerNo)) {
            HuPrcVSleep();
        }
        allocatedWork = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULESELWORK), 0x10000000);
        work = allocatedWork;
        memset(work, 0, sizeof(CAPSULESELWORK));
        work->playerNo = playerNo;
        work->removeF = FALSE;
        work->extraCapsule = -1;
        CapsuleSelStoryFSet(FALSE);
        CapsuleSelTypeSet(playerNo, -1);
        CapsuleSelValue[playerNo] = -9;
        CapsuleSelectEvent(work);
        HuMemDirectFree(work);
        if (CapsuleSelValue[playerNo] >= 0) {
            if (MBCapsuleUse(playerNo, CapsuleSelValue[playerNo])) {
                CapsuleSelValue[playerNo] = -7;
                if (_CheckFlag(0x1001D)) {
                    return CapsuleSelValue[playerNo];
                }
                if (MBPlayerBlackoutGet()) {
                    MBCameraViewWarp(playerNo, 0);
                    MBCameraMotionWait();
                    WipeCreate(1, 0, 60);
                    MBWipeWait();
                    MBPlayerBlackoutSet(FALSE);
                }
                break;
            }
        } else {
            switch (CapsuleSelValue[playerNo]) {
            case -3:
                MBScrollExec(playerNo, FALSE);
                break;
            case -4:
                MBScrollExec(playerNo, TRUE);
                break;
            default:
                goto cleanup;
            }
        }
        HuPrcVSleep();
    }
cleanup:
    while (!MBCapsuleEscapeCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBCapsuleSelResultGet(playerNo, &mdlId, &value);
    if (mdlId != -1 && value != -1) {
        MBCapsuleMdlKill(mdlId);
    }
    return CapsuleSelValue[playerNo];
}

/* Asks the turn player to discard a capsule (capsule is the extra one on offer). */
s32 MBCapsuleRemove(s32 capsule, BOOL repeatF)
{
    CAPSULESELWORK *work;
    s32 winId;
    Vec pos;
    Vec dustPos;
    CAPSULESELWORK *allocatedWork;
    s32 playerNo = GwSystem.turnPlayerNo;
    s32 mdlId;
    s32 value;
    OMOBJ *effObj;
    Vec *dustPosPtr;

    MBCapsuleSelResultSet(playerNo, -1, -1);
    CapsuleSelMdlId = -1;
    do {
retry:
        while (!MBCapsuleEscapeCheck(playerNo)) {
            HuPrcVSleep();
        }
        allocatedWork = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULESELWORK), 0x10000000);
        work = allocatedWork;
        memset(work, 0, sizeof(CAPSULESELWORK));
        work->playerNo = playerNo;
        work->removeF = TRUE;
        work->extraCapsule = capsule;
        CapsuleSelStoryFSet(FALSE);
        CapsuleSelTypeSet(playerNo, work->extraCapsule);
        CapsuleSelValue[playerNo] = -9;
        CapsuleSelectEvent(work);
        HuMemDirectFree(work);
        while (!MBCapsuleEscapeCheck(playerNo)) {
            HuPrcVSleep();
        }
        if (CapsuleSelValue[playerNo] >= 0) {
            winId = MBWinCreateChoice(1, 0x1B003B, -1, 0);
            MBTopWinInsertMesSet(MBCapsuleUseMesGet(CapsuleSelValue[playerNo]), 0);
            if (GwPlayer[playerNo].comF) {
                MBComChoiceLeftSet();
            }
            MBWinWait(winId);
            if (MBTopWinChoiceGet() == 1 || MBTopWinChoiceGet() == -1) {
                if (repeatF) {
                    CapsuleSelValue[playerNo] = -9;
                } else {
                    CapsuleSelValue[playerNo] = -1;
                }
            } else {
                MBCapsuleSelResultGet(playerNo, &mdlId, &value);
                MBModelPosGet(mdlId, &pos);
                MBAudFXPlay(0x342);
                effObj = MBCapsuleExplodeEffCreate();
                dustPos = pos;
                dustPosPtr = &dustPos;
                MBCapsuleDustExplodeAdd(effObj, dustPosPtr);
                MBModelDispSet(mdlId, FALSE);
                while (MBCapsuleExplodeEffAnimGet(effObj) > 0) {
                    HuPrcVSleep();
                }
                MBCapsuleExplodeEffKill(effObj);
                omVibrate(playerNo, 20, 4, 4);
            }
        } else {
            switch (CapsuleSelValue[playerNo]) {
            case -3:
                MBScrollExec(playerNo, FALSE);
                goto retry;
            case -4:
                MBScrollExec(playerNo, TRUE);
                goto retry;
            default:
                goto cleanup;
            }
        }
    } while (CapsuleSelValue[playerNo] == -9 && repeatF);

cleanup:
    MBCapsuleSelResultGet(playerNo, &mdlId, &value);
    if (mdlId != -1 && value != -1) {
        MBCapsuleMdlKill(mdlId);
    }
    return CapsuleSelValue[playerNo];
}

static inline s32 CapsuleSelGrpGet(s32 playerNo)
{
    return GwPlayer[playerNo].grp;
}

/* Shows the capsule ring and handles input until a choice is made. */
static void CapsuleSelectEvent(CAPSULESELWORK *work)
{
    Vec playerPos;
    Vec center;
    Vec capPos[6];
    Vec end[6];
    HuVec2f winPos;
    HuVec2f winPos2;
    float angleTbl[6];
    float endAngle[6];
    float angleA;
    float angleB;
    float baseAngle;
    float angleStep;
    float weight;
    float scale;
    float radius;
    HuVec2f winCenter;
    s32 resultMdlId;
    s32 resultValue;
    s32 playerNo = work->playerNo;
    s32 oldSelect = 0;
    s32 capsule;
    s32 oldCapsule;
    s32 move;
    s32 i;
    s32 j;

    work->selectNo = oldSelect;
    capsule = CapsuleSelTypeGet(work->playerNo, work->selectNo);
    oldCapsule = capsule;
    angleStep = 0.0f;
    baseAngle = angleStep;
    for (i = 0; i < 3; i++) {
        work->winId[i] = -1;
    }
    MBPlayerPosGet(work->playerNo, &playerPos);
    playerPos.y += 100.0f;
    center.x = playerPos.x;
    center.y = 150.0f + playerPos.y;
    center.z = playerPos.z - 125.0f;
    work->capsuleNum = CapsuleSelNumGet(work->playerNo);
    for (i = 0; i < 6; i++) {
        work->mdlId[i] = -1;
    }
    MBCapsuleSelResultGet(playerNo, &resultMdlId, &resultValue);
    CapsuleSelMdlId = resultMdlId;
    if (work->extraCapsule != -1) {
        oldSelect = work->capsuleNum - 1;
        work->selectNo = oldSelect;
        baseAngle = work->selectNo * (360.0f / work->capsuleNum);
    }
    if (resultValue != -1) {
        oldSelect = resultValue;
        work->selectNo = oldSelect;
        baseAngle = work->selectNo * (360.0f / work->capsuleNum);
    }
    capsule = CapsuleSelTypeGet(work->playerNo, work->selectNo);
    oldCapsule = capsule;
    if (GwPlayer[work->playerNo].comF) {
        work->comSelectNo = CapsuleSelComResultGet(work->playerNo, work->removeF);
        if (work->removeF && work->comSelectNo < 0) {
            work->comSelectNo = (frand() & 0x7FFF) % MBPlayerCapsuleNumGet(work->playerNo);
        }
        if (!_CheckFlag(0x1000F)) {
            work->comDelay = 20;
        } else {
            work->comDelay = 20;
        }
        work->comTimeout = 300;
    } else {
        work->comSelectNo = -2;
    }
    if (!work->removeF) {
        MBStatusDispFocusSet(CapsuleSelGrpGet(work->playerNo), TRUE);
    }
    for (i = 0; i < work->capsuleNum; i++) {
        angleTbl[i] = 360.0f - (i * (360.0f / work->capsuleNum));
        endAngle[i] = baseAngle + angleTbl[i];
        end[i].x = center.x + (125.0 * sin((M_PI * (baseAngle + angleTbl[i])) / 180.0));
        end[i].y = 150.0f + center.y;
        end[i].z = center.z + (125.0 * cos((M_PI * (baseAngle + angleTbl[i])) / 180.0));
        capPos[i] = playerPos;
        if (resultMdlId != -1 && resultValue == i) {
            work->mdlId[i] = resultMdlId;
            MBModelLayerSet(work->mdlId[i], 4);
            MBModelAttrSet(work->mdlId[i], 0x40000001);
            MBModelPosGet(work->mdlId[i], &end[i]);
        } else {
            work->mdlId[i] = MBCapsuleMdlCreate(CapsuleSelTypeGet(work->playerNo, i), FALSE);
            MBModelLayerSet(work->mdlId[i], 4);
            MBModelCameraSet(work->mdlId[i], 2);
            MBModelAttrSet(work->mdlId[i], 0x40000001);
            MBMotionSpeedSet(work->mdlId[i], 0.0f);
        }
    }
    MBAudFXPlay(0x426);
    for (i = 0; i <= 18U; i++) {
        weight = i / 18.0f;
        for (j = 0; j < work->capsuleNum; j++) {
            if (work->mdlId[j] == resultMdlId && j == resultValue) {
                work->scale[j] = MBCapsuleSelectSizeSet(&center, endAngle[j], work->mdlId[j], 1.0f, 1.0f);
            } else if (j == work->selectNo) {
                work->scale[j] = MBCapsuleSelectSizeSet(&center, endAngle[j], work->mdlId[j], weight, 1.0f);
            } else {
                work->scale[j] = MBCapsuleSelectSizeSet(&center, endAngle[j], work->mdlId[j], weight, 0.75f);
            }
        }
        HuPrcVSleep();
    }
    work->winId[0] = CapsuleHelpWinCreate(work->playerNo, capsule, work->capsuleNum, work->removeF);
    work->winId[1] = MBCapsuleDescWinCreate(capsule);
    MBWinPosGet(work->winId[1], &winPos);
    work->descWinIndex = 1;
    winCenter.x = winPos.x;
    winCenter.y = 480.0f;
    radius = winCenter.y - winPos.y;
    MBMotionSpeedSet(work->mdlId[work->selectNo], 1.0f);
    for (;;) {
        if (GwPlayer[work->playerNo].comF && work->comSelectNo == -2) {
            work->comSelectNo = CapsuleSelComResultGet(work->playerNo, work->removeF);
            if (!_CheckFlag(0x1000F)) {
                work->comDelay = 20;
            } else {
                work->comDelay = 20;
            }
            work->comTimeout = 300;
        }
        move = CapsuleSelResultUpdate(work);
        if (CapsuleSelValue[playerNo] == -2
            || CapsuleSelValue[playerNo] == -1
            || CapsuleSelValue[playerNo] == -3
            || CapsuleSelValue[playerNo] == -4
            || CapsuleSelValue[playerNo] == -5
            || CapsuleSelValue[playerNo] == -7) {
            break;
        }
        if (CapsuleSelValue[playerNo] == -8) {
            CapsuleSelValue[playerNo] = CapsuleSelTypeGet(work->playerNo, work->selectNo);
            break;
        }
        capsule = CapsuleSelTypeGet(work->playerNo, work->selectNo);
        if (work->selectNo != oldSelect || capsule != oldCapsule) {
            if (work->winId[0] >= 0 && !work->removeF) {
                MBWinKill(work->winId[0]);
                work->winId[0] = CapsuleHelpWinCreate(work->playerNo, capsule, work->capsuleNum, work->removeF);
            }
            MBMotionTimeSet(work->mdlId[oldSelect], 0.0f);
            MBMotionSpeedSet(work->mdlId[oldSelect], 0.0f);
            scale = work->scale[oldSelect];
            MBModelScaleSet(work->mdlId[oldSelect], scale, scale, scale);
            work->winId[2] = MBCapsuleDescWinCreate(capsule);
            baseAngle = oldSelect * (360.0f / work->capsuleNum);
            if (move > 0) {
                angleStep = 360.0f / work->capsuleNum;
            } else {
                angleStep = -(360.0f / work->capsuleNum);
            }
            if (move > 0) {
                angleA = -90.0f;
                angleB = 270.0f;
            } else {
                angleA = 90.0f;
                angleB = 90.0f;
            }
            for (i = 0; i <= 12U; i++) {
                weight = i / 12.0f;
                for (j = 0; j < work->capsuleNum; j++) {
                    work->scale[j] = MBCapsuleSelectSizeSet(&center,
                        baseAngle + angleTbl[j] + (weight * angleStep),
                        work->mdlId[j], 1.0f, 1.0f);
                    endAngle[j] = baseAngle + angleTbl[j] + angleStep;
                    scale = work->scale[j];
                    if (j == work->selectNo) {
                        scale = (0.75f * scale) + (0.25f * (weight * scale));
                    } else if (j == oldSelect) {
                        scale -= 0.25f * (weight * scale);
                    } else {
                        scale = 0.75f * scale;
                    }
                    MBModelScaleSet(work->mdlId[j], scale, scale, scale);
                }
                winPos.x = winCenter.x + (radius * sin((M_PI * (180.0f + (angleA * weight))) / 180.0));
                winPos.y = winCenter.y + (radius * cos((M_PI * (180.0f + (angleA * weight))) / 180.0));
                winPos2.x = winCenter.x + (radius * sin((M_PI * (angleB + (angleA * weight))) / 180.0));
                winPos2.y = winCenter.y + (radius * cos((M_PI * (angleB + (angleA * weight))) / 180.0));
                MBWinPosSet(work->winId[1], winPos.x, winPos.y);
                MBWinPosSet(work->winId[2], winPos2.x, winPos2.y);
                HuPrcVSleep();
            }
            MBWinKill(work->winId[1]);
            work->winId[1] = work->winId[2];
            work->winId[2] = -1;
            MBMotionSpeedSet(work->mdlId[work->selectNo], 1.0f);
            work->pulseAngle = 0;
            oldSelect = work->selectNo;
        }
        oldCapsule = capsule;
        scale = work->scale[work->selectNo]
            * (1.0 + (0.2f * fabs(sin((M_PI * ((90.0f * work->pulseAngle) / 12.0f)) / 180.0))));
        MBModelScaleSet(work->mdlId[work->selectNo], scale, scale, scale);
        work->pulseAngle++;
        HuPrcVSleep();
    }
    if (CapsuleSelValue[playerNo] >= 0) {
        MBCapsuleSelResultSet(playerNo, work->mdlId[work->selectNo], work->selectNo);
        capPos[work->selectNo].x = playerPos.x;
        capPos[work->selectNo].y = 150.0f + playerPos.y;
        capPos[work->selectNo].z = playerPos.z;
    } else {
        MBCapsuleSelResultSet(playerNo, -1, -1);
    }
    MBCapsuleSelResultGet(playerNo, &resultMdlId, &resultValue);
    CapsuleSelMdlId = resultMdlId;
    CapsuleEscapeCreate(playerNo, resultMdlId, work, &center, endAngle);
    for (i = 0; i < 3; i++) {
        if (work->winId[i] >= 0) {
            MBWinKill(work->winId[i]);
            work->winId[i] = -1;
        }
    }
    if (_CheckFlag(0x1000F)) {
        MBTutorialCall(0x11);
    }
    if (!work->removeF && CapsuleSelValue[playerNo] != -3 && CapsuleSelValue[playerNo] != -4) {
        MBStatusDispFocusSet(CapsuleSelGrpGet(work->playerNo), FALSE);
    }
}

/* Places a capsule model on the selection ring; returns its base scale. */
float MBCapsuleSelectSizeSet(Vec *center, float angle, s16 mdlId, float weight, float baseScale)
{
    Vec pos;
    float sinW;
    float ang;
    float radius;
    float sign = 1.0f;

    if (weight < 0.0f) {
        sign = -1.0f;
        weight *= -1.0f;
    }
    sinW = sin((M_PI * (90.0f * weight)) / 180.0);
    ang = angle + ((180.0f * (1.0f - weight)) * sign);
    radius = 1.0 + (2.0 * cos((M_PI * (90.0f * weight)) / 180.0));
    pos.y = center->y + (3.0f * (100.0f * (1.0f - sinW)));
    pos.x = center->x + (radius * (125.0 * sin((M_PI * ang) / 180.0)));
    pos.z = center->z + (radius * (125.0 * cos((M_PI * ang) / 180.0)));
    sinW = baseScale;
    MBModelPosSetV(mdlId, &pos);
    MBModelScaleSet(mdlId, baseScale, baseScale, baseScale);
    return sinW;
}

/* Reads the pad (or CPU decision) and returns the pressed buttons. */
static u16 CapsuleSelBtnGet(CAPSULESELWORK *work)
{
    s32 decideF = FALSE;
    u16 btn;
    s16 padNo;

    if (!GwPlayer[work->playerNo].comF) {
        padNo = GwPlayer[work->playerNo].padNo;
        btn = MBPadBtnDown(work->playerNo);
    } else {
        btn = 0;
        if (work->comDelay <= 0) {
            if (!_CheckFlag(0x1000F)) {
                decideF = TRUE;
            } else if (--work->comTimeout <= 0 || (MBPadBtnDown(0) & 0x100)) {
                decideF = TRUE;
            }
            if (decideF) {
                if (work->comSelectNo == -1) {
                    btn |= 0x200;
                } else if (work->comSelectNo == work->selectNo) {
                    btn |= 0x100;
                } else if (work->selectNo < work->comSelectNo) {
                    btn |= 2;
                } else {
                    btn |= 1;
                }
                if (!_CheckFlag(0x1000F)) {
                    work->comDelay = 20;
                } else {
                    work->comDelay = 20;
                }
                work->comTimeout = 300;
            }
        } else {
            work->comDelay--;
        }
    }
    return btn;
}

/* Applies one frame of input to the menu; returns -1 (left), 1 (right) or 0. */
static s32 CapsuleSelResultUpdate(CAPSULESELWORK *work)
{
    s32 playerNo = work->playerNo;
    s32 move = 0;
    u16 btn;

    btn = CapsuleSelBtnGet(work);
    if (MBPauseProcCheck()) {
        btn = 0;
        return move;
    }
    if ((btn & 1) && work->capsuleNum > 1) {
        MBAudFXPlay(0x25);
        if (--work->selectNo < 0) {
            work->selectNo = work->capsuleNum - 1;
        }
        move = -1;
    }
    if ((btn & 2) && work->capsuleNum > 1) {
        MBAudFXPlay(0x25);
        if (++work->selectNo >= work->capsuleNum) {
            work->selectNo = 0;
        }
        move = 1;
    }
    if (btn & 0x100) {
        CapsuleSelValue[playerNo] = -8;
        MBAudFXPlay(0x427);
        return move;
    }
    if (btn & 0x800) {
        CapsuleSelValue[playerNo] = -4;
        MBAudFXPlay(0x26);
        return move;
    }
    if (btn & 0x400) {
        CapsuleSelValue[playerNo] = -3;
        MBAudFXPlay(0x26);
        return move;
    }
    if (btn & 0x200) {
        CapsuleSelValue[playerNo] = -7;
        MBAudFXPlay(0x28);
        return move;
    }
    return move;
}

void MBCapsuleSelResultSet(s32 playerNo, s32 mdlId, s32 value)
{
    CapsuleSelResultMdlId[playerNo] = mdlId;
    CapsuleSelResultValue[playerNo] = value;
}

void MBCapsuleSelResultGet(s32 playerNo, s32 *mdlId, s32 *value)
{
    if (mdlId != NULL) {
        *mdlId = CapsuleSelResultMdlId[playerNo];
    }
    if (value != NULL) {
        *value = CapsuleSelResultValue[playerNo];
    }
}

void MBCapsuleSelResultReset(s32 playerNo)
{
    CapsuleSelResultMdlId[playerNo] = -1;
    CapsuleSelResultValue[playerNo] = -1;
}

/* Gets (creating if needed) the model the player is holding for a capsule being used. */
void MBCapsuleSelFocusSet(s32 playerNo, s32 capsule, s32 *mdlId, s32 *value)
{
    Vec pos;
    s32 newMdlId;
    s32 newValue;

    if (mdlId != NULL) {
        *mdlId = CapsuleSelResultMdlId[playerNo];
    }
    if (value != NULL) {
        *value = CapsuleSelResultValue[playerNo];
    }
    if (*mdlId == -1) {
        *mdlId = MBCapsuleMdlCreate(capsule, TRUE);
        MBModelDispSet(*mdlId, TRUE);
        MBPlayerPosGet(playerNo, &pos);
        MBModelPosSet(*mdlId, pos.x, 150.0f + pos.y, pos.z);
        MBModelScaleSet(*mdlId, 1.0f, 1.0f, 1.0f);
        *value = 0;
        newValue = *value;
        newMdlId = *mdlId;
        CapsuleSelResultMdlId[playerNo] = newMdlId;
        CapsuleSelResultValue[playerNo] = newValue;
    }
}

/* Starts the process that returns the unchosen ring models to the player. */
static void CapsuleEscapeCreate(s32 playerNo, s32 keepMdlId, CAPSULESELWORK *selWork, Vec *center, float *angle)
{
    CAPSULEESCAPEWORK *work;
    CAPSULEESCAPEWORK *allocatedWork;
    s32 i;

    CapsuleEscapeProc[playerNo] = HuPrcChildCreate(CapsuleEscapeUpdate, 0x2005, 0x4000, 0, MBMainProc);
    HuPrcDestructorSet2(CapsuleEscapeProc[playerNo], CapsuleEscapeKill);
    allocatedWork = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULEESCAPEWORK), 0x10000000);
    work = allocatedWork;
    CapsuleEscapeProc[playerNo]->property = work;
    memset(work, 0, sizeof(CAPSULEESCAPEWORK));
    work->playerNo = playerNo;
    work->keepMdlId = keepMdlId;
    work->num = selWork->capsuleNum;
    for (i = 0; i < work->num; i++) {
        work->mdlId[i] = selWork->mdlId[i];
        work->angle[i] = angle[i];
        work->center[i] = *center;
    }
}

static void CapsuleEscapeUpdate(void)
{
    CAPSULEESCAPEWORK *work = HuPrcCurrentGet()->property;
    Vec scaleVec;
    Vec pos;
    float weight;
    float keepScale;
    float scale;
    s32 frame;
    s32 i;

    if (CapsuleSelMdlId != -1) {
        MBModelScaleGet(CapsuleSelMdlId, &scaleVec);
        keepScale = scaleVec.x - 1.0f;
    } else {
        keepScale = 1.0f;
    }
    for (frame = 0; frame <= 9U; frame++) {
        weight = frame / 9.0f;
        scale = 1.0f + (keepScale * (1.0f - weight));
        for (i = 0; i < work->num; i++) {
            if (work->mdlId[i] == work->keepMdlId) {
                MBModelScaleSet(work->mdlId[i], scale, scale, scale);
            } else if (work->mdlId[i] == CapsuleSelMdlId) {
                MBCapsuleSelectSizeSet(&work->center[i], work->angle[i], work->mdlId[i], 1.0f, scale);
            } else {
                MBCapsuleSelectSizeSet(&work->center[i], work->angle[i], work->mdlId[i], -1.0f + weight, 0.75f);
            }
        }
        HuPrcVSleep();
    }
    HuPrcEnd();
}

static void CapsuleEscapeKill(void)
{
    CAPSULEESCAPEWORK *work = HuPrcCurrentGet()->property;
    s32 i;

    for (i = 0; i < work->num; i++) {
        if (work->mdlId[i] != work->keepMdlId && work->mdlId[i] != -1) {
            MBCapsuleMdlKill(work->mdlId[i]);
        }
    }
    HuMemDirectFree(work);
    CapsuleEscapeProc[work->playerNo] = NULL;
}

BOOL MBCapsuleEscapeCheck(s32 playerNo)
{
    if (CapsuleEscapeProc[playerNo] == NULL) {
        return TRUE;
    }
    return FALSE;
}

static void CapsuleSelStoryFSet(s32 storyF)
{
    CapsuleSelStoryF = storyF;
}

static void CapsuleSelTypeSet(s32 playerNo, s32 type)
{
    CapsuleSelType[playerNo] = type;
}

static s32 CapsuleSelTypeGet(s32 playerNo, s32 index)
{
    if (index == MBPlayerCapsuleNumGet(playerNo)) {
        return CapsuleSelType[playerNo];
    }
    return MBPlayerCapsuleGet(playerNo, index);
}

static s32 CapsuleSelNumGet(s32 playerNo)
{
    if (CapsuleSelStoryF) {
        return MBPlayerCapsuleNumGet(playerNo) + 2;
    }
    if (CapsuleSelType[playerNo] >= 0) {
        return MBPlayerCapsuleNumGet(playerNo) + 1;
    }
    return MBPlayerCapsuleNumGet(playerNo);
}

static s32 CapsuleSelComResultGet(s32 playerNo, s32 removeF)
{
    s32 capsule[5];
    s32 num;
    s32 i;

    num = CapsuleSelNumGet(playerNo);
    for (i = 0; i < num; i++) {
        capsule[i] = CapsuleSelTypeGet(playerNo, i);
    }
    if (!removeF) {
        return MBCapsuleSelectComGet(playerNo, capsule, num);
    }
    return MBCapsuleRemoveComGet(playerNo, capsule, num);
}

void fn_8019E998(void)
{
}

void fn_8019E99C(void)
{
}

void fn_8019E9A0(void)
{
}

void fn_8019E9A4(void)
{
}

void fn_8019E9A8(void)
{
}

void fn_8019E9AC(void)
{
}

/* Thrown capsule state shared by the throw and bezier helpers; size 0x3C. */
typedef struct CapsuleThrow_s {
    /* 0x00 */ s32 doneF;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 mdlId; /* thrower model, > 0 to read its position */
    /* 0x0C */ s32 masuId; /* target space, > 0 to read its position */
    /* 0x10 */ s32 playerNo;
    /* 0x14 */ float rotY;
    /* 0x18 */ Vec start;
    /* 0x24 */ Vec unk24;
    /* 0x30 */ Vec end;
} CAPSULETHROW;

static s32 MinikoopaMotFileTbl[] = { 0x140002, 0x140010, 0x140018, 0x140019, -1 };
char lbl_80272D1C[] = "a-itemhook-r";

s32 MBCapsulePlayerPlace(s32 a, s32 masuId, s32 b);
s16 MBModelDvdFileCreate(s32 dataNum, s32 a, s32 b);
int MBMotionDvdFileCreate(s16 model, s32 dataNum);
void HuDataDirClose(s32 dataDir);
void MBMotionSet(s16 model, s32 motion, u32 attr);
void MBMotionShiftSet(s16 model, s32 motion, float start, float time, u32 attr);
s32 MBMotionGet(s16 model);
float MBMotionTimeGet(s16 model);
float MBMotionMaxTimeGet(s16 model);
s32 MBModelIDGet(s16 model);
void MBModelRotSet(s16 model, float x, float y, float z);
void MBModelKill(s16 model);
void MBModelHookSet(s16 model, char *name, s16 hookModel);
void MBModelHookObjReset(s16 model, char *name);
void MBCapsuleModelMotionSet(s32 model, s32 a, s32 b, s32 c, s32 d, u32 attr, s32 e, s32 f);
void MBCapsuleVecChase(Vec *a, Vec *b, Vec *out, float t);
float MBCapsuleAngleSumLerp(float t, float a, float b);
void MBCapsuleLaunchEventSet(void (*func)(s32));
void MBCapsuleLaunchTimeCreate(Vec *start, Vec *mid, Vec *end, s32 a, s32 masuId, s32 b, s32 playerNo, float f1, float f2, s32 flag, s32 flag2);
void MBCapsuleLandCreate2(s32 a, s32 masuId, s32 b, s32 c, s32 d, Vec *pos);
void MBCapsuleThrowEffCreate(Vec *start, Vec *end, float f);
BOOL MBCapsuleThrowEffCheck(void *a, void *b);
void MBPlayerDispSet(s32 player, BOOL disp);
void MBWalkNumDispSet(s32 player, BOOL disp);
void MBWipeDissolveFadeIn(void);
void MBWipeDissolveFadeOut(void);
void MBTopWinWait(void);
void Hu3DMotionCalc(s32 id);
void Hu3DModelObjMtxGet(s32 id, char *name, Mtx mtx);
void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
float PSVECMag(const Vec *v);
double atan2(double y, double x);

static void MasuCapsuleMinikoopaEvent(s32 playerNo);
void MBCapsuleWipeEvent(s32 fadeInF);
void MBCapsuleMotionUpdate(OMOBJ *obj);
void MBCapsuleBezierUpdate(OMOBJ *obj);
void MBCapsuleMotionSet(CAPSULETHROW *work, Vec *start, Vec *end, float f);

/* Runs when the turn player lands on a capsule space. */
void MBMasuCapsuleEvent(s32 playerNo, s32 masuId)
{
    CAPSULEMASUWORK *masuWork;
    s32 capsule;
    s32 cameraF = FALSE;
    OMOBJ *obj;
    s32 capsuleMax;
    s32 removeCapsule;
    s32 removeIndex;
    s32 i;
    s32 winId;

    if (GwSystem.turnNo < GwSystem.turnMax) {
        for (i = 0; i < 16; i++) {
            obj = CapsuleMasuObj[i];
            if (obj != NULL) {
                masuWork = obj->data;
                if (masuWork->masuId == masuId) {
                    break;
                }
            }
        }
        masuWork->playerNo = playerNo;
        masuWork->hideF = TRUE;
        masuWork->scale = 0.0f;
        MBModelDispSet(masuWork->mdlId, FALSE);
        if (!_CheckFlag(0x1000F)) {
            capsule = MBCapsuleNextGet(playerNo);
        } else {
            capsule = MBTutorialCall(0x16);
            if (capsule < 0) {
                capsule = MBCapsuleNextGet(playerNo);
            }
        }
        removeCapsule = -1;
        removeIndex = -1;
        MBWalkNumDispSet(playerNo, FALSE);
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        MBPlayerRotateStart(playerNo, 0, 15);
        while (!MBPlayerRotateCheck(playerNo)) {
            HuPrcVSleep();
        }
        MBCapsulePlayerTake(playerNo, capsule);
        if (capsule == 0x28) {
            MBCameraViewSet(playerNo, 0);
            MBCameraMotionWait();
            cameraF = TRUE;
            MasuCapsuleMinikoopaEvent(playerNo);
        } else {
            capsuleMax = MBPlayerCapsuleMaxGet();
            if (MBPlayerCapsuleNumGet(playerNo) >= capsuleMax) {
                winId = MBWinCreate(1, 0x1B0039, -1);
                MBTopWinInsertMesSet(MBCapsuleUseMesGet(capsule), 0);
                MBWinWait(winId);
                MBCameraViewSet(playerNo, 0);
                cameraF = TRUE;
                winId = MBWinCreate(1, 0x1B003A, -1);
                MBTopWinInsertMesSet(MBCapsuleUseMesGet(capsule), 0);
                MBWinWait(winId);
                do {
                    removeCapsule = MBCapsuleRemove(capsule, TRUE);
                    switch (removeCapsule) {
                    default:
                        if (removeCapsule != capsule) {
                            for (i = 0; i < MBPlayerCapsuleMaxGet(); i++) {
                                if (removeCapsule == MBPlayerCapsuleGet(playerNo, i)) {
                                    removeIndex = i;
                                }
                            }
                            if (removeIndex != -1) {
                                MBPlayerCapsuleRemove(playerNo, removeIndex);
                            }
                        } else {
                            removeCapsule = -1;
                            removeIndex = -2;
                        }
                        break;
                    case -3:
                        MBScrollExec(playerNo, FALSE);
                        removeIndex = -1;
                        break;
                    case -4:
                        MBScrollExec(playerNo, TRUE);
                        removeIndex = -1;
                        break;
                    case -7:
                        removeIndex = -2;
                        break;
                    }
                } while (removeIndex == -1);
                if (removeIndex >= 0) {
                    MBPlayerCapsuleAdd(playerNo, capsule);
                    MBCapsuleNumInc(capsule, FALSE);
                    MBPlayerWinLoseVoicePlay(playerNo, 9, 0x201);
                    MBPlayerMotionShiftSet(playerNo, 9, 0.0f, 8.0f, 0);
                    winId = MBWinCreate(1, 0x1B003C, -1);
                    MBTopWinInsertMesSet(MBCapsuleUseMesGet(removeCapsule), 0);
                    MBTopWinInsertMesSet(MBCapsuleUseMesGet(capsule), 1);
                    MBWinWait(winId);
                } else {
                    winId = MBWinCreate(1, 0x1B003D, -1);
                    MBTopWinInsertMesSet(MBCapsuleUseMesGet(capsule), 0);
                    MBWinWait(winId);
                }
            } else {
                MBPlayerCapsuleAdd(playerNo, capsule);
                MBCapsuleNumInc(capsule, FALSE);
                MBPlayerWinLoseVoicePlay(playerNo, 9, 0x201);
                MBPlayerMotionShiftSet(playerNo, 9, 0.0f, 8.0f, 0);
                winId = MBWinCreate(1, 0x1B0039, -1);
                MBTopWinInsertMesSet(MBCapsuleUseMesGet(capsule), 0);
                MBWinWait(winId);
                while (!MBPlayerMotionEndCheck(playerNo)
                    || MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != -1) {
                    HuPrcVSleep();
                }
            }
        }
        if (_CheckFlag(0x1000F)) {
            MBTutorialCall(0x17);
        }
        MBWalkNumDispSet(playerNo, TRUE);
        if (cameraF) {
            MBCameraViewSet(playerNo, 2);
        }
    }
}

/* Minikoopa steals the capsule and throws it to a capsule space (capsule 0x28). */
static void MasuCapsuleMinikoopaEvent(s32 playerNo)
{
    CAPSULETHROW launch;
    Mtx mtx;
    Vec playerPos;
    Vec outPos;
    Vec topPos;
    Vec basePos;
    Vec capOut;
    Vec capsulePos;
    Vec handPos;
    Vec masuPos;
    Vec diff;
    CAPSULETHROW *launchPtr = &launch;
    float weight;
    float motionMax;
    float arc;
    float angle;
    float scale;
    s32 koopaMdl;
    s32 shadowMdl;
    s32 farF = FALSE;
    s32 targetMasu;
    s32 tutorialMasu;
    s32 i;
    s32 capsuleMdl;

    MBPlayerPosGet(playerNo, &playerPos);
    targetMasu = MBCapsulePlayerPlace(-1, GwPlayer[playerNo].masuId, 1);
    if (_CheckFlag(0x1000F)) {
        tutorialMasu = MBTutorialCall(0x12);
        if (tutorialMasu > 0) {
            targetMasu = tutorialMasu;
        }
    }
    MBMasuPosGet(targetMasu, &masuPos);
    PSVECSubtract(&playerPos, &masuPos, &diff);
    diff.y = 0.0f;
    if (PSVECMag(&diff) > 700.0f) {
        farF = TRUE;
    }
    koopaMdl = MBModelDvdFileCreate(0x140001, 0, 0);
    HuPrcSleep(2);
    MBModelDispSet(koopaMdl, FALSE);
    for (i = 0; MinikoopaMotFileTbl[i] >= 0; i++) {
        MBMotionDvdFileCreate(koopaMdl, MinikoopaMotFileTbl[i]);
        HuPrcVSleep();
    }
    HuDataDirClose(0x140000);
    MBMotionSet(koopaMdl, 1, 0);
    HuPrcVSleep();
    shadowMdl = MBModelCreate(0x120018, NULL, 0);
    MBModelAttrSet(shadowMdl, 0x40000001);
    MBModelDispSet(shadowMdl, FALSE);
    outPos.x = playerPos.x;
    outPos.y = 200.0f + playerPos.y;
    outPos.z = playerPos.z - 100.0f;
    basePos = outPos;
    topPos = outPos;
    topPos.y += 1000.0f;
    MBModelDispSet(koopaMdl, TRUE);
    MBModelDispSet(shadowMdl, TRUE);
    for (i = 1; i < 60U; i++) {
        weight = i / 60.0f;
        MBCapsuleVecChase(&topPos, &basePos, &outPos, sin((M_PI * (90.0f * weight)) / 180.0));
        MBModelPosSetV(koopaMdl, &outPos);
        MBModelPosSetV(shadowMdl, &outPos);
        HuPrcVSleep();
    }
    memset(launchPtr, 0, 0x3C);
    launchPtr->mdlId = koopaMdl;
    launchPtr->masuId = targetMasu;
    if (farF) {
        MBCapsuleMotionSet(launchPtr, NULL, NULL, 0.3f);
    } else {
        MBCapsuleMotionSet(launchPtr, NULL, NULL, -1.0f);
    }
    MBAudFXPlay(0x35F);
    MBCapsuleModelMotionSet(koopaMdl, 0, 3, 1, 0, 0x40000001, 1, 1);
    MBWinCreate(1, 0x1B003E, 0x15);
    MBTopWinWait();
    while (MBMotionShiftIDGet(koopaMdl) != -1 || MBMotionGet(koopaMdl) != 1) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x35D);
    MBWinCreate(1, 0x1B003F, 0x15);
    MBTopWinWait();
    MBMotionShiftSet(koopaMdl, 1, 0.0f, 8.0f, 0x40000001);
    while (launchPtr->doneF == 0) {
        HuPrcVSleep();
    }
    capsulePos = playerPos;
    capsulePos.y += 50.0f;
    capsuleMdl = MBCapsuleMdlCreate(0x28, 0);
    for (i = 1; i < 60U; i++) {
        Hu3DMotionCalc(MBModelIDGet(koopaMdl));
        Hu3DModelObjMtxGet(MBModelIDGet(koopaMdl), lbl_80272D1C, mtx);
        handPos.x = mtx[0][3];
        handPos.y = mtx[1][3];
        handPos.z = mtx[2][3];
        weight = i / 60.0f;
        scale = (0.25 * sin((M_PI * (90.0f * weight)) / 180.0)) + sin((M_PI * (180.0f * weight)) / 180.0);
        arc = 2.0 * (100.0 * sin((M_PI * (180.0f * weight)) / 180.0));
        angle = 360.0f * -weight;
        MBCapsuleVecChase(&capsulePos, &handPos, &capOut, sin((M_PI * (90.0f * weight)) / 180.0));
        capOut.x += arc * sin((M_PI * angle) / 180.0);
        capOut.z += arc * cos((M_PI * angle) / 180.0);
        capOut.y += 100.0 * sin((M_PI * (180.0f * weight)) / 180.0);
        MBModelPosSetV(capsuleMdl, &capOut);
        MBModelScaleSet(capsuleMdl, scale, scale, scale);
        HuPrcVSleep();
    }
    MBModelHookSet(koopaMdl, lbl_80272D1C, capsuleMdl);
    for (i = 1; i < 18U; i++) {
        weight = i / 18.0f;
        angle = MBCapsuleAngleSumLerp(sin((M_PI * (90.0f * weight)) / 180.0), 0.0f, launchPtr->rotY);
        MBModelRotSet(koopaMdl, 0.0f, angle, 0.0f);
        HuPrcVSleep();
    }
    MBMotionShiftSet(koopaMdl, 4, 0.0f, 8.0f, 0);
    MBAudFXPlay(0x454);
    while (MBMotionShiftIDGet(koopaMdl) != -1) {
        HuPrcVSleep();
    }
    motionMax = MBMotionMaxTimeGet(koopaMdl);
    while (MBMotionTimeGet(koopaMdl) <= 0.35f * motionMax) {
        HuPrcVSleep();
    }
    MBModelHookObjReset(koopaMdl, lbl_80272D1C);
    MBModelDispSet(capsuleMdl, FALSE);
    Hu3DMotionCalc(MBModelIDGet(koopaMdl));
    Hu3DModelObjMtxGet(MBModelIDGet(koopaMdl), lbl_80272D1C, mtx);
    launchPtr->start.x = mtx[0][3];
    launchPtr->start.y = mtx[1][3];
    launchPtr->start.z = mtx[2][3];
    MBCapsuleLaunchEventSet(MBCapsuleWipeEvent);
    MBCapsuleLaunchTimeCreate(&launchPtr->start, &launchPtr->unk24, &launchPtr->end, 8, -1, 0x28, launchPtr->playerNo, 0.0f, 0.3f, 0, 0);
    MBWipeDissolveFadeOut();
    HuPrcVSleep();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    MBMasuPosGet(targetMasu, &masuPos);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerPosGet(i, &diff);
        PSVECSubtract(&diff, &masuPos, &diff);
        diff.y = 0.0f;
        if (PSVECMag(&diff) < 1000.0f) {
            MBPlayerDispSet(i, TRUE);
        }
    }
    if (farF) {
        MBModelPosGet(koopaMdl, &outPos);
        MBCapsuleLandCreate2(8, targetMasu, 0x28, 0, 0, &outPos);
    } else {
        MBCapsuleLaunchEventSet(MBCapsuleWipeEvent);
        MBCapsuleLaunchTimeCreate(&launchPtr->start, &launchPtr->unk24, &launchPtr->end, 8, targetMasu, 0x28, launchPtr->playerNo, 0.6f, 1.0f, 1, 1);
    }
    MBCameraViewWarp(playerNo, 0);
    MBCameraMotionWait();
    MBModelRotSet(koopaMdl, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    MBWipeDissolveFadeIn();
    MBAudFXPlay(0x35F);
    MBCapsuleModelMotionSet(koopaMdl, 0, 2, 1, 0, 0x40000001, 1, 1);
    MBWinCreate(1, 0x1B0040, 0x15);
    MBTopWinWait();
    while (MBMotionShiftIDGet(koopaMdl) != -1 || MBMotionGet(koopaMdl) != 1) {
        HuPrcVSleep();
    }
    for (i = 1; i < 60U; i++) {
        weight = i / 60.0f;
        MBCapsuleVecChase(&topPos, &basePos, &outPos, cos((M_PI * (90.0f * weight)) / 180.0));
        MBModelPosSetV(koopaMdl, &outPos);
        MBModelPosSetV(shadowMdl, &outPos);
        HuPrcVSleep();
    }
    MBModelKill(koopaMdl);
    MBModelKill(shadowMdl);
    MBCapsuleMdlKill(capsuleMdl);
}

/* Starts a throw animation for the capsule model described by work. */
void MBCapsuleMotionSet(CAPSULETHROW *work, Vec *start, Vec *end, float f)
{
    OMOBJ *obj;
    Vec startPos;
    Vec endPos;
    Vec diff;
    float angle;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, MBCapsuleMotionUpdate);
    obj->data = work;
    if (work->mdlId > 0) {
        MBModelPosGet(work->mdlId, &startPos);
    }
    if (work->masuId > 0) {
        MBMasuPosGet(work->masuId, &endPos);
    }
    PSVECSubtract(&endPos, &startPos, &diff);
    angle = 180.0 * (atan2(diff.x, diff.z) / M_PI);
    work->rotY = angle;
    if (start == NULL) {
        work->start = startPos;
        work->start.x += 75.0 * sin((M_PI * angle) / 180.0);
        work->start.z += 75.0 * cos((M_PI * angle) / 180.0);
        work->start.y += 50.0f;
    } else {
        work->start = *start;
    }
    if (end == NULL) {
        work->end = endPos;
    } else {
        work->end = *end;
    }
    work->doneF = 0;
    MBCapsuleThrowEffCreate(&work->start, &work->end, f);
}

void MBCapsuleMotionUpdate(OMOBJ *obj)
{
    CAPSULETHROW *work = obj->data;

    if (MBKillCheck() || obj->work[3] != 0) {
        obj->data = NULL;
        omDelObjEx(MBObjMan, obj);
    } else if (MBCapsuleThrowEffCheck(&work->unk24, &work->playerNo)) {
        work->doneF = 1;
        obj->work[3] = 1;
    }
}

/* Starts a chain of throw animations for num capsule throws. */
void MBCapsuleBezier(CAPSULETHROW *work, Vec *start, Vec *end, float *scale, s32 num)
{
    OMOBJ *obj;
    Vec startPos;
    Vec endPos;
    Vec diff;
    float angle;
    s32 i;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, MBCapsuleBezierUpdate);
    obj->data = work;
    obj->work[0] = num;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    if (work->mdlId > 0) {
        MBModelPosGet(work->mdlId, &startPos);
    }
    if (work->masuId > 0) {
        MBMasuPosGet(work->masuId, &endPos);
    }
    for (i = 0; i < num; i++) {
        PSVECSubtract(&endPos, &startPos, &diff);
        angle = 180.0 * (atan2(diff.x, diff.z) / M_PI);
        work->rotY = angle;
        if (start == NULL) {
            work->start = startPos;
            work->start.x += 75.0 * sin((M_PI * angle) / 180.0);
            work->start.z += 75.0 * cos((M_PI * angle) / 180.0);
            work->start.y += 50.0f;
        } else {
            work->start = *start;
        }
        if (end == NULL) {
            work->end = endPos;
        } else {
            work->end = *end;
        }
        work->doneF = 0;
        work++;
        if (start) {
            start++;
        }
        if (end) {
            end++;
        }
        if (scale) {
            scale++;
        }
    }
}

void MBCapsuleBezierUpdate(OMOBJ *obj)
{
    CAPSULETHROW *work = obj->data;
    s32 index = obj->work[1];

    if (MBKillCheck() || obj->work[3] != 0) {
        obj->data = NULL;
        omDelObjEx(MBObjMan, obj);
    } else {
        switch (obj->work[2]) {
        case 0:
            MBCapsuleThrowEffCreate(&work[index].start, &work[index].end, 1.0f);
            obj->work[2]++;
            break;
        case 1:
            if (MBCapsuleThrowEffCheck(&work[index].unk24, &work[index].playerNo)) {
                work[index].doneF = 1;
                obj->work[2]++;
            }
            break;
        case 2:
            index++;
            if (index >= obj->work[0]) {
                obj->work[3] = 1;
            } else {
                obj->work[2] = 0;
            }
            break;
        }
        obj->work[1] = index;
    }
}

void MBCapsuleWipeEvent(s32 fadeInF)
{
    if (fadeInF) {
        MBWipeDissolveFadeIn();
    } else {
        MBWipeDissolveFadeOut();
    }
}

void MBCapsuleMasuObjInit(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        CapsuleMasuObj[i] = NULL;
    }
    MBCapsuleMasuObjCreateAll();
    CapsuleMasuDispF = TRUE;
}

void MBCapsuleMasuObjClose(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        CapsuleMasuObj[i] = NULL;
    }
}

void MBCapsuleMasuObjCreateAll(void)
{
    s32 masuId;

    for (masuId = 1; masuId <= MBMasuRawNumGet(); masuId++) {
        if (MBMasuTypeGet(masuId) == 8) {
            MBCapsuleMasuObjCreate(masuId);
        }
    }
}

void MBCapsuleMasuObjCreate(s32 masuId)
{
    OMOBJ *obj;
    CAPSULEMASUWORK *work;
    s32 objNo;
    s32 i;

    for (objNo = 0; objNo < 16; objNo++) {
        if (CapsuleMasuObj[objNo] == NULL) {
            break;
        }
    }
    obj = CapsuleMasuObj[objNo] = omAddObjEx(MBObjMan, 260, 0, 0, -1, CapsuleMasuObjUpdate);
    work = obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULEMASUWORK), 0x10000000);
    memset(work, 0, sizeof(CAPSULEMASUWORK));
    work->objNo = objNo;
    work->masuId = masuId;
    work->mdlId = MBModelCreate(0xF0026, NULL, TRUE);
    MBModelLayerSet(work->mdlId, 3);
    MBModelAttrSet(work->mdlId, 0x40000001);
    work->angle = frand() & 0x7FFF;
    work->playerNo = -1;
    work->hideF = FALSE;
    work->scale = 1.0f;
    MBMasuPosGet(work->masuId, &work->pos);
    MBModelPosSetV(work->mdlId, &work->pos);
    for (i = 0; i < MBPlayerNum; i++) {
        if (work->masuId == GwPlayer[i].masuId) {
            break;
        }
    }
    if (i < MBPlayerNum || GwSystem.turnNo >= GwSystem.turnMax) {
        work->hideF = TRUE;
        work->scale = 0.0f;
        MBModelDispSet(work->mdlId, FALSE);
    }
}

/* Animates a capsule over the player, then pops it into the player. */
void MBCapsulePlayerTake(s32 playerNo, s32 capsule)
{
    s32 mdlId;
    s32 i;
    Vec playerPos;
    Vec pos;
    float weight;
    float scale;
    float sinW;

    mdlId = MBCapsuleMdlCreate(capsule, FALSE);
    MBModelAttrSet(mdlId, 0x40000001);
    MBModelCameraSet(mdlId, 2);
    MBModelLayerSet(mdlId, 4);
    MBPlayerPosGet(playerNo, &playerPos);
    playerPos.y += 250.0f;
    MBModelPosSetV(mdlId, &playerPos);
    for (i = 0; i < 15.0f; i++) {
        weight = i / 15.0f;
        MBModelScaleSet(mdlId, weight, weight, weight);
        HuPrcVSleep();
    }
    MBModelScaleSet(mdlId, 1.0f, 1.0f, 1.0f);
    HuPrcSleep(15);
    MBAudFXPlay(0x441);
    for (i = 0; i < 33.0f; i++) {
        weight = i / 33.0f;
        scale = cos((M_PI * (90.0f * weight)) / 180.0);
        sinW = sin((M_PI * (90.0f * weight)) / 180.0);
        pos.x = playerPos.x + (2.0 * (100.0 * (sin((M_PI * (270.0f * sinW)) / 180.0) * sin((M_PI * (180.0f * weight)) / 180.0))));
        pos.z = playerPos.z + (2.0 * (100.0 * (cos((M_PI * (270.0f * sinW)) / 180.0) * sin((M_PI * (180.0f * weight)) / 180.0))));
        pos.y = playerPos.y - (1.5 * (100.0 * sin((M_PI * (90.0f * weight)) / 180.0)));
        MBModelPosSetV(mdlId, &pos);
        MBModelScaleSet(mdlId, scale, scale, scale);
        HuPrcVSleep();
    }
    MBCapsuleMdlKill(mdlId);
}

void MBCapsuleMasuDispSet(s32 dispF)
{
    CapsuleMasuDispF = dispF;
}

static void CapsuleMasuObjUpdate(OMOBJ *obj)
{
    CAPSULEMASUWORK *work = obj->data;
    s32 i;

    if (MBKillCheck() || CapsuleMasuObj[work->objNo] == NULL) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (work->hideF) {
        for (i = 0; i < MBPlayerNum; i++) {
            if (work->masuId == GwPlayer[i].masuId) {
                break;
            }
        }
        if (i >= MBPlayerNum && GwSystem.turnNo < GwSystem.turnMax && CapsuleMasuDispF
            && MBMasuTypeGet(work->masuId) == 8) {
            work->scale += 0.033333335f;
            MBModelDispSet(work->mdlId, TRUE);
            if (work->scale >= 1.0f) {
                work->hideF = FALSE;
                work->scale = 1.0f;
            }
        }
    }
    if (GwSystem.turnNo >= GwSystem.turnMax) {
        CapsuleMasuDispF = FALSE;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (work->masuId == GwPlayer[i].masuIdNext && GwSystem.turnPlayerNo != i) {
            break;
        }
    }
    if (i < MBPlayerNum || !CapsuleMasuDispF || MBMasuTypeGet(work->masuId) != 8) {
        work->scale -= 0.06666667f;
        MBModelDispSet(work->mdlId, TRUE);
        if (work->scale <= 0.0f) {
            MBModelDispSet(work->mdlId, FALSE);
            work->hideF = TRUE;
            work->scale = 0.0f;
        }
    }
    MBMasuPosGet(work->masuId, &work->pos);
    work->pos.y += (100.0f * work->scale) + (work->scale * (10.0 * sin((M_PI * work->angle) / 180.0)));
    MBModelPosSetV(work->mdlId, &work->pos);
    MBModelScaleSet(work->mdlId, work->scale, work->scale, work->scale);
    if ((work->angle += 2) > 360) {
        work->angle -= 360;
    }
}

/* Creates the help window for the capsule menu. */
static s32 CapsuleHelpWinCreate(s32 playerNo, s32 capsule, s32 num, s32 removeF)
{
    s32 winId;
    HuVec2f pos;

    if (num > 1) {
        if (!removeF) {
            switch ((s16)MBCapsuleUseModeGet(capsule)) {
            case 0:
                winId = MBWinCreateHelp(0x1B002E);
                break;
            case 1:
            case 2:
                winId = MBWinCreateHelp(0x1B002F);
                break;
            case 3:
                winId = MBWinCreateHelp(0x1B0030);
                break;
            }
        } else {
            winId = MBWinCreateHelp(0x1B0035);
        }
    } else {
        if (!removeF) {
            switch ((s16)MBCapsuleUseModeGet(capsule)) {
            case 0:
                winId = MBWinCreateHelp(0x1B0031);
                break;
            case 1:
            case 2:
                winId = MBWinCreateHelp(0x1B0032);
                break;
            case 3:
                winId = MBWinCreateHelp(0x1B0033);
                break;
            }
        } else {
            winId = MBWinCreateHelp(0x1B0036);
        }
    }
    MBWinPadTrigInsertMesSet(winId, MBPadStkTypeGet(playerNo), 0);
    MBTopWinInsertMesSet(0x1B0034, 1);
    MBWinAttrSet(winId, 0x800);
    MBWinPosGet(winId, &pos);
    MBWinPosSet(winId, pos.x, 0x117);
    return winId;
}
