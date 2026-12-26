#ifndef _GAME_MGSCORE_H
#define _GAME_MGSCORE_H

/* Minigame score display (game/mgscore.c). */
#include "dolphin.h"
#include "game/process.h"
#include "game/sprite.h"

#define MGSCORE_DIGIT_MAX 7

typedef struct MgScore_s {
    /* 0x00 */ int mode;
    /* 0x04 */ int prevMode;
    /* 0x08 */ float posX;
    /* 0x0C */ float posY;
    /* 0x10 */ float scaleX;
    /* 0x14 */ float scaleY;
    /* 0x18 */ float digitScaleX;
    /* 0x1C */ float digitScaleY;
    /* 0x20 */ float unitOfsX;
    /* 0x24 */ float unitOfsY;
    /* 0x28 */ float zRot;
    /* 0x2C */ float digitW;
    /* 0x30 */ float tpLvl;
    /* 0x34 */ u8 r;
    /* 0x35 */ u8 g;
    /* 0x36 */ u8 b;
    /* 0x38 */ float value;
    /* 0x3C */ int digitNum;
    /* 0x40 */ int decimals;
    /* 0x44 */ HUSPRID *sprId;
    /* 0x48 */ HUSPR_GROUPID grpId;
    /* 0x4A */ s16 prio;
    /* 0x4C */ BOOL dispF;
    /* 0x50 */ BOOL validF;
    /* 0x54 */ BOOL dispLeadZeroF;
    /* 0x58 */ ANIMDATA *digitAnim;
    /* 0x5C */ HUPROCESS *proc;
} MGSCORE;

MGSCORE *MgScoreCreate(int digitFile, int unitFile, BOOL dispLeadZeroF);
MGSCORE *MgScoreInit(int digitFile);
void MgScoreKill(MGSCORE *score);
int MgScoreModeGet(MGSCORE *score);
void MgScoreValueIntSet(MGSCORE *score, int value);
void MgScoreValueSet(MGSCORE *score, float value);
void MgScoreValueNowSet(MGSCORE *score, int value);
int MgScoreValueIntGet(MGSCORE *score);
float MgScoreValueGet(MGSCORE *score);
void MgScorePosSet(MGSCORE *score, float posX, float posY);
void MgScorePosGet(MGSCORE *score, float *posX, float *posY);
void MgScoreScaleSet(MGSCORE *score, float scaleX, float scaleY);
void MgScoreScaleGet(MGSCORE *score, float *scaleX, float *scaleY);
void MgScoreDigitScaleSet(MGSCORE *score, float scaleX, float scaleY);
void MgScoreZRotSet(MGSCORE *score, float zRot);
void MgScoreZRotGet(MGSCORE *score, float *zRot);
void MgScoreTPLvlSet(MGSCORE *score, float tpLvl);
void MgScoreTPLvlGet(MGSCORE *score, float *tpLvl);
void MgScoreColorSet(MGSCORE *score, u8 r, u8 g, u8 b);
void MgScoreDigitNumSet(MGSCORE *score, int digitNum);
void MgScoreDigitNumGet(MGSCORE *score, int *digitNum);
void MgScoreSpeedSet(MGSCORE *score, int decimals);
void MgScoreDigitWidthSet(MGSCORE *score, float digitW);
void MgScoreDigitWidthGet(MGSCORE *score, float *digitW);
void MgScoreDispOn(MGSCORE *score);
void MgScoreDispOff(MGSCORE *score);
void MgScorePriSet(MGSCORE *score, s16 prio);
void MgScoreUnitSet(MGSCORE *score, s16 bank);
void MgScoreModeDefaultSet(MGSCORE *score);

#endif
