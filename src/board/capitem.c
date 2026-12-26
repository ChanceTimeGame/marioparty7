#include "dolphin.h"
#define MATH_CPLUSPLUS_INLINE
#include "math.h"
#include "string.h"

#include "game/board/capitem.h"
#include "game/gamework.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"
#include "game/hu3d.h"
#include "game/board/window.h"
#include "game/board/guide.h"
#include "humath.h"
#include "game/charman.h"
extern s16 MBPlayerOtherGet(int playerNo);
extern s16 MBPlayerModelGet(int playerNo);

/* Board engine functions used here; no shared board headers exist yet. */
extern OMOBJMAN *MBObjMan;
extern u32 MBRandMod(u32 range);
extern BOOL MBKillCheck(void);
extern void omVibrate(s16 playerNo, s16 maxTime, s16 offTime, s16 onTime);
extern void MBPlayerPosGet(int playerNo, Vec *pos);
extern int MBPlayerStatusEffSet(int playerNo, int type);
extern void MBPlayerStatusEffCountSet(int playerNo, int count);
extern void MBPlayerMetalSet(int playerNo, int on);
extern void MBModelKill(s16 modelId);
extern s16 MBModelCreate(int dataNum, int *motTbl, int hookF);
extern void MBModelPosGet(s16 modelId, Vec *pos);
extern void MBModelPosSet(s16 modelId, float x, float y, float z);
extern void MBModelPosSetV(s16 modelId, Vec *pos);
extern void MBModelScaleGet(s16 modelId, Vec *scale);
extern void MBModelScaleSet(s16 modelId, float x, float y, float z);
extern void MBModelDispSet(s16 modelId, int dispF);
extern BOOL MBModelDispGet(s16 modelId);

extern void MBCapsuleReadyWait(CAPSULEWORK *work);
extern BOOL MBCapsuleUseEffCreate(int playerNo, int capsuleNo);
extern int MBCapsuleUseEffModeGet(int playerNo);
extern void MBCapsuleBonusCoinGive(int playerNo, int capsuleNo, int type);
extern int MBCapsuleCoinGiveCheck(int playerNo);
extern int MBCapsuleModelCreate(void *objWork, int dataNum, int *motTbl, int hookF, int a, int b);
extern OMOBJ *MBCapsuleExplodeEffCreate(void);
extern OMOBJ *MBCapsuleGlowEffCreate2(void);
extern OMOBJ *MBCapsuleBoostEffCreate(void);
extern void MBCapsuleGlowEffBlendModeSet(OMOBJ *obj, int mode);
extern int MBCapsuleGlowEffDispGet(OMOBJ *obj);
extern void MBCapsuleGlowEffKill(OMOBJ *obj);
extern void MBCapsuleBoostEffKill(OMOBJ *obj);
extern int MBCapsuleKinokoGlowEffAdd(OMOBJ *obj, Vec pos, int time, float size, float f2, float f3,
    float f4, int mode, GXColor *color);
extern int MBCapsuleKinokoGlowEffTimeSet(OMOBJ *obj, int no, int type, int time);
extern int MBCapsuleBoostEffAdd(OMOBJ *obj, Vec pos, Vec vel, float size, float f2, int time,
    GXColor color);
extern void MBCapsuleEffColorSet(GXColor *color, int value);
extern int MBCapsuleGlowEffAdd(OMOBJ *obj, Vec pos, Vec vel, u32 time, float size, float f2,
    float f3, GXColor color);
extern OMOBJ *MBCapsuleExhaustEffCreate(void);
extern void MBModelRotGet(s16 modelId, Vec *rot);
extern int MBCapsuleMasuMoveCheck(int masuId);
extern int MBMasuTypeGet(s16 masuId);
extern int MBMasuDispCheck(s16 masuId);
extern int MBMasuPathCheck(s16 masuId, s16 *path, int max);
extern int MBMasuNumGet(void);
extern void MBMasuPosGet(s16 masuId, Vec *pos);
extern u16 MBMasuMoveFlagGet(s16 masuId);
extern float MBCapsuleAngleWrap(float angle, float range);
extern OMOBJ *MBCapsuleGlowEffCreate(void);
extern s16 MBMasuTypeFindPath(s16 id, s16 type);
extern int MBPlayerMotionCreate(int playerNo, int dataNum);
extern int MBPlayerMotionKill(int playerNo, int motId);
extern void MBPlayerMotionShiftSet(int playerNo, int motNo, float time, float shift, u32 attr);
extern void MBPlayerPosFixSnapSet(int playerNo, int on);
extern void MBPlayerPosSetV(int playerNo, Vec *pos);
extern void MBPlayerRotSetV(int playerNo, Vec *rot);
extern void MBPlayerRotGet(int playerNo, Vec *rot);
extern void MBPlayerDispSet(int playerNo, int dispF);
extern int MBPlayerStarGet(int playerNo);
extern void MBMotionSet(s16 modelId, int motNo, u32 attr);
extern void MBMotionShiftSet(s16 modelId, int motNo, float time, float shift, u32 attr);
extern void MBModelRotSet(s16 modelId, float x, float y, float z);
extern void MBModelRotSetV(s16 modelId, Vec *rot);
extern s16 MBModelIDGet(s16 modelId);
extern int MBAudFXPlay(int seId);
extern void MBAudFXStop(int soundId);
extern void MBCameraMasuViewSet(s16 masuId, int a, Vec *ofs, float f1, float f2, int time);
extern void MBCameraMotionWait(void);
extern void MBWipeDissolveFadeOut(void);
extern void MBWipeDissolveFadeIn(void);
extern void MBMasuNextSet(s16 masuId);
extern int MBMasuStarExec(int playerNo, int masuId);
extern void MBStarMasuDispSet(int masuId, int dispF);
extern void MBTopWinWait(void);
extern void MBCapsuleBezierGetV(float t, Vec *p0, Vec *p1, Vec *p2, Vec *out);
extern float MBCapsuleAngleSumLerp(float t, float a, float b);
extern void MBCapsuleVecChase(float t, Vec *src, Vec *dst, Vec *out);

/* Path motion state filled by MBCapsuleMotionSet and MBCapsuleBezier. */
typedef struct CapsuleMotion_s {
    /* 0x00 */ int doneF;
    /* 0x04 */ u8 unk4[0xC];
    /* 0x10 */ int time;
    /* 0x14 */ int unk14;
    /* 0x18 */ Vec start;
    /* 0x24 */ Vec end;
    /* 0x30 */ u8 unk30[0xC];
} CAPSULEMOTION;

extern void MBCapsuleMotionSet(CAPSULEMOTION *motion, Vec *start, Vec *end, float speed);
extern void MBCapsuleBezier(CAPSULEMOTION *motion, Vec *start, Vec *end, int a, int num);
extern void MBPlayerPosFixCorner(int masuId, s16 *playerList, Vec *out);
extern void MBPlayerCommonMotionCreate(int playerNo, int motNo);
extern void MBPlayerCommonMotionKill(int playerNo, int motNo);
extern void MBModelMasuHookSet(s16 modelId, s16 masuId);
extern void MBModelMasuHookAttrSet(s16 modelId, int attr);
extern void MBMotionSpeedSet(s16 modelId, float speed);
extern void MBMotionTimeSet(s16 modelId, float time);
extern float MBMotionMaxTimeGet(s16 modelId);
extern void MBModelHookSet(s16 modelId, char *name, s16 childId);
extern void MBModelMtxSet(s16 modelId, Mtx mtx);
extern void MBModelAttrSet(s16 modelId, u32 attr);
extern void MBModelLayerSet(s16 modelId, int layer);
extern void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
extern void MBPlayerScaleSet(int playerNo, float x, float y, float z);
extern void MBPlayerRotSet(int playerNo, float x, float y, float z);
extern void MBCameraViewSet(int playerNo, int view);
extern void MBCameraPlayerViewNextSet(int playerNo, int view);
extern void MBPlayerFlagSet(int masuId);
extern void MBPlayerFlagReset(int masuId);
extern void MBPlayerPosFix2(int a, int masuId, int b);
extern void MBCapsulePlayerIdleSet(void);
extern int MBCapsuleExplodeEffAnimGet(OMOBJ *obj);
extern int MBCapsuleExplodeEffAdd(OMOBJ *obj, Vec pos, Vec vel, float size, float f2, float f3,
    GXColor color);
extern void MBCapsuleExplodeEffKill(OMOBJ *obj);
extern void MBCapsuleExplodeEffScaleSet(OMOBJ *obj, int no, float scale);
extern void MBCapsuleDustHeavyAdd(OMOBJ *obj, Vec pos);
extern void MBCapsuleDustHeavyAdd2(OMOBJ *obj, Vec pos, Vec rot, int num);
extern void MBCapsuleCameraSet(Vec *start, Vec *camEnd, Vec *end);
extern void MBCapsuleCameraCalc(float t, Vec *start, Vec *camEnd, Vec *end, Vec *out);
extern void MBCapsuleVecRotGet(Vec *dir, Vec *rot);
extern float MBCapsuleAngleLerp(float a, float b, float t);
extern void MBCameraQuakeSet(int time, float power);
extern void MBPlayerMotionSpeedSet(int playerNo, float speed);
extern void MBPlayerMtxSet(int playerNo, Mtx mtx);

static int TaihouShootF[8];
static int CapsuleTaihouF;

#define MBCapsuleEffRandF() (MBRandMod(1 << 28) * (1.0f / (1 << 28)))

typedef struct KinokoObjWork_s {
    /* 0x00 */ s32 modelId;
    /* 0x04 */ s32 capsuleNo;
    /* 0x08 */ s32 playerNo;
    /* 0x0C */ s32 mode;
    /* 0x10 */ s32 time;
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec startPos;
    /* 0x2C */ Vec playerPos;
    /* 0x38 */ Vec basePos;
    /* 0x44 */ OMOBJ *glowObj;
    /* 0x48 */ OMOBJ *boostObj;
} KINOKOOBJWORK;

static void TaihouPathCheck(s16 *tbl, int masuId, int depth, int count, int fromMasu);
static int TaihouMasuGet(int masuId);
static void HanachanObjUpdate(OMOBJ *obj);
static void TaihouShootUpdate(OMOBJ *obj);
static void TaihouShootCreate(int playerNo, int a, int b, int c, int d, float f1, float f2, Vec *e,
    Vec *f, Vec *g, int h, int i);
static void KinokoObjUpdate(OMOBJ *obj);
static void KinokoEffCreate(OMOBJ *glowObj, int modelId, int capsuleNo, float scaleLimit);
static void NKinokoEffCreate(OMOBJ *boostObj, int modelId, int capsuleNo, float scaleLimit);
static void HoneEffCreate(CAPSULEWORK *work);
static void HoneEffUpdate(OMOBJ *obj);

typedef struct KinokoMdlTbl_s {
    /* 0x0 */ int capsuleNo;
    /* 0x4 */ int dataNum;
} KINOKOMDLTBL;


typedef struct TaihouShootWork_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int modelId;
    /* 0x08 */ int cannonId;
    /* 0x0C */ int masuId;
    /* 0x10 */ float pitch;
    /* 0x14 */ float spin;
    /* 0x18 */ float arc;
    /* 0x1C */ int sameMasuF;
    /* 0x20 */ int camF;
    /* 0x24 */ int state;
    /* 0x28 */ int timer;
    /* 0x2C */ int unk2C;
    /* 0x30 */ int time;
    /* 0x34 */ Vec startPos;
    /* 0x40 */ Vec endPos;
    /* 0x4C */ Vec camEnd;
    /* 0x58 */ Vec lastPos;
    /* 0x64 */ Vec offset;
    /* 0x70 */ Vec rot;
    /* 0x7C */ OMOBJ *effObj;
} TAIHOUSHOOTWORK;

#define HANA_ATTACH_P1()                                                                          \
    {                                                                                             \
        Hu3DMotionCalc(MBModelIDGet(modelId));                                                    \
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), "itemhook_C", hookMtx);                         \
        PSVECAdd(&rot, &rotOfs, &rotFinal);                                                       \
        tmpPos.x = hookMtx[0][3] + hookOfs.z * sin((M_PI * rot.y) / 180.0f);                      \
        tmpPos.y = hookMtx[1][3] + hookOfs.y;                                                     \
        tmpPos.z = hookMtx[2][3] + hookOfs.z * cos((M_PI * rot.y) / 180.0f);                      \
        MBPlayerPosSetV(playerNo, &tmpPos);                                                       \
        MBPlayerRotSetV(playerNo, &rotFinal);                                                     \
    }

