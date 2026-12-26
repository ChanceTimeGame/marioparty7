/* Overlay transitions and the per-frame game object manager. Ported from the MP6 decomp
 * (iirg4x/marioparty6, CC0) and checked against MP7 GP7E01. Authored by Claude Sonnet 5.5 */
#define _MATH_H
#include "dolphin.h"
#include "game/object.h"
#include "game/objdll.h"
#include "game/memory.h"
#include "game/data.h"
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/audio.h"
#include "game/window.h"
#include "game/sprite.h"
#include "game/charman.h"
#include "game/hu3d.h"
#include "game/gamework.h"
#include "game/main.h"
#include "game/esprite.h"
#include "game/mgactor.h"

#define OMOVLHIS_MAX 16

#define OM_STAT_FREE (1 << 0)
#define OM_STAT_DEAD (1 << 1)
#define OM_STAT_ACTIVE (1 << 2)

OMOBJ *omDBGSysKeyObj;
static HUPROCESS *omwatchproc;
static OMOVL omnextovl;
OMOVL omcurovl;
s32 omcurdll;
s32 omovlhisidx;
s32 omovlevtno;
static s32 omnextovlevtno;
s32 omovlstat;
static HUPROCESS *omobjman;
static s32 omnextovlstat;
u8 omUPauseFlag;
s16 omSysExitReq;
s16 omdispinfo;

static OMOVLHIS omovlhis[OMOVLHIS_MAX];

u8 omSysPauseEnableFlag = TRUE;
OMOVL omprevovl = -1;

static void omWatchOverlayProc(void);

void omMasterInit(s32 overlayWatchPriority, OVLTBL *overlayTable, OMOVL overlayCount,
                  OMOVL initialOverlay)
{
    s16 workIndex;
    omDLLInit(overlayTable);
    omwatchproc = HuPrcCreate(omWatchOverlayProc, overlayWatchPriority, 12288, 0);
    HuPrcSetStat(omwatchproc, 0x4 | 0x8);
    omcurovl = -1;
    omovlhisidx = -1;
    omOvlCall(initialOverlay, 0, 0);
    omDBGSysKeyObj = NULL;
    for (workIndex = 0; workIndex < 16; workIndex++) {
        MgModeInt[workIndex] = MgModeFloat[workIndex] = 0;
    }
    omSysPauseEnable(TRUE);
}

static void omWatchOverlayProc(void)
{
    while (1) {
        if (omcurovl == -1) {
            if (omnextovl >= 0 && fadeStat == FALSE) {
                HuPrcSleep(0);
                OSReport("++++++++++++++++++++ Start New OVL %d (EVT:%d STAT:0x%08x) "
                         "++++++++++++++++++\n",
                         omnextovl, omnextovlevtno, omnextovlstat);
                OSReport("objman>Init esp\n");
                espInit();
                OSReport("objman>Call objectsetup\n");
                HuAudDllSndGrpSet(omnextovl);
                omcurovl = omnextovl;
                omovlevtno = omnextovlevtno;
                omovlstat = omnextovlstat;
                omnextovl = -1;
                if (_CheckFlag(65552)) {
                    GMesPracticeCreate();
                }
                omSysPauseEnable(TRUE);
                MgActorInit();
                omcurdll = omDLLStart(omcurovl, FALSE);
                OSReport("objman>ObjectSetup end\n");
                if (omcurovl != -1) {
                    goto watch;
                } else {
                    continue;
                }
            } else {
                HuPrcVSleep();
            }
        } else {
        watch:
            HuPrcChildWatch();
        }
    }
}

void omOvlCallEx(OMOVL overlay, s16 unlinkObjects, s32 eventNo, s32 overlayStatus)
{
    OSReport("objman>Call New Ovl %d(%d)\n", overlay, unlinkObjects);
    if (omovlhisidx >= OMOVLHIS_MAX) {
        OSReport("objman>OVL Call over error\n");
    } else {
        omovlhis[++omovlhisidx].ovl = overlay;
        omovlhis[omovlhisidx].evtno = eventNo;
        omovlhis[omovlhisidx].stat = overlayStatus;
        omOvlGotoEx(overlay, unlinkObjects, eventNo, overlayStatus);
    }
}

