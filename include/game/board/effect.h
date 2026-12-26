#ifndef _BOARD_EFFECT_H
#define _BOARD_EFFECT_H

#include "game/hu3d.h"
#include "game/sprite.h"

#define MB_EFFECT_BLEND_NORMAL 0
#define MB_EFFECT_BLEND_ADDCOL 1
#define MB_EFFECT_BLEND_INVCOL 2

#define MB_EFFECT_ATTR_LOOP (1 << 0)
#define MB_EFFECT_ATTR_STOPCNT (1 << 1)
#define MB_EFFECT_ATTR_SORT (1 << 2)
#define MB_EFFECT_ATTR_UPAUSE (1 << 3)
#define MB_EFFECT_ATTR_ROT3D (1 << 4)
#define MB_EFFECT_ATTR_ADDCOL (1 << 5)
#define MB_EFFECT_ATTR_ROTZYX (1 << 6)

typedef struct MbEffect_s MBEFFECT;

typedef struct MbEffectData_s {
    /* 0x00 */ s16 time;
    union {
        /* 0x02 */ s16 activeF;
        /* 0x02 */ s16 no;
    };
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 cameraBit;
    /* 0x08 */ HuVecF vel;
    union {
        /* 0x14 */ HuVecF accel;
        /* 0x14 */ HuVecF param; /* sai effects keep scale, decay and friction here */
        struct {
            /* 0x14 */ float guideScaleBase;
            /* 0x18 */ float alphaF;
            /* 0x1C */ float unk1C;
        };
        struct {
            /* 0x14 */ float scaleStep; /* added to scale each frame (coin) */
            /* 0x18 */ float gravity; /* added to vel.y each frame (coin) */
            /* 0x1C */ float drag; /* multiplies vel each frame (coin) */
        };
    };
    union {
        struct {
            /* 0x20 */ float speedDecay;
            /* 0x24 */ float colorIdx;
            /* 0x28 */ float scaleBase;
        };
        /* 0x20 */ HuVecF guideAccel;
        /* 0x20 */ int vertexNo; /* player effects: mesh vertex the particle follows */
        /* 0x20 */ float scaleAdd; /* added to scale each frame (sai hit sparks) */
        struct {
            /* 0x20 */ float driftSpeed;
            /* 0x24 */ float driftAngle;
            /* 0x28 */ float rotZStep;
        };
    };
    /* 0x2C */ float scale;
    union {
        /* 0x30 */ HuVecF rot;
        struct {
            /* 0x30 */ float unk30;
            /* 0x34 */ float unk34;
            /* 0x38 */ float weight;
        };
    };
    /* 0x3C */ HuVecF pos;
    /* 0x48 */ GXColor color;
    union {
        /* 0x4C */ GXColor linkColor; // color used by the link model
        /* 0x4C */ GXColor color2;
    };
    union {
        /* 0x50 */ s16 animBank;
        /* 0x50 */ s16 rndNo;
    };
    union {
        /* 0x52 */ s16 animNo;
        /* 0x52 */ s16 alpha;
    };
    union {
        /* 0x54 */ float animSpeed;
        /* 0x54 */ float unk54;
    };
    /* 0x58 */ float animTime;
    /* 0x5C */ u8 dispF;
    /* 0x5D */ u8 pauseF;
} MBEFFECTDATA;

typedef void (*MBEFFECTHOOK)(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx);

