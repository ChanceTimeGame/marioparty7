#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"

/* timer.cpp: CTimer wraps one MgTimer (same code as m777DLL). */

extern void OpDelete(void *ptr); /* operator delete */

typedef struct M751Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M751TIMER;

/* Screen position presets per MgTimer type: x (left, center, right) and y (top, bottom). */
const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 lbl_1_rodata_1070[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_1094[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

M751TIMER *fn_1_2DD2C(M751TIMER *t, s32 xIdx, s32 yIdx);

/* CTimer constructor: MgTimer of the given type, placed at the bottom center. */
M751TIMER *fn_1_2DB88(M751TIMER *t, s32 kind)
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
    fn_1_2DD2C(t, 2, 0);
    return t;
}

/* CTimer destructor. */
M751TIMER *fn_1_2DC20(M751TIMER *t, s16 del)
{
    if (t) { /* C++ dtor this check */
        MgTimerKill(t->timer);
        if (del > 0) {
            OpDelete(t);
        }
    }
    return t;
}

void fn_1_2DC74(M751TIMER *t, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}

s32 fn_1_2DCBC(M751TIMER *t)
{
    return MgTimerValueGet(t->timer);
}

void fn_1_2DCEC(M751TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}

/* Positions the timer from the per-type preset tables. */
M751TIMER *fn_1_2DD2C(M751TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_1070[t->timer->type][xIdx];
    y = lbl_1_rodata_1094[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}

void fn_1_2DDDC(M751TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}

void fn_1_2DE1C(M751TIMER *t, s32 offType)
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

void fn_1_2DEA0(M751TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}

/* Freezes the timer once. */
void fn_1_2DED0(M751TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}

void fn_1_2DEFC(M751TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}

/* Restarts the wrapped timer as a normal one. */
void fn_1_2DF2C(M751TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}

u8 fn_1_2DF68(M751TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}

/* Record display, skipped when flag 0x10010 is set. */
void fn_1_2DFA8(M751TIMER *t, s32 recordTime)
{
    if (_CheckFlag(0x10010) == 0) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}

void fn_1_2DFF4(M751TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
