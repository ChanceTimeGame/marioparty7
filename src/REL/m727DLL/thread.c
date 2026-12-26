#include "dolphin.h"
#include "REL/std_views.h"

/* Thread wrapper class: the game runs on its own OS thread and hands control back and forth with a semaphore. */

struct ThreadObj_s;
typedef struct ThreadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*run)(struct ThreadObj_s *obj, s32 arg);
} THREADVTBL;

typedef struct ThreadObj_s {
    /* 0x000 */ THREADVTBL *vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;

extern int printf(const char *fmt, ...);
extern void OpDelete(void *ptr);
extern void *fn_1_E374(u32 size);
extern void fn_1_E458(void *ptr);
extern void OSPanic(const char *file, int line, const char *msg, ...);
void *fn_1_24C34(void **obj, s16 del);
void *lbl_1_data_1460[4] = { 0, 0, fn_1_24C34, 0 };
char lbl_1_data_1470[] = "thread.cpp";
char lbl_1_data_147B[] = "OSCreateThread() failed.";
char lbl_1_data_1494[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_14D1[] = "stack overflow\n";
u8 lbl_1_bss_AD0;

#define STACK_PATTERN 0xDEADBABE

/* The OSThread followed by the allocated stack block. */
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;

extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);

void *ThreadEntry(struct ThreadObj_s *obj);
s32 fn_1_25100(CTHREAD *t);
CTHREAD *fn_1_24FE8(CTHREAD *t, s16 del);
CTHREAD *fn_1_24E20(CTHREAD *t, void *(*func)(struct ThreadObj_s *), struct ThreadObj_s *arg, u32 stackSize, s32 prio, u16 attr);
CTHREAD *fn_1_24EA8(CTHREAD *t, void *(*func)(struct ThreadObj_s *), struct ThreadObj_s *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_24F24(CTHREAD *t, void *(*func)(struct ThreadObj_s *), struct ThreadObj_s *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
void fn_1_25214(u32 *stack, s32 words);
s32 fn_1_251A0(u32 *p, s32 mode);

void ThreadBaseNop(void)
{
}

OSPriority fn_1_24B94(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* Thread wrapper ctor: vtable data_15F0, thread on a heap stack, semaphore at 0. */
THREADOBJ *fn_1_24BB8(THREADOBJ *obj, u32 volatile stackSize)
{
    OSPriority prio;

    obj->vtbl = (THREADVTBL *)lbl_1_data_1460;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_24E20((CTHREAD *)&obj->thread, ThreadEntry, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

/* Thread wrapper dtor (vtable data_15F0). */
void *fn_1_24C34(void **obj, s16 del)
{
    if (obj != 0) {
        obj[0] = lbl_1_data_1460;
        fn_1_24FE8((CTHREAD *)(obj + 2), -1);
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
class ThreadObjV {
public:
    virtual ~ThreadObjV() = 0;
    virtual void run(s32 arg) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void *ThreadEntry(THREADOBJ *volatile arg)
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
#pragma cplusplus on
namespace std {
namespace __fn_1_24E20 {
typedef void *(*ThreadFunction)(void *);
struct CThread {
    u8 thread[0x304];
    u8 *stackBase;
    u32 *stackEnd;
    u32 more[3];
    u32 *storage;
};
extern "C" void *fn_1_E374(u32 size);
extern "C" void fn_1_24F24(CThread *self, ThreadFunction entry, void *argument, u32 *stack, u32 words, s32 priority, u16 flags);
extern "C" CThread *fn_1_24E20(CThread *self, ThreadFunction entry, void *argument, u32 stackBytes, s32 priority, u16 flags)
{
    u32 stackWords = stackBytes / sizeof(u32);
    u32 *stackStorage = static_cast<u32 *>(fn_1_E374(stackWords * sizeof(u32)));
    self->storage = stackStorage;
    fn_1_24F24(self, entry, argument, stackStorage, stackWords, priority, flags);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* OS thread on a caller-owned stack. */
#pragma cplusplus on
namespace std {
namespace __fn_1_24EA8 {
typedef void *(*ThreadFunction)(void *);
struct CThread {
    u8 thread[0x304];
    u8 *stackBase;
    u32 *stackEnd;
    u32 more[3];
    u32 *storage;
};
extern "C" void fn_1_24F24(CThread *self, ThreadFunction entry, void *argument, u32 *stack, u32 words, s32 priority, u16 flags);
extern "C" CThread *fn_1_24EA8(CThread *self, ThreadFunction entry, void *argument, void *stack, u32 stackBytes, s32 priority, u16 flags)
{
    self->storage = 0;
    u32 stackWords = stackBytes / sizeof(u32);
    fn_1_24F24(self, entry, argument, static_cast<u32 *>(stack), stackWords, priority, flags);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Fills the stack with the guard pattern and creates the thread. */
#pragma cplusplus on
extern "C" void fn_1_24F24(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, s32 stackWords, s32 prio,
                           u16 attr)
{
    fn_1_25214(stack, stackWords);
    fn_1_251A0(stack, 0);
    bool ok = OSCreateThread(&t->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr);
    if (!ok) {
        OSPanic(lbl_1_data_1470, 0x66, lbl_1_data_147B);
    }
}
#pragma cplusplus reset

/* Thread destructor: cancel, report stack usage when the debug flag is set, free the stack. */
CTHREAD *fn_1_24FE8(CTHREAD *t, s16 del)
{
    if (t != 0) {
        if (!OSIsThreadTerminated(&t->thread)) {
            OSCancelThread(&t->thread);
        }
        if (lbl_1_bss_AD0 != 0) {
            u32 total = t->thread.stackBase - (u8 *)t->thread.stackEnd;
            u32 remain = fn_1_25100(t);

            printf(lbl_1_data_1494, t, remain, total, 100.0 * remain / total);
        }
        fn_1_E458(t->stack);
        if (del > 0) {
            OpDelete(t);
        }
    }
    return t;
}

/* Bytes of the stack that were never touched (still hold the fill pattern). Panics if the guard words are gone. */
s32 fn_1_25100(CTHREAD *t)
{
    u32 *end = t->thread.stackEnd;
    u32 *p;
    u32 *top;

    if (fn_1_251A0(end, 1)) {
        OSPanic(lbl_1_data_1470, 0x85, lbl_1_data_14D1);
    }
    p = end;
    top = (u32 *)t->thread.stackBase;
    while (p < top) {
        if (*p != STACK_PATTERN) {
            break;
        }
        p++;
    }
    return (u8 *)p - (u8 *)end;
}

/* Fills (mode 0) or checks (mode 1) the 8 guard words at the stack end; returns 1 if the check fails. */
#pragma dont_inline on
s32 fn_1_251A0(u32 *p, s32 mode)
{
    u32 *end = p + 8;

    switch (mode) {
        case 0:
            while (p != end) {
                *p++ = STACK_PATTERN;
            }
            break;
        case 1:
            while (p != end) {
                if (*p++ != STACK_PATTERN) {
                    return 1;
                }
            }
            break;
    }
    return 0;
}

/* Debug builds fill the whole stack with the guard pattern. */
void fn_1_25214(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_AD0 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_PATTERN;
        }
    }
}

/* Version strings of the next source files. */
const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
