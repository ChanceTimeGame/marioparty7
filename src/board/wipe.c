// Board scene transitions and their full-screen special wipe effects.
#include "dolphin.h"
#define MATH_CPLUSPLUS_INLINE
#include "math.h"
#include "string.h"

#include "game/data.h"
#include "game/animdata.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/init.h"
#include "game/memory.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"
#include "humath.h"

/* Board engine functions used here; no shared board headers exist yet. */
extern BOOL MBTutorialExitReqGet(void);
extern BOOL MBKillCheck(void);
extern BOOL MBPauseFlagCheck(void);
extern void *MBMalloc(s32 size);
extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);
extern u32 MBRandMod(u32 n);
extern int MBAudFXPlay(int seId);
extern void MBMtxRot(Mtx m, float x, float y, float z);

void MBWipeSpecialKill(void);
void MBWipeSpecialWait(void);

#define WIPE_DATANUM(dir, file) ((dir) | (file))
#define WIPE_FLAG_TUTORIAL_EXIT 65551
#define WIPE_DEFAULT_FRAMES 21

typedef struct WipeSpecialData_s {
    /* 0x00 */ BOOL active; // Whether the special wipe update callback is running.
    /* 0x04 */ int mode; // IN prepares captured effects or shrinks an image; OUT animates the prepared effect.
    /* 0x08 */ int incomingComplete; // TRUE after capture setup or the incoming image animation finishes.
    /* 0x0C */ s16 updateType; // Special wipe update variant from 1 to 9; zero stops its callback.
    /* 0x0E */ s16 elapsedFrames; // Elapsed update frames for the current wipe.
    /* 0x10 */ s16 durationFrames; // Requested wipe duration in update frames.
    /* 0x12 */ s16 masuModelId[4]; // Model IDs for the four board-space wipe shapes.
    /* 0x1A */ s16 hookModelId; // Model ID for the screen-space update and draw callback.
    /* 0x1C */ u32 textureBytes; // Bytes allocated for the saved 320-by-240 RGB565 screen image.
    /* 0x20 */ u16 *screenTexture; // Saved screen image used by the special wipe renderers.
    /* 0x24 */ void *effectWork; // Per-effect animation data for grid, paper, image, or crack wipes.
    /* 0x28 */ int drawType; // Variant from 1 to 9; the hook draws grid, paper, image, and crack effects for types 5 to 9.
} WIPE_SPECIAL_DATA;

typedef struct WipeGridEntry_s {
    /* 0x00 */ Vec pos; // Grid-entry position in screen coordinates; the last row and column are off-screen.
    /* 0x0C */ Mtx transform; // Per-cell scale and rotation during the grid wipe.
} WIPE_GRID_ENTRY;

typedef struct WipeGridWork_s {
    /* 0x00 */ int xCount; // Number of grid columns, including edge cells.
    /* 0x04 */ int yCount; // Number of grid rows, including edge cells.
    /* 0x08 */ int count; // Number of grid entries initialized in entry.
    /* 0x0C */ WIPE_GRID_ENTRY entry[88]; // 11-by-8 grid; drawing uses the first 10-by-7 as tile centers.
} WIPE_GRID_WORK;

typedef struct WipeImageWork_s {
    /* 0x00 */ int imageNo; // Selected wipe image animation index.
    /* 0x04 */ float centerX; // Image center X in the 576-pixel-wide image viewport.
    /* 0x08 */ float centerY; // Image center Y in the 480-pixel-high image viewport.
    /* 0x0C */ float unk0C; // No code names this field.
    /* 0x10 */ float size; // Image square side length in screen pixels.
    /* 0x14 */ float alpha; // Image opacity from 0.0 to 1.0.
} WIPE_IMAGE_WORK;

typedef struct WipeCrackEdge_s {
    /* 0x00 */ Vec a; // First endpoint of the shard edge, in screen pixels.
    /* 0x0C */ Vec b; // Second endpoint of the shard edge, in screen pixels.
    /* 0x18 */ Vec normal; // Outward side-wall normal of the edge.
} WIPE_CRACK_EDGE;

typedef struct WipeCrackPiece_s {
    /* 0x000 */ Vec pos; // Current shard origin on screen (also the Voronoi site).
    /* 0x00C */ Vec start; // Shard origin before the animation starts.
    /* 0x018 */ int edgeCount; // Number of used entries in edge.
    /* 0x01C */ WIPE_CRACK_EDGE edge[16]; // Boundary edges of the shard cell.
    /* 0x25C */ Mtx mtx; // Model matrix of the shard while it flies away.
    /* 0x28C */ int unk28C; // Set to 1 at creation; never read.
    /* 0x290 */ Vec end; // Origin the shard flies toward, pushed 500 pixels out from screen center.
    /* 0x29C */ float delay; // Distance from screen center over 500; scales the start delay.
    /* 0x2A0 */ Vec rotStart; // Initial tilt in degrees (x and y used).
    /* 0x2AC */ Vec rotEnd; // Final tilt in degrees (x and y used).
    /* 0x2B8 */ u8 unk2B8[0xC];
} WIPE_CRACK_PIECE;

typedef struct WipeCrackWork_s {
    /* 0x0000 */ WIPE_CRACK_PIECE piece[54]; // 50 shards followed by 4 mirrored helper sites.
} WIPE_CRACK_WORK;

static void WipeMasuMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
static void WipeSpecialDraw(HU3D_MODEL *model, Mtx *mtx);
static void WipeShapeUpdate(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData);
static void WipeGridUpdate(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData);
static void WipePaperUpdate(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData);
static void WipeCrackUpdate(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData);
static void WipeImageUpdate(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData);
static void WipeGridDraw(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData);
static void WipePaperDraw(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData);
static void WipeCrackDraw(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData);
static void WipeImageDraw(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData);

static int WipeMasuFileTbl[4] = {
    WIPE_DATANUM(0x70000, 11),
    WIPE_DATANUM(0x70000, 12),
    WIPE_DATANUM(0x70000, 14),
    WIPE_DATANUM(0x70000, 13),
};

static int WipeImageFileTbl[4] = {
    WIPE_DATANUM(0x70000, 15),
    WIPE_DATANUM(0x70000, 17),
    WIPE_DATANUM(0x70000, 16),
    WIPE_DATANUM(0x70000, 18),
};

