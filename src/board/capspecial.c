/* Board capsule events: Fire, Flower, Tamago, Vacuum, Bikkuri and Tri Kinoko. */
#include "dolphin.h"
#include "dolphin/math.h"
#include "string.h"

#include "game/charman.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"

extern inline float fabsf(float x)
{
    return (float)fabs((double)x);
}

/* Board engine functions used by this unit (no shared board headers exist yet). */
extern OMOBJMAN *MBObjMan;
extern s32 MBPlayerNum;

extern void MBPlayerPosGet(int playerNo, HuVecF *pos);
extern void MBPlayerPosSetV(int playerNo, HuVecF *pos);
extern void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
extern void MBPlayerPosFix2(int playerNo, int masuId, BOOL resetF);
extern void MBPlayerCommonMotionCreate(int playerNo, int motNo);
extern void MBPlayerCommonMotionKill(int playerNo, int motNo);
extern int MBPlayerMotionCreate(int playerNo, int dataNum);
extern int MBPlayerStatusEffSet(int playerNo, int effNo);
extern void MBPlayerWinLoseVoicePlay(int playerNo, int motNo, int voiceNo);
extern void MBPlayerWalkHookSet(int playerNo, void (*hook)(int));
extern s16 MBPlayerOtherGet(int playerNo);
extern BOOL MBPlayerFlagGet(int playerNo);
extern void MBPlayerRotGet(int playerNo, HuVecF *rot);
extern int MBMasuCapsuleGet(s16 masuId);
extern s16 MBCapsuleValueMasuIdGet(s16 value);
extern BOOL MBModelDispGet(s16 modelId);
extern void MBModelPosGet(s16 modelId, HuVecF *pos);
extern void MBPlayerFlagReset(int masuId);
extern void MBPlayerFlagSet(int masuId);
extern void MBPlayerRotSet(int playerNo, float x, float y, float z);
extern void MBPlayerRotateStart(int playerNo, int endAngle, int maxTime);
extern BOOL MBPlayerRotateCheck(int playerNo);
extern void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
extern int MBMotionShiftIDGet(s16 modelId);
extern s16 MBPlayerModelGet(int playerNo);
extern float MBPlayerMotionMaxTimeGet(int playerNo);
extern float MBPlayerMotionTimeGet(int playerNo);
extern BOOL MBPlayerPosFixCheck(void);
extern BOOL MBPlayerDispGet(int playerNo);
extern int MBPlayerCoinGet(int playerNo);
extern int MBPlayerGrpFindPlayer(int grpNo, int idx);
extern int MBPlayerGrpPlayerGet(int grpNo);
extern s32 MBPlayerTurnNum;
extern s32 MBBikkuriPlayerPrev;
extern void *MBCapsuleShootEffCreate2(void);
extern int MBCapsuleShootEffAdd(void *obj, HuVecF *a, HuVecF *b, HuVecF *c, float f1, float f2, int num);
extern void MBCapsuleShootEffTransformSet(void *obj, HuVecF *pos, int a, int b);
extern void MBCapsuleShootEffKill(void *obj);
extern void MBCapsuleEffColorSet(GXColor *color, u32 rnd);
extern s16 MBModelDvdFileCreate(int dataNum, int *motFileTbl, BOOL animOffF);
extern void Hu3DMotionCalc(s16 modelId);
extern void MBPlayerGhostSet(int playerNo, BOOL ghostF);
extern void MBPlayerMotionSpeedSet(int playerNo, float speed);
extern void HuDataDirClose(int dataNum);
extern int MBPlayerStatusEffGet(int playerNo);
extern int MBCapsuleKinokoGlowEffAdd(void *obj, HuVecF pos, int time, float scale, float xRange, float yRange, float zRange, int type, GXColor *color);
extern int MBCapsuleKinokoGlowEffTimeSet(void *obj, int idx, int a, int time);
extern s16 espEntry(unsigned int dataNum, s16 prio, s16 bank);
extern void espKill(s16 id);
extern void espAttrSet(s16 id, u16 attr);
extern void espPosSet(s16 id, float x, float y);
extern void espScaleSet(s16 id, float x, float y);
extern void espZRotSet(s16 id, float zRot);
extern void espDrawNoSet(s16 id, s16 drawNo);
extern void MBTopWinWait(void);
extern void MBCapsuleStatusDispSetAll(int a, int b);
extern void MBModelMtxGet(s16 modelId, Mtx mtx);
extern void MBModelMtxSet(s16 modelId, Mtx mtx);
extern void MBCapsuleMtxChase(float t, Mtx from, Mtx to, Mtx out);
extern void MBCapsuleVacuumEffCreate(void);
extern void MBCapsuleVacuumEffKill(void);
extern void MBCapsuleVacuumEffTPLvlSet(float lvl);
extern void MBCapsuleVacuumEffAdd(HuVecF *pos, int mode);
extern void MBCapsuleVacuumCoinCreate(void);
extern void MBCapsuleVacuumCoinKill(void);
extern int MBCapsuleVacuumCoinReset(HuVecF *pos, BOOL flag);
extern int MBCapsuleVacuumCoinNumGet(void);
extern void MBCapsuleVacuumCoinPosSet(HuVecF *low, HuVecF *high);
extern BOOL MBCapsuleCullPlayerCheck(int playerNo);
extern void MBPlayerDispSet(int playerNo, BOOL dispF);
extern BOOL MBPlayerMoveFlagTeamCheck(int playerNo);
extern void MBPlayerCoinAdd(int playerNo, int coin);
extern void MBCameraMasuViewSet(s16 masuId, int a, HuVecF *ofs, float zoom, float rotX, int b);
extern void MBCameraSkipSet(BOOL skipF);
extern void MBCameraPlayerViewNextSnapSet(int playerNo, int view);
extern void MBCameraPlayerViewNextSet(int playerNo, int view);
extern void MBCameraPosTargetGet(HuVecF *pos);
extern int MBMasuNumGet(void);
extern void MBWipeDissolveFadeIn(void);
extern void MBWipeDissolveFadeOut(void);
extern s16 MBCoinDispPlayerCreate(int type, int playerNo, int coinNum, int sign, BOOL playSe);
extern BOOL MBCoinDispKillCheck(s16 id);
extern void MBAudFXStop(int seId);
extern void MBPlayerRotSetV(int playerNo, HuVecF *rot);
extern void MBCapsuleDustCloudAdd(void *obj, HuVecF pos);
extern float MBCapsuleAngleLerp(float to, float from, float speed);
extern u16 MBPadBtnDown(int playerNo);
extern void MBWinKill(s16 winNo);
extern int MBWinCreateHelp(u32 mess);
extern s32 MBBoardDataNumGet(s32 dataNum);

extern void MBWalkNumDispSet(int playerNo, BOOL disp);
extern void MBScrollExec(int playerNo, BOOL up);
extern int MBWinCreate(int type, u32 mess, int speakerNo);
extern void MBWinWait(s16 winNo);
extern void MBTopWinInsertMesSet(u32 insertMes, int insertMesNo);
extern int MBCapsuleUseMesGet(int capsuleNo);
extern void MBCapsulePlayerTake(int playerNo, int capsuleNo);
extern int MBPlayerCapsuleMaxGet(void);
extern int MBPlayerCapsuleNumGet(int playerNo);
extern s8 MBPlayerCapsuleGet(int playerNo, int idx);
extern int MBPlayerCapsuleAdd(int playerNo, int capsuleNo);
extern void MBPlayerCapsuleRemove(int playerNo, int idx);
extern int MBCapsuleRemove(int capsuleNo, int a);
extern void MBCapsuleNumInc(int capsuleNo, int a);
extern int MBPlayerMotionBackupGet(int playerNo);
extern void MBPlayerMotionKill(int playerNo, int motId);
extern void MBCapsuleMasuEffKill(void *obj);
extern int MBCapsuleMasuEffAdd(void *obj, int playerNo, int mdlId, int masuId, int time);
extern s16 MBCapsuleMasuIdGet(s16 masuId);
extern void MBMasuCapsuleSet(s16 masuId, int capsuleNo);
extern void MBModelHookSet(s16 modelId, char *hook, s16 hookMdlId);
extern void MBModelHookObjReset(s16 modelId, char *hook);
extern void MBModelPosSetV(s16 modelId, HuVecF *pos);
extern void MBModelRotSet(s16 modelId, float x, float y, float z);
extern float MBCapsuleAngleSumLerp(float t, float from, float to);
extern BOOL MBPlayerMoveFlagCheck2(int playerNo);
extern float MBPlayerWalkSpeedGet(void);
extern void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
extern void MBPlayerPosFixCorner(int masuId, s16 *playerList, HuVecF *out);
extern void MBCapsuleVecChase(float t, HuVecF *from, HuVecF *to, HuVecF *out);
extern void *MBPlayerWorkGet(int playerNo);
extern float MBMotionMaxTimeGet(s16 modelId);
extern float MBMotionTimeGet(s16 modelId);
extern s16 MBCoinObjCreate2(void);
extern void MBCoinMdlPosSetV(s16 modelId, HuVecF *pos);
extern void MBCoinMdlRotSet(s16 modelId, float x, float y, float z);
extern BOOL MBMasuFlowerSkipGet(s16 masuId);
typedef struct PlayerWork_s {
    /* 0x00 */ u8 unk00[0x10];
    /* 0x10 */ s16 walkNum;
} PLAYERWORK;
extern BOOL MBKillCheck(void);
extern u32 MBRandMod(u32 range);
extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);
extern s16 MBModelIDGet(s16 modelId);
extern s16 MBCapsuleMasuFireNextGet(s16 masuId, HuVecF *pos);
extern void MBCapsulePlayerMotionSet(int playerNo, int motNo, int a, int b, int c, u32 attr, int d, int e);
extern int MBCoinAddExec(int a, int grpNo, int coin, int b, int c, int d, int e, int f, int g, int h);
extern void *MBCapsuleFireEffCreate(void);
extern void MBCapsuleFireEffKill(void *obj);
extern void *MBCapsuleGlowEffCreate(void);
extern void MBCapsuleGlowEffKill(void *obj);
extern void MBCapsuleGlowEffAnimSet(void *obj, int dataNum);
extern int MBCapsuleFireEffAdd(void *obj, HuVecF pos, HuVecF vel, int time, float active, float angleStep, float gravity, int type);
extern void MBCapsuleFireEffAddMulti(void *obj, HuVecF pos, int num, float a, float b, int flag);
extern int MBCapsuleGlowEffAdd(void *obj, HuVecF pos, HuVecF vel, int time, float scale, float angleStep, float gravityStep, GXColor color);
extern u32 MBCapsuleEffNum;
extern s16 *MBCapsuleEffData;

extern s16 MBModelCreate(int dataNum, int *motFileTbl, BOOL animOffF);
extern void MBModelKill(s16 modelId);
extern void MBModelPosSet(s16 modelId, float x, float y, float z);
extern void MBModelScaleSet(s16 modelId, float x, float y, float z);
extern void MBModelLayerSet(s16 modelId, int layer);
extern void MBModelAttrSet(s16 modelId, u32 attr);
extern void MBModelDispSet(s16 modelId, BOOL dispF);
extern void MBModelMasuHookSet(s16 modelId, s16 masuId);
extern void MBModelMasuHookAttrSet(s16 modelId, int attr);
extern void MBMotionTimeSet(s16 modelId, float time);
extern void MBMotionSpeedSet(s16 modelId, float speed);

extern void MBMasuPosGet(s16 masuId, HuVecF *pos);
extern int MBMasuTypeGet(s16 masuId);
extern u16 MBMasuMoveFlagGet(s16 masuId);

extern void MBCameraViewSet(int playerNo, int view);
extern void MBCameraMotionWait(void);
extern int MBAudFXPlay(s16 seId);
extern int MBCoinAddProcExec(int mode, int playerNo, int coinNum, int a, int b, int c, int d, int e);
extern void MBCoinMdlNumDec(s16 modelId);
extern void MBCoinCollectEffCreate(HuVecF *pos);

/* Capsule common helpers shared with capmain/capevent. */
extern void MBCapsuleReadyWait(void *work);
/* void view: the result is unused, and the BOOL view costs MBCapsuleVaccum a register move (100 -> 99.78). */
extern void MBCapsuleUseEffCreate(int playerNo, int capsuleNo);
extern int MBCapsuleUseEffModeGet(int playerNo);
extern void *MBCapsuleExplodeEffCreate(void);
extern void *MBCapsuleGlowEffCreate2(void);
extern void MBCapsuleGlowEffBlendModeSet(void *obj, int mode);
extern int MBCapsuleGlowEffDispGet(void *obj);
extern void *MBCapsuleMasuEffCreate(void);
extern int MBCapsuleModelCreate(void *objWork, int dataNum, int *motFileTbl, int a, int b, int c);
extern void MBCapsuleBonusCoinGive(int playerNo, int capsuleNo, int a);
extern int MBCapsuleCoinGiveCheck(int playerNo);
extern void MBCapsulePlayerRotate(int playerNo, float rotY);
extern void MBCapsulePlayerMotShiftWait(int playerNo, int motNo, u32 attr, BOOL waitF);

/* Event work shared by capsule events; only fields used here are named. */
typedef struct CapWork_s {
    /* 0x0000 */ int playerNo;
    /* 0x0004 */ int unk04;
    /* 0x0008 */ int capsuleNo;
    /* 0x000C */ u8 unk0C[0x20 - 0x0C];
    /* 0x0020 */ u8 objWork[0x1EAC - 0x20];
    /* 0x1EAC */ int vacPlayerNo;
    /* 0x1EB0 */ int vacModelId;
    /* 0x1EB4 */ u8 unk1EB4[0x1F10 - 0x1EB4];
    /* 0x1F10 */ void *explodeObj;
    /* 0x1F14 */ void *unk1F14;
    /* 0x1F18 */ void *unk1F18;
    /* 0x1F1C */ void *glowObj;
    /* 0x1F20 */ u8 unk1F20[0x1F38 - 0x1F20];
} CAPWORK;

typedef struct SpFireRing_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int time;
    /* 0x08 */ int mode;
    /* 0x0C */ float radius;
    /* 0x10 */ HuVecF pos;
    /* 0x1C */ HuVecF rot;
    /* 0x28 */ void *eff;
    /* 0x2C */ void *eff2;
} SPFIRERING;

typedef struct VacuumSuck_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int masuId;
    /* 0x08 */ int mode;
    /* 0x0C */ int time;
    /* 0x10 */ int unk10;
    /* 0x14 */ int timer;
    /* 0x18 */ int maxTimer;
    /* 0x1C */ float speed;
    /* 0x20 */ HuVecF start;
    /* 0x2C */ HuVecF end;
    /* 0x38 */ int motId;
    /* 0x3C */ u8 unk3C[0x44 - 0x3C];
} VACUUMSUCK;

typedef struct TriKinokoObj_s {
    /* 0x00 */ int modelId;
    /* 0x04 */ int idx;
    /* 0x08 */ int playerNo;
    /* 0x0C */ int mode;
    /* 0x10 */ int time;
    /* 0x14 */ HuVecF pos;
    /* 0x20 */ HuVecF start;
    /* 0x2C */ HuVecF target;
    /* 0x38 */ HuVecF base;
    /* 0x44 */ CAPWORK *capWork;
} TRIKINOKOOBJ;

#define FLOWER_MAX 16
#define FLOWER_COIN_MAX 3

typedef struct FlowerCoin_s {
    /* 0x00 */ int modelId;
    /* 0x04 */ int unk04;
    /* 0x08 */ int time;
    /* 0x0C */ float rotY;
    /* 0x10 */ HuVecF start;
    /* 0x1C */ HuVecF end;
} FLOWERCOIN;

typedef struct FlowerData_s {
    /* 0x00 */ int modelId;
    /* 0x04 */ int masuId;
    /* 0x08 */ int mode;
    /* 0x0C */ int timer;
    /* 0x10 */ int coinNum;
    /* 0x14 */ int playerNo;
    /* 0x18 */ int unk18;
    /* 0x1C */ float scale;
    /* 0x20 */ float posY;
    /* 0x24 */ FLOWERCOIN coin[FLOWER_COIN_MAX];
} FLOWERDATA;

#define TAMAGO_LOG_MAX 128
#define TAMAGO_EGG_MAX 3

