/* Minigame countdown and score timers. */
#include "game/mgtimer.h"

/* game/esprite.h is not included: the original called the esp* functions here with no prototype
 * (int result from espEntry, u8 colors and int banks passed with default promotions). */
#include "game/mgactor.h"
#include "game/misc.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"

#define MGTIMER_PROCESS_PRIORITY 4096
#define MGTIMER_PROCESS_STACK_SIZE 4608

#define ESP_SCORE_SMALL 0xBA0019
#define ESP_CROWN 0xBA0017

typedef void (*TIMERFUNC)(MGTIMER *timer);

static void TimerExec(void);
static void TimerExecOn(MGTIMER *timer);
static void TimerExecOff(MGTIMER *timer);
static void CreateSprite(MGTIMER *timer);
static void KillSprite(MGTIMER *timer);
static void UpdateSprite(MGTIMER *timer);

/* Creates the single-sprite background box shown behind score-style timers. */
static s16 TimerBoxCreate(s16 type) {
    s32 boxDataTbl[4] = { 0, 0xBA0014, 0xBA0015, 0xBA0016 };
    s16 grp;
    s16 spr;
    ANIMDATA *anim;

    if (type == 0) {
        return -1;
    }
    grp = HuSprGrpCreate(1);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(boxDataTbl[type], HU_MEMNUM_OVL, HEAP_DATA));
    spr = HuSprCreate(anim, 100, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    if (type == 2) {
        HuSprPosSet(grp, 0, 4.0f, 0.0f);
    }
    return grp;
}

/* Timer values are frames at 60 frames per second; positions are screen pixels.
 * RECORD and WIDESCORE use 60-second groups, SCORE uses 100-second groups. */
static const s16 MinuteLenTbl[4] = { 0, 60, 100, 60 };

static TIMERFUNC modeTbl[MGTIMER_MODE_MAX] = { TimerExecOff, TimerExecOn };

MGTIMER *MgTimerCreate(s32 type) {
    static const s16 posTbl[MGTIMER_TYPE_MAX][2] = {
        { 288, 61 },
        { 296, 76 },
        { 296, 61 },
        { 288, 65 }
    };
    MGTIMER *timer;
    s32 i;

    timer = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(MGTIMER), HU_MEMNUM_OVL);
    if (timer == NULL) {
        return NULL;
    }
    timer->type = type;
    timer->mode = MGTIMER_MODE_OFF;
    timer->prevMode = MGTIMER_MODE_OFF;
    timer->dispOnF = FALSE;
    timer->boxDispF = TRUE;
    timer->stopF = FALSE;
    timer->scaleDir = 0;
    timer->flashFlag = 0;
    timer->time = 0;
    timer->maxTime = 0;
    timer->recordTime = 0;
    timer->endTime = 0;
    timer->speed = 0;
    timer->posX = posTbl[type][0];
    timer->posY = posTbl[type][1];
    timer->gameMesId = -1;
    timer->boxId = -1;
    timer->digitR = 255;
    timer->digitG = 255;
    timer->digitB = 255;
    timer->digitScale = 1.0f;
    timer->timeUnit = MinuteLenTbl[type];
    timer->fadeOutTime = 0;
    for (i = 0; i < 15; i++) {
        timer->espId[i] = -1;
    }
    CreateSprite(timer);
    switch (type) {
        case MGTIMER_TYPE_NORMAL:
            break;
        case MGTIMER_TYPE_RECORD:
        case MGTIMER_TYPE_SCORE:
        case MGTIMER_TYPE_WIDESCORE:
            timer->boxId = TimerBoxCreate(type);
            MgScoreBoxDispSet(timer->boxId, FALSE);
            break;
    }
    MgTimerColorSet(timer, 255, 255, 255);
    UpdateSprite(timer);
    timer->proc = HuPrcChildCreate(TimerExec, MGTIMER_PROCESS_PRIORITY, MGTIMER_PROCESS_STACK_SIZE, 0, HuPrcCurrentGet());
    timer->proc->property = timer;
    return timer;
}

