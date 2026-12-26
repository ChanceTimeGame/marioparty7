/* Board capsule traps: Togezo, BiriQ, Tumuji, Dossun, Dokan and Bomhei effects. */
#define MATH_CPLUSPLUS_INLINE
#include "dolphin.h"
#include "math.h"
#include "humath.h"

#include "game/flag.h"
#include "game/gamework.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/board/model.h"
#include "game/board/effect.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/hu3d.h"
#include "game/board/main.h"

#define CAPTRAP_MOT_ATTR ((1 << 30) | (1 << 0))
#define CAPTRAP_RANDF() (3.7252903e-9f * (float)(u32)MBRandMod(0x10000000))

/* Event work shared with the capsule event units; only the fields this unit touches are named. */
typedef struct CapWork {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int targetPlayerNo;
    /* 0x08 */ int capsuleNo;
    /* 0x0C */ int masuId;
    /* 0x10 */ int masuIdNext;
    /* 0x14 */ int unk14[3];
    /* 0x20 */ u8 objWork[0x1EA8 - 0x20]; /* opaque EVCAPWORK, passed to MBCapsuleModelCreate */
    /* 0x1EA8 */ u8 flagsHi : 7;
    /* 0x1EA8 */ u8 noShockDelayF : 1; /* skips the BiriQ shock delay wait */
    /* 0x1EA9 */ u8 flagsRest[3];
    /* 0x1EAC */ u8 unk1EAC[0x1F10 - 0x1EAC];
    /* 0x1F10 */ OMOBJ *explodeObj;
    /* 0x1F14 */ OMOBJ *boostObj;
    /* 0x1F18 */ OMOBJ *snowObj;
    /* 0x1F1C */ OMOBJ *glowObj;
    /* 0x1F20 */ OMOBJ *ringObj;
} CAPWORK;

/* View of the GwPlayer fields this unit reads. */
typedef struct CapPlayer {
    /* 0x00 */ u8 pad0[2];
    /* 0x02 */ u8 pad2a : 4;
    /* 0x02 */ u8 biriQF : 1;
    /* 0x02 */ u8 metalF : 1;
    /* 0x02 */ u8 pad2b : 2;
    /* 0x03 */ u8 pad3[0xC];
    /* 0x0F */ s8 moveNum;
    /* 0x10 */ s16 masuId;
    /* 0x12 */ s16 masuPrev;
    /* 0x14 */ s16 masuIdNext;
    /* 0x16 */ s16 masuNext;
    /* 0x18 */ u8 pad18[0x110 - 0x18];
} CAPPLAYER;

#define CAPPLAYER_GET(no) ((CAPPLAYER *)&GwPlayer[no])

extern OMOBJMAN *MBObjMan;
extern s32 MBKillCheck(void);
extern u32 MBRandMod(s32 modulus);

extern int MBCapsuleModelCreate(void *work, int dataNum, void *unk, BOOL a, BOOL b, BOOL c);
extern int MBPlayerMotionCreate(int playerNo, int dataNum);
extern int MBPlayerMotionKill(int playerNo, int motId);
extern int MBPlayerMotionBackupGet(int playerNo);
extern float MBPlayerMotionTimeGet(int playerNo);
extern float MBPlayerMotionMaxTimeGet(int playerNo);
extern void MBPlayerMotionTimeSet(int playerNo, float time);
extern BOOL MBPlayerMotionEndCheck(int playerNo);
extern float MBCapsuleAngleSumLerp(float t, float a, float b);
extern int MBCapsulePlace(int playerNo, int masuId);
extern void MBMasuNextSet(s16 masuId);
extern void MBCameraMasuViewSet(s16 masuId, HuVecF *rot, HuVecF *offset, float zoom, float time, int flag);
extern void MBCameraViewSet(int playerNo, int view);
extern void MBCameraMotionWait(void);
extern void MBWipeDissolveFadeOutTime(int time);
extern void MBWipeDissolveFadeOut(void);
extern float MBPlayerWalkSpeedGet(void);
extern void MBWipeDissolveFadeIn(void);
extern void MBPlayerPosFix2(int playerNo, int masuId, int a);
extern void MBAudFXStop(int seNo);
extern OMOBJ *MBCapsuleExplodeEffCreate(void);
extern void MBCapsuleDustHeavyAdd(OMOBJ *obj, HuVecF pos);
extern s16 MBPlayerOtherGet(int playerNo);
extern BOOL MBPlayerTeamWalkWait(int playerNo);
extern BOOL MBPlayerTeamMoveWait(int playerNo);
extern BOOL MBPlayerPosFixCheck(void);
extern void MBCameraPlayerViewNextSet(int playerNo, int view);
extern OMOBJ *MBCapsuleGlowEffCreate2(void);
extern void MBCapsuleGlowEffAnimSet(OMOBJ *obj, int dataNum);
extern OMOBJ *MBCapsuleRingHitEffCreate(void);
extern void MBCapsuleCoinGlowEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel);
extern void MBCapsuleRingHitEffAdd(OMOBJ *obj, HuVecF pos, HuVecF rot, HuVecF scale);
extern void MBCapsuleVecChase(float t, HuVecF *from, HuVecF *to, HuVecF *out);
extern int MBCapsuleWorkTrapFind(int playerNo, int masuId, int capsuleNo);
extern int MBCapsuleMetalTimeGet(int playerNo);
extern void MBCapsuleBiriQShockEvent(int playerNo);
extern void MBCapsuleMetalOnEvent(int playerNo, int a);

extern void MBPlayerCommonMotionCreate(int playerNo, int motNo);
extern void MBPlayerCommonMotionKill(int playerNo, int motNo);
extern void MBPlayerPosGet(int playerNo, HuVecF *pos);
extern void MBPlayerPosSetV(int playerNo, HuVecF *pos);
extern void MBPlayerRotGet(int playerNo, HuVecF *rot);
extern void MBPlayerRotSet(int playerNo, float x, float y, float z);
extern void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
extern void MBPlayerMotionSpeedSet(int playerNo, float speed);
extern void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
extern void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
extern void MBPlayerBiriQSet(int playerNo, BOOL on);
extern void MBPlayerRotateStart(int playerNo, int rot, int time);
extern BOOL MBPlayerRotateCheck(int playerNo);
extern int MBPlayerCoinGet(int playerNo);
/* Board-side player work (not GwPlayer). */
typedef struct CapMBPlayer {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ s16 moveFrames;
} CAPMBPLAYER;
extern CAPMBPLAYER *MBPlayerWorkGet(int playerNo);
extern void MBWalkNumDispSet(int playerNo, BOOL dispF);
extern int MBCoinAddProcExec(int a, int playerNo, int coin, int b, int c, int d, int e, int f);
extern s16 MBCoinDispPlayerCreate(int a, int playerNo, int coin, int b, int c);
extern void MBMasuPosGet(s16 masuId, HuVecF *pos);
extern void MBMasuLayerSet(int layer);
extern s16 MBMasuLinkNumGet(s16 masuId);
extern s16 MBMasuLinkGet(s16 masuId, int index);

extern s32 MBBoardDataNumGet(s32 dataNo);
extern u32 MBCapsuleEffNum;
extern s16 *MBCapsuleEffData;
extern void MBCapsuleEffColorSet(GXColor *color, int no);
extern int MBCapsuleRingEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *rot, HuVecF *scale, int kind,
    int time, int bank, GXColor *color);
extern void MBCameraRotGet(HuVecF *rot);
/* Declared by value here (same ABI as capmain's pointer definition). */
extern int MBCapsuleGlowEffAdd(OMOBJ *obj, HuVecF pos, HuVecF vel, int time, float scale,
    float rotZ, float unk, GXColor color);
extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);

/* Next value of the shared random table, scaled to roughly [-1, 1). */
#define CAPTRAP_EFF_NEXT(var)     do {         if (++MBCapsuleEffNum >= 1024) {             MBCapsuleEffNum = 0;         }         (var) = MBCapsuleEffData[MBCapsuleEffNum];     } while (0)
#define CAPTRAP_EFF_SCALE 3.051851e-5f
static void BiriQExplodeEffAdd(OMOBJ *ringObj, HuVecF *pos, int no);
static void BiriQEffAdd(OMOBJ *glowObj, HuVecF *playerPos, int num);
static void BiriQMetalObjUpdate(OMOBJ *obj);
extern OMOBJ *MBCapsuleGlowFireEffCreate(void);
extern int MBCapsulePlayerCoinSubGet(int playerNo, int max);
extern void MBCameraQuakeSet(int time, float power);
extern void MBCapsulePlayerMotShiftWait(int playerNo, int motNo, u32 attr, BOOL waitF);
extern int MBCapsuleRingEffDispGet(OMOBJ *obj);
extern int MBCapsuleGlowEffDispGet(OMOBJ *obj);
extern void MBCapsuleRingEffKill(OMOBJ *obj);
extern void MBCapsuleGlowEffKill(OMOBJ *obj);
extern void MBBiriQShockFGet(int playerNo, int value);
extern void MBCapsulePlayerMotionSet(int playerNo, int time, int motNo, int nextMotNo, u32 attr, u32 unk18, BOOL shiftF, BOOL nextAttr);
extern BOOL MBCapsulePlayerMotShiftCheck(int playerNo);
extern void MBPlayerScaleSet(int playerNo, float x, float y, float z);
extern void MBPlayerEffectSet(int playerNo, BOOL on);
extern void MBCapsuleBomheiGlowEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel);
extern s16 MBMasuMoveFlagFindPath(s16 masuId, u16 flag);
extern int MBAudFXPlay(int seNo);
extern MBMODELID MBPlayerModelGet(int playerNo);
extern void MBPlayerDispSet(int playerNo, BOOL dispF);
static void DossunPaperObjUpdate(OMOBJ *obj);
static void BomheiObjUpdate(OMOBJ *obj);
static void TogezoMetalObjUpdate(OMOBJ *obj);
static void BomheiMetalObjUpdate(OMOBJ *obj);
static void TumujiObjUpdate(OMOBJ *obj);
static OMOBJ *BomheiMetalGlowCreate(int playerNo, HuVecF *offset);
static void BomheiMetalGlowUpdate(OMOBJ *obj);

int MBCapsuleMasuEndGet(int playerNo);
static int BomheiMasuDestGet(int masuId);

static int BiriQShockF[8];
static void TogezoObjUpdate(OMOBJ *obj);

/* Togezo capsule: a shell drops onto the space, then bounces on the player and takes coins. */
void MBCapsuleTogezo(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    HuVecF to;
    HuVecF from;
    HuVecF out;
    HuVecF rot;
    HuVecF pos;
    HuVecF masuPos;
    HuVecF vel;
    HuVecF scale;
    int playerNo;
    int masuId;
    int frame;
    int moveNum;
    int coinNum;
    int coinTotal;
    int prevNum;
    int model;
    OMOBJ *obj;
    float t;
    float rate;

    work->glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffAnimSet(work->glowObj, 0xF003A);
    work->ringObj = MBCapsuleRingHitEffCreate();
    playerNo = work->playerNo;
    masuId = work->masuIdNext;
    MBPlayerCommonMotionCreate(playerNo, 11);
    model = MBModelCreate(0xF0040, NULL, TRUE);
    MBModelLayerSet(model, 3);
    MBModelDispSet(model, FALSE);
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, TogezoObjUpdate);
    obj->work[0] = model;
    obj->work[1] = masuId;
    obj->work[2] = 0;
    obj->work[3] = 0;
    while (MBCapsuleMasuEndGet(work->playerNo) < 0 || MBCapsuleMasuEndGet(work->playerNo) > 20) {
        HuPrcVSleep();
    }
    obj->work[3] = 1;
    moveNum = 20;
    do {
        HuPrcVSleep();
        t = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / (float)moveNum;
        prevNum = MBCapsuleMasuEndGet(work->playerNo);
    } while (t < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= prevNum);
    MBWalkNumDispSet(work->playerNo, FALSE);
    while (obj->work[3] != 3) {
        HuPrcVSleep();
    }
    MBPlayerPosGet(work->playerNo, &pos);
    pos.y += 100.0f;
    vel.x = 45.0f * CAPTRAP_RANDF();
    vel.y = 360.0f * CAPTRAP_RANDF();
    vel.z = 0.0f;
    MBCapsuleCoinGlowEffAdd(work->glowObj, &pos, &vel);
    scale.x = 0.5f;
    scale.y = 3.0f;
    scale.z = 100.0f * (1.0f + 0.25f * CAPTRAP_RANDF());
    MBCapsuleRingHitEffAdd(work->ringObj, pos, vel, scale);
    omVibrate(work->playerNo, 20, 7, 3);
    coinNum = 5;
    if (MBPlayerCoinGet(playerNo) > coinNum) {
        coinNum = MBPlayerCoinGet(playerNo);
    }
    coinTotal = coinNum;
    MBCoinAddProcExec(0, playerNo, -5, 0, 0, 1, 1, 0);
    MBPlayerMotionSet(playerNo, 4, 0);
    MBPlayerMotionSpeedSet(playerNo, 0.5f);
    MBPlayerRotGet(playerNo, &rot);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    for (frame = 1; (u32)frame <= 45; frame++) {
        rate = (float)frame / 45.0f;
        MBMasuPosGet(masuId, &masuPos);
        to = masuPos;
        from = masuPos;
        from.y += 50.0f;
        MBCapsuleVecChase(rate, &to, &from, &out);
        out.y += 2.5 * (100.0 * sin((M_PI * (180.0f * rate)) / 180.0f));
        MBPlayerPosSetV(playerNo, &out);
        MBPlayerRotSet(playerNo, 0.0f, rot.y + 360.0 * sin((M_PI * (90.0f * rate)) / 180.0f), 0.0f);
        HuPrcVSleep();
    }
    MBPlayerPosGet(work->playerNo, &pos);
    vel.x = 45.0f * CAPTRAP_RANDF();
    vel.y = 360.0f * CAPTRAP_RANDF();
    vel.z = 0.0f;
    MBCapsuleCoinGlowEffAdd(work->glowObj, &pos, &vel);
    scale.x = 0.5f;
    scale.y = 3.0f;
    scale.z = 100.0f * (1.0f + 0.25f * CAPTRAP_RANDF());
    MBCapsuleRingHitEffAdd(work->ringObj, pos, vel, scale);
    omVibrate(work->playerNo, 20, 7, 3);
    coinNum = 5;
    if (MBPlayerCoinGet(playerNo) > coinNum) {
        coinNum = MBPlayerCoinGet(playerNo);
    }
    coinTotal += coinNum;
    MBCoinAddProcExec(0, playerNo, -5, 0, 0, 1, 1, 0);
    MBPlayerMotionSet(playerNo, 1, 0);
    MBPlayerMotionSet(playerNo, 4, 0);
    MBPlayerRotGet(playerNo, &rot);
    for (frame = 1; (u32)frame <= 45; frame++) {

        rate = (float)frame / 45.0f;
        MBMasuPosGet(masuId, &masuPos);
        to = masuPos;
        to.y += 50.0f;
        from = masuPos;
        MBCapsuleVecChase(rate, &to, &from, &out);
        out.y += 2.5 * (100.0 * sin((M_PI * (180.0f * rate)) / 180.0f));
        MBPlayerPosSetV(playerNo, &out);
        MBPlayerRotSet(playerNo, 0.0f, rot.y * cos((M_PI * (90.0f * rate)) / 180.0f) - (360.0 * sin((M_PI * (90.0f * rate)) / 180.0f)), 0.0f);
        if (frame == 27) {
            MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
        }
        HuPrcVSleep();
    }
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBCoinDispPlayerCreate(0, playerNo, -10, -1, 1);
    HuPrcSleep(30);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    HuPrcSleep(12);
    MBPlayerCommonMotionKill(playerNo, 11);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBWalkNumDispSet(work->playerNo, FALSE);
    }
    HuPrcEnd();
}

void MBCapsuleTogezoDestroy(void)
{
}

/* Togezo capsule for a metal player: the shell lands, the player is bounced up and flattened. */
void MBCapsuleTogezoMetal(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    HuVecF from;
    HuVecF pos;
    HuVecF vel;
    HuVecF scale;
    HuVecF masuPos;
    int playerNo;
    int masuId;
    int motNo[3];
    int moveNum;
    int prevNum;
    int frame;
    int model;
    int backupMot;
    int curTime;
    int maxTime;
    OMOBJ *obj;
    float t;
    float rate;

    work->glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffAnimSet(work->glowObj, 0xF003A);
    work->ringObj = MBCapsuleRingHitEffCreate();
    playerNo = work->playerNo;
    masuId = work->masuIdNext;
    MBPlayerCommonMotionCreate(playerNo, 20);
    motNo[0] = MBPlayerMotionCreate(playerNo, 0xB00019);
    HuPrcVSleep();
    motNo[1] = MBPlayerMotionCreate(playerNo, 0xAA003B);
    HuPrcVSleep();
    motNo[2] = MBPlayerMotionCreate(playerNo, 0xB00008);
    HuPrcVSleep();
    model = MBModelCreate(0xF0040, NULL, TRUE);
    MBModelLayerSet(model, 3);
    MBModelDispSet(model, FALSE);
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, TogezoMetalObjUpdate);
    obj->work[0] = model;
    obj->work[1] = masuId;
    obj->work[2] = 0;
    obj->work[3] = 0;
    while (MBCapsuleMasuEndGet(work->playerNo) < 0 || MBCapsuleMasuEndGet(work->playerNo) > 5) {
        HuPrcVSleep();
    }
    moveNum = 5;
    do {
        HuPrcVSleep();
        t = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / (float)moveNum;
        prevNum = MBCapsuleMasuEndGet(work->playerNo);
    } while (t < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= prevNum);
    obj->work[3] = 1;
    MBWalkNumDispSet(work->playerNo, FALSE);
    MBPlayerMotionSet(playerNo, motNo[0], 0);
    HuPrcSleep(18);
    MBPlayerMotionSet(playerNo, 7, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x460);
    MBPlayerPosGet(work->playerNo, &pos);
    pos.y += 200.0f;
    vel.x = 45.0f * CAPTRAP_RANDF();
    vel.y = 360.0f * CAPTRAP_RANDF();
    vel.z = 0.0f;
    MBCapsuleCoinGlowEffAdd(work->glowObj, &pos, &vel);
    scale.x = 0.5f;
    scale.y = 3.0f;
    scale.z = 100.0f * (1.0f + 0.25f * CAPTRAP_RANDF());
    MBCapsuleRingHitEffAdd(work->ringObj, pos, vel, scale);
    while (!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerRotateStart(playerNo, 0, 15);
    while ((u32)obj->work[3] < 5) {
        HuPrcVSleep();
    }
    MBPlayerPosGet(playerNo, &from);
    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    for (frame = 1; frame <= 20; frame++) {
        rate = (float)frame / 20.0f;
        pos = from;
        pos.y += 2.0 * (100.0 * sin((M_PI * (90.0f * rate)) / 180.0f));
        MBPlayerPosSetV(playerNo, &pos);
        if (frame == 12) {
            MBPlayerMotionShiftSet(playerNo, motNo[1], 0.0f, 8.0f, 0);
        }
        HuPrcVSleep();
    }
    while (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != -1) {
        HuPrcVSleep();
    }
    backupMot = MBPlayerMotionBackupGet(playerNo);
    curTime = MBPlayerMotionTimeGet(playerNo);
    MBPlayerMotionSet(playerNo, motNo[2], 0);
    maxTime = MBPlayerMotionMaxTimeGet(playerNo);
    MBPlayerMotionSet(playerNo, backupMot, 0);
    MBPlayerMotionTimeSet(playerNo, curTime);
    MBPlayerMotionShiftSet(playerNo, motNo[2], maxTime, 8.0f, (1 << 30) | (1 << 2));
    MBAudFXPlay(0x460);
    MBPlayerPosGet(work->playerNo, &pos);
    pos.y += 50.0f;
    vel.x = 45.0f * CAPTRAP_RANDF();
    vel.y = 360.0f * CAPTRAP_RANDF();
    vel.z = 0.0f;
    MBCapsuleCoinGlowEffAdd(work->glowObj, &pos, &vel);
    scale.x = 0.5f;
    scale.y = 3.0f;
    scale.z = 100.0f * (1.0f + 0.25f * CAPTRAP_RANDF());
    MBCapsuleRingHitEffAdd(work->ringObj, pos, vel, scale);
    HuPrcSleep(30);
    MBPlayerPosGet(playerNo, &from);
    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    for (frame = 1; frame <= 20; frame++) {
        rate = (float)frame / 20.0f;
        MBMasuPosGet(CAPPLAYER_GET(playerNo)->masuId, &masuPos);
        MBCapsuleVecChase(sin((M_PI * (90.0f * rate)) / 180.0f), &from, &masuPos, &pos);
        MBPlayerPosSetV(playerNo, &pos);
        if (frame == 12) {
            MBPlayerMotionShiftSet(playerNo, 6, 0.0f, 8.0f, 0);
        }
        HuPrcVSleep();
    }
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    while (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != -1) {
        HuPrcVSleep();
    }
    HuPrcSleep(15);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    HuPrcSleep(12);
    MBPlayerCommonMotionKill(playerNo, 20);
    MBPlayerMotionKill(playerNo, motNo[0]);
    MBPlayerMotionKill(playerNo, motNo[1]);
    MBPlayerMotionKill(playerNo, motNo[2]);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBWalkNumDispSet(work->playerNo, FALSE);
    }
    HuPrcEnd();
}

