/* Creates and runs the board's Star and Ztar models, rewards, and events. */
#include "dolphin.h"
#include "game/board/effect.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/hsfformat.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "string.h"

#include "dolphin/os/OSFastCast.h"

#define STAR_OBJ_MAX 999

extern double sin(double x);

/* Uniform random float in [0, 1). */
#define STAR_RANDF() (3.7252903e-9f * (float)(u32)MBRandMod(0x10000000))

enum {
    STAR_MODE_GROW,
    STAR_MODE_IDLE,
    STAR_MODE_SHRINK_IDLE,
    STAR_MODE_SHRINK,
    STAR_MODE_SHRINK_IDLE_DONE
};

typedef struct StarWork {
    /* 0x00 */ unsigned killF : 1; /* Set for removal by the object's next update. */
    unsigned rotateF : 1; /* Enables the Star's spin animation. */
    unsigned effectDispF : 1; /* Tracks whether the glow effect is displayed. */
    unsigned signF : 1; /* True for a board-space object; false for a player-attached object. */
    unsigned modelDispF : 1; /* Particle-emission gate tied to the object's model visibility. */
    unsigned autoDispF : 1; /* Allows a hidden Star space model to reappear. */
    unsigned bobF : 1; /* Enables the idle bobbing motion. */
    unsigned : 1;
    /* 0x04 */ int objNo; /* Slot in the Star or Ztar object table. */
    /* 0x08 */ int no; /* Star index field; zeroed at creation and never assigned here. */
    /* 0x0C */ int masuId; /* Board space followed by this object, or -1 for a player. */
    /* 0x10 */ int playerNo; /* Player associated with this object, or -1 for a space. */
    /* 0x14 */ s8 mode; /* Current grow, idle, or shrink animation mode. */
    /* 0x15 */ s8 rotSpeed; /* Spin speed in degrees per object update. */
    /* 0x16 */ s16 rotY; /* Shrink-animation rotation progress in degrees. */
    /* 0x18 */ HU3D_MODELID effectModelId; /* Glow particle model attached to the Star. */
    /* 0x1A */ s16 effectTime; /* Unused; zeroed at creation. */
    /* 0x1C */ float baseY; /* Vertical position used as the shrink-animation floor. */
    /* 0x20 */ s16 time; /* Frame counter for the current object animation. */
    /* 0x22 */ s16 time2; /* Unused; zeroed at creation. */
    /* 0x24 */ ANIMDATA *effectAnim; /* Unused; zeroed at creation. */
    /* 0x28 */ int signModelId; /* Star-space sign model, when signF is true. */
    /* 0x2C */ OMOBJ *obj; /* Object-manager record that owns this work data. */
    /* 0x30 */ HuVecF pos; /* World position in board units. */
    /* 0x3C */ HuVecF offset; /* Per-frame world-space animation offset. */
    /* 0x48 */ HuVecF rot; /* Model rotation in degrees. */
    /* 0x54 */ HuVecF scale; /* Model scale on each axis. */
} STARWORK;

typedef struct StarViewKey {
    /* 0x00 */ HuVecF rot;
    /* 0x0C */ HuVecF pos;
    /* 0x18 */ HuVecF unused;
    /* 0x24 */ float zoom;
    /* 0x28 */ float unused2[2];
} StarViewKey;

/* Board code not yet covered by headers. */
extern OMOBJMAN *MBObjMan;
extern HUPROCESS *MBMainProc;
extern s32 MBPlayerNum;
extern s32 MBKillCheck(void);
extern int MBBoardDataNumGet(int dataNum);
extern u32 MBRandMod(s32 modulus);
extern float MBSinDeg(float deg);
extern float MBAngleWrap(float deg);

extern s16 MBModelCreate(int dataNum, const int *motFileTbl, BOOL animOffF);
extern void MBModelKill(s16 modelId);
extern s16 MBModelIDGet(s16 modelId);
extern void MBModelDispSet(s16 modelId, BOOL dispF);
extern void MBModelPosSet(s16 modelId, float x, float y, float z);
extern void MBModelPosGet(s16 modelId, HuVecF *pos);
extern void MBModelRotSet(s16 modelId, float x, float y, float z);
extern void MBModelRotSetV(s16 modelId, HuVecF *rot);
extern void MBModelScaleSet(s16 modelId, float x, float y, float z);
extern void MBModelScaleSetV(s16 modelId, HuVecF *scale);
extern void MBModelZWriteOffSet(s16 modelId, BOOL zWriteOffF);
extern void MBModelLayerSet(s16 modelId, int layer);
extern void MBModelAttrSet(s16 modelId, u32 attr);
extern void MBMotionTimeSet(s16 modelId, float time);
extern void MBMotionSpeedSet(s16 modelId, float speed);

extern void MBStarLightSet(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material, int *tevStageNum, int *texGenNum);

extern void MBPlayerPosGet(int playerNo, HuVecF *pos);
extern int MBPlayerGrpFindPlayer(int grp, int idx);
extern s16 MBPlayerOtherGet(int playerNo);
extern int MBPlayerStarGet(int playerNo);
extern int MBPlayerCoinGet(int playerNo);
extern void MBPlayerStarAdd(int playerNo, int num);
extern BOOL MBPlayerStopWait(int playerNo);
extern void MBPlayerMotIdleSet(int playerNo);
extern void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
extern void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
extern BOOL MBPlayerMotionEndCheck(int playerNo);
extern void MBPlayerMotionEndWait(int playerNo);
extern void MBPlayerCommonMotionCreate(int playerNo, int motNo);
extern void MBPlayerCommonMotionKill(int playerNo, int motNo);
extern void MBPlayerWinLoseVoicePlay(int playerNo, int motNo, int seNo);
extern void MBPlayerRotateStart(int playerNo, int a, int b);
extern BOOL MBPlayerRotateCheck(int playerNo);
extern u32 MBPlayerNameMesGet(int playerNo);

extern void MBMasuPosGet(s16 masuId, HuVecF *pos);
extern void MBMasuTypeSet(s16 masuId, int type);
extern void MBMasuCapsuleSet(s16 masuId, int capsule);
extern int MBMasuTypeTblGet(int type, s16 *list);
extern s16 MBMasuMoveFlagFindPath(int masuId, u32 flag);

extern int MBAudFXPlay(int seNo);
extern void MBAudFXStop(int seNo);
extern int MBMusChanGet(int chan);
extern void MBMusPlay(int chan, int streamNo, int vol, int fade);
extern void MBMusBoardPlay(void);
extern void MBMusFadeOutSpeed(int chan, int speed);
extern void MBMusPauseFadeOut(int chan, BOOL pauseF, int speed);
extern int MBMusJinglePlay(int streamNo);
extern void MBMusJingleWait(int streamNo);
extern s32 CharFXPlay(s16 charNo, s16 seId);

extern void MBCameraOffsetGet(HuVecF *ofs);
extern void MBCameraViewWarp(int playerNo, int mode);
extern void MBCameraPosViewSet(HuVecF *pos, HuVecF *rot, const HuVecF *ofs, float zoom, float time, int frames);
extern void MBCameraMotionWait(void);
extern void MBCameraSkipSet(BOOL skipF);
extern void MBCameraRotGet(HuVecF *rot);
extern void MBCameraRotSet(float x, float y, float z);
extern void MBCameraRotSetV(HuVecF *rot);
extern float MBCameraZoomGet(void);
extern void MBCameraZoomSet(float zoom);
extern void MBCameraPosTargetSetV(HuVecF *pos);
extern void MBCameraFocusPlayerSet(int playerNo);
extern void MBCameraFocusModelSet(int modelId);

extern int MBWinCreate(int type, int messNo, int speakerNo);
extern int MBWinCreateChoice(int type, int messNo, int speakerNo, int choiceNo);
extern void MBWinWait(s16 winNo);
extern void MBWinPause(s16 winNo);
extern void MBWinKill(s16 winNo);
extern void MBWinInsertMesSet(s16 winNo, const void *mess, int no);
extern void MBWinPlayerDisable(s16 winNo, int playerNo);
extern int MBWinChoiceGet(s16 winNo);
extern void MBComChoiceUpSet(void);
extern void MBComChoiceDownSet(void);

extern void MBStatusDispSetAll(BOOL dispF);
extern BOOL MBStatusOffCheckAll(void);
extern void MBStatusDispFocusSet(int grp, BOOL focusF);
extern BOOL MBStatusMoveCheck(int grp);
extern void MBStatusDispForceSet(int grp, BOOL dispF);
extern void MBStatusDispForceSetAll(BOOL dispF);
extern void MBTamagoEnableSet(BOOL enableF);
extern void MBWalkNumDispSet(int playerNo, BOOL dispF);
extern void MBWipeFadeIn(void);
extern void MBWipeFadeOut(void);
extern void MBPauseHookPush(void (*hook)(BOOL pauseF));
extern void MBPauseHookPop(void (*hook)(BOOL pauseF));
extern float MBOpeningZoomGet(void);
extern void MBOpeningRotGet(HuVecF *rot);
extern void MBOpeningPosGet(HuVecF *pos);
extern int MBGuideNoGet(void);
extern int MBCoinAddProcExec(int type, int playerNo, int num, int numDisp, int a, int b, int c, int d);

extern void omVibrate(s16 playerNo, s16 maxTime, s16 offTime, s16 onTime);

