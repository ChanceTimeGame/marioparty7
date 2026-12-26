/* Board scroll (free camera) and map view screens. */
#include "dolphin.h"
#include "dolphin/math.h"
#include "string.h"
#include "game/esprite.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/process.h"
#include "game/sprite.h"
#include "humath.h"

/* Board engine functions defined in other units (no MP7 board headers yet). */
extern s32 MBPlayerNum;
extern s32 MBPlayerTurnNum;
BOOL MBPauseDisableGet(void);
void MBPauseDisableSet(BOOL value);
void MBStatusDispBackup(void);
void MBStatusDispRestoreForce(void);
void MBStatusDispForceSetAll(BOOL value);
ANIMDATA *MBStatusAnimGet(int player, int no);
void MBMusParamSet(s16 stream, s16 volume, s32 time);
s32 MBCameraPush(void);
void MBCameraIdPop(s16 id, s16 pos);
void MBCameraPosViewSet(Vec *pos, Vec *rot, Vec *offset, float zoom, float fov, s16 time);
void MBCameraMotionWait(void);
void MBCameraFocusPosSet(Vec *pos);
void MBCameraRotGet(Vec *rot);
void MBCameraLookAtGet(Mtx mtx);
void MBCameraNearFarGet(float *near, float *far);
void MBCameraNearFarSet(float near, float far);
int MBAudFXPlay(int seId);
BOOL MBWipeSpecialStatGet(void);
void MBWipeDissolveFadeOut(void);
void MBWipeDissolveFadeInTime(s16 time);
void MBWipeFadeInMain(s16 time);
s32 MBWinCreateHelp(s32 messNo);
void MBWinPosSet(s16 win, int x, int y);
void MBWinKill(s16 win);
u16 MBPadBtnDown(int player);
u16 MBPadBtn(int player);
s8 MBPadStkX(int player);
s8 MBPadStkY(int player);
void MBPlayerPosGet(int player, Vec *pos);
BOOL MBPlayerDispGet(int player);
void MBPlayerDispSet(int player, BOOL value);
int MBPlayerGrpPlayerGet(int grp);
s32 MBPlayerGrpFindPlayer(int grp, s16 index);
s16 MBPlayerGrpStarGet(int grp);
s16 MBPlayerGrpCoinGet(int grp);
void MBMasuPosGet(s16 masuId, Vec *pos);
s32 MBMasuTypeGet(s16 masuId);
s32 MBMasuTypeTblGet(s16 type, s16 *out);
s16 MBMasuTypeFindPathEnd(s16 masuId, int type, BOOL a, BOOL b);
u16 MBMasuMoveFlagGet(s16 masuId);
u32 MBMasuFlagGet(s16 masuId);
s32 MBMasuNumGet(void);
s16 MBMasuLinkNumGet(s16 masuId);
s16 MBMasuLinkGet(s16 masuId, int index);
BOOL MBMasuDispGet(void);
u16 MBMasuDispMoveGet(void);
u32 MBMasuDispFlagGet(void);
void MBMasuModelDispSet(BOOL value);
u16 MBBranchMoveFlagGet(void);
u32 MBBranchFlagGet(void);
s16 MBCapsuleImageTypeGet(s16 masuId);
void MBBonusBlockDispSet(BOOL value);
void MBEffFadeCreate(s16 type, s16 alpha);
void MBEffFadeOutSet(s16 type);
int MBBoardDataNumGet(int dataNum);
float MBSinDeg(float deg);
void *MBMalloc(s32 size);

typedef void (*MBSCROLLHOOK)(BOOL enterF);
typedef s16 (*MBSCROLLBEGINHOOK)(int playerNo);
typedef void (*MBMAPVIEWHOOK)(int mode);

typedef struct MapViewSpr_s {
    /* 0x00 */ int used;
    /* 0x04 */ int dispF;
    /* 0x08 */ s16 sprId[2]; /* main sprite, optional overlay (-1 if none) */
    /* 0x0C */ u32 layer; /* display mask: 1 = shown in mode 2, 4 = shown in mode 1 */
    /* 0x10 */ int playerNo; /* group index for player markers, -1 otherwise */
    /* 0x14 */ int masuId;
    /* 0x18 */ GXColor color;
    /* 0x1C */ HuVecF pos2D; /* projected screen position */
} MAPVIEWSPR;

// MATCH HACK
// that use them.
extern const float lbl_802F61CC;
extern const float lbl_802F61DC;
extern const float lbl_802F61E0;
extern const float lbl_802F61E4;

static void ScrollCreate(u32 dataNum);
static void ScrollKill(void);
static BOOL ScrollMain(int playerNo);
static BOOL ScrollExec(int playerNo, s16 starMasuId);
static void RotateScrollView(HuVecF *rot, HuVecF *pos, HuVecF *posOut);
static BOOL CheckScrollCol(HuVecF *target, HuVecF *dir, HuVecF *endPos);
static void InitScrollCol(void);
static void ResolveScrollCol(HuVecF *dir, HuVecF *startPos, HuVecF *closestFacePointOut,
                             HuVecF *endPos);
static s16 DefaultScrollBeginHook(int playerNo);
static void MapViewCreate(void);
static void MapViewKill(void);
static BOOL MapViewExec(int playerNo);
static MAPVIEWSPR *MapSprCreate(int type, s16 masuId, int layer);
static void MapDispModeSet(int mode);
static void MapStatusCreate(void);
static void MapStatusKill(void);
static void MapViewPathDraw(Mtx mtx);
static void MapViewDraw(HU3D_MODEL *modelP, Mtx *mtx);
void MBScrollCapsuleFullExec(int mode);
void MBMapViewSprKill(void);

static HuVecF ScrollPos;
static HuVecF MapViewPos;
static HuVecF MapViewRot;
static ANIMDATA *MapViewAnim[3];
static MAPVIEWSPR MapViewSpr[32];
static BOOL MapViewPlayerDisp[8];

static GXColor MapViewColor = { 255, 255, 255, 255 };

static const int MapViewFileTbl[3] = { 0x70005, 0x70008, 0x7000A };

static const GXColor MapArrowColorTbl[4] = {
    { 255, 0, 0, 255 },
    { 16, 64, 255, 255 },
    { 0, 255, 0, 255 },
    { 255, 255, 0, 255 },
};

static float MapViewZoom;
s32 lbl_802F3AFC;
static HU3D_MODELID ScrollColModel;
static MBSCROLLBEGINHOOK ScrollBeginHook;
static int ScrollColTriNum;
static HSF_FACE *ScrollColTriData;
static MBSCROLLHOOK ScrollHook;
static int MapDispMode;
static HU3D_MODELID MapViewModel;
static MBSCROLLHOOK ScrollCapsuleHook;
static MBMAPVIEWHOOK MapViewHook;
static int MapSprNum;
static int MapStarTime;
static int MapPathTime;
static float MapPathScroll;
static float CameraNearOld;
static float CameraFarOld;
static s16 MapStatusGrpId[4];

