#ifndef _GAME_BOARD_TUTORIAL_H
#define _GAME_BOARD_TUTORIAL_H

#include "dolphin.h"
#include "game/object.h"

typedef void (*TUTORIALMAINFUNC)(void);

void MBTutorialInit(void);
void MBTutorialMainFuncSet(TUTORIALMAINFUNC func);
void MBTutorialCreate(void);
int MBTutorialCall(int scene);
void MBTutorialCallEnd(void);
void MBTutorialVSleep(void);
void MBTutorialCallWait(int scene);
void MBTutorialMultiCall(int scene, int callNum);
void MBTutorialCallResult(int scene, int result);
void MBTutorialMesCall(int scene, int message);
void MBTutorialMesMasuCall(int scene, int message, int masuId);
void MBTutorialTurnCall(int turn);
void MBTutorialGuideCall(int guideNo);
void MBTutorialCapsuleUseCall(int capsuleNo);
void MBTutorialResultSet(int result);
int MBTutorialSceneGet(void);
void MBTutorialModeSet(int mode);
int MBTutorialModeGet(void);
s16 MBTutorialViewSet(void);
void MBTutorialViewMasuSet(s16 masuId);
s16 MBTutorialSprCreate(unsigned int dataNum);
s16 MBTutorialSprDispOn(unsigned int dataNum);
void MBTutorialSprKill(s16 sprId);
void MBTutorialSprDispOff(s16 sprId);
void MBTutorialSprGrpSet(s16 grpId);
void MBTutorialSprGrpKill(s16 grpId);
s16 MBTutorialModelCreate(int dataNum, BOOL linkF);
void MBTutorialModelKill(int modelId);
OMOBJ *MBTutorialGuideCreate(s8 *motTbl, BOOL screenF);
void MBTutorialGuideClose(OMOBJ *obj);
OMOBJ *MBTutorialGuideGet(void);
BOOL MBTutorialExitReqGet(void);
void MBTutorialExitSet(void);
void MBTutorialExitOnSet(BOOL exitOnF);

BOOL MBTutorialWinWait(int winNo);
void MBTutorialWinClose(int winNo);
int MBTutorialWinCreate(int message);
void MBTutorialWinKeyWait(int winNo);
void MBTutorialWinMesExec(int message);
void MBTutorialWinMesMasuExec(int message, int masuId);
void MBTutorialMgCallInit(void);
void MBTutorialMgCallClose(void);
void MBTutorialMgCallExec(int type);

#endif
