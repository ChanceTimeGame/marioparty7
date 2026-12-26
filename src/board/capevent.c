/* Board capsule events: mini Koopa, Donkey, Koopa, Duel, Mic and SnapShot capsules. */
#include "dolphin.h"

#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#define ESPRITE_IMPL
#include "game/esprite.h"
#include "game/object.h"
#include "game/board/main.h"
#include "game/process.h"
#include "game/gamemes.h"
#include "game/sprite.h"
#include "dolphin/math.h"
#include "string.h"

extern s32 MBPlayerGrpFindPlayer(s32 grpNo, s32 idx);
extern s32 MBPlayerStarGet(s32 playerNo);
extern s32 MBPlayerCoinGet(s32 playerNo);
extern void MBPlayerWinLoseVoicePlay(s32 playerNo, s32 motNo, s32 voiceNo);
extern void MBCapsulePlayerMotionSet(s32 playerNo, s32 a, s32 motNo, s32 b, s32 c, u32 attr, s32 d, s32 e);

extern void MBPlayerPosGet(s32 playerNo, Vec *pos);
extern void MBPlayerCoinAdd(s32 playerNo, s32 num);
extern void MBPlayerStarAdd(s32 playerNo, s32 num);
extern s32 MBCapsuleCoinManAdd(OMOBJ *obj, Vec *src, Vec *dst, s32 playerNo, BOOL soundF);
extern s32 MBCapsuleStarManAdd(OMOBJ *obj, Vec *src, Vec *dst, s32 playerNo, BOOL soundF);
extern OMOBJ *MBCapsuleCoinManCreate(void);
extern OMOBJ *MBCapsuleStarManCreate(void);
extern s32 MBCapsuleCoinManNumGet(OMOBJ *obj);
extern s32 MBCapsuleStarManNumGet(OMOBJ *obj);
extern s32 MBAudFXPlay(s32 seId);

typedef struct CapWork_s {
    /* 0x0000 */ s32 playerNo;
    /* 0x0004 */ u8 unk4[0x1C];
    /* 0x0020 */ u8 objWork[0x1E88];
    /* 0x1EA8 */ struct {
        u8 unk0 : 2;
        u8 duelReturnF : 1;
        u8 mgReturnF : 1;
        u8 koopaReturnF : 1;
        u8 unk5 : 3;
        u8 micReturnF : 1;
        u8 duelNoStatusF : 1;
        u8 unk9 : 6;
    } flags;
    /* 0x1EAC */ s32 eventModel[3];
    /* 0x1EB8 */ u8 unk1EB8[0x34];
    /* 0x1EEC */ Vec *posTbl;
    /* 0x1EF0 */ u8 unk1EF0[0x20];
    /* 0x1F10 */ OMOBJ *explodeEff;
    /* 0x1F14 */ u8 unk1F14[0x14];
    /* 0x1F28 */ s32 coinEff;
    /* 0x1F2C */ OMOBJ *coinManObj;
    /* 0x1F30 */ OMOBJ *starManObj;
} CAPWORK;

extern void MBMasuPosGet(s16 masuId, Vec *pos);

extern OMOBJMAN *MBObjMan;
#include "game/hsfex.h"
void MBCapsulePlayerIdleSet(void);
BOOL MBPlayerRotateCheck(int playerNo);
extern u32 MBRandMod(u32 range);
extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);
extern void MBCameraRotGet(HuVecF *rot);
extern void MBCapsuleEffColorSet(GXColor *color, s32 colorNo);
extern s32 MBCapsuleGlowEffAdd(OMOBJ *obj, Vec pos, Vec vel, u32 time, float size, float angleStep, float gravityStep,
    GXColor color);
#define MBRandFloat() ((float)MBRandMod(0x10000000) * (1.0f / 268435456.0f))
extern BOOL MBKillCheck(void);
extern void MBPlayerMotionSet(s32 playerNo, s32 motNo, u32 attr);
extern void MBPlayerMotionShiftSet(s32 playerNo, s32 motNo, float start, float end, u32 attr);
extern void MBPlayerPosSet(s32 playerNo, float x, float y, float z);
extern void MBPlayerPosSetV(s32 playerNo, Vec *pos);
extern void MBPlayerRotSet(s32 playerNo, float x, float y, float z);
extern void MBPlayerDispSet(s32 playerNo, BOOL dispF);
extern void MBPlayerPosFixSnapSet(s32 playerNo, BOOL snapF);
extern void MBCapsuleVecChase(float t, Vec *src, Vec *dst, Vec *out);
extern void MBModelScaleSet(s16 modelId, float x, float y, float z);
extern void MBModelKill(s16 modelId);
extern void omVibrate(s16 playerNo, s16 maxTime, s16 offTime, s16 onTime);

typedef void (*DUELHOOK)(int winnerNo);

typedef struct EventWork_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 playerNum;
    /* 0x0C */ s32 playerNo[8];
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 mode;
    /* 0x34 */ s32 unk34[2];
} EVENTWORK;

typedef struct SnapShotWork_s {
    /* 0x00 */ void *buf;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ float tpLvl;
    /* 0x0C */ float cropSize;
    /* 0x10 */ float time;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 captureF;
} SNAPSHOTWORK;

static EVENTWORK EventWork;
static char MicHelpInsertMes1[16];
static char MicHelpInsertMes2[16];
static OMOBJ *EventPanelObj[4];
static s32 EventPanelValue[4];
static char CharSelectInsertMes1[16];
static char CharSelectInsertMes2[16];
static char CharSelectDuelInsertMes1[16];
static char CharSelectDuelInsertMes2[16];
static char CharSelectMultiInsertMes1[16];
static char CharSelectMultiInsertMes2[16];
static ANIMDATA *RouletteFaceAnim;
static s32 RouletteModelAnim;
static s32 RouletteModel;
static s32 DuelRouletteSaiHitF;
static s32 EventPanelStatus;
static void *EventPanelCharAnim;
static OMOBJ *EventPanelGlowObj;
static DUELHOOK DuelReturnHook;

typedef struct DonkeyType_s {
    /* 0x00 */ s32 sprId[2];
    /* 0x08 */ s32 state;
    /* 0x0C */ s32 time;
    /* 0x10 */ s32 waitTime1;
    /* 0x14 */ s32 waitTime2;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ float rotAmp;
    /* 0x20 */ Vec srcPos;
    /* 0x2C */ Vec dstPos;
    /* 0x38 */ Vec curPos;
    /* 0x44 */
} DONKEYTYPE;

extern s32 MBBoardDataNumGet(u32 dataNum);

typedef struct KoopaType_s {
    /* 0x00 */ s32 sprId[2];
    /* 0x08 */ s32 state;
    /* 0x0C */ s32 time;
    /* 0x10 */ s32 waitTime;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ Vec srcPos;
    /* 0x24 */ Vec dstPos;
    /* 0x30 */ Vec curPos;
    /* 0x3C */
} KOOPATYPE;

typedef struct DuelChoice_s {
    /* 0x0 */ s32 playerNo;
    /* 0x4 */ s32 level;
    /* 0x8 */ s32 weight;
} DUELCHOICE;

extern s16 MBPlayerOtherGet(s32 playerNo);
extern s16 MBMasuMoveFlagFindPath(s32 masuId, u32 flag);
extern void MBPlayerCommonMotionCreate(s32 playerNo, s32 motNo);
extern void MBCapsuleReadyWait(CAPWORK *work);
extern OMOBJ *MBCapsuleExplodeEffCreate(void);
extern s32 MBCapsuleCoinEffCreate(void);
extern s32 MBCapsuleModelCreate(void *objWork, u32 dataNum, u32 *motTbl, s32 a, s32 b, s32 c);
extern void MBCapsuleModelPosSet(void *objWork, s32 modelId, s32 masuId, Vec *offset);
extern void MBMotionSet(s16 modelId, s32 motNo, u32 attr);
extern void MBModelDispSet(s16 modelId, BOOL dispF);
extern void MBModelLayerSet(s16 modelId, s32 layer);
extern s32 MBMgCallListHeightGet(s32 mgNo, s32 soloF);
extern void MBMgCoinResultSet(s32 playerNo, s32 coin);
extern void MBWipeFadeOut(void);
extern s32 MBWinCreate(s32 type, u32 mess, s32 speakerNo);
extern void MBTopWinWait(void);
extern void MBCapsulePlayerMotShiftSet(s32 modelId, s32 motNo, s32 a, s32 b);
extern void MBMgCallDonkey(s32 soloF);
extern void MBMusPlay(s32 chan, s32 id, s32 vol, s32 fadeSpeed);

typedef struct EventPanelTbl_s {
    /* 0x00 */ s32 num;
    /* 0x04 */ Vec pos[4];
} EVENTPANELTBL;

typedef struct EventPanel_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s32 posNo;
    /* 0x08 */ s32 selNo;
    /* 0x0C */ s32 playerNo[2];
    /* 0x14 */ s32 model;
    /* 0x18 */ s32 anim;
    /* 0x1C */ s32 animLink;
    /* 0x20 */ s32 state;
    /* 0x24 */ s32 time;
    /* 0x28 */ s32 forceF;
    /* 0x2C */ s32 comBtn[4];
    /* 0x3C */ s32 comDelay[4];
    /* 0x4C */ s32 comIdx;
    /* 0x50 */ s32 allComF;
    /* 0x54 */ Vec pos3d;
    /* 0x60 */ Vec rot;
    /* 0x6C */ Vec screenPos;
} EVENTPANEL;

extern u16 MBPadBtnDown(s32 playerNo);
extern s16 MBModelCreate(u32 dataNum, void *motTbl, BOOL cameraF);
extern void MBModelPosSetV(s16 modelId, Vec *pos);
extern void MBModelCameraSet(s16 modelId, s32 cameraBit);
extern s16 MBModelIDGet(s16 modelId);
extern void MBModelRotSet(s16 modelId, float x, float y, float z);

extern OMOBJ *MBCapsuleGlowEffCreate(void);
extern void MBCapsuleGlowEffKill(OMOBJ *obj);
extern int MBWinCreateHelp(u32 mess);
extern void MBWinKill(s16 winId);
extern void MBTopWinInsertMesSet(u32 insertMes, s32 insertMesNo);

extern void MBPlayerCommonMotionKill(s32 playerNo, s32 motNo);
extern void MBAudFXDelaySet(s32 delay);
extern void MBMgCallKoopa(s32 soloF);
extern s32 MBMgCallListHeightGet2(s32 mgNo);
extern void MBMgCallDuel(void);
extern void MBMgCallMic(void);
extern s32 MBMgMicNoGet(void);
extern void MBPauseMicEnableSet(BOOL enableF);
extern void *MBGuideCreateFlag(Vec *pos, void *motTbl, BOOL screenF, BOOL altMtxF, BOOL layerF);
extern s16 MBGuideModelGet(void *guide);
extern void MBGuideKill(void *guide);

typedef struct MiniKoopaPlayerSwapWork_s {
    /* 0x00 */ s32 playerNo;
    /* 0x04 */ s32 unk4[2];
    /* 0x0C */ s32 masuId;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 time;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 waitTime;
    /* 0x20 */ s32 state;
    /* 0x24 */ Vec pos;
    /* 0x30 */ Vec unk30;
    /* 0x3C */ Vec dstPos;
    /* 0x48 */ Vec masuPos;
    /* 0x54 */ Vec ctrlPos;
    /* 0x60 */ Vec offset;
} MKPLAYERSWAP;

typedef struct MiniKoopaRotElem_s {
    /* 0x00 */ s32 activeF;
    /* 0x04 */ s32 sprPos;
    /* 0x08 */ s32 sprId[6];
    /* 0x20 */ s32 trailNum;
    /* 0x24 */ s32 trailF[6];
    /* 0x3C */ s32 capsule;
    /* 0x40 */ s32 owner;
    /* 0x44 */ s32 sprPosF;
    /* 0x48 */ float angleOfs;
    /* 0x4C */ Vec center;
    /* 0x58 */ Vec curPos;
    /* 0x64 */ Vec startPos;
    /* 0x70 */ Vec tmpPos;
    /* 0x7C */ Vec prevPos;
    /* 0x88 */ Vec trail[6];
} MKROTELEM;

extern void MBCapsuleModelMotionSet(s32 modelId, s32 a, s32 motNo, s32 b, s32 c, u32 attr, s32 d, s32 e);
extern void MBCapsulePlayerIdleWait(s32 modelId, s32 motNo, s32 a, u32 attr, s32 b);
extern OMOBJ *MBKinokoObjCreate(CAPWORK *work, s32 num);
extern void MBKinokoObjShrinkSet(OMOBJ *obj);
extern int MBPlayerStatusEffSet(s32 playerNo, s32 effNo);
extern void MBPlayerStatusEffCountSet(s32 playerNo, s32 count);
extern s32 MBMotionShiftIDGet(s16 modelId);
extern s32 MBMotionGet(s16 modelId);

extern void MBStatusDispSetAll(BOOL dispF);
extern void MBStatusDispForceSetAll(BOOL dispF);
extern void MBMotionShiftSet(s16 modelId, s32 motNo, float start, float end, u32 attr);
extern void MBWipeSpecialFadeInCreate(s32 type, s32 time);
extern void MBWipeSpecialFadeOutCreate(s32 type, s32 time);
extern void MBCameraViewWarp(s32 playerNo, s32 mode);
extern void MBCameraMotionWait(void);
extern void MBCameraMasuViewSet(s16 masuId, Vec *rot, Vec *ofs, float zoom, float height, s32 time);
extern void MBCameraPlayerViewNextSet(s32 playerNo, s32 mode);
extern void MBPlayerPosFixCorner(s32 masuId, s16 *playerNo, Vec *out);
extern void MBMusFadeOutSpeed(s32 chan, s32 speed);
extern void MBMusFadeOut(s32 chan);
extern BOOL MBMusCheck(s32 chan);

extern void MBPlayerMotionVoiceOnSet(s32 playerNo, s32 motNo, BOOL onF);

extern void MBMotionSpeedSet(s16 modelId, float speed);
extern void MBModelPosGet(s16 modelId, Vec *pos);
extern void MBPlayerPosFixAll(BOOL snapF);
extern void MBPlayerRotateStart(s32 playerNo, s32 y, s32 time);
extern BOOL MBStatusOffCheckAll(void);

extern void MBTopWinPlayerDisable(s32 playerNo);
extern BOOL MBPlayerMoveFlagTeamCheck(s32 playerNo);
extern void MBCapsuleDuelStatusDispSet(s32 playerNo, s32 otherNo, BOOL dispF);
extern void MBCapsulePlayerPosSet(void *objWork, s32 playerNo, s32 masuId, Vec *offset);
extern void MBCameraPlayerViewNextSnapSet(s32 playerNo, s32 mode);

extern void MBMotionTimeSet(s16 modelId, float time);
extern void MBPlayerMotionSpeedSet(s32 playerNo, float speed);

/* ---- Mic capsule: player enter, coin number picker, main event ---- */
/* Same layout as MBVIEW in game/board/camera.h (not included: its prototypes use int). */
typedef struct mbView_s {
    /* 0x0 */ s16 rotX;
    /* 0x2 */ s16 zoom;
    /* 0x4 */ s16 fov;
} MBVIEW;

extern void MBCameraViewGet(s32 viewNo, MBVIEW *view);
extern s32 MBPlayerMotionCreate(s32 playerNo, u32 dataNum);
extern s32 MBPlayerMotionBackupGet(s32 playerNo);
extern float MBPlayerMotionTimeGet(s32 playerNo);
extern float MBPlayerMotionMaxTimeGet(s32 playerNo);
extern void MBPlayerMotionTimeSet(s32 playerNo, float time);
extern int MBPlayerMotionKill(s32 playerNo, s32 motId);
extern float MBMotionMaxTimeGet(s16 modelId);
extern u16 MBPadBtn(s32 playerNo);
extern s32 MBWinCreateChoice(s32 type, u32 mess, s32 speakerNo, s32 a);
extern s32 MBTopWinChoiceGet(void);
extern void MBComChoiceListRightSet(s32 no);
extern int sprintf(char *s, const char *fmt, ...);
extern int MBCoinAddExec(int type, int grpNo, int num, int sign, BOOL dispF, BOOL fastF, BOOL rainF, BOOL waitF, int unused, int splitF);
extern int MBCoinAddProcExec(int type, int playerNo, int num, int sign, BOOL dispF, BOOL fastF, BOOL rainF, BOOL waitF);
extern void MBCoinAddAllExec(int type, int *addNum, int *sign, BOOL dispF, BOOL fastF, BOOL rainF, BOOL waitF, int *splitF);
extern void MBStarGetExec(s32 playerNo);
extern void MBStarGetTeamExec(s32 grpNo);
extern BOOL MBMotionEndCheck(s16 modelId);
extern int MBCameraPush(void);
extern void MBCameraPop(int maxTime);
extern BOOL HuMCMicGet(void);

extern s32 MBMgCoinResultGet(s32 playerNo);
extern void MBPlayerPosResetAll(void);
extern void MBWipeFadeIn(void);

/* ---- SnapShot capsule: Koopa photographs the party ---- */
extern void MBStarObjModelDispSetAll(BOOL dispF);
extern void MBPlayerScaleSet(s32 playerNo, float x, float y, float z);
extern void MBCameraQuakeSet(s32 time, float power);
extern float MBMotionTimeGet(s16 modelId);
extern void MBWipeFadeInMain(s32 time);
extern int MBCapsuleKillerDustEffAdd(OMOBJ *obj, Vec pos, Vec vel, float active, float angleStep, float distance, float fadeStep, GXColor color);
extern void MBCapsuleExplodeEffScaleSet(OMOBJ *obj, s32 no, float scale);

typedef struct SnapShotModelTbl_s {
    s32 boardNo;
    s32 dataNum;
} SNAPSHOTMODELTBL;

/* ---- Donkey bonus roulette and Duel roulette ---- */
extern int MBSaiExec(int playerNo, const void *data, s8 *valueTbl, int tutorialVal, HuVecF *pos);
extern void MBSaiHitHookSet(int playerNo, void (*hook)(void));

typedef struct SaiRouletteData_s {
    s32 dataNum;
    s16 valueNum;
    s16 color;
    const u8 *coinTbl;
    s32 unkC;
    s32 padWinF;
    s32 waitF;
} SAIROULETTEDATA;

/* ---- Donkey capsule main event ---- */
typedef struct DonkeyGameTypeEnt_s {
    s32 type;
    s32 weight;
} DONKEYGAMETYPEENT;

extern void MBEffFadeCreate(s32 time, s32 alpha);
extern void MBEffFadeOutSet(s32 time);

extern s16 MBPlayerGrpCoinGet(s32 grpNo);

extern float MBCapsuleAngleSumLerp(float t, float a, float b);
extern s16 MBCapsuleCommonMotionCreate(void *objWork, s32 playerNo, s32 motNo);
extern u32 MBPlayerNameMesGet(s32 playerNo);
extern u32 MBPlayerTagNameMesGet(s32 grpNo);
extern void MBTopWinAttrSet(u32 attr);
extern void MBTopWinChoiceDisable(s32 no);
extern void MBComChoiceListDownSet(s32 no);
extern void MBCapsuleDuelStatusOnSet(s32 playerNo, s32 otherNo, BOOL onF);
extern double atan2(double y, double x);

extern void MBCapsuleStatusDispSetAll(BOOL dispF, BOOL waitF);
extern BOOL MBCapsuleCullPlayerCheck(s32 playerNo);
extern s32 MBPlayerGrpPlayerGet(s32 grpNo);
extern s32 MBPlayerGrpPlayerGetOther(s32 grpNo);
extern void MBCapsulePlayerIdleWait(s32 modelId, s32 motNo, s32 a, u32 attr, s32 b);

extern int MBStatusFileGet(s32 grpNo, s32 no);
extern s16 MBCapsuleSprCreate(void *objWork, u32 dataNum, s16 prio, s16 bank);
extern s32 MBCapsuleColorGet(s32 capsuleNo);
extern void MBStatusSprPosGet(s32 grpNo, s32 no, HuVec2f *pos);
extern s32 MBPlayerCapsuleMaxGet(void);
extern s8 MBPlayerCapsuleGet(s32 playerNo, s32 idx);
extern void MBPlayerCapsuleRemove(s32 playerNo, s32 idx);
extern int MBPlayerCapsuleAdd(s32 playerNo, s32 capsuleNo);
extern s32 MBPlayerCapsuleNumGet(s32 playerNo);
extern BOOL MBCapsuleSpecialCheck(s32 capsuleNo);
extern s32 MBCapsuleCharSpecialGet(s32 charNo);
extern void MBCapsuleSpecialReplace(s32 playerNo);
extern void MBAudFXStop(s32 seId);

extern s32 MBCapsuleRoulette(s32 playerNo, BOOL a, s32 b);
extern s32 MBPlayerGrpFindOther(s32 playerNo);
extern void MBStatusDispSetAll(BOOL dispF);

typedef struct MiniKoopaSwapGrp_s {
    /* 0x00 */ s32 grpNo;
    /* 0x04 */ s32 leader;
    /* 0x08 */ s32 masuId;
    /* 0x0C */ s32 destMasuId;
    /* 0x10 */ s32 destGrp;
    /* 0x14 */ Vec offset[2];
} MKSWAPGRP;

typedef struct MiniKoopaSwapMasu_s {
    /* 0x00 */ s32 masuId;
    /* 0x04 */ s32 model;
    /* 0x08 */ s32 type;
} MKSWAPMASU;

extern void MBCapsuleBezierGetV(Vec *p0, Vec *p1, Vec *p2, Vec *out, float t);
extern void MBMasuTypeSet(s16 masuId, s32 type);
extern s32 MBMasuTypeGet(s16 masuId);
extern void MBModelMasuHookSet(s16 modelId, s16 masuId);
extern s32 MBMasuNumGet(void);
extern BOOL MBPlayerTeamWalkWait(s32 playerNo);
extern BOOL MBPlayerTeamMoveWait(s32 playerNo);
extern BOOL MBPlayerPosFixCheck(void);
extern void MBWipeDissolveFadeIn(void);
extern void MBWipeDissolveFadeOut(void);
extern void MBModelPosGet(s16 modelId, Vec *pos);

extern BOOL MBPlayerDispGet(s32 playerNo);
extern void MBModelMasuHookAttrSet(s16 modelId, s32 attr);
extern void MBPlayerFlagSet(s32 masuId);
extern void MBPlayerFlagReset(s32 masuId);
extern void MBPlayerPosFix2(s32 a, s32 masuId, s32 b);

typedef struct MiniKoopaEventEnt_s {
    s32 type;
    float weight;
} MKEVENTENT;

extern s32 MBDataDirReadAsync(s32 dataNum);
extern void MBDataAsyncWait(s32 id);
extern void MBModelAttrSet(s16 modelId, u32 attr);
extern BOOL MBPlayerGrpCheckSame(s32 playerNo, s32 otherNo);
static s32 EventPanelValueGet(s32 no);
static void MiniKoopaNKinokoEvent(CAPWORK *work);
static void MiniKoopaDokanEvent(CAPWORK *work);
static void MiniKoopaCoinSwapEvent(CAPWORK *work);
static void MiniKoopaPlayerSwapEvent(CAPWORK *work);
static void MiniKoopaCapsuleSwapEvent(CAPWORK *work);
static void MiniKoopaCoinEqualEvent(CAPWORK *work);
static BOOL MiniKoopaPlayerSwap(s32 unused, MKPLAYERSWAP *work);
static void MiniKoopaCapsuleRot(OMOBJ *obj);
static BOOL DonkeyMainEvent(CAPWORK *work);
static void DonkeyMgReturnEvent(CAPWORK *work);
static void DonkeyMgExitEvent(CAPWORK *work);
static void DonkeyPlayerEnter(s32 playerNo, s32 otherNo, s32 model);
static void DonkeyPlayerExit(s32 playerNo, s32 masuId, BOOL snapF, Vec *offset);
static void DonkeyGameTypeCreate(u32 dataNum, s32 waitTime1, s32 waitTime2, Vec *srcPos, Vec *dstPos);
static void DonkeyGameTypeUpdate(OMOBJ *obj);
static void DonkeyBonusMain(s32 target, BOOL skipA, BOOL skipB);
static void DonkeyBananaDispMain(s32 target);
static BOOL KoopaMainEvent(CAPWORK *work);
static void KoopaMgReturnEvent(CAPWORK *work);
static void KoopaMgExitEvent(CAPWORK *work);
static void KoopaPlayerEnter(s32 playerNo, s32 otherNo);
static void KoopaPlayerExit(s32 playerNo, s32 masuId, BOOL snapF, Vec *offset);
static void KoopaGameTypeCreate(u32 dataNum, s32 waitTime, Vec *srcPos, Vec *dstPos);
static void KoopaGameTypeUpdate(OMOBJ *obj);
static BOOL DuelMainEvent(CAPWORK *work);
static void DuelMgReturnEvent(CAPWORK *work);
static void DuelExitEvent(CAPWORK *work);
static s32 DuelComChoiceGet(s32 *grpNo, s32 *excludeF, s32 num);
static void DuelPlayerDrop(s32 playerNo, s32 masuId, BOOL snapF, Vec *offset);
static s32 DuelRouletteMain(s32 playerNo, BOOL starF);
static void DuelRouletteClose(void);
static void DuelRouletteSaiHitHook(void);
static BOOL DuelStarStealCheck(void);
static BOOL DuelPlayerCheck(s32 playerNo, BOOL starF);
static void DuelPlayerCoinApply(CAPWORK *work, s32 playerNo1, s32 playerNo2, s32 coinNum1, s32 coinNum2);
static void DuelPlayerStarApply(CAPWORK *work, s32 playerNo1, s32 playerNo2, s32 starNum1, s32 starNum2);
static BOOL MicMainEvent(CAPWORK *work);
static void MicMgReturnEvent(CAPWORK *work);
static void MicExitEvent(CAPWORK *work);
static void MicPlayerEnter(s32 playerNo0, s32 playerNo1, s32 model, s32 masuId, s32 modelF);
static void MicPlayerExit(s32 playerNo0, s32 playerNo1, Vec *posTbl);
static s32 MicCoinNumMain(s32 playerNo, s32 startNum);
static void SnapShotEnterCreate(s32 playerNo, s32 time, Vec *pos);
static void SnapShotEnterUpdate(OMOBJ *obj);
static s32 SnapShotModelCreate(s32 arg);
static void SnapShotModelDraw(HU3D_MODEL *model, Mtx *mtx);
static void SnapShotTPLvlSet(s32 modelId, float value);
static void SnapShotCropSizeSet(s32 modelId, float value);
static void SnapShotTimeSet(s32 modelId, float value);
static void SnapShotCaptureSet(s32 modelId);
static s32 EventPanelCreate(s32 no, s32 posNo, s32 num, BOOL waitF);
static void EventPanelUpdate(OMOBJ *obj);
static void EventPanelPosSet(Vec *screenPos);
static s32 EventCharSelect(s32 no);
static void EventDuelCharSelect(s32 no1, s32 no2, s32 *result);
static void EventCharSelectMulti(s32 *result);
static void EventGroupSetup(BOOL soloF);
static BOOL EventAllComCheck(void);
static void EventWinVoicePlay(s32 grpNo, BOOL waitF);
static void EventLoseVoicePlay(s32 grpNo, BOOL waitF);

static inline s32 EventGrpGet(s32 playerNo)
{
    return GwPlayer[playerNo].grp;
}

/* Tag mode with only two turn slots (one per team). */
static inline void EventCoinAddExec(s32 playerNo, s32 coin)
{
    MBCoinAddProcExec(0, playerNo, coin, 1, 1, 0, 1, 1);
}

static inline void EventGrpCoinAdd(s32 grpNo, s32 coin)
{
    MBCoinAddExec(0, grpNo, coin, 1, 1, 0, 1, 0, 1, 1);
}

static inline void EventGrpCoinSub(s32 grpNo, s32 coin)
{
    MBCoinAddExec(0, grpNo, -coin, -1, 1, 0, 1, 1, 1, 1);
}

/* Type 1 subtracts one unit of the non-coin counter (stars, assumed) from the group. */
static inline void EventGrpStarSub(s32 grpNo)
{
    MBCoinAddExec(1, grpNo, -1, -1, 1, 0, 0, 1, 1, 1);
}

static inline BOOL EventSoloCheck(void)
{
    return !GWPartyGet();
}

static inline BOOL EventTeamPairCheck(void)
{
    return GWTeamFGet() && MBPlayerTurnNum == 2;
}

static inline void EventPanelForceSet(s32 no)
{
    OMOBJ *obj;
    EVENTPANEL *panel;
    if ((obj = EventPanelObj[no]) != NULL) {
        panel = (EVENTPANEL *)obj->data;
        panel->forceF = 1;
    }
}

static inline BOOL EventPanelEndCheck(s32 no)
{
    return (EventPanelObj[no] == NULL) ? TRUE : FALSE;
}

static inline void EventPanelSelectInit(void)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        EventPanelObj[i] = NULL;
        EventPanelValue[i] = -1;
    }
    EventPanelStatus = -1;
    EventPanelCharAnim = NULL;
    EventPanelCharAnim = HuSprAnimRead(HuDataSelHeapReadNum(0xF0056, 0x10000000, HEAP_DATA));
    EventPanelGlowObj = MBCapsuleGlowEffCreate();
}

static inline void EventPanelSelectExit(void)
{
    HuSprAnimKill(EventPanelCharAnim);
    EventPanelCharAnim = NULL;
    MBCapsuleGlowEffKill(EventPanelGlowObj);
    EventPanelGlowObj = NULL;
}

static inline void EventPanelSelectEnd(void)
{
    s32 i;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        EventPanelForceSet(i);
    }
    do {
        HuPrcVSleep();
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (!EventPanelEndCheck(i)) {
                break;
            }
        }
    } while (i < MBPlayerTurnNum);
    EventPanelSelectExit();
}

static inline void EventPanelSelectInsertSet(char *mes1, char *mes2)
{
    mes1[0] = 0xE;
    mes1[1] = 1;
    mes1[2] = 0;
    MBTopWinInsertMesSet((u32)mes1, 0);
    mes2[0] = 0xE;
    mes2[1] = 3;
    mes2[2] = 0;
    MBTopWinInsertMesSet((u32)mes2, 1);
}

static inline void EventPanelTimerDisp(s32 *id, s32 timer)
{
    if ((u32)timer < 600) {
        if (*id == -1) {
            *id = GMesCreate(1, timer / 60, -1, -1);
            HuSprGrpDrawNoSet(GMesGet(*id)->grpId[0], 0x20);
        } else {
            GMesDispSet(*id, 1, (timer + 59) / 60);
        }
    }
}

static u32 MinikoopaMotFileTbl[] = {
    0x00140002, 0x00140005, 0x00140006, 0x00140007, 0x00140008, 0x00140010, 0x00140011, 0x00140017,
    0x00140018, 0x00140019, 0x0014001E, 0x0014001F, 0x00140020, 0x00140021, 0x00140022, 0xFFFFFFFF,
};

static u32 DonkeyMotFileTbl[] = {
    0x00110013, 0x00110015, 0x00110016, 0x00110019, 0x0011001A, 0x00110017,
    0x00110018, 0x0011001C, 0x0011001D, 0x0011001E, 0x0011001F, 0xFFFFFFFF,
};

static u32 KoopaMotFileTbl[] = {
    0x00110001, 0x0011000A, 0x00110005, 0x00110010, 0x00110006,
    0x00110011, 0x0011000E, 0x00110003, 0x00110008, 0xFFFFFFFF,
};

void MBCapsuleMiniKoopa(void)
{
    static MKEVENTENT eventTbl[2][7] = {
        { { 0, 0.25f }, { 1, 0.25f }, { 2, 0.15f }, { 3, 0.15f }, { 4, 0.15f }, { 5, 0.05f }, { -1, 0.0f } },
        { { 0, 0.1f }, { 1, 0.1f }, { 2, 0.25f }, { 3, 0.2f }, { 4, 0.15f }, { 5, 0.2f }, { -1, 0.0f } },
    };
    CAPWORK *work = HuPrcCurrentGet()->property;
    s32 playerNo = work->playerNo;
    s32 masuId = GwPlayer[playerNo].masuId;
    MKEVENTENT list[6];
    MKEVENTENT tmpEnt;
    MKEVENTENT *ent;
    Vec pos;
    Vec out;
    Vec src;
    Vec dst;
    s32 model0;
    s32 model1;
    s32 dataId;
    s32 listNum;
    s32 i;
    s32 j;
    s32 coinSum;
    s32 type;
    BOOL partyF;
    float t;
    float sum;
    float total;
    float r;

    MBPlayerPosGet(playerNo, &pos);
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    model0 = MBCapsuleModelCreate(&work->objWork, 0x140001, MinikoopaMotFileTbl, 0, 2, 0);
    MBModelDispSet(model0, FALSE);
    MBMotionSet(model0, 1, 0);
    HuDataDirClose(0x140000);
    HuPrcVSleep();
    model1 = MBCapsuleModelCreate(&work->objWork, 0x120018, NULL, 0, 2, 1);
    MBModelAttrSet(model1, 0x40000001);
    MBModelDispSet(model1, FALSE);
    out.x = pos.x;
    out.y = 250.0f + pos.y;
    out.z = pos.z - 150.0f;
    dst = out;
    src = out;
    src.y += 1000.0f;
    dataId = MBDataDirReadAsync(0x100000);
    MBModelDispSet(model0, TRUE);
    MBModelDispSet(model1, TRUE);
    for (j = 1; (u32)j < 60; j++) {
        t = j / 60.0f;
        MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &src, &dst, &out);
        MBModelPosSetV(model0, &out);
        MBModelPosSetV(model1, &out);
        HuPrcVSleep();
    }
    MBDataAsyncWait(dataId);
    MBAudFXPlay(0x35F);
    MBCapsuleModelMotionSet(model0, 12, 4, 1, 0, 0x40000001, 1, 1);
    MBWinCreate(1, 0x190004, 0x15);
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    MBCapsuleModelMotionSet(model0, 0, 9, 1, 0, 0x40000001, 1, 1);
    MBWinCreate(1, 0x190005, 0x15);
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    partyF = GwSystem.partyF;
    if (partyF) {
        if (GwSystem.turnNo < GwSystem.turnMax / 2) {
            ent = eventTbl[0];
        } else {
            ent = eventTbl[1];
        }
    } else {
        ent = eventTbl[0];
    }
    j = 0;
    listNum = 0;
    for (; ent->type >= 0; j++, ent++) {
        for (i = 0; i < MBPlayerNum; i++) {
            if (MBPlayerGrpCheckSame(i, playerNo) && masuId == GwPlayer[i].masuId) {
                break;
            }
        }
        if (i < MBPlayerNum && ent->type == 1) {
            continue;
        }
        for (i = 0; i < MBPlayerNum; i++) {
            if (MBPlayerCoinGet(i) <= 0) {
                break;
            }
        }
        if (i < MBPlayerNum && ent->type == 2) {
            continue;
        }
        for (i = 0; i < MBPlayerNum; i++) {
            if (masuId != GwPlayer[i].masuId) {
                break;
            }
        }
        if (i >= MBPlayerNum && ent->type == 3) {
            continue;
        }
        if (MBPlayerTurnNum <= 2 && ent->type == 3) {
            continue;
        }
        for (i = 0; i < MBPlayerNum; i++) {
            if (MBPlayerCapsuleNumGet(i) > 0) {
                break;
            }
        }
        if (i >= MBPlayerNum && ent->type == 4) {
            continue;
        }
        for (i = 0, coinSum = 0; i < MBPlayerTurnNum; i++) {
            coinSum += MBPlayerCoinGet(MBPlayerGrpPlayerGet(i));
        }
        if (coinSum < 4 && ent->type == 5) {
            continue;
        }
        list[listNum] = *ent;
        listNum++;
    }
    for (j = 0; j < listNum - 1; j++) {
        for (i = j + 1; i < listNum; i++) {
            if (list[j].weight < list[i].weight) {
                tmpEnt = list[j];
                list[j] = list[i];
                list[i] = tmpEnt;
            }
        }
    }
    ent = list;
    for (j = 0, total = 0.0f; j < listNum; j++, ent++) {
        total += ent->weight;
    }
    r = total * MBRandFloat();
    ent = list;
    for (j = 0, sum = 0.0f; j < listNum; j++, ent++) {
        sum += ent->weight;
        if (r < sum) {
            break;
        }
    }
    if (j < listNum) {
        type = ent->type;
    } else {
        type = 0;
    }
    work->eventModel[0] = model0;
    work->eventModel[1] = model1;
    switch (type) {
        case 0:
            MiniKoopaNKinokoEvent(work);
            break;
        case 1:
            MiniKoopaDokanEvent(work);
            break;
        case 2:
            MiniKoopaCoinSwapEvent(work);
            break;
        case 3:
            MiniKoopaPlayerSwapEvent(work);
            break;
        case 4:
            MiniKoopaCapsuleSwapEvent(work);
            break;
        default:
            MiniKoopaCoinEqualEvent(work);
            break;
    }
    MBAudFXPlay(0x35D);
    MBCapsuleModelMotionSet(model0, 0, 6, 1, 0, 0x40000001, 1, 1);
    MBWinCreate(1, 0x190006, 0x15);
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    MBModelPosGet(model0, &dst);
    src = dst;
    src.y += 1000.0f;
    for (j = 1; (u32)j < 60; j++) {
        t = j / 60.0f;
        MBCapsuleVecChase(cos(M_PI * (90.0f * t) / 180.0), &src, &dst, &out);
        MBModelPosSetV(model0, &out);
        MBModelPosSetV(model1, &out);
        HuPrcVSleep();
    }
    HuPrcEnd();
}

