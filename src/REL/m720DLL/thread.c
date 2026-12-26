#include "dolphin.h"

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
extern void *fn_1_15000(u32 size);
extern void fn_1_150E4(void *ptr);
extern void OSPanic(const char *file, int line, const char *msg, ...);
extern u8 lbl_1_bss_A70;
extern char lbl_1_data_17B8[];
extern char lbl_1_data_17C3[];
extern char lbl_1_data_17DC[];
extern char lbl_1_data_1819[];
extern void *lbl_1_data_17A8[];

#define STACK_PATTERN 0xDEADBABE

/* The OSThread followed by the allocated stack block. */
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;

extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);

void *ThreadSignal(struct ThreadObj_s *obj);
CTHREAD *fn_1_295B4(CTHREAD *t, void *(*func)(struct ThreadObj_s *), struct ThreadObj_s *arg, u32 stackSize, s32 prio, u16 attr);
CTHREAD *fn_1_2963C(CTHREAD *t, void *(*func)(struct ThreadObj_s *), struct ThreadObj_s *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_296B8(CTHREAD *t, void *(*func)(struct ThreadObj_s *), struct ThreadObj_s *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
void fn_1_299A8(u32 *stack, s32 words);
s32 fn_1_29934(u32 *p, s32 mode);

void ThreadBaseNop(void)
{
}

OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* Thread wrapper ctor: vtable data_15F0, thread on a heap stack, semaphore at 0. */
THREADOBJ *fn_1_2934C(THREADOBJ *obj, u32 volatile stackSize)
{
    OSPriority prio;

    obj->vtbl = (THREADVTBL *)lbl_1_data_17A8;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_295B4((CTHREAD *)&obj->thread, ThreadSignal, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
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
void *ThreadSignal(THREADOBJ *volatile arg)
{
    THREADOBJ *obj = arg;
    u8 *sem;

    obj->vtbl->run(obj, obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}

/* OS thread with a heap-allocated stack. */
CTHREAD *fn_1_295B4(CTHREAD *t, void *(*volatile func)(THREADOBJ *), THREADOBJ *volatile arg, u32 volatile stackSize,
                    s32 volatile prio, u16 volatile attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_15000(words * 4);

    t->stack = stack;
    fn_1_296B8(t, func, arg, stack, words, prio, attr);
    return t;
}

/* OS thread on a caller-owned stack. */
CTHREAD *fn_1_2963C(CTHREAD *t, void *(*volatile func)(THREADOBJ *), THREADOBJ *volatile arg, u32 *volatile stack,
                    u32 volatile stackSize, s32 volatile prio, u16 volatile attr)
{
    s32 words;

    t->stack = 0;
    words = stackSize / 4;
    fn_1_296B8(t, func, arg, stack, words, prio, attr);
    return t;
}

/* Fills the stack with the guard pattern and creates the thread. */
void fn_1_296B8(CTHREAD *volatile t, void *(*volatile func)(THREADOBJ *), THREADOBJ *volatile arg, u32 *stack,
                s32 stackWords, s32 volatile prio, u16 volatile attr)
{
    u32 ok;

    fn_1_299A8(stack, stackWords);
    fn_1_29934(stack, 0);
    ok = (u8)(OSCreateThread(&t->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_17B8, 0x66, lbl_1_data_17C3);
    }
}

/* Fills (mode 0) or checks (mode 1) the 8 guard words at the stack end; returns 1 if the check fails. */
#pragma dont_inline on
s32 fn_1_29934(u32 *p, s32 mode)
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

/* Bytes of the stack that were never touched (still hold the fill pattern). Panics if the guard words are gone. */
s32 fn_1_29894(CTHREAD *t)
{
    u32 *end = t->thread.stackEnd;
    u32 *p;
    u32 *top;

    if (fn_1_29934(end, 1)) {
        OSPanic(lbl_1_data_17B8, 0x85, lbl_1_data_1819);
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

/* Thread destructor: cancel, report stack usage when the debug flag is set, free the stack. */
CTHREAD *fn_1_2977C(CTHREAD *t, s16 del)
{
    if (t != 0) {
        if (!OSIsThreadTerminated(&t->thread)) {
            OSCancelThread(&t->thread);
        }
        if (lbl_1_bss_A70 != 0) {
            u32 total = t->thread.stackBase - (u8 *)t->thread.stackEnd;
            u32 remain = fn_1_29894(t);

            printf(lbl_1_data_17DC, t, remain, total, 100.0 * remain / total);
        }
        fn_1_150E4(t->stack);
        if (del > 0) {
            OpDelete(t);
        }
    }
    return t;
}

/* Thread wrapper dtor (vtable data_15F0). */
void *fn_1_293C8(void **obj, s16 del)
{
    if (obj != 0) {
        obj[0] = lbl_1_data_17A8;
        fn_1_2977C((CTHREAD *)(obj + 2), -1);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

/* Debug builds fill the whole stack with the guard pattern. */
void fn_1_299A8(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_A70 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_PATTERN;
        }
    }
}
