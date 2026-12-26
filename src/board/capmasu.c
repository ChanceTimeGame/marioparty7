/* Capsule events that run as board-unit processes: Hammer Bro, Piranha Plant, Spear Guy (Yariho),
 * Kamek, Koopa Kid (Kokameck), Throwman and Boo (Teresa). Each MBCapsule* function is the body of a capsule
 * process whose `property` is the shared capsule work. */
#include "dolphin.h"
#include "dolphin/math.h"
#include "game/board/window.h"
#include "string.h"

#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"
#include "humath.h"


typedef struct CapsuleWork_s {
    /* 0x0000 */ int playerNo; /* player using the capsule */
    /* 0x0004 */ int targetNo; /* player the capsule is aimed at */
    /* 0x0008 */ u8 unk8[0x20 - 0x8];
    /* 0x0020 */ u8 objWork[0x1F10 - 0x20]; /* tracked models, passed to MBCapsuleModelCreate */
    /* 0x1F10 */ OMOBJ *explodeObj;
    /* 0x1F14 */ OMOBJ *unk1F14;
    /* 0x1F18 */ OMOBJ *snowObj;
    /* 0x1F1C */ OMOBJ *glowObj;
    /* 0x1F20 */ OMOBJ *ringObj;
    /* 0x1F24 */ OMOBJ *shootObj;
    /* 0x1F28 */ OMOBJ *coinObj;
    /* 0x1F2C */ u8 unk1F2C[0x1F34 - 0x1F2C];
    /* 0x1F34 */ OMOBJ *loseObj;
} CAPSULEWORK;

/* Board engine functions used here; no shared board headers exist yet. */
extern OMOBJMAN *MBObjMan;
s16 MBModelCreate(int dataNum, const int *motTbl, int animOffF);
void MBModelKill(s16 modelId);
void MBModelPosSetV(s16 modelId, Vec *pos);
void MBModelRotSetV(s16 modelId, Vec *rot);
void MBModelMtxSet(s16 modelId, Mtx mtx);
void MBModelDispSet(s16 modelId, BOOL dispF);
s16 MBModelIDGet(s16 modelId);
int MBAudFXPlay(int seId);
void MBAudFXStop(int soundId);
u32 MBRandMod(u32 max);
BOOL MBKillCheck(void);
void MBCapsuleBezierGetV(float t, Vec *a, Vec *b, Vec *c, Vec *out);
void MBCapsuleCoinGlowEffAdd(OMOBJ *obj, Vec *pos, Vec *rot);
void MBCapsuleRingHitEffAdd(OMOBJ *obj, Vec pos, Vec rot, Vec scale);
int MBCapsuleMdlCreate(int capsuleNo, int unk);
void MBMasuPosGet(s16 masuId, Vec *pos);
void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
void MBPlayerPosSetV(int playerNo, Vec *pos);
void MBPlayerRotSet(int playerNo, float x, float y, float z);
void MBCapsuleVecChase(float t, Vec *a, Vec *b, Vec *out);
#include "game/data.h"
int MBCoinAddProcExec(int a, int playerNo, int coin, int b, int c, int d, int e, int f);
void MBPlayerPosGet(int playerNo, Vec *pos);
void MBModelLayerSet(s16 modelId, int layer);
void MBModelScaleSet(s16 modelId, float x, float y, float z);
void MBModelPosGet(s16 modelId, Vec *pos);
void MBModelRotGet(s16 modelId, Vec *rot);
BOOL MBModelDispGet(s16 modelId);
void MBModelMtxGet(s16 modelId, Mtx mtx);
void MBCapsuleMtxChase(float t, Mtx a, Mtx b, Mtx out);
void MBModelPosSet(s16 modelId, float x, float y, float z);
void MBModelRotSet(s16 modelId, float x, float y, float z);
void MBCapsuleEffColorSet(GXColor *color, u32 seed);
float MBMotionTimeGet(s16 modelId);
int MBMotionShiftIDGet(s16 modelId);
void MBCapsuleMdlKill(int modelId);
int MBCapsuleGlowEffAdd(OMOBJ *obj, Vec pos, Vec vel, u32 time, float size, float f2, float f3, GXColor color);
int MBCapsuleKinokoGlowEffTimeSet(OMOBJ *obj, int no, int type, int time);
OMOBJ *MBCapsuleCoinEffCreate(void);
void MBMotionSet(s16 modelId, int motNo, u32 attr);
void MBMotionTimeSet(s16 modelId, float time);
void MBMotionSpeedSet(s16 modelId, float speed);
void MBMotionShiftSet(s16 modelId, int motNo, float start, float end, u32 attr);
BOOL MBMotionEndCheck(s16 modelId);
void MBCapsuleModelPosSet(void *objWork, int modelId, int masuId, Vec *offset);
void MBModelMasuHookAttrSet(s16 modelId, u32 attr);
void MBCameraMasuViewSet(s16 masuId, int a, Vec *offset, float zoom, float rotX, int speed);
void MBPlayerDispSet(int playerNo, BOOL dispF);
void MBPlayerPosSet(int playerNo, float x, float y, float z);
int MBPlayerCoinGet(int playerNo);
void MBWipeDissolveFadeOutTime(int time);
void MBWipeDissolveFadeIn(void);
void MBCapsulePlayerIdleSet(void);
void MBCameraPlayerViewNextSnapSet(int playerNo, int a);
void MBCameraMotionWait(void);
s16 MBPlayerOtherGet(int playerNo);
void MBCapsulePlayerPosSet(void *objWork, int playerNo, int masuId, Vec *offset);
int MBCoinAddExec(int a, int grp, int coin, int b, int c, int d, int e, int f, int g, int h);
void MBCapsulePlayerWinPlay(int playerNo, int a, int b);
void MBCapsulePlayerLosePlay(int playerNo, int a, int b);
u32 MBPlayerNameMesGet(int playerNo);
u32 MBPlayerTagNameMesGet(int grp);
void MBTopWinInsertMesSet(u32 mess, int no);
void MBTopWinPlayerDisable(int playerNo);
extern int MBPlayerNum;
OMOBJ *MBCapsuleExplodeEffCreate(void);
OMOBJ *MBCapsuleSnowEffCreate(void);
OMOBJ *MBCapsuleLoseEffCreate(void);
void MBCapsuleReadyWait(CAPSULEWORK *work);
int MBCapsuleSnowEffAdd(OMOBJ *obj, Vec *pos, int time);
void MBCapsuleLoseEffAdd(OMOBJ *obj, int playerNo, int num, float f1);
int MBCapsuleLoseEffNumGet(OMOBJ *obj);
void MBCapsuleDustHeavyAdd(OMOBJ *obj, Vec pos);
void MBCapsulePlayerShockSet(int playerNo);
BOOL MBCapsulePlayerMotShiftCheck(int playerNo);
void MBCapsulePlayerMotShiftWait(int playerNo, int a, u32 attr, int b);
int MBCapsuleModelCreate(void *objWork, int dataNum, const int *motTbl, int b, int c, int d);
void MBModelAlphaSet(s16 modelId, int alpha);
void MBPlayerMotionSpeedSet(int playerNo, float speed);
void MBPlayerMotionTimeSet(int playerNo, float time);
int MBPlayerCapsuleNumGet(int playerNo);
int MBPlayerCapsuleMaxGet(void);
void MBPlayerCapsuleRemove(int playerNo, int idx);
void MBTopWinWait(void);
void MBPlayerCommonMotionCreate(int playerNo, int motNo);
void MBPlayerCommonMotionKill(int playerNo, int motNo);
s16 MBPlayerModelGet(int playerNo);
BOOL MBPlayerMotionEndCheck(int playerNo);
int MBCapsuleExplodeEffAdd(OMOBJ *obj, Vec pos, Vec vel, float size, float f2, float f3, GXColor color);

static inline int MBPlayerGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

/* Random float in [0, 1). */
#define CAP_RANDF() ((float)MBRandMod(0x10000000) * 3.7252903e-9f)

typedef struct ThrowHammer_s {
    /* 0x00 */ s32 modelId;
    /* 0x04 */ s32 time;
    /* 0x08 */ s32 timeMax;
    /* 0x0C */ s32 state; /* 0: fly along the bezier, 1: bounce away, 2: kill */
    /* 0x10 */ s32 soundId;
    /* 0x14 */ Vec bezier[3]; /* bezier control points */
    /* 0x38 */ Vec rotVel;
    /* 0x44 */ Vec pos;
    /* 0x50 */ Vec rot;
    /* 0x5C */ Vec vel;
    /* 0x68 */ CAPSULEWORK *work;
} THROWHAMMER;

static void ThrowHammerUpdate(OMOBJ *obj);

/* Kamek's bag object: advances the animation mode, capped at 4. */
typedef struct KameckBukuro_s {
    /* 0x00 */ s32 modelId; /* Kamek model carrying the itemhook_T hook */
    /* 0x04 */ s32 mode; /* 0: idle, 1: init, 2: fade in, 3: trail, 4: fade out */
    /* 0x08 */ s32 posIdx; /* ring buffer head of the hook positions */
    /* 0x0C */ s32 time;
    /* 0x10 */ s32 effOn; /* start emitting the bag effect */
    /* 0x14 */ s32 effDone;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ float tpLvl[16]; /* per-layer transparency */
    /* 0x5C */ Vec pos[16]; /* recent hook positions, one per layer */
    /* 0x11C */ CAPSULEWORK *work;
} KAMECKBUKURO;
/* Capsule thrown by Koopa Kid. */
typedef struct KokameckCapsule_s {
    /* 0x00 */ s32 playerNo;
    /* 0x04 */ s32 capsuleNo;
    /* 0x08 */ s32 modelId;
    /* 0x0C */ s32 time;
    /* 0x10 */ s32 mode;
    /* 0x14 */ Vec pos;
} KOKAMECKCAPSULE;
static void KokameckCapsuleUpdate(OMOBJ *obj);
/* Boo effect model state. */
typedef struct TeresaModelWork_s {
    /* 0x00 */ void *buf;
    /* 0x04 */ u32 bufSize;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ float tpLvl; /* transparency level, 0 to 255 */
    /* 0x10 */ s32 fbCopyF; /* frame buffer copy requested */
    /* 0x14 */ OMOBJ *fbObj;
    /* 0x18 */ s32 width;
    /* 0x1C */ s32 height;
    /* 0x20 */ s32 copyW;
    /* 0x24 */ s32 copyH;
} TERESAMODELWORK;
static TERESAMODELWORK *TeresaModelWork;
static void (*TeresaEndHook)(int playerNo);
/* Hammer Bro stealing coins: the player hops along a path while coins are taken. */
typedef struct HammerBroCoin_s {
    /* 0x00 */ s32 playerNo;
    /* 0x04 */ s32 hopNum; /* hops to do; the last returns to the player's space */
    /* 0x08 */ s32 delay; /* frames before the first hop */
    /* 0x0C */ s32 hopNo;
    /* 0x10 */ s32 time; /* frame within the current hop */
    /* 0x14 */ s32 timeMax; /* frames of the current hop */
    /* 0x18 */ float hopHeight;
    /* 0x1C */ s32 *timeTbl; /* per-hop frame counts */
    /* 0x20 */ s32 *coinTbl; /* per-hop coins taken */
    /* 0x24 */ Vec *posTbl; /* per-hop destination */
    /* 0x28 */ Vec startPos;
    /* 0x34 */ Vec endPos;
    /* 0x40 */ Vec pos;
    /* 0x4C */ Vec homePos; /* x and z of the final hop's destination */
} HAMMERBROCOIN;
static void HammerBroCoinUpdate(OMOBJ *obj);
static void KameckBukuroUpdate(OMOBJ *obj);
static void TeresaMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
static void TeresaModelFbCopySet(OMOBJ *obj);
/* Glow particle shown over the highest vertex of a Spear Guy model. */
typedef struct YarihoGlowParticle_s {
    /* 0x00 */ s16 time;
    /* 0x02 */ s16 flashTime;
    /* 0x04 */ u8 unk4[0x2C - 0x4];
    /* 0x2C */ float scale;
    /* 0x30 */ u8 unk30[0x38 - 0x30];
    /* 0x38 */ float rot;
    /* 0x3C */ Vec pos;
    /* 0x48 */ u8 color[4];
    /* 0x4C */ u8 unk4C[0x50 - 0x4C];
    /* 0x50 */ s16 frame;
    /* 0x52 */ u8 unk52[0x5C - 0x52];
    /* 0x5C */ u8 active;
} YARIHOGLOWPARTICLE;
typedef struct YarihoGlowEffect_s {
    /* 0x00 */ s16 modelId; /* Spear Guy model the glow follows */
    /* 0x02 */ u8 unk2[0x20 - 0x2];
    /* 0x20 */ u8 active;
    /* 0x21 */ u8 unk21[0x6C - 0x21];
    /* 0x6C */ YARIHOGLOWPARTICLE *particle;
} YARIHOGLOWEFFECT;
extern s16 MBEffectCreate(ANIMDATA *anim, s16 maxCnt);
extern void MBEffectKill(s16 effId);
extern int MBBoardDataNumGet(int dataNum);
extern void PSMTXMultVec(const Mtx m, const Vec *src, Vec *dst);
static void YarihoGlowObjUpdate(OMOBJ *obj);
#define KAMECK_HOOKMTX(bukuro) Hu3DModelObjMtxGet(MBModelIDGet((s16)(bukuro)->modelId), kameckHookName, hookMtx)
/* One flying hammer of the Hammer Bro volley. */
typedef struct HammerObjPart_s {
    /* 0x00 */ s32 modelId;
    /* 0x04 */ s32 state; /* 0: first throw, 1: follow-up throws */
    /* 0x08 */ s32 time; /* starts at minus the launch delay */
    /* 0x0C */ s32 timeMax;
    /* 0x10 */ float height; /* arc height */
    /* 0x14 */ float rotSpeed;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec startPos;
    /* 0x30 */ Vec endPos;
    /* 0x3C */ Vec rot;
} HAMMEROBJPART;
typedef struct HammerObj_s {
    /* 0x00 */ s32 modelId; /* Hammer Bro model */
    /* 0x04 */ s32 *idTbl; /* [0]: part claiming the left hook, [1]: right hook, -1 if free */
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ Vec leftPos; /* itemhook_L position */
    /* 0x1C */ Vec rightPos; /* itemhook_R position */
    /* 0x28 */ HAMMEROBJPART part[4];
} HAMMEROBJ;
static void HammerObjUpdate(OMOBJ *obj);
OMOBJ *MBCapsuleGlowEffCreate(void);
void *MBCapsuleMalloc(void *objWork, int size);
s16 MBCapsuleImageTypeGet(s16 masuId);
s16 MBCapsuleMasuPlayerGet(s16 masuId);
int MBMasuNumGet(void);
int MBMasuCapsuleGet(s16 masuId);
int MBCapsuleValueMasuIdGet(s16 capsuleNo);
BOOL MBPlayerGrpCheckSame(int playerNo, int otherNo);
void MBCapsuleLaunchCreate(Vec *src, Vec *mid, Vec *dst, int playerNo, int masuId, s16 capsuleMasuId, int soundF,
    float speed);
void MBPlayerWinLoseVoicePlay(int playerNo, int motNo, int voiceNo);
void MBCapsulePlayerMotionSet(int playerNo, int a, int motNo, int b, int c, u32 attr, int d, int e);
void MBCapsuleModelMotionSet(int modelId, int a, int motNo, int b, int c, u32 attr, int d, int e);
float MBMotionMaxTimeGet(s16 modelId);
void MBCapsuleDustExplodeAdd(OMOBJ *obj, Vec pos);
OMOBJ *MBCapsuleShootEffCreate2(void);
void MBCapsuleShootEffTransformSet(OMOBJ *obj, Vec *pos, Vec *rot, Vec *scale);
int MBCapsuleShootEffAdd(OMOBJ *obj, Vec *pos, Vec *rot, Vec *rotVel, float size, float f2, int time);
void MBCapsuleThrowEffCreate(Vec *src, Vec *dst, float height);
BOOL MBCapsuleThrowEffCheck(Vec *pos, int *state);
void MBCapsuleLandCreate2(int playerNo, int masuId, int capsuleNo, int a, int b, Vec *pos);
s16 MBCapsuleUseModeGet(s16 capsuleNo);
int MBCapsuleUseMesGet(int capsuleNo);
s8 MBPlayerCapsuleGet(int playerNo, int idx);
int MBCapsulePlace(int playerNo, int masuId);
void MBCapsulePlayerMotShiftSet(int modelId, int motNo, int a, int b);
void MBModelAttrSet(s16 modelId, u32 attr);
float MBSinDeg(float deg);
float MBCosDeg(float deg);
void MBCameraViewWarp(int playerNo, int viewNo);
void MBWipeDissolveFadeOut(void);
typedef struct KokameckPick_s {
    /* 0x0 */ int capsuleNo;
    /* 0x4 */ int idx; /* slot in the player's capsule list */
} KOKAMECKPICK;
OMOBJ *MBCapsuleGlowEffCreate2(void);
void MBCapsuleGlowEffAnimSet(OMOBJ *obj, int animNo);
OMOBJ *MBCapsuleRingHitEffCreate(void);
s16 MBCoinDispPlayerCreate(int type, int playerNo, int coinNum, int sign, BOOL playSe);
void MBModelHookSet(s16 modelId, char *objName, s16 hookModelId);
int MBPlayerMotionCreate(int playerNo, int motNo);
int MBPlayerMotionKill(int playerNo, int motId);
float MBPlayerMotionTimeGet(int playerNo);
float MBPlayerMotionMaxTimeGet(int playerNo);
void MBPlayerRotateStart(int playerNo, int rot, int time);
BOOL MBPlayerRotateCheck(int playerNo);
void MBModelMasuHookSet(s16 modelId, s16 masuId);
void MBCapsuleDustCloudAdd(OMOBJ *obj, Vec pos);
int MBCapsulePlayerCoinSubGet(int playerNo, int coin);
int MBSaiExec(int playerNo, void *saiData, const s8 *valueTbl, int value, int unk);
void MBSaiNumKill(int playerNo);
typedef struct SaiData_s {
    /* 0x00 */ u32 type;
    /* 0x04 */ u32 flags;
    /* 0x08 */ const s8 *resultTbl;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
} SAIDATA;
int MBPlayerStarGet(int playerNo);
void MBStarGetExec(int playerNo);
void MBStarGetTeamExec(int grp);
static OMOBJ *ThrowHammerCreate(CAPSULEWORK *work, Vec *p0, Vec *p1, Vec *p2, Vec *rotVel, int timeMax);
static OMOBJ *HammerObjCreate(int modelId, s32 *idTbl);
static void HammerBroCoinCreate(int playerNo, int hopNum, int delay, Vec *posTbl, s32 *timeTbl, s32 *coinTbl,
    Vec *homePos);
