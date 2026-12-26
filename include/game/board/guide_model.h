#ifndef _GAME_BOARD_GUIDE_MODEL_H
#define _GAME_BOARD_GUIDE_MODEL_H

#include "game/hu3d.h"

/* Board model wrapper around a Hu3D model; only the fields read so far are named. */
typedef struct MBModel_s {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ u16 cameraBit;
    /* 0x04 */ u8 layer;
} MBMODEL;

typedef s16 MBMODELID;

int MBModelCreate(int dataNum, const int *motFileTbl, BOOL animOffF);
void MBModelKill(int modelId);
MBMODEL *MBModelGet(int modelId);
void MBModelPosSetV(int modelId, HuVecF *pos);
void MBModelPosGet(int modelId, HuVecF *pos);
void MBModelRotSetV(int modelId, HuVecF *rot);
void MBModelScaleSet(int modelId, float x, float y, float z);
void MBModelScaleGet(int modelId, HuVecF *scale);
void MBModelMtxSet(int modelId, Mtx *mtx);
void MBModelMtxGet(int modelId, Mtx *mtx);
void MBModelCameraSet(int modelId, u16 cameraBit);
void MBModelLayerSet(int modelId, int layer);
void MBModelAttrSet(int modelId, u32 attr);
void MBModelDispSet(int modelId, BOOL dispF);
void MBModelFadeCreate(int modelId, HuVecF *pos);
void MBModelFadeKill(int modelId);
void MBModelFadeTexColorSet(int modelId, int r, int g, int b, float a);
void MBModelFadeTexRotSet(int modelId, HuVecF *pos, HuVecF *rot);

int MBMotionNoCreate(int modelId, int dataNum, int motNo);
int MBMotionShiftIDGet(int modelId);
BOOL MBMotionEndCheck(int modelId);
void MBMotionSet(int modelId, int motNo, u32 attr);
void MBMotionShiftSet(int modelId, int motNo, float start, float end, BOOL loopF);

#endif
