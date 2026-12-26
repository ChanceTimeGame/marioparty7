#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"

/*
 * thread.cpp and timer.cpp of the C++ engine: an OS thread wrapper class (CThread) whose body runs the game
 * sequencer, and a small MgTimer wrapper. Same code as m701DLL/m702DLL/m777DLL.
 */

typedef void (*VoidFunc)(void);

struct ThreadObj_s;
typedef struct ThreadVt_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ struct ThreadObj_s *(*dtor)(struct ThreadObj_s *obj, s16 del);
    /* 0xC */ void (*run)(struct ThreadObj_s *obj, s32 arg);
} THREADVT;

/* OS thread plus the heap stack it runs on. */
typedef struct M731OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M731OSTHREAD; /* size 0x320 */

/* CThread: resumes/suspends with a semaphore handshake. */
typedef struct ThreadObj_s {
    /* 0x000 */ THREADVT *vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread; /* first member of an M731OSTHREAD */
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC]; /* OSSemaphore */
    /* 0x334 */ s32 result;
} THREADOBJ; /* size 0x338 */

#define STACK_MAGIC 0xDEADBABE

extern void printf(const char *fmt, ...);
extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);
extern void fn_1_1393C(void *ptr); /* operator delete */
extern void *fn_1_138BC(u32 size); /* operator new[] */
extern void fn_1_139A0(void *ptr); /* operator delete[] */

