#include "dolphin.h"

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
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;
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

void fn_1_2FFB4(void);
OSPriority fn_1_2FFB8(void);
THREADOBJ_783 *fn_1_2FFDC(THREADOBJ_783 *obj, u32 volatile stackSize);
void *fn_1_30058(void **obj, s16 del);
u8 fn_1_300BC(THREADOBJ *obj);
s32 fn_1_30104(CTHREAD_716 *obj, s32 arg);
s32 fn_1_30188(THREADOBJ_783 *obj, s32 arg);
void *fn_1_301E8(THREADOBJ_783 *volatile arg);
/* unknown prototype: OSGetCurrentThread <- m784DLL:OSGetCurrentThread */
/* unknown prototype: OSGetThreadPriority <- m784DLL:OSGetThreadPriority */
void OSInitSemaphore(void *sem, s32 count);
/* unknown prototype: OSIsThreadTerminated <- m784DLL:OSIsThreadTerminated */
/* unknown prototype: OSResumeThread <- m716DLL:OSResumeThread */
s32 OSSignalSemaphore(void *sem);
/* unknown prototype: OSSuspendThread <- m783DLL:OSSuspendThread */
s32 OSWaitSemaphore(void *sem);
void fn_1_1BA10(void *ptr);
CTHREAD *fn_1_320B0(CTHREAD *t, void *(*volatile func)(THREADOBJ_783 *), THREADOBJ_783 *volatile arg, u32 volatile stackSize,
                    s32 volatile prio, u16 volatile attr);
CTHREAD *fn_1_32278(CTHREAD *t, s16 del);
void *fn_1_30058(void **obj, s16 del);
void *lbl_1_data_910[4] = { 0, 0, fn_1_30058, 0 };


/* fn_1_2FFB4 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_2FFB4(void)
{
}

/* fn_1_2FFB8 <- m784DLL:ThreadCurrentPriority (100%) */
OSPriority fn_1_2FFB8(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* fn_1_2FFDC <- m783DLL:fn_1_26954 (100%) */
/* Thread wrapper ctor: vtable data_15F0, thread on a heap stack, semaphore at 0. */
THREADOBJ_783 *fn_1_2FFDC(THREADOBJ_783 *obj, u32 volatile stackSize)
{
    OSPriority prio;

    obj->vtbl = (THREADVTBL *)lbl_1_data_910;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_320B0((CTHREAD *)&obj->thread, fn_1_301E8, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

#pragma dont_inline on
/* fn_1_30058 <- m783DLL:fn_1_269D0 (100%) */
/* Thread wrapper dtor (vtable data_15F0). */
void *fn_1_30058(void **obj, s16 del)
{
    if (obj != 0) {
        obj[0] = lbl_1_data_910;
        fn_1_32278((CTHREAD *)(obj + 2), -1);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
/* fn_1_300BC <- m784DLL:ThreadIsTerminated (100%) */
u8 fn_1_300BC(THREADOBJ *obj)
{
    OSThread *thread = &obj->thread;

    return OSIsThreadTerminated(thread) != 0;
}

#pragma dont_inline on
/* fn_1_30104 <- m716DLL:ThreadResume (100%) */
/* Game side: runs the thread until it yields; returns the value it yielded with. */
s32 fn_1_30104(CTHREAD_716 *obj, s32 arg)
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
/* fn_1_30188 <- m783DLL:ThreadYield (100%) */
s32 fn_1_30188(THREADOBJ_783 *obj, s32 arg)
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

/* fn_1_301E8 <- m783DLL:ThreadEntry (99%) */
/* OS thread entry: calls the object's virtual run function (vtable 0x0C), then releases the waiter. */
#pragma cplusplus on
class ThreadObjV {
public:
    virtual ~ThreadObjV() = 0;
    virtual void run(s32 arg) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void *fn_1_301E8(THREADOBJ_783 *volatile arg)
{
    THREADOBJ *obj = (THREADOBJ *)arg;

    u8 *sem;

    ((ThreadObjV *)obj)->run(obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}
#pragma cplusplus off
