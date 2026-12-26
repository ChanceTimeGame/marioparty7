#ifndef _GAME_ESPRITE_H
#define _GAME_ESPRITE_H

/* Effect sprites (src/game/esprite.c). Names follow the MP4/MP6 decomps. */
#include "dolphin.h"
#include "game/data.h"
#include "game/sprite.h"

void espInit(void);
s16 espEntry(unsigned int dataNum, s16 prio, s16 bank);
void espKill(s16 id);
HUSPR_GROUPID espGrpIDGet(void);
void espDispOn(s16 id);
void espDispOff(s16 id);
void espAttrSet(s16 id, u16 attr);
void espAttrReset(s16 id, u16 attr);
void espPosSet(s16 id, f32 x, f32 y);
void espPosGet(s16 id, f32 *x, f32 *y);
void espScaleSet(s16 id, f32 x, f32 y);
void espZRotSet(s16 id, f32 zRot);
void espTPLvlSet(s16 id, f32 tpLvl);
void espColorSet(s16 id, u8 r, u8 g, u8 b);
void espSpeedSet(s16 id, f32 speed);
void espBankSet(s16 id, s16 bank);
void espDrawNoSet(s16 id, s16 drawNo);
void espPriSet(s16 id, s16 pri);

#endif
