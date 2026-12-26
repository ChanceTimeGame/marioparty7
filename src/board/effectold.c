// Board fade overlay and confetti effects (older effect unit, split before effect.c).
#pragma optimization_level 4
#include "dolphin.h"
#include "dolphin/os/OSFastCast.h"
#include "game/disp.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"

typedef s16 MBMODELID;

extern OMOBJMAN *MBObjMan;

extern BOOL MBKillCheck(void);
extern s32 MBBoardDataNumGet(s32 dataNum);
extern MBMODELID MBModelCreate(s32 dataNum, void *motionTbl, BOOL cameraF);
extern void MBModelKill(MBMODELID id);
extern void MBModelLayerSet(MBMODELID id, s32 layer);
extern void MBModelDispSet(MBMODELID id, BOOL dispF);
extern HU3D_MODELID MBModelIDGet(MBMODELID id);
extern u32 MBRandMod(u32 range);
#define RANDF() ((float)MBRandMod(0x10000000) * (1.0f / 268435456.0f))
extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);
extern void MBMtxRotAxisDeg(Mtx mtx, char axis, float deg);

static OMOBJ *ConfettiEffObj;
static OMOBJ *FadeEffObj;

void MBEffectOldInit(void)
{
    FadeEffObj = NULL;
    ConfettiEffObj = NULL;
}

void MBEffectOldClose(void) { }

typedef struct fadeEffWork_s {
    /* 0x4C */ unsigned killF : 1; // Fade task removes itself on next update.
    /* 0x4C */ unsigned pauseF : 1; // Fade reached target alpha and stopped.
    /* 0x4D */ u8 targetAlpha; // Overlay alpha at fade-in completion.
    /* 0x4E */ s16 time; // Remaining delay in updates.
    /* 0x50 */ s16 maxTime; // Initial fade duration in updates.
    /* 0x52 */ HU3D_MODELID modelId; // Hu3D hook model that draws the overlay.
    /* 0x54 */ GXColor color; // Overlay color; alpha is animated.
    /* 0x58 */ float alphaStep; // Alpha change per update.
} FADEEFFWORK;

static void FadeUpdate(OMOBJ *obj);
static void FadeDraw(HU3D_MODEL *modelP, Mtx *mtx);

void MBEffFadeOutSet(s16 maxTime)
{
    FADEEFFWORK *work;
    float maxTimeFloat;
    if (!FadeEffObj) {
        return;
    }
    if (maxTime <= 0) {
        maxTime = 1;
    }
    work = (FADEEFFWORK *)&FadeEffObj->work[0];
    work->maxTime = maxTime;
    OSs16tof32(&maxTime, &maxTimeFloat);
    work->alphaStep = -work->color.a / maxTimeFloat;
    work->pauseF = FALSE;
    work->time = work->maxTime;
}

void MBEffFadeCreate(s16 maxTime, u8 targetAlpha)
{
    FADEEFFWORK *work;
    if (FadeEffObj) {
        work = (FADEEFFWORK *)&FadeEffObj->work[0];
        work->killF = TRUE;
        while (FadeEffObj) {
            HuPrcVSleep();
        }
    }
    FadeEffObj = omAddObjEx(MBObjMan, 32000, 0, 0, -1, FadeUpdate);
    omSetStatBit(FadeEffObj, (1 << 5) | (1 << 7));
    if (maxTime <= 0) {
        maxTime = 1;
    }
    work = (FADEEFFWORK *)&FadeEffObj->work[0];
    work->killF = FALSE;
    work->pauseF = FALSE;
    work->color.r = 0;
    work->color.g = 0;
    work->color.b = 0;
    work->color.a = 0;
    work->targetAlpha = targetAlpha;
    work->alphaStep = (float)(targetAlpha - work->color.a) / maxTime;
    work->time = maxTime;
    work->maxTime = maxTime;
    work->modelId = Hu3DHookFuncCreate(FadeDraw);
    Hu3DModelCameraSet(work->modelId, (1 << 2));
    Hu3DModelLayerSet(work->modelId, 1);
}

