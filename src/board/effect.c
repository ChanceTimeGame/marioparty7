// Board particle effects: quad particle hook models, a link model and an emitter manager.
#include "game/board/effect.h"
#include "game/init.h"
#include "game/memory.h"
#include "string.h"

extern u32 GlobalCounter;
s32 frandmod(s32 modulus);
/* Particle random ranges and results use the unsigned domain. */
#define EffectRandMod(modulus) ((u32)frandmod((u32)(modulus)))
extern void *MBMallocNum(s32 size, u32 num);
extern void *MBMallocFlushNum(s32 size, u32 num);
extern void MBMtxRot(Mtx mtx, float x, float y, float z);
extern void MBMtxRotZYX(Mtx mtx, float x, float y, float z);
extern void MBMtxRotAxisDeg(Mtx mtx, char axis, float deg);
extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);
// Sorts count depth records in place.
extern void fn_80156210(void *buf, int count);

typedef struct EffectColorSort_s {
    float key; // Depth of the particle in the camera view.
    u32 index; // Particle slot the key belongs to.
} EFFECTCOLORSORT;

static int TempColorNum;
static EFFECTCOLORSORT *TempColorBuf;

#define EFFECT_GET(modelId) ((MBEFFECT *)Hu3DData[modelId].hookData)


static void EffectDraw(HU3D_MODEL *modelP, Mtx *mtx);
static void EffectLinkDraw(HU3D_MODEL *modelP, Mtx *mtx);
static void EffectManFunc(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx);

void MBEffectInit(void)
{
    TempColorBuf = HuMemDirectMallocNum(0, 16 * 1024, 0x10000000);
    TempColorNum = 0;
}

void MBEffectClose(void)
{
    if (TempColorBuf) {
        HuMemDirectFree(TempColorBuf);
        TempColorBuf = NULL;
    }
}

// Create a hook model with one quad and texcoord set per particle slot.
s16 MBEffectCreate(ANIMDATA *anim, s16 maxCnt)
{
    HU3D_MODELID modelId = Hu3DHookFuncCreate(EffectDraw);
    MBEFFECTDATA *dataP;
    HU3D_MODEL *modelP;
    MBEFFECT *effP;
    HuVec2f *stP;
    HuVecF *vtxP;
    ANIMPAT *patP;
    ANIMLAYER *layerP;
    ANIMBMP *bmpP;
    s16 i;
    s16 dataFmt;
    float scaleX, scaleY;
    float scale;
    int vtxNo;

    Hu3DModelCameraSet(modelId, 1);
    modelP = &Hu3DData[modelId];
    modelP->hookData = effP = MBMallocNum(sizeof(MBEFFECT), modelP->mallocNo);
    effP->anim = anim;
    anim->useNum++;
    effP->num = maxCnt;
    effP->blendMode = MB_EFFECT_BLEND_NORMAL;
    effP->prevCounter = -1;
    effP->modelId = modelId;
    effP->linkModelId = -1;
    dataFmt = effP->anim->bmp->dataFmt & 0xF;
    if (dataFmt == 7 || dataFmt == 8) {
        effP->colorIn[0] = GX_CC_ZERO;
        effP->colorIn[1] = GX_CC_ONE;
        effP->colorIn[2] = GX_CC_RASC;
        effP->colorIn[3] = GX_CC_ZERO;
    } else {
        effP->colorIn[0] = GX_CC_ZERO;
        effP->colorIn[1] = GX_CC_TEXC;
        effP->colorIn[2] = GX_CC_RASC;
        effP->colorIn[3] = GX_CC_ZERO;
    }
    effP->alphaIn[0] = GX_CA_ZERO;
    effP->alphaIn[1] = GX_CA_TEXA;
    effP->alphaIn[2] = GX_CA_RASA;
    effP->alphaIn[3] = GX_CA_ZERO;
    effP->data = dataP = MBMallocNum(maxCnt * sizeof(MBEFFECTDATA), modelP->mallocNo);
    for (i = 0; i < maxCnt; i++, dataP++) {
        dataP->cameraBit = -1;
        *(u32 *)&dataP->color = -1;
        dataP->dispF = TRUE;
    }
    effP->vertex = HuMemDirectMallocNum(2, maxCnt * sizeof(HuVecF) * 4, modelP->mallocNo);
    effP->st = HuMemDirectMallocNum(2, maxCnt * sizeof(HuVec2f) * 4, modelP->mallocNo);
    effP->animSt = HuMemDirectMallocNum(2, anim->patNum * sizeof(HuVec2f) * 4, modelP->mallocNo);
    effP->animVtx = HuMemDirectMallocNum(2, anim->patNum * sizeof(HuVecF) * 4, modelP->mallocNo);
    scale = 1.0f;
    for (i = 0; i < anim->patNum; i++) {
        patP = &anim->pat[i];
        layerP = patP->layer;
        bmpP = &anim->bmp[layerP->bmpNo];
        scaleX = 1.0f / bmpP->sizeX;
        scaleY = 1.0f / bmpP->sizeY;
        stP = &effP->animSt[i * 4];
        stP[0].x = scaleX * (layerP->startX + layerP->vtx[0]);
        stP[0].y = scaleY * (layerP->startY + layerP->vtx[1]);
        stP[1].x = scaleX * (layerP->startX + layerP->vtx[2]);
        stP[1].y = scaleY * (layerP->startY + layerP->vtx[3]);
        stP[2].x = scaleX * (layerP->startX + layerP->vtx[4]);
        stP[2].y = scaleY * (layerP->startY + layerP->vtx[5]);
        stP[3].x = scaleX * (layerP->startX + layerP->vtx[6]);
        stP[3].y = scaleY * (layerP->startY + layerP->vtx[7]);
        vtxP = &effP->animVtx[i * 4];
        if (i == 0) {
            scale = patP->sizeX;
            if (scale < patP->sizeY) {
                scale = patP->sizeY;
            }
            scale = 1.0f / scale;
        }
        vtxP[0].x = -patP->centerX * scale;
        vtxP[0].y = patP->centerY * scale;
        vtxP[1].x = (patP->sizeX - patP->centerX) * scale;
        vtxP[1].y = patP->centerY * scale;
        vtxP[2].x = (patP->sizeX - patP->centerX) * scale;
        vtxP[2].y = (patP->centerY - patP->sizeY) * scale;
        vtxP[3].x = -patP->centerX * scale;
        vtxP[3].y = (patP->centerY - patP->sizeY) * scale;
        vtxP[0].z = vtxP[1].z = vtxP[2].z = vtxP[3].z = 0.0f;
    }
    effP->color = HuMemDirectMallocNum(2, effP->num * sizeof(GXColor), modelP->mallocNo);
    GXBeginDisplayList(effP->dl = MBMallocFlushNum(maxCnt * 24 + 128, modelP->mallocNo), 0x20000);
    GXBegin(GX_QUADS, GX_VTXFMT0, maxCnt * 4);
    for (i = 0; i < maxCnt; i++) {
        vtxNo = i * 4;
        GXPosition1x16(vtxNo);
        GXColor1x16(i);
        GXTexCoord1x16(vtxNo);
        GXPosition1x16(vtxNo + 1);
        GXColor1x16(i);
        GXTexCoord1x16(vtxNo + 1);
        GXPosition1x16(vtxNo + 2);
        GXColor1x16(i);
        GXTexCoord1x16(vtxNo + 2);
        GXPosition1x16(vtxNo + 3);
        GXColor1x16(i);
        GXTexCoord1x16(vtxNo + 3);
    }
    effP->dlSize = GXEndDisplayList();
    return modelId;
}