typedef struct TamagoEgg_s {
    /* 0x00 */ int modelId;
    /* 0x04 */ int masuId;
    /* 0x08 */ int mode;
    /* 0x0C */ int time;
    /* 0x10 */ int timeMax;
    /* 0x14 */ int delay; /* log frames behind the player */
    /* 0x18 */ int wobbleA;
    /* 0x1C */ int wobbleB;
    /* 0x20 */ float ampA;
    /* 0x24 */ float ampB;
    /* 0x28 */ HuVecF curPos;
    /* 0x34 */ HuVecF rot;
    /* 0x40 */ HuVecF ofs;
    /* 0x4C */ HuVecF pos;
    /* 0x58 */ u8 unk58[0x64 - 0x58];
} TAMAGOEGG;

typedef struct TamagoWork_s {
    /* 0x000 */ int playerNo;
    /* 0x004 */ int unk04;
    /* 0x008 */ int logIdx;
    /* 0x00C */ float hatchTime;
    /* 0x010 */ HuVecF playerPos;
    /* 0x01C */ HuVecF playerRot;
    /* 0x028 */ HuVecF posLog[TAMAGO_LOG_MAX];
    /* 0x628 */ HuVecF rotLog[TAMAGO_LOG_MAX];
    /* 0xC28 */ TAMAGOEGG egg[TAMAGO_EGG_MAX];
} TAMAGOWORK;

/* Fire, Flower, Tamago and Bikkuri keep per-event state here. */
static int SpFireCoinNum[8];
static int TamagoTeamMotId[8];
static int TamagoTongueMdlId;
static int VacuumWindVibrateTime;
static BOOL (*BikkuriMasuHook)(int);
static BOOL BikkuriOnF;
static OMOBJ *BikkuriGlowObj;
static OMOBJ *TamagoMasuEffObj;
static BOOL TamagoTeamF;
static OMOBJ *TamagoObj;
static BOOL FlowerOnF;
static OMOBJ *FlowerObj;
static BOOL SpFireOnF;
static OMOBJ *SpFireRingObj;

/* Next value from the shared effect random table, scaled to [-1, 1). */
static inline s16 EffRandRawGet(void)
{
    if (++MBCapsuleEffNum >= 0x400) {
        MBCapsuleEffNum = 0;
    }
    return MBCapsuleEffData[MBCapsuleEffNum];
}

static inline float EffRandGet(void)
{
    return 0.00003051851f * EffRandRawGet();
}

static inline float EffRandRangeGet(void)
{
    return EffRandGet() - 0.5f;
}

static inline int CapGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

static void SpFireObjCreate(int playerNo, int masuId, int maxTime, HuVecF *pos, HuVecF *masuPos, BOOL hitF);
static void SpFireObjUpdate(OMOBJ *obj);
static void SpFireEffAdd(void *eff, HuVecF *pos, float spread);
static void SpFireExplodeEffAdd(void *eff, HuVecF *pos);
static void SpFireRingCreate(int playerNo);
static void SpFireRingUpdate(OMOBJ *obj);
static void *SpFireRingEffGet(void);
static void *SpFireRingEff2Get(void);
static void SpFireRingKill(void);
static void FlowerWalk(int playerNo);
static void FlowerObjUpdate(OMOBJ *obj);
static void FlowerObjCreate(void);
static void FlowerObjModelCreate(int masuId, int coinF);
static int FlowerMasuCheck(int masuId);
static float FlowerPosYGet(int masuId);
static float FlowerScaleGet(int masuId);
static void FlowerPlayerNoSet(int masuId, int playerNo);
static void FlowerObjClose(void);
static void FlowerScaleSet(int masuId, float scale);
static void FlowerCoinDispCreate(int masuId, int playerNo);
static void TamagoObjCreate(int playerNo);
static void TamagoObjUpdate(OMOBJ *obj);
static void TamagoObjKill(void);
static void TamagoCharCreate(int capsuleNo, int charNo);
static int TamagoCapsuleGet(void);
static int TamagoCapsuleNumGet(void);
static void TamagoWalk(int playerNo);
static void BikkuriGlowCreate(HuVecF *pos, float scale, int num);
static OMOBJ *TriKinokoObjCreate(CAPWORK *capWork, int idx);
static void TriKinokoObjUpdate(OMOBJ *obj);
static void TriKinokoModeInc(OMOBJ *obj);
static int VacuumRoulette(int playerNo);
static OMOBJ *VacuumSuckCreate(int playerNo, HuVecF *pos);
static void VacuumSuckUpdate(OMOBJ *obj);
static OMOBJ *VacuumCoinCreate(CAPWORK *capWork);
static void VacuumCoinUpdate(OMOBJ *obj);
static void VacuumWindUpdate(OMOBJ *obj);

void MBCapsuleSpFire(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    HuVecF pos2;
    HuVecF pos;
    float weight;
    float scale;
    float ofsY;
    float ang;
    int i;
    int modelId;

    MBCapsuleReadyWait(work);
    work->explodeObj = MBCapsuleExplodeEffCreate();
    work->glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffBlendModeSet(work->glowObj, 1);
    MBPlayerPosGet(work->playerNo, &pos);
    pos.y += 250.0f;
    modelId = MBCapsuleModelCreate(&work->objWork, 0xF0016, NULL, 1, 0, 0);
    MBModelLayerSet(modelId, 5);
    MBModelAttrSet(modelId, 0x40000001);
    MBModelPosSet(modelId, pos.x, pos.y, pos.z);
    MBModelScaleSet(modelId, 1.0f, 1.0f, 1.0f);
    MBModelDispSet(modelId, FALSE);
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) < 3) {
        HuPrcVSleep();
    }
    MBModelDispSet(modelId, TRUE);
    for (i = 0; (float)i < 30.0f; i++) {
        weight = (float)i / 30.0f;
        scale = (float)(1.0 + sin((M_PI * (180.0f * weight)) / 180.0));
        MBModelScaleSet(modelId, scale, scale, scale);
        HuPrcVSleep();
    }
    MBCapsuleBonusCoinGive(work->playerNo, work->capsuleNo, 0);
    for (i = 0; (float)i < 60.0f || !MBCapsuleCoinGiveCheck(work->playerNo); i++) {
        weight = (float)i / 60.0f;
        MBPlayerPosGet(work->playerNo, &pos);
        pos.y += 250.0 + (0.1f * (100.0 * sin((M_PI * (360.0f * weight)) / 180.0)));
        MBModelPosSet(modelId, pos.x, pos.y, pos.z);
        HuPrcVSleep();
    }
    for (i = 1; i <= 10; i++) {
        weight = (float)i / 10.0f;
        MBPlayerPosGet(work->playerNo, &pos2);
        pos.y = pos.y + (weight * ((250.0f + pos2.y) - pos.y));
        MBModelPosSet(modelId, pos.x, pos.y, pos.z);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x441);
    for (i = 0; (float)i < 90.0f; i++) {
        weight = 1.0f - ((float)i / 90.0f);
        ofsY = 50.0f + (200.0f * (weight * weight));
        ang = (float)sin((M_PI * (180.0f * (weight * weight))) / 180.0);
        MBPlayerPosGet(work->playerNo, &pos);
        pos.x += 1.5 * (100.0 * (ang * cos((M_PI * (2.0f * (360.0f * weight))) / 180.0)));
        pos.z += 1.5 * (100.0 * (ang * sin((M_PI * (2.0f * (360.0f * weight))) / 180.0)));
        pos.y += ofsY;
        MBModelPosSet(modelId, pos.x, pos.y, pos.z);
        MBModelScaleSet(modelId, weight, weight, weight);
        HuPrcVSleep();
    }
    MBPlayerStatusEffSet(work->playerNo, 8);
    omVibrate(work->playerNo, 20, 4, 4);
    HuPrcSleep(6);
    while (MBCapsuleGlowEffDispGet(work->glowObj) > 0) {
        HuPrcVSleep();
    }
    HuPrcEnd();
}

void MBCapsuleSpFireDestroy(void)
{
}

void MBSpFireStart(int playerNo)
{
    int i;

    SpFireCoinNum[playerNo] = 0;
    MBPlayerCommonMotionCreate(playerNo, 0x11);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerCommonMotionCreate(i, 4);
    }
    SpFireRingCreate(playerNo);
    SpFireOnF = TRUE;
}

void MBSpFireMain(int playerNo, int masuId, BOOL rotF)
{
    int grp;
    HuVecF playerPos;
    HuVecF masuPos;
    HuVecF diff;
    float angle;
    float motMax;
    int i;
    int j;
    int hitF;
    int otherNo;
    int coinNum;
    int coinTotal;

    hitF = FALSE;
    for (i = 0; i < MBPlayerNum; i++) {
        if (CapGrpGet(i) != CapGrpGet(playerNo) && masuId == GwPlayer[i].masuId) {
            break;
        }
    }
    if (i >= MBPlayerNum) {
        return;
    }
    MBPlayerFlagSet(GwPlayer[playerNo].masuId);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    HuPrcVSleep();
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBPlayerPosGet(playerNo, &playerPos);
    MBMasuPosGet(masuId, &masuPos);
    PSVECSubtract(&masuPos, &playerPos, &diff);
    angle = 180.0 * (atan2(diff.x, diff.z) / M_PI);
    if (rotF) {
        MBPlayerRotateStart(playerNo, (int)angle, 15);
        while (!MBPlayerRotateCheck(playerNo)) {
            HuPrcVSleep();
        }
    } else {
        MBPlayerRotSet(playerNo, 0.0f, angle, 0.0f);
    }
    MBPlayerMotionShiftSet(playerNo, 0x11, 0.0f, 8.0f, 0);
    while (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != -1) {
        HuPrcVSleep();
    }
    motMax = MBPlayerMotionMaxTimeGet(playerNo);
    if (!GWTeamFGet()) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (i != playerNo && masuId == GwPlayer[i].masuId) {
                hitF = TRUE;
            }
        }
    } else {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (i != CapGrpGet(playerNo)) {
                otherNo = MBPlayerGrpFindPlayer(i, 0);
                if (otherNo != playerNo && masuId == GwPlayer[otherNo].masuId) {
                    hitF = TRUE;
                }
            }
        }
    }
    MBAudFXPlay(0x44F);
    omVibrate(playerNo, 20, 4, 4);
    SpFireObjCreate(playerNo, masuId, (int)(0.3f * motMax), &playerPos, &masuPos, hitF);
    while (MBPlayerMotionTimeGet(playerNo) <= 0.3f * motMax) {
        HuPrcVSleep();
    }
    while (MBPlayerMotionTimeGet(playerNo) < motMax) {
        HuPrcVSleep();
    }
    if (hitF) {
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        HuPrcSleep(12);
        while (!MBPlayerPosFixCheck()) {
            HuPrcVSleep();
        }
        if (!GWTeamFGet()) {
            for (i = 0, coinNum = coinTotal = 0; i < MBPlayerNum; i++) {
                if (i != playerNo && masuId == GwPlayer[i].masuId) {
                    omVibrate(i, 20, 4, 4);
                    MBCapsulePlayerMotionSet(i, 0, 4, 1, 0, 0x40000001, 1, 1);
                    coinNum = 10;
                    if (coinNum > MBPlayerCoinGet(i)) {
                        coinNum = MBPlayerCoinGet(i);
                    }
                    MBCoinAddProcExec(0, i, -10, -1, 1, 1, 1, 0);
                    coinTotal += coinNum;
                }
            }
        } else {
            for (i = 0, coinNum = coinTotal = 0; i < MBPlayerTurnNum; i++) {
                if (i != CapGrpGet(playerNo)) {
                    otherNo = MBPlayerGrpPlayerGet(i);
                    if (otherNo != playerNo && masuId == GwPlayer[otherNo].masuId) {
                        omVibrate(otherNo, 20, 7, 3);
                        MBCapsulePlayerMotionSet(otherNo, 0, 4, 1, 0, 0x40000001, 1, 1);
                        coinNum = 10;
                        if (coinNum > MBPlayerCoinGet(otherNo)) {
                            coinNum = MBPlayerCoinGet(otherNo);
                        }
                        grp = CapGrpGet(otherNo);
                        MBCoinAddExec(0, grp, -10, -1, 1, 1, 1, 0, 1, 1);
                        coinTotal += coinNum;
                        if (otherNo == MBPlayerGrpFindPlayer(i, 0)) {
                            j = MBPlayerGrpFindPlayer(i, 1);
                        } else {
                            j = MBPlayerGrpFindPlayer(i, 0);
                        }
                        omVibrate(j, 20, 7, 3);
                        MBCapsulePlayerMotionSet(j, 0, 4, 1, 0, 0x40000001, 1, 1);
                    }
                }
            }
        }
        SpFireCoinNum[playerNo] += coinTotal;
        HuPrcSleep(60);
    } else {
        MBCapsulePlayerMotShiftWait(playerNo, 1, 0x40000001, TRUE);
    }
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    MBPlayerFlagReset(GwPlayer[playerNo].masuId);
    MBPlayerPosFix2(-2, GwPlayer[playerNo].masuId, 0);
}

static inline void SpFireCoinAdd(int playerNo, int coinNum)
{
    MBCoinAddProcExec(0, playerNo, coinNum, 1, 1, 0, 1, 1);
    MBPlayerWinLoseVoicePlay(playerNo, 9, 0x201);
    MBCapsulePlayerMotShiftWait(playerNo, 9, 0, TRUE);
}

void MBSpFireEnd(int playerNo)
{
    int i;
    int coinNum;

    if (SpFireOnF) {
        SpFireRingKill();
        MBCameraViewSet(playerNo, 0);
        MBCapsulePlayerRotate(playerNo, 0.0f);
        MBCameraMotionWait();
        MBPlayerCommonMotionKill(playerNo, 0x11);
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerCommonMotionKill(i, 4);
        }
        coinNum = SpFireCoinNum[playerNo];
        if (coinNum >= 1) {
            if (coinNum > 999) {
                coinNum = 999;
            }
            SpFireCoinAdd(playerNo, coinNum);
        }
        MBCapsulePlayerMotShiftWait(playerNo, 1, 0x40000001, TRUE);
        SpFireOnF = FALSE;
    }
}

typedef struct SpFireObj_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int masuId;
    /* 0x08 */ int count;
    /* 0x0C */ int hitF;
    /* 0x10 */ int mode;
    /* 0x14 */ int time;
    /* 0x18 */ int maxTime;
    /* 0x1C */ HuVecF pos;
    /* 0x28 */ HuVecF target;
    /* 0x34 */ HuVecF end;
} SPFIREOBJ;

static void SpFireObjCreate(int playerNo, int masuId, int maxTime, HuVecF *pos, HuVecF *masuPos, BOOL hitF)
{
    Mtx mtx;
    SPFIREOBJ *work;
    void *mem;
    OMOBJ *obj;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, SpFireObjUpdate);
    obj->work[0] = 0;
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(SPFIREOBJ), 0x10000000);
    obj->data = mem;
    work = mem;
    memset(work, 0, sizeof(SPFIREOBJ));
    work->playerNo = playerNo;
    work->masuId = masuId;
    work->count = 2;
    work->hitF = hitF;
    work->mode = 0;
    work->time = 0;
    work->maxTime = maxTime;
    work->pos = *pos;
    work->target = *masuPos;
    Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(work->playerNo)), CharModelItemHookGet(GwPlayer[work->playerNo].charNo, 0x10, 0), mtx);
    work->pos.x = mtx[0][3];
    work->pos.y = mtx[0][3];
    work->pos.z = mtx[0][3];
}

