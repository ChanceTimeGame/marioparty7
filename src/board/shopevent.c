/* Board shops, the Koopa time event, and the gold Koopa shop scene. */
#define MATH_CPLUSPLUS_INLINE
#include "game/board/opening_ext.h"
#include "game/board/model.h"
#include "game/board/main.h"
#include "game/board/window.h"
#include "game/gamework.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"
#include "game/hu3d.h"
#include "game/data.h"
/* No hsfex.h prototype: the original called Hu3D2Dto3D undeclared (implicit int return). */
int Hu3D2Dto3D();
#include "game/sprite.h"
#include "game/esprite.h"
#include "game/flag.h"
#include "dolphin/mtx.h"
#include "math.h"
#include "string.h"
int MBShopVoicePlay(int type, int no);
BOOL MBShopKoopaCheck(void);

#define SHOP_MASU_TYPE 9
#define SHOP_MASU_FLAG_LINK 0x20
#define SHOP_BACK_MAX 8
#define SHOP_MAX 3

typedef void (*SHOPMODELHOOK)(int modelId, int shopNo);
typedef void (*SHOPMASUHOOK)(int modelId, int shopNo, int masuId);

/* Work attached to each shop object. */
typedef struct ShopWork_s {
    /* 0x00 */ int modelId; /* main shop model, -1 when the shop has none */
    /* 0x04 */ int shopNo; /* index into shopObj */
    /* 0x08 */ int masuId; /* shop space */
    /* 0x0C */ int masuLinkId; /* first linked space after the shop space */
    /* 0x10 */ BOOL pathF; /* TRUE when the shop is reached along linked spaces */
    /* 0x14 */ int masuEndId; /* last walked space on the path, -1 for a direct approach */
    /* 0x18 */ int reserved18;
    /* 0x1C */ int reserved1C;
    /* 0x20 */ BOOL modelMotionF; /* TRUE when the model has separate open and close motions */
    /* 0x24 */ BOOL motionExecF; /* TRUE while an open or close motion runs */
    /* 0x28 */ BOOL openF; /* TRUE while opening or open */
    /* 0x2C */ int backModelId[SHOP_BACK_MAX]; /* attached models, -1 for unused slots */
    /* 0x4C */ int backMotionNo[SHOP_BACK_MAX]; /* 0/1 reverse on close, 2/3 play forward, 4 loops */
    /* 0x6C */ BOOL backVisibleF[SHOP_BACK_MAX]; /* TRUE when the model stays visible after close */
    /* 0x8C */ HuVecF masuPos; /* position of the linked space */
    /* 0x98 */ HuVecF capsulePos; /* position for the visit model */
    /* 0xA4 */ HuVecF shopPos; /* position where the player stands at the counter */
    /* 0xB0 */ BOOL nightF; /* TRUE when this shop is a night shop */
    /* 0xB4 */ int nightModelId; /* replacement model shown for night shops */
} SHOPWORK;

extern OMOBJMAN *MBObjMan;
extern s32 MBSaveNewF;
extern s32 MBKillCheck(void);
extern int MBMasuNumGet(void);
extern s32 MBMasuTypeGet(s16 masuId);
extern s16 MBMasuMoveFlagFindLink(s16 masuId, u16 flag);

/* Visit state passed to the shop scenes. */
typedef struct ShopVisit_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int masuId; /* shop space the player stopped on */
} SHOPVISIT;

/* One capsule offered for sale. */
typedef struct ShopOffer_s {
    /* 0x00 */ int capsuleNo;
    /* 0x04 */ int cost;
    /* 0x08 */ int mes; /* capsule use message inserted into the dialogue */
    /* 0x0C */ char costText[16];
} SHOPOFFER;

typedef struct CapsuleList_s {
    /* 0x00 */ s8 id;
    /* 0x01 */ u8 pad[15];
} CAPSULELIST;

#define MESSNUM(file, no) (((file) << 16) | (no))

extern BOOL MBCapsuleShopListGet(int playerNo, CAPSULELIST *list);
extern int MBCapsuleShopPriceGet(s16 capsuleNo, s16 playerNo);
extern int MBCapsuleUseMesGet(int capsuleNo);
extern void MBCapsuleNumInc(int capsuleNo, int num);
extern int MBCapsuleShopComGet(int playerNo, int *capsuleTbl, int num);
extern int MBCapsuleObjCreate(int capsuleNo, int unk);
extern void MBCapsuleObjLayerSet(int id, int layer);
extern void MBCapsuleObjPosSetV(int id, HuVecF *pos);
extern void MBCapsuleObjScaleSet(int id, float x, float y, float z);
extern void MBCapsuleObjKill(int id);
extern void MBCapsuleVecChase(float weight, HuVecF *src, HuVecF *target, HuVecF *out);
extern void MBCapsuleGlowEffBlendModeSet(int id, int mode);
extern int MBCapsuleGlowEffCreate2(void);
extern void MBCapsuleGlowEffKill(int id);
extern int MBCapsuleDescWinCreate(int capsuleNo);
extern int MBCapsuleRemove(int playerNo, BOOL cancelF);
extern void MBCapsulePlayerTake(int playerNo, int capsuleNo);
extern int MBPlayerCoinGet(int playerNo);
extern int MBPlayerCapsuleMaxGet(void);
extern int MBPlayerCapsuleNumGet(int playerNo);
extern s8 MBPlayerCapsuleGet(int playerNo, int idx);
extern BOOL MBPlayerCapsuleAdd(int playerNo, int capsuleNo);
/* void in player.c; called here with no prototype (implicit int), like Hu3D2Dto3D above. */
int MBPlayerCapsuleRemove();
extern void MBPlayerWinLoseVoicePlay(int playerNo, int motNo, int seId);
extern void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
extern BOOL MBPlayerStopWait(int playerNo);
extern BOOL MBPlayerRotateCheck(int playerNo);
extern void MBPlayerMasuWalkTo(int playerNo, int masuId, BOOL waitF);
extern void MBPlayerMasuWalkPos(int playerNo, HuVecF *pos, BOOL waitF);
extern void MBWalkNumDispSet(int playerNo, BOOL dispF);
extern void MBTamagoEnableSet(BOOL enableF);
extern void MBPauseDisableSet(BOOL disableF);
extern int MBCoinAddProcExec(int type, int playerNo, int coin, int a, int b, int c, int d, int e);
extern int MBMasuTypeSearch(s16 id, s16 type);
extern void MBStatusDispSetAll(BOOL dispF);
extern void MBStatusDispFocusSet(int playerNo, BOOL focusF);
extern BOOL MBStatusOffCheckAll(void);
extern void MBCameraViewSet(int playerNo, int view);
extern int MBTutorialCall(int no);
extern void MBComChoiceLeftSet(void);
extern void MBComChoiceRightSet(void);
extern void MBScrollExec(int playerNo, BOOL f);
extern int MBBoardDataNumGet(int dataNum);
extern u16 MBPadBtn(int playerNo);
extern u16 MBPadBtnDown(int playerNo);
extern s8 MBPadStkX(int padNo);
extern int MBAudFXPosPlay(int seId, HuVecF *pos);

/* State shared with the capsule launch helpers; only the fields used here are named. */
typedef struct CapsuleLaunch_s {
    /* 0x00 */ int readyF;
    /* 0x04 */ int unk04;
    /* 0x08 */ int model;
    /* 0x0C */ int masuId;
    /* 0x10 */ int playerNo;
    /* 0x14 */ float angle;
    /* 0x18 */ HuVecF pos;
    /* 0x24 */ HuVecF toPos;
    /* 0x30 */ HuVecF endPos;
} CAPSULELAUNCH;

extern void MBCapsuleModelMotionSet(int modelId, int time, int motNo, int nextMotNo, u32 attr, u32 nextAttr, BOOL shiftF, BOOL nextShiftF);
extern void MBCapsulePlayerMotionSet(int playerNo, int time, int motNo, int nextMotNo, u32 attr, int unk1C, BOOL shiftF, u32 nextAttr);
extern void MBCapsulePlayerMotionSet2(int playerNo, int time, int delay, int motNo, int nextMotNo, u32 attr, int unk1C, BOOL shiftF, u32 nextAttr);
extern void MBCapsulePlayerMotShiftSet(int modelId, int motionNo, u32 attr, BOOL shiftF);
extern void MBCapsulePlayerMotShiftWait(int playerNo, int motionNo, u32 attr, BOOL shiftF);
extern int MBCapsulePlayerPlace(int a, int masuId, int b);
extern float MBCapsuleAngleWrap(float a, float b);
extern float MBCapsuleAngleSumLerp(float t, float a, float b);
extern OMOBJ *MBCapsuleExplodeEffCreate(void);
extern void MBCapsuleExplodeEffKill(OMOBJ *obj);
extern void MBCapsuleDustHeavyAdd(OMOBJ *obj, HuVecF pos);
extern void MBCapsuleMotionSet(CAPSULELAUNCH *launch, HuVecF *start, HuVecF *end, float speed);
extern void MBCapsuleLaunchEventSet(void (*func)(void));
extern void MBCapsuleLaunchTimeCreate(HuVecF *start, HuVecF *mid, HuVecF *end, int type, int masuId, int capsuleNo, int playerNo, float startT, float endT, BOOL landF, BOOL flag2);
extern void MBCapsuleWipeEvent(void);
extern void MBPlayerRotSet(int playerNo, float x, float y, float z);
extern void MBPlayerMotionSpeedSet(int playerNo, float speed);
extern void MBCameraPlayerViewNextSnapSet(int playerNo, int view);
extern void MBCameraViewWarp(int playerNo, int view);
extern void MBAudFXDelaySet(int delay);

static u8 shopHelpInsertMes1[16];
static u8 shopHelpInsertMes2[16];

static void ShopObjUpdate(OMOBJ *obj);
static void ShopOpenSet(int shopNo, BOOL openF);
static void ShopEvent(SHOPVISIT *visit);
static void ShopKoopaEvent(SHOPVISIT *visit);
static int ShopGuideCreate(BOOL asyncF);
void MBShopVoicePlayPos(int type, int no, HuVecF *pos);
static int ShopMesGet(int mes);
static int ShopItemOpen(SHOPVISIT *visit, SHOPOFFER *offer, int offerNum, int speakerNo);

static int MiniKoopaMotFile[14] = {
    0x140002, 0x140005, 0x140006, 0x140007, 0x140008, 0x140010, 0x140011,
    0x140004, 0x140015, 0x140019, 0x14001E, 0x14001F, 0x140022, -1,
};
static int KoopaMotFile[9] = {
    0x110001, 0x110002, 0x110005, 0x110006, 0x110009, 0x110008, 0x11000A, 0x11000B, -1,
};

static OMOBJ *shopObj[SHOP_MAX];
static int ShopMasuNum;
static SHOPMODELHOOK ShopModelHook;
static SHOPMASUHOOK ShopMasuHook;
static BOOL ShopEventEnable;
static inline BOOL ShopMotionExecGet(int shopNo)
{
    SHOPWORK *work;
    OMOBJ *obj;

    obj = shopObj[shopNo];
    work = obj->data;

    return work->motionExecF;
}

static inline BOOL ShopPathFGet(int shopNo)
{
    SHOPWORK *work;
    OMOBJ *obj;

    obj = shopObj[shopNo];
    work = obj->data;

    return work->pathF;
}

static inline BOOL ShopOpenGet(int shopNo)
{
    SHOPWORK *work;
    OMOBJ *obj;

    obj = shopObj[shopNo];
    work = obj->data;

    return work->openF;
}

static inline int ShopMasuEndGet(int shopNo)
{
    SHOPWORK *work;
    OMOBJ *obj;

    obj = shopObj[shopNo];
    work = obj->data;

    return work->masuEndId;
}

static inline int ShopGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

static inline void ShopCoinAdd(int playerNo, int coin)
{
    MBCoinAddProcExec(0, playerNo, coin, 1, 1, 1, 0, 1);
}

static inline void ShopSpendAdd(int playerNo, int cost)
{
    GwPlayer[playerNo].unk3E += cost;
    if (GwPlayer[playerNo].unk3E > 999) {
        GwPlayer[playerNo].unk3E = 999;
    }
}

static inline SHOPWORK *ShopWorkGet(int shopNo)
{
    OMOBJ *obj = shopObj[shopNo];

    return obj->data;
}

static inline int ShopNoGet(int masuId)
{
    int i;

    for (i = 0; i < ShopMasuNum; i++) {
        SHOPWORK *work;
        OMOBJ *obj;

        obj = shopObj[i];
        work = obj->data;
        if (work->masuId == masuId) {
            return i;
        }
    }
    return -1;
}

static inline void ShopKoopaCoinAdd(int playerNo, int coin, int sign)
{
    MBCoinAddProcExec(0, playerNo, coin, sign, 1, 0, 1, 1);
}

/* Sets or clears the night flag of the shop on masuId. Clearing rebuilds the
   flag mask, but the final loop only reads it and never writes the bits back,
   so every other shop loses its night flag too (GwSystem.shopNightF ends up 0).
   Kept as in the original. */
static inline void ShopNightSet(int masuId, BOOL nightF)
{
    int nightFlag[3];
    int i;
    OMOBJ *obj;
    SHOPWORK *work;
    int shopNo;

    for (i = 0; i < ShopMasuNum; i++) {
        obj = shopObj[i];
        work = obj->data;
        if (work->masuId == masuId) {
            break;
        }
    }
    shopNo = i;
    work->nightF = nightF;
    if (nightF) {
        GwSystem.shopNightF |= 1 << i;
    } else {
        for (i = 0; i < ShopMasuNum; i++) {
            if (GwSystem.shopNightF & (1 << i)) {
                nightFlag[i] = TRUE;
            } else {
                nightFlag[i] = FALSE;
            }
        }
        GwSystem.shopNightF = 0;
        for (i = 0; i < ShopMasuNum; i++) {
            if (nightFlag[i] && i != shopNo) {
                GwSystem.shopNightF & (1 << i);
            }
        }
    }
}

static inline CAPSULELIST *ShopListAlloc(void)
{
    return HuMemDirectMallocNum(HEAP_HEAP, 0x240, 0x10000000);
}