void MBCapsuleTogezoMotReset(void *workP)
{
    CAPWORK *work = workP;
    int playerNo = work->playerNo;

    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    while (MBCapsuleWorkTrapFind(playerNo, work->masuId, 20) == 0) {
        HuPrcVSleep();
    }
}

/* Per-frame callback of the Togezo shell model. work[0] is the model, work[1] the space,
 * work[2] the frame counter and work[3] the state. */
static void TogezoObjUpdate(OMOBJ *obj)
{
    int model = obj->work[0];
    int masuId = obj->work[1];
    int frame = obj->work[2];
    int state = obj->work[3];
    HuVecF masuPos;
    HuVecF pos;
    HuVecF to;
    HuVecF from;
    float t;
    float scale;

    if (MBKillCheck() || state >= 6) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (state) {
        case 0:
            break;
        case 1:
            frame++;
            t = (float)frame / 19.0f;
            scale = sin((M_PI * (90.0f * t)) / 180.0f);
            MBMasuPosGet(masuId, &pos);
            pos.y += 250.0f;
            MBModelPosSetV(model, &pos);
            MBModelRotSet(model, 0.0f, 720.0 * sin((M_PI * (90.0f * t)) / 180.0f), 0.0f);
            MBModelScaleSet(model, scale, scale, scale);
            MBModelDispSet(model, TRUE);
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 2:
            frame++;
            t = (float)frame / 15.0f;
            MBMasuPosGet(masuId, &masuPos);
            to = masuPos;
            to.y += 250.0f;
            from = masuPos;
            from.y += 100.0f;
            MBCapsuleVecChase(cos((M_PI * (90.0f * t)) / 180.0f), &from, &to, &pos);
            MBModelPosSetV(model, &pos);
            MBModelRotSet(model, 60.0 * sin((M_PI * (90.0f * t)) / 180.0f), 0.0f, 0.0f);
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 3:
            frame++;
            t = (float)frame / 21.0f;
            MBMasuPosGet(masuId, &masuPos);
            to = masuPos;
            to.y += 100.0f;
            from = masuPos;
            MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0f), &to, &from, &pos);
            MBModelPosSetV(model, &pos);
            MBModelRotSet(model, 60.0 * cos((M_PI * (90.0f * t)) / 180.0f), 0.0f,
                60.0 * sin((M_PI * (720.0f * t)) / 180.0f) * cos((M_PI * (90.0f * t)) / 180.0f));
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 4:
            frame++;
            t = (float)frame / 30.0f;
            MBMasuPosGet(masuId, &pos);
            MBModelPosSetV(model, &pos);
            MBModelRotSet(model, 0.0f, 720.0f * (t * t), 0.0f);
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 5:
            frame++;
            t = (float)frame / 30.0f;
            scale = cos((M_PI * (90.0f * t)) / 180.0f);
            MBMasuPosGet(masuId, &pos);
            MBModelPosSetV(model, &pos);
            MBModelRotSet(model, 0.0f, 720.0f * t, 0.0f);
            MBModelScaleSet(model, scale, scale, scale);
            if (t >= 1.0f) {
                MBModelKill(model);
                frame = 0;
                state++;
            }
            break;
    }
    obj->work[2] = frame;
    obj->work[3] = state;
}

/* Metal Togezo shell: pops in, bounces, then launches away. work[0] model, work[1] space,
 * work[2] frame, work[3] state; states 2/3 and 4/5 mark the first and second part of a phase. */
static void TogezoMetalObjUpdate(OMOBJ *obj)
{
    int model = obj->work[0];
    int masuId = obj->work[1];
    int frame = obj->work[2];
    int state = obj->work[3];
    HuVecF masuPos;
    HuVecF out;
    HuVecF a;
    HuVecF b;
    float t;
    float scale;

    if (MBKillCheck() || state >= 7) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (state) {
        case 0:
            break;
        case 1:
            t = (float)++frame / 30.0f;
            scale = sin((M_PI * (90.0f * t)) / 180.0f);
            MBMasuPosGet(masuId, &out);
            out.y += 250.0f;
            MBModelPosSetV(model, &out);
            MBModelRotSet(model, 0.0f, 720.0 * sin((M_PI * (90.0f * t)) / 180.0f), 0.0f);
            MBModelScaleSet(model, scale, scale, scale);
            MBModelDispSet(model, TRUE);
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 2:
        case 3:
            t = (float)++frame / 12.0f;
            MBMasuPosGet(masuId, &masuPos);
            a = masuPos;
            a.y += 250.0f;
            b = masuPos;
            b.y += 200.0f;
            MBCapsuleVecChase(cos((M_PI * (90.0f * t)) / 180.0f), &b, &a, &out);
            MBModelPosSetV(model, &out);
            MBModelRotSet(model, 60.0 * sin((M_PI * (90.0f * t)) / 180.0f), 0.0f, 0.0f);
            if (t < 0.7f) {
                state = 2;
            } else {
                state = 3;
            }
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 4:
        case 5:
            t = (float)++frame / 60.0f;
            MBMasuPosGet(masuId, &masuPos);
            a = masuPos;
            a.y += 200.0f;
            b = masuPos;
            b.y += 200.0f;
            MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0f), &a, &b, &out);
            out.y += 3.0 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
            MBModelPosSetV(model, &out);
            MBModelRotSet(model, 60.0 * cos((M_PI * (90.0f * t)) / 180.0f), (720.0 * sin((M_PI * (90.0f * t)) / 180.0f)), 0.0f);
            if (t < 0.6f) {
                state = 4;
            } else {
                state = 5;
            }
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 6:
            t = (float)++frame / 30.0f;
            MBMasuPosGet(masuId, &a);
            a.y += 200.0f;
            MBMasuPosGet(masuId, &b);
            b.y += 1900.0f;
            b.z += 2500.0f;
            MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0f), &a, &b, &out);
            MBModelPosSetV(model, &out);
            MBModelRotSet(model, 0.0f, 1440.0 * sin((M_PI * (90.0f * t)) / 180.0f), 0.0f);
            if (t >= 1.0f) {
                MBModelKill(model);
                frame = 0;
                state++;
            }
            break;
    }
    obj->work[2] = frame;
    obj->work[3] = state;
}

/* BiriQ capsule: three orbs spiral in around the space, then orbit the player and shrink away. */
void MBCapsuleBiriQ(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    HuVecF pos[3];
    HuVecF masuPos;
    HuVecF masuPos2;
    float angle[3];
    int modelId[3];
    int masuNum;
    int masuNumPrev;
    int frame;
    int i;
    float time;
    float scale;
    float angleCur;
    float t;
    float s;

    MBPlayerCommonMotionCreate(work->playerNo, 27);
    HuPrcVSleep();
    for (i = 0; i < 3; i++) {
        modelId[i] = MBCapsuleModelCreate(&work->objWork, 0xF0049, NULL, TRUE, FALSE, FALSE);
        MBModelDispSet(modelId[i], FALSE);
        MBModelAttrSet(modelId[i], CAPTRAP_MOT_ATTR);
        MBModelLayerSet(modelId[i], 3);
        HuPrcVSleep();
    }
    angleCur = 360.0f * CAPTRAP_RANDF();
    for (i = 0; i < 3; i++) {
        angle[i] = angleCur + 120.0f * i;
    }
    masuNum = MBCapsuleMasuEndGet(work->playerNo);
    if (masuNum <= 0) {
        masuNum = 1;
    }
    do {
        time = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / (float)masuNum;
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        MBMasuPosGet(CAPPLAYER_GET(work->playerNo)->masuIdNext, &masuPos);
        masuPos.y += 250.0f;
        s = 100.0f;
        for (i = 0; i < 3; i++) {
            angleCur = (angle[i] += 6.0f);
            scale = 3.0f * (time - 0.33333334f * i);
            if (scale > 1.0f) {
                scale = 1.0f;
            } else if (scale <= 0.0f) {
                continue;
            }
            t = sin((M_PI * (90.0f * scale)) / 180.0f);
            pos[i].x = masuPos.x + s * sin((M_PI * angleCur) / 180.0f);
            pos[i].y = masuPos.y;
            pos[i].z = masuPos.z + s * cos((M_PI * angleCur) / 180.0f);
            MBModelPosSetV(modelId[i], &pos[i]);
            MBModelScaleSet(modelId[i], t, t, t);
            MBModelDispSet(modelId[i], TRUE);
        }
        HuPrcVSleep();
    } while (time < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    for (frame = 0; (u32)frame < 30; frame++) {
        time = (float)frame / 30.0f;
        MBMasuPosGet(CAPPLAYER_GET(work->playerNo)->masuIdNext, &masuPos2);
        MBPlayerPosGet(work->playerNo, &masuPos);
        MBCapsuleVecChase(time, &masuPos2, &masuPos, &masuPos);
        masuPos.y += 250.0f;
        s = 100.0f;
        for (i = 0; i < 3; i++) {
            angleCur = (angle[i] += 6.0f);
            pos[i].x = masuPos.x + s * sin((M_PI * angleCur) / 180.0f);
            pos[i].y = masuPos.y;
            pos[i].z = masuPos.z + s * cos((M_PI * angleCur) / 180.0f);
            MBModelPosSetV(modelId[i], &pos[i]);
        }
        HuPrcVSleep();
    }
    for (frame = 0; (u32)frame < 30; frame++) {
        time = (float)frame / 30.0f;
        scale = sin((M_PI * (90.0f * time)) / 180.0f);
        MBMasuPosGet(CAPPLAYER_GET(work->playerNo)->masuIdNext, &masuPos);
        masuPos.y += 250.0f + -200.0f * time;
        s = 100.0 * cos((M_PI * (90.0f * time)) / 180.0f);
        t = cos((M_PI * (90.0f * time)) / 180.0f);
        for (i = 0; i < 3; i++) {
            angleCur = (angle[i] += 6.0f);
            pos[i].x = masuPos.x + s * sin((M_PI * angleCur) / 180.0f);
            pos[i].y = masuPos.y;
            pos[i].z = masuPos.z + s * cos((M_PI * angleCur) / 180.0f);
            MBModelPosSetV(modelId[i], &pos[i]);
            MBModelScaleSet(modelId[i], t, t, t);
        }
        HuPrcVSleep();
    }
    HuPrcEnd();
}

void MBCapsuleBiriQDestroy(void)
{
}

/* BiriQ capsule for a metal player: three metal orbs hit the player in turn with shock bursts. */
void MBCapsuleBiriQMetal(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int masuNum;
    int masuId = work->masuIdNext;
    OMOBJ *objs[3];
    HuVecF out;
    HuVecF from;
    HuVecF to;
    HuVecF playerRot;
    HuVecF modelPos;
    int modelId[3];
    int mot[4];
    int masuNumPrev;
    int frame;
    int i;
    int k;
    float time;
    float angle;
    float base;
    float rate;

    MBPlayerCommonMotionCreate(playerNo, 20);
    mot[0] = MBPlayerMotionCreate(playerNo, 0xB00019);
    HuPrcVSleep();
    mot[1] = MBPlayerMotionCreate(playerNo, 0xAA003B);
    HuPrcVSleep();
    mot[2] = MBPlayerMotionCreate(playerNo, 0xB00008);
    HuPrcVSleep();
    mot[3] = MBPlayerMotionCreate(playerNo, 0xB00005);
    HuPrcVSleep();
    work->ringObj = MBCapsuleRingHitEffCreate();
    HuPrcVSleep();
    work->glowObj = MBCapsuleGlowFireEffCreate();
    HuPrcVSleep();
    base = 360.0f * CAPTRAP_RANDF();
    for (i = 0; i < 3; i++) {
        modelId[i] = MBModelCreate(0xF0049, NULL, FALSE);
        MBModelDispSet(modelId[i], FALSE);
        MBModelAttrSet(modelId[i], CAPTRAP_MOT_ATTR);
        MBModelLayerSet(modelId[i], 3);
        objs[i] = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, BiriQMetalObjUpdate);
        objs[i]->work[0] = modelId[i];
        objs[i]->work[1] = masuId;
        objs[i]->work[2] = 0;
        objs[i]->work[3] = 0;
        objs[i]->scale.x = -(3.0f * i);
        objs[i]->rot.y = base + 120.0f * i;
    }
    masuNum = MBCapsuleMasuEndGet(work->playerNo);
    if (masuNum <= 0) {
        masuNum = 1;
    }
    do {
        rate = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / (float)masuNum;
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        HuPrcVSleep();
    } while (rate < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    MBPlayerMotionSet(playerNo, 20, 0);
    MBPlayerMotionSpeedSet(playerNo, 3.0f);
    HuPrcSleep(60);
    k = 18;
    angle = objs[0]->rot.y + k * 10;
    angle = fmod(angle, 360.0);
    MBPlayerRotateStart(playerNo, (int)angle, 8);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, mot[3], 0.0f, 4.0f, 0);
    HuPrcSleep(10);
    objs[0]->work[3]++;
    MBAudFXPlay(0x460);
    MBModelPosGet(modelId[0], &modelPos);
    BiriQEffAdd(work->glowObj, &modelPos, 0x40);
    BiriQExplodeEffAdd(work->ringObj, &modelPos, 1);
    BiriQExplodeEffAdd(work->ringObj, &modelPos, 2);
    HuPrcSleep(12);
    k = 20;
    angle = objs[1]->rot.y + k * 10;
    angle = fmod(angle, 360.0);
    MBMasuPosGet(masuId, &out);
    MBPlayerPosGet(playerNo, &playerRot);
    from = out;
    to.x = out.x + 0.2f * (100.0 * sin((M_PI * angle) / 180.0));
    to.z = out.z + 0.2f * (100.0 * cos((M_PI * angle) / 180.0));
    to.y = 50.0f + out.y;
    MBPlayerMotionSet(playerNo, 5, 0);
    for (frame = 1; frame <= 20; frame++) {
        time = (float)frame / 20.0f;
        MBCapsuleVecChase(time, &from, &to, &out);
        out.y += 1.5 * (100.0 * sin((M_PI * (180.0f * time)) / 180.0f));
        MBPlayerPosSetV(playerNo, &out);
        MBPlayerRotSet(playerNo, 0.0f, MBCapsuleAngleSumLerp(time, playerRot.y, angle), 0.0f);
        if (frame == 10) {
            MBPlayerMotionShiftSet(playerNo, mot[1], 0.0f, 3.0f, 0);
        }
        HuPrcVSleep();
    }
    objs[1]->work[3]++;
    MBAudFXPlay(0x460);
    MBModelPosGet(modelId[1], &modelPos);
    BiriQEffAdd(work->glowObj, &modelPos, 0x40);
    BiriQExplodeEffAdd(work->ringObj, &modelPos, 1);
    BiriQExplodeEffAdd(work->ringObj, &modelPos, 2);
    k = 20;
    angle = objs[2]->rot.y + k * 10;
    angle = fmod(angle, 360.0);
    MBPlayerPosGet(playerNo, &out);
    MBPlayerPosGet(playerNo, &playerRot);
    from = out;
    to.x = out.x + 0.2f * (100.0 * sin((M_PI * angle) / 180.0));
    to.z = out.z + 0.2f * (100.0 * cos((M_PI * angle) / 180.0));
    to.y = 50.0f + out.y;
    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 4.0f, 0);
    for (frame = 1; frame <= 20; frame++) {
        time = (float)frame / 20.0f;
        MBCapsuleVecChase(time, &from, &to, &out);
        out.y += 1.5 * (100.0 * sin((M_PI * (180.0f * time)) / 180.0f));
        MBPlayerPosSetV(playerNo, &out);
        MBPlayerRotSet(playerNo, 0.0f, MBCapsuleAngleSumLerp(time, playerRot.y, angle), 0.0f);
        if (frame == 17) {
            MBPlayerMotionSet(playerNo, mot[2], (1 << 30) | (1 << 2));
        }
        HuPrcVSleep();
    }
    objs[2]->work[3]++;
    MBAudFXPlay(0x460);
    MBModelPosGet(modelId[2], &modelPos);
    BiriQEffAdd(work->glowObj, &modelPos, 0x7F);
    BiriQExplodeEffAdd(work->ringObj, &modelPos, 1);
    BiriQExplodeEffAdd(work->ringObj, &modelPos, 2);
    MBPlayerPosGet(playerNo, &from);
    MBMasuPosGet(masuId, &to);
    for (frame = 1; (u32)frame <= 30; frame++) {
        time = (float)frame / 30.0f;
        MBCapsuleVecChase(time, &from, &to, &out);
        out.y += 2.5 * (100.0 * sin((M_PI * (180.0f * time)) / 180.0f));
        MBPlayerPosSetV(playerNo, &out);
        MBPlayerRotSet(playerNo, 0.0f, MBCapsuleAngleSumLerp(time, playerRot.y, angle), 0.0f);
        if (frame == 24) {
            MBPlayerMotionShiftSet(playerNo, 6, 0.0f, 8.0f, 0);
        }
        HuPrcVSleep();
    }
    HuPrcSleep(18);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    HuPrcSleep(10);
    MBPlayerCommonMotionKill(playerNo, 20);
    MBPlayerCommonMotionKill(playerNo, mot[0]);
    MBPlayerCommonMotionKill(playerNo, mot[1]);
    MBPlayerCommonMotionKill(playerNo, mot[2]);
    MBPlayerCommonMotionKill(playerNo, mot[3]);
    HuPrcEnd();
}

