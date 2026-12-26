// Board player: setup, turn flow, walking, position fixing, effects and state accessors.
#include "dolphin.h"
#include "dolphin/math.h"
#include <string.h>

#include "game/audio.h"
#include "game/board/audio.h"
#include "game/board/camera.h"
#include "game/board/coin.h"
#include "game/board/effect.h"
#include "game/board/main.h"
#include "game/board/masu.h"
#include "game/board/math.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/sai.h"
#include "game/board/status.h"
#include "game/board/tutorial.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
void MBScrollExec(int playerNo, BOOL mapF);

#define MASU_FLAG_START 0x8000
#define ATTR_LOOP 0x40000000
#define MB_FLAG_WALKDONE 0x10013
#define MB_FLAG_DEBUG_BRANCH 0x20001

typedef struct PlayerPosFix_s {
    /* 0x00 */ s16 masuId;
    /* 0x02 */ s16 prevMasu;
    /* 0x04 */ s16 posFixMasu;
    /* 0x06 */ s8 order;
    /* 0x07 */ s8 corner;
    /* 0x08 */ u8 snapF : 1;
    /* 0x08 */ u8 hitF : 1;
    /* 0x08 */ u8 ofsF : 1;
    /* 0x08 */ u8 notWalkF : 1;
    /* 0x08 */ u8 unk8_4 : 4;
    /* 0x0C */ HuVecF pos;
} PLAYERPOSFIX;

typedef struct PlayerPosFixWork_s {
    /* 0x4C */ u8 killF : 1;
    /* 0x4C */ u8 resetF : 1;
    /* 0x4C */ u8 snapF : 1;
    /* 0x4C */ u8 flag10 : 1;
    /* 0x4C */ u8 flag08 : 1;
    /* 0x4C */ u8 playerNo : 3;
    /* 0x4D */ u8 mode : 2;
    /* 0x4D */ u8 unk4D : 6;
    /* 0x4E */ u8 unk4E;
    /* 0x4F */ u8 dstMasuId;
    /* 0x50 */ u8 masuId;
    /* 0x51 */ s8 time;
    /* 0x52 */ s8 maxTime;
    /* 0x53 */ u8 unk53;
    /* 0x54 */ float rotY;
} POSFIXWORK;

typedef struct PlayerWalkWork_s {
    /* 0x4C */ u8 killF : 1;
    /* 0x4C */ u8 mode : 2;
    /* 0x4C */ u8 playerNo : 3;
    /* 0x4C */ u8 unk4C : 2;
    /* 0x4D */ u8 unk4D;
    /* 0x4E */ s16 time;
    /* 0x50 */ s16 maxTime;
} PLAYERWALKWORK;

typedef struct PlayerRotWork_s {
    /* 0x4C */ u8 killF : 1;
    /* 0x4C */ u8 unk4C : 7;
    /* 0x4D */ s8 playerNo;
    /* 0x4E */ s16 maxTime;
    /* 0x50 */ s16 time;
} PLAYERROTWORK;

typedef struct WalkNumWork_s {
    /* 0x4C */ u8 killF : 1;
    /* 0x4C */ u8 dispF : 1;
    /* 0x4C */ u8 playerNo : 3;
    /* 0x4C */ u8 carF : 1;
    /* 0x4C */ u8 unk4C : 2;
} WALKNUMWORK;

typedef struct PlayerEffWork_s {
    /* 0x4C */ u8 killF : 1;
    /* 0x4C */ u8 doneF : 1;
    /* 0x4C */ u8 fadeOutF : 1;
    /* 0x4C */ u8 effectF : 1;
    /* 0x4C */ u8 playerNo : 3;
    /* 0x4C */ u8 flashF : 1;
    /* 0x4D */ u8 unk4D;
    /* 0x4E */ s16 time;
    /* 0x50 */ s16 maxTime;
    /* 0x52 */ s16 meshNo;
    /* 0x54 */ s16 cellNum;
} PLAYEREFFWORK;

typedef struct PlayerBiriQWork_s {
    /* 0x4C */ u8 killF : 1;
    /* 0x4C */ u8 flashDoneF : 1; /* initial flashing finished and the effect model exists */
    /* 0x4C */ u8 flashF : 1; /* restart the initial flash */
    /* 0x4C */ u8 endF : 1; /* status ended, object is fading out */
    /* 0x4C */ u8 dispF : 1; /* effect model visible */
    /* 0x4C */ u8 playerNo : 3;
    /* 0x4E */ s16 time;
    /* 0x50 */ s16 maxTime;
    /* 0x52 */ s16 meshNo;
    /* 0x54 */ s16 cellNum;
} PLAYERBIRIQWORK;

typedef struct PlayerCmd_s {
    /* 0x00 */ u8 cmd;
    /* 0x01 */ u8 sub;
    /* 0x02 */ s16 time;
    union {
        struct {
            /* 0x04 */ s32 a;
            /* 0x08 */ s32 b;
            /* 0x0C */ s32 c;
        } i;
        /* 0x04 */ HuVecF v;
    };
} PLAYERCMD;

typedef struct PlayerCmdBuf_s {
    /* 0x000 */ u8 readIdx;
    /* 0x001 */ u8 writeIdx;
    /* 0x002 */ u8 pauseF : 1;
    /* 0x002 */ u8 targetMode : 2;
    /* 0x002 */ u8 unk2 : 5;
    /* 0x004 */ PLAYERCMD cmd[32];
    /* 0x204 */ s16 masuId;
    /* 0x206 */ s16 modelId;
    /* 0x208 */ s16 time;
    /* 0x20A */ s16 maxTime;
    /* 0x20C */ HuVecF startPos;
    /* 0x218 */ HuVecF endPos;
    /* 0x224 */ char *objName;
} PLAYERCMDBUF;

#define angleStart startPos.y
#define angleEnd endPos.y

enum {
    PLAYERCMD_WAIT = 1,
    PLAYERCMD_ANGLE = 2,
    PLAYERCMD_MOT = 3,
    PLAYERCMD_CALL = 9,
    PLAYERCMD_SKIP = 10,
    PLAYERCMD_LOOP = 11,
    PLAYERCMD_END = 12
};

static const u16 CharMotNoTbl[30] = { 0, 0, 1, 2, 0x18, 3, 4, 0xB, 0x27, 0x1D, 0x1E, 0x15, 0x2A, 7, 0x21, 0x13, 0x28,
    0x29, 0x1C, 0x22, 0x17, 0x23, 0x24, 0x25, 0x26, 0x1B, 0x19, 0x1A, 0x11, 0 };
static int CharMotDirTbl[15] = { 0xB00000, 0x4F0000, 0xE10000, 0x10D0000, 0x1050000, 0x240000, 0xFE0000,
    0x480000, 0xEE0000, 0x410000, 0x1D0000, 0x3A0000, 0xDA0000, 0xDA0000, 0xDA0000 };
static GXColor DefaultMetalColor[2] = { { 0x80, 0xBE, 0x8C, 0xFF }, { 0x64, 0x32, 0x82, 0xFF } };

extern HU3D_CAMERA Hu3DCamera[];
extern int MBMasuWalkPreEvent(int playerNo, int id);

BOOL MBKillCheck(void);
void fn_80156604(void *tbl, int num);
void *MBMalloc(int size);
void *MBMallocFlush(int size);
int MBBikkuriMasuNextGet(int playerNo, s16 masuId);
int MBCapsuleBegin(int playerNo, int prevMasuId, int masuId);
void MBCapsuleKinokoSai(int playerNo);
void MBMasuCapsuleLandExec(int playerNo);
void MBStarDispSetAll(BOOL dispF);
void MBStarMasuDispSet(s16 masuId, BOOL dispF);
void MBTelopPlayerProc(int playerNo);
void MBMusBoardPlay(void);
void MBPauseDisableSet(BOOL flag);
void MBStatusDispForceSetAll(BOOL flag);
BOOL MBWipeSpecialStatGet(void);
void MBWipeFadeInMain(int time);
void MBWipeSpecialFadeInCreate(int a, int b);
void MBWipeFadeOut(void);
void MBCameraSkipSet(BOOL flag);
void MBMasuMetalEvent(int playerNo);
BOOL MBBranchEvent(int playerNo, s16 *next);
BOOL MBBranchEventDebug(int playerNo, s16 *next);
s16 MBGateMasuEvent(int playerNo, s16 masuId, s16 next);
void MBModelMetalCreate(MBMODELID id);
BOOL MBModelMetalKill(MBMODELID id);
void MBModelMetalTPLvlSet(MBMODELID id, float t);
void MBModelMetalColorSet(MBMODELID id, GXColor *shadow, GXColor *hilite);
void MBModelBiriQCreate(MBMODELID id);
BOOL MBModelBiriQKill(MBMODELID id);
void MBModelBiriQColorSet(MBMODELID id, int col, float level, GXColor color);
void MBModelGhostCreate(MBMODELID id, void *fb);
BOOL MBModelGhostKill(MBMODELID id);
void MBModelGhostTPLvlSet(MBMODELID id, float t);
u32 MBModelGhostFbCopySizeGet(void);
void MBEffectDispSet2(s16 id, BOOL dispF);
void MBEffectKill(s16 id);
int MBBoardDataNumGet(int dataNum);
void *HuDataReadNum(int dataNum, u32 heap);
int MBMasuMetalCheck(void);
u32 MBRandMod(u32 range);
void omDelObjEx(HUPROCESS *prc, OMOBJ *obj);
void omSetStatBit(OMOBJ *obj, u16 bit);
void HuPrcDestructorSet2(HUPROCESS *process, void (*func)(void));
float MBAngleEaseOut(float start, float end, float t);
void CharModelStepSet(s16 charNo, s16 step);
void CharMotionUpdateSet(s16 charNo, unsigned int dataNum, BOOL updateF);

void MBPlayerInit(BOOL noEventF);
void MBPlayerOrderReset(void);
void MBPlayerOrderReturnReset(int sub);
void MBPlayerClose(void);
MBPLAYERWORK *MBPlayerWorkGet(int playerNo);
void MBPlayerCommonMotionClose(int playerNo);
void MBPlayerCommonMotionCreate(int playerNo, int motNo);
void MBPlayerCommonMotionKill(int playerNo, int motNo);
void MBPlayerEarlyTurnHookSet(MBPLAYERTURNHOOK hook);
void MBPlayerLateTurnHookSet(MBPLAYERTURNHOOK hook);
void MBPlayerPreTurnHookSet(int playerNo, MBPLAYERHOOK hook);
void MBPlayerPostTurnHookSet(int playerNo, MBPLAYERHOOK hook);
void MBPlayerWalkHookSet(int playerNo, MBPLAYERWALKHOOK hook);
void MBTurnExec(BOOL intrF);
void MBTutorialTurnExec(BOOL intrF);
int MBPlayerSaiTypeGet(int statusEff);
void MBPlayerTeamWalkStart(int playerNo, int masuId);
int MBPlayerTeamWalkStepGet(int playerNo);
BOOL MBPlayerTeamWalkWait(int playerNo);
BOOL MBPlayerTeamMoveWait(int playerNo);
BOOL MBPlayerStopWait(int playerNo);
BOOL MBPlayerMoveCheck(int playerNo);
BOOL MBPlayerTeamMoveCheck(int playerNo);
BOOL MBPlayerMoveFlagCheck(int playerNo);
BOOL MBPlayerMoveFlagTeamCheck(int playerNo);
BOOL MBPlayerMoveFlagCheck2(int playerNo);
BOOL MBPlayerMoveFlagTeamCheck2(int playerNo);
int MBPlayerGrpPlayerGet(int grpNo);
int MBPlayerGrpPlayerGetOther(int grpNo);
s16 MBPlayerOtherGet(int playerNo);
void MBPlayerCmdProcCreate(int playerNo);
void MBPlayerCmdProcStart(int playerNo);
void MBPlayerCmdProcWait(int playerNo);
void MBPlayerCmdEnd(int playerNo);
void MBPlayerCmdWaitPush(int playerNo, int time);
void MBPlayerCmdAngleSetPush(int playerNo, float angle);
void MBPlayerCmdMotSetPush(int playerNo, int time, s32 motNo, float speed);
void MBPlayerCmdMoveToPush(int playerNo, int type, int time, float x, float y, float z);
void MBPlayerCmdMoveToVPush(int playerNo, int type, int time, HuVecF *pos);
void MBPlayerCmdMoveOfsPush(int playerNo, int type, int time, float x, float y, float z);
void MBPlayerCmdMoveOfsVPush(int playerNo, int type, int time, HuVecF *pos);
void MBPlayerCmdMoveToObjPush(int playerNo, int type, int time, s16 modelId, char *objName);
void MBPlayerCmdMasuJumpPush(int playerNo, int type, int time, s32 masuId);
void MBPlayerCmdMasuFlagJumpPush(int playerNo, int type, int time, s32 flag);
void MBPlayerCmdCallPush(int playerNo, void *func, s32 arg1, s32 arg2);
void MBPlayerCmdSkipPush(int playerNo);
void MBPlayerCmdLoopPush(int playerNo);
s16 MBPlayerCmdMasuGet(int playerNo);
void MBPlayerMasuWalkTo(int playerNo, int masuId, BOOL waitF);
void MBPlayerMasuWalk(int playerNo, BOOL waitF);
void MBPlayerMasuWalkPos(int playerNo, HuVecF *pos, BOOL waitF);
void MBPlayerMasuWalkSpeed(int playerNo, int masuId, s16 maxTime, BOOL waitF);
void MBPlayerWalkExec(int playerNo, HuVecF *srcPos, HuVecF *dstPos, s16 maxTime, HuVecF *rot, BOOL waitF);
void MBPlayerWalkMain(int playerNo, HuVecF *srcPos, HuVecF *dstPos, u32 motNo, float motSpeed, u32 motAttr,
    s16 maxTime, HuVecF *rot, BOOL waitF);
void MBPlayerRotateStart(int playerNo, s16 endAngle, s16 maxTime);
BOOL MBPlayerRotateCheck(int playerNo);
BOOL MBPlayerRotateCheckAll(void);
void MBPlayerSaiMotExec(int playerNo);
void MBWalkNumCreateColor(int playerNo, BOOL carF, int color);
void MBWalkNumCreate(int playerNo, BOOL carF);
void MBWalkNumKill(int playerNo);
void MBWalkNumDispSet(int playerNo, BOOL dispF);
void MBPlayerCornerSet(int playerNo, int masuId, BOOL resetF, float unused);
void MBPlayerPosFix2(int playerNo, int masuId, BOOL resetF);
void MBPlayerPosFixCorner(int masuId, s16 *playerList, HuVecF *outPos);
void MBPlayerPosFix(int playerNo, int masuId, BOOL resetF);
void MBPlayerPosFixAll(BOOL resetF);
void MBPlayerPosFixReset(int playerNo, int masuId, int corner);
void MBPlayerPosFixResetAll(int playerNo, int masuId, int corner, HuVecF *dstPos, BOOL walkF);
void MBPlayerPosFixOfsSet(int playerNo, int masuId, int corner, HuVecF *dstPos);
BOOL MBPlayerPosFixCheck(void);
void MBPlayerPosFixSnapSetAll(BOOL snapF);
void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
BOOL MBPlayerPosFixSnapGet(int playerNo);
void MBPlayerPosFixUnkFlagSet(int playerNo, BOOL flag);
void MBPlayerNoWalkSet(int grp);
int MBPlayerNoWalkGet(void);
void MBPlayerFlagSet(int no);
void MBPlayerFlagReset(int no);
BOOL MBPlayerFlagGet(int no);
void MBPlayerPosFixPosGet(int playerNo, int masuId, BOOL flag1, BOOL flag2, HuVecF *outPos);
void MBPlayerMetalSet(int playerNo, BOOL metalF);
void MBPlayerEffectSet(int playerNo, BOOL effectF);
void ResetPlayerMetalColor(void);
void MBPlayerMetalColorSet(GXColor *shadow, GXColor *hilite);
void MBPlayerBiriQSet(int playerNo, BOOL biriQF);
void MBPlayerGhostSet(int playerNo, BOOL ghostF);
void MBPlayerSwap(int playerNo1, int playerNo2);
void MBTeamSwap(int grpNo1, int grpNo2);
u32 MBPlayerNameMesGet(int playerNo);
char *MBPlayerNameGet(int playerNo);
u32 MBPlayerTagNameMesGet(int tagNo);
void MBPlayerAmbSet(int playerNo, float r, float g, float b);
MBMODELID MBPlayerModelGet(int playerNo);
HU3D_MODELID MBPlayerModelIDGet(int playerNo);
BOOL MBPlayerAllComCheck(void);
BOOL MBPlayerPlayerCheck(int playerNo);
int MBPlayerGrpFind(int playerNo);
int MBPlayerGrpFindOther(int playerNo);
int MBPlayerGrpFindPlayer(int grp, int index);

static inline int MBPlayerGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

int MBPlayerGrpFindOpp(int playerNo);
BOOL MBPlayerGrpCheckSame(int playerNo1, int playerNo2);
int MBPlayerGrpGetSafe(int playerNo);
float MBPlayerWalkSpeedGet(void);
void MBPlayerLayerSet(int playerNo, int layer);
void MBPlayerCameraSet(int playerNo, u16 cameraBit);
void MBPlayerCullRadiusSet(int playerNo, float radius);
void MBPlayerStubValSet(int playerNo, BOOL value);
void MBPlayerPosReset(int playerNo);
void MBPlayerPosResetAll(void);
void MBPlayerMtxSet(int playerNo, Mtx matrix);
void MBPlayerMtxGet(int playerNo, Mtx matrix);
void MBPlayerPosSetV(int playerNo, HuVecF *pos);
void MBPlayerPosSet(int playerNo, float x, float y, float z);
void MBPlayerPosGet(int playerNo, HuVecF *pos);
void MBPlayerRotSetV(int playerNo, HuVecF *rot);
void MBPlayerRotSet(int playerNo, float x, float y, float z);
void MBPlayerRotGet(int playerNo, HuVecF *rot);
void MBPlayerRotYSet(int playerNo, float rotY);
float MBPlayerRotYGet(int playerNo);
void MBPlayerScaleSetV(int playerNo, HuVecF *scale);
void MBPlayerScaleSet(int playerNo, float x, float y, float z);
void MBPlayerScaleGet(int playerNo, HuVecF *scale);
void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
void MBPlayerMotionBackupSet(int playerNo, int motNo, u32 attr);
int MBPlayerMotionBackupGet(int playerNo);
void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
int MBPlayerMotionCreate(int playerNo, int dataNum);
int MBPlayerMotionKill(int playerNo, int motNo);
void MBPlayerMotionSpeedSet(int playerNo, float speed);
void MBPlayerMotionTimeSet(int playerNo, float time);
float MBPlayerMotionTimeGet(int playerNo);
float MBPlayerMotionMaxTimeGet(int playerNo);
void MBPlayerMotionStartEndSet(int playerNo, float start, float end);
void MBPlayerModelAttrSet(int playerNo, u32 attr);
void MBPlayerModelAttrReset(int playerNo, u32 attr);
void MBPlayerMotionVoiceOnSet(int playerNo, int motNo, BOOL voiceOnF);
BOOL MBPlayerMotionEndCheck(int playerNo);
BOOL MBPlayerMotionEndCheckAll(void);
void MBPlayerMotionEndWait(int playerNo);
void MBPlayerMotIdleSet(int playerNo);
void MBPlayerCoinSet(int playerNo, int coin);
int MBPlayerCoinGet(int playerNo);
void MBPlayerCoinAdd(int playerNo, int coin);
void MBPlayerGrpCoinSet(int grp, int coin);
s16 MBPlayerGrpCoinGet(int grp);
int MBPlayerMaxCoinGet(void);
void MBPlayerStarSet(int playerNo, int star);
int MBPlayerStarGet(int playerNo);
void MBPlayerStarAdd(int playerNo, int star);
void MBPlayerGrpStarSet(int grp, int star);
s16 MBPlayerGrpStarGet(int grp);
int MBPlayerBestPathGet(void);
int MBPlayerRankGet(int playerNo);
s16 MBPlayerGrpRankGet(int grp);
void MBPlayerCapsuleUseSet(int capsuleNo);
int MBPlayerCapsuleUseGet(void);
int MBPlayerCapsuleMaxGet(void);
int MBPlayerCapsuleAdd(int playerNo, int capsuleNo);
int MBPlayerCapsuleRemove(int playerNo, int index);
void MBPlayerCapsuleRemoveAll(int playerNo);
int MBPlayerCapsuleFind(int playerNo, int capsuleNo);
s8 MBPlayerCapsuleGet(int playerNo, int index);
s8 MBPlayerGrpCapsuleGet(int grp, int index);
int MBPlayerCapsuleNumGet(int playerNo);
int MBPlayerGrpCapsuleNumGet(int grp);
BOOL MBPlayerKettouCheck(int playerNo, s16 masuId);
void MBPlayerWinLoseVoicePlay(int playerNo, int motNo, int seId);
int MBPlayerSePlay(int playerNo, s16 seId);
int MBPlayerVoicePanPlay(int playerNo, s16 seId);
void MBPlayerDispSet(int playerNo, BOOL dispF);
BOOL MBPlayerDispGet(int playerNo);
GXColor MBPlayerColorGet(int playerNo);
void MBPlayerBlackoutSet(BOOL value);
BOOL MBPlayerBlackoutGet(void);
void MBPlayerMasuCornerSet(int playerNo, s8 cornerNo);
s8 MBPlayerMasuCornerGet(int playerNo);
void MBMasuBlueEvent(int playerNo, int masuId);
void MBMasuCapsuleCoinEvent(int playerNo, int masuId);
void MBMasuRedEvent(int playerNo, int masuId);
int MBPlayerStatusEffSet(int playerNo, int type);
int MBPlayerStatusEffGet(int playerNo);
void MBPlayerStatusEffReset(int playerNo);
int MBPlayerStatusEffCountDec(int playerNo);
int MBPlayerStatusEffCountGet(int playerNo);
void MBPlayerStatusEffCountSet(int playerNo, int count);

static int *PlayerMotTblGet(int charNo);
static void PlayerMotReset(int playerNo);
static void PlayerTurnExec(int playerNo);
static BOOL PlayerViewSet(int playerNo, BOOL intrF, BOOL waitF, BOOL carF, BOOL unused);
static BOOL PlayerSaiExec(int playerNo);
static void PlayerWalkExec(int playerNo);
static void PlayerWalkProc(void);
static void PlayerTeamWalkCreate(int playerNo);
static void PlayerTeamWalkProc(void);
static void DestroyPlayerWalkProc(void);
static void ExecPreTurnHook(int playerNo);
static void ExecPostTurnHook(int playerNo);
static void PlayerCmdDestroy(void);
static void PlayerCmdProc(void);
static void PlayerCmdMotion(int playerNo, PLAYERCMD *cmd);
static void PlayerCmdMoveTo(int playerNo, PLAYERCMD *cmd);
static s16 PlayerCmdMoveMasu(int masuId, int dirBits);
static BOOL PlayerCmdMoveObj(int playerNo, PLAYERCMDBUF *buf, HuVecF *pos);
static BOOL PlayerCmdMoveObjOfs(int playerNo);
static PLAYERCMD *PlayerCmdNextGet(int playerNo, PLAYERCMD *tmp);
static int PlayerWalkModeGet(int playerNo, int masuId);
static void UpdatePlayerWalk(OMOBJ *obj);
static void UpdatePlayerRotate(OMOBJ *obj);
static void UpdateWalkNum(OMOBJ *obj);
static void PlayerPosFixMain(PLAYERPOSFIX *tbl, int playerNo, int masuId, BOOL resetF, float unused, BOOL tagF);
static void PlayerPosFixMain2(int playerNo, int masuId, BOOL resetF, float unused, BOOL tagF);
static void PosFixWatchUpdate(OMOBJ *obj);
static void PosFixUpdate(OMOBJ *obj);
static void PlayerMetalEffectHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx matrix);
static void PlayerBiriQEffect1Hook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx matrix);
/* Copies a vector with one double and one float move (same helper as coin.c, sai.c, last5.c). */
static inline void PlayerVecCopy(register const HuVecF *src, register HuVecF *dst)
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