static inline HuVecF ShopMasuPosGet(int shopNo)
{
    SHOPWORK *work;
    OMOBJ *obj;

    obj = shopObj[shopNo];
    work = obj->data;

    return work->masuPos;
}

static inline HuVecF ShopCapsulePosGet(int shopNo)
{
    SHOPWORK *work;
    OMOBJ *obj;

    obj = shopObj[shopNo];
    work = obj->data;

    return work->capsulePos;
}

static inline HuVecF ShopCounterPosGet(int shopNo)
{
    SHOPWORK *work;
    OMOBJ *obj;

    obj = shopObj[shopNo];
    work = obj->data;

    return work->shopPos;
}


void MBShopModelHookSet(SHOPMODELHOOK hook);
void MBShopMasuHookSet(SHOPMASUHOOK hook);

void MBShopEventEnableSet(BOOL enableF)
{
    ShopEventEnable = enableF;
}

void MBShopCreate(int dataNum, int motDataNum);

void MBShopInit(int dataNum)
{
    MBShopModelHookSet(NULL);
    MBShopMasuHookSet(NULL);
    MBShopCreate(dataNum, -1);
}

void MBShopModelHookInit(int dataNum, SHOPMODELHOOK hook)
{
    MBShopModelHookSet(hook);
    MBShopMasuHookSet(NULL);
    MBShopCreate(dataNum, -1);
}

void MBShopMasuHookInit(int dataNum, SHOPMASUHOOK hook)
{
    MBShopModelHookSet(NULL);
    MBShopMasuHookSet(hook);
    MBShopCreate(dataNum, -1);
}

/* Creates one shop object per shop space. A shop with no path link ends the scan. */
void MBShopCreate(int dataNum, int motDataNum)
{
    HuVecF shopPos;
    HuVecF masuPos;
    HuVecF rot;
    HuVecF dir;
    int pathMasuId[3];
    int motFileTbl[2];
    int masuId;
    int slot;
    int shopNo;
    int linkMasuId;
    int shopMasuId;
    int nextMasuId;
    OMOBJ *obj;
    int shopLinkMasuId;
    SHOPWORK *work;

    ShopEventEnable = TRUE;
    for (masuId = 0; masuId < SHOP_MAX; masuId++) {
        shopObj[masuId] = NULL;
    }
    shopNo = 0;
    motFileTbl[0] = motDataNum;
    motFileTbl[1] = -1;
    if (MBSaveNewF) {
        GwSystem.shopNightF = 0;
    }
    for (masuId = 1; masuId < MBMasuNumGet(); masuId++) {
        if (MBMasuTypeGet(masuId) != SHOP_MASU_TYPE) {
            continue;
        }
        linkMasuId = MBMasuMoveFlagFindLink(masuId, SHOP_MASU_FLAG_LINK);
        if (linkMasuId < 0) {
            break;
        }
        nextMasuId = MBMasuMoveFlagFindLink(linkMasuId, SHOP_MASU_FLAG_LINK);
        work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(SHOPWORK), 0x10000000);
        memset(work, 0, sizeof(SHOPWORK));
        shopMasuId = masuId;
        shopLinkMasuId = linkMasuId;
        MBMasuPosGet(shopMasuId, &shopPos);
        MBMasuPosGet(shopLinkMasuId, &masuPos);
        if (nextMasuId != -1) {
            work->pathF = TRUE;
            pathMasuId[0] = shopMasuId;
            pathMasuId[1] = shopLinkMasuId;
            pathMasuId[2] = nextMasuId;
            while ((nextMasuId = MBMasuMoveFlagFindLink(pathMasuId[2], SHOP_MASU_FLAG_LINK)) > 0) {
                pathMasuId[0] = pathMasuId[1];
                pathMasuId[1] = pathMasuId[2];
                pathMasuId[2] = nextMasuId;
            }
            MBMasuPosGet(pathMasuId[1], &work->shopPos);
            MBMasuPosGet(pathMasuId[2], &work->masuPos);
            shopPos = work->shopPos;
            masuPos = work->masuPos;
            shopLinkMasuId = pathMasuId[2];
            work->masuEndId = pathMasuId[1];
        } else {
            work->pathF = FALSE;
            work->masuEndId = -1;
            PSVECSubtract(&shopPos, &masuPos, &dir);
            if (PSVECMag(&dir) > 0.0f) {
                PSVECNormalize(&dir, &dir);
            }
            PSVECScale(&dir, &dir, 100.0f);
            PSVECAdd(&masuPos, &dir, &work->shopPos);
            work->shopPos.y = masuPos.y;
            MBMasuPosGet(shopLinkMasuId, &work->masuPos);
        }
        PSVECSubtract(&masuPos, &shopPos, &dir);
        if (PSVECMag(&dir) > 0.0f) {
            PSVECNormalize(&dir, &dir);
        }
        PSVECScale(&dir, &dir, 100.0f);
        PSVECAdd(&masuPos, &dir, &work->capsulePos);
        obj = shopObj[shopNo] = omAddObjEx(MBObjMan, -32768, 0, 0, -1, ShopObjUpdate);
        obj->data = work;
        if (dataNum <= 0) {
            work->modelId = -1;
        } else if (motDataNum != -1) {
            work->modelId = MBModelCreate(dataNum, motFileTbl, TRUE);
            work->modelMotionF = TRUE;
        } else {
            work->modelId = MBModelCreate(dataNum, NULL, TRUE);
            work->modelMotionF = FALSE;
        }
        PSVECSubtract(&shopPos, &masuPos, &dir);
        if (work->modelId != -1) {
            MBModelPosSetV(work->modelId, &masuPos);
            MBModelRotSet(work->modelId, 0.0f, (180.0 * (atan2(dir.x, dir.z) / M_PI)), 0.0f);
            MBMotionSpeedSet(work->modelId, 0.0f);
            MBModelMasuHookSet(work->modelId, shopLinkMasuId);
            MBModelMasuHookAttrSet(work->modelId, 2);
            MBModelPosSet(work->modelId, 0.0f, 0.0f, 0.0f);
        }
        work->shopNo = shopNo;
        work->masuId = shopMasuId;
        work->masuLinkId = shopLinkMasuId;
        work->reserved18 = 0;
        work->reserved1C = 0;
        work->motionExecF = FALSE;
        work->openF = FALSE;
        if (GwSystem.shopNightF & (1 << shopNo)) {
            work->nightF = TRUE;
        } else {
            work->nightF = FALSE;
        }
        work->nightModelId = -1;
        if (ShopModelHook != NULL) {
            ShopModelHook(work->modelId, shopNo);
        }
        if (ShopMasuHook != NULL) {
            ShopMasuHook(work->modelId, shopNo, work->masuId);
        }
        for (slot = 0; slot < SHOP_BACK_MAX; slot++) {
            work->backModelId[slot] = -1;
            work->backMotionNo[slot] = 0;
            work->backVisibleF[slot] = FALSE;
        }
        shopNo++;
    }
    ShopMasuNum = shopNo;
    for (masuId = 0; masuId < ShopMasuNum; masuId++) {
        obj = shopObj[masuId];
        work = obj->data;
        if (work->nightF) {
            shopPos = work->masuPos;
            MBModelRotGet(work->modelId, &rot);
            MBModelScaleSet(work->modelId, 1.0f, 0.001f, 1.0f);
            MBModelDispSet(work->modelId, FALSE);
            work->nightModelId = MBModelCreate(0x160030, NULL, TRUE);
            MBMotionSpeedSet(work->nightModelId, 0.0f);
            MBModelRotSetV(work->nightModelId, &rot);
            MBModelMasuHookSet(work->nightModelId, work->masuLinkId);
            MBModelMasuHookAttrSet(work->nightModelId, 2);
            MBModelPosSet(work->nightModelId, 0.0f, 0.0f, 0.0f);
        }
    }
}

void MBShopModelHookSet(SHOPMODELHOOK hook)
{
    ShopModelHook = hook;
}

void MBShopMasuHookSet(SHOPMASUHOOK hook)
{
    ShopMasuHook = hook;
}

void MBShopBackMotObjCreate(int dataNum, int motDataNum, int motNo, BOOL linkF, char *hookName);

void MBShopBackObjCreate(int dataNum, int motDataNum, int motNo, BOOL linkF)
{
    MBShopBackMotObjCreate(dataNum, motDataNum, motNo, linkF, NULL);
}

/* Attaches a model to every shop and picks its open and close behavior. */
void MBShopBackMotObjCreate(int dataNum, int motDataNum, int motNo, BOOL linkF, char *hookName)
{
    int motFileTbl[16];
    HuVecF pos;
    HuVecF rot;
    int shopIdx;
    int slot;

    for (shopIdx = 0; shopIdx < SHOP_MAX; shopIdx++) {
        OMOBJ *obj = shopObj[shopIdx];
        SHOPWORK *work;

        if (obj == NULL) {
            continue;
        }
        work = obj->data;
        for (slot = 0; slot < SHOP_BACK_MAX; slot++) {
            if (work->backModelId[slot] == -1) {
                break;
            }
        }
        if (motDataNum >= 0) {
            motFileTbl[0] = motDataNum;
            motFileTbl[1] = -1;
            work->backModelId[slot] = MBModelCreate(dataNum, motFileTbl, linkF);
        } else {
            work->backModelId[slot] = MBModelCreate(dataNum, NULL, linkF);
        }
        if (work->modelId != -1) {
            pos = work->masuPos;
            MBModelRotGet(work->modelId, &rot);
        } else {
            pos.x = pos.y = pos.z = 0.0f;
            rot.x = rot.y = rot.z = 0.0f;
        }
        if (hookName == NULL) {
            MBModelRotSetV(work->backModelId[slot], &rot);
            MBModelMasuHookSet(work->backModelId[slot], work->masuLinkId);
            MBModelMasuHookAttrSet(work->backModelId[slot], 2);
            MBModelPosSet(work->backModelId[slot], 0.0f, 0.0f, 0.0f);
        } else if (work->modelId != -1) {
            MBModelHookSet(work->modelId, hookName, work->backModelId[slot]);
        }
        work->backMotionNo[slot] = motNo;
        switch (work->backMotionNo[slot]) {
            case 0:
            case 1:
                MBMotionSpeedSet(work->backModelId[slot], 0.0f);
                break;
            case 2:
            case 3:
                MBMotionSpeedSet(work->backModelId[slot], 0.0f);
                break;
            case 4:
                MBModelAttrSet(work->backModelId[slot], 0x40000001);
                break;
        }
        if (work->backMotionNo[slot] == 1 || work->backMotionNo[slot] == 3) {
            work->backVisibleF[slot] = TRUE;
        }
        if (!work->backVisibleF[slot]) {
            MBModelDispSet(work->backModelId[slot], FALSE);
        }
    }
}

/* Returns the model shown for the shop, honoring the night replacement. */
int MBShopModelGet(int shopNo)
{
    OMOBJ *obj = shopObj[shopNo];
    SHOPWORK *work = obj->data;

    if (work->nightF) {
        return work->nightModelId;
    }
    return work->modelId;
}

int MBShopMasuModelGet(int masuId)
{
    SHOPWORK *work;
    OMOBJ *obj;
    SHOPWORK *work2;
    int modelId;
    OMOBJ *obj2;
    int i;

    for (i = 0; i < ShopMasuNum; i++) {
        obj = shopObj[i];
        work = obj->data;
        if (work->masuId == masuId) {
            break;
        }
    }
    obj2 = shopObj[i];
    work2 = obj2->data;
    if (work2->nightF) {
        modelId = work2->nightModelId;
    } else {
        modelId = work2->modelId;
    }
    return modelId;
}

static void ShopObjUpdate(OMOBJ *obj)
{
    SHOPWORK *work = obj->data;
    int slot;

    if (MBKillCheck() || shopObj[work->shopNo] == NULL) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (work->motionExecF && work->modelId != -1) {
        if (work->openF) {
            if (MBMotionTimeGet(work->modelId) >= MBMotionMaxTimeGet(work->modelId)) {
                work->motionExecF = FALSE;
            }
        } else {
            if (work->modelMotionF) {
                if (MBMotionTimeGet(work->modelId) >= MBMotionMaxTimeGet(work->modelId)) {
                    work->motionExecF = FALSE;
                }
            } else if (MBMotionTimeGet(work->modelId) <= 0.0f) {
                work->motionExecF = FALSE;
            }
            if (!work->motionExecF) {
                for (slot = 0; slot < SHOP_BACK_MAX; slot++) {
                    if (work->backModelId[slot] != -1 && !work->backVisibleF[slot]) {
                        MBModelDispSet(work->backModelId[slot], FALSE);
                    }
                }
            }
        }
    }
}

static void ShopOpenSet(int shopNo, BOOL openF)
{
    OMOBJ *obj = shopObj[shopNo];
    SHOPWORK *work = obj->data;
    int slot;

    if (work->modelId == -1) {
        return;
    }
    work->motionExecF = TRUE;
    work->openF = openF;
    if (work->openF) {
        MBAudFXPlay(0x42E);
        MBMotionSet(work->modelId, 0, 0);
        MBMotionSpeedSet(work->modelId, 1.0f);
        for (slot = 0; slot < SHOP_BACK_MAX; slot++) {
            if (work->backModelId[slot] == -1) {
                continue;
            }
            switch (work->backMotionNo[slot]) {
                case 0:
                case 1:
                case 2:
                case 3:
                    MBMotionTimeSet(work->backModelId[slot], 0.0f);
                    MBMotionSpeedSet(work->backModelId[slot], 1.0f);
                    MBModelDispSet(work->backModelId[slot], TRUE);
                    break;
                default:
                    MBModelDispSet(work->backModelId[slot], TRUE);
                    break;
            }
        }
    } else {
        MBAudFXPlay(0x42F);
        if (work->modelMotionF) {
            MBMotionSet(work->modelId, 1, 0);
            MBMotionSpeedSet(work->modelId, 1.0f);
        } else {
            MBMotionSpeedSet(work->modelId, -1.0f);
        }
        for (slot = 0; slot < SHOP_BACK_MAX; slot++) {
            if (work->backModelId[slot] == -1) {
                continue;
            }
            switch (work->backMotionNo[slot]) {
                case 0:
                case 1:
                    MBMotionSpeedSet(work->backModelId[slot], -1.0f);
                    break;
                case 2:
                case 3:
                    MBMotionTimeSet(work->backModelId[slot], 0.0f);
                    MBMotionSpeedSet(work->backModelId[slot], 1.0f);
                    break;
            }
        }
    }
}