#define HANA_ATTACH_P2()                                                                          \
    {                                                                                             \
        Hu3DMotionCalc(MBModelIDGet(MBPlayerModelGet(playerNo)));                                 \
        Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(playerNo)),                              \
            CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 4), hookMtx);                   \
        MBPlayerPosGet(playerNo, &camPos);                                                        \
        hookMtx[0][3] = camPos.x;                                                                 \
        hookMtx[2][3] = camPos.z;                                                                 \
        PSVECAdd(&rot, &rotOfs2, &rotFinal);                                                      \
        tmpPos.x = hookMtx[0][3] + hookOfs2.z * sin((M_PI * rot.y) / 180.0f);                     \
        tmpPos.y = hookMtx[1][3] + hookOfs2.y;                                                    \
        tmpPos.z = hookMtx[2][3] + hookOfs2.z * cos((M_PI * rot.y) / 180.0f);                     \
        MBPlayerPosSetV(otherNo, &tmpPos);                                                        \
        MBPlayerRotSetV(otherNo, &rotFinal);                                                      \
    }

void MBCapsuleKinoko(void)
{
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int capsuleNo = work->capsuleNo;
    OMOBJ *kinokoObj;

    MBCapsuleReadyWait(work);
    MBCapsuleUseEffCreate(playerNo, capsuleNo);
    while (MBCapsuleUseEffModeGet(playerNo) < 3) {
        HuPrcVSleep();
    }
    kinokoObj = MBKinokoObjCreate(work, capsuleNo);
    HuPrcSleep(30);
    MBCapsuleBonusCoinGive(playerNo, capsuleNo, 0);
    HuPrcSleep(60);
    while (!MBCapsuleCoinGiveCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBKinokoObjShrinkSet(kinokoObj);
    HuPrcSleep(90);
    MBPlayerStatusEffSet(playerNo, 1);
    omVibrate(playerNo, 20, 4, 4);
    HuPrcSleep(60);
    HuPrcEnd();
}

void MBCapsuleKinokoDestroy(void)
{
}

void MBCapsuleSKinoko(void)
{
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int capsuleNo = work->capsuleNo;
    OMOBJ *kinokoObj;

    MBCapsuleReadyWait(work);
    MBCapsuleUseEffCreate(playerNo, capsuleNo);
    while (MBCapsuleUseEffModeGet(playerNo) < 3) {
        HuPrcVSleep();
    }
    kinokoObj = MBKinokoObjCreate(work, capsuleNo);
    HuPrcSleep(30);
    MBCapsuleBonusCoinGive(playerNo, capsuleNo, 0);
    HuPrcSleep(60);
    while (!MBCapsuleCoinGiveCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBKinokoObjShrinkSet(kinokoObj);
    HuPrcSleep(90);
    MBPlayerStatusEffSet(playerNo, 2);
    omVibrate(playerNo, 20, 4, 4);
    HuPrcSleep(60);
    HuPrcEnd();
}

void MBCapsuleSKinokoDestroy(void)
{
}

void MBCapsulePKinoko(void)
{
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int capsuleNo = work->capsuleNo;
    OMOBJ *kinokoObj;

    MBCapsuleReadyWait(work);
    MBCapsuleUseEffCreate(playerNo, capsuleNo);
    while (MBCapsuleUseEffModeGet(playerNo) < 3) {
        HuPrcVSleep();
    }
    kinokoObj = MBKinokoObjCreate(work, capsuleNo);
    HuPrcSleep(30);
    MBCapsuleBonusCoinGive(playerNo, capsuleNo, 0);
    HuPrcSleep(60);
    while (!MBCapsuleCoinGiveCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBKinokoObjShrinkSet(kinokoObj);
    HuPrcSleep(90);
    MBPlayerStatusEffSet(playerNo, 3);
    omVibrate(playerNo, 20, 4, 4);
    HuPrcSleep(60);
    HuPrcEnd();
}

void MBCapsulePKinokoDestroy(void)
{
}

void MBCapsuleMKinoko(void)
{
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int capsuleNo = work->capsuleNo;
    OMOBJ *kinokoObj;

    MBCapsuleReadyWait(work);
    MBCapsuleUseEffCreate(playerNo, capsuleNo);
    while (MBCapsuleUseEffModeGet(playerNo) < 3) {
        HuPrcVSleep();
    }
    kinokoObj = MBKinokoObjCreate(work, capsuleNo);
    HuPrcSleep(30);
    MBCapsuleBonusCoinGive(playerNo, capsuleNo, 0);
    HuPrcSleep(60);
    while (!MBCapsuleCoinGiveCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBKinokoObjShrinkSet(kinokoObj);
    HuPrcSleep(90);
    MBPlayerStatusEffSet(playerNo, 4);
    MBPlayerMetalSet(playerNo, 1);
    omVibrate(playerNo, 20, 4, 4);
    HuPrcSleep(60);
    HuPrcEnd();
}

void MBCapsuleMKinokoDestroy(void)
{
}

/* Hanachan flies in, carries the player to the star space and hands over a star. */
void MBCapsuleHanachan(void)
{
    static Vec camOfs = { 0.0f, 100.0f, 0.0f }; // MATCH HACK
    /* Player hang offset per charNo: x = roll, y/z = hook offset. */
    static Vec angleTbl[15] = {
        { 0.0f, -130.0f, 30.000002f },
        { 0.0f, -135.0f, 30.000002f },
        { -20.0f, -120.00001f, 80.0f },
        { 0.0f, -130.0f, 30.000002f },
        { 0.0f, -120.00001f, 40.0f },
        { -20.0f, -130.0f, 80.0f },
        { 0.0f, -140.0f, 30.000002f },
        { 0.0f, -100.0f, 50.0f },
        { 0.0f, -104.99999f, 70.0f },
        { 0.0f, -100.0f, 50.0f },
        { 0.0f, -130.0f, 30.000002f },
        { 0.0f, -130.0f, 30.000002f },
        { -10.0f, -130.0f, 30.000002f },
        { -10.0f, -130.0f, 30.000002f },
        { -10.0f, -130.0f, 30.000002f },
    };
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    Mtx hookMtx;
    int motTbl[8];
    Vec outPos;
    Vec masuPos;
    Vec hanaPos;
    Vec camPos;
    Vec rot;
    Vec playerPos;
    Vec tmpPos;
    Vec rotFinal;
    Vec hookOfs;
    Vec rotOfs;
    Vec bezierP2;
    Vec bezierP1;
    Vec bezierP0;
    OMOBJ *obj;
    int playerNo;
    int masuId;
    int starMasu;
    int motId;
    int starResult;
    int modelId;
    int soundId;
    int dir;
    int i;
    float t;
    float s;

    starResult = 0;
    MBCapsuleReadyWait(work);
    work->glowObj = MBCapsuleGlowEffCreate();
    playerNo = work->playerNo;
    masuId = GwPlayer[playerNo].masuId;
    starMasu = MBMasuTypeFindPath(-1, 7);
    if (starMasu <= 0) {
        starMasu = masuId;
    }
    MBPlayerPosGet(playerNo, &outPos);
    MBMasuPosGet(masuId, &masuPos);
    motId = MBPlayerMotionCreate(playerNo, 0xAA00AF);
    motTbl[0] = 0x100008;
    motTbl[1] = 0x100009;
    motTbl[2] = -1;
    modelId = MBCapsuleModelCreate(work->objWork, 0x100007, motTbl, 0, 2, 0);
    MBMotionSet(modelId, 1, 0x40000001);
    MBModelDispSet(modelId, 0);
    hanaPos = outPos;
    hanaPos.y += 250.0f;
    MBModelPosSetV(modelId, &hanaPos);
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) < 2) {
        HuPrcVSleep();
    }
    soundId = MBAudFXPlay(0x334);
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, HanachanObjUpdate);
    obj->work[0] = 0;
    obj->work[1] = 0;
    work->effectModelId = modelId;
    obj->data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(CAPSULEWORK), 0x10000000);
    memcpy(obj->data, work, sizeof(CAPSULEWORK));
    MBModelDispSet(modelId, 1);
    for (i = 1; i <= 60u; i++) {
        t = i / 60.0f;
        s = sin((M_PI * (90.0f * t)) / 180.0f);
        MBModelRotSet(modelId, 0.0f, 720.0f * (-(1.0f - t) * (1.0f - t)), 0.0f);
        MBModelScaleSet(modelId, s, s, s);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x335);
    MBWinCreate(1, 0x190000, 2);
    MBTopWinWait();
    for (i = 1; i <= 30u; i++) {
        t = i / 30.0f;
        hanaPos = outPos;
        hanaPos.y += 250.0f;
        hanaPos.z -= 100.0 * sin((M_PI * (90.0f * t)) / 180.0f);
        MBModelPosSetV(modelId, &hanaPos);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x335);
    MBWinCreate(1, 0x190001, 2);
    MBTopWinWait();
    camPos.x = camPos.z = 0.0f;
    camPos.y = 100.0f;
    MBCameraMasuViewSet(masuId, 0, &camPos, -1.0f, -1.0f, 60);
    hookOfs.x = 0.0f;
    hookOfs.y = angleTbl[GwPlayer[playerNo].charNo].y;
    hookOfs.z = angleTbl[GwPlayer[playerNo].charNo].z;
    rotOfs.x = angleTbl[GwPlayer[playerNo].charNo].x;
    rotOfs.y = 0.0f;
    rotOfs.z = 0.0f;
    MBPlayerPosGet(playerNo, &playerPos);
    tmpPos = playerPos;
    tmpPos.y += 150.0f;
    tmpPos.z -= 25.0f;
    rot.x = rot.y = rot.z = 0.0f;
    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    MBPlayerPosFixSnapSet(playerNo, 0);
    for (i = 1; i <= 30u; i++) {
        t = i / 30.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0f), &playerPos, &tmpPos, &outPos);
        outPos.y += 0.25 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
        MBPlayerPosSetV(playerNo, &outPos);
        MBPlayerRotSetV(playerNo, &rot);
        HuPrcVSleep();
    }
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerMotionShiftSet(playerNo, motId, 0.0f, 8.0f, 0);
    MBMotionShiftSet(modelId, 2, 0.0f, 8.0f, 0x40000001);
    for (i = 1; i <= 6u; i++) {
        t = i / 6.0f;
        hanaPos.z += 0.2f * (100.0 * sin((M_PI * (90.0f * t)) / 180.0f));
        MBModelPosSetV(modelId, &hanaPos);
        Hu3DMotionCalc(MBModelIDGet(modelId));
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), "itemhook_C", hookMtx);
        PSVECAdd(&rot, &rotOfs, &rotFinal);
        tmpPos.x = hookMtx[0][3] + hookOfs.z * sin((M_PI * rot.y) / 180.0f);
        tmpPos.y = hookMtx[1][3] + hookOfs.y;
        tmpPos.z = hookMtx[2][3] + hookOfs.z * cos((M_PI * rot.y) / 180.0f);
        MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0f), &playerPos, &tmpPos, &outPos);
        MBPlayerPosSetV(playerNo, &outPos);
        MBPlayerRotSetV(playerNo, &rotFinal);
        HuPrcVSleep();
    }
    bezierP2 = hanaPos;
    for (i = 1; i <= 30u; i++) {
        t = i / 30.0f;
        hanaPos.y = bezierP2.y - 0.5 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
        MBModelPosSetV(modelId, &hanaPos);
        MBModelRotSetV(modelId, &rot);
        Hu3DMotionCalc(MBModelIDGet(modelId));
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), "itemhook_C", hookMtx);
        PSVECAdd(&rot, &rotOfs, &rotFinal);
        tmpPos.x = hookMtx[0][3] + hookOfs.z * sin((M_PI * rot.y) / 180.0f);
        tmpPos.y = hookMtx[1][3] + hookOfs.y;
        tmpPos.z = hookMtx[2][3] + hookOfs.z * cos((M_PI * rot.y) / 180.0f);
        MBPlayerPosSetV(playerNo, &tmpPos);
        MBPlayerRotSetV(playerNo, &rotFinal);
        HuPrcVSleep();
    }
    for (i = 1; i <= 120u; i++) {
        t = i / 120.0f;
        rot.y = 80.0 * sin((M_PI * (270.0f * t)) / 180.0f);
        hanaPos.x += 0.125
            * (100.0 * (sin((M_PI * rot.y) / 180.0f) * sin((M_PI * (90.0f * t)) / 180.0f)));
        hanaPos.y += 0.065f * (100.0 * sin((M_PI * (90.0f * t)) / 180.0f));
        hanaPos.z += 0.125
            * (100.0 * (cos((M_PI * rot.y) / 180.0f) * sin((M_PI * (90.0f * t)) / 180.0f)));
        MBModelPosSetV(modelId, &hanaPos);
        MBModelRotSetV(modelId, &rot);
        Hu3DMotionCalc(MBModelIDGet(modelId));
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), "itemhook_C", hookMtx);
        PSVECAdd(&rot, &rotOfs, &rotFinal);
        tmpPos.x = hookMtx[0][3] + hookOfs.z * sin((M_PI * rot.y) / 180.0f);
        tmpPos.y = hookMtx[1][3] + hookOfs.y;
        tmpPos.z = hookMtx[2][3] + hookOfs.z * cos((M_PI * rot.y) / 180.0f);
        MBPlayerPosSetV(playerNo, &tmpPos);
        MBPlayerRotSetV(playerNo, &rotFinal);
        HuPrcVSleep();
    }
    MBWipeDissolveFadeOut();
    MBMasuNextSet(starMasu);
    MBPlayerDispSet(playerNo, 0);
    MBModelDispSet(modelId, 0);
    GwPlayer[playerNo].masuIdNext = starMasu;
    camPos.x = camPos.z = 0.0f;
    camPos.y = 100.0f;
    MBCameraMasuViewSet(starMasu, 0, &camPos, -1.0f, -1.0f, -1);
    MBCameraMotionWait();
    GwPlayer[playerNo].masuId = starMasu;
    MBWipeDissolveFadeIn();
    if (MBRandMod(0x10000 - 0x8000) & 1) {
        dir = 1;
    } else {
        dir = -1;
    }
    MBMasuPosGet(starMasu, &masuPos);
    bezierP2.x = masuPos.x;
    bezierP2.y = 200.0f + masuPos.y;
    bezierP2.z = masuPos.z - 150.0f;
    bezierP1.x = masuPos.x + 500.0f * dir;
    bezierP1.y = 400.0f + masuPos.y;
    bezierP1.z = masuPos.z - 100.0f;
    bezierP0.x = masuPos.x;
    bezierP0.y = 800.0f + masuPos.y;
    bezierP0.z = 600.0f + masuPos.z;
    MBPlayerDispSet(playerNo, 1);
    MBModelDispSet(modelId, 1);
    for (i = 1; i <= 180u; i++) {
        t = i / 180.0f;
        MBCapsuleBezierGetV(t, &bezierP0, &bezierP1, &bezierP2, &hanaPos);
        rot.x = 0.0f;
        rot.y = dir * (90.0 + 270.0 * sin((M_PI * (90.0f * (t * (t * t)))) / 180.0f));
        rot.z = 0.0f;
        MBModelPosSetV(modelId, &hanaPos);
        MBModelRotSetV(modelId, &rot);
        Hu3DMotionCalc(MBModelIDGet(modelId));
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), "itemhook_C", hookMtx);
        PSVECAdd(&rot, &rotOfs, &rotFinal);
        tmpPos.x = hookMtx[0][3] + hookOfs.z * sin((M_PI * rot.y) / 180.0f);
        tmpPos.y = hookMtx[1][3] + hookOfs.y;
        tmpPos.z = hookMtx[2][3] + hookOfs.z * cos((M_PI * rot.y) / 180.0f);
        MBPlayerPosSetV(playerNo, &tmpPos);
        MBPlayerRotSetV(playerNo, &rotFinal);
        HuPrcVSleep();
    }
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerRotGet(playerNo, &rotFinal);
    MBMasuPosGet(starMasu, &masuPos);
    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    MBMotionShiftSet(modelId, 1, 0.0f, 8.0f, 0x40000001);
    for (i = 1; i <= 30u; i++) {
        t = i / 30.0f;
        MBCapsuleVecChase(1.0 - cos((M_PI * (90.0f * t)) / 180.0f), &playerPos, &masuPos,
            &outPos);
        rotFinal.x = MBCapsuleAngleSumLerp(t, rot.x, 0.0f);
        rotFinal.y = MBCapsuleAngleSumLerp(t, rot.y, 0.0f);
        rotFinal.z = MBCapsuleAngleSumLerp(t, rot.z, 0.0f);
        MBPlayerPosSetV(playerNo, &outPos);
        MBPlayerRotSetV(playerNo, &rotFinal);
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    GwPlayer[playerNo].masuId = starMasu;
    MBPlayerPosFixSnapSet(playerNo, 1);
    MBMasuPosGet(starMasu, &masuPos);
    bezierP2.x = masuPos.x;
    bezierP2.y = 200.0f + masuPos.y;
    bezierP2.z = masuPos.z - 100.0f;
    bezierP1.x = masuPos.x - 500.0f * dir;
    bezierP1.y = 400.0f + masuPos.y;
    bezierP1.z = 200.0f + masuPos.z;
    bezierP0.x = masuPos.x;
    bezierP0.y = 800.0f + masuPos.y;
    bezierP0.z = 600.0f + masuPos.z;
    for (i = 1; i <= 120u; i++) {
        t = i / 120.0f;
        MBCapsuleBezierGetV(sin((M_PI * (90.0f * t)) / 180.0f), &bezierP2, &bezierP1, &bezierP0,
            &hanaPos);
        rot.x = 0.0f;
        rot.y = dir * (45.0 * sin((M_PI * (180.0f * t)) / 180.0f));
        rot.z = 0.0f;
        MBModelPosSetV(modelId, &hanaPos);
        MBModelRotSetV(modelId, &rot);
        HuPrcVSleep();
    }
    obj->work[0]++;
    MBModelDispSet(modelId, 0);
    if (soundId >= 0) {
        MBAudFXStop(soundId);
    }
    soundId = -1;
    if (MBPlayerStarGet(playerNo) >= 999) {
        MBWinCreate(0, 0xC0005, MBGuideSpeakerNoGet());
        MBTopWinWait();
    } else {
        starResult = MBMasuStarExec(playerNo, starMasu);
    }
    if (!starResult) {
        MBWipeDissolveFadeOut();
        MBStarMasuDispSet(GwPlayer[GwSystem.turnPlayerNo].masuId, 0);
        MBWipeDissolveFadeIn();
    }
    MBPlayerMotionKill(playerNo, motId);
    HuPrcEnd();
}