void MBScrollInit(int dataNum)
{
    ScrollCreate(dataNum);
    MapViewCreate();
}

void MBScrollClose(void)
{
    ScrollKill();
    MapViewKill();
}

/* Board event: alternates the free camera and the map view until the player backs out. */
void MBScrollExec(int playerNo, BOOL mapF)
{
    int cameraId;
    BOOL result;
    BOOL pauseDisableF;

    pauseDisableF = MBPauseDisableGet();
    MBPauseDisableSet(TRUE);
    MBStatusDispBackup();
    MBMusParamSet(0, 96, 500);
    cameraId = MBCameraPush();
    lbl_802F3AFC = 0;
    while (TRUE) {
        if (mapF == FALSE) {
            result = ScrollMain(playerNo);
            if (result == FALSE) {
                break;
            }
            mapF = TRUE;
        } else {
            result = MapViewExec(playerNo);
            if (result == FALSE) {
                break;
            }
            mapF = FALSE;
        }
        MBAudFXPlay(0x25);
    }
    MBAudFXPlay(0x28);
    MBMusParamSet(0, 127, 100);
    MBCameraIdPop(cameraId, -1);
    MBStatusDispRestoreForce();
    MBWipeDissolveFadeInTime(1);
    MBPauseDisableSet(pauseDisableF);
}

static void ScrollCreate(u32 dataNum)
{
    if (dataNum == 0) {
        ScrollColModel = -1;
        ScrollColTriNum = 0;
        ScrollColTriData = NULL;
    } else {
        ScrollColModel = Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        InitScrollCol();
        Hu3DModelAttrSet(ScrollColModel, 1);
    }
    ScrollBeginHook = DefaultScrollBeginHook;
    ScrollHook = NULL;
}

static void ScrollKill(void)
{
    HSF_FACE *triData;

    if (ScrollColModel >= 0) {
        Hu3DModelKill(ScrollColModel);
        ScrollColModel = -1;
    }
    if (ScrollColTriData) {
        triData = ScrollColTriData;
        HuMemDirectFree(triData);
        ScrollColTriData = NULL;
    }
}

static BOOL ScrollMain(int playerNo)
{
    BOOL result;
    s16 winNo;
    s16 starMasuId;

    if (MBWipeSpecialStatGet() == FALSE) {
        MBWipeDissolveFadeOut();
        MBStatusDispForceSetAll(FALSE);
    }
    if (ScrollHook) {
        ScrollHook(TRUE);
    }
    if (ScrollBeginHook) {
        starMasuId = ScrollBeginHook(playerNo);
    } else {
        starMasuId = 0;
    }
    if (starMasuId > 0) {
        winNo = MBWinCreateHelp(0xB0009);
    } else {
        winNo = MBWinCreateHelp(0xB0003);
    }
    result = ScrollExec(playerNo, starMasuId);
    MBWipeDissolveFadeOut();
    MBWinKill(winNo);
    if (ScrollHook) {
        ScrollHook(FALSE);
    }
    return result;
}

