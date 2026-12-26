/* Board guide character: creation, motion control and the fade in/out sparkle effects. */
#include "game/board/guide.h"
#include "game/board/guide_model.h"
#include "game/board/effect.h"

#include "game/data.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/process.h"
#include "game/sprite.h"

#include "dolphin/mtx.h"

extern OMOBJMAN *MBObjMan;
extern s32 MBKillCheck(void);
extern BOOL MBPauseProcCheck(void);
extern int MBBoardDataNumGet(int dataNum);
extern u32 MBRandMod(s32 modulus);
extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);
extern void MBMtxRotAxisDeg(Mtx mtx, char axis, float deg);

/* Uniform random float in [0, 1). */
#define GUIDE_RANDF() (3.7252903e-9f * (float)(u32)MBRandMod(0x10000000))

#define GUIDE_OBJECT_NAME 0x4D424744 /* 'MBGD' */
#define GUIDE_FADE_PARTICLE_CAPACITY 200
#define GUIDE_EFFECT_ALPHA_VARIATION 70
#define GUIDE_EFFECT_ALPHA_BASE 150

static int GuideMotFile[9] = {
    0x40001, 0x40001, 0x40002, 0x40003, 0x40004, 0x40005, 0x40006, 0x40007, 0x40008,
};
static int GuideMdlFile[1] = { 0x40000 };
static int *GuideMotTbl[1] = { GuideMotFile };
static s8 GuideMotIdTbl[4] = { 1, 2, 4, -1 };
static int GuideSpeakerTbl[1] = { 0 };

static void GuideObjUpdate(OMOBJ *obj);
static BOOL GuideFadeInUpdate(OMOBJ *obj);
static BOOL GuideFadeOutUpdate(OMOBJ *obj);
static s16 GuideFadeInEffectCreate(OMOBJ *obj);
static s16 GuideFadeOutEffectCreate(OMOBJ *obj);
static void GuideFadeInEffectHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx matrix);
static void GuideFadeOutEffectHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx matrix);

void MBGuideInit(void)
{
}

/* Creates the guide object and its model. attr is a MB_GUIDE_ATTR_* mask. */
OMOBJ *MBGuideCreate(int guideNo, HuVecF *pos, HuVecF *rot, s8 *motTbl, float scale, u32 attr)
{
    int i;
    GUIDE_WORK *guideWork;
    MBMODELID modelId;
    s8 *motionEntry;
    OMOBJ *obj;
    u8 motEnable[10];

    for (i = 0; i < sizeof(motEnable); i++) {
        motEnable[i] = 0;
    }
    for (motionEntry = GuideMotIdTbl; *motionEntry >= 0;) {
        motEnable[*motionEntry++] = 1;
    }
    if (motTbl != NULL) {
        for (motionEntry = motTbl; *motionEntry >= 0;) {
            motEnable[*motionEntry++] = 1;
        }
    }
    obj = omAddObjEx(MBObjMan, 256, 4, 0, -1, GuideObjUpdate);
    for (i = 0; i < 4; i++) {
        obj->mdlId[i] = -1;
    }
    omSetStatBit(obj, 1 << 8);
    guideWork = (GUIDE_WORK *)&obj->work[0];
    guideWork->name = GUIDE_OBJECT_NAME;
    guideWork->dispF = 1;
    guideWork->killF = 0;
    guideWork->altMtxF = 0;
    guideWork->motionF = 0;
    guideWork->screenF = 0;
    guideWork->mode = 0;
    guideWork->nextMotion = 0;
    modelId = MBModelCreate(GuideMdlFile[guideNo], NULL, TRUE);
    obj->mdlId[0] = modelId;
    for (i = 1; i < sizeof(motEnable); i++) {
        if (motEnable[i]) {
            MBMotionNoCreate(modelId, GuideMotTbl[guideNo][i], i);
        }
    }
    if (MBPauseProcCheck()) {
        omSetStatBit(obj, (1 << 7) | (1 << 5));
        MBModelAttrSet(modelId, 1 << 21);
    }
    if (attr & MB_GUIDE_ATTR_SCREEN) {
        guideWork->screenF = 1;
        MBModelCameraSet(modelId, 4);
        MBModelLayerSet(modelId, 3);
    } else {
        MBModelLayerSet(modelId, 3);
    }
    if (pos) {
        MBModelPosSetV(modelId, pos);
    }
    if (rot) {
        MBModelRotSetV(modelId, rot);
    }
    MBModelScaleSet(modelId, scale, scale, scale);
    MBMotionSet(modelId, 1, (1 << 30) | (1 << 0));
    HuDataDirClose(0x40000);
    if (attr & MB_GUIDE_ATTR_ALTMTX) {
        guideWork->mode = 1;
        guideWork->phase = 0;
        while (!MBGuideIdleCheck(obj)) {
            HuPrcVSleep();
        }
    }
    return obj;
}