#define EFFECT_RANDF() ((float)MBRandMod(0x10000000) * (1.0f / 268435456.0f))

static inline void EffectVecMul(register HuVecF *src, register HuVecF *scale, register HuVecF *dst)
{
    register float srcXY;
    register float scaleXY;
    register float srcZ;
    register float scaleZ;

    asm {
        psq_l srcXY, 0(src), 0, 0
        psq_l scaleXY, 0(scale), 0, 0
        lfs srcZ, 8(src)
        lfs scaleZ, 8(scale)
        ps_mul srcXY, srcXY, scaleXY
        fmuls srcZ, srcZ, scaleZ
        psq_st srcXY, 0(dst), 0, 0
        stfs srcZ, 8(dst)
    }
}

static float EffectRadiusGet(OMOBJ *obj, int playerNo, int *info);
static void PlayerMetalObjUpdate(OMOBJ *obj);
static void PlayerMetalKill(int playerNo);
static void PlayerMetalEffectCreate(OMOBJ *obj);
static void PlayerBiriQObjUpdate(OMOBJ *obj);
static void PlayerBiriQFlashSet(int playerNo);
static void PlayerBiriQKill(int playerNo);
static void PlayerBiriQEffectSet(int playerNo, BOOL effectF);
static void PlayerBiriQEffectCreate(OMOBJ *obj);
static void PlayerGhostObjUpdate(OMOBJ *obj);
static void PlayerGhostKill(int playerNo);
static void MasuCoinEvent(int playerNo, int coin);
static void MasuPointRotate(s16 masuId, int corner, HuVecF *out);
static void MasuCornerRotateXZ(s16 masuId, int corner, HuVecF *out);
static BOOL MasuCornerFlipCheck(s16 masuId, int corner);
static void MasuPointRotateTag(s16 masuId, int corner, HuVecF *out);
static void MasuCornerRotateXZTag(s16 masuId, int corner, HuVecF *out);
static int MasuCornerTagNextGet(int corner);
static int MasuCornerGet(s16 masuId, BOOL flipF);


static MBPLAYERWORK playerWork[8];
static u8 playerFlag[0x20];
static u8 posFixFlag[0x100];
static int motTbl[6];

static BOOL TurnIntrF;
static BOOL BlackoutF;
static MBPLAYERTURNHOOK EarlyTurnHook;
static MBPLAYERTURNHOOK LateTurnHook;
static OMOBJ *PosFixWatchObj;
static GXColor MetalShadowColor;
static GXColor MetalHiliteColor;
static int PlayerNoWalk;
static void *GhostFbCopy;
static int GhostNum;

void MBPlayerInit(BOOL noEventF)
{
    MBPLAYERWORK *workP;
    int i;
    int charNo;

    memset(playerWork, 0, sizeof(playerWork));
    memset(playerFlag, 0, sizeof(playerFlag));
    memset(posFixFlag, 0, sizeof(posFixFlag));
    MBPlayerNoWalkSet(-1);
    ResetPlayerMetalColor();
    GhostFbCopy = NULL;
    GhostNum = 0;
    if (_CheckFlag(MB_FLAG_EVENT_MG)) {
        GwSystem.turnPlayerNo = 0;
    }
    if (noEventF) {
        int startMasu = MBMasuMoveFlagFindPath(-1, MASU_FLAG_START);
        s16 grp;

        for (i = 0; MBPlayerNum > i; i++) {
            GwPlayer[i].ownerNo = GwPlayerConf[i].grp;
            grp = GwPlayerConf[i].grp;
            GwPlayer[i].grp = grp;
            GwPlayer[i].team = grp;
            GwPlayerConf[i].grp = grp;
        }
        for (i = 0; i < MBPlayerNum; i++) {
            if (_CheckFlag(MB_FLAG_TUTORIAL)) {
                GwPlayer[i].comF = TRUE;
                GwPlayerConf[i].iscom = TRUE;
            }
            GwPlayer[i].charNo = GwPlayerConf[i].charNo;
            GwPlayer[i].padNo = GwPlayerConf[i].padNo;
            GwPlayer[i].comF = GwPlayerConf[i].iscom;
            GwPlayer[i].comDif = GwPlayerConf[i].dif;
            GwPlayer[i].masuId = startMasu;
            GwPlayer[i].masuIdNext = startMasu;
            GwPlayer[i].statusEff = 0;
            MBPlayerStatusEffReset(i);
            MBPlayerCapsuleRemoveAll(i);
            GwPlayer[i].orderNo = i;
            MBPlayerMetalSet(i, FALSE);
            MBPlayerBiriQSet(i, FALSE);
            MBPlayerGhostSet(i, FALSE);
        }
        for (charNo = 0; charNo < 15; charNo++) {
            if (CharMotionAMemPGet(charNo)) {
                for (i = 0; i < MBPlayerNum; i++) {
                    if (charNo == GwPlayer[i].charNo) {
                        break;
                    }
                }
                if (i >= MBPlayerNum) {
                    CharDataClose(charNo);
                }
            }
        }
        for (i = 0; i < MBPlayerNum; i++) {
            if (!CharMotionAMemPGet(GwPlayer[i].charNo)) {
                CharMotionInit(GwPlayer[i].charNo);
            }
        }
        GwSystem.playerMode = 0;
    }
    workP = playerWork;
    for (i = 0; i < MBPlayerNum; i++, workP++) {
        MBMODELID modelId;

        workP->postTurnHook = NULL;
        workP->preTurnHook = NULL;
        workP->unk24 = NULL;
        workP->moveObj = NULL;
        workP->rotateObj = NULL;
        workP->playerNo = i;
        GwPlayer[i].playerNo = i;
        GwPlayerConf[i].iscom = GwPlayer[i].comF;
        GwPlayerConf[i].padNo = GwPlayer[i].padNo;
        GwPlayerConf[i].grp = GwPlayer[i].grp;
        GwPlayerConf[i].dif = GwPlayer[i].comDif;
        charNo = GwPlayer[i].charNo;
        GwPlayerConf[i].charNo = workP->charNo = charNo;
        modelId = workP->modelId = MBModelCharCreate(charNo, PlayerMotTblGet(charNo), 0);
        workP->posFixObj = omAddObjEx(MBObjMan, 256, 0, 0, -1, PosFixUpdate);
        ((POSFIXWORK *)workP->posFixObj->work)->playerNo = i;
        ((POSFIXWORK *)workP->posFixObj->work)->resetF = TRUE;
        ((POSFIXWORK *)workP->posFixObj->work)->masuId = (u8)GwPlayer[i].masuId;
        workP->masuId = GwPlayer[i].masuId;
        workP->motNo = 1;
        MBMotionSet(modelId, workP->motNo, ATTR_LOOP | 1);
        GwPlayer[i].lightF = TRUE;
        GwPlayer[i].masuPrev = -1;
        MBPlayerWorkGet(i)->moveEndF = TRUE;
        CharModelDataClose(charNo);
    }
    if (GWTeamFGet()) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            MBPLAYERWORK *a = MBPlayerWorkGet(MBPlayerGrpFindPlayer(i, 0));
            a->otherP = MBPlayerWorkGet(MBPlayerGrpFindPlayer(i, 1));
            MBPlayerWorkGet(MBPlayerGrpFindPlayer(i, 1))->otherP = a;
        }
    }
    if (noEventF) {
        MBPlayerOrderReturnReset(0);
    }
    MBPlayerPosFixSnapSetAll(FALSE);
    PlayerMotReset(GwPlayer[GwSystem.turnPlayerNo].grp);
    MBPlayerPosResetAll();
    PosFixWatchObj = omAddObjEx(MBObjMan, 256, 0, 0, -1, PosFixWatchUpdate);
    CharEffectLayerSet(5);
}


static void PlayerMotReset(int playerNo)
{
    int i;
    int no;

    if (!GWTeamFGet()) {
        GwSystem.turnPlayerNo = playerNo;
        no = playerNo;
        for (i = 0; i < MBPlayerNum; i++) {
            if (i == 0) {
                GwPlayer[no].orderNo = 0;
                MBPlayerWorkGet(no)->turnF = TRUE;
            } else {
                GwPlayer[no].orderNo = i + 1;
                MBPlayerWorkGet(no)->turnF = FALSE;
            }
            MBPlayerMotionSet(no, 1, ATTR_LOOP | 1);
            GwPlayer[no].masuIdNext = GwPlayer[no].masuId;
            no++;
            if (no >= MBPlayerNum) {
                no = 0;
            }
        }
    } else {
        no = playerNo;
        for (i = 0; i < MBPlayerTurnNum; i++) {
            int sub = GwPlayer[MBPlayerGrpFindPlayer(no, 0)].subF;
            int a = MBPlayerGrpFindPlayer(no, sub);
            int b = MBPlayerGrpFindPlayer(no, sub ^ 1);

            MBPlayerWorkGet(a)->moveF = FALSE;
            MBPlayerWorkGet(b)->moveF = TRUE;
            if (i == 0) {
                MBPlayerWorkGet(a)->turnF = TRUE;
                MBPlayerWorkGet(b)->turnF = TRUE;
                GwSystem.turnPlayerNo = a;
            } else {
                MBPlayerWorkGet(a)->turnF = FALSE;
                MBPlayerWorkGet(b)->turnF = FALSE;
            }
            GwPlayer[a].orderNo = i * 2;
            GwPlayer[b].orderNo = i * 2 + 1;
            MBPlayerMotionSet(a, 1, ATTR_LOOP | 1);
            MBPlayerMotionSet(b, 1, ATTR_LOOP | 1);
            GwPlayer[a].masuIdNext = GwPlayer[a].masuId;
            GwPlayer[b].masuIdNext = GwPlayer[b].masuId;
            no++;
            if (no >= MBPlayerTurnNum) {
                no = 0;
            }
        }
    }
}

void MBPlayerOrderReset(void)
{
    int i;

    if (!GWTeamFGet()) {
        for (i = 0; MBPlayerNum > i; i++) {
            GwPlayer[i].subF = 0;
        }
    } else {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            int a = MBPlayerGrpFindPlayer(i, 0);
            int s = 1 - GwPlayer[a].subF;
            int p = MBPlayerGrpFindPlayer(i, s);
            int q = MBPlayerGrpFindPlayer(i, s ^ 1);
            int f = 0;

            if (GwPlayer[p].comF) {
                f |= 1;
            }
            if (GwPlayer[q].comF) {
                f |= 2;
            }
            if (f == 1) {
                s = 1 - s;
            }
            GwPlayer[a].subF = s;
        }
    }
}

void MBPlayerOrderReturnReset(int sub)
{
    int i;

    if (!GWTeamFGet()) {
        for (i = 0; MBPlayerNum > i; i++) {
            GwPlayer[i].subF = 0;
        }
    } else {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            int a = MBPlayerGrpFindPlayer(i, 0);
            int s = sub;
            int p = MBPlayerGrpFindPlayer(i, s);
            int q = MBPlayerGrpFindPlayer(i, s ^ 1);
            int f = 0;

            if (GwPlayer[p].comF) {
                f |= 1;
            }
            if (GwPlayer[q].comF) {
                f |= 2;
            }
            if (f == 1) {
                s = 1 - s;
            }
            GwPlayer[a].subF = s;
        }
    }
}


void MBPlayerClose(void)
{
    int i;
    MBPLAYERWORK *workP = playerWork;

    for (i = 0; i < MBPlayerNum; i++, workP++) {
        if (workP->modelId != MB_MODEL_NONE) {
            PlayerMetalKill(i);
            PlayerBiriQKill(i);
            PlayerGhostKill(i);
            MBModelKill(workP->modelId);
            workP->modelId = MB_MODEL_NONE;
        }
        MBSaiNumKill(i);
    }
    if (GhostFbCopy) {
        HuMemDirectFree(GhostFbCopy);
        GhostFbCopy = NULL;
        GhostNum = 0;
    }
}

MBPLAYERWORK *MBPlayerWorkGet(int playerNo)
{
    return &playerWork[playerNo];
}

static int *PlayerMotTblGet(int charNo)
{
    int dir = CharMotDirTbl[charNo];

    motTbl[0] = dir | CharMotNoTbl[1];
    motTbl[1] = dir | CharMotNoTbl[2];
    motTbl[2] = dir | CharMotNoTbl[3];
    motTbl[3] = dir | CharMotNoTbl[4];
    motTbl[4] = -1;
    return motTbl;
}

void MBPlayerCommonMotionClose(int playerNo)
{
    int i;
    MBMODEL *model = MBModelGet(playerWork[playerNo].modelId);

    for (i = 0; i < 5; i++) { // MATCH HACK
    }
    while (i < 0x25) {
        if (model->motId[i] > 0) {
            MBMotionKill(playerWork[playerNo].modelId, i);
        }
        i++;
    }
}

void MBPlayerCommonMotionCreate(int playerNo, int motNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];

    if (MBModelGet(workP->modelId)->motId[motNo] <= 0) {
        MBMotionNoCreate(workP->modelId, CharMotDirTbl[workP->charNo] | CharMotNoTbl[motNo], motNo);
        switch (motNo) {
            case 12:
                MBPlayerMotionVoiceOnSet(playerNo, 12, FALSE);
                break;
            case 9:
                MBPlayerMotionVoiceOnSet(playerNo, 9, FALSE);
                break;
            case 13:
                MBPlayerMotionVoiceOnSet(playerNo, 13, FALSE);
                break;
            case 10:
                MBPlayerMotionVoiceOnSet(playerNo, 10, FALSE);
                break;
        }
    }
}

void MBPlayerCommonMotionKill(int playerNo, int motNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];
    MBMODEL *model = MBModelGet(workP->modelId);

    if (motNo >= 5 && (!workP->turnF || motNo >= 11)) {
        if (model->motId[motNo] > 0) {
            MBMotionKill(workP->modelId, motNo);
        }
    }
}

void MBPlayerEarlyTurnHookSet(MBPLAYERTURNHOOK hook)
{
    EarlyTurnHook = hook;
}

void MBPlayerLateTurnHookSet(MBPLAYERTURNHOOK hook)
{
    LateTurnHook = hook;
}

void MBPlayerPreTurnHookSet(int playerNo, MBPLAYERHOOK hook)
{
    playerWork[playerNo].preTurnHook = hook;
}

void MBPlayerPostTurnHookSet(int playerNo, MBPLAYERHOOK hook)
{
    playerWork[playerNo].postTurnHook = hook;
}

void MBPlayerWalkHookSet(int playerNo, MBPLAYERWALKHOOK hook)
{
    playerWork[playerNo].walkHook = hook;
}

void MBTurnExec(BOOL intrF)
{
    int no;
    int i;

    TurnIntrF = intrF;
    BlackoutF = FALSE;
    if (!GWTeamFGet()) {
        for (no = GwSystem.turnPlayerNo; no < MBPlayerNum; no++) {
            PlayerMotReset(no);
            PlayerTurnExec(no);
            TurnIntrF = FALSE;
        }
    } else {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (GwSystem.turnPlayerNo == MBPlayerGrpFindPlayer(i, 0)) {
                break;
            }
            if (GwSystem.turnPlayerNo == MBPlayerGrpFindPlayer(i, 1)) {
                break;
            }
        }
        for (; i < MBPlayerTurnNum; i++) {
            PlayerMotReset(i);
            PlayerTurnExec(MBPlayerGrpPlayerGet(i));
            TurnIntrF = FALSE;
        }
    }
}

void MBTutorialTurnExec(BOOL intrF)
{
    int no;
    int i;

    TurnIntrF = intrF;
    BlackoutF = FALSE;
    if (!GWTeamFGet()) {
        no = GwSystem.turnPlayerNo;
        while (no < MBPlayerNum) {
            PlayerMotReset(no);
            if (MBTutorialCall(1) >= 0) {
                no = GwSystem.turnPlayerNo;
            } else {
                PlayerTurnExec(no);
                TurnIntrF = FALSE;
                no++;
            }
        }
    } else {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (GwSystem.turnPlayerNo == MBPlayerGrpFindPlayer(i, 0)) {
                break;
            }
            if (GwSystem.turnPlayerNo == MBPlayerGrpFindPlayer(i, 1)) {
                break;
            }
        }
        while (i < MBPlayerTurnNum) {
            PlayerMotReset(i);
            if (MBTutorialCall(1) >= 0) {
                for (i = 0; i < MBPlayerTurnNum; i++) {
                    if (GwSystem.turnPlayerNo == MBPlayerGrpFindPlayer(i, 0)) {
                        break;
                    }
                    if (GwSystem.turnPlayerNo == MBPlayerGrpFindPlayer(i, 1)) {
                        break;
                    }
                }
            } else {
                PlayerTurnExec(MBPlayerGrpPlayerGet(i));
                TurnIntrF = FALSE;
                i++;
            }
        }
    }
}

static inline void PlayerTurnMotSetup(int playerNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];
    MBMODEL *model = MBModelGet(workP->modelId);
    int i;

    for (i = 0; i < 5; i++) { // MATCH HACK
    }
    for (; i < 11; i++) {
        MBPlayerCommonMotionCreate(playerNo, i);
    }
    for (; i < 0x25; i++) {
        if (model->motId[i] > 0) {
            MBMotionKill(workP->modelId, i);
        }
    }
}

static void PlayerTurnExec(int playerNo)
{
    MBPLAYERWORK *workP;
    int i;

    GwSystem.turnPlayerNo = playerNo;
    MBPlayerPosFixSnapSetAll(TRUE);
    MBPlayerPosResetAll();
    MBStarDispSetAll(TRUE);
    MBStarMasuDispSet(GwPlayer[playerNo].masuId, FALSE);
    if (!TurnIntrF) {
        MBCameraPlayerViewNextSnapSet(playerNo, 0);
        MBCameraSkipSet(0);
        MBCameraMotionWait();
        MBPlayerMotionSet(playerNo, 1, ATTR_LOOP | 1);
        MBPlayerRotYSet(playerNo, 0.0f);
        if (EarlyTurnHook) {
            EarlyTurnHook(playerNo);
        }
        MBStatusDispForceSetAll(TRUE);
        if (MBWipeSpecialStatGet()) {
            MBWipeFadeInMain(0x24);
        }
        GwPlayer[playerNo].capsuleNo = -1;
        (workP = &playerWork[playerNo])->unk16 = 0;
        PlayerTurnMotSetup(playerNo);
        if (workP->otherP) {
            PlayerTurnMotSetup(workP->otherP->playerNo);
        }
        ExecPreTurnHook(playerNo);
        omVibrate(playerNo, 20, 20, 0);
        MBPauseDisableSet(0);
        MBTutorialCall(4);
        MBMusBoardPlay();
        MBTelopPlayerProc(MBPlayerGrpGetSafe(playerNo));
        GwPlayer[playerNo].walkNum = -1;
        GwPlayer[playerNo].unk2_f = 0;
        GwSystem.playerMode = 0;
    } else {
        workP = &playerWork[playerNo];
        PlayerTurnMotSetup(playerNo);
        if (workP->otherP) {
            PlayerTurnMotSetup(workP->otherP->playerNo);
        }
    }
    while (TRUE) {
        switch (GwSystem.playerMode) {
            case 0:
            case 2:
                _ClearFlag(MB_FLAG_WALKDONE);
                PlayerTeamWalkCreate(playerNo);
                i = PlayerSaiExec(playerNo);
                if (GwPlayer[playerNo].walkNum != 0) {
                    GwSystem.playerMode = 3;
                }
                if (i) {
                    MBCapsuleKinokoSai(playerNo);
                    GwSystem.playerMode = 4;
                    continue;
                }
            case 3:
                MBPlayerPosFixSnapSetAll(TRUE);
                if (GwPlayer[playerNo].walkNum != 0) {
                    _ClearFlag(MB_FLAG_WALKDONE);
                    TurnIntrF = PlayerViewSet(playerNo, TRUE, TRUE, TRUE, TRUE);
                    MBCameraSkipSet(1);
                    if (GwPlayer[playerNo].walkNum != 0) {
                        PlayerWalkExec(playerNo);
                    }
                }
                MBPlayerMetalSet(playerNo, FALSE);
                MBPlayerBiriQSet(playerNo, FALSE);
                MBPlayerGhostSet(playerNo, FALSE);
                GwSystem.playerMode = 4;
            case 4:
                GwSystem.playerMode = 5;
            case 5:
                TurnIntrF = PlayerViewSet(playerNo, TurnIntrF, TRUE, FALSE, TRUE);
                GwSystem.playerMode = 6;
                MBMasuCapsuleLandExec(playerNo);
                i = MBMasuWalkEnd(playerNo, GwPlayer[playerNo].masuId);
                MBPlayerStatusEffCountDec(playerNo);
                MBPlayerStopWait(playerNo);
                if (MBPlayerOtherGet(playerNo) >= 0) {
                    MBPlayerGhostSet(MBPlayerOtherGet(playerNo), FALSE);
                }
                if (i == 0) {
                    GwSystem.playerMode = 7;
                    continue;
                }
            case 6:
                TurnIntrF = PlayerViewSet(playerNo, TurnIntrF, FALSE, FALSE, FALSE);
                GwSystem.playerMode = 7;
                MBCameraMotionWait();
                if (MBMasuWalkEndEvent(playerNo, GwPlayer[playerNo].masuId) == 0) {
                    break;
                }
            case 7:
                TurnIntrF = PlayerViewSet(playerNo, TurnIntrF, FALSE, FALSE, FALSE);
                MBPlayerRotateStart(playerNo, 0, 15);
                HuPrcSleep(15);
                MBCameraMotionWait();
                MBPlayerMotIdleSet(playerNo);
                break;
            default:
                break;
        }
        break;
    }
    MBPlayerTeamMoveCheck(playerNo);
    ExecPostTurnHook(playerNo);
    MBTutorialCall(5);
    if (MBPlayerGrpGetSafe(playerNo) < MBPlayerTurnNum - 1) {
        MBWipeSpecialFadeInCreate(6, 1);
    } else {
        MBWipeFadeOut();
    }
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerMotionBackupSet(i, TRUE, ATTR_LOOP | 1);
        MBPlayerCommonMotionClose(i);
    }
    if (LateTurnHook) {
        LateTurnHook(playerNo);
    }
}

