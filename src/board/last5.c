#include "dolphin.h"
#include "dolphin/math.h"
#include "string.h"

#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"

/* Board engine functions used by this unit (no board headers exist yet). */
extern OMOBJMAN *MBObjMan;
extern s32 MBPlayerNum;
extern s32 MBPlayerTurnNum;

extern s16 MBMasuMoveFlagFindPath(int masuId, u32 flag);
extern void MBMasuPosGet(s16 masuId, HuVecF *pos);
extern void MBMasuTypeChange(int from, int to);
extern void MBPlayerDispSet(int playerNo, BOOL dispF);
extern void MBStatusDispForceSetAll(BOOL dispF);
extern void MBStatusCapsuleDispSet(int playerNo, BOOL dispF);
extern void MBStatusMoveSet(int playerNo, HuVecF *start, HuVecF *end, BOOL slideF, int time);
extern void MBStatusPosGet(int playerNo, HuVecF *pos);
extern BOOL MBStatusOffCheckAll(void);

extern s16 MBModelCreate(int dataNum, int *motFileTbl, BOOL animOffF);
extern void MBModelKill(s16 modelId);
extern s16 MBModelIDGet(s16 modelId);
extern void MBModelPosSetV(s16 modelId, HuVecF *pos);
extern void MBModelPosSet(s16 modelId, float x, float y, float z);
extern void MBModelPosGet(s16 modelId, HuVecF *pos);
extern void MBModelRotSet(s16 modelId, float x, float y, float z);
extern void MBModelRotGet(s16 modelId, HuVecF *rot);
extern void MBModelScaleSet(s16 modelId, float x, float y, float z);
extern void MBModelLayerSet(s16 modelId, int layer);
extern void MBModelAttrSet(s16 modelId, u32 attr);
extern void MBModelDispSet(s16 modelId, BOOL dispF);
extern void MBMotionSet(s16 modelId, int motNo, u32 attr);
extern void MBMotionShiftSet(s16 modelId, int motNo, float start, float end, u32 attr);
extern void MBMotionTimeSet(s16 modelId, float time);
extern void MBMotionSpeedSet(s16 modelId, float speed);
extern BOOL MBMotionEndCheck(s16 modelId);

extern void MBPlayerPosSetV(int playerNo, HuVecF *pos);
extern void MBPlayerPosSet(int playerNo, float x, float y, float z);
extern void MBPlayerPosReset(int playerNo);
extern void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
extern void MBPlayerRotSet(int playerNo, float x, float y, float z);
extern float MBPlayerRotYGet(int playerNo);
extern void MBPlayerRotYSet(int playerNo, float rotY);
extern void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
extern void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
extern BOOL MBPlayerMotionEndCheck(int playerNo);
extern void MBPlayerMotionEndWait(int playerNo);
extern void MBPlayerMotIdleSet(int playerNo);
extern void MBPlayerCommonMotionCreate(int playerNo, int motNo);
extern void MBPlayerCommonMotionKill(int playerNo, int motNo);
extern void MBPlayerWinLoseVoicePlay(int playerNo, int motNo, int voiceNo);
extern s16 MBPlayerOtherGet(int playerNo);
extern int MBPlayerGrpPlayerGet(int grpNo);
extern int MBPlayerGrpPlayerGetOther(int grpNo);
extern int MBPlayerGrpFindPlayer(int grpNo, int idx);
extern s16 MBPlayerGrpRankGet(int grpNo);
extern u32 MBPlayerNameMesGet(int playerNo);
extern u32 MBPlayerTagNameMesGet(int grpNo);

extern void MBCameraFocusMasuSet(int masuId);
extern void MBCameraOffsetSet(float x, float y, float z);
extern void MBCameraRotSet(float x, float y, float z);
extern float MBCameraViewZoomGet(int camNo);
extern void MBCameraZoomSet(float zoom);
extern void MBCameraSkipSet(BOOL skipF);
extern void MBCameraPosViewSet(HuVecF *pos, HuVecF *rot, int a, float zoom, float fov, BOOL b);

extern int MBWinCreate(int type, u32 mess, int speaker);
extern void MBWinWait(s16 winId);
extern void MBWinPlayerDisable(s16 winId, int playerNo);
extern void MBWinInsertMesSet(s16 winId, int mess, int idx);

extern int MBAudFXPlay(int seId);
extern void MBMusPlay(int chan, int musNo, int vol, int fade);
extern void MBMusFadeOutSpeed(int chan, int speed);
extern BOOL MBMusCheck(int chan);
extern int MBMusJinglePlay(int jingleNo);
extern void MBMusJingleWait(int jingle);
extern void MBWipeFadeIn(void);
extern void MBWipeFadeInMain(int time);
extern void MBWipeFadeOut(void);
extern void MBWipeSpecialCreate(int a, int b, int c);

extern BOOL MBKillCheck(void);
extern u32 MBRandMod(u32 max);
extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);
extern float MBAngleWrap2(float target, float cur);
extern void *MBMalloc(int size);
extern void *MBDataRead(int dataNum, int mode);

extern int MBSaiMultiExec(int playerNo, int a, int b, int c, int d, int e, int f, int g);
extern void MBSaiMotHookSet(int playerNo, void (*hook)(int playerNo));
extern BOOL MBSaiKillCheck(int playerNo);
extern void MBSaiObjHit(int playerNo);

