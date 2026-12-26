/* Board coin and star models, collect sparkles, floating +/- displays and coin rain. */
#include "dolphin.h"
#include "string.h"
#include "humath.h"

#include "game/board/coin.h"
#include "game/board/effect.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"

int abs(int);

/* Board engine functions used here; no shared board headers cover them yet. */
extern OMOBJMAN *MBObjMan;
extern HUPROCESS *MBMainProc;
extern s32 MBPlayerNum;
extern s32 MBPlayerTurnNum;

int MBBoardDataNumGet(int dataNum);
s16 MBModelCreate(int dataNum, const int *motFileTbl, BOOL animOffF);
void MBModelKill(s16 modelId);
void MBModelDispSet(s16 modelId, BOOL dispF);
s16 MBModelIDGet(s16 modelId);
void MBModelAlphaSet(s16 modelId, u8 alpha);
void MBMotionSet(s16 modelId, int motNo, u32 attr);
void MBMotionTimeSet(s16 modelId, float time);
void MBMotionSpeedSet(s16 modelId, float speed);
void MBEffectKill(s16 effId);
int MBAudFXPlay(s16 seId);
int MBAudFXPosPlay(int seId, HuVecF *pos);
BOOL MBKillCheck(void);
u32 MBRandMod(u32 range);
void *MBMalloc(int size);
float MBSinDeg(float deg);
float MBCosDeg(float deg);
void MBCameraRotGet(HuVecF *rot);
void MB3Dto2D(HuVecF *pos, HuVecF *pos2D);
void MB2Dto3D(HuVecF *pos2D, HuVecF *pos);
void MBMtxScaleRotXDeg(Mtx mtx, HuVecF *scale, float rotX);
void MBMtxRotYDeg(Mtx mtx, float rotY);
void MBMtxRotZDeg(Mtx mtx, float rotZ);
void MBPlayerPosGet(int playerNo, HuVecF *pos);
BOOL MBPlayerDispGet(int playerNo);
int MBPlayerCoinGet(int playerNo);
int MBPlayerStarGet(int playerNo);
void MBPlayerCoinAdd(int playerNo, int num);
void MBPlayerStarAdd(int playerNo, int num);
s16 MBPlayerGrpCoinGet(int grpNo);
s16 MBPlayerGrpStarGet(int grpNo);
void MBPlayerGrpCoinSet(int grpNo, int num);
void MBPlayerGrpStarSet(int grpNo, int num);
int MBPlayerGrpPlayerGet(int grpNo);
int MBPlayerGrpPlayerGetOther(int grpNo);

#define COIN_MODEL_MAX 16
#define COIN_MODEL_DIGIT 4
#define COIN_BANK_MAX 64
#define COIN_BANK_SIZE 64
#define COIN_EFF_MAX 64
#define COIN_DISP_MAX 18
#define COIN_RAIN_MAX 256

#define COIN_ID_MASK 0xFFF
#define COIN_ID_BASE 0x4000

#define COIN_ATTR_USED (1 << 0)
#define COIN_ATTR_KIND_SHIFT 16
#define COIN_ATTR_KIND_MASK (15 << COIN_ATTR_KIND_SHIFT)
#define COIN_ATTR_DISP (1 << 20)
#define COIN_ATTR_LAYERHOOK (1 << 21)

#define COIN_KIND_RED 0
#define COIN_KIND_COIN 1
#define COIN_KIND_STAR 2
#define COIN_KIND_STAR2 3

#define COINDISP_MODE_ON 0
#define COINDISP_MODE_MAIN 1
#define COINDISP_MODE_OFF 3

#define RANDF() ((float)MBRandMod(0x10000000) * (1.0f / 268435456.0f))

/* One 64-slot bank of coin model instances; size 0x1144. */
typedef struct CoinBank_s {
    /* 0x000 */ int count;
    /* 0x004 */ int attr[COIN_BANK_SIZE];
    /* 0x104 */ s8 motNo[COIN_BANK_SIZE];
    /* 0x144 */ MBCOINOBJ obj[COIN_BANK_SIZE];
} COINBANK;

typedef struct CoinMdlData_s {
    /* 0x00 */ int hookModelId[3];
    /* 0x0C */ s16 modelId[COIN_MODEL_MAX];
    /* 0x2C */ HSF_OBJECT *modelObj[COIN_MODEL_MAX];
    /* 0x6C */ COINBANK *bank[COIN_BANK_MAX];
    /* 0x16C */ int unusedNo;
} COINMDLDATA;

typedef struct CoinEffData_s {
    /* 0x00 */ HuVecF pos;
    /* 0x0C */ s16 modelId;
    /* 0x0E */ s16 count;
} COINEFFDATA;

/* Lives in OMOBJ.work, starting at 0x4C. */
typedef struct CoinDispWork_s {
    /* 0x00 */ u8 killF : 1;
    /* 0x00 */ u8 signF : 1;
    /* 0x00 */ u8 starF : 1;
    /* 0x00 */ u8 mode : 3;
    /* 0x00 */ u8 pad : 2;
    /* 0x01 */ u8 modelNum;
    /* 0x02 */ s16 no;
    /* 0x04 */ u16 id;
    /* 0x06 */ u16 delay;
    /* 0x08 */ u16 time;
    /* 0x0A */ u16 maxTime;
} COINDISPWORK;

typedef struct CoinDispModel_s {
    /* 0x00 */ HuVecF pos;
    /* 0x0C */ HuVecF scale;
    /* 0x18 */ float rotY;
} COINDISPMODEL;

/* Lives in MBCOINOBJ.work. */
typedef struct CoinRainWork_s {
    /* 0x00 */ u8 starF : 1;
    /* 0x00 */ u8 lossF : 1;
    /* 0x00 */ u8 applyF : 1;
    /* 0x00 */ u8 pad : 5;
    /* 0x01 */ u8 playerNo;
    /* 0x02 */ u8 time;
    /* 0x03 */ u8 maxTime;
    /* 0x04 */ float rotXStep;
    /* 0x08 */ float rotYStep;
    /* 0x0C */ HuVecF vel;
} COINRAINWORK;

static void CoinInit(void);
static void CoinClose(void);
static void CoinDraw(HU3D_MODEL *modelP, Mtx *mtxP);
static void CoinLayerHook(s16 layerNo);
static void CoinMdlProc(void);
static void CoinEffCreate(HuVecF *pos);
static void CoinParticleCreate(int no, HuVecF *pos);
static void CoinParticleHook(HU3D_MODEL *modelP, MBEFFECT *particleP, Mtx mtx);
static void CoinDispCreate(OMOBJ *obj, int coinNum);
static void CoinDispExec(OMOBJ *obj);
static void CoinDispModelUpdate(OMOBJ *obj);
static void CoinDispOn(OMOBJ *obj);
static void CoinDispMain(OMOBJ *obj);
static void CoinDispOff(OMOBJ *obj);
static void CoinDispModelKill(OMOBJ *obj);
static void CoinRainExec(int type, int *addNum, int *grpNum, int fastF, int rainF, int unused);
static void CoinRainCoinCreate(s16 *buf, int playerNo, int type, int lossF, int applyF);
static int CoinRainCoinUpdate(s16 *buf);
static void CoinRainObjCreate(s16 *buf);
static void CoinRainObjUpdate(OMOBJ *obj);

static OMOBJ *CoinDispObj[COIN_DISP_MAX];
static COINEFFDATA CoinEffData[COIN_EFF_MAX];
static COINMDLDATA CoinMdlData;

static int CoinMdlFileTbl[COIN_MODEL_MAX] = {
    0x80003, 0x80004, 0x80005, 0x80005, 0x8000B, 0x8000C, 0x8000D, 0x8000E,
    0x8000F, 0x80010, 0x80011, 0x80012, 0x80013, 0x80014, 0x80015, 0x80016,
};

static char *CoinMdlObjTbl[COIN_MODEL_MAX] = {
    "Rcoin-coin", "coin", NULL, "g037m1-pstar",
    "main_num-no_0", "main_num-no_1", "main_num-no_2", "main_num-no_3",
    "main_num-no_4", "main_num-no_5", "main_num-no_6", "main_num-no_7",
    "main_num-no_8", "main_num-no_9", "plus", "minus",
};

/* Sparkle colors (r, g, b, a); the second table is the fade-out tint. */
static GXColor CoinEffColorTbl[4] = {
    { 180, 180, 32, 180 },
    { 0, 32, 180, 180 },
    { 0, 180, 32, 180 },
    { 180, 32, 32, 180 },
};

static GXColor CoinEffColor2Tbl[4] = {
    { 220, 220, 180, 180 },
    { 180, 180, 220, 180 },
    { 180, 220, 180, 180 },
    { 220, 180, 180, 180 },
};

static u8 CoinEffColorNoTbl[16] = {
    0, 1, 0, 1, 0, 1, 0, 1,
    0, 0, 2, 3, 2, 3, 2, 3,
};

