#include "dolphin.h"
#include "game/flag.h"
#include "game/gamemes.h"
#include "game/mgtimer.h"
#include "REL/std_views.h"

/* Tail of the module: score box wrapper class, ctor runner (_prolog/_epilog), thread wrapper
 * class ("thread.cpp") and MgTimer wrapper class. */

#define GAME_FLAG_BATTLE_MG 0x10010
#define STACK_PATTERN 0xDEADBABE

/* Score box wrapper. */
typedef struct M782ScoreBox_s {
    /* 0x00 */ void **vtbl;
    /* 0x04 */ s16 box;
    /* 0x08 */ s32 faces;
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4];
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} M782SCOREBOX;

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

typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;

typedef struct M782Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M782TIMER;

extern int printf(const char *fmt, ...);
extern void fn_1_F210(void *ptr);
extern void *fn_1_F190(u32 size);
extern void fn_1_F274(void *ptr);
extern void OSPanic(const char *file, int line, const char *msg, ...);
extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);
extern void fn_1_2F80(void);

extern u8 lbl_1_bss_A68;
extern void *lbl_1_data_1400[];
extern void *lbl_1_data_1410[];
extern char lbl_1_data_1420[];
extern char lbl_1_data_142B[];
extern char lbl_1_data_1444[];
extern char lbl_1_data_1481[];
extern void (*_ctors[])(void);
extern void (*_dtors[])(void);