// Hook data of an effect's link model (int index keeps Hu3DData+0x120 from being hoisted).
static inline MBEFFECTLINK *EffectLinkGet(MBEFFECT *effP)
{
    int linkId = effP->linkModelId;

    return Hu3DData[linkId].hookData;
}

// Release the anim references of the model and its link model, then kill both.
void MBEffectKill(HU3D_MODELID modelId)
{
    HU3D_MODEL *modelP = &Hu3DData[modelId];
    MBEFFECT *effP = modelP->hookData;

    if (effP->linkModelId >= 0) {
        HuSprAnimKill(EffectLinkGet(Hu3DData[modelId].hookData)->anim);
        EffectLinkGet(Hu3DData[modelId].hookData)->baseModelId = -1;
        Hu3DModelKill(effP->linkModelId);
        effP->linkModelId = -1;
    }
    HuSprAnimKill(effP->anim);
    Hu3DModelKill(modelId);
}

HU3D_MODELID MBEffectColorCreate(ANIMDATA *anim, s16 maxCnt, MBEFFECTHOOK hook, int layerNo,
                                 int sortF)
{
    int modelId = MBEffectCreate(anim, maxCnt);

    MBEffectHookSet(modelId, hook);
    Hu3DModelLayerSet(modelId, layerNo);
    if (sortF) {
        MBEffectAttrSet(modelId, MB_EFFECT_ATTR_SORT);
    }
    return modelId;
}

// Attach a second hook model drawing the same quads with another anim and per-particle colors.
void MBEffectLink(HU3D_MODELID modelId, ANIMDATA *anim, int layerOfs)
{
    MBEFFECT *effP = EFFECT_GET(modelId);
    HU3D_MODELID linkId = Hu3DHookFuncCreate(EffectLinkDraw);
    HU3D_MODEL *linkModelP = &Hu3DData[linkId];
    MBEFFECTLINK *linkP;
    s16 dataFmt;

    linkP = MBMallocNum(sizeof(MBEFFECTLINK), linkModelP->mallocNo);
    linkModelP->hookData = linkP;
    linkP->modelId = linkId;
    linkP->anim = anim;
    anim->useNum++;
    linkP->blendMode = MB_EFFECT_BLEND_ADDCOL;
    linkP->layerOfs = layerOfs;
    linkP->baseModelId = modelId;
    effP->linkModelId = linkId;
    dataFmt = linkP->anim->bmp->dataFmt & 0xF;
    if (dataFmt == 7 || dataFmt == 8) {
        linkP->colorIn[0] = GX_CC_ZERO;
        linkP->colorIn[1] = GX_CC_ONE;
        linkP->colorIn[2] = GX_CC_RASC;
        linkP->colorIn[3] = GX_CC_ZERO;
    } else {
        linkP->colorIn[0] = GX_CC_ZERO;
        linkP->colorIn[1] = GX_CC_TEXC;
        linkP->colorIn[2] = GX_CC_RASC;
        linkP->colorIn[3] = GX_CC_ZERO;
    }
    linkP->alphaIn[0] = GX_CA_ZERO;
    linkP->alphaIn[1] = GX_CA_TEXA;
    linkP->alphaIn[2] = GX_CA_RASA;
    linkP->alphaIn[3] = GX_CA_ZERO;
    linkP->color = HuMemDirectMallocNum(2, effP->num * sizeof(GXColor), linkModelP->mallocNo);
    MBEffectDispSet(modelId);
}