void omOvlGotoEx(OMOVL overlay, s16 unlinkObjects, s32 eventNo, s32 overlayStatus)
{
    omprevovl = omcurovl;
    if (omcurovl >= 0) {
        omOvlKill(unlinkObjects);
    }
    omnextovl = overlay;
    omnextovlevtno = eventNo;
    omnextovlstat = overlayStatus;
}

void omOvlReturnEx(s16 historyOffset, s16 unlinkObjects)
{
    if (omnextovl >= 0) {
        return;
    }
    omovlhisidx -= historyOffset;
    OSReport("objman>Ovl Return %d=%d(%d)\n", historyOffset, omovlhisidx, unlinkObjects);
    if (omovlhisidx < 0) {
        OSReport("objman>OVL under error\n");
        omovlhisidx = 0;
    }
    omOvlGotoEx(omovlhis[omovlhisidx].ovl, unlinkObjects, omovlhis[omovlhisidx].evtno,
                omovlhis[omovlhisidx].stat);
}

void omOvlKill(s16 unlinkObjects)
{
    MgActorClose();
    CharModelKill(-1);
    GMesClose();
    Hu3DAllKill();
    HuWinAllKill();
    HuSprClose();
    HuPrcChildKill(omwatchproc);
    HuMemDirectFreeNum(0, 0x10000000);
    HuDataDirCloseNum(0x10000000);
    HuMemDirectFreeNum(3, 0x10000000);
    HuMemDirectFreeNum(2, 0x10000000);
    SLWinInit();
    HuPadRumbleAllStop();
    HuAudFXListnerKill();
    OSReport("OvlKill %d\n", unlinkObjects);
    omSysExitReq = FALSE;
    omDLLNumEnd(omcurovl, unlinkObjects);
    omcurovl = -1;
    omDBGSysKeyObj = NULL;
}

void omOvlHisChg(s32 historyOffset, OMOVL overlay, s32 eventNo, s32 overlayStatus)
{
    OMOVLHIS *historyEntry;
    if (omovlhisidx - historyOffset < 0 || omovlhisidx - historyOffset >= OMOVLHIS_MAX) {
        OSReport("objman> omOvlHisChg: overlay 実行履歴の範囲外を変更しようとしました\n");
        return;
    }
    historyEntry = &omovlhis[omovlhisidx - historyOffset];
    historyEntry->ovl = overlay;
    historyEntry->evtno = eventNo;
    historyEntry->stat = overlayStatus;
}

OMOVLHIS *omOvlHisGet(s32 historyOffset)
{
    if (omovlhisidx - historyOffset < 0 || omovlhisidx - historyOffset >= OMOVLHIS_MAX) {
        OSReport("objman> omOvlHisGet: overlay 実行履歴の範囲外を参照しようとしました\n");
        return NULL;
    }
    return &omovlhis[omovlhisidx - historyOffset];
}

static void omDestroyObjMan(void);
static void omInsertObj(OMOBJMAN *objectManager, OMOBJ *object);

