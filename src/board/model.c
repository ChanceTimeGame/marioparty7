/* Board model manager: owns the board's model table and per-model motions, transforms, visibility
 * and shadows, wrapping the Hu3D model and character-motion APIs. */
#include "dolphin/math.h"
#include "string.h"

#include "game/board/model.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/armem.h"
#include "game/hsfex.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"

/* Board engine functions used here; no shared board headers exist yet. */
extern OMOBJMAN *MBObjMan;
extern BOOL MBKillCheck(void);
extern BOOL MBCameraCullCheck(Vec *pos, float radius);
extern void MB3Dto2D(Vec *src, Vec *dst);
extern void MBMtxRot(Mtx mtx, float x, float y, float z);
extern void MBMasuMtxGet(s16 masuId, Mtx mtx);
extern int MBAudFXPosPlay(s16 seId, Vec *pos);
extern void *MBMalloc(s32 size);
extern void MBModelCullInit(MBMODELID modelId);

typedef struct DataDirCache_s {
    /* 0x0 */ s16 dir;
    /* 0x4 */ void *dirHeader;
} DATADIRCACHE;

static OMOBJ *ModelManObj;
static MBMODEL *ModelData;
static s16 ModelUnusedS16;
static s16 ModelNum;
static int ModelDispNum;
static int DataDirCacheNum;
static DATADIRCACHE *DataDirCache;

static void ModelManExec(OMOBJ *obj);
static MBMODELID CreateModel(int charNo, int dataNum, const int *motDataNum, BOOL linkF, BOOL dvdF);
static BOOL InitModelData(MBMODEL *modelP, int dataNum, BOOL linkF, BOOL dvdF);
static int InitMotionData(MBMODEL *modelP, int motNum, const int *motDataNum, BOOL dvdF);
static MBMODEL *SearchModelDataNum(int dataNum);

/* Called during board setup to allocate the model table and the data-directory cache, and to
 * register the per-frame update callback. */
void MBModelInit(void)
{
    ModelNum = 0;
    ModelData = MBMalloc(sizeof(MBMODEL) * MB_MODEL_MAX);
    ModelManObj = omAddObjEx(MBObjMan, 32259, 0, 0, -1, ModelManExec);
    omSetStatBit(ModelManObj, (1 << 5) | (1 << 7));
    DataDirCacheNum = 0;
    DataDirCache = MBMalloc(sizeof(DATADIRCACHE) * 256);
}

/* Called during board teardown to kill active models and release the model table and cache. */
void MBModelClose(void)
{
    int i;

    for (i = 1; i < MB_MODEL_MAX; i++) {
        if (ModelData[i].id != 0) {
            MBModelKill(i);
        }
    }
    if (ModelData) {
        MBMODEL *modelP = ModelData;

        HuMemDirectFree(modelP);
        ModelData = NULL;
    }
    if (DataDirCache) {
        DATADIRCACHE *cacheP = DataDirCache;

        HuMemDirectFree(cacheP);
        DataDirCache = NULL;
    }
}

/* Registered by MBModelInit; applies each active model's state to the Hu3D model every frame.
 * Models hooked to a masu get their transform from that masu's matrix. */
static void ModelManExec(OMOBJ *obj)
{
    MBMODEL *modelP;
    Mtx mtx;
    Mtx transMtx;
    Mtx rotMtx;
    Mtx masuMtx;
    HuVecF pos;
    HuVecF pos2D;
    HuVecF rot;
    u32 attr;
    float fadePos;
    float fade;
    int i;

    if (MBKillCheck()) {
        ModelManObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }

    modelP = &ModelData[1];
    ModelDispNum = 0;
    for (i = 1; i < MB_MODEL_MAX; i++, modelP++) {
        if (modelP->id == 0) {
            continue;
        }
        if (modelP->cullRadius >= 0.0f) {
            pos = modelP->pos;
            PSVECAdd(&pos, &modelP->offset, &pos);
            if (!MBCameraCullCheck(&pos, modelP->cullRadius)) {
                continue;
            }
        }
        if (modelP->fadeF) {
            /* Fade by screen depth. Only the culling branch assigns pos; with culling disabled
             * it is uninitialized here. */
            MB3Dto2D(&pos, &pos2D);
            if (pos2D.z < 1000.0f) {
                fadePos = pos2D.z / 1000.0f;
                if (fadePos < 0.0f) {
                    fadePos = 0.0f;
                }
                fade = 1.0 - cos((M_PI * (90.0f * fadePos)) / 180.0);
            } else {
                fade = 1.0f;
            }
            Hu3DModelTPLvlSet(modelP->modelId, fade * modelP->tpLvl);
        }

        attr = Hu3DModelAttrGet(modelP->modelId);
        if (!modelP->dispF) {
            Hu3DModelAttrSet(modelP->modelId, (1 << 0));
        } else {
            Hu3DModelAttrReset(modelP->modelId, (1 << 0));
            ModelDispNum++;
        }
        if (modelP->masuId == 0) {
            Hu3DModelPosSet(modelP->modelId,
                modelP->pos.x + modelP->offset.x,
                modelP->pos.y + modelP->offset.y,
                modelP->pos.z + modelP->offset.z);
            Hu3DModelRotSetV(modelP->modelId, &modelP->rot);
            Hu3DModelScaleSetV(modelP->modelId, &modelP->scale);
        } else {
            PSMTXTrans(transMtx,
                modelP->pos.x + modelP->offset.x,
                modelP->pos.y + modelP->offset.y,
                modelP->pos.z + modelP->offset.z);
            MBMtxRot(rotMtx, modelP->rot.x, modelP->rot.y, modelP->rot.z);
            PSMTXConcat(rotMtx, transMtx, mtx);
            MBMasuMtxGet(modelP->masuId, masuMtx);
            if (modelP->masuAttr & (1 << 0)) {
                masuMtx[0][3] = masuMtx[1][3] = masuMtx[2][3] = 0.0f;
            }
            if (modelP->masuAttr & (1 << 1)) {
                masuMtx[0][0] = masuMtx[1][1] = masuMtx[2][2] = 1.0f;
                masuMtx[0][1] = masuMtx[0][2] = masuMtx[1][0] = masuMtx[1][2] = masuMtx[2][0] = masuMtx[2][1] = 0.0f;
            }
            PSMTXConcat(masuMtx, mtx, mtx);
            Hu3DMtxTransGet(mtx, &pos);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(modelP->modelId, &pos);
            Hu3DModelRotSetV(modelP->modelId, &rot);
            Hu3DModelScaleSetV(modelP->modelId, &modelP->scale);
        }
        if (modelP->motIdleF) {
            if (MBMotionShiftIDGet(modelP->id) < 0 && MBMotionEndCheck(modelP->id)) {
                MBMotionShiftSet(modelP->id, modelP->motIdle, 0.0f, 12.0f, 1);
                modelP->motIdleF = FALSE;
            }
        }
    }
}

