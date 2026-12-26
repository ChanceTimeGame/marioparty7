#ifndef _GAME_SPRITE_H
#define _GAME_SPRITE_H

#include "dolphin.h"
#include "humath.h"
#include "game/animdata.h"

#define HUSPR_NONE -1
#define HUSPR_ATTR_NOANIM 0x1
#define HUSPR_ATTR_LOOP 0x2
#define HUSPR_ATTR_DISPOFF 0x4
#define HUSPR_ATTR_LINEAR 0x8
#define HUSPR_ATTR_FUNC 0x10
#define HUSPR_ATTR_NOPAUSE 0x20
#define HUSPR_ATTR_REVERSE 0x40
#define HUSPR_ATTR_ADDCOL 0x80
#define HUSPR_ATTR_INVCOL 0x100
#define HUSPR_ATTR_3D 0x200
#define HUSPR_ATTR_VTXCOLOR 0x400
#define HUSPR_ATTR_VTXCOLOR_ADD 0x800

#define HuSprDispOff(grpId, memberNo) HuSprAttrSet(grpId, memberNo, HUSPR_ATTR_DISPOFF)
#define HuSprDispOn(grpId, memberNo) HuSprAttrReset(grpId, memberNo, HUSPR_ATTR_DISPOFF)

typedef s16 HUSPRID;
typedef s16 HUSPR_GROUPID;

/* sprput: 3D hook types, rects and sprite layout. */
typedef struct HuSprite_s HUSPRITE;
typedef struct HuSprRect_s {
    float x0;
    float y0;
    float x1;
    float y1;
} HUSPR_RECT;

typedef void (*HUSPR_FUNC)(HUSPRITE *sp);
typedef void (*HUSPR_3DHOOK)(HUSPRITE *sp, Mtx *matrix, s16 layerIdx, HUSPR_RECT *rectVtx, HUSPR_RECT *rectST);

typedef struct HuSpr3DData_s {
    int col;
    int row;
    float depthScale;
    HuVecF rot;
    HuVecF *vtx;
    HuVec2f *st;
} HUSPR_3DDATA;

/* Size is 0x7C. */
struct HuSprite_s {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ u8 drawNo;
    /* 0x04 */ s16 animNo;
    /* 0x06 */ s16 bank;
    /* 0x08 */ s16 attr;
    /* 0x0A */ s16 dirty;
    /* 0x0C */ s16 prio;
    /* 0x10 */ float time;
    /* 0x14 */ HuVec2f pos;
    /* 0x1C */ float zRot;
    /* 0x20 */ HuVec2f scale;
    /* 0x28 */ float speed;
    /* 0x2C */ float a;
    /* 0x30 */ GXTexWrapMode wrapS;
    /* 0x34 */ GXTexWrapMode wrapT;
    /* 0x38 */ s16 uvScaleX;
    /* 0x3A */ s16 uvScaleY;
    /* 0x3C */ Mtx *groupMtx;
    /* 0x40 */ union {
        ANIMDATA *data;
        HUSPR_FUNC func;
    };
    /* 0x44 */ ANIMPAT *patP;
    /* 0x48 */ ANIMFRAME *frameP;
    /* 0x4C */ s16 work[4];
    /* 0x54 */ ANIMDATA *bg;
    /* 0x58 */ u16 bgBank;
    /* 0x5A */ s16 scissorX;
    /* 0x5C */ s16 scissorY;
    /* 0x5E */ s16 scissorW;
    /* 0x60 */ s16 scissorH;
    /* 0x62 */ GXColor vtxColor[4];
    /* 0x74 */ HUSPR_3DHOOK hook3D;
    /* 0x78 */ HUSPR_3DDATA *data3D;
};

typedef struct HuSprGroup_s {
    /* 0x00 */ s16 sprNum;
    /* 0x04 */ HuVec2f pos;
    /* 0x0C */ float zRot;
    /* 0x10 */ HuVec2f scale;
    /* 0x18 */ HuVec2f center;
    /* 0x20 */ HUSPRID *sprId;
    /* 0x24 */ Mtx mtx;
    /* 0x54 */ s16 work[4];
} HUSPR_GROUP;

#define HUSPR_MAX 400
#define HUSPR_GROUP_MAX 256
#define HUSPR_GROUP_NONE -1


extern HUSPRITE *HuSprData;
extern HUSPR_GROUP HuSprGrpData[HUSPR_GROUP_MAX];