/* Two player version: Hanachan carries the player and the other player of the team. */
void MBCapsuleHanachanTeam(void)
{
    static Vec angleTbl[15] = {
        { 0.0f, -130.0f, 30.000002f },
        { 0.0f, -135.0f, 30.000002f },
        { -20.0f, -120.00001f, 80.0f },
        { 0.0f, -130.0f, 30.000002f },
        { 0.0f, -120.00001f, 40.0f },
        { -20.0f, -130.0f, 80.0f },
        { 0.0f, -140.0f, 30.000002f },
        { 0.0f, -100.0f, 50.0f },
        { 0.0f, -104.99999f, 70.0f },
        { 0.0f, -100.0f, 50.0f },
        { 10.0f, -130.0f, 10.0f },
        { 0.0f, -130.0f, 30.000002f },
        { -10.0f, -130.0f, 30.000002f },
        { -10.0f, -130.0f, 30.000002f },
        { -10.0f, -130.0f, 30.000002f },
    };
    /* Same layout as angleTbl, for the second player hung below the first. */
    static Vec angleTbl2[15] = {
        { 0.0f, -190.0f, -19.999998f },
        { 0.0f, -195.0f, -19.999998f },
        { -20.0f, -180.00002f, 30.0f },
        { 0.0f, -190.0f, -19.999998f },
        { 0.0f, -180.00002f, -10.0f },
        { -20.0f, -190.0f, 30.0f },
        { 0.0f, -200.0f, -19.999998f },
        { 0.0f, -160.0f, 0.0f },
        { 0.0f, -165.0f, 20.0f },
        { 0.0f, -160.0f, 0.0f },
        { 10.0f, -190.0f, -19.999998f },
        { 0.0f, -190.0f, -19.999998f },
        { -10.0f, -190.0f, -19.999998f },
        { -10.0f, -190.0f, -19.999998f },
        { -10.0f, -190.0f, -19.999998f },
    };
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    Mtx hookMtx;
    int motTbl[8];
    Vec outPos;
    Vec masuPos;
    Vec hanaPos;
    Vec camPos;
    Vec rot;
    Vec playerPos;
    Vec tmpPos;
    Vec rotFinal;
    Vec hookOfs;
    Vec rotOfs;
    Vec bezierP2;
    Vec bezierP1;
    Vec bezierP0;
    Vec rotOther;
    Vec hookOfs2;
    Vec rotOfs2;
    Vec masuPos1;
    Vec masuPos2;
    int motId[2];
    OMOBJ *obj;
    int i;
    int playerNo;
    int otherNo;
    int masuId;
    int starMasu;
    int starResult;
    int modelId;
    int soundId;
    int dir;
    float t;
    float s;

    starResult = 0;
    MBCapsuleReadyWait(work);
    work->glowObj = MBCapsuleGlowEffCreate();
    playerNo = work->playerNo;
    otherNo = MBPlayerOtherGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    starMasu = MBMasuTypeFindPath(-1, 7);
    if (starMasu <= 0) {
        starMasu = masuId;
    }
    MBPlayerPosGet(playerNo, &outPos);
    MBMasuPosGet(masuId, &masuPos);
    motId[0] = MBPlayerMotionCreate(playerNo, 0xAA00AF);
    motId[1] = MBPlayerMotionCreate(otherNo, 0xAA00AF);
    motTbl[0] = 0x100008;
    motTbl[1] = 0x100009;
    motTbl[2] = -1;
    modelId = MBCapsuleModelCreate(work->objWork, 0x100007, motTbl, 0, 2, 0);
    MBMotionSet(modelId, 1, 0x40000001);
    MBModelDispSet(modelId, 0);
    hanaPos = outPos;
    hanaPos.y += 250.0f;
    MBModelPosSetV(modelId, &hanaPos);
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) < 2) {
        HuPrcVSleep();
    }
    soundId = MBAudFXPlay(0x334);
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, HanachanObjUpdate);
    obj->work[0] = 0;
    obj->work[1] = 0;
    work->effectModelId = modelId;
    obj->data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(CAPSULEWORK), 0x10000000);
    memcpy(obj->data, work, sizeof(CAPSULEWORK));
    MBModelDispSet(modelId, 1);
    for (i = 1; i <= 60u; i++) {
        t = i / 60.0f;
        s = sin((M_PI * (90.0f * t)) / 180.0f);
        MBModelRotSet(modelId, 0.0f, 720.0f * (-(1.0f - t) * (1.0f - t)), 0.0f);
        MBModelScaleSet(modelId, s, s, s);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x335);
    MBWinCreate(1, 0x190000, 2);
    MBTopWinWait();
    MBModelPosGet(modelId, &bezierP2);
    MBMasuPosGet(masuId, &bezierP1);
    bezierP1.y += 250.0f;
    bezierP1.z -= 100.0f;
    for (i = 1; i <= 30u; i++) {
        t = i / 30.0f;
        MBCapsuleVecChase(t, &bezierP2, &bezierP1, &hanaPos);
        MBModelPosSetV(modelId, &hanaPos);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x335);
    MBWinCreate(1, 0x190001, 2);
    MBTopWinWait();
    camPos.x = camPos.z = 0.0f;
    camPos.y = 100.0f;
    MBCameraMasuViewSet(masuId, 0, &camPos, -1.0f, -1.0f, 60);
    hookOfs.x = 0.0f;
    hookOfs.y = angleTbl[GwPlayer[playerNo].charNo].y;
    hookOfs.z = angleTbl[GwPlayer[playerNo].charNo].z;
    rotOfs.x = angleTbl[GwPlayer[playerNo].charNo].x;
    rotOfs.y = 0.0f;
    rotOfs.z = 0.0f;
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerRotGet(playerNo, &rot);
    MBMasuPosGet(masuId, &tmpPos);
    tmpPos.y += 150.0f;
    tmpPos.z -= 25.0f;
    rot.x = rot.y = rot.z = 0.0f;
    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    MBPlayerPosFixSnapSet(playerNo, 0);
    for (i = 1; i <= 30u; i++) {
        t = i / 30.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0f), &playerPos, &tmpPos, &outPos);
        outPos.y += 0.25 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
        MBPlayerPosSetV(playerNo, &outPos);
        MBPlayerRotSetV(playerNo, &rot);
        HuPrcVSleep();
    }
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerMotionShiftSet(playerNo, motId[0], 0.0f, 8.0f, 0);
    MBMotionShiftSet(modelId, 2, 0.0f, 8.0f, 0x40000001);
    for (i = 1; i <= 6u; i++) {
        t = i / 6.0f;
        hanaPos.z += 0.2f * (100.0 * sin((M_PI * (90.0f * t)) / 180.0f));
        MBModelPosSetV(modelId, &hanaPos);
        Hu3DMotionCalc(MBModelIDGet(modelId));
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), "itemhook_C", hookMtx);
        PSVECAdd(&rot, &rotOfs, &rotFinal);
        tmpPos.x = hookMtx[0][3] + hookOfs.z * sin((M_PI * rot.y) / 180.0f);
        tmpPos.y = hookMtx[1][3] + hookOfs.y;
        tmpPos.z = hookMtx[2][3] + hookOfs.z * cos((M_PI * rot.y) / 180.0f);
        MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0f), &playerPos, &tmpPos, &outPos);
        MBPlayerPosSetV(playerNo, &outPos);
        MBPlayerRotSetV(playerNo, &rotFinal);
        HuPrcVSleep();
    }
    bezierP2 = hanaPos;
    for (i = 1; i <= 30u; i++) {
        t = i / 30.0f;
        hanaPos.y = bezierP2.y - 0.5 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
        MBModelPosSetV(modelId, &hanaPos);
        MBModelRotSetV(modelId, &rot);
        HANA_ATTACH_P1();
        HuPrcVSleep();
    }
    hookOfs2.x = 0.0f;
    hookOfs2.y = angleTbl2[GwPlayer[playerNo].charNo].y;
    hookOfs2.z = angleTbl2[GwPlayer[playerNo].charNo].z;
    rotOfs2.x = angleTbl2[GwPlayer[playerNo].charNo].x;
    rotOfs2.y = 0.0f;
    rotOfs2.z = 0.0f;
    MBPlayerPosGet(otherNo, &playerPos);
    MBMasuPosGet(masuId, &tmpPos);
    tmpPos.y += 150.0f;
    tmpPos.z -= 25.0f;
    rot.x = rot.y = rot.z = 0.0f;
    MBPlayerMotionShiftSet(otherNo, 5, 0.0f, 8.0f, 0);
    MBPlayerPosFixSnapSet(otherNo, 0);
    for (i = 1; i <= 30u; i++) {
        t = i / 30.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0f), &playerPos, &tmpPos, &outPos);
        outPos.y += 0.25 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
        MBPlayerPosSetV(otherNo, &outPos);
        MBPlayerRotSetV(otherNo, &rotFinal);
        HuPrcVSleep();
    }
    MBPlayerPosGet(otherNo, &playerPos);
    MBPlayerMotionShiftSet(otherNo, motId[1], 0.0f, 8.0f, 0);
    for (i = 1; i <= 6u; i++) {
        t = i / 6.0f;
        Hu3DMotionCalc(MBModelIDGet(MBPlayerModelGet(playerNo)));
        Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(playerNo)),
            CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 4), hookMtx);
        MBPlayerPosGet(playerNo, &camPos);
        hookMtx[0][3] = camPos.x;
        hookMtx[2][3] = camPos.z;
        PSVECAdd(&rot, &rotOfs2, &rotFinal);
        tmpPos.x = hookMtx[0][3] + hookOfs2.z * sin((M_PI * rot.y) / 180.0f);
        tmpPos.y = hookMtx[1][3] + hookOfs2.y;
        tmpPos.z = hookMtx[2][3] + hookOfs2.z * cos((M_PI * rot.y) / 180.0f);
        MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0f), &playerPos, &tmpPos, &outPos);
        MBPlayerPosSetV(otherNo, &outPos);
        MBPlayerRotSetV(otherNo, &rotFinal);
        HuPrcVSleep();
    }
    bezierP2 = hanaPos;
    for (i = 1; i <= 30u; i++) {
        t = i / 30.0f;
        hanaPos.y = bezierP2.y - 0.5 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
        MBModelPosSetV(modelId, &hanaPos);
        MBModelRotSetV(modelId, &rot);
        HANA_ATTACH_P1();
        HANA_ATTACH_P2();
        HuPrcVSleep();
    }
    for (i = 1; i <= 120u; i++) {
        t = i / 120.0f;
        rot.y = 80.0 * sin((M_PI * (270.0f * t)) / 180.0f);
        hanaPos.x += 0.125
            * (100.0 * (sin((M_PI * rot.y) / 180.0f) * sin((M_PI * (90.0f * t)) / 180.0f)));
        hanaPos.y += 0.065f * (100.0 * sin((M_PI * (90.0f * t)) / 180.0f));
        hanaPos.z += 0.125
            * (100.0 * (cos((M_PI * rot.y) / 180.0f) * sin((M_PI * (90.0f * t)) / 180.0f)));
        MBModelPosSetV(modelId, &hanaPos);
        MBModelRotSetV(modelId, &rot);
        HANA_ATTACH_P1();
        HANA_ATTACH_P2();
        HuPrcVSleep();
    }
    MBWipeDissolveFadeOut();
    MBMasuNextSet(starMasu);
    MBPlayerDispSet(playerNo, 0);
    MBModelDispSet(modelId, 0);
    GwPlayer[playerNo].masuIdNext = starMasu;
    camPos.x = camPos.z = 0.0f;
    camPos.y = 100.0f;
    MBCameraMasuViewSet(starMasu, 0, &camPos, -1.0f, -1.0f, -1);
    MBCameraMotionWait();
    GwPlayer[playerNo].masuId = starMasu;
    MBWipeDissolveFadeIn();
    if (MBRandMod(0x10000 - 0x8000) & 1) {
        dir = 1;
    } else {
        dir = -1;
    }
    MBMasuPosGet(starMasu, &masuPos);
    bezierP2.x = masuPos.x;
    bezierP2.y = 200.0f + masuPos.y;
    bezierP2.z = masuPos.z - 100.0f;
    bezierP1.x = masuPos.x + 500.0f * dir;
    bezierP1.y = 400.0f + masuPos.y;
    bezierP1.z = masuPos.z - 100.0f;
    bezierP0.x = masuPos.x;
    bezierP0.y = 800.0f + masuPos.y;
    bezierP0.z = 600.0f + masuPos.z;
    MBPlayerDispSet(playerNo, 1);
    MBModelDispSet(modelId, 1);
    for (i = 1; i <= 180u; i++) {
        t = i / 180.0f;
        MBCapsuleBezierGetV(t, &bezierP0, &bezierP1, &bezierP2, &hanaPos);
        rot.x = 0.0f;
        rot.y = dir * (90.0 + 270.0 * sin((M_PI * (90.0f * (t * (t * t)))) / 180.0f));
        rot.z = 0.0f;
        MBModelPosSetV(modelId, &hanaPos);
        MBModelRotSetV(modelId, &rot);
        HANA_ATTACH_P1();
        HANA_ATTACH_P2();
        HuPrcVSleep();
    }
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerRotGet(playerNo, &rotFinal);
    MBPlayerPosGet(otherNo, &tmpPos);
    MBPlayerRotGet(otherNo, &rotOther);
    MBMasuPosGet(starMasu, &masuPos);
    masuPos2 = masuPos;
    masuPos1 = masuPos2;
    masuPos1.x -= 65.0f;
    masuPos2.x += 65.0f;
    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    MBPlayerMotionShiftSet(otherNo, 5, 0.0f, 8.0f, 0);
    MBMotionShiftSet(modelId, 1, 0.0f, 8.0f, 0x40000001);
    for (i = 1; i <= 30u; i++) {
        t = i / 30.0f;
        MBCapsuleVecChase(1.0 - cos((M_PI * (90.0f * t)) / 180.0f), &playerPos, &masuPos1,
            &outPos);
        rotFinal.x = MBCapsuleAngleSumLerp(t, rotFinal.x, 0.0f);
        rotFinal.y = MBCapsuleAngleSumLerp(t, rotFinal.y, 0.0f);
        rotFinal.z = MBCapsuleAngleSumLerp(t, rotFinal.z, 0.0f);
        MBPlayerPosSetV(playerNo, &outPos);
        MBPlayerRotSetV(playerNo, &rotFinal);
        MBCapsuleVecChase(1.0 - cos((M_PI * (90.0f * t)) / 180.0f), &tmpPos, &masuPos2,
            &outPos);
        rotOther.x = MBCapsuleAngleSumLerp(t, rotOther.x, 0.0f);
        rotOther.y = MBCapsuleAngleSumLerp(t, rotOther.y, 0.0f);
        rotOther.z = MBCapsuleAngleSumLerp(t, rotOther.z, 0.0f);
        MBPlayerPosSetV(otherNo, &outPos);
        MBPlayerRotSetV(otherNo, &rotOther);
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    GwPlayer[playerNo].masuId = starMasu;
    MBPlayerPosFixSnapSet(playerNo, 1);
    MBPlayerMotionShiftSet(otherNo, 1, 0.0f, 8.0f, 0x40000001);
    GwPlayer[otherNo].masuId = starMasu;
    MBPlayerPosFixSnapSet(otherNo, 1);
    MBMasuPosGet(starMasu, &masuPos);
    bezierP2.x = masuPos.x;
    bezierP2.y = 200.0f + masuPos.y;
    bezierP2.z = masuPos.z - 100.0f;
    bezierP1.x = masuPos.x - 500.0f * dir;
    bezierP1.y = 400.0f + masuPos.y;
    bezierP1.z = 200.0f + masuPos.z;
    bezierP0.x = masuPos.x;
    bezierP0.y = 800.0f + masuPos.y;
    bezierP0.z = 600.0f + masuPos.z;
    for (i = 1; i <= 120u; i++) {
        t = i / 120.0f;
        MBCapsuleBezierGetV(sin((M_PI * (90.0f * t)) / 180.0f), &bezierP2, &bezierP1, &bezierP0,
            &hanaPos);
        rot.x = 0.0f;
        rot.y = dir * (45.0 * sin((M_PI * (180.0f * t)) / 180.0f));
        rot.z = 0.0f;
        MBModelPosSetV(modelId, &hanaPos);
        MBModelRotSetV(modelId, &rot);
        HuPrcVSleep();
    }
    obj->work[0]++;
    MBModelDispSet(modelId, 0);
    if (soundId >= 0) {
        MBAudFXStop(soundId);
    }
    soundId = -1;
    if (MBPlayerStarGet(playerNo) >= 999) {
        MBWinCreate(0, 0xC0005, MBGuideSpeakerNoGet());
        MBTopWinWait();
    } else {
        starResult = MBMasuStarExec(playerNo, starMasu);
    }
    if (!starResult) {
        MBWipeDissolveFadeOut();
        MBStarMasuDispSet(GwPlayer[GwSystem.turnPlayerNo].masuId, 0);
        MBWipeDissolveFadeIn();
    }
    MBPlayerMotionKill(playerNo, motId[0]);
    MBPlayerMotionKill(otherNo, motId[1]);
    HuPrcEnd();
}