OMOBJ *MBGuideCreateFlag(HuVecF *pos, s8 *motTbl, BOOL screenF, BOOL altMtxF, BOOL layerF)
{
    u32 attr = MB_GUIDE_ATTR_NONE;
    if (screenF) {
        attr |= MB_GUIDE_ATTR_SCREEN;
    }
    if (altMtxF) {
        attr |= MB_GUIDE_ATTR_ALTMTX;
    }
    if (layerF) {
        attr |= MB_GUIDE_ATTR_LAYER;
    }
    return MBGuideCreate(MBGuideNoGet(), pos, NULL, motTbl, 1.0f, attr);
}

OMOBJ *MBGuideCreateIn(void)
{
    return MBGuideCreate(MBGuideNoGet(), NULL, NULL, NULL, 1.0f, MB_GUIDE_ATTR_NONE);
}

/* Hides the guide and flags it for GuideObjUpdate to release. */
void MBGuideKill(OMOBJ *obj)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    guideWork->killF = 1;
    if (obj->mdlId[0] != 0) {
        MBModelDispSet(obj->mdlId[0], FALSE);
    }
}

/* Runs the exit fade, then flags the guide for release. endF is unused. */
void MBGuideEnd(OMOBJ *obj, BOOL endF)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    guideWork->mode = 3;
    guideWork->phase = 0;
    while (!MBGuideIdleCheck(obj)) {
        HuPrcVSleep();
    }
    guideWork->killF = 1;
    if (obj->mdlId[0] != 0) {
        MBModelDispSet(obj->mdlId[0], FALSE);
    }
}

void MBGuideFadeIn(OMOBJ *obj)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    guideWork->mode = 1;
    guideWork->phase = 0;
    while (!MBGuideIdleCheck(obj)) {
        HuPrcVSleep();
    }
}

void MBGuideFadeOut(OMOBJ *obj)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    guideWork->mode = 3;
    guideWork->phase = 0;
    while (!MBGuideIdleCheck(obj)) {
        HuPrcVSleep();
    }
    if (obj->mdlId[0] != 0) {
        MBModelDispSet(obj->mdlId[0], FALSE);
    }
}

/* Returns the main model ID, or 0 once cleanup has been requested. */
int MBGuideModelGet(OMOBJ *obj)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    MBMODELID modelId = 0;
    if (!guideWork->killF) {
        modelId = obj->mdlId[0];
    }
    return modelId;
}

/* Switches between the screen camera and the world camera; world mode resets the matrix. */
void MBGuideScreenSet(OMOBJ *obj, BOOL screenF)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    MBMODELID modelId = 0;
    Mtx mtx;
    if (!guideWork->killF) {
        modelId = obj->mdlId[0];
        if (screenF) {
            guideWork->screenF = 1;
            MBModelCameraSet(modelId, 4);
            MBModelLayerSet(modelId, 3);
        } else {
            guideWork->screenF = 0;
            MBModelCameraSet(modelId, 1);
            MBModelLayerSet(modelId, 3);
            PSMTXIdentity(mtx);
            MBModelMtxSet(modelId, &mtx);
        }
    }
}

/* TRUE once GuideObjUpdate has returned the guide to idle mode. */
BOOL MBGuideIdleCheck(OMOBJ *obj)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    return guideWork->mode == 0;
}

/* Motion started by GuideObjUpdate when a tracked motion ends. */
void MBGuideMotionNextSet(OMOBJ *obj, s16 motNo)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    guideWork->nextMotion = motNo;
}