/* MBStarGetMainEvent, MBStarMapViewNextEvent and friends are public. */
void MBZtarObjInit(void);
void MBZtarObjClose(void);
void MBStarGetMainEvent(int playerNo, HuVecF *pos, int num, BOOL focusF, BOOL teamF);
void MBStarGetEvent(int playerNo, HuVecF *pos);
void MBStarGetPosEvent(int playerNo, HuVecF *pos);
void MBStarMapViewNextEvent(int playerNo);
void MBStarFlagReset(int no);
void MBStarNextNoSet(s8 nextNo);
void MBZtarGetMainEvent(int playerNo, HuVecF *pos, int num, BOOL focusF);
void MBStarObjModelDispSetAll(BOOL dispF);

static void StarObjKill(OMOBJ *obj);
static int StarObjCreate(HuVecF *pos);
static void StarObjUpdate(OMOBJ *obj);
static void StarObjRotate(STARWORK *work, OMOBJ *obj);
static void StarObjShrinkIdleSet(OMOBJ *obj);
static void StarObjGrowSet(OMOBJ *obj);
static void StarObjShrinkSet(OMOBJ *obj);
static void StarObjGrowWait(OMOBJ *obj);
static void StarObjShrinkIdleWait(OMOBJ *obj);
static s16 StarObjEffCreate(ANIMDATA *anim);
static void StarObjEffKill(s16 effId);
void StarObjEffHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx);
static void StarMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
static void StarPauseHook(BOOL pauseF);
static void StarMain(void);
static void MasuStarMain(void);
static void MasuStarDestroy(void);
static void ZtarObjKill(OMOBJ *obj);
static int ZtarObjCreate(HuVecF *pos);
static void ZtarObjUpdate(OMOBJ *obj);
static void ZtarObjRotate(STARWORK *work, OMOBJ *obj);
static void ZtarObjShrinkIdleSet(OMOBJ *obj);
static void ZtarObjGrowSet(OMOBJ *obj);
static void ZtarObjShrinkSet(OMOBJ *obj);
static void ZtarObjGrowWait(OMOBJ *obj);
static void ZtarObjShrinkIdleWait(OMOBJ *obj);

static OMOBJ *StarObj[STAR_OBJ_MAX];
static OMOBJ *ZtarObj[STAR_OBJ_MAX];

static int StarAddNum = 1;

static HUPROCESS *MasuStarProc;
static int lbl_802F3BB8;
static int StarNum;
static int StarMin;
static int StarMasuNext;
static int ZtarMasuNext;
static OMOBJ *StarGuideObj;
static ANIMDATA *StarEffAnim1;
static ANIMDATA *StarEffAnim2;
static BOOL StarGuideF;
static void (*StarMoveHook)(void);
static void (*StarMasuFunc)(void);

static const HuVecF StarViewOfs = { 0.0f, 100.0f, 0.0f };
static const HuVecF StarLightDir = { 0.5f, -0.5f, -1.0f };

void MBStarInit(void)
{
    memset(StarObj, 0, sizeof(StarObj));
    StarMin = StarNum - 1;
    if (StarMin < 1) {
        StarMin = 1;
    }
    StarEffAnim1 = HuSprAnimRead(HuDataReadNum(0x2B0001, 0x10000000));
    HuSprAnimLock(StarEffAnim1);
    StarEffAnim2 = HuSprAnimRead(HuDataReadNum(0x2B0001, 0x10000000));
    HuSprAnimLock(StarEffAnim2);
    MasuStarProc = NULL;
    lbl_802F3BB8 = 0;
    StarMoveHook = NULL;
    StarMasuFunc = NULL;
    StarGuideF = FALSE;
    MBZtarObjInit();
}

void MBStarClose(void)
{
    int i;

    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (StarObj[i]) {
            StarObjKill(StarObj[i]);
            StarObj[i] = NULL;
        }
    }
    if (StarEffAnim1) {
        HuSprAnimKill(StarEffAnim1);
        StarEffAnim1 = NULL;
    }
    if (StarEffAnim2) {
        HuSprAnimKill(StarEffAnim2);
        StarEffAnim2 = NULL;
    }
    MBZtarObjClose();
}

int MBStarObjCreate(void)
{
    int objNo;
    OMOBJ *obj;
    STARWORK *work;

    objNo = StarObjCreate(NULL);
    obj = StarObj[objNo];
    work = obj->data;
    work->masuId = work->playerNo = -1;
    /* The one-bit sign flag truncates this value to zero, leaving no space sign. */
    work->signF = 2;
    return objNo;
}

void MBStarObjPosSet(int objNo, float x, float y, float z)
{
    OMOBJ *obj = StarObj[objNo];
    STARWORK *work = obj->data;

    work->pos.x = x;
    work->pos.y = y;
    work->pos.z = z;
}

void MBStarObjPosSetV(int objNo, const HuVecF *pos)
{
    MBStarObjPosSet(objNo, pos->x, pos->y, pos->z);
}

void MBStarObjRotSet(int objNo, float x, float y, float z)
{
    OMOBJ *obj = StarObj[objNo];
    STARWORK *work = obj->data;

    work->rot.x = x;
    work->rot.y = y;
    work->rot.z = z;
}

void MBStarObjRotSetV(int objNo, const HuVecF *rot)
{
    MBStarObjRotSet(objNo, rot->x, rot->y, rot->z);
}

void MBStarObjScaleSet(int objNo, float x, float y, float z)
{
    OMOBJ *obj = StarObj[objNo];
    STARWORK *work = obj->data;

    work->scale.x = x;
    work->scale.y = y;
    work->scale.z = z;
}

void MBStarObjScaleSetV(int objNo, const HuVecF *scale)
{
    MBStarObjScaleSet(objNo, scale->x, scale->y, scale->z);
}

void MBStarObjPosGet(int objNo, HuVecF *pos)
{
    OMOBJ *obj = StarObj[objNo];
    STARWORK *work = obj->data;

    *pos = work->pos;
}

void MBStarObjRotGet(int objNo, HuVecF *rot)
{
    OMOBJ *obj = StarObj[objNo];
    STARWORK *work = obj->data;

    *rot = work->rot;
}

void MBStarObjScaleGet(int objNo, HuVecF *scale)
{
    OMOBJ *obj = StarObj[objNo];
    STARWORK *work = obj->data;

    *scale = work->scale;
}

void MBStarObjKill(int objNo)
{
    StarObjKill(StarObj[objNo]);
}

void MBStarObjDispSet(int objNo, BOOL dispF)
{
    OMOBJ *obj = StarObj[objNo];
    STARWORK *work;

    MBModelDispSet(obj->mdlId[0], dispF);
    work = obj->data;
    work->modelDispF = dispF;
    work->autoDispF = dispF;
    if (work->signF == TRUE) {
        MBModelDispSet(work->signModelId, dispF);
    }
}

void MBStarObjDispFlagSet(int objNo, BOOL dispF)
{
    OMOBJ *obj = StarObj[objNo];
    STARWORK *work = obj->data;

    work->modelDispF = dispF;
}

/* Particle system attached to an effect model. */
static inline MBEFFECT *StarEffDataGet(s16 effId)
{
    return Hu3DData[effId].hookData;
}

/* Allocates a Star model and its object-manager callback in the first free slot. */
static int StarObjCreate(HuVecF *pos)
{
    int i;

    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (!StarObj[i]) {
            OMOBJ *obj;
            STARWORK *work;
            int modelId;
            s16 effectModelId;
            HU3D_MODEL *modelP;
            HSF_DATA *hsf;
            HSF_MATERIAL *material;
            MBEFFECT *effP;
            int j;

            obj = omAddObjEx(MBObjMan, 257, 1, 0, -1, StarObjUpdate);
            StarObj[i] = obj;
            work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(STARWORK), 0x10000000);
            obj->data = work;
            memset(work, 0, sizeof(STARWORK));
            work->obj = obj;
            obj->mdlId[0] = MBModelCreate(MBBoardDataNumGet(0x80005), NULL, TRUE);
            modelId = MBModelIDGet(obj->mdlId[0]);
            modelP = &Hu3DData[modelId];
            hsf = modelP->hsf;
            material = hsf->material;
            modelP->hiliteIdx = 0;
            Hu3DModelMatHookSet(modelId, StarMatHook);
            for (j = 0; j < hsf->materialNum; j++, material++) {
                material->flags |= (1 << 13);
            }
            MBModelRotSet(obj->mdlId[0], -90.0f, 0.0f, 0.0f);
            MBModelZWriteOffSet(obj->mdlId[0], FALSE);
            MBModelLayerSet(obj->mdlId[0], 3);
            work->objNo = i;
            work->mode = STAR_MODE_IDLE;
            work->effectModelId = StarObjEffCreate(StarEffAnim1);
            {
                void *hookData;
                MBEFFECT *modelEffP;

                effectModelId = work->effectModelId;
                hookData = Hu3DData[effectModelId].hookData;
                modelEffP = hookData;
                effP = modelEffP;
                effP->hookData = work;
            }
            work->modelDispF = TRUE;
            work->time = 0;
            work->effectDispF = TRUE;
            work->autoDispF = TRUE;
            work->bobF = TRUE;
            work->offset.x = work->offset.y = work->offset.z = 0.0f;
            work->rot.x = work->rot.y = work->rot.z = 0.0f;
            work->scale.x = work->scale.y = work->scale.z = 1.0f;
            omSetStatBit(obj, (1 << 8));
            return i;
        }
    }
    return -1;
}

/* Last 5 Turns effect; 4 (Star for 10 coins) selects the cheaper Star price. */
static inline int StarLast5EffectGet(void)
{
    return GwSystem.last5Effect;
}

/* Whether the game runs in party mode. */
static inline int StarPartyFGet(void)
{
    return GwSystem.partyF;
}

/* Group (team) number of a player. */
static inline int StarGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

