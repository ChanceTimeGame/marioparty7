#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"

/* Thread wrapper class: the game runs on its own OS thread and hands control back and forth with a semaphore. */

struct ThreadObj_s;
typedef struct ThreadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*run)(struct ThreadObj_s *obj, s32 arg);
} THREADVTBL;

typedef struct ThreadObj_s {
    /* 0x000 */ THREADVTBL *vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;

extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);
extern void *fn_1_12F30(u32 size);
extern void OSPanic(const char *file, int line, const char *msg, ...);
extern u8 lbl_1_bss_A78;
extern char lbl_1_data_1710[];
extern char lbl_1_data_1771[];
extern void *lbl_1_data_1700[];

/* The OSThread followed by the allocated stack block. */
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;

void *ThreadEntry(THREADOBJ *obj);
CTHREAD *fn_1_27454(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 stackSize, s32 prio, u16 attr);
CTHREAD *fn_1_274DC(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_27558(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
void fn_1_27848(u32 *stack, s32 words);
s32 fn_1_277D4(u32 *buf, s32 mode);

void ThreadBaseNop(void)
{
}

OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* Thread wrapper ctor: vtable data_1700, thread on a heap stack, semaphore at 0. */
THREADOBJ *fn_1_271EC(THREADOBJ *obj, u32 volatile stackSize)
{
    OSPriority prio;

    obj->vtbl = (THREADVTBL *)lbl_1_data_1700;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_27454((CTHREAD *)&obj->thread, ThreadEntry, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

u8 ThreadIsTerminated(THREADOBJ *obj)
{
    OSThread *thread = &obj->thread;

    return OSIsThreadTerminated(thread) != 0;
}

s32 ThreadResume(THREADOBJ *obj, s32 arg)
{
    OSThread *thread = &obj->thread;

    if (OSIsThreadTerminated(thread)) {
        return obj->result;
    }
    obj->result = arg;
    {
        OSThread *t2 = &obj->thread;
        u8 *sem;

        OSResumeThread(t2);
        sem = obj->sem;
        OSWaitSemaphore(sem);
    }
    return obj->result;
}

s32 ThreadYield(THREADOBJ *obj, s32 arg)
{
    u8 *sem;
    OSThread *t2;

    obj->result = arg;
    sem = obj->sem;
    OSSignalSemaphore(sem);
    t2 = &obj->thread;
    OSSuspendThread(t2);
    return obj->result;
}

/* OS thread entry: calls the object's virtual run function (vtable 0x0C), then releases the waiter. */
void *ThreadEntry(THREADOBJ *volatile arg)
{
    THREADOBJ *obj = arg;
    u8 *sem;

    obj->vtbl->run(obj, obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}

/* ===== Job r1p3: thread teardown and stack usage ===== */

#pragma dont_inline on

extern void printf(const char *fmt, ...);
extern void OpDelete(void *ptr);
extern void fn_1_13014(void *ptr);
extern char lbl_1_data_171B[];
extern char lbl_1_data_1734[];

/* Fills (mode 0) or checks (mode 1) the 8 word canary; returns 1 when a word was overwritten. */
s32 fn_1_277D4(u32 *buf, s32 mode)
{
    u32 *end = buf + 8;

    switch (mode) {
    case 0:
        while (buf != end) {
            *buf++ = 0xDEADBABE;
        }
        break;
    case 1:
        while (buf != end) {
            if (*buf++ != 0xDEADBABE) {
                return 1;
            }
        }
        break;
    }
    return 0;
}

/* Bytes of the thread stack that were never touched (canary still intact from the stack end). */
u32 fn_1_27734(OSThread *t)
{
    u32 *end = t->stackEnd;
    u32 *p;
    u32 *limit;

    if (fn_1_277D4(end, 1)) {
        OSPanic(lbl_1_data_1710, 0x85, lbl_1_data_1771);
    }
    p = end;
    limit = (u32 *)t->stackBase;
    while (p < limit) {
        if (*p != 0xDEADBABE) {
            break;
        }
        p++;
    }
    return (u8 *)p - (u8 *)end;
}

/* Thread dtor: cancels the OS thread, reports stack usage and frees the stack block. */
void *fn_1_2761C(OSThread *t, s16 del)
{
    if (t != 0) {
        u32 size;
        u32 used;

        if (!OSIsThreadTerminated(t)) {
            OSCancelThread(t);
        }
        if (lbl_1_bss_A78 != 0) {
            size = (u8 *)t->stackBase - (u8 *)t->stackEnd;
            used = fn_1_27734(t);
            printf(lbl_1_data_1734, t, used, size, 100.0 * used / size);
        }
        fn_1_13014(*(void **)((u8 *)t + 0x318));
        if (del > 0) {
            OpDelete(t);
        }
    }
    return t;
}

void *fn_1_27268(void **this, s16 del)
{
    if (this != 0) {
        *this = lbl_1_data_1700;
        fn_1_2761C((OSThread *)(this + 2), -1);
        if (del > 0) {
            OpDelete(this);
        }
    }
    return this;
}

/* OS thread with a heap-allocated stack. */
CTHREAD *fn_1_27454(CTHREAD *t, void *(*volatile func)(THREADOBJ *), THREADOBJ *volatile arg, u32 volatile stackSize,
                    s32 volatile prio, u16 volatile attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_12F30(words * 4);

    t->stack = stack;
    fn_1_27558(t, func, arg, stack, words, prio, attr);
    return t;
}

/* OS thread on a caller-owned stack. */
CTHREAD *fn_1_274DC(CTHREAD *t, void *(*volatile func)(THREADOBJ *), THREADOBJ *volatile arg, u32 *volatile stack,
                    u32 volatile stackSize, s32 volatile prio, u16 volatile attr)
{
    s32 words;

    t->stack = 0;
    words = stackSize / 4;
    fn_1_27558(t, func, arg, stack, words, prio, attr);
    return t;
}

/* Fills the stack with the guard pattern and creates the thread. */
void fn_1_27558(CTHREAD *volatile t, void *(*volatile func)(THREADOBJ *), THREADOBJ *volatile arg, u32 *stack,
                s32 stackWords, s32 volatile prio, u16 volatile attr)
{
    u8 ok;

    fn_1_27848(stack, stackWords);
    fn_1_277D4(stack, 0);
    ok = OSCreateThread(&t->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0;
    if (!(u8)ok) {
        OSPanic(lbl_1_data_1710, 0x66, lbl_1_data_171B);
    }
}

/* Debug builds fill the whole stack with the guard pattern. */
void fn_1_27848(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_A78 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = 0xDEADBABE;
        }
    }
}

/* MgTimer wrapper (holder of one MGTIMER *). Ctor creates the timer of the given kind at its preset position. */
typedef struct MgTimerWrap_s {
    /* 0x0 */ MGTIMER *timer;
} MTWRAP;

void fn_1_27A38(MTWRAP *t, s32 xIdx, s32 yIdx);

MTWRAP *fn_1_27894(MTWRAP *t, s32 kind)
{
    switch (kind) {
    case 0:
        t->timer = MgTimerCreate(0);
        break;
    case 1:
        t->timer = MgTimerCreate(1);
        break;
    case 2:
        t->timer = MgTimerCreate(2);
        break;
    }
    fn_1_27A38(t, 2, 0);
    return t;
}

void *fn_1_2792C(MGTIMER **this, s16 del)
{
    if (this != 0) {
        MgTimerKill(*this);
        if (del > 0) {
            OpDelete(this);
        }
    }
    return this;
}

/* MgTimer wrapper methods used by the sequencer. */
void fn_1_27980(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(*t, maxTime, endTime, recordTime);
}

s32 fn_1_279C8(MTWRAP *t)
{
    return MgTimerValueGet(t->timer);
}

void fn_1_279F8(MTWRAP *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

extern f32 lbl_1_rodata_AC8[3][3];
extern f32 lbl_1_rodata_AEC[3][2];

/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_27A38(MTWRAP *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_AC8[t->timer->type][xIdx];
    y = lbl_1_rodata_AEC[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

void fn_1_27AE8(MTWRAP *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

void fn_1_27B28(MGTIMER **t, s32 onType)
{
    switch (onType) {
        case 0:
            MgTimerModeOnSet(*t, 0);
            break;
        case 1:
            MgTimerModeOnSet(*t, 1);
            break;
        case 2:
            MgTimerModeOnSet(*t, 2);
            return;
    }
}

void fn_1_27BAC(MTWRAP *t)
{
    MgTimerModeOffSet(t->timer);
}

/* Stops the timer: only the first call (stop flag clear) sets the flag and switches the mode on. */
void fn_1_27BDC(MGTIMER **t)
{
    if ((*t)->stopF == 0) {
        (*t)->stopF = 1;
        (*t)->mode = 1;
    }
}

void fn_1_27C08(MTWRAP *t)
{
    MgTimerRecordDispOn(t->timer);
}

/* Replaces the wrapped timer with a fresh one of kind 0. */
void fn_1_27C38(MTWRAP *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

u8 fn_1_27C74(MGTIMER **t)
{
    return MgTimerDoneCheck(*t) != 0;
}

void fn_1_27CB4(MTWRAP *t, s32 recordTime)
{
    if (!_CheckFlag(0x10010)) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

void fn_1_27D00(MTWRAP *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
