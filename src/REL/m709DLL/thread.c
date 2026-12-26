#include "dolphin.h"

/*
 * subthread.cpp / thread.cpp: the CThread wrapper the game object derives from. The game logic runs on its own
 * OS thread; the om frame resumes it (ThreadResume) and the game thread hands control back (ThreadYield).
 */

#define STACK_MAGIC 0xDEADBABE

typedef void (*VoidFunc)(void);

/* CThread (size 0x338): vtable, OS thread with its heap stack, a semaphore and the value passed across a switch. */
typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u32 *stackMem;
    /* 0x324 */ u8 unk324[4];
    /* 0x328 */ u8 sem[0xC]; /* OSSemaphore */
    /* 0x334 */ s32 result;
} THREADOBJ;

/* OS thread plus the heap stack it runs on (thread.cpp); lives at THREADOBJ + 8. */
typedef struct OsThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} OSTHREADOBJ;

typedef struct ThreadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ THREADOBJ *(*dtor)(THREADOBJ *obj, s16 del);
    /* 0x0C */ void (*run)(THREADOBJ *obj, s32 arg);
} THREADVTBL;

extern void *fn_1_1E850(u32 size); /* operator new[] */
extern void fn_1_1E934(void *ptr); /* operator delete[] */
extern void OpDelete(void *ptr);
extern int printf(const char *fmt, ...);
extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);

const char SubThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: subthread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char ThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: thread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";

THREADOBJ *ThreadObj_dtor(THREADOBJ *obj, s16 del);

void *ThreadVtbl[4] = { 0, 0, ThreadObj_dtor, 0 };
char ThreadFileName[] = "thread.cpp";
char ThreadCreateFailMsg[] = "OSCreateThread() failed.";
char ThreadStackMsg[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char ThreadOverflowMsg[] = "stack overflow\n";

u8 ThreadDebug;

void *ThreadEntry(void *arg);
OSTHREADOBJ *OsThread_ctor(OSTHREADOBJ *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
OSTHREADOBJ *OsThread_ctorStack(OSTHREADOBJ *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio,
                                u16 attr);
void OsThread_Create(OSTHREADOBJ *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
OSTHREADOBJ *OsThread_dtor(OSTHREADOBJ *os, s16 del);
s32 OsThread_StackRemain(OSTHREADOBJ *os);
s32 OsThread_StackGuard(u32 *stack, s32 mode);
void OsThread_StackFill(u32 *stack, s32 words);

void ThreadBaseNop(void)
{
}

OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* CThread constructor: owns a heap stack of stackSize bytes, runs at the creator's priority. */
THREADOBJ *ThreadObj_ctor(THREADOBJ *obj, s32 stackSize)
{
    OSPriority prio;

    obj->vtbl = ThreadVtbl;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    OsThread_ctor((OSTHREADOBJ *)&obj->thread, ThreadEntry, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

/* CThread destructor. */
THREADOBJ *ThreadObj_dtor(THREADOBJ *obj, s16 del)
{
    if (obj != 0) {
        obj->vtbl = ThreadVtbl;
        OsThread_dtor((OSTHREADOBJ *)&obj->thread, -1);
        if (del > 0) {
            OpDelete(obj);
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

/* OS thread entry: calls the object's virtual run function (vtable 0x0C), then releases the waiter. */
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
OSTHREADOBJ *OsThread_ctor(OSTHREADOBJ *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_1E850(words * 4);

    os->stackMem = stack;
    OsThread_Create(os, func, arg, stack, words, prio, attr);
    return os;
}

/* OS thread on a caller-owned stack. */
OSTHREADOBJ *OsThread_ctorStack(OSTHREADOBJ *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio,
                                u16 attr)
{
    s32 words;

    os->stackMem = NULL;
    words = stackSize / 4;
    OsThread_Create(os, func, arg, stack, words, prio, attr);
    return os;
}

/* Fills the stack with the guard pattern and creates the thread. */
void OsThread_Create(OSTHREADOBJ *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    OsThread_StackFill(stack, stackWords);
    OsThread_StackGuard(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(ThreadFileName, 0x66, ThreadCreateFailMsg);
    }
}

/* OS thread destructor: cancels the thread, reports stack usage in debug builds, frees the stack. */
OSTHREADOBJ *OsThread_dtor(OSTHREADOBJ *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (ThreadDebug != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = OsThread_StackRemain(os);
            printf(ThreadStackMsg, os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_1E934(os->stackMem);
        if (del > 0) {
            OpDelete(os);
        }
    }
    return os;
}

/* Returns how many bytes at the bottom of the stack were never touched. */
s32 OsThread_StackRemain(OSTHREADOBJ *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (OsThread_StackGuard(base, 1) != 0) {
        OSPanic(ThreadFileName, 0x85, ThreadOverflowMsg);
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
s32 OsThread_StackGuard(u32 *stack, s32 mode)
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
void OsThread_StackFill(u32 *stack, s32 words)
{
    u32 *end;

    if (ThreadDebug != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}