static void CapsulePakkunEff1Add(CAPSULEWORK *work, Vec *pos);
static void CapsulePakkunEff2Add(CAPSULEWORK *work, Vec *pos);
static OMOBJ *YarihoGlowObjCreate(int modelId);
static void KameckTrailAdd(OMOBJ *glowObj, int modelId);
static OMOBJ *KameckBukuroCreate(CAPSULEWORK *work, int modelId);
static void KameckBukuroModeInc(OMOBJ *obj);
static void KameckBukuroEffOn(OMOBJ *obj);
static void KameckBukuroKill(OMOBJ *obj);
static OMOBJ *KokameckCapsuleCreate(int playerNo, int capsuleNo);
static void KokameckCapsuleModeSet(OMOBJ *obj, int mode);
static void TeresaModelCreate(int modelId);
static void TeresaModelKill(int modelId);
static void TeresaModelTPLvlSet(float tpLvl);


/* Hammer Bro capsule: Hammer Bro drops in, throws two hammers at the target's side, and coins fly
 * from the target to the capsule owner's group. */
void MBCapsuleHammerBro(void)
{
    static s32 commonMotTbl[] = { 20, 11, -1 };
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    OMOBJ *hammerObj;
    int tgtMasuId;
    Mtx mtx;
    Vec tgtPos[3];
    Vec savePos[2];
    int motTbl[8];
    s32 timeTbl[5];
    s32 coinTbl[5];
    char buf[0x20];
    Vec playerPos2;
    Vec vel;
    Vec pos;
    Vec masuPos;
    Vec setPos;
    Vec handPos;
    Vec mid;
    Vec dst;
    Vec playerPos;
    float t;
    int playerNo;
    int targetNo;
    int masuId;
    int coinNum;
    int modelId;
    int model2;
    int coinModel;
    int otherNo;
    int grp;
    int i;
    int hookId[2];
    s32 idTbl[2];

    MBCapsuleReadyWait(work);
    work->glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffAnimSet(work->glowObj, 0xF003A);
    work->ringObj = MBCapsuleRingHitEffCreate();
    work->coinObj = MBCapsuleCoinEffCreate();
    playerNo = work->playerNo;
    masuId = GwPlayer[playerNo].masuId;
    MBMasuPosGet((s16)masuId, &masuPos);
    MBPlayerPosGet(playerNo, &playerPos);
    targetNo = work->targetNo;
    tgtMasuId = GwPlayer[targetNo].masuId;
    for (i = 0; commonMotTbl[i] >= 0; i++) {
        MBPlayerCommonMotionCreate(playerNo, commonMotTbl[i]);
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 20, 0.0f, 8.0f, 0x40000001);
    coinNum = 10;
    if (coinNum > MBPlayerCoinGet(playerNo)) {
        coinNum = MBPlayerCoinGet(playerNo);
    }
    motTbl[0] = 0x120005;
    motTbl[1] = 0x120006;
    motTbl[2] = 0x120007;
    motTbl[3] = 0x120008;
    motTbl[4] = 0x120009;
    motTbl[5] = -1;
    modelId = MBCapsuleModelCreate(work->objWork, 0x120004, motTbl, 0, 2, 0);
    MBMotionSet((s16)modelId, 5, 0x40000001);
    idTbl[0] = -1;
    idTbl[1] = -1;
    hammerObj = HammerObjCreate(modelId, idTbl);
    MBModelDispSet((s16)modelId, FALSE);
    model2 = MBCapsuleModelCreate(work->objWork, 0x120018, 0, 1, 2, 0);
    MBModelAttrSet((s16)model2, 0x40000001);
    MBModelDispSet((s16)modelId, TRUE);
    for (i = 1; (u32)i <= 60; i++) {
        t = (float)i / 60.0f;
        setPos.x = masuPos.x;
        setPos.y = 200.0f + masuPos.y + 500.0 * cos((M_PI * (90.0f * t)) / 180.0);
        setPos.z = -150.0f + masuPos.z;
        MBModelPosSetV((s16)modelId, &setPos);
        MBModelPosSetV((s16)model2, &setPos);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x33F);
    MBWinCreate(1, 0x1A0000, 0x1A);
    MBTopWinWait();
    hammerObj->work[1]++;
    while (idTbl[0] == -1 || idTbl[1] == -1) {
        HuPrcVSleep();
    }
    HuPrcSleep(19);
    MBCapsuleModelMotionSet(modelId, 0, 2, 4, 0, 0, 1, 1);
    MBMasuPosGet((s16)masuId, &masuPos);
    tgtPos[0] = masuPos;
    tgtPos[0].x += 400.0f * (-0.5f + CAP_RANDF());
    tgtPos[0].y += 250.0f * (0.7f + 0.3f * CAP_RANDF());
    tgtPos[1] = masuPos;
    tgtPos[1].x += 400.0f * (-0.5f + CAP_RANDF());
    tgtPos[1].y += 350.0f * (1.2f + 0.4f * CAP_RANDF());
    tgtPos[2] = masuPos;
    tgtPos[2].x += 400.0f * (-0.5f + CAP_RANDF());
    tgtPos[2].y += 200.0f * (1.5f + 0.5f * CAP_RANDF());
    while (MBMotionShiftIDGet((s16)modelId) != -1 || MBMotionTimeGet((s16)modelId) < 33.0f) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x33F);
    MBModelDispSet((s16)idTbl[0], FALSE);
    Hu3DModelObjMtxGet(MBModelIDGet((s16)modelId), "itemhook_R", mtx);
    MBPlayerPosGet(playerNo, &playerPos2);
    handPos.x = mtx[0][3];
    handPos.y = mtx[1][3];
    handPos.z = mtx[2][3];
    dst = playerPos2;
    dst.y += 100.0f;
    PSVECSubtract(&handPos, &dst, &mid);
    PSVECScale(&mid, &mid, 0.5f);
    PSVECAdd(&mid, &dst, &mid);
    mid.x -= 300.0f;
    mid.y += 500.0f * (0.7f + 0.3f * CAP_RANDF());
    vel.x = vel.y = 0.0f;
    vel.z = 30.0f;
    ThrowHammerCreate(work, &handPos, &mid, &dst, &vel, 30);
    while (MBMotionShiftIDGet((s16)modelId) != -1 || MBMotionTimeGet((s16)modelId) < 43.0f) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x33F);
    MBModelDispSet((s16)idTbl[1], FALSE);
    Hu3DModelObjMtxGet(MBModelIDGet((s16)modelId), "itemhook_L", mtx);
    handPos.x = mtx[0][3];
    handPos.y = mtx[1][3];
    handPos.z = mtx[2][3];
    dst = tgtPos[0];
    dst.y += 100.0f;
    PSVECSubtract(&handPos, &dst, &mid);
    PSVECScale(&mid, &mid, 0.5f);
    PSVECAdd(&mid, &dst, &mid);
    mid.x += 300.0f;
    mid.y += 500.0f * (0.7f + 0.3f * CAP_RANDF());
    vel.x = vel.y = 0.0f;
    vel.z = -30.0f;
    ThrowHammerCreate(work, &handPos, &mid, &dst, &vel, 40);
    HuPrcSleep(15);
    hammerObj->work[3]++;
    timeTbl[0] = 20;
    timeTbl[1] = 30;
    timeTbl[2] = 30;
    timeTbl[3] = 30;
    coinTbl[0] = -5;
    coinTbl[1] = -5;
    coinTbl[2] = -5;
    coinTbl[3] = -5;
    HammerBroCoinCreate(playerNo, 2, 5, tgtPos, timeTbl, coinTbl, &playerPos);
    coinModel = MBCapsuleModelCreate(work->objWork, 0x12000B, 0, 1, 0, 0);
    MBModelPosGet((s16)modelId, &mid);
    mid.x -= 45.0f;
    mid.y += 120.00001f;
    handPos = mid;
    handPos.y += 500.0f;
    for (i = 1; i <= 30; i++) {
        t = (float)i / 30.0f;
        MBCapsuleVecChase(cos((M_PI * (90.0f * t)) / 180.0), &mid, &handPos, &pos);
        MBModelPosSetV((s16)coinModel, &pos);
        MBModelRotSet((s16)coinModel, 720.0f * t, 0.0f, 0.0f);
        HuPrcVSleep();
    }
    MBModelDispSet((s16)coinModel, FALSE);
    hookId[0] = MBCapsuleModelCreate(work->objWork, 0x12000A, 0, 1, 0, 0);
    MBModelHookSet((s16)modelId, "itemhook_R", (s16)hookId[0]);
    MBModelPosGet((s16)modelId, &mid);
    mid.x += 45.0f;
    mid.y += 120.00001f;
    handPos = mid;
    handPos.y += 500.0f;
    MBModelDispSet((s16)coinModel, TRUE);
    for (i = 1; i <= 30; i++) {
        t = (float)i / 30.0f;
        MBCapsuleVecChase(cos((M_PI * (90.0f * t)) / 180.0), &mid, &handPos, &pos);
        MBModelPosSetV((s16)coinModel, &pos);
        MBModelRotSet((s16)coinModel, 720.0f * t, 0.0f, 0.0f);
        HuPrcVSleep();
    }
    MBModelDispSet((s16)coinModel, FALSE);
    hookId[1] = MBCapsuleModelCreate(work->objWork, 0x12000A, 0, 1, 0, 0);
    MBModelHookSet((s16)modelId, "itemhook_L", (s16)hookId[1]);
    MBMotionShiftSet((s16)modelId, 3, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(60);
    MBCoinDispPlayerCreate(0, playerNo, -10, 1, 1);
    HuPrcSleep(60);
    if (coinNum != 0) {
        sprintf(buf, "%d", coinNum);
        MBWinCreate(1, 0x1A0001, -1);
        MBTopWinInsertMesSet((u32)buf, 0);
        MBTopWinWait();
        MBWipeDissolveFadeOutTime(1);
        MBModelDispSet((s16)modelId, FALSE);
        MBModelDispSet((s16)model2, FALSE);
        MBCapsulePlayerIdleSet();
        MBCameraPlayerViewNextSnapSet(targetNo, 0);
        MBCameraMotionWait();
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, FALSE);
        }
        otherNo = (s16)MBPlayerOtherGet(targetNo);
        if (otherNo < 0) {
            MBPlayerPosGet(targetNo, &savePos[0]);
            MBPlayerPosFixSnapSet(targetNo, FALSE);
            MBCapsulePlayerPosSet(work->objWork, targetNo, GwPlayer[targetNo].masuId, NULL);
            MBPlayerDispSet(targetNo, TRUE);
        } else {
            MBPlayerPosGet(targetNo, &savePos[0]);
            MBPlayerPosFixSnapSet(targetNo, FALSE);
            pos.y = pos.z = 0.0f;
            pos.x = -65.0f;
            MBCapsulePlayerPosSet(work->objWork, targetNo, GwPlayer[targetNo].masuId, &pos);
            MBPlayerDispSet(targetNo, TRUE);
            MBPlayerPosGet(otherNo, &savePos[1]);
            MBPlayerPosFixSnapSet(otherNo, FALSE);
            pos.y = pos.z = 0.0f;
            pos.x = 65.0f;
            MBCapsulePlayerPosSet(work->objWork, otherNo, GwPlayer[otherNo].masuId, &pos);
            MBPlayerDispSet(otherNo, TRUE);
        }
        MBWipeDissolveFadeIn();
        MBModelDispSet((s16)hookId[0], TRUE);
        MBModelDispSet((s16)hookId[1], TRUE);
        MBMasuPosGet(GwPlayer[targetNo].masuId, &masuPos);
        MBModelDispSet((s16)modelId, TRUE);
        MBModelDispSet((s16)model2, TRUE);
        MBMotionSet((s16)modelId, 1, 0x40000001);
        for (i = 1; (u32)i <= 60; i++) {
            t = (float)i / 60.0f;
            setPos.x = masuPos.x;
            setPos.y = 200.0f + masuPos.y + 500.0 * cos((M_PI * (90.0f * t)) / 180.0);
            setPos.z = -150.0f + masuPos.z;
            MBModelPosSetV((s16)modelId, &setPos);
            MBModelPosSetV((s16)model2, &setPos);
            HuPrcVSleep();
        }
        MBMotionShiftSet((s16)modelId, 3, 0.0f, 8.0f, 0x40000001);
        MBAudFXPlay(0x33F);
        sprintf(buf, "%d", coinNum);
        MBWinCreate(1, 0x1A0002, 0x1A);
        if (!GWTeamFGet()) {
            MBTopWinInsertMesSet(MBPlayerNameMesGet(playerNo), 0);
        } else {
            MBTopWinInsertMesSet(MBPlayerTagNameMesGet(MBPlayerGrpGet(playerNo)), 0);
        }
        MBTopWinInsertMesSet((u32)buf, 1);
        MBTopWinPlayerDisable(targetNo);
        MBTopWinWait();
        MBMotionShiftSet((s16)modelId, 1, 0.0f, 8.0f, 0x40000001);
        grp = MBPlayerGrpGet(targetNo);
        MBCoinAddExec(0, grp, coinNum, 1, 1, 0, 1, 1, 1, 1);
        MBCapsulePlayerWinPlay(targetNo, 1, 1);
        MBMasuPosGet(GwPlayer[targetNo].masuId, &masuPos);
        for (i = 1; (u32)i <= 60; i++) {
            t = (float)i / 60.0f;
            setPos.x = masuPos.x;
            setPos.y = 200.0f + masuPos.y + 500.0 * cos((M_PI * (90.0f * (1.0f - t))) / 180.0);
            setPos.z = -150.0f + masuPos.z;
            MBModelPosSetV((s16)modelId, &setPos);
            MBModelPosSetV((s16)model2, &setPos);
            HuPrcVSleep();
        }
        MBModelDispSet((s16)modelId, FALSE);
        MBModelDispSet((s16)model2, FALSE);
        MBWipeDissolveFadeOut();
        MBCapsulePlayerPosSet(work->objWork, targetNo, -1, NULL);
        MBPlayerPosSetV(targetNo, &savePos[0]);
        MBPlayerPosFixSnapSet(targetNo, TRUE);
        if (otherNo >= 0) {
            MBCapsulePlayerPosSet(work->objWork, otherNo, -1, NULL);
            MBPlayerPosSetV(otherNo, &savePos[1]);
            MBPlayerPosFixSnapSet(otherNo, TRUE);
        }
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, TRUE);
        }
        MBCameraPlayerViewNextSnapSet(playerNo, 0);
        MBCameraMotionWait();
        MBWipeDissolveFadeIn();
        MBCapsulePlayerLosePlay(playerNo, 0, 0);
    } else {
        MBAudFXPlay(0x33F);
        MBMotionShiftSet((s16)modelId, 4, 0.0f, 8.0f, 0x40000001);
        MBWinCreate(1, 0x1A0003, 0x1A);
        MBTopWinWait();
        MBMotionShiftSet((s16)modelId, 1, 0.0f, 8.0f, 0x40000001);
        for (i = 1; (u32)i <= 60; i++) {
            t = (float)i / 60.0f;
            setPos.x = masuPos.x;
            setPos.y = 200.0f + masuPos.y + 500.0 * cos((M_PI * (90.0f * (1.0f - t))) / 180.0);
            setPos.z = -150.0f + masuPos.z;
            MBModelPosSetV((s16)modelId, &setPos);
            MBModelPosSetV((s16)model2, &setPos);
            HuPrcVSleep();
        }
        MBCapsulePlayerIdleSet();
    }
    for (i = 0; commonMotTbl[i] >= 0; i++) {
        MBPlayerCommonMotionKill(playerNo, commonMotTbl[i]);
    }
    HuPrcEnd();
}

void MBCapsuleHammerBroDestroy(void)
{
}

static OMOBJ *ThrowHammerCreate(CAPSULEWORK *work, Vec *p0, Vec *p1, Vec *p2, Vec *rotVel, int timeMax)
{
    OMOBJ *obj;
    THROWHAMMER *hammer;
    void *mem;
    Mtx mtx;

    obj = omAddObjEx(MBObjMan, 0x8000, 0, 0, -1, ThrowHammerUpdate);
    mem = HuMemDirectMallocNum(0, sizeof(THROWHAMMER), 0x10000000);
    hammer = mem;
    obj->data = hammer;
    memset(hammer, 0, sizeof(THROWHAMMER));
    hammer->modelId = MBModelCreate(0x12000B, NULL, 0);
    hammer->time = 0;
    hammer->timeMax = timeMax;
    hammer->state = 0;
    hammer->soundId = MBAudFXPlay(0x33E);
    hammer->bezier[0] = *p0;
    hammer->bezier[1] = *p1;
    hammer->bezier[2] = *p2;
    hammer->rotVel = *rotVel;
    hammer->pos = *p0;
    hammer->rot.x = hammer->rot.y = hammer->rot.z = 0.0f;
    hammer->vel.x = hammer->vel.y = hammer->vel.z = 0.0f;
    hammer->work = work;
    MBModelPosSetV(hammer->modelId, &hammer->pos);
    mtxRot(mtx, hammer->rotVel.x, hammer->rotVel.y, hammer->rotVel.z);
    MBModelMtxSet(hammer->modelId, mtx);
    return obj;
}