static u8 CoinEffBankTbl[32] = {
    2, 2, 2, 2, 2, 3, 3, 3,
    2, 2, 2, 2, 2, 3, 3, 3,
    2, 2, 2, 2, 2, 3, 3, 3,
    2, 3, 2, 3, 2, 3, 0, 1,
};

/* Indexed by type * 2 + sign: gain and loss cues for coin and star displays. */
static int CoinDispSeIdTbl[2][2] = { { 28, 29 }, { 9, 10 } };

/* Indexed by type: gain cue, loss cue (at +2) and final cue (at +4); -1 is silent. */
static int CoinRainSeIdTbl[3][2] = { { 2, -1 }, { 3, -1 }, { 4, -1 } };

/* Spawn offset above the player, indexed by [lossF][type]. */
static HuVecF CoinRainOfsTbl[2][2] = {
    { { 0.0f, 435.0f, 0.0f }, { 0.0f, 435.0f, 0.0f } },
    { { 0.0f, 75.0f, 0.0f }, { 0.0f, 75.0f, 0.0f } },
};

/* Indexed by [lossF][type]. */
static u8 CoinRainMaxTimeTbl[4][2] = { { 15, 15 }, { 25, 25 }, { 0, 0 }, { 0, 0 } };

static u16 CoinDispUnusedNo;
static u16 CoinDispNum;
static HUPROCESS *CoinMdlProcP;
static int Coin1MdlId;
static int Coin0MdlId;

/* Copy a vector with a double and a float load/store pair. */
static inline void CoinVecCopy(register const HuVecF *src, register HuVecF *dst)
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

/* Write a world position into the translation column of a model matrix. */
#define CoinMtxTranslationSet(matrix, position) do { \
    register MtxPtr coinMatrixPtr = (matrix); \
    register const HuVecF *coinPositionPtr = (position); \
    asm { \
        lfs fp4, 0(coinPositionPtr); \
        lfs fp5, 4(coinPositionPtr); \
        lfs fp6, 8(coinPositionPtr); \
        stfs fp4, 12(coinMatrixPtr); \
        stfs fp5, 28(coinMatrixPtr); \
        stfs fp6, 44(coinMatrixPtr); \
    } \
} while (0)

/* Board startup: load the two sparkle-source coin models, the shared models and the maintenance process. */
void MBCoinInit(void)
{
    s16 redCoinId;
    s16 coinId;

    memset(CoinDispObj, 0, sizeof(CoinDispObj));
    CoinDispNum = 1;
    memset(CoinEffData, 0, sizeof(CoinEffData));
    redCoinId = MBModelCreate(MBBoardDataNumGet(0x80003), NULL, TRUE);
    Coin0MdlId = redCoinId;
    coinId = MBModelCreate(MBBoardDataNumGet(0x80004), NULL, TRUE);
    Coin1MdlId = coinId;
    MBModelDispSet(Coin0MdlId, FALSE);
    MBModelDispSet(Coin1MdlId, FALSE);
    CoinInit();
    CoinMdlProcP = HuPrcChildCreate(CoinMdlProc, 0x200E, 0x2000, 0, MBMainProc);
}

/* Board shutdown: release the shared models, sparkles and the maintenance process. */
void MBCoinClose(void)
{
    int i;

    CoinClose();
    for (i = 0; i < COIN_EFF_MAX; i++) {
        if (CoinEffData[i].modelId > 0) {
            MBEffectKill(CoinEffData[i].modelId);
            CoinEffData[i].modelId = 0;
        }
    }
    if (Coin0MdlId > 0) {
        MBModelKill(Coin0MdlId);
        Coin0MdlId = 0;
    }
    if (Coin1MdlId > 0) {
        MBModelKill(Coin1MdlId);
        Coin1MdlId = 0;
    }
    HuPrcKill(CoinMdlProcP);
}

/* Load the shared coin, star, digit and sign models and register the draw hooks. */
static void CoinInit(void)
{
    int i;
    int modelId;
    int hsfId;

    for (i = 0; i < COIN_MODEL_MAX; i++) {
        modelId = MBModelCreate(MBBoardDataNumGet(CoinMdlFileTbl[i]), NULL, FALSE);
        CoinMdlData.modelId[i] = modelId;
        Hu3DData[MBModelIDGet(modelId)].hiliteIdx = 1;
        CoinMdlData.modelObj[i] = NULL;
        if (CoinMdlObjTbl[i]) {
            CoinMdlData.modelObj[i] = Hu3DModelObjPtrGet(MBModelIDGet(modelId), CoinMdlObjTbl[i]);
        }
        MBModelDispSet(modelId, FALSE);
        if (i >= COIN_MODEL_DIGIT) {
            MBMotionSet(modelId, 0, 0);
            MBMotionTimeSet(modelId, 0.5f);
            MBMotionSpeedSet(modelId, 0.0f);
            hsfId = MBModelIDGet(modelId);
            Hu3DMotionExec(hsfId, Hu3DData[hsfId].motId, 0.0f, FALSE);
        }
    }
    for (i = 0; i < COIN_BANK_MAX; i++) {
        CoinMdlData.bank[i] = NULL;
    }
    CoinMdlData.hookModelId[0] = Hu3DHookFuncCreate(CoinDraw);
    Hu3DModelCameraSet(CoinMdlData.hookModelId[0], 1);
    Hu3DModelLayerSet(CoinMdlData.hookModelId[0], 5);
    CoinMdlData.hookModelId[1] = Hu3DHookFuncCreate(CoinDraw);
    Hu3DModelCameraSet(CoinMdlData.hookModelId[1], 2);
    Hu3DModelLayerSet(CoinMdlData.hookModelId[1], 5);
    CoinMdlData.hookModelId[2] = Hu3DHookFuncCreate(CoinDraw);
    Hu3DModelCameraSet(CoinMdlData.hookModelId[2], 4);
    Hu3DModelLayerSet(CoinMdlData.hookModelId[2], 0);
    Hu3DCameraLayerHookSet(1, 5, CoinLayerHook);
    Hu3DCameraLayerHookSet(2, 5, CoinLayerHook);
}

static void CoinClose(void)
{
    int i;
    COINBANK *bankP;

    Hu3DModelKill(CoinMdlData.hookModelId[0]);
    CoinMdlData.hookModelId[0] = -1;
    Hu3DModelKill(CoinMdlData.hookModelId[1]);
    CoinMdlData.hookModelId[1] = -1;
    Hu3DModelKill(CoinMdlData.hookModelId[2]);
    CoinMdlData.hookModelId[2] = -1;
    Hu3DCameraLayerHookSet(1, 5, CoinLayerHook);
    Hu3DCameraLayerHookSet(2, 5, CoinLayerHook);
    for (i = 0; i < COIN_BANK_MAX; i++) {
        if (CoinMdlData.bank[i] != NULL) {
            bankP = CoinMdlData.bank[i];
            HuMemDirectFree(bankP);
            CoinMdlData.bank[i] = NULL;
        }
    }
    for (i = 0; i < COIN_MODEL_MAX; i++) {
        MBModelKill(CoinMdlData.modelId[i]);
        CoinMdlData.modelId[i] = 0;
    }
}

/* Camera hook: draw every visible coin slot that is not handled by the layer hook. */
static void CoinDraw(HU3D_MODEL *modelP, Mtx *mtxP)
{
    Mtx mtx;
    MBCOINOBJ *objP;
    int alpha[COIN_MODEL_MAX];
    int motNo[COIN_MODEL_MAX];
    int modelId[COIN_MODEL_MAX];
    HU3D_MODEL *modelData[COIN_MODEL_MAX];
    int i;
    COINBANK **bankPP;
    int *attrP;
    int objNo;
    int kind;
    int alphaVal;
    int mot;
    int cameraBit = (u16)modelP->cameraBit;
    float motTimeTbl[3] = { 0.5f, 1.5f, 2.5f };

    Hu3DModelObjDrawInit();
    for (i = 0; i < COIN_MODEL_MAX; i++) {
        alpha[i] = -1;
        motNo[i] = -1;
        modelId[i] = MBModelIDGet(CoinMdlData.modelId[i]);
        modelData[i] = &Hu3DData[modelId[i]];
    }
    bankPP = &CoinMdlData.bank[0];
    for (i = 0; i < COIN_BANK_MAX; i++, bankPP++) {
        if (*bankPP == NULL || (*bankPP)->count == 0) {
            continue;
        }
        attrP = &(*bankPP)->attr[0];
        for (objNo = 0; objNo < COIN_BANK_SIZE; objNo++, attrP++) {
            if (*attrP == 0 || (*attrP & cameraBit) == 0 || (*attrP & COIN_ATTR_DISP) == 0
                || (*attrP & COIN_ATTR_LAYERHOOK) != 0) {
                continue;
            }
            objP = &(*bankPP)->obj[objNo];
            if (objP->alpha <= 0.0f || objP->scale.x == 0.0f || objP->scale.y == 0.0f
                || objP->scale.z == 0.0f) {
                continue;
            }
            if (objP->rot.x != 0.0f) {
                MBMtxScaleRotXDeg(mtx, &objP->scale, objP->rot.x);
            } else {
                PSMTXScale(mtx, objP->scale.x, objP->scale.y, objP->scale.z);
            }
            if (objP->rot.y != 0.0f) {
                MBMtxRotYDeg(mtx, objP->rot.y);
            }
            if (objP->rot.z != 0.0f) {
                MBMtxRotZDeg(mtx, objP->rot.z);
            }
            CoinMtxTranslationSet(mtx, &objP->pos);
            PSMTXConcat(*mtxP, mtx, mtx);
            kind = (*attrP & COIN_ATTR_KIND_MASK) >> COIN_ATTR_KIND_SHIFT;
            alphaVal = 255.0f * objP->alpha;
            if (alphaVal != alpha[kind]) {
                alpha[kind] = alphaVal;
                MBModelAlphaSet(CoinMdlData.modelId[kind], alphaVal);
            }
            if (kind >= COIN_MODEL_DIGIT) {
                mot = (*bankPP)->motNo[objNo];
                if (mot != motNo[kind]) {
                    motNo[kind] = mot;
                    Hu3DMotionExec(modelId[kind], modelData[kind]->motId, motTimeTbl[mot], FALSE);
                }
            }
            Hu3DModelObjPtrDraw(modelId[kind], CoinMdlData.modelObj[kind], mtx);
        }
    }
}

