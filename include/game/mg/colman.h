#ifndef _MG_COLMAN_H
#define _MG_COLMAN_H

#include <dolphin.h>
#include "game/hu3d.h"

typedef struct ColNarrowParam_s {
    int paramA;
    int paramB;
    int type;
    HuVecF point;
    HuVecF normPos;
    int colResult;
} COL_NARROW_PARAM;

typedef struct ColBody_s COLBODY;

typedef int (*COL_NARROW_HOOK)(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
typedef void (*COL_CORRECT_HOOK)(COLBODY *body, void *user);

typedef struct ColAttrParam_s {
    int type;
    float speed;
    float yDeviate;
    float maxDot;
    u32 attr;
} COL_ATTRPARAM;

typedef struct ColBodyParam_s {
    float height;
    float radius;
    float bounce;
    int paramA;
    int paramB;
    int type;
    u32 mask;
    COL_NARROW_HOOK narrowHook;
    COL_NARROW_HOOK narrowHook2;
    COL_CORRECT_HOOK colCorrectHook;
    void *user;
    u32 attr;
} COLBODY_PARAM;

typedef struct ColBodyPoint_s {
    HuVecF colOfs;
    HuVecF normal;
    u32 polyAttr;
    u16 meshNo;
    HSF_OBJECT *obj;
    s16 faceNo;
} COLBODY_POINT;

struct ColBody_s {
    COLBODY_PARAM param;
    u32 groundAttr;
    u32 hitAttr;
    HuVecF pos[2];
    s16 colPointNum;
    COLBODY_POINT colPoint[9];
    HuVecF oldPos;
    HuVecF moveDir;
    u32 paramAttr;
    float colT;
    float oldColT;
    s32 colBit[(256+31)/32];
};

COLBODY *ColMapActorGet(int no);
void ColMapClear(void);
void ColMapInit(HU3D_MODELID *mdlId, s16 mdlNum, int actorMax);
void ColMapMaskSet(int mdlNo, u32 mask);
u32 ColMapMaskGet(int mdlNo);
BOOL ColMapAltColReset(void);
BOOL ColMapAltColSet(void);
void ColMapKill(void);
BOOL ColMapInitCheck(void);
void fn_800821B0(void);
void ColMapAttrParamSet(COL_ATTRPARAM *param, u32 polyAttr);
void ColMapAttrParamGet(COL_ATTRPARAM *param, u32 polyAttr);
void ColMapActorPosSet(HuVecF *pos, int no);
void ColMapActorPosGet(HuVecF *pos, int no);
void ColMapActorParamSet(COLBODY_PARAM *param, int no);
COLBODY *ColMapActorGetSafe(int no);
BOOL ColMapPolyGet(HuVecF *pos1, HuVecF *pos2, u32 mask, HuVecF *outPos, u32 *outCode,
    int *outMdlNo, HSF_OBJECT **outObj, int *outTriNo);
void ColMapActorExec(void);

#endif
