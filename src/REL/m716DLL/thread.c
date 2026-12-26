#include "dolphin.h"

/*
 * REL entry/exit plus the CThread class (OS thread wrapper: thread.cpp, "OSCreateThread() failed.", semaphore
 * handshake, stack overflow check). Only the executor is a body; the thread methods are prototypes.
 * _prolog runs the static constructors (ExecStatic walks a null terminated table), then ObjectSetup.
 */

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

extern void ObjectSetup(void);

void ExecStatic(const VoidFunc *table);
void ThreadBaseNop(void);
struct OsThreadW_s;
struct CThread_s;
s32 ThreadCurrentPriority(void);
struct CThread_s *fn_1_24BC0(struct CThread_s *obj, u32 stackSize);
struct CThread_s *fn_1_24C3C(struct CThread_s *thread, s16 del);
u8 ThreadIsTerminated(struct CThread_s *obj);
s32 ThreadResume(struct CThread_s *thread, s32 arg);
s32 ThreadYield(struct CThread_s *thread, s32 arg);
void *ThreadEntry(struct CThread_s *obj);
struct OsThreadW_s *fn_1_24E28(struct OsThreadW_s *os, void *(*func)(struct CThread_s *), struct CThread_s *arg, u32 stackSize, s32 prio, u16 attr);
struct OsThreadW_s *fn_1_24EB0(struct OsThreadW_s *os, void *(*func)(struct CThread_s *), struct CThread_s *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_24F2C(struct OsThreadW_s *os, void *(*func)(struct CThread_s *), struct CThread_s *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
struct OsThreadW_s *fn_1_24FF0(struct OsThreadW_s *os, s16 del);
s32 fn_1_25108(struct OsThreadW_s *os);
s32 fn_1_251A8(u32 *stack, s32 mode);
void fn_1_2521C(u32 *stack, s32 words);

void _prolog(void)
{
    ExecStatic(_ctors);
    ObjectSetup();
}

void _epilog(void)
{
    ExecStatic(_dtors);
}

void ExecStatic(const VoidFunc *table)
{
    VoidFunc fn;

    while ((fn = *table++) != 0) {
        fn();
    }
}

void ThreadBaseNop(void)
{
}

/* ===== Job r1p2: CThread destructor, OS thread wrapper ===== */

extern void printf(const char *fmt, ...);
extern void __dl__FPv(void *ptr);
extern void fn_1_11520(void *ptr); /* operator delete[] */
extern u8 lbl_1_bss_A58;
extern char lbl_1_data_1820[]; /* "thread.cpp" */
extern char lbl_1_data_1844[]; /* stack usage report */
extern char lbl_1_data_1881[]; /* assertion text */
extern void *lbl_1_data_1810[];
extern char lbl_1_data_182B[]; /* "OSCreateThread() failed." */

#define STACK_MAGIC 0xDEADBABE

/* OS thread plus the stack it runs on (thread.cpp). */
typedef struct OsThreadW_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} OSTHREADW; /* size 0x320 */

struct CThread_s;
typedef struct ThreadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*run)(struct CThread_s *obj, s32 arg);
} THREADVTBL;

/* CThread: vtable at +0, the OS thread at +8. */
typedef struct CThread_s {
    /* 0x000 */ THREADVTBL *vtbl;
    /* 0x004 */ u8 pad4[4];
    /* 0x008 */ OSTHREADW os;
    /* 0x328 */ u8 sem[0xC]; /* OSSemaphore handshake */
    /* 0x334 */ s32 result; /* value passed across the handshake */
} CTHREAD;

extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);

#pragma dont_inline on
/* Game side: runs the thread until it yields; returns the value it yielded with. */
s32 ThreadResume(CTHREAD *obj, s32 arg)
{
    OSThread *thread = &obj->os.thread;
    OSThread *t2;
    u8 *sem;

    if (OSIsThreadTerminated(thread)) {
        return obj->result;
    }
    obj->result = arg;
    t2 = &obj->os.thread;
    OSResumeThread(t2);
    sem = obj->sem;
    OSWaitSemaphore(sem);
    return obj->result;
}

