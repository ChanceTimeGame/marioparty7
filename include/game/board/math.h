#ifndef _GAME_BOARD_MATH_H
#define _GAME_BOARD_MATH_H

#include "dolphin.h"
#include "humath.h"

void MBCosTabInit(void);
void MBCosTabClose(void);
float MBCosDeg(float deg);
float MBCosRad(float rad);
float MBSinDeg(float deg);
float MBSinRad(float rad);
void MBMtxRotAxisDeg(Mtx mtx, s8 axis, float angle);
void MBMtxRotAxisRad(Mtx mtx, s8 axis, float angle);
void MBMtxRotXDeg(Mtx mtx, float angle);
void MBMtxRotXRad(Mtx mtx, float angle);
void MBMtxRotYDeg(Mtx mtx, float angle);
void MBMtxRotYRad(Mtx mtx, float angle);
void MBMtxRotZDeg(Mtx mtx, float angle);
void MBMtxRotZRad(Mtx mtx, float angle);
void MBMtxScaleRotXDeg(Mtx mtx, HuVecF *scale, float angle);
void MBMtxScaleRotYDeg(Mtx mtx, float angle, HuVecF *scale);
void MBMtxScaleRotZDeg(Mtx mtx, float angle, HuVecF *scale);
void MBMtxRot(Mtx mtx, float x, float y, float z);
void MBMtxRotZYX(Mtx mtx, float x, float y, float z);
void MBMtxTransCat(Mtx mtx, float x, float y, float z);
u32 MBRandMod(u32 mod);
float MBVecDistXZ(HuVecF *positionA, HuVecF *positionB);
BOOL MBVecDistXZCheck(HuVecF *positionA, HuVecF *positionB, float maxDist);
float MBAngleWrap(float angle);
void MBAngleWrapV(HuVecF *rotation);
BOOL MBAngleAdd(float *rotation, float targetAngle, float speed);
BOOL MBAngleMoveTo(float *rotation, float targetAngle, float speed);
float MBAngleWrap2(float angle, float startAngle);
BOOL MBVecMagCheck(HuVecF *positionA, HuVecF *positionB, float radius);
void MBMtxLookAtCalc(Mtx dest, HuVecF *eye, HuVecF *up, HuVecF *target);
void MB3Dto2D(HuVecF *worldPos, HuVecF *screenPos);
void MB3DtoPosNorm(HuVecF *worldPos, s16 cameraMask, HuVecF *normPos);
void MB2Dto3D(HuVecF *screenPos, HuVecF *worldPos);
void MBPosNormto3D(HuVecF *normPos, s16 cameraMask, HuVecF *worldPos);
void MBPosNormto2D(HuVecF *normPos, HuVecF *screenPos);
float MBBezierCalc(float start, float control, float end, float t);
void MBBezierCalcV(HuVecF *start, HuVecF *control, HuVecF *end, HuVecF *dst, float t);
void MBBezierCalcVList(HuVecF *controlPoints, HuVecF *dst, float t);
float MBBezierCalcSlope(float start, float control, float end, float t);
void MBBezierCalcSlopeV(HuVecF *start, HuVecF *control, HuVecF *end, HuVecF *dst, float t);
float MBHermiteCalc(float start, float end, float startTangent, float endTangent, float t);
void MBHermiteCalcV(HuVecF *start, HuVecF *end, HuVecF *startTangent, HuVecF *endTangent,
    HuVecF *dst, float t);
float MBHermiteCalcSlope(float start, float end, float startTangent, float endTangent,
    float t);
float MBAngleLerp(float startAngle, float endAngle, float t);
float MBAngleEaseOut(float startAngle, float endAngle, float t);
float MBAngleEaseIn(float startAngle, float endAngle, float t);
void MBModelCullInit(s16 modelId);
void MBModelObjBBoxGet(HuVecF *vertex, HuVecF *max, HuVecF *min, s32 count);

#endif