/* Free-camera loop: stick pans (A speeds up), X pulls toward the star, B exits, Y opens the map. */
static BOOL ScrollExec(int playerNo, s16 starMasuId)
{
    s32 grpTmp;
    int mode;
    int grp;
    BOOL result;
    u16 btn;
    float stkX;
    float stkY;
    float speed;
    float maxSpeed;
    HuVecF cameraPos;
    HuVecF starPos;
    HuVecF savedPos;
    HuVecF scrollDir;
    HuVecF rot;
    HuVecF dir;

    result = FALSE;
    grpTmp = GwPlayer[playerNo].grp; // MATCH HACK
    grp = grpTmp;
    mode = 0;
    rot.x = -45.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    MBPlayerPosGet(playerNo, &ScrollPos);
    RotateScrollView(&rot, &ScrollPos, &ScrollPos);
    dir.x = sin(M_PI * rot.y / 180.0) * cos(M_PI * rot.x / 180.0);
    dir.y = -sin(M_PI * rot.x / 180.0);
    dir.z = cos(M_PI * rot.y / 180.0) * cos(M_PI * rot.x / 180.0);
    PSVECScale(&dir, &dir, 100.0f);
    cameraPos.x = cameraPos.y = cameraPos.z = 0.0f;
    if (!CheckScrollCol(&ScrollPos, &dir, &cameraPos)) {
        ResolveScrollCol(&dir, &ScrollPos, &ScrollPos, &cameraPos);
    }
    if (starMasuId > 0) {
        MBMasuPosGet(starMasuId, &starPos);
        RotateScrollView(&rot, &starPos, &starPos);
    }
    MBCameraPosViewSet(&cameraPos, &rot, NULL, 2000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeInTime(12);
    while (TRUE) {
        btn = MBPadBtnDown(playerNo);
        if (btn & PAD_BUTTON_B) {
            break;
        }
        if (btn & PAD_BUTTON_Y) {
            result = TRUE;
            break;
        }
        switch (mode) {
            case 0:
                maxSpeed = 30.000002f;
                if (MBPadBtn(playerNo) & PAD_BUTTON_A) {
                    maxSpeed *= 2.0f;
                }
                stkX = MBPadStkX(playerNo);
                stkY = -(float)MBPadStkY(playerNo);
                speed = sqrtf((stkX * stkX) + (stkY * stkY));
                if (speed > 0.0f) {
                    stkX /= speed;
                    stkY /= speed;
                    ScrollPos.x += stkX * maxSpeed;
                    ScrollPos.z += stkY * maxSpeed;
                }
                if ((btn & PAD_BUTTON_X) && starMasuId > 0) {
                    mode = 1;
                    savedPos = ScrollPos;
                }
                break;
            case 1:
                if (MBPadBtn(playerNo) & PAD_BUTTON_X) {
                    PSVECSubtract(&starPos, &ScrollPos, &scrollDir);
                    if (PSVECMag(&scrollDir) < 50.0f) {
                        cameraPos = starPos;
                    } else {
                        PSVECNormalize(&scrollDir, &scrollDir);
                        ScrollPos.x += 50.0f * scrollDir.x;
                        ScrollPos.z += 50.0f * scrollDir.z;
                    }
                } else {
                    PSVECSubtract(&savedPos, &ScrollPos, &scrollDir);
                    if (PSVECMag(&scrollDir) < 4.0f * 50.0f) {
                        ScrollPos = savedPos;
                        mode = 0;
                    } else {
                        PSVECNormalize(&scrollDir, &scrollDir);
                        ScrollPos.x += 4.0f * (50.0f * scrollDir.x);
                        ScrollPos.z += 4.0f * (50.0f * scrollDir.z);
                    }
                }
                break;
        }
        if (!CheckScrollCol(&ScrollPos, &dir, &cameraPos)) {
            ResolveScrollCol(&dir, &ScrollPos, &ScrollPos, &cameraPos);
        }
        MBCameraFocusPosSet(&cameraPos);
        HuPrcVSleep();
    }
    return result;
}

/* Projects a world point onto the ground plane along the view direction. */
static void RotateScrollView(HuVecF *rot, HuVecF *pos, HuVecF *posOut)
{
    posOut->x = pos->x
        + (sin(M_PI * rot->y / 180.0)
           * (pos->y / (sin(M_PI * rot->x / 180.0) / cos(M_PI * rot->x / 180.0))));
    posOut->z = pos->z
        + (cos(M_PI * rot->y / 180.0)
           * (pos->y / (sin(M_PI * rot->x / 180.0) / cos(M_PI * rot->x / 180.0))));
    posOut->y = 0.0f;
}

/* Finds the nearest forward intersection of a view ray with the scroll collision mesh. */
static BOOL CheckScrollCol(HuVecF *target, HuVecF *dir, HuVecF *endPos)
{
    float nearestRayT;
    float rayT;
    float planeDot;
    HuVecF cross;
    HuVecF *vtxP[4];
    HuVecF edge;
    HuVecF up;
    HuVecF out;
    HSF_FACE *faceP;
    HSF_BUFFER *normBufP;
    HSF_BUFFER *vtxBufP;
    HSF_OBJECT *objP;
    HSF_BUFFER *faceBufP;
    int i;
    HU3D_MODEL *modelP;

    nearestRayT = -1.0f;
    if (ScrollColModel < 0) {
        return FALSE;
    }
    modelP = &Hu3DData[ScrollColModel];
    objP = modelP->hsf->root;
    if (objP->type != 2) {
        return FALSE;
    }
    faceBufP = objP->mesh.face;
    vtxBufP = objP->mesh.vertex;
    normBufP = objP->mesh.normal;
    for (faceP = faceBufP->data, i = 0; i < faceBufP->count; i++, faceP++) {
        if (faceP->type == 2) {
            vtxP[0] = vtxBufP->positions + faceP->index[0].vertex;
            planeDot = (faceP->nbt[0] * vtxP[0]->x) + (faceP->nbt[1] * vtxP[0]->y)
                + (faceP->nbt[2] * vtxP[0]->z);
            rayT = ((planeDot - (faceP->nbt[0] * target->x)) - (faceP->nbt[1] * target->y)
                    - (faceP->nbt[2] * target->z))
                / ((faceP->nbt[0] * dir->x) + (faceP->nbt[1] * dir->y)
                   + (faceP->nbt[2] * dir->z));
            if (rayT < 0.0f) {
                continue;
            }
            if (nearestRayT >= 0.0f && rayT >= nearestRayT) {
                continue;
            }
            out.x = target->x + (rayT * dir->x);
            out.y = target->y + (rayT * dir->y);
            out.z = target->z + (rayT * dir->z);
            if (faceP->type == 2) {
                vtxP[1] = vtxBufP->positions + faceP->index[1].vertex;
                vtxP[2] = vtxBufP->positions + faceP->index[2].vertex;
                PSVECSubtract(vtxP[1], vtxP[0], &edge);
                PSVECSubtract(&out, vtxP[1], &up);
                PSVECCrossProduct(&edge, &up, &cross);
                if (PSVECDotProduct(&cross, &faceP->normal) < 0.0f) {
                    continue;
                }
                PSVECSubtract(vtxP[2], vtxP[1], &edge);
                PSVECSubtract(&out, vtxP[2], &up);
                PSVECCrossProduct(&edge, &up, &cross);
                if (PSVECDotProduct(&cross, &faceP->normal) < 0.0f) {
                    continue;
                }
                PSVECSubtract(vtxP[0], vtxP[2], &edge);
                PSVECSubtract(&out, vtxP[0], &up);
                PSVECCrossProduct(&edge, &up, &cross);
                if (PSVECDotProduct(&cross, &faceP->normal) < 0.0f) {
                    continue;
                }
            }
            nearestRayT = rayT;
        }
    }
    if (nearestRayT >= 0.0f) {
        endPos->x = target->x + (nearestRayT * dir->x);
        endPos->y = target->y + (nearestRayT * dir->y);
        endPos->z = target->z + (nearestRayT * dir->z);
        return TRUE;
    }
    return FALSE;
}

/* Copies the collision faces that have an unshared edge. */
static void InitScrollCol(void)
{
    HSF_FACE *faceP;
    HSF_FACE *faceP2;
    HSF_BUFFER *faceBufP;
    HSF_BUFFER *vtxBufP;
    HSF_OBJECT *objP;
    int i;
    int j;
    int k;
    int l;
    int nextVtx;
    int prev;
    BOOL linkF;
    HU3D_MODEL *modelP;

    if (ScrollColModel < 0) {
        return;
    }
    modelP = &Hu3DData[ScrollColModel];
    objP = modelP->hsf->root;
    if (objP->type != 2) {
        return;
    }
    faceBufP = objP->mesh.face;
    vtxBufP = objP->mesh.vertex;
    ScrollColTriNum = 0;
    ScrollColTriData = MBMalloc(faceBufP->count * sizeof(HSF_FACE));
    for (faceP = faceBufP->data, i = 0; i < faceBufP->count; i++, faceP++) {
        for (j = 0; j < 3; j++) {
            linkF = FALSE;
            nextVtx = (j + 1) % 3;
            for (faceP2 = faceBufP->data, k = 0; k < faceBufP->count; k++, faceP2++) {
                if (faceP != faceP2) {
                    for (l = 0; l < 3; l++) {
                        prev = l - 1;
                        if (prev < 0) {
                            prev = 2;
                        }
                        if (faceP->index[j].vertex == faceP2->index[l].vertex
                            && faceP->index[nextVtx].vertex == faceP2->index[prev].vertex) {
                            linkF++;
                            goto linked;
                        }
                    }
                }
            }
        linked:
            if (!linkF) {
                ScrollColTriData[ScrollColTriNum++] = *faceP;
                break;
            }
        }
    }
}

/* Finds the nearest exposed face and, when one exists, writes its nearest point and the ray
 * intersection to the supplied outputs. */
static void ResolveScrollCol(HuVecF *dir, HuVecF *startPos, HuVecF *closestFacePointOut,
                             HuVecF *endPos)
{
    HSF_FACE *faceP;
    int i;
    HSF_BUFFER *vtxBufP;
    HSF_FACE *outFaceP;
    HSF_OBJECT *objP;
    int no;
    HU3D_MODEL *modelP;
    float scale;
    float mag;
    float xzMag;
    float minMag;
    float scaleY;
    HuVecF inVtx[3];
    HuVecF edge;
    HuVecF edge2;
    HuVecF outPos2;

    outFaceP = 0;
    if (ScrollColModel < 0) {
        return;
    }
    modelP = &Hu3DData[ScrollColModel];
    objP = modelP->hsf->root;
    if (objP->type != 2) {
        return;
    }
    vtxBufP = objP->mesh.vertex;
    for (faceP = ScrollColTriData, no = 0; no < ScrollColTriNum; no++, faceP++) {
        if (PSVECDotProduct(dir, &faceP->normal) < 0.0f) {
            continue;
        }
        for (i = 0; i < 3; i++) {
            xzMag = sqrtf((dir->x * dir->x) + (dir->z * dir->z));
            scaleY = (vtxBufP->positions + faceP->index[i].vertex)->y / (dir->y / xzMag);
            inVtx[i].x = (vtxBufP->positions + faceP->index[i].vertex)->x
                - (scaleY * (dir->x / xzMag));
            inVtx[i].z = (vtxBufP->positions + faceP->index[i].vertex)->z
                - (scaleY * (dir->z / xzMag));
            inVtx[i].y = 0.0f;
        }
        for (i = 0; i < 3; i++) {
            int nextVtx = (i + 1) % 3;

            PSVECSubtract(&inVtx[nextVtx], &inVtx[i], &edge);
            scale = ((startPos->x * edge.x) - (edge.x * inVtx[i].x) + (startPos->y * edge.y)
                     - (edge.y * inVtx[i].y) + (startPos->z * edge.z) - (edge.z * inVtx[i].z))
                / PSVECSquareMag(&edge);
            if (scale >= 0.0f && scale < 1.0f) {
                edge2.x = inVtx[i].x + (scale * edge.x);
                edge2.y = inVtx[i].y + (scale * edge.y);
                edge2.z = inVtx[i].z + (scale * edge.z);
                PSVECSubtract(&edge2, startPos, &edge);
                mag = PSVECMag(&edge);
                if (outFaceP == 0 || mag < minMag) {
                    outFaceP = faceP;
                    minMag = mag;
                    outPos2 = edge2;
                }
            }
        }
        for (i = 0; i < 3; i++) {
            PSVECSubtract(&inVtx[i], startPos, &edge);
            mag = PSVECMag(&edge);
            if (outFaceP == 0 || mag < minMag) {
                outFaceP = faceP;
                minMag = mag;
                outPos2 = inVtx[i];
            }
        }
    }
    if (outFaceP != 0) {
        HuVecF *vtxP;
        float dot;

        faceP = outFaceP;
        vtxP = vtxBufP->positions + faceP->index[0].vertex;
        dot = (faceP->nbt[0] * vtxP->x) + (faceP->nbt[1] * vtxP->y) + (faceP->nbt[2] * vtxP->z);
        scale = ((dot - (faceP->nbt[0] * outPos2.x)) - (faceP->nbt[1] * outPos2.y)
                 - (faceP->nbt[2] * outPos2.z))
            / ((faceP->nbt[0] * dir->x) + (faceP->nbt[1] * dir->y) + (faceP->nbt[2] * dir->z));
        if (closestFacePointOut != 0) {
            *closestFacePointOut = outPos2;
        }
        if (endPos != 0) {
            endPos->x = outPos2.x + (scale * dir->x);
            endPos->y = outPos2.y + (scale * dir->y);
            endPos->z = outPos2.z + (scale * dir->z);
        }
    }
}

/* Default begin hook: the next star space ahead of the player's space. */
static s16 DefaultScrollBeginHook(int playerNo)
{
    return MBMasuTypeFindPathEnd(GwPlayer[playerNo].masuId, 7, TRUE, TRUE);
}

/* Pans the board camera from startPos to endPos over time frames. */
void MBStarScrollExec(HuVecF *startPos, HuVecF *endPos, s16 time)
{
    HuVecF rot;
    HuVecF dir;
    HuVecF startCameraPos;
    HuVecF endCameraPos;
    HuVecF pos;
    HuVecF cameraPos;
    float weight;
    int i;

    MBCameraRotGet(&rot);
    startCameraPos.x = startPos->x
        + (sin(M_PI * rot.y / 180.0)
           * (startPos->y / (sin(M_PI * rot.x / 180.0) / cos(M_PI * rot.x / 180.0))));
    startCameraPos.z = startPos->z
        + (cos(M_PI * rot.y / 180.0)
           * (startPos->y / (sin(M_PI * rot.x / 180.0) / cos(M_PI * rot.x / 180.0))));
    startCameraPos.y = 0.0f;
    endCameraPos.x = endPos->x
        + (sin(M_PI * rot.y / 180.0)
           * (endPos->y / (sin(M_PI * rot.x / 180.0) / cos(M_PI * rot.x / 180.0))));
    endCameraPos.z = endPos->z
        + (cos(M_PI * rot.y / 180.0)
           * (endPos->y / (sin(M_PI * rot.x / 180.0) / cos(M_PI * rot.x / 180.0))));
    endCameraPos.y = 0.0f;
    dir.x = sin(M_PI * rot.y / 180.0) * cos(M_PI * rot.x / 180.0);
    dir.y = -sin(M_PI * rot.x / 180.0);
    dir.z = cos(M_PI * rot.y / 180.0) * cos(M_PI * rot.x / 180.0);
    PSVECScale(&dir, &dir, 100.0f);
    if (!CheckScrollCol(&startCameraPos, &dir, &cameraPos)) {
        ResolveScrollCol(&dir, &startCameraPos, NULL, &cameraPos);
    }
    MBCameraPosViewSet(&cameraPos, &rot, NULL, 2000.0f, -1.0f, 24);
    MBCameraMotionWait();
    if (time < 0) {
        time = 120;
    }
    for (i = 0; i <= time; i++) {
        weight = (float)i / (float)time;
        pos.x = startCameraPos.x + (weight * (endCameraPos.x - startCameraPos.x));
        pos.y = startCameraPos.y;
        pos.z = startCameraPos.z + (weight * (endCameraPos.z - startCameraPos.z));
        if (!CheckScrollCol(&pos, &dir, &cameraPos)) {
            ResolveScrollCol(&dir, &pos, NULL, &cameraPos);
        }
        MBCameraFocusPosSet(&cameraPos);
        HuPrcVSleep();
    }
}

static void MapViewCreate(void)
{
    int i;

    MapViewZoom = 20000.0f;
    MapViewPos.x = MapViewPos.y = MapViewPos.z = 0.0f;
    MapViewRot.x = -78.0f;
    MapViewRot.y = 0.0f;
    MapViewRot.z = 0.0f;
    ScrollCapsuleHook = NULL;
    MapViewHook = NULL;
    for (i = 0; i < 3; i++) {
        MapViewAnim[i] = HuSprAnimRead(HuDataSelHeapReadNum(MapViewFileTbl[i], 0x10000000, 2));
        HuSprAnimLock(MapViewAnim[i]);
    }
    HuDataDirClose(0x70000);
}

static inline void MapViewNearFarSet(void)
{
    MBCameraNearFarGet(&CameraNearOld, &CameraFarOld);
    MBCameraNearFarSet(100.0f, lbl_802F61CC);
}

const float lbl_802F61CC = 35000.0f;

static void MapViewKill(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (MapViewAnim[i]) {
            HuSprAnimKill(MapViewAnim[i]);
            MapViewAnim[i] = NULL;
        }
    }
}