void MBCapsuleBiriQMotReset(void *workP)
{
    CAPWORK *work = workP;
    int playerNo = work->playerNo;

    if (!CAPPLAYER_GET(playerNo)->metalF) {
        if (!CAPPLAYER_GET(work->playerNo)->metalF) {
            MBPlayerBiriQSet(work->playerNo, TRUE);
        }
        if (CAPPLAYER_GET(work->playerNo)->metalF) {
            MBCapsuleBiriQShockEvent(work->playerNo);
        } else {
            MBCapsuleMetalOnEvent(work->playerNo, 0);
        }
    } else {
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
        while (MBCapsuleWorkTrapFind(playerNo, work->masuId, 21) == 0) {
            HuPrcVSleep();
        }
    }
}

/* Electric shock event of a BiriQ trap: sparks and rings burst from the player, up to three coins
 * are lost and the shock motion plays until the effects end. */
void MBBiriQShock(void *workP)
{
    CAPWORK *work = workP;
    OMOBJ *ringObj;
    OMOBJ *glowObj;
    HuVecF playerPos;
    HuVecF pos;
    Mtx mtx;
    int motionId;
    BOOL metalF;
    int playerNo;
    int coinNum;
    int i;

    motionId = -1;
    metalF = CAPPLAYER_GET(work->playerNo)->metalF;
    MBBiriQShockFGet(work->playerNo, 1);
    ringObj = MBCapsuleRingHitEffCreate();
    HuPrcVSleep();
    glowObj = MBCapsuleGlowFireEffCreate();
    HuPrcVSleep();
    MBPlayerPosGet(work->playerNo, &playerPos);
    HuPrcVSleep();
    Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(work->playerNo)), CharModelItemHookGet(GwPlayer[work->playerNo].charNo, 0x10, 4), mtx);
    pos.x = mtx[0][3];
    pos.y = mtx[1][3];
    pos.z = mtx[2][3];
    for (i = 0; i < 3; i++) {
        BiriQExplodeEffAdd(ringObj, &pos, i);
    }
    MBPlayerPosGet(work->playerNo, &pos);
    BiriQEffAdd(glowObj, &pos, 127);
    MBAudFXPlay(0x44C);
    MBCameraQuakeSet(18, 50.0f);
    HuPrcVSleep();
    omVibrate((s16)work->playerNo, 20, 7, 3);
    coinNum = -MBCapsulePlayerCoinSubGet(work->playerNo, 3);
    playerNo = work->playerNo;
    MBCoinAddProcExec(0, playerNo, coinNum, -1, 1, 1, 1, 0);
    HuPrcVSleep();
    MBPlayerMotionShiftSet(work->playerNo, 27, 50.0f, 8.0f, 0);
    for (i = 0; MBMotionShiftIDGet(MBPlayerModelGet(work->playerNo)) != -1;) {
        if (i % 9 == 0) {
            Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(work->playerNo)), CharModelItemHookGet(GwPlayer[work->playerNo].charNo, 0x10, 4), mtx);
            pos.x = mtx[0][3];
            pos.y = mtx[1][3];
            pos.z = mtx[2][3];
            BiriQExplodeEffAdd(ringObj, &pos, 4);
        }
        HuPrcVSleep();
        i++;
    }
    while (!MBMotionEndCheck(MBPlayerModelGet(work->playerNo))) {
        if (i % 9 == 0 && (u32)i < 24) {
            Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(work->playerNo)), CharModelItemHookGet(GwPlayer[work->playerNo].charNo, 0x10, 4), mtx);
            pos.x = mtx[0][3];
            pos.y = mtx[1][3];
            pos.z = mtx[2][3];
            BiriQExplodeEffAdd(ringObj, &pos, 4);
        }
        HuPrcVSleep();
        i++;
    }
    MBCapsulePlayerMotShiftWait(work->playerNo, 1, CAPTRAP_MOT_ATTR, TRUE);
    while (MBCapsuleRingEffDispGet(ringObj) != 0) {
        HuPrcVSleep();
    }
    while (MBCapsuleGlowEffDispGet(glowObj) != 0) {
        HuPrcVSleep();
    }
    if (!work->noShockDelayF) {
        while (MBCapsuleMetalTimeGet(work->playerNo) > 0) {
            HuPrcVSleep();
        }
    }
    if (MBPlayerCoinGet(work->playerNo) <= 0 && CAPPLAYER_GET(work->playerNo)->biriQF) {
        MBPlayerBiriQSet(work->playerNo, FALSE);
    }
    MBCapsuleRingEffKill(ringObj);
    MBCapsuleGlowEffKill(glowObj);
    MBBiriQShockFGet(work->playerNo, 1);
}

/* Adds one ring of the BiriQ explosion; no 1 and 2 spin randomly, the others face the camera. */
static void BiriQExplodeEffAdd(OMOBJ *ringObj, HuVecF *pos, int no)
{
    HuVecF rot;
    HuVecF scale;
    HuVecF posArg;
    HuVecF rotArg;
    HuVecF scaleArg;
    GXColor color;
    GXColor colorArg;
    s16 r5, r0, r1, r2, r3, r4, r6;
    float f0, f1, f2, f3, f4, f5;

    if (no > 0 && no < 3) {
        CAPTRAP_EFF_NEXT(r0);
        f0 = CAPTRAP_EFF_SCALE * r0;
        rot.x = 180.0f * f0;
        CAPTRAP_EFF_NEXT(r1);
        f1 = CAPTRAP_EFF_SCALE * r1;
        rot.y = 180.0f * f1;
        CAPTRAP_EFF_NEXT(r2);
        f2 = CAPTRAP_EFF_SCALE * r2;
        rot.z = 180.0f * f2;
    } else {
        MBCameraRotGet(&rot);
    }
    if (no < 3) {
        scale.x = 0.5f;
        scale.y = 2.5f;
        CAPTRAP_EFF_NEXT(r3);
        f3 = CAPTRAP_EFF_SCALE * r3;
        scale.z = 100.0f * (2.0f + 1.5f * f3);
    } else {
        scale.x = 0.5f;
        scale.y = 2.5f;
        CAPTRAP_EFF_NEXT(r4);
        f4 = CAPTRAP_EFF_SCALE * r4;
        scale.z = 100.0f * (1.5f + f4);
    }
    CAPTRAP_EFF_NEXT(r5);
    MBCapsuleEffColorSet(&color, r5);
    posArg = *pos;
    rotArg = rot;
    scaleArg = scale;
    CAPTRAP_EFF_NEXT(r6);
    f5 = CAPTRAP_EFF_SCALE * r6;
    colorArg = color;
    MBCapsuleRingEffAdd(ringObj, &posArg, &rotArg, &scaleArg, 1, 60.0 * (0.3f + 0.15 * f5), no % 3,
        &colorArg);
}

static inline float BiriQSinDeg(float angle)
{
    return MBSinDeg(angle);
}

static inline float BiriQCosDeg(float angle)
{
    return MBCosDeg(angle);
}

/* Next value from the shared effect random table. */
static inline s16 CapTrapEffRandRawGet(void)
{
    if (++MBCapsuleEffNum >= 0x400) {
        MBCapsuleEffNum = 0;
    }
    return MBCapsuleEffData[MBCapsuleEffNum];
}

/* Effect random value scaled to [-1, 1). */
static inline float CapTrapEffRandGet(void)
{
    return CAPTRAP_EFF_SCALE * CapTrapEffRandRawGet();
}

static inline float CapTrapEffRandRangeGet(void)
{
    return CapTrapEffRandGet() - 0.5f;
}

/* Spawns num electric sparks flying out from the player. */
static void BiriQEffAdd(OMOBJ *glowObj, HuVecF *playerPos, int num)
{
    HuVecF pos;
    HuVecF rot;
    HuVecF vel;
    GXColor color;
    float speed;
    int i;

    for (i = 0; i < num; i++) {
        rot.x = 180.0f * CapTrapEffRandGet() - 90.0f;
        rot.y = 360.0f * CapTrapEffRandGet();
        speed = 100.0f * (0.21000001f * CapTrapEffRandGet());
        pos.x = playerPos->x + (0.5f * (100.0f * CapTrapEffRandRangeGet()));
        pos.y = 100.0f + (playerPos->y + (0.5f * (100.0f * CapTrapEffRandRangeGet())));
        pos.z = playerPos->z + (0.5f * (100.0f * CapTrapEffRandRangeGet()));
        vel.x = speed * BiriQSinDeg(rot.x) * BiriQSinDeg(rot.y);
        vel.y = speed * BiriQCosDeg(rot.x);
        vel.z = speed * BiriQSinDeg(rot.x) * BiriQCosDeg(rot.y);
        color.r = 64.0f + (63.0f * CapTrapEffRandGet());
        color.g = 127.0f + (63.0f * CapTrapEffRandGet());
        color.b = 192.0f + (63.0f * CapTrapEffRandGet());
        color.a = 192.0f + (63.0f * CapTrapEffRandGet());
        MBCapsuleGlowEffAdd(glowObj, pos, vel, 60.0f * (0.4f + 0.2f * CapTrapEffRandGet()),
            100.0f * (0.4f + 0.2f * CapTrapEffRandGet()), 3.0f * (-0.5f + CAPTRAP_RANDF()), 0.0f, color);
    }
}

/* Player move count plus the pending metal timer. */
static inline int MBPlayerMoveFramesGet(int playerNo)
{
    return MBPlayerWorkGet(playerNo)->moveFrames;
}

int MBCapsuleMasuEndGet(int playerNo)
{
    return MBCapsuleMetalTimeGet(playerNo) + MBPlayerMoveFramesGet(playerNo);
}

/* The symbol names of this pair are swapped: "Get" stores and "Set" loads. */
#pragma dont_inline on
void MBBiriQShockFGet(int playerNo, int value)
{
    BiriQShockF[playerNo] = value;
}

int MBBiriQShockFSet(int playerNo)
{
    return BiriQShockF[playerNo];
}
#pragma dont_inline off

/* Spinning BiriQ models around a metal player. work[0] model, work[1] space, work[2] frame,
 * work[3] state (0 wait, 1 grow in, 2 hold, 3 fly off); scale.x is the model scale, rot.y the
 * orbit angle, rot.z the side tilt and scale.y the end radius. */
static void BiriQMetalObjUpdate(OMOBJ *obj)
{
    int model = obj->work[0];
    int masuId = obj->work[1];
    int frame = obj->work[2];
    int state = obj->work[3];
    float scale = obj->scale.x;
    HuVecF pos;
    HuVecF start;
    HuVecF end;
    HuVecF masuPos;
    float t;
    float radius;
    float height;
    float tilt;

    if (MBKillCheck() || state >= 4) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (state < 3) {
        obj->rot.y += 10.0f;
        if (obj->rot.y > 360.0f) {
            obj->rot.y -= 360.0f;
        }
    }
    switch (state) {
        case 0:
            scale += 1.0f;
            if (scale >= 0.0f) {
                scale = 0.0f;
                frame = 0;
                state++;
            }
            break;
        case 1:
            t = (float)++frame / 60.0f;
            scale = sin((M_PI * (90.0f * t)) / 180.0f);
            radius = 125.0 + 0.25 * (100.0 * cos((M_PI * (90.0f * t)) / 180.0f));
            height = 50.0 + 2.0 * (100.0 * cos((M_PI * (90.0f * t)) / 180.0f));
            MBMasuPosGet(masuId, &masuPos);
            pos.x = masuPos.x + radius * sin((M_PI * obj->rot.y) / 180.0f);
            pos.y = masuPos.y + height;
            pos.z = masuPos.z + radius * cos((M_PI * obj->rot.y) / 180.0f);
            MBModelPosSetV(model, &pos);
            MBModelScaleSet(model, scale, scale, scale);
            MBModelDispSet(model, TRUE);
            if (t >= 1.0f) {
                obj->rot.z = 90.0f + 90.0f * CAPTRAP_RANDF();
                obj->scale.z = 100.0f * (2.5f + CAPTRAP_RANDF());
                frame = 0;
                state++;
            }
            break;
        case 2:
            t = 1.0f;
            scale = sin((M_PI * (90.0f * t)) / 180.0f);
            radius = 125.0 + 0.25 * (100.0 * cos((M_PI * (90.0f * t)) / 180.0f));
            height = 50.0 + 2.0 * (100.0 * cos((M_PI * (90.0f * t)) / 180.0f));
            MBMasuPosGet(masuId, &masuPos);
            pos.x = masuPos.x + radius * sin((M_PI * obj->rot.y) / 180.0f);
            pos.y = masuPos.y + height;
            pos.z = masuPos.z + radius * cos((M_PI * obj->rot.y) / 180.0f);
            MBModelPosSetV(model, &pos);
            MBModelScaleSet(model, scale, scale, scale);
            break;
        case 3:
            frame++;
            t = (float)frame / 60.0f;
            scale = cos((M_PI * (90.0f * t)) / 180.0f);
            MBMasuPosGet(masuId, &masuPos);
            start.x = masuPos.x + 1.25 * (100.0 * sin((M_PI * obj->rot.y) / 180.0f));
            start.y = 50.0f + masuPos.y;
            start.z = masuPos.z + 1.25 * (100.0 * cos((M_PI * obj->rot.y) / 180.0f));
            end.x = masuPos.x + obj->scale.z * sin((M_PI * obj->rot.y) / 180.0f);
            end.y = 100.0f + masuPos.y;
            end.z = masuPos.z + obj->scale.z * cos((M_PI * obj->rot.y) / 180.0f);
            tilt = obj->rot.z;
            if (start.x > end.x) {
                tilt *= -1.0f;
            }
            MBCapsuleVecChase(t, &start, &end, &pos);
            pos.y += 3.0 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
            MBModelPosSetV(model, &pos);
            MBModelRotSet(model, 0.0f, 0.0f, tilt * sin((M_PI * (90.0f * t)) / 180.0f));
            MBModelScaleSet(model, scale, scale, scale);
            if (t >= 1.0f) {
                MBModelKill(model);
                frame = 0;
                state++;
            }
            break;
    }
    obj->work[2] = frame;
    obj->work[3] = state;
    obj->scale.x = scale;
}