extern int MBCapsuleMdlCreate(int capsuleNo, int a);
extern void MBCapsuleMdlKill(int mdlId);
extern int MBCapsulePlace(int a, int b);
extern void MBCapsuleMasuSet(int capsuleId, int capsuleNo, int masuId);
extern int MBCoinAddExec(int a, int grpNo, int coin, int coin2, int b, int c, int d, int e, int f, int g);
extern BOOL MBCoinDispKillAllCheck(void);

extern OMOBJ *MBKoopaTimeTelopCreate(HuVec2f *pos, float a, float b, int c);
extern void MBKoopaTimeTelopKill(OMOBJ *obj);
extern void MBKoopaTimeTelopTPLvlSet(OMOBJ *obj, float a, float b);
extern void MBKoopaTimeTelopRise(OMOBJ *obj, int n);
extern BOOL MBKoopaTimeTelopCheck(OMOBJ *obj);
extern void MBKoopaTimeTelopFocus(OMOBJ *obj, int n);
extern void MBKoopaTimeTelopDustStart(OMOBJ *obj, int frames);
extern void MBKoopaTimeTelopSprStart(OMOBJ *obj);

extern void fn_80156604(void *arr, int num);

void MBRedKoopaTypeChange(void);

#define LAST5_MESS(n) ((0x12 << 16) | (n))

typedef struct Last5RouletteWork_s {
    /* 0x00 */ u8 unused0F : 1;
    /* 0x00 */ u8 killF : 1;
    /* 0x00 */ u8 unused2F : 1;
    /* 0x00 */ u8 unused3F : 1;
    /* 0x00 */ u8 rouletteF : 1;
    /* 0x00 */ u8 diceHitF : 1;
    /* 0x00 */ u8 diceF : 1;
    /* 0x00 */ u8 unused7F : 1;
    /* 0x02 */ s16 frameCount;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s16 result;
    /* 0x0A */ s16 chanceCount;
    /* 0x0C */ s16 remainingChanceCount;
} LAST5ROULETTEWORK;

typedef struct Last5RouletteData_s {
    /* 0x00 */ int animId;
    /* 0x04 */ ANIMDATA *anim[6];
    /* 0x1C */ s8 table[20];
    /* 0x30 */ u8 unk30[0xE4 - 0x30];
} LAST5ROULETTEDATA;

typedef struct Last5Sort_s {
    /* 0x0 */ s16 score;
    /* 0x2 */ s16 id;
} LAST5SORT;

static void Last5KoopaRotate(int modelId, float angle, int motNo);
static void Last5PlayerRotate(int playerNo, float angle);
static void Last5PlayerOtherRotate(int playerNo, float angle);
static OMOBJ *Last5RouletteCreate(int masuId);
static void Last5RouletteKill(OMOBJ *obj);
static void Last5RouletteUpdate(OMOBJ *obj);
static void Last5PlayerOrderGet(int *playerOrder);
static void Last5SaiMain(int playerNo);
static void Last5SaiHook(int playerNo);
static void Last5MasuBasicMultEvent(int playerNo, int koopaMdl);
static void Last5MiniKoopaCapsuleEvent(int playerNo, int koopaMdl);
static void Last5Bonus40CoinEvent(int playerNo, int koopaMdl);
static void Last5Star10CoinEvent(int playerNo, int koopaMdl);
static void Last5RedKoopaEvent(int playerNo, int koopaMdl);
static void Last5WanWan5CoinEvent(int playerNo, int koopaMdl);

static HuVecF defKoopaTimeCameraPos = { 0.0f, 1000.0f, 0.0f };
static HuVecF defKoopaTimeCameraAngle = { -35.0f, 0.0f, 0.0f };
static HuVecF KoopaTimeCameraPos = { 0.0f, 0.0f, 0.0f };
static HuVecF KoopaTimeCameraAngle = { 0.0f, 0.0f, 0.0f };
static float defKoopaTimeCameraZoom = 4500.0f;
static float KoopaTimeCameraZoom = 3500.0f;

static u8 RouletteFlagTbl[6][6] = {
    { 30, 25, 15, 30, 0, 0 },
    { 30, 30, 25, 0, 15, 0 },
    { 20, 20, 30, 0, 0, 30 },
    { 30, 30, 25, 0, 15, 0 },
    { 30, 30, 25, 0, 15, 0 },
    { 30, 25, 15, 30, 0, 0 },
};

static int unusedTbl0[8] = { 0 };

static OMOBJ *Last5RouletteObj;

static inline void Last5VecCopy(register HuVecF *src, register HuVecF *dst)
{
    register f64 xy;
    register f32 z;

    asm {
        lfd xy, 0(src)
        lfs z, 8(src)
        stfd xy, 0(dst)
        stfs z, 8(dst)
    }
}

static inline void *Last5DataRead(int file)
{
    return MBDataRead(file, 2);
}

static inline ANIMDATA *Last5AnimRead(void *file)
{
    return HuSprAnimRead(file);
}

static inline int Last5BoardNoGet(void)
{
    return GwSystem.boardNo;
}

static inline int Last5GrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

static inline int Last5TeamFGet(void)
{
    return GwSystem.tagF;
}

