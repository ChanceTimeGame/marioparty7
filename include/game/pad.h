#ifndef _GAME_PAD_H
#define _GAME_PAD_H

#include "dolphin.h"

/* Public controller state, refreshed from the VI callback snapshot by HuPadRead. */
extern u16 HuPadBtn[4];
extern u16 HuPadBtnDown[4];
extern u16 HuPadBtnRep[4];
extern s8 HuPadStkX[4];
extern s8 HuPadStkY[4];
extern s8 HuPadSubStkX[4];
extern s8 HuPadSubStkY[4];
extern u8 HuPadTrigL[4];
extern u8 HuPadTrigR[4];
extern u8 HuPadDStk[4];
extern u8 HuPadDStkRep[4];
extern u8 HuPadDStkDown[4];
extern s8 HuPadErr[4];
extern u16 HuPadBtnFilter;
extern u32 VCounter;
extern float HuPadStkXf[4];
extern float HuPadStkYf[4];
extern float HuPadSubStkXf[4];
extern float HuPadSubStkYf[4];
extern float HuPadTrigLf[4];
extern float HuPadTrigRf[4];

void HuPadInit(void);
void HuPadRead(void);
u16 HuPadStkDirGet(s16 padIndex);
u16 HuPadSubStkDirGet(s16 padIndex);
void HuPadRumbleSet(s16 padIndex, s16 maxTime, s16 offTime, s16 onTime);
void HuPadRumbleStop(s16 padIndex);
void HuPadRumbleAllStop(void);
s16 HuPadStatGet(s16 padIndex);
u32 HuPadRumbleGet(void);

#endif