/* Allocates a model slot, creates its model and motions, and applies board model defaults.
 * dvdF selects loading through MBModelDataRead instead of the data heap. */
static MBMODELID CreateModel(int charNo, int dataNum, const int *motDataNum, BOOL linkF, BOOL dvdF)
{
    MBMODEL *modelP;
    HU3D_MODEL *model3DP;
    BOOL result;
    int motNum;
    int i;

    for (modelP = &ModelData[1], i = 1; i < MB_MODEL_MAX; i++, modelP++) {
        if (modelP->id == 0) {
            break;
        }
    }
    if (i >= MB_MODEL_MAX) {
        return MB_MODEL_NONE;
    }

    memset(modelP, 0, sizeof(MBMODEL));
    modelP->id = i;
    modelP->charNo = charNo;
    result = InitModelData(modelP, dataNum, linkF, dvdF);

    motNum = 0;
    if (modelP->charNo == -1) {
        modelP->motMax = 16;
    } else {
        modelP->motMax = 64;
    }
    modelP->motId = MBMalloc(modelP->motMax * sizeof(HU3D_MOTIONID));
    modelP->motData = MBMalloc(modelP->motMax * sizeof(void *));
    modelP->motDataNum = MBMalloc(modelP->motMax * sizeof(int));
    if (motDataNum != NULL) {
        while (motDataNum[motNum] >= 0) {
            motNum++;
        }
    }
    for (i = 0; i < modelP->motMax; i++) {
        modelP->motId[i] = -1;
    }
    result = InitMotionData(modelP, motNum, motDataNum, dvdF);

    modelP->dispF = TRUE;
    modelP->dispOldF = modelP->dispF;
    modelP->cameraBit = (1 << 0);
    modelP->layer = 0;
    modelP->cullRadius = -1.0f;
    modelP->tpLvl = 1.0f;
    Hu3DModelCameraSet(modelP->modelId, modelP->cameraBit);
    Hu3DModelLayerSet(modelP->modelId, modelP->layer);
    MBModelPosSet(modelP->id, 0.0f, 0.0f, 0.0f);
    MBModelRotSet(modelP->id, 0.0f, 0.0f, 0.0f);
    MBModelScaleSet(modelP->id, 1.0f, 1.0f, 1.0f);
    MBModelOffsetSet(modelP->id, 0.0f, 0.0f, 0.0f);
    MBModelAmbSet(modelP->id, 1.0f, 1.0f, 1.0f);
    ModelNum++;

    model3DP = &Hu3DData[modelP->modelId];
    if (model3DP->linkMdlId < 0) {
        MBModelCullInit(modelP->id);
    }
    return modelP->id;
}

/* Called by board features to create a model; linkF permits sharing an already loaded model. */
MBMODELID MBModelCreate(int dataNum, const int *motDataNum, BOOL linkF)
{
    MBMODELID modelId;

    /* Seed the shared source model, hidden, when this is the first linked instance. */
    if (linkF && !SearchModelDataNum(dataNum)) {
        modelId = CreateModel(-1, dataNum, motDataNum, linkF, FALSE);
        MBModelDispSet(modelId, FALSE);
    }
    return CreateModel(-1, dataNum, motDataNum, linkF, FALSE);
}

/* Same as MBModelCreate, but reads model and motion data through MBModelDataRead. */
MBMODELID MBModelDvdFileCreate(int dataNum, const int *motDataNum, BOOL linkF)
{
    MBMODELID modelId;

    if (linkF && !SearchModelDataNum(dataNum)) {
        modelId = CreateModel(-1, dataNum, motDataNum, linkF, TRUE);
        MBModelDispSet(modelId, FALSE);
    }
    return CreateModel(-1, dataNum, motDataNum, linkF, TRUE);
}

/* Called by board features to create a character model and place it on the character layer. */
MBMODELID MBModelCharCreate(int charNo, const int *motDataNum, BOOL linkF)
{
    MBMODELID modelId = CreateModel(charNo, 0, motDataNum, linkF, FALSE);

    MBModelLayerSet(modelId, 3);
    return modelId;
}

/* Character entries call CharModelCreate and load no data; others either link to a loaded
 * model of the same data number or load fresh data. */
static BOOL InitModelData(MBMODEL *modelP, int dataNum, BOOL linkF, BOOL dvdF)
{
    MBMODEL *linkP = NULL;
    void *data;

    modelP->linkNum = 0;
    if (linkF && modelP->charNo == -1) {
        linkP = SearchModelDataNum(dataNum);
        if (linkP) {
            modelP->modelId = Hu3DModelLink(linkP->modelId);
            modelP->dataNum = 0;
            modelP->linkP = linkP;
            linkP->linkNum++;
            return TRUE;
        }
    }

    modelP->linkP = NULL;
    if (modelP->charNo == -1) {
        if (!dvdF) {
            data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
        } else {
            data = MBModelDataRead(dataNum);
        }
        if (!data) {
            /* These remaining-memory values are read but do not affect the load path. */
            s32 modelRestMem = HuMemHeapSizeGet(2) - HuMemUsedMallocSizeGet(2);
            s32 dvdRestMem = HuMemHeapSizeGet(3) - HuMemUsedMallocSizeGet(3);
        }
    } else {
        data = NULL;
    }

    if (modelP->charNo == -1) {
        modelP->modelId = Hu3DModelCreate(data);
    } else {
        modelP->modelId = CharModelCreate(modelP->charNo, 16);
    }
    if (!linkF) {
        modelP->dataNum = 0;
    } else {
        modelP->dataNum = dataNum;
    }
    return TRUE;
}

