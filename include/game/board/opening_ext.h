#ifndef _GAME_BOARD_OPENING_EXT_H
#define _GAME_BOARD_OPENING_EXT_H

/* Prototypes for board units that have no header yet. */
#include "dolphin.h"
#include "game/process.h"
#include "humath.h"

#include "game/board/model.h"

extern HUPROCESS *MBMainProc;
extern s32 MBPlayerNum;
extern s32 MBPlayerTurnNum;

void MBCameraNearFarSet(float near, float far);
void MBCameraZoomSet(float zoom);
float MBCameraZoomGet(void);
void MBCameraRotSetV(HuVecF *rot);
void MBCameraRotSet(float x, float y, float z);
void MBCameraRotGet(HuVecF *rot);
void MBCameraPosTargetSetV(HuVecF *pos);
void MBCameraPosTargetGet(HuVecF *pos);
void MBCameraPosViewSet(HuVecF *pos, HuVecF *rot, HuVecF *ofs, float zoom, float fov, s32 time);
void MBCameraMotionWait(void);
int MBCameraPush(void);
void MBCameraPop(BOOL waitF);

MBMODELID MBPlayerModelGet(int playerNo);
BOOL MBPlayerMoveFlagTeamCheck(int playerNo);
void MBPlayerCommonMotionCreate(int playerNo, int motNo);
void MBPlayerCommonMotionKill(int playerNo, int motNo);
int MBPlayerGrpPlayerGet(int grpNo);
int MBPlayerGrpPlayerGetOther(int grpNo);
s16 MBPlayerOtherGet(int playerNo);
void MBPlayerPosGet(int playerNo, HuVecF *pos);
void MBPlayerPosSetV(int playerNo, HuVecF *pos);
float MBPlayerRotYGet(int playerNo);
void MBPlayerRotYSet(int playerNo, float rotY);
void MBPlayerDispSet(int playerNo, BOOL dispF);
void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
BOOL MBPlayerMotionEndCheck(int playerNo);
BOOL MBPlayerMotionEndCheckAll(void);
void MBPlayerMotIdleSet(int playerNo);
void MBPlayerRotateStart(int playerNo, s16 endAngle, s16 maxTime);
BOOL MBPlayerRotateCheckAll(void);
void MBPlayerPosFixSnapSetAll(BOOL snapF);
void MBTeamSwap(int playerNoA, int playerNoB);
u32 MBPlayerNameMesGet(int playerNo);
u32 MBPlayerTagNameMesGet(int tagNo);
void *MBPlayerWorkGet(int playerNo);

void MBModelRotYSet(MBMODELID id, float rotY);
void MBMotionIdleSet(MBMODELID id, int motNo);
void MBMotionShiftPlay(MBMODELID id, int motNo, float start, float end, u32 attr);

s16 MBMasuMoveFlagFindPath(s16 masuId, u16 flag);
void MBMasuPosGet(s16 masuId, HuVecF *pos);

void *MBGuideCreateFlag(HuVecF *pos, void *motTbl, BOOL screenF, BOOL altMtxF, BOOL layerF);
s16 MBGuideModelGet(void *guide);
void MBGuideKill(void *guide);

int MBWinCreate(int type, u32 mess, int speakerNo);
int MBWinCreateChoice(int type, u32 mess, int speakerNo, int choiceNo);
int MBWinCreateHelp(u32 mess);
void MBWinPosSet(s16 winId, s16 x, s16 y);
void MBWinPlayerDisable(s16 winId, int playerNo);
void MBWinWait(s16 winId);
int MBWinChoiceGet(s16 winId);
void MBWinInsertMesSet(s16 winId, u32 mess, int no);
void MBWinKill(s16 winId);

int MBSaiExec(int playerNo, const void *data, int unk, int num, int unk2);
void MBSaiPadBtnHookSet(int playerNo, u16 (*hook)(int playerNo));
BOOL MBSaiKillCheck(int playerNo);
void MBSaiNumShrinkSet(int num);
void MBCoinAddAllExec(int unk0, int *change, int *changeAlt, int unk3, int unk4, int unk5,
                      int unk6, int unk7);

void MBStatusReset(void);
void MBStatusDispSet(int playerNo, BOOL dispF);
void MBStatusDispForceSetAll(BOOL dispF);
void MBStarObjModelDispSetAll(BOOL dispF);
void MBStarMapViewEvent(void);
BOOL MBTelopCheck(void);
void MBTelopCreate(int unk, int telopNo, BOOL unk2);
double atan2(double y, double x);
/* Units that call sprintf with varargs (crclr cr1eq at the call) define OPENING_EXT_SPRINTF_VA first. */
#ifdef OPENING_EXT_SPRINTF_VA
int sprintf(char *buf, const char *fmt, ...);
#else
int sprintf(char *buf, const char *fmt, int arg);
#endif
void MBCapsuleLaunchFadeSet(BOOL fadeF);
int MBCapsuleMdlCreate(int capsuleNo, int unk);
void MBCapsuleMdlKill(int id);
int MBCapsulePlace(int unk, int unk2);
void MBCapsuleLandCreate2(int playerNo, int masuId, int capsuleNo, int cameraF, BOOL fadeF,
                          HuVecF *fromPos);

void MBWipeFadeIn(void);
void MBWipeFadeOut(void);
void MBWipeDissolveFadeIn(void);
void MBWipeDissolveFadeOut(void);
void MBWipeSpecialFadeInCreate(int type, int time);
void MBWipeSpecialFadeOutCreate(int type, int time);

void MBMusPlay(int chan, int id, s8 vol, u16 fadeSpeed);
int MBMusJinglePlay(int id);
void MBMusJingleWait(int id);
void MBMusPauseFadeOut(int chan, BOOL pauseF, int speed);
void MBMusFadeOutSpeed(int chan, int speed);
void MBMusBoardPlay(void);
int MBAudFXPlay(int seId);
u32 MBRandMod(u32 max);
float MBSinDeg(float deg);
float MBCosDeg(float deg);

#endif