static void ThrowHammerUpdate(OMOBJ *obj)
{
    THROWHAMMER *hammer = obj->data;
    CAPSULEWORK *work = hammer->work;
    Vec effPos;
    Vec ringScale;
    float t;

    if (obj->work[3] != 0 || MBKillCheck()) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (hammer->state) {
    case 0:
        t = (float)++hammer->time / (float)hammer->timeMax;
        MBCapsuleBezierGetV(t, &hammer->bezier[0], &hammer->bezier[1], &hammer->bezier[2], &hammer->pos);
        hammer->rot.x += 10.0f;
        MBModelPosSetV(hammer->modelId, &hammer->pos);
        MBModelRotSetV(hammer->modelId, &hammer->rot);
        if (t >= 1.0f) {
            effPos = hammer->pos;
            effPos.y += 50.0f;
            MBCapsuleCoinGlowEffAdd(work->glowObj, &effPos, &hammer->rotVel);
            ringScale.x = 0.5f;
            ringScale.y = 3.0f;
            ringScale.z = 100.0f * (1.0f + 0.25f * CAP_RANDF());
            MBCapsuleRingHitEffAdd(work->ringObj, effPos, hammer->rotVel, ringScale);
            hammer->vel.x = 5.0f * (-0.5f + CAP_RANDF());
            hammer->vel.y = 50.0f * (0.7f + 0.3f * CAP_RANDF());
            hammer->vel.z = 5.0f * (-0.5f + CAP_RANDF());
            hammer->rotVel.x = 10.0f * (-0.5f + CAP_RANDF());
            hammer->rotVel.y = 10.0f * (-0.5f + CAP_RANDF());
            hammer->rotVel.z = 10.0f * (-0.5f + CAP_RANDF());
            hammer->timeMax = 60;
            if (hammer->soundId >= 0) {
                MBAudFXStop(hammer->soundId);
            }
            hammer->time = 0;
            hammer->state++;
        }
        break;
    case 1:
        PSVECAdd(&hammer->pos, &hammer->vel, &hammer->pos);
        PSVECAdd(&hammer->rot, &hammer->rotVel, &hammer->rot);
        hammer->vel.y -= 3.2666668857137395;
        MBModelPosSetV(hammer->modelId, &hammer->pos);
        MBModelRotSetV(hammer->modelId, &hammer->rot);
        if (hammer->time & 1) {
            MBModelDispSet(hammer->modelId, TRUE);
        } else {
            MBModelDispSet(hammer->modelId, FALSE);
        }
        if (++hammer->time >= hammer->timeMax) {
            hammer->time = 0;
            hammer->state++;
        }
        break;
    case 2:
        MBModelKill(hammer->modelId);
        hammer->modelId = -1;
        obj->work[3] = 1;
        break;
    }
}

static OMOBJ *HammerObjCreate(int modelId, s32 *idTbl)
{
    OMOBJ *obj;
    HAMMEROBJ *hammer;
    HAMMEROBJPART *part;
    void *mem;
    Mtx mtx;
    Vec leftPos;
    Vec rightPos;
    float t;
    int i;

    obj = omAddObjEx(MBObjMan, 0x8000, 0, 0, -1, HammerObjUpdate);
    mem = HuMemDirectMallocNum(0, sizeof(HAMMEROBJ), 0x10000000);
    obj->data = mem;
    hammer = mem;
    memset(hammer, 0, sizeof(HAMMEROBJ));
    part = hammer->part;
    hammer->modelId = modelId;
    hammer->idTbl = idTbl;
    hammer->unk8 = 0;
    hammer->unkC = -1;
    MBModelPosSet((s16)modelId, 0.0f, 0.0f, 0.0f);
    MBModelRotSet((s16)modelId, 0.0f, 0.0f, 0.0f);
    MBModelScaleSet((s16)modelId, 1.0f, 1.0f, 1.0f);
    MBMotionTimeSet((s16)modelId, 0.0f);
    Hu3DMotionCalc(MBModelIDGet((s16)modelId));
    Hu3DModelObjMtxGet(MBModelIDGet((s16)modelId), "itemhook_L", mtx);
    leftPos.x = mtx[0][3];
    leftPos.y = mtx[1][3];
    leftPos.z = mtx[2][3];
    hammer->leftPos = leftPos;
    MBMotionTimeSet((s16)modelId, 20.0f);
    Hu3DMotionCalc(MBModelIDGet((s16)modelId));
    Hu3DModelObjMtxGet(MBModelIDGet((s16)modelId), "itemhook_R", mtx);
    rightPos.x = mtx[0][3];
    rightPos.y = mtx[1][3];
    rightPos.z = mtx[2][3];
    hammer->rightPos = rightPos;
    MBMotionTimeSet((s16)modelId, 0.0f);
    for (i = 0; i < 4; i++, part++) {
        part->modelId = (s16)MBModelCreate(0x12000B, NULL, 1);
        if (i == 0) {
            part->state = 0;
            part->time = 0;
            part->timeMax = 20;
            part->height = 50.0f;
            part->startPos = leftPos;
            part->endPos = rightPos;
        } else {
            part->state = 1;
            part->time = 60 - i * 20;
            part->timeMax = 60;
            part->height = 200.0f;
            part->startPos = rightPos;
            part->endPos = leftPos;
        }
        t = (float)part->time / (float)part->timeMax;
        MBCapsuleVecChase(t, &part->startPos, &part->endPos, &part->pos);
        part->pos.y += part->height * sin((M_PI * (180.0f * t)) / 180.0);
        part->rot.x = 360.0f * CAP_RANDF();
        part->rot.y = part->rot.z = 0.0f;
        part->rotSpeed = 30.0f * (-0.5f + CAP_RANDF());
        MBModelPosSetV((s16)part->modelId, &part->pos);
        mtxRot(mtx, part->rot.x, part->rot.y, part->rot.z);
        MBModelMtxSet((s16)part->modelId, mtx);
        MBModelDispSet((s16)part->modelId, FALSE);
        MBModelRotSet((s16)part->modelId, 0.0f, 90.0f, 0.0f);
    }
    return obj;
}

/* Hammer Bro juggling hammers: parts fly between the hands and return to the hooks. */
static void HammerObjUpdate(OMOBJ *obj)
{
    HAMMEROBJ *hammer = obj->data;
    HAMMEROBJPART *part = hammer->part;
    Mtx mtx;
    Mtx mtxR;
    Mtx mtxL;
    Vec modelPos;
    Vec leftPos;
    Vec rightPos;
    Vec curL;
    Vec curR;
    Vec rot;
    float t;
    float t2;
    int cnt;
    int free;
    int i;

    if (obj->work[3] >= 2 || MBKillCheck()) {
        if (!MBKillCheck()) {
            for (i = 0; i < 4; i++, part++) {
                MBModelKill((s16)part->modelId);
            }
        }
        omDelObjEx(MBObjMan, obj);
        return;
    }
    leftPos = hammer->leftPos;
    rightPos = hammer->rightPos;
    Hu3DMotionCalc(MBModelIDGet((s16)hammer->modelId));
    Hu3DModelObjMtxGet(MBModelIDGet((s16)hammer->modelId), "itemhook_L", mtxL);
    curL.x = mtxL[0][3];
    curL.y = mtxL[1][3];
    curL.z = mtxL[2][3];
    Hu3DModelObjMtxGet(MBModelIDGet((s16)hammer->modelId), "itemhook_R", mtxR);
    curR.x = mtxR[0][3];
    curR.y = mtxR[1][3];
    curR.z = mtxR[2][3];
    MBModelPosGet((s16)hammer->modelId, &modelPos);
    if (MBModelDispGet((s16)hammer->modelId) && obj->work[1] == 0) {
        for (i = 0, part = hammer->part; i < 4; i++, part++) {
            MBModelDispSet((s16)part->modelId, TRUE);
        }
    }
    if (obj->work[3] != 0 && hammer->unk8 == 0) {
        cnt = 0;
        for (i = 0, part = hammer->part; i < 4; i++, part++) {
            if (part->state == 1 || part->state == 3) {
                cnt++;
            }
        }
        if (cnt >= 2) {
            hammer->unk8 = 1;
        }
    }
    for (i = 0, part = hammer->part; i < 4; i++, part++) {
        if (!MBModelDispGet((s16)part->modelId)) {
            continue;
        }
        switch (part->state) {
        case 0:
        case 1:
            t = (float)++part->time / (float)part->timeMax;
            MBCapsuleVecChase(t, &part->startPos, &part->endPos, &part->pos);
            part->pos.y += part->height * sin((M_PI * (180.0f * t)) / 180.0);
            if (part->state == 1) {
                part->rot.x = 720.0 * sin((M_PI * (90.0f * t)) / 180.0);
            } else {
                part->rot.x = 360.0f * -t;
            }
            part->rot.x += t * part->rotSpeed;
            PSVECAdd(&part->pos, &modelPos, &part->pos);
            MBModelPosSetV((s16)part->modelId, &part->pos);
            mtxRot(mtx, part->rot.x, part->rot.y, part->rot.z);
            MBModelMtxSet((s16)part->modelId, mtx);
            if (t >= 1.0f) {
                if (part->state == 0) {
                    part->state = 3;
                    part->time = 0;
                    part->timeMax = 20;
                } else {
                    part->state = 2;
                    part->time = 0;
                    part->timeMax = 20;
                }
            }
            break;
        case 2:
            free = 1;
            if (hammer->unkC == 0 && hammer->idTbl[hammer->unkC] != -1) {
                free = 0;
            }
            if (free && hammer->unk8 != 0 && (hammer->idTbl[1] == -1 || hammer->idTbl[1] == part->modelId)) {
                if (hammer->idTbl[1] == -1) {
                    hammer->idTbl[1] = part->modelId;
                }
                t = (float)++part->time / (float)part->timeMax;
                t2 = 2.0f * t;
                if (t2 > 1.0f) {
                    t2 = 1.0f;
                }
                MBCapsuleVecChase(t2, &part->pos, &curL, &part->pos);
                MBModelPosSetV((s16)part->modelId, &part->pos);
                MBModelRotGet((s16)part->modelId, &rot);
                rot.x *= 0.9f;
                rot.y *= 0.9f;
                rot.z *= 0.9f;
                MBModelRotSetV((s16)part->modelId, &rot);
                MBModelMtxGet((s16)part->modelId, mtx);
                MBCapsuleMtxChase(t2, mtx, mtxL, mtx);
                mtx[0][3] = mtx[1][3] = mtx[2][3] = 0.0f;
                MBModelMtxSet((s16)part->modelId, mtx);
            } else {
                t = (float)++part->time / (float)part->timeMax;
                t2 = 2.0f * t;
                if (t2 > 1.0f) {
                    t2 = 1.0f;
                }
                MBCapsuleVecChase(t2, &part->pos, &curL, &part->pos);
                MBModelPosSetV((s16)part->modelId, &part->pos);
                if (t >= 1.0f) {
                    part->state = 0;
                    part->time = 0;
                    part->timeMax = 20;
                    part->height = 50.0f + 0.5f * (100.0f * CAP_RANDF());
                    part->rotSpeed = 45.0f * (-0.5f + CAP_RANDF());
                    PSVECSubtract(&part->pos, &modelPos, &part->startPos);
                    part->endPos = rightPos;
                    if (hammer->idTbl[0] != -1) {
                        part->state = 2;
                        part->time = 0;
                        part->timeMax = 10;
                    }
                }
            }
            break;
        case 3:
            free = 1;
            if (hammer->unkC == 1 && hammer->idTbl[hammer->unkC] != -1) {
                free = 0;
            }
            if (free && hammer->unk8 != 0 && (hammer->idTbl[0] == -1 || hammer->idTbl[0] == part->modelId)) {
                if (hammer->idTbl[0] == -1) {
                    hammer->idTbl[0] = part->modelId;
                }
                t = (float)++part->time / (float)part->timeMax;
                t2 = 2.0f * t;
                if (t2 > 1.0f) {
                    t2 = 1.0f;
                }
                MBCapsuleVecChase(t2, &part->pos, &curR, &part->pos);
                MBModelPosSetV((s16)part->modelId, &part->pos);
                MBModelRotGet((s16)part->modelId, &rot);
                rot.x *= 0.9f;
                rot.y *= 0.9f;
                rot.z *= 0.9f;
                MBModelRotSetV((s16)part->modelId, &rot);
                MBModelMtxGet((s16)part->modelId, mtx);
                MBCapsuleMtxChase(t2, mtx, mtxR, mtx);
                mtx[0][3] = mtx[1][3] = mtx[2][3] = 0.0f;
                MBModelMtxSet((s16)part->modelId, mtx);
            } else {
                t = (float)++part->time / (float)part->timeMax;
                t2 = 2.0f * t;
                if (t2 > 1.0f) {
                    t2 = 1.0f;
                }
                MBCapsuleVecChase(t2, &part->pos, &curR, &part->pos);
                MBModelPosSetV((s16)part->modelId, &part->pos);
                if (t >= 1.0f) {
                    if (obj->work[1] == 0 || obj->work[3] != 0) {
                        part->state = 1;
                        part->time = 0;
                        part->timeMax = 60;
                        part->height = 200.0f + 0.5f * (100.0f * CAP_RANDF());
                        part->rotSpeed = 45.0f * (-0.5f + CAP_RANDF());
                        PSVECSubtract(&part->pos, &modelPos, &part->startPos);
                        part->endPos = leftPos;
                        if (hammer->idTbl[1] != -1) {
                            part->state = 3;
                            part->time = 0;
                            part->timeMax = 10;
                        }
                    } else {
                        part->state = 4;
                        part->time = 0;
                        part->timeMax = 80;
                        part->height = 400.0f;
                        PSVECSubtract(&part->pos, &modelPos, &part->startPos);
                        part->endPos = leftPos;
                        obj->work[2]++;
                        if (obj->work[2] >= 2) {
                            obj->work[3] = 1;
                        }
                    }
                }
            }
            break;
        case 4:
            t = (float)++part->time / (float)part->timeMax;
            MBCapsuleVecChase(t, &part->startPos, &part->endPos, &part->pos);
            part->pos.y += part->height * sin((M_PI * (180.0f * t)) / 180.0);
            if ((part->rot.x += 10.0f + 2.0f * CAP_RANDF()) > 360.0f) {
                part->rot.x -= 360.0f;
            }
            PSVECAdd(&part->pos, &modelPos, &part->pos);
            MBModelPosSetV((s16)part->modelId, &part->pos);
            mtxRot(mtx, part->rot.x, part->rot.y, part->rot.z);
            MBModelMtxSet((s16)part->modelId, mtx);
            if (t >= 0.5f) {
                MBModelDispSet((s16)part->modelId, FALSE);
                part->state++;
            }
            break;
        }
    }
}

static void HammerBroCoinCreate(int playerNo, int hopNum, int delay, Vec *posTbl, s32 *timeTbl, s32 *coinTbl,
    Vec *homePos)
{
    OMOBJ *obj;
    HAMMERBROCOIN *coin;
    void *mem;

    obj = omAddObjEx(MBObjMan, 0x8000, 0, 0, -1, HammerBroCoinUpdate);
    mem = HuMemDirectMallocNum(0, sizeof(HAMMERBROCOIN), 0x10000000);
    obj->data = mem;
    coin = mem;
    memset(coin, 0, sizeof(HAMMERBROCOIN));
    coin->playerNo = playerNo;
    coin->hopNum = hopNum;
    coin->delay = delay;
    coin->hopNo = 0;
    coin->time = 0;
    coin->hopHeight = 2.5f * (100.0f * (0.8f + 0.2f * CAP_RANDF()));
    coin->timeTbl = timeTbl;
    coin->coinTbl = coinTbl;
    coin->posTbl = posTbl;
    coin->homePos = *homePos;
}

static void HammerBroCoinUpdate(OMOBJ *obj)
{
    HAMMERBROCOIN *coin = obj->data;
    float t;
    int playerNo;
    int coinNum;

    if (obj->work[3] != 0 || MBKillCheck()) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (--coin->delay > 0) {
        return;
    }
    if (coin->time == 0) {
        MBPlayerPosGet(coin->playerNo, &coin->pos);
        coin->startPos = coin->pos;
        if (coin->hopNo == coin->hopNum - 1) {
            MBMasuPosGet(GwPlayer[coin->playerNo].masuId, &coin->endPos);
            coin->endPos.x = coin->homePos.x;
            coin->endPos.z = coin->homePos.z;
        } else {
            coin->endPos = coin->posTbl[coin->hopNo];
        }
        coin->timeMax = coin->timeTbl[coin->hopNo];
        coin->hopHeight = 3.5f * (100.0f * (0.8f + 0.2f * CAP_RANDF()));
        MBPlayerPosFixSnapSet(coin->playerNo, 0);
        MBPlayerMotionSet(coin->playerNo, 1, 0);
        MBPlayerMotionSet(coin->playerNo, 4, 0);
        omVibrate((s16)coin->playerNo, 20, 7, 3);
        coinNum = coin->coinTbl[coin->hopNo];
        playerNo = coin->playerNo;
        MBCoinAddProcExec(0, playerNo, coinNum, 0, 0, 1, 1, 0);
    }
    t = (float)++coin->time / (float)coin->timeMax;
    MBCapsuleVecChase(t, &coin->startPos, &coin->endPos, &coin->pos);
    coin->pos.y += coin->hopHeight * sin((M_PI * (180.0f * t)) / 180.0);
    MBPlayerPosSetV(coin->playerNo, &coin->pos);
    if ((coin->hopNo + GwPlayer[coin->playerNo].masuId) & 1) {
        MBPlayerRotSet(coin->playerNo, 0.0f, 360.0f * t, 0.0f);
    } else {
        MBPlayerRotSet(coin->playerNo, 0.0f, 360.0f * -t, 0.0f);
    }
    if (coin->time == 15 && coin->hopNo == coin->hopNum - 1) {
        MBPlayerMotionShiftSet(coin->playerNo, 11, 0.0f, 8.0f, 0x40000001);
    }
    if (t >= 1.0f) {
        coin->time = 0;
        coin->hopNo++;
        if (coin->hopNo >= coin->hopNum) {
            MBPlayerPosFixSnapSet(coin->playerNo, 1);
            obj->work[3] = 1;
        }
    }
}