static void (*FadeFunc[9])(HU3D_MODEL *, Mtx *, WIPE_SPECIAL_DATA *) = {
    WipeShapeUpdate, WipeShapeUpdate, WipeShapeUpdate, WipeShapeUpdate, WipeGridUpdate,
    WipePaperUpdate, WipeImageUpdate, WipeImageUpdate, WipeCrackUpdate,
};

static Vec PaperLightPos = { 0.0f, 0.0f, 1000.0f };
static Vec PaperLightDir = { 0.0f, 0.0f, -1.0f };

static WIPE_SPECIAL_DATA WipeSpecialWork;
static ANIMDATA *WipeImageAnim[4];

// Starts a standard wipe unless a tutorial exit is pending; a negative duration means the default.
static inline BOOL WipeStart(s16 mode, s16 type, s16 duration)
{
    BOOL started;

    if (_CheckFlag(WIPE_FLAG_TUTORIAL_EXIT) && MBTutorialExitReqGet()) {
        started = FALSE;
    } else {
        if (duration < 0) {
            duration = WIPE_DEFAULT_FRAMES;
        }
        WipeCreate(mode, type, duration);
        started = TRUE;
    }
    return started;
}

static inline void WipeStartSimple(s16 mode, s16 type, s16 duration)
{
    if (!_CheckFlag(WIPE_FLAG_TUTORIAL_EXIT) || !MBTutorialExitReqGet()) {
        if (duration < 0) {
            duration = WIPE_DEFAULT_FRAMES;
        }
        WipeCreate(mode, type, duration);
    }
}

void MBWipeCreate(s16 mode, s16 type, s16 duration)
{
    WipeStartSimple(mode, type, duration);
}

void MBWipeWait(void)
{
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
}

