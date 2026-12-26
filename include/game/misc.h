#ifndef _GAME_MISC_H
#define _GAME_MISC_H

/* Small engine APIs used by minigames: data, memory, random, pad, wipe. */
#include "dolphin.h"
#include "game/memory.h"

void *HuDataSelHeapReadNum(int dataNum, s32 num, HEAPID heap);

extern u32 GlobalCounter;
u32 HuMemMemoryKeyGet(void *ptr);
s16 HuLoadProcModeGet(void);

u32 frandom(u32 seed);
f32 frandf(void);
int rand8(void);
s32 frandmod(s32 n);
/* m776Dll had no prototype in scope: the player number is passed unextended (lwz, no extsh)
   and the unused int result takes a temp number (fn_1_BE94). K&R int stands for the missing prototype. */
#ifdef M776DLL_IMPL
int omVibrate();
#else
void omVibrate(s16 playerNo, s16 maxTime, s16 offTime, s16 onTime);
#endif

extern u16 HuPadBtn[4];
extern u16 HuPadBtnDown[4];
extern s8 HuPadStkX[4];
extern s8 HuPadStkY[4];
extern s8 HuPadSubStkX[4];
extern s8 HuPadSubStkY[4];

#endif