/* Finds the object-table slot assigned to a board space, or -1 if absent. */
static inline int StarMasuNoGet(int masuId)
{
    int i;

    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (StarObj[i]) {
            STARWORK *work = StarObj[i]->data;

            if (work->masuId == masuId) {
                return i;
            }
        }
    }
    return -1;
}

/* Returns the Star object assigned to a board space, if one exists. */
static inline OMOBJ *StarMasuObjGet(int masuId)
{
    int objNo = StarMasuNoGet(masuId);

    if (objNo >= 0) {
        return StarObj[objNo];
    }
    return NULL;
}

void MBStarMoveHookSet(void (*hook)(void))
{
    StarMoveHook = hook;
}

/* Finds the object-table slot assigned to a player, or -1 if absent. */
static inline int StarPlayerNoGet(int playerNo)
{
    int i;
    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (StarObj[i]) {
            STARWORK *work = StarObj[i]->data;
            if (work->playerNo == playerNo) {
                return i;
            }
        }
    }
    return -1;
}

/* Returns the Star object assigned to a player, if one exists. */
static inline OMOBJ *StarPlayerObjGet(int playerNo)
{
    int objNo = StarPlayerNoGet(playerNo);
    if (objNo >= 0) {
        return StarObj[objNo];
    }
    return NULL;
}

void MBStarMasuFuncSet(void (*func)(void))
{
    StarMasuFunc = func;
}

/* Makes a board model's motion loop. */
static inline void StarModelLoop(s16 modelId)
{
    MBModelAttrSet(modelId, 0x40000001);
}

/* Creates a Star object and sign at a board space. */
static inline int StarMasuCreate(int masuId, HuVecF *pos)
{
    int objNo;
    OMOBJ *obj;
    STARWORK *work;

    objNo = StarObjCreate(pos);
    obj = StarObj[objNo];
    work = obj->data;
    work->masuId = masuId;
    work->playerNo = -1;
    work->signF = TRUE;
    work->signModelId = MBModelCreate(MBBoardDataNumGet(0x80006), NULL, FALSE);
    MBMotionTimeSet(work->signModelId, 0.0f);
    MBMotionSpeedSet(work->signModelId, 1.0f);
    StarModelLoop(work->signModelId);
    MBModelLayerSet(work->signModelId, 3);
    work->baseY = pos->y - 300.0f;
    work->pos = *pos;
    return objNo;
}

/* Marks a board space as the Star space and creates its Star and sign. */
void MBStarMasuNextSet(int masuId)
{
    HuVecF pos;
    int objNo;
    OMOBJ *obj;

    MBMasuTypeSet(masuId, 7);
    MBMasuPosGet(masuId, &pos);
    pos.y += 300.0f;
    objNo = StarMasuCreate(masuId, &pos);
    obj = StarObj[objNo];
    MBMasuCapsuleSet(masuId, -1);
    StarMasuNext = masuId;
}

/* Kills the Star object assigned to a board space. */
void MBStarObjReset(int masuId)
{
    int i;
    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (StarObj[i]) {
            STARWORK *work = StarObj[i]->data;
            if (masuId == work->masuId) {
                StarObjKill(StarObj[i]);
                break;
            }
        }
    }
}

/* Creates a Star object associated with a player. */
static inline int StarPlayerCreate(int playerNo, HuVecF *pos)
{
    int objNo;
    OMOBJ *obj;
    STARWORK *work;
    objNo = StarObjCreate(pos);
    obj = StarObj[objNo];
    work = obj->data;
    work->playerNo = playerNo;
    work->masuId = -1;
    work->signF = FALSE;
    work->baseY = pos->y - 300.0f;
    work->pos = *pos;
    return objNo;
}

/* Creates a Star above the player, plays its grow-in animation, and runs the reward sequence. */
void MBStarGetExec(int playerNo)
{
    HuVecF pos;
    int objNo;
    OMOBJ *obj;
    STARWORK *work;
    int seNo;
    int musChan;

    musChan = MBMusChanGet(0);
    MBPlayerPosGet(playerNo, &pos);
    pos.y += 300.0f;
    objNo = StarPlayerCreate(playerNo, &pos);
    obj = StarObj[objNo];
    work = obj->data;
    seNo = MBAudFXPlay(0x21);
    MBAudFXPlay(0x22);
    StarObjGrowSet(obj);
    StarObjGrowWait(obj);
    MBAudFXStop(seNo);
    MBStarGetEvent(playerNo, NULL);
    if (musChan != -1) {
        MBMusPlay(0, musChan, 127, 0);
    } else {
        MBMusBoardPlay();
    }
}

/* Same as MBStarGetExec, but centered between the two players of a team. */
void MBStarGetTeamExec(int grp)
{
    HuVecF pos0;
    HuVecF pos1;
    HuVecF pos;
    int objNo;
    OMOBJ *obj;
    STARWORK *work;
    int musChan;
    int playerNo;
    int partnerNo;
    int seNo;

    musChan = MBMusChanGet(0);
    playerNo = MBPlayerGrpFindPlayer(grp, 0);
    partnerNo = MBPlayerGrpFindPlayer(grp, 1);
    MBPlayerPosGet(playerNo, &pos0);
    MBPlayerPosGet(partnerNo, &pos1);
    pos.x = (pos1.x + pos0.x) / 2;
    pos.y = pos1.y;
    pos.z = (pos1.z + pos0.z) / 2;
    pos.y += 300.0f;
    objNo = StarPlayerCreate(playerNo, &pos);
    obj = StarObj[objNo];
    work = obj->data;
    seNo = MBAudFXPlay(0x21);
    MBAudFXPlay(0x22);
    StarObjGrowSet(obj);
    StarObjGrowWait(obj);
    MBAudFXStop(seNo);
    MBStarGetPosEvent(playerNo, NULL);
    if (musChan != -1) {
        MBMusPlay(0, musChan, 127, 0);
    } else {
        MBMusBoardPlay();
    }
}

void MBStarAddNumSet(int num)
{
    StarAddNum = num;
}

void MBStarStub(void)
{
}

/* Runs the Star-space event as a child process; returns whether the Star space moved. */
BOOL MBMasuStarExec(int playerNo)
{
    MBWalkNumDispSet(playerNo, FALSE);
    StarGuideF = FALSE;
    MasuStarProc = HuPrcChildCreate(MasuStarMain, 0x2003, 0x2000, 0, MBMainProc);
    HuPrcDestructorSet2(MasuStarProc, MasuStarDestroy);
    while (MasuStarProc != NULL) {
        HuPrcVSleep();
    }
    MBWalkNumDispSet(playerNo, TRUE);
    return StarGuideF;
}

static void MasuStarMain(void)
{
    if (StarMasuFunc != NULL) {
        StarMasuFunc();
    } else {
        StarMain();
    }
    HuPrcEnd();
}

static void MasuStarDestroy(void)
{
    MasuStarProc = NULL;
}

/* Requests removal of the active Star object associated with a player. */
static inline void StarPlayerKill(int playerNo)
{
    int i;
    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (StarObj[i]) {
            STARWORK *work = StarObj[i]->data;
            if (playerNo == work->playerNo) {
                StarObjKill(StarObj[i]);
                break;
            }
        }
    }
}

/* Requests removal of the active Star object associated with a board space. */
static inline void StarMasuKill(int masuId)
{
    int i;
    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (StarObj[i]) {
            STARWORK *work = StarObj[i]->data;
            if (masuId == work->masuId) {
                StarObjKill(StarObj[i]);
                break;
            }
        }
    }
}

/* Position of a player, or the midpoint of a team's two players. */
#define STAR_POS_GET(playerNo, partnerNo, teamF, outPos)     do {         if (!(teamF)) {             MBPlayerPosGet((playerNo), (outPos));         } else {             MBPlayerPosGet((playerNo), &pos0);             MBPlayerPosGet((partnerNo), &pos1);             (outPos)->x = (pos1.x + pos0.x) / 2;             (outPos)->y = pos1.y;             (outPos)->z = (pos1.z + pos0.z) / 2;         }     } while (0)