/* Map view loop: A cycles the marker display mode, B exits, X returns to the free camera. */
static BOOL MapViewExec(int playerNo)
{
    BOOL result;
    s16 winNo;
    u16 btn;

    if (MBWipeSpecialStatGet() == FALSE) {
        MBWipeDissolveFadeOut();
        MBStatusDispForceSetAll(FALSE);
    }
    MapStatusCreate();
    MBScrollCapsuleFullExec(1);
    MapDispMode = 1;
    winNo = MBWinCreateHelp(0xB0004);
    MBWinPosSet(winNo, 120, 408);
    MBWipeFadeInMain(12);
    while (TRUE) {
        btn = MBPadBtnDown(playerNo);
        if (btn & PAD_BUTTON_A) {
            MapDispMode = (MapDispMode + 1) % 3;
            MapDispModeSet(MapDispMode);
            if (MapViewHook) {
                MapViewHook(MapDispMode);
            }
        }
        if (btn & PAD_BUTTON_B) {
            result = FALSE;
            break;
        } else if (btn & PAD_BUTTON_X) {
            result = TRUE;
            break;
        }
        HuPrcVSleep();
    }
    MBWipeDissolveFadeOut();
    MapStatusKill();
    MBMapViewSprKill();
    MBWinKill(winNo);
    return result;
}