static BOOL PlayerViewSet(int playerNo, BOOL intrF, BOOL waitF, BOOL carF, BOOL unused)
{
    BOOL wipeF = MBWipeSpecialStatGet();

    if (intrF || wipeF) {
        if (!wipeF) {
            if (carF) {
                MBCameraViewSet(playerNo, 2);
            } else {
                MBCameraPlayerViewNextSet(playerNo, 0);
            }
        } else {
            if (carF) {
                MBCameraViewWarp(playerNo, 2);
            } else {
                MBCameraPlayerViewNextSnapSet(playerNo, 0);
            }
        }
        if (waitF) {
            MBCameraMotionWait();
        }
        if (carF && GwPlayer[playerNo].walkNum != 0) {
            MBWalkNumCreate(playerNo, TRUE);
        }
        if (wipeF) {
            MBWipeFadeInMain(0x3c);
        }
        PlayerTeamWalkCreate(playerNo);
        intrF = FALSE;
    }
    return intrF;
}

int MBPlayerSaiTypeGet(int statusEff)
{
    int tbl[13][2] = {
        { 0, 0 }, { 1, 1 }, { 2, 2 }, { 3, 14 }, { 4, 13 }, { 5, 4 }, { 6, 3 },
        { 12, 1 }, { -1, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }
    };
    int i;

    for (i = 0; tbl[i][0] >= 0; i++) {
        if (statusEff == tbl[i][0]) {
            return tbl[i][1];
        }
    }
    return 0;
}


static BOOL PlayerSaiExec(int playerNo)
{
    int grp;
    int kinokoValue;
    int result;
    int saiType;
    int saiMax;
    int i;
    BOOL kinokoF = FALSE;
    BOOL cancelF = FALSE;
    int value[4];

    GwPlayer[playerNo].unkD_0 = 1;
    do {
        int capNum = MBPlayerCapsuleNumGet(playerNo);

        if (GwPlayer[playerNo].capsuleNo == -1 && !cancelF && capNum != 0) {
            GwSystem.playerMode = 0;
            result = MBCapsuleSelect(capNum);
            if (GwPlayer[playerNo].capsuleNo != -1) {
                GwPlayer[playerNo].capsuleUseNum++;
            }
        } else {
            MBStatusDispSetAll(TRUE);
            while (!MBStatusOffCheckAll()) {
                HuPrcVSleep();
            }
            GwSystem.playerMode = 2;
            if (_CheckFlag(MB_FLAG_TUTORIAL)) {
                saiType = MBPlayerSaiTypeGet(MBPlayerStatusEffGet(playerNo));
                saiMax = MBSaiMaxGet(saiType);
                for (i = 0; i < saiMax; i++) {
                    int v = MBTutorialCall(6);

                    if (v < 0) {
                        v = MBRandMod(MBSaiValueMaxGet(saiType));
                    }
                    value[i] = v;
                }
                if (saiMax <= 1) {
                    grp = GwPlayer[playerNo].grp;
                    result = MBSaiSingleExec(grp, MBPlayerSaiTypeGet(MBPlayerStatusEffGet(playerNo)),
                        value[0], TRUE, TRUE, FALSE, FALSE);
                } else {
                    result = MBSaiMultiExec(playerNo, saiType, 0, value, 0, TRUE, 0, 0);
                }
            } else {
                kinokoValue = -1;
                if (GwPlayer[playerNo].comF) {
                    if (MBPlayerSaiTypeGet(MBPlayerStatusEffGet(playerNo)) == 14) {
                        kinokoValue = MBMasuPKinokoValueGet(playerNo, GwPlayer[playerNo].masuId);
                    }
                }
                grp = GwPlayer[playerNo].grp;
                result = MBSaiSingleExec(grp, MBPlayerSaiTypeGet(MBPlayerStatusEffGet(playerNo)), kinokoValue,
                    TRUE, TRUE, FALSE, FALSE);
            }
        }
        switch (result) {
            case -3:
                MBSaiKill(playerNo);
                MBScrollExec(playerNo, 0);
                break;
            case -4:
                MBSaiKill(playerNo);
                MBScrollExec(playerNo, 1);
                break;
            case -6:
                cancelF = FALSE;
                MBSaiKill(playerNo);
                MBAudFXPlay(0x28);
                break;
            case -7:
                cancelF = TRUE;
                MBSaiKill(playerNo);
                break;
        }
    } while (result <= 0);
    if (MBPlayerStatusEffGet(playerNo) == 5) {
        kinokoF = TRUE;
    }
    GwPlayer[playerNo].masuSrc = GwPlayer[playerNo].masuId;
    GwPlayer[playerNo].walkNum = result;
    MBWalkNumCreate(playerNo, TRUE);
    MBSaiNumTeamKill(GwPlayer[playerNo].grp);
    MBTutorialCall(7);
    return kinokoF;
}

static void PlayerWalkExec(int playerNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];

    MBPlayerPosFixSnapSetAll(TRUE);
    MBPlayerNoWalkSet(GwPlayer[playerNo].grp);
    workP->walkQueueNum = 0;
    workP->walkProc = HuPrcChildCreate(PlayerWalkProc, 0x200d, 0xA000, 0, MBMainProc);
    workP->walkProc->property = workP;
    HuPrcDestructorSet2(workP->walkProc, DestroyPlayerWalkProc);
    while (workP->walkProc) {
        HuPrcVSleep();
    }
    _SetFlag(MB_FLAG_WALKDONE);
    MBPlayerNoWalkSet(-1);
}

static void PlayerWalkProc(void)
{
    int playerNo;
    MBPLAYERWORK *workP = HuPrcCurrentGet()->property;
    s16 next;
    int noDisp;

    playerNo = workP->playerNo;

    MBPlayerWorkGet(playerNo)->state = 0;
    MBPlayerWorkGet(playerNo)->moveEndF = TRUE;
    GwPlayer[playerNo].masuPrev = GwPlayer[playerNo].masuId;
    workP->walkHook = NULL;
    do {
        next = -1;
        next = MBBikkuriMasuNextGet(playerNo, GwPlayer[playerNo].masuId);
        if (next < 0) {
            if (!_CheckFlag(MB_FLAG_DEBUG_BRANCH) || _CheckFlag(MB_FLAG_TUTORIAL)) {
                if (MBBranchEvent(playerNo, &next)) {
                    break;
                }
                if (next <= 0) {
                    break;
                }
            } else {
                if (MBBranchEventDebug(playerNo, &next)) {
                    break;
                }
                if (next <= 0) {
                    break;
                }
            }
            next = MBGateMasuEvent(playerNo, GwPlayer[playerNo].masuId, next);
        }
        GwPlayer[playerNo].masuPrev = GwPlayer[playerNo].masuId;
        GwPlayer[playerNo].masuIdNext = next;
        MBPlayerWorkGet(playerNo)->masuPrev = -1;
        workP->masuNext = next;
        MBCapsuleBegin(playerNo, GwPlayer[playerNo].masuId, next);
        MBMasuWalkPreEvent(playerNo, next);
        if (GwPlayer[playerNo].walkNum == 0) {
            break;
        }
        MBPlayerTeamWalkStart(playerNo, GwPlayer[playerNo].masuPrev);
        if (workP->walkHook) {
            MBPlayerWorkGet(playerNo)->state = 4;
            workP->walkHook(playerNo);
            workP->walkHook = NULL;
        } else {
            MBPlayerMasuWalk(playerNo, TRUE);
        }
        MBPlayerWorkGet(playerNo)->state = 0;
        MBPlayerWorkGet(playerNo)->moveEndF = TRUE;
        MBPlayerWorkGet(playerNo)->unk12 = 0;
        GwPlayer[playerNo].masuId = next;
        MBTutorialCall(9);
        noDisp = MBMasuDispCheck(next) == 0;
        if (!noDisp && GwPlayer[playerNo].biriQF) {
            PlayerBiriQFlashSet(playerNo);
            MBMasuMetalEvent(playerNo);
        }
        if (!MBMasuWalkPostEvent(playerNo)) {
            next = GwPlayer[playerNo].masuId;
            if (!MBMasuWalk(playerNo, next)) {
                noDisp = MBMasuDispCheck(next) == 0;
                if (!noDisp) {
                    MBAudFXPlay(0x42a);
                    GwPlayer[playerNo].walkNum--;
                    if (GwPlayer[playerNo].walkNum < 0) {
                        GwPlayer[playerNo].walkNum = 0;
                    }
                    GwPlayer[playerNo].walkTotal++;
                    if (GwPlayer[playerNo].walkTotal > 999) {
                        GwPlayer[playerNo].walkTotal = 999;
                    }
                    if (GwPlayer[playerNo].walkNum == 0) {
                        MBWalkNumKill(playerNo);
                    }
                }
            }
        }
        MBTutorialCall(10);
    } while (GwPlayer[playerNo].walkNum != 0);
    workP->walkHook = NULL;
    MBWalkNumKill(playerNo);
    MBPlayerWorkGet(playerNo)->state = 0;
    MBPlayerWorkGet(playerNo)->moveEndF = TRUE;
    MBPlayerMotIdleSet(playerNo);
    HuPrcEnd();
}

static void PlayerTeamWalkCreate(int playerNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];
    MBPLAYERWORK *other = workP->otherP;

    if (other && !other->walkProc) {
        other->walkProc = HuPrcChildCreate(PlayerTeamWalkProc, 0x200d, 0xA000, 0, MBMainProc);
        other->walkProc->property = other;
        HuPrcDestructorSet2(other->walkProc, DestroyPlayerWalkProc);
    }
}

void MBPlayerTeamWalkStart(int playerNo, int masuId)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];

    if (workP->otherP && !MBPlayerMoveFlagCheck(playerNo)) {
        while (workP->walkQueueNum >= 8) {
            HuPrcVSleep();
        }
        workP->walkQueue[workP->walkQueueNum++] = masuId;
        workP->idleF = FALSE;
    }
}

int MBPlayerTeamWalkStepGet(int playerNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];
    int num = 0;

    if (!workP->otherP) {
        return 0;
    }
    if (!MBPlayerMoveFlagCheck(playerNo)) {
        num = workP->walkQueueNum;
    }
    return num;
}

BOOL MBPlayerTeamWalkWait(int playerNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];

    if (!workP->otherP) {
        return FALSE;
    }
    if (!MBPlayerMoveFlagCheck(playerNo)) {
        MBPlayerTeamWalkStart(playerNo, GwPlayer[playerNo].masuId);
        workP->otherP->waitF = FALSE;
        return TRUE;
    }
    return FALSE;
}

BOOL MBPlayerTeamMoveWait(int playerNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];

    if (!workP->otherP) {
        return FALSE;
    }
    if (!MBPlayerMoveFlagCheck(playerNo)) {
        workP->otherP->waitF = FALSE;
        while (!workP->idleF) {
            HuPrcVSleep();
        }
        while (!MBPlayerPosFixCheck()) {
            HuPrcVSleep();
        }
        return TRUE;
    }
    return FALSE;
}

BOOL MBPlayerStopWait(int playerNo)
{
    int snap = MBPlayerPosFixSnapGet(playerNo);

    if (!MBPlayerMoveFlagCheck(playerNo)) {
        if (MBPlayerTeamWalkWait(playerNo)) {
            MBPlayerPosFixSnapSet(playerNo, TRUE);
            MBPlayerMotIdleSet(playerNo);
            MBPlayerTeamMoveWait(playerNo);
            MBPlayerPosFixSnapSet(playerNo, snap);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL MBPlayerMoveCheck(int playerNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];

    if (MBPlayerTeamMoveWait(playerNo)) {
        workP->otherP->waitF = TRUE;
        return TRUE;
    }
    return FALSE;
}

BOOL MBPlayerTeamMoveCheck(int playerNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];

    if (!workP->otherP) {
        return FALSE;
    }
    if (!MBPlayerMoveFlagCheck(playerNo)) {
        MBPlayerTeamWalkStart(playerNo, GwPlayer[playerNo].masuId);
        MBPlayerTeamWalkStart(playerNo, -1);
        while (!workP->idleF) {
            HuPrcVSleep();
        }
        return TRUE;
    }
    return FALSE;
}

BOOL MBPlayerMoveFlagCheck(int playerNo)
{
    return playerWork[playerNo].moveF;
}

BOOL MBPlayerMoveFlagTeamCheck(int playerNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];

    if (GWTeamFGet()) {
        return !workP->moveF;
    }
    return TRUE;
}

BOOL MBPlayerMoveFlagCheck2(int playerNo)
{
    return playerWork[playerNo].moveF;
}

BOOL MBPlayerMoveFlagTeamCheck2(int playerNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];

    if (GWTeamFGet()) {
        return workP->moveF;
    }
    return TRUE;
}

int MBPlayerGrpPlayerGet(int grpNo)
{
    int playerNo = MBPlayerGrpFindPlayer(grpNo, 0);

    if (!MBPlayerMoveFlagTeamCheck(playerNo)) {
        playerNo = MBPlayerGrpFind(playerNo);
    }
    return playerNo;
}

int MBPlayerGrpPlayerGetOther(int grpNo)
{
    int playerNo;

    if (!GWTeamFGet()) {
        return -1;
    }
    playerNo = MBPlayerGrpFindPlayer(grpNo, 1);
    if (MBPlayerMoveFlagTeamCheck(playerNo)) {
        playerNo = MBPlayerGrpFind(playerNo);
    }
    return playerNo;
}

static void PlayerTeamWalkProc(void)
{
    int playerNo;
    int idleCnt;
    s16 masu;
    MBPLAYERWORK *workP;
    BOOL doneF;
    int i;
    s16 cur;

    workP = HuPrcCurrentGet()->property;
    doneF = FALSE;
    playerNo = workP->playerNo;
    MBPlayerWorkGet(playerNo)->state = 0;
    MBPlayerWorkGet(playerNo)->moveEndF = TRUE;
    workP->walkHook = NULL;
    idleCnt = 0;
    for (;;) {
        if (doneF) {
            idleCnt = 1;
        }
        masu = GwPlayer[playerNo].masuId;
        cur = masu;
        while (cur == masu) {
            while (workP->otherP->walkQueueNum == 0 || workP->waitF) {
                workP->otherP->idleF = TRUE;
                HuPrcVSleep();
                if (idleCnt != 0) {
                    idleCnt++;
                }
                if (idleCnt > 3) {
                    MBPlayerMotIdleSet(playerNo);
                    idleCnt = 0;
                }
            }
            masu = workP->otherP->walkQueue[0];
            for (i = 0; i < workP->otherP->walkQueueNum - 1; i++) {
                workP->otherP->walkQueue[i] = workP->otherP->walkQueue[i + 1];
            }
            workP->otherP->walkQueueNum--;
            cur = GwPlayer[playerNo].masuId;
        }
        if (masu < 0) {
            break;
        }
        GwPlayer[playerNo].masuPrev = GwPlayer[playerNo].masuId;
        GwPlayer[playerNo].masuIdNext = masu;
        MBPlayerWorkGet(playerNo)->masuPrev = -1;
        workP->masuNext = masu;
        MBCapsuleBegin(playerNo, GwPlayer[playerNo].masuId, masu);
        MBMasuWalkPreEvent(playerNo, masu);
        if (workP->walkHook) {
            MBPlayerWorkGet(playerNo)->state = 4;
            workP->walkHook(playerNo);
            workP->walkHook = NULL;
        } else {
            MBPlayerMasuWalk(playerNo, TRUE);
        }
        MBPlayerWorkGet(playerNo)->state = 0;
        MBPlayerWorkGet(playerNo)->moveEndF = TRUE;
        MBPlayerWorkGet(playerNo)->unk12 = 0;
        GwPlayer[playerNo].masuId = masu;
        MBMasuWalkPostEvent(playerNo);
        doneF = TRUE;
    }
    workP->walkHook = NULL;
    MBPlayerWorkGet(playerNo)->state = 0;
    MBPlayerWorkGet(playerNo)->moveEndF = TRUE;
    MBPlayerMotIdleSet(playerNo);
    workP->otherP->idleF = TRUE;
    HuPrcEnd();
}

static void DestroyPlayerWalkProc(void)
{
    MBPLAYERWORK *workP = HuPrcCurrentGet()->property;

    workP->walkProc = NULL;
}

static void ExecPreTurnHook(int playerNo)
{
    if (playerWork[playerNo].preTurnHook) {
        if (playerWork[playerNo].preTurnHook(playerNo)) {
            playerWork[playerNo].preTurnHook = NULL;
        }
    }
}

static void ExecPostTurnHook(int playerNo)
{
    if (playerWork[playerNo].postTurnHook) {
        if (playerWork[playerNo].postTurnHook(playerNo)) {
            playerWork[playerNo].postTurnHook = NULL;
        }
    }
}

s16 MBPlayerOtherGet(int playerNo)
{
    int other = -0xab;

    if (GWTeamFGet()) {
        other = MBPlayerGrpFind(playerNo);
    }
    return other;
}

void MBPlayerCmdProcCreate(int playerNo)
{
    MBPLAYERWORK *workP;

    if (playerNo != -0xab) {
        workP = &playerWork[playerNo];
        if (!workP->cmdProc) {
            workP->cmdProc = HuPrcChildCreate(PlayerCmdProc, 0x200d, 0xA000, 0, MBMainProc);
            workP->cmdProc->property = workP;
            HuPrcDestructorSet2(workP->cmdProc, PlayerCmdDestroy);
            workP->cmdBuf = MBMalloc(sizeof(PLAYERCMDBUF));
            ((PLAYERCMDBUF *)workP->cmdBuf)->pauseF = TRUE;
            ((PLAYERCMDBUF *)workP->cmdBuf)->masuId = GwPlayer[playerNo].masuId;
        }
    }
}

void MBPlayerCmdProcStart(int playerNo)
{
    MBPLAYERWORK *workP;

    if (playerNo != -0xab) {
        MBPlayerCmdProcWait(playerNo);
        workP = &playerWork[playerNo];
        ((PLAYERCMDBUF *)workP->cmdBuf)->pauseF = FALSE;
    }
}

void MBPlayerCmdProcWait(int playerNo)
{
    PLAYERCMDBUF *buf;

    if (playerNo == -0xab) {
        return;
    }
    while ((buf = (PLAYERCMDBUF *)playerWork[playerNo].cmdBuf) != NULL) {
        if (buf->pauseF) {
            return;
        }
        if (buf->readIdx == buf->writeIdx) {
            return;
        }
        HuPrcVSleep();
    }
}

void MBPlayerCmdEnd(int playerNo)
{
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, NULL);
        cmd->cmd = PLAYERCMD_END;
    }
}

static void PlayerCmdDestroy(void)
{
    MBPLAYERWORK *workP = HuPrcCurrentGet()->property;

    HuMemDirectFree(workP->cmdBuf);
    workP->cmdBuf = NULL;
    workP->cmdProc = NULL;
}

static void PlayerCmdProc(void)
{
    MBPLAYERWORK *workP = HuPrcCurrentGet()->property;
    PLAYERCMDBUF *buf;
    int next;
    int endF = FALSE;
    int sleepF = TRUE;
    PLAYERCMD *cmd;

    while (!endF) {
        if (sleepF) {
            HuPrcVSleep();
        }
        sleepF = TRUE;
        buf = workP->cmdBuf;
        PlayerCmdMoveObjOfs(workP->playerNo);
        if (buf->pauseF) {
            continue;
        }
        if (buf->readIdx == buf->writeIdx) {
            continue;
        }
        next = buf->readIdx + 1;
        if (next >= 0x20) {
            next = 0;
        }
        cmd = &buf->cmd[next];
        sleepF = FALSE;
        switch (cmd->cmd) {
            case PLAYERCMD_END:
                endF = TRUE;
                break;
            case PLAYERCMD_SKIP:
                buf->pauseF = TRUE;
                break;
            case PLAYERCMD_LOOP:
                buf->targetMode = 0;
                sleepF = FALSE;
                break;
            case PLAYERCMD_CALL:
                ((void (*)(int, s32, s32))cmd->i.a)(workP->playerNo, cmd->i.b, cmd->i.c);
                break;
            case PLAYERCMD_WAIT:
            case PLAYERCMD_ANGLE:
            case PLAYERCMD_MOT:
                PlayerCmdMotion(workP->playerNo, cmd);
                break;
            default:
                PlayerCmdMoveTo(workP->playerNo, cmd);
                break;
        }
        buf->readIdx = next;
    }
    buf->readIdx = buf->writeIdx;
    HuPrcEnd();
}

static void PlayerCmdMotion(int playerNo, PLAYERCMD *cmd)
{
    s32 motNo;
    u32 a;
    MBPLAYERWORK *workP = &playerWork[playerNo];
    PLAYERCMDBUF *buf = workP->cmdBuf;

    buf->time = 0;
    buf->maxTime = cmd->time;
    switch (cmd->cmd) {
        case PLAYERCMD_WAIT:
            MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 4.0f, 0x40000001);
            if (buf->maxTime == 0) {
                buf->maxTime = 20;
            }
            while (buf->time < buf->maxTime) {
                PlayerCmdMoveObjOfs(playerNo);
                HuPrcVSleep();
                buf->time++;
            }
            break;
        case PLAYERCMD_ANGLE:
            buf->maxTime = 15;
            buf->angleStart = MBAngleWrap(MBPlayerRotYGet(playerNo));
            buf->angleEnd = MBAngleWrap(cmd->v.y);
            if (FloatAbs(MBAngleWrap2(buf->angleEnd, buf->angleStart)) > 5.0f) {
                MBPlayerMotionShiftSet(playerNo, 2, 0.0f, 5.0f, 0x40000001);
            } else {
                MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 5.0f, 0x40000001);
            }
            while (buf->time < buf->maxTime) {
                float t = MBSinDeg(90.0f * ((float)buf->time / (float)buf->maxTime));

                MBPlayerRotYSet(playerNo, MBAngleLerp(buf->angleStart, buf->angleEnd, t));
                PlayerCmdMoveObjOfs(playerNo);
                HuPrcVSleep();
                buf->time++;
            }
            MBPlayerRotYSet(playerNo, buf->angleEnd);
            MBPlayerMotionSet(playerNo, 1, 0x40000001);
            break;
        case PLAYERCMD_MOT:
            a = cmd->i.a;
            if (a & 0xFFFF0000) {
                motNo = MBPlayerMotionCreate(playerNo, a);
            } else {
                motNo = a;
                if (MBModelGet(workP->modelId)->motId[motNo] <= 0) {
                    MBMotionNoCreate(workP->modelId, CharMotDirTbl[workP->charNo] | CharMotNoTbl[motNo], motNo);
                    switch (motNo) {
                        case 12:
                            MBPlayerMotionVoiceOnSet(playerNo, 12, FALSE);
                            break;
                        case 9:
                            MBPlayerMotionVoiceOnSet(playerNo, 9, FALSE);
                            break;
                        case 13:
                            MBPlayerMotionVoiceOnSet(playerNo, 13, FALSE);
                            break;
                        case 10:
                            MBPlayerMotionVoiceOnSet(playerNo, 10, FALSE);
                            break;
                    }
                }
                motNo = cmd->i.a;
            }
            MBPlayerMotionShiftSet(playerNo, motNo, 0.0f, 4.0f, buf->maxTime ? 0x40000001 : 0);
            MBPlayerMotionSpeedSet(playerNo, cmd->v.y);
            if (buf->maxTime) {
                while (buf->time < buf->maxTime) {
                    PlayerCmdMoveObjOfs(playerNo);
                    HuPrcVSleep();
                    buf->time++;
                }
            } else {
                while (!MBPlayerMotionEndCheck(playerNo)) {
                    PlayerCmdMoveObjOfs(playerNo);
                    HuPrcVSleep();
                }
            }
            break;
    }
    PlayerCmdMoveObjOfs(playerNo);
}

