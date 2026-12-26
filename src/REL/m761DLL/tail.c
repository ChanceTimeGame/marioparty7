#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"

#define GAME_FLAG_BATTLE_MG 0x10010
typedef struct M783Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M783TIMER;

M783TIMER *fn_1_2CE20(M783TIMER *t, s32 kind);
MGTIMER **fn_1_2CEB8(MGTIMER **self, s16 volatile del);
void fn_1_2CF0C(M783TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime);
s32 fn_1_2CF54(M783TIMER *t);
void fn_1_2CF84(M783TIMER *t, f32 x, f32 y);
void fn_1_2CFC4(M783TIMER *t, s32 xIdx, s32 yIdx);
void fn_1_2D074(M783TIMER *t, f32 *x, f32 *y);
void fn_1_2D0B4(M783TIMER *t, s32 offType);
void fn_1_2D138(M783TIMER *t);
void fn_1_2D168(M783TIMER *t);
void fn_1_2D194(M783TIMER *t);
void fn_1_2D1C4(M783TIMER *t);
u8 fn_1_2D200(M783TIMER *t);
void fn_1_2D240(M783TIMER *t, s32 recordTime);
void fn_1_2D28C(M783TIMER *t, u8 r, u8 g, u8 b);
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
extern void OpDelete(void *ptr);
const f32 lbl_1_rodata_F80[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_FA4[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };


/* fn_1_2CE20 <- m783DLL:fn_1_26FFC (97%) */
/* MgTimer wrapper ctor: creates the timer of the given kind and puts it at its preset position. */
M783TIMER *fn_1_2CE20(M783TIMER *t, s32 kind)
{
    switch (kind) {
        case 0:
            t->timer = MgTimerCreate(0);
            break;
        case 1:
            t->timer = MgTimerCreate(1);
            break;
        case 2:
            t->timer = MgTimerCreate(2);
            break;
        default:
            ASSERT(FALSE);
            break;
    }
    fn_1_2CFC4(t, 2, 0);
    return t;
}

/* fn_1_2CEB8 <- m783DLL:fn_1_27094 (100%) */
/* MgTimer wrapper destructor: kills the wrapped timer. */
MGTIMER **fn_1_2CEB8(MGTIMER **self, s16 volatile del)
{
    if (self != 0) {
        MgTimerKill(*self);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* fn_1_2CF0C <- m783DLL:fn_1_270E8 (100%) */
void fn_1_2CF0C(M783TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

/* fn_1_2CF54 <- m783DLL:fn_1_27130 (100%) */
s32 fn_1_2CF54(M783TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

/* fn_1_2CF84 <- m783DLL:fn_1_27160 (100%) */
void fn_1_2CF84(M783TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

/* fn_1_2CFC4 <- m783DLL:fn_1_271A0 (100%) */
/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_2CFC4(M783TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_F80[t->timer->type][xIdx];
    y = lbl_1_rodata_FA4[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

/* fn_1_2D074 <- m783DLL:fn_1_27250 (100%) */
void fn_1_2D074(M783TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

/* fn_1_2D0B4 <- m783DLL:fn_1_27290 (97%) */
/* Shows the timer: 0 normal, 1 fade out, 2 flash. */
void fn_1_2D0B4(M783TIMER *t, s32 offType)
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

/* fn_1_2D138 <- m783DLL:fn_1_27314 (100%) */
void fn_1_2D138(M783TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

/* fn_1_2D168 <- m783DLL:fn_1_27344 (100%) */
/* Starts the timer once (clears the stop flag path of the first call only). */
void fn_1_2D168(M783TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

/* fn_1_2D194 <- m783DLL:fn_1_27370 (100%) */
void fn_1_2D194(M783TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

/* fn_1_2D1C4 <- m783DLL:fn_1_273A0 (100%) */
/* Replaces the wrapped timer with a fresh one of kind 0. */
void fn_1_2D1C4(M783TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

/* fn_1_2D200 <- m783DLL:fn_1_273DC (100%) */
u8 fn_1_2D200(M783TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}

/* fn_1_2D240 <- m783DLL:fn_1_2741C (100%) */
void fn_1_2D240(M783TIMER *t, s32 recordTime)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

/* fn_1_2D28C <- m783DLL:fn_1_27468 (100%) */
void fn_1_2D28C(M783TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}

