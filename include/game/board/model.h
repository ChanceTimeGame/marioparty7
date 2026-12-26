#ifndef _GAME_BOARD_MODEL_H
#define _GAME_BOARD_MODEL_H

#include "dolphin.h"
#include "game/hu3d.h"
#include "humath.h"

#define MB_MODEL_MAX 512
#define MB_MODEL_NONE -1

typedef s16 MBMODELID;

typedef struct MBModel_s MBMODEL;

struct MBModel_s {
    /* 0x00 */ u8 dispF : 1;
    /* 0x00 */ u8 dispOldF : 1;
    /* 0x00 */ u8 fadeF : 1;
    /* 0x00 */ u8 motIdleF : 1;
    /* 0x00 */ u8 : 4;
    /* 0x02 */ u16 cameraBit;
    /* 0x04 */ u8 layer;
    /* 0x05 */ s8 charNo;
    /* 0x06 */ MBMODELID id;
    /* 0x08 */ HU3D_MODELID modelId;
    /* 0x0A */ s16 motNum;
    /* 0x0C */ s16 motMax;
    /* 0x10 */ HU3D_MOTIONID *motId;
    /* 0x14 */ s16 motNo;
    /* 0x18 */ int dataNum;
    /* 0x1C */ s16 linkNum;
    /* 0x20 */ MBMODEL *linkP;
    /* 0x24 */ void **motData;
    /* 0x28 */ int *motDataNum;
    /* 0x2C */ float motStart;
    /* 0x30 */ float motEnd;
    /* 0x34 */ HuVecF pos;
    /* 0x40 */ HuVecF rot;
    /* 0x4C */ HuVecF scale;
    /* 0x58 */ HuVecF offset;
    /* 0x64 */ float cullRadius;
    /* 0x68 */ float tpLvl;
    /* 0x6C */ s16 masuId;
    /* 0x6E */ u16 masuAttr;
    /* 0x70 */ s16 motIdle;
};

void MBModelInit(void);
void MBModelClose(void);
MBMODELID MBModelCreate(int dataNum, const int *motDataNum, BOOL linkF);
MBMODELID MBModelDvdFileCreate(int dataNum, const int *motDataNum, BOOL linkF);
MBMODELID MBModelCharCreate(int charNo, const int *motDataNum, int unused);
void MBModelKill(MBMODELID modelId);
MBMODEL *MBModelGet(MBMODELID modelId);
BOOL MBModelDispGet(MBMODELID modelId);
void MBModelDispSet(MBMODELID modelId, BOOL dispF);
void MBModelCameraSet(MBMODELID modelId, u16 cameraBit);
int MBModelLayerGet(MBMODELID modelId);
void MBModelLayerSet(MBMODELID modelId, u8 layer);
void MBModelLayerSetAll(u8 layer);
HU3D_MODELID MBModelIDGet(MBMODELID modelId);
void MBModelPosGet(MBMODELID modelId, HuVecF *pos);
void MBModelPosSetV(MBMODELID modelId, const HuVecF *pos);
void MBModelPosSet(MBMODELID modelId, float x, float y, float z);
void MBModelOffsetGet(MBMODELID modelId, HuVecF *offset);
void MBModelOffsetSetV(MBMODELID modelId, const HuVecF *offset);
void MBModelOffsetSet(MBMODELID modelId, float x, float y, float z);
void MBModelRotGet(MBMODELID modelId, HuVecF *rot);
void MBModelRotSetV(MBMODELID modelId, const HuVecF *rot);
void MBModelRotSet(MBMODELID modelId, float x, float y, float z);
float MBModelRotYGet(MBMODELID modelId);
void MBModelRotYSet(MBMODELID modelId, float rotY);
void MBModelScaleGet(MBMODELID modelId, HuVecF *scale);
void MBModelScaleSetV(MBMODELID modelId, const HuVecF *scale);
void MBModelScaleSet(MBMODELID modelId, float x, float y, float z);
void MBModelMtxGet(MBMODELID modelId, Mtx mtx);
void MBModelMtxSet(MBMODELID modelId, Mtx mtx);
u32 MBModelAttrGet(MBMODELID modelId);
void MBModelAttrSet(MBMODELID modelId, u32 attr);
void MBModelAttrReset(MBMODELID modelId, u32 attr);
void MBModelAmbSet(MBMODELID modelId, float r, float g, float b);
void MBModelAmbSetAll(float r, float g, float b);
u8 MBModelAlphaGet(MBMODELID modelId);
void MBModelAlphaSet(MBMODELID modelId, u8 alpha);
float MBModelTPLvlGet(MBMODELID modelId);
void MBModelTPLvlSet(MBMODELID modelId, float tpLvl);
void MBModelFadeSet(MBMODELID modelId, BOOL fadeF);
void MBModelZWriteOffSet(MBMODELID modelId, BOOL zWriteOffF);
void MBModelCullRadiusSet(MBMODELID modelId, float radius);
void MBModelHookSet(MBMODELID modelId, char *objName, MBMODELID hookModelId);
void MBModelHookReset(MBMODELID modelId);
void MBModelHookObjReset(MBMODELID modelId, char *objName);
int MBModelSePlay(MBMODELID modelId, s16 seId);
void MBModelShadowSet(MBMODELID modelId);
void MBModelShadowReset(MBMODELID modelId);
void MBModelShadowMapSet(MBMODELID modelId);
void MBModelShadowMapReset(MBMODELID modelId);
void MBModelMasuHookSet(MBMODELID modelId, s16 masuId);
void MBModelMasuHookAttrSet(MBMODELID modelId, u16 attr);
void MBModelMasuHookAttrReset(MBMODELID modelId, u16 attr);
void *MBModelDataRead(int dataNum);
int MBModelStub0(void);
void MBModelStub1(void);