// Copy camera, layer and visibility of the base model onto its link model.
void MBEffectDispSet(HU3D_MODELID modelId)
{
    HU3D_MODELID linkId = ((MBEFFECT *)Hu3DData[modelId].hookData)->linkModelId;
    HU3D_MODEL *modelP = &Hu3DData[modelId];

    Hu3DModelCameraSet(linkId, modelP->cameraBit);
    Hu3DModelLayerSet(linkId, (s16)(modelP->layerNo + EffectLinkGet(Hu3DData[modelId].hookData)->layerOfs));
    if (modelP->attr & 1) {
        Hu3DModelAttrSet(linkId, 1);
    } else {
        Hu3DModelAttrReset(linkId, 1);
    }
}

// Scale a particle's four corners and translate them to its world-space position.
static inline void EffectQuadTransform(register Vec *src, register Vec *dst, register float scale,
                                       register Vec *pos)
{
    register float posXY, posZX, posYZ, scaleXY, q0, q1, q2;
    asm {
        psq_l posXY, 0(pos), 0, 0
        psq_l posYZ, 4(pos), 0, 0
        ps_merge00 scaleXY, scale, scale
        psq_l q0, 0(src), 0, 0
        ps_merge10 posZX, posYZ, posXY
        psq_l q1, 8(src), 0, 0
        psq_l q2, 16(src), 0, 0
        ps_madd q0, q0, scaleXY, posXY
        ps_madd q1, q1, scaleXY, posZX
        ps_madd q2, q2, scaleXY, posYZ
        psq_st q0, 0(dst), 0, 0
        psq_st q1, 8(dst), 0, 0
        psq_st q2, 16(dst), 0, 0
        psq_l q0, 24(src), 0, 0
        psq_l q1, 32(src), 0, 0
        psq_l q2, 40(src), 0, 0
        ps_madd q0, q0, scaleXY, posXY
        ps_madd q1, q1, scaleXY, posZX
        ps_madd q2, q2, scaleXY, posYZ
        psq_st q0, 24(dst), 0, 0
        psq_st q1, 32(dst), 0, 0
        psq_st q2, 40(dst), 0, 0
    }
}

// Zero all four corners of a hidden particle.
static inline void EffectQuadClear(register Vec *dst)
{
    register float zero = 0.0f;
    asm {
        fsubs zero, zero, zero
        stfd zero, 0(dst)
        stfd zero, 8(dst)
        stfd zero, 16(dst)
        stfd zero, 24(dst)
        stfd zero, 32(dst)
        stfd zero, 40(dst)
    }
}

// Copy a particle's four texcoord pairs as doubles.
static inline void EffectQuadStCopy(register HuVec2f *src, register HuVec2f *dst)
{
    asm {
        lfd f0, 0(src)
        lfd f1, 8(src)
        lfd f2, 16(src)
        stfd f0, 0(dst)
        lfd f0, 24(src)
        stfd f1, 8(dst)
        stfd f2, 16(dst)
        stfd f0, 24(dst)
    }
}