/* Piranha Plant capsule: bites the player and takes half of their coins for the capsule owner's group. */
void MBCapsulePakkun(void)
{
    static s32 commonMotTbl[] = { 20, 21, 22, 11, -1 };
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    Mtx mtx;
    Vec savePos[2]; /* target's and partner's positions, restored afterwards */
    int dataTbl[8];
    Vec playerPos;
    Vec vel;
    Vec masuPos;
    Vec pos;
    Vec delta;
    Vec offset;
    char buf[16];
    float t;
    float s;
    int playerNo;
    int targetNo;
    int masuId;
    int modelId;
    int otherNo;
    int coinNum;
    int soundId;
    int grp;
    int i;
    int j;

    MBCapsuleReadyWait(work);
    work->explodeObj = MBCapsuleExplodeEffCreate();
    work->coinObj = MBCapsuleCoinEffCreate();
    playerNo = work->playerNo;
    masuId = GwPlayer[playerNo].masuId;
    MBPlayerPosGet(playerNo, &playerPos);
    MBMasuPosGet((s16)masuId, &masuPos);
    targetNo = work->targetNo;
    MBPlayerPosGet(playerNo, &offset);
    PSVECSubtract(&offset, &masuPos, &offset);
    dataTbl[0] = 0x120001;
    dataTbl[1] = 0x120002;
    dataTbl[2] = 0x120003;
    dataTbl[3] = -1;
    modelId = MBCapsuleModelCreate(work->objWork, 0x120000, dataTbl, 0, 2, 0);
    MBMotionSet((s16)modelId, 1, 0);
    MBCapsuleModelPosSet(work->objWork, modelId, masuId, &offset);
    MBModelMasuHookAttrSet((s16)modelId, 2);
    MBModelDispSet((s16)modelId, FALSE);
    HuPrcVSleep();
    for (i = 0; commonMotTbl[i] >= 0; i++) {
        MBPlayerCommonMotionCreate(playerNo, commonMotTbl[i]);
        HuPrcVSleep();
    }
    pos.x = pos.z = 0.0f;
    pos.y = 100.0f;
    MBCameraMasuViewSet((s16)masuId, 0, &pos, 2000.0f, -1.0f, 21);
    MBPlayerMotionShiftSet(playerNo, 20, 0.0f, 8.0f, 0);
    HuPrcSleep(60);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 32; j++) {
            MBMasuPosGet((s16)masuId, &pos);
            PSVECAdd(&pos, &offset, &pos);
            CapsulePakkunEff1Add(work, &pos);
        }
        HuPrcVSleep();
    }
    MBModelDispSet((s16)modelId, TRUE);
    MBMotionSet((s16)modelId, 1, 0);
    MBMotionTimeSet((s16)modelId, 0.0f);
    MBMotionSpeedSet((s16)modelId, 0.5f);
    MBModelScaleSet((s16)modelId, 0.0f, 0.0f, 0.0f);
    MBCapsulePlayerShockSet(playerNo);
    MBPlayerMotionShiftSet(playerNo, 21, 0.0f, 5.0f, 0);
    MBPlayerPosFixSnapSet(playerNo, 0);
    MBAudFXPlay(0x447);
    for (i = 0; i < 10; i++) {
        MBMasuPosGet((s16)masuId, &masuPos);
        PSVECAdd(&masuPos, &offset, &masuPos);
        t = (float)i / 9.0f;
        s = sin((M_PI * (90.0f * t)) / 180.0);
        if (s > 1.0f) {
            s = 1.0f;
        }
        MBModelScaleSet((s16)modelId, s, s, s);
        Hu3DMotionCalc(MBModelIDGet((s16)modelId));
        Hu3DModelObjMtxGet(MBModelIDGet((s16)modelId), "itemhook_C", mtx);
        pos.x = mtx[0][3];
        pos.y = mtx[1][3];
        pos.z = mtx[2][3];
        if (pos.y > masuPos.y) {
            pos.y = masuPos.y;
        }
        PSVECSubtract(&pos, &playerPos, &delta);
        PSVECScale(&delta, &delta, t);
        PSVECAdd(&playerPos, &delta, &pos);
        MBPlayerPosSetV(playerNo, &pos);
        for (j = 0; j < 2; j++) {
            MBMasuPosGet((s16)masuId, &pos);
            PSVECAdd(&pos, &offset, &pos);
            CapsulePakkunEff2Add(work, &pos);
        }
        HuPrcVSleep();
    }
    MBPlayerDispSet(playerNo, FALSE);
    omVibrate((s16)work->playerNo, 20, 7, 3);
    do {
        HuPrcVSleep();
    } while (!MBMotionEndCheck((s16)modelId) || MBMotionShiftIDGet((s16)modelId) != -1);
    coinNum = (MBPlayerCoinGet(playerNo) + 1) / 2;
    if (coinNum >= 1) {
        soundId = MBAudFXPlay(0x448);
        MBMotionShiftSet((s16)modelId, 2, 0.0f, 8.0f, 0x40000001);
        HuPrcSleep(120);
        if (soundId >= 0) {
            MBAudFXStop(soundId);
        }
    }
    MBMotionShiftSet((s16)modelId, 3, 0.0f, 8.0f, 0);
    HuPrcSleep(38);
    Hu3DMotionCalc(MBModelIDGet((s16)modelId));
    Hu3DModelObjMtxGet(MBModelIDGet((s16)modelId), "itemhook_C", mtx);
    MBPlayerMotionSet(playerNo, 22, 0);
    MBPlayerDispSet(playerNo, TRUE);
    playerPos.x = masuPos.x;
    playerPos.y = mtx[1][3];
    playerPos.z = masuPos.z;
    vel.x = 0.0f;
    vel.y = 35.0f;
    vel.z = 0.0f;
    MBPlayerPosSetV(playerNo, &playerPos);
    MBCoinAddProcExec(0, playerNo, -coinNum, -1, 1, 1, 1, 0);
    i = 0;
    do {
        PSVECAdd(&playerPos, &vel, &playerPos);
        vel.y -= 3.266667f;
        MBMasuPosGet((s16)masuId, &masuPos);
        PSVECAdd(&masuPos, &offset, &masuPos);
        MBPlayerPosSet(playerNo, masuPos.x, playerPos.y, masuPos.z);
        i++;
        if ((u32)i >= 12) {
            t = ((float)i - 12.0f) / 15.0f;
            MBModelScaleSet((s16)modelId, 1.0f - t, 1.0f - t, 1.0f - t);
            if (t >= 1.0f) {
                MBModelDispSet((s16)modelId, FALSE);
            }
        }
        HuPrcVSleep();
    } while (playerPos.y > masuPos.y);
    MBMasuPosGet((s16)masuId, &masuPos);
    PSVECAdd(&masuPos, &offset, &masuPos);
    MBPlayerPosSetV(playerNo, &masuPos);
    MBPlayerPosFixSnapSet(playerNo, 1);
    MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, 0x40000001);
    if (coinNum != 0) {
        MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, 0x40000001);
        HuPrcSleep(30);
        MBWipeDissolveFadeOutTime(1);
        MBModelDispSet((s16)modelId, FALSE);
        MBCapsulePlayerIdleSet();
        MBCameraPlayerViewNextSnapSet(targetNo, 0);
        MBCameraMotionWait();
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, FALSE);
        }
        otherNo = (s16)MBPlayerOtherGet(targetNo);
        if (otherNo < 0) {
            MBPlayerPosGet(targetNo, &savePos[0]);
            MBPlayerPosFixSnapSet(targetNo, 0);
            MBCapsulePlayerPosSet(work->objWork, targetNo, GwPlayer[targetNo].masuId, NULL);
            MBPlayerDispSet(targetNo, TRUE);
        } else {
            MBPlayerPosGet(targetNo, &savePos[0]);
            MBPlayerPosFixSnapSet(targetNo, 0);
            pos.y = pos.z = 0.0f;
            pos.x = -65.0f;
            MBCapsulePlayerPosSet(work->objWork, targetNo, GwPlayer[targetNo].masuId, &pos);
            MBPlayerDispSet(targetNo, TRUE);
            MBPlayerPosGet(otherNo, &savePos[1]);
            MBPlayerPosFixSnapSet(otherNo, 0);
            pos.y = pos.z = 0.0f;
            pos.x = 65.0f;
            MBCapsulePlayerPosSet(work->objWork, otherNo, GwPlayer[otherNo].masuId, &pos);
            MBPlayerDispSet(otherNo, TRUE);
        }
        MBWipeDissolveFadeIn();
        grp = MBPlayerGrpGet(targetNo);
        MBCoinAddExec(0, grp, coinNum, 1, 1, 0, 1, 1, 1, 1);
        MBCapsulePlayerWinPlay(targetNo, 1, 1);
        MBWinCreate(1, 0x1A0004, -1);
        if (!GWTeamFGet()) {
            MBTopWinInsertMesSet(MBPlayerNameMesGet(playerNo), 0);
        } else {
            MBTopWinInsertMesSet(MBPlayerTagNameMesGet(MBPlayerGrpGet(playerNo)), 0);
        }
        sprintf(buf, "%d", coinNum);
        MBTopWinInsertMesSet((u32)buf, 1);
        MBTopWinPlayerDisable(targetNo);
        MBTopWinWait();
        MBWipeDissolveFadeOutTime(1);
        MBCapsulePlayerPosSet(work->objWork, targetNo, -1, NULL);
        MBPlayerPosSetV(targetNo, &savePos[0]);
        MBPlayerPosFixSnapSet(targetNo, 1);
        if (otherNo >= 0) {
            MBCapsulePlayerPosSet(work->objWork, otherNo, -1, NULL);
            MBPlayerPosSetV(otherNo, &savePos[1]);
            MBPlayerPosFixSnapSet(otherNo, 1);
        }
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, TRUE);
        }
        MBCameraPlayerViewNextSnapSet(playerNo, 0);
        MBCameraMotionWait();
        MBWipeDissolveFadeIn();
        MBCapsulePlayerLosePlay(playerNo, 0, 0);
    } else {
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        MBWinCreate(1, 0x1A0005, -1);
        MBTopWinWait();
    }
    for (i = 0; commonMotTbl[i] >= 0; i++) {
        MBPlayerCommonMotionKill(playerNo, commonMotTbl[i]);
    }
    HuPrcEnd();
}

void MBCapsulePakkunDestroy(void)
{
}

/* Burst of colored dust above a Piranha Plant bite. */
static void CapsulePakkunEff1Add(CAPSULEWORK *work, Vec *pos)
{
    float dist = 100.0f * CAP_RANDF();
    float ang = 360.0f * CAP_RANDF();
    float speed = 0.05f * (100.0f * CAP_RANDF());
    Vec p;
    Vec vel;
    GXColor color;

    p.x = pos->x + dist * sin((M_PI * ang) / 180.0);
    p.y = 50.0f + (pos->y + 0.5f * (100.0f * CAP_RANDF()));
    p.z = pos->z + dist * cos((M_PI * ang) / 180.0);
    vel.x = speed * sin((M_PI * ang) / 180.0);
    vel.y = 0.0f;
    vel.z = speed * cos((M_PI * ang) / 180.0);
    {
        float r = CAP_RANDF();
        color.r = 192.0f + 63.0f * r;
        color.g = 192.0f + 63.0f * r;
        color.b = 192.0f + 63.0f * r;
        color.a = 63.0f * CAP_RANDF() + 127.0f;
    }
    MBCapsuleExplodeEffAdd(work->explodeObj, p, vel, 100.0f * (1.0f + 0.5f * CAP_RANDF()), -0.5f + CAP_RANDF(),
        0.33f + 0.2f * CAP_RANDF(), color);
}

static void CapsulePakkunEff2Add(CAPSULEWORK *work, Vec *pos)
{
    float dist = 100.0f * CAP_RANDF();
    float ang = 360.0f * CAP_RANDF();
    float speed = 0.05f * (100.0f * CAP_RANDF());
    Vec p;
    Vec vel;
    GXColor color;

    p.x = pos->x + dist * sin((M_PI * ang) / 180.0);
    p.y = pos->y + 0.5f * (100.0f * CAP_RANDF());
    p.z = pos->z + dist * cos((M_PI * ang) / 180.0);
    vel.x = speed * sin((M_PI * ang) / 180.0);
    vel.y = 0.0f;
    vel.z = speed * cos((M_PI * ang) / 180.0);
    {
        float r = CAP_RANDF();
        color.r = 192.0f + 63.0f * r;
        color.g = 192.0f + 63.0f * r;
        color.b = 192.0f + 63.0f * r;
        color.a = 63.0f * CAP_RANDF() + 63.0f * 0.0f + 192.0f;
    }
    MBCapsuleExplodeEffAdd(work->explodeObj, p, vel, 100.0f * (2.0f + CAP_RANDF()), 2.0f * (-0.5f + CAP_RANDF()),
        0.33f + 0.2f * CAP_RANDF(), color);
}

/* Spear Guy capsule: a dice block decides how many coins Spear Guy stabs out of the player, which then go to the
 * capsule owner's group. */