static void SpFireObjUpdate(OMOBJ *obj)
{
    SPFIREOBJ *work = obj->data;
    void *eff = SpFireRingEffGet();
    void *eff2 = SpFireRingEff2Get();
    Mtx mtx;
    HuVecF pos;
    HuVecF vel;
    HuVecF vec;
    float t;
    float mag;
    float angBase;
    float angStep;
    float ang;
    float cosVal;
    float sinVal;
    int i;
    int num;
    int nextMasu;

    if (MBKillCheck() || obj->work[0] != 0 || eff == NULL || eff2 == NULL) {
        MBKillCheck();
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (work->mode) {
        case 0:
            t = (float)++work->time / (float)work->maxTime;
            Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(work->playerNo)), CharModelItemHookGet(GwPlayer[work->playerNo].charNo, 0x10, 0), mtx);
            work->pos.x = mtx[0][3];
            work->pos.y = mtx[1][3];
            work->pos.z = mtx[2][3];
            for (i = 0; (float)i < 1.0f + 5.0f * t; i++) {
                MBCapsuleFireEffAddMulti(eff, work->pos, 10, 95.0f * t, 50.0f * t, 0);
            }
            if (t >= 1.0f) {
                work->time = 0;
                work->mode++;
            }
            break;
        case 1:
            t = (float)++work->time / 18.0f;
            PSVECSubtract(&work->target, &work->pos, &vec);
            mag = 0.5f * PSVECMag(&vec);
            PSVECScale(&vec, &vec, t);
            PSVECAdd(&work->pos, &vec, &pos);
            if (mag < 100.0f) {
                mag = 100.0f;
            }
            pos.y += mag * sin(M_PI * (180.0f * t) / 180.0);
            for (i = 0; i < 5; i++) {
                MBCapsuleFireEffAddMulti(eff, pos, 10, 95.0f, 50.0f, 0);
            }
            for (i = 0; i < 1; i++) {
                if ((work->time & 3) == 0) {
                    SpFireEffAdd(eff2, &pos, 50.0f);
                }
            }
            if (t >= 1.0f) {
                SpFireExplodeEffAdd(eff2, &pos);
                if (work->hitF) {
                    work->time = 0;
                    work->mode = 2;
                } else {
                    nextMasu = MBCapsuleMasuFireNextGet(work->masuId, &vec);
                    PSVECSubtract(&vec, &work->target, &vec);
                    work->count--;
                    for (i = 0; i < MBPlayerNum; i++) {
                        if (CapGrpGet(i) != CapGrpGet(work->playerNo) && nextMasu == GwPlayer[i].masuId) {
                            break;
                        }
                    }
                    if (i < MBPlayerNum && work->count > 0) {
                        work->count = 0;
                    }
                    if (nextMasu <= 0 || work->count <= 0 || PSVECMag(&vec) >= 1000.0f) {
                        PSVECSubtract(&work->target, &work->pos, &vec);
                        PSVECScale(&vec, &vec, 0.5f);
                        PSVECAdd(&work->target, &vec, &work->end);
                        work->mode = 3;
                    } else {
                        work->masuId = nextMasu;
                        work->pos = work->target;
                        MBMasuPosGet(nextMasu, &work->target);
                    }
                    work->time = 0;
                }
            }
            break;
        case 2:
            t = (float)++work->time / 30.0f;
            num = 3.0f + 5.0f * t;
            sinVal = 250.0 * sin(M_PI * (90.0f * t) / 180.0);
            cosVal = cos(M_PI * (80.0f * t) / 180.0);
            angBase = 45.0f * EffRandRangeGet();
            angStep = 360.0f / (float)num;
            for (i = 0; i < num; i++) {
                ang = angBase + angStep * (float)i;
                pos.x = work->target.x + sinVal * sin(M_PI * ang / 180.0) + 0.1f * (100.0f * EffRandRangeGet());
                pos.y = work->target.y + 0.25f * (100.0f * EffRandRangeGet());
                pos.z = work->target.z + sinVal * cos(M_PI * ang / 180.0) + 0.1f * (100.0f * EffRandRangeGet());
                vel.x = 0.1f * (100.0f * EffRandRangeGet());
                vel.z = 0.1f * (100.0f * EffRandRangeGet());
                vel.y = 0.1f * (100.0f * (1.0f + 0.5f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f))));
                MBCapsuleFireEffAdd(eff, pos, vel, (int)(25.0f * cosVal),
                    cosVal * (150.0f * (1.0f + 0.5f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)))), 5.0f * EffRandRangeGet(), 0.0f, 1);
            }
            if (t >= 1.0f) {
                obj->work[0] = 1;
            }
            break;
        case 3:
            t = (float)++work->time / 15.0f;
            PSVECSubtract(&work->end, &work->target, &vec);
            PSVECScale(&vec, &vec, t);
            PSVECAdd(&work->target, &vec, &pos);
            pos.y += 100.0 * sin(M_PI * (180.0f * t) / 180.0);
            for (i = 0; i < 5; i++) {
                MBCapsuleFireEffAddMulti(eff, pos, (int)(10.0f * (1.0f - t)), 95.0f * (1.0f - t), 50.0f * (1.0f - t), 0);
            }
            for (i = 0; i < 1; i++) {
                if ((work->time & 3) == 0) {
                    SpFireEffAdd(eff2, &pos, 50.0f * (1.0f - t));
                }
            }
            if (t >= 1.0f) {
                obj->work[0] = 1;
            }
            break;
    }
}

static void SpFireEffAdd(void *eff, HuVecF *pos, float spread)
{
    HuVecF effPos;
    HuVecF effVel;
    GXColor color;

    effPos.x = pos->x + spread * EffRandRangeGet();
    effPos.y = pos->y + spread * EffRandRangeGet();
    effPos.z = pos->z + spread * EffRandRangeGet();
    effVel.x = effVel.y = effVel.z = 0.0f;
    color.r = 192.0f + 63.0f * EffRandGet();
    color.g = 128.0f + 63.0f * EffRandGet();
    color.b = 0x40;
    color.a = 127.0f + 63.0f * EffRandGet();
    MBCapsuleGlowEffAdd(eff, effPos, effVel, (60.0f * (0.5f + 0.1f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)))), 100.0f * (0.3f + 0.2f * EffRandGet()), 3.0f * EffRandRangeGet(), -0.8166667f, color);
}

static void SpFireExplodeEffAdd(void *eff, HuVecF *pos)
{
    HuVecF effPos;
    HuVecF rot;
    HuVecF effVel;
    GXColor color;
    float speed;
    int i;

    for (i = 0; i < 16; i++) {
        rot.x = 45.0f * EffRandGet();
        rot.y = 360.0f * EffRandGet();
        speed = 100.0f * (0.21000001f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        effPos.x = pos->x + (100.0f * EffRandRangeGet()) * 0.5f;
        effPos.y = pos->y + (100.0f * EffRandRangeGet()) * 0.5f;
        effPos.z = pos->z + (100.0f * EffRandRangeGet()) * 0.5f;
        effVel.x = speed * MBSinDeg(rot.x) * MBSinDeg(rot.y);
        effVel.y = speed * MBCosDeg(rot.x);
        effVel.z = speed * MBSinDeg(rot.x) * MBCosDeg(rot.y);
        color.r = 192.0f + 63.0f * EffRandGet();
        color.g = 128.0f + 63.0f * EffRandGet();
        color.b = 0x40;
        color.a = 127.0f + 63.0f * EffRandGet();
        MBCapsuleGlowEffAdd(eff, effPos, effVel, (u32)(60.0f * (0.5f + 0.1f * EffRandGet())),
            100.0f * (0.4f + 0.3f * EffRandGet()), 3.0f * EffRandRangeGet(), 0.8166667f, color);
    }
}

static void SpFireRingCreate(int playerNo)
{
    OMOBJ *obj;
    SPFIRERING *work;
    void *mem;

    obj = SpFireRingObj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, SpFireRingUpdate);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(SPFIRERING), 0x10000000);
    obj->data = mem;
    work = mem;
    memset(work, 0, sizeof(SPFIRERING));
    work->playerNo = playerNo;
    work->time = 0;
    work->mode = 0;
    work->radius = 0.0f;
    work->rot.x = work->rot.y = work->rot.z = 0.0f;
    work->eff = MBCapsuleFireEffCreate();
    work->eff2 = MBCapsuleGlowEffCreate();
    MBCapsuleGlowEffAnimSet(work->eff2, 0xF0039);
}

static void SpFireRingUpdate(OMOBJ *obj)
{
    SPFIRERING *work = obj->data;
    HuVecF pos[2];
    Mtx mtx;
    float t;
    float scale = 1.0f;
    int i;
    int j;

    if (MBKillCheck() || obj->work[0] != 0) {
        if (!MBKillCheck()) {
            MBCapsuleFireEffKill(work->eff);
            MBCapsuleGlowEffKill(work->eff2);
        }
        SpFireRingObj = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    MBPlayerPosGet(work->playerNo, &work->pos);
    work->pos.y += 100.0f;
    if ((work->rot.y += 10.0f) >= 360.0f) {
        work->rot.y -= 360.0f;
    }
    switch (work->mode) {
        case 0:
            t = (float)++work->time / 60.0f;
            work->radius = 100.0 * sin(M_PI * (90.0f * t) / 180.0);
            scale = 0.5 + 0.5 * sin(M_PI * (90.0f * t) / 180.0);
            if (t >= 1.0f) {
                work->mode++;
                work->time = 0;
            }
            break;
        case 1:
            if (++work->time > 360) {
                work->time -= 360;
            }
            work->rot.x = 30.0 * sin(M_PI * work->time / 180.0);
            if (SpFireRingObj == NULL) {
                work->mode++;
                work->time = 0;
            }
            break;
        case 2:
            t = (float)++work->time / 60.0f;
            work->radius = 100.0 * cos(M_PI * (90.0f * t) / 180.0);
            scale = cos(M_PI * (90.0f * t) / 180.0);
            if (t >= 1.0f) {
                work->mode++;
                work->time = 0;
                obj->work[0] = 1;
            }
            break;
    }
    if (MBPlayerDispGet(work->playerNo)) {
        mtxRot(mtx, work->rot.x, work->rot.y, work->rot.z);
        pos[0].x = 0.0f;
        pos[0].y = 0.0f;
        pos[0].z = work->radius;
        PSMTXMultVec(mtx, &pos[0], &pos[0]);
        PSVECAdd(&pos[0], &work->pos, &pos[0]);
        pos[1].x = 0.0f;
        pos[1].y = 0.0f;
        pos[1].z = -work->radius;
        PSMTXMultVec(mtx, &pos[1], &pos[1]);
        PSVECAdd(&pos[1], &work->pos, &pos[1]);
        for (i = 0; i < 2; i++) {
            for (j = 0; (float)j < 1.0f + 2.0f * scale; j++) {
                MBCapsuleFireEffAddMulti(work->eff, pos[i], (int)(10.0f * scale), 65.0f * scale, 25.0f * scale, 0);
            }
        }
    }
}

static void SpFireRingKill(void)
{
    SpFireRingObj = NULL;
}

static void *SpFireRingEffGet(void)
{
    SPFIRERING *work;

    if (SpFireRingObj == NULL) {
        return NULL;
    }
    work = SpFireRingObj->data;
    return work->eff;
}

static void *SpFireRingEff2Get(void)
{
    SPFIRERING *work;

    if (SpFireRingObj == NULL) {
        return NULL;
    }
    work = SpFireRingObj->data;
    return work->eff2;
}

void MBCapsuleFlower(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int masuId = GwPlayer[playerNo].masuId;

    MBCapsuleReadyWait(work);
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) < 3) {
        HuPrcVSleep();
    }
    MBPlayerStatusEffSet(work->playerNo, 9);
    FlowerObjCreate();
    FlowerOnF = TRUE;
    SpFireCoinNum[playerNo] = 0;
    HuPrcEnd();
}

void MBCapsuleFlowerDestroy(void)
{
}

void MBFlowerBegin(int playerNo, int masuId)
{
    int curMasu = GwPlayer[playerNo].masuId;

    if (FlowerObj == NULL || !FlowerOnF) {
        return;
    }
    FlowerPlayerNoSet(GwPlayer[playerNo].masuId, -1);
    FlowerPlayerNoSet(masuId, -1);
    if (FlowerMasuCheck(curMasu) || FlowerMasuCheck(masuId)
        || (MBMasuTypeGet(masuId) != 0 && MBMasuTypeGet(masuId) != 7
            && MBMasuTypeGet(masuId) != 8 && MBMasuTypeGet(masuId) != 9
            && MBMasuTypeGet(masuId) != 12)) {
        MBPlayerWalkHookSet(playerNo, FlowerWalk);
    }
}

void MBFlowerMain(int playerNo)
{
    HuVecF playerPos;
    HuVecF masuPos;
    HuVecF ofs;
    int masuId;

    if (FlowerOnF) {
        masuId = GwPlayer[playerNo].masuId;
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        MBMasuPosGet(masuId, &masuPos);
        MBPlayerPosGet(playerNo, &playerPos);
        PSVECSubtract(&playerPos, &masuPos, &ofs);
        ofs.y = FlowerPosYGet(masuId);
        PSVECAdd(&masuPos, &ofs, &playerPos);
        MBPlayerPosSetV(playerNo, &playerPos);
        MBCameraViewSet(playerNo, 0);
        MBCapsulePlayerRotate(playerNo, 0.0f);
        MBCameraMotionWait();
        FlowerObjClose();
        if (FlowerMasuCheck(masuId)) {
            MBMasuPosGet(masuId, &masuPos);
            MBPlayerPosGet(playerNo, &playerPos);
            PSVECSubtract(&playerPos, &masuPos, &ofs);
            MBPlayerPosFixSnapSet(playerNo, FALSE);
            do {
                HuPrcVSleep();
            } while (FlowerScaleGet(masuId) > 0.0f);
        } else if (MBPlayerOtherGet(playerNo) >= 0) {
            HuPrcSleep(16);
        }
        MBPlayerPosFixSnapSet(playerNo, TRUE);
        FlowerOnF = FALSE;
        HuPrcSleep(3);
    }
}

static void FlowerWalk(int playerNo)
{
    HuVecF corner[8];
    HuVecF curPos;
    HuVecF nextPos;
    HuVecF pos;
    HuVecF diff;
    s16 list[8];
    float t;
    float scale;
    int i;
    int frames;
    int masuId;
    int nextMasu;
    int fromFlowerF = FALSE;
    int toFlowerF = FALSE;
    int jumpF = FALSE;

    masuId = GwPlayer[playerNo].masuId;
    nextMasu = GwPlayer[playerNo].masuTarget;
    MBMasuPosGet(masuId, &curPos);
    MBMasuPosGet(nextMasu, &nextPos);
    if (FlowerMasuCheck(masuId)) {
        curPos.y += 220.0f;
        fromFlowerF = TRUE;
    }
    if (FlowerMasuCheck(nextMasu)) {
        nextPos.y += 220.0f;
        toFlowerF = TRUE;
        FlowerPlayerNoSet(nextMasu, -1);
    } else if (!MBPlayerMoveFlagCheck2(playerNo) && MBMasuTypeGet(nextMasu) != 0 && MBMasuTypeGet(nextMasu) != 7
        && MBMasuTypeGet(nextMasu) != 8 && MBMasuTypeGet(nextMasu) != 9 && MBMasuTypeGet(nextMasu) != 12) {
        FlowerObjModelCreate(nextMasu, TRUE);
        if (FlowerMasuCheck(nextMasu)) {
            nextPos.y += 220.0f;
            toFlowerF = TRUE;
        }
    }
    if ((MBMasuMoveFlagGet(masuId) & 2) && (MBMasuMoveFlagGet(masuId) & 1)) {
        jumpF = TRUE;
    }
    if (toFlowerF) {
        frames = 2.0f * MBPlayerWalkSpeedGet();
    } else {
        frames = MBPlayerWalkSpeedGet();
    }
    if (jumpF || fromFlowerF || toFlowerF) {
        MBPlayerMotionSet(playerNo, 5, 0);
    } else {
        MBPlayerMotionSet(playerNo, 3, 0x40000001);
    }
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    GwPlayer[playerNo].masuTarget = nextMasu;
    for (i = 1; i <= frames; i++) {
        t = (float)i / (float)frames;
        if (toFlowerF) {
            MBMasuPosGet(nextMasu, &nextPos);
            nextPos.y += 220.0f;
        } else if (!GWTeamFGet() || !MBPlayerMoveFlagCheck2(playerNo)) {
            list[0] = playerNo;
            list[1] = -1;
            MBPlayerPosFixCorner(nextMasu, list, corner);
            nextPos = corner[0];
        } else {
            list[0] = MBPlayerGrpPlayerGet(CapGrpGet(playerNo));
            list[1] = playerNo;
            list[2] = -1;
            MBPlayerPosFixCorner(nextMasu, list, corner);
            nextPos = corner[1];
        }
        MBCapsuleVecChase(t, &curPos, &nextPos, &pos);
        if (jumpF || fromFlowerF || toFlowerF) {
            pos.y += 300.0 * sin(M_PI * (180.0f * t) / 180.0);
        }
        MBPlayerPosSetV(playerNo, &pos);
        PSVECSubtract(&nextPos, &curPos, &diff);
        MBPlayerRotSet(playerNo, 0.0f, 180.0 * (atan2(diff.x, diff.z) / M_PI), 0.0f);
        ((PLAYERWORK *)MBPlayerWorkGet(playerNo))->walkNum = frames - i;
        HuPrcVSleep();
    }
    if (toFlowerF) {
        MBPlayerFlagSet(nextMasu);
    }
    if (jumpF || fromFlowerF || toFlowerF) {
        MBPlayerMotionSet(playerNo, 6, 0);
    } else {
        MBPlayerMotionSet(playerNo, 1, 0x40000001);
    }
    if (toFlowerF) {
        omVibrate(playerNo, 20, 4, 4);
        if (!MBPlayerMoveFlagCheck2(playerNo)) {
            FlowerCoinDispCreate(nextMasu, playerNo);
        }
        frames = 15;
        for (i = 1; i <= frames; i++) {
            t = (float)i / (float)frames;
            scale = 1.0 - 0.3f * sin(M_PI * (180.0f * t) / 180.0);
            FlowerScaleSet(nextMasu, scale);
            MBMasuPosGet(nextMasu, &nextPos);
            nextPos.y += FlowerPosYGet(nextMasu);
            MBPlayerPosSetV(playerNo, &nextPos);
            HuPrcVSleep();
        }
        FlowerScaleSet(nextMasu, 1.0f);
        FlowerPlayerNoSet(nextMasu, playerNo);
    }
}