extern BOOL MBBranchCheck(int masuId);
extern void MBCameraModelViewSet(s16 modelId, HuVecF *rot, HuVecF *offset, float zoom, float time, int maxTime);
extern void MBCameraMasuViewSet(s16 masuId, HuVecF *rot, HuVecF *offset, float zoom, float time, int maxTime);
extern void MBCameraQuakeSet(int time, float amp);
extern void MBWipeFadeInMain(int time);
extern int MBMusCheck(int chan);
extern int MBCapsuleKillerDustEffAdd(OMOBJ *obj, HuVecF pos, HuVecF vel, float a, float b, float c, float d, GXColor color);
extern void MBCapsuleExplodeEffScaleSet(OMOBJ *obj, int id, float scale);

static int ShopKoopaCreate(BOOL asyncF, s8 *motTbl);
static int ShopMiniKoopaCreate(BOOL asyncF, s8 *motTbl);

#define SHOP_FRAND() (MBRandMod(0x10000000) * 3.7252903e-9f)

/* Both halves of a dust effect id returned by MBCapsuleKillerDustEffAdd get the same scale. */
#define SHOP_DUST_SCALE_SET(eff, ret) \
    do { \
        if ((ret) >= 0) { \
            MBCapsuleExplodeEffScaleSet((eff), (ret) & 0xFFFF, 0.95f); \
            MBCapsuleExplodeEffScaleSet((eff), (u32)(ret) >> 16, 0.95f); \
        } \
    } while (0)

/* Day to night swap: a Koopa stomps down on one shop and turns it into a night shop. */
void MBShopKoopaTimeEvent(s32 arg)
{
    static HuVecF viewOfs = { 0.0f, 100.0f, 0.0f };
    static HuVecF viewRot = { -20.0f, 0.0f, 0.0f };
    static int timeTbl[7][2] = { { 0, 450 }, { 1, 600 }, { 2, 530 }, { 3, 300 }, { 4, 300 }, { 5, 300 }, { -1, 450 } };
    static s8 koopaMot[8] = { 1, 2, 3, 4, 6, 7, 8, -1 };
    static s8 miniKoopaMot[3] = { 1, 6, -1 };
    HuVecF masuPos;
    HuVecF rot;
    HuVecF pos;
    HuVecF pos2;
    HuVecF diff;
    HuVecF lowPos;
    HuVecF highPos;
    int cand[SHOP_MAX];
    int mini[2];
    OMOBJ *obj;
    SHOPWORK *work;
    float t;
    float yOfs;
    float scale;
    float angle;
    int masuId;
    int shopNo;
    GXColor color;
    int unused = 0;
    int candNum;
    int koopa;
    int ret;
    OMOBJ *explodeEff;
    int steps;
    int camModel;
    int baseMasuId;
    int i;
    int j;

    if (MBShopKoopaCheck()) {
        candNum = 0;
        for (i = 0; i < ShopMasuNum; i++) {
            obj = shopObj[i];
            work = obj->data;
            if (MBBranchCheck(work->masuId) && !work->nightF) {
                cand[candNum] = i;
                candNum++;
            }
        }
        shopNo = cand[MBRandMod(candNum)];
        obj = shopObj[shopNo];
        work = obj->data;
        masuId = work->masuId;
        ShopNightSet(work->masuId, TRUE);
        explodeEff = MBCapsuleExplodeEffCreate();
        for (i = 0; timeTbl[i][0] >= 0; i++) {
            if (timeTbl[i][0] == GWBoardNoGet()) {
                break;
            }
        }
        yOfs = timeTbl[i][1];
        baseMasuId = MBMasuMoveFlagFindPath(-1, 0x8000);
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, FALSE);
        }
        camModel = MBModelCreate(0xF004A, NULL, FALSE);
        MBModelDispSet(camModel, FALSE);
        koopa = ShopKoopaCreate(FALSE, koopaMot);
        MBMotionSet(koopa, 1, 0x40000001);
        MBMasuPosGet(baseMasuId, &masuPos);
        pos = masuPos;
        pos.z -= 100.0f;
        MBModelPosSetV(koopa, &pos);
        for (i = 0; i < 1; i++) {
            mini[i] = ShopMiniKoopaCreate(FALSE, miniKoopaMot);
            MBMotionSet(mini[i], 1, 0x40000001);
            MBMasuPosGet(baseMasuId, &masuPos);
            pos = masuPos;
            if (i == 0) {
                pos.x -= 150.0f;
            } else {
                pos.x += 150.0f;
            }
            MBModelPosSetV(mini[i], &pos);
        }
        work->nightModelId = MBModelCreate(0x160030, NULL, TRUE);
        MBMotionSpeedSet(work->nightModelId, 0.0f);
        MBModelDispSet(work->nightModelId, FALSE);
        MBCameraModelViewSet(koopa, &viewRot, &viewOfs, 1000.0f, -1.0f, -1);
        MBCameraMotionWait();
        MBMusPlay(0, 0x16, 0x7F, 0);
        MBWipeFadeInMain(60);
        MBAudFXPlay(0x34D);
        MBCapsuleModelMotionSet(koopa, 0, 3, 1, 0, 0x40000001, 1, 1);
        MBWinCreate(1, MESSNUM(0x1D, 0x3E), 7);
        MBTopWinPlayerDisable(-1);
        MBTopWinWait();
        while (MBMotionShiftIDGet(koopa) != -1 || MBMotionGet(koopa) != 1) {
            HuPrcVSleep();
        }
        while (MBMotionShiftIDGet(koopa) != -1) {
            HuPrcVSleep();
        }
        MBAudFXPlay(0x351);
        MBMotionShiftSet(koopa, 6, 60.0f, 8.0f, 0);
        MBWinCreate(1, MESSNUM(0x1D, 0x3F), 7);
        MBTopWinPlayerDisable(-1);
        MBTopWinWait();
        while (MBMotionShiftIDGet(koopa) != -1) {
            HuPrcVSleep();
        }
        while (!MBMotionEndCheck(koopa)) {
            HuPrcVSleep();
        }
        MBAudFXDelaySet(5);
        MBAudFXPlay(0x34F);
        MBMotionShiftSet(koopa, 4, 0.0f, 8.0f, 0);
        HuPrcSleep(18);
        for (i = 0; i < 1; i++) {
            MBMotionShiftSet(mini[i], 6, 0.0f, 8.0f, 0);
        }
        HuPrcSleep(72);
        MBWipeSpecialFadeInCreate(3, 30);
        MBModelDispSet(koopa, FALSE);
        for (i = 0; i < 1; i++) {
            MBModelKill(mini[i]);
        }
        MBModelPosSetV(camModel, &work->masuPos);
        rot.x = -30.0f;
        rot.y = rot.z = 0.0f;
        pos2.y = 100.0f;
        pos2.x = pos2.z = 0.0f;
        MBCameraModelViewSet(camModel, &rot, &pos2, 2200.0f, -1.0f, 1);
        MBCameraMotionWait();
        MBWipeSpecialFadeOutCreate(3, 30);
        lowPos = work->masuPos;
        highPos = lowPos;
        highPos.y += 1000.0f;
        MBMotionSet(koopa, 7, 0);
        MBModelDispSet(koopa, TRUE);
        for (i = 1; i <= 60U; i++) {
            t = i / 60.0f;
            MBCapsuleVecChase(cos((M_PI * (90.0f * t)) / 180.0), &lowPos, &highPos, &pos);
            MBModelPosSetV(koopa, &pos);
            MBModelRotSet(koopa, 0.0f, 1080.0f * t, 0.0f);
            if (pos.y < lowPos.y + yOfs) {
                scale = (pos.y - lowPos.y) / yOfs;
                if (scale < 0.001f) {
                    scale = 0.001f;
                }
                MBModelScaleSet(work->modelId, 1.0f, scale, 1.0f);
            }
            HuPrcVSleep();
        }
        MBModelScaleSet(work->modelId, 1.0f, 0.001f, 1.0f);
        MBModelDispSet(work->modelId, FALSE);
        for (i = 0; i < MBPlayerNum; i++) {
            omVibrate(i, 20, 20, 0);
        }
        MBAudFXPlay(0x34C);
        MBCapsuleDustHeavyAdd(explodeEff, pos);
        MBCapsuleDustHeavyAdd(explodeEff, pos);
        for (i = 0; i < 64; i++) {
            pos2.x = pos.x + 4.0f * (100.0f * (-0.5f + SHOP_FRAND()));
            pos2.y = pos.y + 100.0f * SHOP_FRAND();
            pos2.z = pos.z + 4.0f * (100.0f * (-0.5f + SHOP_FRAND()));
            diff.x = diff.y = diff.z = 0.0f;
            color.r = color.g = color.b = 0;
            color.a = 127.0f + 64.0f * SHOP_FRAND();
            ret = MBCapsuleKillerDustEffAdd(explodeEff, pos2, diff, 100.0f * (1.5f + 0.5f * SHOP_FRAND()),
                5.0f * (-0.5f + SHOP_FRAND()), 100.0f * (0.75f + 0.25f * SHOP_FRAND()), 0.3f + 0.2f * SHOP_FRAND(),
                color);
            SHOP_DUST_SCALE_SET(explodeEff, ret);
        }
        MBCameraQuakeSet(60, 200.0f);
        MBMotionShiftSet(koopa, 8, 0.0f, 8.0f, 0);
        for (i = 0; i < 30U; i++) {
            for (j = 0; j < 4; j++) {
                pos2.x = pos.x + 4.0f * (100.0f * (-0.5f + SHOP_FRAND()));
                pos2.y = pos.y + 100.0f * SHOP_FRAND();
                pos2.z = pos.z + 4.0f * (100.0f * (-0.5f + SHOP_FRAND()));
                PSVECSubtract(&pos2, &pos, &diff);
                PSVECNormalize(&diff, &diff);
                diff.y = 0.0f;
                PSVECScale(&diff, &diff, 100.0f * (0.05f + 0.05f * SHOP_FRAND()));
                color.r = color.g = color.b = 0;
                color.a = 127.0f + 64.0f * SHOP_FRAND();
                ret = MBCapsuleKillerDustEffAdd(explodeEff, pos2, diff, 100.0f * (2.5f + 0.75f * SHOP_FRAND()),
                    5.0f * (-0.5f + SHOP_FRAND()), 100.0f * (0.75f + 0.25f * SHOP_FRAND()),
                    0.3f + 0.2f * SHOP_FRAND(), color);
                SHOP_DUST_SCALE_SET(explodeEff, ret);
            }
            HuPrcVSleep();
        }
        HuPrcSleep(30);
        MBMasuPosGet(work->masuId, &masuPos);
        PSVECSubtract(&masuPos, &work->masuPos, &pos2);
        angle = MBCapsuleAngleWrap(0.0f, 180.0 * (atan2(pos2.x, pos2.z) / M_PI));
        steps = fabs(angle) / 5.0;
        angle = 180.0 * (atan2(pos2.x, pos2.z) / M_PI);
        MBMotionShiftSet(koopa, 2, 0.0f, 8.0f, 0x40000001);
        for (i = 1; i <= steps; i++) {
            t = (float)i / (float)steps;
            if (MBMotionTimeGet(koopa) == 9.0f || MBMotionTimeGet(koopa) == 29.0f) {
                MBAudFXPlay(0x34B);
            }
            MBModelRotSet(koopa, 0.0f, MBCapsuleAngleSumLerp(t, 0.0f, angle), 0.0f);
            HuPrcVSleep();
        }
        MBAudFXPlay(0x350);
        MBMotionShiftSet(koopa, 7, 0.0f, 8.0f, 0);
        HuPrcSleep(15);
        for (i = 1; i <= 60U; i++) {
            t = i / 60.0f;
            MBCapsuleVecChase(t, &work->masuPos, &masuPos, &pos);
            pos.y += 4.0 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0));
            MBModelPosSetV(koopa, &pos);
            MBCapsuleVecChase(t, &work->masuPos, &masuPos, &pos2);
            MBModelPosSetV(camModel, &pos2);
            HuPrcVSleep();
        }
        MBMotionShiftSet(koopa, 8, 0.0f, 8.0f, 0);
        for (i = 0; i < MBPlayerNum; i++) {
            omVibrate(i, 20, 7, 3);
        }
        MBAudFXPlay(0x34C);
        MBCameraQuakeSet(15, 50.0f);
        HuPrcSleep(15);
        MBMotionShiftSet(koopa, 2, 0.0f, 8.0f, 0x40000001);
        for (i = 1; i <= steps; i++) {
            t = (float)i / (float)steps;
            if (MBMotionTimeGet(koopa) == 9.0f || MBMotionTimeGet(koopa) == 29.0f) {
                MBAudFXPlay(0x34B);
            }
            MBModelRotSet(koopa, 0.0f, MBCapsuleAngleSumLerp(t, angle, 0.0f), 0.0f);
            HuPrcVSleep();
        }
        while (MBMotionShiftIDGet(koopa) != -1) {
            HuPrcVSleep();
        }
        MBAudFXPlay(0x34D);
        MBCapsuleModelMotionSet(koopa, 0, 3, 1, 0, 0x40000001, 1, 1);
        MBWinCreate(1, MESSNUM(0x1D, 0x40), 7);
        MBTopWinPlayerDisable(-1);
        MBTopWinWait();
        while (MBMotionShiftIDGet(koopa) != -1 || MBMotionGet(koopa) != 1) {
            HuPrcVSleep();
        }
        MBMasuPosGet(work->masuId, &masuPos);
        PSVECSubtract(&work->masuPos, &masuPos, &pos2);
        angle = MBCapsuleAngleWrap(0.0f, 180.0 * (atan2(pos2.x, pos2.z) / M_PI));
        steps = fabs(angle) / 5.0;
        angle = 180.0 * (atan2(pos2.x, pos2.z) / M_PI);
        MBMotionShiftSet(koopa, 2, 0.0f, 8.0f, 0x40000001);
        for (i = 1; i <= steps; i++) {
            t = (float)i / (float)steps;
            if (MBMotionTimeGet(koopa) == 9.0f || MBMotionTimeGet(koopa) == 29.0f) {
                MBAudFXPlay(0x34B);
            }
            MBModelRotSet(koopa, 0.0f, MBCapsuleAngleSumLerp(t, 0.0f, angle), 0.0f);
            HuPrcVSleep();
        }
        while (MBMotionShiftIDGet(koopa) != -1) {
            HuPrcVSleep();
        }
        MBAudFXDelaySet(5);
        MBAudFXPlay(0x34F);
        MBCapsulePlayerMotShiftSet(koopa, 4, 0, 1);
        for (i = 1; i <= 30U; i++) {
            t = i / 30.0f;
            MBCapsuleVecChase(t, &masuPos, &work->masuPos, &pos2);
            MBModelPosSetV(camModel, &pos2);
            HuPrcVSleep();
        }
        lowPos = work->masuPos;
        highPos = lowPos;
        highPos.y += 1000.0f;
        MBModelRotGet(work->modelId, &rot);
        MBModelRotSetV(work->nightModelId, &rot);
        MBModelDispSet(work->nightModelId, TRUE);
        for (i = 1; i <= 30U; i++) {
            t = i / 30.0f;
            MBCapsuleVecChase(cos((M_PI * (90.0f * t)) / 180.0), &lowPos, &highPos, &pos);
            MBModelPosSetV(work->nightModelId, &pos);
            HuPrcVSleep();
        }
        MBModelMasuHookSet(work->nightModelId, work->masuLinkId);
        MBModelMasuHookAttrSet(work->nightModelId, 2);
        MBModelPosSet(work->nightModelId, 0.0f, 0.0f, 0.0f);
        MBAudFXPlay(0x439);
        MBCameraQuakeSet(45, 200.0f);
        for (i = 0; i < 30U; i++) {
            for (j = 0; j < 4; j++) {
                pos2.x = pos.x + 4.0f * (100.0f * (-0.5f + SHOP_FRAND()));
                pos2.y = pos.y + 100.0f * (SHOP_FRAND());
                pos2.z = pos.z + 4.0f * (100.0f * (-0.5f + SHOP_FRAND()));
                PSVECSubtract(&pos2, &pos, &diff);
                PSVECNormalize(&diff, &diff);
                diff.y = 0.0f;
                PSVECScale(&diff, &diff, 100.0f * (0.05f + 0.05f * SHOP_FRAND()));
                color.r = color.g = color.b = 0;
                color.a = 127.0f + 64.0f * SHOP_FRAND();
                ret = MBCapsuleKillerDustEffAdd(explodeEff, pos2, diff, 100.0f * (2.5f + 0.75f * SHOP_FRAND()),
                    5.0f * (-0.5f + SHOP_FRAND()), 100.0f * (0.75f + 0.25f * SHOP_FRAND()),
                    0.3f + 0.2f * SHOP_FRAND(), color);
                SHOP_DUST_SCALE_SET(explodeEff, ret);
            }
            HuPrcVSleep();
        }
        HuPrcSleep(30);
        pos2.y = 100.0f;
        pos2.x = pos2.z = 0.0f;
        MBCameraModelViewSet(koopa, NULL, &pos2, 1500.0f, -1.0f, 60);
        MBCameraMotionWait();
        MBMotionShiftSet(koopa, 2, 0.0f, 8.0f, 0x40000001);
        for (i = 1; i <= steps; i++) {
            t = (float)i / (float)steps;
            if (MBMotionTimeGet(koopa) == 9.0f || MBMotionTimeGet(koopa) == 29.0f) {
                MBAudFXPlay(0x34B);
            }
            MBModelRotSet(koopa, 0.0f, MBCapsuleAngleSumLerp(t, angle, 0.0f), 0.0f);
            HuPrcVSleep();
        }
        while (MBMotionShiftIDGet(koopa) != -1) {
            HuPrcVSleep();
        }
        MBAudFXPlay(0x352);
        MBCapsuleModelMotionSet(koopa, 0, 3, 1, 0, 0x40000001, 1, 1);
        MBWinCreate(1, MESSNUM(0x1D, 0x41), 7);
        MBTopWinPlayerDisable(-1);
        MBTopWinWait();
        while (MBMotionShiftIDGet(koopa) != -1 || MBMotionGet(koopa) != 1) {
            HuPrcVSleep();
        }
        MBMusFadeOutSpeed(0, 1000);
        MBWipeFadeOut();
        while (MBMusCheck(0)) {
            HuPrcVSleep();
        }
        MBCameraMasuViewSet(baseMasuId, NULL, NULL, 1000.0f, -1.0f, -1);
        MBCameraMotionWait();
        MBModelKill(koopa);
        MBModelKill(camModel);
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, TRUE);
        }
        if (explodeEff != NULL) {
            MBCapsuleExplodeEffKill(explodeEff);
        }
    }
}

