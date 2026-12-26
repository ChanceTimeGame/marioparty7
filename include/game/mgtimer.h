#ifndef _GAME_MGTIMER_H
#define _GAME_MGTIMER_H

/* Minigame countdown / score timer (src/game/mgtimer.c). */
#include "dolphin.h"
#include "game/process.h"

typedef struct MgTimer_s {
    /* 0x00 */ s32 mode;
    /* 0x04 */ s32 prevMode;
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 offType;
    /* 0x10 */ BOOL dispOnF;
    /* 0x14 */ BOOL stopF;
    /* 0x18 */ s32 scaleDir;
    /* 0x1C */ BOOL boxDispF;
    /* 0x20 */ u8 flashFlag;
    /* 0x24 */ s32 maxTime;
    /* 0x28 */ s32 endTime;
    /* 0x2C */ s32 speed;
    /* 0x30 */ s32 time;
    /* 0x34 */ s32 recordTime;
    /* 0x38 */ s32 fadeOutTime;
    /* 0x3C */ f32 posX;
    /* 0x40 */ f32 posY;
    /* 0x44 */ s16 timeUnit;
    /* 0x46 */ s16 gameMesId;
    /* 0x48 */ s16 boxId;
    /* 0x4A */ s16 espId[15];
    /* 0x68 */ f32 digitScale;
    /* 0x6C */ HUPROCESS *proc;
    /* 0x70 */ u8 digitR;
    /* 0x71 */ u8 digitG;
    /* 0x72 */ u8 digitB;
} MGTIMER;

#define MGTIMER_MODE_OFF 0
#define MGTIMER_MODE_ON 1
#define MGTIMER_MODE_MAX 2

#define MGTIMER_TYPE_NORMAL 0
#define MGTIMER_TYPE_RECORD 1
#define MGTIMER_TYPE_SCORE 2
#define MGTIMER_TYPE_WIDESCORE 3
#define MGTIMER_TYPE_MAX 4

#define MGTIMER_FLASH_COLOR (1 << 0)
#define MGTIMER_FLASH_RECORD (1 << 1)
#define MGTIMER_FLASH_FADEOUT (1 << 2)

#define MGTIMER_OFFTYPE_NORMAL 0
#define MGTIMER_OFFTYPE_FADEOUT 1
#define MGTIMER_OFFTYPE_FLASH 2

MGTIMER *MgTimerCreate(s32 type);
void MgTimerKill(MGTIMER *timer);
s32 MgTimerModeGet(MGTIMER *timer);
void MgTimerParamSet(MGTIMER *timer, s32 maxTime, s32 endTime, s32 recordTime);
s32 MgTimerValueGet(MGTIMER *timer);
void MgTimerPosSet(MGTIMER *timer, f32 posX, f32 posY);
void MgTimerPosGet(MGTIMER *timer, f32 *posX, f32 *posY);
void MgTimerModeOnSet(MGTIMER *timer, s32 offType);
void MgTimerModeOffSet(MGTIMER *timer);
BOOL MgTimerDoneCheck(MGTIMER *timer);
void MgTimerRecordSet(MGTIMER *timer, s32 recordTime);
void MgTimerColorSet(MGTIMER *timer, u8 r, u8 g, u8 b);
void MgTimerBackColorSet(MGTIMER *timer, u8 r, u8 g, u8 b);
void MgTimerDispOn(MGTIMER *timer);
void MgTimerDispOff(MGTIMER *timer);
void MgTimerRecordDispOn(MGTIMER *timer);
void MgTimerRecordDispOff(MGTIMER *timer);

#endif