void MBCapsuleHanachanDestroy(void)
{
}

static void HanachanObjUpdate(OMOBJ *obj)
{
    CAPSULEWORK *work = obj->data;
    Vec pos;
    Vec rot;
    Vec offset;
    Vec vel;
    GXColor color;
    int particleNo;
    Mtx matrix;

    if (MBKillCheck()) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (obj->work[0]) {
        case 0:
            if (!MBModelDispGet(work->effectModelId)) {
                return;
            }
            MBModelPosGet(work->effectModelId, &pos);
            MBModelRotGet(work->effectModelId, &rot);
            pos.y += 50.0f;
            offset.x = 100.0f * (1.5f * (-0.5f + MBCapsuleEffRandF()));
            offset.y = 100.0f * (-0.5f + MBCapsuleEffRandF());
            offset.z = -100.0f * (1.0f + 0.5f * MBCapsuleEffRandF());
            mtxRot(matrix, rot.x, rot.y, rot.z);
            PSMTXMultVec(matrix, &offset, &offset);
            PSVECAdd(&pos, &offset, &pos);
            vel.x = 0.0f;
            vel.y = 0.0f;
            vel.z = 0.0f;
            MBCapsuleEffColorSet(&color, MBRandMod(0x10000 - 0x8000));
            particleNo = MBCapsuleGlowEffAdd(work->glowObj, pos, vel,
                (u32)(60.0f * (1.0f + 0.5f * MBCapsuleEffRandF())),
                100.0f * (0.15f + 0.025f * MBCapsuleEffRandF()),
                0.05f + 0.02f * MBCapsuleEffRandF(), 0.08166666f, color);
            break;
        default:
            omDelObjEx(MBObjMan, obj);
            return;
    }
}