void MBCapsuleMiniKoopaDestroy(void) {}

static void MiniKoopaNKinokoEvent(CAPWORK *work)
{
    s32 playerNo = work->playerNo;
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 model0 = work->eventModel[0];
    s32 model1 = work->eventModel[1];
    OMOBJ *kinoko;

    MBAudFXPlay(0x35D);
    MBCapsuleModelMotionSet(model0, 0, 6, 1, 0, 0x40000001, 1, 1);
    MBWinCreate(1, 0x190007, 0x15);
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    MBCapsuleModelMotionSet(model0, 0, 11, 12, 0, 0x40000001, 1, 1);
    HuPrcSleep(30);
    kinoko = MBKinokoObjCreate(work, 8);
    HuPrcSleep(90);
    MBKinokoObjShrinkSet(kinoko);
    HuPrcSleep(90);
    MBPlayerStatusEffSet(playerNo, 6);
    MBPlayerStatusEffCountSet(playerNo, 2);
    omVibrate((s16)playerNo, 20, 4, 4);
    MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
    MBCapsulePlayerMotionSet(playerNo, 0, 10, 1, 0, 0x40000001, 1, 1);
    MBCapsulePlayerIdleWait(model0, 11, 1, 0x40000001, 1);
    HuPrcSleep(72);
    MBAudFXPlay(0x35F);
    MBCapsuleModelMotionSet(model0, 0, 9, 1, 0, 0x40000001, 1, 1);
    if (!GWTeamFGet()) {
        MBWinCreate(1, 0x190008, 0x15);
    } else {
        MBWinCreate(1, 0x19000A, 0x15);
    }
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    if (GwSystem.turnNo == GwSystem.turnMax) {
        MBAudFXPlay(0x35E);
        MBCapsuleModelMotionSet(model0, 0, 7, 1, 0, 0x40000001, 1, 1);
        MBWinCreate(1, 0x190009, 0x15);
        MBTopWinWait();
        while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
            HuPrcVSleep();
        }
    }
}

static void MiniKoopaDokanEvent(CAPWORK *work)
{
    s32 playerNo = work->playerNo;
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 model0 = work->eventModel[0];
    s32 model1 = work->eventModel[1];
    Vec pos;
    Vec masuPos;
    Vec tmp;
    Vec ofs;
    s32 srcMasu[2];
    s32 dstMasu[2];
    s32 model[2];
    Vec cur[2][2];
    Vec src[2][2];
    Vec dst[2][2];
    Vec baseTbl[2];
    s32 pl[2][2];
    s32 i;
    s32 flagB;
    s32 flagA;
    u32 frame;
    float t;
    float scale;
    float scaleB;
    float rate;
    float tB;

    MBAudFXPlay(0x35D);
    MBCapsuleModelMotionSet(model0, 0, 6, 1, 0, 0x40000001, 1, 1);
    if (MBPlayerTurnNum == 2) {
        if (GWTeamFGet()) {
            MBWinCreate(1, 0x19000D, 0x15);
        } else {
            MBWinCreate(1, 0x19000E, 0x15);
            MBTopWinInsertMesSet(MBPlayerNameMesGet(MBPlayerGrpFindOther(playerNo)), 0);
        }
    } else {
        if (GWTeamFGet()) {
            MBWinCreate(1, 0x19000C, 0x15);
        } else {
            MBWinCreate(1, 0x19000B, 0x15);
        }
    }
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    pl[0][0] = playerNo;
    if (MBPlayerTurnNum == 4) {
        pl[1][0] = MBCapsuleRoulette(pl[0][0], TRUE, TRUE);
    } else if (EventGrpGet(playerNo) == 1) {
        pl[1][0] = MBPlayerGrpPlayerGet(0);
    } else {
        pl[1][0] = MBPlayerGrpPlayerGet(1);
    }
    if (GWTeamFGet()) {
        pl[0][1] = (s16)MBPlayerOtherGet(pl[0][0]);
        pl[1][1] = (s16)MBPlayerOtherGet(pl[1][0]);
    }
    srcMasu[0] = GwPlayer[pl[0][0]].masuId;
    srcMasu[1] = GwPlayer[pl[1][0]].masuId;
    dstMasu[0] = srcMasu[1];
    dstMasu[1] = srcMasu[0];
    MBPlayerPosGet(pl[0][0], &src[0][0]);
    MBPlayerPosGet(pl[1][0], &src[1][0]);
    dst[0][0] = src[1][0];
    dst[1][0] = src[0][0];
    if (GWTeamFGet()) {
        MBPlayerPosGet(pl[0][1], &src[0][1]);
        MBPlayerPosGet(pl[1][1], &src[1][1]);
        dst[0][1] = src[1][1];
        dst[1][1] = src[0][1];
    }
    for (i = 0; i < 2; i++) {
        MBPlayerCommonMotionCreate(pl[i][0], 25);
        MBPlayerCommonMotionCreate(pl[i][0], 21);
        MBPlayerCommonMotionCreate(pl[i][0], 22);
        MBPlayerCommonMotionCreate(pl[i][0], 11);
        if (!MBCapsuleCullPlayerCheck(pl[0][0])) {
            MBPlayerMotionVoiceOnSet(pl[0][0], 25, FALSE);
            MBPlayerMotionVoiceOnSet(pl[0][0], 21, FALSE);
            MBPlayerMotionVoiceOnSet(pl[0][0], 22, FALSE);
        }
        if (!MBCapsuleCullPlayerCheck(pl[1][0])) {
            MBPlayerMotionVoiceOnSet(pl[1][0], 25, FALSE);
            MBPlayerMotionVoiceOnSet(pl[1][0], 21, FALSE);
            MBPlayerMotionVoiceOnSet(pl[1][0], 22, FALSE);
        }
        if (GWTeamFGet()) {
            MBPlayerCommonMotionCreate(pl[i][1], 25);
            MBPlayerCommonMotionCreate(pl[i][1], 21);
            MBPlayerCommonMotionCreate(pl[i][1], 22);
            MBPlayerCommonMotionCreate(pl[i][1], 11);
            MBPlayerCommonMotionCreate(pl[i][1], 5);
            if (!MBCapsuleCullPlayerCheck(pl[0][1])) {
                MBPlayerMotionVoiceOnSet(pl[0][1], 25, FALSE);
                MBPlayerMotionVoiceOnSet(pl[0][1], 21, FALSE);
                MBPlayerMotionVoiceOnSet(pl[0][1], 22, FALSE);
            }
            if (!MBCapsuleCullPlayerCheck(pl[0][1])) {
                MBPlayerMotionVoiceOnSet(pl[1][1], 25, FALSE);
                MBPlayerMotionVoiceOnSet(pl[1][1], 21, FALSE);
                MBPlayerMotionVoiceOnSet(pl[1][1], 22, FALSE);
            }
        }
        model[i] = MBCapsuleModelCreate(&work->objWork, 0x100019, NULL, 0, 0, 0);
        MBModelMasuHookSet(model[i], srcMasu[i]);
        MBModelMasuHookAttrSet(model[i], 2);
        MBModelDispSet(model[i], FALSE);
        MBMasuPosGet(srcMasu[i], &masuPos);
        baseTbl[i] = src[i][0];
        PSVECSubtract(&src[i][0], &masuPos, &tmp);
        MBModelPosSetV(model[i], &tmp);
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        MBPlayerMotionShiftSet(pl[i][0], 25, 0.0f, 8.0f, 0x40000001);
        MBPlayerPosFixSnapSet(pl[i][0], FALSE);
        MBModelDispSet(model[i], TRUE);
    }
    MBAudFXPlay(0x443);
    for (frame = 1; frame <= 30; frame++) {
        for (i = 0; i < 2; i++) {
            t = (s32)frame / 30.0f;
            scale = sin(M_PI * (90.0f * t) / 180.0) + sin(M_PI * (180.0f * t) / 180.0);
            MBModelScaleSet(model[i], scale, scale, scale);
            cur[i][0].x = src[i][0].x;
            cur[i][0].y = 100.0f * scale + src[i][0].y;
            cur[i][0].z = src[i][0].z;
            MBPlayerPosSetV(pl[i][0], &cur[i][0]);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        MBPlayerMotionShiftSet(pl[i][0], 21, 0.0f, 8.0f, 0);
    }
    MBAudFXPlay(0x459);
    for (frame = 1; frame <= 45; frame++) {
        for (i = 0; i < 2; i++) {
            t = (s32)frame / 45.0f;
            scale = cos(M_PI * (90.0f * t) / 180.0);
            if (scale < 0.001f) {
                scale = 0.001f;
            }
            cur[i][0].x = src[i][0].x;
            cur[i][0].y = 100.0f + src[i][0].y - 0.5 * (100.0 * sin(M_PI * (90.0f * t) / 180.0));
            cur[i][0].z = src[i][0].z;
            MBPlayerPosSetV(pl[i][0], &cur[i][0]);
        }
        HuPrcVSleep();
    }
    if (GWTeamFGet()) {
        for (i = 0; i < 2; i++) {
            MBPlayerPosGet(pl[i][1], &src[i][1]);
            dst[i][1] = src[i][0];
            dst[i][1].y += 100.0f;
            PSVECSubtract(&dst[i][1], &src[i][1], &tmp);
            MBPlayerRotSet(pl[i][1], 0.0f, 180.0 * (atan2(tmp.x, tmp.z) / M_PI), 0.0f);
            MBPlayerMotionShiftSet(pl[i][1], 5, 0.0f, 8.0f, 0);
            MBPlayerPosFixSnapSet(pl[i][1], FALSE);
        }
        for (frame = 1; frame <= 30; frame++) {
            for (i = 0; i < 2; i++) {
                t = (s32)frame / 30.0f;
                MBCapsuleVecChase(t, &src[i][1], &dst[i][1], &cur[i][1]);
                cur[i][1].y += 3.5 * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
                MBPlayerPosSetV(pl[i][1], &cur[i][1]);
            }
            HuPrcVSleep();
        }
        for (i = 0; i < 2; i++) {
            MBPlayerMotionShiftSet(pl[i][1], 21, 0.0f, 8.0f, 0);
        }
        MBAudFXPlay(0x459);
        for (frame = 1; frame <= 45; frame++) {
            for (i = 0; i < 2; i++) {
                t = (s32)frame / 45.0f;
                cur[i][1].x = dst[i][1].x;
                cur[i][1].y = dst[i][1].y - 0.5 * (100.0 * sin(M_PI * (90.0f * t) / 180.0));
                cur[i][1].z = dst[i][1].z;
                MBPlayerPosSetV(pl[i][1], &cur[i][1]);
            }
            HuPrcVSleep();
        }
    }
    MBWipeDissolveFadeOut();
    for (i = 0; i < 2; i++) {
        MBPlayerDispSet(pl[i][0], FALSE);
        if (GWTeamFGet()) {
            MBPlayerDispSet(pl[i][1], FALSE);
        }
        MBModelDispSet(model[i], FALSE);
    }
    MBModelPosGet(model0, &pos);
    MBMasuPosGet(srcMasu[0], &masuPos);
    PSVECSubtract(&pos, &masuPos, &tmp);
    MBMasuPosGet(srcMasu[1], &masuPos);
    PSVECAdd(&masuPos, &tmp, &pos);
    MBModelPosSetV(model0, &pos);
    MBModelPosSetV(model1, &pos);
    MBPlayerPosFix2(-1, srcMasu[0], 1);
    HuPrcVSleep();
    MBPlayerFlagSet(srcMasu[0]);
    MBPlayerPosFix2(-1, srcMasu[1], 1);
    HuPrcVSleep();
    MBPlayerFlagSet(srcMasu[1]);
    MBMasuPosGet(dstMasu[0], &dst[0][0]);
    MBMasuPosGet(dstMasu[1], &dst[1][0]);
    MBMasuPosGet(dstMasu[0], &cur[0][0]);
    MBMasuPosGet(dstMasu[1], &cur[1][0]);
    cur[0][0].y += 50.0f;
    cur[1][0].y += 50.0f;
    if (GWTeamFGet()) {
        dst[0][0].x -= 65.0f;
        dst[1][0].x -= 65.0f;
        MBMasuPosGet(dstMasu[0], &dst[0][1]);
        MBMasuPosGet(dstMasu[1], &dst[1][1]);
        dst[0][1].x += 65.0f;
        dst[1][1].x += 65.0f;
        MBMasuPosGet(dstMasu[0], &cur[0][1]);
        MBMasuPosGet(dstMasu[1], &cur[1][1]);
        cur[0][1].y += 50.0f;
        cur[1][1].y += 50.0f;
    }
    ofs.x = ofs.z = 0.0f;
    ofs.y = 100.0f;
    MBCameraMasuViewSet(dstMasu[0], NULL, &ofs, -1.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    MBAudFXPlay(0x443);
    for (i = 0; i < 2; i++) {
        MBModelMasuHookSet(model[i], srcMasu[i]);
        MBModelDispSet(model[i], TRUE);
        tmp.x = tmp.y = tmp.z = 0.0f;
        MBModelPosSetV(model[i], &tmp);
    }
    for (frame = 1; frame < 30; frame++) {
        for (i = 0; i < 2; i++) {
            t = (s32)frame / 30.0f;
            scale = sin(M_PI * (90.0f * t) / 180.0) + sin(M_PI * (180.0f * t) / 180.0);
            MBModelScaleSet(model[i], scale, scale, scale);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        MBPlayerDispSet(pl[i][0], FALSE);
        MBCapsulePlayerMotionSet(pl[i][0], 0, 22, 11, 0, 0x40000001, 0, 1);
        if (GWTeamFGet()) {
            MBPlayerDispSet(pl[i][1], FALSE);
        }
    }
    if (!GWTeamFGet()) {
        for (frame = 1; frame <= 60; frame++) {
            for (i = 0; i < 2; i++) {
                t = (s32)frame / 60.0f;
                if (t < 0.5f) {
                    scale = 2.0f * t;
                } else {
                    scale = 1.0f;
                }
                if (t < 0.5f) {
                    scaleB = 1.0f - 2.0f * t;
                } else {
                    scaleB = 0.0f;
                }
                MBCapsuleVecChase(t, &cur[i][0], &dst[i][0], &ofs);
                ofs.y += 3.5 * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
                MBPlayerPosSetV(pl[i][0], &ofs);
                MBPlayerDispSet(pl[i][0], TRUE);
                MBModelScaleSet(model[i], scaleB, scaleB, scaleB);
            }
            HuPrcVSleep();
        }
        for (i = 0; i < 2; i++) {
            omVibrate(pl[i][0], 20, 4, 4);
        }
    } else {
        flagB = flagA = 0;
        for (frame = 1; frame <= 105; frame++) {
            for (i = 0; i < 2; i++) {
                t = (s32)frame / 105.0f;
                scaleB = (frame - 24) / 30.0f;
                if (frame < 24) {
                    scaleB = 0.0f;
                } else if (scaleB > 1.0f) {
                    scaleB = 1.0f;
                }
                scale = cos(M_PI * (90.0f * scaleB) / 180.0);
                tB = (s32)frame / 45.0f;
                if (tB > 1.0f) {
                    tB = 1.0f;
                }
                rate = (frame - 15) / 45.0f;
                if (frame < 15) {
                    rate = 0.0f;
                } else if (rate > 1.0f) {
                    rate = 1.0f;
                }
                MBPlayerDispSet(pl[i][0], TRUE);
                MBCapsuleVecChase(tB, &cur[i][0], &dst[i][0], &ofs);
                ofs.y += 3.5 * (100.0 * sin(M_PI * (180.0f * tB) / 180.0));
                MBPlayerPosSetV(pl[i][0], &ofs);
                if (tB >= 1.0f) {
                    if (!flagB) {
                        omVibrate(pl[i][0], 20, 4, 4);
                    }
                    flagB = 1;
                    GwPlayer[pl[i][0]].masuId = dstMasu[i];
                    MBPlayerPosFixSnapSet(pl[i][0], TRUE);
                }
                if (rate > 0.0f) {
                    if (!MBPlayerDispGet(pl[i][1])) {
                        MBPlayerDispSet(pl[i][1], TRUE);
                        MBPlayerRotSet(pl[i][1], 0.0f, 0.0f, 0.0f);
                        MBCapsulePlayerMotionSet(pl[i][1], 0, 22, 11, 0, 0x40000001, 0, 1);
                    }
                    MBCapsuleVecChase(rate, &cur[i][1], &dst[i][1], &ofs);
                    ofs.y += 3.5 * (100.0 * sin(M_PI * (180.0f * rate) / 180.0));
                    MBPlayerPosSetV(pl[i][1], &ofs);
                    if (rate >= 1.0f) {
                        if (!flagA) {
                            omVibrate(pl[i][1], 20, 4, 4);
                        }
                        flagA = 1;
                        GwPlayer[pl[i][1]].masuId = dstMasu[i];
                        MBPlayerPosFixSnapSet(pl[i][1], TRUE);
                    }
                }
                MBModelScaleSet(model[i], scale, scale, scale);
            }
            HuPrcVSleep();
        }
    }
    for (i = 0; i < 2; i++) {
        MBModelDispSet(model[i], FALSE);
        MBPlayerDispSet(pl[i][0], TRUE);
        MBPlayerScaleSet(pl[i][0], 1.0f, 1.0f, 1.0f);
        GwPlayer[pl[i][0]].masuId = dstMasu[i];
        MBPlayerPosFixSnapSet(pl[i][0], TRUE);
        if (GWTeamFGet()) {
            MBPlayerDispSet(pl[i][1], TRUE);
            MBPlayerScaleSet(pl[i][1], 1.0f, 1.0f, 1.0f);
            GwPlayer[pl[i][1]].masuId = dstMasu[i];
            MBPlayerPosFixSnapSet(pl[i][1], TRUE);
        }
    }
    HuPrcSleep(60);
    for (i = 0; i < 2; i++) {
        MBPlayerMotionShiftSet(pl[i][0], 1, 0.0f, 8.0f, 0x40000001);
        if (GWTeamFGet()) {
            MBPlayerMotionShiftSet(pl[i][1], 1, 0.0f, 8.0f, 0x40000001);
        }
    }
    HuPrcSleep(12);
    MBPlayerFlagReset(srcMasu[0]);
    MBPlayerFlagReset(srcMasu[1]);
    for (i = 0; i < 2; i++) {
        MBPlayerMotionVoiceOnSet(pl[0][0], 25, TRUE);
        MBPlayerMotionVoiceOnSet(pl[0][0], 21, TRUE);
        MBPlayerMotionVoiceOnSet(pl[0][0], 22, TRUE);
        MBPlayerMotionVoiceOnSet(pl[1][0], 25, TRUE);
        MBPlayerMotionVoiceOnSet(pl[1][0], 21, TRUE);
        MBPlayerMotionVoiceOnSet(pl[1][0], 22, TRUE);
        MBPlayerCommonMotionKill(pl[i][0], 25);
        MBPlayerCommonMotionKill(pl[i][0], 21);
        MBPlayerCommonMotionKill(pl[i][0], 22);
        MBPlayerCommonMotionKill(pl[i][0], 11);
        if (GWTeamFGet()) {
            MBPlayerMotionVoiceOnSet(pl[0][1], 25, TRUE);
            MBPlayerMotionVoiceOnSet(pl[0][1], 21, TRUE);
            MBPlayerMotionVoiceOnSet(pl[0][1], 22, TRUE);
            MBPlayerMotionVoiceOnSet(pl[1][1], 25, TRUE);
            MBPlayerMotionVoiceOnSet(pl[1][1], 21, TRUE);
            MBPlayerMotionVoiceOnSet(pl[1][1], 22, TRUE);
            MBPlayerCommonMotionKill(pl[i][1], 25);
            MBPlayerCommonMotionKill(pl[i][1], 21);
            MBPlayerCommonMotionKill(pl[i][1], 22);
            MBPlayerCommonMotionKill(pl[i][1], 11);
            MBPlayerCommonMotionKill(pl[i][1], 5);
        }
    }
}

static void MiniKoopaCoinSwapEvent(CAPWORK *work)
{
    s32 playerNo = work->playerNo;
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 model0 = work->eventModel[0];
    s32 model1 = work->eventModel[1];
    s32 otherNo;
    Vec posTbl[2][2];
    s32 playerTbl[2];
    s32 otherTbl[2];
    s32 coinBase[2];
    s32 coinLeft[2];
    BOOL cullF[2];
    s32 i;

    work->coinManObj = MBCapsuleCoinManCreate();
    MBAudFXPlay(0x35D);
    MBCapsuleModelMotionSet(model0, 0, 6, 1, 0, 0x40000001, 1, 1);
    if (MBPlayerTurnNum == 2) {
        if (GWTeamFGet()) {
            MBWinCreate(1, 0x190011, 0x15);
        } else {
            MBWinCreate(1, 0x190012, 0x15);
            MBTopWinInsertMesSet(MBPlayerNameMesGet(MBPlayerGrpFindOther(playerNo)), 0);
        }
    } else {
        if (GWTeamFGet()) {
            MBWinCreate(1, 0x190010, 0x15);
        } else {
            MBWinCreate(1, 0x19000F, 0x15);
        }
    }
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    MBCapsuleModelMotionSet(model0, 0, 11, 12, 0, 0x40000001, 1, 1);
    HuPrcSleep(45);
    playerTbl[0] = playerNo;
    if (MBPlayerTurnNum == 4) {
        playerTbl[1] = MBCapsuleRoulette(playerTbl[0], TRUE, 0);
    } else if (EventGrpGet(playerNo) == 1) {
        playerTbl[1] = MBPlayerGrpPlayerGet(0);
    } else {
        playerTbl[1] = MBPlayerGrpPlayerGet(1);
    }
    MBPlayerCommonMotionCreate(playerTbl[1], 9);
    MBPlayerCommonMotionCreate(playerTbl[1], 10);
    if ((otherNo = MBPlayerGrpPlayerGetOther(EventGrpGet(playerTbl[1]))) >= 0) {
        MBPlayerCommonMotionCreate(otherNo, 9);
        MBPlayerCommonMotionCreate(otherNo, 10);
    }
    MBCapsulePlayerIdleWait(model0, 11, 1, 0x40000001, 1);
    MBWinCreate(1, 0x190013, 0x15);
    if (GWTeamFGet()) {
        MBTopWinInsertMesSet(MBPlayerTagNameMesGet(EventGrpGet(playerTbl[1])), 0);
    } else {
        MBTopWinInsertMesSet(MBPlayerNameMesGet(playerTbl[1]), 0);
    }
    MBTopWinWait();
    MBCapsuleModelMotionSet(model0, 0, 11, 12, 0, 0x40000001, 1, 1);
    HuPrcSleep(30);
    MBStatusDispSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MBCapsuleDuelStatusOnSet(playerTbl[0], playerTbl[1], TRUE);
    for (i = 0; i < 2; i++) {
        coinLeft[i] = coinBase[i] = MBPlayerCoinGet(playerTbl[i]);
        MBPlayerPosGet(playerTbl[i], &posTbl[i][0]);
        posTbl[i][1] = posTbl[i][0];
        posTbl[i][0].y += 100.0f;
        posTbl[i][1].y += 1000.0f;
        cullF[i] = MBCapsuleCullPlayerCheck(playerTbl[i]);
    }
    otherTbl[0] = playerTbl[1];
    otherTbl[1] = playerTbl[0];
    do {
        for (i = 0; i < 2; i++) {
            if (coinLeft[i] > 0) {
                if (cullF[i]) {
                    if (MBCapsuleCoinManAdd(work->coinManObj, &posTbl[i][0], &posTbl[i][1], -1, TRUE) != 0) {
                        MBAudFXPlay(3);
                        MBPlayerCoinAdd(playerTbl[i], -1);
                        coinLeft[i]--;
                    }
                } else {
                    MBAudFXPlay(3);
                    MBPlayerCoinAdd(playerTbl[i], -1);
                    coinLeft[i]--;
                }
            }
        }
        HuPrcVSleep();
    } while (coinLeft[0] > 0 || coinLeft[1] > 0);
    while (MBCapsuleCoinManNumGet(work->coinManObj) != 0) {
        HuPrcVSleep();
    }
    coinLeft[0] = coinBase[1];
    coinLeft[1] = coinBase[0];
    do {
        for (i = 0; i < 2; i++) {
            if (coinLeft[i] > 0) {
                if (cullF[i]) {
                    if (MBCapsuleCoinManAdd(work->coinManObj, &posTbl[i][1], &posTbl[i][0], playerTbl[i], TRUE) != 0) {
                        coinLeft[i]--;
                    }
                } else {
                    MBPlayerCoinAdd(playerTbl[i], 1);
                    coinLeft[i]--;
                }
            }
        }
        HuPrcVSleep();
    } while (coinLeft[0] > 0 || coinLeft[1] > 0);
    while (MBCapsuleCoinManNumGet(work->coinManObj) != 0) {
        HuPrcVSleep();
    }
    MBCapsulePlayerIdleWait(model0, 11, 1, 0x40000001, 1);
    for (i = 0; i < 2; i++) {
        if (MBPlayerCoinGet(playerTbl[i]) > coinBase[i]) {
            if (cullF[i]) {
                MBPlayerWinLoseVoicePlay(playerTbl[i], 9, 0x201);
            }
            MBPlayerMotionShiftSet(playerTbl[i], 9, 0.0f, 8.0f, 0);
            if ((otherNo = MBPlayerGrpPlayerGetOther(EventGrpGet(playerTbl[i]))) >= 0) {
                if (cullF[i]) {
                    MBPlayerWinLoseVoicePlay(otherNo, 9, 0x201);
                }
                MBPlayerMotionShiftSet(otherNo, 9, 0.0f, 8.0f, 0);
            }
        } else if (MBPlayerCoinGet(playerTbl[i]) < coinBase[i]) {
            if (cullF[i]) {
                MBPlayerWinLoseVoicePlay(playerTbl[i], 10, 0x207);
            }
            MBPlayerMotionShiftSet(playerTbl[i], 10, 0.0f, 8.0f, 0);
            if ((otherNo = MBPlayerGrpPlayerGetOther(EventGrpGet(playerTbl[i]))) >= 0) {
                if (cullF[i]) {
                    MBPlayerWinLoseVoicePlay(otherNo, 10, 0x207);
                }
                MBPlayerMotionShiftSet(otherNo, 10, 0.0f, 8.0f, 0);
            }
        }
    }
    /* Compares against coinLeft (always 0 here), as the original does. */
    if (coinLeft[0] != MBPlayerCoinGet(playerTbl[0]) || coinLeft[1] != MBPlayerCoinGet(playerTbl[1])) {
        HuPrcSleep(90);
        for (i = 0; i < 2; i++) {
            if (coinLeft[i] != MBPlayerCoinGet(playerTbl[i])) {
                MBPlayerMotionShiftSet(playerTbl[i], 1, 0.0f, 8.0f, 0x40000001);
                if ((otherNo = MBPlayerGrpPlayerGetOther(EventGrpGet(playerTbl[i]))) >= 0) {
                    MBPlayerMotionShiftSet(otherNo, 1, 0.0f, 8.0f, 0x40000001);
                }
            }
        }
        HuPrcSleep(12);
    }
    MBPlayerCommonMotionKill(playerTbl[1], 9);
    MBPlayerCommonMotionKill(playerTbl[1], 10);
    if ((otherNo = MBPlayerGrpPlayerGetOther(EventGrpGet(playerTbl[1]))) >= 0) {
        MBPlayerCommonMotionKill(otherNo, 9);
        MBPlayerCommonMotionKill(otherNo, 10);
    }
    MBCapsuleDuelStatusDispSet(playerTbl[0], playerTbl[1], TRUE);
}

static void MiniKoopaPlayerSwapEvent(CAPWORK *work)
{
    s32 playerNo = work->playerNo;
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 model0 = work->eventModel[0];
    s32 model1 = work->eventModel[1];
    Vec masuPos;
    Vec pos;
    Vec ofs;
    MKSWAPMASU masuTbl[4];
    MKSWAPGRP grpTbl[4];
    MKPLAYERSWAP swapTbl[8];
    MKSWAPGRP *grp;
    MKSWAPMASU *masu;
    MKPLAYERSWAP *swap;
    s32 destMasu;
    s32 shift;
    s32 i;
    s32 j;
    s32 masuNo;
    float t;
    BOOL doneF;

    ofs.x = ofs.z = 0.0f;
    ofs.y = 100.0f;
    MBCameraMasuViewSet(masuId, NULL, &ofs, -1.0f, -1.0f, 1);
    MBCameraMotionWait();
    MBAudFXPlay(0x35D);
    MBCapsuleModelMotionSet(model0, 0, 6, 1, 0, 0x40000001, 1, 1);
    if (MBPlayerTurnNum == 2) {
        if (GWTeamFGet()) {
            MBWinCreate(1, 0x190015, 0x15);
        } else {
            MBWinCreate(1, 0x190016, 0x15);
        }
    } else {
        MBWinCreate(1, 0x190014, 0x15);
    }
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    if ((s16)MBPlayerOtherGet(playerNo) >= 0) {
        MBPlayerTeamWalkWait(playerNo);
        MBPlayerTeamMoveWait(playerNo);
        while (!MBPlayerPosFixCheck()) {
            HuPrcVSleep();
        }
        HuPrcSleep(6);
        MBPlayerRotateStart(playerNo, 0, 15);
        MBPlayerRotateStart((s16)MBPlayerOtherGet(playerNo), 0, 15);
        while (!MBPlayerRotateCheck(playerNo)) {
            HuPrcVSleep();
        }
    }
    for (grp = grpTbl, j = 0; j < MBPlayerTurnNum; j++, grp++) {
        grp->grpNo = j;
        grp->leader = MBPlayerGrpFindPlayer(j, 0);
        grp->masuId = GwPlayer[grp->leader].masuId;
        grp->destMasuId = -1;
        grp->destGrp = -1;
        MBMasuPosGet(grp->masuId, &masuPos);
        MBPlayerPosGet(grp->leader, &grp->offset[0]);
        PSVECSubtract(&grp->offset[0], &masuPos, &grp->offset[0]);
        if (GWTeamFGet()) {
            MBPlayerPosGet(MBPlayerGrpFindPlayer(j, 1), &grp->offset[1]);
            PSVECSubtract(&grp->offset[1], &masuPos, &grp->offset[1]);
        }
    }
    shift = MBRandMod(3) + 1;
    for (grp = grpTbl, j = 0; j < MBPlayerTurnNum; j++, grp++) {
        grp->destGrp = (j + shift) % MBPlayerTurnNum;
        grp->destMasuId = grpTbl[grp->destGrp].masuId;
    }
    for (masu = masuTbl, j = 0; j < MBPlayerTurnNum; j++, masu++) {
        masu->masuId = grpTbl[j].masuId;
        masu->type = MBMasuTypeGet(masu->masuId);
        masu->model = MBCapsuleModelCreate(&work->objWork, 0x100018, NULL, 0, 0, 0);
        MBModelMasuHookSet(masu->model, masu->masuId);
        MBModelDispSet(masu->model, FALSE);
        MBMotionSpeedSet(masu->model, 0.0f);
        HuPrcVSleep();
    }
    for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
        swap->playerNo = i;
        swap->unk4[0] = EventGrpGet(i);
        swap->unk4[1] = GwPlayer[i].masuId;
        swap->unk10 = MBCapsuleCullPlayerCheck(i);
        for (grp = grpTbl, j = 0; j < MBPlayerTurnNum; j++, grp++) {
            if (grp->grpNo == swap->unk4[0]) {
                break;
            }
        }
        swap->masuId = grp->destMasuId;
        MBPlayerPosGet(i, &swap->dstPos);
        swap->masuPos = swap->dstPos;
        swap->masuPos.y += 1000.0f;
        MBMasuPosGet(swap->unk4[1], &masuPos);
        PSVECSubtract(&swap->dstPos, &masuPos, &ofs);
        PSVECScale(&ofs, &ofs, 3.0f);
        PSVECAdd(&swap->masuPos, &ofs, &swap->ctrlPos);
        MBPlayerCommonMotionCreate(i, 4);
        MBPlayerCommonMotionCreate(i, 11);
        HuPrcVSleep();
    }
    MBCapsuleModelMotionSet(model0, 0, 11, 12, 0, 0x40000001, 1, 1);
    MBAudFXPlay(0x43F);
    for (masu = masuTbl, j = 0; j < MBPlayerTurnNum; j++, masu++) {
        MBMasuTypeSet(masu->masuId, 0);
        MBModelDispSet(masu->model, TRUE);
        MBMotionSpeedSet(masu->model, 1.0f);
    }
    for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
        if (swap->unk10) {
            MBPlayerPosFixSnapSet(swap->playerNo, FALSE);
            MBPlayerMotionSet(swap->playerNo, 4, 0);
        }
    }
    for (masuNo = 0; (u32)masuNo < 60; masuNo++) {
        t = masuNo / 60.0f;
        for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
            omVibrate(i, 20, 7, 3);
            if (swap->unk10) {
                MBCapsuleBezierGetV(&swap->dstPos, &swap->masuPos, &swap->ctrlPos, &swap->pos,
                                    sin(M_PI * (90.0f * t) / 180.0));
                MBPlayerPosSetV(swap->playerNo, &swap->pos);
            }
        }
        HuPrcVSleep();
    }
    MBWipeDissolveFadeOut();
    for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
        MBPlayerDispSet(swap->playerNo, FALSE);
    }
    for (masu = masuTbl, j = 0; j < MBPlayerTurnNum; j++, masu++) {
        MBMasuTypeSet(masu->masuId, masu->type);
        MBModelDispSet(masu->model, FALSE);
    }
    for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
        if (swap->playerNo == playerNo) {
            break;
        }
    }
    destMasu = swap->masuId;
    MBMasuPosGet(swap->unk4[1], &masuPos);
    MBModelPosGet(model0, &pos);
    PSVECSubtract(&pos, &masuPos, &ofs);
    MBMasuPosGet(swap->masuId, &masuPos);
    PSVECAdd(&masuPos, &ofs, &pos);
    MBModelPosSetV(model0, &pos);
    MBModelDispSet(model0, FALSE);
    MBModelPosSetV(model1, &pos);
    MBModelDispSet(model1, FALSE);
    MBMotionSet(model0, 1, 0x40000001);
    for (masuNo = 1; masuNo < MBMasuNumGet(); masuNo++) {
        if (destMasu == masuNo) {
            continue;
        }
        for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
            if (swap->masuId == masuNo) {
                break;
            }
        }
        if (i >= MBPlayerNum) {
            continue;
        }
        MBMasuPosGet(masuNo, &masuPos);
        ofs.x = ofs.z = 0.0f;
        ofs.y = 100.0f;
        MBCameraMasuViewSet(masuNo, NULL, &ofs, -1.0f, -1.0f, -1);
        MBCameraMotionWait();
        for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
            if (swap->masuId == masuNo) {
                swap->time = swap->unk18 = 0;
                swap->waitTime = MBRandMod(60);
                swap->state = 0;
                for (grp = grpTbl, j = 0; j < MBPlayerTurnNum; j++, grp++) {
                    if (grp->grpNo == EventGrpGet(i)) {
                        break;
                    }
                }
                grp = &grpTbl[grp->destGrp];
                MBMasuPosGet(grp->masuId, &masuPos);
                if (i == MBPlayerGrpFindPlayer(EventGrpGet(i), 0)) {
                    swap->offset = grp->offset[0];
                } else {
                    swap->offset = grp->offset[1];
                }
                PSVECAdd(&masuPos, &swap->offset, &swap->pos);
                swap->masuPos = swap->pos;
                swap->dstPos = swap->pos;
                swap->dstPos.y += 1000.0f;
            }
        }
        MBWipeDissolveFadeIn();
        do {
            doneF = TRUE;
            for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
                if (swap->masuId == masuNo) {
                    if (!MiniKoopaPlayerSwap((s32)work, swap)) {
                        doneF = FALSE;
                    }
                }
            }
            HuPrcVSleep();
        } while (!doneF);
        HuPrcSleep(60);
        MBWipeDissolveFadeOut();
        for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
            if (swap->masuId == masuNo) {
                MBPlayerMotionSet(swap->playerNo, 1, 0x40000001);
            }
        }
    }
    MBModelDispSet(model0, TRUE);
    MBModelDispSet(model1, TRUE);
    masuNo = destMasu;
    MBMasuPosGet(masuNo, &masuPos);
    ofs.x = ofs.z = 0.0f;
    ofs.y = 100.0f;
    MBCameraMasuViewSet(masuNo, NULL, &ofs, -1.0f, -1.0f, -1);
    MBCameraMotionWait();
    for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
        if (swap->masuId == masuNo) {
            swap->time = swap->unk18 = 0;
            swap->waitTime = MBRandMod(60);
            swap->state = 0;
            for (grp = grpTbl, j = 0; j < MBPlayerTurnNum; j++, grp++) {
                if (grp->grpNo == EventGrpGet(i)) {
                    break;
                }
            }
            grp = &grpTbl[grp->destGrp];
            MBMasuPosGet(grp->masuId, &masuPos);
            if (i == MBPlayerGrpFindPlayer(EventGrpGet(i), 0)) {
                swap->offset = grp->offset[0];
            } else {
                swap->offset = grp->offset[1];
            }
            PSVECAdd(&masuPos, &swap->offset, &swap->pos);
            swap->masuPos = swap->pos;
            swap->dstPos = swap->pos;
            swap->dstPos.y += 1000.0f;
        }
    }
    MBWipeDissolveFadeIn();
    do {
        doneF = TRUE;
        for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
            if (swap->masuId == masuNo) {
                if (!MiniKoopaPlayerSwap((s32)work, swap)) {
                    doneF = FALSE;
                }
            }
        }
        HuPrcVSleep();
    } while (!doneF);
    HuPrcSleep(60);
    for (swap = swapTbl, i = 0; i < MBPlayerNum; i++, swap++) {
        if (swap->masuId == masuNo) {
            MBPlayerMotionShiftSet(swap->playerNo, 1, 0.0f, 8.0f, 0x40000001);
        }
    }
}