OMOBJMAN *omInitObjMan(s16 maxObjectCount, s32 objectManagerPriority)
{
    OMOBJGRP *groupData;
    OMOBJ *objectData;
    OMOBJWORK *objectWork;
    OMOBJMAN *objectManager;
    s32 objectIndex;
    OSReport("objman>InitObjMan start\n");
    maxObjectCount += 5;
    omSysExitReq = FALSE;
    omobjman = objectManager =
        HuPrcChildCreate(omMain, objectManagerPriority, 24576, 0, omwatchproc);
    HuPrcSetStat(objectManager, 0x4 | 0x8);
    objectWork = HuMemDirectMallocNum(0, sizeof(OMOBJWORK), 0x10000000);
    objectWork->objMax = maxObjectCount;
    objectManager->property = objectWork;
    objectManager->destructor = omDestroyObjMan;
    objectWork->objIdx = 0;
    objectWork->objNext = 0;
    objectWork->objLast = -1;
    objectWork->objFirst = -1;
    objectWork->objData = objectData =
        HuMemDirectMallocNum(0, sizeof(OMOBJ) * maxObjectCount, 0x10000000);
    objectWork->grpData = groupData = HuMemDirectMallocNum(0, sizeof(OMOBJGRP) * 10, 0x10000000);
    for (objectIndex = 0; objectIndex < maxObjectCount; objectIndex++) {
        OMOBJ *object = &objectData[objectIndex];
        object->stat = OM_STAT_FREE;
        object->prio = object->prev = object->next = -1;
        object->mode = 0;
        object->trans.x = object->trans.y = object->trans.z = object->rot.x = object->rot.y =
            object->rot.z = 0;
        object->scale.x = object->scale.y = object->scale.z = 1;
        object->mdlId = object->mtnId = NULL;
        object->objFunc = (OMOBJFUNC)(object->data = NULL);
        object->nextNo = objectIndex + 1;
        object->mtncnt = 0;
        object->mtnId = NULL;
    }
    for (objectIndex = 0; objectIndex < 10; objectIndex++) {
        groupData[objectIndex].objMax = 0;
        groupData[objectIndex].objNum = 0;
        groupData[objectIndex].memberNo = 0;
        groupData[objectIndex].memberList = NULL;
        groupData[objectIndex].memberNext = NULL;
    }
    OSReport("objman>InitObjMan end\n");
    omUPauseFlag = FALSE;
    HuPrcAllUPause(0);
    omCameraViewInit();
    MgScoreBoxInit();
    return objectManager;
}

static void omDestroyObjMan(void)
{
    OMOBJMAN *objectManager = HuPrcCurrentGet();
    OMOBJWORK *objectWork = objectManager->property;
    objectWork->objLast = -1;
    OSReport("objman>Destory ObjMan\n");
}

OMOBJ *omAddObjEx(OMOBJMAN *objectManager, s16 priority, u16 modelCount, u16 motionCount,
                  s16 groupNumber, OMOBJFUNC objectCallback)
{
    OMOBJWORK *objectWork = objectManager->property;
    OMOBJ *objectData = objectWork->objData;
    OMOBJ *object;
    s16 nextObjectIndex;
    s32 arrayIndex;
    if (objectWork->objIdx == objectWork->objMax) {
        OSReport("Error: ObjMax Over!\n");
        return NULL;
    }
    nextObjectIndex = objectWork->objNext;
    object = &objectData[nextObjectIndex];
    object->objNext = nextObjectIndex;
    object->prio = priority;
    omInsertObj(objectManager, object);
    if (modelCount) {
        object->mdlId = HuMemDirectMallocNum(0, sizeof(s16) * modelCount, 0x10000000);
        object->mdlcnt = modelCount;
        for (arrayIndex = 0; arrayIndex < modelCount; arrayIndex++) {
            object->mdlId[arrayIndex] = -1;
        }
    } else {
        object->mdlId = NULL;
        object->mdlcnt = 0;
    }
    if (motionCount) {
        object->mtnId = HuMemDirectMallocNum(0, sizeof(s16) * motionCount, 0x10000000);
        object->mtncnt = motionCount;
    } else {
        object->mtnId = NULL;
        object->mtncnt = 0;
    }
    if (groupNumber >= 0) {
        omAddMember(objectManager, groupNumber, object);
    } else {
        object->grpNo = groupNumber;
        object->memberNo = 0;
    }
    object->stat = OM_STAT_ACTIVE;
    object->mode = 0;
    object->objFunc = objectCallback;
    object->work[0] = object->work[1] = object->work[2] = object->work[3] = 0;
    objectWork->objNext = object->nextNo;
    objectWork->objIdx++;
    omSetTra(object, 0.0f, 0.0f, 0.0f);
    omSetRot(object, 0.0f, 0.0f, 0.0f);
    omSetSca(object, 1.0f, 1.0f, 1.0f);
    return object;
}

