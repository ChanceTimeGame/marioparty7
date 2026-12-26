#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"
#include "REL/std_views.h"

#define GAME_FLAG_BATTLE_MG 0x10010
typedef struct M783Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M783TIMER;

M783TIMER *fn_1_324F0(M783TIMER *t, s32 kind);
MGTIMER **fn_1_32588(MGTIMER **this, s16 volatile del);
void fn_1_325DC(M783TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime);
s32 fn_1_32624(M783TIMER *t);
void fn_1_32654(M783TIMER *t, f32 x, f32 y);
void fn_1_32694(M783TIMER *t, s32 xIdx, s32 yIdx);
void fn_1_32744(M783TIMER *t, f32 *x, f32 *y);
void fn_1_32784(M783TIMER *t, s32 offType);
void fn_1_32808(M783TIMER *t);
void fn_1_32838(M783TIMER *t);
void fn_1_32864(M783TIMER *t);
void fn_1_32894(M783TIMER *t);
u8 fn_1_328D0(M783TIMER *t);
void fn_1_32910(M783TIMER *t, s32 recordTime);
void fn_1_3295C(M783TIMER *t, u8 r, u8 g, u8 b);
/* unknown prototype: MgTimerBackColorSet <- m783DLL:MgTimerBackColorSet */
/* unknown prototype: MgTimerCreate <- m783DLL:MgTimerCreate */
/* unknown prototype: MgTimerDoneCheck <- m783DLL:MgTimerDoneCheck */
/* unknown prototype: MgTimerKill <- m783DLL:MgTimerKill */
/* unknown prototype: MgTimerModeOffSet <- m783DLL:MgTimerModeOffSet */
/* unknown prototype: MgTimerModeOnSet <- m783DLL:MgTimerModeOnSet */
/* unknown prototype: MgTimerParamSet <- m783DLL:MgTimerParamSet */
/* unknown prototype: MgTimerPosGet <- m783DLL:MgTimerPosGet */
/* unknown prototype: MgTimerPosSet <- m783DLL:MgTimerPosSet */
/* unknown prototype: MgTimerRecordDispOn <- m783DLL:MgTimerRecordDispOn */
/* unknown prototype: MgTimerRecordSet <- m783DLL:MgTimerRecordSet */
/* unknown prototype: MgTimerValueGet <- m783DLL:MgTimerValueGet */
/* unknown prototype: _CheckFlag <- m783DLL:_CheckFlag */
void fn_1_1BA10(void *ptr);
const f32 lbl_1_rodata_EE8[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_F0C[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };


/* fn_1_324F0 <- m783DLL:fn_1_26FFC (97%) */
/* MgTimer wrapper ctor: creates the timer of the given kind and puts it at its preset position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_324F0 {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void fn_1_32694(MgTimer *self, s32 a, s32 b);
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
extern "C" MgTimer *fn_1_324F0(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    fn_1_32694(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_32588 <- m783DLL:fn_1_27094 (100%) */
/* MgTimer wrapper destructor: kills the wrapped timer. */
MGTIMER **fn_1_32588(MGTIMER **this, s16 volatile del)
{
    if (this != 0) {
        MgTimerKill(*this);
        if (del > 0) {
            fn_1_1BA10(this);
        }
    }
    return this;
}

/* fn_1_325DC <- m783DLL:fn_1_270E8 (100%) */
void fn_1_325DC(M783TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

/* fn_1_32624 <- m783DLL:fn_1_27130 (100%) */
s32 fn_1_32624(M783TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

/* fn_1_32654 <- m783DLL:fn_1_27160 (100%) */
void fn_1_32654(M783TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

/* fn_1_32694 <- m783DLL:fn_1_271A0 (100%) */
/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_32694(M783TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_EE8[t->timer->type][xIdx];
    y = lbl_1_rodata_F0C[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

/* fn_1_32744 <- m783DLL:fn_1_27250 (100%) */
void fn_1_32744(M783TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

/* fn_1_32784 <- m783DLL:fn_1_27290 (97%) */
/* Shows the timer: 0 normal, 1 fade out, 2 flash. */
void fn_1_32784(M783TIMER *t, s32 offType)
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

/* fn_1_32808 <- m783DLL:fn_1_27314 (100%) */
void fn_1_32808(M783TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

/* fn_1_32838 <- m783DLL:fn_1_27344 (100%) */
/* Starts the timer once (clears the stop flag path of the first call only). */
void fn_1_32838(M783TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

/* fn_1_32864 <- m783DLL:fn_1_27370 (100%) */
void fn_1_32864(M783TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

/* fn_1_32894 <- m783DLL:fn_1_273A0 (100%) */
/* Replaces the wrapped timer with a fresh one of kind 0. */
void fn_1_32894(M783TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

/* fn_1_328D0 <- m783DLL:fn_1_273DC (100%) */
u8 fn_1_328D0(M783TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}

/* fn_1_32910 <- m783DLL:fn_1_2741C (100%) */
void fn_1_32910(M783TIMER *t, s32 recordTime)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

/* fn_1_3295C <- m783DLL:fn_1_27468 (100%) */
void fn_1_3295C(M783TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}