void HuSprInit(void);
void HuSprClose(void);
void HuSprExec(s16 drawNo);
void HuSprBegin(void);
HUSPRITE *HuSprCall(void);
void HuSprFinish(void);
void HuSprPauseSet(BOOL value);
ANIMDATA *HuSprAnimRead(void *data);
void HuSprAnimLock(ANIMDATA *anim);
HUSPRID HuSprCreate(ANIMDATA *anim, s16 prio, s16 bank);
HUSPRID HuSprFuncCreate(HUSPR_FUNC func, s16 prio);
HUSPR_GROUPID HuSprGrpCreate(s16 sprNum);
HUSPR_GROUPID HuSprGrpCopy(HUSPR_GROUPID grpId);
void HuSprGrpMemberSet(HUSPR_GROUPID grpId, s16 memberNo, HUSPRID sprId);
void HuSprGrpMemberKill(HUSPR_GROUPID grpId, s16 memberNo);
void HuSprGrpKill(HUSPR_GROUPID grpId);
void HuSprKill(HUSPRID sprId);
void HuSprAnimKill(ANIMDATA *anim);
void HuSprAttrSet(HUSPR_GROUPID grpId, s16 memberNo, s32 attr);
void HuSprAttrReset(HUSPR_GROUPID grpId, s16 memberNo, s32 attr);
void HuSprGrpAttrSet(HUSPR_GROUPID grpId, s32 attr);
void HuSprGrpAttrReset(HUSPR_GROUPID grpId, s32 attr);
u16 HuSprAttrGet(HUSPR_GROUPID grpId, s16 memberNo);
void HuSprPosSet(HUSPR_GROUPID grpId, s16 memberNo, float posX, float posY);
void HuSprZRotSet(HUSPR_GROUPID grpId, s16 memberNo, float zRot);
void HuSprScaleSet(HUSPR_GROUPID grpId, s16 memberNo, float scaleX, float scaleY);
void HuSprTPLvlSet(HUSPR_GROUPID grpId, s16 memberNo, float tpLvl);
void HuSprColorSet(HUSPR_GROUPID grpId, s16 memberNo, u8 r, u8 g, u8 b);
void HuSpr3DColorSet(HUSPR_GROUPID grpId, s16 memberNo, GXColor *vtxColor);
void HuSprSpeedSet(HUSPR_GROUPID grpId, s16 memberNo, float speed);
void HuSprBankSet(HUSPR_GROUPID grpId, s16 memberNo, s16 bank);
void HuSprAnimNoSet(HUSPR_GROUPID grpId, s16 memberNo, s16 animNo);
void HuSprAnimNoSetPause(HUSPR_GROUPID grpId, s16 memberNo, s16 animNo);
void HuSprGrpPosSet(HUSPR_GROUPID grpId, float posX, float posY);
void HuSprGrpCenterSet(HUSPR_GROUPID grpId, float centerX, float centerY);
void HuSprGrpZRotSet(HUSPR_GROUPID grpId, float zRot);
void HuSprGrpScaleSet(HUSPR_GROUPID grpId, float scaleX, float scaleY);
void HuSprGrpTPLvlSet(HUSPR_GROUPID grpId, float tpLvl);
void HuSprGrpDrawNoSet(HUSPR_GROUPID grpId, s32 drawNo);
void HuSprDrawNoSet(HUSPR_GROUPID grpId, s16 memberNo, s32 drawNo);
void HuSprPriSet(HUSPR_GROUPID grpId, s16 memberNo, s16 prio);
void HuSprGrpScissorSet(HUSPR_GROUPID grpId, s16 x, s16 y, s16 w, s16 h);
void HuSprScissorSet(HUSPR_GROUPID grpId, s16 memberNo, s16 x, s16 y, s16 w, s16 h);
ANIMDATA *HuSprAnimMake(s16 sizeX, s16 sizeY, s16 dataFmt);
void HuSprBGSet(HUSPR_GROUPID grpId, s16 memberNo, ANIMDATA *bg, s16 bgBank);
void HuSprSprBGSet(HUSPRID sprId, ANIMDATA *bg, s16 bgBank);
void HuSpr3DHookSet(HUSPRID sprId, HUSPR_3DHOOK hook3D);
HUSPR_3DDATA *HuSpr3DAlloc(HUSPRID sprId, int size);
void HuSpr3DSet(HUSPRID sprId);
void HuSpr3DRotSet(HUSPRID sprId, float x, float y, float z);
void HuSpr3DDepthSet(HUSPRID sprId, float fov);
void HuSpr3DColorReset(HUSPR_GROUPID grpId, s16 memberNo);
void AnimDebug(ANIMDATA *anim);

void HuSprDisp(HUSPRITE *sp);
void HuSprExecLayerInit(void);
void HuSprExecLayerCameraSet(s16 drawNo, s16 camera, s16 layer);
void HuSprExecLayerSet(s16 drawNo, s16 layer);
void HuSpr3DDisp(HUSPRITE *sp, Mtx *matrix, s16 layerIdx, HUSPR_RECT *rectVtx, HUSPR_RECT *rectST);

void HuSprTexLoad(ANIMDATA *anim, s16 bmpNo, s16 texMapId, GXTexWrapMode wrapS, GXTexWrapMode wrapT, GXTexFilter filter);

#endif