static void omInsertObj(OMOBJMAN *objectManager, OMOBJ *object)
{
    OMOBJWORK *objectWork = objectManager->property;
    OMOBJ *objectData = objectWork->objData;
    s16 objectIndex = object->objNext;
    s16 priority = object->prio;
    s16 nextObjectIndex;
    s16 previousObjectIndex;
    OMOBJ *nextObject;
    if (objectWork->objFirst == -1) {
        object->prev = -1;
        object->next = -1;
        objectWork->objFirst = objectIndex;
        objectWork->objLast = objectIndex;
        return;
    }
    for (nextObjectIndex = objectWork->objFirst; nextObjectIndex != -1;
         nextObjectIndex = nextObject->next) {
        nextObject = &objectData[nextObjectIndex];
        if (nextObject->prio <= priority) {
            break;
        }
        previousObjectIndex = nextObjectIndex;
    }
    if (nextObjectIndex != -1) {
        object->prev = nextObject->prev;
        object->next = nextObjectIndex;
        if (nextObject->prev != -1) {
            objectData[nextObject->prev].next = objectIndex;
        } else {
            objectWork->objFirst = objectIndex;
        }
        nextObject->prev = objectIndex;
    } else {
        object->next = -1;
        object->prev = previousObjectIndex;
        nextObject->next = objectIndex;
        objectWork->objLast = objectIndex;
    }
}

void omAddMember(OMOBJMAN *objectManager, u16 groupNumber, OMOBJ *object)
{
    OMOBJWORK *objectWork = objectManager->property;
    OMOBJGRP *group = &objectWork->grpData[groupNumber];
    if (group->objNum != group->objMax) {
        object->grpNo = groupNumber;
        object->memberNo = group->memberNo;
        group->memberList[group->memberNo] = object;
        group->memberNo = group->memberNext[group->memberNo];
        group->objNum++;
    }
}

void omDelObjEx(OMOBJMAN *objectManager, OMOBJ *object)
{
    OMOBJWORK *objectWork = objectManager->property;
    OMOBJ *objectData = objectWork->objData;
    s16 objectIndex = object->objNext;
    if (objectWork->objIdx == 0 || object->stat == OM_STAT_FREE) {
        return;
    }
    objectWork->objIdx--;
    if (object->grpNo >= 0) {
        omDelMember(objectManager, object);
    }
    if (object->mtnId != NULL) {
        HuMemDirectFree(object->mtnId);
        object->mtnId = NULL;
    }
    if (object->mdlId != NULL) {
        HuMemDirectFree(object->mdlId);
        object->mdlId = NULL;
    }
    if (object->data != NULL) {
        HuMemDirectFree(object->data);
        object->data = NULL;
    }
    object->stat = OM_STAT_FREE;
    if (object->next >= 0) {
        objectData[object->next].prev = object->prev;
    }
    if (object->prev >= 0) {
        objectData[object->prev].next = object->next;
    }
    if (objectWork->objIdx) {
        if (object->prev < 0) {
            objectWork->objFirst = objectData[object->next].objNext;
        }
        if (object->next < 0) {
            objectWork->objLast = objectData[object->prev].objNext;
        }
    } else {
        objectWork->objFirst = objectWork->objLast = -1;
    }
    object->nextNo = objectWork->objNext;
    objectWork->objNext = objectIndex;
}

void omDelMember(OMOBJMAN *objectManager, OMOBJ *object)
{
    if (object->grpNo != -1) {
        OMOBJWORK *objectWork = objectManager->property;
        OMOBJ *objectData = objectWork->objData;
        OMOBJGRP *group = &objectWork->grpData[object->grpNo];
        group->memberList[object->memberNo] = NULL;
        group->memberNext[object->memberNo] = group->memberNo;
        group->memberNo = object->memberNo;
        object->grpNo = -1;
        group->objNum--;
    }
}

