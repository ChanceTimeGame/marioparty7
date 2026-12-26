/* Loads board spaces, draws their overlays, and handles space movement and searches. */
#include "string.h"

#include "game/board/masu.h"
#include "game/board/effect.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hsfex.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "humath.h"

double atan2(double y, double x);
double fmod(double x, double y);
#define M_PI 3.141592653589793

/* Board engine functions used here; no shared board headers exist for them yet. */
extern void *MBMalloc(int size);
extern u32 MBRandMod(u32 max);
extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);
extern void MBMtxRot(Mtx mtx, float x, float y, float z);
extern BOOL MBCameraCullCheck(HuVecF *pos, float radius);
extern BOOL MBPauseFlagCheck(void);
extern s16 MBCapsuleMasuPlayerGet(s16 masuId);
extern s16 MBCapsuleMasuPlayerNoGet(s16 masuId);
extern s16 MBCapsuleImageTypeGet(s16 masuId);
extern void MBCapsuleMasuObjInit(void);
extern void MBCapsuleEnd(int playerNo, int masuId);
extern int MBCapsuleLandCall(int playerNo, int capsuleNo);
extern int MBCapsuleTrapCall(int playerNo, int capsuleNo);
extern void MBBonusBlockInit(void);
extern void MBBonusBlockEvent(int playerNo, s16 masuId);
extern void MBGateCreate(void);
extern int MBPlayerGrpFindPlayer(int grp, int unused);
extern int MBPlayerGrpFind(int grp);
extern void MBPlayerPosGet(int playerNo, HuVecF *pos);
extern void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
extern BOOL MBPlayerMoveFlagCheck(int playerNo);
extern s16 MBPlayerOtherGet(int playerNo);
extern GWPLAYER *MBPlayerWorkGet(int playerNo);
extern void MBStatusColorSet(int grp, int color);
extern int MBMasuStarExec(int playerNo, int masuId);
extern int MBShopMasuEvent(int playerNo, int masuId);
extern void MBMasuCapsuleEvent(int playerNo, int masuId);
extern void MBMasuCapsuleCoinEvent(int playerNo);
extern void MBMasuBlueEvent(int playerNo);
extern void MBMasuRedEvent(int playerNo);
extern void MBMasuKoopaEvent(int playerNo);
extern void MBMasuDonkeyEvent(int playerNo);
extern void MBMasuDuelEvent(int playerNo, s16 masuId, BOOL startF);
extern void MBMasuMicEvent(int playerNo);
extern u16 MBBranchMoveFlagGet(void);
extern u32 MBBranchFlagGet(void);
extern int MBTutorialCall(int no);
extern void MBEffectLink(s16 effId, ANIMDATA *anim, int no);
extern void MBEffectDispSet2(s16 effId, BOOL dispF);

static inline int MasuPlayerGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

static inline int MasuGrpLeaderGet(int grp)
{
    return MBPlayerGrpFindPlayer(grp, 0);
}

static inline int MasuGrpOwnerGet(int grp)
{
    return GwPlayer[MasuGrpLeaderGet(grp)].ownerNo;
}

typedef struct MasuFindWork_s {
    s16 id; /* Space on the current search path. */
    s16 linkNo; /* Next outgoing link to inspect when the search returns here. */
} MASUFINDWORK;

typedef BOOL (*MASUFINDCHECK)(int id, u32 value, u32 mask);

/* One upcoming-space marker; up to three can be active at a time. */
typedef struct MasuNextWork_s {
    /* 0x00 */ int playerNo; /* Player whose upcoming space is being shown. */
    /* 0x04 */ int state; /* Animation phase: grow (0) or shrink (1). */
    /* 0x08 */ s16 masuId; /* Upcoming space ID; zero means unused. */
    /* 0x0A */ s16 angle; /* Spin angle in 1/60ths of a turn. */
    /* 0x0C */ s16 time; /* Frames elapsed in the current animation phase. */
    /* 0x0E */ s16 duration; /* Total frames in the current animation phase. */
    /* 0x10 */ s16 effId; /* MBEffect that draws the marker. */
} MASUNEXTWORK;

typedef struct MasuPKinokoResult_s {
    u8 id; /* Board-space ID reached by the search. */
    u8 step; /* Number of visible spaces from the starting space. */
} MASUPKINOKORESULT;

typedef struct MasuDisp_s {
    int type;
    BOOL dispF;
} MASUDISP;

static MASUFINDWORK PathSearchWorkBuf[MASU_MAX];
static s16 PathSearchResult[MASU_MAX];
static u8 PathSearchVisitF[MASU_MAX];
static ANIMDATA *MasuAnim[3];

static int MasuLayer;
static s16 MasuNum[MASU_LAYER_MAX];
static MASU *MasuData[MASU_LAYER_MAX];
static BOOL MasuDispF;
static u16 MasuDispMoveFlagMask[MASU_LAYER_MAX];
static u32 MasuDispFlagMask[MASU_LAYER_MAX];
static BOOL MasuCapsuleDispF;
static BOOL MasuCapsuleFadeOnF;
static MASUEVENTHOOK MasuWalkPreEventHook;
static MASUEVENTHOOK MasuWalkPostEventHook;
static MASUEVENTHOOK MasuHatenaEventHook;
static MASUPATHCHECKHOOK MasuPathCheckHook;
static s16 MasuMdlId;
static s16 MasuDispCnt;
static void *MasuDisplayList;
static u32 MasuDisplayListLen;
static MASUNEXTWORK *MasuNextWork;
static ANIMDATA *MasuNextAnim1;
static ANIMDATA *MasuNextAnim2;
static s16 MasuNextId;
static s16 MasuNextMdlId;
static BOOL MasuNextDispF;
static int MasuTrapMtxLevel;
static Mtx *MasuTrapMtx;
static s16 MasuTrapMdlId;
static s16 MasuTrapTime;
static void *MasuTrapDisplayList;
static u32 MasuDisplayListTrapLen;
static ANIMDATA *MasuTrapAnim;
static s16 MasuPathNo;
static s16 MasuPathNum;
static s16 MasuPathSearchResult;
static s16 MasuPathBufLen;

static GXColor MasuTrapColor[2] = {
    { 255, 0, 0, 255 },
    { 0, 0, 255, 255 },
};

static void MasuDispInit(void);
static void MasuDispClose(void);
static u32 MasuDisplayListMake(void **displayList);
static void MasuDraw(HU3D_MODEL *modelP, Mtx *mtx);
static void MasuNextEffInit(void);
static void MasuNextEffClose(void);
static void MasuNextEffHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx);
static void MasuTrapEffInit(void);
static void MasuTrapEffClose(void);
static void MasuTrapEffMtxPush(Mtx mtx);
static u32 MasuTrapEffDisplayListMake(void **displayList);
static void MasuTrapEffDraw(HU3D_MODEL *modelP, Mtx *mtx);
static int MasuNextTypeGet(s16 id);
static int MasuHatenaEvent(int playerNo, s16 id);

static const int MasuFileTbl[] = {
    (0x70000 + 0),
    (0x70000 + 1),
    (0x70000 + 2),
};


static int MasuTeamFileTbl[] = {
    (0x70000 + 0),
    (0x70000 + 3),
    (0x70000 + 4),
};

static s16 MasuPatTbl[] = {
    -1, 0, 1, 2, 3, 7, 4, 5, 8, -1, 5, 6, 8, 0,
};

#define DATA_READ16(ptr, dst) do { \
    (dst) = *(u16 *)(ptr); \
    (ptr) += sizeof(u16); \
} while (0)

#define DATA_READLINK(ptr, dst) do { \
    (dst) = *(u16 *)(ptr) + 1; \
    (ptr) += sizeof(u16); \
} while (0)

#define DATA_READ32(ptr, dst) do { \
    (dst) = *(u32 *)(ptr); \
    (ptr) += sizeof(u32); \
} while (0)

#define DATA_READCOUNT(data, ptr, dst) do { \
    (dst) = *(s32 *)(data); \
    (ptr) = (u8 *)(data) + sizeof(s32); \
} while (0)

#define DATA_READVEC(ptr, dst) do { \
    memcpy(&(dst), (ptr), sizeof(HuVecF)); \
    (ptr) += sizeof(HuVecF); \
} while (0)

/* Initializes board-space storage, graphics, gates, and the upcoming-space marker. */
void MBMasuInit(int dataNum)
{
    int i;
    BOOL partyF;

    for (i = 0; i < MASU_LAYER_MAX; i++) {
        MasuData[i] = MBMalloc(sizeof(MASU) * MASU_MAX);
    }
    MBMasuLayerSet(MASU_LAYER_DEFAULT);
    for (i = 0; i < MASU_LAYER_MAX; i++) {
        MasuDispMoveFlagMask[i] = 0x50;
        MasuDispFlagMask[i] = 0;
    }
    MasuWalkPreEventHook = NULL;
    MasuWalkPostEventHook = NULL;
    MasuHatenaEventHook = NULL;
    MasuPathCheckHook = NULL;
    MasuDispF = TRUE;
    MasuCapsuleDispF = TRUE;
    MasuCapsuleFadeOnF = FALSE;
    MBMasuDataRead(dataNum);
    MasuDispInit();
    MBGateCreate();
    MBCapsuleMasuObjInit();
    partyF = GwSystem.partyF;
    if (!partyF) {
        MBBonusBlockInit();
    }
    MasuNextEffInit();
    MasuTrapEffInit();
    HuDataDirClose((0x70000 + 0));
}

/* Releases board-space graphics and storage during board shutdown. */
void MBMasuClose(void)
{
    int i;

    MasuDispClose();
    MasuNextEffClose();
    MasuTrapEffClose();
    for (i = 0; i < MASU_LAYER_MAX; i++) {
        if (MasuData[i]) {
            MASU *masuP = MasuData[i];

            HuMemDirectFree(masuP);
            MasuData[i] = NULL;
        }
    }
}