/* Slot zero holds the model's built-in motion; additional motions are loaded into the following
 * slots. A load failure returns -1 before the motion count is set. */
static int InitMotionData(MBMODEL *modelP, int motNum, const int *motDataNum, BOOL dvdF)
{
    void *data;
    HU3D_MOTIONID motId;
    int motDataNo;
    int i;

    modelP->motId[0] = Hu3DData[modelP->modelId].motId;
    if (motDataNum == NULL) {
        modelP->motNum = 1;
        return TRUE;
    }

    data = NULL;
    for (i = 0; i < motNum; i++) {
        if (modelP->charNo == -1) {
            motDataNo = motDataNum[i];
            if (!dvdF) {
                data = HuDataSelHeapReadNum(motDataNo, 0x10000000, 2);
            } else {
                data = MBModelDataRead(motDataNo);
            }
            if (data == NULL) {
                return -1;
            }
            motId = Hu3DJointMotion(modelP->modelId, data);
        } else {
            motId = CharMotionCreate(modelP->charNo, motDataNum[i]);
        }
        if (motId < 0) {
            return -1;
        }
        modelP->motId[i + 1] = motId;
        modelP->motData[i + 1] = data;
        modelP->motDataNum[i + 1] = motDataNum[i];
    }
    modelP->motNum = motNum + 1;
    return TRUE;
}

/* Model creation finds any active model with this data number for linking; no character filter
 * is applied. */
static MBMODEL *SearchModelDataNum(int dataNum)
{
    MBMODEL *modelP;
    int i;

    for (modelP = &ModelData[1], i = 1; i < MB_MODEL_MAX; i++, modelP++) {
        if (modelP->id != 0 && modelP->dataNum == dataNum) {
            return modelP;
        }
    }
    return NULL;
}

/* Called when a board feature releases a model; linked instances are removed before their
 * source, which is killed again once its last link is gone. */
void MBModelKill(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];
    MBMODEL *searchP;
    int i;

    if (modelP->charNo == -1) {
        if (modelP->linkNum != 0) {
            for (searchP = &ModelData[1], i = 1; i < MB_MODEL_MAX; i++, searchP++) {
                if (searchP->id != 0 && searchP->linkP == modelP) {
                    MBModelKill(searchP->id);
                }
            }
            return;
        }
        if (modelP->modelId >= 0) {
            Hu3DModelKill(modelP->modelId);
            modelP->modelId = -1;
        }
        for (i = 1; i < modelP->motMax; i++) {
            if (modelP->motId[i] >= 0) {
                Hu3DMotionKill(modelP->motId[i]);
                modelP->motData[i] = NULL;
            }
        }
        if (modelP->motId) {
            HU3D_MOTIONID *motIdP = modelP->motId;

            HuMemDirectFree(motIdP);
            modelP->motId = NULL;
        }
        if (modelP->motData) {
            void **motDataP = modelP->motData;

            HuMemDirectFree(motDataP);
            modelP->motData = NULL;
        }
        if (modelP->motDataNum) {
            int *motDataNumP = modelP->motDataNum;

            HuMemDirectFree(motDataNumP);
            modelP->motDataNum = NULL;
        }
        modelP->dataNum = 0;
        if (modelP->linkP) {
            if (--modelP->linkP->linkNum == 0) {
                MBModelKill(modelP->linkP->id);
            }
        }
    } else {
        if (modelP->motId) {
            HU3D_MOTIONID *motIdP = modelP->motId;

            HuMemDirectFree(motIdP);
            modelP->motId = NULL;
        }
        if (modelP->motData) {
            void **motDataP = modelP->motData;

            HuMemDirectFree(motDataP);
            modelP->motData = NULL;
        }
        if (modelP->motDataNum) {
            int *motDataNumP = modelP->motDataNum;

            HuMemDirectFree(motDataNumP);
            modelP->motDataNum = NULL;
        }
        if (modelP->modelId >= 0) {
            modelP->modelId = -1;
        }
        CharModelKill(modelP->charNo);
        modelP->charNo = -1;
    }
    ModelNum--;
    modelP->id = 0;
    modelP->dispF = FALSE;
}

MBMODEL *MBModelGet(MBMODELID modelId)
{
    return &ModelData[modelId];
}

BOOL MBModelDispGet(MBMODELID modelId)
{
    return ModelData[modelId].dispF;
}

void MBModelDispSet(MBMODELID modelId, BOOL dispF)
{
    ModelData[modelId].dispF = dispF;
}

/* Board features call this to set the cameras that can render one model. */
void MBModelCameraSet(MBMODELID modelId, u16 cameraBit)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->cameraBit = cameraBit;
    Hu3DModelCameraSet(modelP->modelId, cameraBit);
}

int MBModelLayerGet(MBMODELID modelId)
{
    return ModelData[modelId].layer;
}

/* Board features call this to assign one model to a render layer. */
void MBModelLayerSet(MBMODELID modelId, u8 layer)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->layer = layer;
    Hu3DModelLayerSet(modelP->modelId, layer);
}

/* Moves every active engine model to one layer; the stored layer fields are unchanged. */
void MBModelLayerSetAll(u8 layer)
{
    MBMODEL *modelP;
    int i;

    for (modelP = &ModelData[1], i = 1; i < MB_MODEL_MAX; i++, modelP++) {
        if (modelP->id != 0) {
            Hu3DModelLayerSet(modelP->modelId, layer);
        }
    }
}

HU3D_MODELID MBModelIDGet(MBMODELID modelId)
{
    return ModelData[modelId].modelId;
}

void MBModelPosGet(MBMODELID modelId, HuVecF *pos)
{
    *pos = ModelData[modelId].pos;
}