// Hu3D hook: run the user hook, build the visible quads, then draw them.
static void EffectDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    static Vec basePos[] = {
        { -0.5f, 0.5f, 0.0f },
        { 0.5f, 0.5f, 0.0f },
        { 0.5f, -0.5f, 0.0f },
        { -0.5f, -0.5f, 0.0f }
    };
    HuVecF *vertexP;
    MBEFFECT *effP = modelP->hookData;
    ANIMDATA *anim = effP->anim;
    int i;
    MBEFFECTDATA *dataP;
    MBEFFECTHOOK hook;
    EFFECTCOLORSORT *sortP;
    int j;
    ANIMBANK *bankP;
    ANIMFRAME *frameP;
    Vec *drawVtxP;
    BOOL rot3DF;
    BOOL sortF;
    BOOL rotZYXF;
    HuVec2f *stP;
    GXColor *linkColorP;
    int count;
    int patNo;
    float y, z, x;
    float zX, zY, zZ;
    Mtx mtxInv;
    Mtx rotMtx;
    Vec finalVtx[4];
    Vec initVtx[4];
    ROMtx basePosMtx;

    linkColorP = NULL;
    if (HmfInverseMtxF3X3(*mtx, mtxInv) == FALSE) {
        PSMTXIdentity(mtxInv);
    }
    PSMTXReorder(mtxInv, basePosMtx);
    if (Hu3DPauseF == FALSE || (modelP->attr & (1 << 21))) {
        if (effP->hook && effP->prevCounter != GlobalCounter) {
            hook = effP->hook;
            hook(modelP, effP, *mtx);
        }
    } else if (effP->prevCounter == -1) {
        return;
    }

    sortF = FALSE;
    if (effP->attr & MB_EFFECT_ATTR_SORT) {
        count = effP->num;
        zX = mtxInv[0][2];
        zY = mtxInv[1][2];
        zZ = mtxInv[2][2];
        dataP = effP->data;
        sortP = TempColorBuf;
        for (i = 0; i < count; i++, dataP++, sortP++) {
            x = dataP->pos.x;
            y = dataP->pos.y;
            z = dataP->pos.z;
            x *= zX;
            y *= zY;
            z *= zZ;
            sortP->key = x + y + z;
            sortP->index = i;
        }
        fn_80156210(TempColorBuf, count);
        sortF = TRUE;
    }

    dataP = effP->data;
    vertexP = effP->vertex;
    stP = effP->st;
    if (effP->linkModelId >= 0) {
        linkColorP = EffectLinkGet(Hu3DData[effP->modelId].hookData)->color;
    }
    PSMTXROMultVecArray(basePosMtx, basePos, initVtx, 4);
    rotZYXF = FALSE;
    rot3DF = FALSE;
    if (effP->attr & MB_EFFECT_ATTR_ROT3D) {
        rot3DF = TRUE;
    }
    if (effP->attr & MB_EFFECT_ATTR_ROTZYX) {
        rot3DF = TRUE;
        rotZYXF = TRUE;
    }
    for (i = 0; i < effP->num; i++, dataP++) {
        if (sortF) {
            dataP = &effP->data[TempColorBuf[i].index];
        }
        bankP = &anim->bank[dataP->animBank];
        frameP = &bankP->frame[dataP->animNo];
        if ((effP->attr & MB_EFFECT_ATTR_UPAUSE) && !dataP->pauseF) {
            if (Hu3DPauseF == FALSE || (modelP->attr & (1 << 21))) {
                for (j = 0; j < (s32)dataP->animSpeed * minimumVcount; j++) {
                    dataP->animTime += 1.0f;
                    if (dataP->animTime >= frameP->time) {
                        dataP->animNo++;
                        dataP->animTime -= frameP->time;
                        frameP = &bankP->frame[dataP->animNo];
                        if (dataP->animNo >= bankP->timeNum || frameP->time == -1) {
                            if (!(effP->attr & MB_EFFECT_ATTR_LOOP)) {
                                dataP->dispF = FALSE;
                                dataP->pauseF = TRUE;
                                dataP->animNo = bankP->timeNum - 1;
                            } else {
                                dataP->animNo = 0;
                            }
                        }
                    }
                }
                dataP->animTime += dataP->animSpeed * minimumVcount - j;
                if (dataP->animTime >= frameP->time) {
                    dataP->animNo++;
                    dataP->animTime -= frameP->time;
                    frameP = &bankP->frame[dataP->animNo];
                    if (dataP->animNo >= bankP->timeNum || frameP->time == -1) {
                        if (!(effP->attr & MB_EFFECT_ATTR_LOOP)) {
                            dataP->dispF = FALSE;
                            dataP->pauseF = TRUE;
                            dataP->animNo = bankP->timeNum - 1;
                        } else {
                            dataP->animNo = 0;
                        }
                    }
                }
            }
        }
        patNo = anim->bank[dataP->animBank].frame[dataP->animNo].pat;
        if (dataP->scale && (dataP->cameraBit & Hu3DCameraBit) && dataP->dispF) {
            if (!rot3DF) {
                if (dataP->rot.z == 0.0f) {
                    PSMTXROMultVecArray(basePosMtx, &effP->animVtx[patNo * 4], finalVtx, 4);
                } else {
                    static Vec basePos[] = {
                        { -0.5f, 0.5f, 0.0f },
                        { 0.5f, 0.5f, 0.0f },
                        { 0.5f, -0.5f, 0.0f },
                        { -0.5f, -0.5f, 0.0f }
                    };

                    MBMtxRotAxisDeg(rotMtx, 'Z', dataP->rot.z);
                    PSMTXMultVecArray(rotMtx, &effP->animVtx[patNo * 4], basePos, 4);
                    PSMTXROMultVecArray(basePosMtx, basePos, finalVtx, 4);
                }
                drawVtxP = finalVtx;
            } else if (rotZYXF) {
                MBMtxRotZYX(rotMtx, dataP->rot.x, dataP->rot.y, dataP->rot.z);
                PSMTXMultVecArray(rotMtx, &effP->animVtx[patNo * 4], finalVtx, 4);
                drawVtxP = finalVtx;
            } else {
                MBMtxRot(rotMtx, dataP->rot.x, dataP->rot.y, dataP->rot.z);
                PSMTXMultVecArray(rotMtx, &effP->animVtx[patNo * 4], finalVtx, 4);
                drawVtxP = finalVtx;
            }
            EffectQuadTransform(drawVtxP, vertexP, dataP->scale, &dataP->pos);
        } else {
            EffectQuadClear(vertexP);
        }
        vertexP += 4;
        EffectQuadStCopy(&effP->animSt[patNo * 4], stP);
        stP += 4;
        ((GXColor *)effP->color)[i] = dataP->color;
        if (linkColorP) {
            *linkColorP++ = dataP->linkColor;
        }
    }

    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, effP->alphaIn[0], effP->alphaIn[1], effP->alphaIn[2],
                    effP->alphaIn[3]);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP,
                  GX_AF_NONE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetArray(GX_VA_POS, effP->vertex, sizeof(HuVecF));
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetArray(GX_VA_CLR0, effP->color, sizeof(GXColor));
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetArray(GX_VA_TEX0, effP->st, sizeof(HuVec2f));
    GXSetCullMode(GX_CULL_NONE);
    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    if (effP->linkModelId >= 0) {
        PSMTXCopy(*mtx, EffectLinkGet(Hu3DData[effP->modelId].hookData)->mtx);
    }
    if (shadowModelDrawF) {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ONE, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    } else {
        GXSetTevColorIn(GX_TEVSTAGE0, effP->colorIn[0], effP->colorIn[1], effP->colorIn[2],
                        effP->colorIn[3]);
        if (modelP->attr & (1 << 1)) {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        } else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
    }
    GXSetTevColor(GX_TEVREG0, effP->tevColor[0]);
    GXSetTevColor(GX_TEVREG1, effP->tevColor[1]);
    {
        int blendMode = effP->blendMode;
        if (effP->attr & MB_EFFECT_ATTR_ADDCOL) {
            blendMode = MB_EFFECT_BLEND_ADDCOL;
        }
        switch (blendMode) {
            case MB_EFFECT_BLEND_NORMAL:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
                break;
            case MB_EFFECT_BLEND_ADDCOL:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
                break;
            case MB_EFFECT_BLEND_INVCOL:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVDSTCLR, GX_LO_NOOP);
                break;
        }
    }
    HuSprTexLoad(effP->anim, 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    DCFlushRangeNoSync(effP->vertex, effP->num * sizeof(HuVecF) * 4);
    DCFlushRangeNoSync(effP->st, effP->num * sizeof(HuVec2f) * 4);
    if (effP->linkModelId >= 0) {
        DCFlushRangeNoSync(EffectLinkGet(Hu3DData[effP->modelId].hookData)->color,
                           effP->num * sizeof(GXColor));
    }
    DCFlushRange(effP->color, effP->num * sizeof(GXColor));
    GXCallDisplayList(effP->dl, effP->dlSize);
    totalPolyCnt += effP->num;
    if (!shadowModelDrawF) {
        if (!(effP->attr & MB_EFFECT_ATTR_STOPCNT) && Hu3DPauseF == FALSE) {
            effP->count++;
        }
        if (effP->prevCount != 0 && effP->prevCount <= effP->count) {
            if (effP->attr & MB_EFFECT_ATTR_LOOP) {
                effP->count = 0;
            } else {
                effP->count = effP->prevCount;
            }
        }
        effP->prevCounter = GlobalCounter;
    }
}

