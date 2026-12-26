#include "dolphin.h"
#include "REL/std_views.h"

/*
 * Thread wrapper class: the game runs on its own OS thread and hands control back and forth with a semaphore
 * (ThreadResume / ThreadYield). Same code as m784DLL/thread.c plus the thread core (stack allocation, stack
 * fill/check). Layout of the thread core: OSThread, then a pointer to the heap stack.
 */

typedef struct ThreadCore_s {
    /* 0x000 */ OSThread os;
    /* 0x318 */ u32 *stack;
} THREADCORE;

typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ THREADCORE core;
    /* 0x31C */ u8 unk31C[0x328 - 0x31C];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;

#define OpNew __nw__FUl /* operator new(unsigned long), see main.c */
extern void *OpNew(u32 size);
extern void *OpNewArr(u32 size);
extern void OpDelete(void *ptr);
extern void OpDeleteArr(void *ptr);
extern int printf(const char *fmt, ...);
extern void OSInitSemaphore(void *sem, s32 count);
typedef struct M737Sem_s {
    /* 0x0 */ OSThreadQueue queue;
    /* 0x8 */ s32 count;
} M735SEM;

typedef struct M737OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M735OSTHREAD;

struct M735Thread_s;

typedef struct M737ThreadVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M735Thread_s *(*dtor)(struct M735Thread_s *, s16);
    /* 0xC */ void (*run)(struct M735Thread_s *, void *);
} M735THREADVT;

typedef struct M735Thread_s {
    /* 0x000 */ M735THREADVT *vt;
    /* 0x004 */ u8 pad4[4];
    /* 0x008 */ M735OSTHREAD os;
    /* 0x328 */ M735SEM sem;
    /* 0x334 */ void *retVal;
} M735THREAD;

s32 OSWaitSemaphore(M735SEM *sem);
extern s32 OSSignalSemaphore(void *sem);