/* Reads one board's space records and their outgoing links into the active layer. */
BOOL MBMasuDataRead(int dataNum)
{
    MASU *masuP;
    u8 *ptr;
    int i;
    int j;
    int starNum;
    int *data;

    starNum = 0;
    data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    DATA_READCOUNT(data, ptr, MasuNum[MasuLayer]);

    masuP = &MasuData[MasuLayer][0];
    *(u8 *)masuP = 0;
    masuP->pos.x = masuP->pos.y = masuP->pos.z = 0.0f;
    masuP->pos.z = 100000.0f; /* Keep the reserved space far outside the board. */
    masuP->rot.x = masuP->rot.y = masuP->rot.z = 0.0f;
    masuP->scale.x = masuP->scale.y = masuP->scale.z = 1.0f;
    PSMTXIdentity(masuP->matrix);
    masuP->linkNum = 0;
    masuP->capsuleNo = MASU_NULL;

    masuP++;
    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        *(u8 *)masuP = 0;
        masuP->id = i + 1;
        DATA_READVEC(ptr, masuP->pos);
        DATA_READVEC(ptr, masuP->rot);
        DATA_READVEC(ptr, masuP->scale);
        DATA_READ16(ptr, masuP->flag);
        DATA_READ32(ptr, masuP->mAttr);
        DATA_READ16(ptr, masuP->type);
        masuP->capsuleNo = GwSystem.masuCapsule[masuP->id];
        DATA_READ16(ptr, masuP->linkNum);
        for (j = 0; j < masuP->linkNum; j++) {
            DATA_READLINK(ptr, masuP->linkTbl[j]);
        }
    }
    HuDataClose(data);
    return TRUE;
}

/* Loads the board-mode space textures and installs the space drawing hook. */
static void MasuDispInit(void)
{
    int i;
    const int *fileTbl;
    const int *tbl;
    BOOL tagF = GwSystem.tagF;

    if (!tagF) {
        tbl = MasuFileTbl;
    } else {
        tbl = MasuTeamFileTbl;
    }
    fileTbl = tbl;
    for (i = 0; i < 3; i++) {
        MasuAnim[i] = HuSprAnimRead(HuDataSelHeapReadNum(fileTbl[i], 0x10000000, 2));
        HuSprAnimLock(MasuAnim[i]);
    }
    MasuDisplayListLen = MasuDisplayListMake(&MasuDisplayList);
    MasuMdlId = Hu3DHookFuncCreate(MasuDraw);
    Hu3DModelCameraSet(MasuMdlId, 1);
    Hu3DModelLayerSet(MasuMdlId, 2);
}

/* Releases the space textures, display list, and drawing hook during shutdown. */
static void MasuDispClose(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (MasuAnim[i]) {
            HuSprAnimKill(MasuAnim[i]);
            MasuAnim[i] = NULL;
        }
    }
    if (MasuDisplayList) {
        void *displayList = MasuDisplayList;

        HuMemDirectFree(displayList);
        MasuDisplayList = NULL;
    }
    if (MasuMdlId >= 0) {
        Hu3DModelKill(MasuMdlId);
        MasuMdlId = -1;
    }
}

#define MASU_DL_BUF_SIZE 0x1000

/* Builds the flat textured quad used for each board-space marker. */
static u32 MasuDisplayListMake(void **displayList)
{
    u8 *dlBufRaw = HuMemDirectMallocNum(HEAP_HEAP, MASU_DL_BUF_SIZE, 0x10000000);
    void *dlBuf = dlBufRaw;
    u8 *displayListP;
    u32 dlSize;

    DCInvalidateRange(dlBuf, MASU_DL_BUF_SIZE);
    GXBeginDisplayList(dlBuf, MASU_DL_BUF_SIZE);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(-100.0f, 0.0f, -100.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(100.0f, 0.0f, -100.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(100.0f, 0.0f, 100.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(-100.0f, 0.0f, 100.0f);
    GXTexCoord2f32(0.0f, 1.0f);
    GXEnd();
    dlSize = GXEndDisplayList();
    displayListP = HuMemDirectMallocNum(HEAP_HEAP, dlSize, 0x10000000);
    *displayList = displayListP;
    memcpy(*displayList, dlBuf, dlSize);
    DCFlushRange(*displayList, dlSize);
    HuMemDirectFree(dlBuf);
    return dlSize;
}

#undef MASU_DL_BUF_SIZE

/* HU3D hook installed by MasuDispInit; draws visible spaces and capsule markers. */
static void MasuDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    MASU *masuP;
    Mtx modelView;
    Mtx trans;
    Mtx rot;
    Mtx model;
    HuVecF pos;
    Mtx texMtx;
    int i;
    int capPlayerNo;

    if (!MasuDispF) {
        return;
    }

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXInvalidateTexAll();
    HuSprTexLoad(MasuAnim[0], 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_TRUE);
    HuSprTexLoad(MasuAnim[1], 0, GX_TEXMAP1, GX_CLAMP, GX_CLAMP, GX_TRUE);
    HuSprTexLoad(MasuAnim[2], 0, GX_TEXMAP2, GX_CLAMP, GX_CLAMP, GX_TRUE);
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0,
        GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0,
        GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL,
        GX_DF_CLAMP, GX_AF_SPOT);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_BACK);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA,
        GX_LO_NOOP);

    MasuDispCnt = 0;
    masuP = &MasuData[MasuLayer][1];
    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        int patNo = MasuPatTbl[masuP->type];

        if (patNo < 0) {
            continue;
        }
        if ((masuP->flag & MasuDispMoveFlagMask[MasuLayer]) != 0) {
            continue;
        }
        if ((masuP->mAttr & MasuDispFlagMask[MasuLayer]) != 0) {
            continue;
        }
        if (masuP->type == 8 && GwSystem.turnNo == GwSystem.turnMax) {
            continue;
        }

        MBMasuPosGet(i + 1, &pos);
        if (!MBCameraCullCheck(&pos, 200.0f)) {
            continue;
        }

        if (!masuP->useMtxF) {
            MBMtxRot(rot, masuP->rot.x, masuP->rot.y, masuP->rot.z);
            PSMTXTrans(trans, masuP->pos.x, masuP->pos.y + 3.0f,
                masuP->pos.z);
            PSMTXConcat(trans, rot, model);
        } else {
            PSMTXCopy(masuP->matrix, model);
        }
        PSMTXConcat(*mtx, model, modelView);
        GXLoadPosMtxImm(modelView, GX_PNMTX0);

        capPlayerNo = MBCapsuleMasuPlayerGet(i + 1);
        if (capPlayerNo >= 0 && MBCapsuleImageTypeGet(i + 1) == 1) {
            if (!GWTeamFGet()) {
                PSMTXScale(texMtx, 1.0f, 1.0f / 13.0f, 0.0f);
                if (capPlayerNo == 8) {
                    mtxTransCat(texMtx, 0.0f, 12.0f / 13.0f, 0.0f);
                } else {
                    mtxTransCat(texMtx, 0.0f,
                        (float)GwPlayer[capPlayerNo].charNo / 13.0f, 0.0f);
                }
            } else {
                PSMTXScale(texMtx, 1.0f, 0.2f, 0.0f);
                if (capPlayerNo == 8) {
                    mtxTransCat(texMtx, 0.0f, 0.8f, 0.0f);
                } else {
                    mtxTransCat(texMtx, 0.0f,
                        (float)MasuGrpOwnerGet(MasuPlayerGrpGet(capPlayerNo)) / 5.0f, 0.0f);
                }
            }
            GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX2x4);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP1,
                GX_COLOR0A0);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
                GX_CC_TEXC);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
                GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                GX_CA_TEXA);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
                GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetNumTexGens(1);
            GXSetNumTevStages(1);
        } else {
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0,
                GX_COLOR0A0);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
                GX_CC_TEXC);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
                GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                GX_CA_TEXA);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
                GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            PSMTXScale(texMtx, 0.25f, 1.0f / 3.0f, 0.0f);
            mtxTransCat(texMtx, (patNo % 4) / 4.0f,
                (float)(patNo / 4) / 3.0f, 0.0f);
            GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX2x4);
            if (capPlayerNo >= 0) {
                GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP2,
                    GX_COLOR0A0);
                GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXA,
                    GX_CC_ONE, GX_CC_CPREV);
                GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO,
                    GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO,
                    GX_CA_ZERO, GX_CA_APREV);
                GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO,
                    GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                if (!GWTeamFGet()) {
                    PSMTXScale(texMtx, 1.0f, 1.0f / 13.0f, 0.0f);
                    mtxTransCat(texMtx, 0.0f,
                        (float)GwPlayer[capPlayerNo].charNo / 13.0f, 0.0f);
                } else {
                    PSMTXScale(texMtx, 1.0f, 0.2f, 0.0f);
                    mtxTransCat(texMtx, 0.0f,
                        (float)MasuGrpOwnerGet(MasuPlayerGrpGet(capPlayerNo)) / 5.0f, 0.0f);
                }
                GXLoadTexMtxImm(texMtx, GX_TEXMTX1, GX_MTX2x4);
                GXSetNumTexGens(2);
                GXSetNumTevStages(2);
                MasuTrapEffMtxPush(model);
            } else {
                GXSetNumTexGens(1);
                GXSetNumTevStages(1);
            }
        }
        GXCallDisplayList(MasuDisplayList, MasuDisplayListLen);
        MasuDispCnt++;
    }
}

