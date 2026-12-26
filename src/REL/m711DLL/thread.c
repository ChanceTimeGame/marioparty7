#include "dolphin.h"
#define STD_DELETE fn_1_12CF4
#include "REL/std_views.h"

/* Thread wrapper class: the game runs on its own OS thread and hands control back and forth with a semaphore. */

typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;

extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);
extern int printf(const char *fmt, ...);
extern void *fn_1_12C74(u32 size);
extern void fn_1_12CF4(void *ptr);
extern void fn_1_12D58(void *ptr);
extern void fn_1_2570C(u32 *stack, s32 words);
extern s32 fn_1_25698(s32 *x, s32 y);
extern s32 fn_1_255F8(OSThread *thread);
extern OSThread *fn_1_254E0(OSThread *thread, s16 del);
extern THREADOBJ *fn_1_2512C(THREADOBJ *obj, s16 del);

/* Thread vtable: slot 2 is the destructor, slot 3 the run function (null in the base). */
void *lbl_1_data_980[4] = { 0, 0, fn_1_2512C, 0 };
char lbl_1_data_990[] = "thread.cpp";
char lbl_1_data_99B[] = "OSCreateThread() failed.";
char lbl_1_data_9B4[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_9F1[] = "stack overflow\n";
u8 lbl_1_bss_DB0; /* debug: fill and check the thread stacks */

void ThreadBaseNop(void)
{
}

OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* Thread constructor: sets the vtable, creates the OS thread with a stack, and inits its semaphore. */
#pragma cplusplus on
namespace std {
namespace __fn_1_250B0 {
struct OSThread;
extern "C" OSThread *OSGetCurrentThread(void);
extern "C" s32 OSGetThreadPriority(OSThread *thread);
extern "C" void OSInitSemaphore(void *semaphore, s32 count);
extern "C" void *ThreadEntry(void *workerContext);
struct ThreadWorker {
    void *vtable;
    u32 pad04;
    u8 thread[0x320];
    u8 semaphore[12];
    void *exchangedArgument;
};
extern "C" void *fn_1_25318(void *self, void *(*entry)(void *), void *argument, u32 stackBytes, s32 priority, u16 flags);
inline s32 queryCurrentThreadPriority() { return OSGetThreadPriority(OSGetCurrentThread()); }
extern "C" ThreadWorker *fn_1_250B0(ThreadWorker *self, u32 stackBytes)
{
    self->vtable = lbl_1_data_980;
    fn_1_25318(reinterpret_cast<u8 *>(self) + 8, ThreadEntry, self, stackBytes, queryCurrentThreadPriority(), 1);
    OSInitSemaphore(&self->semaphore, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Thread destructor: resets the vtable, tears down the OS thread, and frees the object if del > 0. */
THREADOBJ *fn_1_2512C(THREADOBJ *obj, s16 del)
{
    if (obj != 0) {
        obj->vtbl = lbl_1_data_980;
        fn_1_254E0(&obj->thread, -1);
        if (del > 0) {
            fn_1_12CF4(obj);
        }
    }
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
    OSThread *thread;

    obj->result = arg;
    sem = obj->sem;
    OSSignalSemaphore(sem);
    thread = &obj->thread;
    OSSuspendThread(thread);
    return obj->result;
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

/* Creates the stack buffer (stackSize / 4 words, kept at thread+0x318) and starts the thread. */
#pragma cplusplus on
namespace std {
namespace __fn_1_25318 {
typedef void *(*ThreadFunction)(void *);
struct CThread {
    u8 thread[0x304];
    u8 *stackBase;
    u32 *stackEnd;
    u32 more[3];
    u32 *storage;
};
extern "C" void *fn_1_12C74(u32 size);
extern "C" void fn_1_2541C(CThread *self, ThreadFunction entry, void *argument, u32 *stack, u32 words, s32 priority, u16 flags);
extern "C" CThread *fn_1_25318(CThread *self, ThreadFunction entry, void *argument, u32 stackBytes, s32 priority, u16 flags)
{
    u32 stackWords = stackBytes / sizeof(u32);
    u32 *stackStorage = static_cast<u32 *>(fn_1_12C74(stackWords * sizeof(u32)));
    self->storage = stackStorage;
    fn_1_2541C(self, entry, argument, stackStorage, stackWords, priority, flags);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Starts the thread on a caller-owned stack (thread+0x318 cleared). */
#pragma cplusplus on
namespace std {
namespace __fn_1_253A0 {
typedef void *(*ThreadFunction)(void *);
struct CThread {
    u8 thread[0x304];
    u8 *stackBase;
    u32 *stackEnd;
    u32 more[3];
    u32 *storage;
};
extern "C" void fn_1_2541C(CThread *self, ThreadFunction entry, void *argument, u32 *stack, u32 words, s32 priority, u16 flags);
extern "C" CThread *fn_1_253A0(CThread *self, ThreadFunction entry, void *argument, void *stack, u32 stackBytes, s32 priority, u16 flags)
{
    self->storage = 0;
    u32 stackWords = stackBytes / sizeof(u32);
    fn_1_2541C(self, entry, argument, static_cast<u32 *>(stack), stackWords, priority, flags);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Fills the stack (debug), writes the guard words at its end and creates the thread suspended. */
#pragma cplusplus on
extern "C" void fn_1_2541C(OSThread *thread, void *(*func)(void *), void *param, u32 *stack, s32 stackWords,
                s32 prio, u16 attr)
{
    bool ok;

    fn_1_2570C(stack, stackWords);
    fn_1_25698((s32 *)stack, 0);
    ok = OSCreateThread(thread, func, param, stack + stackWords, stackWords * 4, prio, attr);
    if (!ok) {
        OSPanic(lbl_1_data_990, 0x66, lbl_1_data_99B);
    }
}
#pragma cplusplus reset

/* Tears down the OS thread: cancels it if still running, logs the unused stack, frees the stack buffer, and frees the thread if del > 0. */
#pragma cplusplus on
namespace std {
namespace __fn_1_254E0 {
typedef void *(*ThreadFunction)(void *);
struct CThread {
    u8 thread[0x304];
    u8 *stackBase;
    u32 *stackEnd;
    u32 more[3];
    u32 *storage;
};
extern "C" s32 OSIsThreadTerminated(CThread *thread);
extern "C" void OSCancelThread(CThread *thread);
extern "C" u32 fn_1_255F8(CThread *self);
extern "C" int printf(const char *format, ...);
extern "C" void fn_1_12D58(void *storage);
extern "C" CThread *fn_1_254E0(CThread *self, s16 mode)
{
    if (self) {
        if (!OSIsThreadTerminated(self)) {
            OSCancelThread(self);
        }
        if (lbl_1_bss_DB0) {
            u32 totalStackBytes = self->stackBase - reinterpret_cast<u8 *>(self->stackEnd);
            u32 unusedStackBytes = fn_1_255F8(self);
            printf(lbl_1_data_9B4, self, unusedStackBytes, totalStackBytes, 100.0 * unusedStackBytes / totalStackBytes);
        }
        fn_1_12D58(self->storage);
        if (mode > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#define STACK_PATTERN 0xDEADBABE


/* Counts the untouched (0xDEADBABE) words at the bottom of the stack, in bytes. Panics if the guard words are gone. */
s32 fn_1_255F8(OSThread *thread)
{
    u32 *end = thread->stackEnd;
    u32 *p;
    u32 *top;

    if (fn_1_25698((s32 *)end, 1)) {
        OSPanic(lbl_1_data_990, 0x85, lbl_1_data_9F1);
    }
    p = end;
    top = (u32 *)thread->stackBase;
    while (p < top) {
        if (*p != STACK_PATTERN) {
            break;
        }
        p++;
    }
    return (u8 *)p - (u8 *)end;
}

#pragma dont_inline on
/**
 * y = 0: fills 8 words starting at x with 0xDEADBABE
 * y = 1: checks that 8 works starting at x are 0xDEADBABE
 *
 * returns 1 if the check fails
 */
s32 fn_1_25698(s32 *x, s32 y)
{
    s32 *end = x + 8;

    switch (y) {
        case 0: // fill
            for (; x != end; x++) {
                *x = 0xDEADBABE;
            }
            break;
        case 1: // check
            for (; x != end;) {
                if (*x++ != 0xDEADBABE) {
                    return 1;
                }
            }
            break;
    }
    return 0;
}

/* Debug builds fill the whole stack with the guard pattern. */
void fn_1_2570C(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_DB0 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_PATTERN;
        }
    }
}

#pragma dont_inline reset
