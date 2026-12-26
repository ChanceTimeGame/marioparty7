#include "dolphin.h"

/* Version strings; each was its own source file in the original. */
const char StartupRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: startup.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char SubThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: subthread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char ThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: thread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";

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

extern void *OpNew(u32 size);
extern void *fn_1_16EE8(u32 size);
extern void OpDelete(void *ptr);
extern void OpDeleteArr(void *ptr);
extern int printf(const char *fmt, ...);
extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);

THREADOBJ *ThreadDtor(THREADOBJ *obj, s16 del);
void *lbl_1_data_B38[4] = { 0, 0, ThreadDtor, 0 };
char lbl_1_data_B48[] = "thread.cpp";
char lbl_1_data_B53[] = "OSCreateThread() failed.";
char lbl_1_data_B6C[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_BA9[] = "stack overflow\n";
u8 lbl_1_bss_A50;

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
extern "C" void *lbl_1_data_B38[];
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
    self->vtable = lbl_1_data_B38;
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
        obj->vtbl = lbl_1_data_B38;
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

#pragma dont_inline on
s32 ThreadResume(CTHREAD_716 *obj, s32 arg)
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
#pragma dont_inline off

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

s32 ThreadYield(THREADOBJ_783 *obj, s32 arg)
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

/* Allocates the stack (stackBytes) on the heap and creates the thread. */
THREADCORE *ThreadCore_New(THREADCORE *core, void *(*entry)(void *), void *arg, u32 stackBytes, OSPriority prio,
                           u16 attr)
{
    u32 words = stackBytes >> 2;
    u32 *stack = fn_1_16EE8(words * 4);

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
    s32 ok;

    ThreadCore_StackFill(stack, words);
    ThreadCore_StackCheck(stack, 0);
    ok = (u8)(OSCreateThread(&core->os, entry, arg, stack + words, words * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_B48, 0x66, lbl_1_data_B53);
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
        if (lbl_1_bss_A50 != 0) {
            total = (u32)core->os.stackBase - (u32)core->os.stackEnd;
            remain = ThreadCore_StackFree(core);
            printf(lbl_1_data_B6C, core, remain, total, 100.0 * remain / total);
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
    u32 *end = core->os.stackEnd;
    u32 *p;
    u32 *top;

    if (ThreadCore_StackCheck(end, 1)) {
        OSPanic(lbl_1_data_B48, 0x85, lbl_1_data_BA9);
    }
    p = end;
    top = (u32 *)core->os.stackBase;
    while (p < top) {
        if (*p != 0xDEADBABE) {
            break;
        }
        p++;
    }
    return (u8 *)p - (u8 *)end;
}

/* mode 0: write the guard pattern into the lowest 8 words; mode 1: returns 1 if the guard was overwritten. */
#define STACK_PATTERN 0xDEADBABE
s32 ThreadCore_StackCheck(u32 *stack, s32 mode)
{
    u32 *end = stack + 8;

    switch (mode) {
        case 0:
            while (stack != end) {
                *stack++ = STACK_PATTERN;
            }
            break;
        case 1:
            while (stack != end) {
                if (*stack++ != STACK_PATTERN) {
                    return 1;
                }
            }
            break;
    }
    return 0;
}

void ThreadCore_StackFill(u32 *stack, u32 words)
{
    if (lbl_1_bss_A50 != 0) {
        u32 *end = stack + words;

        while (stack != end) {
            *stack = 0xDEADBABE;
            stack++;
        }
    }
}

/* ===== Timer wrapper class ===== */
#include "game/flag.h"
#include "game/mgtimer.h"
#include "REL/std_views.h"

/* Timer wrapper class: a 4 byte object that owns one MgTimer (the timer layout is in game/mgtimer.h). */

#define GAME_FLAG_BATTLE_MG 0x10010

typedef struct M726Timer_s {
    /* 0x00 */ MGTIMER *timer;
} M726TIMER;

extern void OpDelete(void *ptr);

/* Preset screen positions per timer type (rodata 0x12D8 and 0x12FC). */
const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 TimerPosX[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 TimerPosY[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

M726TIMER *Timer_ctor(M726TIMER *this, s32 type); /* 0x299F4 */
M726TIMER *Timer_dtor(M726TIMER *this, s16 del); /* 0x29A8C */
void Timer_ParamSet(M726TIMER *this, s32 maxTime, s32 endTime, s32 recordTime); /* 0x29AE0 */
s32 Timer_ValueGet(M726TIMER *this); /* 0x29B28 */
void Timer_PosSet(M726TIMER *this, f32 x, f32 y); /* 0x29B58 */
void Timer_PosPreset(M726TIMER *this, s32 xi, s32 yi); /* 0x29B98 */
void Timer_PosGet(M726TIMER *this, f32 *x, f32 *y); /* 0x29C48 */
void Timer_ModeOn(M726TIMER *this, s32 offType); /* 0x29C88 */
void Timer_ModeOff(M726TIMER *this); /* 0x29D0C */
void Timer_Start(M726TIMER *this); /* 0x29D3C */
void Timer_RecordDispOn(M726TIMER *this); /* 0x29D68 */
void Timer_Recreate(M726TIMER *this); /* 0x29D98 */
u8 Timer_DoneCheck(M726TIMER *this); /* 0x29DD4 */
void Timer_RecordSet(M726TIMER *this, s32 recordTime); /* 0x29E14 */
void Timer_BackColorSet(M726TIMER *this, u8 r, u8 g, u8 b); /* 0x29E60 */

/* 0x299F4: creates the MgTimer of the given type (0 to 2; others leave it empty). */
#pragma cplusplus on
namespace std {
namespace __Timer_ctor {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void Timer_PosPreset(MgTimer *self, s32 a, s32 b);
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
extern "C" MgTimer *Timer_ctor(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    Timer_PosPreset(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* 0x29A8C */
M726TIMER *Timer_dtor(M726TIMER *this, s16 del)
{
    if (this != 0) {
        MgTimerKill(this->timer);
        if (del > 0) {
            OpDelete(this);
        }
    }
    return this;
}

/* 0x29AE0 */
void Timer_ParamSet(M726TIMER *this, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(this->timer, maxTime, endTime, recordTime);
}

/* 0x29B28 */
s32 Timer_ValueGet(M726TIMER *this)
{
    return MgTimerValueGet(this->timer);
}

/* 0x29B58 */
void Timer_PosSet(M726TIMER *this, f32 x, f32 y)
{
    MgTimerPosSet(this->timer, x, y);
}

/* 0x29B98: positions the timer at preset column xi (0 to 2) and row yi (0 or 1) of its type. */
void Timer_PosPreset(M726TIMER *this, s32 xi, s32 yi)
{
    f32 x = TimerPosX[this->timer->type][xi];
    f32 y = TimerPosY[this->timer->type][yi];

    MgTimerPosSet(this->timer, x, y);
}

/* 0x29C48 */
void Timer_PosGet(M726TIMER *this, f32 *x, f32 *y)
{
    MgTimerPosGet(this->timer, x, y);
}

/* 0x29C88 */
void Timer_ModeOn(M726TIMER *this, s32 offType)
{
    switch (offType) {
        case 0:
            MgTimerModeOnSet(this->timer, 0);
            break;
        case 1:
            MgTimerModeOnSet(this->timer, 1);
            break;
        case 2:
            MgTimerModeOnSet(this->timer, 2);
            return;
    }
}

/* 0x29D0C */
void Timer_ModeOff(M726TIMER *this)
{
    MgTimerModeOffSet(this->timer);
}

/* 0x29D3C: starts the timer once (stopF doubles as the started flag). */
void Timer_Start(M726TIMER *this)
{
    if (this->timer->stopF == 0) {
        this->timer->stopF = 1;
        this->timer->mode = 1;
    }
}

/* 0x29D68 */
void Timer_RecordDispOn(M726TIMER *this)
{
    MgTimerRecordDispOn(this->timer);
}

/* 0x29D98 */
void Timer_Recreate(M726TIMER *this)
{
    MgTimerKill(this->timer);
    this->timer = MgTimerCreate(0);
}

/* 0x29DD4 */
u8 Timer_DoneCheck(M726TIMER *this)
{
    return MgTimerDoneCheck(this->timer) != 0;
}

/* 0x29E14 */
void Timer_RecordSet(M726TIMER *this, s32 recordTime)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        MgTimerRecordSet(this->timer, recordTime);
    }
}

/* 0x29E60 */
void Timer_BackColorSet(M726TIMER *this, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(this->timer, r, g, b);
}