static void PlayerCmdMoveTo(int playerNo, PLAYERCMD *cmd)
{
    HuVecF diff;
    HuVecF rot;
    HuVecF pos;
    float speed;
    int maxTime;
    int rotF;
    MBPLAYERWORK *workP = &playerWork[playerNo];
    PLAYERCMDBUF *buf = workP->cmdBuf;

    buf->targetMode = 0;
    MBPlayerPosGet(playerNo, &buf->startPos);
    switch (cmd->sub) {
        case 2:
            buf->targetMode = 1;
            buf->modelId = cmd->i.a;
            buf->objName = (char *)cmd->i.b;
            break;
        case 3:
            buf->targetMode = 2;
            buf->masuId = cmd->i.a;
            MBPlayerPosFixPosGet(playerNo, buf->masuId, 0, 0, &diff);
            break;
        case 4:
            buf->targetMode = 2;
            buf->masuId = (s16)PlayerCmdMoveMasu(buf->masuId, cmd->i.a); // MATCH HACK
            MBPlayerPosFixPosGet(playerNo, buf->masuId, 0, 0, &diff);
            break;
        case 1:
            VECAdd(&cmd->v, &buf->startPos, &buf->endPos);
            break;
        default:
            PlayerVecCopy(&cmd->v, &buf->endPos);
            break;
    }
    PlayerCmdMoveObj(playerNo, buf, &buf->endPos);
    maxTime = 20;
    speed = 1.0f;
    switch (cmd->cmd) {
        case 4:
            workP->state = 1;
            MBPlayerMotionShiftSet(playerNo, 3, 0.0f, 4.0f, 0x40000001);
            rotF = 0;
            break;
        case 5:
            MBPlayerCommonMotionCreate(playerNo, 5);
            MBPlayerCommonMotionCreate(playerNo, 6);
            workP->state = 2;
            MBPlayerMotionShiftSet(playerNo, 5, 6.0f, 2.0f, 0);
            maxTime = 24;
            rotF = 0;
            break;
        case 7:
            workP->state = 2;
            maxTime = 24;
            rotF = 0;
            break;
        case 6:
            MBPlayerCommonMotionCreate(playerNo, 3);
            workP->state = 3;
            MBPlayerMotionShiftSet(playerNo, 8, 0.0f, 4.0f, 0x40000001);
            speed = 2.0f;
            VECSubtract(&buf->endPos, &buf->startPos, &diff);
            maxTime = VECMag(&diff) / 15.000001f;
            if (buf->startPos.y >= buf->endPos.y) {
                diff.x = -diff.x;
                diff.y = -diff.y;
                diff.z = -diff.z;
                speed = -speed;
            }
            rot.x = rot.z = 0.0f;
            rot.y = 180.0 * (atan2(diff.x, diff.z) / M_PI);
            MBPlayerRotSetV(playerNo, &rot);
            rotF = 1;
            break;
        default:
            workP->state = 1;
            rotF = 1;
            break;
    }
    if (cmd->cmd != 8 && cmd->cmd != 0 && cmd->cmd != 7) {
        MBPlayerMotionSpeedSet(playerNo, speed);
    }
    if (!rotF) {
        VECSubtract(&buf->endPos, &buf->startPos, &rot);
        if (VECMag(&rot) >= 5.0f) {
            float ang = 180.0 * (atan2(rot.x, rot.z) / M_PI);

            MBPlayerRotYSet(playerNo, ang);
        }
    }
    buf->time = 0;
    buf->maxTime = cmd->time;
    if (buf->maxTime == 0) {
        buf->maxTime = maxTime;
    }
    GwPlayer[playerNo].moveF = TRUE;
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    while (buf->time < buf->maxTime) {
        float rate;

        buf->time++;
        rate = (float)buf->time / (float)buf->maxTime;
        PlayerCmdMoveObj(playerNo, buf, &buf->endPos);
        VECSubtract(&buf->endPos, &buf->startPos, &pos);
        VECScale(&pos, &pos, rate);
        VECAdd(&buf->startPos, &pos, &pos);
        if (cmd->cmd == 5 || cmd->cmd == 7) {
            float a;

            playerWork[playerNo].moveEndF = FALSE;
            if (buf->time >= buf->maxTime - 2) {
                a = 1.0f;
                playerWork[playerNo].moveEndF = TRUE;
            } else {
                a = (float)buf->time / (float)(buf->maxTime - 2);
            }
            pos.y += 100.0 * (2.0 * sin(M_PI * (180.0f * a) / 180.0));
            if (cmd->cmd == 5 && buf->time == buf->maxTime - 5) {
                MBPlayerMotionShiftSet(playerNo, 6, 2.0f, 2.0f, 0);
            }
        }
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    PlayerCmdMoveObj(playerNo, buf, &buf->endPos);
    MBPlayerPosSetV(playerNo, &buf->endPos);
    GwPlayer[playerNo].moveF = FALSE;
    playerWork[playerNo].moveEndF = TRUE;
}

static s16 PlayerCmdMoveMasu(int masuId, int dirBits)
{
    static s16 MasuMoveAngle[10] = { 225, 180, 135, 270, 0, 90, 315, 0, 45, 0 };
    s16 linkTbl[10];
    float angTbl[19]; // MATCH HACK
    HuVecF diff;
    HuVecF srcPos;
    HuVecF pos;
    MASU *masu = MBMasuGet(masuId);
    int num;
    int i;
    int mode;
    float target;
    float best;
    int bestNo;

    for (i = 0; i < masu->linkNum; i++) {
        linkTbl[i] = masu->linkTbl[i];
    }
    num = i + MBMasuLinkSrcGet(masuId, &linkTbl[i]);
    MBMasuPosGet(masuId, &srcPos);
    for (i = 0; i < num; i++) {
        MBMasuPosGet(linkTbl[i], &pos);
        VECSubtract(&pos, &srcPos, &diff);
        angTbl[i] = 180.0 * (atan2(diff.x, diff.z) / M_PI);
    }
    mode = 4;
    if (dirBits & 8) {
        mode = 1;
    }
    if (dirBits & 4) {
        mode += 3;
    }
    if (dirBits & 1) {
        mode -= 1;
    }
    if (dirBits & 2) {
        mode += 1;
    }
    target = MasuMoveAngle[mode];
    bestNo = -1;
    best = 9999.0f;
    for (i = 0; i < num; i++) {
        float d = FloatAbs(MBAngleWrap2(angTbl[i], target));

        if (d < best) {
            bestNo = i;
            best = d;
        }
    }
    return linkTbl[bestNo];
}

static BOOL PlayerCmdMoveObj(int playerNo, PLAYERCMDBUF *buf, HuVecF *pos)
{
    if (buf->targetMode == 0) {
        return FALSE;
    }
    switch (buf->targetMode) {
        case 1:
            if (buf->objName) {
                Hu3DModelObjPosGet(MBModelIDGet(buf->modelId), buf->objName, pos);
            } else {
                MBModelPosGet(buf->modelId, pos);
            }
            break;
        case 2:
            MBMasuPosGet(buf->masuId, pos);
            VECAdd(pos, &playerWork[playerNo].posFixLocal, pos);
            break;
    }
    return TRUE;
}

static BOOL PlayerCmdMoveObjOfs(int playerNo)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];
    PLAYERCMDBUF *buf = workP->cmdBuf;
    HuVecF pos;
    int setF;

    if (buf->targetMode == 0) {
        setF = FALSE;
    } else {
        switch (buf->targetMode) {
            case 1:
                if (buf->objName) {
                    Hu3DModelObjPosGet(MBModelIDGet(buf->modelId), buf->objName, &pos);
                } else {
                    MBModelPosGet(buf->modelId, &pos);
                }
                break;
            case 2:
                MBMasuPosGet(buf->masuId, &pos);
                VECAdd(&pos, &workP->posFixLocal, &pos);
                break;
        }
        setF = TRUE;
    }
    if (setF) {
        MBPlayerPosSetV(playerNo, &pos);
        return TRUE;
    }
    return FALSE;
}

static inline PLAYERCMD *PlayerCmdBufNext(MBPLAYERWORK *workP)
{
    PLAYERCMDBUF *buf;
    int next;

    while (TRUE) {
        buf = workP->cmdBuf;
        next = buf->writeIdx + 1;
        if (next >= 0x20) {
            next = 0;
        }
        if (next == buf->readIdx) {
            HuPrcVSleep();
            continue;
        }
        buf->writeIdx = next;
        return &buf->cmd[next];
    }
}

static PLAYERCMD *PlayerCmdNextGet(int playerNo, PLAYERCMD *tmp)
{
    PLAYERCMD *cmd;
    PLAYERCMDBUF *buf;
    MBPLAYERWORK *workP;
    HUPROCESS *cur = HuPrcCurrentGet();
    int next;

    workP = &playerWork[playerNo];
    if (workP->cmdProc == cur) {
        cmd = tmp;
    } else {
        while (TRUE) {
            workP = &playerWork[playerNo];
            buf = workP->cmdBuf;
            next = buf->writeIdx + 1;
            if (next >= 0x20) {
                next = 0;
            }
            if (next == buf->readIdx) {
                HuPrcVSleep();
                continue;
            }
            cmd = &buf->cmd[next];
            buf->writeIdx = next;
            break;
        }
    }
    memset(cmd, 0, sizeof(PLAYERCMD));
    return cmd;
}

#define CMD_PUSH_BEGIN(h) \
    PLAYERCMD tmp; \
    PLAYERCMD *cmd; \
    if (playerNo == -0xab) { \
        return; \
    } \
    cmd = PlayerCmdNextGet(playerNo, &tmp)

void MBPlayerCmdWaitPush(int playerNo, int time)
{
    PLAYERCMD tmp;
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, &tmp);
        cmd->cmd = PLAYERCMD_WAIT;
        cmd->time = time;
        cmd->v.z = 0.0f;
        cmd->v.y = 0.0f;
        cmd->v.x = 0.0f;
        if (cmd == &tmp) {
            PlayerCmdMotion(playerNo, cmd);
        }
    }
}

void MBPlayerCmdAngleSetPush(int playerNo, float angle)
{
    PLAYERCMD tmp;
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, &tmp);
        cmd->cmd = PLAYERCMD_ANGLE;
        cmd->time = 0;
        cmd->v.z = 0.0f;
        cmd->v.x = 0.0f;
        cmd->v.y = angle;
        if (cmd == &tmp) {
            PlayerCmdMotion(playerNo, cmd);
        }
    }
}

void MBPlayerCmdMotSetPush(int playerNo, int time, s32 motNo, float speed)
{
    PLAYERCMD tmp;
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, &tmp);
        cmd->cmd = PLAYERCMD_MOT;
        cmd->time = time;
        cmd->i.a = motNo;
        cmd->v.y = speed;
        if (cmd == &tmp) {
            PlayerCmdMotion(playerNo, cmd);
        }
    }
}

void MBPlayerCmdMoveToPush(int playerNo, int type, int time, float x, float y, float z)
{
    PLAYERCMD tmp;
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, &tmp);
        cmd->cmd = type;
        cmd->time = time;
        cmd->v.x = x;
        cmd->v.y = y;
        cmd->v.z = z;
        if (cmd == &tmp) {
            PlayerCmdMoveTo(playerNo, cmd);
        }
    }
}

void MBPlayerCmdMoveToVPush(int playerNo, int type, int time, HuVecF *pos)
{
    PLAYERCMD tmp;
    PLAYERCMD *cmd;
    float x;
    float y;
    float z;

    z = pos->z;
    y = pos->y;
    x = pos->x;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, &tmp);
        cmd->cmd = type;
        cmd->time = time;
        cmd->v.x = x;
        cmd->v.y = y;
        cmd->v.z = z;
        if (cmd == &tmp) {
            PlayerCmdMoveTo(playerNo, cmd);
        }
    }
}

void MBPlayerCmdMoveOfsPush(int playerNo, int type, int time, float x, float y, float z)
{
    PLAYERCMD tmp;
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, &tmp);
        cmd->cmd = type;
        cmd->sub = 1;
        cmd->time = time;
        cmd->v.x = x;
        cmd->v.y = y;
        cmd->v.z = z;
        if (cmd == &tmp) {
            PlayerCmdMoveTo(playerNo, cmd);
        }
    }
}

void MBPlayerCmdMoveOfsVPush(int playerNo, int type, int time, HuVecF *pos)
{
    PLAYERCMD tmp;
    PLAYERCMD *cmd;
    float x;
    float y;
    float z;

    z = pos->z;
    y = pos->y;
    x = pos->x;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, &tmp);
        cmd->cmd = type;
        cmd->time = time;
        cmd->v.x = x;
        cmd->v.y = y;
        cmd->v.z = z;
        if (cmd == &tmp) {
            PlayerCmdMoveTo(playerNo, cmd);
        }
    }
}

void MBPlayerCmdMoveToObjPush(int playerNo, int type, int time, s16 modelId, char *objName)
{
    PLAYERCMD tmp;
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, &tmp);
        cmd->cmd = type;
        cmd->sub = 2;
        cmd->time = time;
        cmd->i.a = modelId;
        cmd->i.b = (s32)objName;
        if (cmd == &tmp) {
            PlayerCmdMoveTo(playerNo, cmd);
        }
    }
}

void MBPlayerCmdMasuJumpPush(int playerNo, int type, int time, s32 masuId)
{
    PLAYERCMD tmp;
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, &tmp);
        cmd->cmd = type;
        cmd->sub = 3;
        cmd->time = time;
        cmd->i.a = masuId;
        if (cmd == &tmp) {
            PlayerCmdMoveTo(playerNo, cmd);
        }
    }
}

void MBPlayerCmdMasuFlagJumpPush(int playerNo, int type, int time, s32 flag)
{
    PLAYERCMD tmp;
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, &tmp);
        cmd->cmd = type;
        cmd->sub = 4;
        cmd->time = time;
        cmd->i.a = flag;
        if (cmd == &tmp) {
            PlayerCmdMoveTo(playerNo, cmd);
        }
    }
}

void MBPlayerCmdCallPush(int playerNo, void *func, s32 arg1, s32 arg2)
{
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, NULL);
        cmd->cmd = PLAYERCMD_CALL;
        cmd->time = 0;
        cmd->i.a = (s32)func;
        cmd->i.b = arg1;
        cmd->i.c = arg2;
    }
}

void MBPlayerCmdSkipPush(int playerNo)
{
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, NULL);
        cmd->cmd = PLAYERCMD_SKIP;
        cmd->time = 0;
        cmd->v.z = 0.0f;
        cmd->v.y = 0.0f;
        cmd->v.x = 0.0f;
    }
}

void MBPlayerCmdLoopPush(int playerNo)
{
    PLAYERCMD tmp;
    PLAYERCMD *cmd;

    if (playerNo != -0xab) {
        cmd = PlayerCmdNextGet(playerNo, &tmp);
        cmd->cmd = PLAYERCMD_LOOP;
        if (cmd == &tmp) {
            ((PLAYERCMDBUF *)MBPlayerWorkGet(playerNo)->cmdBuf)->targetMode = 0;
        }
    }
}

s16 MBPlayerCmdMasuGet(int playerNo)
{
    MBPLAYERWORK *workP;

    if (playerNo == -0xab) {
        return 0;
    }
    workP = &playerWork[playerNo];
    return ((PLAYERCMDBUF *)workP->cmdBuf)->masuId;
}

static int PlayerWalkModeGet(int playerNo, int masuId)
{
    int i;
    int prevNo;
    MASU *masu = MBMasuGet(masuId);
    BOOL linkF = FALSE;
    s16 prev;

    /* prevNo is the int copy the first loop compares; prev stays s16 for the swap below. */
    prevNo = prev = GwPlayer[playerNo].masuPrev;
    if (prevNo < 0) {
        return 0;
    }
    for (i = 0; i < MBMasuLinkNumGet(masuId); i++) {
        if (prevNo == MBMasuLinkGet(masuId, i)) {
            linkF = TRUE;
        }
    }
    if (linkF) {
        for (i = 0; i < MBMasuLinkNumGet(prev); i++) {
            if (masuId == MBMasuLinkGet(prev, i)) {
                linkF = FALSE;
            }
        }
    }
    if (linkF) {
        int tmp = masuId;

        masuId = prev;
        prev = tmp;
        masu = MBMasuGet(masuId);
    }
    {
        MASU *prevMasu = MBMasuGet(prev);

        if ((prevMasu->flag & 2) && (masu->flag & 1)) {
            return 1;
        }
        if ((prevMasu->flag & 8) && (masu->flag & 4)) {
            return 2;
        }
    }
    return 0;
}

void MBPlayerMasuWalkTo(int playerNo, int masuId, BOOL waitF)
{
    GwPlayer[playerNo].masuTarget = masuId;
    MBPlayerMasuWalk(playerNo, waitF);
}

void MBPlayerMasuWalk(int playerNo, BOOL waitF)
{
    MBPlayerWorkGet(playerNo)->unk12 = TRUE;
    MBPlayerWalkExec(playerNo, NULL, NULL, (s16)MBPlayerWalkSpeedGet(), NULL, waitF);
    MBPlayerWorkGet(playerNo)->unk12 = FALSE;
}

void MBPlayerMasuWalkPos(int playerNo, HuVecF *pos, BOOL waitF)
{
    MBPlayerWalkExec(playerNo, NULL, pos, (s16)MBPlayerWalkSpeedGet(), NULL, waitF);
}

void MBPlayerMasuWalkSpeed(int playerNo, int masuId, s16 maxTime, BOOL waitF)
{
    HuVecF pos;

    MBMasuPosGet(masuId, &pos);
    MBPlayerWorkGet(playerNo)->unk12 = TRUE;
    MBPlayerWalkExec(playerNo, NULL, &pos, maxTime, NULL, waitF);
    MBPlayerWorkGet(playerNo)->unk12 = FALSE;
}

void MBPlayerWalkExec(int playerNo, HuVecF *srcPos, HuVecF *dstPos, s16 maxTime, HuVecF *rot, BOOL waitF)
{
    MBPlayerWalkMain(playerNo, srcPos, dstPos, 0, 1.0f, 0x40000001, maxTime, rot, waitF);
}

void MBPlayerWalkMain(int playerNo, HuVecF *srcPos, HuVecF *dstPos, u32 motNo, float motSpeed, u32 motAttr,
    s16 maxTime, HuVecF *rot, BOOL waitF)
{
    OMOBJ *obj;
    PLAYERWALKWORK *work;
    MBPLAYERWORK *workP;
    int rotF = FALSE;
    HuVecF diff;
    HuVecF rotV;

    obj = omAddObjEx(MBObjMan, 256, 0, 0, -1, UpdatePlayerWalk);
    work = (PLAYERWALKWORK *)&obj->work;
    playerWork[playerNo].moveObj = obj;
    if (srcPos) {
        obj->trans.x = srcPos->x;
        obj->trans.y = srcPos->y;
        obj->trans.z = srcPos->z;
    } else {
        MBPlayerPosGet(playerNo, &obj->trans);
    }
    if (dstPos) {
        obj->rot.x = dstPos->x;
        obj->rot.y = dstPos->y;
        obj->rot.z = dstPos->z;
        work->mode = 0;
    } else {
        work->mode = PlayerWalkModeGet(playerNo, GwPlayer[playerNo].masuTarget);
        MBPlayerPosFixPosGet(playerNo, GwPlayer[playerNo].masuTarget, 0, 1, &obj->rot);
    }
    if (motNo == 0) {
        switch (work->mode) {
            case 0:
                playerWork[playerNo].state = 1;
                MBPlayerMotionShiftSet(playerNo, 3, 0.0f, 4.0f, 0x40000001);
                break;
            case 1:
                playerWork[playerNo].state = 2;
                MBPlayerMotionShiftSet(playerNo, 5, 6.0f, 2.0f, 0);
                maxTime = 24;
                break;
            case 2:
                playerWork[playerNo].state = 3;
                MBPlayerMotionShiftSet(playerNo, 8, 0.0f, 4.0f, 0x40000001);
                motSpeed = 2.0f;
                VECSubtract(&obj->rot, &obj->trans, &diff);
                maxTime = VECMag(&diff) / 15.000001f;
                if (obj->trans.y >= obj->rot.y) {
                    diff.x = -diff.x;
                    diff.y = -diff.y;
                    diff.z = -diff.z;
                    motSpeed = -motSpeed;
                }
                rotV.x = rotV.z = 0.0f;
                rotV.y = 180.0 * (atan2(diff.x, diff.z) / M_PI);
                MBPlayerRotSetV(playerNo, &rotV);
                rotF = TRUE;
                break;
        }
    } else {
        MBPlayerMotionShiftSet(playerNo, motNo, 0.0f, 4.0f, motAttr);
    }
    MBPlayerMotionSpeedSet(playerNo, motSpeed);
    if (!rotF) {
        if (!rot) {
            float ang;

            VECSubtract(&obj->rot, &obj->trans, &rotV);
            ang = 180.0 * (atan2(rotV.x, rotV.z) / M_PI);
            MBPlayerRotYSet(playerNo, ang);
        } else {
            MBPlayerRotSetV(playerNo, rot);
        }
    }
    if (srcPos) {
        MBPlayerPosSetV(playerNo, srcPos);
    }
    obj->scale.x = obj->trans.x;
    obj->scale.y = obj->trans.y;
    obj->scale.z = obj->trans.z;
    work->playerNo = playerNo;
    work->time = 0;
    work->maxTime = maxTime;
    workP = &playerWork[work->playerNo];
    if (workP->unk12) {
        workP->masuPrev = work->maxTime;
    }
    GwPlayer[playerNo].moveF = TRUE;
    if (waitF) {
        while (GwPlayer[playerNo].moveF) {
            HuPrcVSleep();
        }
    }
    (workP = &playerWork[playerNo])->state = 0;
    workP->moveEndF = TRUE;
}

static void UpdatePlayerWalk(OMOBJ *obj)
{
    PLAYERWALKWORK *work = (PLAYERWALKWORK *)&obj->work;
    MBPLAYERWORK *workP;
    float t;

    if (MBKillCheck() || work->killF) {
        GwPlayer[work->playerNo].moveF = FALSE;
        omDelObjEx(HuPrcCurrentGet(), obj);
        playerWork[work->playerNo].moveObj = NULL;
        return;
    }
    work->time++;
    t = (float)work->time / (float)work->maxTime;
    obj->trans.x = obj->scale.x + t * (obj->rot.x - obj->scale.x);
    obj->trans.y = obj->scale.y + t * (obj->rot.y - obj->scale.y);
    obj->trans.z = obj->scale.z + t * (obj->rot.z - obj->scale.z);
    workP = &playerWork[work->playerNo];
    if (workP->unk12) {
        workP->masuPrev = work->maxTime - work->time;
    }
    if (work->time >= work->maxTime) {
        GwPlayer[work->playerNo].moveF = FALSE;
        MBPlayerPosSet(work->playerNo, obj->rot.x, obj->rot.y, obj->rot.z);
        omDelObjEx(HuPrcCurrentGet(), obj);
        playerWork[work->playerNo].moveObj = NULL;
        return;
    }
    if (work->mode != 1) {
        MBPlayerPosSet(work->playerNo, obj->trans.x, obj->trans.y, obj->trans.z);
    } else {
        float a;

        playerWork[work->playerNo].moveEndF = FALSE;
        if (work->time >= work->maxTime - 2) {
            a = 1.0f;
            playerWork[work->playerNo].moveEndF = TRUE;
        } else {
            a = (float)work->time / (float)(work->maxTime - 2);
        }
        MBPlayerPosSet(work->playerNo, obj->trans.x,
            obj->trans.y + 100.0 * (2.0 * sin(M_PI * (180.0f * a) / 180.0)), obj->trans.z);
        if (work->time == work->maxTime - 5) {
            MBPlayerMotionShiftSet(work->playerNo, 6, 2.0f, 2.0f, 0);
        }
    }
}

