#ifndef _GAME_HU3D_H
#define _GAME_HU3D_H

/* 3D model, motion, camera, light and shadow API. */
#include "dolphin.h"
#include "humath.h"
#include "game/hsfformat.h"
#include "game/animdata.h"
#include "game/misc.h"
#include "game/sprite.h"

#define HU3D_MOTATTR_LOOP 0x40000001
#define HU3D_MOTATTR_PAUSE 0x40000002
#define HU3D_MOTATTR_REV 0x40000004
#define HU3D_MOTATTR_SHIFT_LOOP 0x40000008
#define HU3D_MOTATTR_SHIFT_PAUSE 0x40000010
#define HU3D_MOTATTR_SHIFT_REV 0x40000020
#define HU3D_MOTATTR_SHAPE_LOOP 0x40000040
#define HU3D_MOTATTR_SHAPE_PAUSE 0x40000080
#define HU3D_MOTATTR_SHAPE_REV 0x40000100
#define HU3D_MOTATTR_OVL_LOOP 0x40000200
#define HU3D_MOTATTR_OVL_PAUSE 0x40000400
#define HU3D_MOTATTR_OVL_REV 0x40000800
#define HU3D_MOTATTR_EXECSHIFT 0x40001000

#define HU3D_MAX_MODELS 512
#define HU3D_MAX_CAMERAS 16
#define HU3D_MAX_MOTIONS 384


//Max for model properties

//Max for layer properties

//Max for global buffers

//Motion attributes

//Cluster Attributes

//Model attributes

//Texture Animation Attributes

//Attribute Animation Attributes

//Texture Scroll Attributes

//Particle Attributes

//Particle Manager Attributes

//Camera attributes

//Reflection types

//Particle Blend Modes

//Special IDs

//HSF_CONSTDATA attribute values

//Typedefs for various IDs
typedef s16 HU3D_MODELID;
typedef s16 HU3D_MOTIONID;
typedef s16 HU3D_PROJID;
typedef s16 HU3D_LIGHTID;
typedef s16 HU3D_LLIGHTID;
typedef s16 HU3D_PARMANID;
typedef s16 HU3D_ANIMID;
typedef s16 HU3D_TEXSCRID;

//Forward declarations
typedef struct Hu3DModel_s HU3D_MODEL;
typedef struct Hu3DDrawObj_s HU3D_DRAW_OBJ;
typedef struct Hu3DParticle_s HU3D_PARTICLE;