void MBGuideMotionSet(OMOBJ *obj, s16 motNo, BOOL shiftF)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    MBMODELID modelId = obj->mdlId[0];
    if (shiftF) {
        MBMotionShiftSet(modelId, motNo, 0.0f, 12.0f, TRUE);
    } else {
        MBMotionSet(modelId, motNo, 1);
    }
    guideWork->motionF = 0;
    guideWork->nextMotion = motNo;
}

/* Plays a non-looping motion and has GuideObjUpdate start nextMotion when it ends. */
void MBGuideMotionShiftSet(OMOBJ *obj, s16 motNo, BOOL shiftF)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    MBMODELID modelId = obj->mdlId[0];
    if (shiftF) {
        MBMotionShiftSet(modelId, motNo, 0.0f, 12.0f, FALSE);
    } else {
        MBMotionSet(modelId, motNo, 0);
    }
    guideWork->motionF = 1;
}

void MBGuideMotionStop(OMOBJ *obj)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    guideWork->motionF = 0;
}

/* FALSE while a tracked motion is pending. */
BOOL MBGuideMotionCheck(OMOBJ *obj)
{
    GUIDE_WORK *guideWork = (GUIDE_WORK *)&obj->work[0];
    return guideWork->motionF != 1;
}

/* Per-frame update: releases killed guides, advances motion and fades, faces screen guides. */
static void GuideObjUpdate(OMOBJ *obj)
{
    GUIDE_WORK *work = (GUIDE_WORK *)&obj->work[0];
    int i;
    HU3D_CAMERA *camP;
    MBMODELID modelId;
    HuVecF pos;
    HuVecF scale;
    Mtx mtx;

    if (MBKillCheck() || work->killF) {
        if (obj->mdlId[0] > 0) {
            MBModelKill(obj->mdlId[0]);
        }
        if (obj->mdlId[1] > 0) {
            MBModelKill(obj->mdlId[1]);
        }
        obj->mdlId[0] = 0;
        obj->mdlId[1] = 0;
        if (obj->mdlId[2] >= 0) {
            MBEffectKill(obj->mdlId[2]);
        }
        if (obj->mdlId[3] >= 0) {
            MBEffectKill(obj->mdlId[3]);
        }
        obj->mdlId[2] = -1;
        obj->mdlId[3] = -1;
        work->name = 0;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    switch (work->mode) {
        case 0:
            if (work->motionF) {
                if (MBMotionShiftIDGet(obj->mdlId[0]) < 0) {
                    if (MBMotionEndCheck(obj->mdlId[0])) {
                        MBMotionShiftSet(obj->mdlId[0], work->nextMotion, 0.0f, 12.0f, TRUE);
                        work->motionF = 0;
                    }
                }
            }
            break;

        case 1:
            if (GuideFadeInUpdate(obj)) {
                work->mode = 0;
            }
            break;

        case 2:
            break;

        case 3:
            if (GuideFadeOutUpdate(obj)) {
                work->mode = 0;
            }
            break;

        case 4:
            break;
    }
    if (work->screenF) {
        for (i = 0; i < 16; i++) {
            if ((1 << i) & 4) {
                break;
            }
        }
        camP = &Hu3DCamera[i];
        modelId = obj->mdlId[0];
        MBModelPosGet(modelId, &pos);
        MBModelScaleGet(modelId, &scale);
        pos.y = pos.y + 150.0f * scale.y;
        C_MTXLookAt(mtx, &camP->pos, &camP->up, &pos);
        PSMTXInverse(mtx, mtx);
        MBModelMtxSet(modelId, &mtx);
    }
}

/* Entrance fade: model rises through the fade texture while sparkles spawn. */
static BOOL GuideFadeInUpdate(OMOBJ *obj)
{
    GUIDE_WORK *work = (GUIDE_WORK *)&obj->work[0];
    HuVecF pos;
    HuVecF rot = { 0.0f, 0.0f, 0.0f };
    BOOL done = FALSE;
    MBMODELID modelId = obj->mdlId[0];
    MBEFFECT *effP;
    s16 effId;
    MBEFFECT *effP2;
    float weight;

    switch (work->phase) {
        case 0:
            MBModelDispSet(modelId, TRUE);
            MBModelPosGet(modelId, &pos);
            obj->trans.x = pos.x;
            obj->trans.y = pos.y;
            obj->trans.z = pos.z;
            pos.y += 200.0f;
            MBModelFadeCreate(modelId, &pos);
            MBModelFadeTexColorSet(modelId, 128, 128, 128, 0.5f);
            if (obj->mdlId[1] > 0) {
                MBModelFadeCreate((s16)obj->mdlId[1], &pos);
                MBModelFadeTexColorSet((s16)obj->mdlId[1], 128, 128, 128, 0.5f);
            }
            obj->mdlId[2] = GuideFadeInEffectCreate(obj);
            Hu3DModelPosSetV(obj->mdlId[2], &pos);
            work->time = 0;
            work->timeMax = 60;
            work->phase++;
            break;

        case 1:
            work->time = 0;
            work->timeMax = 60;
            work->phase++;
            break;

        case 2:
            work->time++;
            weight = (float)work->time / work->timeMax;
            pos.x = obj->trans.x;
            pos.y = (obj->trans.y - 50.0f) + 250.0f * (1.0f - weight);
            pos.z = obj->trans.z;
            MBModelFadeTexRotSet(modelId, &pos, &rot);
            if (obj->mdlId[1] > 0) {
                MBModelFadeTexRotSet((s16)obj->mdlId[1], &pos, &rot);
            }
            if (pos.y <= obj->trans.y) {
                effId = obj->mdlId[2];
                effP2 = Hu3DData[effId].hookData;
                effP = effP2;
                effP->mode = 1;
            } else {
                Hu3DModelPosSetV(obj->mdlId[2], &pos);
            }
            if (work->time >= work->timeMax) {
                work->timeMax = 30;
                work->time = 0;
                work->phase++;
            }
            break;

        case 3:
            work->time++;
            if (work->time >= work->timeMax) {
                work->phase++;
            } else {
                break;
            }
            /* fallthrough */

        case 4:
            MBModelFadeKill(modelId);
            if (obj->mdlId[1] > 0) {
                MBModelFadeKill((s16)obj->mdlId[1]);
            }
            MBEffectKill(obj->mdlId[2]);
            obj->mdlId[2] = -1;
            done = TRUE;
            break;
    }
    return done;
}

/* Exit fade: model sinks into the fade texture while sparkles spawn. */
static BOOL GuideFadeOutUpdate(OMOBJ *obj)
{
    GUIDE_WORK *work = (GUIDE_WORK *)&obj->work[0];
    HuVecF pos;
    HuVecF rot = { 0.0f, 0.0f, 0.0f };
    BOOL done = FALSE;
    MBMODELID modelId = obj->mdlId[0];
    MBEFFECT *effP;
    s16 effId;
    MBEFFECT *effP2;
    float weight;

    switch (work->phase) {
        case 0:
            MBModelPosGet(modelId, &pos);
            obj->trans.x = pos.x;
            obj->trans.y = pos.y;
            obj->trans.z = pos.z;
            pos.y -= 50.0f;
            MBModelFadeCreate(modelId, &pos);
            MBModelFadeTexColorSet(modelId, 128, 128, 128, 0.5f);
            if (obj->mdlId[1] > 0) {
                MBModelFadeCreate((s16)obj->mdlId[1], &pos);
                MBModelFadeTexColorSet((s16)obj->mdlId[1], 128, 128, 128, 0.5f);
            }
            obj->mdlId[2] = GuideFadeOutEffectCreate(obj);
            Hu3DModelPosSetV(obj->mdlId[2], &obj->trans);
            work->time = 0;
            work->timeMax = 60;
            work->phase++;
            break;

        case 1:
            work->time = 0;
            work->timeMax = 60;
            work->phase++;
            break;

        case 2:
            work->time++;
            weight = (float)work->time / work->timeMax;
            pos.x = obj->trans.x;
            pos.y = (obj->trans.y - 50.0f) + 250.0f * weight;
            pos.z = obj->trans.z;
            MBModelFadeTexRotSet(modelId, &pos, &rot);
            if (obj->mdlId[1] > 0) {
                MBModelFadeTexRotSet((s16)obj->mdlId[1], &pos, &rot);
            }
            if (pos.y >= obj->trans.y) {
                Hu3DModelPosSetV(obj->mdlId[2], &pos);
            }
            if (pos.y >= obj->trans.y + 160.0f) {
                effId = obj->mdlId[2];
                effP2 = Hu3DData[effId].hookData;
                effP = effP2;
                effP->mode = 1;
            }
            if (work->time >= work->timeMax) {
                work->timeMax = 30;
                work->time = 0;
                work->phase++;
            }
            break;

        case 3:
            work->time++;
            if (work->time >= work->timeMax) {
                work->phase++;
            } else {
                break;
            }
            /* fallthrough */

        case 4:
            MBModelDispSet(obj->mdlId[0], FALSE);
            MBModelFadeKill(modelId);
            if (obj->mdlId[1] > 0) {
                MBModelDispSet(obj->mdlId[1], FALSE);
                MBModelFadeKill((s16)obj->mdlId[1]);
            }
            MBEffectKill(obj->mdlId[2]);
            obj->mdlId[2] = -1;
            done = TRUE;
            break;
    }
    return done;
}

/* MP7 has a single guide, so this is always 0. */
int MBGuideNoGet(void)
{
    return 0;
}

int MBGuideSpeakerNoGet(void)
{
    return GuideSpeakerTbl[MBGuideNoGet()];
}

static s16 GuideFadeInEffectCreate(OMOBJ *obj)
{
    int effId;
    Mtx mtx;
    effId = MBEffectCreate(
        HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x80075), 0x10000000, HEAP_DATA)),
        GUIDE_FADE_PARTICLE_CAPACITY);
    MBEffectHookSet(effId, GuideFadeInEffectHook);
    Hu3DModelCameraSet(effId, MBModelGet(obj->mdlId[0])->cameraBit);
    Hu3DModelLayerSet(effId, MBModelGet(obj->mdlId[0])->layer + 1);
    MBModelMtxGet(obj->mdlId[0], &mtx);
    Hu3DModelMtxSet(effId, &mtx);
    if (MBPauseProcCheck()) {
        Hu3DModelAttrSet(effId, 1 << 21);
    }
    return effId;
}