void MBKoopaTimeEvent(int endF, int arg, int n)
{
    HuVec2f ofs = { 0.0f, 0.0f };
    OMOBJ *telop;
    int jingle;
    int i;
    int j;

    telop = MBKoopaTimeTelopCreate(&ofs, 1.0f, 0.0f, arg);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    MBCameraPosViewSet((HuVecF *)&KoopaTimeCameraPos, (HuVecF *)&KoopaTimeCameraAngle, 0, KoopaTimeCameraZoom, -1.0f, TRUE);
    MBWipeFadeIn();
    for (i = 1; i <= 30U; i++) {
        float lvl = (float)i / 30.0f;
        MBKoopaTimeTelopTPLvlSet(telop, 1.0f, lvl);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x355);
    MBKoopaTimeTelopRise(telop, n);
    while (!MBKoopaTimeTelopCheck(telop)) {
        HuPrcVSleep();
    }
    if (endF) {
        jingle = -1;
        MBKoopaTimeTelopFocus(telop, 3);
        while (!MBKoopaTimeTelopCheck(telop)) {
            HuPrcVSleep();
        }
        MBMusFadeOutSpeed(0, 1000);
        MBKoopaTimeTelopDustStart(telop, 120);
        i = 0;
        while (!MBKoopaTimeTelopCheck(telop)) {
            if ((i & 0xF) == 0) {
                for (j = 0; j < MBPlayerNum; j++) {
                    omVibrate(j, 20, 4, 4);
                }
            }
            HuPrcVSleep();
        }
        jingle = MBMusJinglePlay(100);
        MBKoopaTimeTelopSprStart(telop);
        while (!MBKoopaTimeTelopCheck(telop)) {
            HuPrcVSleep();
        }
        MBMusJingleWait(jingle);
        while (MBMusCheck(0)) {
            HuPrcVSleep();
        }
        MBWipeSpecialCreate(1, 9, 1);
        HuPrcVSleep();
    } else {
        MBKoopaTimeTelopDustStart(telop, n * 10 + 5);
        while (!MBKoopaTimeTelopCheck(telop)) {
            HuPrcVSleep();
        }
        MBWipeFadeOut();
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    MBKoopaTimeTelopKill(telop);
}

void MBKoopaTimeCameraSet(HuVecF *pos, HuVecF *rot, float zoom)
{
    if (pos) {
        KoopaTimeCameraPos = *pos;
    } else {
        KoopaTimeCameraPos = defKoopaTimeCameraPos;
    }
    if (rot) {
        KoopaTimeCameraAngle = *rot;
    } else {
        KoopaTimeCameraAngle = defKoopaTimeCameraAngle;
    }
    if (zoom > 1.0f) {
        KoopaTimeCameraZoom = zoom;
    } else {
        KoopaTimeCameraZoom = defKoopaTimeCameraZoom;
    }
}

void MBLast5Event(void)
{
    static int guideMotFile[8] = {
        0x110001, 0x110003, 0x110005, 0x110006,
        0x110008, 0x110009, 0x11000C, -1,
    };
    static int miniKoopaMotFile[5] = {
        0x140002, 0x140004, 0x140020, 0x140013, -1,
    };
    static HuVec2f statusPos[5] = {
        { 288.0f, -96.8f },
        { 288.0f, 92.8f },
        { 288.0f, 180.8f },
        { 288.0f, 268.8f },
        { 288.0f, 356.8f },
    };
    static int rankMesTbl[6] = {
        LAST5_MESS(3), LAST5_MESS(4), LAST5_MESS(5),
        LAST5_MESS(6), LAST5_MESS(7), LAST5_MESS(8),
    };
    HuVecF pos;
    HuVecF target;
    int playerOrder[4];
    OMOBJ *rouletteObj;
    int result;
    int unusedA = 0;
    int grpNo = 1;
    int unusedB = 0;
    int playerNo = 7;
    int guideMdl = -1;
    int koopaMdl = -1;
    int masuId;
    int winId;
    int otherPlayerNo;
    int msgIdx;
    int i;
    int j;

    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    MBStatusDispForceSetAll(FALSE);

    guideMdl = MBModelCreate(0x110000, guideMotFile, FALSE);
    HuDataDirClose(0x110000);
    MBMotionSet(guideMdl, 1, 0x40000001);
    MBMasuPosGet(masuId, &pos);
    pos.x += 250.0f;
    MBModelPosSetV(guideMdl, &pos);
    MBModelRotSet(guideMdl, 0.0f, -7.0f, 0.0f);

    koopaMdl = MBModelCreate(0x140000, miniKoopaMotFile, FALSE);
    HuDataDirClose(0x140000);
    MBMotionSet(koopaMdl, 1, 0x40000001);
    MBMasuPosGet(masuId, &pos);
    pos.x -= 200.0f;
    MBModelPosSetV(koopaMdl, &pos);
    MBModelRotSet(koopaMdl, 0.0f, 6.0f, 0.0f);

    rouletteObj = Last5RouletteObj = Last5RouletteCreate(masuId);
    MBMasuPosGet(masuId, &pos);
    pos.y += 200.0f;
    MBCameraFocusMasuSet(masuId);
    MBCameraOffsetSet(0.0f, 150.0f, 0.0f);
    MBCameraRotSet(-15.0f, 0.0f, 0.0f);
    MBCameraZoomSet(MBCameraViewZoomGet(0) - 100.0f);
    MBCameraSkipSet(FALSE);
    MBMusPlay(0, 26, 127, 0);
    HuDataDirClose(0x60000);
    MBWipeFadeInMain(60);

    MBMasuPosGet(masuId, &pos);
    pos.x += 200.0f;
    MBMotionShiftSet(guideMdl, 3, 0.0f, 12.0f, 0x40000001);
    MBAudFXPlay(0x34d);
    winId = MBWinCreate(1, LAST5_MESS(0), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    Last5KoopaRotate(guideMdl, -80.0f, 2);
    MBMotionShiftSet(guideMdl, 7, 0.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x351);
    winId = MBWinCreate(1, LAST5_MESS(1), 7);
    MBWinPlayerDisable(winId, -1);
    Last5KoopaRotate(koopaMdl, 80.0f, 2);
    MBMotionShiftSet(koopaMdl, 1, 0.0f, 12.0f, 0x40000001);
    MBWinWait(winId);
    MBMotionShiftSet(guideMdl, 1, 0.0f, 12.0f, 0x40000001);
    MBMotionShiftSet(koopaMdl, 3, 0.0f, 12.0f, 0);
    MBAudFXPlay(0x35d);
    winId = MBWinCreate(1, LAST5_MESS(2), 21);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);

    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusCapsuleDispSet(i, FALSE);
    }
    playerNo = 0;
    grpNo = 0;
    Last5PlayerOrderGet(playerOrder);
    grpNo = playerOrder[MBPlayerTurnNum - 1];
    playerNo = MBPlayerGrpPlayerGet(grpNo);
    if (GwPlayer[playerNo].comF && Last5TeamFGet()) {
        i = MBPlayerGrpPlayerGetOther(grpNo);
        if (!GwPlayer[i].comF) {
            playerNo = i;
        }
    }
    MBMotionShiftSet(koopaMdl, 1, 0.0f, 12.0f, 0x40000001);
    for (i = MBPlayerTurnNum - 1; i >= 0; i--) {
        if (i == 0) {
            msgIdx = 4;
            if (MBPlayerGrpRankGet(playerOrder[i + 1]) == 0) {
                msgIdx++;
            }
            MBMotionShiftSet(koopaMdl, 3, 0.0f, 12.0f, 0);
        } else {
            msgIdx = MBPlayerGrpRankGet(playerOrder[i]);
            if (grpNo == playerOrder[i] && msgIdx > 0) {
                msgIdx = 3;
            }
        }
        MBAudFXPlay(0x35d);
        winId = MBWinCreate(1, rankMesTbl[msgIdx], 21);
        if (Last5TeamFGet()) {
            msgIdx = MBPlayerTagNameMesGet(playerOrder[i]);
        } else {
            msgIdx = MBPlayerNameMesGet(playerOrder[i]);
        }
        MBWinInsertMesSet(winId, msgIdx, 0);
        MBWinPlayerDisable(winId, -1);
        for (j = 0; j < MBPlayerTurnNum - i; j++) {
            MBStatusMoveSet(playerOrder[i + j], (HuVecF *)&statusPos[j], (HuVecF *)&statusPos[j + 1], TRUE, 15);
        }
        while (!MBStatusOffCheckAll()) {
            HuPrcVSleep();
        }
        MBWinWait(winId);
    }
    Last5KoopaRotate(guideMdl, -7.0f, 2);
    MBMotionShiftSet(guideMdl, 6, 0.0f, 12.0f, 0x40000001);
    MBMotionShiftSet(koopaMdl, 1, 0.0f, 12.0f, 0x40000001);
    MBAudFXPlay(0x354);
    winId = MBWinCreate(1, LAST5_MESS(9), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMotionShiftSet(guideMdl, 5, 110.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x34f);
    winId = MBWinCreate(1, LAST5_MESS(10), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    Last5KoopaRotate(guideMdl, -80.0f, 2);
    MBMotionShiftSet(guideMdl, 4, 0.0f, 12.0f, 0);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusPosGet(playerOrder[i], &pos);
        Last5VecCopy(&pos, &target);
        target.x = -112.0f;
        MBStatusMoveSet(playerOrder[i], &pos, &target, TRUE, 15);
        HuPrcSleep(4);
    }
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusCapsuleDispSet(i, TRUE);
    }

    otherPlayerNo = -1;
    if (Last5TeamFGet()) {
        otherPlayerNo = MBPlayerGrpPlayerGetOther(grpNo);
    }
    MBPlayerCommonMotionCreate(playerNo, 11);
    MBPlayerCommonMotionCreate(playerNo, 7);
    MBPlayerCommonMotionCreate(playerNo, 4);
    if (otherPlayerNo >= 0) {
        MBPlayerCommonMotionCreate(otherPlayerNo, 11);
        MBPlayerCommonMotionCreate(otherPlayerNo, 4);
    }
    MBMasuPosGet(masuId, &pos);
    pos.x -= 200.0f;
    if (otherPlayerNo >= 0) {
        pos.x += 75.0f;
        MBPlayerPosFixSnapSet(otherPlayerNo, FALSE);
        MBPlayerRotSet(otherPlayerNo, 0.0f, 6.0f, 0.0f);
        MBPlayerMotionSet(otherPlayerNo, 11, 0x40000001);
    }
    Last5VecCopy(&pos, &target);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    MBPlayerRotSet(playerNo, 0.0f, 6.0f, 0.0f);
    MBPlayerMotionSet(playerNo, 11, 0x40000001);
    HuPrcVSleep();
    MBPlayerDispSet(playerNo, TRUE);
    MBAudFXPlay(0x350);
    j = 30;
    for (i = 0; i <= j; i++) {
        float arc;

        arc = 100.0f * (6.0f * MBSinDeg(80.0f * ((float)(j - i) / (float)j)));
        target.y = pos.y + arc;
        MBPlayerPosSetV(playerNo, &target);
        if (otherPlayerNo >= 0) {
            MBPlayerDispSet(otherPlayerNo, TRUE);
            MBPlayerPosSet(otherPlayerNo, target.x - 150.0f, target.y, target.z);
        }
        if (i == 20) {
            MBMotionSet(koopaMdl, 4, 0);
        }
        HuPrcVSleep();
    }
    MBMotionSpeedSet(koopaMdl, 0.0f);
    omVibrate(playerNo, 20, 7, 3);
    if (otherPlayerNo >= 0) {
        omVibrate(otherPlayerNo, 20, 7, 3);
    }
    MBMotionShiftSet(guideMdl, 1, 0.0f, 12.0f, 0x40000001);
    HuPrcSleep(60);
    otherPlayerNo >= 0;
    MBMotionShiftSet(guideMdl, 7, 0.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x351);
    winId = MBWinCreate(1, LAST5_MESS(11), 7);
    MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
    MBWinPlayerDisable(winId, -1);
    Last5PlayerOtherRotate(playerNo, 80.0f);
    MBWinWait(winId);
    Last5KoopaRotate(guideMdl, -7.0f, 2);
    MBMotionShiftSet(guideMdl, 5, 110.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x34f);
    winId = MBWinCreate(1, LAST5_MESS(12), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMotionShiftSet(guideMdl, 1, 0.0f, 12.0f, 0x40000001);
    Last5PlayerRotate(playerNo, 6.0f);
    Last5SaiMain(playerNo);
    result = ((LAST5ROULETTEWORK *)&rouletteObj->work[0])->result;
    MBMotionShiftSet(guideMdl, 5, 110.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x34f);
    winId = MBWinCreate(1, LAST5_MESS(13), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    switch (result) {
    case 0:
        Last5MasuBasicMultEvent(playerNo, guideMdl);
        GwSystem.last5Effect = 1;
        break;
    case 1:
        Last5MiniKoopaCapsuleEvent(playerNo, guideMdl);
        GwSystem.last5Effect = 2;
        break;
    case 2:
        Last5Bonus40CoinEvent(playerNo, guideMdl);
        GwSystem.last5Effect = 3;
        break;
    case 3:
        Last5Star10CoinEvent(playerNo, guideMdl);
        GwSystem.last5Effect = 4;
        break;
    case 4:
        Last5RedKoopaEvent(playerNo, guideMdl);
        GwSystem.last5Effect = 5;
        break;
    case 5:
        Last5WanWan5CoinEvent(playerNo, guideMdl);
        GwSystem.last5Effect = 6;
        break;
    }
    Last5KoopaRotate(guideMdl, -80.0f, 2);
    MBMotionShiftSet(guideMdl, 7, 0.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x351);
    winId = MBWinCreate(1, LAST5_MESS(14), 7);
    MBWinPlayerDisable(winId, -1);
    Last5PlayerOtherRotate(playerNo, 80.0f);
    MBWinWait(winId);
    MBMotionShiftSet(guideMdl, 3, 0.0f, 12.0f, 0x40000001);
    MBAudFXPlay(0x352);
    winId = MBWinCreate(1, LAST5_MESS(15), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);

    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    MBPlayerPosReset(playerNo);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    MBPlayerCommonMotionKill(playerNo, 11);
    MBPlayerCommonMotionKill(playerNo, 7);
    MBPlayerCommonMotionKill(playerNo, 4);
    if (otherPlayerNo >= 0) {
        MBPlayerCommonMotionKill(otherPlayerNo, 11);
        MBPlayerCommonMotionKill(otherPlayerNo, 4);
    }
    Last5RouletteKill(rouletteObj);
    Last5RouletteObj = NULL;
    if (guideMdl >= 0) {
        MBModelKill(guideMdl);
        guideMdl = -1;
    }
    if (koopaMdl >= 0) {
        MBModelKill(koopaMdl);
        koopaMdl = -1;
    }
    HuPrcVSleep();
}

static void Last5KoopaRotate(int modelId, float angle, int motNo)
{
    HuVecF rot;
    float wrapped;
    float diff;
    float rotY;
    u32 i;

    MBModelRotGet(modelId, &rot);
    wrapped = MBAngleWrap2(angle, rot.y);
    wrapped = __fabsf(wrapped);
    diff = wrapped;
    if (diff >= 1.0f) {
        MBMotionShiftSet(modelId, motNo, 0.0f, 6.0f, 0x40000001);
        for (i = 1; i <= 21; i++) {
            rotY = (float)(s32)i / 21.0f;
            rotY = rot.y + rotY * MBAngleWrap2(angle, rot.y);
            MBModelRotSet(modelId, rot.x, rotY, rot.z);
            HuPrcVSleep();
        }
    }
}

static void Last5PlayerRotate(int playerNo, float angle)
{
    int other;
    float wrapped;
    float diff;
    float ratio;
    float rotY;
    u32 i;

    other = MBPlayerOtherGet(playerNo);
    rotY = MBPlayerRotYGet(playerNo);
    wrapped = MBAngleWrap2(angle, rotY);
    wrapped = __fabsf(wrapped);
    diff = wrapped;
    if (diff >= 1.0f) {
        MBPlayerMotionShiftSet(playerNo, 2, 0.0f, 6.0f, 0x40000001);
        if (other >= 0) {
            MBPlayerMotionShiftSet(other, 2, 0.0f, 6.0f, 0x40000001);
        }
        for (i = 1; i <= 21; i++) {
            ratio = (float)(s32)i / 21.0f;
            MBPlayerRotYSet(playerNo, ratio = rotY + ratio * MBAngleWrap2(angle, rotY));
            if (other >= 0) {
                MBPlayerRotYSet(other, ratio);
            }
            HuPrcVSleep();
        }
        MBPlayerMotIdleSet(playerNo);
        if (other >= 0) {
            MBPlayerMotIdleSet(other);
        }
    }
}

static void Last5PlayerOtherRotate(int playerNo, float angle)
{
    int other;
    float rotY;
    float ratio;
    u32 i;

    other = MBPlayerOtherGet(playerNo);
    rotY = MBPlayerRotYGet(playerNo);
    MBPlayerMotionShiftSet(playerNo, 4, 0.0f, 6.0f, 0);
    if (other >= 0) {
        MBPlayerMotionShiftSet(other, 4, 0.0f, 6.0f, 0);
    }
    for (i = 1; i <= 18; i++) {
        ratio = (float)(s32)i / 18.0f;
        ratio = rotY + ratio * MBAngleWrap2(angle, rotY);
        MBPlayerRotYSet(playerNo, ratio);
        if (other >= 0) {
            MBPlayerRotYSet(other, ratio);
        }
        HuPrcVSleep();
    }
    MBPlayerMotionEndWait(playerNo);
    MBPlayerMotIdleSet(playerNo);
    if (other >= 0) {
        MBPlayerMotIdleSet(other);
    }
}

static inline void Last5RouletteResultSet(OMOBJ *obj)
{
    LAST5ROULETTEWORK *work = (LAST5ROULETTEWORK *)&obj->work[0];
    LAST5ROULETTEDATA *data = obj->data;
    s8 *table = data->table;
    int i;
    int index;

    if (work->remainingChanceCount <= 0) {
        work->remainingChanceCount = work->chanceCount;
    }
    for (i = 0; i < 20; i++) {
        index = MBRandMod(work->remainingChanceCount);
        if (work->result != table[index]) {
            break;
        }
    }
    work->remainingChanceCount--;
    i = table[index];
    table[index] = table[work->remainingChanceCount];
    table[work->remainingChanceCount] = i;
    work->result = i;
}

static int unusedTbl1[8] = { 0 };

static OMOBJ *Last5RouletteCreate(int masuId)
{
    static int rouletteAnimFile[6] = {
        0x60005, 0x60006, 0x60007, 0x60008, 0x60009, 0x6000A,
    };
    static int rouletteFile[1] = { 0x60004 };

    LAST5ROULETTEWORK *work;
    s8 *table;
    int k;
    LAST5ROULETTEDATA *data;
    OMOBJ *obj;
    HuVecF pos;
    int boardIdx;
    int i;
    int j;

    obj = omAddObjEx(MBObjMan, 256, 1, 0, -1, Last5RouletteUpdate);
    omSetStatBit(obj, 0x100);
    work = (LAST5ROULETTEWORK *)&obj->work[0];
    memset(work, 0, 0xE);
    obj->data = data = MBMalloc(sizeof(LAST5ROULETTEDATA));
    data->animId = -1;
    for (i = 0; i < 1; i++) {
        int mdl;

        obj->mdlId[i] = mdl = MBModelCreate(rouletteFile[i], NULL, FALSE);
        MBModelLayerSet(mdl, 3);
        MBModelAttrSet(mdl, 0x40000001);
    }
    MBMasuPosGet(masuId, &pos);
    pos.z -= 250.0f;
    MBModelPosSetV(obj->mdlId[0], &pos);
    MBModelScaleSet(obj->mdlId[0], 2.0f, 2.0f, 2.0f);
    boardIdx = Last5BoardNoGet();
    work->result = 0;
    for (i = 0, j = 0; i < 6; i++) {
        if (RouletteFlagTbl[boardIdx][i]) {
            data->anim[i] = HuSprAnimRead(Last5DataRead(rouletteAnimFile[i]));
            HuSprAnimLock(data->anim[i]);
        }
        j += RouletteFlagTbl[boardIdx][i];
    }
    work->chanceCount = work->remainingChanceCount = j;
    table = data->table;
    for (i = 0, k = 0; i < 6; i++) {
        if (RouletteFlagTbl[boardIdx][i]) {
            for (j = 0; j < RouletteFlagTbl[boardIdx][i]; j++) {
                table[k++] = i;
            }
        }
    }
    for (i = 0; i < 20; i++) {
        Last5RouletteResultSet(obj);
    }
    return obj;
}

static void Last5RouletteKill(OMOBJ *obj)
{
    LAST5ROULETTEWORK *work = (LAST5ROULETTEWORK *)&obj->work[0];

    work->killF = TRUE;
}

static void Last5RouletteUpdate(OMOBJ *obj)
{
    LAST5ROULETTEWORK *work = (LAST5ROULETTEWORK *)&obj->work[0];
    LAST5ROULETTEDATA *data;
    void *mem;
    int i;

    if (MBKillCheck() || work->killF) {
        if (obj->data) {
            data = obj->data;
            if (data->animId >= 0) {
                Hu3DAnimKill(data->animId);
            }
        }
        for (i = 0; i < 1; i++) {
            if (obj->mdlId[i] >= 0) {
                MBModelKill(obj->mdlId[i]);
                obj->mdlId[i] = -1;
            }
        }
        if (obj->data) {
            data = obj->data;
            for (i = 0; i < 6; i++) {
                if (data->anim[i] != NULL) {
                    HuSprAnimKill(data->anim[i]);
                    data->anim[i] = NULL;
                }
            }
            mem = obj->data;
            HuMemDirectFree(mem);
            obj->data = NULL;
        }
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (work->rouletteF && !work->diceHitF) {
        work->frameCount++;
        if ((work->frameCount & 3) == 0) {
            Last5RouletteResultSet(obj);
            MBMotionTimeSet(obj->mdlId[0], 0.0f);
            MBMotionSpeedSet(obj->mdlId[0], 0.0f);
            data = obj->data;
            if (data->animId < 0) {
                data->animId = Hu3DAnimCreate(data->anim[work->result], MBModelIDGet(obj->mdlId[0]), "s3_evl501");
            } else {
                Hu3DAnimAnimSet(data->animId, data->anim[work->result]);
            }
        }
    }
}

static void Last5PlayerOrderGet(int *playerOrder)
{
    LAST5SORT sort[4];
    LAST5SORT tmp;
    int i;
    int j;
    int n;
    int num;

    num = 1;
    if (Last5TeamFGet()) {
        num++;
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        sort[i].id = i;
        sort[i].score = MBPlayerGrpRankGet(i) * 10 + 10;
        for (j = 0; j < num; j++) {
            if (GwPlayer[MBPlayerGrpFindPlayer(i, j)].comF) {
                sort[i].score--;
            }
        }
    }
    for (n = 0; n < 20; n++) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            for (j = 0; j < MBPlayerTurnNum; j++) {
                if (MBRandMod(1000) < 500 && i != j) {
                    tmp = sort[i];
                    sort[i] = sort[j];
                    sort[j] = tmp;
                }
            }
        }
    }
    fn_80156604(sort, MBPlayerTurnNum);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        playerOrder[i] = sort[i].id;
    }
}

