#include "dolphin.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgtimer.h"
#include "game/mgactor.h"
#include "game/object.h"
#include "game/process.h"

/* m703 decathlon-mode timer module: one score timer and score box per player plus the main timer. */

/* Timer work (obj->data of the object in bss_C60). */
typedef struct M703Timer_s {
    /* 0x00 */ s32 box[4];
    /* 0x10 */ MGTIMER *timer[4];
    /* 0x20 */ MGTIMER *mainTimer;
} M703TIMER; /* size 0x24 */

Vec lbl_1_data_288[4] = { { 86.0f, 60.0f, 0.0f }, { 490.0f, 60.0f, 0.0f }, { 86.0f, 421.0f, 0.0f },
    { 490.0f, 421.0f, 0.0f } };

OMOBJ *lbl_1_bss_C60;

void fn_1_8204(OMOBJ *obj);
void fn_1_8350(void);

void fn_1_7F44(OMOBJMAN *man)
{
    lbl_1_bss_C60 = omAddObjEx(man, 200, 0, 0, -1, fn_1_8204);
    lbl_1_bss_C60->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M703TIMER), HU_MEMNUM_OVL);
}

void fn_1_7FB0(void)
{
    M703TIMER *tm = lbl_1_bss_C60->data;
    s32 i;

    for (i = 0; i < 4; i++) {
        MgTimerModeOnSet(tm->timer[i], 2);
        MgScoreBoxDispSet(tm->box[i], 1);
    }
    MgTimerModeOnSet(tm->mainTimer, 0);
    MgTimerPosSet(tm->mainTimer, 640.0f, 480.0f);
}

s32 fn_1_8054(void)
{
    M703TIMER *tm = lbl_1_bss_C60->data;

    return MgTimerValueGet(tm->mainTimer);
}

void fn_1_8090(void)
{
    M703TIMER *tm = lbl_1_bss_C60->data;

    MgTimerModeOffSet(tm->mainTimer);
}

BOOL fn_1_80CC(void)
{
    M703TIMER *tm = lbl_1_bss_C60->data;

    return MgTimerDoneCheck(tm->mainTimer);
}

s32 fn_1_8108(s32 no)
{
    M703TIMER *tm = lbl_1_bss_C60->data;

    return MgTimerValueGet(tm->timer[no]);
}

void fn_1_8154(s32 no)
{
    M703TIMER *tm = lbl_1_bss_C60->data;

    MgTimerModeOffSet(tm->timer[no]);
    tm->timer[no]->flashFlag = 1;
}

BOOL fn_1_81B8(s32 no)
{
    M703TIMER *tm = lbl_1_bss_C60->data;

    return MgTimerDoneCheck(tm->timer[no]);
}

/* Creates the decathlon timers and score boxes. */
void fn_1_8204(OMOBJ *obj)
{
    M703TIMER *tm = obj->data;
    MGTIMER *timer;
    MGTIMER *mainTimer;
    s32 i;
    s32 box;
    Vec *p;

    for (i = 0; i < 4; i++) {
        timer = MgTimerCreate(2);
        tm->timer[i] = timer;
        MgTimerParamSet(timer, 0, 3600, 0);
        p = &lbl_1_data_288[i];
        MgTimerPosSet(timer, 24.0f + p->x, 8.0f + p->y);
        MgScoreBoxDispSet(timer->boxId, 0);
        timer->boxDispF = 0;
        box = MgScoreBoxCreateChar(140, 48, GwPlayerConf[i].charNo);
        tm->box[i] = box;
        MgScoreBoxPosSet(box, p->x, p->y);
        MgScoreBoxCharColorSet(box, i);
        MgScoreBoxDispSet(box, 0);
    }
    mainTimer = MgTimerCreate(2);
    tm->mainTimer = mainTimer;
    MgTimerParamSet(mainTimer, 0, 3600, 0);
    obj->objFunc = (OMOBJFUNC)fn_1_8350;
}

void fn_1_8350(void)
{
}