/* Tumuji capsule: a swirl lifts the player away, and the player drops back in at a new space. */
void MBCapsuleTumuji(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int masuId = work->masuIdNext;
    int destMasu;
    int motFile[16];
    HuVecF playerPos;
    HuVecF masuPos2;
    HuVecF to2;
    HuVecF rot;
    HuVecF setupPos;
    HuVecF offset;
    HuVecF pos;
    HuVecF posTop;
    HuVecF out;
    OMOBJ *obj;
    int modelA;
    int modelB;
    int frame;
    int masuNum;
    int soundId;
    int masuNumPrev;
    float stepF;
    float s;
    float time;

    destMasu = MBCapsulePlace(playerNo, masuId);
    MBPlayerCommonMotionCreate(playerNo, 25);
    MBPlayerCommonMotionCreate(playerNo, 11);
    HuPrcVSleep();
    motFile[0] = 0xF0046;
    motFile[1] = 0xF0047;
    motFile[2] = -1;
    modelA = MBCapsuleModelCreate(&work->objWork, 0xF0045, motFile, FALSE, FALSE, FALSE);
    MBModelDispSet(modelA, FALSE);
    MBModelLayerSet(modelA, 3);
    modelB = MBCapsuleModelCreate(&work->objWork, 0xF0048, NULL, FALSE, FALSE, FALSE);
    MBModelDispSet(modelB, FALSE);
    MBModelLayerSet(modelB, 3);
    MBMasuPosGet(work->masuIdNext, &pos);
    posTop = pos;
    posTop.y += 1000.0f;
    setupPos = pos;
    do {
        HuPrcVSleep();
        masuNum = MBCapsuleMasuEndGet(work->playerNo);
    } while (masuNum < 0 || masuNum > 20);
    MBMotionTimeSet(modelB, 0.0f);
    MBMotionSpeedSet(modelB, 0.5f);
    MBModelPosSetV(modelB, &setupPos);
    MBModelScaleSet(modelB, 2.0f, 2.0f, 2.0f);
    MBModelDispSet(modelB, TRUE);
    HuPrcSleep(15);
    stepF = MBCapsuleMasuEndGet(work->playerNo);
    if (stepF <= 0.0f) {
        stepF = 1.0f;
    }
    do {
        time = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / stepF;
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        HuPrcVSleep();
    } while (time < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerRotGet(playerNo, &rot);
    MBMasuPosGet(masuId, &masuPos2);
    masuPos2.y += 150.0f;
    to2 = masuPos2;
    to2.y += 1000.0f;
    offset.y = 100.0f;
    offset.x = offset.z = 0.0f;
    MBCameraMasuViewSet(masuId, NULL, &offset, -1.0f, -1.0f, 15);
    MBWalkNumDispSet(playerNo, FALSE);
    MBPlayerMotionShiftSet(playerNo, 25, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, TumujiObjUpdate);
    obj->work[0] = playerNo;
    obj->work[1] = masuId;
    obj->work[2] = obj->work[3] = 0;
    obj->scale.x = playerPos.x;
    obj->scale.y = playerPos.y;
    obj->scale.z = playerPos.z;
    obj->trans.x = masuPos2.x;
    obj->trans.y = masuPos2.y;
    obj->trans.z = masuPos2.z;
    obj->rot.x = 0.0f;
    obj->rot.y = rot.y;
    obj->rot.z = 0.0f;
    omVibrate(playerNo, 20, 7, 3);
    soundId = MBAudFXPlay(0x372);
    MBMotionSet(modelA, 1, CAPTRAP_MOT_ATTR);
    MBModelPosSetV(modelA, &setupPos);
    MBModelDispSet(modelA, TRUE);
    for (frame = 1; (u32)frame <= 30; frame++) {
        s = (float)frame / 30.0f;
        MBModelScaleSet(modelA, 1.5f, 1.5 * sin((M_PI * (90.0f * s)) / 180.0f), 1.5f);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    stepF = 60.0f;
    for (frame = 0; (float)frame < stepF; frame++) {
        time = (float)frame / stepF;
        s = sin((M_PI * (90.0f * time)) / 180.0f);
        MBCapsuleVecChase(s, &pos, &posTop, &out);
        MBModelPosSetV(modelA, &out);
        MBModelAlphaSet(modelA, 255.0f * (1.0f - s));
        MBCapsuleVecChase(s, &masuPos2, &to2, &playerPos);
        obj->trans.x = playerPos.x;
        obj->trans.y = playerPos.y;
        obj->trans.z = playerPos.z;
        HuPrcVSleep();
    }
    MBPlayerDispSet(playerNo, FALSE);
    MBModelDispSet(modelA, FALSE);
    MBPlayerMotionSet(playerNo, 1, CAPTRAP_MOT_ATTR);
    HuPrcSleep(30);
    MBWipeDissolveFadeOutTime(1);
    if (soundId >= 0) {
        MBAudFXStop(soundId);
    }
    MBMasuNextSet(destMasu);
    MBMasuPosGet(destMasu, &masuPos2);
    offset.y = 100.0f;
    offset.x = offset.z = 0.0f;
    MBCameraMasuViewSet(destMasu, NULL, &offset, -1.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBPlayerPosFix2(playerNo, destMasu, 1);
    MBWipeDissolveFadeIn();
    to2 = masuPos2;
    to2.y += 1000.0f;
    MBPlayerMotionShiftSet(playerNo, 25, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    MBPlayerPosSetV(playerNo, &to2);
    MBPlayerDispSet(playerNo, TRUE);
    MBPlayerDispSet(playerNo, TRUE);
    stepF = 60.0f;
    for (frame = 0; (float)frame < stepF; frame++) {
        s = (float)frame / stepF;
        MBCapsuleVecChase(cos((M_PI * (90.0f * s)) / 180.0f), &masuPos2, &to2, &playerPos);
        obj->trans.x = playerPos.x;
        obj->trans.y = playerPos.y;
        obj->trans.z = playerPos.z;
        HuPrcVSleep();
    }
    obj->work[2] = 2;
    MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    CAPPLAYER_GET(playerNo)->masuId = destMasu;
    CAPPLAYER_GET(playerNo)->masuPrev = destMasu;
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    HuPrcSleep(60);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    HuPrcSleep(12);
    MBCameraViewSet(playerNo, 2);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBWalkNumDispSet(work->playerNo, FALSE);
    }
    MBPlayerCommonMotionKill(playerNo, 25);
    MBPlayerCommonMotionKill(playerNo, 11);
    HuPrcEnd();
}

/* Tumuji capsule for a team: both players are lifted away and dropped at a new space. */
void MBCapsuleTumujiTeam(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int partnerNo = MBPlayerOtherGet(playerNo);
    int masuId = work->masuIdNext;
    int destMasu;
    int motFile[16];
    HuVecF playerPos;
    HuVecF masuPos2;
    HuVecF to2;
    HuVecF rot;
    HuVecF setupPos;
    HuVecF offset;
    HuVecF pos;
    HuVecF posTop;
    HuVecF out;
    OMOBJ *obj;
    OMOBJ *obj2;
    int modelA;
    int modelB;
    int frame;
    int masuNum;
    int soundId;
    int masuNumPrev;
    int motA;
    float s;
    float stepF;
    float time;

    destMasu = MBCapsulePlace(playerNo, masuId);
    MBPlayerCommonMotionCreate(playerNo, 25);
    MBPlayerCommonMotionCreate(playerNo, 11);
    MBPlayerCommonMotionCreate(partnerNo, 25);
    MBPlayerCommonMotionCreate(partnerNo, 11);
    motA = MBPlayerMotionCreate(partnerNo, 0xB00019);
    HuPrcVSleep();
    motFile[0] = 0xF0046;
    motFile[1] = 0xF0047;
    motFile[2] = -1;
    modelA = MBCapsuleModelCreate(&work->objWork, 0xF0045, motFile, FALSE, FALSE, FALSE);
    MBModelDispSet(modelA, FALSE);
    MBModelLayerSet(modelA, 3);
    modelB = MBCapsuleModelCreate(&work->objWork, 0xF0048, NULL, FALSE, FALSE, FALSE);
    MBModelDispSet(modelB, FALSE);
    MBModelLayerSet(modelB, 3);
    MBMasuPosGet(work->masuIdNext, &pos);
    posTop = pos;
    posTop.y += 1000.0f;
    setupPos = pos;
    do {
        HuPrcVSleep();
        masuNum = MBCapsuleMasuEndGet(work->playerNo);
    } while (masuNum < 0 || masuNum > 20);
    MBMotionTimeSet(modelB, 0.0f);
    MBMotionSpeedSet(modelB, 0.5f);
    MBModelPosSetV(modelB, &setupPos);
    MBModelScaleSet(modelB, 2.0f, 2.0f, 2.0f);
    MBModelDispSet(modelB, TRUE);
    HuPrcSleep(15);
    stepF = MBCapsuleMasuEndGet(work->playerNo);
    if (stepF <= 0.0f) {
        stepF = 1.0f;
    }
    do {
        time = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / stepF;
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        HuPrcVSleep();
    } while (time < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    offset.y = 100.0f;
    offset.x = offset.z = 0.0f;
    MBCameraMasuViewSet(masuId, NULL, &offset, -1.0f, -1.0f, 10);
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerRotGet(playerNo, &rot);
    MBMasuPosGet(masuId, &masuPos2);
    masuPos2.y += 150.0f;
    to2 = masuPos2;
    to2.y += 1000.0f;
    MBWalkNumDispSet(playerNo, FALSE);
    MBPlayerMotionShiftSet(playerNo, 25, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, TumujiObjUpdate);
    obj->work[0] = playerNo;
    obj->work[1] = masuId;
    obj->work[2] = obj->work[3] = 0;
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerRotGet(playerNo, &rot);
    obj->scale.x = playerPos.x;
    obj->scale.y = playerPos.y;
    obj->scale.z = playerPos.z;
    obj->trans.x = masuPos2.x;
    obj->trans.y = masuPos2.y;
    obj->trans.z = masuPos2.z;
    obj->rot.x = 0.0f;
    obj->rot.y = rot.y;
    obj->rot.z = 0.0f;
    omVibrate(playerNo, 20, 7, 3);
    soundId = MBAudFXPlay(0x372);
    MBMotionSet(modelA, 1, CAPTRAP_MOT_ATTR);
    MBModelPosSetV(modelA, &setupPos);
    MBModelDispSet(modelA, TRUE);
    for (frame = 1; (u32)frame <= 30; frame++) {
        s = (float)frame / 30.0f;
        MBModelScaleSet(modelA, 1.5f, 1.5 * sin((M_PI * (90.0f * s)) / 180.0f), 1.5f);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    stepF = 60.0f;
    for (frame = 0; (float)frame < stepF; frame++) {
        time = (float)frame / stepF;
        s = sin((M_PI * (90.0f * time)) / 180.0f);
        MBCapsuleVecChase(s, &pos, &posTop, &out);
        MBModelPosSetV(modelA, &out);
        MBModelAlphaSet(modelA, 255.0f * (1.0f - s));
        MBCapsuleVecChase(s, &masuPos2, &to2, &playerPos);
        obj->trans.x = playerPos.x;
        obj->trans.y = playerPos.y;
        obj->trans.z = playerPos.z;
        HuPrcVSleep();
    }
    MBPlayerDispSet(playerNo, FALSE);
    MBModelDispSet(modelA, FALSE);
    MBPlayerTeamWalkWait(playerNo);
    MBPlayerTeamMoveWait(playerNo);
    while (!MBPlayerPosFixCheck()) {
        HuPrcVSleep();
    }
    HuPrcSleep(6);
    MBPlayerMotionShiftSet(partnerNo, motA, 0.0f, 8.0f, 0);
    HuPrcSleep(30);
    MBPlayerMotionShiftSet(partnerNo, 25, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    MBPlayerPosFixSnapSet(partnerNo, FALSE);
    obj2 = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, TumujiObjUpdate);
    obj2->work[0] = partnerNo;
    obj2->work[1] = masuId;
    obj2->work[2] = obj2->work[3] = 0;
    MBPlayerPosGet(partnerNo, &playerPos);
    MBPlayerRotGet(partnerNo, &rot);
    obj2->scale.x = playerPos.x;
    obj2->scale.y = playerPos.y;
    obj2->scale.z = playerPos.z;
    obj2->trans.x = masuPos2.x;
    obj2->trans.y = masuPos2.y;
    obj2->trans.z = masuPos2.z;
    obj2->rot.x = 0.0f;
    obj2->rot.y = rot.y;
    obj2->rot.z = 0.0f;
    omVibrate(partnerNo, 20, 7, 3);
    MBMotionSet(modelA, 1, CAPTRAP_MOT_ATTR);
    MBModelPosSetV(modelA, &pos);
    MBModelDispSet(modelA, TRUE);
    MBModelAlphaSet(modelA, 255);
    for (frame = 1; (u32)frame <= 30; frame++) {
        s = (float)frame / 30.0f;
        MBModelScaleSet(modelA, 1.5f, 1.5 * sin((M_PI * (90.0f * s)) / 180.0f), 1.5f);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    stepF = 60.0f;
    for (frame = 0; (float)frame < stepF; frame++) {
        time = (float)frame / stepF;
        s = sin((M_PI * (90.0f * time)) / 180.0f);
        MBCapsuleVecChase(s, &pos, &posTop, &out);
        MBModelPosSetV(modelA, &out);
        MBModelAlphaSet(modelA, 255.0f * (1.0f - s));
        MBCapsuleVecChase(s, &masuPos2, &to2, &playerPos);
        obj2->trans.x = playerPos.x;
        obj2->trans.y = playerPos.y;
        obj2->trans.z = playerPos.z;
        HuPrcVSleep();
    }
    MBPlayerDispSet(partnerNo, FALSE);
    MBModelDispSet(modelA, FALSE);
    MBPlayerMotionSet(playerNo, 1, CAPTRAP_MOT_ATTR);
    MBPlayerMotionSet(partnerNo, 1, CAPTRAP_MOT_ATTR);
    HuPrcSleep(30);
    MBWipeDissolveFadeOutTime(1);
    if (soundId >= 0) {
        MBAudFXStop(soundId);
    }
    MBMasuNextSet(destMasu);
    MBMasuPosGet(destMasu, &masuPos2);
    offset.y = 100.0f;
    offset.x = offset.z = 0.0f;
    MBCameraMasuViewSet(destMasu, NULL, &offset, -1.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBPlayerPosFix2(playerNo, destMasu, 1);
    MBWipeDissolveFadeIn();
    to2 = masuPos2;
    to2.y += 1000.0f;
    obj->rot.y = 0.0f;
    obj2->rot.y = 180.0f;
    obj->rot.z = 65.0f;
    obj2->rot.z = 65.0f;
    MBPlayerMotionShiftSet(playerNo, 25, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    MBPlayerMotionShiftSet(partnerNo, 25, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    MBPlayerDispSet(playerNo, TRUE);
    MBPlayerDispSet(partnerNo, TRUE);
    stepF = 60.0f;
    for (frame = 0; (float)frame < stepF; frame++) {
        s = (float)frame / stepF;
        MBCapsuleVecChase(cos((M_PI * (90.0f * s)) / 180.0f), &masuPos2, &to2, &playerPos);
        obj->trans.x = playerPos.x;
        obj->trans.y = playerPos.y;
        obj->trans.z = playerPos.z;
        obj2->trans.x = playerPos.x;
        obj2->trans.y = playerPos.y;
        obj2->trans.z = playerPos.z;
        HuPrcVSleep();
    }
    obj->work[2] = 2;
    obj2->work[2] = 2;
    MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    MBPlayerMotionShiftSet(partnerNo, 11, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    CAPPLAYER_GET(playerNo)->masuId = destMasu;
    CAPPLAYER_GET(playerNo)->masuPrev = destMasu;
    CAPPLAYER_GET(partnerNo)->masuId = destMasu;
    CAPPLAYER_GET(partnerNo)->masuPrev = destMasu;
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBPlayerPosFixSnapSet(partnerNo, TRUE);
    HuPrcSleep(60);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    MBPlayerMotionShiftSet(partnerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    HuPrcSleep(12);
    MBCameraViewSet(playerNo, 2);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBWalkNumDispSet(work->playerNo, FALSE);
    }
    MBPlayerCommonMotionKill(playerNo, 25);
    MBPlayerCommonMotionKill(playerNo, 11);
    MBPlayerCommonMotionKill(partnerNo, 25);
    MBPlayerCommonMotionKill(partnerNo, 11);
    MBPlayerMotionKill(partnerNo, motA);
    HuPrcEnd();
}

/* Tumuji capsule for a metal player: the swirl lifts the player, who drops back and crushes it. */
void MBCapsuleTumujiMetal(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int masuId = work->masuIdNext;
    int motFile[16];
    HuVecF playerPos;
    HuVecF to2;
    HuVecF masuPos2;
    HuVecF rot;
    HuVecF setupPos;
    HuVecF offset;
    HuVecF pos;
    HuVecF posTop;
    int motNo[3];
    int modelA;
    int modelB;
    int masuNum;
    int soundId;
    int frame;
    int masuNumPrev;
    float s;
    float masuNumF;
    float time;
    float rate;

    motNo[0] = MBPlayerMotionCreate(playerNo, 0xAA0020);
    HuPrcVSleep();
    motNo[1] = MBPlayerMotionCreate(playerNo, 0xB00008);
    HuPrcVSleep();
    work->explodeObj = MBCapsuleExplodeEffCreate();
    motFile[0] = 0xF0046;
    motFile[1] = 0xF0047;
    motFile[2] = -1;
    modelA = MBCapsuleModelCreate(&work->objWork, 0xF0045, motFile, FALSE, FALSE, FALSE);
    MBModelDispSet(modelA, FALSE);
    MBModelLayerSet(modelA, 3);
    modelB = MBCapsuleModelCreate(&work->objWork, 0xF0048, NULL, FALSE, FALSE, FALSE);
    MBModelDispSet(modelB, FALSE);
    MBModelLayerSet(modelB, 3);
    MBMasuPosGet(work->masuIdNext, &pos);
    posTop = pos;
    posTop.y += 1000.0f;
    setupPos = pos;
    do {
        HuPrcVSleep();
        masuNum = MBCapsuleMasuEndGet(work->playerNo);
    } while (masuNum < 0 || masuNum > 20);
    MBMotionTimeSet(modelB, 0.0f);
    MBMotionSpeedSet(modelB, 0.5f);
    MBModelPosSetV(modelB, &setupPos);
    MBModelScaleSet(modelB, 2.0f, 2.0f, 2.0f);
    MBModelDispSet(modelB, TRUE);
    HuPrcSleep(15);
    masuNumF = MBCapsuleMasuEndGet(work->playerNo);
    if (masuNumF <= 0.0f) {
        masuNumF = 1.0f;
    }
    do {
        rate = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / masuNumF;
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        HuPrcVSleep();
    } while (rate < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerRotGet(playerNo, &rot);
    masuPos2 = playerPos;
    to2 = masuPos2;
    masuPos2.y += 250.0f;
    offset.y = 100.0f;
    offset.x = offset.z = 0.0f;
    MBCameraMasuViewSet(masuId, NULL, &offset, -1.0f, -1.0f, 15);
    MBWalkNumDispSet(playerNo, FALSE);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    soundId = MBAudFXPlay(0x372);
    MBMotionSet(modelA, 1, CAPTRAP_MOT_ATTR);
    MBModelPosSetV(modelA, &setupPos);
    MBModelDispSet(modelA, TRUE);
    MBPlayerMotionShiftSet(playerNo, motNo[0], 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    for (frame = 1; (u32)frame <= 30; frame++) {
        time = (float)frame / 30.0f;
        MBModelScaleSet(modelA, 1.5f, 1.5 * sin((M_PI * (90.0f * time)) / 180.0f), 1.5f);
        MBMasuPosGet(masuId, &playerPos);
        masuPos2 = playerPos;
        to2 = masuPos2;
        masuPos2.y += 250.0f;
        MBCapsuleVecChase(time, &to2, &masuPos2, &playerPos);
        MBPlayerPosSetV(playerNo, &playerPos);
        HuPrcVSleep();
    }
    MBPlayerPosGet(playerNo, &to2);
    for (frame = 1; (u32)frame <= 60; frame++) {
        time = (float)frame / 60.0f;
        playerPos = to2;
        playerPos.y += 0.5 * (100.0 * sin((M_PI * (360.0f * time)) / 180.0f));
        MBPlayerPosSetV(playerNo, &playerPos);
        HuPrcVSleep();
    }
    MBPlayerPosGet(playerNo, &to2);
    MBMasuPosGet(masuId, &masuPos2);
    masuPos2.y += 500.0f;
    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    for (frame = 1; (u32)frame <= 30; frame++) {
        time = (float)frame / 30.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * time)) / 180.0f), &to2, &masuPos2, &playerPos);
        MBPlayerPosSetV(playerNo, &playerPos);
        HuPrcVSleep();
    }
    MBPlayerMotionSet(playerNo, motNo[1], 0);
    while (!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerPosGet(playerNo, &to2);
    MBMasuPosGet(masuId, &masuPos2);
    for (frame = 1; (u32)frame <= 12; frame++) {
        time = (float)frame / 12.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * time)) / 180.0f), &to2, &masuPos2, &playerPos);
        MBPlayerPosSetV(playerNo, &playerPos);
        if (playerPos.y < 180.0f + masuPos2.y) {
            time = (playerPos.y - masuPos2.y) / 180.0f;
            s = 1.5f * time;
            MBModelScaleSet(modelA, s, s, s);
        }
        HuPrcVSleep();
    }
    MBModelDispSet(modelA, FALSE);
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBCapsuleDustHeavyAdd(work->explodeObj, playerPos);
    MBAudFXPlay(0x460);
    if (soundId >= 0) {
        MBAudFXStop(soundId);
    }
    HuPrcSleep(30);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    HuPrcSleep(12);
    MBCameraViewSet(playerNo, 2);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBWalkNumDispSet(work->playerNo, FALSE);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
    }
    MBPlayerCommonMotionKill(playerNo, motNo[0]);
    MBPlayerCommonMotionKill(playerNo, motNo[1]);
    HuPrcEnd();
}

void MBCapsuleTumujiDestroy(void)
{
}

void MBCapsuleTumujiMotReset(void *workP)
{
    CAPWORK *work = workP;
    int playerNo = work->playerNo;

    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    while (MBCapsuleWorkTrapFind(playerNo, work->masuId, 22) == 0) {
        HuPrcVSleep();
    }
}

/* Whirlwind that spins the player around the Tumuji space. work[0] player, work[2] state
 * (0 spiral in, 1 hold), work[3] frame; trans is the center, scale the start position,
 * rot.x the spin speed, rot.y the angle in degrees and rot.z the radius. */
static void TumujiObjUpdate(OMOBJ *obj)
{
    int playerNo;
    int masuId;
    int state;
    int frame;
    HuVecF out;
    HuVecF from;
    HuVecF to;
    float t = 1.0f;

    if (MBKillCheck() || (u32)obj->work[2] >= 2) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    playerNo = obj->work[0];
    masuId = obj->work[1];
    state = obj->work[2];
    frame = obj->work[3];
    switch (state) {
        case 0:
            frame++;
            t = (float)frame / 30.0f;
            from.x = obj->scale.x;
            from.y = obj->scale.y;
            from.z = obj->scale.z;
            to.x = obj->trans.x + obj->rot.z * (t * sin((M_PI * obj->rot.y) / 180.0f));
            to.y = obj->trans.y;
            to.z = obj->trans.z + obj->rot.z * (t * cos((M_PI * obj->rot.y) / 180.0f));
            MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0f), &from, &to, &out);
            obj->rot.x = 20.0 * sin((M_PI * (90.0f * t)) / 180.0f);
            if ((obj->rot.y += obj->rot.x) > 360.0f) {
                obj->rot.y -= 360.0f;
            }
            MBPlayerPosSetV(playerNo, &out);
            MBPlayerRotSet(playerNo, 0.0f, obj->rot.y, 0.0f);
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 1:
            frame++;
            t = (float)frame / 60.0f;
            if ((u32)frame >= 60) {
                frame = 0;
            }
            out.x = obj->trans.x + obj->rot.z * sin((M_PI * obj->rot.y) / 180.0f);
            out.y = obj->trans.y + 0.3f * (100.0 * sin((M_PI * (360.0f * t)) / 180.0f));
            out.z = obj->trans.z + obj->rot.z * cos((M_PI * obj->rot.y) / 180.0f);
            if ((obj->rot.y += obj->rot.x) > 360.0f) {
                obj->rot.y -= 360.0f;
            }
            MBPlayerPosSetV(playerNo, &out);
            MBPlayerRotSet(playerNo, 0.0f, obj->rot.y, 0.0f);
            break;
    }
    obj->work[2] = state;
    obj->work[3] = frame;
}

/* Dossun capsule: a giant block falls on the space and flattens the player. */
void MBCapsuleDossun(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int masuId = work->masuIdNext;
    HuVecF pos;
    HuVecF posTop;
    HuVecF out;
    HuVecF offset;
    OMOBJ *obj;
    int model;
    int i;
    int masuNum;
    int masuNumPrev;
    float time;
    float s;
    float stepF;

    MBPlayerCommonMotionCreate(playerNo, 14);
    MBPlayerCommonMotionCreate(playerNo, 11);
    HuPrcVSleep();
    work->explodeObj = MBCapsuleExplodeEffCreate();
    work->ringObj = MBCapsuleRingHitEffCreate();
    model = MBCapsuleModelCreate(&work->objWork, 0xF0044, NULL, TRUE, FALSE, FALSE);
    MBModelAttrSet(model, CAPTRAP_MOT_ATTR);
    MBModelDispSet(model, FALSE);
    MBModelLayerSet(model, 3);
    MBMasuPosGet(work->masuIdNext, &pos);
    posTop = pos;
    posTop.y += 1000.0f;
    if (CAPPLAYER_GET(work->playerNo)->metalF) {
        pos.y += 150.0f;
    }
    do {
        HuPrcVSleep();
        masuNum = MBCapsuleMasuEndGet(work->playerNo);
    } while (masuNum < 0 || masuNum > 20);
    MBWalkNumDispSet(playerNo, FALSE);
    stepF = MBCapsuleMasuEndGet(work->playerNo);
    if (stepF <= 0.0f) {
        stepF = 1.0f;
    }
    do {
        time = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / stepF;
        s = sin((M_PI * (90.0f * (1.0f - time))) / 180.0);
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        MBMasuPosGet(masuId, &pos);
        MBCapsuleVecChase(s, &pos, &posTop, &out);
        MBModelPosSetV(model, &out);
        MBModelDispSet(model, TRUE);
        HuPrcVSleep();
    } while (time < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    offset.x = offset.z = 0.0f;
    offset.y = 100.0f;
    MBCameraMasuViewSet(masuId, NULL, &offset, -1.0f, -1.0f, 30);
    MBPlayerMotionSet(playerNo, 14, 0);
    MBPlayerMotionTimeSet(playerNo, 20.0f);
    MBPlayerMotionSpeedSet(playerNo, 0.0f);
    MBPlayerDispSet(playerNo, FALSE);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    MBAudFXPlay(0x332);
    MBAudFXPlay(0x331);
    MBCapsuleDustHeavyAdd(work->explodeObj, pos);
    MBModelPosSetV(model, &pos);
    for (i = 0; i < MBPlayerNum; i++) {
        if (masuId == CAPPLAYER_GET(i)->masuId) {
            omVibrate(i, 20, 7, 3);
        }
    }
    for (i = 0; (u32)i < 60; i++) {
        MBMasuPosGet(masuId, &pos);
        MBModelPosSetV(model, &pos);
        HuPrcVSleep();
    }
    MBCameraPlayerViewNextSet(playerNo, 0);
    obj = NULL;
    stepF = 180.0f;
    for (i = 0; (float)i < stepF; i++) {
        time = (float)i / stepF;
        s = sin((M_PI * (90.0f * time)) / 180.0);
        MBMasuPosGet(masuId, &pos);
        MBCapsuleVecChase(s, &pos, &posTop, &out);
        MBModelPosSetV(model, &out);
        MBModelDispSet(model, TRUE);
        if (out.y > 200.0f + pos.y && obj == NULL) {
            obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, DossunPaperObjUpdate);
            obj->work[0] = playerNo;
            obj->work[1] = masuId;
            obj->work[2] = obj->work[3] = 0;
            obj->trans.x = out.x;
            obj->trans.y = out.y;
            obj->trans.z = out.z;
            obj->scale.x = obj->scale.y = obj->scale.z = 0.0f;
            obj->rot.x = obj->rot.y = obj->rot.z = 0.0f;
        }
        HuPrcVSleep();
    }
    MBModelDispSet(model, FALSE);
    while (obj->work[2] == 0) {
        HuPrcVSleep();
    }
    MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    obj->work[3] = 1;
    MBPlayerMotionSpeedSet(playerNo, 1.0f);
    while (!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    HuPrcSleep(60);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    HuPrcSleep(12);
    CAPPLAYER_GET(playerNo)->moveNum = 0;
    MBPlayerCommonMotionKill(playerNo, 14);
    MBPlayerCommonMotionKill(playerNo, 11);
    HuPrcEnd();
}

/* Dossun capsule for a team: the block crushes both players one after the other. */
void MBCapsuleDossunTeam(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int partnerNo = MBPlayerOtherGet(playerNo);
    int masuId = work->masuIdNext;
    HuVecF pos;
    HuVecF posTop;
    HuVecF pos2;
    HuVecF out;
    HuVecF offset;
    OMOBJ *obj;
    OMOBJ *obj2;
    int model;
    int i;
    int masuNum;
    int motA;
    int masuNumPrev;
    float time;
    float s;
    float stepF;

    MBPlayerCommonMotionCreate(playerNo, 14);
    MBPlayerCommonMotionCreate(playerNo, 11);
    MBPlayerCommonMotionCreate(partnerNo, 14);
    MBPlayerCommonMotionCreate(partnerNo, 11);
    MBPlayerCommonMotionCreate(partnerNo, 20);
    motA = MBPlayerMotionCreate(partnerNo, 0xB00019);
    HuPrcVSleep();
    work->explodeObj = MBCapsuleExplodeEffCreate();
    work->ringObj = MBCapsuleRingHitEffCreate();
    model = MBCapsuleModelCreate(&work->objWork, 0xF0044, NULL, TRUE, FALSE, FALSE);
    MBModelAttrSet(model, CAPTRAP_MOT_ATTR);
    MBModelDispSet(model, FALSE);
    MBModelLayerSet(model, 3);
    MBMasuPosGet(work->masuIdNext, &pos);
    posTop = pos;
    pos2 = pos;
    posTop.y += 1000.0f;
    pos2.y += 600.0f;
    do {
        HuPrcVSleep();
        masuNum = MBCapsuleMasuEndGet(work->playerNo);
    } while (masuNum < 0 || masuNum > 20);
    MBWalkNumDispSet(playerNo, FALSE);
    stepF = MBCapsuleMasuEndGet(work->playerNo);
    if (stepF <= 0.0f) {
        stepF = 1.0f;
    }
    do {
        time = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / stepF;
        s = sin((M_PI * (90.0f * (1.0f - time))) / 180.0);
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        MBMasuPosGet(masuId, &pos);
        MBCapsuleVecChase(s, &pos, &posTop, &out);
        MBModelPosSetV(model, &out);
        MBModelDispSet(model, TRUE);
        HuPrcVSleep();
    } while (time < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    offset.x = offset.z = 0.0f;
    offset.y = 100.0f;
    MBCameraMasuViewSet(masuId, NULL, &offset, -1.0f, -1.0f, 30);
    MBPlayerMotionSet(playerNo, 14, 0);
    MBPlayerMotionTimeSet(playerNo, 20.0f);
    MBPlayerMotionSpeedSet(playerNo, 0.0f);
    MBPlayerDispSet(playerNo, FALSE);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    MBAudFXPlay(0x332);
    MBAudFXPlay(0x331);
    MBCapsuleDustHeavyAdd(work->explodeObj, pos);
    MBCapsuleDustHeavyAdd(work->explodeObj, pos);
    MBModelPosSetV(model, &pos);
    for (i = 0; i < MBPlayerNum; i++) {
        if (masuId == CAPPLAYER_GET(i)->masuId) {
            omVibrate(i, 20, 7, 3);
        }
    }
    for (i = 0; (u32)i < 60; i++) {
        MBMasuPosGet(masuId, &pos);
        MBModelPosSetV(model, &pos);
        HuPrcVSleep();
    }
    stepF = 60.0f;
    for (i = 1; (float)i <= stepF; i++) {
        time = (float)i / stepF;
        s = sin((M_PI * (90.0f * time)) / 180.0);
        MBMasuPosGet(masuId, &pos);
        MBCapsuleVecChase(s, &pos, &pos2, &out);
        MBModelPosSetV(model, &out);
        MBModelDispSet(model, TRUE);
        HuPrcVSleep();
    }
    MBPlayerTeamWalkWait(playerNo);
    MBPlayerTeamMoveWait(playerNo);
    while (!MBPlayerPosFixCheck()) {
        HuPrcVSleep();
    }
    HuPrcSleep(6);
    MBPlayerMotionShiftSet(partnerNo, 20, 0.0f, 8.0f, 0);
    HuPrcSleep(90);
    MBPlayerMotionShiftSet(partnerNo, motA, 0.0f, 8.0f, 0);
    HuPrcSleep(12);
    stepF = 21.0f;
    for (i = 1; (float)i <= stepF; i++) {
        time = (float)i / stepF;
        s = cos((M_PI * (90.0f * time)) / 180.0);
        MBMasuPosGet(masuId, &pos);
        MBCapsuleVecChase(s, &pos, &pos2, &out);
        MBModelPosSetV(model, &out);
        MBModelDispSet(model, TRUE);
        HuPrcVSleep();
    }
    MBPlayerMotionSet(partnerNo, 14, 0);
    MBPlayerMotionTimeSet(partnerNo, 20.0f);
    MBPlayerMotionSpeedSet(partnerNo, 0.0f);
    MBPlayerDispSet(partnerNo, FALSE);
    MBPlayerPosFixSnapSet(partnerNo, FALSE);
    MBAudFXPlay(0x332);
    MBAudFXPlay(0x331);
    MBCapsuleDustHeavyAdd(work->explodeObj, pos);
    MBCapsuleDustHeavyAdd(work->explodeObj, pos);
    MBModelPosSetV(model, &pos);
    for (i = 0; i < MBPlayerNum; i++) {
        if (masuId == CAPPLAYER_GET(i)->masuId) {
            omVibrate(i, 20, 7, 3);
        }
    }
    for (i = 0; (u32)i < 60; i++) {
        MBMasuPosGet(masuId, &pos);
        MBModelPosSetV(model, &pos);
        HuPrcVSleep();
    }
    MBCameraPlayerViewNextSet(playerNo, 0);
    obj = obj2 = NULL;
    stepF = 180.0f;
    for (i = 0; (float)i < stepF; i++) {
        time = (float)i / stepF;
        s = sin((M_PI * (90.0f * time)) / 180.0);
        MBMasuPosGet(masuId, &pos);
        MBCapsuleVecChase(s, &pos, &posTop, &out);
        MBModelPosSetV(model, &out);
        MBModelDispSet(model, TRUE);
        if (out.y > 200.0f + pos.y && obj == NULL) {
            MBPlayerMotionSet(playerNo, 14, 0);
            MBPlayerMotionTimeSet(playerNo, 20.0f);
            MBPlayerMotionSpeedSet(playerNo, 0.0f);
            obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, DossunPaperObjUpdate);
            obj->work[0] = playerNo;
            obj->work[1] = masuId;
            obj->work[2] = obj->work[3] = 0;
            obj->trans.x = out.x;
            obj->trans.y = out.y;
            obj->trans.z = out.z;
            obj->scale.x = -65.0f;
            obj->scale.y = obj->scale.z = 0.0f;
            obj->rot.x = obj->rot.y = obj->rot.z = 0.0f;
        }
        if (out.y > 350.0f + pos.y && obj2 == NULL) {
            MBPlayerMotionSet(partnerNo, 14, 0);
            MBPlayerMotionTimeSet(partnerNo, 20.0f);
            MBPlayerMotionSpeedSet(partnerNo, 0.0f);
            obj2 = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, DossunPaperObjUpdate);
            obj2->work[0] = partnerNo;
            obj2->work[1] = masuId;
            obj2->work[2] = obj2->work[3] = 0;
            obj2->trans.x = out.x;
            obj2->trans.y = out.y;
            obj2->trans.z = out.z;
            obj2->scale.x = 65.0f;
            obj2->scale.y = obj2->scale.z = 0.0f;
            obj2->rot.x = obj2->rot.y = obj2->rot.z = 0.0f;
        }
        HuPrcVSleep();
    }
    MBModelDispSet(model, FALSE);
    while (obj->work[2] == 0) {
        HuPrcVSleep();
    }
    MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    obj->work[3] = 1;
    while (obj2->work[2] == 0) {
        HuPrcVSleep();
    }
    MBPlayerRotSet(partnerNo, 0.0f, 0.0f, 0.0f);
    MBPlayerPosFixSnapSet(partnerNo, TRUE);
    obj2->work[3] = 1;
    MBPlayerMotionSpeedSet(playerNo, 1.0f);
    MBPlayerMotionSpeedSet(partnerNo, 1.0f);
    while (!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    MBPlayerMotionShiftSet(partnerNo, 11, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    HuPrcSleep(60);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    MBPlayerMotionShiftSet(partnerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    HuPrcSleep(12);
    CAPPLAYER_GET(playerNo)->moveNum = 0;
    MBPlayerCommonMotionKill(playerNo, 14);
    MBPlayerCommonMotionKill(playerNo, 11);
    MBPlayerCommonMotionKill(partnerNo, 14);
    MBPlayerCommonMotionKill(partnerNo, 11);
    MBPlayerCommonMotionKill(partnerNo, 20);
    MBPlayerMotionKill(partnerNo, motA);
    HuPrcEnd();
}

/* Dossun capsule for a metal player: the block drops, the player is flattened and springs back,
 * then the whole block is kicked away. */
void MBCapsuleDossunMetal(void)
{
    static float charHeightTbl[12] = { 125.0f, 135.0f, 135.0f, 125.0f, 125.0f, 125.0f, 125.0f,
        100.0f, 125.0f, 100.0f, 125.0f, 125.0f };
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int masuId = work->masuIdNext;
    float height = charHeightTbl[GwPlayer[playerNo].charNo];
    int model;
    int i;
    int masuNum;
    int masuNumPrev;
    float masuNumF;
    float time;
    float rate;
    HuVecF pos;
    HuVecF posTop;
    HuVecF out;
    HuVecF liftPos;
    HuVecF effPos;
    HuVecF playerPos;
    HuVecF vel;
    HuVecF scale;
    int motId[2];

    motId[0] = MBPlayerMotionCreate(playerNo, 0xAA0050);
    HuPrcVSleep();
    motId[1] = MBPlayerMotionCreate(playerNo, 0xB0000B);
    HuPrcVSleep();
    work->explodeObj = MBCapsuleExplodeEffCreate();
    HuPrcVSleep();
    work->ringObj = MBCapsuleRingHitEffCreate();
    HuPrcVSleep();
    work->glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffAnimSet(work->glowObj, 0xF003A);
    HuPrcVSleep();
    model = MBCapsuleModelCreate(&work->objWork, 0xF0044, NULL, TRUE, FALSE, FALSE);
    MBModelAttrSet(model, CAPTRAP_MOT_ATTR);
    MBModelDispSet(model, FALSE);
    MBModelLayerSet(model, 3);
    HuPrcVSleep();
    MBMasuPosGet(work->masuIdNext, &pos);
    posTop = pos;
    pos.y += height / 3.0f;
    posTop.y += 1000.0f;
    if (CAPPLAYER_GET(work->playerNo)->metalF) {
        pos.y += 150.0f;
    }
    do {
        HuPrcVSleep();
        masuNum = MBCapsuleMasuEndGet(work->playerNo);
    } while (masuNum < 0 || masuNum > 20);
    MBWalkNumDispSet(playerNo, FALSE);
    masuNumF = MBCapsuleMasuEndGet(work->playerNo);
    if (masuNumF <= 0.0f) {
        masuNumF = 1.0f;
    }
    do {
        rate = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / masuNumF;
        time = sin((M_PI * (90.0f * (1.0f - rate))) / 180.0);
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        MBMasuPosGet(masuId, &pos);
        pos.y += height / 3.0f;
        MBCapsuleVecChase(time, &pos, &posTop, &out);
        MBModelPosSetV(model, &out);
        MBModelDispSet(model, TRUE);
        HuPrcVSleep();
    } while (rate < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    MBAudFXPlay(0x332);
    MBAudFXPlay(0x331);
    MBPlayerMotionSet(playerNo, motId[0], 0x40000001);
    MBPlayerScaleSet(playerNo, 1.0f, 0.5f, 1.0f);
    MBMasuPosGet(masuId, &playerPos);
    MBPlayerPosSetV(playerNo, &playerPos);
    MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBPlayerEffectSet(playerNo, FALSE);
    MBCameraViewSet(playerNo, 1);
    MBMasuPosGet(masuId, &pos);
    MBCapsuleDustHeavyAdd(work->explodeObj, pos);
    for (i = 0; i < MBPlayerNum; i++) {
        if (masuId == CAPPLAYER_GET(i)->masuId) {
            omVibrate(i, 20, 7, 3);
        }
    }
    for (i = 0; (u32)i < 60; i++) {
        time = (float)i / 60.0f;
        MBMasuPosGet(masuId, &pos);
        pos.y += height / 3.0f;
        MBModelPosSetV(model, &pos);
        MBModelRotSet(model, time * (2.5 * sin((M_PI * (1440.0f * time)) / 180.0)), 0.0f, (time * (2.5 * sin((M_PI * (1440.0f * time)) / 180.0))));
        HuPrcVSleep();
    }
    for (i = 1; (u32)i <= 60; i++) {
        time = (float)i / 60.0f;
        MBMasuPosGet(masuId, &pos);
        pos.y += height / 3.0f + time * (2.0f * (height / 3.0f))
            + (100.0f * (0.025f + 0.1f * time)) * sin((M_PI * (1440.0f * time)) / 180.0);
        MBModelPosSetV(model, &pos);
        MBModelRotSet(model, 2.5 * sin((M_PI * (1440.0f * time)) / 180.0), 0.0f, (2.5 * sin((M_PI * (1440.0f * time)) / 180.0)));
        MBPlayerScaleSet(playerNo, 1.0f, 0.5f + 0.5f * time, 1.0f);
        HuPrcVSleep();
    }
    for (i = 0; (u32)i < 30; i++) {
        time = (float)i / 60.0f;
        MBMasuPosGet(masuId, &pos);
        pos.y += height + 12.5 * sin((M_PI * (720.0f * time)) / 180.0);
        MBModelPosSetV(model, &pos);
        MBModelRotSet(model, 2.5 * sin((M_PI * (1440.0f * time)) / 180.0), 0.0f, (2.5 * sin((M_PI * (1440.0f * time)) / 180.0)));
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, motId[1], 0.0f, 8.0f, 0);
    MBModelPosGet(model, &pos);
    posTop = pos;
    posTop.y += 15.000001f;
    for (i = 1; (u32)i <= 27; i++) {
        time = (float)i / 27.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * time)) / 180.0), &pos, &posTop, &liftPos);
        MBModelPosSetV(model, &liftPos);
        MBModelRotSet(model, 20.0 * sin((M_PI * (360.0f * time)) / 180.0), 0.0f, 0.0f);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x460);
    MBPlayerPosGet(work->playerNo, &effPos);
    effPos.y += 200.0f;
    effPos.x -= 20.0f;
    vel.x = -30.0f * CAPTRAP_RANDF();
    vel.y = 90.0f * (-0.5f + CAPTRAP_RANDF());
    vel.z = 0.0f;
    MBCapsuleCoinGlowEffAdd(work->glowObj, &effPos, &vel);
    scale.x = 0.5f;
    scale.y = 3.0f;
    scale.z = 100.0f * (1.0f + 0.25f * CAPTRAP_RANDF());
    MBCapsuleRingHitEffAdd(work->ringObj, effPos, vel, scale);
    omVibrate(work->playerNo, 20, 7, 3);
    MBPlayerEffectSet(playerNo, TRUE);
    MBModelPosGet(model, &pos);
    posTop = pos;
    posTop.y += 1000.0f;
    posTop.z -= 400.0f;
    for (i = 1; (u32)i <= 30; i++) {
        time = (float)i / 30.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * time)) / 180.0), &pos, &posTop, &liftPos);
        MBModelPosSetV(model, &liftPos);
        MBModelRotSet(model, -90.0f * time, 720.0f * time, 0.0f);
        HuPrcVSleep();
    }
    MBModelDispSet(model, FALSE);
    HuPrcSleep(18);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(12);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBWalkNumDispSet(work->playerNo, FALSE);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        MBCameraViewSet(playerNo, 2);
    }
    MBPlayerCommonMotionKill(playerNo, motId[0]);
    MBPlayerCommonMotionKill(playerNo, motId[1]);
    HuPrcEnd();
}