void fn_1_21C1C(M782SCOREBOX *this);
void fn_1_22108(M782SCOREBOX *this, s32 a, s32 b, s32 c, s32 d);
void fn_1_22170(M782SCOREBOX *this, s32 x);
void fn_1_221AC(M782SCOREBOX *this, s32 x);
void fn_1_221EC(M782SCOREBOX *this, s32 x);
void fn_1_2222C(M782SCOREBOX *this, s32 x);
void fn_1_222AC(M782SCOREBOX *this, f32 level);
void fn_1_22374(void (**p)(void));
void *fn_1_225F8(THREADOBJ *obj);
CTHREAD *fn_1_22654(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 stackSize, s32 prio, u16 attr);
CTHREAD *fn_1_226DC(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_22758(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
CTHREAD *fn_1_2281C(CTHREAD *t, s16 del);
s32 fn_1_22934(CTHREAD *t);
s32 fn_1_229D4(u32 *p, s32 mode);
void fn_1_22A48(u32 *stack, s32 words);
void fn_1_22C38(M782TIMER *t, s32 xIdx, s32 yIdx);

/* Score box ctor: the box is 0x10 wider than asked; size is rounded up to 16 with a 0x30 minimum. */
M782SCOREBOX *fn_1_219C8(M782SCOREBOX *this, s32 w, s32 h)
{
    u32 w3;
    u32 h3;

    this->vtbl = lbl_1_data_1400;
    this->box = MgScoreBoxCreate((s16)(w + 0x10), (s16)h);
    this->faces = 0;
    w3 = ((u32)((w + 0x1F) & ~0xF) < 0x30) ? 0x30 : ((w + 0x1F) & ~0xF);
    this->w = w3;
    h3 = ((u32)((h + 0xF) & ~0xF) < 0x30) ? 0x30 : ((h + 0xF) & ~0xF);
    this->h = h3;
    fn_1_21C1C(this);
    return this;
}

#pragma dont_inline off
static inline s32 M782Box_FaceWN(s32 n)
{
    s32 t;

    if (n <= 0) {
        t = 0;
    } else {
        t = n * 0x22 + 5;
    }
    return t;
}

static inline u32 M782Box_Clamp(u32 v)
{
    u32 r;

    if (v < 0x30) {
        r = 0x30;
    } else {
        r = v;
    }
    return r;
}

static inline u32 M782Box_ClampMin(u32 v)
{
    if (v < 0x30) {
        return 0x30;
    }
    return v;
}

static inline u32 M782Box_Clamp2(u32 v)
{
    u32 r = M782Box_ClampMin(v);
    return r;
}

M782SCOREBOX *fn_1_21A84(M782SCOREBOX *this, s32 n, s32 unused, s32 charNo)
{
    this->vtbl = lbl_1_data_1400;
    this->box = MgScoreBoxCreateChar(n + 0x2F, 0x30, charNo);
    this->faces = 1;
    this->w = M782Box_Clamp((n + 0x3E) & ~0xF);
    this->h = 0x30;
    fn_1_21C1C(this);
    return this;
}

/* Score box ctor with several character faces (n faces of 0x22 pixels plus a 5 pixel margin). */
M782SCOREBOX *fn_1_21B38(M782SCOREBOX *this, s32 w, s32 unused, u8 *chars, s32 n)
{
    s32 boxW;

    this->vtbl = lbl_1_data_1400;
    this->box = MgScoreBoxCreateCharMulti(M782Box_FaceWN(n) + w + 8, 0x30, (s16)n, chars);
    this->faces = n;
    boxW = (M782Box_FaceWN(n) + w + 0x17) & ~0xF;
    this->w = M782Box_Clamp2(boxW);
    this->h = 0x30;
    fn_1_21C1C(this);
    return this;
}
#pragma dont_inline reset

/* Reset to the default layout: hidden, margins 0x10/0x230/0x28/0x1B8, at the origin. */
void fn_1_21C1C(M782SCOREBOX *this)
{
    fn_1_222AC(this, 0.0f);
    fn_1_22108(this, 0x10, 0x230, 0x28, 0x1B8);
    this->x = 0.0f;
    this->y = 0.0f;
    MgScoreBoxPosSet((s16)this->box, 0.0f, 0.0f);
}

/* Score box dtor. */
M782SCOREBOX *fn_1_21CB4(M782SCOREBOX *this, s16 del)
{
    if (this != 0) {
        this->vtbl = lbl_1_data_1400;
        MgScoreBoxKill((s16)this->box);
        if (del > 0) {
            fn_1_F210(this);
        }
    }
    return this;
}

f32 fn_1_21D18(M782SCOREBOX *this)
{
    return this->y;
}

static inline s32 M782Box_FaceW(M782SCOREBOX *this)
{
    s32 n = this->faces;
    s32 t;

    if (n <= 0) {
        t = 0;
    } else {
        t = n * 0x22 + 5;
    }
    return t;
}

static inline s32 M782Box_FaceW2(M782SCOREBOX *this)
{
    return M782Box_FaceW(this);
}

/* Y of the first row: box y minus half the height plus the header/row offset. */
#pragma cplusplus on
namespace std {
namespace __fn_1_21D20 {
inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 34 + 5; }
struct ScoreBox {
    void *vtable;
    s16 window;
    s32 count;
    s32 width;
    s32 height;
    u8 pad14[0x10];
    f32 x;
};
inline s32 iconsOf(s32 count) { return iconWidth(count); }
extern "C" f32 fn_1_21D20(ScoreBox *self)
{
    return self->x - (f32)(self->width / 2) + (f32)(self->count <= 0 ? 8 : iconsOf(self->count));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Right end of the content: box x plus half the width minus 8. */
f32 fn_1_21DEC(M782SCOREBOX *this)
{
    return this->x + (this->w / 2) - 8.0f;
}

/* Content width: the box width minus the face column (or a 16 pixel margin without faces). */
#pragma cplusplus on
namespace std {
namespace __fn_1_21E44 {
inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 34 + 5; }
struct ScoreBox {
    void *vtable;
    s16 window;
    s32 count;
    s32 width;
    s32 height;
    u8 pad14[0x10];
    f32 x;
};
inline s32 iconsOf(s32 count) { return iconWidth(count); }
extern "C" s32 fn_1_21E44(ScoreBox *self)
{
    return self->width - (self->count <= 0 ? 16 : iconsOf(self->count) + 8);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Move the box, clamped to the margins. */
void fn_1_21EB4(M782SCOREBOX *this, f32 x, f32 y)
{
    f32 minX;
    f32 maxX;
    f32 minY;
    f32 maxY;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    f32 nx;
    f32 ny;

    if (this->lim[0] < 0) {
        a = x;
    } else {
        a = (f32)this->lim[0];
    }
    minX = a;
    if (this->lim[1] < 0) {
        b = x;
    } else {
        b = (f32)this->lim[1];
    }
    maxX = b;
    if (this->lim[2] < 0) {
        c = y;
    } else {
        c = (f32)this->lim[2];
    }
    minY = c;
    if (this->lim[3] < 0) {
        d = y;
    } else {
        d = (f32)this->lim[3];
    }
    maxY = d;
    if (x < minX) {
        nx = minX;
    } else if (x > maxX) {
        nx = maxX;
    } else {
        nx = x;
    }
    this->x = nx;
    if (y < minY) {
        ny = minY;
    } else if (y > maxY) {
        ny = maxY;
    } else {
        ny = y;
    }
    this->y = ny;
    MgScoreBoxPosSet((s16)this->box, this->x, this->y);
}

/* Margins: left/right/top/bottom screen limits for the box centre. */
void fn_1_22108(M782SCOREBOX *this, s32 a, s32 b, s32 c, s32 d)
{
    fn_1_22170(this, *(s32 volatile *)&a);
    fn_1_221AC(this, *(s32 volatile *)&b);
    fn_1_221EC(this, *(s32 volatile *)&c);
    fn_1_2222C(this, *(s32 volatile *)&d);
}

void fn_1_22170(M782SCOREBOX *this, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = x + this->w / 2;
    }
    this->lim[0] = r;
}

void fn_1_221AC(M782SCOREBOX *this, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - this->w / 2) + 2;
    }
    this->lim[1] = r;
}

void fn_1_221EC(M782SCOREBOX *this, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = this->h / 2 - 4;
        r = x + r;
    }
    this->lim[2] = r;
}

void fn_1_2222C(M782SCOREBOX *this, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - this->h / 2) + 5;
    }
    this->lim[3] = r;
}