/* Creates the three marker effects that highlight upcoming spaces. */
static void MasuNextEffInit(void)
{
    MASUNEXTWORK *work;
    int i;

    work = MBMalloc(sizeof(MASUNEXTWORK) * 3);
    MasuNextWork = work;
    MasuNextAnim1 = HuSprAnimRead(HuDataSelHeapReadNum((0x70000 + 6), 0x10000000, 2));
    HuSprAnimLock(MasuNextAnim1);
    MasuNextAnim2 = HuSprAnimRead(HuDataSelHeapReadNum((0x70000 + 7), 0x10000000, 2));
    HuSprAnimLock(MasuNextAnim2);
    for (i = 0; i < 3; i++, work++) {
        s16 effId;
        MBEFFECT *effP;
        MBEFFECT *effP2;
        MBEFFECT *effP3;

        work->effId = MBEffectColorCreate(MasuNextAnim1, 1, MasuNextEffHook, 3, 0);
        MBEffectLink(work->effId, MasuNextAnim2, 1);
        MBEffectDispSet2(work->effId, FALSE);
        effId = work->effId;
        effP = Hu3DData[effId].hookData;
        effP2 = effP;
        effP3 = effP2;
        effP3->time = i;
    }
    MasuNextDispF = TRUE;
}

/* Releases the marker effects and their textures during shutdown. */
static void MasuNextEffClose(void)
{
    MASUNEXTWORK *work = MasuNextWork;
    int i;

    if (MasuNextWork) {
        MASUNEXTWORK *workP = MasuNextWork;

        HuMemDirectFree(workP);
        MasuNextWork = NULL;
    }
    if (MasuNextMdlId >= 0) {
        Hu3DModelKill(MasuNextMdlId);
        MasuNextMdlId = -1;
    }
    if (MasuNextAnim1) {
        HuSprAnimKill(MasuNextAnim1);
        MasuNextAnim1 = NULL;
    }
    if (MasuNextAnim2) {
        HuSprAnimKill(MasuNextAnim2);
        MasuNextAnim2 = NULL;
    }
    for (i = 0; i < 3; i++, work++) {
        MBEffectKill(work->effId);
    }
}

/* Effect hook: picks tints for the space type, fades and spins the marker over its space. */
static void MasuNextEffHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx)
{
    static const GXColor colorTbl[] = {
        { 0x00, 0xFF, 0xFF, 0x80 }, { 0xFF, 0x30, 0x18, 0x80 },
        { 0x00, 0xFF, 0x00, 0x80 }, { 0xFF, 0x00, 0xFF, 0x80 },
    };
    static const GXColor color2Tbl[] = {
        { 0xC0, 0xFF, 0xFF, 0xE8 }, { 0xFF, 0xC0, 0xC0, 0xE8 },
        { 0xC0, 0xFF, 0xC0, 0xE8 }, { 0xFF, 0xC0, 0xFF, 0xE8 },
    };
    static const HuVecF ofs = { 0.0f, 5.0f, 0.0f };
    int playerNo = GwSystem.turnPlayerNo;
    MASUNEXTWORK *work = &MasuNextWork[effP->time];
    MBEFFECTDATA *data = effP->data;
    Mtx masuMtx;
    Mtx rotMtx;
    float t;
    GXColor color;
    GXColor color2;

    if (effP->mode == 0) {
        effP->attr = effP->attr | 0x10;
        switch (MasuNextTypeGet(work->masuId)) {
            case 1:
                color = colorTbl[0];
                color2 = color2Tbl[0];
                break;
            case 2:
                color = colorTbl[1];
                color2 = color2Tbl[1];
                break;
            case 3:
                color = colorTbl[2];
                color2 = color2Tbl[2];
                break;
            case 4:
                color = colorTbl[3];
                color2 = color2Tbl[3];
                break;
        }
        data->scale = 200.0f;
        data->alpha = 0;
        data->color = color;
        data->color2 = color2;
        effP->mode = 1;
    }
    switch (work->state) {
        case 0:
            t = (float)work->time / work->duration;
            if (work->time < work->duration) {
                work->time++;
            }
            data->alpha = 15.0f * t;
            if (MasuNextId != work->masuId) {
                work->state = 1;
                work->time = 0;
                data = effP->data;
                data->unk54 = -0.5f;
            }
            break;
        case 1:
            t = (float)work->time++ / work->duration;
            data->alpha = 15.0f * (1.0f - t);
            if (work->time > work->duration) {
                effP->mode = 0;
                work->masuId = 0;
                MBEffectDispSet2(work->effId, FALSE);
                return;
            }
            break;
    }
    if (work->playerNo != GwSystem.turnPlayerNo) {
        effP->mode = 0;
        work->masuId = 0;
        MBEffectDispSet2(work->effId, FALSE);
        return;
    }
    MBMasuMtxGet(work->masuId, masuMtx);
    PSMTXRotRad(rotMtx, 'Y', 0.017453292f * ((work->angle * 360) / 60.0f));
    PSMTXConcat(masuMtx, rotMtx, rotMtx);
    Hu3DMtxRotGet(rotMtx, (HuVecF *)&data->unk30);
    PSMTXMultVec(rotMtx, (Vec *)&ofs, &data->pos);
    data->unk30 += 90.0f;
    if (!MBPauseFlagCheck()) {
        work->angle = (work->angle + 1) % 60;
    }
}

/* Queues a short fade-in for a visible upcoming space when the target changes. */
void MBMasuNextSet(s16 id)
{
    MASUNEXTWORK *work = MasuNextWork;
    int i;

    if (MasuNextId == id) {
        return;
    }
    MasuNextId = id;
    if (!MBMasuDispCheck(id)) {
        return;
    }
    for (i = 0; i < 3; i++, work++) {
        if (work->masuId == 0) {
            break;
        }
    }
    if (i >= 3) {
        return;
    }
    work->masuId = id;
    work->state = 0;
    work->time = 0;
    work->duration = 15;
    work->playerNo = GwSystem.turnPlayerNo;
    MBEffectDispSet2(work->effId, TRUE);
}

/* Enables or hides the upcoming-space marker drawing hook. */
void MBMasuNextDispSet(BOOL dispF)
{
    MasuNextDispF = dispF;
}

/* Creates the trap marker hook, its shared matrix list, and its texture. */
static void MasuTrapEffInit(void)
{
    MasuTrapMtx = MBMalloc(sizeof(Mtx) * 256);
    MasuTrapMtxLevel = 0;
    MasuTrapMdlId = Hu3DHookFuncCreate(MasuTrapEffDraw);
    Hu3DModelCameraSet(MasuTrapMdlId, 1);
    Hu3DModelLayerSet(MasuTrapMdlId, 3);
    MasuDisplayListTrapLen = MasuTrapEffDisplayListMake(&MasuTrapDisplayList);
    MasuTrapAnim = HuSprAnimRead(HuDataSelHeapReadNum((0x70000 + 9), 0x10000000, 2));
    HuSprAnimLock(MasuTrapAnim);
}

/* Releases the trap marker's matrix list, display list, texture, and hook. */
static void MasuTrapEffClose(void)
{
    if (MasuTrapMtx) {
        Mtx *mtxP = MasuTrapMtx;

        HuMemDirectFree(mtxP);
        MasuTrapMtx = NULL;
    }
    if (MasuTrapDisplayList) {
        void *displayList = MasuTrapDisplayList;

        HuMemDirectFree(displayList);
        MasuTrapDisplayList = NULL;
    }
    if (MasuTrapAnim) {
        HuSprAnimKill(MasuTrapAnim);
        MasuTrapAnim = NULL;
    }
    if (MasuTrapMdlId >= 0) {
        Hu3DModelKill(MasuTrapMdlId);
        MasuTrapMdlId = -1;
    }
}

/* Records a space transform that the trap marker hook later draws over. */
static void MasuTrapEffMtxPush(Mtx mtx)
{
    PSMTXCopy(mtx, MasuTrapMtx[MasuTrapMtxLevel++]);
}

#define MASU_DL_BUF_SIZE 0x1000

/* Builds the upright quad used by the trap marker. */
static u32 MasuTrapEffDisplayListMake(void **displayList)
{
    u8 *dlBufRaw = HuMemDirectMallocNum(HEAP_HEAP, MASU_DL_BUF_SIZE, 0x10000000);
    void *dlBuf = dlBufRaw;
    u8 *displayListP;
    u32 dlSize;

    DCInvalidateRange(dlBuf, MASU_DL_BUF_SIZE);
    GXBeginDisplayList(dlBuf, MASU_DL_BUF_SIZE);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(-100.0f, 0.0f, -100.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(100.0f, 0.0f, -100.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(100.0f, 0.0f, 100.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(-100.0f, 0.0f, 100.0f);
    GXTexCoord2f32(0.0f, 1.0f);
    GXEnd();
    dlSize = GXEndDisplayList();
    displayListP = HuMemDirectMallocNum(HEAP_HEAP, dlSize, 0x10000000);
    *displayList = displayListP;
    memcpy(*displayList, dlBuf, dlSize);
    DCFlushRange(*displayList, dlSize);
    HuMemDirectFree(dlBuf);
    return dlSize;
}

#undef MASU_DL_BUF_SIZE

/* HU3D hook for the trap marker; pulses a colored ring over each recorded space. */
static void MasuTrapEffDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    Mtx *mtxList = MasuTrapMtx;
    int i;
    int j;
    int playerNo = GwSystem.turnPlayerNo;
    float time = MasuTrapTime / 60.0f;
    GXColor color;
    Mtx model;
    Mtx trans;
    HuVecF diff;
    HuVecF pos;

    if (++MasuTrapTime >= 60) {
        MasuTrapTime = 0;
    }
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    HuSprTexLoad(MasuTrapAnim, 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_TRUE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0,
        GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL,
        GX_DF_CLAMP, GX_AF_SPOT);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_BACK);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE,
        GX_LO_NOOP);
    if (playerNo >= 0) {
        MBPlayerPosGet(playerNo, &pos);
    }
    for (i = 0; i < MasuTrapMtxLevel; i++, mtxList++) {
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
            GX_CC_C0);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
            GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0,
            GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
            GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        for (j = 0; j < 3; j++) {
            float t = fmod(time + j * (1.0f / 3.0f), 1.0);

            color.r = MasuTrapColor[0].r + t * (MasuTrapColor[1].r - MasuTrapColor[0].r);
            color.g = MasuTrapColor[0].g + t * (MasuTrapColor[1].g - MasuTrapColor[0].g);
            color.b = MasuTrapColor[0].b + t * (MasuTrapColor[1].b - MasuTrapColor[0].b);
            color.a = 255.0f * MBSinDeg(180.0f * t);
            if (playerNo >= 0) {
                float dist;

                diff.x = pos.x - (*mtxList)[0][3];
                diff.y = 0.0f;
                diff.z = pos.z - (*mtxList)[2][3];
                dist = PSVECMag(&diff);
                if (dist < 200.0f) {
                    color.a = color.a * (dist / 200.0f);
                }
            }
            GXSetTevColor(GX_TEVREG0, color);
            PSMTXTrans(trans, 0.0f, 100.0f * t, 0.0f);
            PSMTXConcat(*mtxList, trans, model);
            PSMTXConcat(*mtx, model, model);
            GXLoadPosMtxImm(model, GX_PNMTX0);
            GXCallDisplayList(MasuTrapDisplayList, MasuDisplayListTrapLen);
        }
    }
    MasuTrapMtxLevel = 0;
}