static inline s16 MapSprEntry(u32 dataNum, s16 prio)
{
    s16 sprId;

    sprId = espEntry(MBBoardDataNumGet(dataNum), prio, 0);
    espDrawNoSet(sprId, 64);
    return sprId;
}

/* Adds a map marker in the first free slot; returns NULL when all 32 are used. */
static MAPVIEWSPR *MapSprCreate(int type, s16 masuId, int layer)
{
    MAPVIEWSPR *work;
    HuVecF masuPos;
    int i;

    work = MapViewSpr;
    for (i = 0; i < 32; i++, work++) {
        if (work->used == FALSE) {
            break;
        }
    }
    if (i >= 32) {
        return NULL;
    }
    work->used = TRUE;
    work->dispF = TRUE;
    work->layer = layer;
    work->masuId = masuId;
    work->sprId[1] = -1;
    work->playerNo = -1;
    if (type >= 0 && type <= 3) {
        work->color = MapArrowColorTbl[type];
        work->sprId[0] = MapSprEntry(0x800D2, 2300);
        espAttrSet(work->sprId[0], 0x80);
        espColorSet(work->sprId[0], work->color.r, work->color.g, work->color.b);
        espTPLvlSet(work->sprId[0], 0.8f);
    } else {
        work->color.r = work->color.g = work->color.b = 0;
        work->color.a = 255;
        switch (type) {
            case -1:
                work->sprId[0] = MapSprEntry(0x800C7, 2500);
                work->sprId[1] = MapSprEntry(0x800C7, 2600);
                espScaleSet(work->sprId[0], 0.5f, 0.5f);
                espScaleSet(work->sprId[1], 0.5f, 0.5f);
                espTPLvlSet(work->sprId[1], 0.5f);
                break;
            case -2:
                work->sprId[0] = MapSprEntry(0x800C8, 2500);
                work->sprId[1] = MapSprEntry(0x800C8, 2600);
                espScaleSet(work->sprId[0], 0.5f, 0.5f);
                espScaleSet(work->sprId[1], 0.5f, 0.5f);
                espTPLvlSet(work->sprId[1], 0.5f);
                break;
            case 4:
                work->sprId[0] = MapSprEntry(0x800D0, 2700);
                espScaleSet(work->sprId[0], 0.5f, 0.5f);
                break;
            case 5:
                work->sprId[0] = MapSprEntry(0x800D1, 2700);
                espScaleSet(work->sprId[0], 0.5f, 0.5f);
                break;
            case 6:
                work->sprId[0] = MapSprEntry(0x800CF, 2700);
                espScaleSet(work->sprId[0], 0.5f, 0.5f);
                break;
            case 7:
                work->sprId[0] = MapSprEntry(0x800D3, 2700);
                espScaleSet(work->sprId[0], 0.5f, 0.5f);
                break;
        }
    }
    MBMasuPosGet(work->masuId, &masuPos);
    Hu3D3Dto2D(&masuPos, 1, &work->pos2D);
    MapSprNum++;
    return work;
}


static s16 MasuPatTbl[16] = { -1, 0, 1, 2, 3, 7, 4, -1, 8, -1, -1, 6, 9, 0, 0, 0 };