void MBCapsuleYariho(void)
{
    static s32 commonMotTbl[] = { 20, 11, -1 };
    static s32 playerMotTbl[] = { 0xB0001C, 0xB00008, -1 };
    static s8 saiValueTbl[] = { 2, 3, 4, 5, -1 };
    static s8 saiResultTbl[8] = { 1, 3, 5, 10, 20, 30 };
    static SAIDATA saiData = { 0x0008002A, 0x00060000, saiResultTbl, 0, 1, 1 };
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    int playerMotId[8];
    int motTbl[8];
    char buf[0x20];
    Vec pos;
    Vec target;
    Vec hopPos;
    Vec camOfs;
    Vec masuPos;
    Vec playerPos;
    Vec boxA;
    Vec boxB;
    Vec diff;
    Vec tpos;
    Vec opos;
    float t;
    float s;
    int playerNo;
    int targetNo;
    int otherNo;
    int masuId;
    int modelId;
    int hookModel;
    int coins;
    int remain;
    int chunk;
    int saiIdx;
    int maxTime;
    int coinNum;
    int targetMasuId;
    int grp;
    int i;

    MBCapsuleReadyWait(work);
    work->explodeObj = MBCapsuleExplodeEffCreate();
    work->coinObj = MBCapsuleCoinEffCreate();
    playerNo = work->playerNo;
    masuId = GwPlayer[playerNo].masuId;
    MBMasuPosGet((s16)masuId, &masuPos);
    targetNo = work->targetNo;
    targetMasuId = GwPlayer[targetNo].masuId;
    otherNo = (s16)MBPlayerOtherGet(targetNo);
    for (i = 0; commonMotTbl[i] >= 0; i++) {
        MBPlayerCommonMotionCreate(playerNo, commonMotTbl[i]);
        HuPrcVSleep();
    }
    for (i = 0; playerMotTbl[i] >= 0; i++) {
        playerMotId[i] = MBPlayerMotionCreate(playerNo, playerMotTbl[i]);
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 20, 0.0f, 8.0f, 0);
    motTbl[0] = 0x130006;
    motTbl[1] = 0x130007;
    motTbl[2] = 0x130008;
    motTbl[3] = 0x130009;
    motTbl[4] = 0x13000A;
    motTbl[5] = -1;
    modelId = MBCapsuleModelCreate(work->objWork, 0x130005, motTbl, 1, 2, 0);
    MBMotionSet((s16)modelId, 1, 0x40000001);
    MBModelDispSet((s16)modelId, FALSE);
    HuPrcSleep(60);
    hookModel = MBCapsuleModelCreate(work->objWork, 0x13001A, 0, 1, 2, 0);
    MBModelMasuHookSet((s16)hookModel, (s16)masuId);
    MBAudFXPlay(0x43B);
    camOfs.x = camOfs.z = 0.0f;
    camOfs.y = 350.0f;
    MBCameraMasuViewSet((s16)masuId, 0, &camOfs, -1.0f, -1.0f, 60);
    MBPlayerPosGet(playerNo, &target);
    PSVECSubtract(&target, &masuPos, &diff);
    MBMasuPosGet((s16)masuId, &hopPos);
    hopPos.x += -100.0f;
    hopPos.y += 250.0f;
    i = (int)MBPlayerMotionTimeGet(playerNo);
    MBPlayerMotionSet(playerNo, playerMotId[1], 0);
    maxTime = (int)MBPlayerMotionMaxTimeGet(playerNo);
    MBPlayerMotionSet(playerNo, 20, 0);
    MBPlayerMotionTimeSet(playerNo, (float)i);
    MBPlayerMotionShiftSet(playerNo, playerMotId[1], (float)maxTime, 8.0f, 0);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    for (i = 1; (u32)i < 12; i++) {
        t = (float)i / 12.0f;
        MBMasuPosGet((s16)masuId, &pos);
        PSVECAdd(&pos, &diff, &pos);
        pos.y += 250.0f * t;
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerPosGet(playerNo, &target);
    MBPlayerMotionSpeedSet(playerNo, -0.5f);
    for (i = 1; (u32)i < 45; i++) {
        t = (float)i / 45.0f;
        MBMasuPosGet((s16)masuId, &hopPos);
        hopPos.x += -100.0f;
        hopPos.y += 250.0f;
        MBCapsuleVecChase(t, &target, &hopPos, &pos);
        pos.y += 2.5 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0));
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 45.0f * t, 0.0f);
        HuPrcVSleep();
    }
    camOfs.x = -100.0f;
    camOfs.y = 250.0f;
    camOfs.z = 0.0f;
    MBCapsulePlayerPosSet(work->objWork, playerNo, masuId, &camOfs);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    for (i = 1; (u32)i < 15; i++) {
        t = (float)i / 15.0f;
        MBModelScaleSet((s16)hookModel, 1.0f, 1.0 - 0.1f * sin((M_PI * (180.0f * t)) / 180.0), 1.0f);
        camOfs.x = -100.0f;
        camOfs.y = 250.0 - 0.5 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0));
        camOfs.z = 0.0f;
        MBCapsulePlayerPosSet(work->objWork, playerNo, masuId, &camOfs);
        HuPrcVSleep();
    }
    MBMasuPosGet((s16)masuId, &boxA);
    boxA.x += 100.0f;
    boxA.y += 250.0f;
    boxB = boxA;
    boxB.y += 400.0f;
    MBAudFXPlay(0x342);
    MBCapsuleDustCloudAdd(work->explodeObj, boxB);
    MBModelDispSet((s16)modelId, TRUE);
    MBMotionSet((s16)modelId, 4, 0);
    MBMotionTimeSet((s16)modelId, 30.0f);
    MBMotionSpeedSet((s16)modelId, 1.0f);
    for (i = 1; (u32)i <= 30; i++) {
        t = (float)i / 30.0f;
        MBCapsuleVecChase(cos((M_PI * (90.0f * t)) / 180.0), &boxA, &boxB, &playerPos);
        MBModelPosSetV((s16)modelId, &playerPos);
        HuPrcVSleep();
    }
    camOfs.x = 100.0f;
    camOfs.y = 250.0f;
    camOfs.z = 0.0f;
    MBCapsuleModelPosSet(work->objWork, modelId, masuId, &camOfs);
    for (i = 1; (u32)i < 15; i++) {
        t = (float)i / 15.0f;
        MBModelScaleSet((s16)hookModel, 1.0f, 1.0 - 0.1f * sin((M_PI * (180.0f * t)) / 180.0), 1.0f);
        camOfs.x = -100.0f;
        camOfs.y = 250.0 - 0.5 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0));
        camOfs.z = 0.0f;
        MBCapsulePlayerPosSet(work->objWork, playerNo, masuId, &camOfs);
        camOfs.x = 100.0f;
        camOfs.y = 250.0 - 0.5 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0));
        camOfs.z = 0.0f;
        MBCapsuleModelPosSet(work->objWork, modelId, masuId, &camOfs);
        HuPrcVSleep();
    }
    while (!MBMotionEndCheck((s16)modelId)) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x379);
    MBMotionShiftSet((s16)modelId, 3, 0.0f, 8.0f, 0x40000001);
    if (!GWTeamFGet()) {
        MBWinCreate(1, 0x1A0006, 0x12);
        MBTopWinInsertMesSet(MBPlayerNameMesGet(targetNo), 0);
    } else {
        MBWinCreate(1, 0x1A0006, 0x12);
        MBTopWinInsertMesSet(MBPlayerTagNameMesGet(MBPlayerGrpGet(targetNo)), 0);
    }
    MBTopWinWait();
    MBMotionShiftSet((s16)modelId, 1, 0.0f, 8.0f, 0x40000001);
    MBPlayerRotateStart(playerNo, 0, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    switch (MBRandMod(0x8000) % 10) {
        case 0:
        case 1:
            saiIdx = 0;
            break;
        case 2:
        case 3:
        case 4:
            saiIdx = 1;
            break;
        case 5:
        case 6:
        case 7:
            saiIdx = 2;
            break;
        default:
            saiIdx = 3;
            break;
    }
    saiIdx = MBSaiExec(playerNo, &saiData, saiValueTbl, saiValueTbl[saiIdx], 0);
    coins = saiResultTbl[saiIdx];
    MBAudFXPlay(0x37A);
    MBMotionShiftSet((s16)modelId, 3, 0.0f, 8.0f, 0x40000001);
    sprintf(buf, "%d", coins);
    MBWinCreate(1, 0x1A0007, 0x12);
    MBTopWinInsertMesSet((u32)buf, 0);
    MBTopWinWait();
    MBSaiNumKill(playerNo);
    if (coins > MBPlayerCoinGet(playerNo)) {
        coins = MBPlayerCoinGet(playerNo);
    }
    remain = coins;
    MBPlayerRotateStart(playerNo, 90, 30);
    MBMotionShiftSet((s16)modelId, 2, 0.0f, 8.0f, 0x40000001);
    for (i = 1; (u32)i <= 30; i++) {
        t = (float)i / 30.0f;
        MBModelRotSet((s16)modelId, 0.0f, -90.0f * t, 0.0f);
        HuPrcVSleep();
    }
    MBMotionShiftSet((s16)modelId, 1, 0.0f, 8.0f, 0x40000001);
    YarihoGlowObjCreate(modelId);
    MBCapsulePlayerMotShiftWait(playerNo, 4, 0, 1);
    MBPlayerMotionShiftSet(playerNo, playerMotId[0], 0.0f, 8.0f, 0x40000001);
    for (i = 1; (u32)i <= 18; i++) {
        t = (float)i / 18.0f;
        MBPlayerRotSet(playerNo, 0.0f, 90.0f - 160.0f * t, 0.0f);
        if (i == 6) {
            MBMotionSet((s16)modelId, 5, 0);
        }
        HuPrcVSleep();
    }
    if (remain > 10) {
        chunk = remain / 2;
    } else {
        chunk = remain;
    }
    do {
        if (MBMotionEndCheck((s16)modelId)) {
            MBMotionSet((s16)modelId, 5, 0);
        }
        while (MBMotionTimeGet((s16)modelId) < 25.0f) {
            HuPrcVSleep();
        }
        MBMotionSpeedSet((s16)modelId, 0.0f);
        HuPrcSleep(12);
        MBMotionSpeedSet((s16)modelId, 1.0f);
        while (MBMotionTimeGet((s16)modelId) < 35.0f) {
            HuPrcVSleep();
        }
        omVibrate((s16)playerNo, 20, 7, 3);
        if (remain != 0) {
            if (chunk > remain) {
                chunk = remain;
            }
            coinNum = -MBCapsulePlayerCoinSubGet(playerNo, chunk);
            MBCoinAddProcExec(0, playerNo, coinNum, -1, 1, 1, 1, 0);
            remain -= chunk;
        }
        if (remain > 0) {
            MBCapsulePlayerMotionSet(playerNo, 0, 4, playerMotId[0], 0, 0x40000001, 0, 1);
        } else {
            MBCapsulePlayerMotionSet(playerNo, 0, 4, 11, 0, 0x40000001, 0, 1);
        }
        MBMotionSpeedSet((s16)modelId, 0.0f);
        HuPrcSleep(12);
        MBMotionSpeedSet((s16)modelId, 1.0f);
        while (!MBMotionEndCheck((s16)modelId)) {
            HuPrcVSleep();
        }
    } while (remain > 0);
    HuPrcSleep(30);
    MBMotionShiftSet((s16)modelId, 2, 0.0f, 8.0f, 0x40000001);
    for (i = 1; (u32)i <= 30; i++) {
        t = (float)i / 30.0f;
        MBModelRotSet((s16)modelId, 0.0f, -90.0 * cos((M_PI * (90.0f * t)) / 180.0), 0.0f);
        HuPrcVSleep();
    }
    MBMotionShiftSet((s16)modelId, 3, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(60);
    if (chunk != 0) {
        MBWipeDissolveFadeOutTime(1);
        MBModelDispSet((s16)modelId, FALSE);
        MBModelDispSet((s16)hookModel, FALSE);
        for (i = 0; i < MBPlayerNum; i++) {
            if (i != targetNo && i != otherNo) {
                MBPlayerDispSet(i, FALSE);
            }
        }
        MBPlayerMotionSet(playerNo, 1, 0);
        if (otherNo < 0) {
            MBPlayerPosGet(targetNo, &tpos);
            MBPlayerPosFixSnapSet(targetNo, FALSE);
            MBCapsulePlayerPosSet(work->objWork, targetNo, GwPlayer[targetNo].masuId, NULL);
        } else {
            MBPlayerPosGet(targetNo, &tpos);
            MBPlayerPosFixSnapSet(targetNo, FALSE);
            camOfs.x = -65.0f;
            camOfs.y = camOfs.z = 0.0f;
            MBCapsulePlayerPosSet(work->objWork, targetNo, GwPlayer[targetNo].masuId, &camOfs);
            MBPlayerPosGet(otherNo, &opos);
            MBPlayerPosFixSnapSet(otherNo, FALSE);
            camOfs.x = 65.0f;
            camOfs.y = camOfs.z = 0.0f;
            MBCapsulePlayerPosSet(work->objWork, otherNo, GwPlayer[otherNo].masuId, &camOfs);
        }
        camOfs.x = 0.0f;
        camOfs.y = 100.0f;
        camOfs.z = 0.0f;
        MBCameraMasuViewSet(GwPlayer[targetNo].masuId, 0, &camOfs, 2000.0f, -1.0f, -1);
        MBCameraMotionWait();
        MBWipeDissolveFadeIn();
        MBAudFXPlay(0x379);
        sprintf(buf, "%d", coins);
        MBWinCreate(1, 0x1A0008, 0x12);
        if (!GWTeamFGet()) {
            MBTopWinInsertMesSet(MBPlayerNameMesGet(playerNo), 0);
        } else {
            MBTopWinInsertMesSet(MBPlayerTagNameMesGet(MBPlayerGrpGet(playerNo)), 0);
        }
        MBTopWinInsertMesSet((u32)buf, 1);
        MBTopWinPlayerDisable(targetNo);
        MBTopWinWait();
        grp = MBPlayerGrpGet(targetNo);
        MBCoinAddExec(0, grp, coins, 1, 1, 0, 1, 1, 1, 1);
        MBCapsulePlayerWinPlay(targetNo, 1, 1);
        MBWipeDissolveFadeOut();
        MBCapsulePlayerPosSet(work->objWork, targetNo, -1, NULL);
        MBPlayerPosSetV(targetNo, &tpos);
        MBPlayerPosFixSnapSet(targetNo, TRUE);
        if (otherNo >= 0) {
            MBCapsulePlayerPosSet(work->objWork, otherNo, -1, NULL);
            MBPlayerPosSetV(otherNo, &opos);
            MBPlayerPosFixSnapSet(otherNo, TRUE);
        }
        MBModelDispSet((s16)modelId, TRUE);
        MBModelDispSet((s16)hookModel, TRUE);
        MBModelRotSet((s16)modelId, 0.0f, 0.0f, 0.0f);
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, TRUE);
        }
        MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
        MBPlayerMotionSet(playerNo, 11, 0x40000001);
        camOfs.x = camOfs.z = 0.0f;
        camOfs.y = 350.0f;
        MBCameraMasuViewSet((s16)masuId, 0, &camOfs, -1.0f, -1.0f, -1);
        MBCameraMotionWait();
        MBWipeDissolveFadeIn();
        MBAudFXPlay(0x379);
        MBWinCreate(1, 0x1A0009, 0x12);
        MBTopWinWait();
    } else {
        MBAudFXPlay(0x37B);
        MBWinCreate(1, 0x1A000A, 0x12);
        MBTopWinWait();
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    MBCapsuleModelPosSet(work->objWork, modelId, -1, NULL);
    MBModelPosGet((s16)modelId, &boxA);
    boxB = boxA;
    boxB.y += 400.0f;
    MBMotionShiftSet((s16)modelId, 4, 0.0f, 8.0f, 0);
    HuPrcSleep(20);
    MBMotionSpeedSet((s16)modelId, 0.5f);
    for (i = 1; (u32)i <= 30; i++) {
        t = (float)i / 30.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0), &boxA, &boxB, &playerPos);
        MBModelPosSetV((s16)modelId, &playerPos);
        HuPrcVSleep();
    }
    MBModelDispSet((s16)modelId, FALSE);
    MBAudFXPlay(0x342);
    MBCapsuleDustCloudAdd(work->explodeObj, boxB);
    HuPrcSleep(60);
    MBMotionSpeedSet((s16)hookModel, -2.0f);
    camOfs.x = camOfs.z = 0.0f;
    camOfs.y = 100.0f;
    MBCameraMasuViewSet((s16)masuId, 0, &camOfs, -1.0f, -1.0f, 60);
    MBCapsulePlayerPosSet(work->objWork, playerNo, -1, NULL);
    MBPlayerMotionSet(playerNo, 5, 0);
    MBMasuPosGet((s16)masuId, &target);
    PSVECAdd(&target, &diff, &target);
    for (i = 1; (u32)i < 39; i++) {
        t = (float)i / 39.0f;
        MBCapsuleVecChase(t, &hopPos, &target, &pos);
        pos.y += 2.5 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0));
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 45.0f, 0.0f);
        HuPrcVSleep();
    }
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBPlayerRotateStart(playerNo, 0, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBCapsulePlayerIdleSet();
    for (i = 0; commonMotTbl[i] >= 0; i++) {
        MBPlayerCommonMotionKill(playerNo, commonMotTbl[i]);
    }
    for (i = 0; playerMotTbl[i] >= 0; i++) {
        MBPlayerMotionKill(playerNo, playerMotId[i]);
    }
    HuPrcEnd();
}

void MBCapsuleYarihoDestroy(void)
{
}

static inline void *YarihoHookDataGet(s16 modelId)
{
    return Hu3DData[modelId].hookData;
}

static inline Vec YarihoModelTopGet(s16 modelId)
{
    Vec top;
    HSF_DATA *hsf;
    HSF_OBJECT *object;
    HSF_OBJECT *cur;
    Mtx mtx;
    Vec vtx;
    int i;
    int j;

    hsf = Hu3DData[MBModelIDGet(modelId)].hsf;
    object = hsf->object;
    top.x = top.z = 0.0f;
    top.y = -100000.0f;
    for (i = 0; i < hsf->objectNum; i++, object++) {
        cur = object;
        if (cur->type == 2 && cur->mesh.vertex->count > 0) {
            Hu3DModelObjMtxGet(MBModelIDGet(modelId), cur->name, mtx);
            for (j = 0; j < cur->mesh.vertex->count; j++) {
                PSMTXMultVec(mtx, (Vec *)cur->mesh.vertex->data + j, &vtx);
                if (top.y < vtx.y) {
                    top = vtx;
                }
            }
        }
    }
    return top;
}

static OMOBJ *YarihoGlowObjCreate(int modelId)
{
    OMOBJ *obj;
    YARIHOGLOWEFFECT *effect;
    YARIHOGLOWPARTICLE *particle;
    Vec top;

    top = YarihoModelTopGet(modelId);
    obj = omAddObjEx(MBObjMan, 0x8000, 1, 0, -1, YarihoGlowObjUpdate);
    obj->stat |= 0x100;
    obj->mdlId[0] = MBEffectCreate(HuSprAnimRead(HuDataReadNum(MBBoardDataNumGet(0x80081), 0x10000000)), 1);
    Hu3DModelLayerSet(obj->mdlId[0], 5);
    effect = YarihoHookDataGet(obj->mdlId[0]);
    effect->active = 1;
    effect->modelId = modelId;
    particle = effect->particle;
    particle->active = 1;
    particle->scale = 0.0f;
    particle->color[0] = particle->color[1] = particle->color[2] = particle->color[3] = 255;
    particle->time = 0;
    particle->pos.x = top.x;
    particle->pos.y = top.y;
    particle->pos.z = top.z;
    particle->rot = CAP_RANDF() * 360.0f;
    particle->frame = MBRandMod(2);
    return obj;
}

static void YarihoGlowObjUpdate(OMOBJ *obj)
{
    YARIHOGLOWEFFECT *effect;
    YARIHOGLOWPARTICLE *particle;
    float t;
    int modelId;
    Vec top;

    if (obj->work[0] != 0 || MBKillCheck()) {
        MBEffectKill(obj->mdlId[0]);
        obj->mdlId[0] = -1;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    effect = YarihoHookDataGet(obj->mdlId[0]);
    particle = effect->particle;
    modelId = effect->modelId;
    top = YarihoModelTopGet(modelId);
    particle->pos.x = top.x;
    particle->pos.y = top.y;
    particle->pos.z = top.z;
    t = (float)++particle->time / 45.0f;
    particle->scale = 2.0 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0));
    particle->rot += 2.5f;
    if (++particle->flashTime >= 5) {
        particle->frame = MBRandMod(2);
        particle->flashTime = 0;
    }
    if (t >= 1.0f) {
        obj->work[0] = 1;
    }
}

/* Kamek capsule: Kamek flies in circles, then picks random capsules of the target (and, in team mode, the
 * partner) and swaps them with a launch effect. */
