#include "dolphin.h"
#include "game/mgtimer.h"

/* Version strings; each was its own source file in the original. */
const char StartupRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: startup.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char SubThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: subthread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char ThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: thread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";

/* MgTimer wrapper (timer.c): owns one MgTimer. */
typedef struct M753MgTimer_s {
    /* 0x0 */ MGTIMER *mg;
} M753MGTIMER;

typedef struct M751Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M753TIMER;

typedef struct M783Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M783TIMER;

/* Thread wrapper class: the game runs on its own OS thread and hands control back and forth with a semaphore. */

typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;

#pragma cplusplus on
/* C++ view used only for virtual calls (slot 0 is vtable + 8). */
struct ThreadV {
    virtual ThreadV *Dtor(s16 del);
    virtual void Run(s32 arg);
};
#pragma cplusplus reset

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

struct M701OSThread_s;
struct M701OSThread_s *fn_1_2C6C0(struct M701OSThread_s *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
struct CThread_s *fn_1_2C888(struct CThread_s *t, s16 del);
void *ThreadEntry(void *arg);
extern void OpDelete(void *ptr);
THREADOBJ *fn_1_2C4D4(THREADOBJ *obj, s16 del);
void *lbl_1_data_DB8[4] = { 0, 0, fn_1_2C4D4, 0 };
char lbl_1_data_DC8[] = "thread.cpp";
char lbl_1_data_DD3[] = "OSCreateThread() failed.";
char lbl_1_data_DEC[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_E29[] = "stack overflow\n";

/* Constructor: creates the OS thread (suspended, current priority) running ThreadEntry on a new stack. */
THREADOBJ *fn_1_2C458(THREADOBJ *obj, u32 stackSize)
{
    obj->vtbl = lbl_1_data_DB8;
    fn_1_2C6C0((struct M701OSThread_s *)&obj->thread, ThreadEntry, obj, stackSize, ThreadCurrentPriority(), 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

/* Destructor (vtable slot 0). */
THREADOBJ *fn_1_2C4D4(THREADOBJ *obj, s16 del)
{
    if (obj != 0) {
        obj->vtbl = lbl_1_data_DB8;
        fn_1_2C888((struct CThread_s *)&obj->thread, -1);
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
void *ThreadEntry(void *arg)
{
    THREADOBJ *obj = arg;
    void *sem;

    ((struct ThreadV *)obj)->Run(obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}typedef struct M701OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M701OSTHREAD;


void fn_1_2C7C4(M701OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 words, s32 prio, u16 attr);
extern void *fn_1_120EC(u32 size);
extern void *fn_1_1A7BC(u32 size);
M701OSTHREAD *fn_1_2C6C0(M701OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_1A7BC(words * 4);

    os->stackMem = stack;
    fn_1_2C7C4(os, func, arg, stack, words, prio, attr);
    return os;
}
M701OSTHREAD * fn_1_2C748(M701OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr)
{
    s32 words;

    os->stackMem = NULL;
    words = stackSize / 4;
    fn_1_2C7C4(os, func, arg, stack, words, prio, attr);
    return os;
}

typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;

#define STACK_PATTERN 0xDEADBABE

extern void OSPanic(const char *file, int line, const char *msg, ...);
extern int printf(const char *fmt, ...);
extern void fn_1_1A8A0(void *ptr);
extern s32 fn_1_2CA40(u32 *p, s32 mode);
void fn_1_2CAB4(u32 *stack, s32 words);
s32 fn_1_2C9A0(CTHREAD *t);
u8 lbl_1_bss_B40;

/* Prepares the stack (debug fill, guard words) and creates the thread suspended. */
#pragma cplusplus on
extern "C" void fn_1_2C7C4(M701OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 words, s32 prio, u16 attr)
{
    bool ok;

    fn_1_2CAB4(stack, words);
    fn_1_2CA40(stack, 0);
    ok = OSCreateThread(&os->thread, func, arg, stack + words, words * 4, prio, attr);
    if (!ok) {
        OSPanic(lbl_1_data_DC8, 0x66, lbl_1_data_DD3);
    }
}
#pragma cplusplus reset

/* Destructor: cancels the thread, reports stack use in debug builds and frees the stack. */
CTHREAD *fn_1_2C888(CTHREAD *t, s16 del)
{
    u32 total;
    u32 remain;

    if (t != 0) {
        if (!OSIsThreadTerminated(&t->thread)) {
            OSCancelThread(&t->thread);
        }
        if (lbl_1_bss_B40 != 0) {
            total = t->thread.stackBase - (u8 *)t->thread.stackEnd;
            remain = fn_1_2C9A0(t);
            printf(lbl_1_data_DEC, t, remain, total, 100.0 * remain / total);
        }
        fn_1_1A8A0(t->stack);
        if (del > 0) {
            OpDelete(t);
        }
    }
    return t;
}

/* Bytes of the stack that were never touched (still hold the fill pattern). Panics if the guard words are gone. */
s32 fn_1_2C9A0(CTHREAD *t)
{
    u32 *end = t->thread.stackEnd;
    u32 *p;
    u32 *top;

    if (fn_1_2CA40(end, 1)) {
        OSPanic(lbl_1_data_DC8, 0x85, lbl_1_data_E29);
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
s32 fn_1_2CA40(u32 *p, s32 mode)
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
#pragma dont_inline reset

/* Debug builds fill the whole stack with the guard pattern. */
void fn_1_2CAB4(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_B40 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_PATTERN;
        }
    }
}

M753TIMER *fn_1_2CCA4(M753TIMER *t, s32 xIdx, s32 yIdx);

/* MgTimer wrapper constructor: creates a timer of the given type and places it. */
M753TIMER *fn_1_2CB00(M753TIMER *t, s32 type)
{
    switch (type) {
        case 0:
            t->timer = MgTimerCreate(0);
            break;
        case 1:
            t->timer = MgTimerCreate(1);
            break;
        case 2:
            t->timer = MgTimerCreate(2);
            break;
        default:
            ((void)0); /* assert(false), compiled out */
            break;
    }
    fn_1_2CCA4(t, 2, 0);
    return t;
}

/* MgTimer wrapper destructor: kills the wrapped timer. */
MGTIMER **fn_1_2CB98(MGTIMER **self, s16 volatile del)
{
    if (self != 0) {
        MgTimerKill(*self);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

void fn_1_2CBEC(M753MGTIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime)
{
    MgTimerParamSet(t->mg, maxTime, endTime, recordTime);
}

s32 fn_1_2CC34(M753TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

void fn_1_2CC64(M753TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 lbl_1_rodata_1090[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_10B4[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

M753TIMER * fn_1_2CCA4(M753TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_1090[t->timer->type][xIdx];
    y = lbl_1_rodata_10B4[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

void fn_1_2CD54(M753TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}


void fn_1_2CD94(M753TIMER *t, s32 offType)
{
    switch (offType) {
        case 0:
            MgTimerModeOnSet(t->timer, 0);
            break;
        case 1:
            MgTimerModeOnSet(t->timer, 1);
            break;
        case 2:
            MgTimerModeOnSet(t->timer, 2);
            return;
    }
}

void fn_1_2CE18(M753TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

void fn_1_2CE48(M753TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

void fn_1_2CE74(M753TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

void fn_1_2CEA4(M753TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

u8 fn_1_2CEE0(M783TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}

void fn_1_2CF20(M753TIMER *t, s32 recordTime)
{
    if (_CheckFlag(0x10010) == 0) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

void fn_1_2CF6C(M753TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