BOOL MBEffFadeDoneCheck(void)
{
    FADEEFFWORK *work;
    if (!FadeEffObj) {
        return TRUE;
    }
    work = (FADEEFFWORK *)&FadeEffObj->work[0];
    return work->pauseF ? TRUE : FALSE;
}

void MBEffFadeCameraSet(u16 cameraBit)
{
    if (FadeEffObj) {
        FADEEFFWORK *work = (FADEEFFWORK *)&FadeEffObj->work[0];
        Hu3DModelCameraSet(work->modelId, cameraBit);
    }
}

BOOL MBEffFadeCheck(void)
{
    return FadeEffObj != NULL ? FALSE : TRUE;
}

static void FadeUpdate(OMOBJ *obj)
{
    FADEEFFWORK *work = (FADEEFFWORK *)&obj->work[0];
    float overlayAlpha;
    if (work->killF || MBKillCheck()) {
        if (work->modelId != -1) {
            Hu3DModelKill(work->modelId);
        }
        FadeEffObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (work->pauseF) {
        return;
    }
    OSu8tof32(&work->color.a, &overlayAlpha);
    overlayAlpha += work->alphaStep;
    OSf32tou8(&overlayAlpha, &work->color.a);
    if (work->time > 0) {
        work->time--;
        return;
    }
    if (work->alphaStep > 0) {
        work->pauseF = TRUE;
        work->color.a = work->targetAlpha;
    } else {
        work->killF = TRUE;
    }
}

static void FadeDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    static GXColor colorN = { 255, 255, 255, 255 };
    Mtx44 proj;
    Mtx modelview;
    float x1, x2, y1, y2;
    FADEEFFWORK *work;
    if (!FadeEffObj) {
        return;
    }
    work = (FADEEFFWORK *)&FadeEffObj->work[0];
    x1 = 0.0f;
    x2 = HU_FB_WIDTH;
    y1 = 0.0f;
    y2 = HU_FB_HEIGHT;
    MTXOrtho(proj, y1, y2, x1, x2, 0, 10);
    GXSetProjection(proj, GX_ORTHOGRAPHIC);
    MTXIdentity(modelview);
    GXLoadPosMtxImm(modelview, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetViewport(0, 0, x2, 1.0f + y2, 0, 1);
    GXSetScissor(0, 0, x2, 1.0f + y2);
    GXClearVtxDesc();
    GXSetChanMatColor(GX_COLOR0A0, work->color);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_U16, 0);
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2u16(x1, y1);
    GXPosition2u16(x2, y1);
    GXPosition2u16(x2, y2);
    GXPosition2u16(x1, y2);
    GXEnd();
    GXSetChanMatColor(GX_COLOR0A0, colorN);
}

typedef struct confettiEffData_s {
    /* 0x00 */ s16 time; // Remaining lifetime in updates; -1 marks an unused slot.
    /* 0x02 */ u8 alpha; // Opacity, 0 to 255.
    /* 0x03 */ u8 ambNo; // Index into the six-color ambient palette.
    /* 0x04 */ HuVecF pos; // World position.
    /* 0x10 */ HuVecF rot; // X/Y/Z rotation in degrees.
    /* 0x1C */ HuVecF vel; // Per-update movement.
    /* 0x28 */ HuVecF rotVel; // Per-update rotation change in degrees.
} CONFETTIEFFDATA;

typedef struct confettiEffWork_s {
    /* 0x4C */ unsigned killF : 1; // Clean up on next update.
    /* 0x4C */ unsigned pauseF : 1; // Stop emission, clean up once pieces expire.
    /* 0x4D */ s8 addNum; // Pieces emitted per update, ramps up to five.
    /* 0x4E */ s8 time; // Updates elapsed toward the next ramp step.
    /* 0x4F */ s8 delay; // Update interval for the ramp.
    /* 0x50 */ s16 maxCnt; // Particle array capacity.
    /* 0x52 */ MBMODELID modelId; // Board model used for each piece.
    /* 0x54 */ HU3D_MODELID hookMdlId; // Hu3D hook model for rendering.
    /* 0x58 */ CONFETTIEFFDATA *data; // Particle array.
} CONFETTIEFFWORK;