static s16 GuideFadeOutEffectCreate(OMOBJ *obj)
{
    int effId;
    Mtx mtx;
    effId = MBEffectCreate(
        HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x80075), 0x10000000, HEAP_DATA)),
        GUIDE_FADE_PARTICLE_CAPACITY);
    MBEffectHookSet(effId, GuideFadeOutEffectHook);
    Hu3DModelCameraSet(effId, MBModelGet(obj->mdlId[0])->cameraBit);
    Hu3DModelLayerSet(effId, MBModelGet(obj->mdlId[0])->layer + 1);
    MBModelMtxGet(obj->mdlId[0], &mtx);
    Hu3DModelMtxSet(effId, &mtx);
    if (MBPauseProcCheck()) {
        Hu3DModelAttrSet(effId, 1 << 21);
    }
    return effId;
}

/* Spawns and animates the entrance sparkles. */
static void GuideFadeInEffectHook(HU3D_MODEL *model, MBEFFECT *effP, Mtx modelMtx)
{
    static u8 effNo[16] = { 0, 1, 2, 2, 3, 3, 3, 3, 0, 1, 2, 2, 3, 3, 3, 3 };
    static float effSize[4] = { 0.9f, 0.9f, 0.9f, 0.8f };
    static GXColor effColor[8] = {
        { 220, 64, 64, 0 },
        { 64, 220, 64, 0 },
        { 220, 220, 64, 0 },
        { 64, 64, 220, 0 },
        { 220, 64, 220, 0 },
        { 64, 220, 220, 0 },
        { 220, 120, 64, 0 },
        { 64, 120, 220, 0 },
    };
    MBEFFECTDATA *particleData;
    int particleIndex;
    int particlesToSpawn;
    int particleShape;
    int colorIndex;
    float randomValue;
    float riseWeight;

    if (effP->count == 0) {
        effP->count = 1;
        effP->mode = 0;
        effP->spawnOffsetY = 0.0f;
    }
    particlesToSpawn = 0;
    if (effP->mode == 0) {
        particlesToSpawn = 6;
    }
    particleData = effP->data;
    for (particleIndex = 0; particleIndex < effP->num; particleIndex++, particleData++) {
        if (particlesToSpawn <= 0) {
            break;
        }
        if (particleData->time == 0) {
            particleShape = effNo[MBRandMod(16)];
            particleData->rndNo = particleShape;
            particleData->vel.x = 360.0f * GUIDE_RANDF();
            particleData->vel.y = 80.0f * (0.3f + 0.7f * GUIDE_RANDF());
            particleData->vel.z = 130.0f * (0.7f + 0.3f * GUIDE_RANDF());
            particleData->scale = effSize[particleShape] * (35.0f * (0.5f + 0.5f * GUIDE_RANDF()));
            particleData->guideScaleBase = particleData->scale;
            colorIndex = MBRandMod(8);
            randomValue = 0.3f * GUIDE_RANDF();
            particleData->color.r =
                randomValue * (255.0f - effColor[colorIndex].r) + effColor[colorIndex].r;
            particleData->color.g =
                randomValue * (255.0f - effColor[colorIndex].g) + effColor[colorIndex].g;
            particleData->color.b =
                randomValue * (255.0f - effColor[colorIndex].b) + effColor[colorIndex].b;
            particleData->color.a = MBRandMod(GUIDE_EFFECT_ALPHA_VARIATION) + GUIDE_EFFECT_ALPHA_BASE;
            particleData->alphaF = particleData->color.a;
            particleData->color.a = 0;
            particleData->weight = 0.0f;
            if (particleData->rndNo < 3) {
                particleData->weight = 360.0f * GUIDE_RANDF();
            }
            particleData->time = 30;
            particlesToSpawn--;
        }
    }
    particleData = effP->data;
    for (particleIndex = 0; particleIndex < effP->num; particleIndex++, particleData++) {
        if (particleData->time != 0) {
            randomValue = 0.033333335f * (float)particleData->time;
            particleData->vel.x += 5.0f;
            particleData->pos.x = randomValue * (particleData->vel.z * MBSinDeg(particleData->vel.x));
            particleData->pos.z = randomValue * (particleData->vel.z * MBCosDeg(particleData->vel.x));
            riseWeight = 1.6666666f * (randomValue - 0.4f);
            if (riseWeight < 0.0f) {
                riseWeight = 0.0f;
            }
            particleData->pos.y = particleData->vel.y * (randomValue * randomValue);
            particleData->scale -= 0.4f;
        }
    }
    particleData = effP->data;
    for (particleIndex = 0; particleIndex < effP->num; particleIndex++, particleData++) {
        if (particleData->time != 0) {
            particleData->time--;
            if (particleData->time < 10) {
                particleData->scale *= 0.95f;
                particleData->color.a *= 0.7f;
                if (particleData->time == 0) {
                    particleData->color.a = 0;
                    particleData->scale = 0.0f;
                }
            } else if (effP->mode == 0) {
                randomValue = particleData->color.a;
                randomValue = 1.0f + (randomValue + 0.3f * (particleData->alphaF - randomValue));
                particleData->color.a = randomValue;
            }
            if (particleData->color.r < 250) {
                particleData->color.r += 5;
            }
            if (particleData->color.g < 250) {
                particleData->color.g += 5;
            }
            if (particleData->color.b < 250) {
                particleData->color.b += 5;
            }
            if (effP->mode != 0) {
                particleData->color.a *= 0.8f;
            }
        }
    }
}

