#include "dolphin.h"
#include "game/armem.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"

extern OMOBJMAN *MBObjMan;
extern s32 MBObjCullNum;
extern s32 MBObjCullDispNum;

extern void MBPadInit(void);
extern void MBPadRead(void);
extern s32 MBPauseStartCheck(void);
extern void MBPauseCreate(s32 pauseNo);
extern void MBPauseFlagReset(void);

static s32 KillDummyF;
s32 MBObjCullDispNum;
s32 MBObjCullNum;
static s32 KillF;
static s32 KillSendF;
static HUPROCESS *PauseWatchProc;

static void PauseWatchMain(void);
static void DestroyPauseWatch(void);

void MBPauseWatchCreate(void)
{
    PauseWatchProc = HuPrcCreate(PauseWatchMain, 0x2013, 0x2000, 0);
    HuPrcSetStat(PauseWatchProc, 0xC);
    HuPrcDestructorSet2(PauseWatchProc, DestroyPauseWatch);
    KillF = 0;
    KillSendF = 0;
    MBPadInit();
}

static void PauseWatchMain(void)
{
    OMOBJWORK *work;
    s32 pauseNo;
    s32 i;

    while (!KillSendF && !omSysExitReq) {
        pauseNo = MBPauseStartCheck();
        if (pauseNo >= 0) {
            MBPauseCreate(pauseNo);
        }
        MBPadRead();
        MBObjCullNum = 0;
        MBObjCullDispNum = 0;
        HuPrcVSleep();
    }
    KillF = 1;
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    while (HuARDMACheck()) {
        HuPrcVSleep();
    }
    HuPrcResetStat(MBObjMan, 2);
    work = MBObjMan->property;
    for (i = 0; i < work->objMax; i++) {
        if (!(work->objData[i].stat & 0x21)) {
            omResetStatBit(&work->objData[i], 0x10);
        }
    }
    MBPauseFlagReset();
    HuPrcVSleep();
    omSysPauseCtrl(0);
    HuPrcAllPause(0);
    Hu3DPauseSet(0);
    HuSprPauseSet(0);
    HuPrcKill(MBObjMan);
    HuPrcEnd();
}

static void DestroyPauseWatch(void)
{
    PauseWatchProc = NULL;
}

void MBPauseWatchStop(void)
{
    KillSendF = 1;
}

s32 MBKillCheck(void)
{
    return KillF;
}

HUPROCESS *MBPauseWatchProcGet(void)
{
    return PauseWatchProc;
}