static void FlowerObjCreate(void)
{
    OMOBJ *obj;
    FLOWERDATA *data;
    FLOWERCOIN *coin;
    void *mem;
    int i;
    int j;

    obj = FlowerObj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, FlowerObjUpdate);
    mem = HuMemDirectMallocNum(0, sizeof(FLOWERDATA) * FLOWER_MAX, 0x10000000);
    obj->data = mem;
    data = mem;
    memset(data, 0, sizeof(FLOWERDATA) * FLOWER_MAX);
    for (i = 0; i < FLOWER_MAX; i++, data++) {
        data->modelId = -1;
        data->masuId = -1;
        data->mode = 0;
        data->timer = 0;
        data->coinNum = 0;
        data->playerNo = -1;
        data->unk18 = 0;
        data->scale = 0.0f;
        data->posY = 0.0f;
        coin = data->coin;
        for (j = 0; j < FLOWER_COIN_MAX; j++, coin++) {
            coin->modelId = -1;
            coin->unk04 = 0;
            coin->time = 0;
            coin->rotY = 0.0f;
        }
    }
}

static void FlowerObjUpdate(OMOBJ *obj)
{
    FLOWERDATA *data = obj->data;
    FLOWERCOIN *coin;
    Mtx mtx;
    HuVecF masuPos;
    HuVecF playerPos;
    HuVecF pos;
    float angStep;
    float motMax;
    float ang;
    float t;
    int i;
    int j;
    int doneNum;

    if (MBKillCheck() || obj->work[0] != 0) {
        if (!MBKillCheck()) {
            for (i = 0; i < FLOWER_MAX; i++, data++) {
                if (data->modelId > 0) {
                    MBModelKill(data->modelId);
                }
                coin = data->coin;
                for (j = 0; j < FLOWER_COIN_MAX; j++, coin++) {
                    if (coin->modelId >= 0) {
                        MBCoinMdlNumDec(coin->modelId);
                    }
                }
            }
        }
        omDelObjEx(MBObjMan, obj);
        FlowerObj = NULL;
        return;
    }
    for (i = 0; i < FLOWER_MAX; i++, data++) {
        if (data->modelId <= 0) {
            continue;
        }
        MBMasuPosGet(data->masuId, &masuPos);
        coin = data->coin;
        switch (data->mode) {
            case 0:
                motMax = MBMotionMaxTimeGet(data->modelId);
                data->scale = MBMotionTimeGet(data->modelId) / motMax;
                if (data->scale >= 1.0f) {
                    ang = 360.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f));
                    angStep = 360.0f / FLOWER_COIN_MAX;
                    for (j = 0; j < data->coinNum; j++, coin++) {
                        coin->modelId = MBCoinObjCreate2();
                        coin->unk04 = 0;
                        coin->time = 0;
                        coin->rotY = 360.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f));
                        coin->start.x = 0.0f;
                        coin->start.y = 220.0f;
                        coin->start.z = 0.0f;
                        coin->end.x = 100.0 * sin(M_PI * ang / 180.0);
                        coin->end.y = 220.0f;
                        coin->end.z = 100.0 * cos(M_PI * ang / 180.0);
                        ang += angStep;
                        PSVECAdd(&masuPos, &coin->start, &pos);
                        MBCoinMdlPosSetV(coin->modelId, &pos);
                        MBCoinMdlRotSet(coin->modelId, 0.0f, coin->rotY, 0.0f);
                    }
                    data->timer = 0;
                    data->mode++;
                }
                break;
            case 1:
                for (j = 0, doneNum = 0; j < data->coinNum; j++, coin++) {
                    if (coin->modelId >= 0) {
                        t = (float)++coin->time / 15.0f;
                        if (t >= 1.0f) {
                            t = 1.0f;
                        }
                        MBCapsuleVecChase(t, &coin->start, &coin->end, &pos);
                        pos.y += 2.0 * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
                        PSVECAdd(&masuPos, &pos, &pos);
                        MBCoinMdlPosSetV(coin->modelId, &pos);
                        if (t >= 1.0f) {
                            doneNum++;
                        }
                    }
                }
                if (doneNum >= data->coinNum) {
                    data->timer = 0;
                    data->mode++;
                }
                break;
            case 2:
                for (j = 0; j < data->coinNum; j++, coin++) {
                    if (coin->modelId >= 0) {
                        coin->time++;
                        MBCoinMdlRotSet(coin->modelId, 0.0f, coin->rotY + 5.0f * (float)coin->time, 0.0f);
                    }
                }
                MBModelScaleSet(data->modelId, 1.0f, data->scale, 1.0f);
                if (data->playerNo >= 0) {
                    MBPlayerPosGet(data->playerNo, &playerPos);
                    MBMasuPosGet(data->masuId, &masuPos);
                    PSVECSubtract(&playerPos, &masuPos, &pos);
                    pos.y = 0.0f;
                    if (PSVECMag(&pos) < 100.0f && data->masuId == GwPlayer[data->playerNo].masuId
                        && data->masuId == GwPlayer[data->playerNo].masuTarget) {
                        Hu3DModelObjMtxGet(MBModelIDGet(data->modelId), "center", mtx);
                        pos.x = mtx[0][3];
                        pos.y = mtx[1][3];
                        pos.z = mtx[2][3];
                        MBMasuPosGet(data->masuId, &masuPos);
                        data->posY = pos.y - masuPos.y;
                        MBMasuPosGet(data->masuId, &masuPos);
                        masuPos.y += data->posY;
                        MBPlayerPosGet(data->playerNo, &playerPos);
                        playerPos.y = masuPos.y;
                        MBPlayerPosSetV(data->playerNo, &playerPos);
                        MBPlayerPosFixSnapSet(data->playerNo, FALSE);
                    }
                }
                break;
            case 3:
                data->scale = 1.0f - (float)++data->timer / 15.0f;
                MBModelScaleSet(data->modelId, data->scale, data->scale, data->scale);
                if (data->playerNo >= 0 && data->masuId == GwPlayer[data->playerNo].masuId) {
                    Hu3DModelObjMtxGet(MBModelIDGet(data->modelId), "center", mtx);
                    pos.x = mtx[0][3];
                    pos.y = mtx[1][3];
                    pos.z = mtx[2][3];
                    MBMasuPosGet(data->masuId, &masuPos);
                    data->posY = pos.y - masuPos.y;
                    MBMasuPosGet(data->masuId, &masuPos);
                    masuPos.y += data->posY;
                    MBPlayerPosSetV(data->playerNo, &masuPos);
                }
                if (data->scale <= 0.0f) {
                    if (MBPlayerFlagGet(data->masuId)) {
                        MBPlayerFlagReset(data->masuId);
                        MBPlayerPosFix2(-2, data->masuId, 0);
                    }
                    MBModelKill(data->modelId);
                    data->modelId = -1;
                    data->masuId = -1;
                    data->timer = 0;
                    data->mode++;
                    if (obj->work[1] != 0) {
                        obj->work[0] = 1;
                    }
                }
                break;
        }
        if (data->modelId >= 0) {
            Hu3DModelObjMtxGet(MBModelIDGet(data->modelId), "center", mtx);
            pos.x = mtx[0][3];
            pos.y = mtx[1][3];
            pos.z = mtx[2][3];
            MBMasuPosGet(data->masuId, &masuPos);
            data->posY = pos.y - masuPos.y;
            if (MBMasuFlowerSkipGet(data->masuId)) {
                MBModelDispSet(data->modelId, TRUE);
            } else {
                MBModelDispSet(data->modelId, FALSE);
            }
        }
    }
}

static void FlowerObjClose(void)
{
    OMOBJ *obj = FlowerObj;
    FLOWERDATA *data;
    int i;

    if (obj != NULL) {
        data = obj->data;
        obj->work[1] = 1;
        for (i = 0; i < FLOWER_MAX; i++, data++) {
            if (data->modelId > 0) {
                data->mode = 3;
                data->timer = 0;
            }
        }
    }
}

static void FlowerObjModelCreate(int masuId, int coinF)
{
    OMOBJ *obj = FlowerObj;
    FLOWERDATA *data;
    FLOWERCOIN *coin;
    int i;
    int j;
    int seq;
    int minIdx;
    int minSeq;

    if (obj != NULL) {
        data = obj->data;
        for (i = 0; i < FLOWER_MAX; i++, data++) {
            if (data->modelId <= 0) {
                break;
            }
        }
        if (i < FLOWER_MAX) {
            seq = obj->work[2]++;
            MBAudFXPlay(0x450);
            data->modelId = MBModelCreate(0xF0052, NULL, TRUE);
            MBMotionTimeSet(data->modelId, 0.0f);
            MBMotionSpeedSet(data->modelId, 1.0f);
            MBModelMasuHookSet(data->modelId, masuId);
            MBModelMasuHookAttrSet(data->modelId, 2);
            data->masuId = masuId;
            data->mode = 0;
            data->timer = 0;
            if (coinF) {
                data->coinNum = 3;
            } else {
                data->coinNum = 0;
            }
            data->playerNo = -1;
            data->unk18 = seq;
            data->scale = 0.0f;
            data->posY = 0.0f;
            coin = data->coin;
            for (j = 0; j < FLOWER_COIN_MAX; j++, coin++) {
                coin->modelId = -1;
                coin->unk04 = 0;
                coin->time = 0;
                coin->rotY = 0.0f;
            }
            if (seq > 5) {
                minIdx = -1;
                minSeq = seq;
                i = 0;
                data = obj->data;
                for (; i < FLOWER_MAX; i++, data++) {
                    if (data->modelId >= 0 && data->unk18 < minSeq) {
                        minIdx = i;
                        minSeq = data->unk18;
                    }
                }
                if (minIdx >= 0) {
                    i = 0;
                    data = obj->data;
                    for (; i < FLOWER_MAX; i++, data++) {
                        if (data->modelId >= 0 && data->unk18 == minSeq) {
                            break;
                        }
                    }
                    data->mode = 3;
                    data->timer = 0;
                }
            }
        }
    }
}

static int FlowerMasuCheck(int masuId)
{
    OMOBJ *obj = FlowerObj;
    FLOWERDATA *data;
    int i;

    if (obj == NULL) {
        return FALSE;
    }
    data = obj->data;
    for (i = 0; i < FLOWER_MAX; i++, data++) {
        if (data->masuId == masuId) {
            return TRUE;
        }
    }
    return FALSE;
}

static float FlowerScaleGet(int masuId)
{
    OMOBJ *obj = FlowerObj;
    FLOWERDATA *data;
    int i;

    if (obj == NULL) {
        return 0.0f;
    }
    data = obj->data;
    for (i = 0; i < FLOWER_MAX; i++, data++) {
        if (data->masuId == masuId) {
            return data->scale;
        }
    }
    return 0.0f;
}

static float FlowerPosYGet(int masuId)
{
    OMOBJ *obj = FlowerObj;
    FLOWERDATA *data;
    int i;

    if (obj == NULL) {
        return 0.0f;
    }
    data = obj->data;
    for (i = 0; i < FLOWER_MAX; i++, data++) {
        if (data->masuId == masuId) {
            return data->posY;
        }
    }
    return 0.0f;
}

static void FlowerScaleSet(int masuId, float scale)
{
    OMOBJ *obj = FlowerObj;
    FLOWERDATA *data;
    int i;

    if (obj != NULL) {
        data = obj->data;
        for (i = 0; i < FLOWER_MAX; i++, data++) {
            if (data->masuId == masuId) {
                data->scale = scale;
            }
        }
    }
}

static void FlowerCoinDispCreate(int masuId, int playerNo)
{
    OMOBJ *obj = FlowerObj;
    FLOWERDATA *data;
    FLOWERCOIN *coin;
    HuVecF pos;
    int coinNum;
    int i;
    int j;

    if (obj != NULL) {
        data = obj->data;
        for (i = 0; i < FLOWER_MAX; i++, data++) {
            if (data->masuId == masuId) {
                coin = data->coin;
                for (j = 0; j < FLOWER_COIN_MAX; j++, coin++) {
                    if (coin->modelId >= 0) {
                        MBCoinMdlNumDec(coin->modelId);
                        coin->modelId = -1;
                        SpFireCoinNum[playerNo]++;
                        MBMasuPosGet(data->masuId, &pos);
                        pos.y += data->posY;
                        MBCoinCollectEffCreate(&pos);
                    }
                }
                coinNum = data->coinNum;
                MBCoinAddProcExec(0, playerNo, coinNum, 1, 1, 1, 0, 0);
                data->coinNum = 0;
            }
        }
    }
}

static void FlowerPlayerNoSet(int masuId, int playerNo)
{
    OMOBJ *obj = FlowerObj;
    FLOWERDATA *data;
    int i;

    if (obj != NULL) {
        data = obj->data;
        for (i = 0; i < FLOWER_MAX; i++, data++) {
            if (data->masuId == masuId) {
                data->playerNo = playerNo;
            }
        }
    }
}

void MBCapsuleTamago(void)
{
    OMOBJ *obj = FlowerObj;
    FLOWERDATA *data;
    FLOWERCOIN *coin;
    int i;
    int j;

    if (obj != NULL) {
        data = obj->data;
        for (i = 0; i < FLOWER_MAX; i++, data++) {
            if (data->modelId > 0) {
                MBModelKill(data->modelId);
                data->modelId = -1;
                coin = data->coin;
                if (MBPlayerFlagGet(data->masuId)) {
                    MBPlayerFlagReset(data->masuId);
                    MBPlayerPosFix2(-2, data->masuId, 0);
                }
                for (j = 0; j < FLOWER_COIN_MAX; j++, coin++) {
                    if (coin->modelId >= 0) {
                        MBCoinMdlNumDec(coin->modelId);
                    }
                    coin->modelId = -1;
                }
                data->playerNo = -1;
                data->masuId = -1;
            }
        }
        obj->work[2] = 0;
    }
}

void MBCapsuleTamagoTeam(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;

    MBCapsuleReadyWait(work);
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) < 3) {
        HuPrcVSleep();
    }
    MBPlayerStatusEffSet(work->playerNo, 10);
    TamagoObjCreate(work->playerNo);
    TamagoMasuEffObj = MBCapsuleMasuEffCreate();
    switch (GwPlayer[work->playerNo].charNo) {
        case 3:
            TamagoTeamMotId[work->playerNo] = MBPlayerMotionCreate(work->playerNo, 0x100000);
            TamagoTongueMdlId = MBModelCreate(0x100001, NULL, FALSE);
            MBModelDispSet(TamagoTongueMdlId, FALSE);
            break;
        case 10:
            TamagoTeamMotId[work->playerNo] = MBPlayerMotionCreate(work->playerNo, 0x100002);
            TamagoTongueMdlId = -1;
            break;
        default:
            TamagoTeamMotId[work->playerNo] = 4;
            TamagoTongueMdlId = -1;
            break;
    }
    TamagoTeamF = TRUE;
    HuPrcEnd();
}

void MBCapsuleTamagoDestroy(void)
{
}

void MBTamagoBegin(int playerNo, int masuId)
{
    if (MBMasuTypeGet(masuId) == 1 || MBMasuTypeGet(masuId) == 2) {
        if (MBMasuCapsuleGet(masuId) != -1) {
            MBPlayerWalkHookSet(playerNo, TamagoWalk);
        }
    }
}