// MATCH HACK
#pragma dont_inline on
void MBPlayerRotateStart(int playerNo, s16 endAngle, s16 maxTime)
{
    OMOBJ *obj;
    PLAYERROTWORK *work;
    float diff;

    if (maxTime > 0) {
        if (playerWork[playerNo].rotateObj) {
            obj = playerWork[playerNo].rotateObj;
        } else {
            obj = omAddObjEx(MBObjMan, 256, 0, 0, -1, UpdatePlayerRotate);
            playerWork[playerNo].rotateObj = obj;
        }
        work = (PLAYERROTWORK *)&obj->work;
        work->killF = FALSE;
        work->maxTime = maxTime;
        work->playerNo = playerNo;
        work->time = 0;
        obj->rot.y = MBPlayerRotYGet(playerNo);
        obj->scale.z = endAngle;
        diff = fmod((float)endAngle - obj->rot.y, 360.0);
        if ((s16)diff == 0) {
            MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 5.0f, 0x40000001);
            work->killF = TRUE;
        } else {
            if (diff < 0.0f) {
                diff += 360.0f;
            }
            if (diff > 180.0f) {
                diff -= 360.0f;
            }
            obj->scale.y = diff;
            if (__fabs(diff) > 5.0f) {
                MBPlayerMotionShiftSet(playerNo, 2, 0.0f, 5.0f, 0x40000001);
            } else {
                MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 5.0f, 0x40000001);
            }
        }
    }
}

#pragma dont_inline reset

static void UpdatePlayerRotate(OMOBJ *obj)
{
    PLAYERROTWORK *work = (PLAYERROTWORK *)&obj->work;
    float s;

    if (work->killF || MBKillCheck()) {
        MBPlayerRotYSet(work->playerNo, obj->scale.z);
        playerWork[work->playerNo].rotateObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    s = (float)work->time++ / (float)work->maxTime;
    s = sin(M_PI * (90.0f * s) / 180.0);
    MBPlayerRotYSet(work->playerNo, obj->rot.y + s * obj->scale.y);
    if (work->time >= work->maxTime) {
        work->killF = TRUE;
        MBPlayerMotionSet(work->playerNo, 1, 0x40000001);
    }
}

BOOL MBPlayerRotateCheck(int playerNo)
{
    return playerWork[playerNo].rotateObj == NULL;
}

BOOL MBPlayerRotateCheckAll(void)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        MBPLAYERWORK *workP = &playerWork[i];
        if (workP->rotateObj) {
            return FALSE;
        }
    }
    return TRUE;
}

void MBPlayerSaiMotExec(int playerNo)
{
    int i;

    MBPlayerMotionSet(playerNo, 7, 0);
    i = 0;
    do {
        if (i++ == 27) {
            MBSaiObjHit(playerNo);
        }
        HuPrcVSleep();
    } while (!MBPlayerMotionEndCheck(playerNo));
    MBPlayerMotIdleSet(playerNo);
}

void MBWalkNumCreateColor(int playerNo, BOOL carF, int color)
{
    HU3D_CAMERA *cam = Hu3DCamera;
    OMOBJ *obj;
    WALKNUMWORK *work;
    HuVecF pos;
    HuVecF scr;
    Mtx mtx;
    int i;

    if (playerWork[playerNo].walkNumObj) {
        return;
    }
    obj = omAddObjEx(MBObjMan, 32258, 20, 0, -1, UpdateWalkNum);
    playerWork[playerNo].walkNumObj = obj;
    omSetStatBit(obj, 0x100);
    work = (WALKNUMWORK *)&obj->work;
    work->dispF = TRUE;
    work->killF = FALSE;
    work->playerNo = playerNo;
    work->carF = carF;
    for (i = 0; i < 20; i++) {
        int id = MBCoinMdlCreate(i % 10, color);

        MBCoinMdlLayerSet(id, 4);
        MBCoinMdlDispSet(id, FALSE);
        obj->mdlId[i] = id;
    }
    MBPlayerPosGet(playerNo, &pos);
    MB3DtoPosNorm(&pos, 1, &scr);
    obj->trans.y = scr.y;
    pos.y += 300.0f;
    MB3DtoPosNorm(&pos, 1, &scr);
    obj->trans.y = scr.y - obj->trans.y;
    obj->trans.z = scr.z;
    if (carF) {
        double c;
        float t;

        MBPlayerPosGet(playerNo, &pos);
        pos.y += 300.0f;
        C_MTXLookAt(mtx, &cam->pos, &cam->up, &cam->target);
        PSMTXMultVec(mtx, &pos, &scr);
        c = cos(M_PI * (0.5f * cam->fov) / 180.0);
        t = sin(M_PI * (0.5f * cam->fov) / 180.0) / c;
        obj->rot.y = scr.y / (t * scr.z);
        obj->rot.z = -scr.z;
    }
}

void MBWalkNumCreate(int playerNo, BOOL carF)
{
    MBWalkNumCreateColor(playerNo, carF, 0);
}

static void UpdateWalkNum(OMOBJ *obj)
{
    WALKNUMWORK *work = (WALKNUMWORK *)&obj->work;
    HU3D_CAMERA *cam;
    HuVecF pos;
    HuVecF scr;
    float scale;
    float s2;
    float rotY;
    float ratio;
    int i;
    int ones;
    int tens;
    BOOL shownF = FALSE;

    cam = Hu3DCamera;
    if (work->killF || MBKillCheck()) {
        for (i = 0; i < 20; i++) {
            if (obj->mdlId[i] != -1) {
                MBCoinMdlNumDec(obj->mdlId[i]);
                obj->mdlId[i] = -1;
            }
        }
        omDelObjEx(HuPrcCurrentGet(), obj);
        playerWork[work->playerNo].walkNumObj = NULL;
        return;
    }
    if (MBPauseFlagCheck()) {
        return;
    }
    MBPlayerPosGet(work->playerNo, &pos);
    MB3DtoPosNorm(&pos, 1, &scr);
    scr.y += obj->trans.y;
    scr.z = obj->trans.z;
    ratio = (sin(M_PI * (0.5f * cam[2].fov) / 180.0) / cos(M_PI * (0.5f * cam[2].fov) / 180.0));
    scale = ratio * -scr.z;
    scr.x *= 1.2f * scale;
    scr.y *= scale;
    PlayerVecCopy(&scr, &pos);
    MBCameraRotGet(&scr);
    rotY = -scr.x;
    for (i = 0; i < 20; i++) {
        MBCoinMdlDispSet(obj->mdlId[i], FALSE);
    }
    if (!work->dispF) {
        return;
    }
    s2 = ((float)(sin(M_PI * (0.5f * cam->fov) / 180.0) / cos(M_PI * (0.5f * cam->fov) / 180.0)));
    s2 = ratio / (float)s2;
    tens = GwPlayer[work->playerNo].walkNum / 10;
    if (tens) {
        MBCoinMdlDispSet(obj->mdlId[tens], TRUE);
        MBCoinMdlPosSet(obj->mdlId[tens], pos.x - 60.000004f * s2, pos.y, pos.z);
        MBCoinMdlRotSet(obj->mdlId[tens], rotY, 0.0f, 0.0f);
        MBCoinMdlScaleSet(obj->mdlId[tens], s2, s2, s2);
        shownF = TRUE;
    }
    ones = GwPlayer[work->playerNo].walkNum % 10 + 10;
    if (ones) {
        MBCoinMdlDispSet(obj->mdlId[ones], TRUE);
        if (!shownF) {
            MBCoinMdlPosSet(obj->mdlId[ones], pos.x, pos.y, pos.z);
        } else {
            MBCoinMdlPosSet(obj->mdlId[ones], pos.x + 60.000004f * s2, pos.y, pos.z);
        }
        MBCoinMdlRotSet(obj->mdlId[ones], rotY, 0.0f, 0.0f);
        MBCoinMdlScaleSet(obj->mdlId[ones], s2, s2, s2);
    }
}

void MBWalkNumKill(int playerNo)
{
    OMOBJ *obj = playerWork[playerNo].walkNumObj;

    if (obj) {
        ((WALKNUMWORK *)&obj->work)->killF = TRUE;
    }
}

void MBWalkNumDispSet(int playerNo, BOOL dispF)
{
    OMOBJ *obj = playerWork[playerNo].walkNumObj;

    if (obj) {
        ((WALKNUMWORK *)&obj->work)->dispF = dispF;
    }
}

static inline void PosFixTblBuild(PLAYERPOSFIX *tbl)
{
    PLAYERPOSFIX *p;
    int i;

    for (i = 0, p = tbl; i < MBPlayerNum; p++, i++) {
        MBPLAYERWORK *workP = &playerWork[i];
        GWPLAYER *player = &GwPlayer[i];

        memset(p, 0, sizeof(PLAYERPOSFIX));
        p->hitF = FALSE;
        p->notWalkF = FALSE;
        p->snapF = MBPlayerPosFixSnapGet(i);
        p->masuId = player->masuId;
        p->prevMasu = workP->masuId;
        p->posFixMasu = workP->unk0C;
        p->order = player->orderNo;
        p->corner = workP->corner;
        MBPlayerPosGet(i, &p->pos);
    }
}

static inline void PosFixTblApply(PLAYERPOSFIX *tbl, int masuId, BOOL resetF)
{
    int i;
    PLAYERPOSFIX *p;

    for (i = 0, p = tbl; i < MBPlayerNum; i++, p++) {
        if (p->hitF) {
            if (!p->ofsF) {
                if (resetF) {
                    MBPlayerPosSetV(i, &p->pos);
                    MBPlayerPosFixReset(i, masuId, p->corner);
                } else {
                    MBPlayerPosFixResetAll(i, masuId, p->corner, &p->pos, !p->notWalkF);
                }
            } else {
                MBPlayerPosFixOfsSet(i, masuId, p->corner, &p->pos);
            }
            MBPlayerMasuCornerSet(i, p->corner);
            playerWork[i].unk0C = masuId;
            playerWork[i].corner = p->corner;
        }
    }
}

#pragma optimization_level 4
/* Assigns each player standing on masuId a corner slot. playerNo is the player whose position is wanted
 * (-1 none, -2 all). */
static void PlayerPosFixMain(PLAYERPOSFIX *tbl, int playerNo, int masuId, BOOL resetF, float unused, BOOL tagF)
{
    s16 key[8][2];
    s16 list[16][2];
    u8 used[8];
    int num;
    int placed;
    s32 sortNum;
    int i;
    int idx;
    int j;
    int mode;
    PLAYERPOSFIX *e;

    if (tagF || playerNo == -2) {
        tagF = TRUE;
    }
    if (!GWTeamFGet()) {
        tagF = FALSE;
    }
    num = 0;
    for (i = 0, e = tbl; i < MBPlayerNum; i++, e++) {
        if (resetF && (masuId == e->masuId || masuId == e->prevMasu)) {
            e->prevMasu = 0;
        }
        key[num][0] = e->order;
        if (playerNo != i) {
            if (e->masuId == 0) {
                continue;
            }
            if (e->prevMasu > 0) {
                if (masuId != e->prevMasu) {
                    continue;
                }
                if (masuId == e->masuId) {
                    e->prevMasu = 0;
                }
            } else if (masuId != e->masuId) {
                continue;
            }
        } else {
            key[num][0] -= 0x20;
        }
        key[num][1] = i;
        num++;
    }
    if (num <= 0) {
        return;
    }
    sortNum = num;
    fn_80156604(key, sortNum);
    mode = 0;
    if (tagF) {
        int grp = MBPlayerGrpGet(key[0][1]);

        mode = 1;
        for (i = 1; i < num; i++) {
            if (grp == GwPlayer[key[i][1]].grp) {
                key[i][0] -= 0x20;
                mode = 2;
                if (key[0][0] >= 0) {
                    key[0][0] -= 0x20;
                }
                break;
            }
        }
        if (mode > 1) {
            fn_80156604(key, sortNum);
        } else {
            mode = 0;
        }
    }
    placed = 0;
    if (playerNo != -1) {
        if (mode < 2) {
            PLAYERPOSFIX *e = &tbl[key[0][1]];

            MBMasuPosGet(masuId, &e->pos);
            e->corner = 0;
            e->hitF = TRUE;
            if (e->prevMasu > 0) {
                e->ofsF = TRUE;
            }
            placed = 1;
        } else {
            int corner = 0;

            for (; placed < 2; placed++) {
                PLAYERPOSFIX *e = &tbl[key[placed][1]];
                int grp = GwPlayer[key[placed][1]].grp;

                e->notWalkF = (grp == MBPlayerNoWalkGet()) ? TRUE : FALSE;
                if (placed == 0) {
                    corner = MasuCornerGet(masuId, !e->notWalkF);
                } else {
                    corner = MasuCornerTagNextGet(corner);
                }
                MasuPointRotateTag(masuId, corner, &e->pos);
                e->corner = corner + 2;
                e->hitF = TRUE;
                if (e->prevMasu > 0) {
                    e->ofsF = TRUE;
                }
            }
        }
    }
    if (placed >= num) {
        return;
    }
    {
        int nA;
        int nB;
        s16(*pivot)[2];
        int half;

        nA = nB = 0;
        pivot = &list[8];
        for (j = placed; j < num; j++) {
            PLAYERPOSFIX *e;

            idx = key[j][1];
            e = &tbl[idx];

            used[j] = 2;
            if (!resetF && e->posFixMasu == masuId) {
                int c;

                used[j] = 0;
                c = e->corner;
                if (MasuCornerFlipCheck(masuId, c)) {
                    nB++;
                    (pivot - nB)[0][0] = -c;
                    (pivot - nB)[0][1] = idx;
                } else {
                    pivot[nA][0] = c;
                    pivot[nA][1] = idx;
                    nA++;
                }
            }
        }
        if (nB + nA > 1) {
            fn_80156604(pivot - nB, nA + nB);
        }
        for (i = placed; i < num; i++) {
            if (used[i]) {
                int idx = key[i][1];

                if (nB < nA) {
                    nB++;
                    (pivot - nB)[0][0] = 0;
                    (pivot - nB)[0][1] = idx;
                } else {
                    pivot[nA][0] = 0;
                    pivot[nA][1] = idx;
                    nA++;
                }
            }
        }
        half = (nB - nA) / 2;
        pivot -= half;
        nA += half;
        nB -= half;
        for (i = 0; i < nA; i++) {
            e = &tbl[pivot[i][1]];
            e->corner = i * 2;
        }
        for (i = 1; i <= nB; i++) {
            e = &tbl[(pivot - i)[0][1]];
            e->corner = i * 2 - 1;
        }
    }
    {
        int k;

        for (k = placed; k < num; k++) {
            PLAYERPOSFIX *e = &tbl[key[k][1]];

            MasuPointRotate(masuId, e->corner, &e->pos);
            e->corner += 10;
            e->hitF = TRUE;
            if (e->prevMasu > 0) {
                e->ofsF = TRUE;
            }
        }
    }
}

#pragma optimization_level reset

/* Fills one table entry from the player state. */
static inline void PosFixEntInit(PLAYERPOSFIX *tbl, int playerNo)
{
    PLAYERPOSFIX *e = &tbl[playerNo];
    MBPLAYERWORK *workP = &playerWork[playerNo];
    GWPLAYER *player = &GwPlayer[playerNo];

    memset(e, 0, sizeof(PLAYERPOSFIX));
    e->hitF = FALSE;
    e->notWalkF = FALSE;
    e->snapF = MBPlayerPosFixSnapGet(playerNo);
    e->masuId = player->masuId;
    e->prevMasu = workP->masuId;
    e->posFixMasu = workP->unk0C;
    e->order = player->orderNo;
    e->corner = workP->corner;
    MBPlayerPosGet(playerNo, &e->pos);
}

static void PlayerPosFixMain2(int playerNo, int masuId, BOOL resetF, float unused, BOOL tagF)
{
    PLAYERPOSFIX tbl[8];
    PLAYERPOSFIX *p;
    int i;

    posFixFlag[masuId] = 0;
    for (i = 0; i < MBPlayerNum; i++) {
        PosFixEntInit(tbl, i);
    }
    PlayerPosFixMain(tbl, playerNo, masuId, resetF, unused, tagF);
    for (i = 0, p = tbl; i < MBPlayerNum; i++, p++) {
        if (p->hitF) {
            if (!p->ofsF) {
                if (resetF) {
                    MBPlayerPosSetV(i, &p->pos);
                    MBPlayerPosFixReset(i, masuId, p->corner);
                } else {
                    MBPlayerPosFixResetAll(i, masuId, p->corner, &p->pos, !p->notWalkF);
                }
            } else {
                MBPlayerPosFixOfsSet(i, masuId, p->corner, &p->pos);
            }
            MBPlayerMasuCornerSet(i, p->corner);
            playerWork[i].unk0C = masuId;
            playerWork[i].corner = p->corner;
        }
    }
}

void MBPlayerCornerSet(int playerNo, int masuId, BOOL resetF, float unused)
{
    PLAYERPOSFIX tbl[8];

    if (!MBPlayerFlagGet(masuId)) {
        posFixFlag[masuId] = 0;
        PosFixTblBuild(tbl);
        PlayerPosFixMain(tbl, playerNo, masuId, resetF, unused, FALSE);
        PosFixTblApply(tbl, masuId, resetF);
    }
}

void MBPlayerPosFix2(int playerNo, int masuId, BOOL resetF)
{
    PLAYERPOSFIX tbl[8];

    if (!MBPlayerFlagGet(masuId)) {
        posFixFlag[masuId] = 0;
        PosFixTblBuild(tbl);
        PlayerPosFixMain(tbl, playerNo, masuId, resetF, 0.0f, FALSE);
        PosFixTblApply(tbl, masuId, resetF);
    }
}

void MBPlayerPosFixCorner(int masuId, s16 *playerList, HuVecF *outPos)
{
    PLAYERPOSFIX tbl[8];
    int i;
    s16 *idP;
    HuVecF *dstP;

    for (i = 0; i < MBPlayerNum; i++) {
        PLAYERPOSFIX *e = &tbl[i];
        MBPLAYERWORK *workP = &playerWork[i];
        GWPLAYER *player = &GwPlayer[i];

        memset(e, 0, sizeof(PLAYERPOSFIX));
        e->hitF = FALSE;
        e->notWalkF = FALSE;
        e->snapF = MBPlayerPosFixSnapGet(i);
        e->masuId = player->masuId;
        e->prevMasu = workP->masuId;
        e->posFixMasu = workP->unk0C;
        e->order = player->orderNo;
        e->corner = workP->corner;
        MBPlayerPosGet(i, &e->pos);
        e->snapF = TRUE;
    }
    for (i = 0; playerList[i] >= 0; i++) {
        PLAYERPOSFIX *e = &tbl[playerList[i]];

        e->masuId = masuId;
        e->prevMasu = 0;
    }
    PlayerPosFixMain(tbl, -2, masuId, TRUE, 0.0f, TRUE);
    for (idP = playerList, dstP = outPos; *idP >= 0; idP++, dstP++) {
        PlayerVecCopy(&tbl[*idP].pos, dstP);
    }
}

void MBPlayerPosFix(int playerNo, int masuId, BOOL resetF)
{
    PLAYERPOSFIX tbl[8];

    if (!MBPlayerFlagGet(masuId)) {
        posFixFlag[masuId] = 0;
        PosFixTblBuild(tbl);
        PlayerPosFixMain(tbl, playerNo, masuId, resetF, 0.0f, FALSE);
        PosFixTblApply(tbl, masuId, resetF);
    }
}

void MBPlayerPosFixAll(BOOL resetF)
{
    s16 masuList[18];
    int num = 0;
    int i;
    int j;

    for (i = 0; i < MBPlayerNum; i++) {
        s16 masuId = GwPlayer[i].masuId;

        if (masuId > 0 && masuId < MASU_MAX) {

            masuList[num] = masuId;
            for (j = 0; masuId != masuList[j]; j++) {
            }
            if (num <= j) {
                num++;
            }
        }
    }
    for (i = 0; i < num; i++) {
        if (!MBPlayerFlagGet(masuList[i])) {
            PlayerPosFixMain2(-2, masuList[i], resetF, 0.0f, TRUE);
        }
    }
    for (i = 1; i < MBMasuNumGet(); i++) {
        posFixFlag[i] = 0;
    }
}

void MBPlayerPosFixReset(int playerNo, int masuId, int corner)
{
    MBPLAYERWORK *workP = MBPlayerWorkGet(playerNo);
    OMOBJ *obj = workP->posFixObj;
    POSFIXWORK *work = (POSFIXWORK *)&obj->work;
    HuVecF pos;
    Mtx mtx;
    Mtx inv;

    MBPlayerPosGet(playerNo, &pos);
    PlayerVecCopy(&pos, &workP->posFixOfs);
    if (work->snapF) {
        work->killF = FALSE;
        work->mode = 0;
        work->resetF = FALSE;
        work->dstMasuId = masuId;
        work->flag08 = FALSE;
        workP->cornerNo = corner;
        MBMasuMtxGet(work->dstMasuId, mtx);
        PSMTXInverse(mtx, inv);
        PSMTXMultVec(inv, &pos, &workP->posFixLocal);
        PSMTXMultVec(inv, &pos, &playerWork[playerNo].posFixObj->trans);
        MBPlayerRotYSet(playerNo, 0.0f);
        work->rotY = 0.0f;
        GwPlayer[playerNo].moveF = FALSE;
    }
}

void MBPlayerPosFixResetAll(int playerNo, int masuId, int corner, HuVecF *dstPos, BOOL walkF)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];
    OMOBJ *obj = MBPlayerWorkGet(playerNo)->posFixObj;
    POSFIXWORK *work = (POSFIXWORK *)&obj->work;
    HuVecF pos;
    HuVecF diff;
    Mtx mtx;
    Mtx inv;
    float angle;

    PlayerVecCopy(dstPos, &workP->posFixOfs);
    if (work->snapF) {
        work->killF = FALSE;
        work->mode = 1;
        work->resetF = FALSE;
        work->dstMasuId = masuId;
        work->flag08 = FALSE;
        workP->cornerNo = corner;
        if (!walkF) {
            work->flag08 = TRUE;
        }
        MBMasuMtxGet(work->dstMasuId, mtx);
        PSMTXInverse(mtx, inv);
        MBPlayerPosGet(playerNo, &pos);
        PSMTXMultVec(inv, &pos, &playerWork[playerNo].posFixObj->trans);
        PSMTXMultVec(inv, dstPos, &playerWork[playerNo].posFixLocal);
        VECSubtract(&playerWork[playerNo].posFixLocal, &playerWork[playerNo].posFixObj->trans, &diff);
        if (VECMag(&diff) > 0.05) {
            GwPlayer[playerNo].moveF = TRUE;
            angle = 180.0 * (atan2(diff.x, diff.z) / M_PI);
            MBPlayerRotYSet(playerNo, angle);
            work->rotY = angle;
        } else if (walkF) {
            work->mode = 2;
            work->time = 0;
            work->maxTime = 8;
            work->rotY = MBPlayerRotYGet(playerNo);
        } else {
            work->mode = 0;
        }
    }
}