/* Board movement calls this on arrival; starts the destination space event. */
int MBMasuWalk(int playerNo, s16 id)
{
    BOOL partyF;

    switch (MBMasuTypeGet(id)) {
        case 7:
            MBMasuStarExec(playerNo, id);
            return TRUE;
        case 9:
            MBShopMasuEvent(playerNo, id);
            break;
        case 8:
            MBMasuCapsuleEvent(playerNo, id);
            break;
        case 12:
            partyF = GwSystem.partyF;
            if (!partyF) {
                MBBonusBlockEvent(playerNo, id);
            }
            break;
    }
    MBCapsuleTrapCall(playerNo, MBMasuCapsuleGet(id));
    return FALSE;
}

/* Counts the landed space type for the player, capped at 99. */
#define MASU_COUNT_INC(field) \
    do { \
        GwPlayer[playerNo].field++; \
        if (GwPlayer[playerNo].field > 99) { \
            GwPlayer[playerNo].field = 99; \
        } \
    } while (0)

/* After capsule movement stops, records eligible space counts or runs the stop-capsule event. */
int MBMasuWalkEnd(int playerNo, s16 id)
{
    BOOL result = TRUE;

    MasuNextId = 0;
    if (_CheckFlag(0x1000F)) {
        MBTutorialCall(11);
    }
    MBCapsuleEnd(playerNo, id);
    if (!MBMasuSelfCapsuleLandCheck(playerNo, id)) {
        switch (MBMasuTypeGet(id)) {
            case 0:
            case 1:
                MASU_COUNT_INC(blueMasuNum);
                break;
            case 2:
                MASU_COUNT_INC(redMasuNum);
                break;
            case 4:
                MASU_COUNT_INC(koopaMasuNum);
                break;
            case 6:
                MASU_COUNT_INC(donkeyMasuNum);
                break;
            case 3:
                MASU_COUNT_INC(hatenaMasuNum);
                break;
            case 5:
                MASU_COUNT_INC(duelMasuNum);
                break;
            case 11:
                MASU_COUNT_INC(micMasuNum);
                break;
        }
    } else {
        result = MBCapsuleLandCall(playerNo, MBMasuCapsuleGet(id));
    }
    if (_CheckFlag(0x1000F)) {
        MBTutorialCall(12);
    }
    return result;
}

/* Called by the player turn flow at the end of movement to run the landed space event. */
int MBMasuWalkEndEvent(int playerNo, s16 id)
{
    BOOL result = TRUE;

    if (_CheckFlag(0x1000F)) {
        MBTutorialCall(13);
    }
    if (MBMasuSelfCapsuleLandCheck(playerNo, id) > 0) {
        MBMasuCapsuleCoinEvent(playerNo);
        return TRUE;
    }
    switch (MBMasuTypeGet(id)) {
        case 1:
            MBMasuBlueEvent(playerNo);
            break;
        case 2:
            MBMasuRedEvent(playerNo);
            break;
        case 4:
            if (!_CheckFlag(0x1000F)) {
                MBMasuKoopaEvent(playerNo);
            }
            break;
        case 6:
            if (!_CheckFlag(0x1000F)) {
                MBMasuDonkeyEvent(playerNo);
            }
            break;
        case 3:
            result = MasuHatenaEvent(playerNo, id);
            break;
        case 7:
            MBMasuStarExec(playerNo, id);
            break;
        case 5:
            if (!_CheckFlag(0x1000F)) {
                MBMasuDuelEvent(playerNo, GwPlayer[playerNo].masuId, TRUE);
            }
            break;
        case 11:
            if (!_CheckFlag(0x1000F)) {
                MBMasuMicEvent(playerNo);
            }
            break;
    }
    return result;
}

/* Marks a visible upcoming space so its marker effect starts. */
static void MasuNextEffStart(s16 id)
{
    MASUNEXTWORK *work = MasuNextWork;
    int i;

    if (MasuNextId == id) {
        return;
    }
    MasuNextId = id;
    if (!MBMasuDispCheck(id)) {
        return;
    }
    for (i = 0; i < 3; i++, work++) {
        if (work->masuId == 0) {
            break;
        }
    }
    if (i >= 3) {
        return;
    }
    work->masuId = id;
    work->state = 0;
    work->time = 0;
    work->duration = 15;
    work->playerNo = GwSystem.turnPlayerNo;
    MBEffectDispSet2(work->effId, TRUE);
}

/* Runs the post-move hook for the player and then queues the next-space marker. */
int MBMasuWalkPostEvent(int playerNo)
{
    int result;

    if (MasuWalkPostEventHook) {
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        result = MasuWalkPostEventHook(playerNo, GwPlayer[playerNo].masuId);
    } else {
        result = 0;
    }
    if (!MBPlayerMoveFlagCheck(playerNo)) {
        MasuNextEffStart(GwPlayer[playerNo].masuId);
    }
    return result;
}

/* Runs the pre-move hook for the player and then queues the next-space marker. */
int MBMasuWalkPreEvent(int playerNo, int id)
{
    int result;

    if (MasuWalkPreEventHook) {
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        result = MasuWalkPreEventHook(playerNo, (s16)id);
    } else {
        result = 0;
    }
    if (!MBPlayerMoveFlagCheck(playerNo)) {
        MasuNextEffStart(id);
    }
    return result;
}

/* Runs the board's question-space hook when movement stops on a question space. */
static int MasuHatenaEvent(int playerNo, s16 id)
{
    int other;
    int result = TRUE;

    if (MasuHatenaEventHook) {
        omVibrate(playerNo, 20, 7, 3);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        other = (s16)MBPlayerOtherGet(playerNo);
        if (other != -171) {
            MBPlayerPosFixSnapSet(other, FALSE);
        }
        result = MasuHatenaEventHook(playerNo, id);
    }
    return result;
}

#undef DATA_READ16
#undef DATA_READLINK
#undef DATA_READ32
#undef DATA_READCOUNT
#undef DATA_READVEC

int MBMasuNumGet(void)
{
    return MasuNum[MasuLayer] + 1;
}

int MBMasuRawNumGet(void)
{
    return MasuNum[MasuLayer];
}

MASU *MBMasuGet(s16 id)
{
    return &MasuData[MasuLayer][id];
}

void MBMasuLayerSet(int layer)
{
    MasuLayer = layer;
}

int MBMasuLayerGet(void)
{
    return MasuLayer;
}

u16 MBMasuMoveFlagGet(s16 id)
{
    return MasuData[MasuLayer][id].flag;
}

void MBMasuMoveFlagSet(s16 id, u16 flag)
{
    MasuData[MasuLayer][id].flag |= flag;
}

void MBMasuMoveFlagReset(s16 id, u16 flag)
{
    MasuData[MasuLayer][id].flag &= ~flag;
}

u32 MBMasuFlagGet(s16 id)
{
    return MasuData[MasuLayer][id].mAttr;
}

void MBMasuFlagSet(s16 id, u32 flag)
{
    MasuData[MasuLayer][id].mAttr |= flag;
}

void MBMasuFlagReset(s16 id, u32 flag)
{
    MasuData[MasuLayer][id].mAttr &= ~flag;
}

/* Compresses selected bits into consecutive low bits for board event attribute checks. */
u32 MBMasuEventValueGet(u32 outMask, u32 inMask)
{
    u32 bitIn;
    int i;
    u32 result;
    int bitOut;

    outMask &= inMask;
    result = 0;
    bitOut = bitIn = 1;
    for (i = 0; i < 32; i++) {
        if (inMask & bitIn) {
            if (outMask & bitIn) {
                result |= bitOut;
            }
            bitOut <<= 1;
        }
        bitIn <<= 1;
    }
    return result;
}

/* Expands consecutive selected bits back into their board attribute positions. */
u32 MBMasuEventBitGet(int outMask, u32 inMask)
{
    u32 bitIn;
    int i;
    int bitOut;
    u32 result;

    bitIn = bitOut = 1;
    result = 0;
    for (i = 0; i < 32; i++) {
        if (inMask & bitIn) {
            if (outMask & bitOut) {
                result |= bitIn;
            }
            bitOut <<= 1;
        }
        bitIn <<= 1;
    }
    return result;
}

int MBMasuTypeGet(s16 id)
{
    return MasuData[MasuLayer][id].type;
}

void MBMasuTypeSet(s16 id, int type)
{
    MasuData[MasuLayer][id].type = type;
}

/* Board setup calls this when replacing a space type; affected spaces lose their capsules. */
void MBMasuTypeChange(u16 oldType, u16 newType)
{
    int i;
    MASU *masuP = &MasuData[MasuLayer][1];

    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        if (masuP->type == oldType) {
            masuP->type = newType;
            MBMasuCapsuleSet(i + 1, MASU_NULL);
        }
    }
}