void MgTimerKill(MGTIMER *timer) {
    HuPrcKill(timer->proc);
    KillSprite(timer);
    if (timer->boxId != -1) {
        MgScoreBoxKill(timer->boxId);
    }
    if (timer->gameMesId != -1) {
        GMesKill(timer->gameMesId);
    }
    HuMemDirectFree(timer);
}

s32 MgTimerModeGet(MGTIMER *timer) {
    return timer->mode;
}

void MgTimerParamSet(MGTIMER *timer, s32 maxTime, s32 endTime, s32 recordTime) {
    timer->maxTime = maxTime;
    timer->time = timer->maxTime;
    timer->endTime = endTime;
    timer->recordTime = recordTime;
    timer->speed = (maxTime == endTime) ? 0 : ((maxTime > endTime) ? -1 : 1);
    UpdateSprite(timer);
}

s32 MgTimerValueGet(MGTIMER *timer) {
    return timer->time;
}

void MgTimerPosSet(MGTIMER *timer, f32 posX, f32 posY) {
    timer->posX = posX;
    timer->posY = posY;
    UpdateSprite(timer);
}

void MgTimerPosGet(MGTIMER *timer, f32 *posX, f32 *posY) {
    *posX = timer->posX;
    *posY = timer->posY;
}

void MgTimerModeOnSet(MGTIMER *timer, s32 offType) {
    timer->offType = offType;
    timer->stopF = FALSE;
    timer->mode = MGTIMER_MODE_ON;
}

void MgTimerModeOffSet(MGTIMER *timer) {
    timer->mode = MGTIMER_MODE_OFF;
}

BOOL MgTimerDoneCheck(MGTIMER *timer) {
    return timer->endTime == timer->time;
}

void MgTimerRecordSet(MGTIMER *timer, s32 recordTime) {
    if (recordTime == -1) {
        if (((timer->speed > 0) && (timer->time < timer->recordTime))
            || ((timer->speed < 0) && (timer->time > timer->recordTime))) {
            timer->recordTime = timer->time;
            timer->flashFlag = timer->flashFlag | MGTIMER_FLASH_RECORD;
        }
    } else {
        timer->recordTime = recordTime;
        timer->flashFlag = timer->flashFlag | MGTIMER_FLASH_RECORD;
    }
}

void MgTimerColorSet(MGTIMER *timer, u8 r, u8 g, u8 b) {
    s32 i;

    timer->digitR = r;
    timer->digitG = g;
    timer->digitB = b;
    for (i = 0; i <= 6; i++) {
        if (timer->espId[i] != -1) {
            espColorSet(timer->espId[i], r, g, b);
        }
    }
}

void MgTimerBackColorSet(MGTIMER *timer, u8 r, u8 g, u8 b) {
    if (timer->boxId != -1) {
        MgScoreBoxColorSet(timer->boxId, r, g, b);
    }
}

static void TimerExec(void) {
    MGTIMER *timer;

    timer = HuPrcCurrentGet()->property;
    while (1) {
        modeTbl[timer->mode](timer);
    }
}

static void TimerExecOff(MGTIMER *timer) {
    s32 i;
    s32 n;
    s16 mode;
    s16 prevMode;

    while (1) {
        UpdateSprite(timer);
        for (n = 1, i = 0; i < n; i++) {
            HuPrcVSleep();
            mode = ((MGTIMER *)HuPrcCurrentGet()->property)->mode;
            prevMode = ((MGTIMER *)HuPrcCurrentGet()->property)->prevMode;
            ((MGTIMER *)HuPrcCurrentGet()->property)->prevMode = mode;
            if (mode != prevMode) {
                return;
            }
        }
    }
}

