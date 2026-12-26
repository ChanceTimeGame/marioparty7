#ifndef _GAME_MGSEQ_H
#define _GAME_MGSEQ_H

/* Minigame phase sequencer (seqman.c), plus the minigame timer API it drives. */
#include "dolphin.h"
#include "game/mgtimer.h"

typedef void (*MGSEQFUNC)(s16 mode, s16 frame);

/* Phases the sequencer walks through. MgSeqModeGet returns one of these. */
typedef enum MgSeqMode_e {
    MGSEQ_MODE_NONE = 0,
    MGSEQ_MODE_INIT = 1,
    MGSEQ_MODE_FADEIN = 2,
    MGSEQ_MODE_START = 3,
    MGSEQ_MODE_START_END = 4, /* Only seen by registered mode hooks. */
    MGSEQ_MODE_MAIN = 5,
    MGSEQ_MODE_FINISH = 6,
    MGSEQ_MODE_PREWIN = 7,
    MGSEQ_MODE_WINNER = 8,
    MGSEQ_MODE_FADEOUT = 9,
    MGSEQ_MODE_CLOSE = 10,
    MGSEQ_MODE_EXIT = 11 /* Only seen by hooks, when the system requests exit. */
} MGSEQMODE;

/* MgSeqStatGet bits. */
#define MGSEQ_STAT_NEXT (1 << 0)     /* Request the next phase. */
#define MGSEQ_STAT_HOLD (1 << 1)     /* Keep the phase running past its delay. */
#define MGSEQ_STAT_RECORD (1 << 2)   /* Show a record message in PREWIN. */
#define MGSEQ_STAT_WINNER (1 << 3)   /* Show a winner/draw message in WINNER. */
#define MGSEQ_STAT_UNK4 (1 << 4)     /* Set by fn_80076948, never read here. */
#define MGSEQ_STAT_NOFADEIN (1 << 5) /* Skip the fade-in wipe. */
#define MGSEQ_STAT_NOFADEOUT (1 << 6) /* Skip the fade-out wipe and audio fade. */

/* Timer placement (MGSEQPARAM.timerPos). */
#define MGTIMER_POS_TOP 0
#define MGTIMER_POS_BOTTOM 1
#define MGTIMER_POS_RIGHT 2
#define MGTIMER_POS_LEFT 3

typedef struct MgSeqParam_s {
    /* 0x00 */ s16 maxTime; /* Seconds; 0 = no timer, 300 = 30 s timer after 270 s. */
    /* 0x02 */ u8 timerPos;
    /* 0x04 */ MGSEQFUNC init;
    /* 0x08 */ MGSEQFUNC fadeIn;
    /* 0x0C */ MGSEQFUNC start;
    /* 0x10 */ MGSEQFUNC main;
    /* 0x14 */ MGSEQFUNC finish;
    /* 0x18 */ MGSEQFUNC preWin;
    /* 0x1C */ MGSEQFUNC winner;
    /* 0x20 */ MGSEQFUNC fadeOut;
    /* 0x24 */ MGSEQFUNC close;
} MGSEQPARAM;

void MgSeqCreate(MGSEQPARAM *param);
void MgSeqCreatePrio(MGSEQPARAM *param, s32 prio);
void MgSeqKill(void);
u32 MgSeqModeGet(void);
u32 MgSeqModeNext(void);
u32 MgSeqModeSet(u32 mode);
u16 MgSeqModeChangeOff(void);
u16 MgSeqModeChangeOn(void);
s32 MgSeqTimerValueGet(void);
void MgSeqRecordSet(s32 record);
u16 MgSeqStatGet(void);
u16 MgSeqWinSet(s16 win0, s16 win1, s16 win2, s16 win3);
u16 MgSeq8PWinSet(s16 win0, s16 win1, s16 win2, s16 win3, s16 win4, s16 win5, s16 win6, s16 win7);
u16 MgSeqDrawSet(void);
void fn_80076948(void);
void MgSeqModeDelaySet(s16 mode, s16 delay);
s32 MgSeqModeHookAdd(s16 mode, MGSEQFUNC func);
void MgSeqModeHookReset(s16 slot);
u32 MgSeqFrameNoGet(void);
void MgSeqFrameNoSet(u32 frame);
s16 MgSeqTimerGMesIDGet(void);
void MgSeqTimerKill(s16 maxTime);
void MgSeqStatSet(u16 mask);
void MgSeqStatReset(u16 mask);


#endif