void MBTamagoMain(int playerNo)
{
    int i;
    int eggNum;
    int capNo;
    int maxNum;
    int win;
    int k;
    int sel;
    int slot;

    if (!TamagoTeamF) {
        return;
    }
    MBCameraViewSet(playerNo, 0);
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBWalkNumDispSet(playerNo, FALSE);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    MBPlayerRotateStart(playerNo, 0, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBCameraMotionWait();
    eggNum = TamagoCapsuleNumGet();
    for (i = 0; i < eggNum; i++) {
        capNo = TamagoCapsuleGet();
        if (capNo == -1) {
            continue;
        }
        MBCapsulePlayerTake(playerNo, capNo);
        maxNum = MBPlayerCapsuleMaxGet();
        if (MBPlayerCapsuleNumGet(playerNo) >= maxNum) {
            win = MBWinCreate(1, 0x1B0039, -1);
            MBTopWinInsertMesSet(MBCapsuleUseMesGet(capNo), 0);
            MBWinWait(win);
            win = MBWinCreate(1, 0x1B003A, -1);
            MBTopWinInsertMesSet(MBCapsuleUseMesGet(capNo), 0);
            MBWinWait(win);
            do {
                sel = MBCapsuleRemove(capNo, 1);
                switch (sel) {
                    default:
                        if (sel != capNo) {
                            for (k = 0; k < MBPlayerCapsuleMaxGet(); k++) {
                                if (sel == (s8)MBPlayerCapsuleGet(playerNo, k)) {
                                    slot = k;
                                }
                            }
                            if (slot != -1) {
                                MBPlayerCapsuleRemove(playerNo, slot);
                            }
                        } else {
                            sel = -1;
                            slot = -2;
                        }
                        break;
                    case -3:
                        MBScrollExec(playerNo, FALSE);
                        slot = -1;
                        break;
                    case -4:
                        MBScrollExec(playerNo, TRUE);
                        slot = -1;
                        break;
                    case -7:
                        slot = -2;
                        break;
                }
            } while (slot == -1);
            if (slot >= 0) {
                MBPlayerCapsuleAdd(playerNo, capNo);
                MBCapsuleNumInc(capNo, 0);
                MBPlayerWinLoseVoicePlay(playerNo, 9, 0x201);
                MBPlayerMotionShiftSet(playerNo, 9, 0.0f, 8.0f, 0);
                win = MBWinCreate(1, 0x1B003C, -1);
                MBTopWinInsertMesSet(MBCapsuleUseMesGet(sel), 0);
                MBTopWinInsertMesSet(MBCapsuleUseMesGet(capNo), 1);
                MBWinWait(win);
                while ((!MBPlayerMotionEndCheck(playerNo) && MBPlayerMotionBackupGet(playerNo) == 9)
                    || MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != -1) {
                    HuPrcVSleep();
                }
                MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
            } else {
                win = MBWinCreate(1, 0x1B003D, -1);
                MBTopWinInsertMesSet(MBCapsuleUseMesGet(capNo), 0);
                MBWinWait(win);
            }
        } else {
            MBPlayerCapsuleAdd(playerNo, capNo);
            MBCapsuleNumInc(capNo, 0);
            MBPlayerWinLoseVoicePlay(playerNo, 9, 0x201);
            MBPlayerMotionShiftSet(playerNo, 9, 0.0f, 8.0f, 0);
            win = MBWinCreate(1, 0x1B0039, -1);
            MBTopWinInsertMesSet(MBCapsuleUseMesGet(capNo), 0);
            MBWinWait(win);
            while ((!MBPlayerMotionEndCheck(playerNo) && MBPlayerMotionBackupGet(playerNo) == 9)
                || MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != -1) {
                HuPrcVSleep();
            }
            MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        }
    }
    if (TamagoTeamMotId[playerNo] >= 0x1D) {
        MBPlayerMotionKill(playerNo, TamagoTeamMotId[playerNo]);
    }
    if (TamagoTongueMdlId >= 0) {
        MBModelKill(TamagoTongueMdlId);
    }
    TamagoTongueMdlId = -1;
    TamagoObjKill();
    if (TamagoMasuEffObj != NULL) {
        MBCapsuleMasuEffKill(TamagoMasuEffObj);
        TamagoMasuEffObj = NULL;
    }
    TamagoTeamF = FALSE;
}

static void TamagoWalk(int playerNo)
{
    HuVecF curPos;
    HuVecF nextPos;
    HuVecF pos;
    HuVecF diff;
    float t;
    int i;
    int frames;
    int masuId;
    int nextMasu;
    int capsuleVal;
    int jumpF = FALSE;

    masuId = GwPlayer[playerNo].masuId;
    nextMasu = GwPlayer[playerNo].masuTarget;
    MBMasuPosGet(masuId, &curPos);
    MBMasuPosGet(nextMasu, &nextPos);
    frames = MBPlayerWalkSpeedGet();
    if ((MBMasuMoveFlagGet(masuId) & 2) && (MBMasuMoveFlagGet(nextMasu) & 1)) {
        jumpF = TRUE;
    }
    if (jumpF) {
        MBPlayerMotionSet(playerNo, 5, 0);
    } else {
        MBPlayerMotionSet(playerNo, 3, 0x40000001);
    }
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    for (i = 1; i <= frames; i++) {
        t = (float)i / (float)frames;
        MBMasuPosGet(nextMasu, &nextPos);
        MBCapsuleVecChase(t, &curPos, &nextPos, &pos);
        if (jumpF) {
            pos.y += 300.0 * sin(M_PI * (180.0f * t) / 180.0);
        }
        MBPlayerPosSetV(playerNo, &pos);
        PSVECSubtract(&nextPos, &curPos, &diff);
        MBPlayerRotSet(playerNo, 0.0f, 180.0 * (atan2(diff.x, diff.z) / M_PI), 0.0f);
        ((PLAYERWORK *)MBPlayerWorkGet(playerNo))->walkNum = (int)(1.5f * (float)frames - (float)i);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x451);
    MBPlayerMotionSet(playerNo, TamagoTeamMotId[playerNo], 0);
    if (TamagoTongueMdlId >= 0) {
        MBModelHookSet(MBPlayerModelGet(playerNo), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 4), TamagoTongueMdlId);
        MBModelDispSet(TamagoTongueMdlId, TRUE);
    }
    while (MBPlayerMotionTimeGet(playerNo) < 10.0f) {
        HuPrcVSleep();
    }
    frames = 10;
    for (i = 1; i <= frames; i++) {
        t = (float)i / (float)frames;
        MBMasuPosGet(nextMasu, &pos);
        pos.y += 0.8f * (100.0 * sin(M_PI * (90.0f * t) / 180.0));
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBCapsuleMasuEffAdd(TamagoMasuEffObj, playerNo, TamagoTongueMdlId, nextMasu, 10);
    capsuleVal = MBCapsuleMasuIdGet(nextMasu);
    MBMasuCapsuleSet(nextMasu, -1);
    HuPrcSleep(10);
    frames = 10;
    for (i = 1; i <= frames; i++) {
        t = (float)i / (float)frames;
        MBMasuPosGet(nextMasu, &pos);
        pos.y += 0.8f * (100.0 * cos(M_PI * (90.0f * t) / 180.0));
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    omVibrate(playerNo, 20, 7, 3);
    while (!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }
    if (TamagoTongueMdlId >= 0) {
        MBModelDispSet(TamagoTongueMdlId, FALSE);
        MBModelHookObjReset(MBPlayerModelGet(playerNo), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 4));
    }
    TamagoCharCreate(capsuleVal, GwPlayer[playerNo].charNo);
    MBPlayerMotionSet(playerNo, 1, 0x40000001);
}

static inline void *TamagoWorkAlloc(void)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(TAMAGOWORK), 0x10000000);
}

static void TamagoObjCreate(int playerNo)
{
    static HuVecF tamagoOfsTbl[16] = {
        { 0.0f, 0.0f, -50.0f },
        { -50.0f, 0.0f, -100.0f },
        { 50.0f, 0.0f, -100.0f },
        { -75.0f, 0.0f, -150.0f },
        { 0.0f, 0.0f, -150.0f },
        { 75.0f, 0.0f, -150.0f },
        { -100.0f, 0.0f, -200.0f },
        { -50.0f, 0.0f, -200.0f },
        { 50.0f, 0.0f, -200.0f },
        { -100.0f, 0.0f, -200.0f },
        { -75.0f, 0.0f, -250.0f },
        { 0.0f, 0.0f, -250.0f },
        { 75.0f, 0.0f, -250.0f },
        { -50.0f, 0.0f, -300.0f },
        { 50.0f, 0.0f, -300.0f },
        { 0.0f, 0.0f, -350.0f },
    };
    int i;
    HuVecF pos;
    OMOBJ *obj;
    TAMAGOWORK *work;
    HuVecF rot;
    TAMAGOEGG *egg;

    obj = TamagoObj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, TamagoObjUpdate);
    work = obj->data = TamagoWorkAlloc();
    memset(work, 0, sizeof(TAMAGOWORK));
    egg = work->egg;
    work->playerNo = playerNo;
    work->unk04 = 0;
    work->logIdx = 0;
    work->hatchTime = 0.0f;
    MBPlayerPosGet(playerNo, &pos);
    MBPlayerRotGet(playerNo, &rot);
    work->playerPos = pos;
    work->playerRot = rot;
    for (i = 0; i < TAMAGO_LOG_MAX; i++) {
        work->posLog[i] = pos;
        work->rotLog[i] = rot;
    }
    for (i = 0; i < TAMAGO_EGG_MAX; i++, egg++) {
        egg->modelId = -1;
        egg->masuId = -1;
        egg->mode = 0;
        egg->time = 0;
        egg->wobbleA = egg->wobbleB = 0;
        egg->ampA = 60.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        egg->ampB = 60.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        egg->delay = (i + 1) * 4;
        egg->ofs = tamagoOfsTbl[i];
    }
}