/* Runs the Star award animation, updates the player's count, and clears its model. */
void MBStarGetMainEvent(int playerNo, HuVecF *pos, int num, BOOL focusF, BOOL teamF)
{
    int time;
    OMOBJ *obj;
    STARWORK *work;
    int objNo;
    int masuId;
    int no;
    int seNo;
    int jingleNo;
    int partnerNo;
    int i;
    HuVecF playerPos;
    HuVecF pos0;
    HuVecF pos1;

    seNo = -1;
    if (teamF) {
        int grp = StarGrpGet(playerNo);

        playerNo = MBPlayerGrpFindPlayer(grp, 0);
        partnerNo = MBPlayerGrpFindPlayer(grp, 1);
    }
    masuId = GwPlayer[playerNo].masuId;
    if (pos == NULL) {
        obj = StarMasuObjGet(masuId);
        if (obj == NULL) {
            obj = StarPlayerObjGet(playerNo);
        }
        if (obj == NULL) {
            STAR_POS_GET(playerNo, partnerNo, teamF, &playerPos);
            playerPos.y += 300.0f;
            objNo = StarPlayerCreate(playerNo, &playerPos);
            obj = StarObj[objNo];
        }
        work = obj->data;
        no = work->no;
    } else {
        /* This passes &pos (a pointer-to-pointer), not pos, so StarPlayerCreate reads the argument
         * spill slots as vector coordinates. */
        objNo = StarPlayerCreate(playerNo, (HuVecF *)&pos);
        obj = StarObj[objNo];
        work = obj->data;
        STAR_POS_GET(playerNo, partnerNo, teamF, &playerPos);
        work->baseY = playerPos.y;
        no = -1;
        HuPrcVSleep();
    }
    MBPlayerCommonMotionCreate(playerNo, 12);
    MBPlayerCommonMotionCreate(playerNo, 7);
    if (teamF) {
        MBPlayerCommonMotionCreate(partnerNo, 12);
        MBPlayerCommonMotionCreate(partnerNo, 7);
    }
    if (work->signF == TRUE && work->effectDispF == FALSE) {
        MBModelDispSet(obj->mdlId[0], TRUE);
        work->modelDispF = TRUE;
        work->effectDispF = TRUE;
        StarObjGrowSet(obj);
        StarObjGrowWait(obj);
    }
    _SetFlag(0x10022);
    MBMusPauseFadeOut(0, TRUE, 1000);
    HuPrcSleep(60);
    MBAudFXPlay(0x1F);
    StarObjShrinkIdleSet(obj);
    StarObjShrinkIdleWait(obj);
    MBPlayerMotionSet(playerNo, 7, 0);
    if (teamF) {
        MBPlayerMotionSet(partnerNo, 7, 0);
    }
    time = 0;
    do {
        if (time++ == 27) {
            StarObjShrinkSet(obj);
        }
        if (time == 30) {
            MBStarObjDispFlagSet(work->objNo, FALSE);
        }
        HuPrcVSleep();
    } while (!MBPlayerMotionEndCheck(playerNo));
    if (teamF) {
        while (!MBPlayerMotionEndCheck(partnerNo)) {
            HuPrcVSleep();
        }
    }
    MBPlayerMotIdleSet(playerNo);
    if (teamF) {
        MBPlayerMotIdleSet(partnerNo);
    }
    jingleNo = MBMusJinglePlay(0x5F);
    MBPlayerMotionShiftSet(playerNo, 12, 0.0f, 8.0f, 0);
    CharFXPlay(GwPlayer[playerNo].charNo, 0x1FB);
    omVibrate(playerNo, 20, 7, 3);
    if (teamF) {
        MBPlayerMotionShiftSet(partnerNo, 12, 0.0f, 8.0f, 0);
        CharFXPlay(GwPlayer[partnerNo].charNo, 0x1FB);
        omVibrate(playerNo, 20, 7, 3);
    }
    MBCameraFocusPlayerSet(-1);
    MBCameraFocusModelSet(-1);
    STAR_POS_GET(playerNo, partnerNo, teamF, &playerPos);
    if (focusF) {
        StarViewKey viewKey;
        float weight;
        float deltaZoom;
        float zoom;
        float zoomBase;

        MBCameraSkipSet(FALSE);
        viewKey.zoom = 1600.0f;
        MBCameraRotGet(&viewKey.rot);
        viewKey.rot.x -= 10.0f;
        MBModelPosGet(obj->mdlId[0], &viewKey.pos);
        MBCameraPosViewSet(&playerPos, &viewKey.rot, &StarViewOfs, viewKey.zoom, -1.0f, 102);
        MBCameraMotionWait();
        zoomBase = MBCameraZoomGet();
        for (time = 0; time < 30u; time++) {
            weight = time / 30.0f;
            deltaZoom = (1 + sin(M_PI * (weight * 720.0f) / 180.0)) * 0.5;
            zoom = zoomBase + (-500.0f * deltaZoom);
            MBCameraZoomSet(zoom);
            HuPrcVSleep();
        }
    }
    MBPlayerStarAdd(playerNo, num);
    GwSystem.starTotal = GwSystem.starTotal + num;
    MBMusJingleWait(jingleNo);
    MBPlayerMotionEndWait(playerNo);
    if (teamF) {
        MBPlayerMotionEndWait(playerNo);
    }
    if (focusF) {
        MBCameraMotionWait();
    }
    HuPrcSleep(42);
    _ClearFlag(0x10022);
    if (work->signF == FALSE) {
        StarPlayerKill(playerNo);
    } else if (work->signF == TRUE) {
        StarMasuKill(work->masuId);
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    if (teamF) {
        MBPlayerMotionShiftSet(partnerNo, 1, 0.0f, 8.0f, 0x40000001);
    }
    HuPrcSleep(18);
    StarAddNum = 1;
    MBPlayerCommonMotionKill(playerNo, 12);
    MBPlayerCommonMotionKill(playerNo, 7);
    if (teamF) {
        MBPlayerCommonMotionKill(partnerNo, 12);
        MBPlayerCommonMotionKill(playerNo, 7);
    }
}

void MBStarGetEvent(int playerNo, HuVecF *pos)
{
    MBStarGetMainEvent(playerNo, pos, 1, TRUE, FALSE);
}

void MBStarGetPosEvent(int playerNo, HuVecF *pos)
{
    MBStarGetMainEvent(playerNo, pos, 1, TRUE, TRUE);
}

/* Advances Star animation state and synchronizes its models on each object update. */
static void StarObjUpdate(OMOBJ *obj)
{
    STARWORK *work = obj->data;
    float rotY;

    if (work->killF || MBKillCheck()) {
        if (work->signF == TRUE) {
            MBModelKill(work->signModelId);
        }
        StarObjEffKill(work->effectModelId);
        work->effectModelId = -1;
        work->signF = -1;
        MBModelKill(obj->mdlId[0]);
        obj->mdlId[0] = -1;
        omDelObjEx(HuPrcCurrentGet(), obj);
        StarObj[work->objNo] = NULL;
        return;
    }

    if (!_CheckFlag(0x1000F) && work->signF == TRUE && work->effectDispF == FALSE) {
        BOOL dispF = TRUE;
        int masuId = GwPlayer[GwSystem.turnPlayerNo].masuId;

        if (work->masuId == masuId) {
            dispF = FALSE;
        }
        if (work->autoDispF == FALSE) {
            dispF = FALSE;
        }
        if (dispF) {
            MBModelDispSet(obj->mdlId[0], TRUE);
            work->modelDispF = TRUE;
            work->effectDispF = TRUE;
            StarObjGrowSet(obj);
        }
    }

    switch (work->mode) {
        case STAR_MODE_GROW:
        {
            rotY = work->time++ / 90.0f;

            work->scale.x = MBSinDeg(90.0f * rotY);
            work->scale.y = work->scale.z = work->scale.x;
            if (work->time > 90) {
                work->rot.y = 0.0f;
                work->rotateF = FALSE;
                work->mode = STAR_MODE_IDLE;
                work->time = 0;
                return;
            }
            break;
        }

        case STAR_MODE_IDLE:
            if (work->signF == TRUE) {
                HuVecF pos;

                MBMasuPosGet(work->masuId, &pos);
                work->pos.x = pos.x;
                work->pos.z = pos.z;
            }
            if (work->bobF) {
                work->offset.y = 100.0f * (0.2f * sin(M_PI * (4.0f * work->time) / 180.0));
                work->time++;
                if (work->time > 360.0f) {
                    work->time = work->time - 360.0f;
                }
            }
            break;

        case STAR_MODE_SHRINK_IDLE:
            work->mode = STAR_MODE_SHRINK_IDLE_DONE;
            break;

        case STAR_MODE_SHRINK:
            work->pos.y += -4.0f;
            if (work->pos.y > work->baseY + 80.0f) {
                if (work->rotY < 90) {
                    work->rotY += 2;
                    if (work->rotY > 90) {
                        work->rotY = 90;
                    }
                }
                rotY = work->rotY;
                work->scale.x = sin(M_PI * (rotY + 90.0f) / 180.0);
                if (work->scale.x <= 0.0f) {
                    work->scale.x = 0.001f;
                }
                work->scale.y = work->scale.z = work->scale.x;
            } else {
                work->killF = TRUE;
                MBModelDispSet(obj->mdlId[0], FALSE);
                if (work->signF == TRUE) {
                    MBModelDispSet(work->signModelId, FALSE);
                }
                return;
            }
            break;

        case STAR_MODE_SHRINK_IDLE_DONE:
            break;
    }

    StarObjRotate(work, obj);
    MBModelPosSet(obj->mdlId[0], work->pos.x + work->offset.x,
        work->pos.y + work->offset.y, work->pos.z + work->offset.z);
    MBModelRotSetV(obj->mdlId[0], &work->rot);
    MBModelScaleSetV(obj->mdlId[0], &work->scale);
    if (work->signF == TRUE) {
        MBModelPosSet(work->signModelId, work->pos.x + work->offset.x,
            work->pos.y + work->offset.y,
            work->pos.z + work->offset.z - 10.0f);
        MBModelRotSetV(work->signModelId, &work->rot);
        MBModelScaleSet(work->signModelId, 2.0f * work->scale.x,
            2.0f * work->scale.y, 2.0f * work->scale.z);
    }
}

/* Marks a Star object for removal by its next object-manager update. */
static void StarObjKill(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    work->killF = TRUE;
}

/* Advances the Star's spin, increasing its speed up to 16 degrees per update. */
static void StarObjRotate(STARWORK *work, OMOBJ *obj)
{
    float rotSpeed;

    if (work->rotateF == FALSE) {
        return;
    }
    if (work->rotSpeed < 16.0f) {
        work->rotSpeed += 2.0f;
        if (work->rotSpeed > 16.0f) {
            work->rotSpeed = 16;
        }
    }
    OSs8tof32(&work->rotSpeed, &rotSpeed);
    if (work->mode == STAR_MODE_GROW) {
        work->rot.y = 720.0f * MBSinDeg(work->time);
    } else {
        work->rot.y = MBAngleWrap(work->rot.y + rotSpeed);
    }
}

/* Returns a Star object to its elevated idle pose unless its effect is visible. */
static void StarObjShrinkIdleSet(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    work->mode = STAR_MODE_SHRINK_IDLE;
    if (work->effectDispF == FALSE) {
        MBModelDispSet(obj->mdlId[0], TRUE);
        work->pos.y = 800.0f + work->baseY;
    }
}

/* Starts the Star's growth animation, spin, and particle effect. */
static inline void StarObjGrowSet(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    work->rotateF = TRUE;
    work->rotY = 0;
    work->time = 0;
    work->mode = STAR_MODE_GROW;
    work->modelDispF = TRUE;
    work->offset.y = 0.0f;
    work->effectDispF = TRUE;
    work->autoDispF = TRUE;
    work->bobF = TRUE;
    if (work->signF == TRUE) {
        MBModelDispSet(work->signModelId, TRUE);
    }
}

/* Starts the Star's shrinking animation and resets its spin. */
static void StarObjShrinkSet(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    work->rotateF = TRUE;
    work->rotY = 0;
    work->rotSpeed = 0;
    work->mode = STAR_MODE_SHRINK;
}

/* Waits for a growing Star to reach idle, then allows its final pose to settle. */
static void StarObjGrowWait(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    while (work->mode != STAR_MODE_IDLE) {
        HuPrcVSleep();
    }
    HuPrcSleep(20);
}

/* Waits until the Star's shrink-to-idle animation has finished. */
static void StarObjShrinkIdleWait(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    while (work->mode != STAR_MODE_SHRINK_IDLE_DONE) {
        HuPrcVSleep();
    }
}

/* Creates the Star's particle model and installs its per-frame effect hook. */
static s16 StarObjEffCreate(ANIMDATA *anim)
{
    s16 effId;

    effId = MBEffectCreate(anim, 64);
    MBEffectHookSet(effId, StarObjEffHook);
    Hu3DModelLayerSet(effId, 5);
    return effId;
}

/* Releases a Star particle model when its model ID is valid. */
static void StarObjEffKill(s16 effId)
{
    if (effId >= 0) {
        MBEffectKill(effId);
    }
}

/* Particle-model callback that emits Star glows and animates each particle's fall and fade. */
void StarObjEffHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx)
{
    STARWORK *work = effP->hookData;
    OMOBJ *obj = work->obj;
    GXColor color = { 255, 255, 192, 192 };
    MBEFFECTDATA *dataP;
    HuVecF dir;
    float weight;
    int i;
    int activeNum;

    if (effP->mode == 0) {
        dataP = effP->data;
        effP->blendMode = 1;
        for (i = 0; i < effP->num; i++, dataP++) {
            dataP->vel.y = 0.0f;
            dataP->scale = 0.0f;
            dataP->color = color;
            dataP->time = 0;
            dataP->no = -1;
        }
        effP->mode = 1;
    }

    activeNum = 0;
    dataP = effP->data;
    for (i = 0; i < effP->num; i++, dataP++) {
        if (work->modelDispF || dataP->no >= 0) {
            if (work->effectDispF == FALSE || work->autoDispF == FALSE) {
                dataP->vel.y = 0.0f;
                dataP->scale = 0.0f;
            } else if (dataP->no < 0) {
                dir.x = STAR_RANDF() - STAR_RANDF();
                dir.y = STAR_RANDF() - STAR_RANDF();
                dir.z = STAR_RANDF() - STAR_RANDF();
                PSVECNormalize(&dir, &dir);
                PSVECScale(&dir, &dir, 80.0f * work->scale.x);
                dataP->pos.x = dir.x + work->pos.x;
                dataP->pos.y = dir.y + work->pos.y;
                dataP->pos.z = dir.z + work->pos.z;
                dataP->vel.y = 0.0f;
                dataP->scale = 20.0f + (work->scale.x * (u32)MBRandMod(20));
                dataP->no = 18 + MBRandMod(12);
                dataP->time = 0;
            }

            weight = (float)dataP->time++ / (float)dataP->no;
            dataP->pos.y += 0.016666668f * dataP->vel.y;
            dataP->vel.y += -16.333334f;
            dataP->color.a = 255.0f * (1.0f - weight);
            if (dataP->time > dataP->no) {
                dataP->scale = 0.0f;
                dataP->no = -1;
            }
            activeNum++;
        }
    }
}