static void MiniKoopaCapsuleSwapEvent(CAPWORK *work)
{
    /* Unused in this build: ring layout (angle, radius) per capsule count. */
    static float ringPosTbl[8][2] = {
        { 0.0f, 0.0f }, { 270.0f, 100.0f }, { 180.0f, 100.0f }, { 150.0f, 100.0f },
        { 120.0f, 100.0f }, { 90.0f, 100.0f }, { 60.0f, 100.0f }, { 30.0f, 100.0f },
    };
    s32 a;
    s32 r;
    s32 playerNo = work->playerNo;
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 model0 = work->eventModel[0];
    s32 model1 = work->eventModel[1];
    s32 grpPlayer[4];
    s32 capNum[4];
    MKROTELEM elemTbl[20];
    MKROTELEM *elem;
    OMOBJ *obj;
    u32 statusFile;
    s32 i;
    s32 j;
    s32 k;
    s32 num;
    s32 total;
    s32 tmpNo;
    s32 seNo;
    HuVec2f sprPos;
    MKROTELEM tmpElem;
    float t;

    MBAudFXPlay(0x35D);
    MBCapsuleModelMotionSet(model0, 0, 6, 1, 0, 0x40000001, 1, 1);
    if (MBPlayerTurnNum == 2) {
        if (GWTeamFGet()) {
            MBWinCreate(1, 0x190018, 0x15);
        } else {
            MBWinCreate(1, 0x190019, 0x15);
        }
    } else {
        MBWinCreate(1, 0x190017, 0x15);
    }
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    MBCapsuleStatusDispSetAll(TRUE, TRUE);
    MBCapsuleModelMotionSet(model0, 0, 13, 14, 0, 0x40000001, 1, 1);
    HuPrcSleep(30);
    for (i = 0, total = 0; i < MBPlayerTurnNum; i++) {
        grpPlayer[i] = MBPlayerGrpPlayerGet(i);
        capNum[i] = MBPlayerCapsuleNumGet(grpPlayer[i]);
        total += capNum[i];
    }
    memset(elemTbl, 0, sizeof(elemTbl));
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, MiniKoopaCapsuleRot);
    obj->data = elemTbl;
    obj->work[0] = total;
    obj->work[1] = 0;
    obj->work[3] = 0;
    obj->rot.x = obj->rot.y = obj->rot.z = obj->scale.z = 0.0f;
    obj->scale.x = 150.0f;
    statusFile = MBStatusFileGet(EventGrpGet(grpPlayer[0]), 14);
    elem = elemTbl;
    num = 0;
    for (j = MBPlayerCapsuleMaxGet() - 1; j >= 0; j--) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (MBPlayerCapsuleGet(grpPlayer[i], j) == -1) {
                continue;
            }
            elem->capsule = MBPlayerCapsuleGet(grpPlayer[i], j);
            MBPlayerCapsuleRemove(grpPlayer[i], j);
            elem->activeF = TRUE;
            elem->owner = i;
            elem->angleOfs = (360 / total) * num;
            elem->sprPos = MBCapsuleSprCreate(&work->objWork, statusFile, 0, MBCapsuleColorGet(elem->capsule));
            elem->trailNum = 6.0f * (20.0f / total);
            if (elem->trailNum > 6) {
                elem->trailNum = 6;
            } else if (elem->trailNum < 1) {
                elem->trailNum = 1;
            }
            for (k = 0; k < elem->trailNum; k++) {
                elem->sprId[k] = MBCapsuleSprCreate(&work->objWork, statusFile, k + 1, MBCapsuleColorGet(elem->capsule));
                espTPLvlSet(elem->sprId[k], 0.5f - (0.5f / elem->trailNum) * k);
                elem->trailF[k] = TRUE;
            }
            elem->center.x = 288.0f;
            elem->center.y = 240.0f;
            MBStatusSprPosGet(EventGrpGet(grpPlayer[i]), j + 14, &sprPos);
            elem->startPos.x = sprPos.x;
            elem->startPos.y = sprPos.y;
            elem->prevPos = elem->startPos;
            for (k = 0; k < elem->trailNum; k++) {
                elem->trail[k] = elem->startPos;
            }
            for (k = 0; (u32)k < 9; k++) {
                t = k / 9.0f;
                MBCapsuleVecChase(t, &elem->startPos, &elem->tmpPos, &elem->curPos);
                espPosSet(elem->sprPos, elem->curPos.x, elem->curPos.y);
                HuPrcVSleep();
            }
            elem->sprPosF = TRUE;
            num++;
            elem++;
        }
    }
    seNo = MBAudFXPlay(0x440);
    obj->work[1] = 1;
    HuPrcSleep(60);
    for (j = 1; (u32)j <= 180; j++) {
        t = j / 180.0f;
        obj->rot.x = 90.0 * sin(M_PI * (360.0f * t) / 180.0) * sin(M_PI * (180.0f * t) / 180.0);
        obj->rot.y = 90.0 * sin(M_PI * (180.0f * t) / 180.0);
        HuPrcVSleep();
    }
    obj->work[1] = 0;
    if (seNo >= 0) {
        MBAudFXStop(seNo);
    }
    seNo = -1;
    for (j = 1; (u32)j <= 30; j++) {
        t = j / 30.0f;
        obj->scale.x = 150.0 * cos(M_PI * (90.0f * t) / 180.0);
        HuPrcVSleep();
    }
    MBCapsulePlayerIdleWait(model0, 13, 1, 0x40000001, 0);
    for (j = 0; j < MBPlayerTurnNum * 10; j++) {
        a = j % MBPlayerTurnNum;
        r = MBRandMod(MBPlayerTurnNum);
        tmpNo = grpPlayer[a];
        grpPlayer[a] = grpPlayer[r];
        grpPlayer[r] = tmpNo;
    }
    for (j = 0; j < MBPlayerTurnNum - 1; j++) {
        for (k = j + 1; k < MBPlayerTurnNum; k++) {
            if (GwPlayer[grpPlayer[j]].level < GwPlayer[grpPlayer[k]].level) {
                tmpNo = grpPlayer[j];
                grpPlayer[j] = grpPlayer[k];
                grpPlayer[k] = tmpNo;
            }
        }
    }
    for (j = 0; j < total * 10; j++) {
        a = j % total;
        r = MBRandMod(total);
        tmpElem = elemTbl[a];
        elemTbl[a] = elemTbl[r];
        elemTbl[r] = tmpElem;
    }
    for (elem = elemTbl, j = 0; j < total; j++, elem++) {
        i = j % MBPlayerTurnNum;
        MBStatusSprPosGet(EventGrpGet(grpPlayer[i]), MBPlayerCapsuleNumGet(grpPlayer[i]) + 14, &sprPos);
        elem->startPos.x = sprPos.x;
        elem->startPos.y = sprPos.y;
        elem->sprPosF = FALSE;
        for (k = 0; (u32)k < 9; k++) {
            t = k / 9.0f;
            MBCapsuleVecChase(t, &elem->tmpPos, &elem->startPos, &elem->curPos);
            espPosSet(elem->sprPos, elem->curPos.x, elem->curPos.y);
            HuPrcVSleep();
        }
        if (MBCapsuleSpecialCheck(elem->capsule)) {
            elem->capsule = MBCapsuleCharSpecialGet(GwPlayer[grpPlayer[i]].charNo);
        }
        espDispOff(elem->sprPos);
        MBPlayerCapsuleAdd(grpPlayer[i], elem->capsule);
        elem->trailF[0] = FALSE;
    }
    HuPrcSleep(6);
    for (j = 0; j < MBPlayerTurnNum; j++) {
        MBCapsuleSpecialReplace(MBPlayerGrpPlayerGet(j));
    }
    obj->work[3] = 1;
}

static void MiniKoopaCoinEqualEvent(CAPWORK *work)
{
    s32 playerNo = work->playerNo;
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 model0 = work->eventModel[0];
    s32 model1 = work->eventModel[1];
    s32 grpPlayer[4];
    s32 coinBase[4];
    s32 coinLeft[4];
    BOOL cullF[4];
    Vec posTbl[4][2];
    s32 total;
    s32 i;
    s32 j;
    s32 otherNo;

    work->coinManObj = MBCapsuleCoinManCreate();
    for (i = 0, total = 0; i < MBPlayerTurnNum; i++) {
        grpPlayer[i] = MBPlayerGrpPlayerGet(i);
        coinLeft[i] = coinBase[i] = MBPlayerCoinGet(grpPlayer[i]);
        total += coinBase[i];
        MBPlayerPosGet(grpPlayer[i], &posTbl[i][0]);
        posTbl[i][1] = posTbl[i][0];
        posTbl[i][0].y += 100.0f;
        posTbl[i][1].y += 1000.0f;
        cullF[i] = MBCapsuleCullPlayerCheck(grpPlayer[i]);
    }
    for (j = 0; j < MBPlayerNum; j++) {
        MBPlayerCommonMotionCreate(j, 9);
        MBPlayerCommonMotionCreate(j, 10);
    }
    MBAudFXPlay(0x35D);
    MBCapsuleModelMotionSet(model0, 0, 6, 1, 0, 0x40000001, 1, 1);
    if (MBPlayerTurnNum == 2) {
        if (GWTeamFGet()) {
            MBWinCreate(1, 0x19001B, 0x15);
        } else {
            MBWinCreate(1, 0x19001C, 0x15);
        }
    } else {
        MBWinCreate(1, 0x19001A, 0x15);
    }
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    MBCapsuleStatusDispSetAll(TRUE, TRUE);
    MBCapsuleModelMotionSet(model0, 0, 11, 12, 0, 0x40000001, 1, 1);
    HuPrcSleep(30);
    do {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (coinLeft[i] > 0) {
                if (cullF[i]) {
                    if (MBCapsuleCoinManAdd(work->coinManObj, &posTbl[i][0], &posTbl[i][1], -1, TRUE) != 0) {
                        MBAudFXPlay(3);
                        MBPlayerCoinAdd(grpPlayer[i], -1);
                        coinLeft[i]--;
                    }
                } else {
                    MBAudFXPlay(3);
                    MBPlayerCoinAdd(grpPlayer[i], -1);
                    coinLeft[i]--;
                }
            }
        }
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (coinLeft[i] > 0) {
                break;
            }
        }
        HuPrcVSleep();
    } while (i < MBPlayerTurnNum);
    while (MBCapsuleCoinManNumGet(work->coinManObj) != 0) {
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        coinLeft[i] = total / MBPlayerTurnNum;
    }
    do {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (coinLeft[i] > 0) {
                if (cullF[i]) {
                    if (MBCapsuleCoinManAdd(work->coinManObj, &posTbl[i][1], &posTbl[i][0], grpPlayer[i], TRUE) != 0) {
                        coinLeft[i]--;
                    }
                } else {
                    MBPlayerCoinAdd(grpPlayer[i], 1);
                    coinLeft[i]--;
                }
            }
        }
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (coinLeft[i] > 0) {
                break;
            }
        }
        HuPrcVSleep();
    } while (i < MBPlayerTurnNum);
    while (MBCapsuleCoinManNumGet(work->coinManObj) != 0) {
        HuPrcVSleep();
    }
    MBCapsulePlayerIdleWait(model0, 11, 1, 0x40000001, 1);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (MBPlayerCoinGet(grpPlayer[i]) > coinBase[i]) {
            if (cullF[i]) {
                MBPlayerWinLoseVoicePlay(grpPlayer[i], 9, 0x201);
            }
            MBPlayerMotionShiftSet(grpPlayer[i], 9, 0.0f, 8.0f, 0);
            if ((otherNo = MBPlayerGrpPlayerGetOther(EventGrpGet(grpPlayer[i]))) >= 0) {
                if (cullF[i]) {
                    MBPlayerWinLoseVoicePlay(otherNo, 9, 0x201);
                }
                MBPlayerMotionShiftSet(otherNo, 9, 0.0f, 8.0f, 0);
            }
        }
        if (MBPlayerCoinGet(grpPlayer[i]) < coinBase[i]) {
            if (cullF[i]) {
                MBPlayerWinLoseVoicePlay(grpPlayer[i], 10, 0x207);
            }
            MBPlayerMotionShiftSet(grpPlayer[i], 10, 0.0f, 8.0f, 0);
            if ((otherNo = MBPlayerGrpPlayerGetOther(EventGrpGet(grpPlayer[i]))) >= 0) {
                if (cullF[i]) {
                    MBPlayerWinLoseVoicePlay(otherNo, 10, 0x207);
                }
                MBPlayerMotionShiftSet(otherNo, 10, 0.0f, 8.0f, 0);
            }
        }
    }
    HuPrcSleep(75);
    for (j = 0; j < MBPlayerNum; j++) {
        MBPlayerMotionShiftSet(j, 1, 0.0f, 8.0f, 0x40000001);
    }
    HuPrcSleep(12);
    for (j = 0; j < MBPlayerNum; j++) {
        MBPlayerCommonMotionKill(j, 9);
        MBPlayerCommonMotionKill(j, 10);
    }
}

static BOOL MiniKoopaPlayerSwap(s32 unused, MKPLAYERSWAP *work)
{
    float t;

    switch (work->state) {
        case 0:
            if (++work->time >= work->waitTime) {
                MBPlayerDispSet(work->playerNo, TRUE);
                MBPlayerPosFixSnapSet(work->playerNo, FALSE);
                MBPlayerPosSetV(work->playerNo, &work->dstPos);
                MBPlayerMotionSet(work->playerNo, 11, 0x40000001);
                work->time = 0;
                work->state++;
            }
            break;
        case 1:
            t = (float)++work->time / 60.0f;
            MBMasuPosGet(work->masuId, &work->masuPos);
            PSVECAdd(&work->masuPos, &work->offset, &work->masuPos);
            MBCapsuleVecChase(cos(M_PI * (90.0f * t) / 180.0), &work->masuPos, &work->dstPos, &work->pos);
            MBPlayerPosSetV(work->playerNo, &work->pos);
            if (t >= 1.0f) {
                MBPlayerPosFixSnapSet(work->playerNo, TRUE);
                GwPlayer[work->playerNo].masuId = work->masuId;
                omVibrate(work->playerNo, 20, 7, 3);
                work->time = 0;
                work->state++;
            }
            break;
        case 2:
            break;
    }
    if (work->state < 2) {
        return FALSE;
    }
    return TRUE;
}

static void MiniKoopaCapsuleRot(OMOBJ *obj)
{
    MKROTELEM *elem = obj->data;
    s32 num = obj->work[0];
    Mtx mtx;
    float ang;
    s32 i, j;

    if (MBKillCheck() || obj->work[3]) {
        obj->data = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (obj->work[1]) {
        if (obj->scale.z < 9.0f) {
            obj->scale.z += 0.2f;
        } else {
            obj->scale.z = 9.0f;
        }
    } else {
        if (obj->scale.z > 0.0f) {
            obj->scale.z -= 0.1f;
        } else {
            obj->scale.z = 0.0f;
        }
    }
    if ((obj->rot.z -= obj->scale.z) < 0.0f) {
        obj->rot.z += 360.0f;
    }
    PSMTXIdentity(mtx);
    mtxRot(mtx, obj->rot.x, obj->rot.y, 0.0f);
    for (i = 0; i < num; i++, elem++) {
        elem->prevPos = elem->curPos;
        ang = obj->rot.z + elem->angleOfs;
        elem->tmpPos.x = obj->scale.x * sin(M_PI * ang / 180.0);
        elem->tmpPos.y = obj->scale.x * cos(M_PI * ang / 180.0);
        PSMTXMultVec(mtx, &elem->tmpPos, &elem->tmpPos);
        PSVECAdd(&elem->tmpPos, &elem->center, &elem->tmpPos);
        elem->curPos = elem->tmpPos;
        if (elem->activeF) {
            if (elem->sprPosF) {
                espPosSet(elem->sprPos, elem->curPos.x, elem->curPos.y);
            }
            for (j = elem->trailNum - 1; j >= 1; j--) {
                elem->trail[j] = elem->trail[j - 1];
                elem->trailF[j] = elem->trailF[j - 1];
            }
            elem->trail[0] = elem->prevPos;
            for (j = 0; j < elem->trailNum; j++) {
                espPosSet(elem->sprId[j], elem->trail[j].x, elem->trail[j].y);
                if (!elem->trailF[j]) {
                    espDispOff(elem->sprId[j]);
                }
            }
        }
    }
}

void MBCapsuleDonkey(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    EVENTWORK *eventWork = &EventWork;
    s32 playerNo = work->playerNo;
    s32 otherNo = MBPlayerOtherGet(playerNo);
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    Vec masuPos;
    Vec pos;
    s32 model0;
    s32 model1;
    s32 model2;
    s32 soloF;
    s32 i;

    MBMasuPosGet(pathMasu, &masuPos);
    if (work->flags.mgReturnF) {
        MBPlayerCommonMotionCreate(playerNo, 5);
        MBPlayerCommonMotionCreate(playerNo, 9);
        MBPlayerCommonMotionCreate(playerNo, 10);
        if (otherNo >= 0) {
            MBPlayerCommonMotionCreate(otherNo, 5);
            MBPlayerCommonMotionCreate(otherNo, 9);
            MBPlayerCommonMotionCreate(otherNo, 10);
        }
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    MBCapsuleReadyWait(work);
    work->explodeEff = MBCapsuleExplodeEffCreate();
    work->coinEff = MBCapsuleCoinEffCreate();
    model0 = MBCapsuleModelCreate(&work->objWork, 0x110012, DonkeyMotFileTbl, 0, 2, 0);
    MBMotionSet(model0, 1, 0x40000001);
    MBModelDispSet(model0, FALSE);
    pos.x = 200.0f;
    pos.y = 80.0f;
    pos.z = 0.0f;
    MBCapsuleModelPosSet(&work->objWork, model0, pathMasu, &pos);
    model1 = MBCapsuleModelCreate(&work->objWork, 0x110021, NULL, 0, 2, 0);
    MBModelDispSet(model1, FALSE);
    MBModelLayerSet(model1, 3);
    MBCapsuleModelPosSet(&work->objWork, model1, masuId, NULL);
    model2 = MBCapsuleModelCreate(&work->objWork, 0x110022, NULL, 0, 2, 0);
    MBModelDispSet(model2, FALSE);
    pos.x = 200.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    MBCapsuleModelPosSet(&work->objWork, model2, pathMasu, &pos);
    work->eventModel[0] = model0;
    work->eventModel[1] = model1;
    work->eventModel[2] = model2;
    if (!work->flags.mgReturnF) {
        if (DonkeyMainEvent(work)) {
            if (eventWork->mode == 4) {
                soloF = FALSE;
            } else {
                soloF = TRUE;
            }
            if ((EventAllComCheck() && !GWMgComDispGet()) || MBMgCallListHeightGet(7, soloF) <= 0) {
                if (eventWork->mode == 4) {
                    for (i = 0; i < MBPlayerNum; i++) {
                        MBMgCoinResultSet(i, MBRandMod(10));
                    }
                } else {
                    for (i = 0; i < MBPlayerNum; i++) {
                        if (MBRandFloat() > 0.3f) {
                            MBMgCoinResultSet(i, 10);
                        }
                    }
                }
                MBWipeFadeOut();
                DonkeyMgReturnEvent(work);
            } else {
                MBWinCreate(1, 0x1C0001, 0);
                MBTopWinWait();
                MBCapsulePlayerMotShiftSet(model0, 10, 0, 1);
                EventGroupSetup(FALSE);
                MBMgCallDonkey(soloF);
            }
        }
    } else {
        MBMusPlay(0, 0x14, 0x7F, 0);
        DonkeyMgReturnEvent(work);
    }
    DonkeyMgExitEvent(work);
    HuPrcEnd();
}

void MBCapsuleDonkeyDestroy(void) {}

static BOOL DonkeyMainEvent(CAPWORK *work)
{
    static DONKEYGAMETYPEENT gameTypeTbl[4][6] = {
        { { 0, 0 }, { 3, 10 }, { 2, 15 }, { 1, 15 }, { 4, 80 }, { -1, 0 } },
        { { 0, 15 }, { 3, 15 }, { 2, 20 }, { 1, 20 }, { 4, 50 }, { -1, 0 } },
        { { 0, 40 }, { 3, 20 }, { 2, 30 }, { 1, 30 }, { 4, 10 }, { -1, 0 } },
        { { 0, 70 }, { 3, 20 }, { 2, 10 }, { 1, 10 }, { 4, 0 }, { -1, 0 } },
    };
    static DONKEYGAMETYPEENT gameTypeMesTbl[4] = {
        { 0x1C000A, 0 }, { 0x1C000B, 3 }, { 0x1C000C, 2 }, { 0x1C000D, 1 },
    };
    static Vec gameTypePos[6] = {
        { 415.0f, 160.0f, -32.0f }, { 288.0f, 192.0f, 640.0f }, { 415.0f, 160.0f, 32.0f },
        { 288.0f, 288.0f, -640.0f }, { 415.0f, 160.0f, 32.0f }, { 288.0f, 240.0f, -640.0f },
    };
    EVENTWORK *eventWork = &EventWork;
    s32 playerNo;
    s32 otherNo;
    s32 masuId;
    s32 pathMasu;
    s32 model0;
    s32 model1;
    s32 model2;
    BOOL soloF = FALSE;
    s32 listNum;
    s32 sum;
    s32 type;
    s32 level;
    s32 banana;
    s32 i;
    s32 j;
    float r;
    DONKEYGAMETYPEENT list[6];
    Vec posA;
    Vec posB;
    Vec masuPos;
    Vec rot;
    Vec pos;
    DONKEYGAMETYPEENT swap;
    char buf[8];

    MBMusFadeOutSpeed(0, 1000);
    playerNo = work->playerNo;
    otherNo = MBPlayerOtherGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    model0 = work->eventModel[0];
    model1 = work->eventModel[1];
    model2 = work->eventModel[2];
    omVibrate(playerNo, 20, 4, 4);
    MBPlayerCommonMotionCreate(playerNo, 20);
    if (otherNo >= 0) {
        MBPlayerCommonMotionCreate(otherNo, 20);
    }
    MBPlayerRotateStart(playerNo, 0, 15);
    if (otherNo >= 0) {
        MBPlayerRotateStart(otherNo, 0, 15);
    }
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 20, 0.0f, 8.0f, 0);
    if (otherNo >= 0) {
        MBPlayerMotionShiftSet(otherNo, 20, 0.0f, 8.0f, 0);
    }
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    MBMusJinglePlay(0x62);
    pos.x = pos.z = 0.0f;
    pos.y = 100.0f;
    MBCameraMasuViewSet(masuId, NULL, &pos, 1500.0f, -1.0f, 60);
    MBCameraMotionWait();
    if (otherNo >= 0) {
        MBPlayerPosGet(playerNo, &posA);
        MBMasuPosGet(masuId, &masuPos);
        PSVECSubtract(&posA, &masuPos, &posA);
        MBPlayerPosGet(otherNo, &posB);
        MBMasuPosGet(masuId, &masuPos);
        PSVECSubtract(&posB, &masuPos, &posB);
        PSVECAdd(&posA, &posB, &pos);
        PSVECScale(&pos, &pos, 0.5f);
        MBCapsuleModelPosSet(&work->objWork, model1, masuId, &pos);
    }
    DonkeyPlayerEnter(playerNo, otherNo, model1);
    MBWipeSpecialFadeInCreate(4, 30);
    MBStatusDispForceSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    MBModelDispSet(model1, FALSE);
    MBModelDispSet(model0, TRUE);
    MBModelRotSet(model0, 0.0f, -45.0f, 0.0f);
    MBModelDispSet(model2, TRUE);
    pos.x = pos.z = 0.0f;
    pos.y = 100.0f;
    rot.x = -10.0f;
    rot.y = rot.z = 0.0f;
    MBCameraMasuViewSet(pathMasu, &rot, &pos, 1500.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeSpecialFadeOutCreate(4, 30);
    if (otherNo < 0) {
        pos.x = -200.0f;
        pos.y = pos.z = 0.0f;
        DonkeyPlayerExit(playerNo, pathMasu, FALSE, &pos);
    } else {
        pos.x = -200.0f;
        pos.y = pos.z = 0.0f;
        DonkeyPlayerExit(playerNo, pathMasu, FALSE, &pos);
        pos.x = -100.0f;
        pos.y = 0.0f;
        pos.z = -100.0f;
        DonkeyPlayerExit(otherNo, pathMasu, FALSE, &pos);
    }
    MBPlayerRotateStart(playerNo, 30, 15);
    if (otherNo >= 0) {
        MBPlayerRotateStart(otherNo, 30, 15);
    }
    if (GWPartyGet() != FALSE) {
        MBAudFXPlay(0x32D);
        MBCapsulePlayerMotShiftSet(model0, 6, 0, 1);
        HuPrcSleep(12);
        MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        MBMusPlay(0, 0x14, 0x7F, 0);
        MBAudFXPlay(0x348);
        MBWinCreate(1, 0x1C0000, 0);
        MBTopWinWait();
    } else {
        MBMusPlay(0, 0x14, 0x7F, 0);
    }
    if (GWPartyGet() == FALSE || GWBoardNoGet() == 4) {
        soloF = TRUE;
    }
    level = GwPlayer[playerNo].level;
    for (i = 0, listNum = 0, sum = 0; i < 5; i++) {
        if (gameTypeTbl[level][i].weight <= 0) {
            continue;
        }
        if (soloF && gameTypeTbl[level][i].type == 0) {
            continue;
        }
        if (GWPartyGet() == FALSE && gameTypeTbl[level][i].type == 4) {
            continue;
        }
        if (GWPartyGet() != FALSE && gameTypeTbl[level][i].type == 1) {
            continue;
        }
        list[listNum].type = gameTypeTbl[level][i].type;
        list[listNum].weight = gameTypeTbl[level][i].weight;
        sum += list[listNum].weight;
        listNum++;
    }
    for (i = 0; i < listNum - 1; i++) {
        for (j = i + 1; j < listNum; j++) {
            if (list[i].weight < list[j].weight) {
                swap.type = list[i].type;
                swap.weight = list[i].weight;
                list[i].type = list[j].type;
                list[i].weight = list[j].weight;
                list[j].type = swap.type;
                list[j].weight = swap.weight;
            }
        }
    }
    r = sum * MBRandFloat();
    for (i = 0; i < listNum; i++) {
    }
    for (i = 0, sum = 0; i < listNum; i++) {
        sum += list[i].weight;
        if (r < sum) {
            break;
        }
    }
    type = list[i].type;
    if (soloF && type == 0) {
        type = 3;
    }
    if (type == 4 && MBPlayerNum < 4) {
        type = 2;
    }
    MBAudFXPlay(0x32E);
    MBCapsuleModelMotionSet(model0, 0, 8, 1, 0, 0x40000001, 1, 1);
    HuPrcSleep(24);
    if (type != 4) {
        DonkeyGameTypeCreate(MBBoardDataNumGet(0x8009E), 6, 6, (Vec *)&gameTypePos[4], (Vec *)&gameTypePos[5]);
    } else {
        DonkeyGameTypeCreate(MBBoardDataNumGet(0x8009F), 6, 6, (Vec *)&gameTypePos[4], (Vec *)&gameTypePos[5]);
    }
    HuPrcSleep(330);
    memset(eventWork, 0, sizeof(EVENTWORK));
    if (type != 4) {
        MBAudFXPlay(0x348);
        if (GWPartyGet() != FALSE) {
            MBWinCreate(1, 0x1C0004, 0);
        } else {
            MBWinCreate(1, 0x1C0005, 0);
        }
        MBTopWinWait();
        MBWinCreate(1, 0x1C0006, 0);
        MBTopWinWait();
        MBAudFXPlay(0x32E);
        MBCapsuleModelMotionSet(model0, 0, 8, 1, 0, 0x40000001, 1, 1);
        HuPrcSleep(30);
        DonkeyBonusMain(type, soloF, !EventSoloCheck());
        MBAudFXPlay(0x348);
        MBWinCreate(1, 0x1C0007, 0);
        for (i = 0; i < 3; i++) {
            if (type == gameTypeMesTbl[i].weight) {
                break;
            }
        }
        MBTopWinInsertMesSet(gameTypeMesTbl[i].type, 0);
        MBTopWinWait();
        eventWork->playerNum = 1;
        if (GWTeamFGet()) {
            MBWinCreate(1, 0x1C0003, 0);
            MBTopWinWait();
            eventWork->unk0 = EventCharSelect(EventGrpGet(playerNo));
        } else {
            eventWork->unk0 = playerNo;
        }
        eventWork->playerNo[0] = eventWork->unk0;
        eventWork->mode = type;
        switch (type) {
            case 0:
                eventWork->unk34[0] = 1;
                eventWork->unk34[1] = 0;
                break;
            case 3:
                eventWork->unk34[0] = 30;
                eventWork->unk34[1] = 0;
                break;
            case 2:
                eventWork->unk34[0] = 20;
                eventWork->unk34[1] = 0;
                break;
            case 1:
                eventWork->unk34[0] = 10;
                eventWork->unk34[1] = 0;
                break;
        }
    } else {
        r = MBRandFloat() * 100.0f;
        if (r < 50.0f) {
            banana = 1;
        } else if (r < 90.0f) {
            banana = 2;
        } else {
            banana = 3;
        }
        MBAudFXPlay(0x348);
        MBWinCreate(1, 0x1C000E, 0);
        MBTopWinWait();
        MBWinCreate(1, 0x1C000F, 0);
        MBTopWinWait();
        MBAudFXPlay(0x32E);
        MBCapsuleModelMotionSet(model0, 0, 8, 1, 0, 0x40000001, 1, 1);
        HuPrcSleep(30);
        DonkeyBananaDispMain(banana - 1);
        MBAudFXPlay(0x348);
        MBWinCreate(1, 0x1C0010, 0);
        sprintf(buf, "%d", banana);
        MBTopWinInsertMesSet((u32)buf, 0);
        MBTopWinWait();
        if (!EventTeamPairCheck()) {
            eventWork->unk0 = playerNo;
            eventWork->playerNum = 4;
            if (GWTeamFGet()) {
                MBWinCreate(1, 0x1C0003, 0);
                MBTopWinWait();
                EventCharSelectMulti(&eventWork->playerNo[0]);
                for (i = 0; i < MBPlayerTurnNum; i++) {
                    if (eventWork->playerNo[i] == playerNo) {
                        break;
                    }
                }
                if (i < MBPlayerTurnNum) {
                    eventWork->unk0 = playerNo;
                } else {
                    eventWork->unk0 = otherNo;
                }
            } else {
                for (i = 0; i < MBPlayerNum; i++) {
                    eventWork->playerNo[i] = i;
                }
            }
            eventWork->mode = type;
            eventWork->unk34[0] = banana;
            eventWork->unk34[1] = 0;
        } else {
            eventWork->unk0 = playerNo;
            eventWork->playerNum = MBPlayerNum;
            for (i = 0; i < MBPlayerNum; i++) {
                eventWork->playerNo[i] = i;
            }
            eventWork->mode = type;
            eventWork->unk34[0] = banana;
            eventWork->unk34[1] = 0;
        }
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (!_CheckFlag(0x10010)) {
            GwPlayer[i].mgCoinBonus = 0;
        }
    }
    MBPlayerCommonMotionKill(playerNo, 20);
    if (otherNo >= 0) {
        MBPlayerCommonMotionKill(otherNo, 20);
    }
    return TRUE;
}

static void DonkeyMgReturnEvent(CAPWORK *work)
{
    static DONKEYGAMETYPEENT gameTypeMesTbl[4] = {
        { 0x1C000A, 0 }, { 0x1C000B, 3 }, { 0x1C000C, 2 }, { 0x1C000D, 1 },
    };
    EVENTWORK *eventWork = &EventWork;
    BOOL starF = FALSE;
    s32 playerNo;
    s32 otherNo;
    s32 masuId;
    s32 pathMasu;
    s32 model0;
    s32 model1;
    s32 model2;
    int coinNum[8];
    int hitF[8];
    int splitF[8];
    s32 i;
    s32 j;
    Vec pos;
    Vec masuPos;
    Vec rot;
    Vec ofs;
    char buf[8];

    MBStatusDispForceSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    playerNo = work->playerNo;
    otherNo = MBPlayerOtherGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    model0 = work->eventModel[0];
    model1 = work->eventModel[1];
    model2 = work->eventModel[2];
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    MBModelDispSet(model0, TRUE);
    MBModelRotSet(model0, 0.0f, -45.0f, 0.0f);
    MBModelDispSet(model2, TRUE);
    ofs.x = ofs.z = 0.0f;
    ofs.y = 100.0f;
    rot.x = -10.0f;
    rot.y = rot.z = 0.0f;
    MBCameraMasuViewSet(pathMasu, &rot, &ofs, 1500.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBCameraPush();
    MBMasuPosGet(pathMasu, &masuPos);
    pos.x = -200.0f + masuPos.x;
    pos.y = masuPos.y;
    pos.z = masuPos.z;
    if (otherNo < 0) {
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 30.0f, 0.0f);
        MBPlayerDispSet(playerNo, TRUE);
        MBPlayerMotionSet(playerNo, 1, 0x40000001);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
    } else {
        MBMasuPosGet(pathMasu, &masuPos);
        pos.x = -200.0f + masuPos.x;
        pos.y = masuPos.y;
        pos.z = masuPos.z;
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 30.0f, 0.0f);
        MBPlayerDispSet(playerNo, TRUE);
        MBPlayerMotionSet(playerNo, 1, 0x40000001);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        pos.x = -100.0f + masuPos.x;
        pos.y = masuPos.y;
        pos.z = -100.0f + masuPos.z;
        MBPlayerPosSetV(otherNo, &pos);
        MBPlayerRotSet(otherNo, 0.0f, 30.0f, 0.0f);
        MBPlayerDispSet(otherNo, TRUE);
        MBPlayerMotionSet(otherNo, 1, 0x40000001);
        MBPlayerPosFixSnapSet(otherNo, FALSE);
    }
    MBWipeFadeIn();
    if (eventWork->mode != 4) {
        if (MBMgCoinResultGet(eventWork->unk0) > 0) {
            MBAudFXPlay(0x347);
            MBWinCreate(1, 0x1C0008, 0);
            for (i = 0; i < 3; i++) {
                if (eventWork->mode == gameTypeMesTbl[i].weight) {
                    break;
                }
            }
            MBTopWinInsertMesSet(gameTypeMesTbl[i].type, 0);
            MBTopWinWait();
            MBStatusDispSetAll(TRUE);
            MBAudFXPlay(0x32D);
            MBCapsulePlayerMotShiftSet(model0, 6, 0, 1);
            switch (eventWork->mode) {
                case 0:
                    MBPlayerRotateStart(playerNo, 0, 15);
                    if (otherNo >= 0) {
                        MBPlayerRotateStart(otherNo, 0, 15);
                    }
                    HuPrcSleep(15);
                    if (!GWTeamFGet()) {
                        MBStarGetExec(playerNo);
                    } else {
                        MBStarGetTeamExec(EventGrpGet(playerNo));
                    }
                    starF = TRUE;
                    break;
                case 1:
                case 2:
                case 3:
                    EventCoinAddExec(eventWork->unk0, eventWork->unk34[0]);
                    EventWinVoicePlay(EventGrpGet(playerNo), TRUE);
                    break;
                default:
                    break;
            }
            MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        } else {
            MBAudFXPlay(0x349);
            MBWinCreate(1, 0x1C0009, 0);
            MBTopWinWait();
            MBAudFXPlay(0x32F);
            MBMotionShiftSet(model0, 7, 0.0f, 8.0f, 0);
            EventLoseVoicePlay(EventGrpGet(playerNo), TRUE);
            HuPrcSleep(30);
            while (!MBMotionEndCheck(model0)) {
                HuPrcVSleep();
            }
            HuPrcSleep(30);
            MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        }
    } else {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            coinNum[i] = hitF[i] = 0;
            splitF[i] = 1;
        }
        for (j = 0; j < eventWork->playerNum; j++) {
            i = EventGrpGet(eventWork->playerNo[j]);
            coinNum[i] += eventWork->unk34[0] * MBMgCoinResultGet(eventWork->playerNo[j]);
        }
        hitF[EventGrpGet(eventWork->unk0)] = 1;
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (coinNum[i] > 0) {
                break;
            }
        }
        MBStatusDispSetAll(TRUE);
        if (i < MBPlayerTurnNum) {
            MBWinCreate(1, 0x1C0011, 0);
            sprintf(buf, "%d", eventWork->unk34[0]);
            MBTopWinInsertMesSet((u32)buf, 0);
            MBTopWinWait();
            MBAudFXPlay(0x32D);
            MBCapsulePlayerMotShiftSet(model0, 6, 0, 1);
            MBCoinAddAllExec(0, coinNum, hitF, 1, 0, 1, 1, splitF);
            if (coinNum[EventGrpGet(eventWork->unk0)] > 0) {
                EventWinVoicePlay(EventGrpGet(playerNo), TRUE);
            } else {
                EventLoseVoicePlay(EventGrpGet(playerNo), TRUE);
            }
        } else {
            MBAudFXPlay(0x349);
            MBWinCreate(1, 0x1C0009, 0);
            MBTopWinWait();
            MBAudFXPlay(0x32F);
            MBMotionShiftSet(model0, 7, 0.0f, 8.0f, 0);
            EventLoseVoicePlay(EventGrpGet(playerNo), TRUE);
            HuPrcSleep(30);
            while (!MBMotionEndCheck(model0)) {
                HuPrcVSleep();
            }
            HuPrcSleep(30);
            MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        }
    }
    if (starF) {
        MBCameraPop(60);
    } else {
        MBCameraPop(6);
    }
    MBCameraMotionWait();
}