static void TimerExecOn(MGTIMER *timer) {
    s32 i;
    s16 mode;
    s32 n;
    s16 prevMode;

    if (timer->dispOnF == 0) {
        MgTimerDispOn(timer);
    }
    while ((timer->time != timer->endTime) && (timer->stopF == 0)) {
        timer->time = timer->time + timer->speed;
        UpdateSprite(timer);
        for (n = 1, i = 0; i < n; i++) {
            HuPrcVSleep();
            mode = ((MGTIMER *)HuPrcCurrentGet()->property)->mode;
            prevMode = ((MGTIMER *)HuPrcCurrentGet()->property)->prevMode;
            ((MGTIMER *)HuPrcCurrentGet()->property)->prevMode = mode;
            if (mode != prevMode) {
                return;
            }
        }
    }
    timer->stopF = TRUE;
    UpdateSprite(timer);
    timer->fadeOutTime = 0;
    switch (timer->offType) {
        case MGTIMER_OFFTYPE_NORMAL:
            timer->mode = MGTIMER_MODE_OFF;
            return;
        case MGTIMER_OFFTYPE_FADEOUT:
            if (timer->type == MGTIMER_TYPE_NORMAL) {
                MgTimerDispOff(timer);
            } else {
                timer->flashFlag = timer->flashFlag | MGTIMER_FLASH_FADEOUT;
            }
            timer->mode = MGTIMER_MODE_OFF;
            return;
        case MGTIMER_OFFTYPE_FLASH:
            timer->flashFlag = timer->flashFlag | MGTIMER_FLASH_COLOR;
            timer->mode = MGTIMER_MODE_OFF;
            break;
    }
}

static void CreateSprite(MGTIMER *timer) {
    s32 i;

    switch (timer->type) {
        case MGTIMER_TYPE_NORMAL:
            break;
        case MGTIMER_TYPE_RECORD:
        case MGTIMER_TYPE_SCORE:
        case MGTIMER_TYPE_WIDESCORE:
            for (i = 0; i < 7; i++) {
                timer->espId[i] = espEntry(ESP_SCORE_SMALL, 0, 0);
                espColorSet(timer->espId[i], 255, 255, 255);
            }
            for (i = 0; i < 7; i++) {
                timer->espId[i + 7] = espEntry(ESP_SCORE_SMALL, 0, 0);
                espColorSet(timer->espId[i + 7], 66, 255, 122);
            }
            timer->espId[14] = espEntry(ESP_CROWN, 0, 0);
            espBankSet(timer->espId[1], 10);
            espBankSet(timer->espId[4], 11);
            espBankSet(timer->espId[8], 10);
            espBankSet(timer->espId[11], 11);
            for (i = 0; i < 15; i++) {
                if (timer->espId[i] != -1) {
                    espDispOff(timer->espId[i]);
                    espPriSet(timer->espId[i], 9);
                }
            }
            break;
    }
}

static void KillSprite(MGTIMER *timer) {
    s32 i;

    for (i = 0; i < 15; i++) {
        if (timer->espId[i] != -1) {
            espKill(timer->espId[i]);
            timer->espId[i] = -1;
        }
    }
}