/* Moves the Star to the camera view, then replays the Star-space arrival. */
void MBStarMapViewNextEvent(int playerNo)
{
    OMOBJ *obj = NULL;
    STARWORK *work;
    HuVecF starPos;
    HuVecF playerPos;
    HuVecF diff;
    HuVecF cameraOfs;
    char buf[16];
    int winNo;
    s16 masuId;
    int seNo;
    int price;
    int frames;
    float dist;

    if (StarLast5EffectGet() == 4) {
        price = 10;
    } else {
        price = 20;
    }
    MBWipeFadeOut();
    MBMusPauseFadeOut(0, TRUE, 1000);
    HuPrcSleep(30);
    MBCameraOffsetGet(&cameraOfs);
    MBCameraViewWarp(playerNo, 2);
    if (StarMoveHook != NULL) {
        StarMoveHook();
    }
    obj = StarMasuObjGet(StarMasuNext);
    if (obj == NULL) {
        MBWipeFadeIn();
        return;
    }
    work = obj->data;
    work->time = 0;
    masuId = GwPlayer[playerNo].masuId;
    MBMasuPosGet(masuId, &playerPos);
    MBMasuPosGet(StarMasuNext, &starPos);
    MBModelDispSet(obj->mdlId[0], FALSE);
    work->modelDispF = FALSE;
    MBModelDispSet(work->signModelId, FALSE);
    MBPauseHookPush(StarPauseHook);
    MBStatusDispForceSetAll(FALSE);
    PSVECSubtract(&starPos, &playerPos, &diff);
    dist = PSVECMag(&diff);
    if (dist > 3000.0f) {
        frames = 180;
    } else if (dist > 1500.0f) {
        frames = 120;
    } else {
        frames = 120;
    }
    MBWipeFadeIn();
    MBMusPlay(1, 10, 127, 0);
    MBAudFXPlay(0x348);
    if (StarPartyFGet() == 0) {
        winNo = MBWinCreate(1, 0xC0009, 0);
    } else {
        winNo = MBWinCreate(1, 0xC0006, 0);
    }
    MBCameraPosViewSet(NULL, NULL, &cameraOfs, 5000.0f, -1.0f, 30);
    MBCameraMotionWait();
    HuPrcSleep(10);
    MBCameraPosViewSet(&starPos, NULL, &cameraOfs, -1.0f, -1.0f, frames);
    MBCameraMotionWait();
    MBModelDispSet(obj->mdlId[0], TRUE);
    seNo = MBAudFXPlay(0x21);
    MBAudFXPlay(0x22);
    StarObjGrowSet(obj);
    StarObjGrowWait(obj);
    MBWinWait(winNo);
    sprintf(buf, "%d", price);
    winNo = MBWinCreate(1, 0xC0007, 0);
    MBWinInsertMesSet(winNo, buf, 0);
    MBWinWait(winNo);
    MBMusFadeOutSpeed(1, 1000);
    MBAudFXStop(seNo);
    MBWipeFadeOut();
    MBCameraViewWarp(playerNo, 2);
    MBStatusDispForceSet(StarGrpGet(playerNo), FALSE);
    MBStatusDispForceSetAll(TRUE);
    HuPrcSleep(60);
    MBMusBoardPlay();
    MBPauseHookPop(StarPauseHook);
    MBWipeFadeIn();
}

/* Shows the Star-space location to the player at the start of the board. */
void MBStarMapViewEvent(void)
{
    OMOBJ *guideObj = NULL;
    s16 startMasuId;
    int starMasuNum;
    s16 starMasuList[8];
    int i;
    HuVecF startPos;
    HuVecF endPos;
    HuVecF cameraCenter;
    HuVecF cameraRot;
    HuVecF cameraOfs;
    HuVecF diff;
    char buf[16];
    float cameraZoom;
    float dist;
    int frames;
    int partyF;
    int winNo;

    MBCameraOffsetGet(&cameraOfs);
    starMasuNum = MBMasuTypeTblGet(7, starMasuList);
    if (starMasuNum > 0) {
        MBWipeFadeOut();
        MBStarObjModelDispSetAll(TRUE);
        MBMusPauseFadeOut(0, TRUE, 1000);
        HuPrcSleep(90);
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerMotionShiftSet(i, 1, 0.0f, 1.0f, 0x40000001);
        }
        MBCameraZoomSet(3000.0f);
        MBCameraRotSet(325.0f, 0.0f, 0.0f);
        startMasuId = MBMasuMoveFlagFindPath(-1, 0x8000);
        MBMasuPosGet(startMasuId, &startPos);
        MBMasuPosGet(starMasuList[0], &endPos);
        MBStatusDispForceSetAll(FALSE);
        PSVECSubtract(&endPos, &startPos, &diff);
        dist = PSVECMag(&diff);
        if (dist > 3000.0f) {
            frames = 210;
        } else if (dist > 1500.0f) {
            frames = 150;
        } else {
            frames = 120;
        }
        MBMusPlay(1, 10, 127, 0);
        MBWipeFadeIn();
        MBAudFXPlay(0x348);
        partyF = GwSystem.partyF;
        if (partyF == 0) {
            winNo = MBWinCreate(1, 0xC000A, 0);
            MBWinPlayerDisable(winNo, -1);
        } else {
            winNo = MBWinCreate(1, 0xC0008, 0);
            MBWinPlayerDisable(winNo, -1);
        }
        MBWinPause(winNo);
        MBCameraPosViewSet(&endPos, NULL, &cameraOfs, -1.0f, -1.0f, frames);
        MBCameraMotionWait();
        MBWinKill(winNo);
        sprintf(buf, "%d", 20);
        winNo = MBWinCreate(1, 0xC0007, 0);
        MBWinInsertMesSet(winNo, buf, 0);
        MBWinPlayerDisable(winNo, -1);
        MBWinWait(winNo);
        MBWipeFadeOut();
        MBMusFadeOutSpeed(1, 1000);
        HuPrcSleep(60);
        MBStatusDispForceSetAll(TRUE);
        cameraZoom = MBOpeningZoomGet();
        MBOpeningRotGet(&cameraRot);
        MBOpeningPosGet(&cameraCenter);
        MBCameraZoomSet(cameraZoom);
        MBCameraRotSetV(&cameraRot);
        MBCameraPosTargetSetV(&cameraCenter);
        MBMusPauseFadeOut(0, FALSE, 1000);
        MBWipeFadeIn();
    }
}