// Hu3D hook of the link model: draws the base model's quads with its own anim and colors.
static void EffectLinkDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    MBEFFECT *effP;
    MBEFFECTLINK *linkP = modelP->hookData;

    effP = Hu3DData[linkP->baseModelId].hookData;

    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, linkP->alphaIn[0], linkP->alphaIn[1], linkP->alphaIn[2],
                    linkP->alphaIn[3]);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP,
                  GX_AF_NONE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetArray(GX_VA_POS, effP->vertex, sizeof(HuVecF));
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetArray(GX_VA_CLR0, linkP->color, sizeof(GXColor));
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetArray(GX_VA_TEX0, effP->st, sizeof(HuVec2f));
    GXSetCullMode(GX_CULL_NONE);
    GXLoadPosMtxImm(linkP->mtx, GX_PNMTX0);
    if (shadowModelDrawF) {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ONE, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    } else {
        GXSetTevColorIn(GX_TEVSTAGE0, linkP->colorIn[0], linkP->colorIn[1], linkP->colorIn[2],
                        linkP->colorIn[3]);
        if ((modelP->attr & (1 << 1)) != 0) {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        } else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
    }
    GXSetTevColor(GX_TEVREG0, linkP->tevColor[0]);
    GXSetTevColor(GX_TEVREG1, linkP->tevColor[1]);
    {
        int blendMode = linkP->blendMode;
        if (linkP->attr & MB_EFFECT_ATTR_ADDCOL) {
            blendMode = MB_EFFECT_BLEND_ADDCOL;
        }
        switch (blendMode) {
            case MB_EFFECT_BLEND_NORMAL:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
                break;
            case MB_EFFECT_BLEND_ADDCOL:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
                break;
            case MB_EFFECT_BLEND_INVCOL:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVDSTCLR, GX_LO_NOOP);
                break;
        }
    }
    HuSprTexLoad(linkP->anim, 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    GXCallDisplayList(effP->dl, effP->dlSize);
    totalPolyCnt += effP->num;
}

static float baseScale[] = { 1.0f, 0.9f, 0.7f, 0.5f, 0.5f, 0.7f, 0.9f, 1.0f };

void MBEffectHookSet(HU3D_MODELID modelId, MBEFFECTHOOK hook)
{
    HU3D_MODEL *modelP = &Hu3DData[modelId];
    MBEFFECT *effP = modelP->hookData;
    effP->hook = hook;
}

void MBEffectAttrSet(HU3D_MODELID modelId, u8 attr)
{
    HU3D_MODEL *modelP = &Hu3DData[modelId];
    MBEFFECT *effP = modelP->hookData;
    effP->attr |= attr;
}

void MBEffectAttrReset(HU3D_MODELID modelId, u8 attr)
{
    HU3D_MODEL *modelP = &Hu3DData[modelId];
    MBEFFECT *effP = modelP->hookData;
    effP->attr = (u8)(effP->attr & ~attr);
}