static MASUDISP MasuDispTbl[] = {
    { 0, FALSE },
    { 1, TRUE },
    { 2, TRUE },
    { 3, TRUE },
    { 4, TRUE },
    { 5, TRUE },
    { 6, TRUE },
    { 7, FALSE },
    { 8, FALSE },
    { 9, FALSE },
    { 10, FALSE },
    { 11, TRUE },
    { 12, FALSE },
};

/* Player and marker drawing code calls this to check whether this space type is shown. */
BOOL MBMasuDispCheck(s16 id)
{
    MASU *masuP = &MasuData[MasuLayer][id];
    int i;

    for (i = 0; i < 13; i++) {
        if (masuP->type == MasuDispTbl[i].type) {
            break;
        }
    }
    return MasuDispTbl[i].dispF;
}

/* Board initialization clears every board space's stored capsule assignment. */
void MBMasuCapsuleReset(void)
{
    int i;

    for (i = 0; i < MASU_MAX; i++) {
        GwSystem.masuCapsule[i] = MASU_NULL;
    }
}

int MBMasuCapsuleGet(s16 id)
{
    return MasuData[MasuLayer][id].capsuleNo;
}

/* Updates a space's capsule assignment in the system table and the active layer. */
void MBMasuCapsuleSet(s16 id, int capsuleNo)
{
    GwSystem.masuCapsule[id] = capsuleNo;
    MasuData[MasuLayer][id].capsuleNo = capsuleNo;
}

/* Player and board rendering code reads a space's world position through this accessor. */
void MBMasuPosGet(s16 id, HuVecF *pos)
{
    MASU *masuP = &MasuData[MasuLayer][id];

    if (!masuP->useMtxF) {
        *pos = masuP->pos;
    } else {
        pos->x = masuP->matrix[0][3];
        pos->y = masuP->matrix[1][3];
        pos->z = masuP->matrix[2][3];
    }
}

/* Board setup stores a space's world position before player movement and drawing. */
void MBMasuPosSet(s16 id, float x, float y, float z)
{
    MASU *masuP = &MasuData[MasuLayer][id];

    masuP->pos.x = x;
    masuP->pos.y = y;
    masuP->pos.z = z;
}

void MBMasuPosSetV(s16 id, HuVecF *pos)
{
    MBMasuPosSet(id, pos->x, pos->y, pos->z);
}

/* Player placement code gets a rotated point at a space corner for its movement position. */
void MBMasuCornerRotPosGet(s16 id, int cornerNo, HuVecF *pos)
{
    HuVecF posMasu;
    HuVecF posCorner;
    HuVecF rot;
    MASU *masuP;

    MBMasuCornerPosGet(id, cornerNo, &posCorner);
    masuP = &MasuData[MasuLayer][id];
    if (!masuP->useMtxF) {
        posMasu = masuP->pos;
    } else {
        posMasu.x = masuP->matrix[0][3];
        posMasu.y = masuP->matrix[1][3];
        posMasu.z = masuP->matrix[2][3];
    }
    MBMasuRotGet(id, &rot);
    pos->x = ((posCorner.x * MBCosDeg(rot.z)) + posMasu.x
        + (posCorner.y * MBSinDeg(rot.z)));
    pos->y = (posCorner.z * MBSinDeg(-rot.x))
        + (posMasu.y + (posCorner.x * MBSinDeg(rot.z))
        + (posCorner.y * (MBCosDeg(rot.x) * MBCosDeg(rot.z))));
    pos->z = ((posCorner.y * MBSinDeg(rot.x)) + posMasu.z
        + (posCorner.z * MBCosDeg(rot.x)));
}

#define MASU_CORNER_MAX 8

typedef struct MasuCorner_s {
    int no;
    int order;
} MASUCORNER;

/* Player placement code selects an open corner around a space, based on its connected links. */
void MBMasuCornerPosGet(s16 id, int cornerNo, HuVecF *pos)
{
    MASU *masuP = MBMasuGet(id);
    MASUCORNER cornerTbl[MASU_CORNER_MAX];
    s16 linkTbl[MASU_LINK_MAX * 2];
    int cornerNum[MASU_CORNER_MAX];
    HuVecF posMasu;
    HuVecF posLink;
    HuVecF linkDir;
    int i;
    int j;
    int linkNum;
    static int cornerNoTbl[MASU_CORNER_MAX] = {
        3, 1,
        7, 5,
        4, 2,
        0, 6,
    };

    for (linkNum = 0, i = 0; i < masuP->linkNum; i++) {
        s32 link = masuP->linkTbl[i];

        linkTbl[linkNum++] = link;
    }
    linkNum += MBMasuLinkSrcGet(id, &linkTbl[linkNum]);
    for (i = 0; i < MASU_CORNER_MAX; i++) {
        cornerNum[i] = 0;
    }
    {
        MASU *masuPosP = &MasuData[MasuLayer][id];

        if (!masuPosP->useMtxF) {
            posMasu = masuPosP->pos;
        } else {
            posMasu.x = masuPosP->matrix[0][3];
            posMasu.y = masuPosP->matrix[1][3];
            posMasu.z = masuPosP->matrix[2][3];
        }
    }
    for (i = 0; i < linkNum; i++) {
        s32 cornerIdx;
        s16 link = linkTbl[i];
        MASU *linkP = &MasuData[MasuLayer][link];
        float linkAngle;

        if (!linkP->useMtxF) {
            posLink = linkP->pos;
        } else {
            posLink.x = linkP->matrix[0][3];
            posLink.y = linkP->matrix[1][3];
            posLink.z = linkP->matrix[2][3];
        }
        VECSubtract(&posLink, &posMasu, &linkDir);
        linkAngle = (180.0*(atan2((-linkDir.z), linkDir.x) / M_PI));
        if (linkAngle < 0.0f) {
            linkAngle += 360.0f;
        }
        cornerIdx = (s16)((linkAngle + 22.5f) / 45.0f);
        cornerNum[cornerIdx]++;
    }
    for (i = 0; i < MASU_CORNER_MAX; i++) {
        cornerTbl[i].no = cornerNoTbl[i];
        cornerTbl[i].order = cornerNum[cornerTbl[i].no];
    }
    for (i = 0; i < MASU_CORNER_MAX - 1; i++) {
        for (j = i; j < MASU_CORNER_MAX; j++) {
            if (cornerTbl[j].order < cornerTbl[i].order) {
                MASUCORNER temp = cornerTbl[i];

                cornerTbl[i] = cornerTbl[j];
                cornerTbl[j] = temp;
            }
        }
    }
    pos->x = MBCosDeg((cornerTbl[cornerNo].no * 360.0f) / 8.0f) * 100.0f;
    pos->y = 0.0f;
    pos->z = -MBSinDeg((cornerTbl[cornerNo].no * 360.0f) / 8.0f) * 100.0f;
}

#undef MASU_CORNER_MAX

/* Player and rendering code reads a space's stored or matrix-derived rotation. */
void MBMasuRotGet(s16 id, HuVecF *rot)
{
    MASU *masuP = &MasuData[MasuLayer][id];

    if (masuP->useMtxF) {
        Hu3DMtxRotGet(masuP->matrix, rot);
    } else {
        *rot = masuP->rot;
    }
}

/* Board setup stores a space's rotation in degrees for later position and matrix queries. */
void MBMasuRotSet(s16 id, float x, float y, float z)
{
    MASU *masuP = &MasuData[MasuLayer][id];

    masuP->rot.x = x;
    masuP->rot.y = y;
    masuP->rot.z = z;
}

void MBMasuRotSetV(s16 id, HuVecF *rot)
{
    MBMasuRotSet(id, rot->x, rot->y, rot->z);
}

/* Rendering and player placement request the space transform as a 3 by 4 matrix. */
void MBMasuMtxGet(s16 id, Mtx matrix)
{
    MASU *masuP = &MasuData[MasuLayer][id];

    if (masuP->useMtxF) {
        PSMTXCopy(masuP->matrix, matrix);
    } else {
        Mtx rot;
        Mtx trans;

        mtxRot(rot, masuP->rot.x, masuP->rot.y, masuP->rot.z);
        PSMTXTrans(trans, masuP->pos.x, masuP->pos.y, masuP->pos.z);
        PSMTXConcat(trans, rot, matrix);
    }
}

/* Board setup installs an explicit transform, or clears it when passed NULL. */
void MBMasuMtxSet(s16 id, Mtx matrix)
{
    MASU *masuP = &MasuData[MasuLayer][id];

    if (matrix != NULL) {
        masuP->useMtxF = TRUE;
        PSMTXCopy(matrix, masuP->matrix);
    } else {
        masuP->useMtxF = FALSE;
    }
}

BOOL MBMasuDispGet(void)
{
    return MasuDispF;
}

void MBMasuDispSet(BOOL dispF)
{
    MasuDispF = dispF;
}

void MBMasuDispMoveSet(u16 attr)
{
    MasuDispMoveFlagMask[MasuLayer] |= attr;
}

void MBMasuDispMoveReset(u16 attr)
{
    MasuDispMoveFlagMask[MasuLayer] &= ~attr;
}

u16 MBMasuDispMoveGet(void)
{
    return MasuDispMoveFlagMask[MasuLayer];
}

void MBMasuDispFlagSet(u32 attr)
{
    MasuDispFlagMask[MasuLayer] |= attr;
}

void MBMasuDispFlagReset(u32 attr)
{
    MasuDispFlagMask[MasuLayer] &= ~attr;
}

u32 MBMasuDispFlagGet(void)
{
    return MasuDispFlagMask[MasuLayer];
}

