/*
 * Minigame sequencer: runs a minigame from setup through play, results, and exit.
 *
 * Ported from the MP6 decomp's game/seqman.c.
 *
 * Authored by Claude Sonnet 5.5 - Effort: Medium
 */
#include "dolphin.h"
#include "game/audio.h"
#include "game/gamework.h"
#include "game/wipe.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/window.h"

#define SEQ_PROC_STACK 0x5000
#define SEQ_EXIT_STACK 0x3000

#define SEQ_MODE_COUNT 12
#define SEQ_HOOK_MAX 64

#define SEQ_FLAG_PRACTICE 0x10010 /* _CheckFlag: record display is skipped */
#define SEQ_FLAG_FADEOUT 0x30002  /* _CheckFlag: both outcomes make the same wipe */

typedef struct MgSeqModeHook_s {
    u16 mode;       /* MGSEQMODE to run on, or 0xFFFF when reset. */
    MGSEQFUNC func; /* Callback. */
} MGSEQMODEHOOK;

typedef struct MgSeqWork_s {
    /* 0x000 */ MGSEQPARAM param;
    /* 0x028 */ MGTIMER *timer;
    /* 0x02C */ u16 stat; /* MGSEQ_STAT_* */
    /* 0x02E */ u16 unk2E;
    /* 0x030 */ u16 mode; /* MGSEQMODE */
    /* 0x032 */ u16 unk32;
    /* 0x034 */ s32 record;
    /* 0x038 */ s16 winner[8]; /* Character numbers; -1 = none, 0x100 = unused (4 player). */
    /* 0x048 */ s16 modeDelay[SEQ_MODE_COUNT];
    /* 0x060 */ u16 hookCount;
    /* 0x064 */ MGSEQMODEHOOK hook[SEQ_HOOK_MAX];
    /* 0x264 */ s32 unk264;
} MGSEQWORK;

static void SeqMain(void);
static void SeqExit(void);
static void SeqCallModeHook(s16 mode, s16 frame);
static void SeqSetTimerPos(s32 pos, MGTIMER *timer);

static s16 defModeDelayTbl[SEQ_MODE_COUNT] = { -1, -1, 240, -1, -1, -1, -1, 240, 210, 60, -1, -1 };

static MGSEQWORK SeqManWork;
/* Declared in reverse: .sbss is emitted in reverse declaration order. */
static HUPROCESS *SeqProc;
static u32 SeqFrameNo;
static s16 TimerGMesId;

void MgSeqCreate(MGSEQPARAM *param)
{
    MgSeqCreatePrio(param, 100);
}

void MgSeqCreatePrio(MGSEQPARAM *param, s32 prio)
{
    s16 i;

    SeqManWork.param = *param;
    SeqManWork.stat = 0;
    SeqManWork.unk32 = 0;
    SeqManWork.mode = 0;
    SeqManWork.timer = NULL;
    SeqManWork.hookCount = 0;
    for (i = 0; i < SEQ_MODE_COUNT; i++) {
        if (defModeDelayTbl[i] == -1) {
            SeqManWork.modeDelay[i] = -1;
        } else {
            SeqManWork.modeDelay[i] = (s32)(f64)defModeDelayTbl[i];
        }
    }
    SeqProc = HuPrcChildCreate(SeqMain, prio, SEQ_PROC_STACK, 0, HuPrcCurrentGet());
    HuPrcChildCreate(SeqExit, prio, SEQ_EXIT_STACK, 0, SeqProc);
    TimerGMesId = -1;
}

void MgSeqKill(void)
{
    SeqManWork.mode = 0;
    HuPrcKill(SeqProc);
}