void MBPlayerPosFixOfsSet(int playerNo, int masuId, int corner, HuVecF *dstPos)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];
    Mtx mtx;
    Mtx inv;

    workP->cornerNo = corner;
    PlayerVecCopy(dstPos, &workP->posFixOfs);
    MBMasuMtxGet(masuId, mtx);
    PSMTXInverse(mtx, inv);
    PSMTXMultVec(inv, dstPos, &workP->posFixLocal);
}

BOOL MBPlayerPosFixCheck(void)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (((POSFIXWORK *)&playerWork[i].posFixObj->work)->mode != 0) {
            return FALSE;
        }
    }
    return TRUE;
}

static void PosFixWatchUpdate(OMOBJ *obj)
{
    s16 masuList[16];
    int num;
    int i;

    if (MBKillCheck()) {
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    num = 0;
    for (i = 0; i < MBPlayerNum; i++) {
        MBPLAYERWORK *workP = &playerWork[i];
        GWPLAYER *player = &GwPlayer[i];

        if (workP->masuId != player->masuIdNext) {
            BOOL newF;
            int j;
            int masuId;

            workP->masuId = player->masuIdNext;
            newF = FALSE;
            masuId = workP->masuId;
            if (masuId > 0 && masuId < MASU_MAX) {
                masuList[num] = masuId;
                for (j = 0; masuId != masuList[j]; j++) {
                }
                if (num <= j) {
                    num++;
                }
                newF = TRUE;
            }
            masuId = player->masuId;
            if (masuId > 0 && masuId < MASU_MAX) {
                if (newF) {
                    posFixFlag[masuId] = 8;
                } else {
                    masuList[num] = masuId;
                    for (j = 0; masuId != masuList[j]; j++) {
                    }
                    if (num <= j) {
                        num++;
                    }
                }
            }
        }
    }
    for (i = 0; i < num; i++) {
        if (!MBPlayerFlagGet(masuList[i])) {
            PlayerPosFixMain2(-2, masuList[i], FALSE, 0.0f, TRUE);
        }
    }
    for (i = 1; i < MBMasuNumGet(); i++) {
        if (!MBPlayerFlagGet(i)) {
            int cnt = posFixFlag[i];

            if (cnt != 0) {
                if (cnt - 1 == 0) {
                    PlayerPosFixMain2(-2, i, FALSE, 0.0f, TRUE);
                }
                posFixFlag[i] = cnt - 1;
            }
        } else {
            posFixFlag[i] = 0;
        }
    }
}

static void PosFixUpdate(OMOBJ *obj)
{
    MBPLAYERWORK *workP;
    POSFIXWORK *work = (POSFIXWORK *)&obj->work;
    int playerNo = work->playerNo;
    Mtx mtx;
    Mtx inv;
    HuVecF pos;
    HuVecF unused;
    float t;

    workP = MBPlayerWorkGet(playerNo);

    if (MBKillCheck()) {
        omDelObjEx(HuPrcCurrentGet(), obj);
        workP->posFixObj = NULL;
        return;
    }
    if (GwPlayer[playerNo].masuId == 0) {
        return;
    }
    if (!work->snapF || workP->moveObj || workP->unk24) {
        work->resetF = TRUE;
        work->mode = 0;
        return;
    }
    if (work->resetF) {
        work->resetF = FALSE;
        work->dstMasuId = GwPlayer[playerNo].masuId;
        workP->masuId = GwPlayer[playerNo].masuIdNext;
        MBMasuMtxGet(work->dstMasuId, mtx);
        PSMTXInverse(mtx, inv);
        MBPlayerPosGet(playerNo, &pos);
        PSMTXMultVec(inv, &pos, &workP->posFixLocal);
        PSMTXMultVec(inv, &pos, &obj->trans);
        obj->trans.y = 0.0f;
        workP->posFixLocal.y = 0.0f;
    }
    switch (work->mode) {
        case 0:
            obj->trans.x = workP->posFixLocal.x;
            obj->trans.y = workP->posFixLocal.y;
            obj->trans.z = workP->posFixLocal.z;
            if (workP->subF) {
                CharMotionUpdateSet(workP->charNo, CharMotNoTbl[3], TRUE);
                CharMotionUpdateSet(workP->charNo, CharMotNoTbl[2], TRUE);
                workP->subF = FALSE;
            }
            break;
        case 1:
            if (!work->killF) {
                if (MBPlayerNum > 4 && !workP->turnF && !workP->subF) {
                    CharMotionUpdateSet(workP->charNo, CharMotNoTbl[3], FALSE);
                    CharMotionUpdateSet(workP->charNo, CharMotNoTbl[2], FALSE);
                    workP->subF = TRUE;
                }
                MBPlayerMotionSet(playerNo, 3, 0x40000001);
                work->killF = TRUE;
                work->time = 0;
                work->maxTime = 12;
                obj->rot.x = obj->trans.x;
                obj->rot.y = obj->trans.y;
                obj->rot.z = obj->trans.z;
            }
            if (work->time > work->maxTime) {
                work->mode = 2;
                work->time = 0;
                work->maxTime = 8;
                obj->trans.x = workP->posFixLocal.x;
                obj->trans.y = workP->posFixLocal.y;
                obj->trans.z = workP->posFixLocal.z;
                if (MBPlayerNum > 4 && !workP->turnF) {
                    MBPlayerMotionSet(playerNo, 1, 0x40000001);
                } else {
                    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
                }
                if (work->flag08) {
                    work->flag08 = FALSE;
                    work->mode = 0;
                }
            } else {
                t = (float)work->time++ / (float)work->maxTime;
                VECSubtract(&workP->posFixLocal, &obj->rot, &unused);
                obj->trans.x = obj->rot.x + t * (workP->posFixLocal.x - obj->rot.x);
                obj->trans.y = obj->rot.y + t * (workP->posFixLocal.y - obj->rot.y);
                obj->trans.z = obj->rot.z + t * (workP->posFixLocal.z - obj->rot.z);
            }
            break;
        case 2:
            if (work->time > work->maxTime) {
                MBPlayerRotYSet(playerNo, 0.0f);
                GwPlayer[playerNo].moveF = FALSE;
                work->mode = 0;
            }
            t = (float)work->time++ / (float)work->maxTime;
            MBPlayerRotYSet(playerNo, MBAngleEaseOut(work->rotY, 0.0f, t));
            break;
    }
    MBMasuMtxGet(work->dstMasuId, mtx);
    PSMTXMultVec(mtx, &obj->trans, &pos);
    MBPlayerPosSetV(playerNo, &pos);
}

void MBPlayerPosFixSnapSetAll(BOOL snapF)
{
    int val = snapF ? 1 : 0;
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (playerWork[i].posFixObj) {
            ((POSFIXWORK *)&playerWork[i].posFixObj->work)->snapF = val;
        }
    }
}

void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF)
{
    int val = snapF ? 1 : 0;
    OMOBJ *obj = playerWork[playerNo].posFixObj;

    if (obj) {
        ((POSFIXWORK *)&obj->work)->snapF = val;
    }
}

BOOL MBPlayerPosFixSnapGet(int playerNo)
{
    return ((POSFIXWORK *)&playerWork[playerNo].posFixObj->work)->snapF;
}

void MBPlayerPosFixUnkFlagSet(int playerNo, BOOL flag)
{
    int val = flag ? 0 : 1;
    OMOBJ *obj = playerWork[playerNo].posFixObj;

    if (obj) {
        ((POSFIXWORK *)&obj->work)->flag10 = val;
    }
}

void MBPlayerNoWalkSet(int grp)
{
    PlayerNoWalk = grp;
}

int MBPlayerNoWalkGet(void)
{
    return PlayerNoWalk;
}

void MBPlayerFlagSet(int no)
{
    playerFlag[no >> 3] |= 0x80 >> (no & 7);
}

void MBPlayerFlagReset(int no)
{
    playerFlag[no >> 3] &= (0xFF7F >> (no & 7));
}

BOOL MBPlayerFlagGet(int no)
{
    return (playerFlag[no >> 3] & (0x80 >> (no & 7))) != 0;
}

void MBPlayerPosFixPosGet(int playerNo, int masuId, BOOL flag1, BOOL flag2, HuVecF *outPos)
{
    PLAYERPOSFIX tbl[8];
    int i;

    if (flag2) {
        PLAYERPOSFIX *p;

        for (i = 0; i < MBPlayerNum; i++) {
            PLAYERPOSFIX *e = &tbl[i];
            MBPLAYERWORK *workP = &playerWork[i];
            GWPLAYER *player = &GwPlayer[i];

            memset(e, 0, sizeof(PLAYERPOSFIX));
            e->hitF = FALSE;
            e->notWalkF = FALSE;
            e->snapF = ((*(u8 **)((u8 *)workP + 0x2C))[0x4C] >> 5) & 1;
            e->masuId = player->masuId;
            e->prevMasu = workP->masuId;
            e->posFixMasu = workP->unk0C;
            e->order = player->orderNo;
            e->corner = workP->corner;
            MBPlayerPosGet(i, &e->pos);
        }
        p = &tbl[playerNo];
        p->masuId = masuId;
        p->prevMasu = 0;
        PlayerPosFixMain(tbl, playerNo, masuId, FALSE, 0.0f, !flag1);
        PlayerVecCopy(&p->pos, outPos);
    } else {
        MBPLAYERWORK *workP;

        (workP = &playerWork[playerNo])->masuId = masuId;
        PlayerPosFixMain2(playerNo, masuId, FALSE, 0.0f, !flag1);
        PlayerVecCopy(&workP->posFixOfs, outPos);
    }
}

/* Buckets the player's largest mesh vertices into a 5x5x5 grid for the effect spawn points.
   info[0] receives the mesh object index and info[1] the number of used cells. */
static float EffectRadiusGet(OMOBJ *obj, int playerNo, int *info)
{
    HSF_OBJECT *objP;
    HuVecF *vertexP;
    HSF_DATA *hsf;
    int vtxNum;
    s16 *groupP;
    s16 *countP;
    s16 *vertexNoP;
    HuVecF size;
    HuVecF negMin;
    HuVecF pos;
    HuVecF max;
    HuVecF min;
    int meshNo = -1;
    int maxNum = 0;
    int vertexNum;
    int groupNo;
    int count;
    int randomNo;
    int i;
    int x;
    int y;
    int z;

    hsf = Hu3DData[MBPlayerModelIDGet(playerNo)].hsf;
    objP = hsf->object;
    for (i = 0; i < hsf->objectNum; i++, objP++) {
        if (objP->type == 2 && objP->mesh.vertex->count > 0) {
            vertexNum = objP->mesh.vertex->count;
            if (maxNum < vertexNum) {
                maxNum = vertexNum;
                meshNo = i;
            }
        }
    }
    info[0] = meshNo;
    obj->data = HuMemDirectMallocNum(HEAP_HEAP, (125 + 125 + 125 * 8) * sizeof(s16), 0x10000000);
    groupP = obj->data;
    countP = groupP + 125;
    vertexNoP = countP + 125;
    memset(countP, 0, 125 * sizeof(s16));
    // MATCH HACK
    // object field probably had another pointer type
    vtxNum = ((HSF_OBJECT *)hsf->object)[info[0]].mesh.vertex->count;
    vertexP = ((HSF_OBJECT *)hsf->object)[info[0]].mesh.vertex->data;
    MBModelObjBBoxGet(vertexP, &max, &min, vtxNum);
    PSVECScale(&min, &negMin, -1.0f);
    PSVECSubtract(&max, &min, &size);
    size.x += 1.0f;
    size.y += 1.0f;
    size.z += 1.0f;
    if (size.x > 0.0f) {
        size.x = 5.0f / size.x;
    }
    if (size.y > 0.0f) {
        size.y = 5.0f / size.y;
    }
    if (size.z > 0.0f) {
        size.z = 5.0f / size.z;
    }
    for (i = 0; i < vtxNum; i++, vertexP++) {
        PSVECAdd(vertexP, &negMin, &pos);
        EffectVecMul(&pos, &size, &pos);
        x = pos.x;
        if (x < 0) {
            x = 0;
        }
        if (x >= 5) {
            x = 4;
        }
        y = pos.y;
        if (y < 0) {
            y = 0;
        }
        if (y >= 5) {
            y = 4;
        }
        z = pos.z;
        if (z < 0) {
            z = 0;
        }
        if (z >= 5) {
            z = 4;
        }
        groupNo = x + 5 * y + 25 * z;
        count = countP[groupNo];
        if (count < 8) {
            vertexNoP[groupNo * 8 + count] = i;
        } else {
            randomNo = MBRandMod(count + 1);
            if (randomNo < 8) {
                vertexNoP[groupNo * 8 + randomNo] = i;
            }
        }
        countP[groupNo]++;
    }
    for (i = 0, count = 0; i < 125; i++) {
        if (countP[i] > 0) {
            groupP[count++] = i;
            if (countP[i] > 8) {
                countP[i] = 8;
            }
        }
    }
    info[1] = count;
    return max.y - min.y;
}

static void PlayerMetalObjUpdate(OMOBJ *obj)
{
    PLAYEREFFWORK *work = (PLAYEREFFWORK *)&obj->work;
    BOOL killedF = FALSE;
    float t;

    if (MBKillCheck() || work->killF) {
        if (work->killF) {
            killedF = TRUE;
        }
        work->killF = TRUE;
    }
    if (!work->killF) {
        if (!GwPlayer[work->playerNo].metalF && !work->fadeOutF) {
            work->fadeOutF = TRUE;
            work->time = 0;
            work->maxTime = 20;
        }
        if (work->fadeOutF) {
            work->time++;
            t = (float)work->time / (float)work->maxTime;
            if (t > 1.0f) {
                t = 1.0f;
            }
            MBModelMetalTPLvlSet(MBPlayerModelGet(work->playerNo), 1.0f - t);
            if (work->time >= work->maxTime) {
                work->killF = TRUE;
            }
        } else if (!work->doneF) {
            work->time++;
            t = (float)work->time / (float)work->maxTime;
            if (t > 1.0f) {
                t = 1.0f;
            }
            MBModelMetalTPLvlSet(MBPlayerModelGet(work->playerNo), t);
            if (work->time >= work->maxTime) {
                work->doneF = TRUE;
            }
        }
        if (obj->mdlId[0] >= 0) {
            if (!MBModelGet(MBPlayerModelGet(work->playerNo))->dispF || !work->effectF) {
                MBEffectDispSet2(obj->mdlId[0], FALSE);
            } else {
                MBEffectDispSet2(obj->mdlId[0], TRUE);
            }
        }
    }
    if (work->killF) {
        if (!killedF) {
            PlayerMetalKill(work->playerNo);
        }
        if (obj->data) {
            HuMemDirectFree(obj->data);
        }
        obj->data = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
    }
}

void MBPlayerMetalSet(int playerNo, BOOL metalF)
{
    static char lbl_80271FC0[40] = "------------already METAL!!----------";
    OMOBJ *obj;
    PLAYEREFFWORK *work;
    GXColor shadow;
    GXColor hilite;

    if (metalF) {
        if (playerWork[playerNo].metalObj) {
            OSReport(lbl_80271FC0);
        }
        GwPlayer[playerNo].metalF = TRUE;
        obj = playerWork[playerNo].metalObj;
        if (!obj) {
            obj = playerWork[playerNo].metalObj = omAddObjEx(MBObjMan, 256, 1, 0, -1, PlayerMetalObjUpdate);
            omSetStatBit(obj, 0x100);
            MBModelMetalCreate(MBPlayerModelGet(playerNo));
            MBModelMetalTPLvlSet(MBPlayerModelGet(playerNo), 0.0f);
            hilite = MetalHiliteColor;
            shadow = MetalShadowColor;
            MBModelMetalColorSet(MBPlayerModelGet(playerNo), &shadow, &hilite);
        }
        work = (PLAYEREFFWORK *)&obj->work;
        work->playerNo = playerNo;
        work->fadeOutF = FALSE;
        work->doneF = FALSE;
        work->effectF = TRUE;
        work->time = 0;
        work->maxTime = 20;
        if (obj->mdlId[0] <= 0) {
            PlayerMetalEffectCreate(obj);
        }
        CharModelStepSet(GwPlayer[playerNo].charNo, 6);
    } else {
        GwPlayer[playerNo].metalF = FALSE;
        CharModelStepSet(GwPlayer[playerNo].charNo, 0);
    }
}

static void PlayerMetalKill(int playerNo)
{
    OMOBJ *obj = playerWork[playerNo].metalObj;

    if (obj) {
        ((PLAYEREFFWORK *)&obj->work)->killF = TRUE;
        playerWork[playerNo].metalObj = NULL;
        MBModelMetalKill(MBPlayerModelGet(playerNo));
        MBEffectKill(obj->mdlId[0]);
        obj->mdlId[0] = -1;
    }
}

void MBPlayerEffectSet(int playerNo, BOOL effectF)
{
    OMOBJ *obj = playerWork[playerNo].metalObj;

    if (obj) {
        ((PLAYEREFFWORK *)&obj->work)->effectF = effectF;
    }
    PlayerBiriQEffectSet(playerNo, effectF);
}

void ResetPlayerMetalColor(void)
{
    MetalShadowColor = DefaultMetalColor[0];
    MetalHiliteColor = DefaultMetalColor[1];
}

void MBPlayerMetalColorSet(GXColor *shadow, GXColor *hilite)
{
    MetalShadowColor = *shadow;
    MetalHiliteColor = *hilite;
}

static void PlayerMetalEffectCreate(OMOBJ *obj)
{
    PLAYEREFFWORK *work = (PLAYEREFFWORK *)&obj->work;
    int info[2];

    obj->mdlId[0] = MBEffectColorCreate(HuSprAnimRead(HuDataReadNum(MBBoardDataNumGet(0x80081), 0x10000000)), 5,
        PlayerMetalEffectHook, 5, 0);
    EffectRadiusGet(obj, work->playerNo, info);
    work->meshNo = info[0];
    work->cellNum = info[1];
    ((MBEFFECT *)Hu3DData[obj->mdlId[0]].hookData)->hookData = obj;
}

static void PlayerMetalEffectHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    HSF_OBJECT *objP;
    OMOBJ *obj = effP->hookData;
    PLAYEREFFWORK *work = (PLAYEREFFWORK *)&obj->work;
    int i;
    MBEFFECTDATA *data;
    Mtx modelMtx;
    HuVecF dir;
    HuVecF pos;
    HuVecF cameraPos;
    s16 *groupP;
    s16 *countP;
    s16 *vertexNoP;
    int groupNo;
    BOOL posF;
    BOOL firstF = FALSE;
    float weight;
    int vertexIdx;

    if (effP->count == 0) {
        data = effP->data;
        for (i = 0; i < effP->num; i++, data++) {
            data->scale = 0.0f;
            data->color.a = 0;
            data->time = 0;
        }
        effP->count = 1;
        effP->colorIn[0] = GX_CC_RASC;
        effP->colorIn[1] = GX_CC_C0;
        effP->colorIn[2] = GX_CC_TEXC;
        effP->colorIn[3] = GX_CC_ZERO;
        effP->tevColor[0].r = effP->tevColor[0].g = effP->tevColor[0].b = effP->tevColor[0].a = 255;
        effP->blendMode = MB_EFFECT_BLEND_ADDCOL;
        firstF = TRUE;
    }
    PSMTXInverse(Hu3DCameraMtx, modelMtx);
    cameraPos.x = modelMtx[0][3];
    cameraPos.y = modelMtx[1][3];
    cameraPos.z = modelMtx[2][3];
    objP = &Hu3DData[MBPlayerModelIDGet(work->playerNo)].hsf->object[work->meshNo];
    Hu3DModelObjMtxGet(MBPlayerModelIDGet(work->playerNo), objP->name, modelMtx);
    data = effP->data;
    for (i = 0; i < effP->num; i++, data++) {
        if (data->time == 0) {
            if (work->fadeOutF) {
                continue;
            }
            data->time++;
            groupP = obj->data;
            countP = groupP + 125;
            vertexNoP = countP + 125;
            groupNo = groupP[MBRandMod(work->cellNum)];
            vertexIdx = MBRandMod(countP[groupNo]);
            data->vertexNo = vertexNoP[vertexIdx + groupNo * 8];
            data->color.r = MBRandMod(120) + 120;
            data->color.g = MBRandMod(120) + 120;
            data->color.b = MBRandMod(120) + 120;
            data->color.a = MBRandMod(48) + 100;
            data->vel.x = 30.0f + 60.0f * EFFECT_RANDF();
            data->scale = 0.0f;
            data->vel.y = 6.0f * EFFECT_RANDF() - 3.0f;
            data->rot.z = 360.0f * EFFECT_RANDF();
            data->activeF = MBRandMod(30) + 30;
            data->animBank = MBRandMod(2);
            data->dispF = TRUE;
            if (firstF) {
                data->vel.x = 60.0f + 80.0f * EFFECT_RANDF();
                data->activeF = MBRandMod(40) + 40;
            }
        }
        posF = TRUE;
        data->time++;
        weight = (float)data->time / (float)data->activeF;
        data->scale = data->vel.x * MBSinDeg(180.0f * weight);
        data->rot.z += data->vel.y;
        if (weight > 0.8f) {
            data->color.a *= 0.9f;
        }
        if (weight > 0.6f) {
            posF = FALSE;
        }
        if (data->time >= data->activeF) {
            data->time = 0;
            data->color.a = 0;
            data->scale = 0.0f;
            data->dispF = FALSE;
        }
        if (posF) {
            PSMTXMultVec(modelMtx, &objP->mesh.vertex->positions[data->vertexNo], &pos);
            PSVECSubtract(&cameraPos, &pos, &dir);
            weight = PSVECMag(&dir);
            if (weight > 0.0f) {
                PSVECScale(&dir, &dir, 200.0f / weight);
            }
            PSVECAdd(&pos, &dir, &data->pos);
        }
    }
}