void fn_1_2226C(M782SCOREBOX *this, s32 color)
{
    MgScoreBoxCharColorSet((s16)this->box, (s16) * (s32 volatile *)&color);
}

void fn_1_222AC(M782SCOREBOX *this, f32 level)
{
    MgScoreBoxTPLvlSet((s16)this->box, level);
    MgScoreBoxDispSet((s16)this->box, (u8)(level > 0.0f));
}

/* Module entry/exit: run the static constructor / destructor tables. */
void _prolog(void)
{
    fn_1_22374(_ctors);
    fn_1_2F80();
}

void _epilog(void)
{
    fn_1_22374(_dtors);
}

/* Version strings; each was its own source file in the original. */
const char StartupRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: startup.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char SubThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: subthread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char ThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: thread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";

void fn_1_22374(void (**p)(void))
{
    void (*f)(void);

    while ((f = *p++) != 0) {
        f();
    }
}

/* Thread wrapper class: the game runs on its own OS thread and hands control back and forth with a semaphore. */
void fn_1_223C4(void)
{
}

OSPriority fn_1_223C8(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* Thread wrapper ctor: vtable data_1410, thread on a heap stack, semaphore at 0. */
THREADOBJ *fn_1_223EC(THREADOBJ *obj, u32 volatile stackSize)
{
    OSPriority prio;

    obj->vtbl = (THREADVTBL *)lbl_1_data_1410;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_22654((CTHREAD *)&obj->thread, fn_1_225F8, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

/* Thread wrapper dtor (vtable data_1410). */
void *fn_1_22468(void **obj, s16 del)
{
    if (obj != 0) {
        obj[0] = lbl_1_data_1410;
        fn_1_2281C((CTHREAD *)(obj + 2), -1);
        if (del > 0) {
            fn_1_F210(obj);
        }
    }
    return obj;
}

u8 fn_1_224CC(THREADOBJ *obj)
{
    OSThread *thread = &obj->thread;

    return OSIsThreadTerminated(thread) != 0;
}

s32 fn_1_22514(THREADOBJ *obj, s32 arg)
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

s32 fn_1_22598(THREADOBJ *obj, s32 arg)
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
extern "C" void *fn_1_225F8(THREADOBJ *volatile arg)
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
CTHREAD * fn_1_22654(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *volatile arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_F190(words * 4);

    t->stack = stack;
    fn_1_22758(t, func, arg, stack, words, prio, attr);
    return t;
}

/* OS thread on a caller-owned stack. */
CTHREAD * fn_1_226DC(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *volatile arg, u32 *volatile stack, u32 stackSize, s32 prio, u16 attr)
{
    s32 words;

    t->stack = 0;
    words = stackSize / 4;
    fn_1_22758(t, func, arg, stack, words, prio, attr);
    return t;
}

/* Fills the stack with the guard pattern and creates the thread. */
void fn_1_22758(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack,
                s32 stackWords, s32 prio, u16 attr)
{
    BOOL ok;

    fn_1_22A48(stack, stackWords);
    fn_1_229D4(stack, 0);
    ok = (u8)(OSCreateThread(&t->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_1420, 0x66, lbl_1_data_142B);
    }
}

/* Thread destructor: cancel, report stack usage when the debug flag is set, free the stack. */
CTHREAD *fn_1_2281C(CTHREAD *t, s16 del)
{
    if (t != 0) {
        if (!OSIsThreadTerminated(&t->thread)) {
            OSCancelThread(&t->thread);
        }
        if (lbl_1_bss_A68 != 0) {
            u32 total = t->thread.stackBase - (u8 *)t->thread.stackEnd;
            u32 remain = fn_1_22934(t);

            printf(lbl_1_data_1444, t, remain, total, 100.0 * remain / total);
        }
        fn_1_F274(t->stack);
        if (del > 0) {
            fn_1_F210(t);
        }
    }
    return t;
}

/* Bytes of the stack that were never touched (still hold the fill pattern). Panics if the guard words are gone. */
s32 fn_1_22934(CTHREAD *t)
{
    u32 *end = t->thread.stackEnd;
    u32 *p;
    u32 *top;

    if (fn_1_229D4(end, 1)) {
        OSPanic(lbl_1_data_1420, 0x85, lbl_1_data_1481);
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
s32 fn_1_229D4(u32 *p, s32 mode)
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
void fn_1_22A48(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_A68 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_PATTERN;
        }
    }
}

const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 lbl_1_rodata_920[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_944[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

/* MgTimer wrapper ctor: creates the timer of the given kind and puts it at its preset position. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_22A94 {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void fn_1_22C38(MgTimer *self, s32 a, s32 b);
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
extern "C" MgTimer *fn_1_22A94(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    fn_1_22C38(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* MgTimer wrapper destructor: kills the wrapped timer. */
MGTIMER **fn_1_22B2C(MGTIMER **this, s16 volatile del)
{
    if (this != 0) {
        MgTimerKill(*this);
        if (del > 0) {
            fn_1_F210(this);
        }
    }
    return this;
}

void fn_1_22B80(M782TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

s32 fn_1_22BC8(M782TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

void fn_1_22BF8(M782TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_22C38(M782TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_920[t->timer->type][xIdx];
    y = lbl_1_rodata_944[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

void fn_1_22CE8(M782TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

/* Shows the timer: 0 normal, 1 fade out, 2 flash. */
void fn_1_22D28(M782TIMER *t, s32 offType)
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

void fn_1_22DAC(M782TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

/* Starts the timer once. */
void fn_1_22DDC(M782TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

void fn_1_22E08(M782TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

/* Replaces the wrapped timer with a fresh one of kind 0. */
void fn_1_22E38(M782TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

u8 fn_1_22E74(M782TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}

void fn_1_22EB4(M782TIMER *t, s32 recordTime)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

void fn_1_22F00(M782TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