static void DonkeyMgExitEvent(CAPWORK *work)
{
    s32 playerNo;
    s32 otherNo;
    s32 masuId;
    s32 pathMasu;
    s32 model0;
    s32 model1;
    s32 model2;
    Vec out[2];
    Vec masuPos;
    Vec pos;
    s16 grp[3];
    u32 i;
    s32 j;

    MBStatusDispSetAll(FALSE);
    playerNo = work->playerNo;
    otherNo = MBPlayerOtherGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    model0 = work->eventModel[0];
    model1 = work->eventModel[1];
    model2 = work->eventModel[2];
    MBAudFXPlay(0x32D);
    MBMotionShiftSet(model0, 8, 0.0f, 8.0f, 0);
    HuPrcSleep(24);
    MBAudFXPlay(0x348);
    MBWinCreate(1, 0x1C0002, 0);
    MBTopWinWait();
    MBAudFXPlay(0x32E);
    MBMotionShiftSet(model0, 10, 0.0f, 8.0f, 0);
    HuPrcSleep(18);
    pos.x = -200.0f;
    pos.y = pos.z = 0.0f;
    MBCapsuleModelPosSet(&work->objWork, model1, pathMasu, &pos);
    if (otherNo >= 0) {
        pos.x = -150.0f;
        pos.y = 0.0f;
        pos.z = -50.0f;
        MBCapsuleModelPosSet(&work->objWork, model1, pathMasu, &pos);
    }
    DonkeyPlayerEnter(playerNo, otherNo, model1);
    MBWipeSpecialFadeInCreate(4, 30);
    MBStatusDispForceSetAll(TRUE);
    MBModelDispSet(model0, FALSE);
    MBModelDispSet(model1, FALSE);
    MBModelDispSet(model2, FALSE);
    for (j = 0; j < MBPlayerNum; j++) {
        MBPlayerRotSet(j, 0.0f, 0.0f, 0.0f);
    }
    for (j = 0; j < MBPlayerNum; j++) {
        MBPlayerDispSet(j, TRUE);
    }
    MBPlayerDispSet(playerNo, FALSE);
    if (otherNo >= 0) {
        MBPlayerDispSet(otherNo, FALSE);
    }
    MBMasuPosGet(masuId, &masuPos);
    MBPlayerPosSetV(playerNo, &masuPos);
    MBCameraViewWarp(playerNo, 2);
    MBCameraMotionWait();
    pos.x = pos.z = 0.0f;
    pos.y = 75.0f;
    MBCameraMasuViewSet(masuId, 0, &pos, -1.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeSpecialFadeOutCreate(4, 45);
    MBMusFadeOutSpeed(0, 1000);
    if (otherNo < 0) {
        pos.x = pos.y = pos.z = 0.0f;
        DonkeyPlayerExit(playerNo, masuId, TRUE, &pos);
    } else {
        grp[0] = playerNo;
        grp[1] = otherNo;
        grp[2] = -1;
        MBPlayerPosFixCorner(masuId, grp, &out[0]);
        MBMasuPosGet(masuId, &masuPos);
        PSVECSubtract(&out[0], &masuPos, &pos);
        DonkeyPlayerExit(playerNo, masuId, TRUE, &pos);
        PSVECSubtract(&out[1], &masuPos, &pos);
        DonkeyPlayerExit(otherNo, masuId, TRUE, &pos);
    }
    MBCameraPlayerViewNextSet(playerNo, 0);
    MBCameraMotionWait();
    for (i = 0; i < 600; i++) {
        if (!MBMusCheck(0)) {
            break;
        }
        HuPrcVSleep();
    }
    if (MBMusCheck(0)) {
        MBMusFadeOut(0);
    }
}

static void DonkeyPlayerEnter(s32 playerNo, s32 otherNo, s32 model)
{
    s32 playerTbl[2];
    Vec modelPos;
    Vec diff;
    Vec out[2];
    Vec srcPos[2];
    Vec dstPos[2];
    s32 num;
    s32 i;
    u32 t;
    float f;

    playerTbl[0] = playerNo;
    playerTbl[1] = otherNo;
    if (playerTbl[1] < 0) {
        num = 1;
    } else {
        num = 2;
    }
    omVibrate(playerNo, 20, 4, 4);
    if (otherNo >= 0) {
        omVibrate(otherNo, 20, 4, 4);
    }
    MBAudFXPlay(0x43B);
    MBModelDispSet(model, TRUE);
    MBMotionTimeSet(model, 0.0f);
    HuPrcSleep(3);
    MBModelPosGet(model, &modelPos);
    for (i = 0; i < num; i++) {
        MBPlayerPosGet(playerTbl[i], &srcPos[i]);
        dstPos[i] = srcPos[i];
        dstPos[i].y += 150.0f;
    }
    for (i = 0; i < num; i++) {
        MBPlayerPosFixSnapSet(playerTbl[i], FALSE);
        MBPlayerMotionShiftSet(playerTbl[i], 4, 0.0f, 8.0f, 0);
    }
    for (t = 1; t <= 9; t++) {
        f = (s32)t / 9.0f;
        for (i = 0; i < num; i++) {
            MBCapsuleVecChase(sin(M_PI * (90.0f * f) / 180.0), &srcPos[i], &dstPos[i], &out[i]);
            MBPlayerPosSetV(playerTbl[i], &out[i]);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < num; i++) {
        MBPlayerMotionSpeedSet(playerTbl[i], 0.0f);
        srcPos[i] = dstPos[i];
        if (num == 1) {
            dstPos[i].x += (-0.5f + MBRandFloat()) * 500.0f;
            dstPos[i].z += (-0.5f + MBRandFloat()) * 500.0f;
        } else {
            PSVECSubtract(&dstPos[i], &modelPos, &diff);
            if (diff.x < 0.0f) {
                dstPos[i].x -= MBRandFloat() * 250.0f;
            } else if (diff.x > 0.0f) {
                dstPos[i].x += MBRandFloat() * 250.0f;
            } else {
                dstPos[i].z += MBRandFloat() * 500.0f;
            }
            dstPos[i].z += MBRandFloat() * 250.0f;
        }
        dstPos[i].y += 700.0f;
    }
    for (t = 1; t <= 30; t++) {
        f = (s32)t / 30.0f;
        for (i = 0; i < num; i++) {
            MBCapsuleVecChase(f, &srcPos[i], &dstPos[i], &out[i]);
            MBPlayerPosSetV(playerTbl[i], &out[i]);
        }
        HuPrcVSleep();
    }
}

static void DonkeyPlayerExit(s32 playerNo, s32 masuId, BOOL snapF, Vec *offset)
{
    Vec masuPos;
    Vec out;
    Vec src;
    Vec dst;
    u32 i;

    MBMasuPosGet(masuId, &masuPos);
    PSVECAdd(&masuPos, offset, &src);
    dst = src;
    dst.y += 1000.0f;
    MBPlayerDispSet(playerNo, TRUE);
    MBPlayerMotionSet(playerNo, 5, 0);
    for (i = 1; i <= 30; i++) {
        float t = (s32)i / 30.0f;
        MBCapsuleVecChase(sin(M_PI * (90.0f * (1.0f - t)) / 180.0), &src, &dst, &out);
        MBPlayerPosSetV(playerNo, &out);
        HuPrcVSleep();
    }
    if (snapF) {
        MBPlayerPosFixSnapSet(playerNo, TRUE);
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
}

static void DonkeyGameTypeCreate(u32 dataNum, s32 waitTime1, s32 waitTime2, Vec *srcPos, Vec *dstPos)
{
    OMOBJ *obj;
    DONKEYTYPE *buf;
    DONKEYTYPE *work;

    MBAudFXPlay(0x45E);
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, DonkeyGameTypeUpdate);
    buf = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(DONKEYTYPE), 0x10000000);
    obj->data = buf;
    work = buf;
    memset(work, 0, sizeof(DONKEYTYPE));
    work->sprId[0] = (s16)espEntry(dataNum, 0x7FFF, 0);
    work->sprId[1] = (s16)espEntry(dataNum, 0x7FF0, 0);
    espAttrSet(work->sprId[0], 9);
    espAttrSet(work->sprId[1], 9);
    espDispOff(work->sprId[0]);
    espDispOff(work->sprId[1]);
    espDrawNoSet(work->sprId[0], 0x20);
    espDrawNoSet(work->sprId[1], 0x20);
    work->state = 0;
    work->time = 0;
    work->unk18 = 0;
    work->waitTime1 = waitTime1;
    work->waitTime2 = waitTime2;
    work->srcPos = *srcPos;
    work->dstPos = *dstPos;
    work->rotAmp = 90.0f * (-0.5f + MBRandFloat());
}

static void DonkeyGameTypeUpdate(OMOBJ *obj)
{
    DONKEYTYPE *work = obj->data;
    float t;
    float scale;
    float alpha;

    if (MBKillCheck() || obj->work[3]) {
        espKill(work->sprId[0]);
        espKill(work->sprId[1]);
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (work->state) {
        case 0:
            t = (float)++work->time / 90.0f;
            scale = sin(M_PI * (90.0f * t) / 180.0);
            MBCapsuleVecChase(t, &work->srcPos, &work->dstPos, &work->curPos);
            work->curPos.y = work->curPos.y - 250.0 * sin(M_PI * (180.0f * t) / 180.0);
            espPosSet(work->sprId[0], work->curPos.x, work->curPos.y);
            espScaleSet(work->sprId[0], scale, scale);
            espZRotSet(work->sprId[0], 720.0 * -sin(M_PI * (90.0f * t) / 180.0));
            espDispOn(work->sprId[0]);
            if (t >= 1.0f) {
                MBAudFXPlay(0x42D);
                work->time = 0;
                work->state++;
            }
            break;
        case 1:
            t = (float)++work->time / 30.0f;
            scale = 1.0 + 4.0 * cos(M_PI * (90.0f * t) / 180.0);
            alpha = sin(M_PI * (90.0f * t) / 180.0);
            espPosSet(work->sprId[1], work->curPos.x, work->curPos.y);
            espScaleSet(work->sprId[1], scale, scale);
            espTPLvlSet(work->sprId[1], alpha);
            espDispOn(work->sprId[1]);
            if (t >= 1.0f) {
                espDispOff(work->sprId[1]);
                work->time = 0;
                work->state++;
            }
            break;
        case 2:
            if (++work->time >= work->waitTime1) {
                work->time = 0;
                work->state++;
            }
            break;
        case 3:
            t = (float)++work->time / 120.0f;
            scale = 1.0 + 0.25 * sin(M_PI * (1440.0f * t) / 180.0);
            work->curPos.y = work->dstPos.y + (scale - 1.0f) * work->srcPos.z;
            espPosSet(work->sprId[0], work->curPos.x, work->curPos.y);
            espScaleSet(work->sprId[0], scale, scale);
            if (t >= 1.0f) {
                work->time = 0;
                work->state++;
            }
            break;
        case 4:
            if (++work->time >= work->waitTime2) {
                work->time = 0;
                work->state++;
            }
            break;
        case 5:
            t = (float)++work->time / 60.0f;
            scale = 1.0 + 4.0 * sin(M_PI * (90.0f * t) / 180.0);
            alpha = cos(M_PI * (90.0f * t) / 180.0);
            work->curPos.y = work->dstPos.y + 640.0 * cos(M_PI * (90.0f * (1.0f - t)) / 180.0);
            espPosSet(work->sprId[0], work->curPos.x, work->curPos.y);
            espZRotSet(work->sprId[0], work->rotAmp * sin(M_PI * (90.0f * t) / 180.0));
            if (t >= 1.0f) {
                obj->work[3] = 1;
                work->time = 0;
                work->state++;
            }
            break;
    }
}


#define BANANA_ADV() \
    do { \
        prev = cur; \
        phase += speed; \
        if (phase >= 4.0f) { \
            phase -= 4.0f; \
        } \
        if (skipA && phase >= 0.0f && phase < 1.0f) { \
            phase += 1.0f; \
        } \
        if (skipB && phase >= 1.0f && phase < 2.0f) { \
            phase += 1.0f; \
        } \
        cur = (s32)phase; \
        if (prev != cur) { \
            MBAudFXPlay(0x42B); \
        } \
        espBankSet(spr[1], cur); \
    } while (0)

static void DonkeyBonusMain(s32 target, BOOL skipA, BOOL skipB)
{
    s32 spr[2];
    s32 sprC;
    s32 cur;
    s32 prev;
    s32 frames;
    s32 i;
    float phase;
    float speed;
    float t;
    float v;

    spr[0] = espEntry(MBBoardDataNumGet(0x800A0), 0x7FFF, 0);
    espPosSet(spr[0], 288.0f, 240.0f);
    espAttrSet(spr[0], 9);
    espDrawNoSet(spr[0], 0x20);
    spr[1] = espEntry(MBBoardDataNumGet(0x800A1), 0x7FF0, 0);
    espPosSet(spr[1], 288.0f, 240.0f);
    espAttrSet(spr[1], 9);
    espDrawNoSet(spr[1], 0x20);
    sprC = espEntry(MBBoardDataNumGet(0x800A1), 0x7F00, 0);
    espPosSet(sprC, 288.0f, 240.0f);
    espDispOff(sprC);
    espAttrSet(sprC, 9);
    espDrawNoSet(sprC, 0x20);
    phase = 0.0f;
    speed = 0.0f;
    cur = 0;
    prev = 0;
    if (skipA) {
        prev = 2;
        cur = prev;
        phase = cur;
    }
    espBankSet(spr[1], cur);
    for (i = 1; (u32)i <= 30; i++) {
        t = i / 30.0f;
        v = sin(M_PI * (90.0f * t) / 180.0);
        espScaleSet(spr[0], v, v);
        espScaleSet(spr[1], v, v);
        HuPrcVSleep();
    }
    do {
        speed += 0.01f;
        BANANA_ADV();
        HuPrcVSleep();
    } while (speed < 0.33f);
    frames = (s32)(30.0f + MBRandFloat() * 15.0f);
    for (i = 0; i < frames; i++) {
        BANANA_ADV();
        HuPrcVSleep();
    }
    do {
        speed -= 0.005f;
        if (speed < 0.025f) {
            speed = 0.025f;
        }
        BANANA_ADV();
        HuPrcVSleep();
    } while (speed > 0.05f || cur != target);
    HuPrcSleep(24);
    MBAudFXPlay(0x42C);
    for (i = 1; (u32)i <= 120; i++) {
        t = i / 120.0f;
        v = 1.0 + 0.25 * sin(M_PI * (1440.0f * t) / 180.0);
        espScaleSet(spr[1], v, v);
        HuPrcVSleep();
    }
    for (i = 1; (u32)i <= 30; i++) {
        t = i / 30.0f;
        v = cos(M_PI * (90.0f * t) / 180.0);
        espScaleSet(spr[0], v, v);
        espScaleSet(spr[1], v, v);
        HuPrcVSleep();
    }
    espKill(spr[0]);
    espKill(spr[1]);
    espKill(sprC);
}

static void DonkeyBananaDispMain(s32 target)
{
    s32 spr[2];
    static Vec pos = { 288.0f, 240.0f, 0.0f };
    static Vec ofs = { 24.0f, 0.0f, 0.0f };
    s32 sprC;
    s32 i;
    float t;
    float scale;
    float acc;
    float speed;
    s32 cur;
    s32 prev;
    s32 n;
    Vec curPos;
    Vec tmp;

    spr[0] = (s16)espEntry(MBBoardDataNumGet(0x800A2), 0x7FFF, 0);
    espPosSet(spr[0], 288.0f, 240.0f);
    espAttrSet(spr[0], 9);
    espDrawNoSet(spr[0], 0x20);
    spr[1] = (s16)espEntry(MBBoardDataNumGet(0x800A3), 0x7FF0, 0);
    espPosSet(spr[1], 288.0f, 240.0f);
    espAttrSet(spr[1], 9);
    espDrawNoSet(spr[1], 0x20);
    sprC = espEntry(MBBoardDataNumGet(0x800A3), 0x7F00, 0);
    espPosSet(sprC, 288.0f, 240.0f);
    espDispOff(sprC);
    espAttrSet(sprC, 9);
    espDrawNoSet(sprC, 0x20);
    for (i = 1; (u32)i <= 30; i++) {
        t = i / 30.0f;
        scale = sin(M_PI * (90.0f * t) / 180.0);
        espScaleSet(spr[0], scale, scale);
        curPos = pos;
        PSVECScale(&ofs, &tmp, scale);
        PSVECAdd(&curPos, &tmp, &curPos);
        espPosSet(spr[1], curPos.x, curPos.y);
        espScaleSet(spr[1], scale, scale);
        HuPrcVSleep();
    }
    acc = 0.0f;
    speed = 0.0f;
    cur = 0;
    prev = 0;
    do {
        speed += 0.005f;
        prev = cur;
        if ((acc += speed) >= 3.0f) {
            acc -= 3.0f;
        }
        cur = (s32)acc;
        if (prev != cur) {
            MBAudFXPlay(0x42B);
        }
        espBankSet(spr[1], cur);
        HuPrcVSleep();
    } while (speed < 0.33f);
    n = (s32)(30.0f + 15.0f * MBRandFloat());
    for (i = 0; i < n; i++) {
        prev = cur;
        if ((acc += speed) >= 3.0f) {
            acc -= 3.0f;
        }
        cur = (s32)acc;
        if (prev != cur) {
            MBAudFXPlay(0x42B);
        }
        espBankSet(spr[1], cur);
        HuPrcVSleep();
    }
    do {
        speed -= 0.005f;
        if (speed < 0.025f) {
            speed = 0.025f;
        }
        prev = cur;
        if ((acc += speed) >= 3.0f) {
            acc -= 3.0f;
        }
        cur = (s32)acc;
        if (prev != cur) {
            MBAudFXPlay(0x42B);
        }
        espBankSet(spr[1], cur);
        HuPrcVSleep();
    } while (speed > 0.05f || cur != target);
    HuPrcSleep(0x18);
    MBAudFXPlay(0x42C);
    for (i = 1; (u32)i <= 120; i++) {
        t = i / 120.0f;
        scale = 1.0 + 0.25 * sin(M_PI * (1440.0f * t) / 180.0);
        curPos = pos;
        PSVECScale(&ofs, &tmp, scale);
        PSVECAdd(&curPos, &tmp, &curPos);
        espPosSet(spr[1], curPos.x, curPos.y);
        espScaleSet(spr[1], scale, scale);
        HuPrcVSleep();
    }
    for (i = 1; (u32)i <= 30; i++) {
        t = i / 30.0f;
        scale = cos(M_PI * (90.0f * t) / 180.0);
        espScaleSet(spr[0], scale, scale);
        curPos = pos;
        PSVECScale(&ofs, &tmp, scale);
        PSVECAdd(&curPos, &tmp, &curPos);
        espPosSet(spr[1], curPos.x, curPos.y);
        espScaleSet(spr[1], scale, scale);
        HuPrcVSleep();
    }
    espKill(spr[0]);
    espKill(spr[1]);
    espKill(sprC);
}

void MBCapsuleKoopa(void)
{
    CAPWORK *work = HuPrcCurrentGet()->property;
    s32 playerNo = work->playerNo;
    s32 otherNo = MBPlayerOtherGet(playerNo);
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    Vec masuPos;
    Vec pos;
    s32 model0;
    s32 soloF;
    s32 i;

    MBMasuPosGet(pathMasu, &masuPos);
    if (work->flags.koopaReturnF) {
        MBPlayerCommonMotionCreate(playerNo, 5);
        MBPlayerCommonMotionCreate(playerNo, 9);
        MBPlayerCommonMotionCreate(playerNo, 10);
        if (otherNo >= 0) {
            MBPlayerCommonMotionCreate(otherNo, 5);
            MBPlayerCommonMotionCreate(otherNo, 9);
            MBPlayerCommonMotionCreate(otherNo, 10);
        }
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    MBCapsuleReadyWait(work);
    work->explodeEff = MBCapsuleExplodeEffCreate();
    work->coinEff = MBCapsuleCoinEffCreate();
    MBPlayerCommonMotionCreate(playerNo, 11);
    if (otherNo >= 0) {
        MBPlayerCommonMotionCreate(otherNo, 11);
    }
    model0 = MBCapsuleModelCreate(&work->objWork, 0x110000, KoopaMotFileTbl, 0, 2, 0);
    MBMotionSet(model0, 1, 0x40000001);
    MBModelDispSet(model0, FALSE);
    pos.x = 200.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    MBCapsuleModelPosSet(&work->objWork, model0, pathMasu, &pos);
    work->eventModel[0] = model0;
    if (!work->flags.koopaReturnF) {
        if (KoopaMainEvent(work)) {
            if (EventWork.mode >= 3) {
                soloF = FALSE;
            } else {
                soloF = TRUE;
            }
            if ((EventAllComCheck() && !GWMgComDispGet()) || MBMgCallListHeightGet(4, soloF) <= 0) {
                if (EventWork.mode >= 3) {
                    for (i = 0; i < MBPlayerNum; i++) {
                        if (MBRandFloat() > 0.5f) {
                            MBMgCoinResultSet(i, 10);
                        }
                    }
                } else {
                    for (i = 0; i < MBPlayerNum; i++) {
                        if (MBRandFloat() > 0.5f) {
                            MBMgCoinResultSet(i, 10);
                        }
                    }
                }
                MBWipeFadeOut();
                KoopaMgReturnEvent(work);
            } else {
                MBWinCreate(1, 0x1C0013, 7);
                MBTopWinWait();
                MBAudFXDelaySet(12);
                MBAudFXPlay(0x34F);
                MBCapsulePlayerMotShiftSet(model0, 5, 0, 1);
                EventGroupSetup(FALSE);
                MBMgCallKoopa(soloF);
            }
        }
    } else {
        MBMusPlay(0, 0x15, 0x7F, 0);
        KoopaMgReturnEvent(work);
    }
    KoopaMgExitEvent(work);
    MBPlayerCommonMotionKill(playerNo, 11);
    if (otherNo >= 0) {
        MBPlayerCommonMotionKill(otherNo, 11);
    }
    HuPrcEnd();
}

void MBCapsuleKoopaDestroy(void) {}

/* ---- Koopa capsule main event ---- */
static BOOL KoopaMainEvent(CAPWORK *work)
{
    static DONKEYGAMETYPEENT gameTypeTbl[4][7] = {
        { { 0, 50 }, { 1, 15 }, { 2, 15 }, { 4, 10 }, { 5, 10 }, { 3, 0 }, { -1, 0 } },
        { { 0, 30 }, { 1, 20 }, { 2, 10 }, { 4, 20 }, { 5, 10 }, { 3, 10 }, { -1, 0 } },
        { { 0, 0 }, { 1, 10 }, { 2, 20 }, { 4, 30 }, { 5, 20 }, { 3, 20 }, { -1, 0 } },
        { { 0, 0 }, { 1, 0 }, { 2, 10 }, { 4, 40 }, { 5, 20 }, { 3, 30 }, { -1, 0 } },
    };
    static u32 gameTypeMesTbl[6] = { 0x1C0021, 0x1C0022, 0x1C0023, 0x1C0021, 0x1C0022, 0x1C0023 };
    static Vec gameTypePos[6] = {
        { 415.0f, 160.0f, -32.0f }, { 288.0f, 192.0f, -640.0f }, { 415.0f, 160.0f, 32.0f },
        { 288.0f, 288.0f, 640.0f }, { 415.0f, 160.0f, -32.0f }, { 288.0f, 240.0f, 640.0f },
    };
    EVENTWORK *eventWork = &EventWork;
    BOOL result = TRUE;
    s32 playerNo = work->playerNo;
    s32 otherNo = MBPlayerOtherGet(playerNo);
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    s32 model0 = work->eventModel[0];
    DONKEYGAMETYPEENT list[7];
    DONKEYGAMETYPEENT swap;
    s32 level;
    s32 listNum;
    s32 sum;
    s32 type;
    s32 i;
    s32 j;
    s32 grpNo;
    float r;
    Vec rot;
    Vec pos;

    MBMusFadeOutSpeed(0, 1000);
    omVibrate(playerNo, 20, 4, 4);
    MBPlayerCommonMotionCreate(playerNo, 20);
    if (otherNo >= 0) {
        MBPlayerCommonMotionCreate(otherNo, 20);
    }
    MBPlayerRotateStart(playerNo, 0, 15);
    if (otherNo >= 0) {
        MBPlayerRotateStart(otherNo, 0, 15);
    }
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBEffFadeCreate(60, 127);
    MBAudFXPlay(0x355);
    MBPlayerMotionShiftSet(playerNo, 20, 0.0f, 8.0f, 0);
    if (otherNo >= 0) {
        MBPlayerMotionShiftSet(otherNo, 20, 0.0f, 8.0f, 0);
    }
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    MBMusJinglePlay(0x5E);
    pos.x = pos.z = 0.0f;
    pos.y = 100.0f;
    MBCameraMasuViewSet(masuId, NULL, &pos, 1500.0f, -1.0f, 60);
    MBCameraMotionWait();
    KoopaPlayerEnter(playerNo, otherNo);
    MBWipeSpecialFadeInCreate(3, 30);
    MBStatusDispForceSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    MBEffFadeOutSet(1);
    MBModelDispSet(model0, TRUE);
    MBModelRotSet(model0, 0.0f, -45.0f, 0.0f);
    pos.x = pos.z = 0.0f;
    pos.y = 100.0f;
    rot.x = -10.0f;
    rot.y = rot.z = 0.0f;
    MBCameraMasuViewSet(pathMasu, &rot, &pos, 1500.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeSpecialFadeOutCreate(3, 30);
    pos.x = -200.0f;
    pos.y = pos.z = 0.0f;
    KoopaPlayerExit(playerNo, pathMasu, FALSE, &pos);
    if (otherNo >= 0) {
        pos.x = -100.0f;
        pos.z = -100.0f;
        pos.y = 0.0f;
        KoopaPlayerExit(otherNo, pathMasu, FALSE, &pos);
    }
    HuPrcSleep(30);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    if (otherNo >= 0) {
        MBPlayerMotionShiftSet(otherNo, 1, 0.0f, 8.0f, 0x40000001);
    }
    HuPrcSleep(10);
    MBPlayerRotateStart(playerNo, 30, 15);
    if (otherNo >= 0) {
        MBPlayerRotateStart(otherNo, 30, 15);
    }
    MBMusPlay(0, 0x15, 0x7F, 0);
    if (GWPartyGet() != FALSE) {
        MBAudFXPlay(0x34D);
        MBCapsulePlayerMotShiftSet(model0, 3, 0, 1);
        MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        MBWinCreate(1, 0x1C0012, 7);
        MBTopWinWait();
    }
    level = GwPlayer[playerNo].level;
    for (i = 0, listNum = 0, sum = 0; i < 6; i++) {
        if (gameTypeTbl[level][i].weight <= 0) {
            continue;
        }
        if (GWBoardNoGet() == 4 || GWBoardNoGet() == 2) {
            if (gameTypeTbl[level][i].type == 0) {
                continue;
            }
        }
        if (GWBoardNoGet() == 4 || GWBoardNoGet() == 2) {
            if (gameTypeTbl[level][i].type == 3) {
                continue;
            }
        }
        if (MBPlayerStarGet(playerNo) <= 0) {
            if (gameTypeTbl[level][i].type == 0) {
                continue;
            }
        }
        if (MBPlayerStarGet(playerNo) <= 0) {
            if (gameTypeTbl[level][i].type == 3) {
                continue;
            }
        }
        if (GWPartyGet() == FALSE) {
            if (gameTypeTbl[level][i].type == 1) {
                continue;
            }
            if (gameTypeTbl[level][i].type >= 3) {
                continue;
            }
        }
        if (GWPartyGet() == FALSE && GWBoardNoGet() != 0 && GWBoardNoGet() != 5) {
            if (gameTypeTbl[level][i].type == 0) {
                continue;
            }
        }
        list[listNum].type = gameTypeTbl[level][i].type;
        list[listNum].weight = gameTypeTbl[level][i].weight;
        sum += list[listNum].weight;
        listNum++;
    }
    for (i = 0; i < listNum - 1; i++) {
        for (j = i + 1; j < listNum; j++) {
            if (list[i].weight < list[j].weight) {
                swap.type = list[i].type;
                swap.weight = list[i].weight;
                list[i].type = list[j].type;
                list[i].weight = list[j].weight;
                list[j].type = swap.type;
                list[j].weight = swap.weight;
            }
        }
    }
    r = sum * MBRandFloat();
    for (i = 0; i < listNum; i++) {
    }
    for (i = 0, sum = 0; i < listNum; i++) {
        sum += list[i].weight;
        if (r < sum) {
            break;
        }
    }
    type = list[i].type;
    if (type >= 3 && MBPlayerNum <= 2) {
        type -= 3;
    }
    MBCapsuleModelMotionSet(model0, 30, 5, 1, 0, 0x40000001, 1, 1);
    HuPrcSleep(30);
    if (MBPlayerCoinGet(playerNo) > 0) {
        MBAudFXPlay(0x34F);
        if (type < 3) {
            KoopaGameTypeCreate(MBBoardDataNumGet(0x800A4), 6, (Vec *)&gameTypePos[4], (Vec *)&gameTypePos[5]);
        } else {
            KoopaGameTypeCreate(MBBoardDataNumGet(0x800A5), 6, (Vec *)&gameTypePos[4], (Vec *)&gameTypePos[5]);
        }
        HuPrcSleep(240);
        memset(eventWork, 0, sizeof(EVENTWORK));
    } else {
        MBAudFXPlay(0x34F);
        HuPrcSleep(60);
    }
    if (MBPlayerCoinGet(playerNo) <= 0) {
        MBAudFXPlay(0x353);
        MBCapsuleModelMotionSet(model0, 0, 6, 1, 0, 0x40000001, 1, 1);
        HuPrcSleep(60);
        MBAudFXPlay(0x354);
        MBWinCreate(1, 0x1C0024, 7);
        MBTopWinWait();
        MBAudFXPlay(0x351);
        MBWinCreate(1, 0x1C0025, 7);
        MBTopWinWait();
        MBAudFXPlay(0x34F);
        MBCapsuleModelMotionSet(model0, 30, 5, 1, 0, 0x40000001, 1, 1);
        HuPrcSleep(30);
        grpNo = EventGrpGet(playerNo);
        MBCoinAddExec(0, grpNo, 10, 1, 1, 0, 1, 1, 1, 1);
        EventWinVoicePlay(EventGrpGet(playerNo), TRUE);
        result = FALSE;
    } else if (type < 3) {
        MBAudFXPlay(0x352);
        MBCapsulePlayerMotShiftSet(model0, 3, 0, 1);
        MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        if (GWPartyGet() != FALSE) {
            MBWinCreate(1, 0x1C0017, 7);
        } else {
            MBWinCreate(1, 0x1C0018, 7);
        }
        MBTopWinWait();
        MBAudFXPlay(0x351);
        MBCapsuleModelMotionSet(model0, 30, 5, 1, 0, 0x40000001, 1, 1);
        HuPrcSleep(15);
        MBWinCreate(1, 0x1C0019, 7);
        MBTopWinInsertMesSet(gameTypeMesTbl[type], 0);
        MBTopWinWait();
        if (GWTeamFGet()) {
            MBAudFXPlay(0x352);
            MBWinCreate(1, 0x1C0015, 7);
            MBTopWinWait();
            eventWork->unk0 = EventCharSelect(EventGrpGet(playerNo));
        } else {
            eventWork->unk0 = playerNo;
        }
        eventWork->playerNum = 1;
        eventWork->playerNo[0] = eventWork->unk0;
        eventWork->mode = type;
    } else {
        MBAudFXPlay(0x352);
        MBCapsulePlayerMotShiftSet(model0, 3, 0, 1);
        MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        MBWinCreate(1, 0x1C001D, 7);
        MBTopWinWait();
        MBAudFXPlay(0x351);
        MBCapsuleModelMotionSet(model0, 30, 5, 1, 0, 0x40000001, 1, 1);
        HuPrcSleep(15);
        MBWinCreate(1, 0x1C001E, 7);
        MBTopWinInsertMesSet(gameTypeMesTbl[type], 0);
        MBTopWinWait();
        if (!EventTeamPairCheck()) {
            eventWork->unk0 = playerNo;
            eventWork->mode = type;
            eventWork->playerNum = 4;
            if (GWTeamFGet()) {
                MBAudFXPlay(0x352);
                MBWinCreate(1, 0x1C0015, 7);
                MBTopWinWait();
                EventCharSelectMulti(&eventWork->playerNo[0]);
                for (i = 0; i < MBPlayerTurnNum; i++) {
                    if (eventWork->playerNo[i] == playerNo) {
                        break;
                    }
                }
                if (i < MBPlayerTurnNum) {
                    eventWork->unk0 = playerNo;
                } else {
                    eventWork->unk0 = otherNo;
                }
            } else {
                for (i = 0; i < MBPlayerNum; i++) {
                    eventWork->playerNo[i] = i;
                }
            }
        } else {
            eventWork->unk0 = playerNo;
            eventWork->mode = type;
            eventWork->playerNum = MBPlayerNum;
            for (i = 0; i < MBPlayerNum; i++) {
                eventWork->playerNo[i] = i;
            }
        }
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (!_CheckFlag(0x10010)) {
            GwPlayer[i].mgCoinBonus = 0;
        }
    }
    MBPlayerCommonMotionKill(playerNo, 20);
    if (otherNo >= 0) {
        MBPlayerCommonMotionKill(otherNo, 20);
    }
    return result;
}

static void KoopaMgReturnEvent(CAPWORK *work)
{
    static u32 gameTypeMesTbl[6] = { 0x1C0021, 0x1C0022, 0x1C0023, 0x1C0021, 0x1C0022, 0x1C0023 };
    EVENTWORK *eventWork = &EventWork;
    s32 playerNo;
    s32 otherNo;
    s32 masuId;
    s32 pathMasu;
    s32 model0;
    s32 i;
    s32 j;
    s32 coinNum;

    int addNum[8];
    int signTbl[8];
    int splitTbl[8];
    Vec pos;
    Vec masuPos;
    Vec rot;
    Vec ofs;

    MBStatusDispForceSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    playerNo = work->playerNo;
    otherNo = MBPlayerOtherGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    model0 = work->eventModel[0];
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    MBModelDispSet(model0, TRUE);
    MBModelRotSet(model0, 0.0f, -45.0f, 0.0f);
    ofs.x = ofs.z = 0.0f;
    ofs.y = 100.0f;
    rot.x = -10.0f;
    rot.y = rot.z = 0.0f;
    MBCameraMasuViewSet(pathMasu, &rot, &ofs, 1500.0f, -1.0f, -1);
    MBCameraMotionWait();
    if (otherNo >= 0) {
        MBMasuPosGet(pathMasu, &masuPos);
        pos.x = -200.0f + masuPos.x;
        pos.y = masuPos.y;
        pos.z = masuPos.z;
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 30.0f, 0.0f);
        MBPlayerDispSet(playerNo, TRUE);
        MBPlayerMotionSet(playerNo, 1, 0x40000001);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        MBPlayerCommonMotionCreate(playerNo, 12);
        MBPlayerCommonMotionCreate(playerNo, 13);
        pos.x = -100.0f + masuPos.x;
        pos.y = masuPos.y;
        pos.z = -100.0f + masuPos.z;
        MBPlayerPosSetV(otherNo, &pos);
        MBPlayerRotSet(otherNo, 0.0f, 30.0f, 0.0f);
        MBPlayerDispSet(otherNo, TRUE);
        MBPlayerMotionSet(otherNo, 1, 0x40000001);
        MBPlayerPosFixSnapSet(otherNo, FALSE);
        MBPlayerCommonMotionCreate(otherNo, 12);
        MBPlayerCommonMotionCreate(otherNo, 13);
    } else {
        MBMasuPosGet(pathMasu, &masuPos);
        pos.x = -200.0f + masuPos.x;
        pos.y = masuPos.y;
        pos.z = masuPos.z;
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 30.0f, 0.0f);
        MBPlayerDispSet(playerNo, TRUE);
        MBPlayerMotionSet(playerNo, 1, 0x40000001);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        MBPlayerCommonMotionCreate(playerNo, 12);
        MBPlayerCommonMotionCreate(playerNo, 13);
    }
    MBWipeFadeIn();
    MBWinCreate(1, 0x1C0016, 7);
    MBTopWinWait();
    if (eventWork->mode < 3) {
        if (MBMgCoinResultGet(eventWork->unk0) <= 0) {
            MBAudFXPlay(0x352);
            MBCapsulePlayerMotShiftSet(model0, 3, 0, 1);
            MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
            MBWinCreate(1, 0x1C001C, 7);
            MBTopWinInsertMesSet(gameTypeMesTbl[eventWork->mode], 0);
            MBTopWinWait();
            MBAudFXPlay(0x34F);
            MBCapsulePlayerMotShiftSet(model0, 5, 0, 1);
            MBStatusDispSetAll(TRUE);
            while (!MBStatusOffCheckAll()) {
                HuPrcVSleep();
            }
            switch (eventWork->mode) {
                case 0:
                    EventGrpStarSub(EventGrpGet(eventWork->unk0));
                    MBPlayerWinLoseVoicePlay(playerNo, 13, 0x208);
                    MBCapsulePlayerMotionSet(playerNo, 12, 13, 1, 0, 0x40000001, 1, 1);
                    if (otherNo >= 0) {
                        MBPlayerWinLoseVoicePlay(otherNo, 13, 0x208);
                        MBCapsulePlayerMotionSet(otherNo, 12, 13, 1, 0, 0x40000001, 1, 1);
                    }
                    HuPrcSleep(150);
                    break;
                case 1:
                    coinNum = MBPlayerCoinGet(eventWork->unk0);
                    EventGrpCoinSub(EventGrpGet(eventWork->unk0), coinNum);
                    EventLoseVoicePlay(EventGrpGet(eventWork->unk0), TRUE);
                    break;
                case 2:
                    coinNum = (MBPlayerCoinGet(eventWork->unk0) + 1) / 2;
                    EventGrpCoinSub(EventGrpGet(eventWork->unk0), coinNum);
                    EventLoseVoicePlay(EventGrpGet(eventWork->unk0), TRUE);
                    break;
                default:
                    break;
            }
            MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
            HuPrcSleep(18);
        } else {
            MBAudFXPlay(0x353);
            MBCapsuleModelMotionSet(model0, 0, 6, 1, 0, 0x40000001, 1, 1);
            HuPrcSleep(60);
            MBAudFXPlay(0x354);
            MBWinCreate(1, 0x1C001A, 7);
            MBTopWinWait();
            MBAudFXPlay(0x34E);
            MBWinCreate(1, 0x1C001B, 7);
            MBTopWinWait();
            EventWinVoicePlay(EventGrpGet(playerNo), TRUE);
        }
    } else {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            addNum[i] = -1;
            signTbl[i] = 0;
            splitTbl[i] = 1;
        }
        for (j = 0; j < eventWork->playerNum; j++) {
            if (MBMgCoinResultGet(eventWork->playerNo[j]) > 0) {
                addNum[EventGrpGet(eventWork->playerNo[j])] = 0;
            }
        }
        signTbl[EventGrpGet(eventWork->unk0)] = -1;
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (addNum[i] < 0) {
                break;
            }
        }
        if (i < MBPlayerTurnNum) {
            MBAudFXPlay(0x352);
            MBCapsulePlayerMotShiftSet(model0, 3, 0, 1);
            MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
            MBWinCreate(1, 0x1C0020, 7);
            MBTopWinInsertMesSet(gameTypeMesTbl[eventWork->mode], 0);
            MBTopWinWait();
            MBAudFXPlay(0x34F);
            MBCapsulePlayerMotShiftSet(model0, 5, 0, 1);
            MBStatusDispSetAll(TRUE);
            while (!MBStatusOffCheckAll()) {
                HuPrcVSleep();
            }
            switch (eventWork->mode) {
                case 3:
                    MBCoinAddAllExec(1, addNum, signTbl, 1, 0, 0, 1, splitTbl);
                    if (addNum[EventGrpGet(eventWork->unk0)] < 0) {
                        MBPlayerWinLoseVoicePlay(playerNo, 13, 0x208);
                        MBPlayerMotionShiftSet(playerNo, 13, 0.0f, 8.0f, 0);
                        if (otherNo >= 0) {
                            MBPlayerWinLoseVoicePlay(otherNo, 13, 0x208);
                            MBPlayerMotionShiftSet(otherNo, 13, 0.0f, 8.0f, 0);
                        }
                        HuPrcSleep(150);
                    } else {
                        MBPlayerMotionShiftSet(playerNo, 9, 0.0f, 8.0f, 0);
                        if (otherNo >= 0) {
                            MBPlayerMotionShiftSet(otherNo, 9, 0.0f, 8.0f, 0);
                        }
                        HuPrcSleep(75);
                    }
                    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
                    if (otherNo >= 0) {
                        MBPlayerMotionShiftSet(otherNo, 1, 0.0f, 8.0f, 0x40000001);
                    }
                    break;
                case 4:
                    for (j = 0; j < MBPlayerTurnNum; j++) {
                        if (addNum[j] < 0) {
                            addNum[j] = -MBPlayerGrpCoinGet(j);
                        }
                    }
                    MBCoinAddAllExec(0, addNum, signTbl, 1, 0, 1, 1, splitTbl);
                    if (addNum[EventGrpGet(eventWork->unk0)] < 0) {
                        EventLoseVoicePlay(EventGrpGet(playerNo), TRUE);
                    } else {
                        EventWinVoicePlay(EventGrpGet(playerNo), TRUE);
                    }
                    break;
                case 5:
                    for (j = 0; j < MBPlayerTurnNum; j++) {
                        if (addNum[j] < 0) {
                            addNum[j] = -((MBPlayerGrpCoinGet(j) + 1) / 2);
                        }
                    }
                    MBCoinAddAllExec(0, addNum, signTbl, 1, 0, 1, 1, splitTbl);
                    if (addNum[EventGrpGet(eventWork->unk0)] < 0) {
                        EventLoseVoicePlay(EventGrpGet(playerNo), TRUE);
                    } else {
                        EventWinVoicePlay(EventGrpGet(playerNo), TRUE);
                    }
                    break;
                default:
                    break;
            }
            MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
            HuPrcSleep(18);
        } else {
            MBAudFXPlay(0x353);
            MBCapsuleModelMotionSet(model0, 0, 6, 1, 0, 0x40000001, 1, 1);
            HuPrcSleep(60);
            MBAudFXPlay(0x34E);
            MBWinCreate(1, 0x1C001F, 7);
            MBTopWinWait();
            EventWinVoicePlay(EventGrpGet(playerNo), TRUE);
        }
    }
    MBPlayerCommonMotionKill(playerNo, 12);
    MBPlayerCommonMotionKill(playerNo, 13);
    if (otherNo >= 0) {
        MBPlayerCommonMotionKill(otherNo, 12);
        MBPlayerCommonMotionKill(otherNo, 13);
    }
}