void MBCapsuleKamec(void)
{
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    OMOBJ *bukuro;
    int masuId;
    int launchMasu;
    int playerNo;
    int grp;
    int grp2;
    int motTbl[8];
    Vec masuPos;
    Vec camOfs;
    int k;
    Vec pos;
    u8 tmp;
    u8 *list1;
    u8 *list2;
    u8 *all;
    float t;
    float ang;
    float rad;
    float rise;
    float spin;
    int targetNo;
    int partnerNo;
    int modelId;
    int num1;
    int num2;
    int numAll;
    int i;
    int j;
    int m;

    MBCapsuleReadyWait(work);
    work->explodeObj = MBCapsuleExplodeEffCreate();
    work->glowObj = MBCapsuleGlowEffCreate();
    playerNo = work->playerNo;
    targetNo = work->targetNo;
    masuId = GwPlayer[playerNo].masuId;
    MBMasuPosGet((s16)masuId, &masuPos);
    if (GWTeamFGet()) {
        for (i = 0, partnerNo = -1; i < MBPlayerNum; i++) {
            if (playerNo != i && !MBPlayerGrpCheckSame(i, playerNo)) {
                partnerNo = i;
            }
        }
    } else {
        partnerNo = -1;
    }
    motTbl[0] = 0x120012;
    motTbl[1] = 0x120013;
    motTbl[2] = 0x120014;
    motTbl[3] = 0x120015;
    motTbl[4] = -1;
    modelId = MBCapsuleModelCreate(work->objWork, 0x120011, motTbl, 0, 2, 0);
    MBMotionSet((s16)modelId, 1, 0x40000001);
    MBModelDispSet((s16)modelId, FALSE);
    bukuro = KameckBukuroCreate(work, modelId);
    MBModelDispSet((s16)modelId, TRUE);
    rad = 900.0f;
    rise = 700.0f;
    for (i = 1; (u32)i <= 60; i++) {
        t = (float)i / 60.0f;
        ang = 45.0f - 90.0f * t;
        pos.x = masuPos.x + rad * sin((M_PI * ang) / 180.0);
        pos.y = masuPos.y + rise;
        pos.z = masuPos.z + rad * cos((M_PI * ang) / 180.0);
        MBModelPosSetV((s16)modelId, &pos);
        MBModelRotSet((s16)modelId, -5.0f, ang - 90.0f, 0.0f);
        KameckTrailAdd(work->glowObj, modelId);
        HuPrcVSleep();
    }
    for (i = 1; (u32)i <= 150; i++) {
        t = (float)i / 150.0f;
        ang = -450.0f * (1.0f - t * t);
        rad = 800.0 * cos((M_PI * (90.0f * t)) / 180.0);
        rise = 500.0 * cos((M_PI * (90.0f * t)) / 180.0);
        if (t < 0.9f) {
            spin = 0.0f;
        } else {
            spin = 10.0f * (t - 0.9f);
        }
        pos.x = masuPos.x + rad * sin((M_PI * ang) / 180.0);
        pos.y = 200.0f + (masuPos.y + rise);
        pos.z = masuPos.z + 0.33f * rad * cos((M_PI * ang) / 180.0) + -150.0;
        MBModelPosSetV((s16)modelId, &pos);
        MBModelRotSet((s16)modelId, -5.0f, ang + 90.0 * cos((M_PI * (90.0f * spin)) / 180.0), 0.0f);
        KameckTrailAdd(work->glowObj, modelId);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x345);
    if (!GWTeamFGet()) {
        MBWinCreate(1, 0x1A000C, 4);
        MBTopWinInsertMesSet(MBPlayerNameMesGet(targetNo), 0);
    } else {
        MBWinCreate(1, 0x1A000D, 4);
        grp = GwPlayer[targetNo].grp;
        MBTopWinInsertMesSet(MBPlayerTagNameMesGet(grp), 0);
    }
    MBTopWinWait();
    list1 = MBCapsuleMalloc(work->objWork, 0x100);
    memset(list1, 0, 0x100);
    for (i = 1, num1 = 0; i < MBMasuNumGet(); i++) {
        if (MBCapsuleImageTypeGet((s16)i) == 1 && playerNo == MBCapsuleMasuPlayerGet((s16)i)) {
            list1[num1] = i;
            num1++;
        }
    }
    if (GWTeamFGet() && num1 <= 3 && partnerNo >= 0) {
        for (i = 1; i < MBMasuNumGet(); i++) {
            if (MBCapsuleImageTypeGet((s16)i) == 1 && partnerNo == MBCapsuleMasuPlayerGet((s16)i)) {
                list1[num1] = i;
                num1++;
            }
        }
    }
    list2 = MBCapsuleMalloc(work->objWork, 0x100);
    memset(list2, 0, 0x100);
    for (i = 1, num2 = 0; i < MBMasuNumGet(); i++) {
        if (MBCapsuleImageTypeGet((s16)i) == 2 && playerNo == MBCapsuleMasuPlayerGet((s16)i)) {
            list2[num2] = i;
            num2++;
        }
    }
    if (GWTeamFGet() && num2 <= 3 && partnerNo >= 0) {
        for (i = 1; i < MBMasuNumGet(); i++) {
            if (MBCapsuleImageTypeGet((s16)i) == 2 && partnerNo == MBCapsuleMasuPlayerGet((s16)i)) {
                list2[num2] = i;
                num2++;
            }
        }
    }
    HuPrcVSleep();
    if (num1 <= 0 && num2 <= 0) {
        MBAudFXPlay(0x346);
        MBWinCreate(1, 0x1A000E, 4);
        MBTopWinWait();
    } else {
        if (num1 >= 2) {
            for (i = 0; i < num1; i++) {
                j = i;
                m = MBRandMod(num1);
                tmp = list1[j];
                list1[j] = list1[m];
                list1[m] = tmp;
            }
        }
        if (num2 >= 2) {
            for (i = 0; i < num2; i++) {
                j = i;
                m = MBRandMod(num2);
                tmp = list2[j];
                list2[j] = list2[m];
                list2[m] = tmp;
            }
        }
        all = MBCapsuleMalloc(work->objWork, 0x200);
        memset(all, 0, 0x200);
        numAll = 0;
        for (i = 0; i < num1; i++) {
            all[numAll] = list1[i];
            numAll++;
        }
        for (i = 0; i < num2; i++) {
            all[numAll] = list2[i];
            numAll++;
        }
        MBMotionShiftSet((s16)modelId, 2, 0.0f, 8.0f, 0);
        while (MBMotionShiftIDGet((s16)modelId) != -1) {
            HuPrcVSleep();
        }
        KameckBukuroModeInc(bukuro);
        for (i = 1; (u32)i <= 105; i++) {
            t = (float)i / 105.0f;
            MBModelRotSet((s16)modelId, 0.0f, 360.0 * sin((M_PI * (90.0f * t)) / 180.0), 0.0f);
            HuPrcVSleep();
        }
        while (!MBMotionEndCheck((s16)modelId)) {
            HuPrcVSleep();
        }
        KameckBukuroEffOn(bukuro);
        MBAudFXPlay(0x449);
        MBCapsuleModelMotionSet(modelId, 0, 3, 1, 0, 0x40000001, 1, 1);
        while (MBMotionTimeGet((s16)modelId) < MBMotionMaxTimeGet((s16)modelId) / 2.0f
            || MBMotionShiftIDGet((s16)modelId) != -1) {
            HuPrcVSleep();
        }
        HuPrcSleep(30);
        MBWipeDissolveFadeOutTime(1);
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, FALSE);
        }
        for (k = 0; k < numAll && k < 3; k++) {
            launchMasu = all[k];
            camOfs.x = camOfs.z = 0.0f;
            camOfs.y = 100.0f;
            MBCameraMasuViewSet((s16)launchMasu, 0, &camOfs, -1.0f, -1.0f, -1);
            MBCameraMotionWait();
            MBModelDispSet((s16)modelId, FALSE);
            MBWipeDissolveFadeIn();
            MBMasuPosGet((s16)launchMasu, &camOfs);
            MBCapsuleLaunchCreate(&camOfs, &camOfs, &camOfs, targetNo, launchMasu,
                MBCapsuleValueMasuIdGet(MBMasuCapsuleGet((s16)launchMasu)), 1, 1.0f);
            HuPrcSleep(30);
            MBWipeDissolveFadeOutTime(1);
        }
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, TRUE);
        }
        camOfs.x = camOfs.z = 0.0f;
        camOfs.y = 100.0f;
        MBCameraMasuViewSet((s16)masuId, 0, &camOfs, -1.0f, -1.0f, -1);
        MBCameraMotionWait();
        MBMasuPosGet((s16)masuId, &masuPos);
        pos.x = masuPos.x;
        pos.y = 200.0f + masuPos.y;
        pos.z = -150.0f + masuPos.z;
        MBModelPosSetV((s16)modelId, &pos);
        MBModelRotSet((s16)modelId, 0.0f, 0.0f, 0.0f);
        MBModelDispSet((s16)modelId, TRUE);
        MBWipeDissolveFadeIn();
        MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
        MBCapsulePlayerMotionSet(playerNo, 0, 10, 1, 0, 0x40000001, 1, 1);
        MBAudFXPlay(0x345);
        MBWinCreate(1, 0x1A000F, 4);
        if (!GWTeamFGet()) {
            MBTopWinInsertMesSet(MBPlayerNameMesGet(targetNo), 0);
        } else {
            grp2 = GwPlayer[targetNo].grp;
            MBTopWinInsertMesSet(MBPlayerTagNameMesGet(grp2), 0);
        }
        MBTopWinWait();
    }
    for (i = 1; (u32)i <= 90; i++) {
        t = (float)i / 90.0f;
        MBModelRotSet((s16)modelId, 0.0f, 1080.0f * (t * t), 0.0f);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x342);
    MBModelPosGet((s16)modelId, &pos);
    MBCapsuleDustExplodeAdd(work->explodeObj, pos);
    MBModelDispSet((s16)modelId, FALSE);
    HuPrcSleep(90);
    KameckBukuroKill(bukuro);
    HuPrcEnd();
}

void MBCapsuleKamecDestroy(void)
{
}

/* Kamek trail: four colored glows scattered around a model. */
static void KameckTrailAdd(OMOBJ *glowObj, int modelId)
{
    static GXColor colorTbl[6] = {
        { 0x7F, 0xFF, 0xFF, 0xFF }, { 0xFF, 0x7F, 0xFF, 0xFF }, { 0xFF, 0xFF, 0x7F, 0xFF },
        { 0x7F, 0x7F, 0xFF, 0xFF }, { 0x7F, 0xFF, 0x7F, 0xFF }, { 0xFF, 0x7F, 0x7F, 0xFF },
    };
    Vec modelPos;
    Vec pos;
    Vec vel;
    int glowNo;
    int i;

    MBModelPosGet((s16)modelId, &modelPos);
    for (i = 0; i < 4; i++) {
        pos.x = modelPos.x + 0.75f * (100.0f * (-0.5f + CAP_RANDF()));
        pos.y = modelPos.y + 0.75f * (100.0f * (-0.5f + CAP_RANDF()));
        pos.z = modelPos.z + 0.75f * (100.0f * (-0.5f + CAP_RANDF()));
        vel.x = vel.y = vel.z = 0.0f;
        glowNo = MBCapsuleGlowEffAdd(glowObj, pos, vel, (u32)(60.0f * (1.0f + 0.3f * CAP_RANDF())),
            100.0f * (0.15f + 0.05f * CAP_RANDF()), 0.05f + 0.02f * CAP_RANDF(), 0.08166666f, colorTbl[MBRandMod(6)]);
        MBCapsuleKinokoGlowEffTimeSet(glowObj, glowNo, 1, 90);
    }
}

static OMOBJ *KameckBukuroCreate(CAPSULEWORK *work, int modelId)
{
    OMOBJ *obj;
    KAMECKBUKURO *bukuro;
    HU3D_MODEL *model;
    void *mem;
    HSF_DATA *hsf;
    HSF_MATERIAL *material;
    float tpLvl;
    int i;
    int j;

    obj = omAddObjEx(MBObjMan, 0x8000, 16, 0, -1, KameckBukuroUpdate);
    obj->stat |= 0x100;
    mem = HuMemDirectMallocNum(0, sizeof(KAMECKBUKURO), 0x10000000);
    obj->data = mem;
    bukuro = mem;
    memset(bukuro, 0, sizeof(KAMECKBUKURO));
    bukuro->modelId = modelId;
    bukuro->mode = 0;
    bukuro->posIdx = 0;
    bukuro->effOn = 0;
    bukuro->effDone = 0;
    bukuro->unk18 = 0;
    bukuro->work = work;
    for (i = 0; i < 16; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x12001C, 0x10000000, 2));
        Hu3DModelCameraSet(obj->mdlId[i], 1);
        Hu3DModelAttrSet(obj->mdlId[i], 0x40000001);
        tpLvl = 0.25f * ((float)(16 - i) / 16.0f);
        Hu3DModelTPLvlSet(obj->mdlId[i], tpLvl);
        Hu3DModelLayerSet(obj->mdlId[i], 3);
        Hu3DModelAttrSet(obj->mdlId[i], 1);
        Hu3DModelScaleSet(obj->mdlId[i], 1.2f, 1.2f, 1.2f);
        Hu3DMotionTimeSet(obj->mdlId[i], Hu3DMotionMaxTimeGet(obj->mdlId[i]) - 0.35f * (float)i);
        model = &Hu3DData[obj->mdlId[i]];
        hsf = model->hsf;
        material = hsf->material;
        for (j = 0; j < hsf->materialNum; j++, material++) {
            material->flags |= 0x10;
        }
        bukuro->tpLvl[i] = tpLvl;
    }
    return obj;
}