/* Child process: steps through every phase, calling the phase callback and registered hooks. */
static void SeqMain(void)
{
    s32 delay;
    MGSEQFUNC func;
    s16 none = -1;

    do {
        if (SeqManWork.mode == MGSEQ_MODE_NONE) {
            SeqManWork.mode = MGSEQ_MODE_INIT;
            delay = 0;
            if (SeqManWork.modeDelay[MGSEQ_MODE_INIT] == -1) {
                SeqManWork.stat |= MGSEQ_STAT_HOLD;
            } else {
                delay = SeqManWork.modeDelay[MGSEQ_MODE_INIT];
            }
            SeqFrameNo = 0;
            while (SeqFrameNo < delay || (SeqManWork.stat & MGSEQ_STAT_HOLD)) {
                if (SeqManWork.param.init) {
                    func = SeqManWork.param.init;
                    func(SeqManWork.mode, SeqFrameNo);
                }
                SeqCallModeHook(SeqManWork.mode, SeqFrameNo);
                if (SeqManWork.stat & MGSEQ_STAT_NEXT) {
                    SeqManWork.stat &= ~MGSEQ_STAT_NEXT;
                    break;
                }
                HuPrcVSleep();
                if (SeqManWork.stat & MGSEQ_STAT_NEXT) {
                    SeqManWork.stat &= ~MGSEQ_STAT_NEXT;
                    break;
                }
                SeqFrameNo++;
            }
        }
        SeqManWork.stat &= ~MGSEQ_STAT_HOLD;
        if (SeqManWork.mode == MGSEQ_MODE_INIT || SeqManWork.mode == MGSEQ_MODE_FADEIN) {
            SeqManWork.mode = MGSEQ_MODE_FADEIN;
            if (!(SeqManWork.stat & MGSEQ_STAT_NOFADEIN)) {
                WipeCreate(1, 5, 60);
            }
            delay = 0;
            if (SeqManWork.modeDelay[MGSEQ_MODE_FADEIN] == -1) {
                SeqManWork.stat |= MGSEQ_STAT_HOLD;
            } else {
                delay = SeqManWork.modeDelay[MGSEQ_MODE_FADEIN];
            }
            SeqFrameNo = 0;
            while (SeqFrameNo < delay || (SeqManWork.stat & MGSEQ_STAT_HOLD)) {
                if (SeqManWork.param.fadeIn) {
                    func = SeqManWork.param.fadeIn;
                    func(SeqManWork.mode, SeqFrameNo);
                }
                SeqCallModeHook(SeqManWork.mode, SeqFrameNo);
                if (SeqManWork.stat & MGSEQ_STAT_NEXT) {
                    SeqManWork.stat &= ~MGSEQ_STAT_NEXT;
                    break;
                }
                HuPrcVSleep();
                SeqFrameNo++;
            }
        }
        SeqManWork.stat &= ~MGSEQ_STAT_HOLD;
        if (SeqManWork.mode == MGSEQ_MODE_FADEIN || SeqManWork.mode == MGSEQ_MODE_START) {
            SeqManWork.mode = MGSEQ_MODE_START;
            TimerGMesId = GMesCreate(2, 0);
            if (SeqManWork.param.maxTime != 0 && SeqManWork.param.maxTime != 300) {
                SeqManWork.timer = MgTimerCreate(MGTIMER_POS_TOP);
                MgTimerParamSet(SeqManWork.timer, SeqManWork.param.maxTime * 60, 0, 0);
                SeqSetTimerPos(SeqManWork.param.timerPos, SeqManWork.timer);
            }
            SeqFrameNo = 0;
            while (GMesStatGet(TimerGMesId)) {
                if (SeqManWork.param.start) {
                    func = SeqManWork.param.start;
                    func(SeqManWork.mode, SeqFrameNo);
                }
                SeqCallModeHook(SeqManWork.mode, SeqFrameNo);
                if (SeqManWork.stat & MGSEQ_STAT_NEXT) {
                    SeqManWork.stat &= ~MGSEQ_STAT_NEXT;
                    break;
                }
                HuPrcVSleep();
                SeqFrameNo++;
            }
            if (SeqManWork.timer) {
                MgTimerModeOnSet(SeqManWork.timer, 1);
            }
            SeqFrameNo = 0;
            SeqCallModeHook(MGSEQ_MODE_START_END, SeqFrameNo);
        }
        SeqManWork.stat &= ~MGSEQ_STAT_HOLD;
        if (SeqManWork.mode == MGSEQ_MODE_START || SeqManWork.mode == MGSEQ_MODE_MAIN) {
            SeqManWork.mode = MGSEQ_MODE_MAIN;
            SeqFrameNo = 0;
            while (1) {
                if (SeqManWork.param.main) {
                    func = SeqManWork.param.main;
                    func(SeqManWork.mode, SeqFrameNo);
                }
                SeqCallModeHook(SeqManWork.mode, SeqFrameNo);
                if (SeqManWork.param.maxTime == 300 && SeqFrameNo == 16200) {
                    /* 300 means: wait 270 seconds, then show a 30 second timer. */
                    SeqManWork.timer = MgTimerCreate(MGTIMER_POS_TOP);
                    MgTimerParamSet(SeqManWork.timer, 1800, 0, 0);
                    SeqSetTimerPos(SeqManWork.param.timerPos, SeqManWork.timer);
                    MgTimerModeOnSet(SeqManWork.timer, 1);
                }
                if ((SeqManWork.timer && MgTimerDoneCheck(SeqManWork.timer))
                    || (SeqManWork.stat & MGSEQ_STAT_NEXT)) {
                    HuPrcVSleep();
                    SeqManWork.stat &= ~MGSEQ_STAT_NEXT;
                    break;
                }
                HuPrcVSleep();
                SeqFrameNo++;
            }
        }
        if (SeqManWork.timer) {
            MgTimerModeOffSet(SeqManWork.timer);
        }
        SeqManWork.stat &= ~MGSEQ_STAT_HOLD;
        if (SeqManWork.mode == MGSEQ_MODE_MAIN || SeqManWork.mode == MGSEQ_MODE_FINISH) {
            SeqManWork.mode = MGSEQ_MODE_FINISH;
            TimerGMesId = GMesCreate(2, 1);
            SeqFrameNo = 0;
            while (GMesStatGet(TimerGMesId)) {
                if (SeqManWork.param.finish) {
                    func = SeqManWork.param.finish;
                    func(SeqManWork.mode, SeqFrameNo);
                }
                SeqCallModeHook(SeqManWork.mode, SeqFrameNo);
                if (SeqManWork.stat & MGSEQ_STAT_NEXT) {
                    SeqManWork.stat &= ~MGSEQ_STAT_NEXT;
                    break;
                }
                HuPrcVSleep();
                SeqFrameNo++;
            }
        }
        if (SeqManWork.timer) {
            /* Stop a still-live timer and forget it. */
            if (SeqManWork.timer->stopF == 0) {
                SeqManWork.timer->stopF = 1;
                SeqManWork.timer->mode = 1;
            }
            SeqManWork.timer = NULL;
        }
        SeqManWork.stat &= ~MGSEQ_STAT_HOLD;
        if (SeqManWork.mode == MGSEQ_MODE_FINISH || SeqManWork.mode == MGSEQ_MODE_PREWIN) {
            /* A short FINISH carries its frame count into PREWIN. */
            if (SeqManWork.mode != MGSEQ_MODE_FINISH || SeqFrameNo >= 90) {
                SeqFrameNo = 0;
            }
            SeqManWork.mode = MGSEQ_MODE_PREWIN;
            delay = 0;
            if (SeqManWork.modeDelay[MGSEQ_MODE_PREWIN] == -1) {
                SeqManWork.stat |= MGSEQ_STAT_HOLD;
            } else {
                delay = SeqManWork.modeDelay[MGSEQ_MODE_PREWIN];
            }
            while (SeqFrameNo < delay || (SeqManWork.stat & MGSEQ_STAT_HOLD)) {
                if (SeqManWork.param.preWin) {
                    func = SeqManWork.param.preWin;
                    func(SeqManWork.mode, SeqFrameNo);
                }
                SeqCallModeHook(SeqManWork.mode, SeqFrameNo);
                if ((SeqManWork.stat & MGSEQ_STAT_RECORD) && SeqFrameNo == 90) {
                    /* Showing a record stretches the default 210 frame delay to 270. */
                    if (delay == (s32)(f64)defModeDelayTbl[MGSEQ_MODE_PREWIN]) {
                        delay = 270;
                    }
                    GMesCreate(14, SeqManWork.record);
                    HuAudJinglePlay(0x67);
                }
                if (SeqManWork.stat & MGSEQ_STAT_NEXT) {
                    SeqManWork.stat &= ~MGSEQ_STAT_NEXT;
                    break;
                }
                HuPrcVSleep();
                SeqFrameNo++;
            }
        }
        SeqManWork.stat &= ~MGSEQ_STAT_HOLD;
        if (SeqManWork.mode == MGSEQ_MODE_PREWIN || SeqManWork.mode == MGSEQ_MODE_WINNER) {
            SeqManWork.mode = MGSEQ_MODE_WINNER;
            if (SeqManWork.stat & MGSEQ_STAT_WINNER) {
                if (SeqManWork.winner[4] == 0x100) {
                    if (SeqManWork.winner[0] == -1 && SeqManWork.winner[1] == -1
                        && SeqManWork.winner[2] == -1 && SeqManWork.winner[3] == -1) {
                        GMesCreate(2, 2);
                        HuAudJinglePlay(0x6A);
                    } else {
                        GMesCreate(4, 3, SeqManWork.winner[0], SeqManWork.winner[1],
                                   SeqManWork.winner[2], SeqManWork.winner[3], none,
                                   none, none, none);
                        HuAudJinglePlay(0x68);
                    }
                } else {
                    if (SeqManWork.winner[0] == -1 && SeqManWork.winner[1] == -1
                        && SeqManWork.winner[2] == -1 && SeqManWork.winner[3] == -1
                        && SeqManWork.winner[4] == -1 && SeqManWork.winner[5] == -1
                        && SeqManWork.winner[6] == -1 && SeqManWork.winner[7] == -1) {
                        GMesCreate(2, 2);
                        HuAudJinglePlay(0x6A);
                    } else {
                        GMesCreate(4, 3, SeqManWork.winner[0], SeqManWork.winner[1],
                                   SeqManWork.winner[2], SeqManWork.winner[3], SeqManWork.winner[4],
                                   SeqManWork.winner[5], SeqManWork.winner[6], SeqManWork.winner[7]);
                        HuAudJinglePlay(0x68);
                    }
                }
            }
            delay = 0;
            if (SeqManWork.modeDelay[MGSEQ_MODE_WINNER] == -1) {
                SeqManWork.stat |= MGSEQ_STAT_HOLD;
            } else {
                delay = SeqManWork.modeDelay[MGSEQ_MODE_WINNER];
            }
            SeqFrameNo = 0;
            while (SeqFrameNo < delay || (SeqManWork.stat & MGSEQ_STAT_HOLD)) {
                if (SeqManWork.param.winner) {
                    func = SeqManWork.param.winner;
                    func(SeqManWork.mode, SeqFrameNo);
                }
                SeqCallModeHook(SeqManWork.mode, SeqFrameNo);
                if (SeqManWork.stat & MGSEQ_STAT_NEXT) {
                    SeqManWork.stat &= ~MGSEQ_STAT_NEXT;
                    break;
                }
                HuPrcVSleep();
                SeqFrameNo++;
            }
        }
        SeqManWork.stat &= ~MGSEQ_STAT_HOLD;
        if (SeqManWork.mode == MGSEQ_MODE_WINNER || SeqManWork.mode == MGSEQ_MODE_FADEOUT) {
            SeqManWork.mode = MGSEQ_MODE_FADEOUT;
            delay = 0;
            if (SeqManWork.modeDelay[MGSEQ_MODE_FADEOUT] == -1) {
                SeqManWork.stat |= MGSEQ_STAT_HOLD;
            } else {
                delay = SeqManWork.modeDelay[MGSEQ_MODE_FADEOUT];
            }
            if (!(SeqManWork.stat & MGSEQ_STAT_NOFADEOUT)) {
                if (!_CheckFlag(SEQ_FLAG_FADEOUT)) {
                    WipeCreate(2, 0, delay);
                } else {
                    WipeCreate(2, 0, delay);
                }
                HuAudFadeOut(1000);
            }
            SeqFrameNo = 0;
            while (SeqFrameNo < delay || (SeqManWork.stat & MGSEQ_STAT_HOLD)) {
                if (SeqManWork.param.fadeOut) {
                    func = SeqManWork.param.fadeOut;
                    func(SeqManWork.mode, SeqFrameNo);
                }
                SeqCallModeHook(SeqManWork.mode, SeqFrameNo);
                if (SeqManWork.stat & MGSEQ_STAT_NEXT) {
                    SeqManWork.stat &= ~MGSEQ_STAT_NEXT;
                    break;
                }
                HuPrcVSleep();
                SeqFrameNo++;
            }
        }
    } while (SeqManWork.mode != MGSEQ_MODE_FADEOUT && SeqManWork.mode != MGSEQ_MODE_CLOSE);
    SeqManWork.mode = MGSEQ_MODE_CLOSE;
    SeqFrameNo = 0;
    if (SeqManWork.param.close) {
        func = SeqManWork.param.close;
        func(SeqManWork.mode, SeqFrameNo);
    }
    SeqCallModeHook(SeqManWork.mode, SeqFrameNo);
    omOvlReturnEx(1, 1);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Child process: when the system requests exit, fade out and run the close hooks. */
static void SeqExit(void)
{
    MGSEQFUNC func;

    while (omSysExitReq == 0) {
        HuPrcVSleep();
    }
    WipeCreate(2, 0, 60);
    HuAudFadeOut(1000);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    if (SeqManWork.param.close) {
        func = SeqManWork.param.close;
        func(MGSEQ_MODE_EXIT, 0);
    }
    SeqCallModeHook(MGSEQ_MODE_EXIT, 0);
    omOvlReturnEx(1, 1);
    HuPrcKill(SeqProc);
    while (1) {
        HuPrcVSleep();
    }
}

static void SeqCallModeHook(s16 mode, s16 frame)
{
    s16 i;
    MGSEQFUNC func;

    for (i = 0; i < SeqManWork.hookCount; i++) {
        if (SeqManWork.hook[i].mode == mode) {
            func = SeqManWork.hook[i].func;
            func(mode, frame);
        }
    }
}

static void SeqSetTimerPos(s32 pos, MGTIMER *timer)
{
    switch (pos) {
        case MGTIMER_POS_BOTTOM:
            MgTimerPosSet(timer, 288.0f, 419.0f);
            break;
        case MGTIMER_POS_RIGHT:
            MgTimerPosSet(timer, 524.0f, 61.0f);
            break;
        case MGTIMER_POS_LEFT:
            MgTimerPosSet(timer, 52.0f, 61.0f);
            break;
    }
}

u32 MgSeqModeGet(void)
{
    return SeqManWork.mode;
}

u32 MgSeqModeNext(void)
{
    SeqManWork.stat |= MGSEQ_STAT_NEXT;
    return SeqManWork.mode;
}

u32 MgSeqModeSet(u32 mode)
{
    if (mode > MGSEQ_MODE_CLOSE) {
        mode = MGSEQ_MODE_CLOSE;
    }
    SeqManWork.mode = mode;
    SeqManWork.stat |= MGSEQ_STAT_NEXT;
    return SeqManWork.mode;
}

u16 MgSeqModeChangeOff(void)
{
    SeqManWork.stat |= MGSEQ_STAT_HOLD;
    return SeqManWork.stat;
}

u16 MgSeqModeChangeOn(void)
{
    SeqManWork.stat &= ~MGSEQ_STAT_HOLD;
    return SeqManWork.stat;
}

s32 MgSeqTimerValueGet(void)
{
    if (!SeqManWork.timer) {
        return SeqManWork.param.maxTime * 60;
    }
    return MgTimerValueGet(SeqManWork.timer);
}

void MgSeqRecordSet(s32 record)
{
    if (!_CheckFlag(SEQ_FLAG_PRACTICE)) {
        SeqManWork.stat |= MGSEQ_STAT_RECORD;
        SeqManWork.record = record;
    }
}

u16 MgSeqStatGet(void)
{
    return SeqManWork.stat;
}

u16 MgSeqWinSet(s16 win0, s16 win1, s16 win2, s16 win3)
{
    SeqManWork.winner[0] = win0;
    SeqManWork.winner[1] = win1;
    SeqManWork.winner[2] = win2;
    SeqManWork.winner[3] = win3;
    SeqManWork.winner[4] = 0x100;
    SeqManWork.winner[5] = 0x100;
    SeqManWork.winner[6] = 0x100;
    SeqManWork.winner[7] = 0x100;
    SeqManWork.stat |= MGSEQ_STAT_WINNER;
    return SeqManWork.stat;
}

u16 MgSeq8PWinSet(s16 win0, s16 win1, s16 win2, s16 win3, s16 win4, s16 win5, s16 win6, s16 win7)
{
    SeqManWork.winner[0] = win0;
    SeqManWork.winner[1] = win1;
    SeqManWork.winner[2] = win2;
    SeqManWork.winner[3] = win3;
    SeqManWork.winner[4] = win4;
    SeqManWork.winner[5] = win5;
    SeqManWork.winner[6] = win6;
    SeqManWork.winner[7] = win7;
    SeqManWork.stat |= MGSEQ_STAT_WINNER;
    return SeqManWork.stat;
}

u16 MgSeqDrawSet(void)
{
    SeqManWork.winner[0] = SeqManWork.winner[1] = SeqManWork.winner[2] = SeqManWork.winner[3]
        = SeqManWork.winner[4] = SeqManWork.winner[5] = SeqManWork.winner[6]
        = SeqManWork.winner[7] = -1;
    SeqManWork.stat |= MGSEQ_STAT_WINNER;
    return SeqManWork.stat;
}

void fn_80076948(void)
{
    SeqManWork.stat |= MGSEQ_STAT_UNK4;
}

void MgSeqModeDelaySet(s16 mode, s16 delay)
{
    if (mode < 0 || mode >= SEQ_MODE_COUNT) {
        return;
    }
    SeqManWork.modeDelay[mode] = delay;
}

s32 MgSeqModeHookAdd(s16 mode, MGSEQFUNC func)
{
    if (mode < 0 || mode >= SEQ_MODE_COUNT || SeqManWork.hookCount >= SEQ_HOOK_MAX) {
        return -1;
    }
    SeqManWork.hook[SeqManWork.hookCount].mode = mode;
    SeqManWork.hook[SeqManWork.hookCount].func = func;
    SeqManWork.hookCount++;
    return SeqManWork.hookCount - 1;
}

void MgSeqModeHookReset(s16 slot)
{
    SeqManWork.hook[slot].mode = -1;
}

u32 MgSeqFrameNoGet(void)
{
    return SeqFrameNo;
}

void MgSeqFrameNoSet(u32 frame)
{
    SeqFrameNo = frame;
}

s16 MgSeqTimerGMesIDGet(void)
{
    return TimerGMesId;
}

void MgSeqTimerKill(s16 maxTime)
{
    if (SeqManWork.timer) {
        MgTimerKill(SeqManWork.timer);
    }
    SeqManWork.timer = NULL;
    SeqManWork.param.maxTime = maxTime;
}

void MgSeqStatSet(u16 mask)
{
    SeqManWork.stat |= mask;
}

void MgSeqStatReset(u16 mask)
{
    SeqManWork.stat &= ~mask;
}
