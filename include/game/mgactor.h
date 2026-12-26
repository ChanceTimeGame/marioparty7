#ifndef _GAME_MGACTOR_H
#define _GAME_MGACTOR_H

/* Minigame actor / player API (MP7 DOL src/game/actman.c). */
#include "dolphin.h"
#include "humath.h"
#include "game/process.h"
#include "game/object.h"
#include "game/mg/colman.h"
#include "game/mgscore.h"
#include "game/gamemes.h" /* GMes and MgScoreBox calls reach minigames through this header */

typedef struct MgPlayer_s MGPLAYER;
typedef struct MgActor_s MGACTOR;

typedef void (*MGPLAYER_MODE_FUNC)(MGPLAYER *playerP);
typedef MGPLAYER_MODE_FUNC MGPLAYERFUNC;
typedef void (*MGACTOR_CORRECT_HOOK)(MGACTOR *actorP, int param);

struct MgActor_s {
    /* 0x00 */ s8 no;
    /* 0x04 */ int mdlId;
    /* 0x08 */ u8 attr;
    /* 0x0C */ int param;
    /* 0x10 */ int type;
    /* 0x14 */ HuVecF oldPos;
    /* 0x20 */ HuVecF forceA;
    /* 0x2C */ HuVecF forceB;
    /* 0x38 */ float terminalVelY;
    /* 0x3C */ int correctHookParam;
    /* 0x40 */ MGACTOR_CORRECT_HOOK correctHook;
    /* 0x44 */ HuVecF push;
    /* 0x50 */ HuVecF pos;
    /* 0x5C */ HuVecF vel;
    /* 0x68 */ float rotY;
    /* 0x6C */ float gravity;
    /* 0x70 */ float velY;
    /* 0x74 */ u16 colMesh;
    /* 0x78 */ HuVecF colOfs;
    /* 0x84 */ HuVecF colNorm;
    /* 0x90 */ u32 colGroundAttr;
    /* 0x94 */ HSF_OBJECT *colObj;
    /* 0x98 */ s16 colFace;
};

struct MgPlayer_s {
    /* 0x00 */ s16 playerNo;
    /* 0x02 */ s16 charNo;
    /* 0x04 */ s8 padNo;
    /* 0x06 */ u16 camBit;
    /* 0x08 */ OMOBJ *omObj;
    /* 0x0C */ u32 actionFlag;
    /* 0x10 */ u16 motNo;
    /* 0x12 */ s8 stunType;
    /* 0x14 */ float stunAngle;
    /* 0x18 */ float stunTime;
    /* 0x1C */ float squishTime;
    /* 0x20 */ u16 attr;
    /* 0x22 */ u16 modeAttr;
    /* 0x24 */ u16 vibAttr;
    /* 0x26 */ s16 subMode;
    /* 0x28 */ int mode;
    /* 0x2C */ float timer;
    /* 0x30 */ float squishOldHeight;
    /* 0x34 */ u16 work[4];
    /* 0x3C */ MGACTOR *actor;
    /* 0x40 */ MGPLAYER_MODE_FUNC modeFunc[18];
};

typedef struct MgActorParam_s {
    float height;
    float radius;
    int param;
    int type;
    COL_NARROW_HOOK narrowHook;
    u32 attr;
    int correctHookParam;
    MGACTOR_CORRECT_HOOK correctHook;
} MGACTOR_PARAM;
typedef MGACTOR_PARAM MGPLAYERPARAM;

typedef struct MgActorColMapPoly_s {
    HuVecF pos;
    u32 code;
    int mdlNo;
    HSF_OBJECT *obj;
    int triNo;
} MGACTOR_COLMAP_POLY;

BOOL MgPlayerComStkOn(MGPLAYER *playerP);
void MgPlayerComStkOff(MGPLAYER *playerP);
BOOL MgActorVecChase(MGPLAYER *playerP, HuVecF *pos, float velZ, float radius);
BOOL MgActorVecChaseAlways(MGACTOR *actorP, HuVecF *pos, float velZ, float radius);
void MgPlayerVibrateCreate(MGPLAYER *playerP);
void MgPlayerVibrateKill(MGPLAYER *playerP);
BOOL MgPlayerModeLandSet(MGPLAYER *playerP, int mode);
BOOL MgPlayerModeSet(MGPLAYER *playerP, int mode);