static void KameckBukuroUpdate(OMOBJ *obj)
{
    static char kameckHookName[12] = "itemhook_T";
    KAMECKBUKURO *bukuro = obj->data;
    CAPSULEWORK *work = bukuro->work;
    BOOL allDone = FALSE;
    Vec hookPos;
    Vec pos;
    Vec vel;
    GXColor color;
    Mtx hookMtx;
    float t;
    float angle;
    float speed;
    int i;
    int j;
    int head;

    if (bukuro->mode >= 5 || obj->work[3] != 0 || MBKillCheck()) {
        for (i = 0; i < obj->mdlcnt; i++) {
            if (obj->mdlId[i] != -1) {
                Hu3DModelKill(obj->mdlId[i]);
            }
            obj->mdlId[i] = -1;
        }
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (!bukuro->effDone && bukuro->effOn) {
        if (MBMotionShiftIDGet((s16)bukuro->modelId) == -1 && MBMotionTimeGet((s16)bukuro->modelId) > 29.0f) {
            KAMECK_HOOKMTX(bukuro);
            hookPos.x = hookMtx[0][3];
            hookPos.y = hookMtx[1][3];
            hookPos.z = hookMtx[2][3];
            i = 0;
            angle = 0.0f;
            while (i < 192) {
                angle += 10.0f * (1.0f + CAP_RANDF());
                pos.x = hookPos.x + 25.0f * (-0.5f + CAP_RANDF());
                pos.y = hookPos.y + 25.0f * (-0.5f + CAP_RANDF());
                pos.z = 25.0f + hookPos.z;
                speed = 2.5f * (0.2f + 1.8f * CAP_RANDF());
                vel.x = speed * sin((M_PI * angle) / 180.0);
                vel.y = speed * cos((M_PI * angle) / 180.0);
                vel.z = 0.0f;
                t = CAP_RANDF();
                MBCapsuleEffColorSet(&color, MBRandMod(0x8000));
                MBCapsuleGlowEffAdd(work->glowObj, pos, vel, (int)(100.0f * (0.3f + 0.1f * CAP_RANDF())),
                    60.0f * (0.5f + CAP_RANDF()), 0.0f, 0.0f, color);
                i++;
            }
            bukuro->effDone = 1;
            bukuro->mode = 4;
        }
    }
    switch (bukuro->mode) {
    case 0:
        break;
    case 1:
        KAMECK_HOOKMTX(bukuro);
        for (i = 0; i < obj->mdlcnt; i++) {
            bukuro->pos[i].x = hookMtx[0][3];
            bukuro->pos[i].y = hookMtx[1][3];
            bukuro->pos[i].z = hookMtx[2][3];
            Hu3DModelAttrReset(obj->mdlId[i], 1);
        }
        bukuro->mode++;
        bukuro->time = 0;
        /* fallthrough */
    case 2:
        t = (float)++bukuro->time / 60.0f;
        if (t > 1.0f) {
            t = 1.0f;
        }
        KAMECK_HOOKMTX(bukuro);
        bukuro->pos[bukuro->posIdx].x = hookMtx[0][3];
        bukuro->pos[bukuro->posIdx].y = hookMtx[1][3];
        bukuro->pos[bukuro->posIdx].z = hookMtx[2][3];
        head = bukuro->posIdx;
        if (++bukuro->posIdx >= obj->mdlcnt) {
            bukuro->posIdx = 0;
        }
        for (i = 0; i < obj->mdlcnt; i++) {
            j = head - i;
            if (j < 0) {
                j += obj->mdlcnt;
            }
            Hu3DModelPosSet(obj->mdlId[i], bukuro->pos[j].x, bukuro->pos[j].y, bukuro->pos[j].z);
            Hu3DModelTPLvlSet(obj->mdlId[i], bukuro->tpLvl[i] * t);
        }
        if (t >= 1.0f) {
            bukuro->mode++;
        }
        break;
    case 3:
        KAMECK_HOOKMTX(bukuro);
        bukuro->pos[bukuro->posIdx].x = hookMtx[0][3];
        bukuro->pos[bukuro->posIdx].y = hookMtx[1][3];
        bukuro->pos[bukuro->posIdx].z = hookMtx[2][3];
        head = bukuro->posIdx;
        if (++bukuro->posIdx >= obj->mdlcnt) {
            bukuro->posIdx = 0;
        }
        for (i = 0; i < obj->mdlcnt; i++) {
            j = head - i;
            if (j < 0) {
                j += obj->mdlcnt;
            }
            Hu3DModelPosSet(obj->mdlId[i], bukuro->pos[j].x, bukuro->pos[j].y, bukuro->pos[j].z);
        }
        break;
    case 4:
        KAMECK_HOOKMTX(bukuro);
        bukuro->pos[bukuro->posIdx].x = hookMtx[0][3];
        bukuro->pos[bukuro->posIdx].y = hookMtx[1][3];
        bukuro->pos[bukuro->posIdx].z = hookMtx[2][3];
        head = bukuro->posIdx;
        if (++bukuro->posIdx >= obj->mdlcnt) {
            bukuro->posIdx = 0;
        }
        allDone = TRUE;
        for (i = 0; i < obj->mdlcnt; i++) {
            j = head - i;
            if (j < 0) {
                j += obj->mdlcnt;
            }
            if ((bukuro->tpLvl[i] *= 0.9f) < 0.01f) {
                bukuro->tpLvl[i] = 0.0f;
            } else {
                allDone = FALSE;
            }
            Hu3DModelPosSet(obj->mdlId[i], bukuro->pos[j].x, bukuro->pos[j].y, bukuro->pos[j].z);
            Hu3DModelTPLvlSet(obj->mdlId[i], bukuro->tpLvl[i]);
        }
        if (allDone) {
            for (i = 0; i < obj->mdlcnt; i++) {
                Hu3DModelAttrSet(obj->mdlId[i], 1);
                t = 0.25f * ((float)(16 - i) / 16.0f);
                Hu3DModelTPLvlSet(obj->mdlId[i], t);
                bukuro->tpLvl[i] = t;
            }
            bukuro->mode = 0;
            bukuro->posIdx = 0;
            bukuro->effOn = 0;
            bukuro->effDone = 0;
            bukuro->unk18 = 0;
        }
        break;
    default:
        obj->work[3] = 1;
        break;
    }
}

static void KameckBukuroModeInc(OMOBJ *obj)
{
    KAMECKBUKURO *bukuro = obj->data;

    if (bukuro->mode < 4) {
        bukuro->mode = bukuro->mode + 1;
    }
}

static void KameckBukuroEffOn(OMOBJ *obj)
{
    KAMECKBUKURO *bukuro = obj->data;

    bukuro->effOn = 1;
}

static void KameckBukuroKill(OMOBJ *obj)
{
    KAMECKBUKURO *bukuro = obj->data;

    obj->work[3] = 1;
}

/* Koopa Kid capsule: shoots sparkles, then throws one of the player's usable capsules to a free space. */
void MBCapsuleKokameck(void)
{
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    KOKAMECKPICK list[5];
    int motTbl[8];
    Vec modelPos;
    Vec masuPos;
    Vec pos;
    Vec vel;
    Vec shootRot;
    Vec shootRotVel;
    Vec throwSrc;
    Vec throwChk;
    Vec throwDst;
    KOKAMECKPICK swap;
    KOKAMECKPICK *listPtr;
    GXColor color;
    int throwState;
    float c;
    float s;
    float t;
    float a1;
    float u;
    float a2;
    int playerNo;
    int targetNo;
    int masuId;
    int modelId;
    int num;
    OMOBJ *capObj;
    int i;
    int j;
    int a;
    int b;
    int capNo;
    int place;

    MBCapsuleReadyWait(work);
    work->glowObj = MBCapsuleGlowEffCreate();
    work->shootObj = MBCapsuleShootEffCreate2();
    playerNo = work->playerNo;
    masuId = GwPlayer[playerNo].masuId;
    targetNo = work->targetNo;
    MBMasuPosGet((s16)masuId, &masuPos);
    motTbl[0] = 0x12000D;
    motTbl[1] = 0x12000E;
    motTbl[2] = 0x12000F;
    motTbl[3] = 0x120010;
    motTbl[4] = -1;
    modelId = MBCapsuleModelCreate(work->objWork, 0x12000C, motTbl, 0, 2, 0);
    MBMotionSet((s16)modelId, 1, 0x40000001);
    MBModelDispSet((s16)modelId, FALSE);
    modelPos.x = masuPos.x;
    modelPos.y = 200.0f + masuPos.y;
    modelPos.z = -150.0f + masuPos.z;
    MBModelPosSetV((s16)modelId, &modelPos);
    pos = modelPos;
    pos.y += 70.0f;
    MBCapsuleShootEffTransformSet(work->shootObj, &pos, NULL, NULL);
    for (i = 0; (u32)i < 60; i++) {
        t = (float)i / 60.0f;
        s = sin((M_PI * (90.0f * t)) / 180.0);
        c = cos((M_PI * (90.0f * t)) / 180.0);
        for (j = 0; j < 5; j++) {
            pos.x = pos.y = pos.z = 0.0f;
            shootRot.x = 360.0f * CAP_RANDF();
            shootRot.y = 360.0f * CAP_RANDF();
            shootRot.z = 360.0f * CAP_RANDF();
            shootRotVel.x = 360.0f * (-0.5f + CAP_RANDF());
            shootRotVel.y = 360.0f * (-0.5f + CAP_RANDF());
            shootRotVel.z = 360.0f * (-0.5f + CAP_RANDF());
            MBCapsuleShootEffAdd(work->shootObj, &pos, &shootRot, &shootRotVel,
                100.0f * c * (1.5f + CAP_RANDF()), (25.0f * s * (1.0f + 0.5f * CAP_RANDF())), ((int)(20.0f + 10.0f * CAP_RANDF())));
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 0x100; i++) {
        pos.x = modelPos.x + 75.0f * (-0.5f + CAP_RANDF());
        pos.y = 70.0f + (modelPos.y + 75.0f * (-0.5f + CAP_RANDF()));
        pos.z = 30.000002f + modelPos.z;
        a1 = 180.0f * (-0.5f + CAP_RANDF());
        a2 = 180.0f * (-0.5f + CAP_RANDF());
        s = 5.0f * (0.5f + CAP_RANDF());
        vel.x = s * (MBSinDeg(a2) * MBSinDeg(a1));
        vel.y = s * MBCosDeg(a1);
        vel.z = s * (MBCosDeg(a2) * MBSinDeg(a1));
        MBCapsuleEffColorSet(&color, MBRandMod(0x8000));
        MBCapsuleGlowEffAdd(work->glowObj, pos, vel, (u32)(60.0f * (1.0f + 0.5f * CAP_RANDF())),
            100.0f * (0.3f + 0.2f * CAP_RANDF()), 5.0f * (-0.5f + CAP_RANDF()), 0.0f, color);
        if (i == 0x80) {
            HuPrcVSleep();
        }
    }
    MBModelDispSet((s16)modelId, TRUE);
    for (i = 1; (u32)i <= 45; i++) {
        t = (float)i / 45.0f;
        s = sin((M_PI * (90.0f * t)) / 180.0);
        u = 1.0f - t;
        MBModelRotSet((s16)modelId, 0.0f, 720.0f * (-u * u), 0.0f);
        MBModelScaleSet((s16)modelId, s, 1.0f, s);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    MBAudFXPlay(0x329);
    MBWinCreate(1, 0x1A0010, 5);
    MBTopWinWait();
    listPtr = list;
    for (i = 0, num = 0; i < MBPlayerCapsuleNumGet(playerNo); i++) {
        capNo = MBPlayerCapsuleGet(playerNo, i);
        if (MBCapsuleUseModeGet(capNo) == 1 || MBCapsuleUseModeGet(capNo) == 2) {
            list[num].capsuleNo = capNo;
            list[num].idx = i;
            num++;
        }
    }
    if (num <= 0) {
        for (i = 0; i < MBPlayerCapsuleNumGet(playerNo); i++) {
            list[num].capsuleNo = capNo;
            list[num].idx = i;
            num++;
        }
    }
    if (num > 0) {
        for (i = 0; i < num * 10; i++) {
            a = i % num;
            b = MBRandMod(num);
            swap = list[a];
            list[a] = list[b];
            list[b] = swap;
        }
    }
    if (num <= 0) {
        MBCapsulePlayerMotShiftSet(modelId, 2, 0, 1);
        MBModelAttrSet((s16)modelId, 0x40000004);
        while (MBMotionTimeGet((s16)modelId) > 0.0f) {
            HuPrcVSleep();
        }
        MBMotionShiftSet((s16)modelId, 1, 0.0f, 8.0f, 0x40000001);
        MBAudFXPlay(0x32A);
        MBWinCreate(1, 0x1A0011, 5);
        MBTopWinWait();
    } else {
        MBCapsulePlayerMotShiftSet(modelId, 2, 0, 1);
        MBMotionShiftSet((s16)modelId, 3, 0.0f, 8.0f, 0x40000001);
        capNo = list[0].capsuleNo;
        MBPlayerCapsuleRemove(playerNo, list[0].idx);
        capObj = KokameckCapsuleCreate(playerNo, capNo);
        HuPrcSleep(90);
        if (MBCapsuleUseModeGet((s16)capNo) != 1 && MBCapsuleUseModeGet((s16)capNo) != 2) {
            MBMotionShiftSet((s16)modelId, 1, 0.0f, 10.0f, 0x40000001);
            MBAudFXPlay(0x329);
            MBWinCreate(1, 0x1A0013, 5);
            MBTopWinInsertMesSet(MBCapsuleUseMesGet(capNo), 0);
            MBTopWinWait();
            MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
            MBCapsulePlayerMotionSet(playerNo, 0, 10, 1, 0, 0x40000001, 1, 1);
            KokameckCapsuleModeSet(capObj, 3);
            HuPrcSleep(60);
            MBAudFXPlay(0x329);
            MBWinCreate(1, 0x1A0015, 5);
            MBTopWinWait();
        } else {
            MBAudFXPlay(0x329);
            if (!GWTeamFGet()) {
                MBWinCreate(1, 0x1A0012, 5);
                MBTopWinInsertMesSet(MBCapsuleUseMesGet(capNo), 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(targetNo), 1);
            } else {
                MBWinCreate(1, 0x1A0012, 5);
                MBTopWinInsertMesSet(MBCapsuleUseMesGet(capNo), 0);
                MBTopWinInsertMesSet(MBPlayerTagNameMesGet(MBPlayerGrpGet(targetNo)), 1);
            }
            MBTopWinWait();
            if ((place = MBCapsulePlace(targetNo, -1)) == -1) {
                MBMotionShiftSet((s16)modelId, 1, 0.0f, 10.0f, 0x40000001);
                MBWinCreate(1, 0x1A0014, 5);
                MBTopWinInsertMesSet(MBCapsuleUseMesGet(capNo), 0);
                MBTopWinWait();
                MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
                MBCapsulePlayerMotionSet(playerNo, 0, 10, 1, 0, 0x40000001, 1, 1);
                KokameckCapsuleModeSet(capObj, 3);
                HuPrcSleep(60);
            } else {
                MBMasuPosGet((s16)masuId, &throwSrc);
                throwSrc.y += 700.0f;
                MBMasuPosGet((s16)place, &throwDst);
                MBCapsuleThrowEffCreate(&throwSrc, &throwDst, -1.0f);
                KokameckCapsuleModeSet(capObj, 2);
                HuPrcSleep(90);
                MBWipeDissolveFadeOut();
                MBModelDispSet((s16)modelId, FALSE);
                for (i = 0; i < MBPlayerNum; i++) {
                    MBPlayerDispSet(i, FALSE);
                }
                while (MBCapsuleThrowEffCheck(&throwChk, &throwState)) {
                    MBCapsuleLandCreate2(targetNo, place, capNo, 0, 0, &modelPos);
                }
                MBModelDispSet((s16)modelId, TRUE);
                MBMotionSet((s16)modelId, 4, 0x40000001);
                for (i = 0; i < MBPlayerNum; i++) {
                    MBPlayerDispSet(i, TRUE);
                }
                MBCameraViewWarp(playerNo, 0);
                MBCameraMotionWait();
                MBWipeDissolveFadeIn();
                MBAudFXPlay(0x329);
                MBWinCreate(1, 0x1A0015, 5);
                MBTopWinWait();
                MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
                MBCapsulePlayerMotionSet(playerNo, 0, 10, 1, 0, 0x40000001, 1, 1);
                HuPrcSleep(75);
            }
        }
    }
    for (i = 1; (u32)i <= 60; i++) {
        t = (float)i / 60.0f;
        modelPos.x = masuPos.x;
        modelPos.y = 200.0f + masuPos.y + 500.0 * cos((M_PI * (90.0f * (1.0f - t))) / 180.0);
        modelPos.z = -150.0f + masuPos.z;
        MBModelPosSetV((s16)modelId, &modelPos);
        HuPrcVSleep();
    }
    HuPrcEnd();
}

void MBCapsuleKokameckDestroy(void)
{
}

static OMOBJ *KokameckCapsuleCreate(int playerNo, int capsuleNo)
{
    OMOBJ *obj;
    KOKAMECKCAPSULE *capsule;
    void *mem;

    obj = omAddObjEx(MBObjMan, 0x8000, 0, 0, -1, KokameckCapsuleUpdate);
    mem = HuMemDirectMallocNum(0, 0x20, 0x10000000);
    capsule = mem;
    obj->data = capsule;
    memset(capsule, 0, 0x20);
    capsule->playerNo = playerNo;
    capsule->capsuleNo = capsuleNo;
    capsule->time = 0;
    capsule->mode = 0;
    MBPlayerPosGet(playerNo, &capsule->pos);
    capsule->modelId = MBCapsuleMdlCreate(capsuleNo, 0);
    MBModelLayerSet(capsule->modelId, 4);
    MBModelPosSetV(capsule->modelId, &capsule->pos);
    MBModelScaleSet(capsule->modelId, 0.001f, 0.001f, 0.001f);
    return obj;
}

static void KokameckCapsuleUpdate(OMOBJ *obj)
{
    KOKAMECKCAPSULE *capsule = obj->data;
    Vec playerPos;
    Vec goalPos;
    float t;
    float scale;

    if (obj->work[3] != 0 || MBKillCheck()) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (capsule->mode) {
    case 0:
        t = (float)++capsule->time / 60.0f;
        scale = sin((M_PI * (90.0f * t)) / 180.0);
        MBPlayerPosGet(capsule->playerNo, &playerPos);
        playerPos.y += 100.0f;
        goalPos = playerPos;
        goalPos.y += 150.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0), &playerPos, &goalPos, &capsule->pos);
        MBModelPosSetV(capsule->modelId, &capsule->pos);
        MBModelScaleSet(capsule->modelId, scale, scale, scale);
        if (t >= 1.0f) {
            capsule->time = 0;
            capsule->mode++;
        }
        break;
    case 1:
        MBPlayerPosGet(capsule->playerNo, &playerPos);
        playerPos.y += 250.0f;
        playerPos.y += 0.1f * (100.0 * sin((M_PI * (capsule->time += 2)) / 180.0));
        capsule->pos = playerPos;
        MBModelPosSetV(capsule->modelId, &capsule->pos);
        break;
    case 2:
        t = (float)++capsule->time / 60.0f;
        capsule->pos.y += 0.01666666753590107 * (1000.0 * sin((M_PI * (90.0f * t)) / 180.0));
        MBModelPosSetV(capsule->modelId, &capsule->pos);
        if (t >= 1.0f) {
            capsule->time = 0;
            capsule->mode = 4;
        }
        break;
    case 3:
        t = (float)++capsule->time / 30.0f;
        scale = cos((M_PI * (90.0f * t)) / 180.0);
        MBModelScaleSet(capsule->modelId, scale, scale, scale);
        if (t >= 1.0f) {
            capsule->time = 0;
            capsule->mode = 4;
        }
        break;
    case 4:
        MBCapsuleMdlKill(capsule->modelId);
        capsule->modelId = -1;
        obj->work[3] = 1;
        break;
    }
}

static void KokameckCapsuleModeSet(OMOBJ *obj, int mode)
{
    KOKAMECKCAPSULE *capsule = obj->data;

    capsule->mode = mode;
    capsule->time = 0;
}

/* Throwman capsule: snow falls, a hammer-like block drops on the player and capsules are lost. */
void MBCapsuleThrowman(void)
{
    static s32 commonMotTbl[] = { 20, 26, 14, 11, -1 };
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    HU3D_MODEL *model;
    Vec playerPos;
    Vec pos;
    Vec vel;
    Vec masuPos;
    Vec snowPos;
    float t;
    float alpha;
    int soundId;
    float sinVal;
    int playerNo;
    int masuId;
    int blockId;
    int modelId;
    int i;

    MBCapsuleReadyWait(work);
    work->explodeObj = MBCapsuleExplodeEffCreate();
    work->snowObj = MBCapsuleSnowEffCreate();
    work->loseObj = MBCapsuleLoseEffCreate();
    playerNo = work->playerNo;
    masuId = GwPlayer[playerNo].masuId;
    MBMasuPosGet((s16)masuId, &masuPos);
    for (i = 0; commonMotTbl[i] >= 0; i++) {
        MBPlayerCommonMotionCreate(playerNo, commonMotTbl[i]);
        HuPrcVSleep();
    }
    soundId = MBAudFXPlay(0x44A);
    for (i = 0; (float)i < 120.0f; i++) {
        if ((i & 3) == 0) {
            snowPos.x = masuPos.x + 200.0f * (CAP_RANDF() - 0.5f);
            snowPos.y = masuPos.y + 600.0f * (1.0f + 0.2f * CAP_RANDF());
            snowPos.z = masuPos.z + 200.0f * (CAP_RANDF() - 0.5f);
            MBCapsuleSnowEffAdd(work->snowObj, &snowPos, 60.0f * (3.5f + CAP_RANDF()));
        }
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 20, 0.0f, 8.0f, 0);
    modelId = MBModelIDGet(MBPlayerModelGet(playerNo));
    model = &Hu3DData[modelId];
    model->motShiftWork.speed = 3.0f;
    i = 0;
    do {
        HuPrcVSleep();
        i++;
        if ((i & 3) == 0) {
            snowPos.x = masuPos.x + 200.0f * (CAP_RANDF() - 0.5f);
            snowPos.y = masuPos.y + 600.0f * (1.0f + 0.2f * CAP_RANDF());
            snowPos.z = masuPos.z + 200.0f * (CAP_RANDF() - 0.5f);
            MBCapsuleSnowEffAdd(work->snowObj, &snowPos, 60.0f * (3.5f + CAP_RANDF()));
        }
    } while (!MBCapsulePlayerMotShiftCheck(playerNo) || !MBPlayerMotionEndCheck(playerNo));
    MBPlayerMotionShiftSet(playerNo, 26, 0.0f, 8.0f, 0);
    blockId = MBCapsuleModelCreate(work->objWork, 0x120016, 0, 0, 2, 0);
    pos = masuPos;
    pos.y += 800.0f;
    MBModelPosSetV((s16)blockId, &pos);
    MBModelLayerSet((s16)blockId, 5);
    vel.x = vel.y = vel.z = 0.0f;
    do {
        HuPrcVSleep();
        MBPlayerPosGet(playerNo, &playerPos);
        PSVECAdd(&pos, &vel, &pos);
        vel.y -= 2.4500003f;
        MBModelPosSetV((s16)blockId, &pos);
    } while (pos.y > playerPos.y);
    pos.y = 10.0f + playerPos.y;
    MBModelPosSetV((s16)blockId, &pos);
    MBAudFXPlay(0x331);
    MBCapsuleDustHeavyAdd(work->explodeObj, playerPos);
    omVibrate((s16)playerNo, 20, 7, 3);
    MBPlayerMotionSet(playerNo, 14, 0);
    MBPlayerMotionSpeedSet(playerNo, 0.0f);
    MBPlayerMotionTimeSet(playerNo, 20.0f);
    MBCapsulePlayerShockSet(playerNo);
    if (MBPlayerCapsuleNumGet(playerNo) > 0) {
        MBCapsuleLoseEffAdd(work->loseObj, playerNo, MBPlayerCapsuleMaxGet(), 100.0f);
        for (i = 0; i < MBPlayerCapsuleMaxGet(); i++) {
            MBPlayerCapsuleRemove(playerNo, 0);
        }
        do {
            HuPrcVSleep();
        } while (MBCapsuleLoseEffNumGet(work->loseObj) > 0);
        HuPrcSleep(60);
        MBWinCreate(1, 0x1A0016, -1);
        MBTopWinWait();
    } else {
        HuPrcSleep(60);
    }
    omVibrate((s16)work->playerNo, 120, 4, 4);
    for (i = 0; (u32)i < 120; i++) {
        t = (float)i / 120.0f;
        sinVal = sin((M_PI * (90.0f * t)) / 180.0);
        if (t < 0.5f) {
            alpha = 0.0f;
        } else {
            alpha = 2.0f * (t - 0.5f);
        }
        MBModelScaleSet((s16)blockId, 1.0f + t, 1.0f - t, 1.0f + t);
        MBModelAlphaSet((s16)blockId, 255.0f * (1.0f - alpha));
        HuPrcVSleep();
    }
    MBPlayerMotionSpeedSet(playerNo, 1.0f);
    do {
        HuPrcVSleep();
    } while (!MBPlayerMotionEndCheck(playerNo));
    MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(60);
    MBCapsulePlayerMotShiftWait(playerNo, 1, 0x40000001, 1);
    for (i = 0; commonMotTbl[i] >= 0; i++) {
        MBPlayerCommonMotionKill(playerNo, commonMotTbl[i]);
    }
    HuPrcEnd();
}

void MBCapsuleThrowmanDestroy(void)
{
}

/* Boo capsule: Boo appears, floats to the player and steals a star (or up to 50 coins when the player has none). */
void MBCapsuleTeresa(void)
{
    static s32 commonMotTbl[] = { 20, 25, 11, 13, -1 };
    static s32 playerMotTbl[] = { 0xB0001C, 0xB0001A, 0xAA003C, -1 };
    static int teresaMotTbl[] = { 0x12001E, 0x12001F, 0x120020, -1 };
    static float yOfsTbl[12] = { 200.0f, 200.0f, 170.0f, 200.0f, 200.0f, 170.0f, 200.0f, 100.0f, 180.0f, 100.0f,
        200.0f, 150.0f };
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    Vec savePos[2]; /* target's and partner's positions, restored afterwards */
    char buf[0x20];
    Vec masuPos;
    Vec setPos;
    Vec pos;
    Vec from;
    Vec to;
    Vec modelPos;
    int playerMotId[3];
    float t;
    int coinLoss;
    int playerNo;
    int targetNo;
    int masuId;
    int modelId;
    int otherNo;
    int targetMasuId;
    int grp;
    int i;
    int k;
    int starF;

    coinLoss = starF = 0;
    playerNo = work->playerNo;
    masuId = GwPlayer[playerNo].masuId;
    MBMasuPosGet((s16)masuId, &masuPos);
    targetNo = work->targetNo;
    targetMasuId = GwPlayer[targetNo].masuId;
    for (i = 0; commonMotTbl[i] >= 0; i++) {
        MBPlayerCommonMotionCreate(playerNo, commonMotTbl[i]);
        HuPrcVSleep();
    }
    for (i = 0; playerMotTbl[i] >= 0; i++) {
        playerMotId[i] = MBPlayerMotionCreate(playerNo, playerMotTbl[i]);
        HuPrcVSleep();
    }
    modelId = MBCapsuleModelCreate(work->objWork, 0x12001D, teresaMotTbl, 0, 2, 0);
    MBMotionSet((s16)modelId, 1, 0x40000001);
    MBModelScaleSet((s16)modelId, 2.0f, 2.0f, 2.0f);
    MBModelDispSet((s16)modelId, FALSE);
    TeresaModelCreate(modelId);
    MBModelLayerSet((s16)modelId, 4);
    MBPlayerRotateStart(playerNo, 0, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 20, 0.0f, 8.0f, 0);
    HuPrcSleep(60);
    MBPlayerPosGet(playerNo, &pos);
    pos.y += 200.0f;
    pos.z -= 150.0f;
    MBModelPosSetV((s16)modelId, &pos);
    MBModelDispSet((s16)modelId, TRUE);
    for (i = 1; (u32)i <= 60; i++) {
        t = (float)i / 60.0f;
        TeresaModelTPLvlSet(255.0 * sin((M_PI * (90.0f * t)) / 180.0));
        MBModelRotSet((s16)modelId, 0.0f, 720.0 * sin((M_PI * (90.0f * t)) / 180.0), 0.0f);
        HuPrcVSleep();
    }
    MBPlayerRotateStart(playerNo, 180, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBCapsulePlayerMotionSet(playerNo, 0, 4, 1, 0, 0x40000001, 1, 1);
    MBAudFXPlay(0x31B);
    MBWinCreate(1, 0x1A001F, 0x19);
    MBTopWinWait();
    if (MBPlayerStarGet(playerNo) <= 0) {
        MBWinCreate(1, 0x1A0020, 0x19);
        MBTopWinWait();
        coinLoss = ((GwSystem.turnNo - 1) / 10 + 1) * 10 + MBRandMod(10);
        if (coinLoss > 50) {
            coinLoss = 50;
        }
        if (coinLoss > MBPlayerCoinGet(playerNo)) {
            coinLoss = MBPlayerCoinGet(playerNo);
        }
    }
    MBModelPosGet((s16)modelId, &from);
    MBPlayerPosGet(playerNo, &to);
    to.y += yOfsTbl[GwPlayer[playerNo].charNo];
    MBPlayerPosGet(playerNo, &modelPos);
    modelPos.y += 300.0f;
    MBAudFXPlay(0x31B);
    MBPlayerMotionShiftSet(playerNo, playerMotId[0], 0.0f, 8.0f, 0x40000001);
    MBMotionShiftSet((s16)modelId, 2, 0.0f, 8.0f, 0x40000001);
    for (i = 1; (u32)i <= 60; i++) {
        t = (float)i / 60.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0), &from, &to, &pos);
        MBModelPosSetV((s16)modelId, &pos);
        TeresaModelTPLvlSet(127.0 + 127.0 * cos((M_PI * (90.0f * t)) / 180.0));
        if (t <= 0.5f) {
            MBPlayerRotSet(playerNo, 0.0f, 180.0f - 360.0f * t, 0.0f);
            if ((float)(i + 1) / 60.0f > 0.5f) {
                omVibrate((s16)playerNo, 72, 4, 4);
                MBCapsulePlayerMotionSet(playerNo, 0, playerMotId[1], playerMotId[2], 0, 0x40000001, 1, 1);
            }
        }
        HuPrcVSleep();
    }
    HuPrcSleep(45);
    for (k = 0; k < 3; k++) {
        MBMotionShiftSet((s16)modelId, 1, 0.0f, 8.0f, 0x40000001);
        for (i = 1; (u32)i <= 30; i++) {
            t = (float)i / 30.0f;
            MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0), &to, &modelPos, &pos);
            MBModelPosSetV((s16)modelId, &pos);
            TeresaModelTPLvlSet(127.0 + 127.0 * sin((M_PI * (90.0f * t)) / 180.0));
            HuPrcVSleep();
        }
        if (k < 2) {
            MBCapsulePlayerMotionSet(playerNo, 0, playerMotId[1], playerMotId[2], 0, 0x40000001, 1, 1);
        } else {
            MBCapsulePlayerMotionSet(playerNo, 0, playerMotId[1], 11, 0, 0x40000001, 1, 1);
        }
        omVibrate((s16)playerNo, 72, 4, 4);
        MBAudFXPlay(0x31B);
        MBMotionShiftSet((s16)modelId, 2, 0.0f, 8.0f, 0x40000001);
        for (i = 1; (u32)i <= 30; i++) {
            t = (float)i / 30.0f;
            MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0), &modelPos, &to, &pos);
            MBModelPosSetV((s16)modelId, &pos);
            TeresaModelTPLvlSet(127.0 + 127.0 * cos((M_PI * (90.0f * t)) / 180.0));
            HuPrcVSleep();
        }
        HuPrcSleep(45);
    }
    if (MBPlayerStarGet(playerNo) > 0) {
        MBCoinAddProcExec(1, playerNo, -1, -1, 1, 1, 0, 0);
        starF = 1;
    } else if (coinLoss > 0) {
        MBCoinAddProcExec(0, playerNo, -coinLoss, -1, 1, 1, 1, 0);
    }
    MBMotionShiftSet((s16)modelId, 1, 0.0f, 8.0f, 0x40000001);
    for (i = 1; (u32)i <= 30; i++) {
        t = (float)i / 30.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0), &to, &modelPos, &pos);
        MBModelPosSetV((s16)modelId, &pos);
        TeresaModelTPLvlSet(127.0 + 127.0 * sin((M_PI * (90.0f * t)) / 180.0));
        HuPrcVSleep();
    }
    for (i = 1; (u32)i <= 90; i++) {
        t = (float)i / 90.0f;
        MBModelRotSet((s16)modelId, 0.0f, 720.0 * cos((M_PI * (90.0f * t)) / 180.0), 0.0f);
        TeresaModelTPLvlSet(255.0 * cos((M_PI * (90.0f * t)) / 180.0));
        HuPrcVSleep();
    }
    MBModelDispSet((s16)modelId, FALSE);
    MBWipeDissolveFadeOut();
    MBCameraPlayerViewNextSnapSet(targetNo, 0);
    MBCameraMotionWait();
    MBPlayerMotionSet(playerNo, 1, 0x40000001);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    otherNo = (s16)MBPlayerOtherGet(targetNo);
    if (otherNo < 0) {
        MBPlayerPosGet(targetNo, &savePos[0]);
        MBPlayerPosFixSnapSet(targetNo, FALSE);
        MBCapsulePlayerPosSet(work->objWork, targetNo, GwPlayer[targetNo].masuId, NULL);
        MBPlayerDispSet(targetNo, TRUE);
    } else {
        MBPlayerPosGet(targetNo, &savePos[0]);
        MBPlayerPosFixSnapSet(targetNo, FALSE);
        setPos.y = setPos.z = 0.0f;
        setPos.x = -65.0f;
        MBCapsulePlayerPosSet(work->objWork, targetNo, GwPlayer[targetNo].masuId, &setPos);
        MBPlayerDispSet(targetNo, TRUE);
        MBPlayerPosGet(otherNo, &savePos[1]);
        MBPlayerPosFixSnapSet(otherNo, FALSE);
        setPos.y = setPos.z = 0.0f;
        setPos.x = 65.0f;
        MBCapsulePlayerPosSet(work->objWork, otherNo, GwPlayer[otherNo].masuId, &setPos);
        MBPlayerDispSet(otherNo, TRUE);
    }
    MBWipeDissolveFadeIn();
    MBMasuPosGet(GwPlayer[targetNo].masuId, &pos);
    pos.y += 200.0f;
    pos.z -= 150.0f;
    MBModelPosSetV((s16)modelId, &pos);
    MBModelDispSet((s16)modelId, TRUE);
    for (i = 1; (u32)i <= 60; i++) {
        t = (float)i / 60.0f;
        TeresaModelTPLvlSet(255.0 * sin((M_PI * (90.0f * t)) / 180.0));
        MBModelRotSet((s16)modelId, 0.0f, 720.0 * sin((M_PI * (90.0f * t)) / 180.0), 0.0f);
        HuPrcVSleep();
    }
    if (starF > 0) {
        MBAudFXPlay(0x31B);
        MBWinCreate(1, 0x1A0021, 0x19);
        MBTopWinPlayerDisable(targetNo);
        MBTopWinWait();
        if (!GWTeamFGet()) {
            MBStarGetExec(targetNo);
        } else {
            MBStarGetTeamExec(MBPlayerGrpGet(targetNo));
        }
    } else if (coinLoss > 0) {
        MBAudFXPlay(0x31B);
        MBWinCreate(1, 0x1A0022, 0x19);
        sprintf(buf, "%d", coinLoss);
        MBTopWinInsertMesSet((u32)buf, 0);
        MBTopWinPlayerDisable(targetNo);
        MBTopWinWait();
        grp = MBPlayerGrpGet(targetNo);
        MBCoinAddExec(0, grp, coinLoss, 1, 1, 0, 1, 1, 1, 1);
        MBCapsulePlayerWinPlay(targetNo, 1, 1);
    } else {
        MBAudFXPlay(0x31C);
        MBWinCreate(1, 0x1A0023, 0x19);
        MBTopWinPlayerDisable(targetNo);
        MBTopWinWait();
        MBCapsulePlayerLosePlay(targetNo, 1, 1);
    }
    if (starF > 0) {
        MBWinCreate(1, 0x1A0024, 0x19);
    } else {
        MBWinCreate(1, 0x1A0025, 0x19);
    }
    MBTopWinPlayerDisable(targetNo);
    MBTopWinWait();
    for (i = 1; (u32)i <= 90; i++) {
        t = (float)i / 90.0f;
        MBModelRotSet((s16)modelId, 0.0f, 720.0 * cos((M_PI * (90.0f * t)) / 180.0), 0.0f);
        TeresaModelTPLvlSet(255.0 * cos((M_PI * (90.0f * t)) / 180.0));
        HuPrcVSleep();
    }
    MBModelDispSet((s16)modelId, FALSE);
    TeresaModelKill(modelId);
    MBWipeDissolveFadeOut();
    MBCapsulePlayerPosSet(work->objWork, targetNo, -1, NULL);
    MBPlayerPosSetV(targetNo, &savePos[0]);
    MBPlayerPosFixSnapSet(targetNo, TRUE);
    if (otherNo >= 0) {
        MBCapsulePlayerPosSet(work->objWork, otherNo, -1, NULL);
        MBPlayerPosSetV(otherNo, &savePos[1]);
        MBPlayerPosFixSnapSet(otherNo, TRUE);
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    MBCameraPlayerViewNextSnapSet(playerNo, 0);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    if (starF > 0) {
        MBPlayerWinLoseVoicePlay(playerNo, 13, 0x208);
        MBCapsulePlayerMotShiftWait(playerNo, 13, 0, 1);
        HuPrcSleep(15);
        MBCapsulePlayerMotShiftWait(playerNo, 1, 0x40000001, 1);
    } else if (coinLoss > 0) {
        MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
        MBCapsulePlayerMotionSet(playerNo, 0, 10, 1, 0, 0x40000001, 1, 1);
        HuPrcSleep(75);
    }
    for (i = 0; commonMotTbl[i] >= 0; i++) {
        MBPlayerCommonMotionKill(playerNo, commonMotTbl[i]);
    }
    for (i = 0; playerMotTbl[i] >= 0; i++) {
        MBPlayerMotionKill(playerNo, playerMotId[i]);
    }
    if (TeresaEndHook != NULL) {
        TeresaEndHook(playerNo);
    }
    HuPrcEnd();
}