/* Thread side: hands control back to ThreadResume and sleeps until the next resume. */
s32 ThreadYield(CTHREAD *obj, s32 arg)
{
    u8 *sem;
    OSThread *thread;

    obj->result = arg;
    sem = obj->sem;
    OSSignalSemaphore(sem);
    thread = &obj->os.thread;
    OSSuspendThread(thread);
    return obj->result;
}

/* CThread destructor. */
CTHREAD *fn_1_24C3C(CTHREAD *thread, s16 del)
{
    if (thread != 0) {
        thread->vtbl = (THREADVTBL *)lbl_1_data_1810;
        fn_1_24FF0(&thread->os, -1);
        if (del > 0) {
            __dl__FPv(thread);
        }
    }
    return thread;
}

/* OS thread destructor: cancels the thread, reports stack usage in debug builds, frees the stack. */
OSTHREADW *fn_1_24FF0(OSTHREADW *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_A58 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = fn_1_25108(os);
            printf(lbl_1_data_1844, os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_11520(os->stackMem);
        if (del > 0) {
            __dl__FPv(os);
        }
    }
    return os;
}

/* Returns how many bytes at the bottom of the stack were never touched. */
s32 fn_1_25108(OSTHREADW *os)
{
    u32 *base = (u32 *)os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (fn_1_251A8(base, 1) != 0) {
        OSPanic(lbl_1_data_1820, 0x85, lbl_1_data_1881);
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
s32 fn_1_251A8(u32 *stack, s32 mode)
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

extern void *__nwa__FUl(u32 size);
extern void OSInitSemaphore(void *sem, s32 count);

s32 ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* CThread ctor: vtable data_1810, OS thread on a heap stack running ThreadEntry, semaphore at 0. */
CTHREAD *fn_1_24BC0(CTHREAD *obj, u32 volatile stackSize)
{
    OSPriority prio;

    obj->vtbl = (THREADVTBL *)lbl_1_data_1810;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_24E28(&obj->os, ThreadEntry, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

u8 ThreadIsTerminated(CTHREAD *obj)
{
    OSThread *thread = &obj->os.thread;

    return OSIsThreadTerminated(thread) != 0;
}

/* OS thread entry: calls the object's virtual run function (vtable 0x0C), then releases the waiter. */
void *ThreadEntry(CTHREAD *volatile arg)
{
    CTHREAD *obj = arg;
    u8 *sem;

    obj->vtbl->run(obj, obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}

/* OS thread with a heap-allocated stack. */
OSTHREADW *fn_1_24E28(OSTHREADW *os, void *(*volatile func)(CTHREAD *), CTHREAD *volatile arg, u32 volatile stackSize,
                      s32 volatile prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = __nwa__FUl(words * 4);

    os->stackMem = stack;
    fn_1_24F2C(os, func, arg, stack, words, prio, attr);
    return os;
}

/* OS thread on a caller-owned stack. */
OSTHREADW *fn_1_24EB0(OSTHREADW *os, void *(*volatile func)(CTHREAD *), CTHREAD *volatile arg, u32 *volatile stack,
                      u32 volatile stackSize, s32 volatile prio, u16 attr)
{
    s32 words;

    os->stackMem = 0;
    words = stackSize / 4;
    fn_1_24F2C(os, func, arg, stack, words, prio, attr);
    return os;
}

/* Fills the stack with the guard pattern and creates the thread. */
void fn_1_24F2C(OSTHREADW *volatile os, void *(*volatile func)(CTHREAD *), CTHREAD *volatile arg, u32 *stack,
                s32 stackWords, s32 volatile prio, u16 attr)
{
    s32 ok;

    fn_1_2521C(stack, stackWords);
    fn_1_251A8(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_1820, 0x66, lbl_1_data_182B);
    }
}

/* Debug builds fill the whole stack with the guard pattern. */
void fn_1_2521C(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_A58 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}
#pragma dont_inline reset