/* Spawns and animates the exit sparkles. */
static void GuideFadeOutEffectHook(HU3D_MODEL *model, MBEFFECT *effP, Mtx modelMtx)
{
    static u8 effNo[16] = { 0, 1, 2, 2, 3, 3, 3, 3, 0, 1, 2, 2, 3, 3, 3, 3 };
    static float effSize[4] = { 0.9f, 0.9f, 0.9f, 0.8f };
    static GXColor effColor[8] = {
        { 220, 64, 64, 0 },
        { 64, 220, 64, 0 },
        { 220, 220, 64, 0 },
        { 64, 64, 220, 0 },
        { 220, 64, 220, 0 },
        { 64, 220, 220, 0 },
        { 220, 120, 64, 0 },
        { 64, 120, 220, 0 },
    };
    MBEFFECTDATA *particleData;
    int particleIndex;
    int particlesToSpawn;
    int particleShape;
    int colorIndex;
    float randomValue;
    float velocityScale;
    HuVecF particleVector;
    Mtx particleRotation;

    if (effP->count == 0) {
        effP->count = 1;
        effP->mode = 0;
        effP->spawnOffsetY = 0.0f;
    }
    particlesToSpawn = 0;
    if (effP->mode == 0) {
        particlesToSpawn = 6;
    }
    particleData = effP->data;
    for (particleIndex = 0; particleIndex < effP->num; particleIndex++, particleData++) {
        if (particlesToSpawn <= 0) {
            break;
        }
        if (particleData->time == 0) {
            particleShape = effNo[MBRandMod(16)];
            particleData->rndNo = particleShape;
            randomValue = 360.0f * GUIDE_RANDF();
            MBMtxRotAxisDeg(particleRotation, 'Y', randomValue);
            particleVector.x = particleVector.y = 0.0f;
            particleVector.z = 0.016666668f * (600.0f * (0.7f + 0.3f * GUIDE_RANDF()));
            PSMTXMultVec(particleRotation, &particleVector, &particleData->vel);
            randomValue = 360.0f * GUIDE_RANDF();
            velocityScale = 0.7f + 0.3f * GUIDE_RANDF();
            particleVector.x = velocityScale * MBCosDeg(randomValue);
            particleVector.y = 0.2f + velocityScale * MBSinDeg(randomValue);
            particleVector.z = -0.8f;
            PSMTXMultVec(particleRotation, &particleVector, &particleData->guideAccel);
            PSVECScale(&particleData->guideAccel, &particleData->guideAccel, 0.55555564f);
            PSVECScale(&particleData->vel, &particleData->pos, 1.0f);
            particleData->pos.y += 5.0f;
            particleData->scale = effSize[particleShape] * (30.0f * (0.5f + 0.5f * GUIDE_RANDF()));
            particleData->guideScaleBase = particleData->scale;
            colorIndex = MBRandMod(8);
            particleData->no = colorIndex;
            randomValue = 0.8f + 0.2f * GUIDE_RANDF();
            particleData->color.r =
                randomValue * (255.0f - effColor[colorIndex].r) + effColor[colorIndex].r;
            particleData->color.g =
                randomValue * (255.0f - effColor[colorIndex].g) + effColor[colorIndex].g;
            particleData->color.b =
                randomValue * (255.0f - effColor[colorIndex].b) + effColor[colorIndex].b;
            particleData->color.a = MBRandMod(GUIDE_EFFECT_ALPHA_VARIATION) + GUIDE_EFFECT_ALPHA_BASE;
            particleData->alphaF = particleData->color.a;
            particleData->color.a = 0;
            particleData->weight = 0.0f;
            if (particleData->rndNo < 3) {
                particleData->weight = 360.0f * GUIDE_RANDF();
            }
            particleData->time = 20;
            particlesToSpawn--;
        }
    }
    particleData = effP->data;
    for (particleIndex = 0; particleIndex < effP->num; particleIndex++, particleData++) {
        if (particleData->time != 0) {
            PSVECAdd(&particleData->pos, &particleData->vel, &particleData->pos);
            PSVECAdd(&particleData->vel, &particleData->guideAccel, &particleData->vel);
        }
    }
    particleData = effP->data;
    for (particleIndex = 0; particleIndex < effP->num; particleIndex++, particleData++) {
        if (particleData->time != 0) {
            particleData->time--;
            if (particleData->time < 10) {
                particleData->scale *= 0.95f;
                particleData->color.a *= 0.7f;
                if (particleData->time == 0) {
                    particleData->color.a = 0;
                    particleData->scale = 0.0f;
                }
            } else if (effP->mode == 0) {
                randomValue = particleData->color.a;
                randomValue = 1.0f + (randomValue + 0.3f * (particleData->alphaF - randomValue));
                particleData->color.a = randomValue;
            }
            colorIndex = particleData->no;
            particleData->color.r =
                particleData->color.r + 0.1f * ((float)effColor[colorIndex].r - particleData->color.r);
            particleData->color.g =
                particleData->color.g + 0.1f * ((float)effColor[colorIndex].g - particleData->color.g);
            particleData->color.b =
                particleData->color.b + 0.1f * ((float)effColor[colorIndex].b - particleData->color.b);
            if (effP->mode != 0) {
                particleData->color.a *= 0.8f;
            }
        }
    }
}