void MBCapsuleTeresaDestroy(void)
{
}

static inline void *TeresaMalloc(s32 size, u32 num)
{
    return HuMemDirectMallocNum(HEAP_DATA, size, num);
}

static void TeresaModelCreate(int modelId)
{
    HU3D_MODEL *model;
    HSF_DATA *hsf;
    HSF_MATERIAL *material;
    int id;
    int i;

    id = MBModelIDGet((s16)modelId);
    model = &Hu3DData[id];
    hsf = model->hsf;
    material = hsf->material;
    Hu3DModelMatHookSet(id, TeresaMatHook);
    for (i = 0; i < hsf->materialNum; i++, material++) {
        material->flags |= 0x2000;
    }
    TeresaModelWork = TeresaMalloc(sizeof(TERESAMODELWORK), model->mallocNo);
    memset(TeresaModelWork, 0, sizeof(TERESAMODELWORK));
    TeresaModelWork->unk8 = 1;
    TeresaModelWork->tpLvl = 255.0f;
    TeresaModelWork->fbCopyF = 0;
    TeresaModelWork->width = 640;
    TeresaModelWork->height = 480;
    TeresaModelWork->copyW = 320;
    TeresaModelWork->copyH = 240;
    TeresaModelWork->fbObj = omAddObjEx(MBObjMan, 0x8000, 0, 0, -1, TeresaModelFbCopySet);
    TeresaModelWork->bufSize = GXGetTexBufferSize((u16)TeresaModelWork->copyW, (u16)TeresaModelWork->copyH, 4, 0, 0);
    TeresaModelWork->buf = TeresaMalloc(TeresaModelWork->bufSize, model->mallocNo);
    memset(TeresaModelWork->buf, 0, TeresaModelWork->bufSize);
    DCFlushRange(TeresaModelWork->buf, TeresaModelWork->bufSize);
}

static void TeresaModelKill(int modelId)
{
    Hu3DModelMatHookSet(MBModelIDGet((s16)modelId), NULL);
    if (TeresaModelWork) {
        HuMemDirectFree(TeresaModelWork->buf);
        HuMemDirectFree(TeresaModelWork);
        TeresaModelWork = NULL;
    }
}

/* Material hook: draws the Boo model with the frame buffer copy blended on top for the see-through effect. */
static void TeresaMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    TERESAMODELWORK *work = TeresaModelWork;
    HU3D_CAMERA *cam;
    GXTexObj texObj;
    GXColor color;
    Mtx projMtx;
    Mtx invMtx;
    Mtx mtxA;
    Mtx mtx;
    float fov;

    if (!MBKillCheck() && work) {
        if (!work->fbCopyF) {
            GXDrawDone();
            GXSetTexCopySrc(0, 0, (u16)work->width, (u16)work->height);
            GXSetTexCopyDst((u16)work->copyW, (u16)work->copyH, GX_TF_RGB565, (u8)work->unk8);
            GXCopyTex(work->buf, GX_FALSE);
            GXPixModeSync();
            work->fbCopyF = 1;
        }
        if (material->attrNum == 1) {
            GXSetNumTexGens(2);
            GXSetNumTevStages(2);
            GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, 0x7D);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            Hu3DMatLightSet(drawObj->model, 0, material->hiliteScale);
            cam = &Hu3DCamera[Hu3DCameraNo];
            fov = cam->fov;
            if (fov <= 0.0f) {
                fov = 30.0f;
            }
            C_MTXLightPerspective(projMtx, fov, 1.2f, 0.5f, -0.5f, 0.5f, 0.5f);
            PSMTXInverse(Hu3DCameraMtx, invMtx);
            PSMTXConcat(invMtx, drawObj->matrix, mtxA);
            PSMTXConcat(projMtx, Hu3DCameraMtx, mtx);
            PSMTXConcat(mtx, mtxA, mtx);
            GXLoadTexMtxImm(mtx, 0x21, GX_MTX3x4);
            GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX3x4, GX_TG_POS, 0x21, GX_FALSE, 0x7D);
            color.r = color.g = color.b = 255;
            color.a = TeresaModelWork->tpLvl;
            GXSetTevColor(GX_TEVREG2, color);
            GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
            GXSetTevKAlphaSel(GX_TEVSTAGE1, GX_TEV_KASEL_1);
            GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_TEXC, GX_CC_CPREV, GX_CC_A2, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
            GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXInitTexObj(&texObj, work->buf, (u16)work->copyW, (u16)work->copyH, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
            GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
            GXLoadTexObj(&texObj, GX_TEXMAP1);
        } else {
            return;
        }
    }
}

static void TeresaModelFbCopySet(OMOBJ *obj)
{
    if (MBKillCheck() || !TeresaModelWork) {
        omDelObjEx(MBObjMan, obj);
    } else {
        TeresaModelWork->fbCopyF = 0;
    }
}

static void TeresaModelTPLvlSet(float tpLvl)
{
    if (TeresaModelWork) {
        if (tpLvl < 0.0f) {
            tpLvl = 0.0f;
        }
        if (tpLvl > 255.0f) {
            tpLvl = 255.0f;
        }
        TeresaModelWork->tpLvl = tpLvl;
    }
}

void MBTeresaEndHookSet(void (*hook)(int playerNo))
{
    TeresaEndHook = hook;
}