void MBWipeFadeOut(void)
{
    if (WipeStart(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 21)) {
        WipeColorSet(0, 0, 0);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

void MBWipeFadeIn(void)
{
    if (WipeStart(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 21)) {
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

void MBWipeWhiteFadeOut(void)
{
    if (WipeStart(WIPE_MODE_OUT, WIPE_TYPE_WHITE, 21)) {
        WipeColorSet(255, 255, 255);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

void MBWipeWhiteFadeIn(void)
{
    if (WipeStart(WIPE_MODE_IN, WIPE_TYPE_WHITE, 21)) {
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

void MBWipeDissolveFadeOut(void)
{
    if (WipeStart(WIPE_MODE_OUT, WIPE_TYPE_CROSS_COPY, 1)) {
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

void MBWipeDissolveFadeIn(void)
{
    if (WipeStart(WIPE_MODE_IN, WIPE_TYPE_CROSS_COPY, 30)) {
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

void MBWipeFadeOutTime(int duration)
{
    if (WipeStart(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, duration)) {
        WipeColorSet(0, 0, 0);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

void MBWipeFadeInTime(int duration)
{
    if (WipeStart(WIPE_MODE_IN, WIPE_TYPE_NORMAL, duration)) {
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

void MBWipeWhiteFadeOutTime(int duration)
{
    if (WipeStart(WIPE_MODE_OUT, WIPE_TYPE_WHITE, duration)) {
        WipeColorSet(255, 255, 255);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

void MBWipeWhiteFadeInTime(int duration)
{
    if (WipeStart(WIPE_MODE_IN, WIPE_TYPE_WHITE, duration)) {
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

void MBWipeDissolveFadeOutTime(int duration)
{
    if (WipeStart(WIPE_MODE_OUT, WIPE_TYPE_CROSS_COPY, duration)) {
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

void MBWipeDissolveFadeInTime(int duration)
{
    if (WipeStart(WIPE_MODE_IN, WIPE_TYPE_CROSS_COPY, duration)) {
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
}

// Board initialization creates the wipe models, the screen buffer, and retains image animations.
void MBWipeSpecialInit(void)
{
    WIPE_SPECIAL_DATA *wipeData = &WipeSpecialWork;
    u32 textureBytes;
    void *allocatedTexture;
    u16 *screenTexture;
    int i;

    memset(wipeData, 0, sizeof(*wipeData));
    for (i = 0; i < 4; i++) {
        wipeData->masuModelId[i] = Hu3DModelCreate(
            HuDataSelHeapReadNum(WipeMasuFileTbl[i], 0x10000000, HEAP_DATA));
        Hu3DModelAttrSet(wipeData->masuModelId[i], 1);
        Hu3DModelMatHookSet(wipeData->masuModelId[i], WipeMasuMatHook);
        Hu3DModelPosSet(wipeData->masuModelId[i], 0.0f, 0.0f, -100.0f);
        Hu3DModelCameraSet(wipeData->masuModelId[i], 4);
        Hu3DModelLayerSet(wipeData->masuModelId[i], 7);
    }
    wipeData->textureBytes = GXGetTexBufferSize(320, 240, GX_TF_RGB565, GX_FALSE, 0);
    textureBytes = wipeData->textureBytes;
    allocatedTexture = HuMemDirectMallocNum(HEAP_HEAP, textureBytes, 0x10000000);
    screenTexture = allocatedTexture;
    wipeData->screenTexture = screenTexture;
    DCFlushRange(wipeData->screenTexture, wipeData->textureBytes);
    wipeData->hookModelId = Hu3DHookFuncCreate(WipeSpecialDraw);
    Hu3DModelCameraSet(wipeData->hookModelId, 4);
    Hu3DModelLayerSet(wipeData->hookModelId, 6);
    for (i = 0; i < 4; i++) {
        WipeImageAnim[i] = HuSprAnimRead(
            HuDataSelHeapReadNum(WipeImageFileTbl[i], 0x10000000, HEAP_DATA));
        HuSprAnimLock(WipeImageAnim[i]);
    }
}

// Board shutdown stops an active special wipe and releases its buffer and image animations.
void MBWipeSpecialClose(void)
{
    int i;
    WIPE_SPECIAL_DATA *wipeData = &WipeSpecialWork;
    void *screenTexture;

    MBWipeSpecialKill();
    if (wipeData->screenTexture) {
        screenTexture = wipeData->screenTexture;
        HuMemDirectFree(screenTexture);
        wipeData->screenTexture = NULL;
    }
    for (i = 0; i < 4; i++) {
        if (WipeImageAnim[i]) {
            HuSprAnimKill(WipeImageAnim[i]);
            WipeImageAnim[i] = NULL;
        }
    }
}

// Callers cancel a special wipe and release the effect-specific animation data.
void MBWipeSpecialKill(void)
{
    WIPE_SPECIAL_DATA *wipeData = &WipeSpecialWork;
    void *effectData;

    if (wipeData->effectWork) {
        effectData = wipeData->effectWork;
        HuMemDirectFree(effectData);
        wipeData->effectWork = NULL;
    }
    wipeData->updateType = 0;
    wipeData->active = FALSE;
    wipeData->drawType = 0;
    wipeData->incomingComplete = 0;
}

// The board-space masu model material hook maps the saved screen image onto its surface.
static void WipeMasuMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    WIPE_SPECIAL_DATA *wipeData;
    HU3D_CAMERA *camera;
    Mtx texMtx;
    GXColor color;
    float tanFov;

    camera = &Hu3DCamera[Hu3DCameraNo];
    wipeData = &WipeSpecialWork;
    GXSetNumTexGens(1);
    tanFov = sin(M_PI * (0.5f * camera->fov) / 180.0)
        / cos(M_PI * (0.5f * camera->fov) / 180.0);
    MTXIdentity(texMtx);
    texMtx[0][0] = (-0.5f * drawObj->matrix[0][0])
        / (camera->aspect * (tanFov * drawObj->matrix[2][3]));
    texMtx[1][1] = (0.5f * drawObj->matrix[1][1])
        / (tanFov * drawObj->matrix[2][3]);
    texMtx[0][3] = 0.5f;
    texMtx[1][3] = 0.5f;
    GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_POS, GX_TEXMTX0,
        GX_FALSE, GX_PTIDENTITY);
    Hu3DTexLoad(wipeData->screenTexture, 320, 240, GX_TF_RGB565, GX_CLAMP,
        GX_CLAMP, GX_FALSE, GX_TEXMAP0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    color.a = 255.0f * (1.0f - material->invAlpha);
    GXSetTevColor(GX_TEVREG0, color);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
        GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
        GX_CA_A0);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    Hu3DMatLightSet(drawObj->model, 2, material->hiliteScale);
}

// Unused full-screen orthographic setup; the linker strips it, but its constants keep their slot.
static void WipeOrthoSet(void)
{
    Mtx44 projection;

    C_MTXOrtho(projection, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 1000.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
}

// The Hu3D hook advances the active special wipe, then draws its selected effect each frame.
static void WipeSpecialDraw(HU3D_MODEL *model, Mtx *mtx)
{
    WIPE_SPECIAL_DATA *wipeData = &WipeSpecialWork;

    if (MBKillCheck()) {
        return;
    }
    if (wipeData->active && FadeFunc[wipeData->updateType - 1]) {
        FadeFunc[wipeData->updateType - 1](model, mtx, wipeData);
    }
    switch (wipeData->drawType) {
        case 5:
            WipeGridDraw(model, mtx, wipeData);
            break;
        case 6:
            WipePaperDraw(model, mtx, wipeData);
            break;
        case 7:
        case 8:
            WipeImageDraw(model, mtx, wipeData);
            break;
        case 9:
            WipeCrackDraw(model, mtx, wipeData);
            break;
    }
}

// The special-wipe callback shrinks a saved-screen masu model or captures the current scene.
static void WipeShapeUpdate(HU3D_MODEL *model, Mtx *mtx,
    WIPE_SPECIAL_DATA *wipeData)
{
    float progress;
    float shapeScale;

    if (wipeData->mode == WIPE_MODE_OUT) {
        progress = (float)wipeData->elapsedFrames / (float)wipeData->durationFrames;
        if (!MBPauseFlagCheck()) {
            wipeData->elapsedFrames++;
        }
        // The outgoing shape starts at half scale and contracts toward zero.
        shapeScale = 0.5 * (1.0 - sin(M_PI * (90.0f * progress) / 180.0));
        Hu3DModelScaleSet(wipeData->masuModelId[wipeData->updateType - 1],
            shapeScale, shapeScale, shapeScale);
        if (wipeData->elapsedFrames > wipeData->durationFrames) {
            Hu3DModelAttrSet(wipeData->masuModelId[wipeData->updateType - 1],
                1);
            wipeData->active = FALSE;
            wipeData->drawType = 0;
            wipeData->incomingComplete = 0;
        }
    } else {
        Hu3DModelAttrReset(wipeData->masuModelId[wipeData->updateType - 1],
            1);
        Hu3DModelPosSet(wipeData->masuModelId[wipeData->updateType - 1],
            0.0f, 0.0f, -100.0f);
        Hu3DModelScaleSet(wipeData->masuModelId[wipeData->updateType - 1],
            1.0f, 1.0f, 1.0f);
        GXSetCopyFilter(GX_TRUE, RenderMode->sample_pattern, GX_TRUE,
            RenderMode->vfilter);
        Hu3DFbCopyExec(0, 0, 640, 480, GX_TF_RGB565,
            GX_TRUE, wipeData->screenTexture);
        GXPixModeSync();
        GXSetCopyFilter(RenderMode->aa, RenderMode->sample_pattern, GX_TRUE,
            RenderMode->vfilter);
        wipeData->active = FALSE;
        wipeData->incomingComplete = 1;
    }
}
// The special-wipe callback spins and shrinks captured grid cells, or prepares a new capture.
static void WipeGridUpdate(HU3D_MODEL *model, Mtx *mtx,
    WIPE_SPECIAL_DATA *wipeData)
{
    WIPE_GRID_WORK *gridWork;
    WIPE_GRID_WORK *finishedGridWork;
    WIPE_GRID_ENTRY *gridCell;
    int gridIndex;
    int columnIndex;
    float progress;
    float cellScale;

    if (wipeData->mode == WIPE_MODE_OUT) {
        gridWork = wipeData->effectWork;
        progress = (float)wipeData->elapsedFrames / (float)wipeData->durationFrames;
        if (!MBPauseFlagCheck()) {
            wipeData->elapsedFrames++;
        }
        cellScale = 1.0 - sin(M_PI * (90.0f * progress) / 180.0);
        gridCell = gridWork->entry;
        for (gridIndex = 0; gridIndex < gridWork->count; gridCell++, gridIndex++) {
            PSMTXScale(gridCell->transform, cellScale, cellScale, 1.0f);
            mtxRotCat(gridCell->transform, 0.0f, 0.0f, 180.0f * progress);
        }
        if (wipeData->elapsedFrames > wipeData->durationFrames) {
            if (wipeData->effectWork) {
                finishedGridWork = wipeData->effectWork;
                HuMemDirectFree(finishedGridWork);
                wipeData->effectWork = NULL;
            }
            wipeData->active = FALSE;
            wipeData->drawType = 0;
            wipeData->incomingComplete = 0;
        }
    } else {
        gridWork = MBMalloc(sizeof(WIPE_GRID_WORK));
        wipeData->effectWork = gridWork;
        gridWork->xCount = 11;
        gridWork->yCount = 8;
        gridWork->count = gridWork->xCount * gridWork->yCount;
        gridCell = gridWork->entry;
        for (gridIndex = 0; gridIndex < 8; gridIndex++) {
            for (columnIndex = 0; columnIndex < 11; gridCell++, columnIndex++) {
                gridCell->pos.x = 320.0f / (gridWork->xCount - 1)
                    + (640.0f * columnIndex) / (gridWork->xCount - 1);
                gridCell->pos.y = 240.0f / (gridWork->yCount - 1)
                    + (480.0f * gridIndex) / (gridWork->yCount - 1);
                gridCell->pos.z = -100.0f;
                PSMTXIdentity(gridCell->transform);
            }
        }
        GXSetCopyFilter(GX_TRUE, RenderMode->sample_pattern, GX_TRUE,
            RenderMode->vfilter);
        Hu3DFbCopyExec(0, 0, 640, 480, GX_TF_RGB565,
            GX_TRUE, wipeData->screenTexture);
        GXPixModeSync();
        GXSetCopyFilter(RenderMode->aa, RenderMode->sample_pattern, GX_TRUE,
            RenderMode->vfilter);
        wipeData->active = FALSE;
        wipeData->incomingComplete = 1;
    }
}

// The outgoing paper callback computes the 64 samples' fold angles for the current frame.

static void WipeGridDraw(HU3D_MODEL *model, Mtx *mtx,
    WIPE_SPECIAL_DATA *wipeData)
{
    WIPE_GRID_WORK *gridWork = wipeData->effectWork;
    WIPE_GRID_ENTRY *gridCell;
    Mtx drawMtx;
    Mtx44 projection;
    GXColor color = { 255, 255, 255, 255 };
    float tileWidth;
    float tileHeight;
    int rowIndex;
    int columnIndex;

    C_MTXOrtho(projection, 0.0f, 480.0f,
        0.0f, 640.0f, 0.0f, 1000.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    GXSetScissor(0, 0, 640, 480);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0,
        GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0,
        GX_DF_CLAMP, GX_AF_SPOT);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA,
        GX_LO_NOOP);
    Hu3DTexLoad(wipeData->screenTexture, 320, 240, GX_TF_RGB565, GX_CLAMP,
        GX_CLAMP, GX_FALSE, GX_TEXMAP0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
        GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
        GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);

    tileWidth = 640.0f / (gridWork->xCount - 1);
    tileHeight = 480.0f / (gridWork->yCount - 1);
    for (rowIndex = 0; rowIndex < gridWork->yCount - 1; rowIndex++) {
        for (columnIndex = 0; columnIndex < gridWork->xCount - 1; columnIndex++) {
            gridCell = &gridWork->entry[columnIndex + (rowIndex * gridWork->xCount)];
            PSMTXTrans(drawMtx, gridCell->pos.x, gridCell->pos.y, gridCell->pos.z);
            PSMTXConcat(drawMtx, gridCell->transform, drawMtx);
            GXLoadPosMtxImm(drawMtx, GX_PNMTX0);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition3f32(0.5f * -tileWidth, 0.5f * -tileHeight, 0.0f);
            GXTexCoord2f32((float)columnIndex / (gridWork->xCount - 1),
                (float)rowIndex / (gridWork->yCount - 1));
            GXPosition3f32(0.5f * tileWidth, 0.5f * -tileHeight, 0.0f);
            GXTexCoord2f32((float)(columnIndex + 1) / (gridWork->xCount - 1),
                (float)rowIndex / (gridWork->yCount - 1));
            GXPosition3f32(0.5f * tileWidth, 0.5f * tileHeight, 0.0f);
            GXTexCoord2f32((float)(columnIndex + 1) / (gridWork->xCount - 1),
                (float)(rowIndex + 1) / (gridWork->yCount - 1));
            GXPosition3f32(0.5f * -tileWidth, 0.5f * tileHeight, 0.0f);
            GXTexCoord2f32((float)columnIndex / (gridWork->xCount - 1),
                (float)(rowIndex + 1) / (gridWork->yCount - 1));
        }
    }
}

// Rotation in degrees of the paper image for each player group; also reused by the crack wipe.
static const float WipeCrackRotZ[4] = { -45.0f, 135.0f, -135.0f, 45.0f };

// The special-wipe callback advances the paper wipe, or captures the screen and picks its tilt.
static void WipePaperUpdate(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData)
{
    float *rotZ;
    float progress;
    int grp;
    int playerNo;
    float *finishedRotZ;
    int tmpGrp;

    if (wipeData->mode == WIPE_MODE_OUT) {
        rotZ = wipeData->effectWork;
        progress = (float)wipeData->elapsedFrames / (float)wipeData->durationFrames;
        if (!MBPauseFlagCheck()) {
            wipeData->elapsedFrames++;
        }
        if (wipeData->elapsedFrames > wipeData->durationFrames) {
            if (wipeData->effectWork) {
                finishedRotZ = wipeData->effectWork;
                HuMemDirectFree(finishedRotZ);
                wipeData->effectWork = NULL;
            }
            wipeData->active = FALSE;
            wipeData->drawType = 0;
            wipeData->incomingComplete = 0;
        }
    } else {
        rotZ = MBMalloc(sizeof(float));
        wipeData->effectWork = rotZ;
        playerNo = GwSystem.turnPlayerNo;
        tmpGrp = GwPlayer[playerNo].grp;
        grp = tmpGrp;
        if (grp < 0) {
            grp = 0;
        } else if (grp > 3) {
            grp = 3;
        }
        *rotZ = WipeCrackRotZ[grp];
        GXSetCopyFilter(GX_TRUE, RenderMode->sample_pattern, GX_TRUE, RenderMode->vfilter);
        Hu3DFbCopyExec(0, 0, 640, 480, GX_TF_RGB565, GX_TRUE, wipeData->screenTexture);
        GXPixModeSync();
        GXSetCopyFilter(RenderMode->aa, RenderMode->sample_pattern, GX_TRUE, RenderMode->vfilter);
        wipeData->active = FALSE;
        wipeData->incomingComplete = 1;
    }
}

// The Hu3D draw hook scrolls a tiled paper image across the saved screen at the stored tilt.
static void WipePaperDraw(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData)
{
    float *rotZ = wipeData->effectWork;
    ANIMBMP *bmp;
    float progress;
    Mtx posMtx;
    Mtx texMtx;
    Mtx44 projection;
    GXTexObj texObj;

    C_MTXOrtho(projection, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 1000.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    GXSetScissor(0, 0, 640, 480);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    Hu3DTexLoad(wipeData->screenTexture, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE,
        GX_TEXMAP0);

    bmp = WipeImageAnim[3]->bmp;
    GXInitTexObj(&texObj,
        (u8 *)bmp->data + bmp->sizeX * ((wipeData->elapsedFrames % 16) * bmp->sizeX), bmp->sizeX,
        bmp->sizeX, GX_TF_IA4, GX_REPEAT, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
        GX_ANISO_1);
    GXLoadTexObj(&texObj, GX_TEXMAP1);
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(2);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_ONE, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_SPOT);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    PSMTXIdentity(posMtx);
    GXLoadPosMtxImm(posMtx, GX_PNMTX0);
    progress = (float)wipeData->elapsedFrames / (float)wipeData->durationFrames;
    PSMTXTrans(texMtx, -0.5f, -0.41666666f, 0.0f);
    mtxRotCat(texMtx, 0.0f, 0.0f, *rotZ);
    mtxTransCat(texMtx, 0.5f, 1.3166666f + (-1.8f * progress), 0.0f);
    GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX2x4);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(0.0f, 0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(640.0f, 0.0f, 0.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(640.0f, 640.0f, 0.0f);
    GXTexCoord2f32(1.0f, 1.3333334f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(0.0f, 640.0f, 0.0f);
    GXTexCoord2f32(0.0f, 1.3333334f);
    GXTexCoord2f32(0.0f, 1.0f);
}


// Crack seeds for the four possible shatter patterns; one is picked at random per wipe.
static const u32 WipeCrackSeedTbl[4] = { 0xC8AC6B59, 0x1EA45361, 0x09EF66FD, 0x8E4EBAB5 };

static u32 WipeCrackRngState = 1;
static GXColor WipeCrackLightColor = { 255, 255, 255, 255 };
static GXColor WipeCrackMatColor = { 255, 255, 255, 255 };
static GXColor WipeCrackAmbColor = { 0, 0, 0, 255 };

static void WipeCrackSrand(u32 seed);
static float WipeCrackRand(void);
static void WipeCrackSort(float *list, int count);
static BOOL WipeCrackScale(Vec *mid1, Vec *mid2, Vec *dir1, Vec *dir2, float *out);
static void WipeCrackInit(WIPE_CRACK_WORK *work);

// The special-wipe callback flies the shards outward, or captures the screen and builds them.
static void WipeCrackUpdate(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData)
{
    WIPE_CRACK_WORK *finishedWork;
    int i;
    s16 delay;
    WIPE_CRACK_PIECE *piece;
    float t;
    float sinVal;
    Vec local;

    if (wipeData->mode == WIPE_MODE_OUT) {
        piece = wipeData->effectWork;
        local.x = (float)wipeData->elapsedFrames / (float)wipeData->durationFrames;
        if (!MBPauseFlagCheck()) {
            if (wipeData->elapsedFrames == 0) {
                MBAudFXPlay(0x437);
            }
            wipeData->elapsedFrames++;
        }
        for (i = 0; i < 50; i++, piece++) {
            delay = 32.0f * piece->delay;
            if (wipeData->elapsedFrames >= delay) {
                t = (float)(wipeData->elapsedFrames - delay) / (float)(wipeData->durationFrames - delay);
                piece->pos.x = piece->start.x + t * (piece->end.x - piece->start.x);
                piece->pos.y = piece->start.y + t * (piece->end.y - piece->start.y);
                sinVal = MBSinDeg(90.0f * t);
                local.y = piece->rotStart.x + sinVal * (piece->rotEnd.x - piece->rotStart.x);
                local.z = piece->rotStart.y + sinVal * (piece->rotEnd.y - piece->rotStart.y);
                MBMtxRot(piece->mtx, local.y, local.z, 0.0f);
                mtxTransCat(piece->mtx, piece->pos.x, piece->pos.y, -500.0f);
            }
        }
        if (wipeData->elapsedFrames > wipeData->durationFrames) {
            if (wipeData->effectWork) {
                finishedWork = wipeData->effectWork;
                HuMemDirectFree(finishedWork);
                wipeData->effectWork = NULL;
            }
            wipeData->active = FALSE;
            wipeData->drawType = 0;
            wipeData->incomingComplete = 0;
        }
    } else {
        wipeData->effectWork = piece = MBMalloc(sizeof(WIPE_CRACK_WORK));
        WipeCrackInit((WIPE_CRACK_WORK *)piece);
        GXSetCopyFilter(GX_TRUE, RenderMode->sample_pattern, GX_TRUE, RenderMode->vfilter);
        Hu3DFbCopyExec(0, 0, 640, 480, GX_TF_RGB565, GX_TRUE, wipeData->screenTexture);
        GXPixModeSync();
        GXSetCopyFilter(RenderMode->aa, RenderMode->sample_pattern, GX_TRUE, RenderMode->vfilter);
        wipeData->active = FALSE;
        wipeData->incomingComplete = 1;
    }
}

// Scatters 50 shard sites over the screen, then cuts each site's Voronoi cell from its
// neighbors (plus mirrored copies across the screen edges) into a list of boundary edges.
static void WipeCrackInit(WIPE_CRACK_WORK *work)
{
    WIPE_CRACK_PIECE *piece;
    WIPE_CRACK_PIECE *other;
    float tList[54];
    Vec mid1;
    Vec mid2;
    Vec p0;
    Vec p1;
    Vec dir;
    Vec perp1;
    Vec perp2;
    HuVec2f t;
    float dist;
    float distSq;
    int i;
    int j;
    int l;
    int m;
    int tCount;
    WIPE_CRACK_PIECE *chk;

    WipeCrackSrand(WipeCrackSeedTbl[MBRandMod(4)]);
    piece = work->piece;
    for (i = 0; i < 50; i++, piece++) {
        piece->pos.x = piece->start.x = 15.0f + 610.0f * WipeCrackRand();
        piece->pos.y = piece->start.y = 15.0f + 450.0f * WipeCrackRand();
        piece->pos.z = piece->start.z = 0.0f;
        piece->edgeCount = 0;
        piece->rotStart.x = 30.0f * (3.7252903e-9f * (float)MBRandMod(0x10000000)) - 15.0f;
        piece->rotStart.y = 30.0f * (3.7252903e-9f * (float)MBRandMod(0x10000000)) - 15.0f;
        MBMtxRot(piece->mtx, piece->rotStart.x, piece->rotStart.y, 0.0f);
        mtxTransCat(piece->mtx, piece->pos.x, piece->pos.y, -500.0f);
        piece->unk28C = 1;
        dir.x = piece->pos.x - 320.0f;
        dir.y = piece->pos.y - 240.0f;
        dist = sqrtf(dir.x * dir.x + dir.y * dir.y);
        if (dist != 0.0f) {
            dir.x /= dist;
            dir.y /= dist;
        } else {
            dir.x = 0.0f;
            dir.y = 1.0f;
        }
        piece->end.x = 320.0f + 500.0f * dir.x;
        piece->end.y = 240.0f + 500.0f * dir.y;
        piece->rotEnd.x = 360.0f * (3.7252903e-9f * (float)MBRandMod(0x10000000));
        piece->rotEnd.y = 360.0f * (3.7252903e-9f * (float)MBRandMod(0x10000000));
        piece->delay = dist / 500.0f;
    }
    piece = work->piece;
    for (i = 0; i < 50; i++, piece++) {
        other = &work->piece[50];
        for (j = 0; j < 4; j++, other++) {
            switch (j) {
                case 0:
                    other->pos.y = piece->pos.y;
                    other->pos.x = -piece->pos.x;
                    break;
                case 1:
                    other->pos.x = 640.0f + (640.0f - piece->pos.x);
                    other->pos.y = piece->pos.y;
                    break;
                case 2:
                    other->pos.x = piece->pos.x;
                    other->pos.y = -piece->pos.y;
                    break;
                case 3:
                    other->pos.x = piece->pos.x;
                    other->pos.y = 480.0f + (480.0f - piece->pos.y);
                    break;
            }
            other->pos.z = piece->pos.z;
            other->edgeCount = 0;
        }
        other = work->piece;
        for (j = 0; j < 54; j++, other++) {
            if (j == i) {
                continue;
            }
            PSVECSubtract(&other->pos, &piece->pos, &dir);
            perp1.x = -dir.y;
            perp1.y = dir.x;
            mid1.x = 0.5f * (piece->pos.x + other->pos.x);
            mid1.y = 0.5f * (piece->pos.y + other->pos.y);
            tCount = 0;
            for (chk = work->piece, m = 0; m < 54; m++, chk++) {
                if (m == i || m == j) {
                    continue;
                }
                PSVECSubtract(&chk->pos, &piece->pos, &dir);
                perp2.x = -dir.y;
                perp2.y = dir.x;
                mid2.x = 0.5f * (piece->pos.x + chk->pos.x);
                mid2.y = 0.5f * (piece->pos.y + chk->pos.y);
                if (WipeCrackScale(&mid1, &mid2, &perp1, &perp2, (float *)&t)) {
                    tList[tCount++] = t.x;
                }
            }
            WipeCrackSort(tList, tCount);
            for (m = 0; m < tCount - 1; m++) {
                p0.x = mid1.x + perp1.x * tList[m];
                p0.y = mid1.y + perp1.y * tList[m];
                p1.x = mid1.x + perp1.x * tList[m + 1];
                p1.y = mid1.y + perp1.y * tList[m + 1];
                mid2.x = 0.5f * (p0.x + p1.x);
                mid2.y = 0.5f * (p0.y + p1.y);
                PSVECSubtract(&mid2, &piece->pos, &dir);
                distSq = dir.x * dir.x + dir.y * dir.y;
                for (l = 0; l < 54; l++) {
                    if (l == i || l == j) {
                        continue;
                    }
                    PSVECSubtract(&mid2, &work->piece[l].pos, &dir);
                    dist = dir.x * dir.x + dir.y * dir.y;
                    if (dist <= distSq) {
                        break;
                    }
                }
                if (l >= 54) {
                    piece->edge[piece->edgeCount].a = p0;
                    piece->edge[piece->edgeCount].b = p1;
                    PSVECSubtract(&p1, &p0, &dir);
                    dir.z = 0.0f;
                    PSVECNormalize(&dir, &dir);
                    piece->edge[piece->edgeCount].normal.x = dir.y;
                    piece->edge[piece->edgeCount].normal.y = -dir.x;
                    piece->edge[piece->edgeCount].normal.z = 0.0f;
                    piece->edgeCount++;
                }
            }
        }
    }
}

static void WipeCrackSrand(u32 seed)
{
    WipeCrackRngState = seed;
}

static float WipeCrackRand(void)
{
    u32 value;
    s32 signedValue;

    WipeCrackRngState = WipeCrackRngState * 0x41C64E6D + 0x3039;
    value = (WipeCrackRngState >> 16) % 0x8000;
    signedValue = value;
    return (float)signedValue / 32767.0f;
}

static void WipeCrackSort(float *list, int count)
{
    int i;
    int j;
    float tmp;

    for (i = 0; i < count - 1; i++) {
        for (j = i + 1; j < count; j++) {
            if (list[i] > list[j]) {
                tmp = list[i];
                list[i] = list[j];
                list[j] = tmp;
            }
        }
    }
}

// Intersects two bisector lines; out receives each line's parameter at the crossing.
static BOOL WipeCrackScale(Vec *mid1, Vec *mid2, Vec *dir1, Vec *dir2, float *out)
{
    float det;
    float dx;
    float dy;

    det = (-dir1->x * dir2->y) - (dir2->x * -dir1->y);
    if (fabs(det) < 0.0001f) {
        return FALSE;
    }
    det = 1.0f / det;
    dx = mid1->x - mid2->x;
    dy = mid1->y - mid2->y;
    out[0] = dx * (dir2->y * det) + dy * (-dir2->x * det);
    out[1] = dx * (dir1->y * det) + dy * (-dir1->x * det);
    return TRUE;
}

// The Hu3D draw hook renders each lit shard as a thick wedge cut from the saved screen.
static void WipeCrackDraw(HU3D_MODEL *model, Mtx *mtx, WIPE_SPECIAL_DATA *wipeData)
{
    WIPE_CRACK_PIECE *piece;
    Mtx nrmMtx;
    GXLightObj light;
    Mtx44 projection;
    Vec a;
    Vec b;
    HuVec2f uv[3];
    GXColor color = { 255, 255, 255, 255 };
    int i;
    int j;

    C_MTXOrtho(projection, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 1000.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    GXSetScissor(0, 0, 640, 480);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);

    memset(&light, 0, sizeof(light));
    GXInitLightAttnA(&light, 1.0f, 0.0f, 0.0f);
    GXInitLightDistAttn(&light, 0.0f, 1.0f, GX_DA_OFF);
    GXInitLightPos(&light, PaperLightPos.x, PaperLightPos.y, PaperLightPos.z);
    GXInitLightDir(&light, PaperLightDir.x, PaperLightDir.y, PaperLightDir.z);
    GXInitLightColor(&light, WipeCrackLightColor);
    GXLoadLightObjImm(&light, GX_LIGHT0);

    Hu3DTexLoad(wipeData->screenTexture, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE,
        GX_TEXMAP0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT0, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetChanMatColor(GX_COLOR0A0, WipeCrackMatColor);
    GXSetChanAmbColor(GX_COLOR0A0, WipeCrackAmbColor);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetCullMode(GX_CULL_BACK);

    piece = wipeData->effectWork;
    for (i = 0; i < 50; i++, piece++) {
        GXLoadPosMtxImm(piece->mtx, GX_PNMTX0);
        PSMTXInvXpose(piece->mtx, nrmMtx);
        GXLoadNrmMtxImm(nrmMtx, GX_PNMTX0);
        for (j = 0; j < piece->edgeCount; j++) {
            a.x = piece->edge[j].a.x - piece->start.x;
            a.y = piece->edge[j].a.y - piece->start.y;
            b.x = piece->edge[j].b.x - piece->start.x;
            b.y = piece->edge[j].b.y - piece->start.y;
            uv[0].x = piece->start.x / 640.0f;
            uv[0].y = piece->start.y / 480.0f;
            uv[1].x = piece->edge[j].a.x / 640.0f;
            uv[1].y = piece->edge[j].a.y / 480.0f;
            uv[2].x = piece->edge[j].b.x / 640.0f;
            uv[2].y = piece->edge[j].b.y / 480.0f;
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
            GXPosition3f32(0.0f, 0.0f, 5.0f);
            GXNormal3f32(0.0f, 0.0f, 1.0f);
            GXTexCoord2f32(uv[0].x, uv[0].y);
            GXPosition3f32(a.x, a.y, 5.0f);
            GXNormal3f32(0.0f, 0.0f, 1.0f);
            GXTexCoord2f32(uv[1].x, uv[1].y);
            GXPosition3f32(b.x, b.y, 5.0f);
            GXNormal3f32(0.0f, 0.0f, 1.0f);
            GXTexCoord2f32(uv[2].x, uv[2].y);
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
            GXPosition3f32(0.0f, 0.0f, -5.0f);
            GXNormal3f32(0.0f, 0.0f, -1.0f);
            GXTexCoord2f32(uv[0].x, uv[0].y);
            GXPosition3f32(b.x, b.y, -5.0f);
            GXNormal3f32(0.0f, 0.0f, -1.0f);
            GXTexCoord2f32(uv[2].x, uv[2].y);
            GXPosition3f32(a.x, a.y, -5.0f);
            GXNormal3f32(0.0f, 0.0f, -1.0f);
            GXTexCoord2f32(uv[1].x, uv[1].y);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition3f32(a.x, a.y, -5.0f);
            GXNormal3f32(piece->edge[j].normal.x, piece->edge[j].normal.y, piece->edge[j].normal.z);
            GXTexCoord2f32(uv[1].x, uv[1].y);
            GXPosition3f32(b.x, b.y, -5.0f);
            GXNormal3f32(piece->edge[j].normal.x, piece->edge[j].normal.y, piece->edge[j].normal.z);
            GXTexCoord2f32(uv[2].x, uv[2].y);
            GXPosition3f32(b.x, b.y, 5.0f);
            GXNormal3f32(piece->edge[j].normal.x, piece->edge[j].normal.y, piece->edge[j].normal.z);
            GXTexCoord2f32(uv[2].x, uv[2].y);
            GXPosition3f32(a.x, a.y, 5.0f);
            GXNormal3f32(piece->edge[j].normal.x, piece->edge[j].normal.y, piece->edge[j].normal.z);
            GXTexCoord2f32(uv[1].x, uv[1].y);
        }
    }
}

// The special-wipe callback grows or shrinks the selected board image around screen center.
static void WipeImageUpdate(HU3D_MODEL *model, Mtx *mtx,
    WIPE_SPECIAL_DATA *wipeData)
{
    WIPE_IMAGE_WORK *imageWork;
    WIPE_IMAGE_WORK *finishedImageWork;
    float progress;

    if (wipeData->mode == WIPE_MODE_OUT) {
        imageWork = wipeData->effectWork;
        progress = (float)wipeData->elapsedFrames / (float)wipeData->durationFrames;
        if (!MBPauseFlagCheck()) {
            wipeData->elapsedFrames++;
        }
        imageWork->size = 1000.0f * progress;
        if (wipeData->elapsedFrames > wipeData->durationFrames) {
            if (wipeData->effectWork) {
                finishedImageWork = wipeData->effectWork;
                HuMemDirectFree(finishedImageWork);
                wipeData->effectWork = NULL;
            }
            wipeData->active = FALSE;
            wipeData->drawType = 0;
            wipeData->incomingComplete = 0;
        }
    } else {
        if (!wipeData->effectWork) {
            imageWork = MBMalloc(sizeof(WIPE_IMAGE_WORK));
            wipeData->effectWork = imageWork;
            imageWork->centerX = 288.0f;
            imageWork->centerY = 240.0f;
            imageWork->alpha = 1.0f;
            imageWork->imageNo = wipeData->updateType - 7;
        } else {
            imageWork = wipeData->effectWork;
        }
        progress = (float)wipeData->elapsedFrames / (float)wipeData->durationFrames;
        if (!MBPauseFlagCheck()) {
            wipeData->elapsedFrames++;
        }
        imageWork->size = 1000.0f * (1.0f - progress);
        if (wipeData->elapsedFrames > wipeData->durationFrames) {
            wipeData->active = FALSE;
            wipeData->incomingComplete = 1;
            return;
        }
    }
}

// The Hu3D draw hook renders saved-screen texture across the animated grid cells.
// The Hu3D draw hook uses the board image's alpha as a black mask and fills its outside region.
static void WipeImageDraw(HU3D_MODEL *model, Mtx *mtx,
    WIPE_SPECIAL_DATA *wipeData)
{
    WIPE_IMAGE_WORK *imageWork;
    Mtx44 imageProjection;
    Mtx posMtx;
    Mtx44 projection;
    GXColor color = { 255, 255, 255, 255 };
    float halfSize;
    float left;
    float top;
    float right;
    float bottom;

    imageWork = wipeData->effectWork;
    C_MTXOrtho(projection, 0.0f, 480.0f,
        0.0f, 640.0f, 0.0f, 1000.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, 640.0f,
        480.0f, 0.0f, 1.0f);
    GXSetScissor(0, 0, 640, 480);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0,
        GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0,
        GX_DF_CLAMP, GX_AF_SPOT);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA,
        GX_LO_NOOP);

    C_MTXOrtho(imageProjection, 0.0f, 480.0f,
        0.0f, 576.0f, 0.0f, 1000.0f);
    GXSetProjection(imageProjection, GX_ORTHOGRAPHIC);
    HuSprTexLoad(WipeImageAnim[imageWork->imageNo], 0, GX_TEXMAP0, GX_CLAMP,
        GX_CLAMP, GX_LINEAR);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    PSMTXIdentity(posMtx);
    GXLoadPosMtxImm(posMtx, GX_PNMTX0);

    halfSize = 0.5f * imageWork->size;
    left = imageWork->centerX - halfSize;
    top = imageWork->centerY - halfSize;
    right = imageWork->centerX + halfSize;
    bottom = imageWork->centerY + halfSize;
    color.a = 255.0f * imageWork->alpha;
    GXSetTevColor(GX_TEVREG0, color);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
        GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
        GX_CA_A0);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    if (top > 0.0f) {
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition2f32(0.0f, 0.0f);
        GXPosition2f32(576.0f, 0.0f);
        GXPosition2f32(576.0f, top);
        GXPosition2f32(0.0f, top);
    }
    if (bottom < 480.0f) {
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition2f32(0.0f, bottom);
        GXPosition2f32(576.0f, bottom);
        GXPosition2f32(576.0f, 480.0f);
        GXPosition2f32(0.0f, 480.0f);
    }
    if (left > 0.0f) {
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition2f32(0.0f, top);
        GXPosition2f32(left, top);
        GXPosition2f32(left, bottom);
        GXPosition2f32(0.0f, bottom);
    }
    if (left < 576.0f) {
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition2f32(right, top);
        GXPosition2f32(576.0f, top);
        GXPosition2f32(576.0f, bottom);
        GXPosition2f32(right, bottom);
    }

    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
        GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0,
        GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(left, top);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition2f32(right, top);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition2f32(right, bottom);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition2f32(left, bottom);
    GXTexCoord2f32(0.0f, 1.0f);
}

// Starts an asynchronous special wipe with the requested mode and duration.
static inline void WipeSpecialBegin(int mode, int type, int duration)
{
    WIPE_SPECIAL_DATA *wipeData = &WipeSpecialWork;
    void *effectData;

    if (!_CheckFlag(WIPE_FLAG_TUTORIAL_EXIT) || !MBTutorialExitReqGet()) {
        if (duration < 0) {
            duration = WIPE_DEFAULT_FRAMES;
        }
        wipeData->mode = mode;
        wipeData->updateType = type;
        wipeData->elapsedFrames = 0;
        wipeData->durationFrames = duration;
        wipeData->active = TRUE;
        wipeData->drawType = type;
        if (mode == WIPE_MODE_IN) {
            if (wipeData->effectWork) {
                effectData = wipeData->effectWork;
                HuMemDirectFree(effectData);
            }
            wipeData->effectWork = NULL;
        }
    }
}

void MBWipeSpecialCreate(int mode, int type, int duration)
{
    WipeSpecialBegin(mode, type, duration);
}

// Special fade callers share this setup, which suppresses tutorial-exit wipes and clears IN work.
static inline BOOL WipeSpecialStart(int mode, int type, int duration)
{
    WIPE_SPECIAL_DATA *wipeData = &WipeSpecialWork;
    void *effectData;
    BOOL started;

    if (_CheckFlag(WIPE_FLAG_TUTORIAL_EXIT) && MBTutorialExitReqGet()) {
        started = FALSE;
    } else {
        if (duration < 0) {
            duration = WIPE_DEFAULT_FRAMES;
        }
        wipeData->mode = mode;
        wipeData->updateType = type;
        wipeData->elapsedFrames = 0;
        wipeData->durationFrames = duration;
        wipeData->active = TRUE;
        wipeData->drawType = type;
        if (mode == WIPE_MODE_IN) {
            if (wipeData->effectWork) {
                effectData = wipeData->effectWork;
                HuMemDirectFree(effectData);
            }
            wipeData->effectWork = NULL;
        }
        started = TRUE;
    }
    return started;
}

// Board callers remove the saved screen effect and wait for it to finish.
void MBWipeSpecialFadeOutCreate(int type, int duration)
{
    if (WipeSpecialStart(WIPE_MODE_OUT, type, duration)) {
        MBWipeSpecialWait();
    }
}

// Board callers capture the screen for an effect and wait for the capture.
void MBWipeSpecialFadeInCreate(int type, int duration)
{
    if (WipeSpecialStart(WIPE_MODE_IN, type, duration)) {
        MBWipeSpecialWait();
    }
}

// Board event callers test whether special or standard wipe work is still active.
BOOL MBWipeSpecialCheck(void)
{
    WIPE_SPECIAL_DATA *wipeData = &WipeSpecialWork;

    return wipeData->active | WipeCheckEnd();
}

// Board callers yield one scheduler pass at a time until both wipe systems are idle.
void MBWipeSpecialWait(void)
{
    while (MBWipeSpecialCheck()) {
        HuPrcVSleep();
    }
}

// Board flows test for a completed incoming special phase or a standard wipe outside dummy mode.
BOOL MBWipeSpecialStatGet(void)
{
    return WipeSpecialWork.incomingComplete | (u8)WipeStatGet();
}

// Once an incoming special phase has finished
// fades a standard wipe back in.
void MBWipeFadeInMain(int duration)
{
    if (WipeSpecialWork.incomingComplete) {
        switch (WipeSpecialWork.updateType) {
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
                if (WipeSpecialStart(WIPE_MODE_OUT, WipeSpecialWork.updateType, duration)) {
                    MBWipeSpecialWait();
                }
                break;
        }
    } else if ((u8)WipeStatGet()) {
        if (WipeStart(WIPE_MODE_IN, WIPE_TYPE_PREV, duration)) {
            MBWipeWait();
        }
    }
}