/* Layer hook: draw the slots flagged for immediate drawing (whole models such as the star). */
static void CoinLayerHook(s16 layerNo)
{
    Mtx mtx;
    MBCOINOBJ *objP;
    int alpha[COIN_MODEL_MAX];
    int motNo[COIN_MODEL_MAX];
    int modelId[COIN_MODEL_MAX];
    COINBANK **bankPP;
    int *attrP;
    int kind;
    int objNo;
    int alphaVal;
    int i;
    int cameraBit = (u16)Hu3DCameraBit;
    float motTimeTbl[3] = { 0.5f, 1.5f, 2.5f };

    if ((cameraBit & 3) == 0) {
        return;
    }
    for (i = 0; i < COIN_MODEL_MAX; i++) {
        alpha[i] = -1;
        motNo[i] = -1;
        modelId[i] = MBModelIDGet(CoinMdlData.modelId[i]);
    }
    bankPP = &CoinMdlData.bank[0];
    for (i = 0; i < COIN_BANK_MAX; i++, bankPP++) {
        if (*bankPP == NULL || (*bankPP)->count == 0) {
            continue;
        }
        attrP = &(*bankPP)->attr[0];
        for (objNo = 0; objNo < COIN_BANK_SIZE; objNo++, attrP++) {
            if (*attrP == 0 || (*attrP & COIN_ATTR_LAYERHOOK) == 0 || (*attrP & cameraBit) == 0
                || (*attrP & COIN_ATTR_DISP) == 0) {
                continue;
            }
            objP = &(*bankPP)->obj[objNo];
            if (objP->alpha <= 0.0f || objP->scale.x == 0.0f || objP->scale.y == 0.0f
                || objP->scale.z == 0.0f) {
                continue;
            }
            Hu3DModelImmDrawInit();
            if (objP->rot.x != 0.0f) {
                MBMtxScaleRotXDeg(mtx, &objP->scale, objP->rot.x);
            } else {
                PSMTXScale(mtx, objP->scale.x, objP->scale.y, objP->scale.z);
            }
            if (objP->rot.y != 0.0f) {
                MBMtxRotYDeg(mtx, objP->rot.y);
            }
            if (objP->rot.z != 0.0f) {
                MBMtxRotZDeg(mtx, objP->rot.z);
            }
            CoinMtxTranslationSet(mtx, &objP->pos);
            PSMTXConcat(Hu3DCameraMtx, mtx, mtx);
            kind = (*attrP & COIN_ATTR_KIND_MASK) >> COIN_ATTR_KIND_SHIFT;
            alphaVal = 255.0f * objP->alpha;
            if (alphaVal != alpha[kind]) {
                alpha[kind] = alphaVal;
                MBModelAlphaSet(CoinMdlData.modelId[kind], alphaVal);
            }
            Hu3DModelScaleSetV(modelId[kind], &objP->scale);
            Hu3DModelImmDraw(modelId[kind], mtx);
            Hu3DModelImmDrawEnd();
        }
    }
}

/* Allocate a bank with the board overlay's memory tag. */
static inline void *CoinBankAlloc(void)
{
    return HuMemDirectMallocNum(HEAP_HEAP, sizeof(COINBANK), 0x10000000);
}

/* Start a new bank with every slot unused and at its default motion. */
static inline COINBANK *CoinBankCreate(void)
{
    COINBANK *bankP;

    bankP = CoinBankAlloc();
    bankP->count = 0;
    memset(bankP->attr, 0, sizeof(bankP->attr));
    memset(bankP->motNo, 0, sizeof(bankP->motNo));
    return bankP;
}

/* Find (or allocate) a bank with a free slot, claim a slot and return its encoded ID. */
static inline s16 CoinSlotCreate(int kind)
{
    COINBANK *bankP;
    int bankNo;
    int *attrP;
    MBCOINOBJ *objP;
    int objNo;

    for (bankNo = 0; bankNo < COIN_BANK_MAX; bankNo++) {
        if (CoinMdlData.bank[bankNo] != NULL) {
            if (CoinMdlData.bank[bankNo]->count < COIN_BANK_SIZE) {
                break;
            }
        } else {
            CoinMdlData.bank[bankNo] = CoinBankCreate();
            break;
        }
    }
    bankP = CoinMdlData.bank[bankNo];
    for (attrP = &bankP->attr[0], objNo = 0; objNo < COIN_BANK_SIZE; objNo++, attrP++) {
        if (*attrP == 0) {
            break;
        }
    }
    bankP->count++;
    *attrP = (kind << COIN_ATTR_KIND_SHIFT) | COIN_ATTR_USED | COIN_ATTR_DISP;
    if (kind == COIN_KIND_STAR) {
        *attrP |= COIN_ATTR_LAYERHOOK;
    }
    bankP->motNo[objNo] = 0;
    objP = &bankP->obj[objNo];
    memset(objP, 0, sizeof(MBCOINOBJ));
    objP->scale.x = objP->scale.y = objP->scale.z = 1.0f;
    objP->alpha = 1.0f;
    objNo |= (bankNo << 6) | COIN_ID_BASE;
    return objNo;
}

/* Red coin slot. */
s16 MBCoinObjCreate(void)
{
    return CoinSlotCreate(COIN_KIND_RED);
}

/* Gold coin slot. */
s16 MBCoinObjCreate2(void)
{
    return CoinSlotCreate(COIN_KIND_COIN);
}

/* Digit model slot (0 to 9) with its fixed motion sample. */
s16 MBCoinMdlCreate(int modelNo, int motNo)
{
    int id = CoinSlotCreate(modelNo + COIN_MODEL_DIGIT);

    MBCoinMdlMotSet(id, motNo);
    return id;
}

/* Plus (0) or minus (1) model slot with its fixed motion sample. */
s16 MBCoinMdlCreate2(int modelNo, int motNo)
{
    int id = CoinSlotCreate(modelNo + 14);

    MBCoinMdlMotSet(id, motNo);
    return id;
}

/* Star model slot, drawn through the layer hook. */
s16 MBStarMdlCreate(void)
{
    return CoinSlotCreate(COIN_KIND_STAR);
}

/* Star variant that uses the star's object-only model. */
s16 MBStarMdlCreate2(void)
{
    return CoinSlotCreate(COIN_KIND_STAR2);
}

#define COIN_ID_DECODE(id, bankP, objNo) \
    id &= COIN_ID_MASK; \
    objNo = id & (COIN_BANK_SIZE - 1); \
    bankP = CoinMdlData.bank[id >> 6]

MBCOINOBJ *MBCoinMdlGet(s16 objId)
{
    COINBANK *bankP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    return &bankP->obj[objNo];
}

void MBCoinMdlNumDec(s16 objId)
{
    COINBANK *bankP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    bankP->attr[objNo] = 0;
    bankP->count--;
}

/* Free a slot and spawn the collect sparkle at its position. */
void MBCoinMdlKill(s16 objId)
{
    int bankNo;
    int objNo;
    COINBANK *bankP;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    MBCoinCollectEffCreate(&bankP->obj[objNo].pos);
    bankP->attr[objNo] = 0;
    bankP->count--;
}

void MBCoinMdlPosSet(s16 objId, float x, float y, float z)
{
    COINBANK *bankP;
    MBCOINOBJ *objP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    objP = &bankP->obj[objNo];
    objP->pos.x = x;
    objP->pos.y = y;
    objP->pos.z = z;
}

void MBCoinMdlPosSetV(s16 objId, HuVecF *pos)
{
    MBCoinMdlPosSet(objId, pos->x, pos->y, pos->z);
}

