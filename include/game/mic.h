#ifndef _GAME_MIC_H
#define _GAME_MIC_H

/* Microphone (voice recognition) API. Names from MP7 DOL symbols; reconciled with MP6 game/mic.h. */
#include "dolphin.h"

typedef struct MCResponseEntry_s {
    u16 score; /* Recognition score for this candidate. */
    s16 count; /* Number of recognized words in result. */
    s16 *result; /* Word indices in shared speech storage, or the pad window process's selected value. */
} MCResponseEntry_s;

typedef struct MCResponse_s {
    s16 status; /* Zero for success; negative values report errors, cancellation, timeout or no result. */
    u16 score; /* Recognition score of the first candidate. */
    s16 count; /* Number of recognized words in the first candidate. */
    s16 *result; /* Word indices of the first candidate. */
    s32 word; /* First speech-word index, a one-based pad-choice value, or -1 when unavailable. */
    MCResponseEntry_s entry[10]; /* Candidates in recognition rank order. */
} MCResponse_s;

typedef void (*MCResponseCallback)(MCResponse_s *response);

/* Older names kept for existing callers (minigame RELs). */
typedef MCResponseEntry_s HUMCNBEST;
typedef MCResponse_s HUMCRESULT;
typedef MCResponseCallback HUMCLISTENER;

s32 HuMCInit(s16 mountResult);
void HuMCSysInit(void);
void HuMCClose(void);
s16 HuMCContextCreate(char *path);
void HuMCContextKill(s16 contextId);
void HuMCConfThresholdSet(u32 threshold);
s32 HuMCContextSet(s16 contextId);
s32 HuMCStatGet(void);
int HuMCResponseGet2(void);
s32 HuMCContextCallbackSet(s16 contextId, MCResponseCallback responseCallback);
int HuMCResponseGet(void);
MCResponse_s *HuMCCurResponseGet(void);
s32 HuMCButtonGet(void);
s32 HuMCButtonDownGet(void);
s32 HuMCProbe(s32 channel);
s32 HuMCMount(s32 channel);
void HuMCShiftsSet(u32 shifts);
void HuMicSprCreate(f32 x, f32 y);
void HuMicSprKill(void);
s32 HuMCMicGet(void);
void HuMCMicSet(s32 micChoice);
void HuMCSelWinCreate(f32 x, f32 y);
void HuMCSelWinKill(void);
s32 HuMCSelWinItemRandSet(s32 messageBase, s16 itemCount, s16 fixedItem, s16 shownCount, s16 padNo);
s32 HuMCSelWinItemSet(s32 messageBase, s16 itemCount, s16 padNo);
BOOL HuMCSelWinCheck(void);
int HuMCSelModeGet(void);
void HuMCSelModeSet(s16 requestedState);
void HuMCSelWinContextSet(s16 contextId, MCResponseCallback responseCallback, u8 padNo);
void HuMCSelWinContextKill(void);
void HuMCSelAnswerTimeSet(f32 seconds);
f32 HuMCSelAnswerTimeGet(void);
int HuMCSelWinChoiceGet(void);
void HuMCListenerCreate(s16 contextId, MCResponseCallback responseCallback, u8 padNo);
void HuMCListenerKill(void);
void HuMCSessionSet(s16 playerIndex);
void HuMCSessionClose(void);
void HuMCSessionKill(s16 playerIndex);
s32 HuMCUnkResponseCheck(void);
s32 HuMCNewResponseGet(s32 messageBase);
void HuMCSessionExportReset(void);
void HuMCPeriodicProc(void);
u32 heap_Open(u32 *heapHandle);
u32 heap_Close(void);
void *heap_Alloc(void *heapHandle, u32 byteCount);
void *heap_Calloc(void *heapHandle, u32 elementCount, u32 elementSize);
void *heap_Realloc(void *heapHandle, void *existingBlock, u32 byteCount);
void heap_Free(void *heapHandle, void *block);
void HuMCVolSampleCreate(void);
s32 HuMCVolGet(s32 minDb, u32 scale);
int HuMCThreadPriSet(s32 priority);

#endif
