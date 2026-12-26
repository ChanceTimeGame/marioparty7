#ifndef _GAME_BOARD_CAMERA_H
#define _GAME_BOARD_CAMERA_H

#include "game/hu3d.h"

#define MB_CAMERA_FOCUS_MAX 8

#define MB_CAMERA_CURVE_LINEAR 0
#define MB_CAMERA_CURVE_SIN 1
#define MB_CAMERA_CURVE_SIN2 2
#define MB_CAMERA_CURVE_COS 3
#define MB_CAMERA_CURVE_COS2 4

#define MB_CAMERA_FOCUS_POS 0
#define MB_CAMERA_FOCUS_MODEL 1
#define MB_CAMERA_FOCUS_MASU 2

typedef s16 MBMODELID;

typedef struct mbCamera_s MBCAMERA;

typedef void (*MBCAMERAPOSHOOK)(MBCAMERA *cameraP);

typedef struct mbCameraViewKey_s {
    /* 0x00 */ HuVecF rot;
    /* 0x0C */ HuVecF pos;
    /* 0x18 */ HuVecF ofs;
    /* 0x24 */ float zoom;
    /* 0x28 */ float fov;
} MBCAMERAVIEWKEY; /* size 0x2C */

typedef struct mbCameraFocus_s {
    /* 0x00 */ int type;
    /* 0x04 */ int targetId;
    /* 0x08 */ HuVecF pos;
} MBCAMERAFOCUS; /* size 0x14 */

struct mbCamera_s {
    union {
        struct {
            u8 dispOn : 1;
            u8 moveOn : 1;
            u8 quake : 1;
        };
        /* 0x00 */ u8 attr;
    };
    /* 0x02 */ u16 bit;
    /* 0x04 */ float fov;
    /* 0x08 */ float near;
    /* 0x0C */ float far;
    /* 0x10 */ float aspect;
    /* 0x14 */ float viewportX;
    /* 0x18 */ float viewportY;
    /* 0x1C */ float viewportW;
    /* 0x20 */ float viewportH;
    /* 0x24 */ float viewportNear;
    /* 0x28 */ float viewportFar;
    /* 0x2C */ HuVecF eye;
    /* 0x38 */ HuVecF up;
    /* 0x44 */ HuVecF center;
    /* 0x50 */ HuVecF offset;
    /* 0x5C */ HuVecF rot;
    /* 0x68 */ float zoom;
    /* 0x6C */ float speed;
    /* 0x70 */ int quakeTime;
    /* 0x74 */ float quakePower;
    /* 0x78 */ s16 curveType;
    /* 0x7A */ s16 time;
    /* 0x7C */ s16 maxTime;
    /* 0x80 */ MBCAMERAPOSHOOK posHook;
    /* 0x84 */ MBCAMERAVIEWKEY viewKey[2];
    /* 0xDC */ int focusNum;
    /* 0xE0 */ MBCAMERAFOCUS focus[MB_CAMERA_FOCUS_MAX];
}; /* size 0x180 */

typedef struct mbView_s {
    s16 rotX;
    s16 zoom;
    s16 fov;
} MBVIEW;

void MBCameraCreate(void);
void MBCameraZoomSet(float zoom);
float MBCameraZoomGet(void);
void MBCameraRotSetV(HuVecF *rot);
void MBCameraRotSet(float rotX, float rotY, float rotZ);
void MBCameraRotGet(HuVecF *rot);
void MBCameraPosTargetSetV(HuVecF *pos);
void MBCameraPosTargetSet(float x, float y, float z);
void MBCameraPosTargetGet(HuVecF *pos);
void MBCameraPosSetV(HuVecF *pos);
void MBCameraPosSet(float x, float y, float z);
void MBCameraPosGet(HuVecF *pos);
void MBCameraOffsetSetV(HuVecF *offset);
void MBCameraOffsetSet(float x, float y, float z);
void MBCameraOffsetGet(HuVecF *offset);
void MBCameraCurveTypeSet(int curveType);
s16 MBCameraCurveTypeGet(void);
void MBCameraDirGet(HuVecF *dir);
void MBCameraPosDirGet(HuVecF *pos, HuVecF *dir);
void MBCameraPosHookSet(MBCAMERAPOSHOOK hook);
void MBCameraBitSet(u16 bit);
void MBCameraFovSet(float fov);
void MBCameraScissorSet(int x, int y, int w, int h);
void MBCameraNearFarSet(float near, float far);
void MBCameraNearFarGet(float *near, float *far);
void MBCameraLookAtGet(Mtx lookAt);
void MBCameraLookAtInvGet(Mtx lookAtInv);
MBCAMERA *MBCameraGet(void);
int MBCameraPush(void);
void MBCameraIdPop(s16 idx, int maxTime);
void MBCameraPop(int maxTime);
BOOL MBCameraCullCheck(HuVecF *pos, float radius);
void MBCameraSkipSet(BOOL moveOn);
void MBCameraSpeedSet(float speed);
void MBCameraFocusReset(); /* no prototype: w06Dll W06EvTruck passes an ignored argument */
void MBCameraFocusPosSet(HuVecF *pos);
void MBCameraFocusPosAdd(HuVecF *pos);
void MBCameraFocusPlayerSet(int playerNo);
void MBCameraFocusPlayerAdd(int playerNo);
void MBCameraFocusModelSet(MBMODELID modelId);
void MBCameraFocusModelAdd(MBMODELID modelId);
void MBCameraFocusMasuSet(int masuId);
void MBCameraFocusMasuAdd(int masuId);
void MBCameraPosViewSet(HuVecF *pos, const HuVecF *rot, const HuVecF *offset, float zoom,
                        float fov, s16 maxTime);
void MBCameraPlayerViewSet(s16 playerNo, const HuVecF *rot, const HuVecF *offset, float zoom,
                           float fov, s16 maxTime);
void MBCameraModelViewSet(MBMODELID modelId, const HuVecF *rot, const HuVecF *offset, float zoom,
                          float fov, s16 maxTime);
void MBCameraMasuViewSet(s16 masuId, const HuVecF *rot, const HuVecF *offset, float zoom,
                         float fov, s16 maxTime);
BOOL MBCameraMotionCheck(void);
void MBCameraMotionWait(void);
void MBCameraMotionStop(void);
void MBCameraQuakeSet(int maxTime, float power);
void MBCameraQuakeReset(void);
void MBCameraViewSetTime(int playerNo, int viewNo, int maxTime);
void MBCameraViewSet(int playerNo, int viewNo);
void MBCameraViewWarp(int playerNo, int viewNo);
void MBCameraViewGet(int viewNo, MBVIEW *viewP);
int MBCameraViewNoGet(void);
float MBCameraViewZoomGet(int viewNo);
float MBCameraViewRotXGet(int viewNo);
HuVecF *MBCameraPlayerViewAngleGet(int viewNo);
HuVecF *MBCameraPlayerViewOfsGet(void);
void MBCameraMasuViewNextSet(s16 masuId, int viewNo);
void MBCameraMasuViewNextSnapSet(int masuId, int viewNo);
void MBCameraPlayerViewNextSet(int playerNo, int viewNo);
void MBCameraPlayerViewNextSnapSet(int playerNo, int viewNo);

#endif