void MBCoinMdlPosGet(s16 objId, HuVecF *pos)
{
    MBCOINOBJ *objP;
    COINBANK *bankP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    objP = &bankP->obj[objNo];
    CoinVecCopy(&objP->pos, pos);
}

void MBCoinMdlRotSet(s16 objId, float x, float y, float z)
{
    COINBANK *bankP;
    MBCOINOBJ *objP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    objP = &bankP->obj[objNo];
    objP->rot.x = x;
    objP->rot.y = y;
    objP->rot.z = z;
}

void MBCoinMdlRotSetV(s16 objId, HuVecF *rot)
{
    MBCoinMdlRotSet(objId, rot->x, rot->y, rot->z);
}

void MBCoinMdlRotGet(s16 objId, HuVecF *rot)
{
    MBCOINOBJ *objP;
    COINBANK *bankP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    objP = &bankP->obj[objNo];
    CoinVecCopy(&objP->rot, rot);
}

void MBCoinMdlScaleSet(s16 objId, float x, float y, float z)
{
    COINBANK *bankP;
    MBCOINOBJ *objP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    objP = &bankP->obj[objNo];
    objP->scale.x = x;
    objP->scale.y = y;
    objP->scale.z = z;
}

void MBCoinMdlScaleSetV(s16 objId, HuVecF *scale)
{
    MBCoinMdlScaleSet(objId, scale->x, scale->y, scale->z);
}

void MBCoinMdlScaleGet(s16 objId, HuVecF *scale)
{
    MBCOINOBJ *objP;
    COINBANK *bankP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    objP = &bankP->obj[objNo];
    CoinVecCopy(&objP->scale, scale);
}

/* Stored without clamping; 0 is transparent and 1 opaque. */
void MBCoinMdlAlphaSet(s16 objId, float alpha)
{
    COINBANK *bankP;
    MBCOINOBJ *objP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    objP = &bankP->obj[objNo];
    objP->alpha = alpha;
}

float MBCoinMdlAlphaGet(s16 objId)
{
    COINBANK *bankP;
    MBCOINOBJ *objP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    objP = &bankP->obj[objNo];
    return objP->alpha;
}

void MBCoinMdlDispSet(s16 objId, BOOL dispF)
{
    COINBANK *bankP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    bankP->attr[objNo] &= ~COIN_ATTR_DISP;
    if (dispF) {
        bankP->attr[objNo] |= COIN_ATTR_DISP;
    }
}

BOOL MBCoinMdlDispGet(s16 objId)
{
    COINBANK *bankP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    return (bankP->attr[objNo] & COIN_ATTR_DISP) == COIN_ATTR_DISP;
}

/* The low 16 bits of the attribute are the camera bit mask. */
void MBCoinMdlLayerSet(s16 objId, u16 layer)
{
    COINBANK *bankP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    bankP->attr[objNo] &= ~0xFFFF;
    bankP->attr[objNo] |= layer;
}

/* Select the motion sample (0.5, 1.5 or 2.5) used for a digit or sign slot. */
void MBCoinMdlMotSet(s16 objId, int motNo)
{
    COINBANK *bankP;
    int bankNo;
    int objNo;

    objId &= COIN_ID_MASK;
    bankNo = objId >> 6;
    objNo = objId & 63;
    bankP = CoinMdlData.bank[bankNo];
    bankP->motNo[objNo] = motNo;
}

/* Maintenance process: seed five sparkle models and two banks, then free idle ones each frame. */
static void CoinMdlProc(void)
{
    HuVecF pos = { 0.0f, 0.0f, 0.0f };
    COINBANK *bankP;
    COINEFFDATA *effP;
    COINBANK **bankPP;
    int effNo;
    int bankNo;
    int activeNum;
    int i;

    for (effNo = 0; effNo < 5; effNo++) {
        CoinParticleCreate(effNo, &pos);
    }
    for (bankNo = 0, i = 0; i < 2; bankNo++) {
        if (CoinMdlData.bank[bankNo] == NULL) {
            CoinMdlData.bank[bankNo] = CoinBankCreate();
            i++;
        }
    }
    while (TRUE) {
        activeNum = 0;
        for (effP = &CoinEffData[effNo], i = effNo; i < COIN_EFF_MAX; i++, effP++) {
            if (effP->modelId != 0) {
                activeNum++;
                if (effP->count == 0) {
                    MBEffectKill(effP->modelId);
                    effP->modelId = 0;
                }
            }
        }
        activeNum = 0;
        for (bankPP = &CoinMdlData.bank[bankNo], i = bankNo; i < COIN_BANK_MAX; i++, bankPP++) {
            if (*bankPP != NULL && (*bankPP)->count == 0) {
                bankP = *bankPP;
                HuMemDirectFree(bankP);
                *bankPP = NULL;
            }
        }
        HuPrcVSleep();
    }
}

/* Spawn 20 sparkles at pos, reusing an idle or nearby sparkle model. */
static void CoinEffCreate(HuVecF *pos)
{
    COINEFFDATA *effP;
    MBEFFECT *particleP;
    MBEFFECTDATA *dataP;
    HuVecF offset;
    int unused;
    int colorNo;
    float angle;
    float angleY;
    int effNo;
    int remaining;
    int i;

    effNo = -1;
    for (effP = &CoinEffData[0], i = 0; i < COIN_EFF_MAX; i++, effP++) {
        if (effP->modelId != 0) {
            if (effP->count == 0) {
                effNo = i;
                break;
            }
            if (effP->count <= 80
                && FloatAbs(pos->x - effP->pos.x) < 300.0f
                && FloatAbs(pos->y - effP->pos.y) < 300.0f
                && FloatAbs(pos->z - effP->pos.z) < 300.0f) {
                effNo = i;
                break;
            }
        } else if (effNo < 0) {
            effNo = i;
            break;
        }
    }
    if (effNo < 0) {
        return;
    }
    CoinParticleCreate(effNo, pos);
    effP = &CoinEffData[effNo];
    unused = 0;
    particleP = Hu3DData[effP->modelId].hookData;
    VECSubtract(pos, &effP->pos, &offset);
    remaining = 20;
    effP->count += remaining;
    for (dataP = particleP->data, i = 0; i < particleP->num && remaining != 0; i++, dataP++) {
        if (dataP->time != 0) {
            continue;
        }
        colorNo = CoinEffColorNoTbl[MBRandMod(16)];
        dataP->color.r = CoinEffColorTbl[colorNo].r + MBRandMod(20);
        dataP->color.g = CoinEffColorTbl[colorNo].g + MBRandMod(20);
        dataP->color.b = CoinEffColorTbl[colorNo].b + MBRandMod(20);
        dataP->color.a = CoinEffColorTbl[colorNo].a + MBRandMod(20);
        dataP->color2.r = CoinEffColor2Tbl[colorNo].r + MBRandMod(20);
        dataP->color2.g = CoinEffColor2Tbl[colorNo].g + MBRandMod(20);
        dataP->color2.b = CoinEffColor2Tbl[colorNo].b + MBRandMod(20);
        dataP->color2.a = CoinEffColor2Tbl[colorNo].a + MBRandMod(20);
        dataP->animBank = CoinEffBankTbl[MBRandMod(32)];
        dataP->pos.x = dataP->pos.y = dataP->pos.z = 0.0f;
        angle = 360.0f * RANDF();
        angleY = (1.7f * RANDF()) - 0.7f;
        angleY = 90.0f * (angleY * FloatAbs(angleY));
        dataP->vel.x = MBSinDeg(angle) * MBCosDeg(angleY);
        dataP->vel.y = MBSinDeg(angleY);
        dataP->vel.z = MBCosDeg(angle) * MBCosDeg(angleY);
        VECScale(&dataP->vel, &dataP->pos, 100.0f * (0.5f * RANDF()));
        VECScale(&dataP->vel, &dataP->vel, (1.0f / 60.0f) * (300.0f + (100.0f * (4.0f * RANDF()))));
        VECAdd(&dataP->pos, &offset, &dataP->pos);
        dataP->driftSpeed = (1.0f / 60.0f) * (100.0f * (0.7f * (0.2f + (0.3f * RANDF()))));
        dataP->driftAngle = 90.0f + angle;
        dataP->scale = 70.0f * (0.5f + (0.5f * RANDF()));
        dataP->scaleStep = -1.3f;
        dataP->weight = 360.0f * RANDF();
        dataP->rotZStep = (20.0f * RANDF()) - 10.0f;
        dataP->time = MBRandMod(10) + 20;
        dataP->gravity = 0.44444448f;
        dataP->drag = 0.92f;
        remaining--;
    }
}

void MBCoinEffCreate(HuVecF *pos)
{
    CoinEffCreate(pos);
}

/* Sparkle with the collect sound at the position. */
void MBCoinCollectEffCreate(HuVecF *pos)
{
    MBAudFXPosPlay(2, pos);
    CoinEffCreate(pos);
}

/* Three stacked sparkles with the triple-coin sound. */
void MBCoin3EffCreate(HuVecF *pos)
{
    MBAudFXPosPlay(6, pos);
    CoinEffCreate(pos);
    CoinEffCreate(pos);
    CoinEffCreate(pos);
}