static void KoopaMgExitEvent(CAPWORK *work)
{
    s32 playerNo;
    s32 otherNo;
    s32 masuId;
    s32 pathMasu;
    s32 model;
    Vec masuPos;
    Vec out[2];
    Vec pos;
    s16 grp[3];
    s32 j;

    MBStatusDispSetAll(FALSE);
    playerNo = work->playerNo;
    otherNo = MBPlayerOtherGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    model = work->eventModel[0];
    MBAudFXPlay(0x352);
    MBCapsulePlayerMotShiftSet(model, 3, 0, 1);
    MBMotionShiftSet(model, 1, 0.0f, 8.0f, 0x40000001);
    MBWinCreate(1, 0x1C0014, 7);
    MBTopWinWait();
    MBAudFXPlay(0x34F);
    MBMotionShiftSet(model, 5, 0.0f, 8.0f, 0);
    HuPrcSleep(18);
    KoopaPlayerEnter(playerNo, otherNo);
    MBWipeSpecialFadeInCreate(3, 30);
    MBStatusDispForceSetAll(TRUE);
    MBModelDispSet(model, FALSE);
    for (j = 0; j < MBPlayerNum; j++) {
        MBPlayerRotSet(j, 0.0f, 0.0f, 0.0f);
    }
    for (j = 0; j < MBPlayerNum; j++) {
        MBPlayerDispSet(j, TRUE);
    }
    MBPlayerDispSet(playerNo, FALSE);
    if (otherNo >= 0) {
        MBPlayerDispSet(otherNo, FALSE);
    }
    MBMasuPosGet(masuId, &masuPos);
    MBPlayerPosSetV(playerNo, &masuPos);
    MBCameraViewWarp(playerNo, 2);
    MBCameraMotionWait();
    pos.x = pos.z = 0.0f;
    pos.y = 100.0f;
    MBCameraMasuViewSet(masuId, 0, &pos, -1.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBMusFadeOutSpeed(0, 1000);
    MBWipeSpecialFadeOutCreate(3, 45);
    if (otherNo >= 0) {
        grp[0] = playerNo;
        grp[1] = otherNo;
        grp[2] = -1;
        MBPlayerPosFixCorner(masuId, grp, &out[0]);
        MBMasuPosGet(masuId, &masuPos);
        PSVECSubtract(&out[0], &masuPos, &pos);
        KoopaPlayerExit(playerNo, masuId, TRUE, &pos);
        PSVECSubtract(&out[1], &masuPos, &pos);
        KoopaPlayerExit(otherNo, masuId, TRUE, &pos);
    } else {
        pos.x = pos.y = pos.z = 0.0f;
        KoopaPlayerExit(playerNo, masuId, TRUE, &pos);
    }
    HuPrcSleep(30);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    if (otherNo >= 0) {
        MBPlayerMotionShiftSet(otherNo, 1, 0.0f, 8.0f, 0x40000001);
    }
    MBCameraPlayerViewNextSet(playerNo, 0);
    MBCameraMotionWait();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
}

static void KoopaPlayerEnter(s32 playerNo, s32 otherNo)
{
    Vec srcPos[2];
    Vec dstPos[2];
    s32 playerTbl[2];
    s32 model[2];
    s32 num;
    s32 i;
    u32 t;
    float f;
    float scale;

    playerTbl[0] = playerNo;
    playerTbl[1] = otherNo;
    if (otherNo >= 0) {
        num = 2;
    } else {
        num = 1;
    }
    for (i = 0; i < num; i++) {
        MBPlayerCommonMotionCreate(playerTbl[i], 21);
        MBPlayerMotionVoiceOnSet(playerTbl[i], 21, FALSE);
    }
    for (i = 0; i < num; i++) {
        MBPlayerPosGet(playerTbl[i], &srcPos[i]);
    }
    for (i = 0; i < num; i++) {
        model[i] = MBModelCreate(0x110023, NULL, TRUE);
        dstPos[i] = srcPos[i];
        dstPos[i].y += 5.0f;
        MBModelPosSetV(model[i], &dstPos[i]);
        MBModelLayerSet(model[i], 3);
    }
    for (t = 1; t <= 60; t++) {
        f = (s32)t / 60.0f;
        scale = 1.5 * sin(M_PI * (90.0f * f) / 180.0);
        for (i = 0; i < num; i++) {
            MBModelScaleSet(model[i], scale, scale, scale);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < num; i++) {
        MBPlayerMotionShiftSet(playerTbl[i], 4, 0.0f, 8.0f, 0);
    }
    HuPrcSleep(24);
    for (i = 0; i < num; i++) {
        MBPlayerMotionShiftSet(playerTbl[i], 21, 0.0f, 8.0f, 0);
    }
    HuPrcSleep(60);
    for (i = 0; i < num; i++) {
        MBPlayerDispSet(playerTbl[i], FALSE);
        MBPlayerMotionSet(playerTbl[i], 1, 0x40000001);
    }
    for (t = 1; t <= 30; t++) {
        f = (s32)t / 30.0f;
        scale = 1.5 * cos(M_PI * (90.0f * f) / 180.0);
        for (i = 0; i < num; i++) {
            MBModelScaleSet(model[i], scale, scale, scale);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < num; i++) {
        MBPlayerCommonMotionKill(playerTbl[i], 21);
        MBPlayerMotionVoiceOnSet(playerTbl[i], 21, TRUE);
        MBModelKill(model[i]);
    }
}

static void KoopaPlayerExit(s32 playerNo, s32 masuId, BOOL snapF, Vec *offset)
{
    Vec masuPos;
    Vec out;
    Vec src;
    Vec dst;
    u32 i;

    MBPlayerPosFixSnapSet(playerNo, FALSE);
    MBMasuPosGet(masuId, &masuPos);
    PSVECAdd(&masuPos, offset, &src);
    dst = src;
    dst.y += 1000.0f;
    MBPlayerDispSet(playerNo, TRUE);
    MBPlayerMotionSet(playerNo, 11, 0x40000001);
    for (i = 1; i <= 30; i++) {
        float t = (s32)i / 30.0f;
        MBCapsuleVecChase(sin(M_PI * (90.0f * (1.0f - t)) / 180.0), &src, &dst, &out);
        MBPlayerPosSetV(playerNo, &out);
        HuPrcVSleep();
    }
    if (snapF) {
        MBPlayerPosFixSnapSet(playerNo, TRUE);
    }
}

static void KoopaGameTypeCreate(u32 dataNum, s32 waitTime, Vec *srcPos, Vec *dstPos)
{
    OMOBJ *obj;
    KOOPATYPE *buf;
    KOOPATYPE *work;

    MBAudFXPlay(0x45E);
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, KoopaGameTypeUpdate);
    buf = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(KOOPATYPE), 0x10000000);
    obj->data = buf;
    work = buf;
    memset(work, 0, sizeof(KOOPATYPE));
    work->sprId[0] = (s16)espEntry(dataNum, 0x7FFF, 0);
    work->sprId[1] = (s16)espEntry(dataNum, 0x7FF0, 0);
    espDispOff(work->sprId[0]);
    espDispOff(work->sprId[1]);
    espAttrSet(work->sprId[0], 9);
    espAttrSet(work->sprId[1], 9);
    espDrawNoSet(work->sprId[0], 0x20);
    espDrawNoSet(work->sprId[1], 0x20);
    work->state = 0;
    work->time = 0;
    work->unk14 = 0;
    work->waitTime = waitTime;
    work->srcPos = *srcPos;
    work->dstPos = *dstPos;
}

static void KoopaGameTypeUpdate(OMOBJ *obj)
{
    KOOPATYPE *work = obj->data;
    float t;
    float scale;
    float alpha;

    if (MBKillCheck() || obj->work[3]) {
        espKill(work->sprId[0]);
        espKill(work->sprId[1]);
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (work->state) {
        case 0:
            t = (float)++work->time / 90.0f;
            scale = sin(M_PI * (90.0f * t) / 180.0);
            MBCapsuleVecChase(t, &work->srcPos, &work->dstPos, &work->curPos);
            work->curPos.y = work->curPos.y - 150.0 * sin(M_PI * (180.0f * t) / 180.0);
            espPosSet(work->sprId[0], work->curPos.x, work->curPos.y);
            espScaleSet(work->sprId[0], scale, scale);
            espZRotSet(work->sprId[0], 720.0f * -t);
            espDispOn(work->sprId[0]);
            if (t >= 1.0f) {
                MBAudFXPlay(0x42D);
                work->time = 0;
                work->state++;
            }
            break;
        case 1:
            t = (float)++work->time / 30.0f;
            scale = 1.0 + 4.0 * cos(M_PI * (90.0f * t) / 180.0);
            alpha = sin(M_PI * (90.0f * t) / 180.0);
            espPosSet(work->sprId[1], work->curPos.x, work->curPos.y);
            espScaleSet(work->sprId[1], scale, scale);
            espTPLvlSet(work->sprId[1], alpha);
            espDispOn(work->sprId[1]);
            if (t >= 1.0f) {
                espDispOff(work->sprId[1]);
                work->time = 0;
                work->state++;
            }
            break;
        case 2:
            if (++work->time >= work->waitTime) {
                work->time = 0;
                work->state++;
            }
            break;
        case 3:
            t = (float)++work->time / 120.0f;
            scale = 1.0 + 0.25 * sin(M_PI * (1440.0f * t) / 180.0);
            work->curPos.y = work->dstPos.y + (scale - 1.0f) * work->srcPos.z;
            espPosSet(work->sprId[0], work->curPos.x, work->curPos.y);
            espScaleSet(work->sprId[0], scale, scale);
            if (t >= 1.0f) {
                work->time = 0;
                work->state++;
            }
            break;
        case 4:
            t = (float)++work->time / 30.0f;
            scale = 1.0 + 4.0 * sin(M_PI * (90.0f * t) / 180.0);
            alpha = cos(M_PI * (90.0f * t) / 180.0);
            work->curPos.x = work->dstPos.x + work->dstPos.z * sin(M_PI * (90.0f * t) / 180.0);
            espPosSet(work->sprId[0], work->curPos.x, work->curPos.y);
            if (t >= 1.0f) {
                obj->work[3] = 1;
                work->time = 0;
                work->state++;
            }
            break;
    }
}

void MBCapsuleDuel(void)
{
    static s8 guideMotTbl[] = { 1, 2, 3, 4, 5, 6, 7, 8, -1 };
    CAPWORK *work = HuPrcCurrentGet()->property;
    EVENTWORK *eventWork = &EventWork;
    s32 playerNo = work->playerNo;
    s32 otherNo = MBPlayerOtherGet(playerNo);
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 pathMasu;
    Vec masuPos;
    Vec pos;
    Vec playerPos[8];
    void *guide;
    s32 guideModel;
    s32 i;

    MBMasuPosGet(pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000), &masuPos);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    MBCapsuleReadyWait(work);
    work->explodeEff = MBCapsuleExplodeEffCreate();
    work->coinEff = MBCapsuleCoinEffCreate();
    if (work->flags.duelReturnF) {
        MBPlayerCommonMotionCreate(playerNo, 5);
        MBPlayerCommonMotionCreate(playerNo, 9);
        MBPlayerCommonMotionCreate(playerNo, 10);
        if (otherNo >= 0) {
            MBPlayerCommonMotionCreate(otherNo, 5);
            MBPlayerCommonMotionCreate(otherNo, 9);
            MBPlayerCommonMotionCreate(otherNo, 10);
        }
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerPosGet(i, &playerPos[i]);
    }
    MBMasuPosGet(pathMasu, &pos);
    pos.x += 200.0f;
    guide = MBGuideCreateFlag(&pos, guideMotTbl, FALSE, FALSE, TRUE);
    guideModel = MBGuideModelGet(guide);
    MBMotionSet(guideModel, 1, 0x40000001);
    MBModelDispSet(guideModel, FALSE);
    work->eventModel[0] = guideModel;
    work->posTbl = playerPos;
    if (!work->flags.duelReturnF) {
        if (DuelMainEvent(work)) {
            if ((EventAllComCheck() && !GWMgComDispGet()) || MBMgCallListHeightGet2(6) <= 0) {
                if (MBRandFloat() > 0.3f) {
                    if (MBRandMod(0x8000) & 1) {
                        MBMgCoinResultSet(eventWork->playerNo[0], 10);
                    } else {
                        MBMgCoinResultSet(eventWork->playerNo[1], 10);
                    }
                }
                MBWipeFadeOut();
                DuelMgReturnEvent(work);
            } else {
                MBWinCreate(1, 0x1C002B, 0);
                MBTopWinWait();
                MBCapsulePlayerMotShiftSet(guideModel, 5, 0, 1);
                EventGroupSetup(FALSE);
                MBMgCallDuel();
            }
        }
    } else {
        MBMusPlay(0, 0x12, 0x7F, 0);
        DuelMgReturnEvent(work);
    }
    DuelExitEvent(work);
    MBGuideKill(guide);
    HuPrcEnd();
}

void MBCapsuleDuelDestroy(void) {}

/* ---- Duel capsule main event ---- */
static BOOL DuelMainEvent(CAPWORK *work)
{
    EVENTWORK *eventWork = &EventWork;
    s32 model0;
    BOOL starF = FALSE;
    s32 playerNo = work->playerNo;
    s32 otherNo = MBPlayerOtherGet(playerNo);
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    s32 checkNo;
    s32 target;
    s32 candNum;
    s32 choice;
    s32 target0;
    s32 target1;
    s32 i;
    s32 grp;
    float t;
    float ang;
    Vec posA;
    Vec posB;
    Vec rot;
    Vec masuPos;
    Vec outPos;
    Vec startPos;
    Vec endPos;
    Vec pos;
    s32 candGrp[4];
    s32 candBlock[4];

    model0 = work->eventModel[0];
    MBMasuPosGet(pathMasu, &masuPos);
    omVibrate(playerNo, 20, 4, 4);
    if (DuelStarStealCheck() == FALSE) {
        starF = TRUE;
    }
    MBPlayerRotateStart(playerNo, 0, 15);
    if (otherNo >= 0) {
        MBPlayerRotateStart(otherNo, 0, 15);
    }
    while (MBPlayerRotateCheck(playerNo) == FALSE) {
        HuPrcVSleep();
    }
    MBWipeSpecialFadeInCreate(2, 30);
    MBStatusDispForceSetAll(TRUE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    MBModelDispSet(model0, TRUE);
    MBModelRotSet(model0, 0.0f, -45.0f, 0.0f);
    pos.x = pos.z = 0.0f;
    pos.y = 100.0f;
    rot.x = -10.0f;
    rot.y = rot.z = 0.0f;
    MBCameraMasuViewSet(pathMasu, &rot, &pos, 1500.0f, -1.0f, -1);
    MBCameraMotionWait();
    if (otherNo < 0) {
        pos.x = -200.0f;
        pos.y = pos.z = 0.0f;
        MBPlayerDispSet(playerNo, TRUE);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        MBCapsulePlayerPosSet(&work->objWork, playerNo, pathMasu, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 30.0f, 0.0f);
    } else {
        pos.x = -200.0f;
        pos.y = pos.z = 0.0f;
        MBPlayerDispSet(playerNo, TRUE);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        MBCapsulePlayerPosSet(&work->objWork, playerNo, pathMasu, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 30.0f, 0.0f);
        pos.x = -100.0f;
        pos.y = 0.0f;
        pos.z = -100.0f;
        MBPlayerDispSet(otherNo, TRUE);
        MBPlayerPosFixSnapSet(otherNo, FALSE);
        MBCapsulePlayerPosSet(&work->objWork, otherNo, pathMasu, &pos);
        MBPlayerRotSet(otherNo, 0.0f, 30.0f, 0.0f);
    }
    MBMusFadeOutSpeed(0, 1000);
    MBWipeSpecialFadeOutCreate(2, 30);
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    MBMusPlay(0, 0x12, 0x7F, 0);
    MBAudFXPlay(0x348);
    MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
    if (!starF) {
        MBWinCreate(1, 0x1C0027, 0);
    } else {
        MBWinCreate(1, 0x1C0028, 0);
    }
    MBTopWinWait();
    for (i = 0, candNum = 0; i < MBPlayerTurnNum; i++) {
        checkNo = MBPlayerGrpFindPlayer(i, 0);
        if (DuelPlayerCheck(checkNo, starF)) {
            candNum++;
        }
    }
    if (candNum <= 0) {
        MBAudFXPlay(0x349);
        if (!starF) {
            if (MBPlayerTurnNum == 2) {
                MBWinCreate(1, 0x1C0030, 0);
            } else {
                MBWinCreate(1, 0x1C0031, 0);
            }
        } else if (MBPlayerTurnNum == 2) {
            MBWinCreate(1, 0x1C0035, 0);
        } else {
            MBWinCreate(1, 0x1C0036, 0);
        }
        MBTopWinWait();
        work->flags.duelNoStatusF = TRUE;
        return FALSE;
    }
    if (MBPlayerTurnNum == 2) {
        grp = GwPlayer[playerNo].grp;
        if (grp == 0) {
            target = 1;
        } else {
            target = 0;
        }
        checkNo = MBPlayerGrpFindPlayer(target, 0);
        if (!DuelPlayerCheck(checkNo, starF)) {
            MBAudFXPlay(0x349);
            if (!starF) {
                if (GWTeamFGet()) {
                    MBWinCreate(1, 0x1C0033, 0);
                    MBTopWinInsertMesSet(MBPlayerTagNameMesGet(target), 0);
                } else {
                    MBWinCreate(1, 0x1C0032, 0);
                    MBTopWinInsertMesSet(MBPlayerNameMesGet(target), 0);
                }
            } else if (GWTeamFGet()) {
                MBWinCreate(1, 0x1C0038, 0);
                MBTopWinInsertMesSet(MBPlayerTagNameMesGet(target), 0);
            } else {
                MBWinCreate(1, 0x1C0037, 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(target), 0);
            }
            MBTopWinWait();
            work->flags.duelNoStatusF = TRUE;
            return FALSE;
        }
    } else if (GWTeamFGet()) {
        for (i = 0, candNum = 0; i < MBPlayerTurnNum; i++) {
            if (i != EventGrpGet(playerNo)) {
                candGrp[candNum] = i;
                candBlock[candNum] = 0;
                candNum++;
            }
        }
        for (i = 0; i < candNum; i++) {
            checkNo = MBPlayerGrpFindPlayer(candGrp[i], 0);
            if (DuelPlayerCheck(checkNo, starF)) {
                break;
            }
        }
        if (candNum <= 0 || i >= candNum) {
            if (!starF) {
                MBWinCreate(1, 0x1C0034, 0);
            } else {
                MBWinCreate(1, 0x1C0039, 0);
            }
            MBTopWinWait();
            work->flags.duelNoStatusF = TRUE;
            return FALSE;
        }
        MBAudFXPlay(0x348);
        MBWinCreateChoice(2, 0x1C002E, 0, 0);
        MBTopWinInsertMesSet(MBPlayerTagNameMesGet(candGrp[0]), 0);
        MBTopWinInsertMesSet(MBPlayerTagNameMesGet(candGrp[1]), 1);
        MBTopWinInsertMesSet(MBPlayerTagNameMesGet(candGrp[2]), 2);
        for (i = 0; i < candNum; i++) {
            checkNo = MBPlayerGrpFindPlayer(candGrp[i], 0);
            if (!DuelPlayerCheck(checkNo, starF)) {
                MBTopWinChoiceDisable(i);
                candBlock[i] = 1;
            }
        }
        MBTopWinAttrSet(0x10);
        if (GwPlayer[playerNo].comF) {
            MBComChoiceListDownSet(DuelComChoiceGet(candGrp, candBlock, candNum));
        }
        MBTopWinWait();
        choice = MBTopWinChoiceGet();
        if (choice == candNum) {
            choice = MBRandMod(candNum);
            for (i = 0; i < candNum; i++) {
                if (candBlock[(choice + i) % candNum] == 0) {
                    break;
                }
            }
            choice = (choice + i) % candNum;
        }
        target = candGrp[choice];
    } else {
        for (i = 0, candNum = 0; i < MBPlayerTurnNum; i++) {
            if (i != playerNo) {
                candGrp[candNum] = i;
                candBlock[candNum] = 0;
                candNum++;
            }
        }
        for (i = 0; i < candNum; i++) {
            checkNo = candGrp[i];
            if (DuelPlayerCheck(checkNo, starF)) {
                break;
            }
        }
        if (candNum <= 0 || i >= candNum) {
            if (!starF) {
                MBWinCreate(1, 0x1C0034, 0);
            } else {
                MBWinCreate(1, 0x1C0039, 0);
            }
            MBTopWinWait();
            work->flags.duelNoStatusF = TRUE;
            return FALSE;
        }
        MBAudFXPlay(0x348);
        MBWinCreateChoice(2, 0x1C002E, 0, 0);
        MBTopWinInsertMesSet(MBPlayerNameMesGet(candGrp[0]), 0);
        MBTopWinInsertMesSet(MBPlayerNameMesGet(candGrp[1]), 1);
        MBTopWinInsertMesSet(MBPlayerNameMesGet(candGrp[2]), 2);
        for (i = 0; i < candNum; i++) {
            checkNo = candGrp[i];
            if (!DuelPlayerCheck(checkNo, starF)) {
                MBTopWinChoiceDisable(i);
                candBlock[i] = 1;
            }
        }
        MBTopWinAttrSet(0x10);
        if (GwPlayer[playerNo].comF) {
            MBComChoiceListDownSet(DuelComChoiceGet(candGrp, candBlock, candNum));
        }
        MBTopWinWait();
        choice = MBTopWinChoiceGet();
        if (choice == candNum) {
            choice = MBRandMod(candNum);
            for (i = 0; i < candNum; i++) {
                if (candBlock[(choice + i) % candNum] == 0) {
                    break;
                }
            }
            choice = (choice + i) % candNum;
        }
        target = candGrp[choice];
    }
    MBStatusDispSetAll(FALSE);
    if (!GWTeamFGet()) {
        target0 = target;
        target1 = -1;
    } else {
        target0 = MBPlayerGrpFindPlayer(target, 0);
        target1 = MBPlayerGrpFindPlayer(target, 1);
        if (MBPlayerMoveFlagTeamCheck(target1)) {
            i = target0;
            target0 = target1;
            target1 = i;
        }
    }
    MBMotionShiftSet(model0, 2, 0.0f, 8.0f, 0x40000001);
    MBModelPosGet(model0, &startPos);
    endPos.x = masuPos.x;
    endPos.y = masuPos.y;
    endPos.z = masuPos.z - 200.0f;
    PSVECSubtract(&endPos, &startPos, &pos);
    ang = 180.0 * (atan2(pos.x, pos.z) / M_PI);
    for (i = 1; (u32)i <= 12; i++) {
        t = i / 12.0f;
        MBModelRotSet(model0, 0.0f, MBCapsuleAngleSumLerp(t, 0.0f, ang), 0.0f);
        if (i % 20 == 0) {
            MBAudFXPlay(0x51);
        }
        HuPrcVSleep();
    }
    MBMotionSpeedSet(model0, 2.0f);
    for (i = 1; (u32)i <= 60; i++) {
        t = i / 60.0f;
        MBCapsuleVecChase(t, &startPos, &endPos, &outPos);
        MBModelPosSetV(model0, &outPos);
        if (i % 10 == 0) {
            MBAudFXPlay(0x55);
        }
        HuPrcVSleep();
    }
    MBMotionSpeedSet(model0, 1.0f);
    for (i = 1; (u32)i <= 12; i++) {
        t = i / 12.0f;
        MBModelRotSet(model0, 0.0f, MBCapsuleAngleSumLerp(t, ang, 0.0f), 0.0f);
        if (i % 20 == 0) {
            MBAudFXPlay(0x51);
        }
        HuPrcVSleep();
    }
    MBCapsulePlayerMotShiftSet(model0, 5, 0, 1);
    if (target1 < 0) {
        pos.x = 200.0f;
        pos.y = pos.z = 0.0f;
        MBCapsuleCommonMotionCreate(&work->objWork, target0, 11);
        DuelPlayerDrop(target0, pathMasu, FALSE, &pos);
    } else {
        pos.x = 200.0f;
        pos.y = pos.z = 0.0f;
        MBCapsuleCommonMotionCreate(&work->objWork, target0, 11);
        DuelPlayerDrop(target0, pathMasu, FALSE, &pos);
        pos.x = 100.0f;
        pos.y = 0.0f;
        pos.z = -100.0f;
        MBCapsuleCommonMotionCreate(&work->objWork, target1, 11);
        DuelPlayerDrop(target1, pathMasu, FALSE, &pos);
    }
    MBCapsuleDuelStatusOnSet(playerNo, target0, TRUE);
    MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(30);
    MBPlayerMotionShiftSet(target0, 1, 0.0f, 8.0f, 0x40000001);
    if (target1 >= 0) {
        MBPlayerMotionShiftSet(target1, 1, 0.0f, 8.0f, 0x40000001);
    }
    HuPrcSleep(10);
    MBPlayerRotateStart(target0, -30, 15);
    if (target1 >= 0) {
        MBPlayerRotateStart(target1, -30, 15);
    }
    memset(eventWork, 0, sizeof(EVENTWORK));
    eventWork->unk0 = EventGrpGet(playerNo);
    eventWork->unk4 = EventGrpGet(target0);
    eventWork->playerNum = 2;
    if (GWTeamFGet()) {
        MBAudFXPlay(0x348);
        MBWinCreate(1, 0x1C002A, 0);
        MBTopWinWait();
        EventDuelCharSelect(EventGrpGet(playerNo), EventGrpGet(target0), &eventWork->playerNo[0]);
    } else {
        eventWork->playerNo[0] = playerNo;
        eventWork->playerNo[1] = target0;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (!_CheckFlag(0x10010)) {
            GwPlayer[i].mgCoinBonus = 0;
        }
    }
    MBWinCreate(1, 0x1C0029, 0);
    MBTopWinInsertMesSet(MBPlayerNameMesGet(eventWork->playerNo[0]), 0);
    MBTopWinInsertMesSet(MBPlayerNameMesGet(eventWork->playerNo[1]), 1);
    MBTopWinWait();
    MBPlayerPosGet(eventWork->playerNo[0], &posA);
    MBPlayerPosGet(eventWork->playerNo[1], &posB);
    PSVECSubtract(&posB, &posA, &pos);
    ang = 180.0 * (atan2(pos.x, pos.z) / M_PI);
    MBPlayerRotateStart(eventWork->playerNo[0], (s32)ang, 15);
    PSVECSubtract(&posA, &posB, &pos);
    ang = 180.0 * (atan2(pos.x, pos.z) / M_PI);
    MBPlayerRotateStart(eventWork->playerNo[1], (s32)ang, 15);
    while (!MBPlayerRotateCheck(eventWork->playerNo[0])) {
        HuPrcVSleep();
    }
    MBCapsuleCommonMotionCreate(&work->objWork, eventWork->playerNo[0], 0x10);
    HuPrcVSleep();
    MBCapsuleCommonMotionCreate(&work->objWork, eventWork->playerNo[1], 0x10);
    HuPrcVSleep();
    HuPrcSleep(10);
    MBPlayerMotionShiftSet(eventWork->playerNo[0], 0x10, 0.0f, 8.0f, 0);
    MBPlayerMotionShiftSet(eventWork->playerNo[1], 0x10, 0.0f, 8.0f, 0);
    HuPrcSleep(90);
    return TRUE;
}

static void DuelMgReturnEvent(CAPWORK *work)
{
    EVENTWORK *eventWork = &EventWork;
    s32 playerNo;
    s32 otherNo;
    s32 masuId;
    s32 pathMasu;
    s32 model0;
    s32 oppA;
    s32 oppB;
    s32 winner;
    s32 loser;
    s32 winGrp;
    s32 i;
    s32 loseGrp;
    s32 amount;
    s32 result;
    s32 oppGrp;
    BOOL stealF;
    Vec rot;
    Vec basePos;
    Vec ofs;

    stealF = FALSE;
    playerNo = work->playerNo;
    otherNo = MBPlayerOtherGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    model0 = work->eventModel[0];
    MBMasuPosGet(pathMasu, &basePos);
    oppGrp = eventWork->unk4;
    if (!GWTeamFGet()) {
        oppA = MBPlayerGrpFindPlayer(oppGrp, 0);
        oppB = -1;
        MBPlayerCommonMotionCreate(oppA, 9);
        MBPlayerCommonMotionCreate(oppA, 10);
    } else {
        oppA = MBPlayerGrpFindPlayer(oppGrp, 0);
        oppB = MBPlayerGrpFindPlayer(oppGrp, 1);
        if (MBPlayerMoveFlagTeamCheck(oppB)) {
            i = oppA;
            oppA = oppB;
            oppB = i;
        }
        MBPlayerCommonMotionCreate(oppA, 9);
        MBPlayerCommonMotionCreate(oppA, 10);
        MBPlayerCommonMotionCreate(oppB, 9);
        MBPlayerCommonMotionCreate(oppB, 10);
    }
    MBStatusDispForceSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MBCapsuleDuelStatusOnSet(playerNo, oppA, TRUE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MBModelDispSet(model0, TRUE);
    MBModelRotSet(model0, 0.0f, 0.0f, 0.0f);
    ofs = basePos;
    ofs.z += -200.0f;
    MBModelPosSetV(model0, &ofs);
    ofs.x = ofs.z = 0.0f;
    ofs.y = 100.0f;
    rot.x = -10.0f;
    rot.y = rot.z = 0.0f;
    MBCameraMasuViewSet(pathMasu, &rot, &ofs, 1500.0f, -1.0f, -1);
    MBCameraMotionWait();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    MBCapsulePlayerIdleSet();
    if (otherNo < 0) {
        MBMasuPosGet(pathMasu, &ofs);
        ofs.x += -200.0f;
        MBPlayerDispSet(playerNo, TRUE);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        MBPlayerPosSetV(playerNo, &ofs);
        MBPlayerRotSet(playerNo, 0.0f, 30.0f, 0.0f);
    } else {
        MBMasuPosGet(pathMasu, &ofs);
        ofs.x += -200.0f;
        MBPlayerDispSet(playerNo, TRUE);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        MBPlayerPosSetV(playerNo, &ofs);
        MBPlayerRotSet(playerNo, 0.0f, 30.0f, 0.0f);
        MBMasuPosGet(pathMasu, &ofs);
        ofs.x += -100.0f;
        ofs.z += -100.0f;
        MBPlayerDispSet(otherNo, TRUE);
        MBPlayerPosFixSnapSet(otherNo, FALSE);
        MBPlayerPosSetV(otherNo, &ofs);
        MBPlayerRotSet(otherNo, 0.0f, 30.0f, 0.0f);
    }
    if (oppB < 0) {
        MBMasuPosGet(pathMasu, &ofs);
        ofs.x += 200.0f;
        MBPlayerDispSet(oppA, TRUE);
        MBPlayerPosFixSnapSet(oppA, FALSE);
        MBPlayerPosSetV(oppA, &ofs);
        MBPlayerRotSet(oppA, 0.0f, -30.0f, 0.0f);
    } else {
        MBMasuPosGet(pathMasu, &ofs);
        ofs.x += 200.0f;
        MBPlayerDispSet(oppA, TRUE);
        MBPlayerPosFixSnapSet(oppA, FALSE);
        MBPlayerPosSetV(oppA, &ofs);
        MBPlayerRotSet(oppA, 0.0f, -30.0f, 0.0f);
        MBMasuPosGet(pathMasu, &ofs);
        ofs.x += 100.0f;
        ofs.z += -100.0f;
        MBPlayerDispSet(oppB, TRUE);
        MBPlayerPosFixSnapSet(oppB, FALSE);
        MBPlayerPosSetV(oppB, &ofs);
        MBPlayerRotSet(oppB, 0.0f, -30.0f, 0.0f);
    }
    MBWipeFadeIn();
    winner = -1;
    eventWork->unk2C = winner;
    if (MBMgCoinResultGet(eventWork->playerNo[0]) == MBMgCoinResultGet(eventWork->playerNo[1])) {
        MBAudFXPlay(0x349);
        MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
        MBWinCreate(1, 0x1C0042, 0);
        MBTopWinWait();
        MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
        MBCapsulePlayerMotionSet(playerNo, 0, 10, 1, 0, 0x40000001, 1, 1);
        if (otherNo >= 0) {
            MBPlayerWinLoseVoicePlay(otherNo, 10, 0x207);
            MBCapsulePlayerMotionSet(otherNo, 0, 10, 1, 0, 0x40000001, 1, 1);
        }
        MBPlayerWinLoseVoicePlay(oppA, 10, 0x207);
        MBCapsulePlayerMotionSet(oppA, 0, 10, 1, 0, 0x40000001, 1, 1);
        if (oppB >= 0) {
            MBPlayerWinLoseVoicePlay(oppB, 10, 0x207);
            MBCapsulePlayerMotionSet(oppB, 0, 10, 1, 0, 0x40000001, 1, 1);
        }
        HuPrcSleep(90);
        goto end;
    }
    if (MBMgCoinResultGet(eventWork->playerNo[1]) == 0) {
        winner = eventWork->playerNo[0];
        loser = eventWork->playerNo[1];
    } else {
        winner = eventWork->playerNo[1];
        loser = eventWork->playerNo[0];
    }
    winGrp = EventGrpGet(winner);
    loseGrp = EventGrpGet(loser);
    MBAudFXPlay(0x348);
    MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
    MBWinCreate(1, 0x1C002C, 0);
    MBTopWinInsertMesSet(MBPlayerNameMesGet(winner), 0);
    MBTopWinPlayerDisable(winner);
    MBTopWinWait();
    if (!DuelStarStealCheck()) {
        stealF = TRUE;
    }
    MBCapsuleModelMotionSet(model0, 30, 5, 1, 0, 0x40000001, 1, 1);
    HuPrcSleep(60);
    if (stealF && MBPlayerCoinGet(loser) <= 0) {
        MBAudFXPlay(0x349);
        MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
        MBWinCreate(1, 0x1C0045, 0);
        MBTopWinPlayerDisable(winner);
        MBTopWinInsertMesSet(MBPlayerNameMesGet(loser), 0);
        MBTopWinWait();
        MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        EventLoseVoicePlay(winGrp, TRUE);
        goto end;
    }
    if (!stealF && MBPlayerCoinGet(loser) <= 0 && MBPlayerStarGet(loser) <= 0) {
        MBAudFXPlay(0x349);
        MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
        MBWinCreate(1, 0x1C0046, 0);
        MBTopWinPlayerDisable(winner);
        MBTopWinInsertMesSet(MBPlayerNameMesGet(loser), 0);
        MBTopWinWait();
        MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        EventLoseVoicePlay(winGrp, TRUE);
        goto end;
    }
    MBCapsuleCommonMotionCreate(&work->objWork, winner, 7);
    result = DuelRouletteMain(winner, stealF || MBPlayerStarGet(loser) <= 0);
    DuelRouletteClose();
    switch (result) {
        case 0:
        case 1:
        case 2:
            work->coinManObj = MBCapsuleCoinManCreate();
            MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
            MBAudFXPlay(0x347);
            eventWork->mode = result;
            if (result == 0) {
                MBWinCreate(1, 0x1C003A, 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(winner), 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(loser), 1);
                amount = 10;
            } else if (result == 1) {
                MBWinCreate(1, 0x1C003B, 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(winner), 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(loser), 1);
                amount = (MBPlayerCoinGet(loser) + 1) / 2;
            } else {
                MBWinCreate(1, 0x1C003C, 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(winner), 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(loser), 1);
                amount = 999;
            }
            MBTopWinPlayerDisable(winner);
            MBTopWinWait();
            if (amount > MBPlayerCoinGet(loser)) {
                amount = MBPlayerCoinGet(loser);
            }
            MBCapsulePlayerMotShiftSet(model0, 5, 0, 1);
            if (amount <= 0) {
                MBAudFXPlay(0x349);
                MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
                MBWinCreate(1, 0x1C0040, 0);
                MBTopWinPlayerDisable(winner);
                MBTopWinWait();
                MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
                EventLoseVoicePlay(winGrp, TRUE);
                goto end;
            }
            DuelPlayerCoinApply(work, winner, loser, 0, amount);
            MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
            EventWinVoicePlay(winGrp, FALSE);
            EventLoseVoicePlay(loseGrp, FALSE);
            HuPrcSleep(90);
            break;
        case 3:
            MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
            MBAudFXPlay(0x349);
            if (stealF) {
                MBWinCreate(1, 0x1C0044, 0);
            } else {
                MBWinCreate(1, 0x1C0043, 0);
            }
            MBTopWinInsertMesSet(MBPlayerNameMesGet(winner), 0);
            MBTopWinInsertMesSet(MBPlayerNameMesGet(loser), 1);
            MBTopWinPlayerDisable(winner);
            MBTopWinWait();
            MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
            EventLoseVoicePlay(winGrp, FALSE);
            EventWinVoicePlay(loseGrp, FALSE);
            HuPrcSleep(90);
            break;
        case 4:
        case 5:
            work->starManObj = MBCapsuleStarManCreate();
            MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
            MBAudFXPlay(0x347);
            if (result == 4) {
                MBWinCreate(1, 0x1C003E, 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(winner), 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(loser), 1);
                amount = 1;
            } else {
                MBWinCreate(1, 0x1C003F, 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(winner), 0);
                MBTopWinInsertMesSet(MBPlayerNameMesGet(loser), 1);
                amount = 2;
            }
            MBTopWinPlayerDisable(winner);
            MBTopWinWait();
            DuelPlayerStarApply(work, winner, loser, 0, amount);
            MBCapsuleCommonMotionCreate(&work->objWork, MBPlayerGrpFindPlayer(winGrp, 0), 12);
            MBCapsuleCommonMotionCreate(&work->objWork, MBPlayerGrpFindPlayer(loseGrp, 0), 13);
            if (GWTeamFGet()) {
                MBCapsuleCommonMotionCreate(&work->objWork, MBPlayerGrpFindPlayer(winGrp, 1), 12);
                MBCapsuleCommonMotionCreate(&work->objWork, MBPlayerGrpFindPlayer(loseGrp, 1), 13);
            }
            MBPlayerWinLoseVoicePlay(MBPlayerGrpFindPlayer(winGrp, 0), 12, 0x1FB);
            MBPlayerMotionShiftSet(MBPlayerGrpFindPlayer(winGrp, 0), 12, 0.0f, 8.0f, 0);
            if (GWTeamFGet()) {
                MBPlayerWinLoseVoicePlay(MBPlayerGrpFindPlayer(winGrp, 1), 12, 0x1FB);
                MBPlayerMotionShiftSet(MBPlayerGrpFindPlayer(winGrp, 1), 12, 0.0f, 8.0f, 0);
            }
            MBPlayerMotionShiftSet(MBPlayerGrpFindPlayer(loseGrp, 0), 13, 0.0f, 8.0f, 0);
            if (GWTeamFGet()) {
                MBPlayerMotionShiftSet(MBPlayerGrpFindPlayer(loseGrp, 1), 13, 0.0f, 8.0f, 0);
            }
            HuPrcSleep(12);
            while (!MBPlayerMotionEndCheck(winner) || !MBPlayerMotionEndCheck(loser)) {
                HuPrcVSleep();
            }
            HuPrcSleep(30);
            MBCapsulePlayerIdleSet();
            break;
        default:
            break;
    }
end:
    eventWork->unk2C = winner;
    if (!GWTeamFGet()) {
        MBPlayerCommonMotionKill(playerNo, 12);
        MBPlayerCommonMotionKill(playerNo, 13);
    } else {
        MBPlayerCommonMotionKill(playerNo, 12);
        MBPlayerCommonMotionKill(playerNo, 13);
        MBPlayerCommonMotionKill(otherNo, 12);
        MBPlayerCommonMotionKill(otherNo, 13);
    }
    if (!GWTeamFGet()) {
        MBPlayerCommonMotionKill(oppA, 12);
        MBPlayerCommonMotionKill(oppA, 13);
        MBPlayerCommonMotionKill(oppA, 9);
        MBPlayerCommonMotionKill(oppA, 10);
    } else {
        MBPlayerCommonMotionKill(oppA, 12);
        MBPlayerCommonMotionKill(oppA, 13);
        MBPlayerCommonMotionKill(oppA, 9);
        MBPlayerCommonMotionKill(oppA, 10);
        MBPlayerCommonMotionKill(oppB, 12);
        MBPlayerCommonMotionKill(oppB, 13);
        MBPlayerCommonMotionKill(oppB, 9);
        MBPlayerCommonMotionKill(oppB, 10);
    }
}

static void DuelExitEvent(CAPWORK *work)
{
    EVENTWORK *eventWork = &EventWork;
    s32 playerNo;
    s32 otherNo;
    s32 masuId;
    s32 model;
    Vec *posTbl;
    s32 pathMasu;
    s32 grpNo;
    s32 p0;
    s32 p1;
    s32 tmp;
    Vec masuPos;
    u32 j;
    u32 i;

    if (work->flags.duelNoStatusF) {
        eventWork->unk2C = -1;
        if (EventGrpGet(work->playerNo) == 0) {
            eventWork->unk4 = 1;
        } else {
            eventWork->unk4 = 0;
        }
    }
    playerNo = work->playerNo;
    otherNo = MBPlayerOtherGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    model = work->eventModel[0];
    MBMasuPosGet(pathMasu, &masuPos);
    posTbl = work->posTbl;
    grpNo = eventWork->unk4;
    if (!GWTeamFGet()) {
        p0 = MBPlayerGrpFindPlayer(grpNo, 0);
        p1 = -1;
    } else {
        p0 = MBPlayerGrpFindPlayer(grpNo, 0);
        p1 = MBPlayerGrpFindPlayer(grpNo, 1);
        if (MBPlayerMoveFlagTeamCheck(p1)) {
            tmp = p0;
            p0 = p1;
            p1 = tmp;
        }
    }
    MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
    MBWinCreate(1, 0x1C002D, 0);
    if (eventWork->unk2C >= 0) {
        MBTopWinPlayerDisable(eventWork->unk2C);
    }
    MBTopWinWait();
    MBMotionShiftSet(model, 4, 0.0f, 8.0f, 0x40000001);
    if (!work->flags.duelNoStatusF) {
        MBCapsuleDuelStatusDispSet(playerNo, p0, TRUE);
    }
    MBWipeSpecialFadeInCreate(2, 30);
    MBModelDispSet(model, FALSE);
    for (tmp = 0; tmp < MBPlayerNum; tmp++) {
        MBCapsulePlayerPosSet(&work->objWork, tmp, -1, 0);
        MBPlayerPosSetV(tmp, &posTbl[tmp]);
        MBPlayerRotSet(tmp, 0.0f, 0.0f, 0.0f);
        MBPlayerPosFixSnapSet(tmp, TRUE);
        MBPlayerDispSet(tmp, TRUE);
        MBPlayerMotionSet(tmp, 1, 0x40000001);
    }
    MBCameraPlayerViewNextSnapSet(playerNo, 0);
    MBStatusDispForceSetAll(TRUE);
    MBWipeSpecialFadeOutCreate(2, 45);
    MBMusFadeOutSpeed(0, 1000);
    for (i = 0; i < 600; i++) {
        if (!MBMusCheck(0)) {
            break;
        }
        HuPrcVSleep();
    }
    if (MBMusCheck(0)) {
        MBMusFadeOut(0);
    }
    if (DuelReturnHook != NULL && eventWork->unk2C >= 0 && (eventWork->mode == 4 || eventWork->mode == 5)) {
        DuelReturnHook(eventWork->unk2C);
    }
    for (j = 0; j < 600; j++) {
        if (!MBMusCheck(0)) {
            break;
        }
        HuPrcVSleep();
    }
    if (MBMusCheck(0)) {
        MBMusFadeOut(0);
    }
}

static s32 DuelComChoiceGet(s32 *grpNo, s32 *excludeF, s32 num)
{
    DUELCHOICE choice[4];
    DUELCHOICE tmp;
    DUELCHOICE *cp = choice;
    s32 i = 0;
    s32 choiceNum = 0;
    s32 weightSum = 0;
    s32 j;
    s32 swapA;
    s32 swapNo;
    s32 rand;

    for (cp = choice; i < num; i++) {
        if (excludeF[i] != 0) {
            continue;
        }
        if (GWTeamFGet()) {
            cp->playerNo = MBPlayerGrpFindPlayer(grpNo[i], 0);
            cp->level = GwPlayer[cp->playerNo].level;
        } else {
            cp->playerNo = grpNo[i];
            cp->level = GwPlayer[grpNo[i]].level;
        }
        switch (cp->level) {
            case 0:
                cp->weight = 80;
                break;
            case 1:
                cp->weight = 50;
                break;
            case 2:
                cp->weight = 20;
                break;
            default:
                cp->weight = 5;
                break;
        }
        weightSum += cp->weight;
        choiceNum++;
        cp++;
    }
    for (i = 0; i < 64; i++) {
        swapA = i % choiceNum;
        swapNo = MBRandMod(choiceNum);
        tmp = choice[swapA];
        choice[swapA] = choice[swapNo];
        choice[swapNo] = tmp;
    }
    for (i = 0; i < choiceNum - 1; i++) {
        for (j = i + 1; j < choiceNum; j++) {
            if (choice[i].weight < choice[j].weight) {
                tmp = choice[i];
                choice[i] = choice[j];
                choice[j] = tmp;
            }
        }
    }
    rand = (s32)(weightSum * MBRandFloat());
    for (i = 0, weightSum = 0, cp = choice; i < choiceNum; i++, cp++) {
        weightSum += cp->weight;
        if (weightSum >= rand) {
            break;
        }
    }
    return i;
}

static void DuelPlayerDrop(s32 playerNo, s32 masuId, BOOL snapF, Vec *offset)
{
    Vec masuPos;
    Vec out;
    Vec src;
    Vec dst;
    u32 i;

    MBPlayerPosFixSnapSet(playerNo, FALSE);
    MBMasuPosGet(masuId, &masuPos);
    PSVECAdd(&masuPos, offset, &src);
    dst = src;
    dst.y += 1000.0f;
    MBPlayerDispSet(playerNo, TRUE);
    MBPlayerMotionSet(playerNo, 11, 0x40000001);
    for (i = 1; i <= 30; i++) {
        float t = (s32)i / 30.0f;
        MBCapsuleVecChase(sin(M_PI * (90.0f * (1.0f - t)) / 180.0), &src, &dst, &out);
        MBPlayerPosSetV(playerNo, &out);
        HuPrcVSleep();
    }
    if (snapF) {
        MBPlayerPosFixSnapSet(playerNo, TRUE);
    }
    omVibrate(playerNo, 20, 4, 4);
}

static s32 DuelRouletteMain(s32 playerNo, BOOL starF)
{
    static s32 rouletteData[4][6][2] = {
        { { 0, 6 }, { 1, 5 }, { 2, 2 }, { 3, 5 }, { 4, 2 }, { 5, 0 } },
        { { 0, 5 }, { 1, 5 }, { 2, 2 }, { 3, 2 }, { 4, 4 }, { 5, 2 } },
        { { 0, 2 }, { 1, 6 }, { 2, 3 }, { 3, 1 }, { 4, 4 }, { 5, 4 } },
        { { 0, 0 }, { 1, 4 }, { 2, 5 }, { 3, 0 }, { 4, 4 }, { 5, 6 } },
    };
    static Vec roulettePos[2] = { { 288.0f, 130.0f, 1000.0f }, { 288.0f, 130.0f, 1000.0f } };
    static s32 rouletteAnmNo[6] = { 2, 3, 4, 5, 0, 1 };
    static SAIROULETTEDATA saiData = { 0xF0057, 1, 0, NULL, 0, 1, 0 };
    s32 listA[64];
    s32 listB[16];
    s32 level = GwPlayer[playerNo].level;
    s32 numB;
    s32 numA;
    s32 idxA;
    s32 idxB;
    s32 timer;
    s32 i;
    s32 j;
    s32 a;
    s32 b;
    float t;
    float scale;
    Vec pos;
    Vec pos2;

    for (i = 0, numA = 0, numB = 0; i < 6; i++) {
        if (starF) {
            if (rouletteData[level][i][0] == 4 || rouletteData[level][i][0] == 5) {
                continue;
            }
        }
        if (rouletteData[level][i][1] <= 0) {
            continue;
        }
        if (GWPartyGet() == 0) {
            if (rouletteData[level][i][0] == 5) {
                continue;
            }
        }
        for (j = 0; j < rouletteData[level][i][1]; j++) {
            listA[numA] = rouletteData[level][i][0];
            numA++;
        }
        listB[numB] = rouletteData[level][i][0];
        numB++;
    }
    for (i = 0; i < numA * 5; i++) {
        a = i % numA;
        b = MBRandMod(numA);
        j = listA[a];
        listA[a] = listA[b];
        listA[b] = j;
    }
    for (i = 0; i < numB * 5; i++) {
        a = i % numB;
        b = MBRandMod(numB);
        j = listB[a];
        listB[a] = listB[b];
        listB[b] = j;
    }
    if (listB[0] == 3) {
        a = 0;
        b = 1;
        j = listB[a];
        listB[a] = listB[b];
        listB[b] = j;
    }
    idxA = 0;
    timer = 0;
    DuelRouletteSaiHitF = 0;
    idxB = 0;
    RouletteFaceAnim = HuSprAnimRead(HuDataSelHeapReadNum(0x10001B, 0x10000000, HEAP_DATA));
    RouletteModel = MBModelCreate(0xF0055, NULL, FALSE);
    MBModelDispSet(RouletteModel, FALSE);
    MBModelLayerSet(RouletteModel, 0);
    MBModelCameraSet(RouletteModel, 4);
    Hu3D2Dto3D((HuVecF *)&roulettePos[0], 4, (HuVecF *)&pos);
    MBModelPosSetV(RouletteModel, &pos);
    RouletteModelAnim = (s16)Hu3DAnimCreate(RouletteFaceAnim, MBModelIDGet(RouletteModel), "s3_ev6601");
    Hu3DAnmNoSet(RouletteModelAnim, (u16)rouletteAnmNo[listB[0]]);
    MBModelDispSet(RouletteModel, TRUE);
    for (i = 1; (u32)i <= 30; i++) {
        t = i / 30.0f;
        scale = 0.6f * sin(M_PI * (90.0f * t) / 180.0);
        MBModelScaleSet(RouletteModel, scale, scale, scale);
        HuPrcVSleep();
    }
    MBSaiExec(playerNo, &saiData, NULL, -1, NULL);
    MBSaiHitHookSet(playerNo, DuelRouletteSaiHitHook);
    do {
        HuPrcVSleep();
        timer--;
        if (timer <= 0) {
            MBAudFXPlay(0x42B);
            timer = 3;
            idxA++;
            if (idxA >= numA) {
                idxA = 0;
            }
            idxB++;
            if (idxB >= numB) {
                idxB = 0;
            }
            Hu3DAnmNoSet(RouletteModelAnim, (u16)rouletteAnmNo[listB[idxB]]);
        }
    } while (!DuelRouletteSaiHitF);
    MBAudFXPlay(0x42C);
    Hu3DAnmNoSet(RouletteModelAnim, (u16)rouletteAnmNo[listA[idxA]]);
    for (i = 1; (u32)i <= 12; i++) {
        t = i / 12.0f;
        scale = 0.6f * (1.0 + 0.25 * sin(M_PI * (180.0f * t) / 180.0));
        MBModelScaleSet(RouletteModel, scale, scale, scale);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    Hu3D2Dto3D((HuVecF *)&roulettePos[1], 4, (HuVecF *)&pos2);
    for (i = 1; (u32)i <= 60; i++) {
        t = i / 60.0f;
        scale = 0.6f + 0.15f * sin(M_PI * (720.0f * t) / 180.0);
        MBModelScaleSet(RouletteModel, scale, scale, scale);
        HuPrcVSleep();
    }
    return listA[idxA];
}

static void DuelRouletteClose(void)
{
    u32 i;
    for (i = 1; i <= 30; i++) {
        float t = (s32)i / 30.0f;
        float scale = 0.6f * cos(M_PI * (90.0f * t) / 180.0);
        MBModelScaleSet(RouletteModel, scale, scale, scale);
        HuPrcVSleep();
    }
    Hu3DAnimKill(RouletteModelAnim);
    RouletteModelAnim = -1;
    HuSprAnimKill(RouletteFaceAnim);
    RouletteFaceAnim = NULL;
    MBModelKill(RouletteModel);
    RouletteModel = -1;
}

static void DuelRouletteSaiHitHook(void)
{
    DuelRouletteSaiHitF = TRUE;
}

static BOOL DuelStarStealCheck(void)
{
    BOOL partyF = GwSystem.partyF;
    s32 boardNo;
    if (partyF) {
        boardNo = GwSystem.boardNo;
        if (boardNo != 4) {
            goto ret_true; // MATCH HACK
        }
    }
    return FALSE;
ret_true:
    return TRUE;
}

static BOOL DuelPlayerCheck(s32 playerNo, BOOL starF)
{
    if (!starF) {
        if (MBPlayerStarGet(playerNo) <= 0 && MBPlayerCoinGet(playerNo) <= 0) {
            return FALSE;
        }
    } else {
        if (MBPlayerCoinGet(playerNo) <= 0) {
            return FALSE;
        }
    }
    return TRUE;
}

static void DuelPlayerCoinApply(CAPWORK *work, s32 playerNo1, s32 playerNo2, s32 coinNum1, s32 coinNum2)
{
    Vec playerPos1;
    Vec playerPos2;
    s32 coinDelay = 1;
    s32 coinAddNum;

    MBPlayerPosGet(playerNo1, &playerPos1);
    playerPos1.y += 150.0f;
    MBPlayerPosGet(playerNo2, &playerPos2);
    playerPos2.y += 150.0f;
    if (coinNum1 + coinNum2 < 20) {
        coinDelay = 5;
    } else if (coinNum1 + coinNum2 < 40) {
        coinDelay = 4;
    } else if (coinNum1 + coinNum2 < 60) {
        coinDelay = 3;
    } else if (coinNum1 + coinNum2 < 80) {
        coinDelay = 2;
    } else {
        coinDelay = 1;
    }
    do {
        if (coinNum1 > 0 && MBPlayerCoinGet(playerNo1) > 0) {
            if ((coinAddNum = MBCapsuleCoinManAdd(work->coinManObj, &playerPos1, &playerPos2, playerNo2, TRUE)) != 0) {
                MBPlayerCoinAdd(playerNo1, -coinAddNum);
                coinNum1 -= coinAddNum;
            }
        }
        if (MBPlayerCoinGet(playerNo1) <= 0) {
            coinNum1 = 0;
        }
        if (coinNum2 > 0 && MBPlayerCoinGet(playerNo2) > 0) {
            if ((coinAddNum = MBCapsuleCoinManAdd(work->coinManObj, &playerPos2, &playerPos1, playerNo1, TRUE)) != 0) {
                MBPlayerCoinAdd(playerNo2, -coinAddNum);
                coinNum2 -= coinAddNum;
            }
        }
        if (MBPlayerCoinGet(playerNo2) <= 0) {
            coinNum2 = 0;
        }
        HuPrcSleep(coinDelay);
    } while (coinNum1 > 0 || coinNum2 > 0 || MBCapsuleCoinManNumGet(work->coinManObj) > 0);
    MBAudFXPlay(4);
}

static void DuelPlayerStarApply(CAPWORK *work, s32 playerNo1, s32 playerNo2, s32 starNum1, s32 starNum2)
{
    Vec playerPos1;
    Vec playerPos2;
    s32 starDelay;
    s32 starAddNum;

    if (starNum1 + starNum2 < 5) {
        starDelay = 15;
    } else if (starNum1 + starNum2 < 10) {
        starDelay = 12;
    } else if (starNum1 + starNum2 < 15) {
        starDelay = 10;
    } else if (starNum1 + starNum2 < 20) {
        starDelay = 8;
    } else {
        starDelay = 4;
    }
    MBPlayerPosGet(playerNo1, &playerPos1);
    playerPos1.y += 150.0f;
    MBPlayerPosGet(playerNo2, &playerPos2);
    playerPos2.y += 150.0f;
    do {
        if (starNum1 > 0 && MBPlayerStarGet(playerNo1) > 0) {
            starAddNum = MBCapsuleStarManAdd(work->starManObj, &playerPos1, &playerPos2, playerNo2, TRUE);
            if (starAddNum != 0) {
                MBPlayerStarAdd(playerNo1, -starAddNum);
                starNum1 -= starAddNum;
            }
        }
        if (MBPlayerStarGet(playerNo1) <= 0) {
            starNum1 = 0;
        }
        if (starNum2 > 0 && MBPlayerStarGet(playerNo2) > 0) {
            starAddNum = MBCapsuleStarManAdd(work->starManObj, &playerPos2, &playerPos1, playerNo1, TRUE);
            if (starAddNum != 0) {
                MBPlayerStarAdd(playerNo2, -starAddNum);
                starNum2 -= starAddNum;
            }
        }
        if (MBPlayerStarGet(playerNo2) <= 0) {
            starNum2 = 0;
        }
        HuPrcSleep(starDelay);
    } while (starNum1 > 0 || starNum2 > 0 || MBCapsuleStarManNumGet(work->starManObj) > 0);
}

void MBDuelReturnHookSet(DUELHOOK hook)
{
    DuelReturnHook = hook;
}
void MBCapsuleMic(void)
{
    static s8 guideMotTbl[] = { 1, 2, 3, 4, 5, 6, 7, 8, -1, 0 };
    CAPWORK *work = HuPrcCurrentGet()->property;
    EVENTWORK *eventWork = &EventWork;
    s32 playerNo = work->playerNo;
    s32 otherNo = MBPlayerOtherGet(playerNo);
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 pathMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    Vec masuPos;
    Vec pos;
    Vec playerPos[8];
    void *guide;
    s32 guideModel;
    s32 model1;
    s32 i;

    MBMasuPosGet(pathMasu, &masuPos);
    MBPauseMicEnableSet(FALSE);
    if (work->flags.micReturnF) {
        MBPlayerCommonMotionCreate(playerNo, 5);
        MBPlayerCommonMotionCreate(playerNo, 9);
        MBPlayerCommonMotionCreate(playerNo, 10);
        if (otherNo >= 0) {
            MBPlayerCommonMotionCreate(otherNo, 5);
            MBPlayerCommonMotionCreate(otherNo, 9);
            MBPlayerCommonMotionCreate(otherNo, 10);
        }
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    MBCapsuleReadyWait(work);
    work->explodeEff = MBCapsuleExplodeEffCreate();
    work->coinEff = MBCapsuleCoinEffCreate();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerPosGet(i, &playerPos[i]);
    }
    MBMasuPosGet(pathMasu, &pos);
    pos.x += 200.0f;
    guide = MBGuideCreateFlag(&pos, guideMotTbl, FALSE, FALSE, TRUE);
    guideModel = MBGuideModelGet(guide);
    MBMotionSet(guideModel, 1, 0x40000001);
    MBModelDispSet(guideModel, FALSE);
    model1 = MBCapsuleModelCreate(&work->objWork, 0x10001C, NULL, 1, 2, 0);
    MBCapsuleModelPosSet(&work->objWork, model1, masuId, NULL);
    MBMasuPosGet(pathMasu, &pos);
    pos.x += 200.0f;
    MBModelPosSetV(model1, &pos);
    MBModelDispSet(model1, FALSE);
    work->eventModel[0] = guideModel;
    work->eventModel[1] = model1;
    work->posTbl = playerPos;
    if (!work->flags.micReturnF) {
        if (MicMainEvent(work)) {
            if ((EventAllComCheck() && !GWMgComDispGet()) || MBMgMicNoGet() <= 0) {
                for (i = 0; i < MBPlayerNum; i++) {
                    if (MBRandFloat() > 0.3f) {
                        MBMgCoinResultSet(i, 10);
                    }
                }
                MBWipeFadeOut();
                MicMgReturnEvent(work);
            } else {
                MBWinCreate(1, 0x1C004B, 0);
                MBTopWinWait();
                MBCapsulePlayerMotShiftSet(guideModel, 5, 0, 1);
                EventGroupSetup(FALSE);
                MBMgCallMic();
            }
        }
    } else {
        MBMusPlay(0, 0x13, 0x7F, 0);
        MicMgReturnEvent(work);
    }
    MicExitEvent(work);
    MBPauseMicEnableSet(TRUE);
    MBGuideKill(guide);
    HuPrcEnd();
}

void MBCapsuleMicDestroy(void) {}

static BOOL MicMainEvent(CAPWORK *work)
{
    EVENTWORK *eventWork = &EventWork;
    BOOL result = TRUE;
    s32 playerNo = work->playerNo;
    s32 i;
    s32 choice;
    s32 otherNo = MBPlayerOtherGet(playerNo);
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 pathMasu = masuId;
    s32 model0 = work->eventModel[0];
    s32 model1 = work->eventModel[1];
    s32 coinNum;
    s32 grpNo;
    float t;
    Vec masuPos;
    Vec out;
    Vec endPos;
    Vec startPos;
    Vec camOfs;
    char buf[8];

    MBMasuPosGet(pathMasu, &masuPos);
    MBMusFadeOutSpeed(0, 1000);
    omVibrate(playerNo, 20, 4, 4);
    MBPlayerCommonMotionCreate(playerNo, 20);
    if (otherNo >= 0) {
        MBPlayerCommonMotionCreate(otherNo, 20);
    }
    MBPlayerRotateStart(playerNo, 0.0f, 15);
    if (otherNo >= 0) {
        MBPlayerRotateStart(otherNo, 0.0f, 15);
    }
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 20, 0.0f, 8.0f, 0);
    if (otherNo >= 0) {
        MBPlayerMotionShiftSet(otherNo, 20, 0.0f, 8.0f, 0);
    }
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    MBMusJinglePlay(0x62);
    camOfs.x = camOfs.z = 0.0f;
    camOfs.y = 100.0f;
    MBCameraMasuViewSet(masuId, NULL, &camOfs, 1500.0f, -1.0f, 60);
    MBCameraMotionWait();
    MBAudFXPlay(0x43D);
    MicPlayerEnter(playerNo, otherNo, model1, masuId, FALSE);
    MBMasuPosGet(masuId, &masuPos);
    endPos.x = 150.0f + masuPos.x;
    endPos.y = 300.0f + masuPos.y;
    endPos.z = masuPos.z;
    startPos = endPos;
    startPos.y += 700.0f;
    MBModelDispSet(model0, TRUE);
    MBMotionSet(model0, 8, 0);
    for (i = 1; (u32)i <= 60; i++) {
        t = i / 60.0f;
        MBCapsuleVecChase(cos(M_PI * (90.0f * t) / 180.0), &endPos, &startPos, &out);
        MBModelPosSetV(model0, &out);
        MBModelRotSet(model0, 0.0f, -30.0f, 0.0f);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x63);
    HuPrcSleep(12);
    MBPlayerRotateStart(playerNo, 30.0f, 15);
    if (otherNo >= 0) {
        MBPlayerRotateStart(otherNo, 30.0f, 15);
    }
    MBMusPlay(0, 0x13, 0x7F, 0);
    MBAudFXPlay(0x348);
    MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
    MBWinCreate(1, 0x1C0047, 0);
    MBTopWinWait();
    if (!HuMCMicGet()) {
        HuPrcSleep(12);
        MBCapsuleModelMotionSet(model0, 0, 7, 1, 0, 0x40000001, 1, 1);
        MBAudFXPlay(0x349);
        MBWinCreate(1, 0x1C0050, 0);
        MBTopWinWait();
        EventLoseVoicePlay(EventGrpGet(playerNo), TRUE);
        result = FALSE;
    } else {
        MBWinCreate(1, 0x1C0048, 0);
        MBTopWinWait();
        MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        if (MBPlayerCoinGet(playerNo) <= 0) {
            HuPrcSleep(12);
            MBCapsuleModelMotionSet(model0, 0, 7, 1, 0, 0x40000001, 1, 1);
            MBAudFXPlay(0x349);
            MBWinCreate(1, 0x1C004C, 0);
            MBTopWinWait();
            EventLoseVoicePlay(EventGrpGet(playerNo), TRUE);
            result = FALSE;
        } else {
            coinNum = 1;
            do {
                coinNum = MicCoinNumMain(playerNo, coinNum);
                MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
                MBWinCreate(1, 0x1C0049, 0);
                sprintf(buf, "%d", coinNum);
                MBTopWinInsertMesSet((u32)buf, 0);
                MBTopWinWait();
                MBAudFXPlay(0x348);
                MBWinCreateChoice(2, 0x1C004A, 0, 0);
                sprintf(buf, "%d", coinNum * 2);
                MBTopWinInsertMesSet((u32)buf, 0);
                if (GwPlayer[playerNo].comF) {
                    MBComChoiceListRightSet(0);
                }
                MBTopWinWait();
                choice = MBTopWinChoiceGet();
            } while (choice != 0);
            grpNo = EventGrpGet(playerNo);
            MBCoinAddExec(0, grpNo, -coinNum, -1, TRUE, FALSE, FALSE, TRUE, 1, 1);
            memset(eventWork, 0, sizeof(EVENTWORK));
            eventWork->unk0 = playerNo;
            eventWork->mode = 0;
            eventWork->unk34[0] = coinNum;
            eventWork->playerNum = 1;
            eventWork->playerNo[0] = eventWork->unk0;
            for (i = 0; i < MBPlayerNum; i++) {
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[i].mgCoinBonus = 0;
                }
            }
        }
    }
    return result;
}

static void MicMgReturnEvent(CAPWORK *work)
{
    EVENTWORK *eventWork = &EventWork;
    s32 playerNo = work->playerNo;
    s32 otherNo = MBPlayerOtherGet(playerNo);
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 i;
    s32 pathMasu = masuId;
    s32 model0 = work->eventModel[0];
    s32 model1 = work->eventModel[1];
    Vec masuPos;
    Vec modelPos;
    Vec pos;
    char buf[8];

    MBMasuPosGet(pathMasu, &masuPos);
    MBMasuPosGet(masuId, &masuPos);
    modelPos.x = 150.0f + masuPos.x;
    modelPos.y = 300.0f + masuPos.y;
    modelPos.z = masuPos.z;
    MBModelDispSet(model0, TRUE);
    MBModelPosSetV(model0, &modelPos);
    MBModelRotSet(model0, 0.0f, -30.0f, 0.0f);
    MBMotionSet(model0, 1, 0x40000001);
    MicPlayerEnter(playerNo, otherNo, model1, masuId, TRUE);
    HuPrcSleep(2);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerPosFixSnapSet(i, TRUE);
    }
    MBPlayerPosResetAll();
    HuPrcSleep(2);
    if (otherNo < 0) {
        MBMasuPosGet(pathMasu, &pos);
        pos.x += -150.0f;
        pos.y += 300.0f;
        MBPlayerDispSet(playerNo, TRUE);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 30.0f, 0.0f);
        MBPlayerCommonMotionCreate(playerNo, 12);
        MBPlayerCommonMotionCreate(playerNo, 13);
    } else {
        MBMasuPosGet(pathMasu, &pos);
        pos.x += -150.0f;
        pos.y += 300.0f;
        MBPlayerDispSet(playerNo, TRUE);
        MBPlayerPosFixSnapSet(playerNo, FALSE);
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 30.0f, 0.0f);
        MBPlayerCommonMotionCreate(playerNo, 12);
        MBPlayerCommonMotionCreate(playerNo, 13);
        MBMasuPosGet(pathMasu, &pos);
        pos.x += -50.0f;
        pos.y += 300.0f;
        pos.z += -100.0f;
        MBPlayerDispSet(otherNo, TRUE);
        MBPlayerPosFixSnapSet(otherNo, FALSE);
        MBPlayerPosSetV(otherNo, &pos);
        MBPlayerRotSet(otherNo, 0.0f, 30.0f, 0.0f);
        MBPlayerCommonMotionCreate(otherNo, 12);
        MBPlayerCommonMotionCreate(otherNo, 13);
    }
    MBWipeFadeIn();
    if (MBMgCoinResultGet(eventWork->unk0) > 0) {
        HuPrcSleep(12);
        MBCapsuleModelMotionSet(model0, 0, 6, 3, 0, 0x40000001, 1, 1);
        MBAudFXPlay(0x347);
        MBWinCreate(1, 0x1C004D, 0);
        sprintf(buf, "%d", eventWork->unk34[0] * 2);
        MBTopWinInsertMesSet((u32)buf, 0);
        MBTopWinWait();
        MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        EventGrpCoinAdd(EventGrpGet(playerNo), eventWork->unk34[0] * 2);
        EventWinVoicePlay(EventGrpGet(playerNo), TRUE);
    } else {
        HuPrcSleep(12);
        MBCapsuleModelMotionSet(model0, 0, 7, 1, 0, 0x40000001, 1, 1);
        MBAudFXPlay(0x349);
        MBWinCreate(1, 0x1C004E, 0);
        sprintf(buf, "%d", eventWork->unk34[0]);
        MBTopWinInsertMesSet((u32)buf, 0);
        MBTopWinWait();
        MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
        EventLoseVoicePlay(EventGrpGet(playerNo), TRUE);
    }
    MBPlayerCommonMotionKill(playerNo, 12);
    MBPlayerCommonMotionKill(playerNo, 13);
    if (otherNo >= 0) {
        MBPlayerCommonMotionKill(otherNo, 12);
        MBPlayerCommonMotionKill(otherNo, 13);
    }
}

