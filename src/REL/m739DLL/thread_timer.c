#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"
#include "REL/std_views.h"
/*
 * m777 is a C++ minigame. This unit holds two small wrapper classes (thread.cpp and a timer
 * wrapper). Virtual calls are written as explicit vtable structs.
 */

extern void printf(const char *fmt, ...);
extern void *fn_1_1BA4C(u32 size); /* operator new[] */
extern void fn_1_1BACC(void *ptr); /* operator delete */
extern void fn_1_1BB30(void *ptr); /* operator delete[] */

typedef struct M739Sem_s {
    /* 0x0 */ OSThreadQueue queue;
    /* 0x8 */ s32 count;
} M739SEM; /* size 0xC */

extern void OSInitSemaphore(M739SEM *sem, s32 count);
extern s32 OSWaitSemaphore(M739SEM *sem);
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
typedef struct M739OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M739OSTHREAD; /* size 0x320 */

struct M739Thread_s;

typedef struct M739ThreadVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M739Thread_s *(*dtor)(struct M739Thread_s *, s16);
    /* 0xC */ void (*run)(struct M739Thread_s *, void *);
} M739THREADVT;

/* CThread: a thread that resumes/suspends with a semaphore handshake. */
typedef struct M739Thread_s {
    /* 0x000 */ M739THREADVT *vt;
    /* 0x004 */ u8 pad4[4];
    /* 0x008 */ M739OSTHREAD os;
    /* 0x328 */ M739SEM sem;
    /* 0x334 */ void *retVal;
} M739THREAD; /* size 0x338 */

