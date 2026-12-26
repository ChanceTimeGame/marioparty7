#include "dolphin.h"
#include "game/hu3d.h"
#include "game/hsfformat.h"
#include "game/data.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/sprite.h"
#include "dolphin/math.h"
#include "humath.h"

extern void *MBMallocNum(s32 size, u32 num);
extern s16 MBModelIDGet(s16 modelId);
extern s32 MBBoardDataNumGet(s32 dataNum);
extern void MBMtxRot(Mtx m, float x, float y, float z);
extern void MBMtxRotAxisDeg(Mtx m, char axis, float deg);

#define MODEL_MAGIC_FADE 0x4D425456
#define MODEL_MAGIC_METAL 0x54563031
#define MODEL_MAGIC_BIRIQ 0x54563032
#define MODEL_MAGIC_GHOST 0x54563034

typedef struct ModelFade_s {
    /* 0x00 */ u32 magic;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec rot;
    /* 0x20 */ float scale;
    /* 0x24 */ GXColor color;
} MODEL_FADE;

typedef struct ModelMetal_s {
    /* 0x00 */ u32 magic;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ ANIMDATA *animRef;
    /* 0x0C */ float tpLvl;
    /* 0x10 */ GXColor color1;
    /* 0x14 */ GXColor color2;
} MODEL_METAL;

typedef struct ModelBiriQ_s {
    /* 0x00 */ u32 magic;
    /* 0x04 */ s32 type;
    /* 0x08 */ float tpLvl;
    /* 0x0C */ GXColor color;
} MODEL_BIRIQ;

typedef struct ModelGhost_s {
    /* 0x00 */ u32 magic;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ u8 unk08[4];
    /* 0x0C */ float tpLvl;
    /* 0x10 */ GXColor color1;
    /* 0x14 */ GXColor color2;
    /* 0x18 */ void *fbCopy;
} MODEL_GHOST;

/* Copy a vector with a double and a float load/store pair. */
static inline void ModelVecCopy(register HuVecF *src, register HuVecF *dst)
{
    register double xy;
    register float z;

    asm {
        lfd xy, 0(src)
        lfs z, 8(src)
        stfd xy, 0(dst)
        stfs z, 8(dst)
    }
}

static void ModelFadeMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);
static void ModelMetalMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);
static void ModelBiriQMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);
static void ModelGhostMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);

static u32 PrevCounter;

static s32 BiriQKColorTbl[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };

static s32 BiriQMatNumTbl[4] = { 2, 1, 1, 2 };

/* 4 types x 4 rows (color op/alpha op for each of 2 stages) of 6 bytes. */
static u8 BiriQMatTbl[16][6] = {
    { 0, 1, 15, 15, 15, 14 }, { 0, 1, 7, 7, 7, 6 }, { 0, 0, 0, 2, 3, 15 }, { 0, 0, 7, 7, 7, 0 },
    { 0, 0, 14, 15, 15, 0 }, { 0, 0, 7, 7, 7, 0 }, { 0, 0, 15, 15, 15, 0 }, { 0, 0, 7, 7, 7, 0 },
    { 1, 0, 14, 15, 15, 0 }, { 0, 0, 7, 7, 7, 0 }, { 0, 0, 15, 15, 15, 0 }, { 0, 0, 7, 7, 7, 0 },
    { 1, 1, 0, 15, 15, 12 }, { 0, 1, 7, 7, 7, 6 }, { 0, 0, 0, 2, 3, 15 }, { 0, 0, 7, 7, 7, 0 },
};

static s32 GhostKColorTbl[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };

#define MODEL_WORK(model) (*(void **)((u8 *)(model) + 0x120))

void MBStarLightSet(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat, s32 *tevStage, s32 *texGen)
{
    if (mat->attrNum == 0) {
        Hu3DTevStageNoTexSet(drawObj, mat);
    }
    else {
        Hu3DTevStageTexSet(drawObj, mat);
    }
    *tevStage = tevStageNum;
    *texGen = texGenNum;
}