static void PlayerBiriQObjUpdate(OMOBJ *obj)
{
    PLAYERBIRIQWORK *work = (PLAYERBIRIQWORK *)&obj->work;
    BOOL killedF = FALSE;
    BOOL dispF = TRUE;

    if (MBKillCheck() || work->killF) {
        if (work->killF) {
            killedF = TRUE;
        }
        work->killF = TRUE;
    }
    if (!work->killF) {
        if (!GwPlayer[work->playerNo].biriQF && !work->endF) {
            work->endF = TRUE;
            work->time = 0;
            work->maxTime = 20;
        }
        if (work->endF) {
            work->killF = TRUE;
        } else if (work->flashF) {
            work->time = 0;
            work->maxTime = 24;
            work->flashF = FALSE;
            work->flashDoneF = FALSE;
        } else if (!work->flashDoneF) {
            GXColor color = { 255, 255, 255, 255 };
            int colorNoTbl[4] = { 1, 3, 2, 3 };
            float level = 1.0f;
            int colorNo = colorNoTbl[(work->time >> 1) & 3];

            if (colorNo == 0) {
                level = 0.0f;
            }
            MBModelBiriQColorSet(MBPlayerModelGet(work->playerNo), colorNo, level, color);
            if (work->time >= work->maxTime) {
                work->flashDoneF = TRUE;
                MBModelBiriQColorSet(MBPlayerModelGet(work->playerNo), 0, 0.0f, color);
                if (obj->mdlId[0] < 0) {
                    PlayerBiriQEffectCreate(obj);
                }
            }
            work->time++;
            dispF = FALSE;
        } else {
            GXColor color = { 255, 255, 255, 255 };
            int colorNoTbl[4] = { 1, 3, 2, 3 };
            float level = 0.1f;
            int colorNo = colorNoTbl[(work->time >> 1) & 3];

            if (colorNo == 0) {
                level = 0.0f;
            }
            MBModelBiriQColorSet(MBPlayerModelGet(work->playerNo), colorNo, level, color);
            work->time++;
        }
        if (obj->mdlId[0] >= 0) {
            if (!MBModelGet(MBPlayerModelGet(work->playerNo))->dispF || !work->dispF || !dispF) {
                MBEffectDispSet2(obj->mdlId[0], FALSE);
            } else {
                MBEffectDispSet2(obj->mdlId[0], TRUE);
            }
        }
    }
    if (work->killF) {
        if (!killedF) {
            PlayerBiriQKill(work->playerNo);
        }
        if (obj->data) {
            HuMemDirectFree(obj->data);
        }
        obj->data = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
    }
}

void MBPlayerBiriQSet(int playerNo, BOOL biriQF)
{
    static char lbl_80271FE8[40] = "------------already BiriQ!!----------";
    OMOBJ *obj;
    PLAYERBIRIQWORK *work;

    if (biriQF) {
        if (playerWork[playerNo].biriQObj) {
            OSReport(lbl_80271FE8);
        }
        GwPlayer[playerNo].biriQF = TRUE;
        obj = playerWork[playerNo].biriQObj;
        if (!obj) {
            GXColor color = { 255, 255, 255, 255 };

            obj = playerWork[playerNo].biriQObj = omAddObjEx(MBObjMan, 256, 2, 0, -1, PlayerBiriQObjUpdate);
            omSetStatBit(obj, 0x100);
            obj->mdlId[1] = -1;
            obj->mdlId[0] = -1;
            MBModelBiriQCreate(MBPlayerModelGet(playerNo));
            MBModelBiriQColorSet(MBPlayerModelGet(playerNo), 1, 0.0f, color);
        }
        work = (PLAYERBIRIQWORK *)&obj->work;
        work->playerNo = playerNo;
        work->endF = FALSE;
        work->flashDoneF = FALSE;
        work->time = 0;
        work->maxTime = 20;
        work->dispF = TRUE;
        PlayerBiriQFlashSet(playerNo);
    } else {
        GwPlayer[playerNo].biriQF = FALSE;
    }
}

static void PlayerBiriQFlashSet(int playerNo)
{
    OMOBJ *obj = playerWork[playerNo].biriQObj;

    if (obj) {
        ((PLAYERBIRIQWORK *)&obj->work)->flashF = TRUE;
    }
}

static void PlayerBiriQKill(int playerNo)
{
    OMOBJ *obj = playerWork[playerNo].biriQObj;

    if (obj) {
        ((PLAYERBIRIQWORK *)&obj->work)->killF = TRUE;
        playerWork[playerNo].biriQObj = NULL;
        MBModelBiriQKill(MBPlayerModelGet(playerNo));
        if (obj->mdlId[0] >= 0) {
            MBEffectKill(obj->mdlId[0]);
            obj->mdlId[0] = -1;
        }
    }
}

static void PlayerBiriQEffectSet(int playerNo, BOOL effectF)
{
    OMOBJ *obj = playerWork[playerNo].biriQObj;

    if (obj) {
        ((PLAYERBIRIQWORK *)&obj->work)->dispF = effectF;
    }
}

static void PlayerBiriQEffectCreate(OMOBJ *obj)
{
    PLAYERBIRIQWORK *work = (PLAYERBIRIQWORK *)&obj->work;
    MBEFFECT *effP;
    int info[2];

    EffectRadiusGet(obj, work->playerNo, info);
    work->meshNo = info[0];
    work->cellNum = info[1];
    obj->mdlId[0] = MBEffectColorCreate(HuSprAnimRead(HuDataReadNum(MBBoardDataNumGet(0x80082), 0x10000000)), 20,
        PlayerBiriQEffect1Hook, 4, 0);
    MBEffectLink(obj->mdlId[0], HuSprAnimRead(HuDataReadNum(MBBoardDataNumGet(0x80083), 0x10000000)), 0);
    effP = Hu3DData[obj->mdlId[0]].hookData;
    effP->hookData = obj;
    effP->mode = 0;
}

static inline int EffectAlphaClamp(int v, int max)
{
    if (v > max) {
        v = max;
    }
    return v;
}

static void PlayerBiriQEffect1Hook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    HSF_OBJECT *objP;
    OMOBJ *obj = effP->hookData;
    PLAYERBIRIQWORK *work = (PLAYERBIRIQWORK *)&obj->work;
    int i;
    MBEFFECTDATA *data;
    Mtx modelMtx;
    HuVecF dir;
    HuVecF pos;
    HuVecF cameraPos;
    s16 *groupP;
    s16 *countP;
    s16 *vertexNoP;
    int groupNo;
    int alpha;
    BOOL posF;
    float weight;
    int vertexIdx;

    if (effP->mode == 0) {
        data = effP->data;
        for (i = 0; i < effP->num; i++, data++) {
            data->scale = 0.0f;
            data->color.a = 0;
            data->time = 0;
        }
        effP->mode = 1;
    }
    PSMTXInverse(Hu3DCameraMtx, modelMtx);
    cameraPos.x = modelMtx[0][3];
    cameraPos.y = modelMtx[1][3];
    cameraPos.z = modelMtx[2][3];
    objP = &Hu3DData[MBPlayerModelIDGet(work->playerNo)].hsf->object[work->meshNo];
    Hu3DModelObjMtxGet(MBPlayerModelIDGet(work->playerNo), objP->name, modelMtx);
    data = effP->data;
    for (i = 0; i < effP->num; i++, data++) {
        if (data->time == 0) {
            if (work->endF) {
                continue;
            }
            data->time++;
            groupP = obj->data;
            countP = groupP + 125;
            vertexNoP = countP + 125;
            groupNo = groupP[MBRandMod(work->cellNum)];
            vertexIdx = MBRandMod(countP[groupNo]);
            data->vertexNo = vertexNoP[vertexIdx + groupNo * 8];
            data->color.r = MBRandMod(40) + 30;
            data->color.g = MBRandMod(40) + 90;
            data->color.b = MBRandMod(40) + 180;
            data->color.a = MBRandMod(58) + 130;
            data->linkColor.r = data->linkColor.g = data->linkColor.b = 255;
            alpha = 1.2f * data->color.a;
            data->linkColor.a = EffectAlphaClamp(alpha, 255);
            data->vel.x = 30.0f + 60.0f * EFFECT_RANDF();
            data->scale = 0.0f;
            data->rot.z = 360.0f * EFFECT_RANDF();
            data->activeF = MBRandMod(12) + 12;
            data->animBank = MBRandMod(4);
            data->dispF = TRUE;
        }
        posF = TRUE;
        data->time++;
        weight = (float)data->time / (float)data->activeF;
        data->scale = data->vel.x * (0.1f + 0.9f * MBSinDeg(180.0f * weight));
        if (data->time & 1) {
            data->animBank = MBRandMod(4);
            if (MBRandMod(100) < 25) {
                data->rot.z += 180.0f;
            }
        }
        if (weight > 0.8f) {
            data->color.a *= 0.9f;
        }
        if (weight > 0.6f) {
            posF = FALSE;
        }
        if (data->time >= data->activeF) {
            data->time = 0;
            data->linkColor.a = 0;
            data->color.a = 0;
            data->scale = 0.0f;
            data->dispF = FALSE;
        }
        if (posF) {
            PSMTXMultVec(modelMtx, &objP->mesh.vertex->positions[data->vertexNo], &pos);
            PSVECSubtract(&cameraPos, &pos, &dir);
            weight = PSVECMag(&dir);
            if (weight > 0.0f) {
                PSVECScale(&dir, &dir, 18.0f / weight);
            }
            PSVECAdd(&pos, &dir, &data->pos);
        }
    }
}

static void PlayerGhostObjUpdate(OMOBJ *obj)
{
    PLAYEREFFWORK *work = (PLAYEREFFWORK *)&obj->work;
    BOOL killedF = FALSE;
    float t;

    if (MBKillCheck() || work->killF) {
        if (work->killF) {
            killedF = TRUE;
        }
        work->killF = TRUE;
    }
    if (!work->killF) {
        if (!GwPlayer[work->playerNo].ghostF && !work->fadeOutF) {
            work->fadeOutF = TRUE;
            work->time = 0;
            work->maxTime = 20;
        }
        if (work->fadeOutF) {
            work->time++;
            t = (float)work->time / (float)work->maxTime;
            if (t > 1.0f) {
                t = 1.0f;
            }
            MBModelGhostTPLvlSet(MBPlayerModelGet(work->playerNo), 1.0f - t);
            if (work->time >= work->maxTime) {
                work->killF = TRUE;
            }
        } else if (!work->doneF) {
            work->time++;
            t = (float)work->time / (float)work->maxTime;
            if (t > 1.0f) {
                t = 1.0f;
            }
            MBModelGhostTPLvlSet(MBPlayerModelGet(work->playerNo), t);
            if (work->time >= work->maxTime) {
                work->doneF = TRUE;
            }
        }
    }
    if (work->killF) {
        if (!killedF) {
            PlayerGhostKill(work->playerNo);
        }
        if (obj->data) {
            HuMemDirectFree(obj->data);
        }
        obj->data = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
    }
}

void MBPlayerGhostSet(int playerNo, BOOL ghostF)
{
    static char lbl_80272010[40] = "------------already GHOST!!----------";
    PLAYEREFFWORK *work;
    OMOBJ *obj;

    if (ghostF) {
        if (playerWork[playerNo].ghostObj) {
            OSReport(lbl_80272010);
        }
        GwPlayer[playerNo].ghostF = TRUE;
        obj = playerWork[playerNo].ghostObj;
        if (!obj) {
            obj = playerWork[playerNo].ghostObj = omAddObjEx(MBObjMan, 256, 1, 0, -1, PlayerGhostObjUpdate);
            omSetStatBit(obj, 0x100);
            if (GhostNum == 0) {
                GhostFbCopy = MBMallocFlush(MBModelGhostFbCopySizeGet());
            }
            GhostNum++;
            MBModelGhostCreate(MBPlayerModelGet(playerNo), GhostFbCopy);
            MBModelGhostTPLvlSet(MBPlayerModelGet(playerNo), 0.0f);
            MBPlayerLayerSet(playerNo, 4);
        }
        work = (PLAYEREFFWORK *)&obj->work;
        work->playerNo = playerNo;
        work->fadeOutF = FALSE;
        work->doneF = FALSE;
        work->effectF = TRUE;
        work->time = 0;
        work->maxTime = 20;
    } else {
        GwPlayer[playerNo].ghostF = FALSE;
    }
}

static void PlayerGhostKill(int playerNo)
{
    OMOBJ *obj = playerWork[playerNo].ghostObj;

    if (obj) {
        ((PLAYEREFFWORK *)&obj->work)->killF = TRUE;
        playerWork[playerNo].ghostObj = NULL;
        MBModelGhostKill(MBPlayerModelGet(playerNo));
        GhostNum--;
        if (GhostNum <= 0) {
            HuMemDirectFree(GhostFbCopy);
            GhostFbCopy = NULL;
        }
        MBPlayerLayerSet(playerNo, 3);
    }
}

void MBPlayerSwap(int playerNo1, int playerNo2)
{
    GWPLAYERCONF conf;
    GWPLAYER tmpPlayer;
    MBPLAYERWORK tmpWork;
    MBPLAYERWORK *work1;
    MBPLAYERWORK *work2;
    GWPLAYER *player1;
    GWPLAYER *player2;
    int grp1;
    int grp2;

    conf = GwPlayerConf[playerNo1];
    GwPlayerConf[playerNo1] = GwPlayerConf[playerNo2];
    GwPlayerConf[playerNo2] = conf;
    memcpy(&tmpPlayer, &GwPlayer[playerNo1], sizeof(GWPLAYER));
    memcpy(&GwPlayer[playerNo1], &GwPlayer[playerNo2], sizeof(GWPLAYER));
    memcpy(&GwPlayer[playerNo2], &tmpPlayer, sizeof(GWPLAYER));
    memcpy(&tmpWork, &playerWork[playerNo1], sizeof(MBPLAYERWORK));
    memcpy(&playerWork[playerNo1], &playerWork[playerNo2], sizeof(MBPLAYERWORK));
    memcpy(&playerWork[playerNo2], &tmpWork, sizeof(MBPLAYERWORK));
    work1 = &playerWork[playerNo1];
    work2 = &playerWork[playerNo2];
    player1 = &GwPlayer[playerNo1];
    player2 = &GwPlayer[playerNo2];
    work1->playerNo = playerNo1;
    work2->playerNo = playerNo2;
    ((POSFIXWORK *)&work1->posFixObj->work)->playerNo = playerNo1;
    ((POSFIXWORK *)&work2->posFixObj->work)->playerNo = playerNo2;
    if (work1->rotateObj) {
        ((PLAYERROTWORK *)&work1->rotateObj->work)->playerNo = playerNo1;
    }
    if (work2->rotateObj) {
        ((PLAYERROTWORK *)&work2->rotateObj->work)->playerNo = playerNo2;
    }
    if (work1->otherP) {
        work1->otherP->otherP = work1;
    }
    if (work2->otherP) {
        work2->otherP->otherP = work2;
    }
    GwPlayer[playerNo1].padNo = GwPlayerConf[playerNo1].padNo;
    GwPlayer[playerNo2].padNo = GwPlayerConf[playerNo2].padNo;
    grp1 = MBPlayerGrpGet(playerNo1);
    grp2 = MBPlayerGrpGet(playerNo2);
    GwPlayer[playerNo1].grp = grp2;
    player1->team = grp2;
    GwPlayerConf[playerNo1].grp = grp2;
    GwPlayer[playerNo2].grp = grp1;
    player2->team = grp1;
    GwPlayerConf[playerNo2].grp = grp1;
    GwPlayerConf[playerNo1].grp = grp2;
    GwPlayerConf[playerNo2].grp = grp1;
}

void MBTeamSwap(int grpNo1, int grpNo2)
{
    int a0;
    int a1;
    int b0;
    int b1;

    a0 = MBPlayerGrpFindPlayer(grpNo1, 0);
    b0 = MBPlayerGrpFindPlayer(grpNo2, 0);
    a1 = MBPlayerGrpFindPlayer(grpNo1, 1);
    b1 = MBPlayerGrpFindPlayer(grpNo2, 1);

    MBPlayerSwap(a0, b0);
    if (GWTeamFGet()) {
        MBPlayerSwap(a1, b1);
    }
    MBStatusCharSwap(grpNo1, grpNo2);
}

u32 MBPlayerNameMesGet(int playerNo)
{
    u32 CharNameMesTbl[15] = { 0x10000, 0x10001, 0x10002, 0x10003, 0x10004, 0x10005, 0x10006, 0x10007,
        0x10008, 0x10009, 0x1000A, 0x1000B, 0x1000B, 0x1000B, 0x1000B };

    return CharNameMesTbl[GwPlayer[playerNo].charNo];
}

char *MBPlayerNameGet(int playerNo)
{
    static char lbl_802F2880[8] = "Mario";
    static char lbl_802F2888[8] = "Luigi";
    static char lbl_802F2890[8] = "Peach";
    static char lbl_802F2898[8] = "Yoshi";
    static char lbl_802F28A0[8] = "Wario";
    static char lbl_802F28A8[8] = "Daisy";
    static char lbl_802F28B0[8] = "Waluigi";
    static char lbl_802F28B8[8] = "Kinopio";
    static char lbl_802F28C0[8] = "Teresa";
    static char lbl_80272038[12] = "Kinopiko";
    static char lbl_80272044[12] = "Catherrine";
    static char lbl_802F28C8[8] = "Karon";
    static char lbl_80272050[16] = "Mini Koopa R";
    static char lbl_80272060[16] = "Mini Koopa G";
    static char lbl_80272070[16] = "Mini Koopa B";
    char *CharNameTbl[15] = { lbl_802F2880, lbl_802F2888, lbl_802F2890, lbl_802F2898, lbl_802F28A0, lbl_802F28A8,
        lbl_802F28B0, lbl_802F28B8, lbl_802F28C0, lbl_80272038, lbl_80272044, lbl_802F28C8, lbl_80272050,
        lbl_80272060, lbl_80272070 };

    return CharNameTbl[GwPlayer[playerNo].charNo];
}

u32 MBPlayerTagNameMesGet(int tagNo)
{
    return 0x40000 + GwPlayer[MBPlayerGrpFindPlayer(tagNo, 0)].ownerNo;
}

void MBPlayerAmbSet(int playerNo, float r, float g, float b)
{
    MBModelAmbSet(MBPlayerModelGet(playerNo), r, g, b);
}

MBMODELID MBPlayerModelGet(int playerNo)
{
    return playerWork[playerNo].modelId;
}

HU3D_MODELID MBPlayerModelIDGet(int playerNo)
{
    return MBModelIDGet(playerWork[playerNo].modelId);
}

BOOL MBPlayerAllComCheck(void)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (!GwPlayer[i].comF) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL MBPlayerPlayerCheck(int playerNo)
{
    BOOL result = FALSE;

    if (GwPlayer[playerNo].comF) {
        if (GWTeamFGet()) {
            if (GwPlayer[MBPlayerGrpFind(playerNo)].comF) {
                result = TRUE;
            }
        } else {
            result = TRUE;
        }
    }
    return result;
}

int MBPlayerGrpFind(int playerNo)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (i != playerNo && (int)GwPlayer[playerNo].grp == GwPlayer[i].grp) {
            break;
        }
    }
    return i;
}

int MBPlayerGrpFindOther(int playerNo)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (i != playerNo && (int)GwPlayer[playerNo].grp != GwPlayer[i].grp) {
            break;
        }
    }
    return i;
}

int MBPlayerGrpFindPlayer(int grp, int index)
{
    int i;
    int count = 0;

    for (i = 0; i < MBPlayerNum; i++) {
        if (grp == GwPlayer[i].grp) {
            if (count == index) {
                return i;
            }
            count++;
        }
    }
    return -1;
}

int MBPlayerGrpFindOpp(int playerNo)
{
    if (!GWTeamFGet()) {
        return playerNo;
    }
    return MBPlayerGrpFind(playerNo);
}

/* Despite the name, returns TRUE when the two players are NOT on the same side (the original
   negates the result at the end). */
BOOL MBPlayerGrpCheckSame(int playerNo1, int playerNo2)
{
    BOOL result = FALSE;

    if (GWTeamFGet()) {
        int grp1 = GwPlayer[playerNo1].grp;
        int grp2 = GwPlayer[playerNo2].grp;

        if (grp1 == grp2) {
            result = TRUE;
        }
    } else if (playerNo1 == playerNo2) {
        result = TRUE;
    }
    return !result;
}

int MBPlayerGrpGetSafe(int playerNo)
{
    if (!GWTeamFGet()) {
        return playerNo;
    }
    return GwPlayer[playerNo].grp;
}

float MBPlayerWalkSpeedGet(void)
{
    return 20.0f;
}

void MBPlayerLayerSet(int playerNo, int layer)
{
    MBModelLayerSet(playerWork[playerNo].modelId, layer);
}

void MBPlayerCameraSet(int playerNo, u16 cameraBit)
{
    MBModelCameraSet(playerWork[playerNo].modelId, cameraBit);
}

void MBPlayerCullRadiusSet(int playerNo, float radius)
{
    MBModelCullRadiusSet(playerWork[playerNo].modelId, radius);
}

void MBPlayerStubValSet(int playerNo, BOOL value)
{
}

void MBPlayerPosReset(int playerNo)
{
    MBPlayerPosFix(playerNo, GwPlayer[playerNo].masuId, TRUE);
}

void MBPlayerPosResetAll(void)
{
    MBPlayerPosFixAll(TRUE);
}

void MBPlayerMtxSet(int playerNo, Mtx matrix)
{
    MBModelMtxSet(playerWork[playerNo].modelId, matrix);
}

void MBPlayerMtxGet(int playerNo, Mtx matrix)
{
    MBModelMtxGet(playerWork[playerNo].modelId, matrix);
}

void MBPlayerPosSetV(int playerNo, HuVecF *pos)
{
    MBModelPosSetV(playerWork[playerNo].modelId, pos);
}

void MBPlayerPosSet(int playerNo, float x, float y, float z)
{
    MBModelPosSet(playerWork[playerNo].modelId, x, y, z);
}

void MBPlayerPosGet(int playerNo, HuVecF *pos)
{
    MBModelPosGet(playerWork[playerNo].modelId, pos);
}

void MBPlayerRotSetV(int playerNo, HuVecF *rot)
{
    MBModelRotSetV(playerWork[playerNo].modelId, rot);
}

void MBPlayerRotSet(int playerNo, float x, float y, float z)
{
    MBModelRotSet(playerWork[playerNo].modelId, x, y, z);
}

void MBPlayerRotGet(int playerNo, HuVecF *rot)
{
    MBModelRotGet(playerWork[playerNo].modelId, rot);
}

void MBPlayerRotYSet(int playerNo, float rotY)
{
    rotY = fmod(rotY, 360.0);
    if (rotY < 0.0f) {
        rotY += 360.0f;
    }
    MBModelRotYSet(playerWork[playerNo].modelId, rotY);
}

float MBPlayerRotYGet(int playerNo)
{
    return MBModelRotYGet(playerWork[playerNo].modelId);
}

void MBPlayerScaleSetV(int playerNo, HuVecF *scale)
{
    MBModelScaleSetV(playerWork[playerNo].modelId, scale);
}

void MBPlayerScaleSet(int playerNo, float x, float y, float z)
{
    MBModelScaleSet(playerWork[playerNo].modelId, x, y, z);
}

void MBPlayerScaleGet(int playerNo, HuVecF *scale)
{
    MBModelScaleGet(playerWork[playerNo].modelId, scale);
}

void MBPlayerMotionSet(int playerNo, int motNo, u32 attr)
{
    if (motNo != playerWork[playerNo].motNo) {
        MBMotionSet(playerWork[playerNo].modelId, motNo, attr);
        playerWork[playerNo].motNo = motNo;
        if (motNo == 14) {
            MBModelOffsetSet(playerWork[playerNo].modelId, 0.0f, 6.0f, 0.0f);
        } else {
            MBModelOffsetSet(playerWork[playerNo].modelId, 0.0f, 0.0f, 0.0f);
        }
    }
}