/* Cannon capsule: the player is loaded into the cannon and shot towards a space ahead. */
void MBCapsuleTaihou(void)
{
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    CAPSULEMOTION motionWork;
    CAPSULEMOTION *motion = &motionWork;
    Mtx rotMtx;
    Mtx mtxA;
    Mtx mtxB;
    Vec vec60;
    Vec vec54;
    Vec vec48;
    Vec rot;
    Vec startPos;
    Vec vec24;
    Vec effPos;
    int playerNo;
    int masuId;
    int shootMasu;
    int motId;
    int modelId;
    int cannonId;
    int effModelId;
    int soundId;
    int sleepTime;
    int steps;
    int i;
    float t;
    float s;
    float dist;
    float speed;
    float yaw;
    float pitch;
    float maxTime;

    MBCapsuleReadyWait(work);
    work->explodeObj = MBCapsuleExplodeEffCreate();
    playerNo = work->playerNo;
    masuId = GwPlayer[playerNo].masuId;
    shootMasu = TaihouMasuGet(masuId);
    if (shootMasu <= 0) {
        shootMasu = masuId;
    }
    memset(motion, 0, sizeof(CAPSULEMOTION));
    MBMasuPosGet(masuId, &startPos);
    startPos.y += 100.0f;
    MBMasuPosGet(shootMasu, &vec24);
    vec24.y += 50.0f;
    MBCapsuleMotionSet(motion, &startPos, &vec24, 1.0f);
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) != -1) {
        HuPrcVSleep();
    }
    motId = MBPlayerMotionCreate(playerNo, 0xB00008);
    HuPrcVSleep();
    MBPlayerCommonMotionCreate(playerNo, 0xB);
    HuPrcVSleep();
    modelId = MBCapsuleModelCreate(work->objWork, 0xF0051, NULL, 0, 2, 0);
    MBModelMasuHookSet(modelId, masuId);
    MBModelMasuHookAttrSet(modelId, 2);
    MBModelRotSet(modelId, 0.0f, 180.0f, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
    MBMotionTimeSet(modelId, 0.0f);
    MBModelDispSet(modelId, 0);
    cannonId = MBCapsuleModelCreate(work->objWork, 0xF0050, NULL, 0, 2, 0);
    MBModelHookSet(modelId, "center", cannonId);
    MBMotionSpeedSet(modelId, 0.0f);
    MBPlayerMotionSet(playerNo, 5, 0);
    MBPlayerPosFixSnapSet(playerNo, 0);
    for (i = 0; i < 30u; i++) {
        t = i / 30.0f;
        MBMasuPosGet(masuId, &vec24);
        vec24.y += 300.0 * sin((M_PI * (90.0f * t)) / 180.0f);
        MBPlayerPosSetV(playerNo, &vec24);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x443);
    MBPlayerMotionShiftSet(playerNo, motId, 0.0f, 8.0f, 0);
    for (i = 0; i < 30u; i++) {
        t = i / 30.0f;
        MBMasuPosGet(masuId, &vec24);
        vec24.y += 300.0 * sin((M_PI * (90.0f + 90.0f * t)) / 180.0f);
        vec24.y += 100.0f * t;
        MBPlayerPosSetV(playerNo, &vec24);
        s = 0.5 + 0.5 * cos((M_PI * (90.0f * t)) / 180.0f);
        MBPlayerScaleSet(playerNo, s, s, s);
        s = t + 0.5 * sin((M_PI * (180.0f * t)) / 180.0f);
        MBModelScaleSet(modelId, s, s, s);
        MBModelDispSet(modelId, 1);
        HuPrcVSleep();
    }
    MBPlayerDispSet(playerNo, 0);
    MBModelScaleSet(modelId, 1.0f, 1.0f, 1.0f);
    MBCameraViewSet(playerNo, 1);
    MBCameraMotionWait();
    while (motion->doneF == 0) {
        HuPrcVSleep();
    }
    vec60 = motion->start;
    vec54 = motion->end;
    PSVECSubtract(&vec54, &vec60, &vec24);
    dist = PSVECMag(&vec24);
    sleepTime = (int)(dist / 40.0f);
    if ((u32)sleepTime < 45) {
        sleepTime = 45;
    }
    speed = dist / 3.0f;
    if (speed < 500.0f) {
        speed = 500.0f;
    }
    yaw = 180.0 * (atan2(vec24.x, vec24.z) / M_PI);
    pitch = 180.0 * (atan2(-vec24.y, sqrtf(vec24.x * vec24.x + vec24.z * vec24.z)) / M_PI);
    if (masuId == shootMasu) {
        pitch = 0.0f;
        yaw = 180.0f;
        speed = 500.0f;
    }
    for (i = 1; i <= 90u; i++) {
        t = i / 90.0f;
        MBModelRotSet(modelId, 0.0f,
            180.0 + 45.0 * ((yaw / fabs(yaw)) * sin((M_PI * (360.0f * t)) / 180.0f)), 0.0f);
        HuPrcVSleep();
    }
    steps = (int)fabs(yaw / 2.5f);
    for (i = 1; i <= steps; i++) {
        t = (float)i / (float)steps;
        MBModelRotSet(modelId, 0.0f, 180.0 + yaw * sin((M_PI * (90.0f * t)) / 180.0f), 0.0f);
        HuPrcVSleep();
    }
    maxTime = MBMotionMaxTimeGet(modelId);
    for (i = 1; i <= 120u; i++) {
        t = i / 120.0f;
        mtxRot(rotMtx, 45.0 * -sin((M_PI * (180.0f * t)) / 180.0f), 0.0f, 0.0f);
        MBModelMtxSet(cannonId, rotMtx);
        HuPrcVSleep();
    }
    if (masuId != shootMasu) {
        steps = (int)fabs((90.0f + pitch) / 1.5f);
        for (i = 1; i <= steps; i++) {
            t = (float)i / (float)steps;
            mtxRot(rotMtx, (-pitch - 90.0f) * sin((M_PI * (90.0f * t)) / 180.0f), 0.0f, 0.0f);
            MBModelMtxSet(cannonId, rotMtx);
            HuPrcVSleep();
        }
    }
    HuPrcSleep(12);
    MBMotionSpeedSet(cannonId, 1.0f);
    MBMotionTimeSet(cannonId, 0.0f);
    HuPrcSleep(9);
    MBPlayerFlagSet(masuId);
    MBAudFXPlay(0x444);
    if (masuId != shootMasu) {
        rot.x = pitch;
        rot.y = yaw;
        rot.z = 0.0f;
        vec24.x = vec24.y = vec24.z = 0.0f;
        TaihouShootCreate(playerNo, modelId, cannonId, shootMasu, (int)(0.75 * motion->time),
            -(90.0f - pitch), speed, &vec24, &rot, &motion->end, 0, 1);
        MBMasuNextSet(shootMasu);
        HuPrcSleep(sleepTime + 15);
        for (i = 0; i < 12u; i++) {
            t = i / 12.0f;
            s = cos((M_PI * (90.0f * t)) / 180.0f);
            MBModelScaleSet(modelId, s, s, s);
            HuPrcVSleep();
        }
        MBModelDispSet(modelId, 0);
        while (TaihouShootF[playerNo]) {
            HuPrcVSleep();
        }
        MBCameraMotionWait();
        MBCameraPlayerViewNextSet(playerNo, 0);
        MBCameraMotionWait();
        MBPlayerFlagReset(masuId);
        MBPlayerPosFix2(-2, masuId, 0);
    } else {
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), "center", mtxA);
        Hu3DModelObjMtxGet(MBModelIDGet(cannonId), "can_mast", mtxB);
        PSMTXConcat(mtxA, mtxB, mtxA);
        vec48.x = mtxA[0][3];
        vec48.y = mtxA[1][3];
        vec48.z = mtxA[2][3];
        vec54 = vec48;
        vec60 = vec54;
        MBCameraViewSet(playerNo, 0);
        rot.x = pitch;
        rot.y = yaw;
        rot.z = 0.0f;
        vec24.x = vec24.z = 0.0f;
        vec24.y = 50.0f;
        TaihouShootCreate(playerNo, modelId, cannonId, masuId, 45, -(90.0f - pitch), 1000.0f,
            &vec24, &rot, NULL, 1, 0);
        HuPrcSleep(60);
        MBCameraMotionWait();
        MBCameraPlayerViewNextSet(playerNo, 0);
        MBCameraMotionWait();
        soundId = MBAudFXPlay(0x448);
        MBModelAttrSet(cannonId, 0x40000001);
        for (i = 1; i <= 60u; i++) {
            t = i / 60.0f;
            MBModelRotSet(modelId, t * (10.0 * sin((M_PI * (1440.0f * t)) / 180.0f)), 0.0f,
                t * (10.0 * -sin((M_PI * (1440.0f * t)) / 180.0f)));
            HuPrcVSleep();
        }
        if (soundId >= 0) {
            MBAudFXStop(soundId);
        }
        MBAudFXPlay(0x323);
        MBMasuPosGet(masuId, &effPos);
        effPos.y += 75.0f;
        effPos.z += 50.0f;
        effModelId = MBCapsuleModelCreate(work->objWork, 0xF0042, NULL, 0, 0, 0);
        MBModelPosSetV(effModelId, &effPos);
        MBModelLayerSet(effModelId, 3);
        MBModelScaleSet(effModelId, 1.5f, 1.5f, 1.5f);
        MBMotionSpeedSet(effModelId, 1.0f);
        HuPrcSleep(10);
        MBModelDispSet(modelId, 0);
        HuPrcSleep(5);
        MBMasuPosGet(masuId, &vec48);
        MBPlayerPosSetV(playerNo, &vec48);
        MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
        MBPlayerPosFixSnapSet(playerNo, 1);
        MBPlayerDispSet(playerNo, 1);
        MBPlayerMotionSet(playerNo, 0xB, 0x40000001);
        HuPrcSleep(60);
    }
    MBPlayerFlagReset(masuId);
    HuPrcSleep(60);
    MBCapsulePlayerIdleSet();
    while (MBCapsuleExplodeEffAnimGet(work->explodeObj) > 0) {
        HuPrcVSleep();
    }
    MBPlayerMotionKill(playerNo, motId);
    MBPlayerCommonMotionKill(playerNo, 0xB);
    HuPrcEnd();
}