void MBModelFadeCreate(HU3D_MODELID modelId, HuVecF *pos)
{
    MODEL_FADE *work;
    HU3D_MODEL *modelP;
    HSF_DATA *hsf;
    s32 i;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    if (modelP->attr & 0x100000) {
        work = MBMallocNum(sizeof(MODEL_FADE), modelP->mallocNoLink);
        MODEL_WORK(modelP) = work;
    }
    else {
        work = MBMallocNum(sizeof(MODEL_FADE), modelP->mallocNo);
        MODEL_WORK(modelP) = work;
    }
    work->magic = MODEL_MAGIC_FADE;
    ModelVecCopy(pos, &work->pos);
    work->scale = 1.0f;
    work->color.r = work->color.g = work->color.b = 255;
    Hu3DModelMatHookSet(id, ModelFadeMatHook);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        hsf->material[i].flags |= 0x2000;
    }
    work->anim = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x8007E), 0x10000000, 2));
}

void MBModelFadeKill(HU3D_MODELID modelId)
{
    MODEL_FADE *work;
    HU3D_MODEL *modelP;
    HSF_DATA *hsf;
    s32 i;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    work = MODEL_WORK(modelP);
    Hu3DModelMatHookSet(id, NULL);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        hsf->material[i].flags &= ~0x2000;
    }
    HuSprAnimKill(work->anim);
    HuMemDirectFree(work);
    MODEL_WORK(modelP) = NULL;
}

static void ModelFadeMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    MODEL_FADE *work = MODEL_WORK(drawObj->model);
    Mtx texMtx;
    Mtx tmpMtx;
    float scale;
    s32 tc0;
    s32 tevStage;
    s32 texGen;

    if (mat->attrNum == 0) {
        Hu3DTevStageNoTexSet(drawObj, mat);
    }
    else {
        Hu3DTevStageTexSet(drawObj, mat);
    }
    tevStage = tevStageNum;
    texGen = texGenNum;
    HuSprTexLoad(work->anim, 0, 4, 0, 0, 1);
    PSMTXInverse(Hu3DCameraMtx, texMtx);
    PSMTXConcat(texMtx, drawObj->matrix, texMtx);
    PSMTXTrans(tmpMtx, -work->pos.x, -work->pos.y, -work->pos.z);
    PSMTXConcat(tmpMtx, texMtx, texMtx);
    MBMtxRot(tmpMtx, work->rot.x, work->rot.y, work->rot.z);
    PSMTXInverse(tmpMtx, tmpMtx);
    PSMTXConcat(tmpMtx, texMtx, texMtx);
    scale = work->scale;
    if (scale < 0.000001f) {
        scale = 0.000001f;
    }
    PSMTXScale(tmpMtx, 0.001f, -0.01f / scale, 1.0f);
    PSMTXConcat(tmpMtx, texMtx, texMtx);
    texMtx[1][3] += 0.96875f;
    GXLoadTexMtxImm(texMtx, 0x2A, GX_MTX2x4);
    GXSetNumTexGens(texGen + 1);
    GXSetNumTevStages(tevStage + 1);
    tc0 = texGen;
    GXSetTexCoordGen2(tc0, GX_TG_MTX2x4, GX_TG_POS, 0x2A, GX_FALSE, 0x7D);
    GXSetTevOrder(tevStage, texGen, GX_TEXMAP4, GX_COLOR_NULL);
    GXSetTevKColor(GX_KCOLOR3, work->color);
    GXSetTevKColorSel(tevStage, GX_TEV_KCSEL_K3);
    GXSetTevColorIn(tevStage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
    GXSetTevColorOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(tevStage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO);
    GXSetTevAlphaOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    if (((drawObj->object->flags | mat->flags) & 0x1200) != 0) {
        GXSetAlphaCompare(GX_GEQUAL, 0x80, GX_AOP_OR, GX_GEQUAL, 0x80);
    }
    else {
        GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    }
}

void MBModelFadeTexRotSet(HU3D_MODELID modelId, HuVecF *pos, HuVecF *rot)
{
    MODEL_FADE *work;
    HU3D_MODEL *modelP;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    work = MODEL_WORK(modelP);
    ModelVecCopy(pos, &work->pos);
    ModelVecCopy(rot, &work->rot);
}

void MBModelFadeTexColorSet(HU3D_MODELID modelId, u8 r, u8 g, u8 b, float scale)
{
    MODEL_FADE *work;
    HU3D_MODEL *modelP;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    work = MODEL_WORK(modelP);
    work->color.r = (u8)r;
    work->color.g = (u8)g;
    work->color.b = (u8)b;
    work->scale = scale;
}