/* Board event code toggles the shared model that draws the spaces. */
void MBMasuModelDispSet(BOOL dispF)
{
    if (dispF) {
        Hu3DModelAttrReset(MasuMdlId, 1);
    } else {
        Hu3DModelAttrSet(MasuMdlId, 1);
    }
}

/* Board setup marks whether the flower-skip flag (0x40) is clear for a space. */
void MBMasuFlowerSkipSet(s16 id, BOOL skipF)
{
    if (!skipF) {
        MasuData[MasuLayer][id].flag |= 0x40;
    } else {
        MasuData[MasuLayer][id].flag &= ~0x40;
    }
}

BOOL MBMasuFlowerSkipGet(s16 id)
{
    return (MasuData[MasuLayer][id].flag & 0x40) == 0;
}

/* Board path code reads one outgoing link from the space's authored link table. */
s16 MBMasuLinkGet(s16 id, int linkNo)
{
    MASU *masuP = &MasuData[MasuLayer][id];

    return masuP->linkTbl[linkNo];
}

/* Board path code reads the number of outgoing links authored for a space. */
s16 MBMasuLinkNumGet(s16 id)
{
    MASU *masuP = &MasuData[MasuLayer][id];

    return masuP->linkNum;
}

int MBMasuPathNoLoopCheck(s16 id, s16 *linkTbl)
{
    return MBMasuPathCheck(id, linkTbl, FALSE);
}

/* Returns hook links when enabled and the hook returns a positive count; otherwise returns
 * outgoing links not blocked by branch attributes. */
int MBMasuPathCheck(s16 id, s16 *linkTbl, BOOL hookF)
{
    MASU *masuP = &MasuData[MasuLayer][id];
    int linkNum;
    int i;

    if (MasuPathCheckHook != NULL && hookF) {
        if ((linkNum = MasuPathCheckHook(id, masuP->mAttr, linkTbl, hookF)) > 0) {
            return linkNum;
        }
    }
    linkNum = 0;
    for (i = 0; i < masuP->linkNum; i++) {
        MASU *linkMasuP = MBMasuGet(masuP->linkTbl[i]);

        if ((linkMasuP->flag & MBBranchMoveFlagGet()) != 0
            || (linkMasuP->mAttr & MBBranchFlagGet()) != 0) {
            continue;
        }
        if (linkTbl) {
            linkTbl[linkNum] = masuP->linkTbl[i];
        }
        linkNum++;
    }
    return linkNum;
}

/* Board path logic finds the first linked space carrying any requested attribute bit. */
s16 MBMasuMoveFlagFindLink(s16 id, u16 attr)
{
    MASU *masuP = &MasuData[MasuLayer][id];
    int i;

    for (i = 0; i < masuP->linkNum; i++) {
        MASU *linkMasuP = MBMasuGet(masuP->linkTbl[i]);

        if ((linkMasuP->flag & attr) != 0) {
            return masuP->linkTbl[i];
        }
    }
    return MASU_NULL;
}

/* Board path logic finds the first linked space whose masked attributes equal attr. */
s16 MBMasuMoveFlagMatchFindLink(s16 id, u16 attr, u16 mask)
{
    MASU *masuP = &MasuData[MasuLayer][id];
    int i;

    for (i = 0; i < masuP->linkNum; i++) {
        MASU *linkMasuP = MBMasuGet(masuP->linkTbl[i]);

        if (attr == (linkMasuP->flag & mask)) {
            return masuP->linkTbl[i];
        }
    }
    return MASU_NULL;
}

/* Board path logic finds the first linked space carrying any requested extended-attribute bit. */
s16 MBMasuFlagFindLink(s16 id, u32 attr)
{
    MASU *masuP = &MasuData[MasuLayer][id];
    int i;

    for (i = 0; i < masuP->linkNum; i++) {
        MASU *linkMasuP = MBMasuGet(masuP->linkTbl[i]);

        if ((linkMasuP->mAttr & attr) != 0) {
            return masuP->linkTbl[i];
        }
    }
    return MASU_NULL;
}

/* Board path logic finds the first linked space whose masked extended attributes equal attr. */
s16 MBMasuFlagMatchFindLink(s16 id, u32 attr, u32 mask)
{
    MASU *masuP = &MasuData[MasuLayer][id];
    int i;

    for (i = 0; i < masuP->linkNum; i++) {
        MASU *linkMasuP = MBMasuGet(masuP->linkTbl[i]);

        if (attr == (linkMasuP->mAttr & mask)) {
            return masuP->linkTbl[i];
        }
    }
    return MASU_NULL;
}

/* Board path logic finds the first linked space with the requested space type. */
s16 MBMasuTypeFindLink(s16 id, int type)
{
    MASU *masuP = &MasuData[MasuLayer][id];
    int i;

    for (i = 0; i < masuP->linkNum; i++) {
        MASU *linkMasuP = MBMasuGet(masuP->linkTbl[i]);

        if (linkMasuP->type == type) {
            return masuP->linkTbl[i];
        }
    }
    return MASU_NULL;
}

/* Board placement code lists spaces whose outgoing links point to id. */
s16 MBMasuLinkSrcGet(s16 id, s16 *linkTbl)
{
    MASU *masuP;
    int i;
    int j;
    int linkNum = 0;

    for (masuP = &MasuData[MasuLayer][1], i = 0;
         i < MasuNum[MasuLayer];
         i++, masuP++) {
        for (j = 0; j < masuP->linkNum; j++) {
            if (masuP->linkTbl[j] == id) {
                linkTbl[linkNum++] = i + 1;
            }
        }
    }
    return linkNum;
}

static BOOL MasuTypeCheck(int id, u32 type, u32 unused)
{
    return MBMasuTypeGet(id) == type;
}

static BOOL MasuMoveFlagCheck(int id, u32 attr, u32 unused)
{
    return MBMasuMoveFlagGet(id) & attr;
}

static BOOL MasuFlagCheck(int id, u32 attr, u32 unused)
{
    return MBMasuFlagGet(id) & attr;
}

static BOOL MasuMoveFlagMatchCheck(int id, u32 mask, u32 attr)
{
    return (MBMasuMoveFlagGet(id) & mask) == attr;
}

static BOOL MasuFlagMatchCheck(int id, u32 mask, u32 attr)
{
    return (MBMasuFlagGet(id) & mask) == attr;
}

static BOOL MasuIdCheck(int id, u32 targetId, u32 unused)
{
    return id == targetId;
}

/* Searches linked spaces for the nearest match, recording its path and distance with hidden
 * spaces counted according to dispF. */
static void MasuPathSearch(s16 id, MASUFINDCHECK check, u32 value, u32 mask,
    BOOL hookF, BOOL dispF)
{
    s16 linkTbl[MASU_LINK_MAX];
    s16 workNo = 0;
    s16 startId = id;
    int linkNo;
    int linkNum;
    int i;

    MasuPathNo = 0;
    MasuPathNum = 9999;
    MasuPathSearchResult = MASU_NULL;
    memset(PathSearchVisitF, 0, sizeof(PathSearchVisitF));
    MasuPathBufLen = 0;
    linkNo = 0;

    while (TRUE) {
        PathSearchVisitF[id] = TRUE;
        if (check(id, value, mask)) {
            if (dispF && id != startId && !MBMasuDispCheck(id)) {
                MasuPathNo++;
            }
            if (MasuPathNo < MasuPathNum) {
                MasuPathNum = MasuPathNo;
                MasuPathSearchResult = id;
                for (i = 0; i < workNo; i++) {
                    PathSearchResult[i] = PathSearchWorkBuf[i].id;
                }
                PathSearchResult[i] = id;
                MasuPathBufLen = workNo + 1;
            }
        } else {
            linkNum = MBMasuPathCheck(id, linkTbl, hookF);
            while (linkNo < linkNum) {
                if (!PathSearchVisitF[linkTbl[linkNo]]) {
                    break;
                }
                linkNo++;
            }
            if (linkNo < linkNum) {
                PathSearchWorkBuf[workNo].id = id;
                PathSearchWorkBuf[workNo].linkNo = linkNo + 1;
                workNo++;
                id = linkTbl[linkNo];
                linkNo = 0;
                if (!dispF) {
                    MasuPathNo++;
                } else if (MBMasuDispCheck(id)) {
                    MasuPathNo++;
                }
                continue;
            }
        }

        PathSearchVisitF[id] = FALSE;
        if (--workNo < 0) {
            break;
        }
        if (!dispF) {
            MasuPathNo--;
        } else if (MBMasuDispCheck(id)) {
            MasuPathNo--;
        }
        id = PathSearchWorkBuf[workNo].id;
        linkNo = PathSearchWorkBuf[workNo].linkNo;
    }
}

int MBMasuTypeSearch(s16 id, s16 type)
{
    MasuPathSearch(id, MasuTypeCheck, type, 0, FALSE, TRUE);
    return MasuPathNum;
}

int MBMasuTypeSearchEnd(s16 id, s16 type, BOOL hookF, BOOL dispF)
{
    MasuPathSearch(id, MasuTypeCheck, type, 0, hookF, dispF);
    return MasuPathNum;
}

int MBMasuMoveFlagSearch(s16 id, u16 attr)
{
    MasuPathSearch(id, MasuMoveFlagCheck, attr, 0, FALSE, TRUE);
    return MasuPathNum;
}

/* Measures the route to the first space whose selected flags equal attrValue. */
int MBMasuMoveFlagMatchSearch(s16 id, u16 attrValue, u16 attrMask)
{
    MasuPathSearch(id, MasuMoveFlagMatchCheck, attrValue, attrMask, FALSE, TRUE);
    return MasuPathNum;
}

/* Measures the route to the first space whose selected flag bits equal attrValue; hookF enables
 * link hooks and dispF controls hidden-space distance. */
int MBMasuMoveFlagSearchEnd(s16 id, u16 attrValue, u16 attrMask, BOOL hookF,
    BOOL dispF)
{
    MasuPathSearch(id, MasuMoveFlagMatchCheck, attrValue, attrMask, hookF, dispF);
    return MasuPathNum;
}