void MBStarMapViewForceEvent(int playerNo)
{
    MBStarMapViewNextEvent(playerNo);
}

void MBStarNumSet(int num)
{
    StarNum = num;
}

int MBStarNumGet(void)
{
    return StarNum;
}

void MBStarFlagInit(void)
{
    GwSystem.starFlag = 0;
}

void MBStarFlagSet(int no)
{
    GwSystem.starFlag |= (1 << no);
}

void MBStarFlagReset(int no)
{
    GwSystem.starFlag &= ~(1 << no);
}

u8 MBStarFlagGet(void)
{
    return GwSystem.starFlag;
}

void MBStarNextNoSet(s8 nextNo)
{
    GwSystem.starPos = nextNo;
}

void MBStarNoSet(int no)
{
}

int MBStarNoRandGet(void)
{
    return -1;
}

/* Sets one Star-space model, sign, and particle visibility state. */
void MBStarMasuDispSet(int masuId, BOOL dispF)
{
    int objNo = StarMasuNoGet(masuId);

    if (objNo >= 0) {
        STARWORK *work;
        OMOBJ *obj;

        obj = StarObj[objNo];
        if (obj) {
            MBModelDispSet(obj->mdlId[0], dispF);
            work = obj->data;
            work->modelDispF = dispF;
            work->effectDispF = dispF;
            if (work->signF == TRUE) {
                MBModelDispSet(work->signModelId, dispF);
            }
        }
    }
}

/* Sets model, sign, and particle visibility for every created Star object. */
void MBStarDispSetAll(BOOL dispF)
{
    int i;
    STARWORK *work;
    OMOBJ *obj;

    for (i = 0; i < STAR_OBJ_MAX; i++) {
        obj = StarObj[i];
        if (obj) {
            MBModelDispSet(obj->mdlId[0], dispF);
            work = obj->data;
            work->modelDispF = dispF;
            work->effectDispF = dispF;
            if (work->signF == TRUE) {
                MBModelDispSet(work->signModelId, dispF);
            }
        }
    }
}

/* Sets all Star visibility flags, including the particle hook's automatic-emission gate. */
void MBStarObjModelDispSetAll(BOOL dispF)
{
    int i;

    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (StarObj[i]) {
            STARWORK *work = StarObj[i]->data;

            work->autoDispF = dispF;
        }
        {
            STARWORK *work;
            OMOBJ *obj;

            obj = StarObj[i];
            if (obj) {
                MBModelDispSet(obj->mdlId[0], dispF);
                work = obj->data;
                work->modelDispF = dispF;
                work->effectDispF = dispF;
                if (work->signF == TRUE) {
                    MBModelDispSet(work->signModelId, dispF);
                }
            }
        }
    }
}

/* Enables or disables the idle bobbing of every Star object, stopping at the first empty slot. */
void MBStarIdDispSetAll(BOOL dispF)
{
    int i;
    OMOBJ *obj;
    STARWORK *work;

    for (i = 0; i < STAR_OBJ_MAX; i++) {
        obj = StarObj[i];
        if (!obj) {
            break;
        }
        work = obj->data;
        work->bobF = dispF;
    }
}

/* Enables or disables the idle bobbing of the Star on one board space. */
void MBStarIdDispSet(int masuId, BOOL dispF)
{
    int i;
    STARWORK *work;

    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (StarObj[i]) {
            work = StarObj[i]->data;
            if ((s16)masuId == work->masuId) {
                work->bobF = dispF;
                break;
            }
        }
    }
}

/* Finds the object-table slot of the Star on a board space, or -1 if absent. */
int MBStarIdFind(int masuId)
{
    int i;
    STARWORK *work;

    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (StarObj[i]) {
            work = StarObj[i]->data;
            if (work->masuId == (s16)masuId) {
                return i;
            }
        }
    }
    return -1;
}

/* Runs the Star-space event for the current player after landing. */
static void StarMain(void)
{
    int guideNo = MBGuideNoGet();
    int price;
    int speakerNo;
    int playerNo;
    int partnerNo;
    int playerNum;
    int seNo;
    int i;
    int masuId;
    int choice;
    int winNo;
    OMOBJ *obj;
    STARWORK *work;
    HuVecF masuPos;
    HuVecF cameraOfs;
    char buf[16];
    int playerList[2];

    if (StarLast5EffectGet() == 4) {
        price = 10;
    } else {
        price = 20;
    }
    MBCameraOffsetGet(&cameraOfs);
    StarGuideObj = NULL;
    speakerNo = 0;
    playerNo = GwSystem.turnPlayerNo;
    partnerNo = (s16)MBPlayerOtherGet(playerNo);
    if (partnerNo >= 0) {
        playerNum = 2;
    } else {
        playerNum = 1;
    }
    playerList[0] = playerNo;
    playerList[1] = partnerNo;
    seNo = MBAudFXPlay(0x1E);
    MBPlayerStopWait(playerNo);
    for (i = 0; i < playerNum; i++) {
        MBPlayerMotIdleSet(playerList[i]);
        MBPlayerRotateStart(playerList[i], 0, 15);
    }
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBTamagoEnableSet(FALSE);
    MBStatusDispSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MBStatusDispFocusSet(StarGrpGet(playerNo), TRUE);
    while (!MBStatusMoveCheck(StarGrpGet(playerNo))) {
        HuPrcVSleep();
    }
    masuId = GwPlayer[playerNo].masuId;
    obj = StarMasuObjGet(masuId);
    work = obj->data;
    if (work->effectDispF == FALSE) {
        MBModelDispSet(obj->mdlId[0], TRUE);
        StarObjGrowSet(obj);
        StarObjGrowWait(obj);
    }
    if (MBPlayerStarGet(playerNo) >= 999) {
        MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
        MBPlayerMotionShiftSet(playerNo, 10, 0.0f, 8.0f, 0);
        MBAudFXPlay(0x349);
        winNo = MBWinCreate(1, 0xC0005, speakerNo);
        MBWinWait(winNo);
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        MBStatusDispFocusSet(StarGrpGet(playerNo), FALSE);
        while (!MBStatusMoveCheck(StarGrpGet(playerNo))) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(TRUE);
        goto end;
    }
    if (MBPlayerCoinGet(playerNo) < price) {
        MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
        MBPlayerMotionShiftSet(playerNo, 10, 0.0f, 8.0f, 0);
        MBAudFXPlay(0x349);
        sprintf(buf, "%d", price);
        winNo = MBWinCreate(1, 0xC0002, speakerNo);
        MBWinInsertMesSet(winNo, buf, 0);
        MBWinWait(winNo);
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        MBStatusDispFocusSet(StarGrpGet(playerNo), FALSE);
        while (!MBStatusMoveCheck(StarGrpGet(playerNo))) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(TRUE);
        goto end;
    }
    MBAudFXPlay(0x347);
    winNo = MBWinCreate(1, 0xC0000, speakerNo);
    MBWinInsertMesSet(winNo, (void *)MBPlayerNameMesGet(playerNo), 0);
    MBWinWait(winNo);
    sprintf(buf, "%d", price);
    winNo = MBWinCreateChoice(2, 0xC0001, speakerNo, 0);
    MBWinInsertMesSet(winNo, buf, 0);
    if (GwPlayer[playerNo].comF) {
        if (MBPlayerCoinGet(playerNo) >= price) {
            MBComChoiceUpSet();
        } else {
            MBComChoiceDownSet();
        }
    }
    MBWinWait(winNo);
    choice = MBWinChoiceGet(winNo);
    if (choice == -1) {
        MBAudFXPlay(0x349);
        winNo = MBWinCreate(1, 0xC0004, speakerNo);
        MBWinWait(winNo);
        MBStatusDispFocusSet(StarGrpGet(playerNo), FALSE);
        while (!MBStatusMoveCheck(StarGrpGet(playerNo))) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(TRUE);
        goto end;
    }
    switch (choice) {
        case 0:
            if (MBPlayerCoinGet(playerNo) < price) {
                MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
                MBPlayerMotionShiftSet(playerNo, 10, 0.0f, 8.0f, 0);
                MBAudFXPlay(0x349);
                sprintf(buf, "%d", price);
                winNo = MBWinCreate(1, 0xC0002, speakerNo);
                MBWinInsertMesSet(winNo, buf, 0);
                MBWinWait(winNo);
                MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
                MBStatusDispFocusSet(StarGrpGet(playerNo), FALSE);
                while (!MBStatusMoveCheck(StarGrpGet(playerNo))) {
                    HuPrcVSleep();
                }
                MBStatusDispSetAll(TRUE);
                goto end;
            }
            goto starBuy;

        case 1:
            MBAudFXPlay(0x349);
            winNo = MBWinCreate(1, 0xC0004, speakerNo);
            MBWinWait(winNo);
            MBStatusDispFocusSet(StarGrpGet(playerNo), FALSE);
            while (!MBStatusMoveCheck(StarGrpGet(playerNo))) {
                HuPrcVSleep();
            }
            MBStatusDispSetAll(TRUE);
            goto end;

        default:
starBuy:
            winNo = MBWinCreate(1, 0xC0003, speakerNo);
            MBWinWait(winNo);
            MBCoinAddProcExec(0, playerNo, -price, -price, 0, 0, 0, 0);
            if (seNo != -1) {
                MBAudFXStop(seNo);
            }
            seNo = -1;
            masuId = GwPlayer[playerNo].masuId;
            MBMasuPosGet(masuId, &masuPos);
            _SetFlag(0x1001C);
            if (!GWTeamFGet()) {
                MBStarGetMainEvent(playerNo, NULL, 1, TRUE, FALSE);
            } else {
                MBStarGetMainEvent(playerNo, NULL, 1, TRUE, TRUE);
            }
            MBStarMapViewNextEvent(playerNo);
            StarGuideF = TRUE;
            break;
    }

end:
    if (seNo != -1) {
        MBAudFXStop(seNo);
    }
    seNo = -1;
    _ClearFlag(0x1001C);
    MBTamagoEnableSet(TRUE);
}