static void TamagoObjUpdate(OMOBJ *obj)
{
    TAMAGOWORK *work = obj->data;
    TAMAGOEGG *egg = work->egg;
    BOOL logF = FALSE;
    float mag;
    HuVecF pos;
    float t;
    HuVecF rot;
    HuVecF ofs;
    HuVecF oldPos;
    HuVecF diff;
    Mtx mtx;
    int i;
    int idx;
    float s;

    if (MBKillCheck() || obj->work[0] != 0) {
        if (!MBKillCheck()) {
            for (i = 0; i < TAMAGO_EGG_MAX; i++, egg++) {
                if (egg->modelId >= 0) {
                    MBModelKill(egg->modelId);
                }
            }
        }
        omDelObjEx(MBObjMan, obj);
        TamagoObj = NULL;
        return;
    }
    MBPlayerPosGet(work->playerNo, &pos);
    MBPlayerRotGet(work->playerNo, &rot);
    if (++work->logIdx >= TAMAGO_LOG_MAX) {
        work->logIdx = 0;
    }
    work->posLog[work->logIdx] = pos;
    work->rotLog[work->logIdx] = rot;
    work->playerPos = pos;
    work->playerRot = rot;
    logF = TRUE; /* never read */
    for (i = 0; i < TAMAGO_EGG_MAX; i++, egg++) {
        if (egg->modelId < 0) {
            continue;
        }
        switch (egg->mode) {
            case 0:
                t = (float)++egg->time / 20.0f;
                s = 0.75 * sin(M_PI * (90.0f * t) / 180.0);
                MBModelScaleSet(egg->modelId, s, s, s);
                if (t >= 1.0f) {
                    s = 0.75f;
                    MBModelScaleSet(egg->modelId, s, s, s);
                    egg->time = 0;
                    egg->mode++;
                }
                /* fallthrough */
            case 1:
                oldPos = egg->curPos;
                idx = work->logIdx - egg->delay;
                while (idx > TAMAGO_LOG_MAX) {
                    idx -= TAMAGO_LOG_MAX;
                }
                while (idx < 0) {
                    idx += TAMAGO_LOG_MAX;
                }
                egg->curPos = work->posLog[idx];
                egg->rot.x = MBCapsuleAngleSumLerp(0.1f, egg->rot.x, work->rotLog[idx].x);
                egg->rot.y = MBCapsuleAngleSumLerp(0.1f, egg->rot.y, work->rotLog[idx].y);
                egg->rot.z = MBCapsuleAngleSumLerp(0.1f, egg->rot.z, work->rotLog[idx].z);
                mtxRot(mtx, egg->rot.x, egg->rot.y, egg->rot.z);
                PSMTXMultVec(mtx, &egg->ofs, &ofs);
                PSVECAdd(&egg->curPos, &ofs, &ofs);
                PSVECSubtract(&work->posLog[idx], &egg->curPos, &diff);
                mag = PSVECMag(&diff);
                t = fabs(mag / 100.0f);
                if (t > 1.0f) {
                    t = 1.0f;
                }
                t = 1.0f - t;
                MBCapsuleVecChase(t, &egg->curPos, &ofs, &egg->curPos);
                MBModelPosSetV(egg->modelId, &egg->curPos);
                PSVECSubtract(&oldPos, &egg->curPos, &diff);
                if (fabs(diff.x) > 10.0 || fabs(diff.y) > 10.0 || fabs(diff.z) > 10.0) {
                    egg->wobbleA = (float)egg->wobbleA + (5.0f + 6.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
                    egg->wobbleB = (float)egg->wobbleB + (5.0f + 6.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
                }
                MBModelRotSet(egg->modelId, egg->ampA * sin(M_PI * egg->wobbleA / 180.0), 0.0f, egg->ampB * sin(M_PI * egg->wobbleB / 180.0));
                break;
            case 2:
                t = (float)++egg->time / (float)egg->timeMax;
                MBCapsuleVecChase(t, &egg->pos, &work->playerPos, &egg->curPos);
                MBModelPosSetV(egg->modelId, &egg->curPos);
                if (t >= 1.0f) {
                    MBModelDispSet(egg->modelId, FALSE);
                }
                break;
            case 3:
                oldPos = egg->curPos;
                idx = work->logIdx - egg->delay;
                while (idx > TAMAGO_LOG_MAX) {
                    idx -= TAMAGO_LOG_MAX;
                }
                while (idx < 0) {
                    idx += TAMAGO_LOG_MAX;
                }
                egg->curPos = work->posLog[idx];
                egg->rot.x = MBCapsuleAngleSumLerp(0.1f, egg->rot.x, work->rotLog[idx].x);
                egg->rot.y = MBCapsuleAngleSumLerp(0.1f, egg->rot.y, work->rotLog[idx].y);
                egg->rot.z = MBCapsuleAngleSumLerp(0.1f, egg->rot.z, work->rotLog[idx].z);
                mtxRot(mtx, egg->rot.x, egg->rot.y, egg->rot.z);
                PSMTXMultVec(mtx, &egg->ofs, &ofs);
                PSVECAdd(&egg->curPos, &ofs, &ofs);
                t = (float)++egg->time / (float)egg->timeMax;
                MBCapsuleVecChase(t, &egg->pos, &ofs, &egg->curPos);
                MBModelPosSetV(egg->modelId, &egg->curPos);
                MBModelDispSet(egg->modelId, TRUE);
                if (t >= 1.0f) {
                    egg->mode++;
                }
                break;
            case 4:
                idx = work->logIdx - egg->delay;
                while (idx > TAMAGO_LOG_MAX) {
                    idx -= TAMAGO_LOG_MAX;
                }
                while (idx < 0) {
                    idx += TAMAGO_LOG_MAX;
                }
                egg->curPos = work->posLog[idx];
                egg->rot.x = MBCapsuleAngleSumLerp(0.1f, egg->rot.x, work->rotLog[idx].x);
                egg->rot.y = MBCapsuleAngleSumLerp(0.1f, egg->rot.y, work->rotLog[idx].y);
                egg->rot.z = MBCapsuleAngleSumLerp(0.1f, egg->rot.z, work->rotLog[idx].z);
                mtxRot(mtx, egg->rot.x, egg->rot.y, egg->rot.z);
                PSMTXMultVec(mtx, &egg->ofs, &ofs);
                PSVECAdd(&egg->curPos, &ofs, &ofs);
                egg->curPos = ofs;
                MBModelPosSetV(egg->modelId, &egg->curPos);
                break;
            case 10:
                t = (float)++egg->time / 20.0f;
                s = 0.75 * cos(M_PI * (90.0f * t) / 180.0);
                MBModelScaleSet(egg->modelId, s, s, s);
                work->hatchTime += 0.2f;
                if (t >= 1.0f) {
                    MBModelKill(egg->modelId);
                    egg->modelId = -1;
                }
                break;
        }
    }
}

static void TamagoObjKill(void)
{
    OMOBJ *obj = TamagoObj;

    if (obj != NULL) {
        obj->work[0] = 1;
    }
}

static void TamagoCharCreate(int capsuleNo, int charNo)
{
    OMOBJ *obj = TamagoObj;
    TAMAGOWORK *work;
    TAMAGOEGG *egg;
    int i;

    if (obj == NULL) {
        return;
    }
    work = obj->data;
    egg = work->egg;
    for (i = 0; i < TAMAGO_EGG_MAX; i++, egg++) {
        if (egg->modelId == -1) {
            break;
        }
    }
    if (i >= TAMAGO_EGG_MAX) {
        return;
    }
    if ((s16)MBCapsuleValueMasuIdGet(capsuleNo) >= 0x28) {
        return;
    }
    switch (charNo) {
        case 2:
        case 5:
        case 9:
        case 10:
            egg->modelId = MBModelCreate(0xF0054, NULL, TRUE);
            break;
        default:
            egg->modelId = MBModelCreate(0xF0053, NULL, TRUE);
            break;
    }
    MBModelPosSetV(egg->modelId, &work->playerPos);
    MBModelScaleSet(egg->modelId, 0.001f, 0.001f, 0.001f);
    egg->masuId = capsuleNo;
    egg->mode = 0;
    egg->time = 0;
    egg->wobbleA = egg->wobbleB = 0;
    egg->ampA = 60.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
    egg->ampB = 60.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
    egg->delay = (i + 1) * 4;
    egg->curPos = work->playerPos;
}

static int TamagoCapsuleGet(void)
{
    OMOBJ *obj = TamagoObj;
    TAMAGOWORK *work;
    TAMAGOEGG *egg;
    int i;

    if (obj == NULL) {
        return -1;
    }
    work = obj->data;
    egg = work->egg;
    for (i = 0; i < TAMAGO_EGG_MAX; i++, egg++) {
        if (egg->modelId != -1) {
            break;
        }
    }
    if (i >= TAMAGO_EGG_MAX) {
        return -1;
    }
    egg->mode = 10;
    egg->time = 0;
    return (s16)MBCapsuleValueMasuIdGet(egg->masuId);
}

static int TamagoCapsuleNumGet(void)
{
    OMOBJ *obj = TamagoObj;
    TAMAGOWORK *work;
    TAMAGOEGG *egg;
    int i;
    int num;

    if (obj == NULL) {
        return 0;
    }
    work = obj->data;
    egg = work->egg;
    for (i = 0, num = 0; i < TAMAGO_EGG_MAX; i++, egg++) {
        if (egg->modelId != -1) {
            num++;
        }
    }
    return num;
}

void MBTamagoDispSet(BOOL dispF)
{
    OMOBJ *obj = TamagoObj;
    TAMAGOWORK *work;
    TAMAGOEGG *egg;
    HuVecF pos;
    HuVecF rot;
    int i;
    int dummy;

    if (obj != NULL) {
        work = obj->data;
        if (dispF) {
            MBPlayerPosGet(work->playerNo, &pos);
            MBPlayerRotGet(work->playerNo, &rot);
            for (i = 0; i < TAMAGO_LOG_MAX; i++) {
                work->posLog[i] = pos;
                work->rotLog[i] = rot;
            }
            work->playerPos = pos;
            work->playerRot = rot;
        }
        egg = work->egg;
        i = 0;
        dummy = 0;
        for (; i < TAMAGO_EGG_MAX; i++, egg++) {
            if (egg->modelId != -1) {
                MBModelDispSet(egg->modelId, dispF);
            }
        }
    }
}

void MBTamagoEnableSet(BOOL enableF)
{
    OMOBJ *obj = TamagoObj;
    TAMAGOWORK *work;
    TAMAGOEGG *egg;
    HuVecF pos;
    HuVecF rot;
    HuVecF diff;
    float mag;
    int i;
    int dummy;

    if (obj != NULL) {
        work = obj->data;
        MBPlayerPosGet(work->playerNo, &pos);
        MBPlayerRotGet(work->playerNo, &rot);
        if (enableF) {
            for (i = 0; i < TAMAGO_LOG_MAX; i++) {
                work->posLog[i] = pos;
                work->rotLog[i] = rot;
            }
            work->playerPos = pos;
            work->playerRot = rot;
        }
        egg = work->egg;
        i = 0;
        dummy = 0;
        for (; i < TAMAGO_EGG_MAX; i++, egg++) {
            if (egg->modelId != -1) {
                if (!enableF) {
                    MBModelPosGet(egg->modelId, &egg->pos);
                    PSVECSubtract(&pos, &egg->pos, &diff);
                    mag = PSVECMag(&diff);
                    egg->time = 0;
                    egg->timeMax = mag / 15.000001f;
                    egg->mode = 2;
                } else {
                    egg->pos = pos;
                    mag = PSVECMag(&egg->ofs);
                    egg->time = 0;
                    egg->timeMax = mag / 15.000001f;
                    egg->mode = 3;
                }
            }
        }
        if (!enableF) {
            do {
                HuPrcVSleep();
                egg = work->egg;
                for (i = 0; i < TAMAGO_EGG_MAX; i++, egg++) {
                    if (egg->modelId != -1 && MBModelDispGet(egg->modelId)) {
                        break;
                    }
                }
            } while (i < TAMAGO_EGG_MAX);
        } else {
            do {
                HuPrcVSleep();
                egg = work->egg;
                for (i = 0; i < TAMAGO_EGG_MAX; i++, egg++) {
                    if (egg->modelId != -1 && egg->mode != 4) {
                        break;
                    }
                }
            } while (i < TAMAGO_EGG_MAX);
            egg = work->egg;
            for (i = 0; i < TAMAGO_EGG_MAX; i++, egg++) {
                if (egg->modelId != -1) {
                    egg->mode = 1;
                }
            }
        }
    }
}

static inline s16 VacuumCoinDispCreate(int playerNo, int coin)
{
    return MBCoinDispPlayerCreate(0, playerNo, coin, -1, TRUE);
}

static inline BOOL VacuumCoinDispKillCheck(s16 id)
{
    return MBCoinDispKillCheck(id);
}

void MBCapsuleVaccum(void)
{
    HuVecF startPos;
    HuVecF endPos;
    OMOBJ *suckObj[8];
    int playerList[8];
    int count;
    int j;
    int coinSum;
    OMOBJ *coinObj;
    Mtx hookMtx;
    Mtx modelMtx;
    int time;
    int effSeId;
    HuVecF playerPos;
    int coinOther;
    float t;
    int doneF;
    int rouletteNum;
    HuVecF modelPos;
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int plMasuId = GwPlayer[playerNo].masuId;
    int i;
    int motId;
    int coinRemain[8];
    int modelId;
    HuVecF tmpPos;
    OMOBJ *windObj;
    int coinTotal[8];
    int coinDisp[8];

    MBPlayerPosGet(playerNo, &playerPos);
    MBCapsuleReadyWait(work);
    work->explodeObj = MBCapsuleExplodeEffCreate();
    switch (GwPlayer[playerNo].charNo) {
        case 4:
            motId = MBPlayerMotionCreate(playerNo, 0x100005);
            break;
        case 6:
            motId = MBPlayerMotionCreate(playerNo, 0x100006);
            break;
        default:
            motId = MBPlayerMotionCreate(playerNo, 0xAA0028);
            break;
    }
    MBMotionSpeedSet(modelId = MBCapsuleModelCreate(&work->objWork, 0x100016, NULL, 0, 2, 0), 0.0f);
    MBModelAttrSet(modelId, 0x40000001);
    MBModelDispSet(modelId, FALSE);
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) < 3) {
        HuPrcVSleep();
    }
    MBModelDispSet(modelId, TRUE);
    MBPlayerPosGet(playerNo, &startPos);
    startPos.y += 30.000002f;
    startPos.z += 65.0f;
    MBPlayerPosGet(playerNo, &endPos);
    endPos.y += 250.0f;
    for (i = 1; i <= 30u; i++) {
        t = (float)i / 30.0f;
        MBCapsuleVecChase(cos(M_PI * (90.0f * t) / 180.0), &startPos, &endPos, &modelPos);
        modelPos.y += 100.0 * sin(M_PI * (180.0f * t) / 180.0);
        MBModelPosSetV(modelId, &modelPos);
        HuPrcVSleep();
    }
    MBWinCreate(1, 0x190003, 0);
    MBTopWinWait();
    rouletteNum = VacuumRoulette(playerNo);
    coinSum = coinOther = 0;
    MBCapsuleStatusDispSetAll(1, 1);
    MBPlayerMotionShiftSet(playerNo, motId, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(8);
    MBModelPosGet(modelId, &modelPos);
    MBModelPosSet(modelId, 0.0f, 0.0f, 0.0f);
    MBModelRotSet(modelId, 0.0f, 0.0f, 0.0f);
    for (i = 1; i <= 30; i++) {
        t = (float)i / 30.0f;
        Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(playerNo)), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0), hookMtx);
        MBModelMtxGet(modelId, modelMtx);
        MBCapsuleMtxChase(t, modelMtx, hookMtx, modelMtx);
        modelMtx[0][3] = modelPos.x + t * (hookMtx[0][3] - modelPos.x);
        modelMtx[1][3] = modelPos.y + t * (hookMtx[1][3] - modelPos.y);
        modelMtx[2][3] = modelPos.z + t * (hookMtx[2][3] - modelPos.z);
        MBModelMtxSet(modelId, modelMtx);
        HuPrcVSleep();
    }
    PSMTXIdentity(hookMtx);
    MBModelMtxSet(modelId, hookMtx);
    Hu3DMotionStartEndSet(MBModelIDGet(MBPlayerModelGet(playerNo)), 30.0f, 120.0f);
    MBModelHookSet(MBPlayerModelGet(playerNo), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0), modelId);
    work->vacPlayerNo = playerNo;
    work->vacModelId = modelId;
    coinObj = VacuumCoinCreate(work);
    MBPlayerPosGet(playerNo, &startPos);
    startPos.y += 150.0f;
    endPos = startPos;
    endPos.y += 700.0f;
    MBCapsuleVacuumEffCreate();
    HuPrcVSleep();
    MBCapsuleVacuumCoinCreate();
    HuPrcVSleep();
    for (i = 0; i < MBPlayerNum; i++) {
        if (!MBCapsuleCullPlayerCheck(i)) {
            MBPlayerDispSet(i, FALSE);
        }
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (CapGrpGet(i) != CapGrpGet(playerNo)) {
            suckObj[i] = VacuumSuckCreate(i, &playerPos);
        } else {
            suckObj[i] = NULL;
        }
    }
    windObj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, VacuumWindUpdate);
    windObj->work[0] = 3;
    windObj->work[1] = 0;
    windObj->work[2] = playerNo;
    effSeId = MBAudFXPlay(0x452);
    for (i = 0; i < 30u; i++) {
        t = (float)i / 30.0f;
        MBCapsuleVacuumEffTPLvlSet(0.9f * t);
        MBMotionSpeedSet(modelId, t);
        HuPrcVSleep();
    }
    windObj->work[0] = 6;
    windObj->work[1] = 0;
    for (i = 0; i < 60u; i++) {
        HuPrcVSleep();
    }
    MBWipeDissolveFadeOut();
    windObj->work[0] = 6;
    windObj->work[1] = 1;
    for (i = 1; i < MBMasuNumGet(); i++) {
        for (j = 0, count = 0; j < MBPlayerNum; j++) {
            if (CapGrpGet(j) != CapGrpGet(playerNo) && i == GwPlayer[j].masuId && MBPlayerMoveFlagTeamCheck(j)) {
                playerList[count] = j;
                coinTotal[count] = coinRemain[count] = rouletteNum;
                if (coinRemain[count] > MBPlayerCoinGet(playerList[count])) {
                    coinRemain[count] = MBPlayerCoinGet(playerList[count]);
                }
                coinDisp[count] = -1;
                count++;
            }
        }
        if (count <= 0) {
            continue;
        }
        for (j = 0; j < MBPlayerNum; j++) {
            MBPlayerDispSet(j, FALSE);
        }
        MBMasuPosGet(i, &playerPos);
        for (j = 0; j < MBPlayerNum; j++) {
            MBPlayerPosGet(j, &tmpPos);
            PSVECSubtract(&tmpPos, &playerPos, &tmpPos);
            if (fabs(tmpPos.x) < 1000.0 && fabs(tmpPos.z) < 1000.0) {
                MBPlayerDispSet(j, TRUE);
            }
        }
        tmpPos.x = tmpPos.z = 0.0f;
        tmpPos.y = 150.0f;
        MBCameraMasuViewSet(i, 0, &tmpPos, 2000.0f, -1.0f, -1);
        MBCameraSkipSet(FALSE);
        MBCameraMotionWait();
        MBWipeDissolveFadeIn();
        doneF = FALSE;
        for (time = 0; time < 60u || !doneF; time++) {
            for (j = 0; j < MBPlayerNum; j++) {
                if (CapGrpGet(j) != CapGrpGet(playerNo) && plMasuId == GwPlayer[j].masuId && time % 20 == 0) {
                    omVibrate(j, 20, 4, 4);
                }
            }
            if (time > 15u && (time & 3) == 0) {
                for (j = 0; j < count; j++) {
                    if (coinRemain[j] > 0) {
                        MBAudFXPlay(3);
                        coinRemain[j]--;
                        coinSum++;
                        if (i != plMasuId) {
                            coinOther++;
                        }
                        MBPlayerCoinAdd(playerList[j], -1);
                        MBPlayerPosGet(playerList[j], &tmpPos);
                        tmpPos.y += 150.0f;
                        MBCapsuleVacuumCoinReset(&tmpPos, TRUE);
                    }
                }
            }
            for (j = 0; j < count; j++) {
                if (coinRemain[j] > 0) {
                    break;
                }
            }
            if (j >= count) {
                doneF = TRUE;
            }
            HuPrcVSleep();
        }
        for (j = 0; j < count; j++) {
            MBPlayerPosGet(playerList[j], &tmpPos);
            tmpPos.y += 250.0f;
            coinDisp[j] = VacuumCoinDispCreate(playerList[j], -coinTotal[j]);
        }
        do {
            for (j = 0; j < MBPlayerNum; j++) {
                if (CapGrpGet(j) != CapGrpGet(playerNo) && plMasuId == GwPlayer[j].masuId && time % 20 == 0) {
                    omVibrate(j, 20, 4, 4);
                }
            }
            HuPrcVSleep();
        } while (!VacuumCoinDispKillCheck(coinDisp[count - 1]));
        MBWipeDissolveFadeOut();
    }
    MBCameraPlayerViewNextSnapSet(playerNo, 2);
    MBCameraMotionWait();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (!MBCapsuleCullPlayerCheck(i)) {
            MBPlayerDispSet(i, FALSE);
        }
    }
    windObj->work[0] = 6;
    windObj->work[1] = 0;
    for (i = 0; i < 10 && i < coinSum && i < coinOther; i++) {
        MBPlayerPosGet(playerNo, &tmpPos);
        tmpPos.x += (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)) * 100.0f * 15.0f - 2000.0f;
        tmpPos.y += 5.0f * (100.0f * (1.0f + 0.5f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f))));
        tmpPos.z += 1500.0f + 20.0f * (100.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        MBCapsuleVacuumCoinReset(&tmpPos, FALSE);
    }
    MBWipeDissolveFadeIn();
    for (i = 0; i < 60u || MBCapsuleVacuumCoinNumGet() > 0; i++) {
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (suckObj[i] != NULL) {
            suckObj[i]->work[0] = 1;
        }
    }
    if (effSeId >= 0) {
        MBAudFXStop(effSeId);
    }
    windObj->work[0] = 3;
    windObj->work[1] = 1;
    for (i = 0; i < 30u; i++) {
        t = (float)i / 30.0f;
        MBCapsuleVacuumEffTPLvlSet(0.9f * (1.0f - t));
        MBMotionSpeedSet(modelId, 1.0f - t);
        HuPrcVSleep();
    }
    windObj->work[3] = 1;
    coinObj->work[0] = 1;
    MBModelHookObjReset(MBPlayerModelGet(playerNo), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0));
    MBModelDispSet(modelId, FALSE);
    MBAudFXPlay(0x342);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    MBCapsulePlayerMotShiftWait(playerNo, 1, 0x40000001, TRUE);
    MBCapsuleVacuumEffKill();
    MBCapsuleVacuumCoinKill();
    MBCameraPlayerViewNextSet(playerNo, 0);
    MBCameraMotionWait();
    if (coinSum != 0) {
        MBCoinAddProcExec(0, playerNo, coinSum, 1, 1, 0, 1, 1);
        MBPlayerWinLoseVoicePlay(playerNo, 9, 0x201);
        MBCapsulePlayerMotShiftWait(playerNo, 9, 0, TRUE);
        MBCapsulePlayerMotShiftWait(playerNo, 1, 0x40000001, TRUE);
    }
    MBPlayerMotionKill(playerNo, motId);
    HuPrcEnd();
}

void MBCapsuleVaccumDestroy(void)
{
}