int MBMasuFlagSearch(s16 id, u32 attr)
{
    MasuPathSearch(id, MasuFlagCheck, attr, 0, FALSE, TRUE);
    return MasuPathNum;
}

/* Measures the route to the first space whose selected extended flags equal mAttrValue. */
int MBMasuFlagMatchSearch(s16 id, u32 mAttrValue, u32 mAttrMask)
{
    MasuPathSearch(id, MasuFlagMatchCheck, mAttrValue, mAttrMask, FALSE, TRUE);
    return MasuPathNum;
}

/* Measures the route to the first space whose selected extended-flag bits equal mAttrValue;
 * hookF enables link hooks and dispF controls hidden-space distance. */
int MBMasuFlagSearchEnd(s16 id, u32 mAttrValue, u32 mAttrMask, BOOL hookF,
    BOOL dispF)
{
    MasuPathSearch(id, MasuFlagMatchCheck, mAttrValue, mAttrMask, hookF, dispF);
    return MasuPathNum;
}

int MBMasuIdSearch(s16 id, s16 targetId)
{
    MasuPathSearch(id, MasuIdCheck, targetId, 0, FALSE, TRUE);
    return MasuPathNum;
}

int MBMasuIdSearchEnd(s16 id, s16 targetId, BOOL hookF, BOOL dispF)
{
    MasuPathSearch(id, MasuIdCheck, targetId, 0, hookF, dispF);
    return MasuPathNum;
}

s16 MBMasuTypeFindPath(s16 id, s16 type)
{
    return MBMasuTypeFindPathEnd(id, type, FALSE, TRUE);
}

/* Board events find a space of this type from id, or scan the current layer when id is negative. */
s16 MBMasuTypeFindPathEnd(s16 id, s16 type, BOOL hookF, BOOL dispF)
{
    int i;
    MASU *masuP;

    if (id >= 0) {
        MasuPathSearch(id, MasuTypeCheck, type, 0, hookF, dispF);
        return MasuPathSearchResult;
    }
    masuP = &MasuData[MasuLayer][1];
    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        if (masuP->type == type) {
            return i + 1;
        }
    }
    return MASU_NULL;
}

/* Board event and path code finds a space with attr, starting at id or scanning the layer. */
s16 MBMasuMoveFlagFindPath(s16 id, u16 attr)
{
    int i;
    MASU *masuP;

    if (id >= 0) {
        MasuPathSearch(id, MasuMoveFlagCheck, attr, 0, FALSE, TRUE);
        return MasuPathSearchResult;
    }
    masuP = &MasuData[MasuLayer][1];
    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        if (masuP->flag & attr) {
            return i + 1;
        }
    }
    return MASU_NULL;
}

/* Finds a flag match from id, or scans all spaces when id is negative. */
s16 MBMasuMoveFlagMatchFindPath(s16 id, u16 attrValue, u16 attrMask)
{
    return MBMasuMoveFlagMatchFindPathEnd(id, attrValue, attrMask, FALSE, TRUE);
}

/* Board events find a masked flag match from id, or scan the current layer when id is negative. */
s16 MBMasuMoveFlagMatchFindPathEnd(s16 id, u16 attrValue, u16 attrMask, BOOL hookF,
    BOOL dispF)
{
    int i;
    MASU *masuP;

    if (id >= 0) {
        /* Both search paths compare the requested value against the selected flag bits. */
        MasuPathSearch(id, MasuMoveFlagMatchCheck, attrValue, attrMask, hookF, dispF);
        return MasuPathSearchResult;
    }
    masuP = &MasuData[MasuLayer][1];
    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        if (attrValue == (masuP->flag & attrMask)) {
            return i + 1;
        }
    }
    return MASU_NULL;
}

/* Board event and path code finds a space with an extended attribute, starting at id or scanning
 * the layer. */
s16 MBMasuFlagFindPath(s16 id, u32 attr)
{
    int i;
    MASU *masuP;

    if (id >= 0) {
        MasuPathSearch(id, MasuFlagCheck, attr, 0, FALSE, TRUE);
        return MasuPathSearchResult;
    }
    masuP = &MasuData[MasuLayer][1];
    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        if (masuP->mAttr & attr) {
            return i + 1;
        }
    }
    return MASU_NULL;
}

/* Finds an extended-attribute match from id, or scans all spaces when id is negative. */
s16 MBMasuFlagMatchFindPath(s16 id, u32 mAttrValue, u32 mAttrMask)
{
    return MBMasuFlagMatchFindPathEnd(id, mAttrValue, mAttrMask, FALSE, TRUE);
}

/* Board events find a masked extended-attribute match from id, or scan the current layer when
 * id is negative. */
s16 MBMasuFlagMatchFindPathEnd(s16 id, u32 mAttrValue, u32 mAttrMask, BOOL hookF,
    BOOL dispF)
{
    int i;
    MASU *masuP;

    if (id >= 0) {
        /* Both search paths compare the requested value against the selected extended-flag bits. */
        MasuPathSearch(id, MasuFlagMatchCheck, mAttrValue, mAttrMask, hookF, dispF);
        return MasuPathSearchResult;
    }
    masuP = &MasuData[MasuLayer][1];
    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        if (mAttrValue == (masuP->mAttr & mAttrMask)) {
            return i + 1;
        }
    }
    return MASU_NULL;
}

/* Board events and menus collect IDs of every current-layer space with this type. */
int MBMasuTypeTblGet(s16 type, s16 *list)
{
    int i;
    int num = 0;
    MASU *masuP = &MasuData[MasuLayer][1];

    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        if (masuP->type == type) {
            if (list != NULL) {
                list[num] = i + 1;
            }
            num++;
        }
    }
    return num;
}

/* Board events collect current-layer space IDs whose flags contain any requested attribute bit. */
int MBMasuMoveFlagTblGet(u16 attr, s16 *list)
{
    int i;
    int num = 0;
    MASU *masuP = &MasuData[MasuLayer][1];

    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        if ((masuP->flag & attr) != 0) {
            if (list != NULL) {
                list[num] = i + 1;
            }
            num++;
        }
    }
    return num;
}

/* Board events collect current-layer space IDs whose masked flags equal the requested value. */
int MBMasuMoveFlagMatchTblGet(u16 attr, u16 mask, s16 *list)
{
    int i;
    int num = 0;
    MASU *masuP = &MasuData[MasuLayer][1];

    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        if (attr == (masuP->flag & mask)) {
            if (list != NULL) {
                list[num] = i + 1;
            }
            num++;
        }
    }
    return num;
}

/* Board events collect current-layer space IDs whose extended flags contain any requested bit. */
int MBMasuFlagTblGet(u32 attr, s16 *list)
{
    int i;
    int num = 0;
    MASU *masuP = &MasuData[MasuLayer][1];

    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        if ((masuP->mAttr & attr) != 0) {
            if (list != NULL) {
                list[num] = i + 1;
            }
            num++;
        }
    }
    return num;
}

/* Board events collect current-layer space IDs whose masked extended flags equal the value. */
int MBMasuFlagMatchTblGet(u32 attr, u32 mask, s16 *list)
{
    int i;
    int num = 0;
    MASU *masuP = &MasuData[MasuLayer][1];

    for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
        if (attr == (masuP->mAttr & mask)) {
            if (list != NULL) {
                list[num] = i + 1;
            }
            num++;
        }
    }
    return num;
}

int MBMasuTypePathTblGet(s16 id, s16 type, s16 *list)
{
    return MBMasuTypePathTblGetEnd(id, type, FALSE, TRUE, list);
}

int MBMasuTypePathTblGetEnd(s16 id, s16 type, BOOL hookF, BOOL dispF,
    s16 *list)
{
    MasuPathSearch(id, MasuTypeCheck, type, 0, hookF, dispF);
    memcpy(list, PathSearchResult, MasuPathBufLen * sizeof(s16));
    return MasuPathBufLen;
}

int MBMasuMoveFlagPathLenGet(s16 id, u16 attr, u32 unused)
{
    return MBMasuMoveFlagMatchPathLenGetEnd(id, attr, attr, FALSE, TRUE, unused);
}

/* Board event code counts spaces with these flags using the default path-search settings. */
int MBMasuMoveFlagMatchPathLenGet(s16 id, u16 attrValue, u16 attrMask, u32 unused)
{
    return MBMasuMoveFlagMatchPathLenGetEnd(id, attrValue, attrMask, FALSE, TRUE, unused);
}

/* Counts matches found by the attribute callback, with optional hook and display checks. */
int MBMasuMoveFlagMatchPathLenGetEnd(s16 id, u16 attrValue, u16 attrMask, BOOL hookF,
    BOOL dispF, u32 unused)
{
    MasuPathSearch(id, MasuMoveFlagMatchCheck, attrValue, attrMask, hookF, dispF);
    return MasuPathBufLen;
}

/* Board event code finds the first path match from id, or the first current-layer match when id
 * is negative. */
s16 MBMasuMoveFlagFindPath2(s16 id, u32 attr)
{
    s16 result;

    if (id >= 0) {
        MasuPathSearch(id, MasuFlagMatchCheck, attr, attr, FALSE, TRUE);
        result = MasuPathSearchResult;
    } else {
        MASU *masuP = &MasuData[MasuLayer][1];
        int i;

        for (i = 0; i < MasuNum[MasuLayer]; i++, masuP++) {
            if ((masuP->mAttr & attr) == attr) {
                result = i + 1;
                goto done;
            }
        }
        result = MASU_NULL;
    }
done:
    return result;
}

/* Board event code lists the path's extended-attribute matches from id. */
int MBMasuFlagPathTblGet(s16 id, u32 mAttrValue, u32 mAttrMask, s16 *list)
{
    return MBMasuFlagPathTblGetEnd(id, mAttrValue, mAttrMask, FALSE, TRUE, list);
}