static void UpdateSprite(MGTIMER *timer) {
    static const f32 ofsTbl[MGTIMER_TYPE_MAX][15][2] = {
        {
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f },
            { 0.0f, 0.0f }
        },
        {
            { -46.0f, 0.0f },
            { -30.0f, 0.0f },
            { -14.0f, 0.0f },
            { 2.0f, 0.0f },
            { 18.0f, 0.0f },
            { 34.0f, 0.0f },
            { 50.0f, 0.0f },
            { -46.0f, -16.0f },
            { -30.0f, -16.0f },
            { -14.0f, -16.0f },
            { 2.0f, -16.0f },
            { 18.0f, -16.0f },
            { 34.0f, -16.0f },
            { 50.0f, -16.0f },
            { -64.0f, -16.0f }
        },
        {
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -39.0f, -8.0f },
            { -23.0f, -8.0f },
            { -7.0f, -8.0f },
            { 9.0f, -8.0f },
            { 25.0f, -8.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f }
        },
        {
            { -55.0f, -8.0f },
            { -39.0f, -8.0f },
            { -23.0f, -8.0f },
            { -7.0f, -8.0f },
            { 9.0f, -8.0f },
            { 25.0f, -8.0f },
            { 41.0f, -8.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f },
            { -900.0f, -900.0f }
        }
    };
    s32 i;
    s32 seconds;
    s32 centiseconds;
    s32 groups;
    s32 frames;
    u8 r;
    u8 g;
    u8 b;
    f32 alpha;

    switch (timer->type) {
        case MGTIMER_TYPE_NORMAL:
            if ((timer->time % 60) == 0) {
                GMesDispSet(timer->gameMesId, 1, timer->time / 60);
            }
            GMesPosSet(timer->gameMesId, timer->posX, timer->posY);
            break;
        case MGTIMER_TYPE_RECORD:
        case MGTIMER_TYPE_SCORE:
        case MGTIMER_TYPE_WIDESCORE:
            for (i = 0; i < 15; i++) {
                if (timer->espId[i] != -1) {
                    espPosSet(timer->espId[i], timer->posX + ofsTbl[timer->type][i][0], timer->posY + ofsTbl[timer->type][i][1]);
                }
            }
            if (timer->boxId != -1) {
                MgScoreBoxPosSet(timer->boxId, timer->posX - 8.0f, timer->posY - 8.0f);
            }
            if (timer->time >= 35999) {
                groups = 9;
                seconds = 59;
                centiseconds = 99;
            } else {
                frames = (timer->time >= 35999) ? 35999 : timer->time;
                groups = frames / (timer->timeUnit * 60);
                seconds = (frames % (timer->timeUnit * 60)) / 60;
                centiseconds = 1.6666666f * ((frames % 3600) % 60);
            }
            espBankSet(timer->espId[0], groups % 10);
            espBankSet(timer->espId[2], seconds / 10);
            espBankSet(timer->espId[3], seconds % 10);
            espBankSet(timer->espId[5], centiseconds / 10);
            espBankSet(timer->espId[6], centiseconds % 10);

            groups = timer->recordTime / (timer->timeUnit * 60);
            seconds = (timer->recordTime % (timer->timeUnit * 60)) / 60;
            centiseconds = 1.6666666f * ((timer->recordTime % 3600) % 60);
            espBankSet(timer->espId[7], groups % 10);
            espBankSet(timer->espId[9], seconds / 10);
            espBankSet(timer->espId[10], seconds % 10);
            espBankSet(timer->espId[12], centiseconds / 10);
            espBankSet(timer->espId[13], centiseconds % 10);
            if (timer->flashFlag & MGTIMER_FLASH_COLOR) {
                if (((GlobalCounter / 10) & 1) == 0) {
                    r = timer->digitR;
                    g = timer->digitG;
                    b = timer->digitB;
                } else {
                    r = 255;
                    g = 216;
                    b = 0;
                }
                for (i = 0; i < 7; i++) {
                    if (timer->espId[i] != -1) {
                        espColorSet(timer->espId[i], r, g, b);
                    }
                }
            }
            if (timer->flashFlag & MGTIMER_FLASH_RECORD) {
                if (timer->scaleDir) {
                    if ((timer->digitScale += 0.02f) >= 1.2f) {
                        timer->digitScale = 1.2f;
                        timer->scaleDir = 0;
                    }
                } else {
                    if ((timer->digitScale -= 0.04f) <= 1.0f) {
                        timer->digitScale = 1.0f;
                        timer->scaleDir = 1;
                    }
                }
                for (i = 0; i < 8; i++) {
                    if (timer->espId[i + 7] != -1) {
                        espScaleSet(timer->espId[i + 7], timer->digitScale, timer->digitScale);
                    }
                }
            }
            if (timer->flashFlag & MGTIMER_FLASH_FADEOUT) {
                alpha = 1.0f - (0.016666668f * timer->fadeOutTime);
                for (i = 0; i < 15; i++) {
                    if (timer->espId[i] != -1) {
                        espTPLvlSet(timer->espId[i], alpha);
                    }
                    if (timer->boxId != -1) {
                        MgScoreBoxTPLvlSet(timer->boxId, alpha);
                    }
                }
                if (timer->fadeOutTime++ >= 60) {
                    timer->flashFlag = timer->flashFlag & ~MGTIMER_FLASH_FADEOUT;
                    MgTimerDispOff(timer);
                }
            }
    }
}