static int VacuumRoulette(int playerNo)
{
    static int rouletteData[6][5] = {
        { 0x0008008F, 0x14, 0, 0, 0 },
        { 0x0008008E, 0x50, 0, 0, 0 },
        { 0x0008009C, 0x46, 0, 0x46, 3 },
        { 0x0008009C, 0x46, -0x46, 0, 2 },
        { 0x0008009C, 0x46, 0, -0x46, 1 },
        { 0x0008009C, 0x46, 0x46, 0, 0 },
    };
    static int rouletteDataSingle[6][5] = {
        { 0x0008008F, 0x14, 0, 0, 0 },
        { 0x0008008E, 0x50, 0, 0, 0 },
        { 0x0008009C, 0x46, 0, 0x46, 4 },
        { 0x0008009C, 0x46, -0x46, 0, 3 },
        { 0x0008009C, 0x46, 0, -0x46, 2 },
        { 0x0008009C, 0x46, 0x46, 0, 1 },
    };
    static int rouletteStopNum[4][4] = {
        { 1, 2, 3, 3 },
        { 1, 2, 2, 3 },
        { 0, 1, 1, 2 },
        { 0, 0, 1, 2 },
    };
    static int partyResult[4] = { 10, 5, 3, 1 };
    static int singleResult[4] = { 20, 10, 5, 3 };
    int spr[6];
    u8 insertMes[16];
    float angle = 180.0f;
    float speed = 0.0f;
    float scale;
    float t;
    float speed2;
    float angle2;
    int padNo;
    int seId;
    int stopTick;
    int stopNum;
    int winId;
    int slowTime;
    int stopNo;
    int result;
    int i;
    int k;

    if (GwPlayer[playerNo].comF) {
        padNo = -1;
    } else {
        padNo = GwPlayer[playerNo].padNo;
    }
    if (GWPartyGet() != FALSE) {
        for (k = 0; k < 6; k++) {
            if ((s32)(rouletteData[k][0] & 0xFFFF0000) == 0x80000) {
                spr[k] = (s16)espEntry(MBBoardDataNumGet(rouletteData[k][0]), (s16)rouletteData[k][1], (s16)rouletteData[k][4]);
            } else {
                spr[k] = (s16)espEntry(rouletteData[k][0], (s16)rouletteData[k][1], (s16)rouletteData[k][4]);
            }
            espAttrSet(spr[k], 9);
            espPosSet(spr[k], 288.0f + rouletteData[k][2], 240.0f + rouletteData[k][3]);
            espDrawNoSet(spr[k], 0x20);
        }
    } else {
        for (k = 0; k < 6; k++) {
            if ((s32)(rouletteDataSingle[k][0] & 0xFFFF0000) == 0x80000) {
                spr[k] = (s16)espEntry(MBBoardDataNumGet(rouletteDataSingle[k][0]), (s16)rouletteDataSingle[k][1], (s16)rouletteDataSingle[k][4]);
            } else {
                spr[k] = (s16)espEntry(rouletteDataSingle[k][0], (s16)rouletteDataSingle[k][1], (s16)rouletteDataSingle[k][4]);
            }
            espAttrSet(spr[k], 9);
            espPosSet(spr[k], 288.0f + rouletteDataSingle[k][2], 240.0f + rouletteDataSingle[k][3]);
            espDrawNoSet(spr[k], 0x20);
        }
    }
    for (i = 1; i <= 30u; i++) {
        t = (float)i / 30.0f;
        scale = t + sin(M_PI * (180.0f * t) / 180.0);
        for (k = 0; k < 6; k++) {
            espScaleSet(spr[k], scale, scale);
            espPosSet(spr[k], 288.0f + scale * rouletteData[k][2], 240.0f + scale * rouletteData[k][3]);
        }
        espZRotSet(spr[0], 180.0f + angle);
        HuPrcVSleep();
    }
    winId = MBWinCreateHelp(0x1B0041);
    insertMes[0] = 14;
    insertMes[1] = 3;
    insertMes[2] = 0;
    MBTopWinInsertMesSet((u32)insertMes, 0);
    seId = MBAudFXPlay(0x45A);
    for (i = 1; i <= 30u; i++) {
        t = (float)i / 30.0f;
        speed = 20.0f * (t * t);
        angle += speed;
        if (angle >= 360.0f) {
            angle -= 360.0f;
        }
        espZRotSet(spr[0], 180.0f + angle);
        HuPrcVSleep();
    }
    stopTick = 60.0f + 90.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f));
    for (i = 1; i <= 36000u; i++) {
        angle += speed;
        if (angle >= 360.0f) {
            angle -= 360.0f;
        }
        espZRotSet(spr[0], 180.0f + angle);
        if (padNo == -1 && i >= stopTick) {
            break;
        }
        if (MBPadBtnDown(playerNo) & 0x100) {
            break;
        }
        HuPrcVSleep();
    }
    if (seId != -1) {
        MBAudFXStop(seId);
    }
    seId = -1;
    MBWinKill(winId);
    if (padNo == -1) {
        slowTime = 60.0f * (1.0f + 0.3f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
    } else {
        stopNum = rouletteStopNum[GwPlayer[playerNo].level][MBRandMod(4)];
        slowTime = 60;
        do {
            slowTime += 2;
            speed2 = speed;
            angle2 = angle;
            while (speed2 > 0.0f) {
                speed2 -= 20.0f * (1.0f / (float)slowTime);
                if (speed2 < 0.0f) {
                    speed2 = 0.0f;
                }
                angle2 += speed2;
                if (angle2 >= 360.0f) {
                    angle2 -= 360.0f;
                }
            }
            stopNo = (45.0f + angle2) / 90.0f;
            if (stopNo < 0) {
                stopNo += 4;
            } else if (stopNo >= 4) {
                stopNo -= 4;
            }
        } while (stopNo != stopNum);
        slowTime = (float)slowTime + 6.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f));
    }
    while (speed > 0.0f) {
        speed -= 20.0f * (1.0f / (float)slowTime);
        if (speed < 0.0f) {
            speed = 0.0f;
        }
        angle += speed;
        if (angle >= 360.0f) {
            angle -= 360.0f;
        }
        espZRotSet(spr[0], 180.0f + angle);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x42C);
    result = (45.0f + angle) / 90.0f;
    if (result < 0) {
        result += 4;
    } else if (result >= 4) {
        result -= 4;
    }
    for (i = 1; i <= 180u; i += 3) {
        t = (float)i / 180.0f;
        scale = 1.0 + 0.3f * sin(M_PI * (3.0f * (360.0f * t)) / 180.0);
        espScaleSet(spr[result + 2], scale, scale);
        HuPrcVSleep();
    }
    for (i = 1; i <= 18u; i++) {
        t = 1.0f - (float)i / 18.0f;
        scale = t;
        for (k = 0; k < 6; k++) {
            espScaleSet(spr[k], scale, scale);
            espPosSet(spr[k], 288.0f + scale * rouletteData[k][2], 240.0f + scale * rouletteData[k][3]);
        }
        HuPrcVSleep();
    }
    for (k = 0; k < 6; k++) {
        espKill(spr[k]);
    }
    if (GWPartyGet() != FALSE) {
        return partyResult[result];
    }
    return singleResult[result];
}

static OMOBJ *VacuumSuckCreate(int playerNo, HuVecF *pos)
{
    OMOBJ *obj;
    VACUUMSUCK *work;
    HuVecF diff;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, VacuumSuckUpdate);
    work = obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(VACUUMSUCK), 0x10000000);
    memset(work, 0, sizeof(VACUUMSUCK));
    work->playerNo = playerNo;
    work->masuId = GwPlayer[playerNo].masuId;
    work->mode = 0;
    work->time = 0;
    work->unk10 = 0;
    work->timer = 0;
    work->maxTimer = 30.0f * (1.0f + 0.5f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
    work->speed = 100.0f * (0.3f + 0.2f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
    MBPlayerPosGet(playerNo, &work->start);
    PSVECSubtract(pos, &work->start, &diff);
    diff.y = 0.0f;
    if (PSVECMag(&diff) > 0.0f) {
        PSVECNormalize(&diff, &diff);
    }
    PSVECScale(&diff, &diff, work->speed);
    PSVECAdd(&work->start, &diff, &work->end);
    work->motId = MBPlayerMotionCreate(playerNo, 0xB0001C);
    MBPlayerPosFixSnapSet(work->playerNo, FALSE);
    return obj;
}

static inline float VacuumSin(float angle)
{
    return MBSinDeg(angle);
}

static void VacuumSuckUpdate(OMOBJ *obj)
{
    VACUUMSUCK *work = obj->data;
    HuVecF pos;
    HuVecF rot;
    float t = 0.0f;
    float sinVal;

    if (MBKillCheck()) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (work->mode) {
        case 0:
            work->time = (float)work->time + (1.0f + 2.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
            sinVal = fabs(VacuumSin(work->time));
            pos.x = work->start.x + sinVal * (work->end.x - work->start.x);
            pos.y = work->start.y + sinVal * (work->end.y - work->start.y);
            pos.z = work->start.z + sinVal * (work->end.z - work->start.z);
            MBPlayerPosSetV(work->playerNo, &pos);
            if (work->time >= 90) {
                MBPlayerMotionShiftSet(work->playerNo, 3, 0.0f, 8.0f, 0x40000001);
                work->mode++;
                work->unk10 = 0;
            }
            break;
        case 1:
            work->time = (float)work->time + (1.0f + 2.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
            sinVal = fabs(VacuumSin(work->time));
            pos.x = work->start.x + sinVal * (work->end.x - work->start.x);
            pos.y = work->start.y + sinVal * (work->end.y - work->start.y);
            pos.z = work->start.z + sinVal * (work->end.z - work->start.z);
            MBPlayerPosSetV(work->playerNo, &pos);
            MBPlayerRotGet(work->playerNo, &rot);
            PSVECSubtract(&work->start, &work->end, &pos);
            rot.y = MBCapsuleAngleLerp(180.0 * (atan2(pos.x, pos.z) / M_PI), rot.y, 5.0f);
            MBPlayerRotSetV(work->playerNo, &rot);
            if (work->time >= 180) {
                MBPlayerMotionShiftSet(work->playerNo, work->motId, 0.0f, 8.0f, 0x40000001);
                work->mode++;
                work->unk10 = 0;
            }
            break;
        case 2:
            work->time = (float)work->time + (1.0f + 2.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
            sinVal = fabs(VacuumSin(work->time));
            if (obj->work[0] != 0) {
                t = (float)work->timer++ / (float)work->maxTimer;
                sinVal *= cos(M_PI * (90.0f * t) / 180.0);
            }
            pos.x = work->start.x + sinVal * (work->end.x - work->start.x);
            pos.y = work->start.y + sinVal * (work->end.y - work->start.y);
            pos.z = work->start.z + sinVal * (work->end.z - work->start.z);
            MBPlayerPosSetV(work->playerNo, &pos);
            if (obj->work[0] != 0 && t >= 1.0f) {
                MBPlayerRotateStart(work->playerNo, 0, 15);
                MBPlayerMotionShiftSet(work->playerNo, 1, 0.0f, 8.0f, 0x40000001);
                MBPlayerPosGet(work->playerNo, &work->end);
                work->mode++;
                work->time = 0;
                work->unk10 = 8;
            }
            break;
        case 3:
            if (++work->time > 20) {
                MBPlayerCommonMotionKill(work->playerNo, work->motId);
                omDelObjEx(MBObjMan, obj);
                return;
            }
            break;
    }
}

static OMOBJ *VacuumCoinCreate(CAPWORK *capWork)
{
    OMOBJ *obj;
    void *mem;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, VacuumCoinUpdate);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPWORK), 0x10000000);
    obj->data = mem;
    memcpy(obj->data, capWork, sizeof(CAPWORK));
    return obj;
}

static void VacuumCoinUpdate(OMOBJ *obj)
{
    static HuVecF yOfsLow = { 0.0f, 100.0f, 0.0f };
    static HuVecF yOfsHigh = { 0.0f, 750.0f, 0.0f };
    CAPWORK *work = obj->data;
    HuVecF posA;
    HuVecF posB;
    HuVecF pos;
    Mtx mtx;
    int playerNo;
    int modelId;
    int vacModelId;

    if (obj->work[0] != 0 || MBKillCheck()) {
        if (obj->work[0] != 0) {
            playerNo = work->vacPlayerNo;
            modelId = MBModelIDGet(MBPlayerModelGet(playerNo));
            Hu3DModelObjMtxGet(modelId, CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0), mtx);
            pos.x = mtx[0][3];
            pos.y = mtx[1][3];
            pos.z = mtx[2][3];
            MBCapsuleDustCloudAdd(work->explodeObj, pos);
        }
        omDelObjEx(MBObjMan, obj);
    } else {
        playerNo = work->vacPlayerNo;
        vacModelId = work->vacModelId;
        modelId = MBModelIDGet(MBPlayerModelGet(playerNo));
        Hu3DModelObjMtxGet(modelId, CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0), mtx);
        PSMTXMultVec(mtx, &yOfsLow, &posA);
        PSMTXMultVec(mtx, &yOfsHigh, &posB);
        MBCapsuleVacuumCoinPosSet(&posA, &posB);
    }
}

static void VacuumWindUpdate(OMOBJ *obj)
{
    HuVecF pos;
    int i;

    if (obj->work[3] != 0 || MBKillCheck()) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (++VacuumWindVibrateTime >= 20) {
        omVibrate(obj->work[2], 20, 4, 4);
        VacuumWindVibrateTime = 0;
    }
    for (i = 0; i < obj->work[0]; i++) {
        MBCameraPosTargetGet(&pos);
        pos.x += 30.0f * (100.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        pos.y += 3.0f * (100.0f * (1.0f + 0.5f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f))));
        pos.z += 20.0f * (100.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        MBCapsuleVacuumEffAdd(&pos, obj->work[1]);
    }
}

void MBCapsuleBikkuri(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int masuId = GwPlayer[playerNo].masuId;
    Mtx hookMtx;
    Mtx modelMtx;
    HuVecF playerPos;
    HuVecF pos;
    HuVecF modelPos;
    HuVecF endPos;
    float t;
    float scale;
    float ang;
    float amp;
    int i;
    int modelId;

    MBCapsuleReadyWait(work);
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) < 3) {
        HuPrcVSleep();
    }
    modelId = MBCapsuleModelCreate(&work->objWork, 0x100017, NULL, 1, 0, 0);
    MBPlayerPosGet(playerNo, &playerPos);
    pos = playerPos;
    pos.y += 250.0f;
    MBModelPosSetV(modelId, &pos);
    MBMotionSpeedSet(modelId, 0.0f);
    MBModelRotSet(modelId, 0.0f, 0.0f, 45.0f);
    for (i = 1; i <= 30u; i++) {
        t = (float)i / 30.0f;
        scale = sin(M_PI * (90.0f * t) / 180.0) + sin(M_PI * (180.0f * t) / 180.0);
        MBModelScaleSet(modelId, scale, scale, scale);
        HuPrcVSleep();
    }
    if (GwPlayer[playerNo].charNo != 8) {
        MBPlayerMotionShiftSet(playerNo, 7, 0.0f, 8.0f, 0);
        HuPrcSleep(24);
        PSMTXIdentity(modelMtx);
        MBModelMtxSet(modelId, modelMtx);
        MBModelPosGet(modelId, &modelPos);
        for (i = 1; i <= 10; i++) {
            t = (float)i / 10.0f;
            Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(playerNo)), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0), hookMtx);
            endPos.x = hookMtx[0][3];
            endPos.y = hookMtx[1][3];
            endPos.z = hookMtx[2][3];
            MBCapsuleVecChase(t, &modelPos, &endPos, &pos);
            MBModelMtxGet(modelId, modelMtx);
            MBCapsuleMtxChase(t, modelMtx, hookMtx, modelMtx);
            modelMtx[0][3] = modelMtx[1][3] = modelMtx[2][3] = 0.0f;
            MBModelMtxSet(modelId, modelMtx);
            MBModelPosSetV(modelId, &pos);
            HuPrcVSleep();
        }
        PSMTXIdentity(modelMtx);
        MBModelMtxSet(modelId, modelMtx);
        MBModelPosSet(modelId, 0.0f, 0.0f, 0.0f);
        MBModelRotSet(modelId, 0.0f, 0.0f, 0.0f);
        MBModelScaleSet(modelId, 1.0f, 1.0f, 1.0f);
        MBModelHookSet(MBPlayerModelGet(playerNo), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0), modelId);
        while (!MBPlayerMotionEndCheck(playerNo)) {
            HuPrcVSleep();
        }
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        for (i = 1; i <= 10; i++) {
            t = (float)i / 10.0f;
            scale = cos(M_PI * (90.0f * t) / 180.0);
            MBModelScaleSet(modelId, scale, scale, scale);
            HuPrcVSleep();
        }
        MBModelDispSet(modelId, FALSE);
        MBModelHookObjReset(MBPlayerModelGet(playerNo), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0));
    } else {
        MBModelPosGet(modelId, &modelPos);
        MBPlayerPosGet(playerNo, &endPos);
        endPos.y += 75.0f;
        for (i = 1; i <= 90u; i++) {
            t = (float)i / 90.0f;
            scale = cos(M_PI * (90.0f * t) / 180.0);
            amp = 100.0 * sin(M_PI * (180.0f * t) / 180.0);
            ang = 720.0f * t;
            MBCapsuleVecChase(t, &modelPos, &endPos, &pos);
            pos.x += amp * sin(M_PI * ang / 180.0);
            pos.z += amp * cos(M_PI * ang / 180.0);
            MBModelPosSetV(modelId, &pos);
            MBModelScaleSet(modelId, scale, scale, scale);
            HuPrcVSleep();
        }
        MBModelDispSet(modelId, FALSE);
    }
    MBPlayerStatusEffSet(work->playerNo, 11);
    MBBikkuriPlayerPrev = -1;
    HuPrcEnd();
}