/* Allocate sparkle model `no`, or move it if it is idle. */
static void CoinParticleCreate(int no, HuVecF *pos)
{
    COINEFFDATA *effP;
    MBEFFECT *particleP;
    MBEFFECTDATA *dataP;
    int i;

    effP = &CoinEffData[no];
    if (effP->modelId <= 0) {
        effP->modelId = MBEffectColorCreate(
            HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x8007A), 0x10000000, 2)), 100,
            CoinParticleHook, 5, 0);
        MBEffectLink(effP->modelId,
            HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x8007B), 0x10000000, 2)), 1);
        effP->pos.x = pos->x;
        effP->pos.y = pos->y;
        effP->pos.z = pos->z;
        Hu3DModelPosSetV(effP->modelId, pos);
        effP->count = 0;
        particleP = Hu3DData[effP->modelId].hookData;
        for (dataP = particleP->data, i = 0; i < particleP->num; i++, dataP++) {
            dataP->scale = 0.0f;
            dataP->color.a = 0;
            dataP->time = 0;
        }
        /* The hook finds its CoinEffData slot through the effect's time field. */
        particleP->time = no;
    } else if (effP->count == 0) {
        effP->pos.x = pos->x;
        effP->pos.y = pos->y;
        effP->pos.z = pos->z;
        Hu3DModelPosSetV(effP->modelId, pos);
    }
}

/* Advance every live sparkle and record the survivor count. */
static void CoinParticleHook(HU3D_MODEL *modelP, MBEFFECT *particleP, Mtx mtx)
{
    MBEFFECTDATA *dataP;
    int liveNum;
    int num;
    int i;

    liveNum = 0;
    num = particleP->num;
    for (dataP = particleP->data, i = 0; i < particleP->num; i++, dataP++) {
        if (dataP->time == 0) {
            continue;
        }
        liveNum++;
        VECScale(&dataP->vel, &dataP->vel, dataP->drag);
        VECAdd(&dataP->pos, &dataP->vel, &dataP->pos);
        dataP->vel.y += dataP->gravity;
        dataP->vel.x += dataP->driftSpeed * MBSinDeg(dataP->driftAngle);
        dataP->vel.z += dataP->driftSpeed * MBCosDeg(dataP->driftAngle);
        dataP->driftAngle += 5.0f;
        dataP->driftSpeed += 0.02777778f;
        dataP->scale += dataP->scaleStep;
        dataP->weight += dataP->rotZStep;
        dataP->time--;
        if (dataP->time < 10) {
            dataP->color.a *= 0.8f;
            if (dataP->time == 0) {
                dataP->color.a = 0;
                dataP->scale = 0.0f;
                liveNum--;
            }
        }
    }
    CoinEffData[particleP->time].count = liveNum;
}

/* Create a floating +/- display above pos; returns its ID, 0 if nothing to show, -1 if full. */
s16 MBCoinDispCreate(int type, HuVecF *pos, int coinNum, int sign, BOOL playSe)
{
    OMOBJ *obj;
    COINDISPWORK *work;
    s8 slot;

    for (slot = 0; slot < COIN_DISP_MAX; slot++) {
        if (CoinDispObj[slot] == 0) {
            break;
        }
    }
    if (slot >= COIN_DISP_MAX) {
        return -1;
    }
    if (coinNum == 0 && sign == 0) {
        return 0;
    }
    if (coinNum > 999) {
        coinNum = 999;
    } else if (coinNum < -999) {
        coinNum = -999;
    }
    obj = omAddObjEx(MBObjMan, 0x105, 5, 0, -1, CoinDispExec);
    obj->data = HuMemDirectMallocNum(HEAP_HEAP, 0x8C, 0x10000000);
    omSetStatBit(obj, 0x100);
    CoinDispNum++;
    if (CoinDispNum > 0x7FFF) {
        CoinDispNum = 1;
    }
    CoinDispObj[slot] = obj;
    work = (COINDISPWORK *)&obj->work[0];
    work->killF = FALSE;
    if (coinNum != 0) {
        work->signF = (coinNum < 0) ? 1 : 0;
    } else {
        work->signF = (sign < 0) ? 1 : 0;
    }
    work->mode = COINDISP_MODE_ON;
    work->no = slot;
    work->id = CoinDispNum;
    work->delay = 0;
    work->time = 0;
    work->starF = type;
    obj->trans.x = pos->x;
    obj->trans.y = pos->y;
    obj->trans.z = pos->z;
    obj->rot.x = 0.0f;
    obj->rot.y = 0.01f;
    CoinDispCreate(obj, coinNum);
    CoinDispModelUpdate(obj);
    if (playSe) {
        if (!work->signF) {
            MBAudFXPlay(CoinDispSeIdTbl[type][0]);
        } else {
            MBAudFXPlay(CoinDispSeIdTbl[type][1]);
        }
    }
    return work->id;
}

/* Display over a player's head. */
s16 MBCoinDispPlayerCreate(int type, int playerNo, int coinNum, int sign, BOOL playSe)
{
    HuVecF pos;

    MBPlayerPosGet(playerNo, &pos);
    pos.y += 250.0f;
    return MBCoinDispCreate(type, &pos, coinNum, sign, playSe);
}

/* Build the coin/star, sign and digit models of a display. */
static void CoinDispCreate(OMOBJ *obj, int coinNum)
{
    int modelSlot;
    int digit;
    int place;
    COINDISPWORK *work = (COINDISPWORK *)&obj->work[0];
    COINDISPMODEL *modelP = obj->data;
    BOOL leadF = FALSE;
    float motTime;
    int i;

    if (!work->starF) {
        obj->mdlId[0] = MBCoinObjCreate();
    } else {
        obj->mdlId[0] = MBStarMdlCreate();
    }
    /* The sign and digit creators pick their own motion sample; this value is never read. */
    if (work->signF) {
        motTime = 2.5f;
    } else {
        motTime = 1.5f;
    }
    obj->mdlId[1] = MBCoinMdlCreate2(work->signF, work->signF ? 2 : 1);
    place = 100;
    work->modelNum = 0;
    modelSlot = 2;
    coinNum = abs(coinNum);
    for (i = 0; i < 3; i++) {
        digit = coinNum / place;
        if (i == 2) {
            leadF = TRUE;
        }
        if (leadF || digit != 0) {
            leadF = TRUE;
            obj->mdlId[modelSlot] = MBCoinMdlCreate(digit, work->signF ? 2 : 1);
            modelSlot++;
        }
        coinNum -= digit * place;
        place /= 10;
    }
    work->modelNum = modelSlot;
    for (modelP = obj->data, i = 0; i < work->modelNum; i++, modelP++) {
        modelP->pos.x = modelP->pos.y = modelP->pos.z = 0.0f;
        modelP->rotY = 0.0f;
        modelP->scale.x = modelP->scale.y = modelP->scale.z = 0.001f;
        MBCoinMdlLayerSet(obj->mdlId[i], 2);
    }
}