void MBModelMetalCreate(HU3D_MODELID modelId)
{
    HU3D_MODEL *modelP;
    MODEL_METAL *work;
    HSF_DATA *hsf;
    s32 i;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    if (modelP->attr & 0x100000) {
        work = MBMallocNum(sizeof(MODEL_METAL), modelP->mallocNoLink);
        MODEL_WORK(modelP) = work;
    }
    else {
        work = MBMallocNum(sizeof(MODEL_METAL), modelP->mallocNo);
        MODEL_WORK(modelP) = work;
    }
    work->magic = MODEL_MAGIC_METAL;
    work->tpLvl = 1.0f;
    work->color1.r = work->color1.g = work->color1.b = 255;
    work->color2.r = work->color2.g = work->color2.b = 255;
    work->color1.r = 0x81;
    work->color1.g = 0xFF;
    work->color1.b = 0xAE;
    work->color2.r = 0xCA;
    work->color2.g = 0x57;
    work->color2.b = 0xFF;
    Hu3DModelMatHookSet(id, ModelMetalMatHook);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        hsf->material[i].flags |= 0x2000;
    }
    work->anim = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x80080), 0x10000000, 2));
    work->animRef = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x8007F), 0x10000000, 2));
}

BOOL MBModelMetalKill(HU3D_MODELID modelId)
{
    HU3D_MODEL *modelP;
    MODEL_METAL *work;
    HSF_DATA *hsf;
    s32 i;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    if (MODEL_WORK(modelP) == NULL) {
        return FALSE;
    }
    if ((work = MODEL_WORK(modelP))->magic != MODEL_MAGIC_METAL) {
        return FALSE;
    }
    Hu3DModelMatHookSet(id, NULL);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        hsf->material[i].flags &= ~0x2000;
    }
    HuSprAnimKill(work->anim);
    HuSprAnimKill(work->animRef);
    HuMemDirectFree(work);
    MODEL_WORK(modelP) = NULL;
    return TRUE;
}

void MBModelMetalTPLvlSet(HU3D_MODELID modelId, float tpLvl)
{
    HU3D_MODEL *modelP;
    MODEL_METAL *work;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    work = MODEL_WORK(modelP);
    work->tpLvl = tpLvl;
}

void MBModelMetalColorSet(HU3D_MODELID modelId, GXColor *color1, GXColor *color2)
{
    MODEL_METAL *work;
    HU3D_MODEL *modelP;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    work = MODEL_WORK(modelP);
    work->color1 = *color1;
    work->color2 = *color2;
}

