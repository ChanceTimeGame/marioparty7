#include "dolphin.h"

/* Version strings; each was its own source file in the original. */
const char StartupRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: startup.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char SubThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: subthread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char ThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: thread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";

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

void ThreadBaseNop(void)
{
}

OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

THREADOBJ *fn_1_238EC(THREADOBJ *obj, s16 del);
void *lbl_1_data_1648[4] = { 0, 0, fn_1_238EC, 0 };
char lbl_1_data_1658[] = "thread.cpp";
char lbl_1_data_1663[] = "OSCreateThread() failed.";
char lbl_1_data_167C[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_16B9[] = "stack overflow\n";
u8 lbl_1_bss_AD0;
extern void *ThreadEntry(void *arg);
struct CThread_s;
extern struct CThread_s *fn_1_23AD8(struct CThread_s *t, void *(*func)(THREADOBJ *), THREADOBJ *arg,
                                    u32 stackSize, s32 prio, u16 attr);
extern struct CThread_s *fn_1_23CA0(struct CThread_s *t, s16 del);
extern void OpDelete(void *ptr);

/* Thread object constructor: the thread runs ThreadEntry at the caller's priority. */
THREADOBJ *fn_1_23870(THREADOBJ *obj, u32 stackSize)
{
    s32 prio;

    obj->vtbl = lbl_1_data_1648;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_23AD8((struct CThread_s *)&obj->thread, (void *(*)(THREADOBJ *))ThreadEntry, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

/* Thread object destructor. */
THREADOBJ *fn_1_238EC(THREADOBJ *obj, s16 del)
{
    if (obj != 0) {
        obj->vtbl = lbl_1_data_1648;
        fn_1_23CA0((struct CThread_s *)&obj->thread, -1);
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
extern "C" void * ThreadEntry(void *arg)
{
    THREADOBJ *obj = (THREADOBJ *)arg;

    u8 *sem;

    ((ThreadObjV *)obj)->run(obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}
#pragma cplusplus off

/* The OSThread followed by the allocated stack block. */
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;

extern void fn_1_23BDC(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
extern void *fn_1_1131C(u32 size);

/* OS thread with a stack block allocated here (freed by fn_1_23CA0). */
CTHREAD *fn_1_23AD8(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 stackSize,
                    s32 prio, u16 attr)
{
    s32 words;
    u32 *stack;

    words = stackSize / 4;
    stack = fn_1_1131C(words * 4);
    t->stack = stack;
    fn_1_23BDC(t, func, arg, stack, words, prio, attr);
    return t;
}

/* OS thread on a caller-owned stack. */
CTHREAD *fn_1_23B60(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack,
                    u32 stackSize, s32 prio, u16 attr)
{
    s32 words;

    t->stack = 0;
    words = stackSize / 4;
    fn_1_23BDC(t, func, arg, stack, words, prio, attr);
    return t;
}

extern int printf(const char *fmt, ...);
extern void OpDelete(void *ptr);
extern void fn_1_11400(void *ptr);
extern s32 fn_1_23DB8(CTHREAD *t);

extern void OSPanic(const char *file, int line, const char *msg, ...);
extern void fn_1_23ECC(u32 *stack, s32 words);
extern s32 fn_1_23E58(u32 *p, s32 mode);

/* Fills the stack (debug), writes the guard words at its end and creates the thread suspended. */
#pragma cplusplus on
extern "C" void fn_1_23BDC(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, s32 stackWords,
                s32 prio, u16 attr)
{
    bool ok;

    fn_1_23ECC(stack, stackWords);
    fn_1_23E58(stack, 0);
    ok = OSCreateThread(&t->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr);
    if (!ok) {
        OSPanic(lbl_1_data_1658, 0x66, lbl_1_data_1663);
    }
}
#pragma cplusplus reset

/* Thread destructor: cancel, report stack usage when the debug flag is set, free the stack. */
CTHREAD *fn_1_23CA0(CTHREAD *t, s16 del)
{
    if (t != 0) {
        if (!OSIsThreadTerminated(&t->thread)) {
            OSCancelThread(&t->thread);
        }
        if (lbl_1_bss_AD0 != 0) {
            u32 total = t->thread.stackBase - (u8 *)t->thread.stackEnd;
            u32 remain = fn_1_23DB8(t);

            printf(lbl_1_data_167C, t, remain, total, 100.0 * remain / total);
        }
        fn_1_11400(t->stack);
        if (del > 0) {
            OpDelete(t);
        }
    }
    return t;
}

extern s32 fn_1_23E58(u32 *p, s32 mode);
extern char lbl_1_data_1658[];

#define STACK_PATTERN 0xDEADBABE

/* Bytes of the stack that were never touched (still hold the fill pattern). Panics if the guard words are gone. */
s32 fn_1_23DB8(CTHREAD *t)
{
    u32 *end = t->thread.stackEnd;
    u32 *p;
    u32 *top;

    if (fn_1_23E58(end, 1)) {
        OSPanic(lbl_1_data_1658, 0x85, lbl_1_data_16B9);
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
s32 fn_1_23E58(u32 *p, s32 mode)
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
void fn_1_23ECC(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_AD0 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_PATTERN;
        }
    }
}
