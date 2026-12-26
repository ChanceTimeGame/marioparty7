#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"

/* Timer wrapper class: a 4 byte object that owns one MgTimer (the timer layout is in game/mgtimer.h). */

#define GAME_FLAG_BATTLE_MG 0x10010

typedef struct M720Timer_s {
    /* 0x00 */ MGTIMER *timer;
} M720TIMER;

extern void OpDelete(void *ptr);

/* Preset screen positions per timer type (rodata 0x12D8 and 0x12FC). */
const f32 TimerPosX[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 TimerPosY[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

M720TIMER *Timer_ctor(M720TIMER *self, s32 type); /* 0x299F4 */
M720TIMER *Timer_dtor(M720TIMER *self, s16 del); /* 0x29A8C */
void Timer_ParamSet(M720TIMER *self, s32 maxTime, s32 endTime, s32 recordTime); /* 0x29AE0 */
s32 Timer_ValueGet(M720TIMER *self); /* 0x29B28 */
void Timer_PosSet(M720TIMER *self, f32 x, f32 y); /* 0x29B58 */
void Timer_PosPreset(M720TIMER *self, s32 xi, s32 yi); /* 0x29B98 */
void Timer_PosGet(M720TIMER *self, f32 *x, f32 *y); /* 0x29C48 */
void Timer_ModeOn(M720TIMER *self, s32 offType); /* 0x29C88 */
void Timer_ModeOff(M720TIMER *self); /* 0x29D0C */
void Timer_Start(M720TIMER *self); /* 0x29D3C */
void Timer_RecordDispOn(M720TIMER *self); /* 0x29D68 */
void Timer_Recreate(M720TIMER *self); /* 0x29D98 */
u8 Timer_DoneCheck(M720TIMER *self); /* 0x29DD4 */
void Timer_RecordSet(M720TIMER *self, s32 recordTime); /* 0x29E14 */
void Timer_BackColorSet(M720TIMER *self, u8 r, u8 g, u8 b); /* 0x29E60 */

/* 0x299F4: creates the MgTimer of the given type (0 to 2; others leave it empty). */
M720TIMER *Timer_ctor(M720TIMER *self, s32 type)
{
    switch (type) {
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
            break;
    }
    Timer_PosPreset(self, 2, 0);
    return self;
}

/* 0x29A8C */
M720TIMER *Timer_dtor(M720TIMER *self, s16 del)
{
    if (self != 0) {
        MgTimerKill(self->timer);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* 0x29AE0 */
void Timer_ParamSet(M720TIMER *self, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(self->timer, maxTime, endTime, recordTime);
}

/* 0x29B28 */
s32 Timer_ValueGet(M720TIMER *self)
{
    return MgTimerValueGet(self->timer);
}

/* 0x29B58 */
void Timer_PosSet(M720TIMER *self, f32 x, f32 y)
{
    MgTimerPosSet(self->timer, x, y);
}

/* 0x29B98: positions the timer at preset column xi (0 to 2) and row yi (0 or 1) of its type. */
void Timer_PosPreset(M720TIMER *self, s32 xi, s32 yi)
{
    f32 x = TimerPosX[self->timer->type][xi];
    f32 y = TimerPosY[self->timer->type][yi];

    MgTimerPosSet(self->timer, x, y);
}

/* 0x29C48 */
void Timer_PosGet(M720TIMER *self, f32 *x, f32 *y)
{
    MgTimerPosGet(self->timer, x, y);
}

/* 0x29C88 */
void Timer_ModeOn(M720TIMER *self, s32 offType)
{
    switch (offType) {
        case 0:
            MgTimerModeOnSet(self->timer, 0);
            break;
        case 1:
            MgTimerModeOnSet(self->timer, 1);
            break;
        case 2:
            MgTimerModeOnSet(self->timer, 2);
            return;
    }
}

/* 0x29D0C */
void Timer_ModeOff(M720TIMER *self)
{
    MgTimerModeOffSet(self->timer);
}

/* 0x29D3C: starts the timer once (stopF doubles as the started flag). */
void Timer_Start(M720TIMER *self)
{
    if (self->timer->stopF == 0) {
        self->timer->stopF = 1;
        self->timer->mode = 1;
    }
}

/* 0x29D68 */
void Timer_RecordDispOn(M720TIMER *self)
{
    MgTimerRecordDispOn(self->timer);
}

/* 0x29D98 */
void Timer_Recreate(M720TIMER *self)
{
    MgTimerKill(self->timer);
    self->timer = MgTimerCreate(0);
}

/* 0x29DD4 */
u8 Timer_DoneCheck(M720TIMER *self)
{
    return MgTimerDoneCheck(self->timer) != 0;
}

/* 0x29E14 */
void Timer_RecordSet(M720TIMER *self, s32 recordTime)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        MgTimerRecordSet(self->timer, recordTime);
    }
}

/* 0x29E60 */
void Timer_BackColorSet(M720TIMER *self, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(self->timer, r, g, b);
}