BOOL MBShopKoopaCheck(void)
{
    int nightNum;
    int i;
    SHOPWORK *work;
    OMOBJ *obj;
    /* MATCH HACK */
    (void)20.0f;
    (void)2.0f;
    (void)3.0;

    if (GWBoardNoGet() == 3 || GWBoardNoGet() == 4 || GWBoardNoGet() == 5) {
        return FALSE;
    }
    nightNum = 0;
    for (i = 0; i < ShopMasuNum; i++) {
        obj = shopObj[i];
        work = obj->data;
        if (work->nightF) {
            nightNum++;
        }
    }
    if (nightNum <= 0) {
        return TRUE;
    }
    return FALSE;
}

/* Entry point called when a player lands on a shop space. */
int MBShopMasuEvent(int playerNo, int masuId)
{
    OMOBJ *obj;
    SHOPVISIT *visit;
    void *visitBuf;
    int i;
    SHOPWORK *work;

    MBWalkNumDispSet(playerNo, FALSE);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 4.0f, 0x40000001);
    MBTamagoEnableSet(FALSE);
    visitBuf = HuMemDirectMallocNum(HEAP_HEAP, sizeof(SHOPVISIT), 0x10000000);
    visit = visitBuf;
    memset(visit, 0, sizeof(SHOPVISIT));
    visit->playerNo = playerNo;
    visit->masuId = masuId;
    MBPauseDisableSet(TRUE);
    for (i = 0; i < ShopMasuNum; i++) {
        obj = shopObj[i];
        work = obj->data;
        if (work->masuId == masuId) {
            break;
        }
    }
    if (!work->nightF) {
        ShopEvent(visit);
    } else {
        ShopKoopaEvent(visit);
    }
    HuMemDirectFree(visit);
    MBPauseDisableSet(FALSE);
    MBWalkNumDispSet(playerNo, TRUE);
    MBTamagoEnableSet(TRUE);
    return 0;
}

