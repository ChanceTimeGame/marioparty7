#ifndef _GAME_BOARD_STATUS_H
#define _GAME_BOARD_STATUS_H

#include "game/sprite.h"
#include "game/animdata.h"

#define STATUS_COLOR_GRAY 0
#define STATUS_COLOR_BLUE 1
#define STATUS_COLOR_RED 2
#define STATUS_COLOR_GREEN 3
#define STATUS_COLOR_PURPLE 4
#define STATUS_COLOR_MAX 5

#define STATUS_MOVE_LINEAR 0
#define STATUS_MOVE_SIN 1
#define STATUS_MOVE_REVCOS 2

#define STATUS_LAYOUT_TOP 0
#define STATUS_LAYOUT_BOTTOM 1

void MBStatusInit(void);
void MBStatusClose(void);
void MBStatusReset(void);
void MBStatusMoveTo(int playerNo, HuVecF *posBegin, HuVecF *posEnd);
void MBStatusMoveSet(int playerNo, HuVecF *posBegin, HuVecF *posEnd, int type, int time);
void MBStatusNoMoveSet(int statusNo, HuVecF *posBegin, HuVecF *posEnd, int type, int time);
void MBStatusPosOnGet(int statusNo, HuVec2f *pos);
void MBStatusPosOffGet(int statusNo, HuVec2f *pos);
BOOL MBStatusMoveCheck(int playerNo);
BOOL MBStatusOffCheckAll(void);
void MBStatusDispSet(int playerNo, BOOL dispF);
void MBStatusDispFocusSet(int playerNo, BOOL dispF);
void MBStatusDispBackup(void);
void MBStatusDispRestoreForce(void);
void MBStatusDispRestore(void);
BOOL MBStatusDispGet(int playerNo);
int MBStatusNoGet(int playerNo);
void MBStatusDispSetAll(BOOL dispF);
void MBStatusDispForceSet(int playerNo, BOOL dispF);
void MBStatusDispForceSetAll(BOOL dispF);
void MBStatusCapsuleDispSet(int statusNo, BOOL dispF);
void MBStatusLayoutSet(int statusNo, int layoutNo);
void MBStatusCapsuleFocusSet(int statusNo, int index);
void MBStatusPosGet(int playerNo, HuVecF *pos);
void MBStatusNoPosGet(int statusNo, HuVecF *pos);
void MBStatusIconSet(void);
void MBSprCreate(int dataNum, int prio, ANIMDATA **animP, HUSPRID *sprIdP);
void MBSprNumSet(HUSPR_GROUPID gid, s16 memberNo, int num);
void MBStatusRainbowSet(int statusNo, float progress, int colorEnd);
void MBStatusColorSet(int playerNo, int color);
int MBStatusColorGet(int playerNo);
void MBStatusColorAllSet(int color);
int MBStatusFileGet(int playerNo, int no);
ANIMDATA *MBStatusAnimGet(int playerNo, int no);
s16 MBStatusBankGet(int playerNo, int no);
s16 MBStatusSprPriGet(int playerNo, int no);
void MBStatusSprPosGet(int playerNo, int no, HuVec2f *pos);
void MBStatusCharSwap(int playerNoA, int playerNoB);

#endif