static void MicExitEvent(CAPWORK *work)
{
    s32 playerNo;
    s32 otherNo;
    Vec *posTbl;
    s32 masuId;
    s32 pathMasu;
    s32 model0;
    s32 model1;
    Vec masuPos;
    Vec out;
    Vec src;
    Vec dst;
    u32 i;
    u32 j;
    float t;

    playerNo = work->playerNo;
    otherNo = MBPlayerOtherGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    pathMasu = masuId;
    model0 = work->eventModel[0];
    model1 = work->eventModel[1];
    posTbl = work->posTbl;
    MBMasuPosGet(pathMasu, &masuPos);
    HuPrcSleep(12);
    MBMotionShiftSet(model0, 3, 0.0f, 8.0f, 0x40000001);
    MBWinCreate(1, 0x1C004F, 0);
    MBTopWinWait();
    MBModelPosGet(model0, &src);
    dst.x = src.x;
    dst.y = 700.0f + src.y;
    dst.z = src.z;
    MBMotionShiftSet(model0, 8, 0.0f, 8.0f, 0);
    HuPrcSleep(24);
    MBMotionSpeedSet(model0, 0.5f);
    MBAudFXPlay(0x61);
    for (i = 1; i < 30; i++) {
        t = (s32)i / 30.0f;
        MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &src, &dst, &out);
        MBModelPosSetV(model0, &out);
        HuPrcVSleep();
    }
    MBModelDispSet(model0, FALSE);
    MBMotionSpeedSet(model1, -1.0f);
    MBCameraPlayerViewNextSet(playerNo, 0);
    MicPlayerExit(playerNo, otherNo, posTbl);
    MBPlayerPosFixAll(FALSE);
    MBMusFadeOutSpeed(0, 1000);
    MBPlayerRotateStart(playerNo, 0.0f, 15);
    if (otherNo >= 0) {
        MBPlayerRotateStart(otherNo, 0.0f, 15);
    }
    MBStatusDispSetAll(TRUE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MBCameraMotionWait();
    for (j = 0; j < 600; j++) {
        if (!MBMusCheck(0)) {
            break;
        }
        HuPrcVSleep();
    }
    if (MBMusCheck(0)) {
        MBMusFadeOut(0);
    }
}