/* Capsule shop visit: walk to the counter, show the offers and handle one purchase. */
static void ShopEvent(SHOPVISIT *visit)
{
    static int guideMotFile[7][4] = {
        { 0x160001, 0x160005, 0x160004, -1 },
        { 0x16000C, 0x16000E, 0x16000F, -1 },
        { 0x160014, 0x160015, 0x160016, -1 },
        { 0x16001A, 0x16001E, 0x16001D, -1 },
        { 0x160022, 0x160024, 0x160025, -1 },
        { 0x16002A, 0x16002D, 0x16002C, -1 },
        { 0x160001, 0x160005, 0x160004, -1 },
    };
    static int guideModelFile[7][4] = {
        { 0, 0x160000, 0xC, 30 },
        { 1, 0x16000B, 0xD, 0 },
        { 2, 0x160013, 0xE, 50 },
        { 3, 0x160019, 0xF, 30 },
        { 4, 0x160021, 0x10, 0 },
        { 5, 0x160029, 0x11, 50 },
        { -1, 0x160000, 0xC, 30 },
    };
    static HuVecF capsuleOfsTbl[3][3] = {
        { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
        { { 90.0f, 50.0f, 0.0f }, { -90.0f, 50.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
        { { 90.0f, 50.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -90.0f, 50.0f, 0.0f } },
    };
    static HuVecF lightPos = { -10000.0f, 10000.0f, -10000.0f };
    static HuVecF lightDir = { 1.0f, -1.0f, -1.0f };
    static GXColor lightColor = { 255, 255, 255, 255 };
    SHOPOFFER *offerP;
    int shopNo;
    int discardIdx;
    HuVecF playerPos;
    HuVecF masuPos;
    HuVecF eventPos;
    HuVecF dir;
    HuVecF shopPos;
    HuVecF savePos;
    CAPSULELIST *shopList;
    int light;
    int a;
    HuVecF ofs;
    int b;
    BOOL doneF;
    int sel;
    float angle;
    int removed;
    int shopCapsuleNum;
    int dataStat;
    int *guideInfo;
    int *motFile;
    int spareModel;
    int capsuleObj[3];
    SHOPOFFER offer[3];
    int masuId;
    int guide;
    int walkNum;
    int prevMasuId;
    int i;
    int next;
    SHOPOFFER tmpOffer;
    BOOL saveCoinF;
    int offerNum;
    int speakerNo;
    int walkMasuId[16];
    int comCapsule[3];

    if (!ShopEventEnable) {
        return;
    }
    guide = spareModel = light = -1;
    for (i = 0; i < 3; i++) {
        capsuleObj[i] = -1;
    }
    for (i = 0; guideModelFile[i][0] >= 0; i++) {
        if (guideModelFile[i][0] == GWBoardNoGet()) {
            break;
        }
    }
    guideInfo = guideModelFile[i];
    motFile = guideMotFile[i];
    speakerNo = guideInfo[2];
    dataStat = MBDataDirReadAsync(0x160000);
    MBPlayerMotionShiftSet(visit->playerNo, 1, 0.0f, 8.0f, 0x40000001);
    MBPlayerPosFixSnapSet(visit->playerNo, TRUE);
    shopNo = ShopNoGet(visit->masuId);
    shopList = ShopListAlloc();
    shopCapsuleNum = MBCapsuleShopListGet(visit->playerNo, shopList);
    offerP = offer;
    for (i = 0, offerNum = 0; i < 3 && i < shopCapsuleNum; i++, offerP++) {
        offerP->capsuleNo = shopList[i].id;
        offerP->cost = MBCapsuleShopPriceGet((s16)offerP->capsuleNo, (s16)visit->playerNo);
        offerP->mes = MBCapsuleUseMesGet(offerP->capsuleNo);
        sprintf(offerP->costText, "%d", offerP->cost);
        offerNum++;
    }
    for (i = 0, offerP = offer; i < offerNum; i++, offerP++) {
        if (offerP->cost > MBPlayerCoinGet(visit->playerNo)) {
            offerP->capsuleNo = 0;
            offerP->cost = MBCapsuleShopPriceGet((s16)offerP->capsuleNo, (s16)visit->playerNo);
        offerP->mes = MBCapsuleUseMesGet(offerP->capsuleNo);
        sprintf(offerP->costText, "%d", offerP->cost);
        }
    }
    for (i = 0, offerP = offer; i < offerNum; i++, offerP++) {
        MBCapsuleNumInc(offerP->capsuleNo, 1);
    }
    for (i = 0; i < 64 && offerNum >= 2; i++) {
        a = MBRandMod(offerNum);
        b = MBRandMod(offerNum);
        if (a != b) {
            tmpOffer = offer[a];
            /* Both writes target offer[a]: the original restores it instead of swapping. */
            offer[a] = offer[b];
            offer[a] = tmpOffer;
        }
    }
    HuMemDirectFree(shopList);
    HuPrcVSleep();
    if (GWTeamFGet()) {
        MBPlayerPosFixSnapSet(visit->playerNo, TRUE);
        MBPlayerStopWait(visit->playerNo);
    }
    if (!_CheckFlag(MB_FLAG_TUTORIAL)) {
        if (GwSystem.turnNo >= GwSystem.turnMax) {
            MBShopVoicePlay(-1, 1);
            MBWinCreate(1, ShopMesGet(MESSNUM(0x1D, 10)), speakerNo);
            MBTopWinWait();
            goto cleanup;
        }
        if (MBPlayerCoinGet(visit->playerNo) > 4) {
            MBWinCreateChoice(1, ShopMesGet(MESSNUM(0x1D, 2)), -1, 0);
            if (GwPlayer[visit->playerNo].comF) {
                saveCoinF = FALSE;
                if (MBMasuTypeSearch(visit->masuId, 7) < GwPlayer[visit->playerNo].walkNum) {
                    saveCoinF = TRUE;
                }
                if (MBMasuTypeSearch(visit->masuId, 7) < 20 && MBPlayerCoinGet(visit->playerNo) < 25
                    && MBPlayerCoinGet(visit->playerNo) >= 20) {
                    saveCoinF = TRUE;
                }
                if (GWTeamFGet() && MBPlayerCoinGet(visit->playerNo) < 25
                    && MBPlayerCoinGet(visit->playerNo) >= 20) {
                    saveCoinF = TRUE;
                }
                if (MBRandMod(0x10000000) * 3.7252903e-9f < 0.7f && !saveCoinF
                    && MBPlayerCapsuleNumGet(visit->playerNo) < MBPlayerCapsuleMaxGet()) {
                    MBComChoiceLeftSet();
                } else {
                    MBComChoiceRightSet();
                }
            }
            MBTopWinWait();
            if (MBTopWinChoiceGet() == 0 && MBTopWinChoiceGet() != -1) {
                goto enter_shop;
            }
        } else {
            MBShopVoicePlay(-1, 2);
            MBWinCreate(1, ShopMesGet(MESSNUM(0x1D, 3)), speakerNo);
            MBTopWinWait();
        }
        goto cleanup;
    } else {
        if (MBTutorialCall(20) == 1) {
            goto enter_shop;
        }
        goto cleanup;
    }
enter_shop:
    for (i = 0; i < offerNum; i++) {
        OMOBJ *obj;
        SHOPWORK *work;

        capsuleObj[i] = MBCapsuleObjCreate(offer[i].capsuleNo, 0);
        MBCapsuleObjLayerSet(capsuleObj[i], 3);
        masuPos = ShopMasuPosGet(shopNo);
        shopPos = ShopCounterPosGet(shopNo);
        PSVECSubtract(&masuPos, &shopPos, &dir);
        eventPos = masuPos;
        eventPos.y += 100.0f;
        ofs = capsuleOfsTbl[offerNum - 1][i];
        eventPos.x += ofs.y * sin((M_PI * (ofs.x + (180.0 * (atan2(dir.x, dir.z) / M_PI)))) / 180.0);
        eventPos.z += ofs.y * cos((M_PI * (ofs.x + (180.0 * (atan2(dir.x, dir.z) / M_PI)))) / 180.0);
        MBCapsuleObjPosSetV(capsuleObj[i], &eventPos);
        MBCapsuleObjScaleSet(capsuleObj[i], 0.5f, 0.5f, 0.5f);
        HuPrcVSleep();
    }
    if (dataStat != -1) {
        MBDataAsyncWait(dataStat);
    }
    guide = ShopGuideCreate(TRUE);
    MBModelDispSet(guide, TRUE);
    light = Hu3DLLightCreateV(MBModelIDGet(guide), &lightPos, &lightDir, &lightColor);
    Hu3DLLightStaticSet(MBModelIDGet(guide), light, TRUE);
    Hu3DLLightInfinitytSet(MBModelIDGet(guide), light);
    masuPos = ShopMasuPosGet(shopNo);
    shopPos = ShopCounterPosGet(shopNo);
    MBMasuPosGet(visit->masuId, &playerPos);
    PSVECSubtract(&masuPos, &shopPos, &dir);
    eventPos = ShopCapsulePosGet(shopNo);
    eventPos.y += guideInfo[3];
    MBModelPosSetV(guide, &eventPos);
    MBModelRotSet(guide, 0.0f, 180.0 + ((atan2(dir.x, dir.z) / M_PI) * 180.0), 0.0f);
    MBMotionSet(guide, 1, 0x40000001);
    ShopOpenSet(shopNo, TRUE);
    omVibrate(visit->playerNo, 20, 7, 3);
    masuPos = ShopMasuPosGet(shopNo);
    shopPos = ShopCounterPosGet(shopNo);
    MBMasuPosGet(visit->masuId, &playerPos);
    PSVECSubtract(&shopPos, &playerPos, &dir);
    angle = (atan2(dir.x, dir.z) / M_PI) * 180.0;
    MBPlayerRotateStart(visit->playerNo, angle, 15);
    while (!MBPlayerRotateCheck(visit->playerNo)) {
        HuPrcVSleep();
    }
    while (ShopMotionExecGet(shopNo)) {
        HuPrcVSleep();
    }
    savePos = playerPos;
    shopPos = ShopCounterPosGet(shopNo);
    MBStatusDispSetAll(FALSE);
    MBCameraViewSet(visit->playerNo, 0);
    MBPlayerPosFixSnapSet(visit->playerNo, FALSE);
    if (ShopPathFGet(shopNo)) {
        walkNum = 1;
        walkMasuId[0] = masuId = GwPlayer[visit->playerNo].masuId;
        while (masuId != ShopMasuEndGet(shopNo)) {
            next = MBMasuMoveFlagFindLink(masuId, SHOP_MASU_FLAG_LINK);
            MBPlayerMasuWalkTo(visit->playerNo, next, TRUE);
            GwPlayer[visit->playerNo].masuId = next;
            walkMasuId[walkNum] = masuId = next;
            walkNum++;
        }
    } else {
        walkNum = 1;
        walkMasuId[0] = masuId = GwPlayer[visit->playerNo].masuId;
        MBPlayerMasuWalkPos(visit->playerNo, &shopPos, TRUE);
    }
    PSVECSubtract(&masuPos, &shopPos, &dir);
    MBPlayerRotateStart(visit->playerNo, (atan2(dir.x, dir.z) / M_PI) * 180.0, 15);
    while (!MBPlayerRotateCheck(visit->playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(visit->playerNo, 1, 0.0f, 8.0f, 0x40000001);
    if (GwPlayer[visit->playerNo].comF) {
        for (i = 0; i < offerNum; i++) {
            comCapsule[i] = offer[i].capsuleNo;
        }
        if (offerNum >= 0) {
            i = MBCapsuleShopComGet(visit->playerNo, comCapsule, offerNum);
        }
        if (offerNum > 0 && i < offerNum) {
            if (_CheckFlag(MB_FLAG_TUTORIAL)) {
                sel = MBTutorialCall(21);
                if (sel >= 0) {
                    offer[i].capsuleNo = sel;
                    offer[i].cost = MBCapsuleShopPriceGet((s16)sel, (s16)visit->playerNo);
                    offer[i].mes = MBCapsuleUseMesGet(sel);
                }
            }
            sel = i;
            ShopCoinAdd(visit->playerNo, -offer[sel].cost);
            ShopSpendAdd(visit->playerNo, offer[sel].cost);
            MBCapsulePlayerTake(visit->playerNo, offer[sel].capsuleNo);
            MBPlayerCapsuleAdd(visit->playerNo, offer[sel].capsuleNo);
            MBPlayerWinLoseVoicePlay(visit->playerNo, 9, 0x201);
            MBPlayerMotionShiftSet(visit->playerNo, 9, 0.0f, 4.0f, 0);
            MBWinCreate(1, ShopMesGet(MESSNUM(0x1D, 6)), -1);
            MBTopWinInsertMesSet(offer[sel].mes, 0);
            MBTopWinWait();
            while (!MBPlayerMotionEndCheck(visit->playerNo)) {
                HuPrcVSleep();
            }
            MBPlayerMotIdleSet(visit->playerNo);
            MBMotionShiftSet(guide, 3, 0.0f, 8.0f, 0x40000001);
        }
    } else {
        while (!MBStatusOffCheckAll()) {
            HuPrcVSleep();
        }
        MBStatusDispFocusSet(ShopGrpGet(visit->playerNo), TRUE);
        MBShopVoicePlay(-1, 1);
        MBMotionShiftSet(guide, 2, 0.0f, 8.0f, 0x40000001);
        MBWinCreate(1, ShopMesGet(MESSNUM(0x1D, 4)), speakerNo);
        MBTopWinWait();
        MBMotionShiftSet(guide, 1, 0.0f, 8.0f, 0x40000001);
        if (GwPlayer[visit->playerNo].level >= 2) {
            HuPrcSleep(8);
            MBShopVoicePlay(-1, 1);
            MBMotionShiftSet(guide, 2, 0.0f, 8.0f, 0x40000001);
            MBWinCreate(1, ShopMesGet(MESSNUM(0x1D, 11)), speakerNo);
            MBTopWinWait();
            MBMotionShiftSet(guide, 1, 0.0f, 8.0f, 0x40000001);
        }
        sel = -1;
        doneF = FALSE;
        do {
            switch (offerNum) {
                case 1:
                case 2:
                case 3:
                    sel = ShopItemOpen(visit, offer, offerNum, speakerNo);
                    break;
                default:
                    MBShopVoicePlay(-1, 2);
                    MBMotionShiftSet(guide, 2, 0.0f, 8.0f, 0x40000001);
                    MBWinCreate(1, ShopMesGet(MESSNUM(0x1D, 5)), speakerNo);
                    MBTopWinWait();
                    MBMotionShiftSet(guide, 1, 0.0f, 8.0f, 0x40000001);
                    doneF = TRUE;
                    sel = -1;
                    break;
            }
            if (sel >= offerNum || sel == -1) {
                doneF = TRUE;
            } else {
                removed = -1;
                discardIdx = -1;
                if (MBPlayerCapsuleNumGet(visit->playerNo) >= MBPlayerCapsuleMaxGet()) {
                    MBShopVoicePlay(-1, 1);
                    MBMotionShiftSet(guide, 2, 0.0f, 8.0f, 0x40000001);
                    MBWinCreateChoice(1, ShopMesGet(MESSNUM(0x1D, 8)), speakerNo, 0);
                    if (GwPlayer[visit->playerNo].comF) {
                        MBComChoiceLeftSet();
                    }
                    MBTopWinWait();
                    MBMotionShiftSet(guide, 1, 0.0f, 8.0f, 0x40000001);
                    if (MBTopWinChoiceGet() != 0) {
                        continue;
                    }
                    do {
                        removed = MBCapsuleRemove(-1, TRUE);
                        switch (removed) {
                            default:
                                for (i = 0; i < MBPlayerCapsuleMaxGet(); i++) {
                                    if (removed == MBPlayerCapsuleGet(visit->playerNo, i)) {
                                        discardIdx = i;
                                    }
                                }
                                if (discardIdx != -1) {
                                    MBPlayerCapsuleRemove(visit->playerNo, discardIdx);
                                }
                                break;
                            case -3:
                                MBScrollExec(visit->playerNo, FALSE);
                                discardIdx = -1;
                                break;
                            case -7:
                                discardIdx = -2;
                                break;
                        }
                    } while (discardIdx == -1);
                    if (discardIdx == -2) {
                        continue;
                    }
                }
                ShopCoinAdd(visit->playerNo, -offer[sel].cost);
                ShopSpendAdd(visit->playerNo, offer[sel].cost);
                MBCapsulePlayerTake(visit->playerNo, offer[sel].capsuleNo);
                MBPlayerCapsuleAdd(visit->playerNo, offer[sel].capsuleNo);
                MBPlayerWinLoseVoicePlay(visit->playerNo, 9, 0x201);
                MBPlayerMotionShiftSet(visit->playerNo, 9, 0.0f, 4.0f, 0);
                if (discardIdx == -1) {
                    MBWinCreate(1, ShopMesGet(MESSNUM(0x1D, 6)), -1);
                    MBTopWinInsertMesSet(offer[sel].mes, 0);
                } else {
                    MBWinCreate(1, ShopMesGet(MESSNUM(0x1D, 9)), -1);
                    MBTopWinInsertMesSet(MBCapsuleUseMesGet(removed), 0);
                    MBTopWinInsertMesSet(offer[sel].mes, 1);
                }
                MBTopWinWait();
                while (!MBPlayerMotionEndCheck(visit->playerNo)) {
                    HuPrcVSleep();
                }
                MBPlayerMotIdleSet(visit->playerNo);
                MBShopVoicePlay(-1, 0);
                MBMotionShiftSet(guide, 3, 0.0f, 8.0f, 0x40000001);
                MBAudFXPlay(0x362);
                MBWinCreate(1, ShopMesGet(MESSNUM(0x1D, 7)), speakerNo);
                MBTopWinWait();
                doneF = TRUE;
            }
        } while (!doneF);
        MBStatusDispFocusSet(ShopGrpGet(visit->playerNo), FALSE);
    }
    shopPos = ShopCounterPosGet(shopNo);
    MBMasuPosGet(visit->masuId, &playerPos);
    PSVECSubtract(&playerPos, &shopPos, &dir);
    angle = (atan2(dir.x, dir.z) / M_PI) * 180.0;
    if (ShopPathFGet(shopNo)) {
        for (i = 1; i < walkNum; i++) {
            prevMasuId = GwPlayer[visit->playerNo].masuId;
            next = walkMasuId[walkNum - (i + 1)];
            MBPlayerMasuWalkTo(visit->playerNo, next, TRUE);
            GwPlayer[visit->playerNo].masuId = next;
            GwPlayer[visit->playerNo].masuPrev = prevMasuId;
        }
    } else {
        MBPlayerMasuWalkTo(visit->playerNo, visit->masuId, TRUE);
    }
    MBPlayerPosFixSnapSet(visit->playerNo, TRUE);
    MBPlayerMotionShiftSet(visit->playerNo, 1, 0.0f, 8.0f, 0x40000001);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MBStatusDispSetAll(TRUE);
    if (ShopOpenGet(shopNo)) {
        ShopOpenSet(shopNo, FALSE);
    }
    while (ShopMotionExecGet(shopNo)) {
        HuPrcVSleep();
    }
    MBCameraViewSet(visit->playerNo, 2);
cleanup:
    MBPlayerPosFixSnapSet(visit->playerNo, TRUE);
    if (guide != -1) {
        if (light != -1) {
            Hu3DLLightKill(MBModelIDGet(guide), light);
        }
        MBModelKill(guide);
    }
    if (spareModel != -1) {
        MBModelKill(spareModel);
    }
    for (i = 0; i < offerNum; i++) {
        if (capsuleObj[i] != -1) {
            MBCapsuleObjKill(capsuleObj[i]);
        }
    }
    HuDataDirClose(0x160000);
}


/* Walks the offer through the sprites and models of the selection carousel. */
static int ShopItemOpen(SHOPVISIT *visit, SHOPOFFER *offer, int offerNum, int speakerNo)
{
    static int coinFile[4] = { 0x8002D, 0x8002C, 0x8002C, 0x8002C };
    static HuVecF winPos = { 288.0f, 176.0f, 0.0f };
    static HuVecF sprPos[3][3] = {
        { { 288.0f, 170.0f, 1000.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
        { { 214.0f, 170.0f, 1000.0f }, { 362.0f, 170.0f, 1000.0f }, { 0.0f, 0.0f, 0.0f } },
        { { 192.0f, 170.0f, 1000.0f }, { 288.0f, 170.0f, 1000.0f }, { 384.0f, 170.0f, 1000.0f } },
    };
    HuVecF descBasePos[3];
    int digitSpr[3][4];
    HuVecF capsulePos;
    HuVecF prevPos;
    HuVecF nextPos;
    HuVecF screenPos;
    HuVecF descScroll;
    int capsuleModel[3];
    int descWin[3];
    HuVec2f descWinPos;
    int prevNo;
    int selNo;
    int grpId;
    int cursorSpr;
    int panelSpr;
    int btn;
    int btnDown;
    int i;
    int j;
    int helpWin;
    int pulseTime;
    float scale;
    float rotX;
    float t;
    float prevWinOfs;
    float nextWinOfs;
    ANIMDATA *anim;
    int padNo;
    BOOL confirmF;
    BOOL doneF;

    selNo = prevNo = pulseTime = 0;
    descScroll.x = descScroll.y = descScroll.z = 0.0f;
    grpId = HuSprGrpCreate(1);
    HuSprGrpCenterSet(grpId, winPos.x, winPos.y);
    HuSprGrpDrawNoSet(grpId, 32);
    panelSpr = HuSprCreate(anim = HuSprAnimRead(HuDataSelHeapReadNum(0x160032, 0x10000000, 2)), 100, 0);
    HuSprGrpMemberSet(grpId, 0, panelSpr);
    HuSprDrawNoSet(grpId, 0, 32);
    HuSprAttrSet(grpId, 0, 9);
    HuSpr3DSet(panelSpr);
    HuSpr3DRotSet(panelSpr, 90.0f, 0.0f, 0.0f);
    for (i = 1; i <= 10; i++) {
        rotX = 90.0 - (9.0 * i);
        HuSpr3DRotSet(panelSpr, rotX, 0.0f, 0.0f);
        HuPrcVSleep();
    }
    HuSpr3DRotSet(panelSpr, 0.0f, 0.0f, 0.0f);
    cursorSpr = espEntry(0x160033, 90, 0);
    espDrawNoSet(cursorSpr, 0);
    espPosSet(cursorSpr, -32.0f + sprPos[offerNum - 1][selNo].x, -32.0f + sprPos[offerNum - 1][selNo].y);
    espAttrSet(cursorSpr, 9);
    espDispOn(cursorSpr);
    for (i = 0; i < offerNum; i++) {
        capsuleModel[i] = MBCapsuleMdlCreate(offer[i].capsuleNo, 0);
        MBModelLayerSet(capsuleModel[i], 0);
        MBModelCameraSet(capsuleModel[i], 4);
        MBModelAttrSet(capsuleModel[i], 0x40000001);
        MBMotionSpeedSet(capsuleModel[i], 0.0f);
        Hu3D2Dto3D(&sprPos[offerNum - 1][i], 4, &capsulePos);
        MBModelPosSetV(capsuleModel[i], &capsulePos);
        MBModelRotSet(capsuleModel[i], 30.0f, 0.0f, 0.0f);
        MBModelScaleSet(capsuleModel[i], 1.0f, 1.0f, 1.0f);
    }
    MBMotionSpeedSet(capsuleModel[0], 1.0f);
    for (i = 0; i < offerNum; i++) {
        screenPos = sprPos[offerNum - 1][i];
        if (offer[i].cost >= 10) {
            screenPos.x -= 24.0f;
        } else {
            screenPos.x -= 18.0f;
        }
        for (j = 0; j < 4; j++) {
            digitSpr[i][j] = espEntry(MBBoardDataNumGet(coinFile[j]), 90, 0);
            espDrawNoSet(digitSpr[i][j], 0);
            espAttrSet(digitSpr[i][j], 9);
            espPosSet(digitSpr[i][j], screenPos.x + (16 * j), 32.0f + screenPos.y);
        }
        espBankSet(digitSpr[i][1], 10);
        if (offer[i].cost >= 10) {
            espBankSet(digitSpr[i][2], offer[i].cost / 10);
            espBankSet(digitSpr[i][3], offer[i].cost % 10);
        } else {
            espBankSet(digitSpr[i][2], offer[i].cost % 10);
            espDispOff(digitSpr[i][3]);
        }
    }
    for (i = 0; i < offerNum; i++) {
        descWin[i] = MBCapsuleDescWinCreate(offer[i].capsuleNo);
        MBWinPosGet(descWin[i], &descWinPos);
        descBasePos[i].x = (576.0f * i) + descWinPos.x;
        descBasePos[i].y = descWinPos.y;
        descBasePos[i].z = 0.0f;
        PSVECAdd(&descBasePos[i], &descScroll, &screenPos);
        MBWinPosSet(descWin[i], screenPos.x, screenPos.y);
    }
    helpWin = MBWinCreateHelp(MESSNUM(0x1D, 1));
    shopHelpInsertMes1[0] = 0xE;
    shopHelpInsertMes1[1] = 1;
    shopHelpInsertMes1[2] = 0;
    MBTopWinInsertMesSet((u32)shopHelpInsertMes1, 0);
    shopHelpInsertMes2[0] = 0xE;
    shopHelpInsertMes2[1] = 3;
    shopHelpInsertMes2[2] = 0;
    MBTopWinInsertMesSet((u32)shopHelpInsertMes2, 1);
    MBWinAttrSet(helpWin, 0x800);
    MBWinPosGet(helpWin, &descWinPos);
    MBWinPosSet(helpWin, descWinPos.x, descWinPos.y - 92.0f);
    do {
        doneF = FALSE;
        padNo = GwPlayer[visit->playerNo].padNo;
        btn = MBPadBtn(visit->playerNo);
        btnDown = MBPadBtnDown(visit->playerNo);
        if (btnDown & 0x100) {
            confirmF = TRUE;
        } else {
            confirmF = FALSE;
        }
        if (MBPadStkX(visit->playerNo) < -32) {
            btn |= 1;
        } else if (MBPadStkX(visit->playerNo) > 32) {
            btn |= 2;
        }
        if (btn & 1) {
            selNo--;
        } else if (btn & 2) {
            selNo++;
        }
        if (GwPlayer[visit->playerNo].comF) {
            btnDown = 0x100;
            confirmF = TRUE;
            selNo = prevNo;
        }
        if (selNo < 0) {
            selNo = 0;
        }
        if (selNo >= offerNum) {
            selNo = offerNum - 1;
        }
        if (selNo != prevNo) {
            prevPos = sprPos[offerNum - 1][prevNo];
            nextPos = sprPos[offerNum - 1][selNo];
            prevWinOfs = 576.0f * -prevNo;
            nextWinOfs = 576.0f * -selNo;
            MBMotionSpeedSet(capsuleModel[prevNo], 0.0f);
            MBMotionTimeSet(capsuleModel[prevNo], 0.0f);
            MBModelScaleSet(capsuleModel[prevNo], 1.0f, 1.0f, 1.0f);
            MBAudFXPlay(0x25);
            for (i = 1; i <= 20; i++) {
                t = i / 20.0f;
                MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0), &prevPos, &nextPos, &screenPos);
                espPosSet(cursorSpr, -32.0f + screenPos.x, -32.0f + screenPos.y);
                descScroll.x = prevWinOfs + ((nextWinOfs - prevWinOfs) * sin((M_PI * (90.0f * t)) / 180.0));
                for (j = 0; j < offerNum; j++) {
                    PSVECAdd(&descBasePos[j], &descScroll, &screenPos);
                    MBWinPosSet(descWin[j], screenPos.x, screenPos.y);
                }
                HuPrcVSleep();
            }
            MBMotionSpeedSet(capsuleModel[selNo], 1.0f);
            MBMotionTimeSet(capsuleModel[selNo], 0.0f);
            MBModelScaleSet(capsuleModel[selNo], 1.0f, 1.0f, 1.0f);
            prevNo = selNo;
            pulseTime = 0;
        }
        scale = 1.0 + (0.2f * fabs(sin((M_PI * ((90.0f * pulseTime) / 12.0f)) / 180.0)));
        MBModelScaleSet(capsuleModel[selNo], scale, scale, scale);
        pulseTime++;
        if (confirmF) {
            MBAudFXPlay(0x26);
            doneF = TRUE;
        } else if (btnDown & 0x200) {
            MBAudFXPlay(0x28);
            selNo = -1;
            doneF = TRUE;
        }
        HuPrcVSleep();
    } while (!doneF);
    espKill(cursorSpr);
    for (i = 0; i < offerNum; i++) {
        MBCapsuleMdlKill(capsuleModel[i]);
    }
    for (i = 0; i < offerNum; i++) {
        for (j = 0; j < 4; j++) {
            espKill(digitSpr[i][j]);
        }
    }
    for (i = 0; i < offerNum; i++) {
        MBWinKill(descWin[i]);
    }
    MBWinKill(helpWin);
    for (i = 1; i <= 10; i++) {
        rotX = 9.0 * i;
        HuSpr3DRotSet(panelSpr, rotX, 0.0f, 0.0f);
        HuPrcVSleep();
    }
    HuSprGrpMemberKill(grpId, 0);
    HuSprGrpKill(grpId);
    return selNo;
}

/* Returns the board specific variant of a shop message. */
static int ShopMesGet(int mes)
{
    static int shopMesTbl[7][2] = {
        { 0, MESSNUM(0x1D, 2) },
        { 1, MESSNUM(0x1D, 12) },
        { 2, MESSNUM(0x1D, 22) },
        { 3, MESSNUM(0x1D, 32) },
        { 4, MESSNUM(0x1D, 42) },
        { 5, MESSNUM(0x1D, 52) },
        { -1, MESSNUM(0x1D, 2) },
    };
    int i;

    for (i = 0; shopMesTbl[i][0] >= 0; i++) {
        if (shopMesTbl[i][0] == GWBoardNoGet()) {
            break;
        }
    }
    return mes - MESSNUM(0x1D, 0) + shopMesTbl[i][1] - 2;
}
/* Work for the coin or capsule that flies from the gold Koopa to the player. */
typedef struct GoldKoopaWork_s {
    /* 0x00 */ int modelId;
    /* 0x04 */ int type; /* 1 is the gold coin model, 2 is a capsule model */
    /* 0x08 */ int playerNo;
    /* 0x0C */ int mode;
    /* 0x10 */ int timer;
    /* 0x14 */ HuVecF pos;
    /* 0x20 */ HuVecF fromPos;
    /* 0x2C */ HuVecF toPos;
    /* 0x38 */ HuVecF basePos;
    /* 0x44 */ int glowId;
} GOLDKOOPAWORK;

static OMOBJ *ShopGoldKoopaCreate(int playerNo, int type, HuVecF *pos);
static void ShopGoldKoopaModeNext(OMOBJ *obj);

/* Night shop: a Koopa runs the counter and offers a coin or capsule deal. */
static void ShopKoopaEvent(SHOPVISIT *visit)
{
    static int dealCoinNumTbl[3] = { 0, 20, 20 };
    static s8 koopaMot[10] = { 1, 2, 4, 6, 8, 10, 11, 12, 13, -1 };
    CAPSULELAUNCH launch;
    CAPSULELAUNCH *launchP = &launch;
    Mtx hookMtx;
    int walkMasuId[16];
    char text[32];
    HuVecF pos;
    HuVecF tempPos;
    HuVecF dir;
    HuVecF masuPos;
    HuVecF shopPos;
    HuVecF playerPos;
    HuVecF rot;
    HuVecF movePos;
    HuVecF basePos;
    HuVecF topPos;
    HuVecF jumpFrom;
    HuVecF jumpTo;
    OMOBJ *obj;
    OMOBJ *goldObj;
    SHOPWORK *work;
    int koopa;
    int mini;
    int coinModel;
    OMOBJ *explodeEff;
    int dealType;
    int shopNo;
    int dataStat;
    int walkNum;
    int playerNo;
    int masuId;
    int steps;
    int i;
    int curMasuId;
    int prevMasuId;
    int next;
    int coin;
    BOOL launchCapsuleF;
    float t;
    float angle;
    float rate;

    launchCapsuleF = FALSE;
    playerNo = visit->playerNo;
    masuId = visit->masuId;
    for (i = 0; i < ShopMasuNum; i++) {
        obj = shopObj[i];
        work = obj->data;
        if (work->masuId == masuId) {
            break;
        }
    }
    shopNo = ShopNoGet(masuId);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    if ((dataStat = MBDataDirReadAsync(0x110000)) >= 0) {
        MBDataAsyncWait(dataStat);
    }
    koopa = ShopKoopaCreate(TRUE, NULL);
    MBMotionSet(koopa, 1, 0x40000001);
    masuPos = ShopMasuPosGet(shopNo);
    shopPos = ShopCounterPosGet(shopNo);
    MBMasuPosGet(masuId, &playerPos);
    PSVECSubtract(&masuPos, &shopPos, &dir);
    tempPos = ShopCapsulePosGet(shopNo);
    MBModelPosSetV(koopa, &tempPos);
    MBModelRotSet(koopa, 0.0f, 180.0 + (180.0 * (atan2(dir.x, dir.z) / M_PI)), 0.0f);
    MBCameraViewSet(playerNo, 1);
    MBCameraMotionWait();
    mini = ShopMiniKoopaCreate(TRUE, koopaMot);
    MBMotionSet(mini, 1, 0x40000001);
    MBModelDispSet(mini, FALSE);
    explodeEff = MBCapsuleExplodeEffCreate();
    MBPlayerRotateStart(playerNo, 0, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerCommonMotionCreate(playerNo, 0x19);
    MBPlayerCommonMotionCreate(playerNo, 0xB);
    MBPlayerPosGet(playerNo, &pos);
    MBModelPosSetV(mini, &pos);
    MBMotionSet(mini, 0xC, 0x40000001);
    MBModelDispSet(mini, TRUE);
    MBModelScaleSet(mini, 1.0f, 0.001f, 1.0f);
    MBPlayerMotionShiftSet(playerNo, 0x19, 0.0f, 8.0f, 0x40000001);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    MBPlayerPosGet(playerNo, &pos);
    for (i = 1; i < 15U; i++) {
        t = i / 15.0f;
        tempPos = pos;
        tempPos.y += 110.0f * t;
        MBPlayerPosSetV(playerNo, &tempPos);
        MBModelScaleSet(mini, 1.0f, t, 1.0f);
        HuPrcVSleep();
    }
    MBModelScaleSet(mini, 1.0f, 1.0f, 1.0f);
    MBAudFXPlay(0x35D);
    MBWinCreate(1, MESSNUM(0x1D, 0x42), 0x15);
    MBTopWinWait();
    MBAudFXPlay(0x42E);
    MBMotionSpeedSet(work->nightModelId, 1.0f);
    MBMotionTimeSet(work->nightModelId, 0.0f);
    MBAudFXPlay(0x34D);
    MBCapsuleModelMotionSet(koopa, 0, 3, 1, 0, 0x40000001, 1, 1);
    shopPos = ShopCounterPosGet(shopNo);
    PSVECSubtract(&shopPos, &pos, &tempPos);
    angle = MBCapsuleAngleWrap(0.0f, (atan2(tempPos.x, tempPos.z) / M_PI) * 180.0);
    steps = fabs(angle) / 5.0;
    angle = (atan2(tempPos.x, tempPos.z) / M_PI) * 180.0;
    for (i = 1; i <= steps; i++) {
        t = (float)i / steps;
        MBModelRotSet(mini, 0.0f, MBCapsuleAngleSumLerp(t, 0.0f, angle), 0.0f);
        MBPlayerRotSet(playerNo, 0.0f, MBCapsuleAngleSumLerp(t, 0.0f, angle), 0.0f);
        HuPrcVSleep();
    }
    MBMotionShiftSet(mini, 4, 0.0f, 8.0f, 0);
    MBPlayerPosGet(playerNo, &pos);
    for (i = 1; i <= 45U; i++) {
        t = i / 45.0f;
        MBCapsuleVecChase(t, &pos, &shopPos, &tempPos);
        tempPos.y += 3.0 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0));
        MBPlayerPosSetV(playerNo, &tempPos);
        HuPrcVSleep();
    }
    if (ShopPathFGet(shopNo)) {
        walkNum = 1;
        curMasuId = masuId;
        walkMasuId[0] = masuId;
        while (curMasuId != ShopMasuEndGet(shopNo)) {
            next = MBMasuMoveFlagFindLink(curMasuId, SHOP_MASU_FLAG_LINK);
            GwPlayer[playerNo].masuId = next;
            curMasuId = next;
            walkMasuId[walkNum] = next;
            walkNum++;
        }
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(10);
    MBModelPosGet(mini, &tempPos);
    MBPlayerPosGet(playerNo, &pos);
    PSVECSubtract(&tempPos, &pos, &tempPos);
    if (fabs(tempPos.x) > 150.0) {
        MBMotionShiftSet(mini, 2, 0.0f, 8.0f, 0);
        HuPrcSleep(10);
        MBModelPosGet(mini, &tempPos);
        for (i = 1; i <= 30U; i++) {
            t = i / 30.0f;
            MBModelPosSet(mini, tempPos.x, tempPos.y + (10.0 * (100.0 * sin((M_PI * (90.0f * t)) / 180.0))), tempPos.z);
            HuPrcVSleep();
        }
    } else {
        for (i = 1; i <= 20; i++) {
            t = i / 20.0f;
            rate = cos((M_PI * (90.0f * t)) / 180.0);
            MBModelScaleSet(mini, rate, rate, rate);
            HuPrcVSleep();
        }
        MBModelScaleSet(mini, 1.0f, 1.0f, 1.0f);
    }
    MBModelDispSet(mini, FALSE);
    masuPos = ShopMasuPosGet(shopNo);
    shopPos = ShopCounterPosGet(shopNo);
    PSVECSubtract(&masuPos, &shopPos, &tempPos);
    MBPlayerRotateStart(playerNo, (atan2(tempPos.x, tempPos.z) / M_PI) * 180.0, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x34D);
    MBCapsuleModelMotionSet(koopa, 0, 3, 1, 0, 0x40000001, 1, 1);
    MBWinCreate(1, MESSNUM(0x1D, 0x43), 7);
    MBTopWinWait();
    while (MBMotionShiftIDGet(koopa) != -1 || MBMotionGet(koopa) != 1) {
        HuPrcVSleep();
    }
    if (MBPlayerCoinGet(playerNo) <= 0) {
        MBAudFXPlay(0x354);
        MBCapsuleModelMotionSet(koopa, 0, 5, 1, 0, 0x40000001, 1, 1);
        MBWinCreate(1, MESSNUM(0x1D, 0x45), 7);
        MBTopWinWait();
        while (MBMotionShiftIDGet(koopa) != -1 || MBMotionGet(koopa) != 1) {
            HuPrcVSleep();
        }
        MBAudFXDelaySet(5);
        MBAudFXPlay(0x34F);
        MBCapsulePlayerMotShiftSet(koopa, 4, 0, 1);
        ShopKoopaCoinAdd(playerNo, 10, 1);
        MBPlayerWinLoseVoicePlay(playerNo, 9, 0x201);
        MBCapsulePlayerMotionSet(playerNo, 0, 9, 1, 0, 0x40000001, 1, 1);
        HuPrcSleep(72);
        dealType = 0;
    } else {
        if (MBRandMod(0x10000000) * 3.7252903e-9f > 0.5f) {
            dealType = 1;
        } else {
            dealType = 2;
        }
        MBAudFXPlay(0x352);
        MBWinCreate(1, MESSNUM(0x1D, 0x44), 7);
        MBTopWinWait();
        MBPlayerPosGet(playerNo, &tempPos);
        tempPos.y += 300.0f;
        goldObj = ShopGoldKoopaCreate(playerNo, dealType, &tempPos);
        MBAudFXPlay(0x351);
        MBMotionShiftSet(koopa, 6, 145.0f, 16.0f, 0);
        switch (dealType) {
            case 1:
                MBWinCreate(1, MESSNUM(0x1D, 0x46), 7);
                break;
            default:
                MBWinCreate(1, MESSNUM(0x1D, 0x47), 7);
                break;
        }
        MBTopWinWait();
        while (MBMotionShiftIDGet(koopa) != -1 || MBMotionGet(koopa) != 6 || !MBMotionEndCheck(koopa)) {
            HuPrcVSleep();
        }
        MBAudFXPlay(0x352);
        MBCapsuleModelMotionSet(koopa, 0, 3, 1, 0, 0x40000001, 1, 1);
        MBWinCreate(1, MESSNUM(0x1D, 0x48), 7);
        MBTopWinWait();
        while (MBMotionShiftIDGet(koopa) != -1 || MBMotionGet(koopa) != 1) {
            HuPrcVSleep();
        }
        MBCapsulePlayerMotionSet2(playerNo, 0, 50, 4, 1, 0, 0x40000001, 1, 1);
        MBAudFXPlay(0x351);
        MBMotionShiftSet(koopa, 4, 60.0f, 15.0f, 0);
        MBWinCreate(1, MESSNUM(0x1D, 0x49), 7);
        sprintf(text, "%d", dealCoinNumTbl[dealType]);
        MBTopWinInsertMesSet((u32)text, 0);
        MBTopWinWait();
        MBAudFXPlay(0x352);
        MBCapsuleModelMotionSet(koopa, 0, 3, 1, 0, 0x40000001, 1, 1);
        if (MBPlayerCoinGet(playerNo) >= dealCoinNumTbl[dealType]) {
            MBWinCreate(1, MESSNUM(0x1D, 0x4A), 7);
        } else {
            MBWinCreate(1, MESSNUM(0x1D, 0x4B), 7);
        }
        MBTopWinWait();
        while (MBMotionShiftIDGet(koopa) != -1 || MBMotionGet(koopa) != 1) {
            HuPrcVSleep();
        }
        MBPlayerRotateStart(playerNo, 0, 15);
        while (!MBPlayerRotateCheck(playerNo)) {
            HuPrcVSleep();
        }
        MBAudFXDelaySet(5);
        MBAudFXPlay(0x34F);
        MBCapsulePlayerMotShiftSet(koopa, 4, 0, 1);
        coin = dealCoinNumTbl[dealType];
        if (coin > MBPlayerCoinGet(playerNo)) {
            coin = MBPlayerCoinGet(playerNo);
        }
        GwPlayer[playerNo].unk3E += coin;
        if (GwPlayer[playerNo].unk3E > 999) {
            GwPlayer[playerNo].unk3E = 999;
        }
        ShopKoopaCoinAdd(playerNo, -dealCoinNumTbl[dealType], -1);
        ShopGoldKoopaModeNext(goldObj);
        HuPrcSleep(72);
        MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
        MBCapsulePlayerMotionSet(playerNo, 0, 10, 1, 0, 0x40000001, 1, 1);
        HuPrcSleep(72);
        MBAudFXPlay(0x352);
        MBCapsuleModelMotionSet(koopa, 0, 3, 1, 0, 0x40000001, 1, 1);
        MBWinCreate(1, MESSNUM(0x1D, 0x4C), 7);
        MBTopWinWait();
        while (MBMotionShiftIDGet(koopa) != -1 || MBMotionGet(koopa) != 1) {
            HuPrcVSleep();
        }
    }
    if (ShopPathFGet(shopNo)) {
        for (i = 1; i < walkNum; i++) {
            prevMasuId = GwPlayer[playerNo].masuId;
            next = walkMasuId[walkNum - (i + 1)];
            MBPlayerMasuWalkTo(playerNo, next, TRUE);
            GwPlayer[playerNo].masuId = next;
            GwPlayer[playerNo].masuPrev = prevMasuId;
        }
    } else {
        MBPlayerMasuWalkTo(playerNo, masuId, TRUE);
    }
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    MBAudFXPlay(0x42F);
    MBMotionSpeedSet(work->nightModelId, -1.0f);
    while (MBMotionTimeGet(work->nightModelId) > 0.0f) {
        HuPrcVSleep();
    }
    MBModelKill(koopa);
    if (dealType != 0) {
        MBMasuPosGet(masuId, &topPos);
        basePos = topPos;
        basePos.y -= 100.0f;
        MBModelPosSetV(mini, &basePos);
        MBModelDispSet(mini, TRUE);
        MBMotionSet(mini, 2, 0);
        MBCapsuleDustHeavyAdd(explodeEff, topPos);
        MBCapsuleDustHeavyAdd(explodeEff, topPos);
        angle = 180.0f + (90.0f * (-0.5f + (MBRandMod(0x10000000) * 3.7252903e-9f)));
        MBPlayerPosGet(playerNo, &jumpFrom);
        jumpTo.x = jumpFrom.x + (1.25 * (100.0 * sin((M_PI * angle) / 180.0)));
        jumpTo.y = jumpFrom.y;
        jumpTo.z = jumpFrom.z + (1.25 * (100.0 * cos((M_PI * angle) / 180.0)));
        MBPlayerMotionSet(playerNo, 4, 0);
        MBPlayerMotionSpeedSet(playerNo, 0.5f);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        for (i = 1; i < 30U; i++) {
            t = i / 30.0f;
            MBCapsuleVecChase(t, &jumpFrom, &jumpTo, &pos);
            pos.y += 2.0 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0));
            MBPlayerPosSetV(playerNo, &pos);
            MBCapsuleVecChase(t, &basePos, &topPos, &movePos);
            movePos.y += 3.0 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0));
            MBModelPosSetV(mini, &movePos);
            HuPrcVSleep();
        }
        MBPlayerMotionShiftSet(playerNo, 0xB, 0.0f, 8.0f, 0x40000001);
        MBPlayerPosFixSnapSet(playerNo, TRUE);
        MBMotionShiftSet(mini, 1, 0.0f, 8.0f, 0x40000001);
        HuPrcSleep(10);
        MBModelRotGet(mini, &rot);
        angle = MBCapsuleAngleWrap(rot.y, 0.0f);
        steps = fabs(angle) / 5.0;
        MBMotionShiftSet(mini, 8, 0.0f, 8.0f, 0x40000001);
        for (i = 1; i <= 24U; i++) {
            t = i / 24.0f;
            MBModelRotSet(mini, 0.0f, MBCapsuleAngleSumLerp(t, angle, 0.0f), 0.0f);
            HuPrcVSleep();
        }
        MBMotionShiftSet(mini, 1, 0.0f, 8.0f, 0x40000001);
        switch (dealType) {
            case 1:
                coinModel = MBModelCreate(0x160031, NULL, FALSE);
                MBModelPosGet(mini, &tempPos);
                tempPos.y += 200.0f;
                MBModelPosSetV(coinModel, &tempPos);
                MBAudFXPlay(0x35D);
                MBCapsuleModelMotionSet(mini, 0, 0xB, 0xC, 0, 0x40000001, 1, 1);
                for (i = 1; i < 30U; i++) {
                    t = i / 30.0f;
                    rate = sin((M_PI * (90.0f * t)) / 180.0);
                    MBModelScaleSet(coinModel, rate, rate, rate);
                    HuPrcVSleep();
                }
                MBAudFXPlay(0x35D);
                MBWinCreate(1, MESSNUM(0x1D, 0x4D), 0x15);
                MBTopWinWait();
                MBMotionShiftSet(mini, 0xD, 0.0f, 8.0f, 0);
                Hu3DMotionShiftStartEndSet(MBModelIDGet(mini), 0.0f, 11.0f);
                HuPrcSleep(15);
                MBModelPosGet(mini, &basePos);
                topPos = basePos;
                topPos.y += 1000.0f;
                for (i = 1; i < 30U; i++) {
                    t = i / 30.0f;
                    MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0), &basePos, &topPos, &movePos);
                    MBModelPosSetV(mini, &movePos);
                    tempPos = movePos;
                    tempPos.y += 200.0f;
                    MBModelPosSetV(coinModel, &tempPos);
                    HuPrcVSleep();
                }
                MBModelDispSet(mini, FALSE);
                MBModelKill(coinModel);
                MBAudFXPlay(0x349);
                MBWinCreate(1, MESSNUM(0x1D, 0x4E), 0);
                MBTopWinWait();
                MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
                MBCapsulePlayerMotionSet(playerNo, 0, 10, 1, 0, 0x40000001, 1, 1);
                HuPrcSleep(72);
                break;
            default:
                next = MBCapsulePlayerPlace(-1, masuId, 1);
                MBModelPosGet(mini, &basePos);
                MBMasuPosGet(next, &tempPos);
                PSVECSubtract(&basePos, &tempPos, &tempPos);
                tempPos.y = 0.0f;
                if (PSVECMag(&tempPos) > 700.0f) {
                    launchCapsuleF = TRUE;
                }
                memset(launchP, 0, sizeof(CAPSULELAUNCH));
                launchP->model = mini;
                launchP->masuId = next;
                if (launchCapsuleF) {
                    MBCapsuleMotionSet(launchP, NULL, NULL, 0.3f);
                } else {
                    MBCapsuleMotionSet(launchP, NULL, NULL, -1.0f);
                }
                MBAudFXPlay(0x35D);
                MBWinCreate(1, MESSNUM(0x1D, 0x4F), 0x15);
                MBTopWinWait();
                while (launchP->readyF == 0) {
                    HuPrcVSleep();
                }
                for (i = 1; i < 18U; i++) {
                    t = i / 18.0f;
                    MBModelRotSet(mini, 0.0f, MBCapsuleAngleSumLerp(sin((M_PI * (90.0f * t)) / 180.0), 0.0f, launchP->angle), 0.0f);
                    HuPrcVSleep();
                }
                MBMotionShiftSet(mini, 0xA, 0.0f, 8.0f, 0);
                while (MBMotionShiftIDGet(mini) != -1) {
                    HuPrcVSleep();
                }
                t = MBMotionMaxTimeGet(mini);
                while (MBMotionTimeGet(mini) <= 0.35f * t) {
                    HuPrcVSleep();
                }
                Hu3DMotionCalc(MBModelIDGet(mini));
                Hu3DModelObjMtxGet(MBModelIDGet(mini), "a-itemhook-r", hookMtx);
                launchP->pos.x = hookMtx[0][3];
                launchP->pos.y = hookMtx[1][3];
                launchP->pos.z = hookMtx[2][3];
                MBCapsuleLaunchEventSet(MBCapsuleWipeEvent);
                MBCapsuleLaunchTimeCreate(&launchP->pos, &launchP->toPos, &launchP->endPos, 8, -1, 0x28, launchP->playerNo, 0.0f, 0.3f, 0, 0);
                MBWipeDissolveFadeOut();
                HuPrcVSleep();
                for (i = 0; i < MBPlayerNum; i++) {
                    MBPlayerDispSet(i, FALSE);
                }
                MBMasuPosGet(next, &playerPos);
                for (i = 0; i < MBPlayerNum; i++) {
                    MBPlayerPosGet(i, &tempPos);
                    PSVECSubtract(&tempPos, &playerPos, &tempPos);
                    tempPos.y = 0.0f;
                    if (PSVECMag(&tempPos) < 1000.0f) {
                        MBPlayerDispSet(i, TRUE);
                    }
                }
                if (launchCapsuleF) {
                    MBModelPosGet(mini, &basePos);
                    MBCapsuleLandCreate2(8, next, 0x28, 0, 0, &basePos);
                } else {
                    MBCapsuleLaunchEventSet(MBCapsuleWipeEvent);
                    MBCapsuleLaunchTimeCreate(&launchP->pos, &launchP->toPos, &launchP->endPos, 8, next, 0x28, launchP->playerNo, 0.6f, 1.0f, 1, 1);
                }
                MBCameraPlayerViewNextSnapSet(playerNo, 0);
                MBCameraMotionWait();
                for (i = 0; i < MBPlayerNum; i++) {
                    MBPlayerDispSet(i, TRUE);
                }
                MBModelRotSet(mini, 0.0f, 0.0f, 0.0f);
                MBWipeDissolveFadeIn();
                MBAudFXPlay(0x35F);
                MBCapsuleModelMotionSet(mini, 0, 6, 1, 0, 0x40000001, 1, 1);
                MBWinCreate(1, MESSNUM(0x1D, 0x50), 0x15);
                MBTopWinWait();
                while (MBMotionShiftIDGet(mini) != -1 || MBMotionGet(mini) != 1) {
                    HuPrcVSleep();
                }
                MBMotionShiftSet(mini, 2, 0.0f, 8.0f, 0);
                HuPrcSleep(10);
                MBModelPosGet(mini, &basePos);
                topPos = basePos;
                topPos.y += 1000.0f;
                for (i = 1; i < 30U; i++) {
                    t = i / 30.0f;
                    MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0), &basePos, &topPos, &movePos);
                    MBModelPosSetV(mini, &movePos);
                    tempPos = movePos;
                    HuPrcVSleep();
                }
                MBModelDispSet(mini, FALSE);
                MBAudFXPlay(0x349);
                MBWinCreate(1, MESSNUM(0x1D, 0x51), 0);
                MBTopWinWait();
                MBCapsulePlayerMotShiftWait(playerNo, 1, 0x40000001, 1);
                MBPlayerRotateStart(playerNo, 0, 15);
                while (!MBPlayerRotateCheck(playerNo)) {
                    HuPrcVSleep();
                }
                MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
                MBCapsulePlayerMotionSet(playerNo, 0, 10, 1, 0, 0x40000001, 1, 1);
                HuPrcSleep(72);
                break;
        }
        MBWipeSpecialFadeInCreate(3, 30);
        MBModelKill(work->nightModelId);
        work->nightModelId = -1;
        MBModelDispSet(work->modelId, TRUE);
        MBModelScaleSet(work->modelId, 1.0f, 1.0f, 1.0f);
        ShopNightSet(work->masuId, FALSE);
        MBMasuPosGet(masuId, &pos);
        MBPlayerPosSetV(playerNo, &pos);
        MBCameraViewWarp(playerNo, 2);
        MBCameraMotionWait();
        MBWipeSpecialFadeOutCreate(3, 30);
    }
    MBCameraViewSet(playerNo, 2);
    MBCameraMotionWait();
    MBPlayerCommonMotionKill(playerNo, 0x19);
    MBPlayerCommonMotionKill(playerNo, 0xB);
    MBModelKill(mini);
    MBCapsuleExplodeEffKill(explodeEff);
    HuDataDirClose(0x140000);
    HuDataDirClose(0x160000);
}