struct MbEffect_s {
    union {
        /* 0x00 */ s16 mode;
        /* 0x00 */ s16 stopF;
    };
    /* 0x02 */ s16 time;
    /* 0x04 */ HuVecF vel;
    union {
        /* 0x10 */ s16 work[8];
        /* 0x10 */ HuVecF fireDirection;
        struct {
            /* 0x10 */ float alpha; /* scales particle alpha; Koopa time telop */
            /* 0x14 */ float _unk14;
            /* 0x18 */ float burstF; /* positive when the telop emits a big burst */
        };
        struct {
            /* 0x10 */ s16 _work10b[2];
            /* 0x14 */ float spawnOffsetY;
        };
        struct {
            /* 0x10 */ s16 _work10[6];
            /* 0x1C */ void *hookData;
        };
    };
    /* 0x20 */ u8 blendMode;
    /* 0x21 */ u8 attr;
    union {
        /* 0x22 */ HU3D_MODELID modelId;
        /* 0x22 */ s16 colorF;
    };
    /* 0x24 */ HU3D_MODELID linkModelId; // -1 when no link model is attached
    /* 0x26 */ s16 num;
    /* 0x28 */ u32 count;
    /* 0x2C */ u32 prevCounter;
    /* 0x30 */ u32 prevCount;
    /* 0x34 */ GXTevColorArg colorIn[4];
    /* 0x44 */ GXTevAlphaArg alphaIn[4];
    /* 0x54 */ GXColor tevColor[2];
    /* 0x5C */ u32 dlSize;
    /* 0x60 */ ANIMDATA *anim;
    /* 0x64 */ HuVec2f *animSt; // 4 texcoords per pattern
    /* 0x68 */ HuVecF *animVtx; // 4 unit-size corners per pattern
    /* 0x6C */ MBEFFECTDATA *data;
    /* 0x70 */ HuVecF *vertex;
    /* 0x74 */ HuVec2f *st;
    /* 0x78 */ GXColor *color;
    /* 0x7C */ void *dl;
    /* 0x80 */ MBEFFECTHOOK hook;
};

// Second hook model that redraws the same quads with its own anim and colors.
typedef struct MbEffectLink_s {
    /* 0x00 */ u8 blendMode;
    /* 0x01 */ u8 attr;
    /* 0x02 */ HU3D_MODELID modelId;
    /* 0x04 */ HU3D_MODELID baseModelId;
    /* 0x06 */ s16 layerOfs;
    /* 0x08 */ GXTevColorArg colorIn[4];
    /* 0x18 */ GXTevAlphaArg alphaIn[4];
    /* 0x28 */ GXColor tevColor[2];
    /* 0x30 */ ANIMDATA *anim;
    /* 0x34 */ GXColor *color;
    /* 0x38 */ Mtx mtx;
} MBEFFECTLINK;

typedef struct MbEffectMan_s {
    /* 0x00 */ MBEFFECT effect;
    /* 0x84 */ HU3D_PARMAN parMan;
} MBEFFECTMAN;

s16 MBEffectCreate(ANIMDATA *anim, s16 maxCnt);
void MBEffectKill(HU3D_MODELID modelId);
HU3D_MODELID MBEffectColorCreate(ANIMDATA *anim, s16 maxCnt, MBEFFECTHOOK hook, int layerNo,
                                 int sortF);
void MBEffectLink(HU3D_MODELID modelId, ANIMDATA *anim, int layerOfs);
void MBEffectDispSet(HU3D_MODELID modelId);
void MBEffectHookSet(HU3D_MODELID modelId, MBEFFECTHOOK hook);
void MBEffectAttrSet(HU3D_MODELID modelId, u8 attr);
void MBEffectAttrReset(HU3D_MODELID modelId, u8 attr);
void MBEffectDispSet2(HU3D_MODELID modelId, int hideF);
int MBEffectUnkTotalGet(ANIMDATA *anim, int bankNo);
HU3D_MODELID MBEffectManCreate(ANIMDATA *anim, s16 maxCnt, HU3D_PARMAN_PARAM *param);
void MBEffectManKill(HU3D_MODELID modelId);
void MBEffectExBlendModeSet(HU3D_MODELID modelId, int blendMode);
void MBEffectManPosSet(int modelId, float x, float y, float z);
void MBEffectManVecSet(HU3D_MODELID modelId, float x, float y, float z);
void MBEffectManRotSet(HU3D_MODELID modelId, float rotX, float rotY, float rotZ);
void MBEffectManAttrSet(HU3D_MODELID modelId, s32 attr);
void MBEffectManAttrReset(HU3D_MODELID modelId, s32 attr);
void MBEffectInit(void);
void MBEffectClose(void);

#endif
