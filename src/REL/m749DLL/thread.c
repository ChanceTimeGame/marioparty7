#define MATH_CPLUSPLUS_INLINE
#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"
#include "REL/std_views.h"

typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;
typedef struct ThreadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*run)(struct ThreadObj_s_783 *obj, s32 arg);
} THREADVTBL;
typedef struct ThreadObj_s_783 {
    /* 0x000 */ THREADVTBL *vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ_783;
#define GAME_FLAG_BATTLE_MG 0x10010
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;
typedef struct M783Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M783TIMER;
typedef struct OsThreadW_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} OSTHREADW;
typedef struct CThread_s_716 {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 pad4[4];
    /* 0x008 */ OSTHREADW os;
    /* 0x328 */ u8 sem[0xC]; /* OSSemaphore handshake */
    /* 0x334 */ s32 result; /* value passed across the handshake */
} CTHREAD_716;
#define STACK_PATTERN 0xDEADBABE

void fn_1_281FC(void);
OSPriority fn_1_28200(void);
THREADOBJ_783 *fn_1_28224(THREADOBJ_783 *obj, u32 volatile stackSize);
void *fn_1_282A0(void **obj, s16 del);
u8 fn_1_28304(THREADOBJ_783 *obj);
s32 fn_1_2834C(CTHREAD_716 *obj, s32 arg);
s32 fn_1_283D0(THREADOBJ_783 *obj, s32 arg);
void *fn_1_28430(THREADOBJ_783 *volatile arg);
CTHREAD *fn_1_2848C(CTHREAD *t, void *(*func)(THREADOBJ_783 *), THREADOBJ_783 *arg, u32 stackSize, s32 prio, u16 attr);
CTHREAD *fn_1_28514(CTHREAD *t, void *(*func)(THREADOBJ_783 *), THREADOBJ_783 *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_28590(CTHREAD *t, void *(*func)(THREADOBJ_783 *), THREADOBJ_783 *arg, u32 *stack, s32 stackWords, s32 prio,
                u16 attr);
CTHREAD *fn_1_28654(CTHREAD *t, s16 del);
s32 fn_1_2876C(CTHREAD *t);
s32 fn_1_2880C(u32 *p, s32 mode);
void fn_1_28880(u32 *stack, s32 words);
M783TIMER *fn_1_288CC(M783TIMER *t, s32 kind);
MGTIMER **fn_1_28964(MGTIMER **this, s16 volatile del);
void fn_1_289B8(M783TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime);
s32 fn_1_28A00(M783TIMER *t);
void fn_1_28A30(M783TIMER *t, f32 x, f32 y);
void fn_1_28A70(M783TIMER *t, s32 xIdx, s32 yIdx);
void fn_1_28B20(M783TIMER *t, f32 *x, f32 *y);
void fn_1_28B60(M783TIMER *t, s32 offType);
void fn_1_28BE4(M783TIMER *t);
void fn_1_28C14(M783TIMER *t);
void fn_1_28C40(M783TIMER *t);
void fn_1_28C70(M783TIMER *t);
u8 fn_1_28CAC(M783TIMER *t);
void fn_1_28CEC(M783TIMER *t, s32 recordTime);
void fn_1_28D38(M783TIMER *t, u8 r, u8 g, u8 b);
/* unknown prototype: MgTimerBackColorSet <- m725DLL:MgTimerBackColorSet */
/* unknown prototype: MgTimerCreate <- m725DLL:MgTimerCreate */
/* unknown prototype: MgTimerDoneCheck <- m725DLL:MgTimerDoneCheck */
/* unknown prototype: MgTimerKill <- m725DLL:MgTimerKill */
/* unknown prototype: MgTimerModeOffSet <- m725DLL:MgTimerModeOffSet */
/* unknown prototype: MgTimerModeOnSet <- m725DLL:MgTimerModeOnSet */
/* unknown prototype: MgTimerParamSet <- m725DLL:MgTimerParamSet */
/* unknown prototype: MgTimerPosGet <- m725DLL:MgTimerPosGet */
/* unknown prototype: MgTimerPosSet <- m725DLL:MgTimerPosSet */
/* unknown prototype: MgTimerRecordDispOn <- m725DLL:MgTimerRecordDispOn */
/* unknown prototype: MgTimerRecordSet <- m725DLL:MgTimerRecordSet */
/* unknown prototype: MgTimerValueGet <- m725DLL:MgTimerValueGet */
/* unknown prototype: OSCancelThread <- m725DLL:OSCancelThread */
/* unknown prototype: OSCreateThread <- m725DLL:OSCreateThread */
/* unknown prototype: OSGetCurrentThread <- m725DLL:OSGetCurrentThread */
/* unknown prototype: OSGetThreadPriority <- m725DLL:OSGetThreadPriority */
void OSInitSemaphore(void *sem, s32 count);
/* unknown prototype: OSIsThreadTerminated <- m725DLL:OSIsThreadTerminated */
void OSPanic(const char *file, int line, const char *msg, ...);
/* unknown prototype: OSResumeThread <- m725DLL:OSResumeThread */
s32 OSSignalSemaphore(void *sem);
/* unknown prototype: OSSuspendThread <- m725DLL:OSSuspendThread */
s32 OSWaitSemaphore(void *sem);
/* unknown prototype: _CheckFlag <- m725DLL:_CheckFlag */
void *fn_1_13EAC(u32 size);
void fn_1_13F2C(void *ptr);
void fn_1_13F90(void *ptr);
int printf(const char *fmt, ...);
void *fn_1_282A0(void **obj, s16 del);
void *lbl_1_data_16D8[4] = { 0, 0, fn_1_282A0, 0 };
char lbl_1_data_16E8[] = "thread.cpp";
char lbl_1_data_16F3[] = "OSCreateThread() failed.";
char lbl_1_data_170C[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_1749[] = "stack overflow\n";
u8 lbl_1_bss_A90;


/* fn_1_281FC <- m725DLL:fn_1_2FFB4 (100%) */
/* fn_1_281FC <- m784DLL:ThreadBaseNop (100%) */
void fn_1_281FC(void)
{
}

/* fn_1_28200 <- m725DLL:fn_1_2FFB8 (100%) */
/* fn_1_28200 <- m784DLL:ThreadCurrentPriority (100%) */
OSPriority fn_1_28200(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* fn_1_28224 <- m725DLL:fn_1_2FFDC (100%) */
/* Thread wrapper ctor: vtable data_15F0, thread on a heap stack, semaphore at 0. */
THREADOBJ_783 *fn_1_28224(THREADOBJ_783 *obj, u32 volatile stackSize)
{
    OSPriority prio;

    obj->vtbl = (THREADVTBL *)lbl_1_data_16D8;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_2848C((CTHREAD *)&obj->thread, fn_1_28430, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

#pragma dont_inline on
/* fn_1_282A0 <- m725DLL:fn_1_30058 (100%) */
/* Thread wrapper dtor (vtable data_15F0). */
void *fn_1_282A0(void **obj, s16 del)
{
    if (obj != 0) {
        obj[0] = lbl_1_data_16D8;
        fn_1_28654((CTHREAD *)(obj + 2), -1);
        if (del > 0) {
            fn_1_13F2C(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
/* fn_1_28304 <- m725DLL:fn_1_300BC (100%) */
/* fn_1_28304 <- m784DLL:ThreadIsTerminated (100%) */
u8 fn_1_28304(THREADOBJ_783 *obj)
{
    OSThread *thread = &obj->thread;

    return OSIsThreadTerminated(thread) != 0;
}

#pragma dont_inline on
/* fn_1_2834C <- m725DLL:fn_1_30104 (100%) */
/* Game side: runs the thread until it yields; returns the value it yielded with. */
s32 fn_1_2834C(CTHREAD_716 *obj, s32 arg)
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

#pragma dont_inline reset
/* fn_1_283D0 <- m725DLL:fn_1_30188 (100%) */
/* fn_1_283D0 <- m783DLL:ThreadYield (100%) */
s32 fn_1_283D0(THREADOBJ_783 *obj, s32 arg)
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

/* fn_1_28430 <- m725DLL:fn_1_301E8 (99%) */
/* OS thread entry: calls the object's virtual run function (vtable 0x0C), then releases the waiter. */
#pragma cplusplus on
class ThreadObjV {
public:
    virtual ~ThreadObjV() = 0;
    virtual void run(s32 arg) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void *fn_1_28430(THREADOBJ_783 *volatile arg)
{
    THREADOBJ *obj = (THREADOBJ *)arg;

    u8 *sem;

    ((ThreadObjV *)obj)->run(obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}
#pragma cplusplus off


/* fn_1_2848C <- m725DLL:fn_1_320B0 (97%) */
/* OS thread with a heap-allocated stack. */
#pragma cplusplus on
namespace std {
namespace __fn_1_2848C {
typedef void *(*ThreadFunction)(void *);
struct CThread {
    u8 thread[0x304];
    u8 *stackBase;
    u32 *stackEnd;
    u32 more[3];
    u32 *storage;
};
extern "C" void *fn_1_13EAC(u32 size);
extern "C" void fn_1_28590(CThread *self, ThreadFunction entry, void *argument, u32 *stack, u32 words, s32 priority, u16 flags);
extern "C" CThread *fn_1_2848C(CThread *self, ThreadFunction entry, void *argument, u32 stackBytes, s32 priority, u16 flags)
{
    u32 stackWords = stackBytes / sizeof(u32);
    u32 *stackStorage = static_cast<u32 *>(fn_1_13EAC(stackWords * sizeof(u32)));
    self->storage = stackStorage;
    fn_1_28590(self, entry, argument, stackStorage, stackWords, priority, flags);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_28514 <- m725DLL:fn_1_32138 (97%) */
/* OS thread on a caller-owned stack (never called with a size). */
#pragma cplusplus on
namespace std {
namespace __fn_1_28514 {
typedef void *(*ThreadFunction)(void *);
struct CThread {
    u8 thread[0x304];
    u8 *stackBase;
    u32 *stackEnd;
    u32 more[3];
    u32 *storage;
};
extern "C" void fn_1_28590(CThread *self, ThreadFunction entry, void *argument, u32 *stack, u32 words, s32 priority, u16 flags);
extern "C" CThread *fn_1_28514(CThread *self, ThreadFunction entry, void *argument, void *stack, u32 stackBytes, s32 priority, u16 flags)
{
    self->storage = 0;
    u32 stackWords = stackBytes / sizeof(u32);
    fn_1_28590(self, entry, argument, static_cast<u32 *>(stack), stackWords, priority, flags);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_28590 <- m725DLL:fn_1_321B4 (96%) */
/* Fills the stack with the guard pattern and creates the thread. */
#pragma cplusplus on
extern "C" void fn_1_28590(CTHREAD *t, void *(*func)(THREADOBJ_783 *), THREADOBJ_783 *arg, u32 *stack, s32 stackWords, s32 prio,
                u16 attr)
{
    fn_1_28880(stack, stackWords);
    fn_1_2880C(stack, 0);
    bool ok = OSCreateThread(&t->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr);
    if (!ok) {
        OSPanic(lbl_1_data_16E8, 0x66, lbl_1_data_16F3);
    }
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_28654 <- m725DLL:fn_1_32278 (100%) */
/* Thread destructor: cancel, report stack usage when the debug flag is set, free the stack. */
CTHREAD *fn_1_28654(CTHREAD *t, s16 del)
{
    if (t != 0) {
        if (!OSIsThreadTerminated(&t->thread)) {
            OSCancelThread(&t->thread);
        }
        if (lbl_1_bss_A90 != 0) {
            u32 total = t->thread.stackBase - (u8 *)t->thread.stackEnd;
            u32 remain = fn_1_2876C(t);

            printf(lbl_1_data_170C, t, remain, total, 100.0 * remain / total);
        }
        fn_1_13F90(t->stack);
        if (del > 0) {
            fn_1_13F2C(t);
        }
    }
    return t;
}

/* fn_1_2876C <- m725DLL:fn_1_32390 (100%) */
/* Bytes of the stack that were never touched (still hold the fill pattern). Panics if the guard words are gone. */
s32 fn_1_2876C(CTHREAD *t)
{
    u32 *end = t->thread.stackEnd;
    u32 *p;
    u32 *top;

    if (fn_1_2880C(end, 1)) {
        OSPanic(lbl_1_data_16E8, 0x85, lbl_1_data_1749);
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

/* fn_1_2880C <- m725DLL:fn_1_32430 (100%) */
/* fn_1_2880C <- m783DLL:fn_1_26F3C (100%) */
s32 fn_1_2880C(u32 *p, s32 mode)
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

/* fn_1_28880 <- m725DLL:fn_1_324A4 (100%) */
/* Debug builds fill the whole stack with the guard pattern. */
void fn_1_28880(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_A90 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_PATTERN;
        }
    }
}


#pragma dont_inline reset
/* fn_1_288CC <- m725DLL:fn_1_324F0 (97%) */
/* MgTimer wrapper ctor: creates the timer of the given kind and puts it at its preset position. */
const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 lbl_1_rodata_EA0[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_EC4[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

#pragma cplusplus on
namespace std {
namespace __fn_1_288CC {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void fn_1_28A70(MgTimer *self, s32 a, s32 b);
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
extern "C" MgTimer *fn_1_288CC(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    fn_1_28A70(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_28964 <- m725DLL:fn_1_32588 (100%) */
/* MgTimer wrapper destructor: kills the wrapped timer. */
MGTIMER **fn_1_28964(MGTIMER **this, s16 volatile del)
{
    if (this != 0) {
        MgTimerKill(*this);
        if (del > 0) {
            fn_1_13F2C(this);
        }
    }
    return this;
}

/* fn_1_289B8 <- m725DLL:fn_1_325DC (100%) */
/* fn_1_289B8 <- m783DLL:fn_1_270E8 (100%) */
void fn_1_289B8(M783TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

/* fn_1_28A00 <- m725DLL:fn_1_32624 (100%) */
/* fn_1_28A00 <- m783DLL:fn_1_27130 (100%) */
s32 fn_1_28A00(M783TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

/* fn_1_28A30 <- m725DLL:fn_1_32654 (100%) */
/* fn_1_28A30 <- m783DLL:fn_1_27160 (100%) */
void fn_1_28A30(M783TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

/* fn_1_28A70 <- m725DLL:fn_1_32694 (100%) */
/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_28A70(M783TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_EA0[t->timer->type][xIdx];
    y = lbl_1_rodata_EC4[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

/* fn_1_28B20 <- m725DLL:fn_1_32744 (100%) */
/* fn_1_28B20 <- m783DLL:fn_1_27250 (100%) */
void fn_1_28B20(M783TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

/* fn_1_28B60 <- m725DLL:fn_1_32784 (97%) */
/* Shows the timer: 0 normal, 1 fade out, 2 flash. */
void fn_1_28B60(M783TIMER *t, s32 offType)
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

/* fn_1_28BE4 <- m725DLL:fn_1_32808 (100%) */
/* fn_1_28BE4 <- m783DLL:fn_1_27314 (100%) */
void fn_1_28BE4(M783TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

/* fn_1_28C14 <- m725DLL:fn_1_32838 (100%) */
/* Starts the timer once (clears the stop flag path of the first call only). */
void fn_1_28C14(M783TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

/* fn_1_28C40 <- m725DLL:fn_1_32864 (100%) */
/* fn_1_28C40 <- m783DLL:fn_1_27370 (100%) */
void fn_1_28C40(M783TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

/* fn_1_28C70 <- m725DLL:fn_1_32894 (100%) */
/* Replaces the wrapped timer with a fresh one of kind 0. */
void fn_1_28C70(M783TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

/* fn_1_28CAC <- m725DLL:fn_1_328D0 (100%) */
/* fn_1_28CAC <- m783DLL:fn_1_273DC (100%) */
u8 fn_1_28CAC(M783TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}

/* fn_1_28CEC <- m725DLL:fn_1_32910 (100%) */
/* fn_1_28CEC <- m783DLL:fn_1_2741C (100%) */
void fn_1_28CEC(M783TIMER *t, s32 recordTime)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

/* fn_1_28D38 <- m725DLL:fn_1_3295C (100%) */
/* fn_1_28D38 <- m783DLL:fn_1_27468 (100%) */
void fn_1_28D38(M783TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}


