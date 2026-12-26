#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"
#include "REL/std_views.h"

/*
 * m741 is a C++ minigame (same engine units as m777DLL). This unit holds two small wrapper classes (thread.cpp and a timer
 * wrapper). Virtual calls are written as explicit vtable structs.
 */

extern void printf(const char *fmt, ...);
extern void *OpNewArr(u32 size); /* operator new[] */
extern void OpDelete(void *ptr); /* operator delete */
extern void OpDeleteArr(void *ptr); /* operator delete[] */

typedef struct M741Sem_s {
    /* 0x0 */ OSThreadQueue queue;
    /* 0x8 */ s32 count;
} M741SEM; /* size 0xC */

extern void OSInitSemaphore(M741SEM *sem, s32 count);
extern s32 OSWaitSemaphore(M741SEM *sem);
struct ThreadObj_s;

typedef struct ThreadVt_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ struct ThreadObj_s *(*dtor)(struct ThreadObj_s *obj, s16 del);
    /* 0xC */ void (*run)(struct ThreadObj_s *obj, s32 arg);
} THREADVT;

typedef struct ThreadObj_s {
    /* 0x000 */ THREADVT *vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread; /* first member of an M701OSTHREAD */
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC]; /* OSSemaphore */
    /* 0x334 */ s32 result;
} THREADOBJ;

#pragma cplusplus on
class ThreadObjV {
public:
    virtual ~ThreadObjV() = 0;
    virtual void run(s32 arg) = 0;
};
#pragma cplusplus reset

s32 OSSignalSemaphore(void *sem);

#define STACK_MAGIC 0xDEADBABE

/* OS thread plus the stack it runs on (thread.cpp). */
typedef struct M741OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M741OSTHREAD; /* size 0x320 */

struct M741Thread_s;

typedef struct M741ThreadVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M741Thread_s *(*dtor)(struct M741Thread_s *, s16);
    /* 0xC */ void (*run)(struct M741Thread_s *, void *);
} M741THREADVT;

/* CThread: a thread that resumes/suspends with a semaphore handshake. */
typedef struct M741Thread_s {
    /* 0x000 */ M741THREADVT *vt;
    /* 0x004 */ u8 pad4[4];
    /* 0x008 */ M741OSTHREAD os;
    /* 0x328 */ M741SEM sem;
    /* 0x334 */ void *retVal;
} M741THREAD; /* size 0x338 */