void MBModelPosSetV(MBMODELID modelId, const HuVecF *pos)
{
    MBModelPosSet(modelId, pos->x, pos->y, pos->z);
}

/* Sets the model position; the stored offset is added for rendering. */
void MBModelPosSet(MBMODELID modelId, float x, float y, float z)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->pos.x = x;
    modelP->pos.y = y;
    modelP->pos.z = z;
    Hu3DModelPosSet(modelP->modelId,
        modelP->pos.x + modelP->offset.x,
        modelP->pos.y + modelP->offset.y,
        modelP->pos.z + modelP->offset.z);
}

void MBModelOffsetGet(MBMODELID modelId, HuVecF *offset)
{
    *offset = ModelData[modelId].offset;
}

void MBModelOffsetSetV(MBMODELID modelId, const HuVecF *offset)
{
    MBModelOffsetSet(modelId, offset->x, offset->y, offset->z);
}

/* Sets a model-local position offset, then refreshes the rendered position. */
void MBModelOffsetSet(MBMODELID modelId, float x, float y, float z)
{
    MBMODEL *modelP = &ModelData[modelId];
    HuVecF pos;

    modelP->offset.x = x;
    modelP->offset.y = y;
    modelP->offset.z = z;
    MBModelPosGet(modelId, &pos);
    MBModelPosSetV(modelId, &pos);
}

void MBModelRotGet(MBMODELID modelId, HuVecF *rot)
{
    *rot = ModelData[modelId].rot;
}

void MBModelRotSetV(MBMODELID modelId, const HuVecF *rot)
{
    MBModelRotSet(modelId, rot->x, rot->y, rot->z);
}

void MBModelRotSet(MBMODELID modelId, float x, float y, float z)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->rot.x = x;
    modelP->rot.y = y;
    modelP->rot.z = z;
    Hu3DModelRotSetV(modelP->modelId, &modelP->rot);
}

float MBModelRotYGet(MBMODELID modelId)
{
    return ModelData[modelId].rot.y;
}

/* Changes only yaw while preserving the model's X and Z rotations. */
void MBModelRotYSet(MBMODELID modelId, float rotY)
{
    HuVecF rot;

    MBModelRotGet(modelId, &rot);
    MBModelRotSet(modelId, rot.x, rotY, rot.z);
}

void MBModelScaleGet(MBMODELID modelId, HuVecF *scale)
{
    *scale = ModelData[modelId].scale;
}

void MBModelScaleSetV(MBMODELID modelId, const HuVecF *scale)
{
    MBModelScaleSet(modelId, scale->x, scale->y, scale->z);
}

void MBModelScaleSet(MBMODELID modelId, float x, float y, float z)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->scale.x = x;
    modelP->scale.y = y;
    modelP->scale.z = z;
    Hu3DModelScaleSetV(modelP->modelId, &modelP->scale);
}

/* Copies the engine model matrix into mtx. */
void MBModelMtxGet(MBMODELID modelId, Mtx mtx)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    PSMTXCopy(model3DP->mtx, mtx);
}

/* Replaces the engine model matrix with mtx. */
void MBModelMtxSet(MBMODELID modelId, Mtx mtx)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    PSMTXCopy(mtx, model3DP->mtx);
}

u32 MBModelAttrGet(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];

    return Hu3DModelAttrGet(modelP->modelId);
}

/* Sets model attribute bits. Loop, pause and reverse motion bits are mirrored onto the cluster
 * motion when the model has clusters. */
void MBModelAttrSet(MBMODELID modelId, u32 attr)
{
    static const u32 AttrTbl[3][3] = {
        { 0x40000002, 0xC0000002, 0x40000080 },
        { 0x40000001, 0xC0000001, 0x40000040 },
        { 0x40000004, 0xC0000004, 0x40000100 },
    };
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];
    int i;

    Hu3DModelAttrSet(modelP->modelId, attr);
    for (i = 0; i < 3; i++) {
        if ((attr & AttrTbl[i][0]) == AttrTbl[i][0]) {
            if (model3DP->hsf->clusterNum != 0) {
                Hu3DModelClusterAttrSet(modelP->modelId, 0, AttrTbl[i][1]);
            }
            Hu3DModelAttrSet(modelP->modelId, AttrTbl[i][2]);
        }
    }
}

/* Clears model attribute bits, mirroring MBModelAttrSet for cluster motion. */
void MBModelAttrReset(MBMODELID modelId, u32 attr)
{
    static const u32 AttrTbl[3][3] = {
        { 0x40000002, 0xC0000002, 0x40000080 },
        { 0x40000001, 0xC0000001, 0x40000040 },
        { 0x40000004, 0xC0000004, 0x40000100 },
    };
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];
    int i;

    Hu3DModelAttrReset(modelP->modelId, attr);
    for (i = 0; i < 3; i++) {
        if ((attr & AttrTbl[i][0]) == AttrTbl[i][0]) {
            if (model3DP->hsf->clusterNum != 0) {
                Hu3DModelClusterAttrReset(modelP->modelId, 0, AttrTbl[i][1]);
            }
            Hu3DModelAttrReset(modelP->modelId, AttrTbl[i][2]);
        }
    }
}

void MBModelAmbSet(MBMODELID modelId, float r, float g, float b)
{
    Hu3DModelAmbSet(ModelData[modelId].modelId, r, g, b);
}

/* Applies one ambient color to every active model. */
void MBModelAmbSetAll(float r, float g, float b)
{
    MBMODEL *modelP;
    int i;

    for (modelP = &ModelData[1], i = 1; i < MB_MODEL_MAX; i++, modelP++) {
        if (modelP->id != 0) {
            MBModelAmbSet(modelP->id, r, g, b);
        }
    }
}

u8 MBModelAlphaGet(MBMODELID modelId)
{
    return 255.0f * ModelData[modelId].tpLvl;
}

/* Sets model opacity from 0 (transparent) through 255 (opaque). */
void MBModelAlphaSet(MBMODELID modelId, u8 alpha)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->tpLvl = (float) alpha / 255.0f;
    Hu3DModelTPLvlSet(modelP->modelId, modelP->tpLvl);
}

