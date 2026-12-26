#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"

/* Thread and timer wrapper classes. */

struct ThreadObj_s_r17;
typedef struct ThreadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*run)(struct ThreadObj_s_r17 *obj, s32 arg);
} THREADVTBL;

typedef struct ThreadObj_s_r17 {
    /* 0x000 */ THREADVTBL *vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ_r17; /* as in game/mg/m722dll.h */

#define STACK_PATTERN 0xDEADBABE

/* The OSThread followed by the allocated stack block. */
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;

#define GAME_FLAG_BATTLE_MG_r19 0x10010

typedef struct M783Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M783TIMER;

extern int printf(const char *fmt, ...);
extern void OpDelete(void *ptr);
extern void *fn_1_1371C(u32 size);
extern void OSPanic(const char *file, int line, const char *msg, ...);
extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);

void *fn_1_2D9EC(void **obj, s16 del);
void *lbl_1_data_14D8[4] = { 0, 0, fn_1_2D9EC, 0 };
char lbl_1_data_14E8[] = "thread.cpp";
char lbl_1_data_14F3[] = "OSCreateThread() failed.";
char lbl_1_data_150C[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_1549[] = "stack overflow\n";
u8 lbl_1_bss_B38;

void *ThreadEntry(THREADOBJ_r17 *volatile arg);
CTHREAD *fn_1_2DBD8(CTHREAD *t, void *(*volatile func)(THREADOBJ_r17 *), THREADOBJ_r17 *volatile arg, u32 volatile stackSize, s32 volatile prio, u16 volatile attr);
void fn_1_2DCDC(CTHREAD *volatile t, void *(*volatile func)(THREADOBJ_r17 *), THREADOBJ_r17 *volatile arg, u32 *stack, s32 stackWords, s32 volatile prio, u16 volatile attr);
CTHREAD *fn_1_2DDA0(CTHREAD *t, s16 del);
s32 fn_1_2DF58(u32 *p, s32 mode);
void fn_1_2DFCC(u32 *stack, s32 words);
void fn_1_2E1BC(M783TIMER *t, s32 xIdx, s32 yIdx);
#define STD_DELETE OpDelete
#include "REL/std_views.h"

#pragma mpwc_relax on

#pragma dont_inline reset
void ThreadBaseNop(void)
{
}

OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

THREADOBJ_r17 *fn_1_2D970(THREADOBJ_r17 *obj, u32 volatile stackSize)
{
    OSPriority prio;

    obj->vtbl = (THREADVTBL *)lbl_1_data_14D8;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_2DBD8((CTHREAD *)&obj->thread, ThreadEntry, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

#pragma dont_inline on
void *fn_1_2D9EC(void **obj, s16 del)
{
    if (obj != 0) {
        obj[0] = lbl_1_data_14D8;
        fn_1_2DDA0((CTHREAD *)(obj + 2), -1);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
u8 ThreadIsTerminated(THREADOBJ_r17 *obj)
{
    OSThread *thread = &obj->thread;

    return OSIsThreadTerminated(thread) != 0;
}

s32 ThreadResume(THREADOBJ_r17 *obj, s32 arg)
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

s32 ThreadYield(THREADOBJ_r17 *obj, s32 arg)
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
class ThreadObjV {
public:
    virtual ~ThreadObjV() = 0;
    virtual void run(s32 arg) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void *ThreadEntry(THREADOBJ_r17 *volatile arg)
{
    THREADOBJ_r17 *obj = (THREADOBJ_r17 *)arg;

    u8 *sem;

    ((ThreadObjV *)obj)->run(obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}
#pragma cplusplus reset

CTHREAD *fn_1_2DBD8(CTHREAD *t, void *(*volatile func)(THREADOBJ_r17 *), THREADOBJ_r17 *volatile arg, u32 volatile stackSize,
                    s32 volatile prio, u16 volatile attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_1371C(words * 4);

    t->stack = stack;
    fn_1_2DCDC(t, func, arg, stack, words, prio, attr);
    return t;
}

CTHREAD *fn_1_2DC60(CTHREAD *t, void *(*volatile func)(THREADOBJ_r17 *), THREADOBJ_r17 *volatile arg, u32 *volatile stack,
                    u32 volatile stackSize, s32 volatile prio, u16 volatile attr)
{
    s32 words;

    t->stack = 0;
    words = stackSize / 4;
    fn_1_2DCDC(t, func, arg, stack, words, prio, attr);
    return t;
}

#pragma cplusplus on
extern "C" void fn_1_2DCDC(CTHREAD *volatile t, void *(*volatile func)(THREADOBJ_r17 *), THREADOBJ_r17 *volatile arg, u32 *stack,
                s32 stackWords, s32 prio, u16 attr)
{
    bool ok;

    fn_1_2DFCC(stack, stackWords);
    fn_1_2DF58(stack, 0);
    ok = OSCreateThread(&t->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr);
    if (!ok) {
        OSPanic(lbl_1_data_14E8, 0x66, lbl_1_data_14F3);
    }
}
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2DDA0 {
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
extern "C" u8 lbl_1_bss_B38;
extern "C" u32 fn_1_2DEB8(CThread *self);
extern "C" char lbl_1_data_150C[];
extern "C" int printf(const char *format, ...);
extern "C" void fn_1_13800(void *storage);
extern "C" CThread *fn_1_2DDA0(CThread *self, s16 mode)
{
    if (self) {
        if (!OSIsThreadTerminated(self)) {
            OSCancelThread(self);
        }
        if (lbl_1_bss_B38) {
            u32 totalStackBytes = self->stackBase - reinterpret_cast<u8 *>(self->stackEnd);
            u32 unusedStackBytes = fn_1_2DEB8(self);
            printf(lbl_1_data_150C, self, unusedStackBytes, totalStackBytes, 100.0 * unusedStackBytes / totalStackBytes);
        }
        fn_1_13800(self->storage);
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
#pragma dont_inline reset

s32 fn_1_2DEB8(CTHREAD *t)
{
    u32 *end = t->thread.stackEnd;
    u32 *p;
    u32 *top;

    if (fn_1_2DF58(end, 1)) {
        OSPanic(lbl_1_data_14E8, 0x85, lbl_1_data_1549);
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

s32 fn_1_2DF58(u32 *p, s32 mode)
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

void fn_1_2DFCC(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_B38 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_PATTERN;
        }
    }
}

const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 lbl_1_rodata_F38[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_F5C[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_2E018 {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void fn_1_2E1BC(MgTimer *self, s32 a, s32 b);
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
extern "C" MgTimer *fn_1_2E018(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    fn_1_2E1BC(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

MGTIMER **fn_1_2E0B0(MGTIMER **self, s16 volatile del)
{
    if (self != 0) {
        MgTimerKill(*self);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

void fn_1_2E104(M783TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

s32 fn_1_2E14C(M783TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

void fn_1_2E17C(M783TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

void fn_1_2E1BC(M783TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x = lbl_1_rodata_F38[t->timer->type][xIdx];
    f32 y = lbl_1_rodata_F5C[t->timer->type][yIdx];

    MgTimerPosSet(t->timer, x, y);
}

void fn_1_2E26C(M783TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

void fn_1_2E2AC(M783TIMER *t, s32 offType)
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

void fn_1_2E330(M783TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

void fn_1_2E360(M783TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

void fn_1_2E38C(M783TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

void fn_1_2E3BC(M783TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

u8 fn_1_2E3F8(M783TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}

void fn_1_2E438(M783TIMER *t, s32 recordTime)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG_r19)) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

void fn_1_2E484(M783TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
