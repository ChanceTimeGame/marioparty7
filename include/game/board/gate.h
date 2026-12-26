#ifndef _GAME_BOARD_GATE_H
#define _GAME_BOARD_GATE_H

#include "dolphin.h"

void MBGateInit(void);
void MBGateClose(void);
void MBGateCreate(void);
void MBGateBattanCreate(int masuId);
void MBGateBattanKill(int no);
s16 MBGateMasuEvent(int playerNo, s16 masuId, s16 masuNext);
int MBGateBattanSearch(s16 masuId);
int MBGateBattanEvent(int playerNo, int masuId);

#endif