/* Team cannon capsule: both players of the team are loaded into the cannon and shot out in turn. */
void MBCapsuleTaihouTeam(void)
{
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    CAPSULEMOTION motionWork[2];
    CAPSULEMOTION *motion0 = &motionWork[0];
    CAPSULEMOTION *motion1 = &motionWork[1];
    Mtx rotMtx;
    Mtx mtxA;
    Mtx mtxB;
    Vec cornerOfs[2];
    Vec startPos[2];
    Vec dstPos[2];
    Vec start;
    Vec end;
    Vec pos;
    Vec rot;
    Vec masuPos;
    Vec ofs;
    Vec hopPos;
    Vec effPos;
    s16 playerList[3];
    int playerNo;
    int otherNo;
    int masuId;
    int shootMasu;
    int soundId;
    int motId;
    int motId2;
    int modelId;
    int cannonId;
    int effModelId;
    int sleepTime;
    int steps;
    float maxTime;
    int hopF;
    int hopF2;
    int i;
    float t;
    float t1;
    float t2;
    float s;
    float t3;
    float scale;
    float scale2;
    float dist;
    float speed;
    float yaw;
    float pitch;

    MBCapsuleReadyWait(work);
    work->explodeObj = MBCapsuleExplodeEffCreate();
    playerNo = work->playerNo;
    otherNo = MBPlayerOtherGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    shootMasu = TaihouMasuGet(masuId);
    if (shootMasu <= 0) {
        shootMasu = masuId;
    }
    playerList[0] = playerNo;
    playerList[1] = otherNo;
    playerList[2] = -1;
    MBPlayerPosFixCorner(shootMasu, playerList, cornerOfs);
    MBMasuPosGet(shootMasu, &masuPos);
    PSVECSubtract(&cornerOfs[0], &masuPos, &cornerOfs[0]);
    PSVECSubtract(&cornerOfs[1], &masuPos, &cornerOfs[1]);
    memset(motionWork, 0, sizeof(motionWork));
    MBMasuPosGet(masuId, &masuPos);
    masuPos.y += 100.0f;
    MBMasuPosGet(shootMasu, &ofs);
    ofs.y += 50.0f;
    startPos[0] = startPos[1] = masuPos;
    PSVECAdd(&ofs, &cornerOfs[0], &dstPos[0]);
    PSVECAdd(&ofs, &cornerOfs[1], &dstPos[1]);
    MBCapsuleBezier(motionWork, startPos, dstPos, 0, 2);
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) != -1) {
        HuPrcVSleep();
    }
    motId = MBPlayerMotionCreate(playerNo, 0xB00008);
    motId2 = MBPlayerMotionCreate(otherNo, 0xB00008);
    MBPlayerCommonMotionCreate(playerNo, 0xB);
    MBPlayerCommonMotionCreate(otherNo, 0xB);
    modelId = MBCapsuleModelCreate(work->objWork, 0xF0051, NULL, 0, 2, 0);
    MBModelMasuHookSet(modelId, masuId);
    MBModelMasuHookAttrSet(modelId, 2);
    MBModelRotSet(modelId, 0.0f, 180.0f, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
    MBMotionTimeSet(modelId, 0.0f);
    MBModelDispSet(modelId, 0);
    cannonId = MBCapsuleModelCreate(work->objWork, 0xF0050, NULL, 0, 2, 0);
    MBModelHookSet(modelId, "center", cannonId);
    MBMotionSpeedSet(modelId, 0.0f);
    MBMasuPosGet(masuId, &hopPos);
    hopPos.y += 100.0f;
    MBPlayerMotionSet(playerNo, 5, 0);
    MBPlayerPosFixSnapSet(playerNo, 0);
    MBPlayerPosGet(playerNo, &start);
    hopF = 0;
    for (i = 1; i <= 90u; i++) {
        t = i / 90.0f;
        t1 = i / 45.0f;
        if (t1 > 1.0f) {
            t1 = 1.0f;
        }
        t2 = (u32)(i - 24) / 60.0f;
        if (t2 > 1.0f) {
            t2 = 1.0f;
        }
        t3 = (u32)(i - 30) / 30.0f;
        if (t3 > 1.0f) {
            t3 = 1.0f;
        }
        scale = 1.0f - 0.5f * t1;
        MBCapsuleVecChase(t1, &start, &hopPos, &pos);
        pos.y += 250.0 * sin((M_PI * (180.0f * t1)) / 180.0f);
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerScaleSet(playerNo, scale, scale, scale);
        if (t1 >= 1.0f) {
            MBPlayerDispSet(playerNo, 0);
        }
        if (t1 > 0.5f && hopF == 0) {
            MBPlayerMotionShiftSet(playerNo, motId, 0.0f, 8.0f, 0);
            hopF = 1;
        }
        if (i == 24u) {
            MBPlayerMotionSet(otherNo, 5, 0);
            MBPlayerPosFixSnapSet(otherNo, 0);
            MBPlayerPosGet(otherNo, &end);
            hopF2 = 0;
        } else if (i > 24u) {
            scale2 = 1.0f - 0.5f * t2;
            MBCapsuleVecChase(t2, &end, &hopPos, &pos);
            pos.y += 350.0 * sin((M_PI * (180.0f * t2)) / 180.0f);
            MBPlayerPosSetV(otherNo, &pos);
            MBPlayerScaleSet(otherNo, scale2, scale2, scale2);
            if (t2 >= 1.0f) {
                MBPlayerDispSet(otherNo, 0);
            }
            if (t2 > 0.5f && hopF2 == 0) {
                MBPlayerMotionShiftSet(otherNo, motId2, 0.0f, 8.0f, 0);
                hopF2 = 1;
            }
        }
        if (i >= 30u) {
            if (i == 30) {
                MBAudFXPlay(0x443);
            }
            s = t3 + 0.5 * sin((M_PI * (180.0f * t3)) / 180.0f);
            MBModelScaleSet(modelId, s, s, s);
            MBModelDispSet(modelId, 1);
        }
        HuPrcVSleep();
    }
    MBPlayerDispSet(playerNo, 0);
    MBPlayerDispSet(otherNo, 0);
    MBModelScaleSet(modelId, 1.0f, 1.0f, 1.0f);
    MBCameraViewSet(otherNo, 1);
    MBCameraMotionWait();
    while (motion1->doneF == 0) {
        HuPrcVSleep();
    }
    start = motion0->start;
    end = motion0->end;
    PSVECSubtract(&end, &start, &ofs);
    dist = PSVECMag(&ofs);
    sleepTime = (int)(dist / 40.0f);
    if ((u32)sleepTime < 45) {
        sleepTime = 45;
    }
    speed = dist / 3.0f;
    if (speed < 500.0f) {
        speed = 500.0f;
    }
    yaw = 180.0 * (atan2(ofs.x, ofs.z) / M_PI);
    pitch = 180.0 * (atan2(-ofs.y, sqrtf(ofs.x * ofs.x + ofs.z * ofs.z)) / M_PI);
    if (masuId == shootMasu) {
        pitch = 0.0f;
        yaw = 180.0f;
        speed = 500.0f;
    }
    for (i = 1; i <= 150u; i++) {
        t = i / 150.0f;
        MBModelRotSet(modelId, 0.0f,
            180.0 + 45.0 * ((yaw / fabs(yaw)) * sin((M_PI * (360.0f * t)) / 180.0f)), 0.0f);
        HuPrcVSleep();
    }
    steps = (int)fabs(yaw / 2.5f);
    for (i = 1; i <= steps; i++) {
        t = (float)i / (float)steps;
        MBModelRotSet(modelId, 0.0f, 180.0 + yaw * sin((M_PI * (90.0f * t)) / 180.0f), 0.0f);
        HuPrcVSleep();
    }
    maxTime = MBMotionMaxTimeGet(modelId);
    for (i = 1; i <= 120u; i++) {
        t = i / 120.0f;
        mtxRot(rotMtx, 45.0 * -sin((M_PI * (180.0f * t)) / 180.0f), 0.0f, 0.0f);
        MBModelMtxSet(cannonId, rotMtx);
        HuPrcVSleep();
    }
    if (masuId != shootMasu) {
        steps = (int)fabs((90.0f + pitch) / 1.5f);
        for (i = 1; i <= steps; i++) {
            t = (float)i / (float)steps;
            mtxRot(rotMtx, (-pitch - 90.0f) * sin((M_PI * (90.0f * t)) / 180.0f), 0.0f, 0.0f);
            MBModelMtxSet(cannonId, rotMtx);
            HuPrcVSleep();
        }
    }
    HuPrcSleep(12);
    MBPlayerFlagSet(masuId);
    MBCameraViewSet(playerNo, 1);
    MBCameraMotionWait();
    MBMotionSpeedSet(cannonId, 1.0f);
    MBMotionTimeSet(cannonId, 0.0f);
    HuPrcSleep(12);
    MBAudFXPlay(0x444);
    if (masuId != shootMasu) {
        rot.x = pitch;
        rot.y = yaw;
        rot.z = 0.0f;
        ofs = cornerOfs[0];
        TaihouShootCreate(playerNo, modelId, cannonId, shootMasu, (int)(0.75 * motion0->time),
            -(90.0f - pitch), speed, &ofs, &rot, &motion0->end, 0, 1);
        MBMasuNextSet(shootMasu);
        HuPrcSleep(24);
        MBMotionSpeedSet(cannonId, 1.0f);
        MBMotionTimeSet(cannonId, 0.0f);
        HuPrcSleep(12);
        MBAudFXPlay(0x444);
        rot.x = pitch;
        rot.y = yaw;
        rot.z = 0.0f;
        ofs = cornerOfs[1];
        TaihouShootCreate(otherNo, modelId, cannonId, shootMasu, (int)(0.75 * motion1->time),
            -(90.0f - pitch), speed, &ofs, &rot, &motion1->end, 0, 1);
        HuPrcSleep(sleepTime + 15);
        for (i = 0; i < 12u; i++) {
            t = i / 12.0f;
            s = cos((M_PI * (90.0f * t)) / 180.0f);
            MBModelScaleSet(modelId, s, s, s);
            HuPrcVSleep();
        }
        MBModelDispSet(modelId, 0);
        while (TaihouShootF[otherNo]) {
            HuPrcVSleep();
        }
        MBCameraMotionWait();
        MBCameraPlayerViewNextSet(playerNo, 0);
        MBCameraMotionWait();
        MBPlayerFlagReset(masuId);
        MBPlayerPosFix2(-2, masuId, 0);
    } else {
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), "center", mtxA);
        Hu3DModelObjMtxGet(MBModelIDGet(cannonId), "can_mast", mtxB);
        PSMTXConcat(mtxA, mtxB, mtxA);
        pos.x = mtxA[0][3];
        pos.y = mtxA[1][3];
        pos.z = mtxA[2][3];
        end = pos;
        start = end;
        MBCameraViewSet(playerNo, 0);
        rot.x = pitch;
        rot.y = yaw;
        rot.z = 0.0f;
        ofs.x = ofs.z = 0.0f;
        ofs.y = 50.0f;
        TaihouShootCreate(playerNo, modelId, cannonId, masuId, 45, -(90.0f - pitch), 1000.0f, &ofs,
            &rot, NULL, 1, 0);
        HuPrcSleep(60);
        MBCameraMotionWait();
        MBCameraPlayerViewNextSet(playerNo, 0);
        MBCameraMotionWait();
        soundId = MBAudFXPlay(0x448);
        MBModelAttrSet(cannonId, 0x40000001);
        for (i = 1; i <= 60u; i++) {
            t = i / 60.0f;
            MBModelRotSet(modelId, t * (10.0 * sin((M_PI * (1440.0f * t)) / 180.0f)), 0.0f,
                t * (10.0 * -sin((M_PI * (1440.0f * t)) / 180.0f)));
            HuPrcVSleep();
        }
        if (soundId >= 0) {
            MBAudFXStop(soundId);
        }
        MBAudFXPlay(0x323);
        MBMasuPosGet(masuId, &effPos);
        effPos.y += 75.0f;
        effPos.z += 50.0f;
        effModelId = MBCapsuleModelCreate(work->objWork, 0xF0042, NULL, 0, 0, 0);
        MBModelPosSetV(effModelId, &effPos);
        MBModelLayerSet(effModelId, 3);
        MBModelScaleSet(effModelId, 1.5f, 1.5f, 1.5f);
        MBMotionSpeedSet(effModelId, 1.0f);
        HuPrcSleep(10);
        MBModelDispSet(modelId, 0);
        HuPrcSleep(5);
        MBMasuPosGet(masuId, &pos);
        PSVECAdd(&pos, &cornerOfs[0], &pos);
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
        MBPlayerScaleSet(playerNo, 1.0f, 1.0f, 1.0f);
        MBPlayerPosFixSnapSet(playerNo, 1);
        MBPlayerDispSet(playerNo, 1);
        MBPlayerMotionSet(playerNo, 0xB, 0x40000001);
        MBMasuPosGet(masuId, &pos);
        PSVECAdd(&pos, &cornerOfs[1], &pos);
        MBPlayerPosSetV(otherNo, &pos);
        MBPlayerRotSet(otherNo, 0.0f, 0.0f, 0.0f);
        MBPlayerScaleSet(otherNo, 1.0f, 1.0f, 1.0f);
        MBPlayerPosFixSnapSet(otherNo, 1);
        MBPlayerDispSet(otherNo, 1);
        MBPlayerMotionSet(otherNo, 0xB, 0x40000001);
        HuPrcSleep(60);
    }
    MBPlayerFlagReset(masuId);
    HuPrcSleep(60);
    MBCapsulePlayerIdleSet();
    while (MBCapsuleExplodeEffAnimGet(work->explodeObj) > 0) {
        HuPrcVSleep();
    }
    MBPlayerMotionKill(playerNo, motId);
    MBPlayerMotionKill(otherNo, motId2);
    MBPlayerCommonMotionKill(playerNo, 0xB);
    MBPlayerCommonMotionKill(otherNo, 0xB);
    HuPrcEnd();
}

void MBCapsuleTaihouDestroy(void)
{
}

/* Picks a random space ahead of the given one for the cannon to shoot the player to. */
static int TaihouMasuGet(int masuId)
{
    s16 cand[0x100];
    s16 tbl[0x100];
    Vec pos;
    Vec pos2;
    Vec diff;
    s16 depth;
    s16 i;
    s16 count;
    s16 angle;
    float range;

    depth = 11 + MBRandMod(5);
    memset(tbl, 0, sizeof(tbl));
    TaihouPathCheck(tbl, masuId, depth, 10, masuId);
    for (i = 1, count = 0; i < MBMasuNumGet(); i++) {
        if (masuId != i && tbl[i]) {
            count++;
        }
    }
    if (count <= 0) {
        TaihouPathCheck(tbl, masuId, depth, 1, masuId);
    }
    MBMasuPosGet(masuId, &pos);
    range = 3000.0f + 0.5f * (100.0f * GwSystem.turnNo);
    if (range > 6000.0f) {
        range = 6000.0f;
    }
    for (i = 1, count = 0; i < MBMasuNumGet(); i++) {
        if (masuId != i && tbl[i]) {
            MBMasuPosGet(i, &pos2);
            PSVECSubtract(&pos2, &pos, &diff);
            angle = 180.0 * (atan2(diff.x, diff.z) / M_PI);
            if (fabs(MBCapsuleAngleWrap(angle, 180.0f)) < 45.0) {
                if (sqrtf(diff.x * diff.x + diff.z * diff.z) < range) {
                    cand[count] = i;
                    count++;
                }
            }
        }
    }
    if (count <= 0) {
        for (i = 1, count = 0; i < MBMasuNumGet(); i++) {
            if (masuId != i && tbl[i]) {
                cand[count] = i;
                count++;
            }
        }
    }
    if (count > 0) {
        return cand[MBRandMod(count)];
    }
    return masuId;
}

