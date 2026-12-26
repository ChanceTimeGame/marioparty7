#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"

/*
 * m777 is a C++ minigame. This unit holds two small wrapper classes (thread.cpp and a timer
 * wrapper). Virtual calls are written as explicit vtable structs.
 */
extern void printf(const char *fmt, ...);

typedef struct M730Sem_s {
    /* 0x0 */ OSThreadQueue queue;
    /* 0x8 */ s32 count;
} M730SEM; /* size 0xC */

extern void OSInitSemaphore(M730SEM *sem, s32 count);

extern s32 OSWaitSemaphore(M730SEM *sem);

extern s32 OSSignalSemaphore(M730SEM *sem);

#define STACK_MAGIC 0xDEADBABE

/* OS thread plus the stack it runs on (thread.cpp). */
typedef struct M730OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M730OSTHREAD; /* size 0x320 */

struct M730Thread_s;

typedef struct M730ThreadVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M730Thread_s *(*dtor)(struct M730Thread_s *, s16);
    /* 0xC */ void (*run)(struct M730Thread_s *, void *);
} M730THREADVT;

/* CThread: a thread that resumes/suspends with a semaphore handshake. */
typedef struct M730Thread_s {
    /* 0x000 */ M730THREADVT *vt;
    /* 0x004 */ u8 pad4[4];
    /* 0x008 */ M730OSTHREAD os;
    /* 0x328 */ M730SEM sem;
    /* 0x334 */ void *retVal;
} M730THREAD; /* size 0x338 */

/* CTimer: wraps an MgTimer. */
typedef struct M730Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M730TIMER;

