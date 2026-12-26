#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"

/*
 * thread.cpp of the m701 C++ engine: an OS thread wrapper class (CThread) whose body runs the game
 * sequencer, and a small MgTimer wrapper. Same code as m702DLL/m777DLL.
 */

typedef void (*VoidFunc)(void);

struct ThreadObj_s;
typedef struct ThreadVt_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ struct ThreadObj_s *(*dtor)(struct ThreadObj_s *obj, s16 del);
    /* 0xC */ void (*run)(struct ThreadObj_s *obj, s32 arg);
} THREADVT;

/* OS thread plus the heap stack it runs on. */
typedef struct M701OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M701OSTHREAD; /* size 0x320 */

/* CThread: resumes/suspends with a semaphore handshake. */
typedef struct ThreadObj_s {
    /* 0x000 */ THREADVT *vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread; /* first member of an M701OSTHREAD */
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC]; /* OSSemaphore */
    /* 0x334 */ s32 result;
} THREADOBJ; /* size 0x338 */

#define STACK_MAGIC 0xDEADBABE

extern void printf(const char *fmt, ...);
extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);
extern void fn_1_186F0(void *ptr); /* operator delete */
extern void *fn_1_18670(u32 size); /* operator new[] */
extern void fn_1_18754(void *ptr); /* operator delete[] */

void fn_1_2A2E0(void);
OSPriority ThreadCurrentPriority(void);
THREADOBJ *fn_1_2A308(THREADOBJ *obj, u32 stackSize);
THREADOBJ *fn_1_2A384(THREADOBJ *obj, s16 del);
u8 ThreadIsTerminated(THREADOBJ *obj);
s32 ThreadResume(THREADOBJ *obj, s32 arg);
s32 ThreadYield(THREADOBJ *obj, s32 arg);
void *ThreadEntry(void *arg);
M701OSTHREAD *fn_1_2A570(M701OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
M701OSTHREAD *fn_1_2A5F8(M701OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_2A674(M701OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
M701OSTHREAD *fn_1_2A738(M701OSTHREAD *os, s16 del);
s32 fn_1_2A850(M701OSTHREAD *os);
s32 fn_1_2A8F0(u32 *stack, s32 mode);
void fn_1_2A964(u32 *stack, s32 words);

THREADVT lbl_1_data_12C8 = { { 0, 0 }, fn_1_2A384, 0 }; /* CThread vtable (run is pure virtual) */


/* .bss: set in debug builds to fill thread stacks and print stack usage */
u8 lbl_1_bss_AF0;

void fn_1_2A2E0(void)
{
}

OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* CThread constructor: owns a heap stack of stackSize bytes, runs at the creator's priority. */
THREADOBJ *fn_1_2A308(THREADOBJ *obj, u32 stackSize)
{
    s32 prio;

    obj->vtbl = &lbl_1_data_12C8;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_2A570((M701OSTHREAD *)&obj->thread, ThreadEntry, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

/* CThread destructor. */
THREADOBJ *fn_1_2A384(THREADOBJ *obj, s16 del)
{
    if (obj != 0) {
        obj->vtbl = &lbl_1_data_12C8;
        fn_1_2A738((M701OSTHREAD *)&obj->thread, -1);
        if (del > 0) {
            fn_1_186F0(obj);
        }
    }
    return obj;
}


u8 ThreadIsTerminated(THREADOBJ *obj)
{
    OSThread *thread = &obj->thread;

    return OSIsThreadTerminated(thread) != 0;
}


/* Scheduler side: run the game thread until it yields (or return the last result if it has finished). */
s32 ThreadResume(THREADOBJ *obj, s32 arg)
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
s32 ThreadYield(THREADOBJ *obj, s32 arg)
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


#pragma cplusplus on
class ThreadObjV {
public:
    virtual ~ThreadObjV() = 0;
    virtual void run(s32 arg) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void *ThreadEntry(void *arg)
{
    THREADOBJ *obj = (THREADOBJ *)arg;

    u8 *sem;

    ((ThreadObjV *)obj)->run(obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}
#pragma cplusplus off


/* OS thread with a heap-allocated stack. */
M701OSTHREAD *fn_1_2A570(M701OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_18670(words * 4);

    os->stackMem = stack;
    fn_1_2A674(os, func, arg, stack, words, prio, attr);
    return os;
}


/* OS thread on a caller-owned stack. */
M701OSTHREAD *fn_1_2A5F8(M701OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr)
{
    s32 words;

    os->stackMem = NULL;
    words = stackSize / 4;
    fn_1_2A674(os, func, arg, stack, words, prio, attr);
    return os;
}


/* Fills the stack with the guard pattern and creates the thread. */
char lbl_1_data_12D8[] = "thread.cpp";
char lbl_1_data_12E3[] = "OSCreateThread() failed.";
void fn_1_2A674(M701OSTHREAD *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    fn_1_2A964(stack, stackWords);
    fn_1_2A8F0(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_12D8, 0x66, lbl_1_data_12E3);
    }
}


/* OS thread destructor: cancels the thread, reports stack usage in debug builds, frees the stack. */
M701OSTHREAD *fn_1_2A738(M701OSTHREAD *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_AF0 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = fn_1_2A850(os);
            printf("delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n", os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_18754(os->stackMem);
        if (del > 0) {
            fn_1_186F0(os);
        }
    }
    return os;
}


/* Returns how many bytes at the bottom of the stack were never touched. */
s32 fn_1_2A850(M701OSTHREAD *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (fn_1_2A8F0(base, 1) != 0) {
        OSPanic(lbl_1_data_12D8, 0x85, "stack overflow\n");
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
s32 fn_1_2A8F0(u32 *stack, s32 mode)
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
void fn_1_2A964(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_AF0 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}

