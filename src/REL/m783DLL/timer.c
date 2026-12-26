#include "dolphin.h"

#include "game/flag.h"
#include "game/mgtimer.h"
#include "REL/std_views.h"

#define GAME_FLAG_BATTLE_MG 0x10010

extern void OpDelete(void *ptr);

typedef struct M783Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M783TIMER;

void fn_1_271A0(M783TIMER *t, s32 xIdx, s32 yIdx);

/* MgTimer wrapper ctor: creates the timer of the given kind and puts it at its preset position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_26FFC {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void fn_1_271A0(MgTimer *self, s32 a, s32 b);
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
extern "C" MgTimer *fn_1_26FFC(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    fn_1_271A0(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* MgTimer wrapper destructor: kills the wrapped timer. */
MGTIMER **fn_1_27094(MGTIMER **self, s16 volatile del)
{
    if (self != 0) {
        MgTimerKill(*self);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

void fn_1_270E8(M783TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

s32 fn_1_27130(M783TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

void fn_1_27160(M783TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 lbl_1_rodata_CF0[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_D14[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_271A0(M783TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_CF0[t->timer->type][xIdx];
    y = lbl_1_rodata_D14[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

void fn_1_27250(M783TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

/* Shows the timer: 0 normal, 1 fade out, 2 flash. */
void fn_1_27290(M783TIMER *t, s32 offType)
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

void fn_1_27314(M783TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

/* Starts the timer once (clears the stop flag path of the first call only). */
void fn_1_27344(M783TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

void fn_1_27370(M783TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

/* Replaces the wrapped timer with a fresh one of kind 0. */
void fn_1_273A0(M783TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

u8 fn_1_273DC(M783TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}

void fn_1_2741C(M783TIMER *t, s32 recordTime)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

void fn_1_27468(M783TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