THREADOBJ *ThreadDtor(THREADOBJ *obj, s16 del);
void *lbl_1_data_1FB8[4] = { 0, 0, ThreadDtor, 0 };
char lbl_1_data_1FC8[] = "thread.cpp";
char lbl_1_data_1FD3[] = "OSCreateThread() failed.";
char lbl_1_data_1FEC[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_2029[] = "stack overflow\n";
u8 lbl_1_bss_B98;

extern THREADCORE *ThreadCore_Dtor(THREADCORE *core, s16 del);
extern void ThreadCore_Create(THREADCORE *core, void *(*entry)(void *), void *arg, u32 *stack, u32 words,
                              OSPriority prio, u16 attr);
extern void *ThreadEntry(THREADOBJ *obj);
extern THREADOBJ *ThreadDtor(THREADOBJ *obj, s16 del);
extern THREADCORE *ThreadCore_New(THREADCORE *core, void *(*entry)(void *), void *arg, u32 stackBytes,
                                  OSPriority prio, u16 attr);
extern u32 ThreadCore_StackFree(THREADCORE *core);
extern s32 ThreadCore_StackCheck(u32 *stack, s32 mode);
extern void ThreadCore_StackFill(u32 *stack, u32 words);

void ThreadBaseNop(void)
{
}

OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* Constructor: base vtable, then create the OS thread on the caller's priority, with ThreadEntry as the body. */
#pragma cplusplus on
namespace std {
namespace __ThreadCtor {
struct OSThread;
extern "C" OSThread *OSGetCurrentThread(void);
extern "C" s32 OSGetThreadPriority(OSThread *thread);
extern "C" void OSInitSemaphore(void *semaphore, s32 count);
extern "C" void *ThreadEntry(void *workerContext);
extern "C" void *lbl_1_data_1FB8[];
struct ThreadWorker {
    void *vtable;
    u32 pad04;
    u8 thread[0x320];
    u8 semaphore[12];
    void *exchangedArgument;
};
extern "C" void *ThreadCore_New(void *self, void *(*entry)(void *), void *argument, u32 stackBytes, s32 priority, u16 flags);
inline s32 queryCurrentThreadPriority() { return OSGetThreadPriority(OSGetCurrentThread()); }
extern "C" ThreadWorker *ThreadCtor(ThreadWorker *self, u32 stackBytes)
{
    self->vtable = lbl_1_data_1FB8;
    ThreadCore_New(reinterpret_cast<u8 *>(self) + 8, ThreadEntry, self, stackBytes, queryCurrentThreadPriority(), 1);
    OSInitSemaphore(&self->semaphore, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

THREADOBJ *ThreadDtor(THREADOBJ *obj, s16 del)
{
    if (obj != 0) {
        obj->vtbl = lbl_1_data_1FB8;
        ThreadCore_Dtor(&obj->core, -1);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

u8 ThreadIsTerminated(THREADOBJ *obj)
{
    OSThread *thread = &obj->core.os;

    return OSIsThreadTerminated(thread) != 0;
}

void * ThreadResume(M735THREAD *thread, void *arg)
{
    M735OSTHREAD *a = &thread->os;
    M735OSTHREAD *b;
    M735SEM *c;

    if (OSIsThreadTerminated(&a->thread)) {
        return thread->retVal;
    }
    thread->retVal = arg;
    b = &thread->os;
    OSResumeThread(&b->thread);
    c = &thread->sem;
    OSWaitSemaphore((void *)c);
    return thread->retVal;
}

void *ThreadYield(M735THREAD *thread, void *arg)
{
    M735SEM *a;
    M735OSTHREAD *b;

    thread->retVal = arg;
    a = &thread->sem;
    OSSignalSemaphore(a);
    b = &thread->os;
    OSSuspendThread(&b->thread);
    return thread->retVal;
}

/* OS thread entry: calls the object's virtual run function (vtable 0x0C), then releases the waiter. */
#pragma cplusplus on
namespace std {
namespace __ThreadEntry {
struct OSSemaphore;
extern "C" void OSSignalSemaphore(OSSemaphore *semaphore);
struct ThreadSemaphore {
    u8 semaphore[12];
    operator OSSemaphore *() { return reinterpret_cast<OSSemaphore *>(&semaphore); }
};
struct ThreadWorker {
    virtual ~ThreadWorker();
    virtual void run(void *argument);
    u8 pad04[0x324];
    ThreadSemaphore handoffSemaphore;
    void *exchangedArgument;
};
extern "C" void *ThreadEntry(void *workerContext)
{
    ThreadWorker *worker = static_cast<ThreadWorker *>(workerContext);
    worker->run(worker->exchangedArgument);
    OSSignalSemaphore(worker->handoffSemaphore);
    return 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Allocates the stack (stackBytes) on the heap and creates the thread. */
THREADCORE *ThreadCore_New(THREADCORE *core, void *(*entry)(void *), void *arg, u32 stackBytes, OSPriority prio,
                           u16 attr)
{
    u32 words = stackBytes >> 2;
    u32 *stack = OpNewArr(words * 4);

    core->stack = stack;
    ThreadCore_Create(core, entry, arg, stack, words, prio, attr);
    return core;
}

/* Same, with a caller supplied stack. */
THREADCORE *ThreadCore_Init(THREADCORE *core, void *(*entry)(void *), void *arg, u32 *stack, u32 stackBytes,
                            OSPriority prio, u16 attr)
{
    u32 words;

    core->stack = 0;
    words = stackBytes >> 2;
    ThreadCore_Create(core, entry, arg, stack, words, prio, attr);
    return core;
}

void ThreadCore_Create(THREADCORE *core, void *(*entry)(void *), void *arg, u32 *stack, u32 words,
                       OSPriority prio, u16 attr)
{
    BOOL ok;

    ThreadCore_StackFill(stack, words);
    ThreadCore_StackCheck(stack, 0);
    ok = (u8)(OSCreateThread(&core->os, entry, arg, stack + words, words * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_1FC8, 0x66, lbl_1_data_1FD3);
    }
}

/* Destructor: cancels the thread, prints the stack usage in debug mode and frees the stack. */
THREADCORE *ThreadCore_Dtor(THREADCORE *core, s16 del)
{
    if (core != 0) {
        u32 total;
        u32 remain;

        if (!OSIsThreadTerminated(&core->os)) {
            OSCancelThread(&core->os);
        }
        if (lbl_1_bss_B98 != 0) {
            total = (u32)core->os.stackBase - (u32)core->os.stackEnd;
            remain = ThreadCore_StackFree(core);
            printf(lbl_1_data_1FEC, core, remain, total, 100.0 * remain / total);
        }
        OpDeleteArr(core->stack);
        if (del > 0) {
            OpDelete(core);
        }
    }
    return core;
}

/* Number of untouched bytes (still holding the fill pattern) at the low end of the stack. */
u32 ThreadCore_StackFree(THREADCORE *core)
{
    u32 *base = core->os.stackEnd;
    u32 *cur;
    u32 *end;

    if (ThreadCore_StackCheck(base, 1) != 0) {
        OSPanic(lbl_1_data_1FC8, 0x85, lbl_1_data_2029);
    }
    cur = base;
    end = (u32 *)core->os.stackBase;
    while (cur < end) {
        if (*cur != 0xDEADBABE) {
            break;
        }
        cur++;
    }
    return (u32)cur - (u32)base;
}

/* mode 0: write the guard pattern into the lowest 8 words; mode 1: returns 1 if the guard was overwritten. */
#define STACK_MAGIC 0xDEADBABE
s32 ThreadCore_StackCheck(u32 *stack, s32 mode)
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

void ThreadCore_StackFill(u32 *stack, u32 words)
{
    if (lbl_1_bss_B98 != 0) {
        u32 *end = stack + words;

        while (stack != end) {
            *stack = 0xDEADBABE;
            stack++;
        }
    }
}