/* ---- declarations ---- */
extern void fn_1_2F70C(void);
extern s32 fn_1_2F710(void);
extern M730THREAD *fn_1_2F734(M730THREAD *thread, u32 stackSize);
extern M730THREAD *fn_1_2F7B0(M730THREAD *thread, s16 del);
extern u8 fn_1_2F814(M730THREAD *thread);
extern void *fn_1_2F85C(M730THREAD *thread, void *arg);
extern void *fn_1_2F8E0(M730THREAD *thread, void *val);
extern void *fn_1_2F940(void *arg);
extern M730OSTHREAD *fn_1_2F99C(M730OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
extern M730OSTHREAD *fn_1_2FA24(M730OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
extern void fn_1_2FAA0(M730OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
extern M730OSTHREAD *fn_1_2FB64(M730OSTHREAD *os, s16 del);
extern s32 fn_1_2FC7C(M730OSTHREAD *os);
extern s32 fn_1_2FD1C(u32 *stack, s32 mode);
extern void fn_1_2FD90(u32 *stack, s32 words);
extern M730TIMER *fn_1_2FDDC(M730TIMER *t, s32 kind);
extern M730TIMER *fn_1_2FE74(M730TIMER *t, s16 del);
extern void fn_1_2FEC8(M730TIMER *t, s32 maxTime, s32 endTime, s32 recordTime);
extern s32 fn_1_2FF10(M730TIMER *t);
extern void fn_1_2FF40(M730TIMER *t, f32 x, f32 y);
extern M730TIMER *fn_1_2FF80(M730TIMER *t, s32 xIdx, s32 yIdx);
extern void fn_1_30030(M730TIMER *t, f32 *x, f32 *y);
extern void fn_1_30070(M730TIMER *t, s32 offType);
extern void fn_1_300F4(M730TIMER *t);
extern void fn_1_30124(M730TIMER *t);
extern void fn_1_30150(M730TIMER *t);
extern void fn_1_30180(M730TIMER *t);
extern BOOL fn_1_301BC(M730TIMER *t);
extern void fn_1_301FC(M730TIMER *t, s32 recordTime);
extern void fn_1_30248(M730TIMER *t, u8 r, u8 g, u8 b);
extern void *fn_1_13FEC(u32 size); /* operator new[] */
extern void fn_1_1406C(void *ptr); /* operator delete */
extern void fn_1_140D0(void *ptr); /* operator delete[] */
extern u8 lbl_1_bss_B30;
extern M730THREADVT lbl_1_data_1880;
extern char lbl_1_data_1890[];
extern char lbl_1_data_189B[];
extern char lbl_1_data_18B4[];
extern char lbl_1_data_18F1[];
extern f32 lbl_1_rodata_EB8[3][3];
extern f32 lbl_1_rodata_EDC[3][2];

/* ---- functions without a ported body ---- */

/* Called by the game constructor; does nothing. */
void fn_1_2F70C(void) { }

s32 fn_1_2F710(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* CThread constructor: owns a heap stack of stackSize bytes, runs at the creator's priority. */
M730THREAD *fn_1_2F734(M730THREAD *thread, u32 stackSize)
{
    s32 prio;

    thread->vt = &lbl_1_data_1880;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_2F99C(&thread->os, (void *(*)(void *))fn_1_2F940, thread, stackSize, prio, 1);
    OSInitSemaphore(&thread->sem, 0);
    return thread;
}

/* CThread destructor. */
M730THREAD *fn_1_2F7B0(M730THREAD *thread, s16 del)
{
    if (thread != 0) {
        thread->vt = &lbl_1_data_1880;
        fn_1_2FB64((M730OSTHREAD *)&thread->os, -1);
        if (del > 0) {
            fn_1_1406C(thread);
        }
    }
    return thread;
}

/* True while the thread has not terminated yet. */
u8 fn_1_2F814(M730THREAD *thread)
{
    return OSIsThreadTerminated(&thread->os.thread) != 0;
}

/* Resumes the thread with arg and waits for it to signal back; returns the thread's result. */
void *fn_1_2F85C(M730THREAD *thread, void *arg)
{
    if (OSIsThreadTerminated(&thread->os.thread)) {
        return thread->retVal;
    }
    thread->retVal = arg;
    OSResumeThread(&thread->os.thread);
    OSWaitSemaphore(&thread->sem);
    return thread->retVal;
}

/* Called from the thread: hands a value back to the resumer and suspends itself. */
void *fn_1_2F8E0(M730THREAD *thread, void *val)
{
    thread->retVal = val;
    OSSignalSemaphore(&thread->sem);
    OSSuspendThread(&thread->os.thread);
    return thread->retVal;
}

/* Thread entry: runs the virtual body once, then signals the waiter. */
void *fn_1_2F940(void *arg)
{
    M730THREAD *thread = arg;

    thread->vt->run(thread, thread->retVal);
    OSSignalSemaphore(&thread->sem);
    return NULL;
}

/* OS thread with a heap-allocated stack. */
M730OSTHREAD *fn_1_2F99C(M730OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_13FEC(words * 4);

    os->stackMem = stack;
    fn_1_2FAA0(os, func, arg, stack, words, prio, attr);
    return os;
}

/* OS thread on a caller-owned stack (never called with a size). */
M730OSTHREAD *fn_1_2FA24(M730OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 words;

    os->stackMem = NULL;
    words = 0 / 4;
    fn_1_2FAA0(os, func, arg, stack, words, prio, attr);
    return os;
}

/* Fills the stack with the guard pattern and creates the thread. */
void fn_1_2FAA0(M730OSTHREAD *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    fn_1_2FD90(stack, stackWords);
    fn_1_2FD1C(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_1890, 0x66, lbl_1_data_189B);
    }
}

/* OS thread destructor: cancels the thread, reports stack usage in debug builds, frees the stack. */
M730OSTHREAD *fn_1_2FB64(M730OSTHREAD *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != NULL) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_B30 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = fn_1_2FC7C(os);
            printf(lbl_1_data_18B4, os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_140D0(os->stackMem);
        if (del > 0) {
            fn_1_1406C(os);
        }
    }
    return os;
}

/* Returns how many bytes at the bottom of the stack were never touched. */
s32 fn_1_2FC7C(M730OSTHREAD *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (fn_1_2FD1C(base, 1) != 0) {
        OSPanic(lbl_1_data_1890, 0x85, lbl_1_data_18F1);
    }
    cur = base;
    end = (u32 *)os->thread.stackBase;
    while (cur < end) {
        if (*cur != STACK_MAGIC) {
            break;
        }
        cur++;
    }
    return (s32)cur - (s32)base;
}

/* mode 0: write the guard words (first 8 words); mode 1: returns 1 if any was overwritten. */
s32 fn_1_2FD1C(u32 *stack, s32 mode)
{
    u32 *end = stack + 8;

    switch (mode) {
        case 0:
            while (stack != end) {
                *stack++ = STACK_MAGIC;
            }
            break;
        case 1:
            while (stack != end) {
                if (*stack++ != STACK_MAGIC) {
                    return 1;
                }
            }
            break;
    }
    return 0;
}

/* Debug builds fill the whole stack with the guard pattern. */
void fn_1_2FD90(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_B30 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}

M730TIMER *fn_1_2FDDC(M730TIMER *t, s32 kind)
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
    fn_1_2FF80(t, 2, 0);
    return t;
}

M730TIMER *fn_1_2FE74(M730TIMER *t, s16 del)
{
    if (t != NULL) {
        MgTimerKill(t->timer);
        if (del > 0) {
            fn_1_1406C(t);
        }
    }
    return t;
}

void fn_1_2FEC8(M730TIMER *t, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

s32 fn_1_2FF10(M730TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

void fn_1_2FF40(M730TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

/* Positions the timer from the per-type preset tables. */
M730TIMER *fn_1_2FF80(M730TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_EB8[t->timer->type][xIdx];
    y = lbl_1_rodata_EDC[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

void fn_1_30030(M730TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

void fn_1_30070(M730TIMER *t, s32 offType)
{
    switch (offType) {
        case 0:
            MgTimerModeOnSet(t->timer, 0);
            break;
        case 1:
            MgTimerModeOnSet(t->timer, 1);
            break;
        case 2:
            MgTimerModeOnSet(t->timer, 2);
            return;
    }
}

void fn_1_300F4(M730TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

/* Starts the timer once. */
void fn_1_30124(M730TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

void fn_1_30150(M730TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

/* Restarts the wrapped timer as a normal one. */
void fn_1_30180(M730TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

BOOL fn_1_301BC(M730TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}

void fn_1_301FC(M730TIMER *t, s32 recordTime)
{
    if (_CheckFlag(0x10010) == 0) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

void fn_1_30248(M730TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
