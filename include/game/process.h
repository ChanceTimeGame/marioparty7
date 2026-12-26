#ifndef _GAME_PROCESS_H
#define _GAME_PROCESS_H

#include "dolphin/types.h"
#include "game/jmp.h"

typedef struct HuProcess_s HUPROCESS;

/* Scheduled coroutine. Size 0x130. */
struct HuProcess_s {
    /* 0x00 */ HUPROCESS *next;
    /* 0x04 */ HUPROCESS *prev;
    /* 0x08 */ HUPROCESS *child;
    /* 0x0C */ HUPROCESS *parent;
    /* 0x10 */ HUPROCESS *nextChild;
    /* 0x14 */ HUPROCESS *firstChild;
    /* 0x18 */ void *heap;
    /* 0x1C */ u16 exec;
    /* 0x1E */ u16 stat;
    /* 0x20 */ u16 prio;
    /* 0x24 */ s32 sleep;
    /* 0x28 */ u32 spBase;
    /* 0x30 */ jmp_buf jump;
    /* 0x128 */ void (*destructor)(void);
    /* 0x12C */ void *property;
};

void HuPrcInit(void);
HUPROCESS *HuPrcCreate(void (*func)(void), u16 prio, u32 stackSize, s32 extraSize);
void HuPrcChildLink(HUPROCESS *parent, HUPROCESS *child);
void HuPrcChildUnlink(HUPROCESS *process);
HUPROCESS *HuPrcChildCreate(void (*func)(void), u16 prio, u32 stackSize, s32 extraSize, HUPROCESS *parent);
void HuPrcChildWatch(void);
HUPROCESS *HuPrcCurrentGet(void);
s32 HuPrcKill(HUPROCESS *process);
void HuPrcChildKill(HUPROCESS *process);
void HuPrcEnd(void);
void HuPrcSleep(s32 time);
void HuPrcVSleep(); /* unprototyped as in MP6: board/mgcall.c calls HuPrcVSleep(10) */
void HuPrcWakeup(HUPROCESS *process);
void HuPrcDestructorSet2(HUPROCESS *process, void (*func)(void));
void HuPrcDestructorSet(void (*func)(void));
void HuPrcCall(s32 tick);
void *HuPrcMemAlloc(s32 size);
void HuPrcMemFree(void *ptr);
void HuPrcSetStat(HUPROCESS *process, u16 value);
void HuPrcResetStat(HUPROCESS *process, u16 value);
void HuPrcAllPause(s32 flag);
void HuPrcAllUPause(s32 flag);

#endif