static void CoinDispExec(OMOBJ *obj)
{
    COINDISPWORK *work = (COINDISPWORK *)&obj->work[0];

    if (work->killF || MBKillCheck()) {
        CoinDispModelKill(obj);
        CoinDispObj[work->no] = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (work->delay == 0) {
        switch (work->mode) {
            case COINDISP_MODE_ON:
                CoinDispOn(obj);
                break;
            case COINDISP_MODE_MAIN:
                CoinDispMain(obj);
                break;
            case COINDISP_MODE_OFF:
                CoinDispOff(obj);
                break;
        }
    } else {
        work->delay--;
    }
    CoinDispModelUpdate(obj);
}

/* Place each model at depth 800 in front of the camera, preserving its apparent size. */
static void CoinDispModelUpdate(OMOBJ *obj)
{
    COINDISPWORK *work = (COINDISPWORK *)&obj->work[0];
    COINDISPMODEL *modelP = obj->data;
    HuVecF worldPos;
    HuVecF vec;
    Mtx camMtx;
    float camRotY;
    int i;

    MBCameraRotGet(&vec);
    camRotY = vec.y;
    PSMTXRotRad(camMtx, 'Y', 0.017453292f * camRotY);
    for (i = 0; i < work->modelNum; i++, modelP++) {
        float depthScale;
        float depth;

        PSMTXMultVec(camMtx, &modelP->pos, &vec);
        PSVECAdd(&obj->trans, &vec, &worldPos);
        MB3Dto2D(&worldPos, &vec);
        depth = vec.z;
        vec.z = 800.0f;
        MB2Dto3D(&vec, &worldPos);
        depthScale = 800.0f / depth;
        MBCoinMdlPosSetV(obj->mdlId[i], &worldPos);
        MBCoinMdlRotSet(obj->mdlId[i], 0.0f, modelP->rotY + camRotY, 0.0f);
        MBCoinMdlScaleSet(obj->mdlId[i], modelP->scale.x * depthScale, modelP->scale.y * depthScale,
            modelP->scale.z * depthScale);
    }
}

/* Appear: grow and spin the coin, then reveal the other models. */
static void CoinDispOn(OMOBJ *obj)
{
    COINDISPWORK *work = (COINDISPWORK *)&obj->work[0];
    COINDISPMODEL *modelP = obj->data;
    float weight;
    float scale;
    int i;

    weight = MBSinDeg((float)work->time);
    scale = weight;
    obj->rot.x = 405.0f * weight;
    modelP->scale.x = modelP->scale.y = modelP->scale.z = scale;
    modelP->pos.x = modelP->pos.y = modelP->pos.z = 0.0f;
    modelP->rotY = obj->rot.x;
    if (work->time < 90) {
        work->time += 6;
        return;
    }
    work->mode = COINDISP_MODE_MAIN;
    work->time = 0;
    work->maxTime = 30;
    modelP = (COINDISPMODEL *)obj->data + 1;
    for (i = 1; i < work->modelNum; i++, modelP++) {
        modelP->scale.x = modelP->scale.y = modelP->scale.z = scale;
        modelP->pos.x = modelP->pos.y = modelP->pos.z = 0.0f;
        modelP->rotY = obj->rot.x;
    }
}

/* Spread: fan the models out with a bounce. */
static void CoinDispMain(OMOBJ *obj)
{
    COINDISPWORK *work = (COINDISPWORK *)&obj->work[0];
    COINDISPMODEL *modelP = obj->data;
    float progress = (float)work->time / work->maxTime;
    float offsetX = -0.5f * ((work->modelNum - 1) * 120.00001f);
    float spread = MBSinDeg(progress * 90.0f);
    float bounceAngle;
    float bounce;
    int i;

    obj->rot.x = 45.0f + (spread * 315.0f);
    bounceAngle = progress * (((work->modelNum - 1) * 30.0f) + 180.0f);
    for (i = 0; i < work->modelNum; i++, modelP++) {
        bounce = MBSinDeg(bounceAngle);
        if (bounce < 0.0f) {
            bounce = 0.0f;
        }
        modelP->pos.x = spread * offsetX;
        modelP->pos.y = 200.0f * bounce;
        modelP->pos.z = 0.0f;
        modelP->rotY = obj->rot.x;
        offsetX += 120.00001f;
        bounceAngle -= 30.0f;
    }
    if (++work->time > work->maxTime) {
        work->mode = COINDISP_MODE_OFF;
        work->time = 0;
        work->maxTime = 24;
        work->delay = 30;
    }
}

/* Exit: rise (gain) or sink (loss) while fading. */
static void CoinDispOff(OMOBJ *obj)
{
    COINDISPWORK *work = (COINDISPWORK *)&obj->work[0];
    COINDISPMODEL *modelP = obj->data;
    float progress = (float)work->time / work->maxTime;
    float fadeAngle;
    float travel;
    float travelY;
    float leadAngle;
    int i;

    obj->rot.x = (270.0f * MBSinDeg(progress * 90.0f)) + 90.0f;
    leadAngle = progress * (((work->modelNum - 1) * 30.0f) + 90.0f);
    for (i = 0; i < work->modelNum; i++, modelP++) {
        fadeAngle = leadAngle - (i * 30.0f);
        if (fadeAngle < 0.0f) {
            fadeAngle = 0.0f;
        } else if (fadeAngle > 90.0f) {
            fadeAngle = 90.0f;
        }
        travel = MBSinDeg(fadeAngle);
        if (work->signF) {
            travelY = -100.0f * travel;
        } else {
            travelY = 100.0f * travel;
        }
        modelP->pos.y = travelY;
        modelP->rotY = obj->rot.x;
        MBCoinMdlAlphaSet(obj->mdlId[i], MBCosDeg(fadeAngle));
    }
    if (++work->time > work->maxTime) {
        for (i = 0; i < work->modelNum; i++) {
            MBCoinMdlDispSet(obj->mdlId[i], FALSE);
        }
        work->killF = TRUE;
    }
}

/* Release every model slot owned by a display. */
static void CoinDispModelKill(OMOBJ *obj)
{
    COINDISPWORK *work = (COINDISPWORK *)&obj->work[0];
    int i;

    for (i = 0; i < work->modelNum; i++) {
        if (obj->mdlId[i] >= 0) {
            MBCoinMdlNumDec(obj->mdlId[i]);
        }
        obj->mdlId[i] = -1;
    }
}

/* Request removal of the display with this ID. */
void MBCoinDispKill(s16 id)
{
    COINDISPWORK *work;
    int i;

    for (i = 0; i < COIN_DISP_MAX; i++) {
        if (CoinDispObj[i]) {
            work = (COINDISPWORK *)&CoinDispObj[i]->work[0];
            if (work->id == id) {
                break;
            }
        }
    }
    if (i < COIN_DISP_MAX) {
        work->killF = TRUE;
    }
}

/* TRUE once no display with this ID exists. */
BOOL MBCoinDispKillCheck(s16 id)
{
    COINDISPWORK *work;
    int i;

    for (i = 0; i < COIN_DISP_MAX; i++) {
        if (CoinDispObj[i]) {
            work = (COINDISPWORK *)&CoinDispObj[i]->work[0];
            if (work->id == id) {
                break;
            }
        }
    }
    if (i >= COIN_DISP_MAX) {
        return TRUE;
    }
    return FALSE;
}

/* TRUE when no display exists at all. */
BOOL MBCoinDispKillAllCheck(void)
{
    int i;

    for (i = 0; i < COIN_DISP_MAX; i++) {
        if (CoinDispObj[i]) {
            break;
        }
    }
    if (i >= COIN_DISP_MAX) {
        return TRUE;
    }
    return FALSE;
}

/* Drive a coin or star change for several players: animate per-unit adds, or spawn a falling rain
 * of models when rainF is set, then store the final group totals. */
static void CoinRainExec(int type, int *addNum, int *grpNum, int fastF, int rainF, int unused)
{
    u8 grpUsed[4];
    u8 activeF[8];
    u8 visF[8];
    int num[8];
    int delay[8];
    int timer[8];
    int step[8];
    s16 *buf = NULL;
    int grp;
    int busy;
    int rainGainF = 0;
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        grpUsed[i] = 0;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        activeF[i] = 0;
        visF[i] = 0;
        if (addNum[i] != 0) {
            activeF[i] = 1;
            num[i] = addNum[i];
            grp = GwPlayer[i].grp;
            grpUsed[grp] = 1;
        }
    }
    if (rainF != 0) {
        buf = MBMalloc(COIN_RAIN_MAX * sizeof(s16));
        for (i = 0; i < MBPlayerNum; i++) {
            if (activeF[i] != 0 && MBPlayerDispGet(i)) {
                visF[i] = 1;
            }
        }
    }
    if (fastF == 0) {
        for (i = 0; i < MBPlayerNum; i++) {
            if (activeF[i] != 0) {
                if (abs(num[i]) >= 30) {
                    delay[i] = 2;
                } else if (abs(num[i]) >= 15) {
                    delay[i] = 3;
                } else {
                    delay[i] = 6;
                }
                timer[i] = delay[i];
                step[i] = (num[i] >= 0) ? 1 : -1;
            }
        }
        do {
            busy = 0;
            for (i = 0; i < MBPlayerNum; i++) {
                if (activeF[i] == 0 || num[i] == 0) {
                    continue;
                }
                if (--timer[i] == 0) {
                    timer[i] = delay[i];
                    if (visF[i] == 0) {
                        if (type == MB_COIN_TYPE_COIN) {
                            MBPlayerCoinAdd(i, step[i]);
                            if (step[i] >= 0) {
                                MBAudFXPlay(CoinRainSeIdTbl[0][type]);
                            } else {
                                MBAudFXPlay(CoinRainSeIdTbl[1][type]);
                            }
                        } else {
                            MBPlayerStarAdd(i, step[i]);
                        }
                    } else {
                        if (num[i] >= 0) {
                            rainGainF = 1;
                        }
                        CoinRainCoinCreate(buf, i, type, (step[i] >= 0) ? 0 : 1, 1);
                    }
                    num[i] -= step[i];
                }
                busy++;
            }
            CoinRainCoinUpdate(buf);
            HuPrcVSleep();
        } while (busy != 0);
    } else if (rainF != 0) {
        int k;

        for (i = 0; i < MBPlayerNum; i++) {
            if (activeF[i] != 0 && visF[i] != 0) {
                if (num[i] >= 0) {
                    rainGainF = 1;
                }
                for (k = 0; k < 20 && k < abs(num[i]); k++) {
                    CoinRainCoinCreate(buf, i, type, (num[i] >= 0) ? 0 : 1, 0);
                }
            }
        }
    }
    if (buf) {
        if (rainGainF == 0) {
            CoinRainObjCreate(buf);
        } else {
            while (CoinRainCoinUpdate(buf) != 0) {
                HuPrcVSleep();
            }
            HuMemDirectFree(buf);
        }
        buf = NULL;
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (grpUsed[i] != 0) {
            if (type == MB_COIN_TYPE_COIN) {
                MBPlayerGrpCoinSet(i, grpNum[i]);
            } else {
                MBPlayerGrpStarSet(i, grpNum[i]);
            }
        }
    }
    if (CoinRainSeIdTbl[2][type] >= 0) {
        MBAudFXPlay(CoinRainSeIdTbl[2][type]);
    }
}