static void Last5SaiMain(int playerNo)
{
    OMOBJ *obj = Last5RouletteObj;

    ((LAST5ROULETTEWORK *)&obj->work[0])->rouletteF = TRUE;
    ((LAST5ROULETTEWORK *)&obj->work[0])->diceF = TRUE;
    MBSaiMultiExec(playerNo, 6, 0, 0, 1, 0, 0, 0);
    MBSaiMotHookSet(playerNo, Last5SaiHook);
    while (!MBSaiKillCheck(playerNo)) {
        HuPrcVSleep();
    }
}

static void Last5SaiHook(int playerNo)
{
    int i;

    MBPlayerMotionSet(playerNo, 7, 0);
    i = 0;
    do {
        if (i++ == 27) {
            ((LAST5ROULETTEWORK *)&Last5RouletteObj->work[0])->diceHitF = TRUE;
            MBSaiObjHit(playerNo);
            MBAudFXPlay(0x42C);
        }
        HuPrcVSleep();
    } while (!MBPlayerMotionEndCheck(playerNo));
    MBPlayerMotIdleSet(playerNo);
}

static void Last5MasuBasicMultEvent(int playerNo, int koopaMdl)
{
    int grp = Last5GrpGet(playerNo);
    int winId;

    MBMotionShiftSet(koopaMdl, 4, 0.0f, 12.0f, 0);
    HuPrcSleep(30);
    MBAudFXPlay(0x350);
    winId = MBWinCreate(1, LAST5_MESS(16), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
}

static void Last5MiniKoopaCapsuleEvent(int playerNo, int koopaMdl)
{
    int grp = Last5GrpGet(playerNo);
    HuVecF pos;
    int capsule[10];
    float angle[10];
    int winId;
    int mdl;
    int i;
    int j;
    float scale;
    float y;
    float a;
    u32 f;

    MBMotionShiftSet(koopaMdl, 4, 0.0f, 12.0f, 0);
    HuPrcSleep(30);
    MBAudFXPlay(0x350);
    winId = MBWinCreate(1, LAST5_MESS(17), 7);
    MBWinPlayerDisable(winId, -1);
    MBModelPosGet(koopaMdl, &pos);
    for (i = 0; i < 10; i++) {
        mdl = MBCapsuleMdlCreate(40, 0);
        capsule[i] = mdl;
        a = (float)MBRandMod(360);
        y = 100.0f + (pos.y + 100.0f * (0.3f * MBSinDeg(a)));
        MBModelPosSet(mdl, pos.x + 100.0f * (0.3f * MBCosDeg(a)), y, 100.0f + pos.z);
        angle[i] = (float)(MBRandMod(80) + 50);
        MBModelScaleSet(mdl, 0.0f, 0.0f, 0.0f);
        MBModelDispSet(mdl, FALSE);
    }
    for (f = 1; f <= 45; f++) {
        scale = 0.022222223f * (float)(s32)f;
        for (i = 0; i < 10; i++) {
            mdl = capsule[i];
            MBModelDispSet(mdl, TRUE);
            MBModelPosGet(mdl, &pos);
            pos.x += 100.0f * (0.18f * MBCosDeg(angle[i]));
            pos.y += 100.0f * (0.18f * MBSinDeg(angle[i]));
            MBModelPosSetV(mdl, &pos);
            a = 0.75f * scale;
            MBModelScaleSet(capsule[i], a, a, a);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 10; i++) {
        if (capsule[i] != -1) {
            MBCapsuleMdlKill(capsule[i]);
        }
        capsule[i] = -1;
    }
    MBWinWait(winId);
    for (i = 0; i < 10; i++) {
        j = MBCapsulePlace(-1, -1);
        MBCapsuleMasuSet(j, 40, -1);
    }
    MBMotionShiftSet(koopaMdl, 5, 110.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x34e);
    winId = MBWinCreate(1, LAST5_MESS(18), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
}

static void Last5Bonus40CoinEvent(int playerNo, int koopaMdl)
{
    static const HuVec2f motPair = { 4.0f, 0.0f };
    int grp = Last5GrpGet(playerNo);
    int other;
    int winId;
    int coinGrp;
    HuVecF rot;
    float wrapped;
    float diff;
    float rotY;
    u32 i;

    other = MBPlayerOtherGet(playerNo);
    MBPlayerCommonMotionCreate(playerNo, 9);
    if (other >= 0) {
        MBPlayerCommonMotionCreate(other, 9);
    }
    MBMotionShiftSet(koopaMdl, 1, 0.0f, 12.0f, 0x40000001);
    MBAudFXPlay(0x34e);
    winId = MBWinCreate(1, LAST5_MESS(19), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBModelRotGet(koopaMdl, &rot);
    wrapped = MBAngleWrap2(-80.0f, rot.y);
    wrapped = __fabsf(wrapped);
    diff = wrapped;
    if (diff >= 1.0f) {
        MBMotionShiftSet(koopaMdl, 2, 0.0f, 6.0f, 0x40000001);
        for (i = 1; i <= 21; i++) {
            rotY = (float)(s32)i / 21.0f;
            rotY = rot.y + rotY * MBAngleWrap2(-80.0f, rot.y);
            MBModelRotSet(koopaMdl, rot.x, rotY, rot.z);
            HuPrcVSleep();
        }
    }
    MBMotionShiftSet(koopaMdl, 4, 0.0f, 12.0f, 0);
    HuPrcSleep(30);
    MBAudFXPlay(0x350);
    while (!MBMotionEndCheck(koopaMdl)) {
        HuPrcVSleep();
    }
    coinGrp = Last5GrpGet(playerNo);
    MBCoinAddExec(0, coinGrp, 40, 40, 1, 0, 1, 0, 1, 1);
    MBPlayerWinLoseVoicePlay(playerNo, 9, 0x201);
    MBPlayerMotionShiftSet(playerNo, 9, 0.0f, motPair.x, 0);
    if (other >= 0) {
        MBPlayerWinLoseVoicePlay(other, 9, 0x201);
        MBPlayerMotionShiftSet(other, 9, 0.0f, motPair.x, 0);
    }
    while (!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }
    if (other >= 0) {
        while (!MBPlayerMotionEndCheck(other)) {
            HuPrcVSleep();
        }
        MBPlayerMotIdleSet(other);
    }
    MBPlayerMotIdleSet(playerNo);
    while (MBCoinDispKillAllCheck()) {
        HuPrcVSleep();
    }
    MBMotionShiftSet(koopaMdl, 5, 110.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x351);
    winId = MBWinCreate(1, LAST5_MESS(20), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
}

static void Last5Star10CoinEvent(int playerNo, int koopaMdl)
{
    int grp = Last5GrpGet(playerNo);
    int winId;

    MBMotionShiftSet(koopaMdl, 4, 0.0f, 12.0f, 0);
    HuPrcSleep(30);
    MBAudFXPlay(0x350);
    winId = MBWinCreate(1, LAST5_MESS(21), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMotionShiftSet(koopaMdl, 5, 110.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x352);
    winId = MBWinCreate(1, LAST5_MESS(22), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
}

static void Last5RedKoopaEvent(int playerNo, int koopaMdl)
{
    int grp = Last5GrpGet(playerNo);
    int winId;

    MBMotionShiftSet(koopaMdl, 4, 0.0f, 12.0f, 0);
    HuPrcSleep(30);
    MBAudFXPlay(0x350);
    winId = MBWinCreate(1, LAST5_MESS(23), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    GwSystem.last5Effect = 5;
    MBRedKoopaTypeChange();
    MBMotionShiftSet(koopaMdl, 5, 110.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x352);
    winId = MBWinCreate(1, LAST5_MESS(24), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
}

void MBRedKoopaTypeChange(void)
{
    int effect = GwSystem.last5Effect;

    if (effect == 5) {
        MBMasuTypeChange(2, 4);
    }
}

static void Last5WanWan5CoinEvent(int playerNo, int koopaMdl)
{
    int grp = Last5GrpGet(playerNo);
    int winId;

    MBMotionShiftSet(koopaMdl, 4, 0.0f, 12.0f, 0);
    HuPrcSleep(30);
    MBAudFXPlay(0x350);
    winId = MBWinCreate(1, LAST5_MESS(25), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMotionShiftSet(koopaMdl, 5, 110.0f, 12.0f, 0);
    HuPrcSleep(18);
    MBAudFXPlay(0x352);
    winId = MBWinCreate(1, LAST5_MESS(26), 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
}
