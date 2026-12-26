#include "dolphin.h"

/* Version strings; each was its own source file in the original. */
const char StartupRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: startup.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char SubThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: subthread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char ThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: thread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";

/*
 * thread.cpp: the game runs on its own OS thread and hands control back and forth with a semaphore
 * (same code as m777DLL). Virtual calls are written as explicit vtable structs.
 */

extern void printf(const char *fmt, ...);
extern void *fn_1_19C1C(u32 size); /* operator new[] */
extern void OpDelete(void *ptr); /* operator delete */
extern void fn_1_19D00(void *ptr); /* operator delete[] */

typedef struct M751Sem_s {
    /* 0x0 */ OSThreadQueue queue;
    /* 0x8 */ s32 count;
} M751SEM; /* size 0xC */

extern void OSInitSemaphore(M751SEM *sem, s32 count);
extern s32 OSWaitSemaphore(M751SEM *sem);
extern s32 OSSignalSemaphore(M751SEM *sem);

#define STACK_MAGIC 0xDEADBABE

/* OS thread plus the stack it runs on. */
typedef struct M751OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M751OSTHREAD; /* size 0x320 */

struct ThreadObj_s;

typedef struct ThreadVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct ThreadObj_s *(*dtor)(struct ThreadObj_s *, s16);
    /* 0xC */ void (*run)(struct ThreadObj_s *, s32);
} THREADVT;

/* CThread: a thread that resumes/suspends with a semaphore handshake. */
typedef struct ThreadObj_s {
    /* 0x000 */ THREADVT *vt;
    /* 0x004 */ u8 pad4[4];
    /* 0x008 */ M751OSTHREAD os;
    /* 0x328 */ M751SEM sem;
    /* 0x334 */ s32 result;
} THREADOBJ; /* size 0x338 */

/* "thread.cpp" and its messages */
THREADOBJ *fn_1_2D55C(THREADOBJ *obj, s16 del);
THREADVT lbl_1_data_16F0 = { 0, 0, fn_1_2D55C, 0 };
char lbl_1_data_1700[] = "thread.cpp";
char lbl_1_data_170B[] = "OSCreateThread() failed.";
char lbl_1_data_1724[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_1761[] = "stack overflow\n";
u8 lbl_1_bss_A70; /* debug: fill and check the thread stacks */

void *ThreadEntry(void *arg);
M751OSTHREAD *fn_1_2D748(M751OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
void fn_1_2D84C(M751OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
M751OSTHREAD *fn_1_2D910(M751OSTHREAD *os, s16 del);
s32 fn_1_2DA28(M751OSTHREAD *os);
s32 fn_1_2DAC8(u32 *stack, s32 mode);
void fn_1_2DB3C(u32 *stack, s32 words);

/* Called by the game constructor; does nothing. */
void ThreadBaseNop(void)
{
}

OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* CThread constructor: owns a heap stack of stackSize bytes, runs at the creator's priority. */
THREADOBJ *fn_1_2D4E0(THREADOBJ *obj, u32 stackSize)
{
    s32 prio;

    obj->vt = &lbl_1_data_16F0;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_2D748(&obj->os, (void *(*)(void *))ThreadEntry, obj, stackSize, prio, 1);
    OSInitSemaphore(&obj->sem, 0);
    return obj;
}

/* CThread destructor. */
THREADOBJ *fn_1_2D55C(THREADOBJ *obj, s16 del)
{
    if (obj != 0) {
        obj->vt = &lbl_1_data_16F0;
        fn_1_2D910(&obj->os, -1);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

u8 ThreadIsTerminated(THREADOBJ *obj)
{
    OSThread *thread = &obj->os.thread;

    return OSIsThreadTerminated(thread) != 0;
}

/* Resumes the thread with arg and waits for it to signal back; returns the thread's result. */
s32 ThreadResume(THREADOBJ *obj, s32 arg)
{
    OSThread *thread = &obj->os.thread;

    if (OSIsThreadTerminated(thread)) {
        return obj->result;
    }
    obj->result = arg;
    {
        OSThread *t = &obj->os.thread;

        OSResumeThread(t);
    }
    {
        M751SEM *sem = &obj->sem;

        OSWaitSemaphore(sem);
    }
    return obj->result;
}

/* Called from the thread: hands a value back to the resumer and suspends itself. */
s32 ThreadYield(THREADOBJ *obj, s32 arg)
{
    obj->result = arg;
    {
        M751SEM *sem = &obj->sem;

        OSSignalSemaphore(sem);
    }
    {
        OSThread *t = &obj->os.thread;

        OSSuspendThread(t);
    }
    return obj->result;
}

/* OS thread entry: calls the object's virtual run function (vtable 0x0C), then releases the waiter. */
#pragma cplusplus on
/* C++ view used only for the virtual call (vptr at 0, slot 0 is vtable + 8). */
struct ThreadV {
    virtual ThreadV *Dtor(s16 del);
    virtual void Run(s32 arg);
};

void *ThreadEntry(void *arg)
{
    THREADOBJ *obj = (THREADOBJ *)arg;

    ((ThreadV *)obj)->Run(obj->result);
    {
        M751SEM *sem = &obj->sem;

        OSSignalSemaphore(sem);
    }
    return 0;
}
#pragma cplusplus reset

/* OS thread with a heap-allocated stack. */
M751OSTHREAD *fn_1_2D748(M751OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_19C1C(words * 4);

    os->stackMem = stack;
    fn_1_2D84C(os, func, arg, stack, words, prio, attr);
    return os;
}

/* OS thread on a caller-owned stack. */
M751OSTHREAD *fn_1_2D7D0(M751OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr)
{
    s32 words;

    os->stackMem = NULL;
    words = stackSize / 4;
    fn_1_2D84C(os, func, arg, stack, words, prio, attr);
    return os;
}

/* Fills the stack with the guard pattern and creates the thread. */
void fn_1_2D84C(M751OSTHREAD *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    fn_1_2DB3C(stack, stackWords);
    fn_1_2DAC8(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_1700, 0x66, lbl_1_data_170B);
    }
}

/* OS thread destructor: cancels the thread, reports stack usage in debug builds, frees the stack. */
M751OSTHREAD *fn_1_2D910(M751OSTHREAD *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_A70 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = fn_1_2DA28(os);
            printf(lbl_1_data_1724, os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_19D00(os->stackMem);
        if (del > 0) {
            OpDelete(os);
        }
    }
    return os;
}

/* Returns how many bytes at the bottom of the stack were never touched. */
s32 fn_1_2DA28(M751OSTHREAD *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (fn_1_2DAC8(base, 1) != 0) {
        OSPanic(lbl_1_data_1700, 0x85, lbl_1_data_1761);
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
s32 fn_1_2DAC8(u32 *stack, s32 mode)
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
void fn_1_2DB3C(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_A70 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}