/* Applies the display mode to the markers and aims each player arrow from its corner. */
static void MapDispModeSet(int mode)
{
    MAPVIEWSPR *work;
    HuVecF dir;
    HuVecF arrowPos;
    float mag;
    float scale;
    float rot;
    int i;
    static const float posTbl[4][2] = { { 104.0f, 64.0f },
                                        { 472.0f, 64.0f },
                                        { 104.0f, 386.0f },
                                        { 472.0f, 386.0f } };

    work = MapViewSpr;
    for (i = 0; i < MapSprNum; i++, work++) {
        if (work->layer != 0) {
            work->dispF = FALSE;
            if (work->sprId[0] >= 0) {
                espDispOff(work->sprId[0]);
            }
            if (work->sprId[1] >= 0) {
                espDispOff(work->sprId[1]);
            }
        }
    }
    switch (MapDispMode) {
        case 2:
            work = MapViewSpr;
            for (i = 0; i < MapSprNum; i++, work++) {
                if (work->layer & 1) {
                    work->dispF = TRUE;
                    if (work->sprId[0] >= 0) {
                        espDispOn(work->sprId[0]);
                    }
                    if (work->sprId[1] >= 0) {
                        espDispOn(work->sprId[1]);
                    }
                }
            }
            break;
        case 1:
            work = MapViewSpr;
            for (i = 0; i < MapSprNum; i++, work++) {
                if (work->layer & 4) {
                    work->dispF = TRUE;
                    if (work->sprId[0] >= 0) {
                        espDispOn(work->sprId[0]);
                    }
                    if (work->sprId[1] >= 0) {
                        espDispOn(work->sprId[1]);
                    }
                }
            }
            break;
    }
    work = MapViewSpr;
    for (i = 0; i < MapSprNum; i++, work++) {
        espPosSet(work->sprId[0], work->pos2D.x, work->pos2D.y);
        if (work->sprId[1] >= 0) {
            espPosSet(work->sprId[1], work->pos2D.x, work->pos2D.y);
        }
        if (work->playerNo >= 0) {
            dir.x = posTbl[work->playerNo][0] - work->pos2D.x;
            dir.y = posTbl[work->playerNo][1] - work->pos2D.y;
            dir.z = 0.0f;
            mag = PSVECMag(&dir);
            arrowPos.x = work->pos2D.x + (0.5f * dir.x);
            arrowPos.y = work->pos2D.y + (0.5f * dir.y);
            espPosSet(work->sprId[0], arrowPos.x, arrowPos.y);
            rot = (atan2(dir.x, -dir.y) / M_PI) * 180.0;
            espZRotSet(work->sprId[0], rot);
            scale = mag / 64.0f;
            espScaleSet(work->sprId[0], 1.0f, scale);
        }
    }
}

static inline int MapGrpLeaderGet(int grp)
{
    return MBPlayerGrpFindPlayer(grp, 0);
}

static inline int MapGrpOwnerGet(int grp)
{
    return GwPlayer[MapGrpLeaderGet(grp)].ownerNo;
}

static inline void MapSprScaleSet(void)
{
    MAPVIEWSPR *work;
    float weight;
    float scale;
    int j;

    weight = (float)MapStarTime++ / lbl_802F61DC;
    if (MapStarTime > 24U) {
        MapStarTime = 0;
    }
    scale = 0.5f + (lbl_802F61E0 * MBSinDeg(lbl_802F61E4 * weight));
    work = MapViewSpr;
    for (j = 0; j < MapSprNum; j++, work++) {
        if (work->sprId[1] >= 0) {
            espScaleSet(work->sprId[1], scale, scale);
        }
    }
}

const float lbl_802F61DC = 24.0f;
const float lbl_802F61E0 = 0.2f;
const float lbl_802F61E4 = 90.0f;

static const int StatusModeTbl[2] = { 0x15, 0x17 };

/* Builds the per-group star and coin panel for the map view. */
static void MapStatusCreate(void)
{
    s16 *grpIdP;
    int i;
    int j;
    int num;
    int digit;
    static const float posTbl[4][2] = { { 104.0f, 64.0f },
                                        { 472.0f, 64.0f },
                                        { 104.0f, 386.0f },
                                        { 472.0f, 386.0f } };
    static const int digitTbl[3] = { 100, 10, 1 };

    grpIdP = MapStatusGrpId;
    for (i = 0; i < MBPlayerTurnNum; i++, grpIdP++) {
        *grpIdP = HuSprGrpCreate(12);
        HuSprGrpDrawNoSet(*grpIdP, 64);
        HuSprGrpPosSet(*grpIdP, posTbl[i][0], posTbl[i][1]);
        HuSprGrpMemberSet(*grpIdP, 0, HuSprCreate(MapViewAnim[2], 0x110, 0));
        HuSprColorSet(*grpIdP, 0, 0xCE, 0xFF, 0xFF);
        if (!GWTeamFGet()) {
            HuSprGrpMemberSet(*grpIdP, 1, HuSprCreate(MBStatusAnimGet(i, 0x15), 0x100, 0));
            HuSprPosSet(*grpIdP, 1, -32.0f, 0.0f);
        } else {
            for (j = 0; j < 2; j++) {
                HuSprGrpMemberSet(*grpIdP, j + 1,
                                  HuSprCreate(MBStatusAnimGet(i, StatusModeTbl[j]), 0x100, 0));
                HuSprPosSet(*grpIdP, j + 1, j * 28 - 44, 0.0f);
            }
        }
        if (GWPartyGet() != 0 || GWBoardNoGet() != 1) {
            HuSprGrpMemberSet(*grpIdP, 3, HuSprCreate(MBStatusAnimGet(i, 0xD), 0x100, 0));
            HuSprPosSet(*grpIdP, 3, 8.0f, -8.0f);
            num = 0;
            for (j = 0; j < 3; j++) {
                digit = ((s16)MBPlayerGrpStarGet(i) / digitTbl[j]) % 10;
                if (j >= 2 || digit != 0 || num != 0) {
                    HuSprGrpMemberSet(*grpIdP, j + 4,
                                      HuSprCreate(MBStatusAnimGet(i, 6), 0x100, 0));
                    HuSprPosSet(*grpIdP, j + 4, num * 16 + 24, -8.0f);
                    HuSprBankSet(*grpIdP, j + 4, digit);
                    num++;
                }
            }
        }
        HuSprGrpMemberSet(*grpIdP, 7, HuSprCreate(MBStatusAnimGet(i, 9), 0x100, 0));
        HuSprPosSet(*grpIdP, 7, 8.0f, 12.0f);
        num = 0;
        for (j = 0; j < 3; j++) {
            digit = ((s16)MBPlayerGrpCoinGet(i) / digitTbl[j]) % 10;
            if (j >= 2 || digit != 0 || num != 0) {
                HuSprGrpMemberSet(*grpIdP, j + 8, HuSprCreate(MBStatusAnimGet(i, 6), 0x100, 0));
                HuSprPosSet(*grpIdP, j + 8, num * 16 + 24, 12.0f);
                HuSprBankSet(*grpIdP, j + 8, digit);
                num++;
            }
        }
        if (GWTeamFGet()) {
            HuSprGrpMemberSet(*grpIdP, 11, HuSprCreate(MBStatusAnimGet(i, 5), 0x100, 0));
            HuSprPosSet(*grpIdP, 11, -72.0f, -8.0f);
            HuSprBankSet(*grpIdP, 11, MapGrpOwnerGet(i));
        }
    }
}

