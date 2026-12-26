#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"
#include "REL/std_views.h"

/* Version strings; each was its own source file in the original. */
const char StartupRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: startup.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char SubThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: subthread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char ThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: thread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";

/* Thread wrapper class: the game runs on its own OS thread and hands control back and forth with a semaphore.
 * Followed by the MgTimer wrapper (a one pointer object). */

#define GAME_FLAG_BATTLE_MG 0x10010
#define STACK_PATTERN 0xDEADBABE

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

/* The OSThread followed by the allocated stack block. */
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;

typedef struct M748Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M748TIMER;

extern int printf(const char *fmt, ...);
extern void fn_1_1371C(void *ptr);
extern void *fn_1_1369C(u32 size);
extern void fn_1_13780(void *ptr);
extern void OSPanic(const char *file, int line, const char *msg, ...);
extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);
void *fn_1_23818(void **obj, s16 del);
void *lbl_1_data_588[4] = { 0, 0, fn_1_23818, 0 };
char lbl_1_data_598[] = "thread.cpp";
char lbl_1_data_5A3[] = "OSCreateThread() failed.";
char lbl_1_data_5BC[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_5F9[] = "stack overflow\n";
u8 lbl_1_bss_E78;

void *ThreadEntry(struct ThreadObj_s *obj);
CTHREAD *fn_1_23A04(CTHREAD *t, void *(*func)(struct ThreadObj_s *), struct ThreadObj_s *arg, u32 stackSize, s32 prio, u16 attr);
CTHREAD *fn_1_23A8C(CTHREAD *t, void *(*func)(struct ThreadObj_s *), struct ThreadObj_s *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_23B08(CTHREAD *t, void *(*func)(struct ThreadObj_s *), struct ThreadObj_s *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
CTHREAD *fn_1_23BCC(CTHREAD *t, s16 del);
s32 fn_1_23CE4(CTHREAD *t);
s32 fn_1_23D84(u32 *p, s32 mode);
void fn_1_23DF8(u32 *stack, s32 words);
void fn_1_23FE8(M748TIMER *t, s32 xIdx, s32 yIdx);


void ThreadBaseNop(void)
{
}


OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}


/* Thread wrapper ctor: vtable data_15F0, thread on a heap stack, semaphore at 0. */
THREADOBJ *fn_1_2379C(THREADOBJ *obj, u32 volatile stackSize)
{
    OSPriority prio;

    obj->vtbl = (THREADVTBL *)lbl_1_data_588;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_23A04((CTHREAD *)&obj->thread, ThreadEntry, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}


/* Thread wrapper dtor (vtable data_15F0). */
void *fn_1_23818(void **obj, s16 del)
{
    if (obj != 0) {
        obj[0] = lbl_1_data_588;
        fn_1_23BCC((CTHREAD *)(obj + 2), -1);
        if (del > 0) {
            fn_1_1371C(obj);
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
namespace __fn_1_23A04 {
typedef void *(*ThreadFunction)(void *);
struct CThread {
    u8 thread[0x304];
    u8 *stackBase;
    u32 *stackEnd;
    u32 more[3];
    u32 *storage;
};
extern "C" void *fn_1_1369C(u32 size);
extern "C" void fn_1_23B08(CThread *self, ThreadFunction entry, void *argument, u32 *stack, u32 words, s32 priority, u16 flags);
extern "C" CThread *fn_1_23A04(CThread *self, ThreadFunction entry, void *argument, u32 stackBytes, s32 priority, u16 flags)
{
    u32 stackWords = stackBytes / sizeof(u32);
    u32 *stackStorage = static_cast<u32 *>(fn_1_1369C(stackWords * sizeof(u32)));
    self->storage = stackStorage;
    fn_1_23B08(self, entry, argument, stackStorage, stackWords, priority, flags);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* OS thread on a caller-owned stack. */
#pragma cplusplus on
namespace std {
namespace __fn_1_23A8C {
typedef void *(*ThreadFunction)(void *);
struct CThread {
    u8 thread[0x304];
    u8 *stackBase;
    u32 *stackEnd;
    u32 more[3];
    u32 *storage;
};
extern "C" void fn_1_23B08(CThread *self, ThreadFunction entry, void *argument, u32 *stack, u32 words, s32 priority, u16 flags);
extern "C" CThread *fn_1_23A8C(CThread *self, ThreadFunction entry, void *argument, void *stack, u32 stackBytes, s32 priority, u16 flags)
{
    self->storage = 0;
    u32 stackWords = stackBytes / sizeof(u32);
    fn_1_23B08(self, entry, argument, static_cast<u32 *>(stack), stackWords, priority, flags);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Fills the stack with the guard pattern and creates the thread. */
void fn_1_23B08(CTHREAD *volatile t, void *(*volatile func)(THREADOBJ *), THREADOBJ *volatile arg, u32 *stack,
                s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    fn_1_23DF8(stack, stackWords);
    fn_1_23D84(stack, 0);
    ok = (u8)(OSCreateThread(&t->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_598, 0x66, lbl_1_data_5A3);
    }
}


/* Thread destructor: cancel, report stack usage when the debug flag is set, free the stack. */
CTHREAD *fn_1_23BCC(CTHREAD *t, s16 del)
{
    if (t != 0) {
        if (!OSIsThreadTerminated(&t->thread)) {
            OSCancelThread(&t->thread);
        }
        if (lbl_1_bss_E78 != 0) {
            u32 total = t->thread.stackBase - (u8 *)t->thread.stackEnd;
            u32 remain = fn_1_23CE4(t);
            printf(lbl_1_data_5BC, t, remain, total, 100.0 * remain / total);
        }
        fn_1_13780(t->stack);
        if (del > 0) {
            fn_1_1371C(t);
        }
    }
    return t;
}

/* Bytes of the stack that were never touched (still hold the fill pattern). Panics if the guard words are gone. */
s32 fn_1_23CE4(CTHREAD *t)
{
    u32 *end = t->thread.stackEnd;
    u32 *p;
    u32 *top;

    if (fn_1_23D84(end, 1)) {
        OSPanic(lbl_1_data_598, 0x85, lbl_1_data_5F9);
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

s32 fn_1_23D84(u32 *p, s32 mode)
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
void fn_1_23DF8(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_E78 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_PATTERN;
        }
    }
}


/* MgTimer wrapper ctor: creates the timer of the given kind and puts it at its preset position. */
const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 lbl_1_rodata_DC0[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_DE4[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

#pragma cplusplus on
namespace std {
namespace __fn_1_23E44 {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void fn_1_23FE8(MgTimer *self, s32 a, s32 b);
inline void createTimer(MgTimer *self, s32 kind)
{
    switch (kind) {
        case 0:
            self->timer = MgTimerCreate(0);
            break;
        case 1:
            self->timer = MgTimerCreate(1);
            break;
        case 2:
            self->timer = MgTimerCreate(2);
            break;
        default:
            ((void)0); /* assert(false), compiled out */
            break;
    }
}
extern "C" MgTimer *fn_1_23E44(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    fn_1_23FE8(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* MgTimer wrapper destructor: kills the wrapped timer. */
MGTIMER **fn_1_23EDC(MGTIMER **this, s16 volatile del)
{
    if (this != 0) {
        MgTimerKill(*this);
        if (del > 0) {
            fn_1_1371C(this);
        }
    }
    return this;
}


void fn_1_23F30(M748TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}


s32 fn_1_23F78(M748TIMER *t)
{
    return MgTimerValueGet(t->timer);
}


void fn_1_23FA8(M748TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}


/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_23FE8(M748TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_DC0[t->timer->type][xIdx];
    y = lbl_1_rodata_DE4[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

void fn_1_24098(M748TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}


/* Shows the timer: 0 normal, 1 fade out, 2 flash. */
void fn_1_240D8(M748TIMER *t, s32 offType)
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


void fn_1_2415C(M748TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}


/* Starts the timer once (clears the stop flag path of the first call only). */
void fn_1_2418C(M748TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}


void fn_1_241B8(M748TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}


/* Replaces the wrapped timer with a fresh one of kind 0. */
void fn_1_241E8(M748TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}


u8 fn_1_24224(M748TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}


void fn_1_24264(M748TIMER *t, s32 recordTime)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}


void fn_1_242B0(M748TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