void omMakeGroupEx(OMOBJMAN *objectManager, u16 groupNumber, u16 maxMemberCount)
{
    OMOBJWORK *objectWork = objectManager->property;
    OMOBJGRP *group = &objectWork->grpData[groupNumber];
    s32 memberIndex;
    if (group->memberList != NULL) {
        HuMemDirectFree(group->memberList);
    }
    if (group->memberNext != NULL) {
        HuMemDirectFree(group->memberNext);
    }
    group->memberNo = 0;
    group->objMax = maxMemberCount;
    group->objNum = 0;
    group->memberList = HuMemDirectMallocNum(0, maxMemberCount * sizeof(OMOBJ *), 0x10000000);
    group->memberNext = HuMemDirectMallocNum(0, maxMemberCount * sizeof(u16), 0x10000000);
    for (memberIndex = 0; memberIndex < maxMemberCount; memberIndex++) {
        group->memberList[memberIndex] = NULL;
        group->memberNext[memberIndex] = memberIndex + 1;
    }
}

OMOBJ **omGetGroupMemberListEx(OMOBJMAN *objectManager, s16 groupNumber)
{
    OMOBJWORK *objectWork = objectManager->property;
    return objectWork->grpData[groupNumber].memberList;
}

void omSetStatBit(OMOBJ *object, u16 statusBits)
{
    object->stat |= statusBits;
}

void omResetStatBit(OMOBJ *object, u16 statusBits)
{
    object->stat &= ~statusBits;
}

void omSetTra(OMOBJ *object, f32 x, f32 y, f32 z)
{
    object->trans.x = x;
    object->trans.y = y;
    object->trans.z = z;
}

void omSetRot(OMOBJ *object, f32 x, f32 y, f32 z)
{
    object->rot.x = x;
    object->rot.y = y;
    object->rot.z = z;
}

void omSetSca(OMOBJ *object, f32 x, f32 y, f32 z)
{
    object->scale.x = x;
    object->scale.y = y;
    object->scale.z = z;
}

#define BLACK_SHADOW "\xFD\x01"

void omMain(void)
{
    OMOBJMAN *objMan = HuPrcCurrentGet();
    OMOBJWORK *objWork = objMan->property;
    OMOBJ *objData = objWork->objData;
    s16 objectIndex;
    omDLLDBGOut();
    while (1) {
        if (omdispinfo) {
            f32 debugScale = 1.5f;
            GXColor debugPanelColor;
            debugPanelColor.a = 96;
            debugPanelColor.r = 0;
            debugPanelColor.g = 0;
            debugPanelColor.b = 255;
            printWin(15, 31, 128 * debugScale, 48 * debugScale, &debugPanelColor);
            fontcolor = FONT_COLOR_YELLOW;
            print8(16, 32, debugScale, BLACK_SHADOW "H:%08lX(%ld)", HuMemUsedMallocSizeGet(0),
                   HuMemUsedMallocBlockGet(0));
            print8(16, 32 + (8 * debugScale), debugScale, BLACK_SHADOW "M:%08lX(%ld)",
                   HuMemUsedMallocSizeGet(2), HuMemUsedMallocBlockGet(2));
            print8(16, 32 + (16 * debugScale), debugScale, BLACK_SHADOW "OBJ:%d/%d",
                   objWork->objIdx, objWork->objMax);
            print8(16, 32 + (24 * debugScale), debugScale, BLACK_SHADOW "OVL:%ld(%ld<%ld)",
                   omovlhisidx, omcurovl, omprevovl);
            print8(16, 32 + (32 * debugScale), debugScale, BLACK_SHADOW "POL:%ld(%d)",
                   totalPolyCnted, totalMatCnted);
            print8(16, 32 + (40 * debugScale), debugScale, BLACK_SHADOW "D:%08lX(%ld)",
                   HuMemUsedMallocSizeGet(3), HuMemUsedMallocBlockGet(3));
        }
        if (HuLoadProcModeGet()) {
            HuPrcVSleep();
            continue;
        }
        objectIndex = objWork->objLast;
        while (objectIndex != -1) {
            OMOBJ *object = &objData[objectIndex];
            objectIndex = object->prev;
            if ((object->stat & (OM_STAT_FREE | OM_STAT_DEAD)) == 0) {
                if (object->objFunc != NULL && (object->stat & ((1 << 6) | 0x8 | (1 << 4))) == 0) {
                    object->objFunc(object);
                }
                if (omcurovl == -1 || objWork->objLast == -1) {
                    break;
                }
                if ((object->stat & (OM_STAT_FREE | OM_STAT_DEAD)) == 0) {
                    if ((objData[objectIndex].stat & (OM_STAT_FREE | OM_STAT_DEAD)) != 0) {
                        objectIndex = object->prev;
                    }
                    if (object->mdlId != NULL && object->mdlId[0] != -1 &&
                        !(object->stat & (1 << 8))) {
                        Hu3DModelPosSet(object->mdlId[0], object->trans.x, object->trans.y,
                                        object->trans.z);
                        Hu3DModelRotSet(object->mdlId[0], object->rot.x, object->rot.y,
                                        object->rot.z);
                        Hu3DModelScaleSet(object->mdlId[0], object->scale.x, object->scale.y,
                                          object->scale.z);
                    }
                }
            }
        }
        HuPrcVSleep();
    }
}