static void MicPlayerEnter(s32 playerNo0, s32 playerNo1, s32 model, s32 masuId, s32 modelF)
{
    static Vec posTbl[2] = { { -150.0f, 0.0f, 0.0f }, { -50.0f, 0.0f, -100.0f } };
    static float playerYOfsTbl[2] = { 250.0f, 350.0f };
    static s32 playerMaxTimeOfsTbl[2] = { 30, 45 };
    s32 playerNo[2];
    s32 motion[2];
    Vec modelPos;
    Vec out[2];
    Vec diff[2];
    Vec srcPos[2];
    Vec raisedPos[2];
    Vec dstPos[2];
    Vec camOfs;
    Vec camRot;
    MBVIEW view;
    s32 doneF[2];
    s32 playerNum;
    s32 maxTime;
    s32 backup;
    s32 time;
    s32 i;
    u32 frame;
    float t;

    playerNo[0] = playerNo0;
    playerNo[1] = playerNo1;
    if (playerNo[1] >= 0) {
        playerNum = 2;
    } else {
        playerNum = 1;
    }
    MBCameraViewGet(0, &view);
    MBModelPosGet(model, &modelPos);
    for (i = 0; i < playerNum; i++) {
        MBPlayerPosGet(playerNo[i], &srcPos[i]);
        raisedPos[i].x = srcPos[i].x;
        raisedPos[i].y = 300.0f + srcPos[i].y;
        raisedPos[i].z = srcPos[i].z;
        dstPos[i].x = modelPos.x;
        dstPos[i].y = 300.0f + modelPos.y;
        dstPos[i].z = modelPos.z;
        PSVECAdd(&dstPos[i], &posTbl[i], &dstPos[i]);
        PSVECSubtract(&srcPos[i], &modelPos, &diff[i]);
        motion[i] = MBPlayerMotionCreate(playerNo[i], 0xB00008);
        backup = MBPlayerMotionBackupGet(playerNo[i]);
        time = (s32)MBPlayerMotionTimeGet(playerNo[i]);
        MBPlayerMotionSet(playerNo[i], motion[i], 0);
        maxTime = (s32)MBPlayerMotionMaxTimeGet(playerNo[i]);
        MBPlayerMotionSet(playerNo[i], backup, 0);
        MBPlayerMotionTimeSet(playerNo[i], time);
        MBPlayerMotionShiftSet(playerNo[i], motion[i], maxTime, 8.0f, 0);
        MBPlayerPosFixSnapSet(playerNo[i], FALSE);
    }
    if (modelF) {
        MBModelDispSet(model, TRUE);
        MBMotionTimeSet(model, MBMotionMaxTimeGet(model));
        for (i = 0; i < playerNum; i++) {
            MBPlayerPosSetV(playerNo[i], &dstPos[i]);
            MBPlayerMotionSet(playerNo[i], 1, 0x40000001);
        }
        camOfs.x = camOfs.z = 0.0f;
        camOfs.y = 400.0f;
        camRot.x = -20.0f;
        camRot.y = camRot.z = 0.0f;
        MBCameraMasuViewSet(masuId, &camRot, &camOfs, view.zoom, -1.0f, -1);
        MBCameraMotionWait();
    } else {
        camOfs.x = camOfs.z = 0.0f;
        camOfs.y = 400.0f;
        camRot.x = -20.0f;
        camRot.y = camRot.z = 0.0f;
        MBCameraMasuViewSet(masuId, &camRot, &camOfs, view.zoom, -1.0f, 24);
        MBModelDispSet(model, TRUE);
        MBMotionTimeSet(model, 0.0f);
        MBMotionSpeedSet(model, 0.5f);
        HuPrcSleep(7);
        for (frame = 1; frame <= 9; frame++) {
            t = (s32)frame / 9.0f;
            for (i = 0; i < playerNum; i++) {
                MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &srcPos[i], &raisedPos[i], &out[i]);
                MBPlayerPosSetV(playerNo[i], &out[i]);
            }
            HuPrcVSleep();
        }
        for (i = 0; i < playerNum; i++) {
            MBPlayerMotionSpeedSet(playerNo[i], -0.5f);
        }
        for (i = 0; i < playerNum; i++) {
            doneF[i] = FALSE;
        }
        frame = 0;
        do {
            frame++;
            for (i = 0; i < playerNum; i++) {
                if (!doneF[i]) {
                    t = (s32)frame / (float)playerMaxTimeOfsTbl[i];
                    if (t > 1.0f) {
                        t = 1.0f;
                    }
                    MBCapsuleVecChase(t, &raisedPos[i], &dstPos[i], &out[i]);
                    out[i].y += playerYOfsTbl[i] * sin(M_PI * (180.0f * t) / 180.0);
                    MBPlayerPosSetV(playerNo[i], &out[i]);
                    if (t >= 1.0f) {
                        MBPlayerMotionShiftSet(playerNo[i], 1, 0.0f, 8.0f, 0x40000001);
                        doneF[i] = TRUE;
                    }
                }
            }
            HuPrcVSleep();
            for (i = 0; i < playerNum; i++) {
                if (!doneF[i]) {
                    break;
                }
            }
        } while (i < playerNum);
        HuPrcSleep(12);
    }
    for (i = 0; i < playerNum; i++) {
        MBPlayerMotionKill(playerNo[i], motion[i]);
    }
}

static void MicPlayerExit(s32 playerNo0, s32 playerNo1, Vec *posTbl)
{
    static float playerYOfsTbl[2] = { 250.0f, 350.0f };
    static s32 playerMaxTimeOfsTbl[2] = { 30, 45 };
    s32 playerNo[2];
    s32 doneF[2];
    Vec outPos[2];
    Vec srcPos[2];
    Vec dstPos[2];
    s32 playerNum;
    s32 frame;
    s32 i;
    float t;

    playerNo[0] = playerNo0;
    playerNo[1] = playerNo1;
    if (playerNo[1] >= 0) {
        playerNum = 2;
    } else {
        playerNum = 1;
    }
    for (i = 0; i < playerNum; i++) {
        MBPlayerPosGet(playerNo[i], &srcPos[i]);
        dstPos[i] = posTbl[playerNo[i]];
        MBPlayerMotionShiftSet(playerNo[i], 5, 0.0f, 8.0f, 0);
    }
    for (i = 0; i < playerNum; i++) {
        doneF[i] = FALSE;
    }
    frame = 0;
    do {
        frame++;
        for (i = 0; i < playerNum; i++) {
            if (doneF[i]) {
                continue;
            }
            t = (float)frame / (float)playerMaxTimeOfsTbl[i];
            if (t > 1.0f) {
                t = 1.0f;
            }
            MBCapsuleVecChase(t, &srcPos[i], &dstPos[i], &outPos[i]);
            outPos[i].y += playerYOfsTbl[i] * sin(M_PI * (180.0f * t) / 180.0);
            MBPlayerPosSetV(playerNo[i], &outPos[i]);
            if (t >= 1.0f) {
                MBPlayerMotionShiftSet(playerNo[i], 1, 0.0f, 8.0f, 0x40000001);
                MBPlayerPosFixSnapSet(playerNo[i], TRUE);
                doneF[i] = TRUE;
            }
        }
        HuPrcVSleep();
        for (i = 0; i < playerNum; i++) {
            if (!doneF[i]) {
                break;
            }
        }
    } while (i < playerNum);
}

static s32 MicCoinNumMain(s32 playerNo, s32 startNum)
{
    static u32 fileTbl[5] = { 0x10001D, 0x10001F, 0x10001E, 0x10001E, 0x10001E };
    static s32 prioTbl[5] = { 0x7FFF, 0x7FF0, 0x7FF0, 0x7FF0, 0x7FF0 };
    static float posTbl[6][2] = {
        { 288.0f, 240.0f }, { 224.0f, 240.0f }, { 264.0f, 240.0f },
        { 312.0f, 240.0f }, { 324.0f, 240.0f }, { 352.0f, 240.0f },
    };
    static s32 typeTbl[12] = { 0, 1, 2, 3, 0, 3, 0, 1, 1, 1, 3, 2 };
    s32 spr[5];
    s32 padHist[30];
    s32 coinMax;
    s32 target;
    s32 cur;
    s32 prev;
    s32 doneF;
    s32 winId;
    s32 i;
    u32 frame;
    s32 padDown;
    s32 padHeld;
    s32 decideF;
    s32 histIdx;
    float t;
    float v;

    doneF = FALSE;
    cur = startNum;
    coinMax = MBPlayerCoinGet(playerNo);
    target = coinMax;
    histIdx = 0;
    for (i = 0; i < 30; i++) {
        padHist[i] = 0;
    }
    switch (typeTbl[GwPlayer[playerNo].charNo]) {
        case 0:
            if (coinMax < 15 || MBRandFloat() < 0.4f) {
                target = coinMax;
            } else {
                target = coinMax / 2 + MBRandMod(coinMax / 3) + 1;
            }
            break;
        case 1:
            if (coinMax < 5 || MBRandFloat() < 0.05f) {
                target = coinMax - 1;
            } else {
                target = coinMax / 6 + MBRandMod(coinMax / 6) + 1;
            }
            break;
        case 2:
            if (coinMax < 10 || MBRandFloat() < 0.2f) {
                target = coinMax;
            } else {
                target = coinMax / 4 + MBRandMod(coinMax / 2) + 1;
            }
            break;
        default:
            if (MBRandFloat() < 0.2f) {
                target = coinMax;
            } else {
                target = MBRandMod(coinMax) + 1;
            }
            break;
    }
    if (coinMax > 99) {
        coinMax = 99;
    }
    if (target > coinMax) {
        target = coinMax;
    } else if (target < 1) {
        target = 1;
    }
    for (i = 0; i < 5; i++) {
        spr[i] = espEntry(fileTbl[i], prioTbl[i], 0);
        espPosSet(spr[i], posTbl[i][0], posTbl[i][1]);
        espAttrSet(spr[i], 9);
        espDrawNoSet(spr[i], 0x20);
        if (i == 2) {
            espBankSet(spr[i], 10);
        }
        if (cur < 10) {
            if (i == 3) {
                espDispOff(spr[i]);
            } else if (i == 4) {
                espBankSet(spr[i], cur);
            }
        } else if (i == 3) {
            espBankSet(spr[i], cur / 10);
        } else if (i == 4) {
            espBankSet(spr[i], cur % 10);
            espPosSet(spr[i], posTbl[5][0], posTbl[5][1]);
        }
    }
    for (frame = 1; frame <= 15; frame++) {
        t = (s32)frame / 15.0f;
        v = sin(M_PI * (90.0f * t) / 180.0);
        for (i = 0; i < 5; i++) {
            espScaleSet(spr[i], 1.0f, v);
        }
        HuPrcVSleep();
    }
    winId = MBWinCreateHelp(0x1C0051);
    MicHelpInsertMes1[0] = 0xE;
    MicHelpInsertMes1[1] = 1;
    MicHelpInsertMes1[2] = 0;
    MBTopWinInsertMesSet((u32)MicHelpInsertMes1, 0);
    MicHelpInsertMes2[0] = 0xE;
    MicHelpInsertMes2[1] = 3;
    MicHelpInsertMes2[2] = 0;
    MBTopWinInsertMesSet((u32)MicHelpInsertMes2, 1);
    prev = cur;
    do {
        if (!GwPlayer[playerNo].comF) {
            padDown = MBPadBtnDown(playerNo);
            padHeld = MBPadBtn(playerNo);
            if (MBPadBtnDown(playerNo) & 0x100) {
                decideF = TRUE;
            } else {
                decideF = FALSE;
            }
        } else {
            padDown = padHeld = decideF = 0;
            if (target > cur) {
                padDown = padHeld = 8;
            } else if (target < cur) {
                padDown = padHeld = 4;
            } else if (target == cur) {
                decideF = 0x100;
            }
        }
        padHist[histIdx] = padHeld;
        if (++histIdx >= 30) {
            histIdx = 0;
        }
        for (i = 1; i < 30; i++) {
            if (padHist[0] != padHist[i]) {
                break;
            }
        }
        if (i >= 30) {
            padDown = padHist[0];
        }
        if (padDown & 8) {
            cur++;
            if (cur > coinMax) {
                cur = coinMax;
            }
            if (cur > 99) {
                cur = 99;
            }
        } else if (padDown & 4) {
            cur--;
            if (cur < 1) {
                cur = 1;
            }
        } else if (decideF) {
            doneF = TRUE;
        }
        if (prev != cur) {
            MBAudFXPlay(0x25);
        }
        prev = cur;
        espBankSet(spr[3], cur / 10);
        espBankSet(spr[4], cur % 10);
        if (cur / 10 < 1) {
            espDispOff(spr[3]);
            espPosSet(spr[4], posTbl[4][0], posTbl[4][1]);
        } else {
            espDispOn(spr[3]);
            espPosSet(spr[4], posTbl[5][0], posTbl[5][1]);
        }
        HuPrcVSleep();
    } while (!doneF);
    MBWinKill(winId);
    MBAudFXPlay(0x26);
    for (frame = 1; frame <= 12; frame++) {
        t = (s32)frame / 12.0f;
        v = 1.0 + 0.3f * sin(M_PI * (180.0f * t) / 180.0);
        for (i = 1; i < 5; i++) {
            espScaleSet(spr[i], v, v);
        }
        HuPrcVSleep();
    }
    for (frame = 1; frame <= 15; frame++) {
        t = (s32)frame / 15.0f;
        v = cos(M_PI * (90.0f * t) / 180.0);
        for (i = 0; i < 5; i++) {
            espScaleSet(spr[i], 1.0f, v);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 5; i++) {
        espKill(spr[i]);
    }
    return cur;
}

void MBCapsuleSnapShot(void)
{
    static SNAPSHOTMODELTBL modelTbl[7] = {
        { 0, 0x50000 }, { 1, 0x50001 }, { 2, 0x50002 }, { 3, 0x50003 },
        { 4, 0x50004 }, { 5, 0x50000 }, { -1, 0x50000 },
    };
    static Vec viewOfs0 = { 0.0f, 100.0f, 100.0f };
    static Vec viewRot0 = { -15.0f, 0.0f, 0.0f };
    static Vec viewOfs1 = { 0.0f, 250.0f, 0.0f };
    static Vec viewRot1 = { -5.0f, 0.0f, 0.0f };
    static Vec viewOfs2 = { 0.0f, 150.0f, 0.0f };
    static Vec viewRot2 = { -30.0f, 0.0f, 0.0f };
    static Vec viewOfs3 = { 0.0f, 100.0f, 0.0f };
    static Vec viewRot3 = { -15.0f, 0.0f, 0.0f };
    static char *futaObjTbl[8] = { "futa1", "futa2", "futa3", "futa4", "futa5", "futa6", "futa7", "futa8" };
    static char *hookObjTbl[8] = { "hook1", "hook2", "hook3", "hook4", "hook5", "hook6", "hook7", "hook8" };
    /* The -30 entries are stored as -30.000002f (0xC1F00001) in the original data. */
    static Vec playerOfsTbl[12] = {
        { 0.0f, -20.0f, -30.000002f }, { 0.0f, -30.000002f, -30.000002f }, { 0.0f, -30.000002f, -20.0f },
        { 0.0f, -30.000002f, -20.0f }, { 0.0f, -25.0f, -30.000002f }, { 0.0f, -30.000002f, -20.0f },
        { 0.0f, -20.0f, -30.000002f }, { 0.0f, -25.0f, -30.000002f }, { 0.0f, -80.0f, -30.000002f },
        { 0.0f, -25.0f, -30.000002f }, { 0.0f, -30.000002f, -30.000002f }, { 0.0f, -30.000002f, -20.0f },
    };
    static float playerScaleTbl[12] = {
        1.0f, 1.0f, 1.3f, 1.0f, 1.0f, 1.3f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    };
    static Vec playerEndOfsTbl[12] = {
        { -300.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
        { -280.0f, 0.0f, 100.0f }, { -150.0f, 0.0f, 0.0f }, { 150.0f, 0.0f, 0.0f }, { 280.0f, 0.0f, 100.0f },
        { -280.0f, 0.0f, 100.0f }, { -220.0f, 0.0f, 0.0f }, { 220.0f, 0.0f, 0.0f }, { 280.0f, 0.0f, 100.0f },
    };
    CAPWORK *work = HuPrcCurrentGet()->property;
    Mtx mtx;
    s32 order[8];
    s32 playerMot[8];
    char buf[32];
    Vec pos;
    Vec startPos;
    Vec endPos;
    Vec playerPos;
    Vec dir;
    Vec p;
    Vec masuPos;
    float spacing;
    float t;
    float r0;
    s32 masuId;
    s32 model0;
    HSF_DATA *hsf;
    const Vec *endOfsTbl;
    HSF_OBJECT *obj;
    s32 flag = FALSE;
    HSF_BUFFER *vtxBuf;
    s32 model1;
    s32 i;
    s32 j;
    s32 snap;
    s32 k;
    s32 coinNum;
    GXColor colTmp;
    s32 a;
    s32 b;

    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(masuId, &masuPos);
    MBStarObjModelDispSetAll(FALSE);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
        if (GwPlayer[i].charNo == 8) {
            playerMot[i] = MBPlayerMotionCreate(i, 0xAA0027);
        } else {
            playerMot[i] = MBPlayerMotionCreate(i, 0xAA00A5);
        }
        MBPlayerCommonMotionCreate(i, 11);
    }
    MBStatusDispForceSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    model0 = MBCapsuleModelCreate(&work->objWork, 0x110000, KoopaMotFileTbl, 0, 2, 0);
    MBMotionSet(model0, 1, 0x40000001);
    pos = masuPos;
    pos.z += 200.0f;
    MBModelPosSetV(model0, &pos);
    for (i = 0; modelTbl[i].dataNum > 0; i++) {
        if (modelTbl[i].boardNo == GWBoardNoGet()) {
            break;
        }
    }
    model1 = MBCapsuleModelCreate(&work->objWork, modelTbl[i].dataNum, NULL, 0, 2, 0);
    p = masuPos;
    p.z -= 100.0f;
    MBModelPosSetV(model1, &p);
    MBModelDispSet(model1, FALSE);
    hsf = Hu3DData[MBModelIDGet(model1)].hsf;
    for (i = 0; i < MBPlayerNum; i++) {
        HSF_OBJECT *objP = hsf->object;
        for (j = 0; j < hsf->objectNum; j++, objP++) {
            obj = objP;
            if (obj->type == 2 && strcmp(futaObjTbl[i], obj->name) == 0) {
                vtxBuf = obj->mesh.vertex;
                for (k = 0; k < vtxBuf->count; k++) {
                    vtxBuf->positions[k].x = vtxBuf->positions[k].y = vtxBuf->positions[k].z = 0.0f;
                }
            }
        }
    }
    MBCameraMasuViewSet(masuId, (Vec *)&viewRot0, (Vec *)&viewOfs0, 1200.0f, -1.0f, -1);
    MBCameraMotionWait();
    work->explodeEff = MBCapsuleExplodeEffCreate();
    if (MBRandFloat() * 100.0f < 33.0f) {
        flag = TRUE;
    }
    MBMusPlay(0, 0x16, 0x7F, 0);
    MBWipeFadeInMain(60);
    MBAudFXPlay(0x34D);
    MBCapsuleModelMotionSet(model0, 0, 3, 1, 0, 0x40000001, 1, 1);
    MBWinCreate(1, 0x1C0052, 7);
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    MBCameraMasuViewSet(masuId, (Vec *)&viewRot2, (Vec *)&viewOfs2, 2200.0f, -1.0f, 30);
    MBCameraMotionWait();
    MBAudFXPlay(0x351);
    MBCapsulePlayerMotShiftSet(model0, 5, 0, 1);
    MBModelPosGet(model1, &startPos);
    endPos = startPos;
    endPos.y += 1000.0f;
    MBModelDispSet(model1, TRUE);
    for (i = 1; (u32)i <= 30; i++) {
        t = i / 30.0f;
        MBCapsuleVecChase(cos(M_PI * (90.0f * t) / 180.0), &startPos, &endPos, &pos);
        MBModelPosSetV(model1, &pos);
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerNum; i++) {
        omVibrate(i, 20, 7, 3);
    }
    MBAudFXPlay(0x439);
    MBCameraQuakeSet(30, 200.0f);
    for (i = 0; (u32)i < 30; i++) {
        for (j = 0; j < 4; j++) {
            p.x = pos.x + (-0.5f + MBRandFloat()) * 100.0f * 10.0f;
            p.y = pos.y + MBRandFloat() * 100.0f;
            p.z = pos.z + MBRandFloat() * 100.0f;
            PSVECSubtract(&p, &pos, &dir);
            PSVECNormalize(&dir, &dir);
            dir.y = 0.0f;
            PSVECScale(&dir, &dir, (0.05f + MBRandFloat() * 0.05f) * 100.0f);
            colTmp.r = colTmp.g = colTmp.b = 0;
            colTmp.a = (u8)(127.0f + MBRandFloat() * 64.0f);
            k = MBCapsuleKillerDustEffAdd(work->explodeEff, p, dir, 100.0f * (2.5f + MBRandFloat() * 0.75f),
                                               5.0f * (-0.5f + MBRandFloat()), 100.0f * (0.75f + MBRandFloat() * 0.25f),
                                               0.3f + MBRandFloat() * 0.2f, colTmp);
            if (k >= 0) {
                MBCapsuleExplodeEffScaleSet(work->explodeEff, k & 0xFFFF, 0.95f);
                MBCapsuleExplodeEffScaleSet(work->explodeEff, (u32)k >> 16, 0.95f);
            }
        }
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    MBMotionShiftSet(model0, 8, 0.0f, 8.0f, 0x40000001);
    for (i = 1; (u32)i <= 30; i++) {
        t = i / 30.0f;
        MBModelRotSet(model0, 0.0f, 180.0f * t, 0.0f);
        if (MBMotionTimeGet(model0) == 9.0f || MBMotionTimeGet(model0) == 29.0f) {
            MBAudFXPlay(0x34B);
        }
        HuPrcVSleep();
    }
    MBMotionShiftSet(model0, 1, 0.0f, 8.0f, 0x40000001);
    MBAudFXPlay(0x352);
    MBWinCreate(1, 0x1C0058, 7);
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    MBAudFXPlay(0x34F);
    MBCapsulePlayerMotShiftSet(model0, 5, 0, 1);
    for (i = 0; i < MBPlayerNum; i++) {
        order[i] = i;
    }
    for (i = 0; i < MBPlayerNum * 10; i++) {
        a = i % MBPlayerNum;
        b = MBRandMod(MBPlayerNum);
        j = order[a];
        order[a] = order[b];
        order[b] = j;
    }
    if (MBPlayerNum >= 8) {
        spacing = 75.0f;
    } else {
        spacing = 150.0f;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        playerPos.x = masuPos.x - (MBPlayerNum - 1) * spacing / 2.0f + spacing * order[i];
        playerPos.y = masuPos.y;
        playerPos.z = masuPos.z;
        if (MBPlayerNum >= 8 && (order[i] & 1)) {
            playerPos.z += 50.0f;
        }
        SnapShotEnterCreate(order[i], 30, &playerPos);
        HuPrcSleep(12);
    }
    HuPrcSleep(90);
    MBWipeSpecialFadeInCreate(3, 30);
    for (i = 0; i < MBPlayerNum; i++) {
        Hu3DModelObjMtxGet(MBModelIDGet(model1), hookObjTbl[i], mtx);
        playerPos.x = mtx[0][3];
        playerPos.y = mtx[1][3];
        playerPos.z = mtx[2][3];
        PSVECAdd(&playerPos, &playerOfsTbl[GwPlayer[order[i]].charNo], &playerPos);
        MBPlayerPosSetV(order[i], &playerPos);
        r0 = playerScaleTbl[GwPlayer[order[i]].charNo];
        MBPlayerScaleSet(order[i], r0, r0, r0);
        MBPlayerMotionSet(order[i], playerMot[order[i]], 0x40000001);
    }
    MBMotionShiftSet(model0, 7, 0.0f, 8.0f, 0);
    MBModelRotSet(model0, 0.0f, 180.0f, 0.0f);
    pos = masuPos;
    pos.z += 400.0f;
    MBModelPosSetV(model0, &pos);
    MBCameraMasuViewSet(masuId, (Vec *)&viewRot1, (Vec *)&viewOfs1, 1600.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeSpecialFadeOutCreate(3, 30);
    MBAudFXPlay(0x351);
    MBWinCreate(1, 0x1C0059, 7);
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    MBMotionShiftSet(model0, 8, 0.0f, 8.0f, 0x40000001);
    for (i = 1; (u32)i <= 30; i++) {
        t = i / 30.0f;
        MBModelRotSet(model0, 0.0f, 180.0f + 180.0f * t, 0.0f);
        if (MBMotionTimeGet(model0) == 9.0f || MBMotionTimeGet(model0) == 29.0f) {
            MBAudFXPlay(0x34B);
        }
        HuPrcVSleep();
    }
    MBModelPosGet(model0, &startPos);
    endPos = startPos;
    endPos.z += 750.0f;
    for (i = 1; (u32)i <= 60; i++) {
        t = i / 60.0f;
        MBCapsuleVecChase(t, &startPos, &endPos, &pos);
        MBModelPosSetV(model0, &pos);
        if (MBMotionTimeGet(model0) == 9.0f || MBMotionTimeGet(model0) == 29.0f) {
            MBAudFXPlay(0x34B);
        }
        HuPrcVSleep();
    }
    MBModelDispSet(model0, FALSE);
    MBAudFXPlay(0x351);
    MBWinCreate(1, 0x1C0053, 7);
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    snap = SnapShotModelCreate(0);
    SnapShotTPLvlSet(snap, 0.0f);
    pos = masuPos;
    pos.y += 100.0f;
    pos.z += 1000.0f;
    MBModelRotSet(model0, 0.0f, 0.0f, 0.0f);
    switch (MBRandMod(3)) {
        case 0:
            MBMotionSet(model0, 5, 0);
            MBMotionTimeSet(model0, MBMotionMaxTimeGet(model0));
            break;
        case 1:
            MBMotionSet(model0, 9, 0);
            MBMotionTimeSet(model0, MBMotionMaxTimeGet(model0));
            pos.y += 50.0f;
            break;
        default:
            MBMotionSet(model0, 3, 0);
            MBMotionTimeSet(model0, MBMotionMaxTimeGet(model0) / 2.0f);
            pos.y += 50.0f;
            break;
    }
    startPos = pos;
    endPos = pos;
    startPos.y -= 250.0f;
    MBModelPosSetV(model0, &startPos);
    if (flag) {
        MBModelDispSet(model0, TRUE);
    }
    MBAudFXPlay(0x43A);
    for (i = 1; i <= 15; i++) {
        t = i / 15.0f;
        SnapShotCropSizeSet(snap, t);
        MBCapsuleVecChase(t, &startPos, &endPos, &pos);
        MBModelPosSetV(model0, &pos);
        HuPrcVSleep();
    }
    SnapShotCaptureSet(snap);
    HuPrcVSleep();
    SnapShotTPLvlSet(snap, 1.0f);
    HuPrcVSleep();
    MBModelDispSet(model1, FALSE);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    for (i = 1; i <= 15; i++) {
        t = i / 15.0f;
        SnapShotCropSizeSet(snap, 1.0f - t);
        HuPrcVSleep();
    }
    SnapShotCropSizeSet(snap, 0.0f);
    HuPrcSleep(30);
    for (i = 1; (u32)i <= 30; i++) {
        t = i / 30.0f;
        SnapShotTimeSet(snap, t);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x352);
    if (flag) {
        MBWinCreate(1, 0x1C005B, 7);
    } else {
        MBWinCreate(1, 0x1C005A, 7);
    }
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    for (i = 0; i < MBPlayerNum; i++) {
        r0 = 1.0f;
        MBPlayerScaleSet(i, r0, r0, r0);
    }
    if (MBPlayerTurnNum == 2) {
        endOfsTbl = &playerEndOfsTbl[0];
    } else if (GWTeamFGet()) {
        endOfsTbl = &playerEndOfsTbl[8];
    } else {
        endOfsTbl = &playerEndOfsTbl[4];
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (!GWTeamFGet()) {
            PSVECAdd(&masuPos, &endOfsTbl[i], &playerPos);
            MBPlayerPosSetV(i, &playerPos);
            MBPlayerMotionSet(i, 1, 0x40000001);
        } else {
            PSVECAdd(&masuPos, &endOfsTbl[i], &playerPos);
            p = playerPos;
            p.x -= 65.0f;
            MBPlayerPosSetV(MBPlayerGrpFindPlayer(i, 0), &p);
            MBPlayerMotionSet(MBPlayerGrpFindPlayer(i, 0), 1, 0x40000001);
            p = playerPos;
            p.x += 65.0f;
            MBPlayerPosSetV(MBPlayerGrpFindPlayer(i, 1), &p);
            MBPlayerMotionSet(MBPlayerGrpFindPlayer(i, 1), 1, 0x40000001);
        }
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    MBMotionSet(model0, 1, 0x40000001);
    MBModelRotSet(model0, 0.0f, 0.0f, 0.0f);
    pos = masuPos;
    pos.z += 200.0f;
    MBModelPosSetV(model0, &pos);
    MBModelDispSet(model0, TRUE);
    MBCameraMasuViewSet(masuId, (Vec *)&viewRot3, (Vec *)&viewOfs3, 1500.0f, -1.0f, -1);
    MBCameraMotionWait();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerCommonMotionKill(i, playerMot[i]);
        MBPlayerCommonMotionKill(i, 11);
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (GwPlayer[i].charNo == 4) {
            playerMot[i] = MBPlayerMotionCreate(i, 0xAA0031);
        } else {
            playerMot[i] = MBPlayerMotionCreate(i, 0xB00007);
        }
        MBPlayerCommonMotionCreate(i, 10);
    }
    for (i = 1; (u32)i <= 30; i++) {
        t = i / 30.0f;
        SnapShotTPLvlSet(snap, 1.0f - t);
        HuPrcVSleep();
    }
    t = GwSystem.turnNo + MBRandFloat() * 100.0f;
    if (t < 70.0f) {
        coinNum = 10;
    } else {
        coinNum = 20;
    }
    sprintf(buf, "%d", coinNum);
    MBAudFXPlay(0x34D);
    MBCapsuleModelMotionSet(model0, 0, 3, 1, 0, 0x40000001, 1, 1);
    if (flag) {
        MBWinCreate(1, 0x1C0055, 7);
    } else {
        MBWinCreate(1, 0x1C0054, 7);
    }
    MBTopWinInsertMesSet((u32)buf, 0);
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x34F);
    MBCapsulePlayerMotShiftSet(model0, 5, 0, 1);
    MBStatusDispSetAll(TRUE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBCoinAddExec(0, i, -coinNum, -1, TRUE, FALSE, TRUE, FALSE, 1, 1);
        HuPrcSleep(30);
    }
    HuPrcSleep(90);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerWinLoseVoicePlay(i, 10, 0x207);
        MBCapsulePlayerMotionSet(i, 0, 10, 1, 0, 0x40000001, 1, 1);
    }
    HuPrcSleep(72);
    MBAudFXPlay(0x352);
    MBCapsuleModelMotionSet(model0, 0, 3, 1, 0, 0x40000001, 1, 1);
    MBWinCreate(1, 0x1C0056, 7);
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    while (MBMotionShiftIDGet(model0) != -1 || MBMotionGet(model0) != 1) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x350);
    MBMotionShiftSet(model0, 2, 0.0f, 8.0f, 0);
    HuPrcSleep(25);
    MBModelPosGet(model0, &startPos);
    endPos = startPos;
    endPos.y += 1000.0f;
    for (i = 1; (u32)i < 30; i++) {
        t = i / 30.0f;
        MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &startPos, &endPos, &pos);
        MBModelPosSetV(model0, &pos);
        HuPrcVSleep();
    }
    MBModelDispSet(model0, FALSE);
    MBAudFXPlay(0x349);
    MBWinCreate(1, 0x1C0057, 0);
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerWinLoseVoicePlay(i, playerMot[i], 0x208);
        MBPlayerMotionShiftSet(i, playerMot[i], 0.0f, 8.0f, 0);
    }
    HuPrcSleep(210);
    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerMotionSet(i, 1, 0x40000001);
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerPosFixSnapSet(i, TRUE);
        MBPlayerMotionSet(i, 1, 0x40000001);
        MBPlayerCommonMotionKill(i, playerMot[i]);
        MBPlayerCommonMotionKill(i, 10);
    }
    Hu3DModelKill(snap);
    MBStarObjModelDispSetAll(TRUE);
    HuDataDirClose(0x50000);
    HuPrcEnd();
}