// Show or hide the model and its link model.
void MBEffectDispSet2(HU3D_MODELID modelId, int hideF)
{
    MBEFFECT *effP = Hu3DData[modelId].hookData;

    if (hideF) {
        Hu3DModelAttrReset(modelId, 1);
        if (effP->linkModelId >= 0) {
            Hu3DModelAttrReset(effP->linkModelId, 1);
        }
    } else {
        Hu3DModelAttrSet(modelId, 1);
        if (effP->linkModelId >= 0) {
            Hu3DModelAttrSet(effP->linkModelId, 1);
        }
    }
}

// Sum the frame durations of one animation bank.
int MBEffectUnkTotalGet(ANIMDATA *anim, int bankNo)
{
    int i;
    int total = 0;
    ANIMBANK *bank = &anim->bank[bankNo];

    for (i = 0; i < bank->timeNum; i++) {
        ANIMFRAME *frame = &bank->frame[i];
        total += frame->time;
    }
    return total;
}

// Create an effect model driven by an emitter (EffectManFunc).
HU3D_MODELID MBEffectManCreate(ANIMDATA *anim, s16 maxCnt, HU3D_PARMAN_PARAM *param)
{
    HU3D_MODELID modelId;
    MBEFFECT *effP;
    HU3D_MODEL *modelP;
    MBEFFECTMAN *manP;
    HU3D_PARMAN *parManP;
    s16 i;
    MBEFFECTDATA *dataP;

    modelId = MBEffectCreate(anim, maxCnt);
    modelP = &Hu3DData[modelId];
    effP = modelP->hookData;
    manP = MBMallocNum(sizeof(MBEFFECTMAN), modelP->mallocNo);
    memcpy(manP, effP, sizeof(MBEFFECT));
    HuMemDirectFree(effP);
    modelP->hookData = manP;
    MBEffectHookSet(modelId, EffectManFunc);
    dataP = manP->effect.data;
    for (i = 0; i < manP->effect.num; i++, dataP++) {
        dataP->scale = 0.0f;
    }
    parManP = &manP->parMan;
    parManP->modelId = modelId;
    parManP->param = param;
    parManP->attr = 0;
    parManP->pos.x = parManP->pos.y = parManP->pos.z = 0.0f;
    parManP->vec.x = 0.0f;
    parManP->vec.y = 1.0f;
    parManP->vec.z = 1.0f;
    parManP->vacuum.x = 0.0f;
    parManP->vacuum.y = 0.0f;
    parManP->vacuum.z = 0.0f;
    parManP->vacuumSpeed = 1.0f;
    parManP->accel = 0.0f;
    parManP->timeLimit = 0;
    return modelId;
}

void MBEffectManKill(HU3D_MODELID modelId)
{
    MBEffectKill((HU3D_MODELID)modelId); // MATCH HACK
}

void MBEffectExBlendModeSet(HU3D_MODELID modelId, int blendMode)
{
    HU3D_MODEL *modelP = &Hu3DData[modelId];
    MBEFFECT *effP = modelP->hookData;
    effP->blendMode = (u8)blendMode;
}

void MBEffectManPosSet(int modelId, float x, float y, float z)
{
    Hu3DModelPosSet(modelId, x, y, z);
}

void MBEffectManVecSet(HU3D_MODELID modelId, float x, float y, float z)
{
    HU3D_MODEL *modelP = &Hu3DData[modelId];
    MBEFFECTMAN *manP = modelP->hookData;
    manP->parMan.vec.x = x;
    manP->parMan.vec.y = y;
    manP->parMan.vec.z = z;
}

// Set the launch direction from the Z axis of an Euler rotation.
void MBEffectManRotSet(HU3D_MODELID modelId, float rotX, float rotY, float rotZ)
{
    HU3D_MODEL *modelP = &Hu3DData[modelId];
    MBEFFECTMAN *manP = modelP->hookData;
    Mtx rotMtx;

    MBMtxRot(rotMtx, rotX, rotY, rotZ);
    manP->parMan.vec.x = rotMtx[0][2];
    manP->parMan.vec.y = rotMtx[1][2];
    manP->parMan.vec.z = rotMtx[2][2];
}

void MBEffectManAttrSet(HU3D_MODELID modelId, s32 attr)
{
    HU3D_MODEL *modelP = &Hu3DData[modelId];
    MBEFFECTMAN *manP = modelP->hookData;
    manP->parMan.attr = (s16)(manP->parMan.attr | attr);
}

void MBEffectManAttrReset(HU3D_MODELID modelId, s32 attr)
{
    HU3D_MODEL *modelP = &Hu3DData[modelId];
    MBEFFECTMAN *manP = modelP->hookData;
    manP->parMan.attr = (s16)(manP->parMan.attr & ~attr);
}

// Emitter hook: spawn free slots, integrate motion, blend colors and retire particles.
// Copy a vector through the FPRs (paired 8-byte + 4-byte load/store).
static inline void EffectVecCopy(register const HuVecF *src, register HuVecF *dst)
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