static void ConfettiEffExec(OMOBJ *obj);
static void ConfettiEffAdd(OMOBJ *obj);
static void ConfettiEffUpdate(OMOBJ *obj);
static void ConfettiEffDraw(HU3D_MODEL *modelP, Mtx *mtx);

void MBEffConfettiReset(void);

void MBEffConfettiCreate(HuVecF *origin, s16 maxCnt, float radialSpread)
{
    CONFETTIEFFWORK *work;
    OMOBJ *obj;
    int i;
    CONFETTIEFFDATA *data;
    if (ConfettiEffObj) {
        MBEffConfettiReset();
        HuPrcSleep(17);
    }
    ConfettiEffObj = obj = omAddObjEx(MBObjMan, 257, 0, 0, -1, ConfettiEffExec);
    work = (CONFETTIEFFWORK *)&obj->work[0];
    work->killF = FALSE;
    work->pauseF = FALSE;
    work->maxCnt = maxCnt;
    work->addNum = 1;
    work->time = 0;
    work->delay = 10;
    work->hookMdlId = Hu3DHookFuncCreate(ConfettiEffDraw);
    Hu3DModelCameraSet(work->hookMdlId, (1 << 0));
    work->data = HuMemDirectMallocNum(HEAP_HEAP, work->maxCnt * sizeof(CONFETTIEFFDATA), 0x10000000);
    obj->trans.x = origin->x;
    obj->trans.y = origin->y;
    obj->trans.z = origin->z;
    obj->rot.x = radialSpread;
    work->modelId = MBModelCreate(MBBoardDataNumGet(0x80002), NULL, FALSE);
    MBModelLayerSet(work->modelId, 5);
    MBModelDispSet(work->modelId, FALSE);
    for (data = work->data, i = 0; i < work->maxCnt; i++, data++) {
        data->time = -1;
    }
}

void MBEffConfettiKill(void)
{
    if (ConfettiEffObj) {
        ((CONFETTIEFFWORK *)&ConfettiEffObj->work[0])->killF = TRUE;
    }
}

void MBEffConfettiReset(void)
{
    CONFETTIEFFWORK *work;
    int i;
    CONFETTIEFFDATA *data;
    if (!ConfettiEffObj) {
        return;
    }
    work = (CONFETTIEFFWORK *)&ConfettiEffObj->work[0];
    work->pauseF = TRUE;
    for (data = work->data, i = 0; i < work->maxCnt; i++, data++) {
        if (data->time != -1 && data->time > 16) {
            data->time = 16;
        }
    }
}

