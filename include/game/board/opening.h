#ifndef _GAME_BOARD_OPENING_H
#define _GAME_BOARD_OPENING_H

#include "humath.h"
#include "types.h"

void MBOpeningInit(void);
void MBOpeningEvent(void);
void MBOpeningEventExec(void);
void MBOpeningEventSingle(void);
void MBOpeningViewSet(HuVecF *rot, HuVecF *pos, float zoom);
void MBOpeningNearFarSet(float near, float far);
float MBOpeningZoomGet(void);
void MBOpeningRotGet(HuVecF *rot);
void MBOpeningPosGet(HuVecF *pos);
void MBOpeningHelpHookSet(void (*hook)(void));
void MBOpeningStarHookSet(void (*hook)(void));
s16 MBOpeningGuideMdlIdGet(void);
void MBOpeningGuidePosRestore(void);
void MBOpeningCameraPosRestore(void);

#endif