void MgActorInit(void);
void MgActorClose(void);
HUPROCESS *MgActorObjectSetup(void);
void MgPlayerPadSet(MGPLAYER *playerP, int stkX, int stkY, int btnDown, int btn);
void MgActorColMapInit(s16 *mdlId, s16 mdlNum, int bodyMax);
void MgActorColAttrSet(MGACTOR *actorP, u32 mask);
void MgActorColAttrReset(MGACTOR *actorP, u32 mask);
u32 MgActorColAttrGet(MGACTOR *actorP, u32 mask);
void MgPlayerModeFuncSet(MGPLAYER *playerP, MGPLAYER_MODE_FUNC *funcTbl);
MGPLAYER *MgPlayerCreate(s16 playerNo, MGACTOR_PARAM *param, s16 model, u16 camBit,
    u32 actionFlag, u32 *motDataNum);
MGPLAYER *MgPlayerCreateJumpAlt(s16 playerNo, MGACTOR_PARAM *param, s16 model, u16 camBit,
    u32 actionFlag, u32 *motDataNum, u32 flag);
MGACTOR *MgActorCreate(MGACTOR_PARAM *param, int mdlId);
void MgActorColMapMaskSet(int mdlNo, u32 mask);
u32 MgActorColMapMaskGet(int mdlNo);
void MgActorColMaskSet(MGACTOR *actorP, u32 mask);
u32 MgActorColMaskGet(MGACTOR *actorP);
void MgActorAltColReset(void);
void MgActorAltColSet(void);
void fn_80085E24(MGACTOR *actorP, float bounce);
void MgPlayerColDisable(MGACTOR *actorP);

void MgActorExec(void);

BOOL MgActorColMapPolyGet(HuVecF *pos1, HuVecF *pos2, u32 mask, MGACTOR_COLMAP_POLY *outPoly);
void MgActorPosSetHit(MGPLAYER *playerP, HuVecF *pos);
void MgActorPosSet(MGACTOR *actorP, HuVecF *pos);
void MgActorPosSetRaw(MGACTOR *actorP, HuVecF *pos);
void MgActorPosGet(MGACTOR *actorP, HuVecF *pos);
void MgActorPushSet(MGACTOR *actorP, HuVecF *push);
void MgActorRotYSet(MGACTOR *actorP, float rotY);
void MgActorRotYGet(MGACTOR *actorP, float *rotY);
void MgActorGravitySet(MGACTOR *actorP, float gravity);
void MgActorVelYSet(MGACTOR *actorP, float velY);
void MgActorVelSet(MGACTOR *actorP, HuVecF *vel);
BOOL MgActorModeSet(MGACTOR *actorP, int *mesh);
BOOL MgActorColNormalSet(MGACTOR *actorP, HuVecF *normal);
BOOL MgActorColCodeSet(MGACTOR *actorP, u32 *code);
void MgPlayerDespawn(MGPLAYER *playerP);
void MgPlayerSpawn(MGPLAYER *playerP, HuVecF *pos);
void MgPlayerDespawnSet(MGACTOR *actorP);
void MgPlayerSpawnSet(MGACTOR *actorP, HuVecF *pos);
void MgActorColMapAttrParamSet(COL_ATTRPARAM *param, u32 polyAttr);
void MgActorColMapAttrParamGet(COL_ATTRPARAM *param, u32 polyAttr);
void MgPlayerColAttrSet(MGPLAYER *playerP, u16 attr);
u16 MgPlayerColAttrCheck(MGPLAYER *playerP, u16 attr);
void MgPlayerModeAttrSet(MGPLAYER *playerP, u16 attr);
void MgPlayerModeAttrReset(MGPLAYER *playerP, u16 attr);
u16 MgPlayerModeAttrCheck(MGPLAYER *playerP, u16 attr);
void MgPlayerAttrSet(MGPLAYER *playerP, u16 attr);
void MgPlayerAttrReset(MGPLAYER *playerP, u16 attr);
u16 MgPlayerAttrCheck(MGPLAYER *playerP, u16 attr);
BOOL MgPlayerStunSet(MGPLAYER *playerP, int stunType, float angle, int maxTime);
BOOL MgPlayerHitModeSet(MGPLAYER *playerP);

#endif