static void ConfettiEffExec(OMOBJ *obj)
{
    CONFETTIEFFWORK *work = (CONFETTIEFFWORK *)&obj->work[0];
    if (work->killF || MBKillCheck()) {
        MBModelKill(work->modelId);
        Hu3DModelKill(work->hookMdlId);
        HuMemDirectFree(work->data);
        ConfettiEffObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    ConfettiEffAdd(obj);
    ConfettiEffUpdate(obj);
}

static void ConfettiEffAdd(OMOBJ *obj)
{
    CONFETTIEFFWORK *work = (CONFETTIEFFWORK *)&obj->work[0];
    int j, i;
    CONFETTIEFFDATA *data;
    if (work->pauseF) {
        return;
    }
    if (work->addNum < 5) {
        if (work->time++ > work->delay) {
            work->time = 0;
            work->addNum++;
        }
    }
    for (j = 0; j < work->addNum; j++) {
        float angle;
        for (data = work->data, i = 0; i < work->maxCnt; i++, data++) {
            if (data->time == -1) {
                break;
            }
        }
        if (i == work->maxCnt) {
            break;
        }
        data->time = MBRandMod(60) + 120;
        angle = RANDF() * 360;
        data->pos.x = (obj->rot.x * MBSinDeg(angle)) + obj->trans.x;
        data->pos.y = obj->trans.y;
        data->pos.z = (obj->rot.x * MBCosDeg(angle)) + obj->trans.z;
        data->vel.x = (RANDF() - 0.5f) * 2;
        data->vel.y = -6.533334f * RANDF();
        data->vel.z = (RANDF() - 0.5f) * 2;
        data->rotVel.x = 8.0f + ((RANDF() - 0.5f) * 20.0f);
        data->rotVel.y = 8.0f + ((RANDF() - 0.5f) * 20.0f);
        data->rotVel.z = 8.0f + ((RANDF() - 0.5f) * 20.0f);
        data->rot.x = 0;
        data->rot.y = 0;
        data->rot.z = 0;
        data->alpha = 255;
        data->ambNo = MBRandMod(6);
    }
}

static void ConfettiEffUpdate(OMOBJ *obj)
{
    int i;
    BOOL noKillF = FALSE;
    CONFETTIEFFDATA *data;
    CONFETTIEFFWORK *work = (CONFETTIEFFWORK *)&obj->work[0];

    for (data = work->data, i = 0; i < work->maxCnt; i++, data++) {
        if (data->time == -1) {
            continue;
        }
        if (data->time <= 0) {
            data->time = -1;
            continue;
        }
        data->time--;
        data->pos.x += data->vel.x;
        data->pos.y += data->vel.y;
        data->pos.z += data->vel.z;
        data->rot.x += data->rotVel.x;
        data->rot.y += data->rotVel.y;
        data->rot.z += data->rotVel.z;
        if (data->time < 16) {
            if (data->alpha >= 15) {
                data->alpha -= 15;
            } else {
                data->alpha = 0;
            }
        }
        if (!noKillF) {
            noKillF = TRUE;
        }
    }
    if (noKillF == FALSE && work->pauseF) {
        work->killF = TRUE;
    }
}

static void ConfettiEffDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    static HuVecF ambTbl[6] = {
        { 0.1, 0.4, 1 },
        { 0.2, 1, 0.1 },
        { 0.3, 1, 1 },
        { 1, 0.2, 0.1 },
        { 1, 0.2, 0.8 },
        { 1, 8, 0.3 } // Green ambient of 8.0 is in the original data.
    };
    if (!ConfettiEffObj || MBKillCheck()) {
        return;
    } else {
        CONFETTIEFFWORK *work = (CONFETTIEFFWORK *)&ConfettiEffObj->work[0];
        HU3D_MODEL *modelDataP = &Hu3DData[MBModelIDGet(work->modelId)];
        int i;
        CONFETTIEFFDATA *data;
        if (!modelDataP->hsf) {
            return;
        }
        for (data = work->data, i = 0; i < work->maxCnt; i++, data++) {
            Mtx final, temp;
            float ambR, ambG, ambB, tpLvl;
            if (data->time == -1) {
                continue;
            }
            MBMtxRotAxisDeg(temp, 'z', data->rot.z);
            MBMtxRotAxisDeg(final, 'x', data->rot.x);
            MTXConcat(temp, final, final);
            MBMtxRotAxisDeg(temp, 'y', data->rot.y);
            MTXConcat(temp, final, final);
            MTXTrans(temp, data->pos.x, data->pos.y, data->pos.z);
            MTXConcat(temp, final, final);
            MTXConcat(*mtx, final, final);
            ambR = ambTbl[data->ambNo].x;
            ambG = ambTbl[data->ambNo].y;
            ambB = ambTbl[data->ambNo].z;
            OSu8tof32(&data->alpha, &tpLvl);
            tpLvl = (1.0f / 255.0f) * tpLvl;
            Hu3DModelTPLvlSet(MBModelIDGet(work->modelId), tpLvl);
            Hu3DModelAmbSet(MBModelIDGet(work->modelId), ambR, ambG, ambB);
            Hu3DModelObjDraw(MBModelIDGet(work->modelId), "grid2", final);
        }
    }
}