static void ModelMetalMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    MODEL_METAL *work = MODEL_WORK(drawObj->model);
    Mtx mtx;
    Mtx rotMtx;
    Vec half;
    Vec axis;
    GXColor color;
    s32 tc0;
    s32 tc1;
    float absZ;
    float angle;
    float cosAng;
    float z;
    float angle0;
    float angle1;
    s32 tevStage;
    s32 texGen;

    if (mat->attrNum == 0) {
        Hu3DTevStageNoTexSet(drawObj, mat);
    }
    else {
        Hu3DTevStageTexSet(drawObj, mat);
    }
    tevStage = tevStageNum;
    texGen = texGenNum;
    if (work->tpLvl <= 0.05f) {
        return;
    }
    {
        HuSprTexLoad(work->anim, 0, 4, 1, 1, 1);
        HuSprTexLoad(work->animRef, 0, 5, 1, 1, 1);
        PSMTXCopy(drawObj->matrix, mtx);
        PSMTXScale(rotMtx, 0.5f / drawObj->scale.x, -0.5f / drawObj->scale.y, 0.5f / drawObj->scale.z);
        PSMTXConcat(rotMtx, mtx, mtx);
        mtx[0][3] = mtx[1][3] = 0.5f;
        GXLoadTexMtxImm(mtx, 0x2A, GX_MTX2x4);
        PSMTXCopy(drawObj->matrix, mtx);
        {
            Vec up = { 0.0f, 0.0f, -1.0f };
        PSMTXMultVecSR(Hu3DCameraMtx, &Hu3DGlobalLight[0].dir, &half);
        C_VECHalfAngle(&up, &half, &half);
        absZ = half.z;
        absZ = __fabsf(absZ);
        cosAng = absZ;
        if (cosAng < 0.999f) {
            z = half.z;
            angle0 = acos(z);
            angle1 = angle0;
            angle = angle1;
            PSVECCrossProduct(&up, &half, &axis);
            PSMTXRotAxisRad(rotMtx, &axis, angle);
            PSMTXConcat(rotMtx, mtx, mtx);
        }
        }
        PSMTXScale(rotMtx, 0.5f / drawObj->scale.x, -0.5f / drawObj->scale.y, 0.5f / drawObj->scale.z);
        PSMTXConcat(rotMtx, mtx, mtx);
        mtx[0][3] = 0.5f;
        mtx[1][3] = 0.5f;
        GXLoadTexMtxImm(mtx, 0x2D, GX_MTX2x4);
        GXSetNumTexGens(texGen + 2);
        GXSetNumTevStages(tevStage + 3);
        tc0 = texGen;
        GXSetTexCoordGen2(tc0, GX_TG_MTX2x4, GX_TG_NRM, 0x2A, GX_FALSE, 0x7D);
        tc1 = texGen + 1;
        GXSetTexCoordGen2(tc1, GX_TG_MTX2x4, GX_TG_NRM, 0x2D, GX_FALSE, 0x7D);
        GXSetTevOrder(tevStage, texGen, GX_TEXMAP4, GX_COLOR_NULL);
        GXSetTevKColorSel(tevStage, BiriQKColorTbl[(s32)(7.9f * (1.0f - work->tpLvl))]);
        GXSetTevColorIn(tevStage, GX_CC_CPREV, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO);
        GXSetTevColorOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(tevStage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevAlphaOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        tevStage++;
        GXSetTevOrder(tevStage, texGen + 1, GX_TEXMAP5, GX_COLOR_NULL);
        color.r = work->color1.r * work->tpLvl;
        color.g = work->color1.g * work->tpLvl;
        color.b = work->color1.b * work->tpLvl;
        GXSetTevKColor(GX_KCOLOR2, color);
        GXSetTevKColorSel(tevStage, GX_TEV_KCSEL_K2);
        GXSetTevColorIn(tevStage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
        GXSetTevColorOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(tevStage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
        GXSetTevAlphaOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
        tevStage++;
        GXSetTevOrder(tevStage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
        color.r = work->color2.r * work->tpLvl;
        color.g = work->color2.g * work->tpLvl;
        color.b = work->color2.b * work->tpLvl;
        GXSetTevKColor(GX_KCOLOR3, color);
        GXSetTevKColorSel(tevStage, GX_TEV_KCSEL_K3);
        GXSetTevColorIn(tevStage, GX_CC_ZERO, GX_CC_A0, GX_CC_KONST, GX_CC_CPREV);
        GXSetTevColorOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(tevStage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevAlphaOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    }
}

void MBModelBiriQCreate(HU3D_MODELID modelId)
{
    HU3D_MODEL *modelP;
    MODEL_BIRIQ *work;
    HSF_DATA *hsf;
    s32 i;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    if (modelP->attr & 0x100000) {
        work = MBMallocNum(sizeof(MODEL_BIRIQ), modelP->mallocNoLink);
        MODEL_WORK(modelP) = work;
    }
    else {
        work = MBMallocNum(sizeof(MODEL_BIRIQ), modelP->mallocNo);
        MODEL_WORK(modelP) = work;
    }
    work->magic = MODEL_MAGIC_BIRIQ;
    work->tpLvl = 0.0f;
    work->color.r = work->color.g = work->color.b = work->color.a = 255;
    Hu3DModelMatHookSet(id, ModelBiriQMatHook);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        hsf->material[i].flags |= 0x2000;
    }
}

BOOL MBModelBiriQKill(HU3D_MODELID modelId)
{
    HU3D_MODEL *modelP;
    MODEL_BIRIQ *work;
    HSF_DATA *hsf;
    s32 i;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    if (MODEL_WORK(modelP) == NULL) {
        return FALSE;
    }
    work = MODEL_WORK(modelP);
    if (work->magic != MODEL_MAGIC_BIRIQ) {
        return FALSE;
    }
    Hu3DModelMatHookSet(id, NULL);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        hsf->material[i].flags &= ~0x2000;
    }
    HuMemDirectFree(work);
    MODEL_WORK(modelP) = NULL;
    return TRUE;
}

void MBModelBiriQColorSet(HU3D_MODELID modelId, s32 type, float tpLvl, GXColor *color)
{
    HU3D_MODEL *modelP;
    MODEL_BIRIQ *work;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    if (MODEL_WORK(modelP) != NULL) {
        work = MODEL_WORK(modelP);
        if (work->magic == MODEL_MAGIC_BIRIQ) {
            work->type = type;
            work->tpLvl = tpLvl;
            work->color = *color;
        }
    }
}

static void ModelBiriQMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    MODEL_BIRIQ *work = MODEL_WORK(drawObj->model);
    u8 *tbl;
    s32 i;
    s32 tevStage;
    s32 texGen;
    GXColor color;

    if (mat->attrNum == 0) {
        Hu3DTevStageNoTexSet(drawObj, mat);
    }
    else {
        Hu3DTevStageTexSet(drawObj, mat);
    }
    tevStage = tevStageNum;
    texGen = texGenNum;
    if (work->tpLvl <= 0.01f) {
        return;
    }
    GXSetNumTevStages(tevStage + BiriQMatNumTbl[work->type]);
    switch (work->type) {
        case 0:
        case 3:
            color.r = work->color.r;
            color.g = work->color.g;
            color.b = work->color.b;
            break;
        case 1:
        case 2:
            color.r = work->color.r * work->tpLvl;
            color.g = work->color.g * work->tpLvl;
            color.b = work->color.b * work->tpLvl;
            break;
    }
    color.a = 255.0f * work->tpLvl;
    GXSetTevKColor(GX_KCOLOR3, color);
    GXSetTevKColorSel(tevStage, GX_TEV_KCSEL_K3);
    GXSetTevKAlphaSel(tevStage, GX_TEV_KASEL_K3_A);
    tbl = BiriQMatTbl[work->type * 4];
    for (i = 0; i < BiriQMatNumTbl[work->type]; i++, tevStage++) {
        GXSetTevOrder(tevStage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
        GXSetTevColorOp(tevStage, tbl[0], 0, 0, 1, tbl[1]);
        GXSetTevColorIn(tevStage, tbl[2], tbl[3], tbl[4], tbl[5]);
        tbl += 6;
        GXSetTevAlphaOp(tevStage, tbl[0], 0, 0, 1, tbl[1]);
        GXSetTevAlphaIn(tevStage, tbl[2], tbl[3], tbl[4], tbl[5]);
        tbl += 6;
    }
}

void MBModelGhostCreate(HU3D_MODELID modelId, void *fbCopy)
{
    HU3D_MODEL *modelP;
    MODEL_GHOST *work;
    HSF_DATA *hsf;
    s32 i;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    if (modelP->attr & 0x100000) {
        work = MBMallocNum(sizeof(MODEL_GHOST), modelP->mallocNoLink);
        MODEL_WORK(modelP) = work;
    }
    else {
        work = MBMallocNum(sizeof(MODEL_GHOST), modelP->mallocNo);
        MODEL_WORK(modelP) = work;
    }
    work->magic = MODEL_MAGIC_GHOST;
    work->tpLvl = 1.0f;
    work->color1.r = work->color1.g = work->color1.b = 255;
    work->color2.r = work->color2.g = work->color2.b = 255;
    work->color1.r = 0x81;
    work->color1.g = 0xFF;
    work->color1.b = 0xAE;
    work->color2.r = 0xCA;
    work->color2.g = 0x57;
    work->color2.b = 0xFF;
    work->fbCopy = fbCopy;
    PrevCounter = GlobalCounter - 2;
    Hu3DModelMatHookSet(id, ModelGhostMatHook);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        hsf->material[i].flags |= 0x2000;
    }
    work->anim = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x80084), 0x10000000, 2));
}