void MBCapsuleDossunDestroy(void)
{
}

void MBCapsuleDossunMotReset(void *workP)
{
    CAPWORK *work = workP;
    int playerNo = work->playerNo;

    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    while (MBCapsuleWorkTrapFind(playerNo, work->masuId, 23) == 0) {
        HuPrcVSleep();
    }
}

/* Flattened player flies in an arc to the Dossun space. work[0] player, work[1] space,
 * work[2] arrival flag, work[3] kill flag; rot.x counts frames, trans is the start position and
 * scale the offset added to the destination. */
static void DossunPaperObjUpdate(OMOBJ *obj)
{
    int playerNo;
    int masuId;
    int frame;
    HuVecF out;
    HuVecF from;
    HuVecF to;
    float t;
    float ang;

    if (MBKillCheck() || obj->work[3] != 0) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    playerNo = obj->work[0];
    masuId = obj->work[1];
    frame = (int)obj->rot.x;
    t = (float)++frame / 120.0f;
    ang = 540.0f * t;
    if (t > 1.0f) {
        obj->work[2] = 1;
        return;
    }
    from.x = obj->trans.x;
    from.y = obj->trans.y;
    from.z = obj->trans.z;
    MBMasuPosGet(masuId, &to);
    to.x += obj->scale.x;
    to.y += obj->scale.y;
    to.z += obj->scale.z;
    MBCapsuleVecChase(t, &from, &to, &out);
    out.x += 0.65f * (100.0 * sin((M_PI * ang) / 180.0f)) * cos((M_PI * (90.0f * t)) / 180.0f);
    MBPlayerPosSetV(playerNo, &out);
    MBPlayerRotSet(playerNo, 0.0f, 0.0f, 30.0 * sin((M_PI * ang) / 180.0f));
    MBPlayerDispSet(playerNo, TRUE);
    obj->rot.x = frame;
}