static void omDumpObj(OMOBJMAN *objectManager)
{
    OMOBJWORK *objectWork = objectManager->property;
    OMOBJ *objectData = objectWork->objData;
    s32 objectIndex;
    OSReport("=================== 現在登録されている OBJECT ==================\n");
    OSReport("STAT PRI GRPN MEMN PROG (TRA) (ROT) (SCA) mdlcnt mtncnt work[0] work[1] work[2] "
             "work[3] *data\n");
    for (objectIndex = 0; objectIndex < objectWork->objMax; objectIndex++) {
        OMOBJ *object = &objectData[objectIndex];
        OSReport("%04d:%04X %04X %d %d %08X (%.2f %.2f %.2f) (%.2f %.2f %.2f) (%.2f %.2f %.2f) "
                 "%d %d %08X %08X %08X %08X %08X\n",
                 object->stat, object->stat, object->prio, object->grpNo, object->mode,
                 object->objFunc, object->trans.x, object->trans.y, object->trans.z,
                 object->rot.x, object->rot.y, object->rot.z, object->scale.x, object->scale.y,
                 object->scale.z, object->mdlcnt, object->mtncnt, object->work[0],
                 object->work[1], object->work[2], object->work[3], object->data);
    }
    OSReport("================================================================\n");
}

void omAllPause(BOOL pauseFlag)
{
    OMOBJMAN *objectManager = HuPrcCurrentGet();
    OMOBJWORK *objectWork = objectManager->property;
    s32 objectIndex;
    if (pauseFlag) {
        for (objectIndex = 0; objectIndex < objectWork->objMax; objectIndex++) {
            if ((objectWork->objData[objectIndex].stat & (OM_STAT_FREE | (1 << 5))) == 0) {
                omSetStatBit(&objectWork->objData[objectIndex], (1 << 4));
            }
        }
    } else {
        for (objectIndex = 0; objectIndex < objectWork->objMax; objectIndex++) {
            if ((objectWork->objData[objectIndex].stat & (OM_STAT_FREE | (1 << 5))) == 0) {
                omResetStatBit(&objectWork->objData[objectIndex], (1 << 4));
            }
        }
    }
}

void omObjManPause(BOOL pauseFlag)
{
    OMOBJMAN *objectManager = omobjman;
    OMOBJWORK *objectWork = objectManager->property;
    s32 objectIndex;
    if (pauseFlag) {
        for (objectIndex = 0; objectIndex < objectWork->objMax; objectIndex++) {
            if ((objectWork->objData[objectIndex].stat & (OM_STAT_FREE | (1 << 7))) == 0) {
                omSetStatBit(&objectWork->objData[objectIndex], (1 << 6));
            }
        }
    } else {
        for (objectIndex = 0; objectIndex < objectWork->objMax; objectIndex++) {
            if ((objectWork->objData[objectIndex].stat & (OM_STAT_FREE | (1 << 7))) == 0) {
                omResetStatBit(&objectWork->objData[objectIndex], (1 << 6));
            }
        }
    }
}

char omPauseChk(void)
{
    if (omDBGSysKeyObj == NULL) {
        return 0;
    } else {
        return omDBGSysKeyObj->work[0] & 0x1;
    }
}

OMOVL omCurrentOvlGet(void)
{
    return omcurovl;
}
