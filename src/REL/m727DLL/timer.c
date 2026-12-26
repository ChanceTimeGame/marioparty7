#include "dolphin.h"

#include "game/flag.h"
#include "game/mgtimer.h"
#include "REL/std_views.h"

#define GAME_FLAG_BATTLE_MG 0x10010

extern void OpDelete(void *ptr);

typedef struct M783Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M783TIMER;

void fn_1_25404(M783TIMER *t, s32 xIdx, s32 yIdx);

/* MgTimer wrapper ctor: creates the timer of the given kind and puts it at its preset position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_25260 {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void fn_1_25404(MgTimer *self, s32 a, s32 b);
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
extern "C" MgTimer *fn_1_25260(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    fn_1_25404(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* MgTimer wrapper destructor: kills the wrapped timer. */
MGTIMER **fn_1_252F8(MGTIMER **this, s16 volatile del)
{
    if (this != 0) {
        MgTimerKill(*this);
        if (del > 0) {
            OpDelete(this);
        }
    }
    return this;
}

void fn_1_2534C(M783TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

s32 fn_1_25394(M783TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

void fn_1_253C4(M783TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

const f32 lbl_1_rodata_988[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_9AC[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_25404(M783TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_988[t->timer->type][xIdx];
    y = lbl_1_rodata_9AC[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

void fn_1_254B4(M783TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

/* Shows the timer: 0 normal, 1 fade out, 2 flash. */
void fn_1_254F4(M783TIMER *t, s32 offType)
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

void fn_1_25578(M783TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

/* Starts the timer once (clears the stop flag path of the first call only). */
void fn_1_255A8(M783TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

void fn_1_255D4(M783TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

/* Replaces the wrapped timer with a fresh one of kind 0. */
void fn_1_25604(M783TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

u8 fn_1_25640(M783TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}

void fn_1_25680(M783TIMER *t, s32 recordTime)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

void fn_1_256CC(M783TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