/* Spawn one falling coin or star in the rain buffer. A loss throws it up from the player; a gain
 * drops it onto the player. */
static void CoinRainCoinCreate(s16 *buf, int playerNo, int type, int lossF, int applyF)
{
    COINRAINWORK *work;
    MBCOINOBJ *objP;
    HuVecF offset;
    float azim;
    float horiz;
    float elev;
    float speed;
    int id;
    int slot;

    for (slot = 0; slot < COIN_RAIN_MAX; slot++) {
        if (buf[slot] == 0) {
            break;
        }
    }
    if (slot >= COIN_RAIN_MAX) {
        return;
    }
    if (type == MB_COIN_TYPE_COIN) {
        id = MBCoinObjCreate2();
    } else {
        id = MBStarMdlCreate();
    }
    buf[slot] = id;
    objP = MBCoinMdlGet(id);
    MBPlayerPosGet(playerNo, &objP->pos);
    PSVECAdd(&objP->pos, &CoinRainOfsTbl[lossF][type], &objP->pos);
    objP->pos.y += 100.0f * (0.75f * RANDF());
    objP->scale.x = objP->scale.y = objP->scale.z = 0.75f;
    objP->rot.y = (float)MBRandMod(360);
    work = (COINRAINWORK *)objP->work;
    work->playerNo = playerNo;
    work->starF = type;
    work->lossF = lossF;
    work->applyF = applyF;
    work->maxTime = CoinRainMaxTimeTbl[lossF][type];
    if (lossF != 0) {
        elev = (float)(35 + MBRandMod(45));
        azim = (float)MBRandMod(360);
        speed = (float)(0.016666668f * (100.0 * (10.0 * (0.7f + 0.3 * RANDF()))));
        horiz = speed * MBCosDeg(elev);
        work->vel.x = horiz * MBSinDeg(azim);
        work->vel.z = horiz * MBCosDeg(azim);
        work->vel.y = 1.2f * (speed * MBSinDeg(elev));
        work->rotYStep = 10.0f * ((2.0f * RANDF()) - 1.0f);
        if (type == MB_COIN_TYPE_COIN) {
            work->rotXStep = 10.0f * ((2.0f * RANDF()) - 1.0f);
        }
        work->maxTime += MBRandMod(4);
        objP->alpha = 0.0f;
        offset.x = 7.0f * work->vel.x;
        offset.y = 2.0f * work->vel.y;
        offset.z = 7.0f * work->vel.z;
        PSVECAdd(&objP->pos, &offset, &objP->pos);
        if (applyF != 0) {
            if (type == MB_COIN_TYPE_COIN) {
                MBPlayerCoinAdd(playerNo, -1);
                MBAudFXPlay(3);
            } else {
                MBPlayerStarAdd(playerNo, -1);
            }
        }
    } else {
        objP->pos.x += 100.0f * (0.2f * (2.0f * (RANDF() - 0.5f)));
        objP->pos.z += 100.0f * (0.2f * (2.0f * (RANDF() - 0.5f)));
        work->vel.y = -24.000002f;
        if (applyF == 0) {
            objP->pos.y += -35.0f + (100.0f * (0.55f * RANDF()));
        }
        objP->alpha = 0.0f;
    }
}

/* Step every rain model; returns how many are still alive. */
static int CoinRainCoinUpdate(s16 *buf)
{
    COINRAINWORK *work;
    MBCOINOBJ *objP;
    int slot;
    int id;
    int count;

    if (buf == NULL) {
        return 0;
    }
    for (slot = 0, count = 0; slot < COIN_RAIN_MAX; slot++) {
        if (buf[slot] == 0) {
            continue;
        }
        count++;
        id = buf[slot];
        objP = MBCoinMdlGet(id);
        work = (COINRAINWORK *)objP->work;
        work->time++;
        PSVECAdd(&objP->pos, &work->vel, &objP->pos);
        objP->rot.x += work->rotXStep;
        objP->rot.y += work->rotYStep;
        if (!work->lossF) {
            objP->alpha += 0.2f;
            if (objP->alpha > 1.0f) {
                objP->alpha = 1.0f;
            }
            work->vel.y += -0.27777782f;
        } else {
            if (work->time > work->maxTime - 5) {
                objP->alpha -= 0.2f;
                if (objP->alpha < 0.0f) {
                    objP->alpha = 0.0f;
                }
            } else {
                objP->alpha += 0.3f;
                if (objP->alpha > 1.0f) {
                    objP->alpha = 1.0f;
                }
            }
            work->vel.y += -0.83333343f;
        }
        if (work->time < work->maxTime) {
            continue;
        }
        if (!work->lossF && !work->starF) {
            MBCoinMdlKill(id);
        } else {
            MBCoinMdlNumDec(id);
        }
        if (!work->lossF && work->applyF) {
            if (!work->starF) {
                MBPlayerCoinAdd(work->playerNo, 1);
            } else {
                MBPlayerStarAdd(work->playerNo, 1);
            }
        }
        buf[slot] = 0;
    }
    return count;
}

/* Hand the rain buffer to an object that finishes the falling models. */
static void CoinRainObjCreate(s16 *buf)
{
    OMOBJ *obj;

    if (buf) {
        obj = omAddObjEx(MBObjMan, 0x105, 0, 0, -1, CoinRainObjUpdate);
        obj->data = buf;
    }
}

static void CoinRainObjUpdate(OMOBJ *obj)
{
    s16 *buf;

    if (CoinRainCoinUpdate(obj->data) == 0) {
        buf = obj->data;
        HuMemDirectFree(buf);
        obj->data = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
    }
}

/* Apply a coin or star change to one player (type 0 coin, 1 star), clamped to 0..999; shows the
 * floating display when dispF and waits for it when waitF. Returns the display ID or 0. */
int MBCoinAddProcExec(int type, int playerNo, int num, int sign, BOOL dispF, BOOL fastF,
    BOOL rainF, BOOL waitF)
{
    int add;
    int total;
    int i;
    int addNum[8];
    int grpNum[4];
    int id;
    int cur;
    int grp;

    if (type == MB_COIN_TYPE_COIN) {
        cur = MBPlayerCoinGet(playerNo);
    } else {
        cur = MBPlayerStarGet(playerNo);
    }
    total = cur + num;
    add = num;
    if (total > 999) {
        add = 999 - cur;
        total = 999;
    } else if (total < 0) {
        add = -cur;
        total = 0;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        addNum[i] = 0;
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        grpNum[i] = 0;
    }
    addNum[playerNo] = add;
    grp = GwPlayer[playerNo].grp;
    grpNum[grp] = total;
    CoinRainExec(type, addNum, grpNum, fastF, rainF, waitF);
    id = 0;
    if (dispF && MBPlayerDispGet(playerNo)) {
        id = MBCoinDispPlayerCreate(type, playerNo, num, sign, TRUE);
        if (waitF) {
            while (!MBCoinDispKillCheck(id)) {
                HuPrcVSleep();
            }
            id = 0;
        }
    }
    return id;
}

/* Same for a player group (both partners in team mode). */
int MBCoinAddExec(int type, int grpNo, int num, int sign, BOOL dispF, BOOL fastF, BOOL rainF,
    BOOL waitF, int unused, int splitF)
{
    int addNum[8];
    int grpNum[4];
    HuVecF pos;
    HuVecF pos2;
    u8 visBit = 0;
    int cur;
    int total;
    int add;
    int id;
    int i;

    if (type == MB_COIN_TYPE_COIN) {
        cur = MBPlayerGrpCoinGet(grpNo);
    } else {
        cur = MBPlayerGrpStarGet(grpNo);
    }
    total = cur + num;
    add = num;
    if (total > 999) {
        add = 999 - cur;
        total = 999;
    } else if (total < 0) {
        add = -cur;
        total = 0;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        addNum[i] = 0;
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        grpNum[i] = 0;
    }
    grpNum[grpNo] = total;
    addNum[MBPlayerGrpPlayerGet(grpNo)] = add;
    if ((s32)GwSystem.tagF != 0 && splitF == 1) {
        i = add / 2; /* the loop counter doubles as the partner share */
        addNum[MBPlayerGrpPlayerGet(grpNo)] -= i;
        addNum[MBPlayerGrpPlayerGetOther(grpNo)] = i;
    }
    CoinRainExec(type, addNum, grpNum, fastF, rainF, waitF);
    if (MBPlayerDispGet(MBPlayerGrpPlayerGet(grpNo))) {
        visBit |= 1;
    }
    if ((s32)GwSystem.tagF != 0 && MBPlayerDispGet(MBPlayerGrpPlayerGetOther(grpNo))) {
        visBit |= 2;
    }
    id = 0;
    if (dispF) {
        if (visBit == 3 && splitF == 1) {
            MBPlayerPosGet(MBPlayerGrpPlayerGet(grpNo), &pos);
            MBPlayerPosGet(MBPlayerGrpPlayerGetOther(grpNo), &pos2);
            PSVECAdd(&pos, &pos2, &pos);
            PSVECScale(&pos, &pos, 0.5f);
            pos.y += 250.0f;
            id = MBCoinDispCreate(type, &pos, num, sign, TRUE);
        } else if (visBit & 1) {
            id = MBCoinDispPlayerCreate(type, MBPlayerGrpPlayerGet(grpNo), num, sign, TRUE);
        } else if (visBit & 2) {
            id = MBCoinDispPlayerCreate(type, MBPlayerGrpPlayerGetOther(grpNo), num, sign, TRUE);
        }
        if (waitF) {
            while (!MBCoinDispKillCheck(id)) {
                HuPrcVSleep();
            }
            id = 0;
        }
    }
    return id;
}