float MBModelTPLvlGet(MBMODELID modelId)
{
    return ModelData[modelId].tpLvl;
}

void MBModelTPLvlSet(MBMODELID modelId, float tpLvl)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->tpLvl = tpLvl;
    Hu3DModelTPLvlSet(modelP->modelId, tpLvl);
}

void MBModelFadeSet(MBMODELID modelId, BOOL fadeF)
{
    ModelData[modelId].fadeF = fadeF;
}

/* Toggles whether this model writes depth while rendering. */
void MBModelZWriteOffSet(MBMODELID modelId, BOOL zWriteOffF)
{
    MBMODEL *modelP = &ModelData[modelId];

    if (zWriteOffF) {
        Hu3DModelAttrSet(modelP->modelId, (1 << 1));
    } else {
        Hu3DModelAttrReset(modelP->modelId, (1 << 1));
    }
}

/* Sets the camera-culling radius; a negative input disables culling. */
void MBModelCullRadiusSet(MBMODELID modelId, float radius)
{
    if (radius < 0.0f) {
        radius = -1.0f;
    }
    ModelData[modelId].cullRadius = radius;
}

/* Hooks hookModelId to objName on modelId, then zeroes the hooked model's stored base position;
 * its offset remains applied. */
void MBModelHookSet(MBMODELID modelId, char *objName, MBMODELID hookModelId)
{
    MBMODEL *modelP = &ModelData[modelId];
    MBMODEL *hookP = &ModelData[hookModelId];

    Hu3DModelHookSet(modelP->modelId, objName, hookP->modelId);
    MBModelPosSet(hookModelId, 0.0f, 0.0f, 0.0f);
}

void MBModelHookReset(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];

    Hu3DModelHookReset(modelP->modelId);
}

void MBModelHookObjReset(MBMODELID modelId, char *objName)
{
    MBMODEL *modelP = &ModelData[modelId];

    Hu3DModelHookObjReset(modelP->modelId, objName);
}

/* Plays a sound at the model's stored base position; the render offset is not included. */
int MBModelSePlay(MBMODELID modelId, s16 seId)
{
    MBMODEL *modelP = &ModelData[modelId];

    return MBAudFXPosPlay(seId, &modelP->pos);
}

/* Character models enable or disable voice for one motion slot. */
void MBMotionVoiceOnSet(MBMODELID modelId, int motNo, BOOL voiceOnF)
{
    MBMODEL *modelP = &ModelData[modelId];

    if (modelP->charNo != -1) {
        CharMotionVoiceOnSet(modelP->charNo, modelP->motDataNum[motNo], voiceOnF);
    }
}

int MBMotionGet(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];

    return modelP->motNo;
}

/* Selects a motion immediately, resets speed and range, and seeks to the end for reverse flags.
 * Only loop/pause bits are cleared before attr is applied. Also cancels a pending idle return. */
void MBMotionSet(MBMODELID modelId, int motNo, u32 attr)
{
    MBMODEL *modelP = &ModelData[modelId];

    if (modelP->charNo == -1) {
        Hu3DMotionSet(modelP->modelId, modelP->motId[motNo]);
    } else {
        CharMotionSet(modelP->charNo, modelP->motId[motNo]);
    }
    Hu3DMotionSpeedSet(modelP->modelId, 1.0f);
    modelP->motStart = 0.0f;
    if (modelP->charNo == -1) {
        modelP->motEnd = Hu3DMotionMaxTimeGet(modelP->modelId);
    } else {
        modelP->motEnd = CharMotionMaxTimeGet(modelP->charNo);
    }
    if (attr & (0x40000000 | (1 << 2) | (1 << 5))) {
        if (modelP->charNo == -1) {
            Hu3DMotionTimeSet(modelP->modelId, modelP->motEnd);
        } else {
            CharMotionTimeSet(modelP->charNo, modelP->motEnd);
        }
    }
    Hu3DModelAttrReset(modelP->modelId, 0x40000000 | (1 << 0) | (1 << 1));
    Hu3DModelAttrSet(modelP->modelId, attr);
    modelP->motNo = motNo;
    modelP->motIdleF = FALSE;
}

/* Same as MBMotionSet, but arms ModelManExec to switch to the idle motion once this one ends. */
void MBMotionPlay(MBMODELID modelId, int motNo, u32 attr)
{
    MBMODEL *modelP = &ModelData[modelId];

    if (modelP->charNo == -1) {
        Hu3DMotionSet(modelP->modelId, modelP->motId[motNo]);
    } else {
        CharMotionSet(modelP->charNo, modelP->motId[motNo]);
    }
    Hu3DMotionSpeedSet(modelP->modelId, 1.0f);
    modelP->motStart = 0.0f;
    if (modelP->charNo == -1) {
        modelP->motEnd = Hu3DMotionMaxTimeGet(modelP->modelId);
    } else {
        modelP->motEnd = CharMotionMaxTimeGet(modelP->charNo);
    }
    if (attr & (0x40000000 | (1 << 2) | (1 << 5))) {
        if (modelP->charNo == -1) {
            Hu3DMotionTimeSet(modelP->modelId, modelP->motEnd);
        } else {
            CharMotionTimeSet(modelP->charNo, modelP->motEnd);
        }
    }
    Hu3DModelAttrReset(modelP->modelId, 0x40000000 | (1 << 0) | (1 << 1));
    Hu3DModelAttrSet(modelP->modelId, attr);
    modelP->motNo = motNo;
    modelP->motIdleF = TRUE;
}

int MBMotionIDCurGet(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];
    int motNo = modelP->motNo;
    int curNo = motNo;

    return MBMotionIDGet(modelId, curNo);
}

int MBMotionIDGet(MBMODELID modelId, int motNo)
{
    MBMODEL *modelP = &ModelData[modelId];

    return modelP->motId[motNo];
}

/* Starts a blend to another motion. Shared motStart is reset to zero and motEnd to the current
 * main-motion maximum before the call. Cancels a pending idle return. */