void fn_1_24CBC(void);
OSPriority fn_1_24CC0(void);
THREADOBJ *fn_1_24CE4(THREADOBJ *obj, u32 stackSize);
THREADOBJ *fn_1_24D60(THREADOBJ *obj, s16 del);
u8 fn_1_24DC4(THREADOBJ *obj);
s32 fn_1_24E0C(THREADOBJ *obj, s32 arg);
s32 fn_1_24E90(THREADOBJ *obj, s32 arg);
void *fn_1_24EF0(void *arg);
M731OSTHREAD *fn_1_24F4C(M731OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
M731OSTHREAD *fn_1_24FD4(M731OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_25050(M731OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
M731OSTHREAD *fn_1_25114(M731OSTHREAD *os, s16 del);
s32 fn_1_2522C(M731OSTHREAD *os);
s32 fn_1_252CC(u32 *stack, s32 mode);
void fn_1_25340(u32 *stack, s32 words);
MGTIMER **fn_1_2538C(MGTIMER **t, s32 kind);
MGTIMER **fn_1_25424(MGTIMER **this, s16 del);
void fn_1_25478(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime);
s32 fn_1_254C0(MGTIMER **t);
void fn_1_254F0(MGTIMER **t, f32 x, f32 y);
void fn_1_25530(MGTIMER **t, s32 xIdx, s32 yIdx);
void fn_1_255E0(MGTIMER **t, f32 *x, f32 *y);
void fn_1_25620(MGTIMER **t, s32 onType);
void fn_1_256A4(MGTIMER **t);
void fn_1_256D4(MGTIMER **t);
void fn_1_25700(MGTIMER **t);
void fn_1_25730(MGTIMER **t);
u8 fn_1_2576C(MGTIMER **t);
void fn_1_257AC(MGTIMER **t, s32 recordTime);
void fn_1_257F8(MGTIMER **t, u8 r, u8 g, u8 b);

THREADVT lbl_1_data_B50 = { { 0, 0 }, fn_1_24D60, 0 }; /* CThread vtable (run is pure virtual) */

/* .rodata (timer.cpp) */
const char lbl_1_rodata_CE8[] = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
/* default timer positions per MgTimer type: x columns, y columns */
const f32 lbl_1_rodata_D20[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_D44[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

/* .bss: set in debug builds to fill thread stacks and print stack usage */
u8 lbl_1_bss_B98;

void fn_1_24CBC(void)
{
}

OSPriority fn_1_24CC0(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* CThread constructor: owns a heap stack of stackSize bytes, runs at the creator's priority. */
THREADOBJ *fn_1_24CE4(THREADOBJ *obj, u32 stackSize)
{
    s32 prio;

    obj->vtbl = &lbl_1_data_B50;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_24F4C((M731OSTHREAD *)&obj->thread, fn_1_24EF0, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

/* CThread destructor. */
THREADOBJ *fn_1_24D60(THREADOBJ *obj, s16 del)
{
    if (obj != 0) {
        obj->vtbl = &lbl_1_data_B50;
        fn_1_25114((M731OSTHREAD *)&obj->thread, -1);
        if (del > 0) {
            fn_1_1393C(obj);
        }
    }
    return obj;
}


u8 fn_1_24DC4(THREADOBJ *obj)
{
    OSThread *thread = &obj->thread;

    return OSIsThreadTerminated(thread) != 0;
}


/* Scheduler side: run the game thread until it yields (or return the last result if it has finished). */
s32 fn_1_24E0C(THREADOBJ *obj, s32 arg)
{
    OSThread *t0;
    OSThread *t1;
    void *sem;

    t0 = &obj->thread;
    if (OSIsThreadTerminated(t0)) {
        return obj->result;
    }
    obj->result = arg;
    t1 = &obj->thread;
    OSResumeThread(t1);
    sem = obj->sem;
    OSWaitSemaphore(sem);
    return obj->result;
}


/* Game thread side: publish `arg`, wake the waiting scheduler, then sleep until resumed. */
s32 fn_1_24E90(THREADOBJ *obj, s32 arg)
{
    void *sem;
    OSThread *th;

    obj->result = arg;
    sem = obj->sem;
    OSSignalSemaphore(sem);
    th = &obj->thread;
    OSSuspendThread(th);
    return obj->result;
}


void *fn_1_24EF0(void *arg)
{
    THREADOBJ *obj = arg;
    u8 *sem;

    obj->vtbl->run(obj, obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}


/* OS thread with a heap-allocated stack. */
M731OSTHREAD *fn_1_24F4C(M731OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_138BC(words * 4);

    os->stackMem = stack;
    fn_1_25050(os, func, arg, stack, words, prio, attr);
    return os;
}


/* OS thread on a caller-owned stack. */
M731OSTHREAD *fn_1_24FD4(M731OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr)
{
    s32 words;

    os->stackMem = NULL;
    words = stackSize / 4;
    fn_1_25050(os, func, arg, stack, words, prio, attr);
    return os;
}


/* Fills the stack with the guard pattern and creates the thread. */
extern char lbl_1_data_B6B[];
extern char lbl_1_data_B60[];
void fn_1_25050(M731OSTHREAD *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    fn_1_25340(stack, stackWords);
    fn_1_252CC(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_B60, 0x66, lbl_1_data_B6B);
    }
}


/* OS thread destructor: cancels the thread, reports stack usage in debug builds, frees the stack. */
M731OSTHREAD *fn_1_25114(M731OSTHREAD *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_B98 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = fn_1_2522C(os);
            printf("delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n", os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_139A0(os->stackMem);
        if (del > 0) {
            fn_1_1393C(os);
        }
    }
    return os;
}


/* Returns how many bytes at the bottom of the stack were never touched. */
s32 fn_1_2522C(M731OSTHREAD *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (fn_1_252CC(base, 1) != 0) {
        OSPanic("thread.cpp", 0x85, "stack overflow\n");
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
s32 fn_1_252CC(u32 *stack, s32 mode)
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
void fn_1_25340(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_B98 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}


/* MgTimer wrapper (holder of one MGTIMER *) constructor: timer kind 0..2, then default position. */
MGTIMER **fn_1_2538C(MGTIMER **t, s32 kind)
{
    switch (kind) {
        case 0:
            *t = MgTimerCreate(0);
            break;
        case 1:
            *t = MgTimerCreate(1);
            break;
        case 2:
            *t = MgTimerCreate(2);
            break;
        default:
            break;
    }
    fn_1_25530(t, 2, 0);
    return t;
}


/* MgTimer wrapper destructor: kills the wrapped timer. */
MGTIMER **fn_1_25424(MGTIMER **this, s16 del)
{

    if (this != 0) {
        MgTimerKill(*this);
        if (del > 0) {
            fn_1_1393C(this);
        }
    }
    return this;
}


/* MgTimer wrapper (holder of one MGTIMER *) methods used by fn_1_78D0. */
void fn_1_25478(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(*t, maxTime, endTime, recordTime);
}


s32 fn_1_254C0(MGTIMER **t)
{
    return MgTimerValueGet(*t);
}


void fn_1_254F0(MGTIMER **t, f32 x, f32 y)
{
    MgTimerPosSet(*t, x, y);
}


/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_25530(MGTIMER **t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_D20[(*t)->type][xIdx];
    y = lbl_1_rodata_D44[(*t)->type][yIdx];
    MgTimerPosSet(*t, x, y);
}


void fn_1_255E0(MGTIMER **t, f32 *x, f32 *y)
{
    MgTimerPosGet(*t, x, y);
}


void fn_1_25620(MGTIMER **t, s32 onType)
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


void fn_1_256A4(MGTIMER **t)
{
    MgTimerModeOffSet(*t);
}


/* Starts the timer once. */
void fn_1_256D4(MGTIMER **t)
{
    if ((*t)->stopF == 0) {
        (*t)->stopF = 1;
        (*t)->mode = 1;
    }
}


void fn_1_25700(MGTIMER **t)
{
    MgTimerRecordDispOn(*t);
}


/* Restarts the wrapped timer as a normal one. */
void fn_1_25730(MGTIMER **t)
{
    MgTimerKill(*t);
    *t = MgTimerCreate(0);
}


u8 fn_1_2576C(MGTIMER **t)
{
    return MgTimerDoneCheck(*t) != 0;
}


void fn_1_257AC(MGTIMER **t, s32 recordTime)
{
    if (_CheckFlag(0x10010) == 0) {
        MgTimerRecordSet(*t, recordTime);
    }
}


void fn_1_257F8(MGTIMER **t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(*t, r, g, b);
}