static void MapStatusKill(void)
{
    s16 *grpIdP;
    int i;

    grpIdP = MapStatusGrpId;
    for (i = 0; i < MBPlayerTurnNum; i++, grpIdP++) {
        HuSprGrpKill(*grpIdP);
    }
}

/* Draws every plain link between board spaces as a scrolling textured strip. */
static void MapViewPathDraw(Mtx mtx)
{
    Mtx pathMtx;
    Mtx startMtx;
    HuVecF pos2D;
    HuVecF endPos;
    HuVecF pos;
    HuVecF dir;
    HuVecF posCamera;
    HuVecF endPosCamera;
    HU3D_CAMERA *camera;
    float mag;
    float y;
    float x;
    float pathScale;
    int masuNum;
    int i;
    int j;
    int linkNum;
    s16 linkMasuId;
    u32 flag;
    u32 moveFlag;
    s32 type;

    masuNum = MBMasuNumGet();
    for (i = 1; i < masuNum; i++) {
        type = MBMasuTypeGet(i);
        moveFlag = MBMasuMoveFlagGet(i);
        flag = MBMasuFlagGet(i);
        if ((moveFlag & MBBranchMoveFlagGet()) != 0 || (flag & MBBranchFlagGet()) != 0
            || (moveFlag & 0x40) != 0) {
            continue;
        }
        MBMasuPosGet(i, &pos);
        camera = &Hu3DCamera[0];
        PSMTXMultVec(mtx, &pos, &posCamera);
        x = 1.2f * (posCamera.z * (sin(M_PI * (camera->fov / 2.0f) / 180.0)
                                  / cos(M_PI * (camera->fov / 2.0f) / 180.0)));
        y = posCamera.z * (sin(M_PI * (camera->fov / 2.0f) / 180.0)
                           / cos(M_PI * (camera->fov / 2.0f) / 180.0));
        pos2D.x = 288.0f + (posCamera.x * (288.0f / -x));
        pos2D.y = 240.0f + (posCamera.y * (240.0f / y));
        pos2D.z = 0.0f;
        PSMTXTrans(startMtx, pos2D.x, pos2D.y, 0.0f);
        linkNum = (s16)MBMasuLinkNumGet(i); // MATCH HACK
        for (j = 0; j < linkNum; j++) {
            HU3D_CAMERA *camera2;
            float endY;
            float endX;

            linkMasuId = MBMasuLinkGet(i, j);
            moveFlag = MBMasuMoveFlagGet(linkMasuId);
            flag = MBMasuFlagGet(linkMasuId);
            if ((moveFlag & MBBranchMoveFlagGet()) != 0 || (flag & MBBranchFlagGet()) != 0) {
                continue;
            }
            MBMasuPosGet(linkMasuId, &pos);
            camera2 = &Hu3DCamera[0];
            PSMTXMultVec(mtx, &pos, &endPosCamera);
            endX = 1.2f * (endPosCamera.z * (sin(M_PI * (camera2->fov / 2.0f) / 180.0)
                                            / cos(M_PI * (camera2->fov / 2.0f) / 180.0)));
            endY = endPosCamera.z * (sin(M_PI * (camera2->fov / 2.0f) / 180.0)
                                     / cos(M_PI * (camera2->fov / 2.0f) / 180.0));
            endPos.x = 288.0f + (endPosCamera.x * (288.0f / -endX));
            endPos.y = 240.0f + (endPosCamera.y * (240.0f / endY));
            endPos.z = 0.0f;
            PSVECSubtract(&endPos, &pos2D, &dir);
            dir.z = 0.0f;
            mag = PSVECMag(&dir);
            pathScale = mag / 16.0f;
            pos.x = pos2D.x + (0.5f * dir.x);
            pos.y = pos2D.y + (0.5f * dir.y);
            mtxRot(pathMtx, 0.0f, 0.0f, 180.0 * (atan2(dir.x, -dir.y) / M_PI));
            mtxScaleCat(pathMtx, 1.0f, pathScale, 0.0f);
            mtxTransCat(pathMtx, pos.x, pos.y, 0.0f);
            GXLoadPosMtxImm(pathMtx, GX_PNMTX0);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition2f32(-4.0f, -8.0f);
            GXTexCoord2f32(0.0f, MapPathScroll);
            GXPosition2f32(4.0f, -8.0f);
            GXTexCoord2f32(1.0f, MapPathScroll);
            GXPosition2f32(4.0f, 8.0f);
            GXTexCoord2f32(1.0f, MapPathScroll + pathScale);
            GXPosition2f32(-4.0f, 8.0f);
            GXTexCoord2f32(0.0f, MapPathScroll + pathScale);
        }
    }
}

/* Hu3D draw hook: renders the path strips and board space icons over the map view. */
static void MapViewDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    Mtx texMtx;
    Mtx posMtx;
    Mtx cameraMtx;
    Mtx44 projection;
    HuVecF pos;
    HuVecF posCamera;
    HU3D_CAMERA *camera;
    float texX;
    float texY;
    float y;
    float x;
    int masuNum;
    s32 masuType;
    u32 moveFlag;
    u32 flag;
    int patNo;
    int i;
    int j;
    MAPVIEWSPR *work;
    float weight;
    float scale;

    MBCameraLookAtGet(cameraMtx);
    C_MTXOrtho(projection, 0.0f, 480.0f, 0.0f, 576.0f, 0.0f, 100.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    HuSprTexLoad(MapViewAnim[0], 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    HuSprTexLoad(MapViewAnim[1], 0, GX_TEXMAP1, GX_CLAMP, GX_REPEAT, GX_LINEAR);
    GXSetTevColor(GX_TEVREG0, MapViewColor);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE,
                      GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP,
                  GX_AF_SPOT);
    GXSetChanAmbColor(GX_COLOR0A0, MapViewColor);
    GXSetChanMatColor(GX_COLOR0A0, MapViewColor);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    MapPathScroll = (float)MapPathTime++ / 30.0f;
    if (MapPathTime > 30U) {
        MapPathTime = 0;
    }
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP1, GX_COLOR0A0);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE,
                      GX_PTIDENTITY);
    MapViewPathDraw(cameraMtx);
    if (MBMasuDispGet()) {
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE,
                          GX_PTIDENTITY);
        masuNum = MBMasuNumGet();
        for (i = 1; i < masuNum; i++) {
            masuType = MBMasuTypeGet(i);
            moveFlag = MBMasuMoveFlagGet(i);
            flag = MBMasuFlagGet(i);
            if (masuType == 0 || (moveFlag & ~0x10 & MBMasuDispMoveGet()) != 0
                || (flag & MBMasuDispFlagGet()) != 0) {
                continue;
            }
            patNo = MasuPatTbl[masuType];
            if (patNo < 0) {
                continue;
            }
            if ((s16)MBCapsuleImageTypeGet(i) == 1) {
                patNo = 5;
            } else if ((s16)MBCapsuleImageTypeGet(i) == 2) {
                patNo = (masuType == 1) ? 10 : 11;
            }
            texX = (patNo % 4) / 4.0f;
            texY = (float)(patNo / 4) / 3.0f;
            PSMTXScale(texMtx, 0.25f, 1.0f / 3.0f, 0.0f);
            mtxTransCat(texMtx, texX, texY, 0.0f);
            GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX2x4);
            MBMasuPosGet(i, &pos);
            camera = &Hu3DCamera[0];
            PSMTXMultVec(cameraMtx, &pos, &posCamera);
            x = 1.2f * (posCamera.z * (sin(M_PI * (camera->fov / 2.0f) / 180.0)
                                      / cos(M_PI * (camera->fov / 2.0f) / 180.0)));
            y = posCamera.z * (sin(M_PI * (camera->fov / 2.0f) / 180.0)
                               / cos(M_PI * (camera->fov / 2.0f) / 180.0));
            pos.x = 288.0f + (posCamera.x * (288.0f / -x));
            pos.y = 240.0f + (posCamera.y * (240.0f / y));
            pos.z = 0.0f;
            PSMTXTrans(posMtx, pos.x, pos.y, 0.0f);
            GXLoadPosMtxImm(posMtx, GX_PNMTX0);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition2f32(-6.0f, -6.0f);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition2f32(6.0f, -6.0f);
            GXTexCoord2f32(1.0f, 0.0f);
            GXPosition2f32(6.0f, 6.0f);
            GXTexCoord2f32(1.0f, 1.0f);
            GXPosition2f32(-6.0f, 6.0f);
            GXTexCoord2f32(0.0f, 1.0f);
        }
        MapSprScaleSet();
    }
}