void MgTimerDispOn(MGTIMER *timer) {
    s32 i;

    switch (timer->type) {
        case MGTIMER_TYPE_NORMAL:
            if (timer->gameMesId == -1) {
                timer->gameMesId = GMesCreate(1, timer->time / 60, -1, -1);
                GMesPosSet(timer->gameMesId, timer->posX, timer->posY);
            }
            break;
        case MGTIMER_TYPE_SCORE:
        case MGTIMER_TYPE_RECORD:
        case MGTIMER_TYPE_WIDESCORE:
            for (i = 0; i < 15; i++) {
                if (timer->espId[i] != -1) {
                    espDispOn(timer->espId[i]);
                }
            }
            if (timer->boxId != -1) {
                MgScoreBoxDispSet(timer->boxId, timer->boxDispF);
            }
            break;
    }
    timer->dispOnF = TRUE;
}

void MgTimerDispOff(MGTIMER *timer) {
    s32 i;

    switch (timer->type) {
        case MGTIMER_TYPE_NORMAL:
            if (timer->gameMesId != -1) {
                GMesDispSet(timer->gameMesId, 2, -1);
                timer->gameMesId = -1;
            }
            break;
        case MGTIMER_TYPE_RECORD:
        case MGTIMER_TYPE_SCORE:
        case MGTIMER_TYPE_WIDESCORE:
            for (i = 0; i < 15; i++) {
                if (timer->espId[i] != -1) {
                    espDispOff(timer->espId[i]);
                }
            }
            if (timer->boxId != -1) {
                MgScoreBoxDispSet(timer->boxId, FALSE);
            }
            break;
    }
    timer->dispOnF = FALSE;
}

void MgTimerRecordDispOn(MGTIMER *timer) {
    s32 i;

    switch (timer->type) {
        case MGTIMER_TYPE_NORMAL:
            if (timer->gameMesId == -1) {
                timer->gameMesId = GMesCreate(1, timer->time / 60, -1, -1);
                GMesPosSet(timer->gameMesId, timer->posX, timer->posY);
            }
            break;
        case MGTIMER_TYPE_RECORD:
        case MGTIMER_TYPE_SCORE:
        case MGTIMER_TYPE_WIDESCORE:
            for (i = 0; i < 15; i++) {
                if (timer->espId[i] != -1) {
                    espDispOn(timer->espId[i]);
                }
            }
            if (timer->boxId != -1) {
                MgScoreBoxDispSet(timer->boxId, timer->boxDispF);
            }
            break;
    }
    timer->dispOnF = TRUE;
}

void MgTimerRecordDispOff(MGTIMER *timer) {
    s32 i;

    switch (timer->type) {
        case MGTIMER_TYPE_NORMAL:
            if (timer->gameMesId != -1) {
                GMesDispSet(timer->gameMesId, 2, -1);
                timer->gameMesId = -1;
            }
            break;
        case MGTIMER_TYPE_RECORD:
        case MGTIMER_TYPE_SCORE:
        case MGTIMER_TYPE_WIDESCORE:
            for (i = 0; i < 15; i++) {
                if (timer->espId[i] != -1) {
                    espDispOff(timer->espId[i]);
                }
            }
            if (timer->boxId != -1) {
                MgScoreBoxDispSet(timer->boxId, FALSE);
            }
    }
    timer->dispOnF = FALSE;
}