void MBMotionShiftSet(MBMODELID modelId, int motNo, float start, float end, u32 attr)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->motStart = 0.0f;
    if (modelP->charNo == -1) {
        modelP->motEnd = Hu3DMotionMaxTimeGet(modelP->modelId);
    } else {
        modelP->motEnd = CharMotionMaxTimeGet(modelP->charNo);
    }
    if (modelP->charNo == -1) {
        Hu3DMotionShiftSet(modelP->modelId, modelP->motId[motNo], start, end, attr);
    } else {
        CharMotionShiftSet(modelP->charNo, modelP->motId[motNo], start, end, attr);
    }
    modelP->motNo = motNo;
    modelP->motIdleF = FALSE;
}

/* Same as MBMotionShiftSet, but arms ModelManExec to return to the idle motion afterwards. */
void MBMotionShiftPlay(MBMODELID modelId, int motNo, float start, float end, u32 attr)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->motStart = 0.0f;
    if (modelP->charNo == -1) {
        modelP->motEnd = Hu3DMotionMaxTimeGet(modelP->modelId);
    } else {
        modelP->motEnd = CharMotionMaxTimeGet(modelP->charNo);
    }
    if (modelP->charNo == -1) {
        Hu3DMotionShiftSet(modelP->modelId, modelP->motId[motNo], start, end, attr);
    } else {
        CharMotionShiftSet(modelP->charNo, modelP->motId[motNo], start, end, attr);
    }
    modelP->motNo = motNo;
    modelP->motIdleF = TRUE;
}

/* Returns the engine ID of the motion currently being blended in, or negative if none. */
int MBMotionShiftIDGet(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];

    return Hu3DMotionShiftIDGet(modelP->modelId);
}

/* Sets the motion slot ModelManExec shifts to after a MBMotionPlay/ShiftPlay motion ends. */
void MBMotionIdleSet(MBMODELID modelId, int motNo)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->motIdle = motNo;
}

/* Loads a motion into slot motNo; a negative motNo picks the first free slot. The input model ID
 * is reused below to hold the created motion ID. Character data closes immediately and its data
 * number is not stored in motData; motNum increments even on failure. */
void MBMotionNoCreate(MBMODELID modelIdIn, int dataNum, int motNoIn)
{
    int motNo = motNoIn;
    MBMODELID modelId = modelIdIn;
    MBMODEL *modelP = &ModelData[modelId];
    int i;

    if (motNo < 0) {
        for (i = 1; i < modelP->motMax; i++) {
            if (modelP->motId[i] == -1) {
                break;
            }
        }
        motNo = i;
    }
    if (modelP->charNo == -1) {
        modelP->motData[motNo] = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
        modelId = Hu3DJointMotion(modelP->modelId, modelP->motData[motNo]);
    } else {
        modelId = CharMotionCreate(modelP->charNo, dataNum);
        CharMotionDataClose(modelP->charNo);
    }
    modelP->motId[motNo] = modelId;
    modelP->motDataNum[motNo] = dataNum;
    modelP->motNum++;
}

/* Same as MBMotionNoCreate, but reads the motion through MBModelDataRead. */
void MBMotionNoDvdFileCreate(MBMODELID modelIdIn, int dataNum, int motNoIn)
{
    int motNo = motNoIn;
    MBMODELID modelId = modelIdIn;
    MBMODEL *modelP = &ModelData[modelId];
    int i;

    if (motNo < 0) {
        for (i = 1; i < modelP->motMax; i++) {
            if (modelP->motId[i] == -1) {
                break;
            }
        }
        motNo = i;
    }
    if (modelP->charNo == -1) {
        modelP->motData[motNo] = MBModelDataRead(dataNum);
        modelId = Hu3DJointMotion(modelP->modelId, modelP->motData[motNo]);
    } else {
        modelId = CharMotionCreate(modelP->charNo, dataNum);
        CharMotionDataClose(modelP->charNo);
    }
    modelP->motId[motNo] = modelId;
    modelP->motDataNum[motNo] = dataNum;
    modelP->motNum++;
}

/* Loads a motion into the first free nonzero slot and returns the slot. A full table falls
 * through to an out-of-bounds slot instead of failing. */
int MBMotionCreate(MBMODELID modelIdIn, int dataNum)
{
    int motNo = -1;
    MBMODELID modelId = modelIdIn;
    MBMODEL *modelP = &ModelData[modelId];
    int i;

    if (motNo < 0) {
        for (i = 1; i < modelP->motMax; i++) {
            if (modelP->motId[i] == -1) {
                break;
            }
        }
        motNo = i;
    }
    if (modelP->charNo == -1) {
        modelP->motData[motNo] = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
        modelId = Hu3DJointMotion(modelP->modelId, modelP->motData[motNo]);
    } else {
        modelId = CharMotionCreate(modelP->charNo, dataNum);
        CharMotionDataClose(modelP->charNo);
    }
    modelP->motId[motNo] = modelId;
    modelP->motDataNum[motNo] = dataNum;
    modelP->motNum++;
    return motNo;
}

/* Same as MBMotionCreate, but reads the motion through MBModelDataRead. */
int MBMotionDvdFileCreate(MBMODELID modelIdIn, int dataNum)
{
    int motNo = -1;
    MBMODELID modelId = modelIdIn;
    MBMODEL *modelP = &ModelData[modelId];
    int i;

    if (motNo < 0) {
        for (i = 1; i < modelP->motMax; i++) {
            if (modelP->motId[i] == -1) {
                break;
            }
        }
        motNo = i;
    }
    if (modelP->charNo == -1) {
        modelP->motData[motNo] = MBModelDataRead(dataNum);
        modelId = Hu3DJointMotion(modelP->modelId, modelP->motData[motNo]);
    } else {
        modelId = CharMotionCreate(modelP->charNo, dataNum);
        CharMotionDataClose(modelP->charNo);
    }
    modelP->motId[motNo] = modelId;
    modelP->motDataNum[motNo] = dataNum;
    modelP->motNum++;
    return motNo;
}

/* Releases one motion slot. If it is the current or incoming motion, the base motion (slot 0)
 * is selected first. */