/* Apply per-player changes to all players, clamping each group to 0..999 and splitting a team
 * total between its partners in proportion to their requests. */
void MBCoinAddAllProcExec(int type, int *addNum, int *sign, BOOL dispF, BOOL fastF, BOOL rainF,
    BOOL waitF)
{
    int result[8];
    int dispId[8];
    int cur[4];
    int total[4];
    int grpAdd[4];
    int grpTotal[4];
    float ratio;
    int rem;
    int p0;
    int p1;
    int g;

    for (g = 0; g < MBPlayerTurnNum; g++) {
        if (type == MB_COIN_TYPE_COIN) {
            cur[g] = MBPlayerGrpCoinGet(g);
        } else {
            cur[g] = MBPlayerGrpStarGet(g);
        }
        if ((s32)GwSystem.tagF != 0) {
            p0 = MBPlayerGrpPlayerGet(g);
            p1 = MBPlayerGrpPlayerGetOther(g);
            result[p0] = addNum[p0];
            result[p1] = addNum[p1];
            total[g] = cur[g] + addNum[p0] + addNum[p1];
            grpAdd[g] = addNum[g];
            if (total[g] > 999) {
                grpAdd[g] = 999 - cur[g];
                total[g] = 999;
                if ((addNum[p0] >> 15) == (addNum[p1] >> 15)) {
                    ratio = (float)grpAdd[g] / (float)(addNum[p0] + addNum[p1]);
                    result[p0] = (int)(ratio * (float)addNum[p0]);
                    result[p1] = (int)(ratio * (float)addNum[p1]);
                    rem = grpAdd[g] - (result[p0] + result[p1]);
                    if (addNum[p0] != 0 && rem != 0) {
                        result[p0]++;
                        rem--;
                    }
                    if (addNum[p1] != 0 && rem != 0) {
                        result[p1]++;
                        rem--;
                    }
                } else {
                    rem = cur[g];
                    if (addNum[p0] < 0) {
                        result[p0] = addNum[p0];
                        rem += addNum[p0];
                    } else if (addNum[p1] < 0) {
                        result[p1] = addNum[p1];
                        rem += addNum[p1];
                    }
                    if (addNum[p0] > 0) {
                        result[p0] = total[g] - rem;
                    } else if (addNum[p1] > 0) {
                        result[p1] = total[g] - rem;
                    }
                }
            } else if (total[g] < 0) {
                grpAdd[g] = -cur[g];
                total[g] = 0;
                if ((addNum[p0] >> 15) == (addNum[p1] >> 15)) {
                    ratio = (float)grpAdd[g] / (float)(addNum[p0] + addNum[p1]);
                    result[p0] = (int)(ratio * (float)addNum[p0]);
                    result[p1] = (int)(ratio * (float)addNum[p1]);
                    rem = grpAdd[g] - (result[p0] + result[p1]);
                    if (addNum[p0] != 0 && rem != 0) {
                        result[p0]--;
                        rem++;
                    }
                    if (addNum[p1] != 0 && rem != 0) {
                        result[p1]--;
                        rem++;
                    }
                } else {
                    rem = cur[g];
                    if (addNum[p0] > 0) {
                        result[p0] = addNum[p0];
                        rem += addNum[p0];
                    } else if (addNum[p1] > 0) {
                        result[p1] = addNum[p1];
                        rem += addNum[p1];
                    }
                    if (addNum[p0] < 0) {
                        result[p0] = total[g] - rem;
                    } else if (addNum[p1] < 0) {
                        result[p1] = total[g] - rem;
                    }
                }
            }
        } else {
            total[g] = cur[g] + addNum[g];
            grpAdd[g] = addNum[g];
            if (total[g] > 999) {
                grpAdd[g] = 999 - cur[g];
                total[g] = 999;
            } else if (total[g] < 0) {
                grpAdd[g] = -cur[g];
                total[g] = 0;
            }
            result[g] = grpAdd[g];
        }
        grpTotal[g] = total[g];
    }
    CoinRainExec(type, result, grpTotal, fastF, rainF, waitF);
    if (dispF) {
        for (g = 0; g < MBPlayerNum; g++) {
            dispId[g] = 0;
            if (MBPlayerDispGet(g)) {
                dispId[g] = MBCoinDispPlayerCreate(type, g, addNum[g], sign[g], TRUE);
            }
        }
        if (waitF) {
            for (g = 0; g < MBPlayerNum; g++) {
                if (dispId[g] != 0) {
                    while (!MBCoinDispKillCheck(dispId[g])) {
                        HuPrcVSleep();
                    }
                    dispId[g] = 0;
                }
            }
        }
    }
}

/* Apply per-group changes to all groups and show one display per group. */
void MBCoinAddAllExec(int type, int *addNum, int *sign, BOOL dispF, BOOL fastF, BOOL rainF,
    BOOL waitF, int *splitF)
{
    int result[8];
    int cur[4];
    int total[4];
    int grpAdd[4];
    int grpTotal[4];
    int dispId[4];
    HuVecF pos;
    HuVecF pos2;
    u8 visBit[4];
    int half;
    int addV;
    int p0;
    int p1;
    int g;

    for (g = 0; g < MBPlayerTurnNum; g++) {
        visBit[g] = 0;
        if (type == MB_COIN_TYPE_COIN) {
            cur[g] = MBPlayerGrpCoinGet(g);
        } else {
            cur[g] = MBPlayerGrpStarGet(g);
        }
        total[g] = cur[g] + addNum[g];
        grpAdd[g] = addNum[g];
        if (total[g] > 999) {
            grpAdd[g] = 999 - cur[g];
            total[g] = 999;
        } else if (total[g] < 0) {
            grpAdd[g] = -cur[g];
            total[g] = 0;
        }
        grpTotal[g] = total[g];
        p0 = MBPlayerGrpPlayerGet(g);
        if (MBPlayerDispGet(p0)) {
            visBit[g] |= 1;
        }
        if ((s32)GwSystem.tagF != 0) {
            p1 = MBPlayerGrpPlayerGetOther(g);
            if (MBPlayerDispGet(p1)) {
                visBit[g] |= 2;
            }
            addV = grpAdd[g];
            if (splitF && splitF[g] == 1) {
                half = addV / 2;
                result[p0] = addV - half;
                result[p1] = half;
            } else {
                result[p0] = addV;
                result[p1] = 0;
            }
        } else {
            result[p0] = grpAdd[g];
        }
    }
    CoinRainExec(type, result, grpTotal, fastF, rainF, waitF);
    if (dispF) {
        for (g = 0; g < MBPlayerTurnNum; g++) {
            dispId[g] = 0;
            if (visBit[g] == 3 && splitF && splitF[g] == 1) {
                MBPlayerPosGet(MBPlayerGrpPlayerGet(g), &pos);
                MBPlayerPosGet(MBPlayerGrpPlayerGetOther(g), &pos2);
                PSVECAdd(&pos, &pos2, &pos);
                PSVECScale(&pos, &pos, 0.5f);
                pos.y += 250.0f;
                dispId[g] = MBCoinDispCreate(type, &pos, addNum[g], sign[g], TRUE);
            } else if (visBit[g] & 1) {
                dispId[g] = MBCoinDispPlayerCreate(type, MBPlayerGrpPlayerGet(g), addNum[g], sign[g], TRUE);
            } else if (visBit[g] & 2) {
                dispId[g] = MBCoinDispPlayerCreate(type, MBPlayerGrpPlayerGetOther(g), addNum[g], sign[g], TRUE);
            }
        }
        if (waitF) {
            for (g = 0; g < MBPlayerTurnNum; g++) {
                if (dispId[g] != 0) {
                    while (!MBCoinDispKillCheck(dispId[g])) {
                        HuPrcVSleep();
                    }
                    dispId[g] = 0;
                }
            }
        }
    }
}

/* Empty function that sits after the coin code in the DOL. */
void fn_80185378(void)
{
}