void MBPlayerMotionBackupSet(int playerNo, int motNo, u32 attr)
{
    MBMotionSet(playerWork[playerNo].modelId, motNo, attr);
    playerWork[playerNo].motNo = motNo;
    if (motNo == 14) {
        MBModelOffsetSet(playerWork[playerNo].modelId, 0.0f, 4.0f, 0.0f);
    } else {
        MBModelOffsetSet(playerWork[playerNo].modelId, 0.0f, 0.0f, 0.0f);
    }
}

int MBPlayerMotionBackupGet(int playerNo)
{
    return playerWork[playerNo].motNo;
}

void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr)
{
    if (motNo != playerWork[playerNo].motNo) {
        MBMotionShiftSet(playerWork[playerNo].modelId, motNo, start, end, attr);
        playerWork[playerNo].motNo = motNo;
        if (motNo == 14) {
            MBModelOffsetSet(playerWork[playerNo].modelId, 0.0f, 4.0f, 0.0f);
        } else {
            MBModelOffsetSet(playerWork[playerNo].modelId, 0.0f, 0.0f, 0.0f);
        }
    }
}

int MBPlayerMotionCreate(int playerNo, int dataNum)
{
    MBPLAYERWORK *workP = &playerWork[playerNo];
    MBMODEL *model = MBModelGet(workP->modelId);
    int motNo;

    for (motNo = 29; motNo < 37; motNo++) {
        if (model->motId[motNo] <= 0) {
            break;
        }
    }
    MBMotionNoCreate(workP->modelId, dataNum, motNo);
    return motNo;
}

int MBPlayerMotionKill(int playerNo, int motNo)
{
    MBMotionKill(playerWork[playerNo].modelId, motNo);
    return 1;
}

void MBPlayerMotionSpeedSet(int playerNo, float speed)
{
    MBMotionSpeedSet(playerWork[playerNo].modelId, speed);
}

void MBPlayerMotionTimeSet(int playerNo, float time)
{
    MBMotionTimeSet(playerWork[playerNo].modelId, time);
}

float MBPlayerMotionTimeGet(int playerNo)
{
    return MBMotionTimeGet(playerWork[playerNo].modelId);
}

float MBPlayerMotionMaxTimeGet(int playerNo)
{
    return MBMotionMaxTimeGet(playerWork[playerNo].modelId);
}

void MBPlayerMotionStartEndSet(int playerNo, float start, float end)
{
    MBMotionStartEndSet(playerWork[playerNo].modelId, (s16)start, (s16)end);
}

void MBPlayerModelAttrSet(int playerNo, u32 attr)
{
    MBModelAttrSet(playerWork[playerNo].modelId, attr);
}

void MBPlayerModelAttrReset(int playerNo, u32 attr)
{
    MBModelAttrReset(playerWork[playerNo].modelId, attr);
}

void MBPlayerMotionVoiceOnSet(int playerNo, int motNo, BOOL voiceOnF)
{
    MBMotionVoiceOnSet(playerWork[playerNo].modelId, motNo, voiceOnF);
}

BOOL MBPlayerMotionEndCheck(int playerNo)
{
    MBMODELID modelId = playerWork[playerNo].modelId;
    BOOL endF = FALSE;

    if (MBMotionShiftIDGet(modelId) < 0 && MBMotionEndCheck(modelId)) {
        endF = TRUE;
    }
    return endF;
}

BOOL MBPlayerMotionEndCheckAll(void)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (!MBPlayerMotionEndCheck(i)) {
            return FALSE;
        }
    }
    return TRUE;
}

void MBPlayerMotionEndWait(int playerNo)
{
    while (!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }
}

void MBPlayerMotIdleSet(int playerNo)
{
    if (playerWork[playerNo].motNo != 1) {
        MBMotionShiftSet(playerWork[playerNo].modelId, 1, 0.0f, 8.0f, 0x40000001);
        playerWork[playerNo].motNo = 1;
        MBModelOffsetSet(playerWork[playerNo].modelId, 0.0f, 0.0f, 0.0f);
    }
}

void MBPlayerCoinSet(int playerNo, int coin)
{
    GWPlayerCoinSet(MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0), coin);
}

int MBPlayerCoinGet(int playerNo)
{
    return GWPlayerCoinGet(MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0));
}

void MBPlayerCoinAdd(int playerNo, int coin)
{
    int no = MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0);
    GWPLAYER *player = &GwPlayer[no];

    if (coin > 0 && player->coinTotal < 999) {
        player->coinTotal += coin;
        if (player->coinTotal > 999) {
            player->coinTotal = 999;
        }
    }
    MBPlayerCoinSet(no, coin + MBPlayerCoinGet(no));
}

void MBPlayerGrpCoinSet(int grp, int coin)
{
    GWPlayerCoinSet(MBPlayerGrpFindPlayer(grp, 0), coin);
}

s16 MBPlayerGrpCoinGet(int grp)
{
    return GWPlayerCoinGet(MBPlayerGrpFindPlayer(grp, 0));
}

int MBPlayerMaxCoinGet(void)
{
    int max = 0;
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        if ((s16)GWPlayerCoinGet(MBPlayerGrpFindPlayer(MBPlayerGrpGet(i), 0)) >= max) {
            max = (s16)GWPlayerCoinGet(MBPlayerGrpFindPlayer(MBPlayerGrpGet(i), 0));
        }
    }
    return max;
}

void MBPlayerStarSet(int playerNo, int star)
{
    GWPlayerStarSet(MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0), star);
}

int MBPlayerStarGet(int playerNo)
{
    return GWPlayerStarGet(MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0));
}

void MBPlayerStarAdd(int playerNo, int star)
{
    GWPLAYER *player;
    int total;

    if (star >= 0) {
        MBAudFXPlay(9);
    } else {
        MBAudFXPlay(10);
    }
    total = star + GWPlayerStarGet(MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0));
    if (total < 0) {
        total = 0;
    }
    GWPlayerStarSet(MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0), total);
}

void MBPlayerGrpStarSet(int grp, int star)
{
    GWPlayerStarSet(MBPlayerGrpFindPlayer(grp, 0), star);
}

s16 MBPlayerGrpStarGet(int grp)
{
    return GWPlayerStarGet(MBPlayerGrpFindPlayer(grp, 0));
}

int MBPlayerBestPathGet(void)
{
    int i;
    int bestNo;
    int best;

    best = 9999;
    bestNo = -1;
    for (i = 0; i < MBPlayerNum; i++) {
        int dist = MBMasuTypeSearchEnd(GwPlayer[i].masuId, 7, 1, 1);

        if (dist < best) {
            best = dist;
            bestNo = i;
        }
    }
    if (bestNo < 0) {
        return MBRandMod(MBPlayerNum);
    }
    return bestNo;
}

int MBPlayerRankGet(int playerNo)
{
    return MBPlayerGrpRankGet(GwPlayer[playerNo].grp);
}

s16 MBPlayerGrpRankGet(int grp)
{
    s32 score[4];
    int rank;
    int i;

    for (i = 0; i < MBPlayerTurnNum; i++) {
        s16 coin = GWPlayerCoinGet(MBPlayerGrpFindPlayer(i, 0));
        s16 star = GWPlayerStarGet(MBPlayerGrpFindPlayer(i, 0));

        score[i] = coin | (star << 11);
    }
    rank = 0;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (i != grp && score[grp] < score[i]) {
            rank++;
        }
    }
    return rank;
}

void MBPlayerCapsuleUseSet(int capsuleNo)
{
    GwPlayer[GwSystem.turnPlayerNo].capsuleNo = capsuleNo;
}

int MBPlayerCapsuleUseGet(void)
{
    return GwPlayer[GwSystem.turnPlayerNo].capsuleNo;
}

int MBPlayerCapsuleMaxGet(void)
{
    return (GWTeamFGet() == FALSE) ? 3 : 5;
}

int MBPlayerCapsuleAdd(int playerNo, int capsuleNo)
{
    int max = MBPlayerCapsuleMaxGet();
    int i;

    for (i = 0; i < max; i++) {
        if (MBPlayerCapsuleGet(playerNo, i) == -1) {
            GWPLAYER *player = &GwPlayer[MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0)];

            player->capsule[i] = capsuleNo;
            return i;
        }
    }
    return -1;
}

static inline s8 *PlayerCapsulePtrGet(int playerNo, int index)
{
    return &GwPlayer[MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0)].capsule[index];
}

int MBPlayerCapsuleRemove(int playerNo, int index)
{
    int max;
    int i;
    int capsule = MBPlayerCapsuleGet(playerNo, index);

    if (capsule == -1) {
        return capsule;
    }
    max = MBPlayerCapsuleMaxGet();
    for (i = index; i < max - 1; i++) {
        *PlayerCapsulePtrGet(playerNo, i) = *PlayerCapsulePtrGet(playerNo, i + 1);
    }
    for (; i < max; i++) {
        GwPlayer[MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0)].capsule[i] = -1;
    }
    return capsule;
}

void MBPlayerCapsuleRemoveAll(int playerNo)
{
    int max = MBPlayerCapsuleMaxGet();
    int i;

    for (i = 0; i < max; i++) {
        GwPlayer[MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0)].capsule[i] = -1;
    }
}

int MBPlayerCapsuleFind(int playerNo, int capsuleNo)
{
    int max = MBPlayerCapsuleMaxGet();
    int i;

    for (i = 0; i < max; i++) {
        if (capsuleNo == MBPlayerCapsuleGet(playerNo, i)) {
            return i;
        }
    }
    return -1;
}

s8 MBPlayerCapsuleGet(int playerNo, int index)
{
    GWPLAYER *player = &GwPlayer[MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0)];

    return player->capsule[index];
}

s8 MBPlayerGrpCapsuleGet(int grp, int index)
{
    return MBPlayerCapsuleGet(MBPlayerGrpFindPlayer(grp, 0), index);
}

int MBPlayerCapsuleNumGet(int playerNo)
{
    int max = MBPlayerCapsuleMaxGet();
    int i;
    int num;

    for (i = 0, num = 0; i < max; i++) {
        if (GwPlayer[MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0)].capsule[i] != -1) {
            num++;
        }
    }
    return num;
}

int MBPlayerGrpCapsuleNumGet(int grp)
{
    return MBPlayerCapsuleNumGet(MBPlayerGrpFindPlayer(grp, 0));
}

BOOL MBPlayerKettouCheck(int playerNo, s16 masuId)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (playerNo != i && masuId == GwPlayer[i].masuId) {
            return TRUE;
        }
    }
    return FALSE;
}

void MBPlayerWinLoseVoicePlay(int playerNo, int motNo, int seId)
{
    MBMODEL *model = MBModelGet(playerWork[playerNo].modelId);

    CharWinLoseVoicePlay(GwPlayer[playerNo].charNo, model->motId[motNo], seId);
}

int MBPlayerSePlay(int playerNo, s16 seId)
{
    return MBModelSePlay(playerWork[playerNo].modelId, seId);
}

int MBPlayerVoicePanPlay(int playerNo, s16 seId)
{
    HuVecF pos;
    u8 pan;

    MBModelPosGet(playerWork[playerNo].modelId, &pos);
    pan = MBAudFXPosPanGet(&pos);
    return CharFXPlayVolPan(GwPlayer[playerNo].charNo, seId, 127, pan);
}

void MBPlayerDispSet(int playerNo, BOOL dispF)
{
    if (GwPlayer[playerNo].masuId == 0) {
        dispF = FALSE;
    }
    MBModelDispSet(playerWork[playerNo].modelId, dispF);
}

BOOL MBPlayerDispGet(int playerNo)
{
    return MBModelDispGet(playerWork[playerNo].modelId);
}

GXColor MBPlayerColorGet(int playerNo)
{
    GXColor PlayerColorTbl[13] = {
        { 0xE3, 0x43, 0x43, 0xFF }, { 0x44, 0x43, 0xE3, 0xFF }, { 0xF1, 0x9E, 0xDC, 0xFF },
        { 0x43, 0xE4, 0x44, 0xFF }, { 0x8A, 0x3C, 0xB4, 0xFF }, { 0xE3, 0xE4, 0x44, 0xFF },
        { 0xC0, 0xC0, 0xC0, 0xFF }, { 0xE3, 0xE3, 0xE3, 0xFF }, { 0x28, 0xE3, 0xE3, 0xFF },
        { 0xE3, 0x8B, 0x28, 0xFF }, { 0xB4, 0x28, 0x28, 0xFF }, { 0x28, 0xB4, 0x28, 0xFF },
        { 0x28, 0x28, 0xB4, 0xFF }
    };

    return PlayerColorTbl[GwPlayer[playerNo].charNo];
}

void MBPlayerBlackoutSet(BOOL value)
{
    BlackoutF = value;
}

BOOL MBPlayerBlackoutGet(void)
{
    return BlackoutF;
}

void MBPlayerMasuCornerSet(int playerNo, s8 cornerNo)
{
    playerWork[playerNo].cornerNo = cornerNo;
}

s8 MBPlayerMasuCornerGet(int playerNo)
{
    return playerWork[playerNo].cornerNo;
}

static void MasuCoinEvent(int playerNo, int coin)
{
    s16 coinId;
    int otherNo;
    int i;
    int sleepF;
    int grp;
    MBPLAYERWORK *workP;

    MBCameraSkipSet(1);
    MBCameraPlayerViewNextSet(playerNo, 0);
    otherNo = MBPlayerOtherGet(playerNo);
    if (coin < 0) {
        omVibrate(playerNo, 20, 4, 4);
        if (otherNo >= 0) {
            omVibrate(otherNo, 20, 4, 4);
        }
    }
    MBPlayerRotateStart(playerNo, 0, 15);
    if (otherNo >= 0) {
        MBPlayerRotateStart(otherNo, 0, 15);
    }
    if (GwSystem.last5Effect == 1) {
        coin *= 3;
    }
    grp = MBPlayerGrpGet(playerNo);
    coinId = MBCoinAddExec(0, grp, coin, coin, TRUE, FALSE, TRUE, FALSE, 0, TRUE);
    workP = &playerWork[playerNo];
    while (playerWork[playerNo].rotateObj) {
        HuPrcVSleep();
    }
    if (coin >= 0) {
        MBPlayerWinLoseVoicePlay(playerNo, 9, 0x201);
        MBPlayerMotionShiftSet(playerNo, 9, 0.0f, 4.0f, 0);
        if (otherNo >= 0) {
            MBPlayerWinLoseVoicePlay(otherNo, 9, 0x201);
            MBPlayerMotionShiftSet(otherNo, 9, 0.0f, 4.0f, 0);
        }
    } else {
        MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
        MBPlayerMotionShiftSet(playerNo, 10, 0.0f, 4.0f, 0);
        if (otherNo >= 0) {
            MBPlayerWinLoseVoicePlay(otherNo, 10, 0x207);
            MBPlayerMotionShiftSet(otherNo, 10, 0.0f, 4.0f, 0);
        }
    }
    MBCameraMotionWait();
    sleepF = FALSE;
    while (!MBCoinDispKillCheck(coinId) || !sleepF) {
        if (MBPlayerMotionEndCheck(playerNo) && !sleepF) {
            MBPlayerMotIdleSet(playerNo);
            sleepF = TRUE;
        }
        HuPrcVSleep();
    }
    if (otherNo >= 0) {
        while (!MBPlayerMotionEndCheck(otherNo)) {
            HuPrcVSleep();
        }
        MBPlayerMotIdleSet(otherNo);
        HuPrcVSleep();
    }
}

void MBMasuBlueEvent(int playerNo, int masuId)
{
    MasuCoinEvent(playerNo, GWPartyGet() ? 3 : 5);
}

void MBMasuCapsuleCoinEvent(int playerNo, int masuId)
{
    MasuCoinEvent(playerNo, GWPartyGet() ? 5 : 10);
}

void MBMasuRedEvent(int playerNo, int masuId)
{
    MasuCoinEvent(playerNo, GWPartyGet() ? -3 : -5);
}

static void MasuPointRotate(s16 masuId, int corner, HuVecF *out)
{
    HuVecF pos;
    HuVecF ofs;
    HuVecF rot;

    MasuCornerRotateXZ(masuId, corner, &ofs);
    MBMasuPosGet(masuId, &pos);
    MBMasuRotGet(masuId, &rot);
    out->x = pos.x + ofs.x * MBCosDeg(rot.z) + ofs.y * MBSinDeg(rot.z);
    out->y = pos.y + ofs.x * MBSinDeg(rot.z) + ofs.y * (MBCosDeg(rot.x) * MBCosDeg(rot.z))
        + ofs.z * MBSinDeg(-rot.x);
    out->z = pos.z + ofs.y * MBSinDeg(rot.x) + ofs.z * MBCosDeg(rot.x);
}

static void MasuCornerRotateXZ(s16 masuId, int corner, HuVecF *out)
{
    static s16 MasuCornerNo[8] = { 9, 7, 11, 5, 13, 3, 15, 1 };
    float ang = 22.5f * MasuCornerNo[corner];

    out->x = 160.0f * MBSinDeg(ang);
    out->y = 0.0f;
    out->z = 160.0f * MBCosDeg(ang);
}

static BOOL MasuCornerFlipCheck(s16 masuId, int corner)
{
    if (corner < 2) {
        return corner & 1;
    }
    if (corner < 10) {
        return (corner - 2 < 4) ? TRUE : FALSE;
    }
    return corner & 1;
}

static void MasuPointRotateTag(s16 masuId, int corner, HuVecF *out)
{
    HuVecF pos;
    HuVecF ofs;
    HuVecF rot;

    MasuCornerRotateXZTag(masuId, corner, &ofs);
    MBMasuPosGet(masuId, &pos);
    MBMasuRotGet(masuId, &rot);
    out->x = pos.x + ofs.x * MBCosDeg(rot.z) + ofs.y * MBSinDeg(rot.z);
    out->y = pos.y + ofs.x * MBSinDeg(rot.z) + ofs.y * (MBCosDeg(rot.x) * MBCosDeg(rot.z))
        + ofs.z * MBSinDeg(-rot.x);
    out->z = pos.z + ofs.y * MBSinDeg(rot.x) + ofs.z * MBCosDeg(rot.x);
}

static void MasuCornerRotateXZTag(s16 masuId, int corner, HuVecF *out)
{
    float ang = 45.0f * corner;

    out->x = 60.000004f * MBSinDeg(ang);
    out->y = 0.0f;
    out->z = 60.000004f * MBCosDeg(ang);
}

static int MasuCornerTagNextGet(int corner)
{
    int next = (corner * 2 + 8) >> 1;

    if (next >= 8) {
        next -= 8;
    }
    return next;
}

static int MasuAngleCornerNoGet(float ang)
{
    return 0.022222223f * (22.5f + ang);
}

static int MasuCornerGet(s16 masuId, BOOL flipF)
{
    s16 linkTbl[20];
    HuVecF pos;
    HuVecF linkPos;
    HuVecF diff;
    HuVecF sum;
    int i;
    int j;
    MASU *masu;
    int outNum;
    int k;
    int num = 0;
    float ang = 0.0f;
    float flipAng;

    /* Dead end spaces face away from the one space leading into them; otherwise the corner points
       between the outgoing links. */
    if (MBMasuLinkNumGet(masuId) <= 1) {
        num = MBMasuLinkSrcGet(masuId, linkTbl);
        if (num != 0) {
            MBMasuPosGet(masuId, &pos);
            sum.x = sum.y = sum.z = 0.0f;
            for (i = 0; i < num; i++) {
                MBMasuPosGet(linkTbl[i], &linkPos);
                VECSubtract(&pos, &linkPos, &diff);
                diff.y = 0.0f;
                if (VECMag(&diff) > 0.1f) {
                    VECNormalize(&diff, &diff);
                    VECAdd(&diff, &sum, &sum);
                }
            }
            if (VECMag(&sum) > 0.1f) {
                ang = 180.0 * (atan2(diff.x, diff.z) / M_PI);
                if (ang < 0.0f) {
                    ang += 360.0f;
                }
            }
        }
    }
    {
        float minAng;
        float maxAng;

        masu = MBMasuGet(masuId);
        k = 0;
        outNum = 0;
        for (; k < masu->linkNum; k++) {
            linkTbl[outNum++] = masu->linkTbl[k];
        }
        if (outNum != 0) {
            MBMasuPosGet(masuId, &pos);
            minAng = 360.0f;
            maxAng = -360.0f;
            for (j = 0; j < outNum; j++) {
                float a;

                MBMasuPosGet(linkTbl[j], &linkPos);
                VECSubtract(&linkPos, &pos, &diff);
                a = 180.0 * (atan2(diff.x, diff.z) / M_PI);
                if (a < 0.0f) {
                    a += 360.0f;
                }
                if (num <= 0) {
                    ang = a;
                    num++;
                }
                a = MBAngleWrap2(a, ang);
                if (a > maxAng) {
                    maxAng = a;
                }
                if (a < minAng) {
                    minAng = a;
                }
            }
            ang += 0.5f * (minAng + maxAng);
            if (ang >= 360.0f) {
                ang -= 360.0f;
            }
            if (ang < 0.0f) {
                ang += 360.0f;
            }
        }
    }
    if (flipF) {
        flipAng = 90.0f;

        if (MBAngleWrap2(ang, 0.0f) < 0.0f) {
            flipAng = 270.0f;
        }
        ang = flipAng;
    }
    ang = fmod(ang, 360.0);
    if (ang < 0.0f) {
        ang += 360.0f;
    }
    num = MasuAngleCornerNoGet(ang);
    if (num >= 8) {
        num -= 8;
    }
    return num;
}

int MBPlayerStatusEffSet(int playerNo, int type)
{
    static u8 StatusEffType[16] = { 0, 1, 1, 1, 1, 1, 1, 3, 3, 1, 1, 2, 3, 0, 0, 0 };
    int no = MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0);

    GwPlayer[no].statusEffNo = type;
    GwPlayer[no].statusEffCnt = StatusEffType[type];
    return TRUE;
}

int MBPlayerStatusEffGet(int playerNo)
{
    return GwPlayer[MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0)].statusEffNo;
}

void MBPlayerStatusEffReset(int playerNo)
{
    int no = MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0);

    GwPlayer[no].statusEffNo = 0;
    GwPlayer[no].statusEffCnt = 0;
}

int MBPlayerStatusEffCountDec(int playerNo)
{
    int ret = 0;
    int no = MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0);

    if (GwPlayer[no].statusEffCnt != 0 && GwPlayer[no].statusEffNo != 0) {
        ret = GwPlayer[no].statusEffNo;
        GwPlayer[no].statusEffCnt--;
        if (GwPlayer[no].statusEffCnt == 0) {
            GwPlayer[no].statusEffNo = 0;
        }
    }
    return ret;
}

int MBPlayerStatusEffCountGet(int playerNo)
{
    return GwPlayer[MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0)].statusEffCnt;
}

void MBPlayerStatusEffCountSet(int playerNo, int count)
{
    GwPlayer[MBPlayerGrpFindPlayer(MBPlayerGrpGet(playerNo), 0)].statusEffCnt = count;
}