void MBMotionKill(MBMODELID modelId, int motNo)
{
    MBMODEL *modelP = &ModelData[modelId];
    MBMODEL *resetP;

    if (Hu3DMotionIDGet(modelP->modelId) != -1) {
        if (modelP->motId[motNo] == Hu3DMotionIDGet(modelP->modelId)
            || modelP->motId[motNo] == MBMotionShiftIDGet(modelId)) {
            resetP = &ModelData[modelId];
            if (resetP->charNo == -1) {
                Hu3DMotionSet(resetP->modelId, resetP->motId[0]);
            } else {
                CharMotionSet(resetP->charNo, resetP->motId[0]);
            }
            Hu3DMotionSpeedSet(resetP->modelId, 1.0f);
            resetP->motStart = 0.0f;
            if (resetP->charNo == -1) {
                resetP->motEnd = Hu3DMotionMaxTimeGet(resetP->modelId);
            } else {
                resetP->motEnd = CharMotionMaxTimeGet(resetP->charNo);
            }
            Hu3DModelAttrReset(resetP->modelId, 0x40000000 | (1 << 0) | (1 << 1));
            Hu3DModelAttrSet(resetP->modelId, 0);
            resetP->motNo = 0;
            resetP->motIdleF = FALSE;
        }
    }
    if (modelP->motId[motNo] >= 0) {
        if (modelP->charNo == -1) {
            Hu3DMotionKill(modelP->motId[motNo]);
            HuMemDirectFree(modelP->motData[motNo]);
            modelP->motData[motNo] = NULL;
        } else {
            CharMotionKill(modelP->charNo, modelP->motId[motNo]);
        }
        modelP->motId[motNo] = -1;
        modelP->motDataNum[motNo] = 0;
    }
    modelP->motNum--;
}

/* Returns the current playback frame of the model's active motion. */
float MBMotionTimeGet(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];
    float time;

    if (modelP->charNo == -1) {
        time = Hu3DData[modelP->modelId].motWork.time;
    } else {
        time = CharMotionTimeGet(modelP->charNo);
    }
    return time;
}

/* Seeks the active motion; models with clusters or shape motion are seeked to the same frame. */
void MBMotionTimeSet(MBMODELID modelId, float time)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    if (modelP->charNo == -1) {
        Hu3DMotionTimeSet(modelP->modelId, time);
        if (model3DP->hsf->clusterNum != 0) {
            MBMotionClusterTimeSet(modelId, 0, time);
        }
        MBMotionShapeTimeSet(modelId, time);
    } else {
        CharMotionTimeSet(modelP->charNo, time);
    }
}

float MBMotionMaxTimeGet(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];
    float time;

    if (modelP->charNo == -1) {
        time = Hu3DMotionMaxTimeGet(modelP->modelId);
    } else {
        time = CharMotionMaxTimeGet(modelP->charNo);
    }
    return time;
}

float MBMotionSpeedGet(MBMODELID modelId)
{
    HU3D_MODEL *model3DP;
    MBMODEL *modelP = &ModelData[modelId];

    model3DP = &Hu3DData[modelP->modelId];
    return model3DP->motWork.speed;
}

/* Sets motion playback speed (including cluster and shape motion) and the blend speed. */
void MBMotionSpeedSet(MBMODELID modelId, float speed)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    if (modelP->charNo == -1) {
        Hu3DMotionSpeedSet(modelP->modelId, speed);
        if (model3DP->hsf->clusterNum != 0) {
            MBMotionClusterSpeedSet(modelId, 0, speed);
        }
        MBMotionShapeSpeedSet(modelId, speed);
    } else {
        CharMotionSpeedSet(modelP->charNo, speed);
    }
    model3DP = &Hu3DData[modelP->modelId];
    model3DP->motShiftWork.speed = speed;
}

BOOL MBMotionEndCheck(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];
    BOOL result;

    if (modelP->charNo == -1) {
        result = Hu3DMotionEndCheck(modelP->modelId);
    } else {
        result = CharMotionEndCheck(modelP->charNo);
    }
    return result;
}

/* Updates nonnegative playback bounds and passes the stored frame range to the engine. */
void MBMotionStartEndSet(MBMODELID modelId, s16 start, s16 end)
{
    MBMODEL *modelP = &ModelData[modelId];

    if (start >= 0) {
        modelP->motStart = start;
    }
    if (end >= 0) {
        modelP->motEnd = end;
    }
    Hu3DMotionStartEndSet(modelP->modelId, modelP->motStart, modelP->motEnd);
}

void MBMotionLoopSet(MBMODELID modelId, BOOL loopF)
{
    MBMODEL *modelP = &ModelData[modelId];

    if (loopF) {
        Hu3DModelAttrSet(modelP->modelId, 0x40000001);
    } else {
        Hu3DModelAttrReset(modelP->modelId, 0x40000001);
    }
}

float MBMotionShapeTimeGet(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    return model3DP->motShapeWork.time;
}

/* Selects a shape motion and resets its speed. Reverse starts at the main-motion maximum;
 * attribute bits are only added, so old shape flags persist. */
void MBMotionShapeSet(MBMODELID modelId, int motNo, u32 attr)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    model3DP->motShapeWork.speed = 1.0f;
    Hu3DMotionShapeSet(modelP->modelId, modelP->motId[motNo]);
    if (attr & (0x40000000 | (1 << 8))) {
        model3DP->motShapeWork.time = Hu3DMotionMaxTimeGet(modelP->modelId);
    }
    Hu3DModelAttrSet(modelP->modelId, attr);
}

/* Writes the shape frame directly; no range clamp is applied. */
void MBMotionShapeTimeSet(MBMODELID modelId, float time)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    model3DP->motShapeWork.time = time;
}

float MBMotionShapeMaxTimeGet(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    model3DP = &Hu3DData[modelP->modelId];
    return model3DP->motShapeWork.end;
}

void MBMotionShapeSpeedSet(MBMODELID modelId, float speed)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    model3DP->motShapeWork.speed = speed;
}