/* Marks every space reachable within the given number of displayed spaces. */
static void TaihouPathCheck(s16 *tbl, int masuId, int depth, int count, int fromMasu)
{
    s16 path[10];
    s16 pathNum;
    s16 i;
    int skip;

    skip = 0;
    if (!MBCapsuleMasuMoveCheck(masuId) && count <= 0
        && (MBMasuTypeGet(masuId) == 1 || MBMasuTypeGet(masuId) == 2)) {
        tbl[masuId] = 1;
    }
    if (MBMasuDispCheck(masuId)) {
        if (--depth < 0) {
            return;
        }
        count--;
    }
    pathNum = MBMasuPathCheck(masuId, path, 3);
    for (i = 0; i < pathNum; i++) {
        if (fromMasu == path[i]) {
            continue;
        }
        skip = 0;
        if (i == 0 && (MBMasuMoveFlagGet(masuId) & 0x4000)) {
            continue;
        }
        TaihouPathCheck(tbl, path[i], depth, count, masuId);
    }
}

static void TaihouShootCreate(int playerNo, int a, int b, int c, int d, float f1, float f2, Vec *e,
    Vec *f, Vec *g, int h, int i)
{
    OMOBJ *obj;
    TAIHOUSHOOTWORK *shoot;
    void *workData;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, TaihouShootUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP, sizeof(TAIHOUSHOOTWORK), 0x10000000);
    shoot = obj->data = workData;
    memset(shoot, 0, sizeof(TAIHOUSHOOTWORK));
    omVibrate(playerNo, 20, 7, 3);
    shoot->playerNo = playerNo;
    shoot->modelId = a;
    shoot->cannonId = b;
    shoot->masuId = c;
    shoot->pitch = f1;
    shoot->spin = 0.0f;
    shoot->arc = f2;
    shoot->sameMasuF = h;
    shoot->camF = i;
    shoot->state = 0;
    shoot->timer = 0;
    shoot->unk2C = 0;
    shoot->time = d;
    shoot->offset = *e;
    shoot->rot = *f;
    if (g) {
        shoot->camEnd = *g;
    }
    shoot->effObj = MBCapsuleExhaustEffCreate();
    TaihouShootF[playerNo] = 1;
}

/* Flies the player out of the cannon along the shot path, then plays the landing burst. */
static void TaihouShootUpdate(OMOBJ *obj)
{
    TAIHOUSHOOTWORK *shoot = obj->data;
    Mtx rotMtx;
    Mtx mtxA;
    Mtx mtxB;
    Vec pos;
    Vec rot;
    Vec dir;
    Vec dustPos;
    GXColor color;
    int i;
    int effNo;
    float t;
    float scale;
    float yaw;
    float pitch;

    if (MBKillCheck() || obj->work[3] != 0) {
        if (!MBKillCheck()) {
            MBCapsuleExplodeEffKill(shoot->effObj);
        }
        TaihouShootF[shoot->playerNo] = 0;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (shoot->state) {
        case 0:
        case 1:
        case 2:
            t = 1.0f;
            if (t >= 1.0f) {
                GwPlayer[shoot->playerNo].masuIdNext = shoot->masuId;
                MBCameraQuakeSet(12, 200.0f);
                Hu3DModelObjMtxGet(MBModelIDGet(shoot->modelId), "center", mtxA);
                Hu3DModelObjMtxGet(MBModelIDGet(shoot->cannonId), "can_mast", mtxB);
                PSMTXConcat(mtxA, mtxB, mtxA);
                pos.x = mtxA[0][3];
                pos.y = mtxA[1][3];
                pos.z = mtxA[2][3];
                rot.x = 90.0f + shoot->rot.x;
                rot.y = shoot->rot.y;
                rot.z = 0.0f;
                MBCapsuleDustHeavyAdd2(shoot->effObj, pos, rot, 0x40);
                shoot->lastPos = pos;
                shoot->startPos = shoot->lastPos;
                MBMasuPosGet(shoot->masuId, &shoot->endPos);
                PSVECAdd(&shoot->endPos, &shoot->offset, &shoot->endPos);
                shoot->endPos.y += 50.0f;
                MBPlayerMotionSet(shoot->playerNo, 1, 0x40000001);
                MBPlayerMotionSpeedSet(shoot->playerNo, 0.0f);
                MBPlayerPosSetV(shoot->playerNo, &pos);
                MBPlayerScaleSet(shoot->playerNo, 1.0f, 1.0f, 1.0f);
                if (shoot->camF == 0) {
                    MBCapsuleVecChase(0.1f, &shoot->startPos, &shoot->endPos, &pos);
                    pos.y += shoot->arc * sin(0.3141592653589793);
                } else {
                    MBCapsuleCameraSet(&shoot->startPos, &shoot->camEnd, &shoot->endPos);
                    MBCapsuleCameraCalc(0.1f, &shoot->startPos, &shoot->camEnd, &shoot->endPos,
                        &pos);
                    PSVECSubtract(&shoot->camEnd, &shoot->startPos, &dustPos);
                }
                PSVECSubtract(&pos, &shoot->lastPos, &dir);
                MBCapsuleVecRotGet(&dir, &rot);
                shoot->pitch = 90.0f + rot.x;
                shoot->timer = 0;
                shoot->state++;
            }
            break;
        case 3:
            t = (float)++shoot->timer / (float)shoot->time;
            if (t < 0.5f) {
                scale = 0.5f + t;
            } else {
                scale = 1.0f;
            }
            if (shoot->camF == 0) {
                MBCapsuleVecChase(t, &shoot->startPos, &shoot->endPos, &pos);
                pos.y += shoot->arc * sin((M_PI * (180.0f * t)) / 180.0f);
            } else {
                MBCapsuleCameraSet(&shoot->startPos, &shoot->camEnd, &shoot->endPos);
                MBCapsuleCameraCalc(t, &shoot->startPos, &shoot->camEnd, &shoot->endPos, &pos);
            }
            MBPlayerPosSetV(shoot->playerNo, &pos);
            MBPlayerRotSet(shoot->playerNo, 0.0f, shoot->rot.y, 0.0f);
            MBPlayerScaleSet(shoot->playerNo, scale, scale, scale);
            MBPlayerDispSet(shoot->playerNo, 1);
            PSVECSubtract(&pos, &shoot->lastPos, &dir);
            MBCapsuleVecRotGet(&dir, &rot);
            shoot->pitch = MBCapsuleAngleLerp(90.0f + rot.x, shoot->pitch, 10.0f);
            rot.x = shoot->pitch;
            MBPlayerRotSetV(shoot->playerNo, &rot);
            shoot->spin += 20.0f;
            mtxRot(rotMtx, 0.0f, shoot->spin, 0.0f);
            MBPlayerMtxSet(shoot->playerNo, rotMtx);
            shoot->lastPos = pos;
            dir.x = dir.y = dir.z = 0.0f;
            color.r = 192.0f + 63.0f * MBCapsuleEffRandF();
            color.g = 192.0f + 63.0f * MBCapsuleEffRandF();
            color.b = 192.0f + 63.0f * MBCapsuleEffRandF();
            color.a = 127.0 * cos((M_PI * (90.0f * t)) / 180.0f) + 63.0f * MBCapsuleEffRandF();
            MBCapsuleExplodeEffAdd(shoot->effObj, pos, dir,
                100.0f * (0.5f + 0.5f * MBCapsuleEffRandF()), 10.0f * (-0.5f + MBCapsuleEffRandF()),
                0.5f + 0.3f * MBCapsuleEffRandF(), color);
            if (t >= 1.0f) {
                PSMTXIdentity(rotMtx);
                MBPlayerMtxSet(shoot->playerNo, rotMtx);
                MBPlayerRotSet(shoot->playerNo, 0.0f, 0.0f, 0.0f);
                MBPlayerPosSetV(shoot->playerNo, &shoot->endPos);
                if (shoot->sameMasuF == 0) {
                    GwPlayer[shoot->playerNo].masuId = shoot->masuId;
                    MBPlayerPosFixSnapSet(shoot->playerNo, 1);
                    MBPlayerMotionSet(shoot->playerNo, 0xB, 0x40000001);
                    MBCameraQuakeSet(21, 400.0f);
                    MBAudFXPlay(0x323);
                    dustPos = pos;
                    dustPos.y -= 50.0f;
                    MBCapsuleDustHeavyAdd(shoot->effObj, dustPos);
                    MBCapsuleDustHeavyAdd(shoot->effObj, dustPos);
                    shoot->timer = 0;
                    shoot->state++;
                } else {
                    MBPlayerDispSet(shoot->playerNo, 0);
                    shoot->timer = 0;
                    shoot->state += 2;
                }
            }
            break;
        case 4:
            pos = shoot->endPos;
            for (i = 0; i < 8; i++) {
                dustPos.x = pos.x + 1.25f * (100.0f * (-0.5f + MBCapsuleEffRandF()));
                dustPos.y = pos.y + 1.5f * (100.0f * MBCapsuleEffRandF());
                dustPos.z = pos.z + 100.0f * MBCapsuleEffRandF();
                t = 0.15f * (100.0f * (0.5f + 0.75f * MBCapsuleEffRandF()));
                pitch = 90.0f;
                yaw = 360.0f * MBCapsuleEffRandF();
                dir.x = t * (sin((M_PI * yaw) / 180.0f) * cos((M_PI * pitch) / 180.0f));
                dir.y = t * sin((M_PI * pitch) / 180.0f);
                dir.z = t * (cos((M_PI * yaw) / 180.0f) * cos((M_PI * pitch) / 180.0f));
                color.r = 192.0f + 63.0f * MBCapsuleEffRandF();
                color.g = 192.0f + 63.0f * MBCapsuleEffRandF();
                color.b = 192.0f + 63.0f * MBCapsuleEffRandF();
                color.a = 127.0 * cos((M_PI * (90.0f * t)) / 180.0f) + 63.0f * MBCapsuleEffRandF();
                effNo = MBCapsuleExplodeEffAdd(shoot->effObj, dustPos, dir,
                    100.0f * (1.0f + 0.5f * MBCapsuleEffRandF()),
                    5.0f * (-0.5f + MBCapsuleEffRandF()), 0.4f + 0.2f * MBCapsuleEffRandF(), color);
                MBCapsuleExplodeEffScaleSet(shoot->effObj, effNo, 0.95f);
            }
            if (++shoot->timer > 5) {
                shoot->timer = 0;
                shoot->state++;
            }
            break;
        case 5:
            if (MBCapsuleExplodeEffAnimGet(shoot->effObj) <= 0) {
                obj->work[3] = 1;
            }
            break;
    }
}

void MBCapsuleTaihouFlagSet(int flag)
{
    CapsuleTaihouF = flag;
}

void MBCapsuleHone(void)
{
    CAPSULEWORK *work = HuPrcCurrentGet()->property;
    Vec playerPos;
    Vec pos;
    int modelId;
    int i;
    float t;
    float scale;
    float sinScale;
    float yOfs;

    MBCapsuleReadyWait(work);
    work->explodeObj = MBCapsuleExplodeEffCreate();
    work->glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffBlendModeSet(work->glowObj, 1);
    MBPlayerPosGet(work->playerNo, &pos);
    pos.y += 250.0f;
    modelId = MBCapsuleModelCreate(work->objWork, 0xF0007, 0, 0, 0, 0);
    MBModelPosSet(modelId, pos.x, pos.y, pos.z);
    MBModelScaleSet(modelId, 1.0f, 1.0f, 1.0f);
    MBModelDispSet(modelId, 0);
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) < 3) {
        HuPrcVSleep();
    }
    MBModelDispSet(modelId, 1);
    work->effectModelId = modelId;
    HoneEffCreate(work);
    for (i = 0; i < 30.0f; i++) {
        t = i / 30.0f;
        scale = sin((M_PI * (180.0f * t)) / 180.0f) + 1.0;
        MBModelScaleSet(modelId, scale, scale, scale);
        HuPrcVSleep();
    }
    MBCapsuleBonusCoinGive(work->playerNo, work->capsuleNo, 0);
    for (i = 0; i < 60.0f || !MBCapsuleCoinGiveCheck(work->playerNo); i++) {
        t = i / 60.0f;
        MBPlayerPosGet(work->playerNo, &pos);
        pos.y += (100.0 * sin((M_PI * (360.0f * t)) / 180.0f)) * 0.1f + 250.0;
        MBModelPosSet(modelId, pos.x, pos.y, pos.z);
        HuPrcVSleep();
    }
    for (i = 1; i <= 10; i++) {
        t = i / 10.0f;
        MBPlayerPosGet(work->playerNo, &playerPos);
        pos.y = pos.y + t * ((250.0f + playerPos.y) - pos.y);
        MBModelPosSet(modelId, pos.x, pos.y, pos.z);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x441);
    for (i = 0; i < 90.0f; i++) {
        t = 1.0f - (i / 90.0f);
        yOfs = 50.0f + 200.0f * (t * t);
        sinScale = sin((M_PI * (180.0f * (t * t))) / 180.0f);
        MBPlayerPosGet(work->playerNo, &pos);
        pos.x += (sinScale * cos((M_PI * (2.0f * (360.0f * t))) / 180.0f)) * 100.0 * 1.5;
        pos.z += (sinScale * sin((M_PI * (2.0f * (360.0f * t))) / 180.0f)) * 100.0 * 1.5;
        pos.y += yOfs;
        MBModelPosSet(modelId, pos.x, pos.y, pos.z);
        MBModelScaleSet(modelId, t, t, t);
        HuPrcVSleep();
    }
    MBPlayerStatusEffSet(work->playerNo, 7);
    MBPlayerStatusEffCountSet(work->playerNo, 3);
    omVibrate(work->playerNo, 20, 4, 4);
    for (i = 0; i < 6.0f; i++) {
        HuPrcVSleep();
    }
    while (MBCapsuleGlowEffDispGet(work->glowObj) > 0) {
        HuPrcVSleep();
    }
    HuPrcEnd();
}