BOOL MBModelGhostKill(HU3D_MODELID modelId)
{
    HU3D_MODEL *modelP;
    MODEL_GHOST *work;
    HSF_DATA *hsf;
    s32 i;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    if (MODEL_WORK(modelP) == NULL) {
        return FALSE;
    }
    if ((work = MODEL_WORK(modelP))->magic != MODEL_MAGIC_GHOST) {
        return FALSE;
    }
    Hu3DModelMatHookSet(id, NULL);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        hsf->material[i].flags &= ~0x2000;
    }
    HuSprAnimKill(work->anim);
    work->fbCopy = NULL;
    HuMemDirectFree(work);
    MODEL_WORK(modelP) = NULL;
    return TRUE;
}

void MBModelGhostTPLvlSet(HU3D_MODELID modelId, float tpLvl)
{
    HU3D_MODEL *modelP;
    MODEL_GHOST *work;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    work = MODEL_WORK(modelP);
    work->tpLvl = tpLvl;
}

void MBModelGhostColorSet(HU3D_MODELID modelId, GXColor *color1, GXColor *color2)
{
    HU3D_MODEL *modelP;
    MODEL_GHOST *work;
    s32 id = MBModelIDGet((s16)modelId);

    modelP = &Hu3DData[id];
    work = MODEL_WORK(modelP);
    work->color1 = *color1;
    work->color2 = *color2;
}