float MBMotionShapeSpeedGet(MBMODELID modelId)
{
    HU3D_MODEL *model3DP;
    MBMODEL *modelP = &ModelData[modelId];

    model3DP = &Hu3DData[modelP->modelId];
    return model3DP->motShapeWork.speed;
}

/* Checks shape time against its configured end; the reverse test reads the model attr. */
BOOL MBMotionShapeEndCheck(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    if (model3DP->attr & (0x40000000 | (1 << 8))) {
        return model3DP->motShapeWork.time <= 0.0f;
    }
    return MBMotionShapeMaxTimeGet(modelId) <= model3DP->motShapeWork.time;
}

/* Sets the shape range from the shared motStart/motEnd; negative inputs retain those shared
 * fields, which main-motion operations also change. */
void MBMotionShapeStartEndSet(MBMODELID modelId, s16 start, s16 end)
{
    MBMODEL *modelP = &ModelData[modelId];

    if (start >= 0) {
        modelP->motStart = start;
    }
    if (end >= 0) {
        modelP->motEnd = end;
    }
    Hu3DMotionShapeStartEndSet(modelP->modelId, modelP->motStart, modelP->motEnd);
}

s16 MBMotionClusterSet(MBMODELID modelId, HU3D_MOTIONID motId)
{
    MBMODEL *modelP = &ModelData[modelId];

    return Hu3DMotionClusterSet(modelP->modelId, motId);
}

s16 MBMotionClusterNoSet(MBMODELID modelId, HU3D_MOTIONID motId, s16 clusterNo)
{
    MBMODEL *modelP = &ModelData[modelId];

    return Hu3DMotionClusterNoSet(modelP->modelId, motId, clusterNo);
}

s16 MBMotionClusterAttrGet(MBMODELID modelId, s16 clusterNo)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    return model3DP->clusterAttr[clusterNo];
}

void MBMotionClusterAttrSet(MBMODELID modelId, s16 clusterNo, s32 attr)
{
    MBMODEL *modelP = &ModelData[modelId];

    Hu3DModelClusterAttrSet(modelP->modelId, clusterNo, attr);
}

void MBMotionClusterAttrReset(MBMODELID modelId, s16 clusterNo, s32 attr)
{
    MBMODEL *modelP = &ModelData[modelId];

    Hu3DModelClusterAttrReset(modelP->modelId, clusterNo, attr);
}

void MBMotionClusterReset(MBMODELID modelId, s16 clusterNo)
{
    MBMODEL *modelP = &ModelData[modelId];

    Hu3DMotionClusterReset(modelP->modelId, clusterNo);
}

float MBMotionClusterSpeedGet(MBMODELID modelId, s16 clusterNo)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    return model3DP->clusterSpeed[clusterNo];
}

void MBMotionClusterSpeedSet(MBMODELID modelId, s16 clusterNo, float speed)
{
    MBMODEL *modelP = &ModelData[modelId];

    Hu3DMotionClusterSpeedSet(modelP->modelId, clusterNo, speed);
}

float MBMotionClusterTimeGet(MBMODELID modelId, s16 clusterNo)
{
    MBMODEL *modelP = &ModelData[modelId];
    HU3D_MODEL *model3DP = &Hu3DData[modelP->modelId];

    return model3DP->clusterTime[clusterNo];
}

void MBMotionClusterTimeSet(MBMODELID modelId, s16 clusterNo, float time)
{
    MBMODEL *modelP = &ModelData[modelId];

    Hu3DMotionClusterTimeSet(modelP->modelId, clusterNo, time);
}

float MBMotionClusterMaxTimeGet(MBMODELID modelId, s16 clusterNo)
{
    MBMODEL *modelP = &ModelData[modelId];

    return Hu3DMotionClusterMaxTimeGet(modelP->modelId, clusterNo);
}

void MBModelShadowSet(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];

    Hu3DModelShadowSet(modelP->modelId);
}

void MBModelShadowReset(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];

    Hu3DModelShadowReset(modelP->modelId);
}

void MBModelShadowMapSet(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];

    Hu3DModelShadowMapSet(modelP->modelId);
}

void MBModelShadowMapReset(MBMODELID modelId)
{
    MBMODEL *modelP = &ModelData[modelId];

    Hu3DModelShadowMapReset(modelP->modelId);
}

/* Attaches the model to a masu; ModelManExec then derives its transform from that masu's matrix
 * (masuId 0 means no attachment). */
void MBModelMasuHookSet(MBMODELID modelId, s16 masuId)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->masuId = masuId;
}

/* Bit 0 drops the masu matrix translation; bit 1 drops its rotation and scale. */
void MBModelMasuHookAttrSet(MBMODELID modelId, u16 attr)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->masuAttr = (u16) (modelP->masuAttr | attr);
}

void MBModelMasuHookAttrReset(MBMODELID modelId, u16 attr)
{
    MBMODEL *modelP = &ModelData[modelId];

    modelP->masuAttr &= ~attr;
}

/* Reads a data file, preferring the ARAM copy of its directory, then a cached DVD directory
 * header (one cache entry per directory number), and falling back to the data heap. */
void *MBModelDataRead(int dataNum)
{
    DATADIRCACHE *cacheP = DataDirCache;
    u32 dirNum = (u32) dataNum >> 16;
    int i;
    void *data;

    if (HuARDirCheck(dataNum)) {
        data = HuAR_ARAMtoMRAMFileRead(dataNum, 0x10000000, 2);
    } else {
        for (i = 0; i < DataDirCacheNum; i++, cacheP++) {
            if (cacheP->dir == dirNum) {
                break;
            }
        }
        if (i >= DataDirCacheNum) {
            cacheP->dir = dirNum;
            cacheP->dirHeader = HuDataDVDDirOpen(dataNum, 0x10000000);
            DataDirCacheNum++;
        }
        data = HuDataDVDDirFileRead(dataNum, cacheP->dirHeader, 0x10000000, 2);
    }
    if (!data) {
        data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    }
    return data;
}

int MBModelStub0(void)
{
    return 0;
}

void MBModelStub1(void)
{
}