/* Board events collect path IDs with these extended flags, optionally following link hooks and
 * counting visible spaces. */
int MBMasuFlagPathTblGetEnd(s16 id, u32 mAttrValue, u32 mAttrMask, BOOL hookF,
    BOOL dispF, s16 *list)
{
    MasuPathSearch(id, MasuFlagMatchCheck, mAttrValue, mAttrMask, hookF, dispF);
    memcpy(list, PathSearchResult, MasuPathBufLen * sizeof(s16));
    return MasuPathBufLen;
}

int MBMasuIdPathTblGet(s16 id, s16 targetId, s16 *list)
{
    return MBMasuIdPathTblGetEnd(id, targetId, FALSE, TRUE, list);
}

int MBMasuIdPathTblGetEnd(s16 id, s16 targetId, BOOL hookF, BOOL dispF,
    s16 *list)
{
    MasuPathSearch(id, MasuIdCheck, targetId, 0, hookF, dispF);
    memcpy(list, PathSearchResult, MasuPathBufLen * sizeof(s16));
    return MasuPathBufLen;
}

void MBMasuWalkPostHookSet(MASUEVENTHOOK hook)
{
    MasuWalkPostEventHook = hook;
}

void MBMasuWalkPreHookSet(MASUEVENTHOOK hook)
{
    MasuWalkPreEventHook = hook;
}

void MBMasuHatenaHookSet(MASUEVENTHOOK hook)
{
    MasuHatenaEventHook = hook;
}

void MBMasuPathCheckHookSet(MASUPATHCHECKHOOK hook)
{
    MasuPathCheckHook = hook;
}

/* Returns 1 for the player's or teammate's movement-mode capsule, -1 for another player's, and 0
 * when none applies. */
int MBMasuSelfCapsulePassCheck(int playerNo, s16 id)
{
    int capPlayerNo = MBCapsuleMasuPlayerGet(id);

    if (capPlayerNo < 0) {
        return 0;
    }
    if (MBCapsuleImageTypeGet(id) == 2) {
        if (capPlayerNo == playerNo
            || (GWTeamFGet() && capPlayerNo == MBPlayerGrpFind(playerNo))) {
            return 1;
        }
        return -1;
    }
    return 0;
}

/* Returns 1 for the player's or teammate's stop-mode capsule, -1 for another player's, and 0 when
 * none applies. */
int MBMasuSelfCapsuleLandCheck(int playerNo, s16 id)
{
    int capPlayerNo = MBCapsuleMasuPlayerGet(id);

    if (capPlayerNo < 0) {
        return 0;
    }
    if (MBCapsuleImageTypeGet(id) == 1) {
        if (capPlayerNo == playerNo
            || (GWTeamFGet() && capPlayerNo == MBPlayerGrpFind(playerNo))) {
            return 1;
        }
        return -1;
    }
    return 0;
}

/* Maps a space type to the color pattern its next-space marker uses; -1 ends the table. */
static int MasuNextTypeGet(s16 id)
{
    int typeTbl[][2] = {
        { 1, 1 },
        { 2, 2 },
        { 4, 2 },
        { 6, 1 },
        { 3, 3 },
        { 5, 3 },
        { 8, 3 },
        { 11, 3 },
        { -1, -1 },
    };
    int type;
    int masuType;
    int i;

    if (MBCapsuleImageTypeGet(id) == 1) {
        return 4;
    }
    masuType = MasuData[MasuLayer][id].type;
    type = masuType;
    for (i = 0; typeTbl[i][0] >= 0; i++) {
        if (type == typeTbl[i][0]) {
            break;
        }
    }
    if (typeTbl[i][0] < 0) {
        return 0;
    }
    return typeTbl[i][1];
}

/* After a player reaches a space, colors their status panel for the space and capsule they
 * occupy. */
void MBMasuCapsuleLandExec(int playerNo)
{
    int colorTbl[][2] = {
        { 1, 1 },
        { 2, 2 },
        { 4, 2 },
        { 6, 1 },
        { 3, 3 },
        { 5, 3 },
        { 8, 3 },
        { 11, 3 },
        { -1, -1 },
    };
    int type;
    BOOL partyF;
    int color;
    s16 id;
    int capResult;
    int i;
    int masuType;
    int grp;
    int grp2;

    partyF = GwSystem.partyF;
    if (!partyF) {
        return;
    }
    id = GwPlayer[playerNo].masuId;
    capResult = MBMasuSelfCapsuleLandCheck(playerNo, id);
    if (capResult == 0) {
        masuType = MasuData[MasuLayer][id].type;
        type = masuType;
        for (i = 0; colorTbl[i][0] >= 0; i++) {
            if (type == colorTbl[i][0]) {
                break;
            }
        }
        if (colorTbl[i][0] < 0) {
            grp = GwPlayer[playerNo].grp;
            MBStatusColorSet(grp, 0);
            return;
        }
        color = colorTbl[i][1];
    } else {
        if (capResult > 0) {
            color = 4;
        } else {
            color = 4;
        }
    }
    grp2 = GwPlayer[playerNo].grp;
    MBStatusColorSet(grp2, color);
}

void MBMasuCapsuleDispSet(BOOL dispF)
{
    MasuCapsuleDispF = dispF;
}

void MBMasuCapsuleFadeOnSet(BOOL fadeF)
{
    MasuCapsuleFadeOnF = fadeF;
}

/* Board initialization clears the player's accumulated counts for every prize space type. */
void MBMasuPrizeReset(int playerNo)
{
    GwPlayer[playerNo].blueMasuNum = 0;
    GwPlayer[playerNo].redMasuNum = 0;
    GwPlayer[playerNo].unk1E = 0;
    GwPlayer[playerNo].hatenaMasuNum = 0;
    GwPlayer[playerNo].koopaMasuNum = 0;
    GwPlayer[playerNo].duelMasuNum = 0;
    GwPlayer[playerNo].donkeyMasuNum = 0;
    GwPlayer[playerNo].micMasuNum = 0;
}

static inline void MasuPlayerNextSet(int playerNo, int id)
{
    MBPlayerWorkGet(playerNo)->masuNext = id;
}

/* For a computer player's mushroom roll, randomly skips half the time; otherwise chooses a
 * reachable special space, then an owned stop capsule, stores it as next, and returns distance
 * minus one (or 9 if none). */
int MBMasuPKinokoValueGet(int playerNo, s16 id)
{
    s16 linkTbl[MASU_LINK_MAX];
    u8 resultVisit[MASU_MAX];
    u8 candidateTbl[MASU_MAX];
    MASUPKINOKORESULT resultTbl[MASU_MAX];
    int linkNo;
    s16 workNo;
    s16 startId;
    s16 resultNum;
    s16 candidateNum;
    int linkNum;
    int type;
    int i;
    int candidateNo;
    int grp;

    workNo = 0;
    startId = id;
    resultNum = 0;
    candidateNum = 0;
    if (MBRandMod(100) < 50) {
        return 9;
    }

    grp = MasuPlayerGrpGet(playerNo);
    MasuPathNo = 0;
    MasuPathNum = 9999;
    MasuPathSearchResult = MASU_NULL;
    memset(PathSearchVisitF, 0, sizeof(PathSearchVisitF));
    memset(resultVisit, 0, sizeof(resultVisit));
    resultVisit[id] = TRUE;
    MasuPathBufLen = 0;
    linkNo = 0;

    while (TRUE) {
        PathSearchVisitF[id] = TRUE;
        if (MasuPathNo <= 10) {
            linkNum = MBMasuPathCheck(id, linkTbl, FALSE);
            while (linkNo < linkNum) {
                if (!PathSearchVisitF[linkTbl[linkNo]]) {
                    break;
                }
                linkNo++;
            }
            if (linkNo < linkNum) {
                PathSearchWorkBuf[workNo].id = id;
                PathSearchWorkBuf[workNo].linkNo = linkNo + 1;
                workNo++;
                if (MBMasuDispCheck(id)) {
                    if (!resultVisit[id]) {
                        resultTbl[resultNum].id = id;
                        resultTbl[resultNum].step = MasuPathNo;
                        resultNum++;
                        resultVisit[id] = TRUE;
                    } else if (resultNum != 0) {
                        for (i = 0; i < resultNum; i++) {
                            if (id == resultTbl[i].id) {
                                break;
                            }
                        }
                        if (resultTbl[i].step > MasuPathNo) {
                            resultTbl[i].step = MasuPathNo;
                        }
                    }
                }
                id = linkTbl[linkNo];
                linkNo = 0;
                if (MBMasuDispCheck(id)) {
                    MasuPathNo++;
                }
                continue;
            }
        }

        PathSearchVisitF[id] = FALSE;
        workNo--;
        if (workNo < 0) {
            break;
        }
        if (MBMasuDispCheck(id)) {
            MasuPathNo--;
        }
        id = PathSearchWorkBuf[workNo].id;
        linkNo = PathSearchWorkBuf[workNo].linkNo;
    }

    for (i = 0; i < resultNum; i++) {
        type = MBMasuTypeGet(resultTbl[i].id);
        if (type == 3 || type == 5 || type == 6) {
            candidateTbl[candidateNum++] = i;
        }
    }
    if (candidateNum == 0) {
        for (i = 0; i < resultNum; i++) {
            if (MBCapsuleMasuPlayerNoGet(resultTbl[i].id) == grp
                && MBCapsuleImageTypeGet(resultTbl[i].id) == 1) {
                candidateTbl[candidateNum++] = i;
            }
        }
    }
    if (candidateNum == 0) {
        return 9;
    }

    candidateNo = MBRandMod(candidateNum);
    MasuPlayerNextSet(playerNo, resultTbl[candidateTbl[candidateNo]].id);
    return resultTbl[candidateTbl[candidateNo]].step - 1;
}

int fn_8017E8CC(void)
{
    return 0;
}