/* Vtable, then "thread.cpp" and its messages. */
M741THREAD *ThreadDtor(M741THREAD *thread, s16 del);
M741THREADVT ThreadVtbl = { 0, 0, ThreadDtor, 0 };
char lbl_1_data_12B8[] = "thread.cpp";
char lbl_1_data_12C3[] = "OSCreateThread() failed.";
char lbl_1_data_12DC[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_1319[] = "stack overflow\n";
u8 lbl_1_bss_B00;

M741THREAD *ThreadCtor(M741THREAD *thread, u32 stackSize);
M741THREAD *ThreadDtor(M741THREAD *thread, s16 del);
void *ThreadEntry(void *arg);
M741OSTHREAD *OsThreadCtor(M741OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
M741OSTHREAD *OsThreadCtorExt(M741OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void OsThreadCreate(M741OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
M741OSTHREAD *OsThreadDtor(M741OSTHREAD *os, s16 del);
s32 OsThreadStackFree(M741OSTHREAD *os);
s32 OsThreadGuard(u32 *stack, s32 mode);
void OsThreadStackFill(u32 *stack, s32 words);

/* Called by the game constructor; does nothing. */
void ThreadBaseNop(void) { }

s32 ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* CThread constructor: owns a heap stack of stackSize bytes, runs at the creator's priority. */
M741THREAD *ThreadCtor(M741THREAD *thread, u32 stackSize)
{
    s32 prio;

    thread->vt = &ThreadVtbl;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    OsThreadCtor(&thread->os, (void *(*)(void *))ThreadEntry, thread, stackSize, prio, 1);
    OSInitSemaphore(&thread->sem, 0);
    return thread;
}

/* CThread destructor. */
M741THREAD *ThreadDtor(M741THREAD *thread, s16 del)
{
    if (thread != 0) {
        thread->vt = &ThreadVtbl;
        OsThreadDtor(&thread->os, -1);
        if (del > 0) {
            OpDelete(thread);
        }
    }
    return thread;
}

/* True while the thread has not terminated yet. */
u8 ThreadIsTerminated(M741THREAD *thread)
{
    OSThread *t = &thread->os.thread;

    return OSIsThreadTerminated(t) != 0;
}

/* Resumes the thread with arg and waits for it to signal back; returns the thread's result. */
void *ThreadResume(M741THREAD *thread, void *arg)
{
    M741OSTHREAD *a = &thread->os;
    M741OSTHREAD *b;
    M741SEM *c;

    if (OSIsThreadTerminated(&a->thread)) {
        return thread->retVal;
    }
    thread->retVal = *(void *volatile *)&arg;
    b = &thread->os;
    OSResumeThread(&b->thread);
    c = &thread->sem;
    OSWaitSemaphore(c);
    return thread->retVal;
}

/* Called from the thread: hands a value back to the resumer and suspends itself. */
void *ThreadYield(M741THREAD *thread, void *val)
{
    M741SEM *c;
    M741OSTHREAD *b;

    thread->retVal = *(void *volatile *)&val;
    c = &thread->sem;
    OSSignalSemaphore(c);
    b = &thread->os;
    OSSuspendThread(&b->thread);
    return thread->retVal;
}

/* Thread entry: runs the virtual body once, then signals the waiter. */
#pragma cplusplus on
extern "C" void * ThreadEntry(void *arg)
{
    THREADOBJ *obj = (THREADOBJ *)arg;

    u8 *sem;

    ((ThreadObjV *)obj)->run(obj->result);
    sem = obj->sem;
    OSSignalSemaphore((M741SEM *)sem);
    return 0;
}
#pragma cplusplus off

/* OS thread with a heap-allocated stack. */
M741OSTHREAD *OsThreadCtor(M741OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = OpNewArr(words * 4);

    os->stackMem = stack;
    OsThreadCreate(os, func, arg, stack, words, prio, attr);
    return os;
}

/* OS thread on a caller-owned stack of stackSize bytes (never called). */
M741OSTHREAD *OsThreadCtorExt(M741OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr)
{
    s32 words;

    os->stackMem = NULL;
    words = stackSize / 4;
    OsThreadCreate(os, func, arg, stack, words, prio, attr);
    return os;
}

/* Fills the stack with the guard pattern and creates the thread. */
void OsThreadCreate(M741OSTHREAD *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    OsThreadStackFill(stack, stackWords);
    OsThreadGuard(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_12B8, 0x66, lbl_1_data_12C3);
    }
}

/* OS thread destructor: cancels the thread, reports stack usage in debug builds, frees the stack. */
M741OSTHREAD *OsThreadDtor(M741OSTHREAD *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_B00 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = OsThreadStackFree(os);
            printf(lbl_1_data_12DC, os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        OpDeleteArr(os->stackMem);
        if (del > 0) {
            OpDelete(os);
        }
    }
    return os;
}

/* Returns how many bytes at the bottom of the stack were never touched. */
s32 OsThreadStackFree(M741OSTHREAD *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (OsThreadGuard(base, 1) != 0) {
        OSPanic(lbl_1_data_12B8, 0x85, lbl_1_data_1319);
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
s32 OsThreadGuard(u32 *stack, s32 mode)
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
void OsThreadStackFill(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_B00 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}

/* CTimer: wraps an MgTimer. */
typedef struct M741Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M741TIMER;

const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 lbl_1_rodata_B90[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_BB4[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

M741TIMER *TimerPosPreset(M741TIMER *t, s32 xIdx, s32 yIdx);

#pragma cplusplus on
namespace std {
namespace __TimerCtor {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void TimerPosPreset(MgTimer *self, s32 a, s32 b);
inline void createTimer(MgTimer *self, s32 kind)
{
    switch (kind) {
        case 0:
            self->timer = MgTimerCreate(0);
            break;
        case 1:
            self->timer = MgTimerCreate(1);
            break;
        case 2:
            self->timer = MgTimerCreate(2);
            break;
        default:
            ((void)0); /* assert(false), compiled out */
            break;
    }
}
extern "C" MgTimer *TimerCtor(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    TimerPosPreset(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

M741TIMER *TimerDtor(M741TIMER *t, s16 del)
{
    if (t != 0) {
        MgTimerKill(t->timer);
        if (del > 0) {
            OpDelete(t);
        }
    }
    return t;
}

void TimerParamSet(M741TIMER *t, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

s32 TimerValueGet(M741TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

void TimerPosSet(M741TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

/* Positions the timer from the per-type preset tables. */
M741TIMER *TimerPosPreset(M741TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_B90[t->timer->type][xIdx];
    y = lbl_1_rodata_BB4[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

void TimerPosGet(M741TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

void TimerModeOnSet(M741TIMER *t, s32 offType)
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

void TimerModeOffSet(M741TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

/* Starts the timer once. */
void TimerStart(M741TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

void TimerRecordDispOn(M741TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

/* Restarts the wrapped timer as a normal one. */
void TimerRestart(M741TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

u8 TimerDoneCheck(MGTIMER **t)
{
    return MgTimerDoneCheck(*t) != 0;
}

void TimerRecordSet(M741TIMER *t, s32 recordTime)
{
    if (_CheckFlag(0x10010) == 0) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

void TimerBackColorSet(M741TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