static void ShopGoldKoopaUpdate(OMOBJ *obj);

static OMOBJ *ShopGoldKoopaCreate(int playerNo, int type, HuVecF *pos)
{
    OMOBJ *obj;
    GOLDKOOPAWORK *work;
    GOLDKOOPAWORK *data;

    obj = omAddObjEx(MBObjMan, -32768, 0, 0, -1, ShopGoldKoopaUpdate);
    obj->data = data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(GOLDKOOPAWORK), 0x10000000);
    work = data;
    memset(work, 0, sizeof(GOLDKOOPAWORK));
    switch (type) {
        case 1:
            work->modelId = MBModelCreate(0x160031, NULL, FALSE);
            break;
        case 2:
            work->modelId = MBCapsuleMdlCreate(0x28, 0);
            break;
    }
    MBModelPosSetV(work->modelId, pos);
    MBModelScaleSet(work->modelId, 0.001f, 0.001f, 0.001f);
    work->type = type;
    work->playerNo = playerNo;
    work->mode = 0;
    work->timer = 0;
    work->basePos = *pos;
    work->toPos = work->basePos;
    work->fromPos = work->toPos;
    work->pos = work->fromPos;
    work->glowId = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffBlendModeSet(work->glowId, 1);
    return obj;
}

static void ShopGoldKoopaUpdate(OMOBJ *obj)
{
    GOLDKOOPAWORK *work = obj->data;
    float scale = 1.0f;
    float t;
    float sinVal;
    float angle;

    if (MBKillCheck() || obj->work[0] != 0) {
        if (!MBKillCheck()) {
            if (work->type == 2) {
                MBCapsuleMdlKill(work->modelId);
            } else {
                MBModelKill(work->modelId);
            }
            MBCapsuleGlowEffKill(work->glowId);
        }
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (work->mode) {
        case 0:
            t = ++work->timer / 30.0f;
            scale = t + sin((M_PI * (180.0f * t)) / 180.0);
            MBModelScaleSet(work->modelId, scale, scale, scale);
            if (t >= 1.0f) {
                work->mode++;
                work->timer = 0;
            }
            break;
        case 1:
            t = ++work->timer / 60.0f;
            work->pos = work->basePos;
            work->pos.y += 0.1f * (100.0 * sin((M_PI * (360.0f * t)) / 180.0));
            MBModelPosSetV(work->modelId, &work->pos);
            break;
        case 2:
            work->fromPos = work->pos;
            MBPlayerPosGet(work->playerNo, &work->toPos);
            work->mode++;
            work->timer = 0;
        case 3:
            t = 1.0f - (++work->timer / 90.0f);
            scale = t;
            sinVal = sin((M_PI * (180.0f * (t * t))) / 180.0);
            if (work->type == 8) {
                angle = 2.0f * (360.0f * t);
            } else {
                angle = 2.0f * (360.0f * -t);
            }
            MBPlayerPosGet(work->playerNo, &work->toPos);
            work->toPos.y += 50.0f;
            MBCapsuleVecChase(t, &work->toPos, &work->fromPos, &work->pos);
            work->pos.x += 1.5 * (100.0 * (sinVal * cos((M_PI * angle) / 180.0)));
            work->pos.z += 1.5 * (100.0 * (sinVal * sin((M_PI * angle) / 180.0)));
            MBModelPosSetV(work->modelId, &work->pos);
            MBModelScaleSet(work->modelId, scale, scale, scale);
            if (t <= 0.0f) {
                MBModelDispSet(work->modelId, FALSE);
                work->mode++;
                work->timer = 0;
            }
            break;
        case 4:
            scale = 0.0f;
            if (++work->timer >= 60U) {
                obj->work[0] = 1;
                work->mode++;
                work->timer = 0;
            }
            break;
    }
}

static void ShopGoldKoopaModeNext(OMOBJ *obj)
{
    GOLDKOOPAWORK *work = obj->data;

    if (work->mode == 1) {
        work->mode++;
    }
}

static int ShopKoopaCreate(BOOL asyncF, s8 *motTbl)
{
    BOOL skipF = FALSE;
    int model;
    int i;
    int j;

    if (asyncF) {
        model = MBModelCreate(0x110000, NULL, FALSE);
        MBModelDispSet(model, FALSE);
        HuPrcSleep(2);
    } else {
        model = MBModelCreate(0x110000, NULL, FALSE);
    }
    for (i = 0; KoopaMotFile[i] >= 0; i++) {
        skipF = FALSE;
        if (motTbl != NULL) {
            for (j = 0; motTbl[j] >= 0; j++) {
                if (i == motTbl[j] - 1) {
                    break;
                }
            }
            if (motTbl[j] <= 0) {
                skipF = TRUE;
            }
        }
        MBMotionNoCreate(model, KoopaMotFile[i], i + 1);
        if (asyncF) {
            HuPrcVSleep();
        }
    }
    MBModelDispSet(model, TRUE);
    HuDataDirClose(0x110000);
    return model;
}

static int ShopMiniKoopaCreate(BOOL asyncF, s8 *motTbl)
{
    BOOL skipF = FALSE;
    int model;
    int i;
    int j;

    if (asyncF) {
        model = MBModelDvdFileCreate(0x140001, 0, TRUE);
        MBModelDispSet(model, FALSE);
        HuPrcSleep(2);
    } else {
        model = MBModelCreate(0x140001, NULL, TRUE);
    }
    for (i = 0; MiniKoopaMotFile[i] >= 0; i++) {
        skipF = FALSE;
        if (motTbl != NULL) {
            for (j = 0; motTbl[j] >= 0; j++) {
                if (i == motTbl[j] - 1) {
                    break;
                }
            }
            if (motTbl[j] <= 0) {
                skipF = TRUE;
            }
        }
        if (!skipF) {
            if (asyncF) {
                MBMotionNoDvdFileCreate(model, MiniKoopaMotFile[i], i + 1);
                HuPrcVSleep();
            } else {
                MBMotionNoCreate(model, MiniKoopaMotFile[i], i + 1);
            }
        }
    }
    MBModelDispSet(model, TRUE);
    HuDataDirClose(0x140000);
    return model;
}

/* Creates the shop guide model; asyncF spreads motion loading over several frames. */
static int ShopGuideCreate(BOOL asyncF)
{
    static int guideMotFile[7][6] = {
        { 0x160001, 0x160005, 0x160004, 0x160008, 0x160009, -1 },
        { 0x16000C, 0x16000E, 0x16000F, 0x160011, 0x160012, -1 },
        { 0x160014, 0x160015, 0x160016, 0x160017, 0x160018, -1 },
        { 0x16001A, 0x16001E, 0x16001D, 0x16001F, 0x160020, -1 },
        { 0x160022, 0x160024, 0x160025, 0x160027, 0x160028, -1 },
        { 0x16002A, 0x16002D, 0x16002C, 0x16002E, 0x16002F, -1 },
        { 0x160001, 0x160005, 0x160004, 0x160008, 0x160009, -1 },
    };
    static int guideModelFile[7][2] = {
        { 0, 0x160000 }, { 1, 0x16000B }, { 2, 0x160013 }, { 3, 0x160019 },
        { 4, 0x160021 }, { 5, 0x160029 }, { -1, 0x160000 },
    };
    int *modelInfo;
    int model;
    int *motTbl;
    int i;

    for (i = 0; guideModelFile[i][0] >= 0; i++) {
        if (guideModelFile[i][0] == GWBoardNoGet()) {
            break;
        }
    }
    modelInfo = guideModelFile[i];
    motTbl = guideMotFile[i];
    if (asyncF) {
        model = MBModelCreate(modelInfo[1], NULL, FALSE);
        MBModelDispSet(model, FALSE);
        HuPrcVSleep();
        for (i = 0; motTbl[i] >= 0; i++) {
            MBMotionCreate(model, motTbl[i]);
            HuPrcVSleep();
        }
        MBModelDispSet(model, TRUE);
    } else {
        model = MBModelCreate(modelInfo[1], motTbl, FALSE);
    }
    return model;
}


/* No prototype before ShopEvent: its calls see an implicit int return, so the definition is int too. */
int MBShopVoicePlay(int type, int no)
{
    MBShopVoicePlayPos(type, no, NULL);
}

void MBShopVoicePlayPos(int type, int no, HuVecF *pos)
{
    static int voiceTbl1[6] = { 0x339, 0x33A, 0x33B, 0x337, 0x338, -1 };
    static int voiceTbl2[6] = { 0x362, 0x363, 0x364, 0x360, 0x361, -1 };
    static int voiceTbl3[6] = { 0x358, 0x359, 0x35A, 0x356, 0x357, -1 };
    static int voiceTypeTbl[7][2] = {
        { 0, 0 }, { 1, 1 }, { 2, 2 }, { 3, 0 }, { 4, 1 }, { 5, 2 }, { -1, 0 },
    };
    int *voiceTbl;
    int i;

    if (type < 0) {
        for (i = 0; voiceTypeTbl[i][0] >= 0; i++) {
            if (voiceTypeTbl[i][0] == GWBoardNoGet()) {
                break;
            }
        }
        type = voiceTypeTbl[i][1];
    }
    switch (type) {
        case 0:
            voiceTbl = voiceTbl1;
            break;
        case 1:
            voiceTbl = voiceTbl2;
            break;
        case 2:
            voiceTbl = voiceTbl3;
            break;
    }
    if (pos == 0) {
        MBAudFXPlay((s16)voiceTbl[no]);
    } else {
        MBAudFXPosPlay((s16)voiceTbl[no], pos);
    }
}
