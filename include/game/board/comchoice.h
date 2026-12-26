#ifndef _GAME_BOARD_COMCHOICE_H
#define _GAME_BOARD_COMCHOICE_H

#include "types.h"

void MBComChoiceLeftSet(void);
void MBComChoiceRightSet(void);
void MBComChoiceUpSet(void);
void MBComChoiceDownSet(void);
void MBComChoiceListDownSet(s32 num);
void MBComChoiceListRightSet(s32 num);
void MBComChoiceListSet(s32 rightNum, s32 downNum);

#endif