void MBScrollBeginHookSet(MBSCROLLBEGINHOOK hook)
{
    ScrollBeginHook = hook;
}

/* Sets the supplied map camera parts; a negative zoom keeps the current one. */
void MBMapViewCameraSet(const HuVecF *rot, const HuVecF *pos, float zoom)
{
    if (rot) {
        MapViewRot = *rot;
    }
    if (pos) {
        MapViewPos = *pos;
    }
    if (zoom >= 0.0f) {
        MapViewZoom = zoom;
    }
}

void MBScrollCapsuleHookSet(MBSCROLLHOOK hook)
{
    ScrollCapsuleHook = hook;
}

void MBMapViewHookSet(MBMAPVIEWHOOK hook)
{
    MapViewHook = hook;
}

void MBScrollHookSet(MBSCROLLHOOK hook)
{
    ScrollHook = hook;
}

/* Adds a marker; types below 5 are player markers and use layer 5. */
void MBMapViewSprAdd(int type, s16 id)
{
    if (type >= 5) {
        MapSprCreate(type, id, 0);
    } else {
        MapSprCreate(type, id, 5);
    }
}

/* Opens the map view overlay used by capsule events: markers, hidden board models, fade. */
void MBScrollCapsuleFullExec(int mode)
{
    s16 masuIdTbl[6];
    MAPVIEWSPR *work;
    int masuNum;
    int i;
    int j;
    int turnPlayer;
    s16 masuId;
    int grpTmp;
    int grp;
    int partyF;

    MapViewNearFarSet();
    MBCameraPosViewSet(&MapViewPos, &MapViewRot, NULL, MapViewZoom, -1.0f, -1);
    MBCameraMotionWait();
    MapDispMode = mode;
    MapStarTime = 0;
    MapPathTime = 0;
    MapSprNum = 0;
    memset(MapViewSpr, 0, sizeof(MapViewSpr));
    for (i = 0; i < MBPlayerTurnNum; i++) {
        masuId = GwPlayer[MBPlayerGrpPlayerGet(i)].masuId;
        turnPlayer = GwSystem.turnPlayerNo;
        grpTmp = GwPlayer[turnPlayer].grp; // MATCH HACK
        grp = grpTmp;
        if (i == grp) {
            work = MapSprCreate(i, masuId, 5);
        } else {
            work = MapSprCreate(i, masuId, 4);
        }
        work->playerNo = i;
    }
    masuNum = MBMasuTypeTblGet(7, masuIdTbl);
    for (i = 0; i < masuNum; i++) {
        MapSprCreate(-1, masuIdTbl[i], 0);
    }
    masuNum = MBMasuTypeTblGet(10, masuIdTbl);
    for (i = 0; i < masuNum; i++) {
        MapSprCreate(-2, masuIdTbl[i], 0);
    }
    if (ScrollCapsuleHook) {
        ScrollCapsuleHook(TRUE);
    }
    MapDispModeSet(MapDispMode);
    MBMasuModelDispSet(FALSE);
    partyF = GwSystem.partyF;
    if (partyF == 0) {
        MBBonusBlockDispSet(FALSE);
    }
    MapViewModel = Hu3DHookFuncCreate(MapViewDraw);
    Hu3DModelCameraSet(MapViewModel, 4);
    Hu3DModelLayerSet(MapViewModel, 2);
    for (j = 0; j < MBPlayerNum; j++) {
        MapViewPlayerDisp[j] = MBPlayerDispGet(j);
        MBPlayerDispSet(j, FALSE);
    }
    MBEffFadeCreate(1, 128);
}

/* Tears down everything MBScrollCapsuleFullExec set up. */
void MBMapViewSprKill(void)
{
    MAPVIEWSPR *work;
    int i;
    int j;
    int partyF;

    work = MapViewSpr;
    for (i = 0; i < MapSprNum; i++, work++) {
        if (work->sprId[0] >= 0) {
            espKill(work->sprId[0]);
        }
        if (work->sprId[1] >= 0) {
            espKill(work->sprId[1]);
        }
    }
    MBMasuModelDispSet(TRUE);
    partyF = GwSystem.partyF;
    if (partyF == 0) {
        MBBonusBlockDispSet(TRUE);
    }
    if (MapViewModel >= 0) {
        Hu3DModelKill(MapViewModel);
        MapViewModel = -1;
    }
    for (j = 0; j < MBPlayerNum; j++) {
        MBPlayerDispSet(j, MapViewPlayerDisp[j]);
    }
    MBCameraNearFarSet(CameraNearOld, CameraFarOld);
    if (ScrollCapsuleHook) {
        ScrollCapsuleHook(FALSE);
    }
    MBEffFadeOutSet(1);
}