/* Dokan capsule: the player drops into a warp pipe and pops out of another one at the space the
 * player's next-space slot points to. */
void MBCapsuleDokan(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int masuId = work->masuIdNext;
    int destMasu = CAPPLAYER_GET(playerNo)->masuNext;
    int pipe;
    int masuNum;
    int masuNumPrev;
    int frame;
    float time;
    float scale;
    float rate;
    HuVecF pos;
    HuVecF startPos;
    HuVecF masuPos;
    HuVecF offset;

    MBPlayerCommonMotionCreate(playerNo, 25);
    MBPlayerCommonMotionCreate(playerNo, 21);
    MBPlayerCommonMotionCreate(playerNo, 22);
    MBPlayerCommonMotionCreate(playerNo, 11);
    HuPrcVSleep();
    masuNum = MBCapsuleMasuEndGet(work->playerNo);
    if (masuNum <= 0) {
        masuNum = 1;
    }
    do {
        rate = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / (float)masuNum;
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        HuPrcVSleep();
    } while (rate < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    MBWalkNumDispSet(playerNo, FALSE);
    MBCameraViewSet(playerNo, 0);
    while (MBPlayerMotionBackupGet(playerNo) != 1) {
        HuPrcVSleep();
    }
    pipe = MBCapsuleModelCreate(&work->objWork, 0xF004F, NULL, FALSE, FALSE, FALSE);
    MBModelMasuHookSet(pipe, masuId);
    MBModelMasuHookAttrSet(pipe, 2);
    MBAudFXPlay(0x443);
    MBPlayerMotionShiftSet(playerNo, 25, 0.0f, 8.0f, 0x40000001);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    for (frame = 1; (u32)frame <= 30; frame++) {
        time = (float)frame / 30.0f;
        scale = sin((M_PI * (90.0f * time)) / 180.0) + sin((M_PI * (180.0f * time)) / 180.0);
        MBModelScaleSet(pipe, scale, scale, scale);
        MBMasuPosGet(masuId, &masuPos);
        pos.x = masuPos.x;
        pos.y = masuPos.y + 100.0f * scale;
        pos.z = masuPos.z;
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 21, 0.0f, 8.0f, 0);
    MBAudFXPlay(0x459);
    for (frame = 1; (u32)frame <= 45; frame++) {
        time = (float)frame / 45.0f;
        scale = cos((M_PI * (90.0f * time)) / 180.0);
        if (scale < 0.001f) {
            scale = 0.001f;
        }
        MBMasuPosGet(masuId, &masuPos);
        pos.x = masuPos.x;
        pos.y = 100.0f + masuPos.y - 0.5 * (100.0 * sin((M_PI * (90.0f * time)) / 180.0));
        pos.z = masuPos.z;
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBWipeDissolveFadeOut();
    MBMasuNextSet(destMasu);
    MBPlayerDispSet(playerNo, FALSE);
    CAPPLAYER_GET(playerNo)->masuIdNext = destMasu;
    MBModelDispSet(pipe, FALSE);
    offset.x = offset.z = 0.0f;
    offset.y = 100.0f;
    MBCameraMasuViewSet(destMasu, NULL, &offset, -1.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    MBAudFXPlay(0x443);
    MBModelMasuHookSet(pipe, destMasu);
    MBModelDispSet(pipe, TRUE);
    for (frame = 1; (u32)frame < 30; frame++) {
        time = (float)frame / 30.0f;
        scale = sin((M_PI * (90.0f * time)) / 180.0) + sin((M_PI * (180.0f * time)) / 180.0);
        MBModelScaleSet(pipe, scale, scale, scale);
        HuPrcVSleep();
    }
    MBMasuPosGet(destMasu, &masuPos);
    startPos.x = masuPos.x;
    startPos.y = 100.0f + masuPos.y;
    startPos.z = masuPos.z;
    MBPlayerDispSet(playerNo, TRUE);
    MBCapsulePlayerMotionSet(playerNo, 0, 22, 11, 0, 0x40000001, 0, 1);
    for (frame = 1; (u32)frame <= 60; frame++) {
        time = (float)frame / 60.0f;
        if (time < 0.5f) {
            scale = 2.0f * time;
        } else {
            scale = 1.0f;
        }
        if (time < 0.5f) {
            rate = 1.0f - 2.0f * time;
        } else {
            rate = 0.0f;
        }
        MBMasuPosGet(destMasu, &masuPos);
        MBCapsuleVecChase(time, &startPos, &masuPos, &pos);
        pos.y += 3.5 * (100.0 * sin((M_PI * (180.0f * time)) / 180.0));
        MBPlayerPosSetV(playerNo, &pos);
        MBModelScaleSet(pipe, rate, rate, rate);
        HuPrcVSleep();
    }
    MBModelDispSet(pipe, FALSE);
    MBPlayerDispSet(playerNo, TRUE);
    MBPlayerScaleSet(playerNo, 1.0f, 1.0f, 1.0f);
    CAPPLAYER_GET(playerNo)->masuId = destMasu;
    CAPPLAYER_GET(playerNo)->masuPrev = destMasu;
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    omVibrate(playerNo, 20, 4, 4);
    HuPrcSleep(60);
    MBCapsulePlayerMotShiftWait(playerNo, 1, 0x40000001, TRUE);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBCameraViewSet(playerNo, 2);
        MBCameraMotionWait();
        MBWalkNumDispSet(playerNo, TRUE);
    }
    MBPlayerCommonMotionKill(playerNo, 25);
    MBPlayerCommonMotionKill(playerNo, 21);
    MBPlayerCommonMotionKill(playerNo, 22);
    MBPlayerCommonMotionKill(playerNo, 11);
    HuPrcEnd();
}

/* Dokan capsule for a team: both partners drop into the pipe one after the other and pop out of
 * the pipe at the destination space side by side. */
void MBCapsuleDokanTeam(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int partnerNo = (s16)MBPlayerOtherGet(playerNo);
    int masuId = work->masuIdNext;
    int destMasu = CAPPLAYER_GET(playerNo)->masuNext;
    int pipe;
    int masuNum;
    int masuNumPrev;
    int frame;
    int steps;
    int playerVibratedF;
    int partnerVibratedF;
    float time;
    float scale;
    float playerT;
    float pipeScale;
    float partnerT;
    HuVecF pos;
    HuVecF partnerPos;
    HuVecF destPos;
    HuVecF masuPos;
    HuVecF diff;
    HuVecF playerExit;
    HuVecF partnerExit;
    HuVecF offset;

    MBPlayerCommonMotionCreate(playerNo, 25);
    MBPlayerCommonMotionCreate(playerNo, 21);
    MBPlayerCommonMotionCreate(playerNo, 22);
    MBPlayerCommonMotionCreate(playerNo, 11);
    HuPrcVSleep();
    MBPlayerCommonMotionCreate(partnerNo, 21);
    MBPlayerCommonMotionCreate(partnerNo, 22);
    MBPlayerCommonMotionCreate(partnerNo, 11);
    HuPrcVSleep();
    masuNum = MBCapsuleMasuEndGet(work->playerNo);
    if (masuNum <= 0) {
        masuNum = 1;
    }
    do {
        pipeScale = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / (float)masuNum;
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        HuPrcVSleep();
    } while (pipeScale < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    MBWalkNumDispSet(playerNo, FALSE);
    MBCameraViewSet(playerNo, 0);
    while (MBPlayerMotionBackupGet(playerNo) != 1) {
        HuPrcVSleep();
    }
    pipe = MBCapsuleModelCreate(&work->objWork, 0xF004F, NULL, FALSE, FALSE, FALSE);
    MBModelMasuHookSet(pipe, masuId);
    MBModelMasuHookAttrSet(pipe, 2);
    MBAudFXPlay(0x443);
    MBPlayerMotionShiftSet(playerNo, 25, 0.0f, 8.0f, 0x40000001);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    for (frame = 1; (u32)frame <= 30; frame++) {
        time = (float)frame / 30.0f;
        scale = sin((M_PI * (90.0f * time)) / 180.0) + sin((M_PI * (180.0f * time)) / 180.0);
        MBModelScaleSet(pipe, scale, scale, scale);
        MBMasuPosGet(masuId, &masuPos);
        pos.x = masuPos.x;
        pos.y = masuPos.y + 100.0f * scale;
        pos.z = masuPos.z;
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 21, 0.0f, 8.0f, 0);
    MBAudFXPlay(0x459);
    for (frame = 1; (u32)frame <= 45; frame++) {
        time = (float)frame / 45.0f;
        scale = cos((M_PI * (90.0f * time)) / 180.0);
        if (scale < 0.001f) {
            scale = 0.001f;
        }
        MBMasuPosGet(masuId, &masuPos);
        pos.x = masuPos.x;
        pos.y = 100.0f + masuPos.y - 0.5 * (100.0 * sin((M_PI * (90.0f * time)) / 180.0));
        pos.z = masuPos.z;
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerDispSet(playerNo, FALSE);
    MBPlayerTeamMoveWait(playerNo);
    MBPlayerPosGet(partnerNo, &partnerPos);
    MBMasuPosGet(masuId, &destPos);
    destPos.y += 100.0f;
    HuSubVecF(&diff, &destPos, &partnerPos);
    MBPlayerRotSet(partnerNo, 0.0f, 180.0 * (atan2(diff.x, diff.z) / M_PI), 0.0f);
    MBPlayerMotionShiftSet(partnerNo, 5, 0.0f, 8.0f, 0);
    MBPlayerPosFixSnapSet(partnerNo, FALSE);
    MBAudFXPlay(0x459);
    steps = (int)(1.5f * MBPlayerWalkSpeedGet());
    for (frame = 1; frame <= steps; frame++) {
        time = (float)frame / (float)steps;
        MBMasuPosGet(masuId, &destPos);
        destPos.y += 100.0f;
        MBCapsuleVecChase(time, &partnerPos, &destPos, &pos);
        pos.y += 3.0 * (100.0 * sin((M_PI * (180.0f * time)) / 180.0));
        MBPlayerPosSetV(partnerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(partnerNo, 21, 0.0f, 8.0f, 0);
    for (frame = 1; (u32)frame <= 45; frame++) {
        time = (float)frame / 45.0f;
        scale = cos((M_PI * (90.0f * time)) / 180.0);
        if (scale < 0.001f) {
            scale = 0.001f;
        }
        MBMasuPosGet(masuId, &masuPos);
        pos.x = masuPos.x;
        pos.y = 100.0f + masuPos.y - 0.5 * (100.0 * sin((M_PI * (90.0f * time)) / 180.0));
        pos.z = masuPos.z;
        MBPlayerPosSetV(partnerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerDispSet(partnerNo, FALSE);
    MBWipeDissolveFadeOut();
    MBMasuNextSet(destMasu);
    CAPPLAYER_GET(playerNo)->masuIdNext = destMasu;
    CAPPLAYER_GET(partnerNo)->masuIdNext = destMasu;
    MBModelDispSet(pipe, FALSE);
    offset.x = offset.z = 0.0f;
    offset.y = 100.0f;
    MBCameraMasuViewSet(destMasu, NULL, &offset, -1.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    MBAudFXPlay(0x443);
    MBModelMasuHookSet(pipe, destMasu);
    MBModelDispSet(pipe, TRUE);
    for (frame = 1; (u32)frame < 30; frame++) {
        time = (float)frame / 30.0f;
        scale = sin((M_PI * (90.0f * time)) / 180.0) + sin((M_PI * (180.0f * time)) / 180.0);
        MBModelScaleSet(pipe, scale, scale, scale);
        HuPrcVSleep();
    }
    MBMasuPosGet(destMasu, &masuPos);
    playerExit.x = masuPos.x - 10.0f;
    playerExit.y = 75.0f + masuPos.y;
    playerExit.z = masuPos.z;
    partnerExit.x = 10.0f + masuPos.x;
    partnerExit.y = 75.0f + masuPos.y;
    partnerExit.z = masuPos.z;
    playerVibratedF = partnerVibratedF = 0;
    MBPlayerDispSet(playerNo, TRUE);
    MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
    MBPlayerRotSet(partnerNo, 0.0f, 0.0f, 0.0f);
    MBCapsulePlayerMotionSet(playerNo, 0, 22, 11, 0, 0x40000001, 0, 1);
    MBCapsulePlayerMotionSet(partnerNo, 0, 22, 11, 0, 0x40000001, 0, 1);
    for (frame = 1; (u32)frame <= 90; frame++) {
        time = (float)frame / 60.0f;
        if (time < 0.5f) {
            scale = 2.0f * time;
        } else {
            scale = 1.0f;
        }
        if ((u32)frame < 21) {
            pipeScale = 1.0f;
        } else {
            pipeScale = 1.0f - (float)frame / 39.0f;
        }
        if (pipeScale < 0.0f) {
            pipeScale = 0.0f;
        }
        if ((u32)frame < 60) {
            playerT = (float)frame / 60.0f;
        } else {
            playerT = 1.0f;
        }
        if (playerT > 1.0f) {
            playerT = 1.0f;
        }
        if ((u32)frame < 15) {
            partnerT = 0.0f;
        } else {
            partnerT = (float)(u32)(frame - 15) / 60.0f;
        }
        if (partnerT > 1.0f) {
            partnerT = 1.0f;
        }
        MBMasuPosGet(destMasu, &partnerPos);
        partnerPos.x -= 65.0f;
        MBCapsuleVecChase(playerT, &playerExit, &partnerPos, &pos);
        pos.y += 3.5 * (100.0 * sin((M_PI * (180.0f * playerT)) / 180.0));
        MBPlayerPosSetV(playerNo, &pos);
        if (playerT >= 1.0f) {
            if (!playerVibratedF) {
                omVibrate(playerNo, 20, 4, 4);
            }
            playerVibratedF = 1;
            CAPPLAYER_GET(playerNo)->masuId = destMasu;
            MBPlayerPosFixSnapSet(playerNo, TRUE);
        }
        if (partnerT > 0.0f) {
            MBPlayerDispSet(partnerNo, TRUE);
        }
        MBMasuPosGet(destMasu, &destPos);
        destPos.x += 65.0f;
        MBCapsuleVecChase(partnerT, &partnerExit, &destPos, &pos);
        pos.y += 3.5 * (100.0 * sin((M_PI * (180.0f * partnerT)) / 180.0));
        MBPlayerPosSetV(partnerNo, &pos);
        if (partnerT >= 1.0f) {
            if (!partnerVibratedF) {
                omVibrate(partnerNo, 20, 4, 4);
            }
            partnerVibratedF = 1;
            CAPPLAYER_GET(partnerNo)->masuId = destMasu;
            MBPlayerPosFixSnapSet(partnerNo, TRUE);
        }
        MBModelScaleSet(pipe, pipeScale, pipeScale, pipeScale);
        HuPrcVSleep();
    }
    MBModelDispSet(pipe, FALSE);
    MBPlayerDispSet(playerNo, TRUE);
    MBPlayerScaleSet(playerNo, 1.0f, 1.0f, 1.0f);
    CAPPLAYER_GET(playerNo)->masuId = destMasu;
    CAPPLAYER_GET(playerNo)->masuPrev = destMasu;
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBPlayerDispSet(partnerNo, TRUE);
    MBPlayerScaleSet(partnerNo, 1.0f, 1.0f, 1.0f);
    CAPPLAYER_GET(partnerNo)->masuId = destMasu;
    CAPPLAYER_GET(partnerNo)->masuPrev = destMasu;
    MBPlayerPosFixSnapSet(partnerNo, TRUE);
    HuPrcSleep(60);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    MBPlayerMotionShiftSet(partnerNo, 1, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(10);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBCameraViewSet(playerNo, 2);
        MBCameraMotionWait();
        MBWalkNumDispSet(playerNo, TRUE);
    }
    MBPlayerCommonMotionKill(playerNo, 25);
    MBPlayerCommonMotionKill(playerNo, 21);
    MBPlayerCommonMotionKill(playerNo, 22);
    MBPlayerCommonMotionKill(playerNo, 11);
    MBPlayerCommonMotionKill(partnerNo, 21);
    MBPlayerCommonMotionKill(partnerNo, 22);
    MBPlayerCommonMotionKill(partnerNo, 11);
    HuPrcEnd();
}

/* Dokan capsule for a metal player: the player sinks into the pipe, which is then pulled out of
 * the board and flung away. */
void MBCapsuleDokanMetal(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int playerNo = work->playerNo;
    int masuId = work->masuIdNext;
    int pipe;
    int masuNum;
    int masuNumPrev;
    int frame;
    float time;
    float scale;
    float rate;
    HuVecF pos;
    HuVecF masuPos;
    HuVecF startPos;
    HuVecF pipePos;
    HuVecF out;

    MBPlayerCommonMotionCreate(playerNo, 25);
    HuPrcVSleep();
    MBPlayerCommonMotionCreate(playerNo, 21);
    HuPrcVSleep();
    work->explodeObj = MBCapsuleExplodeEffCreate();
    HuPrcVSleep();
    masuNum = MBCapsuleMasuEndGet(work->playerNo);
    if (masuNum <= 0) {
        masuNum = 1;
    }
    do {
        rate = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / (float)masuNum;
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        HuPrcVSleep();
    } while (rate < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    MBWalkNumDispSet(playerNo, FALSE);
    MBCameraViewSet(playerNo, 0);
    while (MBPlayerMotionBackupGet(playerNo) != 1) {
        HuPrcVSleep();
    }
    pipe = MBCapsuleModelCreate(&work->objWork, 0xF004F, NULL, FALSE, FALSE, FALSE);
    MBModelMasuHookSet(pipe, masuId);
    MBModelMasuHookAttrSet(pipe, 2);
    MBPlayerMotionShiftSet(playerNo, 25, 0.0f, 8.0f, 0x40000001);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    for (frame = 1; (u32)frame <= 30; frame++) {
        time = (float)frame / 30.0f;
        scale = sin((M_PI * (90.0f * time)) / 180.0) + sin((M_PI * (180.0f * time)) / 180.0);
        MBModelScaleSet(pipe, scale, scale, scale);
        MBMasuPosGet(masuId, &masuPos);
        pos.x = masuPos.x;
        pos.y = masuPos.y + 100.0f * scale;
        pos.z = masuPos.z;
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerEffectSet(playerNo, FALSE);
    MBPlayerMotionShiftSet(playerNo, 21, 0.0f, 8.0f, 0);
    MBAudFXPlay(0x459);
    for (frame = 1; (u32)frame <= 45; frame++) {
        time = (float)frame / 45.0f;
        scale = cos((M_PI * (90.0f * time)) / 180.0);
        if (scale < 0.001f) {
            scale = 0.001f;
        }
        MBMasuPosGet(masuId, &masuPos);
        pos.x = masuPos.x;
        pos.y = 100.0f + masuPos.y - 0.5 * (100.0 * sin((M_PI * (90.0f * time)) / 180.0));
        pos.z = masuPos.z;
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x461);
    for (frame = 1; (u32)frame <= 60; frame++) {
        time = (float)frame / 60.0f;
        MBModelRotSet(pipe, time * (10.0 * sin((M_PI * (1440.0f * time)) / 180.0)), 0.0f, (time * (10.0 * -sin((M_PI * (1440.0f * time)) / 180.0))));
        HuPrcVSleep();
    }
    MBMasuPosGet(masuId, &pos);
    MBPlayerPosSetV(playerNo, &pos);
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBPlayerMotionSet(playerNo, 7, 0);
    MBPlayerMotionTimeSet(playerNo, 25.0f);
    MBMasuPosGet(masuId, &startPos);
    pipePos = startPos;
    pipePos.y += 1000.0f;
    pipePos.z -= 400.0f;
    MBCapsuleDustHeavyAdd(work->explodeObj, startPos);
    MBCapsuleDustHeavyAdd(work->explodeObj, startPos);
    MBPlayerEffectSet(playerNo, TRUE);
    MBAudFXPlay(0x460);
    MBModelMasuHookSet(pipe, 0);
    for (frame = 1; (u32)frame <= 30; frame++) {
        time = (float)frame / 30.0f;
        MBCapsuleVecChase(sin((M_PI * (90.0f * time)) / 180.0), &startPos, &pipePos, &out);
        MBModelPosSetV(pipe, &out);
        MBModelRotSet(pipe, -90.0f * time, 720.0f * time, 0.0f);
        HuPrcVSleep();
    }
    HuPrcSleep(18);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(12);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBCameraViewSet(playerNo, 2);
        MBCameraMotionWait();
        MBWalkNumDispSet(playerNo, TRUE);
    }
    MBPlayerCommonMotionKill(playerNo, 25);
    MBPlayerCommonMotionKill(playerNo, 21);
    HuPrcEnd();
}

void MBCapsuleDokanDestroy(void)
{
}

void MBCapsuleDokanMotReset(void *workP)
{
    CAPWORK *work = workP;
    int playerNo = work->playerNo;

    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, CAPTRAP_MOT_ATTR);
    while (MBCapsuleWorkTrapFind(playerNo, work->masuId, 24) == 0) {
        HuPrcVSleep();
    }
}

/* Bomhei capsule: a bomb drops in and a glowing fuse hops onto the player, then the player is
 * blown along to the next space (or just knocked back when there is none). */
void MBCapsuleBomhei(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int shiftedF = 0;
    int playerNo = work->playerNo;
    int masuId = work->masuIdNext;
    int frame;
    int motId[8];
    int model;
    int attachment;
    OMOBJ *obj;
    int destMasu;
    HuVecF effPos;
    HuVecF masuPos;
    HuVecF destPos;
    HuVecF vel;
    HuVecF scale;
    HuVecF pos;
    int masuNum;
    int masuNumPrev;
    int steps;
    int effect;
    float time;
    float height;
    float dist;
    float rate;

    destMasu = BomheiMasuDestGet(masuId);
    if (destMasu <= 0) {
        destMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    }
    work->glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffAnimSet(work->glowObj, 0xF003A);
    HuPrcVSleep();
    work->ringObj = MBCapsuleRingHitEffCreate();
    HuPrcVSleep();
    model = MBCapsuleModelCreate(&work->objWork, 0xF0041, NULL, FALSE, FALSE, FALSE);
    MBModelLayerSet(model, 3);
    MBModelAttrSet(model, CAPTRAP_MOT_ATTR);
    MBModelDispSet(model, FALSE);
    HuPrcVSleep();
    attachment = MBCapsuleModelCreate(&work->objWork, 0xF0043, NULL, FALSE, FALSE, FALSE);
    MBModelAttrSet(attachment, CAPTRAP_MOT_ATTR);
    MBModelLayerSet(attachment, 5);
    MBModelHookSet(model, "itemhook_C", attachment);
    HuPrcVSleep();
    motId[0] = MBPlayerMotionCreate(playerNo, 0xB00017);
    HuPrcVSleep();
    motId[1] = MBPlayerMotionCreate(playerNo, 0xB00019);
    HuPrcVSleep();
    motId[2] = MBPlayerMotionCreate(playerNo, 0xAA004B);
    HuPrcVSleep();
    MBPlayerCommonMotionCreate(playerNo, 11);
    HuPrcVSleep();
    masuNum = MBCapsuleMasuEndGet(work->playerNo);
    if (masuNum <= 0) {
        masuNum = 1;
    }
    do {
        rate = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / (float)masuNum;
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        HuPrcVSleep();
    } while (rate < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    MBWalkNumDispSet(playerNo, FALSE);
    MBCameraViewSet(playerNo, 0);
    while (MBPlayerMotionBackupGet(playerNo) != 1) {
        HuPrcVSleep();
    }
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, BomheiObjUpdate);
    obj->work[0] = model;
    obj->work[1] = masuId;
    obj->work[2] = obj->work[3] = 0;
    MBPlayerMotionShiftSet(playerNo, motId[0], 0.0f, 8.0f, 0);
    HuPrcSleep(27);
    MBAudFXPlay(0x324);
    MBPlayerMotionShiftSet(playerNo, motId[1], 0.0f, 8.0f, 0);
    HuPrcSleep(15);
    MBPlayerPosGet(playerNo, &pos);
    pos.y += 175.0f;
    pos.x -= 20.0f;
    vel.x = -30.0f * CAPTRAP_RANDF();
    vel.y = 90.0f * (-0.5f + CAPTRAP_RANDF());
    vel.z = 0.0f;
    MBCapsuleCoinGlowEffAdd(work->glowObj, &pos, &vel);
    scale.x = 0.5f;
    scale.y = 3.0f;
    scale.z = 100.0f * (1.0f + 0.25f * CAPTRAP_RANDF());
    MBCapsuleRingHitEffAdd(work->ringObj, pos, vel, scale);
    MBCapsulePlayerMotionSet(playerNo, 0, motId[2], 11, 0, 0x40000001, 0, 1);
    while (MBModelDispGet(model) != 0) {
        HuPrcVSleep();
    }
    MBModelPosGet(model, &effPos);
    MBAudFXPlay(0x323);
    effect = MBCapsuleModelCreate(&work->objWork, 0xF0042, NULL, FALSE, FALSE, FALSE);
    MBModelLayerSet(effect, 3);
    MBModelScaleSet(effect, 1.2f, 1.2f, 1.2f);
    MBMotionTimeSet(effect, 5.0f);
    MBMotionSpeedSet(effect, 1.0f);
    MBPlayerPosGet(playerNo, &effPos);
    effPos.y += 50.0f;
    MBModelPosSetV(effect, &effPos);
    omVibrate(playerNo, 20, 7, 3);
    MBMasuNextSet(destMasu);
    if (destMasu < 0) {
        MBPlayerMotionSet(playerNo, 4, 0);
        while (!MBCapsulePlayerMotShiftCheck(playerNo)) {
            HuPrcVSleep();
        }
        while (MBPlayerMotionTimeGet(playerNo) < 0.7f * MBPlayerMotionMaxTimeGet(playerNo)) {
            HuPrcVSleep();
        }
        MBCapsulePlayerMotShiftWait(playerNo, 11, 0x40000001, TRUE);
        HuPrcSleep(120);
    } else {
        MBMasuPosGet(masuId, &masuPos);
        MBMasuPosGet(destMasu, &destPos);
        HuSubVecF(&pos, &masuPos, &destPos);
        dist = VECMag(&pos);
        steps = dist / 40.0f;
        if ((u32)steps < 30) {
            steps = 30;
        }
        height = dist / 2.0f;
        if (height < 300.0f) {
            height = 300.0f;
        }
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        CAPPLAYER_GET(playerNo)->masuIdNext = destMasu;
        MBPlayerMotionSet(playerNo, 4, 0);
        for (frame = 1; frame <= steps; frame++) {
            time = (float)frame / (float)steps;
            MBCapsuleVecChase(time, &masuPos, &destPos, &effPos);
            effPos.y += height * sin((M_PI * (180.0f * time)) / 180.0);
            MBPlayerPosSetV(playerNo, &effPos);
            MBPlayerRotSet(playerNo, 360.0 * sin((M_PI * (90.0f * time)) / 180.0), 0.0f, 0.0f);
            if (!shiftedF) {
                if (frame == steps || MBPlayerMotionTimeGet(playerNo) >= 0.7f * MBPlayerMotionMaxTimeGet(playerNo)) {
                    MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, 0x40000001);
                    shiftedF = 1;
                }
            }
            HuPrcVSleep();
        }
        MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
        MBPlayerPosFixSnapSet(playerNo, TRUE);
        CAPPLAYER_GET(playerNo)->masuId = destMasu;
        CAPPLAYER_GET(playerNo)->masuPrev = destMasu;
        HuPrcSleep(120);
    }
    MBCapsulePlayerMotShiftWait(playerNo, 1, 0x40000001, TRUE);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBCameraViewSet(playerNo, 2);
        MBCameraMotionWait();
        MBWalkNumDispSet(playerNo, TRUE);
    }
    MBPlayerCommonMotionKill(playerNo, motId[0]);
    MBPlayerCommonMotionKill(playerNo, motId[1]);
    MBPlayerCommonMotionKill(playerNo, motId[2]);
    MBPlayerCommonMotionKill(playerNo, 11);
    HuPrcEnd();
}

/* Bomhei capsule for a team: both partners are blasted along to the next space together. */
void MBCapsuleBomheiTeam(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int shiftedF = 0;
    int playerNo = work->playerNo;
    int partnerNo = (s16)MBPlayerOtherGet(playerNo);
    int masuId = work->masuIdNext;
    int destMasu;
    int steps;
    int attachment;
    OMOBJ *obj;
    int effect;
    int motId[8];
    int partnerMotId[8];
    HuVecF effPos;
    HuVecF masuPos;
    HuVecF destPos;
    HuVecF pos;
    HuVecF playerPos;
    HuVecF partnerPos;
    HuVecF diff;
    HuVecF rot;
    HuVecF vel;
    HuVecF scale;
    int masuNum;
    int masuNumPrev;
    int frame;
    int model;
    float time;
    float height;
    float dist;
    float rate;

    destMasu = BomheiMasuDestGet(masuId);
    if (destMasu <= 0) {
        destMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    }
    work->glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffAnimSet(work->glowObj, 0xF003A);
    HuPrcVSleep();
    work->ringObj = MBCapsuleRingHitEffCreate();
    HuPrcVSleep();
    model = MBCapsuleModelCreate(&work->objWork, 0xF0041, NULL, FALSE, FALSE, FALSE);
    MBModelLayerSet(model, 3);
    MBModelAttrSet(model, CAPTRAP_MOT_ATTR);
    MBModelDispSet(model, FALSE);
    HuPrcVSleep();
    attachment = MBCapsuleModelCreate(&work->objWork, 0xF0043, NULL, FALSE, FALSE, FALSE);
    MBModelAttrSet(attachment, CAPTRAP_MOT_ATTR);
    MBModelLayerSet(attachment, 5);
    MBModelHookSet(model, "itemhook_C", attachment);
    HuPrcVSleep();
    motId[0] = MBPlayerMotionCreate(playerNo, 0xB00017);
    HuPrcVSleep();
    motId[1] = MBPlayerMotionCreate(playerNo, 0xB00019);
    HuPrcVSleep();
    motId[2] = MBPlayerMotionCreate(playerNo, 0xAA004B);
    HuPrcVSleep();
    MBPlayerCommonMotionCreate(playerNo, 11);
    HuPrcVSleep();
    partnerMotId[0] = MBPlayerMotionCreate(partnerNo, 0xB00017);
    HuPrcVSleep();
    partnerMotId[1] = MBPlayerMotionCreate(partnerNo, 0xB0001C);
    HuPrcVSleep();
    MBPlayerCommonMotionCreate(partnerNo, 11);
    HuPrcVSleep();
    masuNum = MBCapsuleMasuEndGet(work->playerNo);
    if (masuNum <= 0) {
        masuNum = 1;
    }
    do {
        rate = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / (float)masuNum;
        masuNumPrev = MBCapsuleMasuEndGet(work->playerNo);
        HuPrcVSleep();
    } while (rate < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuNumPrev);
    MBWalkNumDispSet(playerNo, FALSE);
    MBCameraViewSet(playerNo, 0);
    while (MBPlayerMotionBackupGet(playerNo) != 1) {
        HuPrcVSleep();
    }
    MBPlayerTeamWalkWait(playerNo);
    MBPlayerTeamMoveWait(playerNo);
    while (!MBPlayerPosFixCheck()) {
        HuPrcVSleep();
    }
    HuPrcSleep(6);
    MBPlayerRotateStart(playerNo, 0, 15);
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerPosGet(partnerNo, &partnerPos);
    HuSubVecF(&diff, &playerPos, &partnerPos);
    MBPlayerRotateStart(partnerNo, (int)(180.0 * (atan2(diff.x, diff.z) / M_PI)), 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, BomheiObjUpdate);
    obj->work[0] = model;
    obj->work[1] = masuId;
    obj->work[2] = obj->work[3] = 0;
    MBPlayerMotionShiftSet(playerNo, motId[0], 0.0f, 8.0f, 0);
    MBPlayerMotionShiftSet(partnerNo, partnerMotId[0], 0.0f, 8.0f, 0);
    HuPrcSleep(27);
    MBAudFXPlay(0x324);
    MBPlayerMotionShiftSet(playerNo, motId[1], 0.0f, 8.0f, 0);
    HuPrcSleep(15);
    MBPlayerPosGet(playerNo, &pos);
    pos.y += 150.0f;
    pos.x -= 20.0f;
    vel.x = -30.0f * CAPTRAP_RANDF();
    vel.y = 90.0f * (-0.5f + CAPTRAP_RANDF());
    vel.z = 0.0f;
    MBCapsuleCoinGlowEffAdd(work->glowObj, &pos, &vel);
    scale.x = 0.5f;
    scale.y = 3.0f;
    scale.z = 100.0f * (1.0f + 0.25f * CAPTRAP_RANDF());
    MBCapsuleRingHitEffAdd(work->ringObj, pos, vel, scale);
    MBCapsulePlayerMotionSet(playerNo, 0, motId[2], 11, 0, 0x40000001, 0, 1);
    MBPlayerMotionSet(partnerNo, 4, 0);
    while (!MBPlayerMotionEndCheck(partnerNo)) {
        HuPrcVSleep();
    }
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerPosGet(partnerNo, &partnerPos);
    MBPlayerRotGet(partnerNo, &rot);
    MBPlayerMotionShiftSet(partnerNo, partnerMotId[1], 0.0f, 8.0f, 0x40000001);
    HuSubVecF(&diff, &partnerPos, &playerPos);
    for (frame = 1; (u32)frame <= 18 && MBModelDispGet(model) != 0; frame++) {
        time = (float)frame / 18.0f;
        MBPlayerRotSet(partnerNo, 0.0f,
            MBCapsuleAngleSumLerp(time, rot.y, 180.0 * (atan2(diff.x, diff.z) / M_PI)), 0.0f);
        HuPrcVSleep();
    }
    while (MBModelDispGet(model) != 0) {
        HuPrcVSleep();
    }
    MBModelPosGet(model, &effPos);
    MBAudFXPlay(0x323);
    effect = MBCapsuleModelCreate(&work->objWork, 0xF0042, NULL, FALSE, FALSE, FALSE);
    MBModelLayerSet(effect, 3);
    MBModelScaleSet(effect, 1.2f, 1.2f, 1.2f);
    MBMotionTimeSet(effect, 5.0f);
    MBMotionSpeedSet(effect, 1.0f);
    MBPlayerPosGet(playerNo, &effPos);
    effPos.y += 50.0f;
    MBModelPosSetV(effect, &effPos);
    omVibrate(playerNo, 20, 7, 3);
    omVibrate(partnerNo, 20, 7, 3);
    MBMasuNextSet(destMasu);
    if (destMasu < 0) {
        MBPlayerMotionSet(playerNo, 1, 0);
        MBPlayerMotionSet(playerNo, 4, 0);
        MBPlayerMotionSet(partnerNo, 1, 0);
        MBPlayerMotionSet(partnerNo, 4, 0);
        while (!MBCapsulePlayerMotShiftCheck(playerNo)) {
            HuPrcVSleep();
        }
        while (MBPlayerMotionTimeGet(playerNo) < 0.7f * MBPlayerMotionMaxTimeGet(playerNo)) {
            HuPrcVSleep();
        }
        MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, 0x40000001);
        MBPlayerMotionShiftSet(partnerNo, 11, 0.0f, 8.0f, 0x40000001);
        HuPrcSleep(120);
    } else {
        MBMasuPosGet(masuId, &masuPos);
        MBMasuPosGet(destMasu, &destPos);
        HuSubVecF(&pos, &masuPos, &destPos);
        dist = VECMag(&pos);
        steps = dist / 40.0f;
        if ((u32)steps < 30) {
            steps = 30;
        }
        height = dist / 2.0f;
        if (height < 300.0f) {
            height = 300.0f;
        }
        MBPlayerPosGet(playerNo, &playerPos);
        MBPlayerPosGet(partnerNo, &partnerPos);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        MBPlayerPosFixSnapSet(partnerNo, FALSE);
        CAPPLAYER_GET(playerNo)->masuIdNext = destMasu;
        CAPPLAYER_GET(partnerNo)->masuIdNext = destMasu;
        MBPlayerMotionSet(playerNo, 1, 0);
        MBPlayerMotionSet(playerNo, 4, 0);
        MBPlayerMotionSet(partnerNo, 1, 0);
        MBPlayerMotionSet(partnerNo, 4, 0);
        for (frame = 1; frame <= steps; frame++) {
            time = (float)frame / (float)steps;
            MBMasuPosGet(destMasu, &masuPos);
            masuPos.x -= 65.0f;
            MBCapsuleVecChase(time, &playerPos, &masuPos, &effPos);
            effPos.y += height * sin((M_PI * (180.0f * time)) / 180.0);
            MBPlayerPosSetV(playerNo, &effPos);
            MBPlayerRotSet(playerNo, 360.0 * sin((M_PI * (90.0f * time)) / 180.0), 0.0f, 0.0f);
            MBMasuPosGet(destMasu, &destPos);
            destPos.x += 65.0f;
            MBCapsuleVecChase(time, &partnerPos, &destPos, &effPos);
            effPos.y += height * sin((M_PI * (180.0f * time)) / 180.0);
            MBPlayerPosSetV(partnerNo, &effPos);
            MBPlayerRotSet(partnerNo, 360.0 * -sin((M_PI * (90.0f * time)) / 180.0), 0.0f, 0.0f);
            if (!shiftedF) {
                if (frame == steps || MBPlayerMotionTimeGet(playerNo) >= 0.7f * MBPlayerMotionMaxTimeGet(playerNo)) {
                    MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, 0x40000001);
                    MBPlayerMotionShiftSet(partnerNo, 11, 0.0f, 8.0f, 0x40000001);
                    shiftedF = 1;
                }
            }
            HuPrcVSleep();
        }
        MBMasuPosGet(destMasu, &masuPos);
        masuPos.x -= 65.0f;
        MBPlayerPosSetV(playerNo, &masuPos);
        MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
        MBMasuPosGet(destMasu, &destPos);
        destPos.x -= 65.0f;
        MBPlayerPosSetV(playerNo, &destPos);
        MBPlayerRotSet(partnerNo, 0.0f, 0.0f, 0.0f);
        CAPPLAYER_GET(playerNo)->masuId = destMasu;
        CAPPLAYER_GET(playerNo)->masuPrev = destMasu;
        CAPPLAYER_GET(partnerNo)->masuId = destMasu;
        CAPPLAYER_GET(partnerNo)->masuPrev = destMasu;
        MBPlayerPosFixSnapSet(playerNo, TRUE);
        MBPlayerPosFixSnapSet(partnerNo, TRUE);
        HuPrcSleep(120);
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    MBPlayerMotionShiftSet(partnerNo, 1, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(10);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBCameraViewSet(playerNo, 2);
        MBCameraMotionWait();
        MBWalkNumDispSet(playerNo, TRUE);
    }
    MBPlayerCommonMotionKill(playerNo, motId[0]);
    MBPlayerCommonMotionKill(playerNo, motId[1]);
    MBPlayerCommonMotionKill(playerNo, motId[2]);
    MBPlayerCommonMotionKill(playerNo, 11);
    MBPlayerCommonMotionKill(partnerNo, partnerMotId[0]);
    MBPlayerCommonMotionKill(partnerNo, partnerMotId[1]);
    MBPlayerCommonMotionKill(partnerNo, 11);
    HuPrcEnd();
}

/* Bomhei capsule for a metal player: a bomb is strapped on, the fuse burns, and the blast flings
 * the player's bomb away. */
void MBCapsuleBomheiMetal(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    int masuId;
    int playerNo;
    int bomb;
    OMOBJ *obj;
    int attachment;
    int effect;
    int model;
    HuVecF pos;
    HuVecF effPos;
    HuVecF vel;
    HuVecF scale;
    HuVecF hookOffset;
    int motId[3];
    int masuNum;
    int masuNumPrev = 0;
    float rate;
    int masuEnd;
    float limit;
    int i;
    float time;
    float scaleF;

    playerNo = work->playerNo;
    masuId = work->masuIdNext;
    motId[0] = MBPlayerMotionCreate(playerNo, 0xB00019);
    HuPrcVSleep();
    motId[1] = MBPlayerMotionCreate(playerNo, 0xAA0051);
    HuPrcVSleep();
    motId[2] = MBPlayerMotionCreate(playerNo, 0xAA0052);
    HuPrcVSleep();
    bomb = MBCapsuleModelCreate(&work->objWork, 0xF0058, NULL, FALSE, FALSE, FALSE);
    MBModelDispSet(bomb, FALSE);
    HuPrcVSleep();
    work->glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffAnimSet(work->glowObj, 0xF003A);
    HuPrcVSleep();
    work->ringObj = MBCapsuleRingHitEffCreate();
    HuPrcVSleep();
    model = MBCapsuleModelCreate(&work->objWork, 0xF0041, NULL, FALSE, FALSE, FALSE);
    MBModelLayerSet(model, 3);
    MBModelAttrSet(model, CAPTRAP_MOT_ATTR);
    MBModelDispSet(model, FALSE);
    HuPrcVSleep();
    attachment = MBCapsuleModelCreate(&work->objWork, 0xF0043, NULL, FALSE, FALSE, FALSE);
    MBModelAttrSet(attachment, CAPTRAP_MOT_ATTR);
    MBModelLayerSet(attachment, 5);
    MBModelHookSet(model, "itemhook_C", attachment);
    HuPrcVSleep();
    masuNum = MBCapsuleMasuEndGet(work->playerNo);
    if (masuNum <= 0) {
        masuNum = 1;
    }
    do {
        rate = 1.0f - (float)(MBCapsuleMasuEndGet(work->playerNo) - 1) / (float)masuNum;
        masuEnd = MBCapsuleMasuEndGet(work->playerNo);
        HuPrcVSleep();
    } while (rate < 1.0f && MBCapsuleMasuEndGet(work->playerNo) <= masuEnd);
    MBWalkNumDispSet(playerNo, FALSE);
    MBCameraViewSet(playerNo, 0);
    while (MBPlayerMotionBackupGet(playerNo) != 1) {
        HuPrcVSleep();
    }
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, BomheiMetalObjUpdate);
    obj->work[0] = model;
    obj->work[1] = masuId;
    obj->work[2] = obj->work[3] = 0;
    MBPlayerMotionSet(playerNo, motId[0], 0);
    HuPrcSleep(15);
    MBPlayerMotionSet(playerNo, 7, 0);
    HuPrcSleep(27);
    MBAudFXPlay(0x460);
    MBPlayerPosGet(work->playerNo, &pos);
    pos.y += 200.0f;
    pos.x -= 20.0f;
    vel.x = -30.0f * CAPTRAP_RANDF();
    vel.y = 90.0f * (-0.5f + CAPTRAP_RANDF());
    vel.z = 0.0f;
    MBCapsuleCoinGlowEffAdd(work->glowObj, &pos, &vel);
    scale.x = 0.5f;
    scale.y = 3.0f;
    scale.z = 100.0f * (1.0f + 0.25f * CAPTRAP_RANDF());
    MBCapsuleRingHitEffAdd(work->ringObj, pos, vel, scale);
    while (limit = MBPlayerMotionMaxTimeGet(playerNo) - 15.0f, MBPlayerMotionTimeGet(playerNo) < limit) {
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, motId[1], 0.0f, 10.0f, 0x40000001);
    MBModelHookSet(MBPlayerModelGet(playerNo), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 1), bomb);
    MBModelDispSet(bomb, TRUE);
    for (i = 1; i <= 10; i++) {
        time = (float)i / 10.0f;
        scaleF = time;
        MBModelScaleSet(bomb, scaleF, scaleF, scaleF);
        HuPrcVSleep();
    }
    hookOffset.x = hookOffset.y = 0.0f;
    hookOffset.z = 135.0f;
    BomheiMetalGlowCreate(playerNo, &hookOffset);
    HuPrcSleep(21);
    MBPlayerMotionSet(playerNo, motId[2], 0);
    MBPlayerMotionSpeedSet(playerNo, 1.25f);
    HuPrcSleep(7);
    MBAudFXPlay(0x462);
    MBPlayerPosGet(work->playerNo, &pos);
    pos.y += 100.0f;
    pos.x -= 75.0f;
    pos.z -= 35.0f;
    pos.y -= 50.0f;
    vel.x = -45.0f * CAPTRAP_RANDF();
    vel.y = 90.0f * (-0.5f + CAPTRAP_RANDF());
    vel.z = 0.0f;
    MBCapsuleBomheiGlowEffAdd(work->glowObj, &pos, &vel);
    vel.x = -45.0f * CAPTRAP_RANDF();
    vel.y = 90.0f * (-0.5f + CAPTRAP_RANDF());
    vel.z = 0.0f;
    MBCapsuleBomheiGlowEffAdd(work->glowObj, &pos, &vel);
    vel.x = -30.0f * CAPTRAP_RANDF();
    vel.y = 90.0f * (-0.5f + CAPTRAP_RANDF());
    vel.z = 0.0f;
    scale.x = 0.5f;
    scale.y = 3.0f;
    scale.z = 100.0f * (1.0f + 0.25f * CAPTRAP_RANDF());
    MBCapsuleRingHitEffAdd(work->ringObj, pos, vel, scale);
    while (MBModelDispGet(model) != 0) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x323);
    effect = MBCapsuleModelCreate(&work->objWork, 0xF0042, NULL, FALSE, FALSE, FALSE);
    MBModelLayerSet(effect, 3);
    MBModelScaleSet(effect, 1.2f, 1.2f, 1.2f);
    MBMotionTimeSet(effect, 5.0f);
    MBMotionSpeedSet(effect, 1.0f);
    MBModelPosGet(model, &effPos);
    effPos.y -= 100.0f;
    MBModelPosSetV(effect, &effPos);
    HuPrcSleep(60);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    for (i = 1; i <= 8; i++) {
        time = (float)i / 8.0f;
        scaleF = 1.0f - time;
        MBModelScaleSet(bomb, scaleF, scaleF, scaleF);
        HuPrcVSleep();
    }
    MBModelHookReset(MBPlayerModelGet(playerNo));
    MBModelHookReset(model);
    MBModelDispSet(bomb, FALSE);
    if (CAPPLAYER_GET(playerNo)->moveNum > 1 || _CheckFlag(0x20001)) {
        MBCameraViewSet(playerNo, 2);
        MBCameraMotionWait();
        MBWalkNumDispSet(playerNo, TRUE);
    }
    MBPlayerCommonMotionKill(playerNo, motId[0]);
    MBPlayerCommonMotionKill(playerNo, motId[1]);
    MBPlayerCommonMotionKill(playerNo, motId[2]);
    HuPrcEnd();
}

void MBCapsuleBomheiDestroy(void)
{
}

void MBCapsuleBomheiMotReset(void *workP)
{
    CAPWORK *work = workP;
    int playerNo = work->playerNo;

    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBPlayerRotateStart(playerNo, 0, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    while (MBCapsuleWorkTrapFind(playerNo, work->masuId, 25) == 0) {
        HuPrcVSleep();
    }
}

/* Next space along the first link of a space, only on the board where the Bomhei walks. */
static int BomheiMasuDestGet(int masuId)
{
    int boardNo = GwSystem.boardNo;
    int dest;

    if (boardNo != 1) {
        return -1;
    }
    MBMasuLayerSet(1);
    if (MBMasuLinkNumGet(masuId) > 0) {
        dest = MBMasuLinkGet(masuId, 0);
    } else {
        dest = -1;
    }
    MBMasuLayerSet(0);
    return dest;
}

/* Bomhei model: drops in from above, hops over to the player, then vanishes.
 * work[0] model, work[1] space, work[2] state, work[3] frame. */
static void BomheiObjUpdate(OMOBJ *obj)
{
    static float charHeightTbl[12] = { 120.00001f, 170.0f, 170.0f, 120.00001f, 100.0f, 170.0f,
        200.0f, 70.0f, 100.0f, 70.0f, 120.00001f, 110.0f };
    int model;
    int masuId;
    int frame;
    int state;
    HuVecF from;
    HuVecF to;
    HuVecF out;
    HuVecF masuPos;
    float t;

    if (MBKillCheck() || (u32)obj->work[2] >= 3) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    model = obj->work[0];
    masuId = obj->work[1];
    state = obj->work[2];
    frame = obj->work[3];
    MBMasuPosGet(masuId, &masuPos);
    switch (state) {
        case 0:
            from = masuPos;
            from.y += charHeightTbl[GwPlayer[GwSystem.turnPlayerNo].charNo];
            to = masuPos;
            to.y += 1000.0f;
            t = (float)++frame / 45.0f;
            MBCapsuleVecChase(t * t, &to, &from, &out);
            MBModelPosSetV(model, &out);
            MBModelDispSet(model, TRUE);
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 1:
            from = masuPos;
            from.y += 200.0f;
            to = masuPos;
            to.y += 150.0f;
            to.z += 50.0f;
            t = (float)++frame / 60.0f;
            MBCapsuleVecChase(t, &from, &to, &out);
            out.y += 2.5 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
            MBModelPosSetV(model, &out);
            if (((GwSystem.turnNo + CAPPLAYER_GET(GwSystem.turnPlayerNo)->masuId) & 1) != 0) {
                MBModelRotSet(model, 0.0f, 360.0f * -t, 0.0f);
            } else {
                MBModelRotSet(model, 0.0f, 360.0f * t, 0.0f);
            }
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 2:
            MBModelDispSet(model, FALSE);
            state++;
            break;
    }
    obj->work[2] = state;
    obj->work[3] = frame;
}

/* Metal variant of the Bomhei model: drops in, hops beside the player, then flies off.
 * work[0] model, work[1] space, work[2] state, work[3] frame. */
static void BomheiMetalObjUpdate(OMOBJ *obj)
{
    static float effectHeightTbl[12] = { 25.0f, 25.0f, 35.0f, 25.0f, 25.0f, 35.0f, 40.0f, 0.0f,
        25.0f, 0.0f, 25.0f, 25.0f };
    int model;
    int masuId;
    int state;
    int frame;
    HuVecF from;
    HuVecF to;
    HuVecF out;
    HuVecF masuPos;
    float t;

    if (MBKillCheck() || (u32)obj->work[2] >= 4) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    model = obj->work[0];
    masuId = obj->work[1];
    state = obj->work[2];
    frame = obj->work[3];
    MBMasuPosGet(masuId, &masuPos);
    switch (state) {
        case 0:
            from = masuPos;
            from.y += 200.0f;
            to = masuPos;
            to.y += 1000.0f;
            t = (float)++frame / 45.0f;
            MBCapsuleVecChase(t * t, &to, &from, &out);
            MBModelPosSetV(model, &out);
            MBModelDispSet(model, TRUE);
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 1:
            from = masuPos;
            from.y += 200.0f;
            to = masuPos;
            to.x -= 75.0f;
            to.y += effectHeightTbl[GwPlayer[GwSystem.turnPlayerNo].charNo];
            to.z += 45.0f;
            t = (float)++frame / 60.0f;
            MBCapsuleVecChase(t, &from, &to, &out);
            out.y += 4.5 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
            MBModelPosSetV(model, &out);
            MBModelRotSet(model, 0.0f, 360.0f * t, 0.0f);
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 2:
            from = masuPos;
            from.y += 600.0f;
            from.z += 700.0f;
            to = masuPos;
            to.x -= 75.0f;
            to.y += 75.0f;
            if (((GwSystem.turnNo + CAPPLAYER_GET(GwSystem.turnPlayerNo)->masuId) & 1) != 0) {
                from.x += 150.0f;
            } else {
                from.x -= 150.0f;
            }
            t = (float)++frame / 24.0f;
            MBCapsuleVecChase(sin((M_PI * (90.0f * t)) / 180.0f), &to, &from, &out);
            out.y += 1.5 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
            MBModelPosSetV(model, &out);
            MBModelRotSet(model, 45.0f * t, 720.0f * t, 0.0f);
            if (t >= 1.0f) {
                frame = 0;
                state++;
            }
            break;
        case 3:
            MBModelDispSet(model, FALSE);
            state++;
            break;
    }
    obj->work[2] = state;
    obj->work[3] = frame;
}

static inline MBEFFECT *MBEffectGet(s16 id)
{
    return Hu3DData[id].hookData;
}

/* Sparkle on the Bomhei bomb while the player is metal; the particle spawns at the item hook of

 * the player model. obj->work[0] is the kill flag. */
static OMOBJ *BomheiMetalGlowCreate(int playerNo, HuVecF *offset)
{
    OMOBJ *obj;
    MBEFFECT *effP;
    MBEFFECTDATA *data;
    HuVecF pos;
    Mtx mtx;

    obj = omAddObjEx(MBObjMan, -0x8000, 1, 0, -1, BomheiMetalGlowUpdate);
    obj->stat |= 0x100;
    obj->mdlId[0] = MBEffectCreate(HuSprAnimRead(HuDataReadNum(MBBoardDataNumGet(0x80081), 0x10000000)), 1);
    Hu3DModelLayerSet(obj->mdlId[0], 5);
    effP = MBEffectGet(obj->mdlId[0]);
    effP->blendMode = 1;
    effP->stopF = playerNo;
    obj->trans.x = offset->x;
    obj->trans.y = offset->y;
    obj->trans.z = offset->z;
    Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(playerNo)), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 1), mtx);
    PSMTXMultVec(mtx, offset, &pos);
    data = effP->data;
    ((u8 *)data)[0x5C] = 1;
    data->scale = 0.0f;
    data->color.r = data->color.g = data->color.b = data->color.a = 255;
    data->time = 0;
    data->pos.x = pos.x;
    data->pos.y = pos.y;
    data->pos.z = pos.z;
    data->weight = 360.0f * CAPTRAP_RANDF();
    data->rndNo = MBRandMod(2);
    return obj;
}

static void BomheiMetalGlowUpdate(OMOBJ *obj)
{
    MBEFFECT *effP;
    MBEFFECTDATA *data;
    HuVecF pos;
    HuVecF offset;
    Mtx mtx;
    int playerNo;
    float t;

    if (obj->work[0] != 0 || MBKillCheck()) {
        MBEffectKill(obj->mdlId[0]);
        obj->mdlId[0] = -1;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    effP = MBEffectGet(obj->mdlId[0]);
    data = effP->data;
    playerNo = effP->stopF;
    offset.x = obj->trans.x;
    offset.y = obj->trans.y;
    offset.z = obj->trans.z;
    Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(playerNo)), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 1), mtx);
    PSMTXMultVec(mtx, &offset, &pos);
    data->pos.x = pos.x;
    data->pos.y = pos.y;
    data->pos.z = pos.z;
    t = (float)++data->time / 27.0f;
    data->scale = 2.0 * (100.0 * sin((M_PI * (180.0f * t)) / 180.0f));
    data->weight += 2.5f;
    if (++data->no >= 5) {
        data->rndNo = MBRandMod(2);
        data->no = 0;
    }
    if (t >= 1.0f) {
        obj->work[0] = 1;
    }
}