void MBCapsuleHoneDestroy(void)
{
}

OMOBJ *MBKinokoObjCreate(CAPSULEWORK *capWork, int capsuleNo)
{
    static KINOKOMDLTBL mdlTbl[] = {
        { 0, 0x000F004A },
        { 1, 0x000F004B },
        { 2, 0x000F004D },
        { 3, 0x000F004E },
        { 8, 0x000F004C },
        { -1, 0x000F004A },
    };
    OMOBJ *obj;
    KINOKOOBJWORK *kinoko;
    void *workData;
    Vec pos;
    int i;
    CAPSULEWORK *work = capWork;

    if (capsuleNo == 3) {
        MBAudFXPlay(0x43E);
    }
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, KinokoObjUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP, sizeof(KINOKOOBJWORK), 0x10000000);
    kinoko = obj->data = workData;
    memset(kinoko, 0, sizeof(KINOKOOBJWORK));
    MBPlayerPosGet(work->playerNo, &pos);
    pos.y += 250.0f;
    for (i = 0; mdlTbl[i].capsuleNo >= 0; i++) {
        if (capsuleNo == mdlTbl[i].capsuleNo) {
            break;
        }
    }
    kinoko->modelId = MBModelCreate(mdlTbl[i].dataNum, 0, 0);
    MBModelPosSetV(kinoko->modelId, &pos);
    MBModelScaleSet(kinoko->modelId, 0.001f, 0.001f, 0.001f);
    kinoko->capsuleNo = capsuleNo;
    kinoko->playerNo = work->playerNo;
    kinoko->mode = 0;
    kinoko->time = 0;
    kinoko->basePos = pos;
    kinoko->playerPos = kinoko->basePos;
    kinoko->startPos = kinoko->playerPos;
    kinoko->pos = kinoko->startPos;
    kinoko->glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffBlendModeSet(kinoko->glowObj, 1);
    kinoko->boostObj = MBCapsuleBoostEffCreate();
    return obj;
}

static void KinokoObjUpdate(OMOBJ *obj)
{
    KINOKOOBJWORK *kinoko;
    float scaleLimit;
    float t;
    float shrink;
    float rot;

    kinoko = obj->data;
    scaleLimit = 1.0f;
    if (MBKillCheck() || obj->work[0]) {
        if (!MBKillCheck()) {
            MBModelKill(kinoko->modelId);
            MBCapsuleGlowEffKill(kinoko->glowObj);
            MBCapsuleBoostEffKill(kinoko->boostObj);
        }
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (kinoko->mode) {
        case 0:
            t = ++kinoko->time / 30.0f;
            scaleLimit = t + sin((M_PI * (180.0f * t)) / 180.0f);
            MBModelScaleSet(kinoko->modelId, scaleLimit, scaleLimit, scaleLimit);
            if (t >= 1.0f) {
                kinoko->mode++;
                kinoko->time = 0;
            }
            break;
        case 1:
            t = ++kinoko->time / 60.0f;
            kinoko->pos = kinoko->basePos;
            kinoko->pos.y += 0.1f * (100.0 * sin((M_PI * (360.0f * t)) / 180.0f));
            MBModelPosSetV(kinoko->modelId, &kinoko->pos);
            break;
        case 2:
            kinoko->startPos = kinoko->pos;
            MBPlayerPosGet(kinoko->playerNo, &kinoko->playerPos);
            kinoko->mode++;
            kinoko->time = 0;
            /* fallthrough */
        case 3:
            t = 1.0f - (++kinoko->time / 90.0f);
            scaleLimit = t;
            shrink = sin((M_PI * (180.0f * (t * t))) / 180.0f);
            if (kinoko->capsuleNo == 8) {
                rot = 2.0f * (360.0f * t);
            } else {
                rot = 2.0f * (360.0f * -t);
            }
            MBPlayerPosGet(kinoko->playerNo, &kinoko->playerPos);
            kinoko->playerPos.y += 50.0f;
            MBCapsuleVecChase(t, &kinoko->playerPos, &kinoko->startPos, &kinoko->pos);
            kinoko->pos.x += (shrink * cos((M_PI * rot) / 180.0f)) * 100.0 * 1.5;
            kinoko->pos.z += (shrink * sin((M_PI * rot) / 180.0f)) * 100.0 * 1.5;
            MBModelPosSetV(kinoko->modelId, &kinoko->pos);
            MBModelScaleSet(kinoko->modelId, scaleLimit, scaleLimit, scaleLimit);
            if (t <= 0.0f) {
                MBModelDispSet(kinoko->modelId, 0);
                kinoko->mode++;
                kinoko->time = 0;
            }
            break;
        case 4:
            scaleLimit = 0.0f;
            if (++kinoko->time >= 60u) {
                obj->work[0] = 1;
                kinoko->mode++;
                kinoko->time = 0;
            }
            break;
    }
    if (kinoko->capsuleNo != 8) {
        KinokoEffCreate(kinoko->glowObj, kinoko->modelId, kinoko->capsuleNo, scaleLimit);
    } else {
        NKinokoEffCreate(kinoko->boostObj, kinoko->modelId, kinoko->capsuleNo, scaleLimit);
    }
}

void MBKinokoObjShrinkSet(OMOBJ *obj)
{
    KINOKOOBJWORK *kinoko = obj->data;

    if (kinoko->mode == 1) {
        MBAudFXPlay(0x441);
        kinoko->mode++;
    }
}

static void KinokoEffCreate(OMOBJ *glowObj, int modelId, int capsuleNo, float scaleLimit)
{
    Vec modelPos;
    GXColor color;
    float scale;
    float v;
    int glowNo;

    if (MBRandMod(0x10000 - 0x8000) & 1) {
        return;
    }
    MBModelPosGet(modelId, &modelPos);
    scale = scaleLimit;
    if (scale > 1.0f) {
        scale = 1.0f;
    }
    switch (capsuleNo) {
        case 0:
            v = MBCapsuleEffRandF();
            color.r = 192.0f + 63.0f * v;
            color.g = 192.0f + 63.0f * v;
            color.b = 192.0f + 63.0f * v;
            color.a = 192.0f + 63.0f * MBCapsuleEffRandF();
            break;
        case 1:
            MBCapsuleEffColorSet(&color, MBRandMod(0x10000 - 0x8000));
            color.a = 192.0f + 63.0f * MBCapsuleEffRandF();
            break;
        case 2:
            v = MBCapsuleEffRandF();
            color.r = 100.0f + 63.0f * v;
            color.g = 100.0f + 63.0f * v;
            color.b = 192.0f + 63.0f * v;
            color.a = 192.0f + 63.0f * MBCapsuleEffRandF();
            break;
        case 3:
            v = MBCapsuleEffRandF();
            color.r = 128.0f + 63.0f * v;
            color.g = 128.0f + 63.0f * v;
            color.b = 128.0f + 63.0f * v;
            color.a = 192.0f + 63.0f * MBCapsuleEffRandF();
            break;
        case 8:
            v = MBCapsuleEffRandF();
            color.r = 192.0f + 63.0f * v;
            color.g = 128.0f + 63.0f * v;
            color.b = 192.0f + 63.0f * v;
            color.a = 192.0f + 63.0f * MBCapsuleEffRandF();
            break;
    }
    glowNo = MBCapsuleKinokoGlowEffAdd(glowObj, modelPos,
        (int)(60.0f * (3.0f * (-0.5f + MBCapsuleEffRandF()) + 0.6f)),
        100.0f * scale * (0.25f + 0.1f * MBCapsuleEffRandF()), 100.0f * scale, 100.0f * scale,
        50.0f * scale, 2, &color);
    if (glowNo >= 0) {
        MBCapsuleKinokoGlowEffTimeSet(glowObj, glowNo, 1,
            (int)(80.0f + 20.0f * (-0.5f + MBCapsuleEffRandF())));
    }
}

static void NKinokoEffCreate(OMOBJ *boostObj, int modelId, int capsuleNo, float scaleLimit)
{
    Vec effectPos;
    Vec velocity;
    GXColor color;
    float v;
    float scale;
    int effNo;

    if (MBRandMod(0x10000 - 0x8000) & 1) {
        return;
    }
    MBModelPosGet(modelId, &effectPos);
    effectPos.x += 100.0f * (-0.5f + MBCapsuleEffRandF());
    effectPos.y += 100.0f * (-0.5f + MBCapsuleEffRandF());
    effectPos.z += 100.0f * MBCapsuleEffRandF() * 0.5f;
    scale = scaleLimit;
    if (scale > 1.0f) {
        scale = 1.0f;
    }
    v = MBCapsuleEffRandF();
    color.r = 128.0f + 63.0f * v;
    color.g = 64.0f + 63.0f * v;
    color.b = 128.0f + 63.0f * v;
    color.a = 128.0f + 63.0f * MBCapsuleEffRandF();
    velocity.x = 0.0f;
    velocity.y = 1.0f + 0.5f * MBCapsuleEffRandF();
    velocity.z = 0.0f;
    effNo = MBCapsuleBoostEffAdd(boostObj, effectPos, velocity,
        100.0f * scale * (0.25f + 0.1f * MBCapsuleEffRandF()),
        5.0f * (0.016666668f * MBCapsuleEffRandF()),
        (int)(60.0f * (1.0f + 0.5f * MBCapsuleEffRandF())), color);
}

static void HoneEffCreate(CAPSULEWORK *work)
{
    OMOBJ *obj;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, HoneEffUpdate);
    obj->data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(CAPSULEWORK), 0x10000000);
    memcpy(obj->data, work, sizeof(CAPSULEWORK));
}

static void HoneEffUpdate(OMOBJ *obj)
{
    CAPSULEWORK *work;
    Vec pos;
    Vec scale;
    GXColor color;
    float scaleLimit;
    float v;
    int modelId;
    int capsuleNo;
    int glowNo;

    if (MBKillCheck() || obj->work[0]) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    work = obj->data;
    modelId = work->effectModelId;
    capsuleNo = work->capsuleNo;
    MBModelPosGet(modelId, &pos);
    MBModelScaleGet(modelId, &scale);
    scaleLimit = scale.x;
    if (scaleLimit > 1.0f) {
        scaleLimit = 1.0f;
    }
    if (scaleLimit <= 0.2f || !MBModelDispGet(modelId)) {
        obj->work[0] = 1;
    }
    switch (capsuleNo) {
        case 0:
            v = MBCapsuleEffRandF();
            color.r = 192.0f + 63.0f * v;
            color.g = 192.0f + 63.0f * v;
            color.b = 192.0f + 63.0f * v;
            color.a = 192.0f + 63.0f * MBCapsuleEffRandF();
            break;
        case 1:
            MBCapsuleEffColorSet(&color, MBRandMod(0x10000 - 0x8000));
            color.a = 192.0f + 63.0f * MBCapsuleEffRandF();
            break;
        case 2:
            v = MBCapsuleEffRandF();
            color.r = 100.0f + 63.0f * v;
            color.g = 100.0f + 63.0f * v;
            color.b = 192.0f + 63.0f * v;
            color.a = 192.0f + 63.0f * MBCapsuleEffRandF();
            break;
        case 3:
            v = MBCapsuleEffRandF();
            color.r = 128.0f + 63.0f * v;
            color.g = 128.0f + 63.0f * v;
            color.b = 128.0f + 63.0f * v;
            color.a = 192.0f + 63.0f * MBCapsuleEffRandF();
            break;
    }
    glowNo = MBCapsuleKinokoGlowEffAdd(work->glowObj, pos,
        (int)(60.0f * (3.0f * (-0.5f + MBCapsuleEffRandF()) + 0.6f)),
        100.0f * scaleLimit * (0.15f + 0.05f * MBCapsuleEffRandF()), 150.0f * scaleLimit,
        150.0f * scaleLimit, 50.0f * scaleLimit, 2, &color);
    if (glowNo >= 0) {
        MBCapsuleKinokoGlowEffTimeSet(work->glowObj, glowNo, 1,
            (int)(80.0f + 20.0f * (-0.5f + MBCapsuleEffRandF())));
    }
}