static void EffectManFunc(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx)
{
    MBEFFECTMAN *manP = (MBEFFECTMAN *)effP;
    HU3D_PARMAN *parManP = &manP->parMan;
    MBEFFECTDATA *dataP;
    MBEFFECTDATA *dataEnd;
    GXColor *colorStart;
    GXColor *colorEnd;
    Vec vacuumAccel;
    Vec vacuumDist;
    Vec vecDir;
    Vec vel;
    Vec dir;
    Vec up;
    float c;
    float s;
    float angleStart;
    float upRot;
    float accelVal;
    float rot;
    float weight;
    s16 colorIdx;
    s16 circleIdx;
    s16 i;
    HU3D_PARMAN_PARAM *param = parManP->param;

    if (Hu3DPauseF == FALSE || (modelP->attr & (1 << 21))) {
        dataP = effP->data;
        if (parManP->attr & (1 << 10)) {
            accelVal = param->accelRange * 0.9
                + EffectRandMod((u32)param->accelRange * 0.1 * 1000.0) / 1000.0f;
        } else if (parManP->attr & (1 << 11)) {
            accelVal = param->accelRange * 0.7
                + EffectRandMod((u32)param->accelRange * 0.3 * 1000.0) / 1000.0f;
        } else {
            accelVal = param->accelRange;
        }
        parManP->accel += accelVal;
        circleIdx = 0;
        dataEnd = &effP->data[effP->num];
        if (parManP->attr & (1 << 8)) {
            angleStart = EffectRandMod((u32)(360.0f / param->accelRange) * 100) / 100;
        }
        if (parManP->accel >= 1.0f && !(parManP->attr & (1 << 0))) {
            for (; dataP < dataEnd; dataP++) {
                if (!dataP->activeF) {
                    float scale;
                    dataP->activeF = TRUE;
                    scale = param->scaleBase;
                    if (parManP->attr & (1 << 4)) {
                        scale = scale * 0.9 + EffectRandMod((u32)(scale * 0.1 * 1000.0)) / 1000.0f;
                    } else if (parManP->attr & (1 << 5)) {
                        scale = scale * 0.7 + EffectRandMod((u32)(scale * 0.3 * 1000.0)) / 1000.0f;
                    }
                    dataP->scaleBase = scale;
                    dataP->scale = scale;
                    vel.x = EffectRandMod((u32)(param->scaleRange * 2.0f)) - param->scaleRange;
                    vel.y = EffectRandMod((u32)(param->scaleRange * 2.0f)) - param->scaleRange;
                    vel.z = EffectRandMod((u32)(param->scaleRange * 2.0f)) - param->scaleRange;
                    if (vel.x == 0.0f && vel.y == 0.0f && vel.z == 0.0f) {
                        vel.z = 1.0f;
                    }
                    PSVECNormalize(&vel, &vel);
                    PSVECScale(&vel, &vel, param->scaleRange);
                    EffectVecCopy(&vel, &dataP->pos);
                    PSVECNormalize(&parManP->vec, &vecDir);
                    if (parManP->attr & (1 << 8)) {
                        upRot = angleStart + (360.0f / param->accelRange) * circleIdx;
                        rot = param->angleRange;
                    } else {
                        upRot = EffectRandMod(360);
                        if (param->angleRange) {
                            rot = EffectRandMod((u32)param->angleRange);
                        } else {
                            rot = 0.0f;
                        }
                    }
                    if (vecDir.x * vecDir.x < 0.000001 && vecDir.z * vecDir.z < 0.000001) {
                        up.x = 1.0f;
                        up.y = up.z = 0.0f;
                    } else {
                        if (vecDir.y * vecDir.y > 0.000001) {
                            dir.x = vecDir.x;
                            dir.y = 0.0f;
                            dir.z = vecDir.z;
                        } else {
                            dir.x = vecDir.x;
                            dir.y = 1.0f;
                            dir.z = vecDir.z;
                        }
                        PSVECCrossProduct(&dir, &vecDir, &up);
                    }
                    if (up.x == 0.0f && up.y == 0.0f && up.z == 0.0f) {
                        up.z = 1.0f;
                    }
                    PSVECNormalize(&up, &up);
                    s = MBSinDeg(upRot);
                    c = MBCosDeg(upRot);
                    dir.x = up.x * (vecDir.x * vecDir.x + c * (1.0f - vecDir.x * vecDir.x))
                        + up.y * (vecDir.x * vecDir.y * (1.0f - c) - vecDir.z * s)
                        + up.z * (vecDir.x * vecDir.z * (1.0f - c) + vecDir.y * s);
                    dir.y = up.x * (vecDir.x * vecDir.y * (1.0f - c) + vecDir.z * s)
                        + up.y * (vecDir.y * vecDir.y + c * (1.0f - vecDir.y * vecDir.y))
                        + up.z * (vecDir.y * vecDir.z * (1.0f - c) - vecDir.x * s);
                    dir.z = up.x * (vecDir.x * vecDir.z * (1.0f - c) - vecDir.y * s)
                        + up.y * (vecDir.y * vecDir.z * (1.0f - c) + vecDir.x * s)
                        + up.z * (vecDir.z * vecDir.z + c * (1.0f - vecDir.z * vecDir.z));
                    PSVECCrossProduct(&dir, &vecDir, &up);
                    s = MBSinDeg(rot);
                    c = MBCosDeg(rot);
                    dir.x = vecDir.x * (up.x * up.x + c * (1.0f - up.x * up.x))
                        + vecDir.y * (up.x * up.y * (1.0f - c) - up.z * s)
                        + vecDir.z * (up.x * up.z * (1.0f - c) + up.y * s);
                    dir.y = vecDir.x * (up.x * up.y * (1.0f - c) + up.z * s)
                        + vecDir.y * (up.y * up.y + c * (1.0f - up.y * up.y))
                        + vecDir.z * (up.y * up.z * (1.0f - c) - up.x * s);
                    dir.z = vecDir.x * (up.x * up.z * (1.0f - c) - up.y * s)
                        + vecDir.y * (up.y * up.z * (1.0f - c) + up.x * s)
                        + vecDir.z * (up.z * up.z + c * (1.0f - up.z * up.z));
                    if (dir.x == 0.0f && dir.y == 0.0f && dir.z == 0.0f) {
                        dir.z = 1.0f;
                    }
                    PSVECNormalize(&dir, &dir);
                    s = param->speedBase;
                    if (parManP->attr & (1 << 1)) {
                        s = s * 0.9 + EffectRandMod((u32)(s * 0.1 * 1000.0)) / 1000.0f;
                    } else if (parManP->attr & (1 << 2)) {
                        s = s * 0.7 + EffectRandMod((u32)(s * 0.3 * 1000.0)) / 1000.0f;
                    } else if (parManP->attr & (1 << 3)) {
                        s = EffectRandMod((u32)(s * 1000.0f)) / 1000.0f;
                    }
                    PSVECScale(&dir, (Vec *)&dataP->vel, s);
                    dataP->accel = *(HuVecF *)&param->gravity;
                    dataP->speedDecay = param->speedDecay;
                    if (parManP->attr & (1 << 12)) {
                        dataP->colorIdx = colorIdx = parManP->color;
                    } else {
                        dataP->colorIdx = colorIdx = EffectRandMod(param->colorNum);
                    }
                    dataP->color = param->colorStart[colorIdx];
                    dataP->time = 0;
                    parManP->accel -= 1.0f;
                    circleIdx++;
                    if (parManP->accel <= 0.0f) break;
                }
            }
        }
        parManP->accel = 0.0f;
        if (parManP->timeLimit != 0) {
            parManP->timeLimit--;
            if (parManP->timeLimit == 0) {
                parManP->attr |= (1 << 0);
            }
        }
        if (Hu3DPauseF == FALSE || (modelP->attr & (1 << 21))) {
            dataP = effP->data;
            for (i = 0; i < effP->num; i++, dataP++) {
                if (dataP->activeF) {
                    param = parManP->param;
                    if (parManP->attr & (1 << 6)) {
                        dataP->scale = dataP->scaleBase * baseScale[(parManP->jitterNo + i) & 7];
                    } else {
                        dataP->scale = dataP->scaleBase;
                    }
                    if (!(parManP->attr & (1 << 7))) {
                        PSVECAdd((Vec *)&dataP->pos, (Vec *)&dataP->vel, (Vec *)&dataP->pos);
                        PSVECAdd((Vec *)&dataP->pos, (Vec *)&dataP->accel, (Vec *)&dataP->pos);
                        PSVECScale((Vec *)&dataP->vel, (Vec *)&dataP->vel, dataP->speedDecay);
                        PSVECAdd(&param->gravity, (Vec *)&dataP->accel, (Vec *)&dataP->accel);
                        if (parManP->attr & (1 << 9)) {
                            PSVECSubtract(&parManP->vacuum, (Vec *)&dataP->pos, &vacuumAccel);
                            if (vacuumAccel.x == 0.0f && vacuumAccel.y == 0.0f &&
                                vacuumAccel.z == 0.0f) {
                                vacuumAccel.z = 1.0f;
                            }
                            PSVECNormalize(&vacuumAccel, &vacuumAccel);
                            PSVECScale(&vacuumAccel, &vacuumAccel, parManP->vacuumSpeed);
                            PSVECAdd(&vacuumAccel, (Vec *)&dataP->accel, (Vec *)&dataP->accel);
                            PSVECAdd((Vec *)&dataP->vel, (Vec *)&dataP->accel, &vacuumAccel);
                            PSVECSubtract(&parManP->vacuum, (Vec *)&dataP->pos, &vacuumDist);
                            if (PSVECSquareMag(&vacuumDist) <= PSVECSquareMag(&vacuumAccel)) {
                                dataP->scale = 0.0f;
                                continue;
                            }
                        }
                        dataP->scaleBase *= param->scaleDecay;
                        weight = (float)dataP->time / param->maxTime;
                        if (weight > 1.0f) {
                            weight = 1.0f;
                        }
                        colorIdx = (s16)dataP->colorIdx;
                        colorStart = &param->colorStart[colorIdx];
                        colorEnd = &param->colorEnd[colorIdx];
                        dataP->color.r = colorStart->r + weight * (colorEnd->r - colorStart->r);
                        dataP->color.g = colorStart->g + weight * (colorEnd->g - colorStart->g);
                        dataP->color.b = colorStart->b + weight * (colorEnd->b - colorStart->b);
                        dataP->color.a = colorStart->a + weight * (colorEnd->a - colorStart->a);
                        if (dataP->scale < 0.01 || dataP->time >= param->maxTime) {
                            dataP->activeF = FALSE;
                            dataP->scale = 0.0f;
                        }
                        dataP->time++;
                    }
                }
            }
            parManP->jitterNo++;
        }
    }
}