//Function pointer declarations
typedef void (*HU3D_LAYER_HOOK)(s16 layerNo);
typedef void (*HU3D_MODEL_HOOK)(HU3D_MODEL *modelP, Mtx *mtx);
typedef void (*HU3D_TIMING_HOOK)(HU3D_MODELID modelId, HU3D_MOTIONID motId, BOOL lagF);
typedef void (*HU3D_MAT_HOOK)(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
typedef void (*HU3D_PARTICLE_HOOK)(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
typedef void (*HU3D_OBJ_HOOK)(HSF_OBJECT *obj, HSF_TRANSFORM *transform, Mtx *prev, Mtx *curr);

struct Hu3DDrawObj_s {
    /* 0x00 */ HU3D_MODEL *model;
    /* 0x04 */ HSF_OBJECT *object;
    /* 0x08 */ float z;
    /* 0x0C */ Mtx matrix;
    /* 0x3C */ HuVecF scale;
};

typedef struct Hu3DAttrAnim_s {
    u16 attr;
    HU3D_ANIMID animId;
    HU3D_TEXSCRID texScrId;
    HuVecF trans3D;
    HuVecF rot;
    HuVecF scale3D;
    HuVec2f scale;
    HuVec2f trans;
    HSF_BITMAP *bitMapPtr;
    u32 unk40;
} HU3D_ATTR_ANIM;

typedef struct HsfDrawData_s {
    s32 dlOfs;
    s32 dlSize;
    u16 polyCnt;
    u32 flags;
} HSF_DRAWDATA;

typedef struct HsfConstData_s {
    u32 attr;
    HU3D_MODELID hookMdlId;
    u8 shadowAlpha;
    HSF_DRAWDATA *drawData;
    void *dlBuf;
    Mtx matrix;
    ANIMDATA *hiliteMap;
    HU3D_OBJ_HOOK hook;
    u32 triCnt;
} HSF_CONSTDATA;

typedef struct Hu3DMotWork_s {
    float time;
    float speed;
    float start;
    float end;
} HU3D_MOTWORK;

struct Hu3DModel_s {
    u8 tick;
    u8 camInfoBit;
    u8 projBit;
    u8 hiliteIdx;
    s8 reflectType;
    u8 lightBit;
    s16 layerNo;
    HU3D_MOTIONID motId;
    HU3D_MOTIONID motIdOvl;
    HU3D_MOTIONID motIdShift;
    HU3D_MOTIONID motIdShape;
    HU3D_MOTIONID motIdCluster[4];
    s16 clusterAttr[4];
    HU3D_MOTIONID motIdSrc;
    u16 cameraBit;
    HU3D_MODELID linkMdlId;
    u16 lightNum;
    u16 lightId[8];
    HU3D_LIGHTID LLightId[8];
    u32 mallocNo;
    u32 mallocNoLink;
    u32 attr;
    u32 motAttr;
    float ambR;
    float ambB;
    float ambG;
    HU3D_MOTWORK motWork;
    HU3D_MOTWORK motOvlWork;
    HU3D_MOTWORK motShiftWork;
    HU3D_MOTWORK motShapeWork;
    float clusterTime[4];
    float clusterSpeed[4];
    union {
        HSF_DATA *hsf;
        HU3D_MODEL_HOOK hookFunc;
    };
    HSF_DATA *hsfLink;
    HuVecF pos;
    HuVecF rot;
    HuVecF scale;
    Mtx mtx;
    void *hookData;
    HU3D_TIMING_HOOK timingHook;
    HSF_OBJECT *timingHookObj;
    HU3D_MAT_HOOK matHook;
    u32 endCounter;
};

typedef struct Hu3DCamera_s {
    float fov;
    float near;
    float far;
    float aspect;
    float upRot;
    Vec pos;
    Vec up;
    Vec target;
    s16 scissorX;
    s16 scissorY;
    s16 scissorW;
    s16 scissorH;
    float viewportX;
    float viewportY;
    float viewportW;
    float viewportH;
    float viewportNear;
    float viewportFar;
} HU3D_CAMERA;

typedef struct Hu3DProjection_s {
    u8 alpha;
    ANIMDATA *anim;
    float fov;
    float near;
    float far;
    HuVecF camPos;
    HuVecF camTarget;
    HuVecF camUp;
    Mtx lookAtMtx;
    Mtx projMtx;
} HU3D_PROJECTION;

typedef struct Hu3DShadow_s {
    GXColor color;
    u16 size;
    void *buf;
    float fov;
    float near;
    float far;
    HuVecF camPos;
    HuVecF camTarget;
    HuVecF camUp;
    Mtx lookAtMtx;
    Mtx projMtx;
} HU3D_SHADOW;

typedef struct Hu3DLight_s {
    s16 type;
    s16 func;
    float cutoff;
    float brightness;
    u8 unkC[16];
    HuVecF pos;
    HuVecF dir;
    HuVecF offset;
    GXColor color;
} HU3D_LIGHT;

typedef struct Hu3DMotion_s {
    u16 attr;
    HU3D_MODELID modelId;
    HSF_DATA *hsf;
} HU3D_MOTION;

typedef struct Hu3DParticleData_s {
    s16 time;
    HU3D_PARMANID parManId;
    s16 attr;
    s16 cameraBit;
    HuVecF vel;
    HuVecF accel;
    union {
        struct {
            float speedDecay;
            float colorIdx;
            float scaleBase;
        };
        Vec effectDirection;
    };
    float scale;
    float scaleY;
    float zRot;
    HuVecF pos;
    GXColor color;
} HU3D_PARTICLE_DATA;

typedef struct Hu3DParticle_s {
    s16 dataCnt;
    s16 emitCnt;
    HuVecF pos;
    HuVecF spawnCenter;
    void *work;
    s16 animBank;
    s16 animNo;
    float animSpeed;
    float animTime;
    u8 blendMode;
    u8 attr;
    s16 unk_2E;
    s16 maxCnt;
    u32 count;
    u32 prevCounter;
    u32 prevCount;
    u32 dlSize;
    ANIMDATA *anim;
    HU3D_PARTICLE_DATA *data;
    HuVecF *vtxBuf;
    void *dlBuf;
    HU3D_PARTICLE_HOOK hook;
} HU3D_PARTICLE; 

typedef struct Hu3DParmanParam_s {
    s16 maxTime;
    char unk02[2];
    float accelRange;
    float scaleRange;
    float angleRange;
    Vec gravity;
    float speedBase;
    float speedDecay;
    float scaleBase;
    float scaleDecay;
    s16 colorNum;
    GXColor colorStart[4];
    GXColor colorEnd[4];
} HU3D_PARMAN_PARAM;

typedef struct Hu3DTexAnim_s {
    u16 attr;
    s16 bank;
    s16 anmNo;
    HU3D_MODELID modelId;
    float time;
    float speed;
    ANIMDATA *anim;
} HU3D_TEXANIM; // Size 0x14

typedef struct Hu3DTexScroll_s {
    u16 attr;
    HU3D_MODELID modelId;
    HuVecF pos;
    HuVecF scale;
    HuVecF posMove;
    HuVecF scaleMove;
    float rot;
    float rotMove;
    Mtx texMtx;
} HU3D_TEXSCROLL;

typedef struct Hu3DParMan_s {
    HU3D_MODELID modelId;
    s16 attr;
    s16 timeLimit;
    HU3D_PARMANID parManId;
    s16 color;
    Vec pos;
    Vec vec;
    Vec vacuum;
    float vacuumSpeed;
    float accel;
    s32 jitterNo;
    HU3D_PARMAN_PARAM *param;
} HU3D_PARMAN;

typedef struct Hu3DWaterWave_s {
    HuVecF pos;
    float radiusMax;
    float radius;
    float texMtx[2][3];
    s16 time;
} HU3D_WATERWAVE;

typedef struct Hu3DWater_s {
    s16 layerNo;
    u16 cameraBit;
    float texMtx[2][3];
    s16 glowMode;
    s16 fbWaterW;
    s16 fbWaterH;
    void *fbWater;
    ANIMDATA *animBump;
    ANIMDATA *animSurface;
    ANIMDATA *animSky;
    ANIMDATA *animWave;
    void *fbDisp;
    HuVecF texPos;
    HuVecF texScale;
    HuVecF posMin;
    HuVecF posMax;
    float padY;
    GXColor glowCol;
    GXColor hiliteCol;
    BOOL mipMapF;
    s16 unk7C;
    HU3D_WATERWAVE wave[32];
    float maxTime;
} HU3D_WATER;

void Hu3DDrawInit(void);

void Hu3DDrawPreInit(void);
void Hu3DDraw(HU3D_MODEL *model, Mtx matrix, HuVecF *scale);
void Hu3DDrawPost(void);
void MakeDisplayList(HU3D_MODELID modelId, u32 mallocno);
void mtxTransCat(Mtx dst, float x, float y, float z);
void mtxRotCat(Mtx dst, float x, float y, float z);
void mtxRot(Mtx dst, float x, float y, float z);
void mtxScaleCat(Mtx dst, float x, float y, float z);
s16 HmfInverseMtxF3X3(Mtx dst, Mtx src);
void SetDefLight(HuVecF *pos, HuVecF *dir, u8 colorR, u8 colorG, u8 colorB, u8 ambR, u8 ambG,
    u8 ambB, u8 matR, u8 matG, u8 matB);
void Hu3DModelObjPosGet(HU3D_MODELID modelId, char *objName, HuVecF *pos);
HSF_OBJECT *Hu3DObjDuplicate(HSF_DATA *hsf, u32 mallocNo);
HSF_ATTRIBUTE *Hu3DAttrDuplicate(HSF_DATA *hsf, u32 mallocNo);
HSF_MATERIAL *Hu3DMatDuplicate(HSF_DATA *hsf, u32 mallocNo);

void Hu3DInit(void);
void Hu3DPreProc(void);
void Hu3DExec(void);
void Hu3DAllKill(void);
void Hu3DBGColorSet(u8 r, u8 g, u8 b);
void Hu3DCameraLayerHookSet(s16 bit, s16 layerNo, HU3D_LAYER_HOOK hook);
void Hu3DLayerHookSet(s16 layerNo, HU3D_LAYER_HOOK hook);
void Hu3DCameraLayerHookReset(s16 bit, s16 layerNo);
void Hu3DLayerHookReset(s16 layerNo);

void Hu3DPauseSet(BOOL pauseF);
void Hu3DNoSyncSet(BOOL noSync);
HU3D_MODELID Hu3DModelCreate(void *data);
HU3D_MODELID Hu3DModelLink(HU3D_MODELID linkMdlId);
HU3D_MODELID Hu3DHookFuncCreate(HU3D_MODEL_HOOK hookFunc);
void Hu3DModelKill(HU3D_MODELID modelId);
void Hu3DModelAllKill(void);
void Hu3DModelPosSet(HU3D_MODELID modelId, float posX, float posY, float posZ);
void Hu3DModelPosSetV(HU3D_MODELID modelId, HuVecF *pos);
void Hu3DModelPosGet(HU3D_MODELID modelId, HuVecF *pos);
void Hu3DModelRotSet(HU3D_MODELID modelId, float rotX, float rotY, float rotZ);
void Hu3DModelRotSetV(HU3D_MODELID modelId, HuVecF *rot);
void Hu3DModelRotGet(HU3D_MODELID modelId, HuVecF *rot);

void Hu3DModelScaleSet(HU3D_MODELID modelId, float scaleX, float scaleY, float scaleZ);
void Hu3DModelScaleSetV(HU3D_MODELID modelId, HuVecF *scale);
void Hu3DModelScaleGet(HU3D_MODELID modelId, HuVecF *scale);

void Hu3DModelMtxSet(HU3D_MODELID modelId, Mtx *mtx);
void Hu3DModelMtxGet(HU3D_MODELID modelId, Mtx *mtx);

void Hu3DModelAttrSet(HU3D_MODELID modelId, u32 attr);
void Hu3DModelAttrReset(HU3D_MODELID modelId, u32 attr);
u32 Hu3DModelAttrGet(HU3D_MODELID modelId);
u32 Hu3DModelMotionAttrGet(HU3D_MODELID modelId);
void Hu3DModelClusterAttrSet(HU3D_MODELID modelId, s16 clusterNo, s32 clusterAttr);
void Hu3DModelClusterAttrReset(HU3D_MODELID modelId, s16 clusterNo, s32 clusterAttr);
void Hu3DModelCameraSet(HU3D_MODELID modelId, u16 cameraBit);
void Hu3DModelLayerSet(HU3D_MODELID modelId, s16 layerNo);
HSF_OBJECT *Hu3DModelObjPtrGet(HU3D_MODELID modelId, char *objName);
void Hu3DModelTPLvlSet(HU3D_MODELID modelId, float tpLvl);
void Hu3DModelHiliteMapSet(HU3D_MODELID modelId, ANIMDATA *anim);
void Hu3DModelShadowSet(HU3D_MODELID modelId);
void Hu3DModelShadowReset(HU3D_MODELID modelId);
void Hu3DModelShadowDispOn(HU3D_MODELID modelId);
void Hu3DModelShadowDispOff(HU3D_MODELID modelId);
void Hu3DModelShadowMapSet(HU3D_MODELID modelId);
void Hu3DModelShadowMapReset(HU3D_MODELID modelId);
void Hu3DModelShadowMapObjSet(HU3D_MODELID modelId, char *objName);
void Hu3DModelShadowMapObjReset(HU3D_MODELID modelId, char *objName);
void Hu3DModelShadowMapColorSet(HU3D_MODELID modelId, float tpLvl);
void Hu3DModelShadowMapObjColorSet(HU3D_MODELID modelId, char *objName, float tpLvl);
void Hu3DModelAmbSet(HU3D_MODELID modelId, float ambR, float ambG, float ambB);
void Hu3DModelHookSet(HU3D_MODELID modelId, char *objName, HU3D_MODELID hookMdlId);
void Hu3DModelHookReset(HU3D_MODELID modelId);
void Hu3DModelHookObjReset(HU3D_MODELID modelId, char *objName);
void Hu3DModelProjectionSet(HU3D_MODELID modelId, HU3D_PROJID projId);
void Hu3DModelProjectionReset(HU3D_MODELID modelId, HU3D_PROJID projId);
void Hu3DModelHiliteTypeSet(HU3D_MODELID modelId, s16 hiliteType);
void Hu3DModelReflectTypeSet(HU3D_MODELID modelId, s16 reflectType);
void Hu3DReflectModelSet(HU3D_MODELID modelId);
void Hu3DModelMatHookSet(HU3D_MODELID modelId, HU3D_MAT_HOOK matHook);
void Hu3DCameraCreate(int cameraBit);
void Hu3DCameraPerspectiveSet(int cameraBit, float fov, float near, float far, float aspect);
void Hu3DCameraViewportSet(int cameraBit, float vpX, float vpY, float vpW, float vpH,
    float vpNearZ, float vpFarZ);
void Hu3DCameraScissorSet(int cameraBit, unsigned int scissorX, unsigned int scissorY,
    unsigned int scissorW, unsigned int scissorH);
void Hu3DCameraPosSet(int cameraBit, float posX, float posY, float posZ, float upX, float upY,
    float upZ, float targetX, float targetY, float targetZ);
void Hu3DCameraPosSetV(int cameraBit, Vec *pos, Vec *up, Vec *target);
void Hu3DCameraPosGet(int cameraBit, Vec *pos, Vec *up, Vec *target);
void Hu3DCameraPerspectiveGet(int cameraBit, float *fov, float *near, float *far);
void Hu3DCameraKill(int cameraBit);
void Hu3DCameraAllKill(void);
void Hu3DCameraSet(s32 cameraNo, Mtx modelView);
BOOL Hu3DModelCameraInfoSet(HU3D_MODELID modelId, u16 cameraBit);
/* m779DLL (C++), m725DLL and m745DLL declare the motion id as int: callers extsh an s16 local at the call. */
#if defined(M779DLL_IMPL) || defined(M725DLL_IMPL) || defined(M745DLL_IMPL) || defined(M756DLL_IMPL) || defined(M726DLL_IMPL)
s16 Hu3DModelCameraCreate(s32 motId, u16 cameraBit);
#else
s16 Hu3DModelCameraCreate(HU3D_MOTIONID motId, u16 cameraBit);
#endif
void Hu3DCameraMotionOn(HU3D_MODELID modelId, u16 cameraBit);
void Hu3DCameraMotionStart(HU3D_MODELID modelId, u16 cameraBit);
void Hu3DCameraMotionOff(HU3D_MODELID modelId);
void Hu3DLighInit(void);
HU3D_LIGHTID Hu3DGLightCreate(float posX, float posY, float posZ, float dirX, float dirY,
    float dirZ, u8 colorR, u8 colorG, u8 colorB);
HU3D_LIGHTID Hu3DGLightCreateV(HuVecF *pos, HuVecF *dir, GXColor *color);
HU3D_LLIGHTID Hu3DLLightCreate(HU3D_MODELID modelId, float posX, float posY, float posZ,
    float dirX, float dirY, float dirZ, u8 colorR, u8 colorG, u8 colorB);
HU3D_LLIGHTID Hu3DLLightCreateV(HU3D_MODELID modelId, HuVecF *pos, HuVecF *dir, GXColor *color);
void Hu3DGLightSpotSet(HU3D_LIGHTID lightId, float cutoff, GXSpotFn spotFunc);
void Hu3DLLightSpotSet(HU3D_MODELID modelId, HU3D_LLIGHTID lightId, float cutoff,
    GXSpotFn spotFunc);
void Hu3DGLightInfinitytSet(HU3D_LIGHTID lightId);
void Hu3DLLightInfinitytSet(HU3D_MODELID modelId, HU3D_LLIGHTID lightId);
void Hu3DGLightPointSet(HU3D_LIGHTID lightId, float refDistance, float refBrightness,
    GXDistAttnFn distFunc);
void Hu3DLLightPointSet(HU3D_MODELID modelId, HU3D_LLIGHTID lightId, float refDistance,
    float refBrightness, GXDistAttnFn distFunc);
void Hu3DGLightKill(HU3D_LIGHTID lightId);
void Hu3DLLightKill(HU3D_MODELID modelId, HU3D_LLIGHTID lightId);
void Hu3DLightAllKill(void);
void Hu3DGLightColorSet(HU3D_LIGHTID lightId, u8 r, u8 g, u8 b, u8 a);
void Hu3DLLightColorSet(HU3D_MODELID modelId, HU3D_LLIGHTID lightId, u8 r, u8 g, u8 b, u8 a);
void Hu3DGLightPosSetV(HU3D_LIGHTID lightId, HuVecF *pos, HuVecF *dir);
void Hu3DLLightPosSetV(HU3D_MODELID modelId, HU3D_LLIGHTID lightId, HuVecF *pos, HuVecF *dir);
void Hu3DGLightPosSet(HU3D_LIGHTID lightId, float posX, float posY, float posZ, float dirX,
    float dirY, float dirZ);
void Hu3DLLightPosSet(HU3D_MODELID modelId, HU3D_LLIGHTID lightId, float posX, float posY,
    float posZ, float dirX, float dirY, float dirZ);
void Hu3DGLightPosAngleSet(HU3D_LIGHTID lightId, float posX, float posY, float posZ, float angleX,
    float angleY);
void Hu3DLLightPosAngleSet(HU3D_MODELID modelId, HU3D_LLIGHTID lightId, float posX, float posY,
    float posZ, float angleX, float angleY);
void Hu3DGLightPosAimSetV(HU3D_LIGHTID lightId, HuVecF *pos, HuVecF *aim);
void Hu3DLLightPosAimSetV(HU3D_MODELID modelId, HU3D_LLIGHTID lightId, HuVecF *pos, HuVecF *aim);
void Hu3DGLightPosAimSet(HU3D_LIGHTID lightId, float posX, float posY, float posZ, float aimX,
    float aimY, float aimZ);
void Hu3DLLightPosAimSet(HU3D_MODELID modelId, HU3D_LLIGHTID lightId, float posX, float posY,
    float posZ, float aimX, float aimY, float aimZ);
void Hu3DGLightStaticSet(HU3D_LIGHTID lightId, BOOL staticF);
void Hu3DLLightStaticSet(HU3D_MODELID modelId, HU3D_LLIGHTID lightId, BOOL staticF);
s16 Hu3DLLightParamGet(HU3D_LIGHTID LLightId, Vec *pos, Vec *dir, GXColor *color);
s16 Hu3DGLightParamGet(HU3D_LIGHTID gLightId, Vec *pos, Vec *dir, GXColor *color);
s32 Hu3DModelLightInfoSet(HU3D_MODELID modelId, s16 staticF);
HU3D_LIGHTID Hu3DModelLightIdGet(HU3D_MODELID modelId, char *objName);
u8 Hu3DModelLightBitSet(HU3D_MODELID modelId, HU3D_LIGHTID lightId);
u8 Hu3DModelLightBitReset(HU3D_MODELID modelId, HU3D_LIGHTID lightId);

s16 Hu3DLightSet(HU3D_MODEL *modelP, Mtx cameraMtx, Mtx cameraMtxXPose, float hilitePower);
void Hu3DReflectNoSet(s16 no);
void Hu3DFogSet(float start, float end, u8 r, u8 g, u8 b);
void Hu3DFogClear(void);
void Hu3DAmbColorSet(float r, float g, float b);
void Hu3DShineSet(BOOL shineF);
void Hu3DShadowMultiCreate(float fov, float near, float far, s16 cameraBit);
void Hu3DShadowCreate(float fov, float near, float far);
void Hu3DShadowMultiPosSet(HuVecF *camPos, const HuVecF *camUp, HuVecF *camTarget, s16 cameraBit);
void Hu3DShadowPosSet(HuVecF *camPos, HuVecF *camUp, HuVecF *camTarget);
void Hu3DShadowMultiTPLvlSet(float tpLvl, s16 cameraBit);
void Hu3DShadowTPLvlSet(float tpLvl);
void Hu3DShadowMultiSizeSet(u16 size, s16 cameraBit);
void Hu3DShadowSizeSet(u16 size);
void Hu3DShadowMultiColSet(u8 r, u8 g, u8 b, s16 cameraBit);
void Hu3DShadowColSet(u8 r, u8 g, u8 b);
HU3D_PROJID Hu3DProjectionCreate(ANIMDATA *anim, float fov, float near, float far);
void Hu3DProjectionKill(HU3D_PROJID projId);
void Hu3DProjectionPosSet(HU3D_PROJID projId, HuVecF *camPos, HuVecF *camUp, HuVecF *camTarget);
void Hu3DProjectionTPLvlSet(HU3D_PROJID projId, float tpLvl);
void Hu3DMipMapSet(void *animData, HU3D_MODELID modelId, char *bmpName);
void Hu3DFbCopyExec(s16 x, s16 y, s16 w, s16 h, GXTexFmt texFmt, s16 mipmapF, void *buf);
void Hu3DFbCopyLayerSet(s16 layerNo, s16 x, s16 y, s16 w, s16 h, GXTexFmt texFmt, s16 mipmapF,
    void *buf);
void Hu3DZClear(void);
void Hu3DZClearLayerSet(s16 layerNo);
void Hu3DModelDebug(void);

void Hu3DMotionInit(void);
HU3D_MOTIONID Hu3DMotionModelCreate(HU3D_MODELID modelId);
BOOL Hu3DMotionKill(HU3D_MOTIONID motId);
void Hu3DMotionAllKill(void);
void Hu3DMotionShapeSet(HU3D_MODELID modelId, HU3D_MOTIONID motId);

s16 Hu3DMotionClusterSet(HU3D_MODELID modelId, HU3D_MOTIONID motId);
void Hu3DMotionTimeSet(HU3D_MODELID modelId, float time);
float Hu3DMotionMaxTimeGet(HU3D_MODELID modelId);
float Hu3DMotionMotionMaxTimeGet(HU3D_MOTIONID motId);
void Hu3DMotionStartEndSet(HU3D_MODELID modelId, float start, float end);
void Hu3DMotionNoMotReset(HU3D_MODELID modelId, char *objName, u32 forceAttr);
void Hu3DMotionNext(HU3D_MODELID modelId);
void Hu3DMotionExec(HU3D_MODELID modelId, HU3D_MOTIONID motId, float time, BOOL copyXFormF);
void Hu3DCameraMotionExec(HU3D_MODELID modelId);
void Hu3DSubMotionExec(HU3D_MODELID modelId);
float GetCurve(HSF_TRACK *trackP, float time);
float GetConstant(s32 keyNum, HSF_CONSTANT_KEY *key, float time);
float GetLinear(s32 keyNum, HSF_LINEAR_KEY *key, float time);
float GetBezier(s32 keyNum, HSF_TRACK *trackP, float time);
HSF_BITMAP *GetBitMap(s32 keyNum, HSF_BITMAP_KEY *key, float time);
void Hu3DMotionCalc(HU3D_MODELID modelId);

void Hu3DAnimInit(void);
void Hu3DAnimModelKill(HU3D_MODELID modelId);
void Hu3DAnimAllKill(void);
void Hu3DAnimAttrSet(HU3D_ANIMID animId, u16 attr);
void Hu3DAnimAttrReset(HU3D_ANIMID animId, u16 attr);
void Hu3DAnimSpeedSet(HU3D_ANIMID animId, float speed);
void Hu3DAnimBankSet(HU3D_ANIMID animId, u16 bank);
void Hu3DAnmNoSet(HU3D_ANIMID animId, u16 anmNo);
void Hu3DAnimExec(void);
void Hu3DTexScrollPosSet(HU3D_TEXSCRID texScrId, float posX, float posY, float posZ);
void Hu3DTexScrollPosMoveSet(HU3D_TEXSCRID texScrId, float posX, float posY, float posZ);
void Hu3DTexScrollRotSet(HU3D_TEXSCRID texScrId, float rot);
void Hu3DTexScrollRotMoveSet(HU3D_TEXSCRID texScrId, float rot);
void Hu3DTexScrollPauseDisableSet(HU3D_TEXSCRID texScrId, BOOL pauseDiableF);
void Hu3DParManInit(void);
HU3D_PARMANID Hu3DParManLink(HU3D_PARMANID linkParManId, HU3D_PARMAN_PARAM *param);
void Hu3DParManAllKill(void);
HU3D_PARMAN *Hu3DParManPtrGet(HU3D_PARMANID parManId);
void Hu3DParManPosSet(HU3D_PARMANID parManId, float posX, float posY, float posZ);
void Hu3DParManVecSet(HU3D_PARMANID parManId, float x, float y, float z);
void Hu3DParManRotSet(HU3D_PARMANID parManId, float rotX, float rotY, float rotZ);
void Hu3DParManAttrSet(HU3D_PARMANID parManId, s32 attr);
void Hu3DParManAttrReset(HU3D_PARMANID parManId, s32 attr);
HU3D_MODELID Hu3DParManModelIDGet(HU3D_PARMANID parManId);
void Hu3DParManTimeLimitSet(HU3D_PARMANID parManId, s32 timeLimit);
void Hu3DParManVacumeSet(HU3D_PARMANID parManId, float x, float y, float z, float speed);
void Hu3DParManColorSet(HU3D_PARMANID parManId, s16 color);


void Hu3DModelDieKillAll(HU3D_MODELID modelId);


extern HU3D_LIGHT Hu3DLocalLight[48];
extern HU3D_LIGHT Hu3DGlobalLight[8];
extern Mtx Hu3DCameraMtxXPose;
extern Mtx Hu3DCameraMtx;
extern HSF_SCENE FogData;
extern HU3D_SHADOW Hu3DShadowBuf[16];
extern HU3D_PROJECTION Hu3DProjection[4];
extern ANIMDATA *hiliteAnim[4];
extern ANIMDATA *reflectAnim[5];
extern HU3D_CAMERA Hu3DCamera[16];
extern HU3D_MODEL *Hu3DData;

extern GXColor BGColor;
extern s16 reflectMapNo;
extern ANIMDATA *toonAnim;
extern s16 shadowNum;
extern s16 Hu3DShadowCamBit;
extern BOOL Hu3DShadowF;
extern BOOL shadowModelDrawF;
extern HU3D_SHADOW *Hu3DShadow;
extern s16 Hu3DProjectionNum;
extern s16 Hu3DCameraNo;
extern s16 Hu3DCameraBit;
extern u32 Hu3DMallocNo;
extern s16 Hu3DPauseF;
extern u16 Hu3DCameraExistF;
extern HU3D_MODELID Hu3DReflectModelId;
extern ANIMDATA *Hu3DReflectModelAnim;
extern float Hu3DAmbColR;
extern float Hu3DAmbColG;
extern float Hu3DAmbColB;
extern BOOL Hu3DShineF;

extern HU3D_MOTION Hu3DMotion[384];

extern HU3D_TEXANIM Hu3DTexAnimData[256];
extern HU3D_TEXSCROLL Hu3DTexScrData[16];


extern u32 totalPolyCnt, totalMatCnt, totalTexCnt, totalTexCacheCnt;
extern u32 totalPolyCnted, totalMatCnted, totalTexCnted, totalTexCacheCnted;
extern BOOL Hu3DBloomOnF;

/* Declarations used by the minigame RELs, not defined in hsfman.c. */
void Hu3DBloomCreate(BOOL alphaF);
void Hu3DBloomSet(BOOL onF);
void Hu3DBloomPowerSet(float power);
void Hu3DBloomFadeSet(BOOL fadeF);
void Hu3DCameraReflectCreate(s16 cameraBit, float a, float b, float c, float d);
void Hu3DCameraReflectKill(s16 cameraBit);
extern BOOL Hu3DCameraReflectF;

#define HUSPR_DRAWNO_FRONT 0
#define HUSPR_DRAWNO_BACK 127

void HuSprExec(s16 drawNo);
void HuSprBegin(void);
void HuSprFinish(void);
void HuSprDispInit(void);
void HuSprAnimKill(ANIMDATA *anim);
ANIMDATA *HuSprAnimMake(s16 sizeX, s16 sizeY, s16 dataFmt);

s16 Hu3DJointMotion(s16 model, void *data);
void Hu3DMotionSet(s16 model, s16 motion);
void Hu3DMotionShiftSet(s16 model, s16 motion, f32 start, f32 end, u32 attr);
void Hu3DMotionSpeedSet(s16 model, f32 speed);
f32 Hu3DMotionTimeGet(s16 model);
s16 Hu3DMotionIDGet(s16 model);
s16 Hu3DMotionShiftIDGet(s16 model);
BOOL Hu3DMotionEndCheck(HU3D_MODELID modelId);
#ifndef HU3D_3DTO2D_UNDECLARED /* board/capmain.c calls it undeclared (implicit int return) */
void Hu3D3Dto2D(Vec *pos, s16 camera, Vec *out);
#endif
s16 Hu3DMotionCreate(void *data);
HU3D_PARMANID Hu3DParManCreate(ANIMDATA *anim, s16 maxCnt, HU3D_PARMAN_PARAM *param);
void Hu3DParticleBlendModeSet(s16 model, u8 blendMode);
void Hu3DParticleAnimModeSet(s16 model, s16 animBank);
typedef HU3D_PARMAN_PARAM HU3DPARMANPARAM;


typedef HU3D_MODEL HU3DMODEL;
extern u32 minimumVcount;
extern float minimumVcountf;

/* Declarations merged from the per-unit branches. */
ANIMDATA *Hu3DAnimAnimSet(HU3D_ANIMID animId, ANIMDATA *newAnim);
BOOL Hu3DMotionOverlayEndCheck(HU3D_MODELID modelId);
BOOL ObjCullCheck(HSF_DATA *hsf, HSF_OBJECT *object, Mtx modelMatrix);
HSF_CONSTDATA *ObjConstantMake(HSF_OBJECT *obj, u32 mallocNo);
HU3D_ANIMID Hu3DAnimCreate(void *animData, HU3D_MODELID modelId, char *bmpName);
HU3D_ANIMID Hu3DAnimLink(HU3D_ANIMID linkAnimId, HU3D_MODELID modelId, char *bmpName);
HU3D_MODELID Hu3DModelDieCreate(void *data);
HU3D_MODELID Hu3DModelLinkDieCreate(HU3D_MODELID linkMdlId);
/* m709DLL, m753DLL, m752DLL, m784DLL, m726DLL and m749DLL (C++) declare the particle id as int: no extsh on the result. */
#if defined(M701DLL_IMPL) || defined(M709DLL_IMPL) || defined(M752DLL_IMPL) || defined(M784DLL_IMPL) || defined(M753DLL_IMPL) || defined(M749DLL_IMPL) || defined(M726DLL_IMPL)
s32 Hu3DParticleCreate(ANIMDATA *anim, s16 maxCnt);
#else
HU3D_MODELID Hu3DParticleCreate(ANIMDATA *anim, s16 maxCnt);
#endif
HU3D_MOTIONID Hu3DMotionShapeIDGet(HU3D_MODELID modelId);
HU3D_TEXSCRID Hu3DTexScrollCreate(HU3D_MODELID modelId, char *bmpName);
extern HU3D_WATER Hu3DWaterData;
extern HuVecF PGMaxPos;
extern HuVecF PGMinPos;
extern s16 MTXIdx;
extern s16 modelMeshNum;
extern s16 modelObjNum;
extern s32 tevStageNum;
extern s32 texGenNum;
extern u32 totalMatCnt;
extern u32 totalMatCnted;
extern u32 totalTexCnt;
extern u32 totalTexCnted;
float *GetObjTRXPtr(HSF_OBJECT *objPtr, u16 channel);
float Hu3DMotionClusterMaxTimeGet(HU3D_MODELID modelId, s16 clusterNo);
float Hu3DMotionOverlayMaxTimeGet(HU3D_MODELID modelId);
float Hu3DMotionOverlayTimeGet(HU3D_MODELID modelId);
float Hu3DMotionShapeMaxTimeGet(HU3D_MODELID modelId);
float Hu3DMotionShapeTimeGet(HU3D_MODELID modelId);
float Hu3DMotionShiftMaxTimeGet(HU3D_MODELID modelId);
float Hu3DMotionShiftTimeGet(HU3D_MODELID modelId);
s16 Hu3DMotionClusterNoSet(HU3D_MODELID modelId, HU3D_MOTIONID motId, s16 clusterNo);
s32 Hu3DAnimSet(HU3D_MODEL *model, HSF_ATTRIBUTE *attribute, s16 textureSlot);
void Hu3DAnimKill(HU3D_ANIMID animId);
void Hu3DMatLightSet(HU3D_MODEL *model, u32 channelFlags, float highlightPower);
void Hu3DModelImmDraw(HU3D_MODELID modelId, Mtx mtx);
void Hu3DModelImmDrawEnd(void);
void Hu3DModelImmDrawInit(void);
void Hu3DModelObjDraw(HU3D_MODELID modelId, char *objName, Mtx mtx);
void Hu3DModelObjDrawInit(void);
void Hu3DModelObjMtxGet(HU3D_MODELID modelId, char *objName, Mtx mtx);
void Hu3DModelObjPtrDraw(HU3D_MODELID modelId, HSF_OBJECT *objPtr, Mtx mtx);
void Hu3DMotionAttrReset(HU3D_MOTIONID motId, u16 attr);
void Hu3DMotionAttrSet(HU3D_MOTIONID motId, u16 attr);
void Hu3DMotionClusterReset(HU3D_MODELID modelId, s16 clusterNo);
void Hu3DMotionClusterSpeedSet(HU3D_MODELID modelId, s16 clusterNo, float speed);
void Hu3DMotionClusterTimeSet(HU3D_MODELID modelId, s16 clusterNo, float time);
void Hu3DMotionForceSet(HU3D_MODELID modelId, char *objName, u32 forceAttr, float value);
void Hu3DMotionNoMotSet(HU3D_MODELID modelId, char *objName, u32 forceAttr);
void Hu3DMotionOverlayReset(HU3D_MODELID modelId);
void Hu3DMotionOverlaySet(HU3D_MODELID modelId, HU3D_MOTIONID motId);
void Hu3DMotionOverlaySpeedSet(HU3D_MODELID modelId, float speed);
void Hu3DMotionOverlayTimeSet(HU3D_MODELID modelId, float time);
void Hu3DMotionShapeReset(HU3D_MODELID modelId);
void Hu3DMotionShapeSpeedSet(HU3D_MODELID modelId, float speed);
void Hu3DMotionShapeStartEndSet(HU3D_MODELID modelId, float start, float end);
void Hu3DMotionShapeTimeSet(HU3D_MODELID modelId, float time);
void Hu3DMotionShiftSpeedSet(HU3D_MODELID modelId, float speed);
void Hu3DMotionShiftStartEndSet(HU3D_MODELID modelId, float start, float end);
void Hu3DMotionShiftTimeSet(HU3D_MODELID modelId, float time);
void Hu3DMotionTimingHookReset(HU3D_MODELID modelId);
void Hu3DMotionTimingHookSet(HU3D_MODELID modelId, HU3D_TIMING_HOOK timingHook);
void Hu3DObjHiliteMapSet(HU3D_MODELID modelId, char *objName, HU3D_OBJ_HOOK hook);
void Hu3DParManKill(HU3D_PARMANID parManId);
void Hu3DParManLayerSet(HU3D_PARMANID parManId, s16 layer);
/* m740dll (the only REL that calls this) matches only when the call has no prototype in scope. */
#ifndef M740DLL_IMPL
void Hu3DParticleAttrReset(HU3D_MODELID modelId, u8 attr);
#endif
void Hu3DParticleAttrSet(HU3D_MODELID modelId, u8 attr);
void Hu3DParticleCntSet(HU3D_MODELID modelId, s16 count);
void Hu3DParticleColSet(HU3D_MODELID modelId, u8 r, u8 g, u8 b);
void Hu3DParticleHookSet(HU3D_MODELID modelId, HU3D_PARTICLE_HOOK hook);
void Hu3DParticleScaleSet(HU3D_MODELID modelId, float scale);
void Hu3DParticleTPLvlSet(HU3D_MODELID modelId, float tpLvl);
void Hu3DParticleZRotSet(HU3D_MODELID modelId, float zRot);
void Hu3DSubMotionReset(HU3D_MODELID modelId);
void Hu3DSubMotionSet(HU3D_MODELID modelId, HU3D_MOTIONID motId, float blendWeight);
void Hu3DSubMotionTimeSet(HU3D_MODELID modelId, float blendWeight);
void Hu3DTevStageNoTexSet(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *matP);
void Hu3DTevStageTexSet(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *matP);
void Hu3DTexLoad(void *buf, s16 w, s16 h, u32 format, GXTexWrapMode wrapS, GXTexWrapMode wrapT, BOOL filterF, GXTexMapID texMapId);
void Hu3DTexScrollAllKill(void);
void Hu3DTexScrollKill(HU3D_TEXSCRID texScrId);
void Hu3DWaterCameraSet(u16 cameraBit);
void Hu3DWaterCreate(s16 layerNo, void *animBump, void *animSurface, void *animSky, BOOL mipMapF, HuVecF *posMin, HuVecF *posMax);
void Hu3DWaterGlowSet(s16 glowMode, GXColor *glowCol);
void Hu3DWaterHiliteSet(float level);
void Hu3DWaterHiliteTPLvlSet(float tpLvl);
void Hu3DWaterIndTexMtxSet(float texMtx[2][3]);
void Hu3DWaterPadYSet(float padY);
void Hu3DWaterTexPosSet(float posX, float posY, float posZ);
void Hu3DWaterTexScaleSet(float scaleX, float scaleY, float scaleZ);
void Hu3DWaterWaveCreate(HuVecF *pos, float radius, float radiusMax);
void JointModel_Motion(HU3D_MODELID modelId, HU3D_MOTIONID motId);
void SetObjAttrMotion(HU3D_MODELID modelId, HSF_TRACK *trackP, float value);
void SetObjCameraMotion(HU3D_MODELID modelId, HSF_TRACK *trackP, float value);
void SetObjLightMotion(HU3D_MODELID modelId, HSF_TRACK *trackP, float value);
void SetObjMatMotion(HU3D_MODELID modelId, HSF_TRACK *trackP, float value);

#endif