/* Pause hook; the Star-space event has nothing to restore. */
static void StarPauseHook(BOOL pauseF)
{
}

/* Material hook supplies the Star model's lighting and TEV stages during drawing. */
static void StarMatHook(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    GXColor colorNew = { 255, 255, 255, 255 };
    HuVecF lightDir;
    int tevStageNum;
    int texGenNum;
    GXColor color;
    HuVecF pos;
    HuVecF dir;

    lightDir = StarLightDir;
    Hu3DGLightParamGet(0, &pos, &dir, &color);
    Hu3DGlobalLight[0].color = colorNew;
    Hu3DGlobalLight[0].dir = lightDir;
    MBStarLightSet(drawObj, material, &tevStageNum, &texGenNum);
    Hu3DGLightColorSet(0, color.r, color.g, color.b, color.a);
    Hu3DGLightPosSetV(0, &pos, &dir);
}

void MBZtarObjInit(void)
{
    memset(ZtarObj, 0, sizeof(ZtarObj));
}

void MBZtarObjClose(void)
{
    int i;

    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (ZtarObj[i]) {
            ZtarObjKill(ZtarObj[i]);
            ZtarObj[i] = NULL;
        }
    }
}

int MBZtarObjCreate(void)
{
    int objNo;
    OMOBJ *obj;
    STARWORK *work;

    objNo = ZtarObjCreate(NULL);
    obj = ZtarObj[objNo];
    work = obj->data;
    work->masuId = work->playerNo = -1;
    work->signF = 2;
    return objNo;
}

void MBZtarObjPosSet(int objNo, float x, float y, float z)
{
    OMOBJ *obj = ZtarObj[objNo];
    STARWORK *work = obj->data;

    work->pos.x = x;
    work->pos.y = y;
    work->pos.z = z;
}

void MBZtarObjPosSetV(int objNo, const HuVecF *pos)
{
    MBZtarObjPosSet(objNo, pos->x, pos->y, pos->z);
}

void MBZtarObjRotSet(int objNo, float x, float y, float z)
{
    OMOBJ *obj = ZtarObj[objNo];
    STARWORK *work = obj->data;

    work->rot.x = x;
    work->rot.y = y;
    work->rot.z = z;
}

void MBZtarObjRotSetV(int objNo, const HuVecF *rot)
{
    MBZtarObjRotSet(objNo, rot->x, rot->y, rot->z);
}

void MBZtarObjScaleSet(int objNo, float x, float y, float z)
{
    OMOBJ *obj = ZtarObj[objNo];
    STARWORK *work = obj->data;

    work->scale.x = x;
    work->scale.y = y;
    work->scale.z = z;
}

void MBZtarObjScaleSetV(int objNo, const HuVecF *scale)
{
    MBZtarObjScaleSet(objNo, scale->x, scale->y, scale->z);
}

void MBZtarObjPosGet(int objNo, HuVecF *pos)
{
    OMOBJ *obj = ZtarObj[objNo];
    STARWORK *work = obj->data;

    *pos = work->pos;
}

void MBZtarObjRotGet(int objNo, HuVecF *rot)
{
    OMOBJ *obj = ZtarObj[objNo];
    STARWORK *work = obj->data;

    *rot = work->rot;
}

void MBZtarObjScaleGet(int objNo, HuVecF *scale)
{
    OMOBJ *obj = ZtarObj[objNo];
    STARWORK *work = obj->data;

    *scale = work->scale;
}

void MBZtarObjKill(int objNo)
{
    ZtarObjKill(ZtarObj[objNo]);
}

void MBZtarObjDispSet(int objNo, BOOL dispF)
{
    OMOBJ *obj = ZtarObj[objNo];
    STARWORK *work;

    MBModelDispSet(obj->mdlId[0], dispF);
    work = obj->data;
    work->modelDispF = dispF;
    work->effectDispF = dispF;
}

/* Allocates a Ztar model and particle system in the first free object-table slot. */
static int ZtarObjCreate(HuVecF *pos)
{
    int i;

    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (!ZtarObj[i]) {
            OMOBJ *obj;
            STARWORK *work;
            int modelId;
            HU3D_MODEL *modelP;
            HSF_DATA *hsf;
            HSF_MATERIAL *material;
            MBEFFECT *effP;
            int j;

            obj = omAddObjEx(MBObjMan, 257, 1, 0, -1, ZtarObjUpdate);
            ZtarObj[i] = obj;
            work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(STARWORK), 0x10000000);
            obj->data = work;
            memset(work, 0, sizeof(STARWORK));
            work->obj = obj;
            obj->mdlId[0] = MBModelCreate(0x110020, NULL, TRUE);
            modelId = MBModelIDGet(obj->mdlId[0]);
            modelP = &Hu3DData[modelId];
            hsf = modelP->hsf;
            material = hsf->material;
            modelP->hiliteIdx = 0;
            Hu3DModelMatHookSet(modelId, StarMatHook);
            for (j = 0; j < hsf->materialNum; j++, material++) {
                material->flags |= (1 << 13);
            }
            MBModelRotSet(obj->mdlId[0], -90.0f, 0.0f, 0.0f);
            MBModelZWriteOffSet(obj->mdlId[0], FALSE);
            MBModelLayerSet(obj->mdlId[0], 3);
            work->objNo = i;
            work->mode = STAR_MODE_IDLE;
            work->effectModelId = StarObjEffCreate(StarEffAnim1);
            effP = StarEffDataGet(work->effectModelId);
            effP->hookData = work;
            work->modelDispF = TRUE;
            work->time = 0;
            work->effectDispF = TRUE;
            work->offset.x = work->offset.y = work->offset.z = 0.0f;
            work->rot.x = work->rot.y = work->rot.z = 0.0f;
            work->scale.x = work->scale.y = work->scale.z = 1.0f;
            omSetStatBit(obj, (1 << 8));
            return i;
        }
    }
    return -1;
}

void MBZtarObjDispFlagSet(int objNo, BOOL dispF)
{
    OMOBJ *obj = ZtarObj[objNo];
    STARWORK *work = obj->data;

    work->modelDispF = dispF;
}

/* Creates a Ztar attached to a board space and records its raised display position. */
static inline int ZtarMasuCreate(int masuId, HuVecF *pos)
{
    int objNo;
    OMOBJ *obj;
    STARWORK *work;

    objNo = ZtarObjCreate(pos);
    obj = ZtarObj[objNo];
    work = obj->data;
    work->masuId = masuId;
    work->playerNo = -1;
    work->signF = TRUE;
    work->baseY = pos->y - 300.0f;
    work->pos = *pos;
    return objNo;
}

/* Replaces the selected Star space with a Ztar. */
void MBZtarMasuNextSet(int masuId)
{
    HuVecF pos;
    int objNo;
    OMOBJ *obj;

    MBMasuTypeSet(masuId, 10);
    MBMasuPosGet(masuId, &pos);
    pos.y += 300.0f;
    objNo = ZtarMasuCreate(masuId, &pos);
    obj = ZtarObj[objNo];
    MBMasuCapsuleSet(masuId, -1);
    ZtarMasuNext = masuId;
}

/* Creates a player-attached Ztar for the player's penalty animation. */
static inline int ZtarPlayerCreate(int playerNo, HuVecF *pos)
{
    int objNo;
    OMOBJ *obj;
    STARWORK *work;

    objNo = ZtarObjCreate(pos);
    obj = ZtarObj[objNo];
    work = obj->data;
    work->playerNo = playerNo;
    work->masuId = -1;
    work->signF = FALSE;
    work->baseY = pos->y - 300.0f;
    work->pos = *pos;
    return objNo;
}

/* Raises a Ztar above a player, plays its entrance, then runs the Ztar penalty. */
void MBZtarGetEvent(int playerNo)
{
    HuVecF pos;
    int objNo;
    OMOBJ *obj;
    STARWORK *work;

    MBPlayerPosGet(playerNo, &pos);
    pos.y += 300.0f;
    objNo = ZtarPlayerCreate(playerNo, &pos);
    obj = ZtarObj[objNo];
    work = obj->data;
    ZtarObjGrowSet(obj);
    ZtarObjGrowWait(obj);
    MBZtarGetMainEvent(playerNo, NULL, -1, TRUE);
}