void MBCapsuleBikkuriDestroy(void)
{
}

void MBBikkuriBegin(int playerNo, int modelArg, int doubleF)
{
    void *shootEff;
    HuVecF effPos;
    GXColor color;
    int j;
    HuVecF hookLocal;
    int modelId;
    float t;
    HuVecF hookWorld;
    int i;
    float cosVal;
    HuVecF vecA;
    HuVecF vecB;
    float sinVal;
    HuVecF vel;
    HuVecF pos;
    int motId[3]; // MATCH HACK
    Mtx hookMtx;

    MBPlayerFlagSet(GwPlayer[playerNo].masuId);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    BikkuriGlowObj = MBCapsuleGlowEffCreate();
    HuPrcVSleep();
    shootEff = MBCapsuleShootEffCreate2();
    switch (GwPlayer[playerNo].charNo) {
        case 8:
            motId[0] = MBPlayerMotionCreate(playerNo, 0x100003);
            break;
        case 11:
            motId[0] = MBPlayerMotionCreate(playerNo, 0x100004);
            break;
        default:
            motId[0] = MBPlayerMotionCreate(playerNo, 0xAA0043);
            break;
    }
    HuPrcVSleep();
    if (modelArg <= 0) {
        modelId = MBModelDvdFileCreate(0x100017, NULL, TRUE);
        Hu3DMotionCalc(MBModelIDGet(modelId));
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), "fook", hookMtx);
        hookLocal.x = hookMtx[0][3];
        hookLocal.y = hookMtx[1][3];
        hookLocal.z = hookMtx[2][3];
        MBModelHookSet(MBPlayerModelGet(playerNo), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0), modelId);
        sinVal = 0.0001f;
        MBModelScaleSet(modelId, sinVal, sinVal, sinVal);
        MBModelPosSet(modelId, 0.0f, 0.0f, 0.0f);
        MBModelRotSet(modelId, 0.0f, 0.0f, 0.0f);
    } else {
        modelId = modelArg;
    }
    MBPlayerMotionShiftSet(playerNo, motId[0], 0.0f, 8.0f, 0);
    if (modelArg <= 0) {
        for (i = 1; i <= 12u; i++) {
            t = (float)i / 12.0f;
            sinVal = sin(M_PI * (90.0f * t) / 180.0);
            MBModelScaleSet(modelId, sinVal, sinVal, sinVal);
            HuPrcVSleep();
        }
    }
    while (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != -1) {
        HuPrcVSleep();
    }
    MBPlayerMotionSpeedSet(playerNo, 0.0f);
    Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(playerNo)), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0), hookMtx);
    PSMTXMultVec(hookMtx, &hookLocal, &hookWorld);
    MBAudFXPlay(0x457);
    MBCapsuleShootEffTransformSet(shootEff, &hookWorld, 0, 0);
    for (i = 0; i < 30U; i++) {
        t = (float)i / 30.0f;
        sinVal = sin(M_PI * (90.0f * t) / 180.0);
        cosVal = cos(M_PI * (90.0f * t) / 180.0);
        for (j = 0; j < 5; j++) {
            pos.x = pos.y = pos.z = 0.0f;
            vecA.x = 360.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f));
            vecA.y = 360.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f));
            vecA.z = 360.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f));
            vecB.x = 360.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
            vecB.y = 360.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
            vecB.z = 360.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
            MBCapsuleShootEffAdd(shootEff, &pos, &vecA, &vecB, 100.0f * cosVal * (1.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)), (25.0f * sinVal * (1.0f + 0.5f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)))), (20.0f + 10.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f))));
        }
        HuPrcVSleep();
    }
    MBAudFXPlay(0x458);
    MBPlayerMotionSpeedSet(playerNo, 1.0f);
    while (!MBPlayerMotionEndCheck(playerNo)) {
        Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(playerNo)), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0), hookMtx);
        PSMTXMultVec(hookMtx, &hookLocal, &hookWorld);
        for (i = 0; i < 5; i++) {
            pos.x = hookWorld.x + 0.5f * (100.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
            pos.y = hookWorld.y + 0.5f * (100.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
            pos.z = hookWorld.z + 0.5f * (100.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
            vel.x = vel.y = vel.z = 0.0f;
            MBCapsuleEffColorSet(&color, MBRandMod(0x8000));
            MBCapsuleGlowEffAdd(BikkuriGlowObj, pos, vel, (u32)(60.0f * (0.5f + 0.5f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)))),
                (100.0f * (0.2f + 0.05f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)))), (5.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f))), 0.16333334f, color);
        }
        HuPrcVSleep();
    }
    omVibrate(playerNo, 20, 4, 4);
    MBPlayerPosGet(playerNo, &effPos);
    effPos.y += 100.0f;
    BikkuriGlowCreate(&effPos, 1.5f, 0x7F);
    MBPlayerGhostSet(playerNo, TRUE);
    if (MBPlayerOtherGet(playerNo) >= 0) {
        MBPlayerPosGet(MBPlayerOtherGet(playerNo), &effPos);
        effPos.y += 100.0f;
        BikkuriGlowCreate(&effPos, 1.5f, 0x7F);
        MBPlayerGhostSet(MBPlayerOtherGet(playerNo), TRUE);
    }
    BikkuriOnF = TRUE;
    if (doubleF) {
        GwPlayer[playerNo].walkNum = GwPlayer[playerNo].walkNum * 2;
    }
    if (modelArg <= 0) {
        MBModelHookObjReset(MBPlayerModelGet(playerNo), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0));
        MBModelKill(modelId);
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(10);
    MBPlayerMotionKill(playerNo, motId[0]);
    MBCapsuleShootEffKill(shootEff);
    MBPlayerFlagReset(GwPlayer[playerNo].masuId);
    HuDataDirClose(0x100000);
}

static void BikkuriGlowCreate(HuVecF *pos, float scale, int num)
{
    HuVecF effPos;
    HuVecF vel;
    GXColor color;
    float ang1;
    float ang2;
    float speed;
    int i;

    for (i = 0; i < num; i++) {
        effPos.x = pos->x + scale * (50.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        effPos.y = pos->y + scale * (50.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        effPos.z = pos->z + scale * (50.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        ang1 = 180.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        ang2 = 45.0f + 135.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        speed = 5.0f * (0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        vel.x = speed * (MBSinDeg(ang2) * MBSinDeg(ang1));
        vel.y = speed * MBCosDeg(ang1);
        vel.z = speed * (MBCosDeg(ang2) * MBSinDeg(ang1));
        MBCapsuleEffColorSet(&color, MBRandMod(0x8000));
        MBCapsuleGlowEffAdd(BikkuriGlowObj, effPos, vel, (u32)(60.0f * (0.5f + 0.2f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)))),
            (scale * (100.0f * (0.3f + 0.1f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f))))), (5.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f))), 0.16333334f, color);
    }
}

void MBBikkuriMain(int playerNo, int masuId)
{
    HuVecF pos;
    int hitF = TRUE;

    if (BikkuriMasuHook != NULL && BikkuriMasuHook(masuId)) {
        hitF = FALSE;
    }
    if (MBMasuMoveFlagGet(masuId) & 0x100) {
        hitF = FALSE;
    }
    if (MBMasuTypeGet(masuId) == 7 || MBMasuTypeGet(masuId) == 8 || MBMasuTypeGet(masuId) == 9) {
        hitF = FALSE;
    }
    if ((BikkuriOnF == 1 && !hitF) || (BikkuriOnF == 0 && hitF == 1)) {
        MBPlayerPosGet(playerNo, &pos);
        pos.y += 100.0f;
        if (hitF) {
            MBPlayerGhostSet(playerNo, TRUE);
            BikkuriOnF = TRUE;
        } else {
            MBPlayerGhostSet(playerNo, FALSE);
            BikkuriOnF = FALSE;
        }
        if ((s16)MBPlayerOtherGet(playerNo) >= 0) {
            MBPlayerPosGet(MBPlayerOtherGet(playerNo), &pos);
            pos.y += 100.0f;
            if (hitF) {
                MBPlayerGhostSet(MBPlayerOtherGet(playerNo), TRUE);
            } else {
                MBPlayerGhostSet(MBPlayerOtherGet(playerNo), FALSE);
            }
        }
    }
}

void MBBikkuriEnd(int playerNo)
{
    if (BikkuriOnF) {
        MBPlayerGhostSet(playerNo, FALSE);
        BikkuriOnF = FALSE;
        if ((s16)MBPlayerOtherGet(playerNo) >= 0) {
            MBPlayerGhostSet(MBPlayerOtherGet(playerNo), FALSE);
        }
        HuPrcSleep(72);
    }
    if (BikkuriGlowObj != NULL) {
        MBCapsuleGlowEffKill(BikkuriGlowObj);
        BikkuriGlowObj = NULL;
    }
}

int MBBikkuriMasuNextGet(void)
{
    return -1;
}

void MBBikkuriMasuHookSet(BOOL (*hook)(int))
{
    BikkuriMasuHook = hook;
}

void MBCapsuleTriKinoko(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    OMOBJ *obj[3];
    int i;

    MBCapsuleReadyWait(work);
    work->glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffBlendModeSet(work->glowObj, 1);
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) < 3) {
        HuPrcVSleep();
    }
    for (i = 0; i < 3; i++) {
        obj[i] = TriKinokoObjCreate(work, i);
        HuPrcSleep(6);
    }
    HuPrcSleep(60);
    MBAudFXPlay(0x441);
    for (i = 0; i < 3; i++) {
        TriKinokoModeInc(obj[i]);
        HuPrcSleep(12);
    }
    HuPrcSleep(90);
    MBPlayerStatusEffSet(work->playerNo, 12);
    omVibrate(work->playerNo, 20, 4, 4);
    while (MBCapsuleGlowEffDispGet(work->glowObj) > 0) {
        HuPrcVSleep();
    }
    HuPrcEnd();
}

void MBCapsuleTriKinokoDestroy(void)
{
}

static OMOBJ *TriKinokoObjCreate(CAPWORK *capWork, int idx)
{
    static HuVecF basePos[3] = {
        { -50.0f, 0.0f, -50.0f },
        { 50.0f, 25.0f, -50.0f },
        { 0.0f, 50.0f, 50.0f },
    };
    OMOBJ *obj;
    TRIKINOKOOBJ *work;
    void *mem;
    HuVecF playerPos;
    HuVecF pos;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, TriKinokoObjUpdate);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(TRIKINOKOOBJ), 0x10000000);
    obj->data = mem;
    work = mem;
    memset(work, 0, sizeof(TRIKINOKOOBJ));
    MBPlayerPosGet(capWork->playerNo, &playerPos);
    playerPos.y += 250.0f;
    PSVECAdd(&playerPos, &basePos[idx], &pos);
    work->modelId = MBCapsuleModelCreate(&capWork->objWork, 0xF004A, NULL, 0, 0, 0);
    MBModelPosSetV(work->modelId, &pos);
    MBModelScaleSet(work->modelId, 0.001f, 0.001f, 0.001f);
    work->idx = idx;
    work->playerNo = capWork->playerNo;
    work->mode = 0;
    work->time = 0;
    work->base = pos;
    work->target = work->base;
    work->start = work->target;
    work->pos = work->start;
    work->capWork = capWork;
    return obj;
}

static void TriKinokoObjUpdate(OMOBJ *obj)
{
    TRIKINOKOOBJ *work = obj->data;
    GXColor color;
    float t;
    float scale = 1.0f;
    float rnd;
    float ang;
    float sinVal;
    int effIdx;

    if (MBKillCheck() || obj->work[0] != 0) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (work->mode) {
        case 0:
            t = (float)++work->time / 30.0f;
            scale = t + sin(M_PI * (180.0f * t) / 180.0);
            MBModelScaleSet(work->modelId, scale, scale, scale);
            if (t >= 1.0f) {
                work->mode++;
                work->time = 0;
            }
            break;
        case 1:
            t = (float)++work->time / 60.0f;
            work->pos = work->base;
            work->pos.y += 0.1f * (100.0 * sin(M_PI * (360.0f * t) / 180.0));
            MBModelPosSetV(work->modelId, &work->pos);
            break;
        case 2:
            work->start = work->pos;
            MBPlayerPosGet(work->playerNo, &work->target);
            work->mode++;
            work->time = 0;
            /* fallthrough */
        case 3:
            t = 1.0f - (float)++work->time / 90.0f;
            scale = t;
            sinVal = sin(M_PI * (180.0f * (t * t)) / 180.0);
            if (work->idx == 0) {
                ang = 2.0f * (360.0f * t);
            } else {
                ang = 2.0f * (360.0f * -t);
            }
            MBPlayerPosGet(work->playerNo, &work->target);
            MBCapsuleVecChase(t, &work->target, &work->start, &work->pos);
            work->pos.x += 1.5 * (100.0 * (sinVal * cos(M_PI * ang / 180.0)));
            work->pos.z += 1.5 * (100.0 * (sinVal * sin(M_PI * ang / 180.0)));
            MBModelPosSetV(work->modelId, &work->pos);
            MBModelScaleSet(work->modelId, scale, scale, scale);
            if (t <= 0.0f) {
                MBModelDispSet(work->modelId, FALSE);
                obj->work[0] = 1;
                work->mode++;
                work->time = 0;
            }
            break;
    }
    if (scale >= 0.1f) {
        rnd = MBRandMod(0x10000000) * (1.0f / 268435456.0f);
        color.r = 192.0f + 63.0f * rnd;
        color.g = 192.0f + 63.0f * rnd;
        color.b = 192.0f + 63.0f * rnd;
        color.a = 192.0f + 63.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        effIdx = MBCapsuleKinokoGlowEffAdd(work->capWork->glowObj, work->pos,
            60.0f * (0.6f + 3.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f))),
            100.0f * scale * (0.15f + 0.05f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f))),
            150.0f * scale, 150.0f * scale, 50.0f * scale, 2, &color);
        if (effIdx >= 0) {
            MBCapsuleKinokoGlowEffTimeSet(work->capWork->glowObj, effIdx, 1, 80.0f + 20.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        }
    }
}

static void TriKinokoModeInc(OMOBJ *obj)
{
    TRIKINOKOOBJ *work = obj->data;

    if (work->mode == 1) {
        work->mode++;
    }
}

void MBSaiRepeat(int playerNo)
{
    if (MBPlayerMoveFlagCheck2(playerNo)) {
        return;
    }
    switch (GwPlayer[playerNo].charNo) {
        case 0:
        case 1:
            if (MBPlayerStatusEffGet(playerNo) == 8) {
                MBSpFireEnd(playerNo);
            }
            break;
        case 2:
        case 5:
            if (MBPlayerStatusEffGet(playerNo) == 9) {
                MBFlowerMain(playerNo);
            }
            break;
        case 3:
        case 10:
            if (MBPlayerStatusEffGet(playerNo) == 10) {
                MBTamagoMain(playerNo);
            }
            break;
    }
    (void)(MBPlayerStatusEffGet(playerNo) == 11); /* bikkuri check result is unused */
}

void MBCapsuleSpecialInit(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        TamagoTeamMotId[i] = -1;
    }
    TamagoTongueMdlId = -1;
    for (i = 0; i < 8; i++) {
        SpFireCoinNum[i] = 0;
    }
    SpFireRingObj = NULL;
    SpFireOnF = FALSE;
    FlowerObj = NULL;
    FlowerOnF = FALSE;
    TamagoObj = NULL;
    TamagoTeamF = FALSE;
    TamagoMasuEffObj = NULL;
    BikkuriGlowObj = NULL;
    BikkuriOnF = FALSE;
    BikkuriMasuHook = NULL;
}