void MBModelFadeCreate(MBMODELID modelId, HuVecF *pos);
void MBModelFadeKill(MBMODELID modelId);
void MBModelFadeTexColorSet(MBMODELID modelId, int r, int g, int b, float a);
void MBModelFadeTexRotSet(MBMODELID modelId, HuVecF *pos, HuVecF *rot);

void MBMotionVoiceOnSet(MBMODELID modelId, int motNo, BOOL voiceOnF);
int MBMotionGet(MBMODELID modelId);
void MBMotionSet(MBMODELID modelId, int motNo, u32 attr);
void MBMotionPlay(MBMODELID modelId, int motNo, u32 attr);
int MBMotionIDCurGet(MBMODELID modelId);
int MBMotionIDGet(MBMODELID modelId, int motNo);
void MBMotionShiftSet(MBMODELID modelId, int motNo, float start, float end, u32 attr);
void MBMotionShiftPlay(MBMODELID modelId, int motNo, float start, float end, u32 attr);
int MBMotionShiftIDGet(MBMODELID modelId);
void MBMotionIdleSet(MBMODELID modelId, int motNo);
void MBMotionNoCreate(MBMODELID modelId, int dataNum, int motNo);
void MBMotionNoDvdFileCreate(MBMODELID modelId, int dataNum, int motNo);
int MBMotionCreate(MBMODELID modelId, int dataNum);
int MBMotionDvdFileCreate(MBMODELID modelId, int dataNum);
void MBMotionKill(MBMODELID modelId, int motNo);
float MBMotionTimeGet(MBMODELID modelId);
void MBMotionTimeSet(MBMODELID modelId, float time);
float MBMotionMaxTimeGet(MBMODELID modelId);
float MBMotionSpeedGet(MBMODELID modelId);
void MBMotionSpeedSet(MBMODELID modelId, float speed);
BOOL MBMotionEndCheck(MBMODELID modelId);
void MBMotionStartEndSet(MBMODELID modelId, s16 start, s16 end);
void MBMotionLoopSet(MBMODELID modelId, BOOL loopF);
float MBMotionShapeTimeGet(MBMODELID modelId);
void MBMotionShapeSet(MBMODELID modelId, int motNo, u32 attr);
void MBMotionShapeTimeSet(MBMODELID modelId, float time);
float MBMotionShapeMaxTimeGet(MBMODELID modelId);
void MBMotionShapeSpeedSet(MBMODELID modelId, float speed);
float MBMotionShapeSpeedGet(MBMODELID modelId);
BOOL MBMotionShapeEndCheck(MBMODELID modelId);
void MBMotionShapeStartEndSet(MBMODELID modelId, s16 start, s16 end);
s16 MBMotionClusterSet(MBMODELID modelId, HU3D_MOTIONID motId);
s16 MBMotionClusterNoSet(MBMODELID modelId, HU3D_MOTIONID motId, s16 clusterNo);
s16 MBMotionClusterAttrGet(MBMODELID modelId, s16 clusterNo);
void MBMotionClusterAttrSet(MBMODELID modelId, s16 clusterNo, s32 attr);
void MBMotionClusterAttrReset(MBMODELID modelId, s16 clusterNo, s32 attr);
void MBMotionClusterReset(MBMODELID modelId, s16 clusterNo);
float MBMotionClusterSpeedGet(MBMODELID modelId, s16 clusterNo);
void MBMotionClusterSpeedSet(MBMODELID modelId, s16 clusterNo, float speed);
float MBMotionClusterTimeGet(MBMODELID modelId, s16 clusterNo);
void MBMotionClusterTimeSet(MBMODELID modelId, s16 clusterNo, float time);
float MBMotionClusterMaxTimeGet(MBMODELID modelId, s16 clusterNo);

#endif