/* Finds the object slot for a Ztar attached to the given board space. */
static inline int ZtarMasuNoGet(int masuId)
{
    int i;
    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (ZtarObj[i]) {
            STARWORK *work = ZtarObj[i]->data;
            if (work->masuId == masuId) {
                return i;
            }
        }
    }
    return -1;
}

/* Returns the active Ztar object attached to a board space, if any. */
static inline OMOBJ *ZtarMasuObjGet(int masuId)
{
    int objNo = ZtarMasuNoGet(masuId);
    if (objNo >= 0) {
        return ZtarObj[objNo];
    }
    return NULL;
}

/* Finds the object slot for a Ztar attached to the given player. */
static inline int ZtarPlayerNoGet(int playerNo)
{
    int i;
    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (ZtarObj[i]) {
            STARWORK *work = ZtarObj[i]->data;
            if (work->playerNo == playerNo) {
                return i;
            }
        }
    }
    return -1;
}

/* Returns the active Ztar object attached to a player, if any. */
static inline OMOBJ *ZtarPlayerObjGet(int playerNo)
{
    int objNo = ZtarPlayerNoGet(playerNo);
    if (objNo >= 0) {
        return ZtarObj[objNo];
    }
    return NULL;
}

/* Marks the first Ztar attached to a player for removal. */
static inline void ZtarPlayerKill(int playerNo)
{
    int i;
    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (ZtarObj[i]) {
            STARWORK *work = ZtarObj[i]->data;
            if (playerNo == work->playerNo) {
                ZtarObjKill(ZtarObj[i]);
                break;
            }
        }
    }
}

/* Marks the first Ztar attached to a board space for removal. */
static inline void ZtarMasuKill(int masuId)
{
    int i;
    for (i = 0; i < STAR_OBJ_MAX; i++) {
        if (ZtarObj[i]) {
            STARWORK *work = ZtarObj[i]->data;
            if (masuId == work->masuId) {
                ZtarObjKill(ZtarObj[i]);
                break;
            }
        }
    }
}

/* Runs the Ztar penalty: animate the capsule away, then remove Stars or coins. */
void MBZtarGetMainEvent(int playerNo, HuVecF *pos, int num, BOOL focusF)
{
    int time;
    OMOBJ *obj;
    STARWORK *work;
    int objNo;
    int masuId;
    int no;
    int seNo;
    int i;
    HuVecF playerPos;

    masuId = GwPlayer[playerNo].masuId;
    seNo = -1;
    _SetFlag(0x10022);
    MBMusFadeOutSpeed(0, 1000);
    if (pos == NULL) {
        obj = ZtarMasuObjGet(masuId);
        if (obj == NULL) {
            obj = ZtarPlayerObjGet(playerNo);
        }
        work = obj->data;
        no = work->no;
    } else {
        /* This passes &pos (a pointer-to-pointer), not pos, so ZtarPlayerCreate reads the argument
         * spill slots as vector coordinates. */
        objNo = ZtarPlayerCreate(playerNo, (HuVecF *)&pos);
        obj = ZtarObj[objNo];
        work = obj->data;
        MBPlayerPosGet(playerNo, &playerPos);
        work->baseY = playerPos.y;
        no = -1;
        HuPrcVSleep();
    }
    MBPlayerCommonMotionCreate(playerNo, 13);
    ZtarObjShrinkIdleSet(obj);
    ZtarObjShrinkIdleWait(obj);
    time = 0;
    do {
        if (time++ == 27) {
            ZtarObjShrinkSet(obj);
        }
        if (time == 30) {
            MBZtarObjDispFlagSet(work->objNo, FALSE);
        }
        HuPrcVSleep();
    } while (time < 60);
    MBPlayerMotIdleSet(playerNo);
    omVibrate(playerNo, 20, 7, 3);
    MBPlayerMotionShiftSet(playerNo, 10, 0.0f, 8.0f, 0);
    MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
    if (MBPlayerStarGet(playerNo) >= 1) {
        MBCoinAddProcExec(1, playerNo, num, num, 1, 1, 1, 1);
        GwSystem.starTotal = GwSystem.starTotal + num;
    } else {
        int coin = MBPlayerCoinGet(playerNo);

        if (coin >= 0) {
            MBCoinAddProcExec(0, playerNo, -20, -20, 1, 1, 1, 1);
        } else if (coin > 0) {
            MBCoinAddProcExec(0, playerNo, -coin, -coin, 1, 1, 1, 1);
        }
    }
    MBPlayerMotionEndWait(playerNo);
    _ClearFlag(0x10022);
    if (work->signF == FALSE) {
        ZtarPlayerKill(playerNo);
    } else if (work->signF == TRUE) {
        ZtarMasuKill(GwPlayer[playerNo].masuId);
    }
    HuPrcSleep(18);
    MBPlayerCommonMotionKill(playerNo, 13);
}

/* Object-manager callback that animates, positions, and eventually removes a Ztar. */
static void ZtarObjUpdate(OMOBJ *obj)
{
    STARWORK *work = obj->data;
    float rotY;

    if (work->killF || MBKillCheck()) {
        StarObjEffKill(work->effectModelId);
        work->effectModelId = -1;
        work->signF = -1;
        MBModelKill(obj->mdlId[0]);
        obj->mdlId[0] = -1;
        omDelObjEx(HuPrcCurrentGet(), obj);
        ZtarObj[work->objNo] = NULL;
        return;
    }

    switch (work->mode) {
        case STAR_MODE_GROW:
        {
            rotY = work->time++ / 90.0f;

            work->scale.x = MBSinDeg(90.0f * rotY);
            work->scale.y = work->scale.z = work->scale.x;
            if (work->time > 90) {
                work->rot.y = 0.0f;
                work->rotateF = FALSE;
                work->mode = STAR_MODE_IDLE;
                work->time = 0;
                return;
            }
            break;
        }

        case STAR_MODE_IDLE:
            if (work->signF == TRUE) {
                HuVecF pos;

                MBMasuPosGet(work->masuId, &pos);
                work->pos.x = pos.x;
                work->pos.z = pos.z;
            }
            work->offset.y = 100.0f * (0.2f * sin(M_PI * (4.0f * work->time) / 180.0));
            work->time++;
            break;

        case STAR_MODE_SHRINK_IDLE:
            work->mode = STAR_MODE_SHRINK_IDLE_DONE;
            break;

        case STAR_MODE_SHRINK:
            work->pos.y += -4.0f;
            if (work->pos.y > work->baseY + 80.0f) {
                if (work->rotY < 90) {
                    work->rotY += 2;
                    if (work->rotY > 90) {
                        work->rotY = 90;
                    }
                }
                rotY = work->rotY;
                work->scale.x = sin(M_PI * (rotY + 90.0f) / 180.0);
                if (work->scale.x <= 0.0f) {
                    work->scale.x = 0.001f;
                }
                work->scale.y = work->scale.z = work->scale.x;
            } else {
                work->killF = TRUE;
                MBModelDispSet(obj->mdlId[0], FALSE);
                return;
            }
            break;

        case STAR_MODE_SHRINK_IDLE_DONE:
            break;
    }

    ZtarObjRotate(work, obj);
    MBModelPosSet(obj->mdlId[0], work->pos.x + work->offset.x,
        work->pos.y + work->offset.y, work->pos.z + work->offset.z);
    MBModelRotSetV(obj->mdlId[0], &work->rot);
    MBModelScaleSetV(obj->mdlId[0], &work->scale);
}

/* Marks a Ztar object for removal by its next object-manager update. */
static void ZtarObjKill(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    work->killF = TRUE;
}

/* Advances a Ztar's spin while its grow or shrink animation is active. */
static void ZtarObjRotate(STARWORK *work, OMOBJ *obj)
{
    float rotSpeed;

    if (work->rotateF == FALSE) {
        return;
    }
    if (work->rotSpeed < 16.0f) {
        work->rotSpeed += 2.0f;
        if (work->rotSpeed > 16.0f) {
            work->rotSpeed = 16;
        }
    }
    OSs8tof32(&work->rotSpeed, &rotSpeed);
    if (work->mode == STAR_MODE_GROW) {
        work->rot.y = 720.0f * MBSinDeg(work->time);
    } else {
        work->rot.y = MBAngleWrap(work->rot.y + rotSpeed);
    }
}

/* Starts the Ztar's shrink-to-idle transition, restoring its model if hidden. */
static void ZtarObjShrinkIdleSet(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    work->mode = STAR_MODE_SHRINK_IDLE;
    if (work->effectDispF == FALSE) {
        MBModelDispSet(obj->mdlId[0], TRUE);
        work->pos.y = 800.0f + work->baseY;
    }
}

/* Starts the Ztar entrance animation. */
static void ZtarObjGrowSet(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    work->rotateF = TRUE;
    work->rotY = 0;
    work->time = 0;
    work->mode = STAR_MODE_GROW;
    work->modelDispF = TRUE;
    work->offset.y = 0.0f;
}

/* Starts the Ztar's downward shrinking animation and resets its spin. */
static void ZtarObjShrinkSet(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    work->rotateF = TRUE;
    work->rotY = 0;
    work->rotSpeed = 0;
    work->mode = STAR_MODE_SHRINK;
}

/* Waits for the Ztar entrance animation to reach idle, then lets it settle. */
static void ZtarObjGrowWait(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    while (work->mode != STAR_MODE_IDLE) {
        HuPrcVSleep();
    }
    HuPrcSleep(20);
}

/* Waits until the Ztar's shrink-to-idle transition has completed. */
static void ZtarObjShrinkIdleWait(OMOBJ *obj)
{
    STARWORK *work = obj->data;

    while (work->mode != STAR_MODE_SHRINK_IDLE_DONE) {
        HuPrcVSleep();
    }
}