u32 MBModelGhostFbCopySizeGet(void)
{
    return GXGetTexBufferSize(320, 240, GX_TF_RGB565, GX_FALSE, 0);
}

static void ModelGhostMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    MODEL_GHOST *work = MODEL_WORK(drawObj->model);
    GXTexObj texObj;
    Mtx mtx;
    Mtx rotMtx;
    Mtx projMtx;
    HU3D_CAMERA *cam;
    float fov;
    s32 tevStage;
    s32 texGen;
    s32 tc0;
    s32 tc1;

    if (mat->attrNum == 0) {
        Hu3DTevStageNoTexSet(drawObj, mat);
    }
    else {
        Hu3DTevStageTexSet(drawObj, mat);
    }
    tevStage = tevStageNum;
    texGen = texGenNum;
    if (work->tpLvl <= 0.05f) {
        return;
    }
    {
        if (GlobalCounter != PrevCounter) {
            GXSetTexCopySrc(0, 0, 640, 480);
            GXSetTexCopyDst(320, 240, GX_TF_RGB565, GX_TRUE);
            GXCopyTex(work->fbCopy, GX_FALSE);
            GXPixModeSync();
            PrevCounter = GlobalCounter;
        }
        HuSprTexLoad(work->anim, 0, 4, 0, 0, 4);
        GXInitTexObj(&texObj, work->fbCopy, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_TRUE);
        GXInitTexObjLOD(&texObj, GX_NEAR_MIP_LIN, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXLoadTexObj(&texObj, GX_TEXMAP5);
        PSMTXCopy(drawObj->matrix, mtx);
        PSMTXScale(rotMtx, 1.0f / drawObj->scale.x, 1.0f / drawObj->scale.y, 1.0f / drawObj->scale.z);
        PSMTXConcat(rotMtx, mtx, mtx);
        MBMtxRotAxisDeg(projMtx, 'X', -90.0f);
        PSMTXConcat(projMtx, mtx, mtx);
        mtx[0][3] = 0.0f;
        mtx[1][3] = -0.25f;
        GXLoadTexMtxImm(mtx, 0x2A, GX_MTX2x4);
        cam = &Hu3DCamera[Hu3DCameraNo];
        fov = cam->fov;
        if (fov <= 0.0f) {
            fov = 30.0f;
        }
        C_MTXLightPerspective(rotMtx, fov, 1.2f, 0.65f, -0.65f, 0.5f, 0.5f);
        PSMTXInverse(Hu3DCameraMtx, projMtx);
        PSMTXConcat(projMtx, drawObj->matrix, projMtx);
        PSMTXConcat(rotMtx, Hu3DCameraMtx, rotMtx);
        PSMTXConcat(rotMtx, projMtx, rotMtx);
        GXLoadTexMtxImm(rotMtx, 0x2D, GX_MTX3x4);
        tc0 = texGen;
        GXSetTexCoordGen2(tc0, GX_TG_MTX2x4, GX_TG_NRM, 0x2A, GX_FALSE, 0x7D);
        GXSetTevOrder(tevStage, texGen, GX_TEXMAP4, GX_COLOR_NULL);
        GXSetTevColorIn(tevStage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        GXSetTevColorOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
        GXSetTevAlphaIn(tevStage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevAlphaOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        texGen++;
        tevStage++;
        GXSetTevKColorSel(tevStage, GhostKColorTbl[(s32)(6.9f * (1.0f - work->tpLvl)) + 1]);
        tc1 = texGen;
        GXSetTexCoordGen2(tc1, GX_TG_MTX3x4, GX_TG_POS, 0x2D, GX_FALSE, 0x7D);
        GXSetTevOrder(tevStage, texGen, GX_TEXMAP5, GX_COLOR_NULL);
        GXSetTevColorIn(tevStage, GX_CC_CPREV, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
        GXSetTevColorOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(tevStage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevAlphaOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        texGen++;
        tevStage++;
        GXSetNumTexGens(texGen);
        GXSetNumTevStages(tevStage);
    }
}