void MBCapsuleSnapShotDestroy(void) {}

static void SnapShotEnterCreate(s32 playerNo, s32 time, Vec *pos)
{
    OMOBJ *obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, SnapShotEnterUpdate);
    obj->work[0] = playerNo;
    obj->work[1] = time;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->trans.x = pos->x;
    obj->trans.y = pos->y;
    obj->trans.z = pos->z;
    MBPlayerMotionSet(playerNo, 11, 0x40000001);
    MBPlayerPosSet(playerNo, pos->x, 800.0f + pos->y, pos->z);
    MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
    MBPlayerDispSet(playerNo, TRUE);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
}

static void SnapShotEnterUpdate(OMOBJ *obj)
{
    float t;
    float chase;
    Vec src;
    Vec dst;
    Vec out;
    if (MBKillCheck() || obj->work[3]) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    t = (float)++obj->work[2] / (float)obj->work[1];
    chase = t;
    if (chase == 1.0f) {
        omVibrate(obj->work[0], 20, 7, 3);
    }
    if (chase > 1.0f) {
        chase = 1.0f;
    }
    src.x = obj->trans.x;
    src.y = obj->trans.y;
    src.z = obj->trans.z;
    dst.x = obj->trans.x;
    dst.y = 800.0f + obj->trans.y;
    dst.z = obj->trans.z;
    MBCapsuleVecChase(cos(M_PI * (90.0f * chase) / 180.0), &src, &dst, &out);
    MBPlayerPosSetV(obj->work[0], &out);
    if (obj->work[2] == obj->work[1] + 15) {
        MBPlayerMotionShiftSet(obj->work[0], 1, 0.0f, 8.0f, 0x40000001);
    }
    if (t >= 1.75f) {
        obj->work[3] = 1;
    }
}

static s32 SnapShotModelCreate(s32 arg)
{
    s32 id = Hu3DHookFuncCreate(SnapShotModelDraw);
    HU3D_MODEL *model;
    SNAPSHOTWORK *work;
    Hu3DModelCameraSet(id, 2);
    Hu3DModelLayerSet((s16)id, 5);
    model = &Hu3DData[id];
    work = model->hookData = HuMemDirectMallocNum(HEAP_DATA, sizeof(SNAPSHOTWORK), model->mallocNo);
    memset(work, 0, sizeof(SNAPSHOTWORK));
    work->buf = HuMemDirectMallocNum(HEAP_DATA, GXGetTexBufferSize(640, 480, 1, 0, 0), model->mallocNo);
    work->unk4 = arg;
    work->tpLvl = 1.0f;
    work->cropSize = 0.0f;
    work->time = 0.0f;
    work->unk14 = 0;
    work->captureF = 0;
    return id;
}

/* ---- SnapShot: frame buffer copy and screen quad draw ---- */
static void SnapShotModelDraw(HU3D_MODEL *model, Mtx *mtx)
{
    static Vec baseVtxTbl[4][2] = {
        { { 640.0f, 640.0f, 0.0f }, { 320.0f, 240.0f, 0.0f } },
        { { 0.0f, -80.0f, 0.0f }, { 320.0f, 240.0f, 0.0f } },
        { { 960.0f, -400.0f, 0.0f }, { 320.0f, 240.0f, 0.0f } },
        { { -320.0f, 960.0f, 0.0f }, { 320.0f, 240.0f, 0.0f } },
    };
    static Vec centerOfsTbl[4][3] = {
        { { -320.0f, 320.0f, 0.0f }, { 320.0f, -320.0f, 0.0f }, { 320.0f, 320.0f, 0.0f } },
        { { -320.0f, 320.0f, 0.0f }, { -320.0f, -320.0f, 0.0f }, { 320.0f, -320.0f, 0.0f } },
        { { -320.0f, -320.0f, 0.0f }, { 320.0f, -320.0f, 0.0f }, { 320.0f, 320.0f, 0.0f } },
        { { -320.0f, -320.0f, 0.0f }, { 320.0f, 320.0f, 0.0f }, { -320.0f, 320.0f, 0.0f } },
    };
    static Vec baseVtxTblXlu[4][2] = {
        { { 0.0f, 0.0f, 0.0f }, { 120.0f, 55.0f, 0.0f } },
        { { 640.0f, 0.0f, 0.0f }, { 519.0f, 55.0f, 0.0f } },
        { { 640.0f, 480.0f, 0.0f }, { 519.0f, 329.0f, 0.0f } },
        { { 0.0f, 480.0f, 0.0f }, { 120.0f, 329.0f, 0.0f } },
    };
    static Vec centerOfsTblXlu[4][2] = {
        { { -15.0f, -15.0f, 0.0f }, { -10.0f, -10.0f, 0.0f } },
        { { 15.0f, -15.0f, 0.0f }, { 10.0f, -10.0f, 0.0f } },
        { { 15.0f, 15.0f, 0.0f }, { 10.0f, 10.0f, 0.0f } },
        { { -15.0f, 15.0f, 0.0f }, { -10.0f, 10.0f, 0.0f } },
    };
    SNAPSHOTWORK *work = model->hookData;
    GXTexObj texObj;
    Mtx44 proj;
    Mtx posMtx;
    Vec vtx[4];
    Vec ofs[4];
    Vec tmp;
    GXColor tmpColor;
    s32 i;
    s32 j;

    if (MBKillCheck()) {
        return;
    }
    if (work->unk14 == 0 && work->captureF) {
        GXSetTexCopySrc(0, 0, 640, 480);
        GXSetTexCopyDst(640, 480, GX_TF_I8, FALSE);
        GXCopyTex(work->buf, FALSE);
        work->unk14 = 1;
        work->captureF = 0;
    }
    GXInitTexObj(&texObj, work->buf, 640, 480, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&texObj, GX_TEXMAP0);
    tmpColor.r = 127;
    tmpColor.g = 64;
    tmpColor.b = 8;
    tmpColor.a = (u8)(255.0f * work->tpLvl);
    GXSetTevColor(GX_TEVREG0, tmpColor);
    C_MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 10.0f);
    GXSetProjection(proj, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    GXSetScissor(0, 0, 640, 480);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_C0, GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_A0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    PSMTXIdentity(posMtx);
    GXLoadPosMtxImm(posMtx, 0);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    if (work->tpLvl > 0.0f) {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition2f32(0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition2f32(640.0f, 0.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition2f32(640.0f, 480.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition2f32(0.0f, 480.0f);
        GXTexCoord2f32(0.0f, 1.0f);
        GXWaitDrawDone();
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ONE);
        for (i = 0; i < 4; i++) {
            MBCapsuleVecChase(work->time, (Vec *)&baseVtxTblXlu[i][0], (Vec *)&baseVtxTblXlu[i][1], &vtx[i]);
            MBCapsuleVecChase(work->time, (Vec *)&centerOfsTblXlu[i][0], (Vec *)&centerOfsTblXlu[i][1], &ofs[i]);
            PSVECAdd(&vtx[i], &ofs[i], &vtx[i]);
        }
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition2f32(vtx[0].x, vtx[0].y);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition2f32(vtx[1].x, vtx[1].y);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition2f32(vtx[2].x, vtx[2].y);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition2f32(vtx[3].x, vtx[3].y);
        GXTexCoord2f32(0.0f, 1.0f);
        GXWaitDrawDone();
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_C0, GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO);
        for (i = 0; i < 4; i++) {
            MBCapsuleVecChase(work->time, (Vec *)&baseVtxTblXlu[i][0], (Vec *)&baseVtxTblXlu[i][1], &vtx[i]);
        }
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition2f32(vtx[0].x, vtx[0].y);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition2f32(vtx[1].x, vtx[1].y);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition2f32(vtx[2].x, vtx[2].y);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition2f32(vtx[3].x, vtx[3].y);
        GXTexCoord2f32(0.0f, 1.0f);
        GXWaitDrawDone();
    }
    tmpColor.r = tmpColor.g = tmpColor.b = 0;
    tmpColor.a = 255;
    GXSetTevColor(GX_TEVREG0, tmpColor);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_C0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_A0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    if (work->cropSize > 0.0f) {
        for (i = 0; i < 4; i++) {
            MBCapsuleVecChase(work->cropSize, (Vec *)&baseVtxTbl[i][0], (Vec *)&baseVtxTbl[i][1], &tmp);
            for (j = 0; j < 3; j++) {
                PSVECAdd(&tmp, &centerOfsTbl[i][j], &vtx[j]);
            }
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
            GXPosition2f32(vtx[0].x, vtx[0].y);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition2f32(vtx[1].x, vtx[1].y);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition2f32(vtx[2].x, vtx[2].y);
            GXTexCoord2f32(0.0f, 0.0f);
        }
    }
}

static void SnapShotTPLvlSet(s32 modelId, float value)
{
    HU3D_MODEL *model = &Hu3DData[modelId];
    SNAPSHOTWORK *work = model->hookData;
    work->tpLvl = value;
}

static void SnapShotCropSizeSet(s32 modelId, float value)
{
    HU3D_MODEL *model = &Hu3DData[modelId];
    SNAPSHOTWORK *work = model->hookData;
    work->cropSize = value;
}

static void SnapShotTimeSet(s32 modelId, float value)
{
    HU3D_MODEL *model = &Hu3DData[modelId];
    SNAPSHOTWORK *work = model->hookData;
    work->time = value;
}

static void SnapShotCaptureSet(s32 modelId)
{
    HU3D_MODEL *model = &Hu3DData[modelId];
    SNAPSHOTWORK *work = model->hookData;
    work->captureF = TRUE;
}


static s32 EventPanelCreate(s32 no, s32 posNo, s32 num, BOOL waitF)
{
    static EVENTPANELTBL eventPanel[3] = {
        { 1, { { 288.0f, 170.0f, 1000.0f }, { 0 }, { 0 }, { 0 } } },
        { 2, { { 192.0f, 170.0f, 1000.0f }, { 384.0f, 170.0f, 1000.0f }, { 0 }, { 0 } } },
        { 4, { { 115.2f, 170.0f, 1000.0f }, { 230.4f, 170.0f, 1000.0f }, { 345.59998f, 170.0f, 1000.0f }, { 460.8f, 170.0f, 1000.0f } } },
    };
    s32 n;
    s32 tmp;
    OMOBJ *obj;
    void *data;
    EVENTPANEL *panel;
    EVENTPANELTBL *tbl = eventPanel;
    s32 i;
    EventPanelObj[no] = obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, EventPanelUpdate);
    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(EVENTPANEL), 0x10000000);
    panel = obj->data = data;
    memset(panel, 0, sizeof(EVENTPANEL));
    panel->no = no;
    panel->posNo = posNo;
    panel->selNo = 0;
    panel->state = 0;
    panel->time = 0;
    panel->forceF = 0;
    for (i = 0; i < 3; i++, tbl++) {
        if (tbl->num == num) {
            break;
        }
    }
    Hu3D2Dto3D((HuVecF *)&tbl->pos[posNo], 4, (HuVecF *)&panel->pos3d);
    panel->screenPos = tbl->pos[posNo];
    panel->rot.x = panel->rot.y = panel->rot.z = 0.0f;
    panel->playerNo[0] = MBPlayerGrpFindPlayer(no, 0);
    panel->playerNo[1] = MBPlayerGrpFindPlayer(no, 1);
    if (MBPlayerMoveFlagTeamCheck(panel->playerNo[1])) {
        tmp = panel->playerNo[0];
        panel->playerNo[0] = panel->playerNo[1];
        panel->playerNo[1] = tmp;
    }
    panel->model = MBModelCreate(0xF0055, NULL, FALSE);
    MBModelLayerSet(panel->model, 0);
    MBModelCameraSet(panel->model, 4);
    MBModelPosSetV(panel->model, &panel->pos3d);
    MBModelDispSet(panel->model, FALSE);
    panel->anim = Hu3DAnimCreate(EventPanelCharAnim, MBModelIDGet(panel->model), "s3_ev6601");
    panel->animLink = Hu3DAnimLink(panel->anim, MBModelIDGet(panel->model), "s3_ev8001");
    Hu3DAnmNoSet(panel->anim, GwPlayer[panel->playerNo[0]].charNo);
    Hu3DAnmNoSet(panel->animLink, GwPlayer[panel->playerNo[1]].charNo);
    if (GwPlayer[panel->playerNo[0]].comF && GwPlayer[panel->playerNo[1]].comF) {
        n = MBRandMod(3);
        for (i = 0; i < n; i++) {
            panel->comBtn[i] = (MBRandMod(0x8000) & 1) ? 1 : 2;
            panel->comDelay[i] = MBRandMod(60);
        }
        panel->comBtn[i] = 0x100;
        panel->comDelay[i] = MBRandMod(60);
        panel->comIdx = 0;
        panel->allComF = 1;
    } else {
        panel->allComF = 0;
    }
    if (waitF) {
        while (EventPanelValueGet(no) < 0) {
            HuPrcVSleep();
        }
        return EventPanelValueGet(no);
    }
    return -1;
}

static void EventPanelUpdate(OMOBJ *obj)
{
    EVENTPANEL *panel = (EVENTPANEL *)obj->data;
    float t, scale, rot;
    s32 decide, i, btn;
    if (MBKillCheck() || obj->work[3]) {
        if (!MBKillCheck()) {
            Hu3DAnimKill(panel->animLink);
            Hu3DAnimKill(panel->anim);
            MBModelKill(panel->model);
        }
        EventPanelObj[panel->no] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (panel->state) {
        case 0:

            t = ++panel->time / 30.0f;
            scale = 0.6f * sin(M_PI * (90.0f * t) / 180.0);
            MBModelDispSet(panel->model, TRUE);
            MBModelScaleSet(panel->model, scale, scale, scale);
            if (t >= 1.0f) {
                panel->time = 0;
                panel->state++;
            }
            break;
        case 1:
            btn = decide = 0;
            if (!panel->allComF) {
                btn = 0;
                decide = 0;
                for (i = 0; i < 2; i++) {
                    if (!GwPlayer[panel->playerNo[i]].comF) {
                        btn |= (u16)MBPadBtnDown(panel->playerNo[i]);
                        if ((u16)MBPadBtnDown(panel->playerNo[i]) & 0x100) {
                            decide = 1;
                        }
                    }
                }
            } else {
                if (++panel->time >= panel->comDelay[panel->comIdx]) {
                    if (panel->comBtn[panel->comIdx] & 0x100) {
                        decide = panel->comBtn[panel->comIdx];
                    } else {
                        btn = panel->comBtn[panel->comIdx];
                    }
                    panel->comIdx++;
                }
            }
            if (decide || panel->forceF) {
                MBAudFXPlay(0x27);
                omVibrate(panel->playerNo[0], 20, 4, 4);
                omVibrate(panel->playerNo[1], 20, 4, 4);
                EventPanelValue[panel->no] = panel->playerNo[panel->selNo & 1];
                EventPanelPosSet(&panel->screenPos);
                panel->time = 0;
                panel->state = 4;
            } else if (btn & 1) {
                MBAudFXPlay(0x25);
                panel->time = 0;
                panel->state = 3;
            } else if (btn & 2) {
                MBAudFXPlay(0x25);
                panel->time = 0;
                panel->state = 2;
            }
            break;
        case 2:

            t = ++panel->time / 30.0f;
            rot = 180.0 * sin(M_PI * (90.0f * t) / 180.0);
            MBModelRotSet(panel->model, 0.0f, panel->rot.y + rot, 0.0f);
            if (t >= 1.0f) {
                panel->selNo++;
                panel->rot.y += rot;
                panel->time = 0;
                panel->state = 1;
            }
            break;
        case 3:

            t = ++panel->time / 30.0f;
            rot = 180.0 * -sin(M_PI * (90.0f * t) / 180.0);
            MBModelRotSet(panel->model, 0.0f, panel->rot.y + rot, 0.0f);
            if (t >= 1.0f) {
                panel->selNo--;
                panel->rot.y += rot;
                panel->time = 0;
                panel->state = 1;
            }
            break;
        case 4:

            t = ++panel->time / 12.0f;
            scale = 0.6f * (1.0 + 0.25 * sin(M_PI * (180.0f * t) / 180.0));
            MBModelScaleSet(panel->model, scale, scale, scale);
            if (t >= 1.0f) {
                panel->time = 0;
                panel->state++;
            }
            break;
        case 5:

            t = ++panel->time / 30.0f;
            scale = 0.6f * cos(M_PI * (90.0f * t) / 180.0);
            MBModelScaleSet(panel->model, scale, scale, scale);
            if (t >= 1.0f) {
                obj->work[3] = 1;
                panel->time = 0;
                panel->state++;
            }
            break;
    }
}

static s32 EventPanelValueGet(s32 no)
{
    return EventPanelValue[no];
}

static void EventPanelPosSet(Vec *screenPos)
{
    Mtx rotMtx;
    Vec base;
    Vec pos;
    Vec ofs;
    Vec camRot;
    GXColor color;
    float angle;
    float radius;
    float angleStep;
    s32 i;

    Hu3D2Dto3D((HuVecF *)screenPos, 1, (HuVecF *)&base);
    MBCameraRotGet((HuVecF *)&camRot);
    mtxRot(rotMtx, camRot.x, camRot.y, camRot.z);
    angle = 0.0f;
    angleStep = 360.0f / 256;
    for (i = 0; i < 256; i++) {
        pos.x = base.x + 50.0f * (-0.5f + MBRandFloat());
        pos.y = base.y + 50.0f * (-0.5f + MBRandFloat());
        pos.z = base.z + 50.0f * (-0.5f + MBRandFloat());
        radius = 5.0f * (0.5f + MBRandFloat());
        angle += angleStep;
        ofs.x = radius * MBSinDeg(angle);
        ofs.y = radius * MBCosDeg(angle);
        ofs.z = 0.0f;
        PSMTXMultVec(rotMtx, &ofs, &ofs);
        MBCapsuleEffColorSet(&color, MBRandMod(0x7FFF + 1));
        MBCapsuleGlowEffAdd(EventPanelGlowObj, pos, ofs, 60.0f * (0.5f + 0.2f * MBRandFloat()),
            100.0f * (0.2f + 0.05f * MBRandFloat()), 5.0f * (-0.5f + MBRandFloat()), 0.0f, color);
    }
}

static s32 EventCharSelect(s32 no)
{
    s32 gmes;
    s32 timer;
    s32 result;
    s32 winId;

    timer = 1200;
    gmes = -1;
    EventPanelSelectInit();
    EventPanelCreate(no, 0, 1, FALSE);
    winId = MBWinCreateHelp(0x1C0026);
    EventPanelSelectInsertSet(CharSelectInsertMes1, CharSelectInsertMes2);
    do {
        HuPrcVSleep();
        timer--;
        EventPanelTimerDisp(&gmes, timer);
        result = EventPanelValueGet(no);
    } while (result < 0 && timer >= 0);
    MBWinKill(winId);
    if (gmes != -1) {
        GMesDispSet(gmes, 2, -1);
    }
    EventPanelForceSet(no);
    do {
        HuPrcVSleep();
        result = EventPanelValueGet(no);
    } while (result < 0);
    EventPanelSelectEnd();
    return result;
}

static void EventDuelCharSelect(s32 no1, s32 no2, s32 *result)
{
    s32 gmes;
    s32 timer;
    s32 i;
    s32 winId;

    timer = 1200;
    gmes = -1;
    EventPanelSelectInit();
    EventPanelCreate(no1, 0, 2, FALSE);
    EventPanelCreate(no2, 1, 2, FALSE);
    winId = MBWinCreateHelp(0x1C0026);
    EventPanelSelectInsertSet(CharSelectDuelInsertMes1, CharSelectDuelInsertMes2);
    do {
        HuPrcVSleep();
        timer--;
        EventPanelTimerDisp(&gmes, timer);
        result[0] = EventPanelValueGet(no1);
        result[1] = EventPanelValueGet(no2);
    } while ((result[0] < 0 || result[1] < 0) && timer >= 0);
    MBWinKill(winId);
    if (gmes != -1) {
        GMesDispSet(gmes, 2, -1);
    }
    EventPanelForceSet(no1);
    EventPanelForceSet(no2);
    do {
        HuPrcVSleep();
        result[0] = EventPanelValueGet(no1);
        result[1] = EventPanelValueGet(no2);
    } while (result[0] < 0 || result[1] < 0);
    EventPanelSelectEnd();
}

static void EventCharSelectMulti(s32 *result)
{
    s32 gmes;
    s32 timer;
    s32 i;
    s32 winId;

    timer = 1200;
    gmes = -1;
    EventPanelSelectInit();
    for (i = 0; i < MBPlayerTurnNum; i++) {
        EventPanelCreate(i, i, MBPlayerTurnNum, FALSE);
    }
    winId = MBWinCreateHelp(0x1C0026);
    EventPanelSelectInsertSet(CharSelectMultiInsertMes1, CharSelectMultiInsertMes2);
    do {
        HuPrcVSleep();
        timer--;
        EventPanelTimerDisp(&gmes, timer);
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if ((result[i] = EventPanelValueGet(i)) < 0) {
                break;
            }
        }
    } while (i < MBPlayerTurnNum && timer >= 0);
    MBWinKill(winId);
    if (gmes != -1) {
        GMesDispSet(gmes, 2, -1);
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        EventPanelForceSet(i);
    }
    do {
        HuPrcVSleep();
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if ((result[i] = EventPanelValueGet(i)) < 0) {
                break;
            }
        }
    } while (i < MBPlayerTurnNum);
    EventPanelSelectEnd();
}

static void EventGroupSetup(BOOL soloF)
{
    EVENTWORK *work = &EventWork;
    s32 i;
    s32 j;
    s32 tmp;
    for (i = 0; i < MBPlayerNum; i++) {
        GwPlayerConf[i].grp = -1;
    }
    if (!soloF) {
        if (work->playerNum > 2) {
            for (i = 0; i < work->playerNum - 1; i++) {
                for (j = i + 1; j < work->playerNum; j++) {
                    if (EventGrpGet(work->playerNo[i]) > EventGrpGet(work->playerNo[j])) {
                        tmp = work->playerNo[i];
                        work->playerNo[i] = work->playerNo[j];
                        work->playerNo[j] = tmp;
                    }
                }
            }
        }
        for (i = 0; i < work->playerNum; i++) {
            GwPlayerConf[work->playerNo[i]].grp = i;
        }
    } else {
        for (i = 0; i < work->playerNum; i++) {
            if (i == 0) {
                GwPlayerConf[work->playerNo[i]].grp = 0;
            } else {
                GwPlayerConf[work->playerNo[i]].grp = 1;
            }
        }
    }
}

static BOOL EventAllComCheck(void)
{
    EVENTWORK *work = &EventWork;
    s32 i;
    for (i = 0; i < work->playerNum; i++) {
        if (!GwPlayer[work->playerNo[i]].comF) {
            return FALSE;
        }
    }
    return TRUE;
}

static void EventWinVoicePlay(s32 grpNo, BOOL waitF)
{
    if (!GWTeamFGet()) {
        MBPlayerWinLoseVoicePlay(MBPlayerGrpFindPlayer(grpNo, 0), 9, 0x201);
        MBCapsulePlayerMotionSet(grpNo, 0, 9, 1, 0, 0x40000001, 1, 1);
    } else {
        MBPlayerWinLoseVoicePlay(MBPlayerGrpFindPlayer(grpNo, 0), 9, 0x201);
        MBPlayerWinLoseVoicePlay(MBPlayerGrpFindPlayer(grpNo, 1), 9, 0x201);
        MBCapsulePlayerMotionSet(MBPlayerGrpFindPlayer(grpNo, 0), 0, 9, 1, 0, 0x40000001, 1, 1);
        MBCapsulePlayerMotionSet(MBPlayerGrpFindPlayer(grpNo, 1), 0, 9, 1, 0, 0x40000001, 1, 1);
    }
    if (waitF) {
        HuPrcSleep(90);
    }
}

static void EventLoseVoicePlay(s32 grpNo, BOOL waitF)
{
    if (!GWTeamFGet()) {
        MBPlayerWinLoseVoicePlay(MBPlayerGrpFindPlayer(grpNo, 0), 10, 0x207);
        MBCapsulePlayerMotionSet(grpNo, 0, 10, 1, 0, 0x40000001, 1, 1);
    } else {
        MBPlayerWinLoseVoicePlay(MBPlayerGrpFindPlayer(grpNo, 0), 10, 0x207);
        MBPlayerWinLoseVoicePlay(MBPlayerGrpFindPlayer(grpNo, 1), 10, 0x207);
        MBCapsulePlayerMotionSet(MBPlayerGrpFindPlayer(grpNo, 0), 0, 10, 1, 0, 0x40000001, 1, 1);
        MBCapsulePlayerMotionSet(MBPlayerGrpFindPlayer(grpNo, 1), 0, 10, 1, 0, 0x40000001, 1, 1);
    }
    if (waitF) {
        HuPrcSleep(90);
    }
}
