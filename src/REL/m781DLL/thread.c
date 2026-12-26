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

#include "game/m781/m781dll.h"
#include "REL/std_views.h"

/* m781DLL thread wrapper unit (0x25BFC-0x26780): OS thread class and MgTimer wrappers. */

void ThreadBaseNop(void)
{
}

OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

void *lbl_1_data_13A0[4] = { 0, 0, ThreadDtor, 0 };
u8 lbl_1_data_13B0[0xB] = "thread.cpp";
u8 lbl_1_data_13BB[0x19] = "OSCreateThread() failed.";
u8 lbl_1_data_13D4[0x3D] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
u8 lbl_1_data_1411[0x10] = "stack overflow\n";
u8 lbl_1_bss_B08[1]; /* debug: fill and check the thread stacks */

#pragma cplusplus on
namespace std {
namespace __ThreadCtor {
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
extern "C" void *fn_1_25E8C(void *self, void *(*entry)(void *), void *argument, u32 stackBytes, s32 priority, u16 flags);
inline s32 queryCurrentThreadPriority() { return OSGetThreadPriority(OSGetCurrentThread()); }
extern "C" ThreadWorker *ThreadCtor(ThreadWorker *self, u32 stackBytes)
{
    self->vtable = lbl_1_data_13A0;
    fn_1_25E8C(reinterpret_cast<u8 *>(self) + 8, ThreadEntry, self, stackBytes, queryCurrentThreadPriority(), 1);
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
        obj->vtbl = (void **)lbl_1_data_13A0;
        fn_1_26054((CTHREAD *)&obj->thread, -1);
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

/* OS thread with a heap-allocated stack. */
CTHREAD *fn_1_25E8C(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_11024(words * 4);

    t->stack = stack;
    fn_1_25F90(t, func, arg, stack, words, prio, attr);
    return t;
}

/* OS thread on a caller-owned stack (never called with a size). */
CTHREAD *fn_1_25F14(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr)
{
    s32 words;

    t->stack = 0;
    words = stackSize / 4;
    fn_1_25F90(t, func, arg, stack, words, prio, attr);
    return t;
}

/* Fills the stack with the guard pattern and creates the thread. */
#pragma cplusplus on
extern "C" void fn_1_25F90(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    bool ok;

    fn_1_26280(stack, stackWords);
    fn_1_2620C(stack, 0);
    ok = OSCreateThread(&t->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr);
    if (!ok) {
        OSPanic((char *)lbl_1_data_13B0, 0x66, (char *)lbl_1_data_13BB);
    }
}
#pragma cplusplus reset

/* Thread destructor: cancel, report stack usage when the debug flag is set, free the stack. */
CTHREAD *fn_1_26054(CTHREAD *t, s16 del)
{
    if (t != 0) {
        if (!OSIsThreadTerminated(&t->thread)) {
            OSCancelThread(&t->thread);
        }
        if (lbl_1_bss_B08[0] != 0) {
            u32 total = t->thread.stackBase - (u8 *)t->thread.stackEnd;
            u32 remain = fn_1_2616C(t);

            printf((char *)lbl_1_data_13D4, t, remain, total, 100.0 * remain / total);
        }
        fn_1_11108(t->stack);
        if (del > 0) {
            OpDelete(t);
        }
    }
    return t;
}

/* Bytes of the stack that were never touched (still hold the fill pattern). Panics if the guard words are gone. */
s32 fn_1_2616C(CTHREAD *t)
{
    u32 *end = t->thread.stackEnd;
    u32 *p;
    u32 *top;

    if (fn_1_2620C(end, 1)) {
        OSPanic((char *)lbl_1_data_13B0, 0x85, (char *)lbl_1_data_1411);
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
s32 fn_1_2620C(u32 *p, s32 mode)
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
void fn_1_26280(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_B08[0] != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_PATTERN;
        }
    }
}

#pragma cplusplus on
namespace std {
namespace __fn_1_262CC {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void fn_1_26470(MgTimer *self, s32 a, s32 b);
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
extern "C" MgTimer *fn_1_262CC(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    fn_1_26470(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

M781TIMER *fn_1_26364(M781TIMER *this, s16 del)
{
    if (this != 0) {
        MgTimerKill(this->timer);
        if (del > 0) {
            OpDelete(this);
        }
    }
    return this;
}

void fn_1_263B8(M781TIMER *t, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

s32 fn_1_26400(M781TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

void fn_1_26430(M781TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 lbl_1_rodata_A20[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_A44[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_26470(M781TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_A20[t->timer->type][xIdx];
    y = lbl_1_rodata_A44[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

void fn_1_26520(M781TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

void fn_1_26560(M781TIMER *t, s32 offType)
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

void fn_1_265E4(M781TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

void fn_1_26614(M781TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

void fn_1_26640(M781TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

void fn_1_26670(M781TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

u8 fn_1_266AC(M781TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}

void fn_1_266EC(M781TIMER *t, s32 recordTime)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

void fn_1_26738(M781TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