/* "thread.cpp" and its messages */
M739THREAD *fn_1_381BC(M739THREAD *thread, s16 del);
M739THREADVT lbl_1_data_1790 = { 0, 0, fn_1_381BC, 0 };
char lbl_1_data_17A0[] = "thread.cpp";
char lbl_1_data_17AB[] = "OSCreateThread() failed.";
char lbl_1_data_17C4[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_1801[] = "stack overflow\n";
u8 lbl_1_bss_CB8;

M739THREAD *fn_1_38140(M739THREAD *thread, u32 stackSize);
M739THREAD *fn_1_381BC(M739THREAD *thread, s16 del);
void *fn_1_3834C(void *arg);
M739OSTHREAD *fn_1_383A8(M739OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
M739OSTHREAD *fn_1_38430(M739OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
void fn_1_384AC(M739OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
M739OSTHREAD *fn_1_38570(M739OSTHREAD *os, s16 del);
s32 fn_1_38688(M739OSTHREAD *os);
s32 fn_1_38728(u32 *stack, s32 mode);
void fn_1_3879C(u32 *stack, s32 words);

/* CTimer: wraps an MgTimer. */
typedef struct M739Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M739TIMER;


M739TIMER *fn_1_3898C(M739TIMER *t, s32 xIdx, s32 yIdx);


/* Every m739 function in address order. */
void fn_1_38118(void);
s32 fn_1_3811C(void);
M739THREAD *fn_1_38140(M739THREAD *thread, u32 stackSize);
M739THREAD *fn_1_381BC(M739THREAD *thread, s16 del);
u8 fn_1_38220(M739THREAD *thread);
void *fn_1_38268(M739THREAD *thread, void *arg);
void *fn_1_382EC(M739THREAD *thread, void *val);
void *fn_1_3834C(void *arg);
M739OSTHREAD *fn_1_383A8(M739OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
M739OSTHREAD *fn_1_38430(M739OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
void fn_1_384AC(M739OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
M739OSTHREAD *fn_1_38570(M739OSTHREAD *os, s16 del);
s32 fn_1_38688(M739OSTHREAD *os);
s32 fn_1_38728(u32 *stack, s32 mode);
void fn_1_3879C(u32 *stack, s32 words);
M739TIMER *fn_1_387E8(M739TIMER *t, s32 kind);
M739TIMER *fn_1_38880(M739TIMER *t, s16 del);
void fn_1_388D4(M739TIMER *t, s32 maxTime, s32 endTime, s32 recordTime);
s32 fn_1_3891C(M739TIMER *t);
void fn_1_3894C(M739TIMER *t, f32 x, f32 y);
M739TIMER *fn_1_3898C(M739TIMER *t, s32 xIdx, s32 yIdx);
void fn_1_38A3C(M739TIMER *t, f32 *x, f32 *y);
void fn_1_38A7C(M739TIMER *t, s32 offType);
void fn_1_38B00(M739TIMER *t);
void fn_1_38B30(M739TIMER *t);
void fn_1_38B5C(M739TIMER *t);
void fn_1_38B8C(M739TIMER *t);
u8 fn_1_38BC8(MGTIMER **t);
void fn_1_38C08(M739TIMER *t, s32 recordTime);
void fn_1_38C54(M739TIMER *t, u8 r, u8 g, u8 b);

/* Called by the game constructor; does nothing. */

void fn_1_38118(void) { }

s32 fn_1_3811C(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* CThread constructor: owns a heap stack of stackSize bytes, runs at the creator's priority. */

M739THREAD *fn_1_38140(M739THREAD *thread, u32 stackSize)
{
    s32 prio;

    thread->vt = &lbl_1_data_1790;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_383A8(&thread->os, (void *(*)(void *))fn_1_3834C, thread, stackSize, prio, 1);
    OSInitSemaphore(&thread->sem, 0);
    return thread;
}

/* CThread destructor. */

M739THREAD *fn_1_381BC(M739THREAD *thread, s16 del)
{
    if (thread != 0) {
        thread->vt = &lbl_1_data_1790;
        fn_1_38570(&thread->os, -1);
        if (del > 0) {
            fn_1_1BACC(thread);
        }
    }
    return thread;
}

/* True while the thread has not terminated yet. */

u8 fn_1_38220(M739THREAD *thread)
{
    OSThread *t = &thread->os.thread;

    return OSIsThreadTerminated(t) != 0;
}

/* Resumes the thread with arg and waits for it to signal back; returns the thread's result. */

void *fn_1_38268(M739THREAD *thread, void *arg)
{
    M739OSTHREAD *a = &thread->os;
    M739OSTHREAD *b;
    M739SEM *c;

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

void *fn_1_382EC(M739THREAD *thread, void *val)
{
    M739SEM *c;
    M739OSTHREAD *b;

    thread->retVal = *(void *volatile *)&val;
    c = &thread->sem;
    OSSignalSemaphore(c);
    b = &thread->os;
    OSSuspendThread(&b->thread);
    return thread->retVal;
}

/* Thread entry: runs the virtual body once, then signals the waiter. */

#pragma cplusplus on
extern "C" void * fn_1_3834C(void *arg)
{
    THREADOBJ *obj = (THREADOBJ *)arg;

    u8 *sem;

    ((ThreadObjV *)obj)->run(obj->result);
    sem = obj->sem;
    OSSignalSemaphore((M739SEM *)sem);
    return 0;
}
#pragma cplusplus off

/* OS thread with a heap-allocated stack. */

M739OSTHREAD *fn_1_383A8(M739OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_1BA4C(words * 4);

    os->stackMem = stack;
    fn_1_384AC(os, func, arg, stack, words, prio, attr);
    return os;
}

/* OS thread on a caller-owned stack (never called with a size). */

#pragma cplusplus on
namespace std {
namespace __fn_1_38430 {
typedef void *(*ThreadFunction)(void *);
struct CThread {
    u8 thread[0x304];
    u8 *stackBase;
    u32 *stackEnd;
    u32 more[3];
    u32 *storage;
};
extern "C" void fn_1_384AC(CThread *self, ThreadFunction entry, void *argument, u32 *stack, u32 words, s32 priority, u16 flags);
extern "C" CThread *fn_1_38430(CThread *self, ThreadFunction entry, void *argument, void *stack, u32 stackBytes, s32 priority, u16 flags)
{
    self->storage = 0;
    u32 stackWords = stackBytes / sizeof(u32);
    fn_1_384AC(self, entry, argument, static_cast<u32 *>(stack), stackWords, priority, flags);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Fills the stack with the guard pattern and creates the thread. */

void fn_1_384AC(M739OSTHREAD *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    fn_1_3879C(stack, stackWords);
    fn_1_38728(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_17A0, 0x66, lbl_1_data_17AB);
    }
}

/* OS thread destructor: cancels the thread, reports stack usage in debug builds, frees the stack. */

M739OSTHREAD *fn_1_38570(M739OSTHREAD *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_CB8 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = fn_1_38688(os);
            printf(lbl_1_data_17C4, os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_1BB30(os->stackMem);
        if (del > 0) {
            fn_1_1BACC(os);
        }
    }
    return os;
}

/* Returns how many bytes at the bottom of the stack were never touched. */

s32 fn_1_38688(M739OSTHREAD *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (fn_1_38728(base, 1) != 0) {
        OSPanic(lbl_1_data_17A0, 0x85, lbl_1_data_1801);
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

s32 fn_1_38728(u32 *stack, s32 mode)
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

void fn_1_3879C(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_CB8 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}

const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 lbl_1_rodata_E10[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_E34[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

#pragma cplusplus on
namespace std {
namespace __fn_1_387E8 {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void fn_1_3898C(MgTimer *self, s32 a, s32 b);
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
extern "C" MgTimer *fn_1_387E8(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    fn_1_3898C(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

M739TIMER *fn_1_38880(M739TIMER *t, s16 del)
{
    if (t != 0) {
        MgTimerKill(t->timer);
        if (del > 0) {
            fn_1_1BACC(t);
        }
    }
    return t;
}

void fn_1_388D4(M739TIMER *t, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

s32 fn_1_3891C(M739TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

void fn_1_3894C(M739TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

/* Positions the timer from the per-type preset tables. */

M739TIMER *fn_1_3898C(M739TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_E10[t->timer->type][xIdx];
    y = lbl_1_rodata_E34[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

void fn_1_38A3C(M739TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

void fn_1_38A7C(M739TIMER *t, s32 offType)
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

void fn_1_38B00(M739TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

/* Starts the timer once. */

void fn_1_38B30(M739TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

void fn_1_38B5C(M739TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

/* Restarts the wrapped timer as a normal one. */

void fn_1_38B8C(M739TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

u8 fn_1_38BC8(MGTIMER **t)
{
    return MgTimerDoneCheck(*t) != 0;
}

void fn_1_38C08(M739TIMER *t, s32 recordTime)
{
    if (_CheckFlag(0x10010) == 0) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

void fn_1_38C54(M739TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
