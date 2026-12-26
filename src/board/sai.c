/* Board dice ("sai") rolls, dice effects, floating result numbers and the NPC coin number. */
#include "dolphin.h"
#include "game/audio.h"
#include "string.h"

#include "game/board/effect.h"
#include "game/board/model.h"
#include "game/board/sai.h"
#include "game/board/window.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "humath.h"

void OSReport(const char *fmt, ...);
double sin(double x);
double cos(double x);
double fmod(double x, double y);
#define M_PI 3.141592653589793

/* Board engine functions defined in other units (no shared board headers exist yet). */
typedef struct MBCamera_s {
    /* 0x00 */ u8 unk00[0x2C];
    /* 0x2C */ HuVecF eye;
    /* 0x38 */ u8 unk38[0x5C - 0x38];
    /* 0x5C */ HuVecF rot;
} MBCAMERA;

extern HUPROCESS *MBMainProc;
extern OMOBJMAN *MBObjMan;
extern int MBPlayerNum;

MBCAMERA *MBCameraGet(void);
BOOL MBKillCheck(void);
BOOL MBPauseProcCheck(void);
BOOL MBPauseFlagCheck(void);
int MBBoardDataNumGet(int dataNum);
void *MBDataRead(int dataNum, int heap);
int MBAudFXPlay(int seNo);
int MBAudFXPosPlay(int seNo, HuVecF *pos);
void MBAudFXStop(int seNo);
void MBPlayerPosGet(int playerNo, HuVecF *pos);
int MBPlayerGrpFind(int playerNo);
int MBPlayerGrpFindOpp(int playerNo);
int MBPlayerGrpPlayerGet(int playerNo);
int MBPlayerGrpPlayerGetOther(int playerNo);
BOOL MBPlayerMoveFlagCheck(int playerNo);
BOOL MBPlayerMoveFlagTeamCheck(int playerNo);
int MBPlayerCapsuleNumGet(int playerNo);
int MBPlayerCapsuleUseGet(void);
void MBPlayerSaiMotExec(int playerNo);
u32 MBRandMod(u32 max);
#define SAI_RANDF() ((float)MBRandMod(0x10000000) * (1.0f / 268435456.0f))
float MBSinDeg(float deg);
u16 MBPadBtnDown(int playerNo);
BOOL MBPadBtnADownOther(int playerNo);
int MBPadStkTypeGet(int playerNo);
void MBModelBiriQCreate(int modelId);
void MBModelBiriQColorSet(int modelId, int type, float tpLvl, GXColor *color);
void MB3DtoPosNorm(HuVecF *src, int camNo, HuVecF *dst);
int MBCoinMdlCreate(int digit, int color);
void MBCoinMdlLayerSet(int modelId, int layer);
void MBCoinMdlDispSet(int modelId, BOOL dispF);
void MBCoinMdlPosSet(int modelId, float x, float y, float z);
void MBCoinMdlRotSet(int modelId, float x, float y, float z);
void MBCoinMdlScaleSet(int modelId, float x, float y, float z);
void MBCoinMdlNumDec(int modelId);
int MBCoinAddExec(int mode, int grp, int coinMin, int coinMax, int a, int b, int c, int d,
    int e, int f);
void MBCameraRotGet(HuVecF *rot);
void MBMusPauseFadeOut(int stream, BOOL fadeF, int time);
int MBMusJinglePlay(int jingleNo);
void MBMusJingleWait(int jingleId);
void MBMusBoardPlay(void);
int MBGuideSpeakerNoGet(void);
void mtxRot(Mtx mtx, float x, float y, float z);

#define MESS_BOARD_OPE 0xB
#define MESSNUM(group, no) (((group) << 16) | (no))
#define DATANUM(dir, no) (((dir) << 16) | (no))

#define SAI_EFF_PUFF_MAX 50
#define SAI_EFF_TRI_MAX 20
#define SAI_NUM_MAX 6 /* Result number slots per player (own dice plus a team partner's). */
#define SAI_VALUENUM_MAX 11
#define SAI_PLAYERNUM 9

typedef struct SaiEff_s {
    /* 0x00 */ HuVecF rot; /* Rotation angles in degrees for the puff or triangle effect. */
    /* 0x0C */ float radius; /* Effect radius in world units. */
    /* 0x10 */ HuVecF scale; /* Per-axis effect scale. */
} SAI_EFF;

typedef struct SaiWork_s SAI_WORK;

struct SaiWork_s {
    /* 0x00 */ s8 playerNo; /* Player index, or SAI_PLAYERNO_NULL for a roll without a player. */
    /* 0x01 */ s8 diceType; /* Dice style; selects the model and value range. */
    /* 0x02 */ s8 max; /* Number of dice rolled (summed with the team partner's on a match). */
    /* 0x03 */ s8 no; /* Index of the current die. */
    /* 0x04 */ s8 valueNum; /* Entries in valueTbl. */
    /* 0x05 */ s8 color;
    /* 0x06 */ u8 padWinF : 1; /* Show the button help window for each die. */
    /* 0x06 */ u8 regularF : 1; /* Y/X/B shortcuts are allowed for this roll. */
    /* 0x06 */ u8 cancelF : 1; /* The roll ended with a shortcut instead of a result. */
    /* 0x06 */ u8 doneF : 1; /* All dice finished; the team partner waits on this. */
    /* 0x06 */ u8 leadF : 1; /* This roll is the left one of a team pair. */
    /* 0x06 */ u8 linkF : 1; /* Team effects use the pair's shared position. */
    /* 0x08 */ HuVecF pos; /* World position where the dice are shown. */
    /* 0x14 */ s8 valueTbl[SAI_VALUENUM_MAX]; /* Allowed face animation indices. */
    /* 0x1F */ s8 tutorialVal[SAI_NUM_MAX]; /* Forced face values, -1 for none. */
    /* 0x25 */ s8 result[SAI_NUM_MAX]; /* Resolved value of each die. */
    /* 0x2C */ int padTime; /* Frames spent waiting for the stop input. */
    /* 0x30 */ int curResult; /* Result of the die just hit. */
    /* 0x34 */ int helpWinId;
    /* 0x38 */ OMOBJ *obj; /* Current die object, NULL once removed. */
    /* 0x3C */ SAI_EFF *eff; /* Puff and triangle effect state. */
    /* 0x40 */ void *dlBuf; /* Display list for the puff quad. */
    /* 0x44 */ u32 dlSize;
    /* 0x48 */ ANIMDATA *animEffPuff;
    /* 0x4C */ ANIMDATA *animEffTri;
    /* 0x50 */ int puffTime;
    /* 0x54 */ int triTime;
    /* 0x58 */ SAI_BLOCK_DATA *data; /* Block die description (type 18 only). */
    /* 0x5C */ SAI_WORK *opp; /* Team partner's roll. */
};

typedef struct SaiObjWork_s {
    u8 killF : 1;
    u8 lockF : 1; /* Die face is locked in place. */
    u8 fadeF : 1; /* Keep the die after its hit animation so it can fade later. */
    u8 mode : 3; /* 0 appear, 1 spin, 2 hit, 3 vanish. */
    u8 no : 2; /* Index of this die in the roll. */
    s16 faceChangeTimer;
    s16 time;
    s16 maxTime;
    s16 valueNo; /* Index into the allowed face table. */
    int seNo; /* Rolling sound handle, -1 once stopped. */
} SAI_OBJ_WORK;

typedef struct SaiFadeWork_s {
    u8 killF : 1;
    u8 fadeF : 1;
    s16 playerNo;
    u16 time;
    u16 phase;
} SAI_FADE_WORK;

typedef struct SaiNumWork_s {
    u8 killF : 1;
    u8 rotF : 1; /* Return straight to the start x/z and glow instead of arcing. */
    u8 updateF : 1; /* Animation still running. */
    u8 digitCount : 2;
    u8 bendF : 1; /* Keep alternating bend phases. */
    u8 playerNo : 3;
    s8 value;
    u8 color;
    s16 bendMode;
    s16 time;
    s16 maxTime;
} SAI_NUM_WORK;

typedef struct SaiSNpcNumWork_s {
    u8 killF : 1;
    u8 dispF : 1;
    u8 unusedFlag : 1;
    u8 value;
} SAI_SNPC_NUM_WORK;

typedef struct SaiNumVtx_s {
    HuVecF pos; /* Vertex position in model space. */
    float weight; /* Bend weight: 0 at the mesh bottom, 1 at the top. */
} SAI_NUM_VTX;

/* Team play flag read as a signed int. */
static inline s32 SaiTagFGet(void)
{
    s32 tagF = GwSystem.tagF;

    return tagF;
}

/* Copies a vector with one double and one float move. */
static inline void SaiVecCopy(register const HuVecF *src, register HuVecF *dst)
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

#define SAI_OBJ_WORK_GET(obj) ((SAI_OBJ_WORK *)&(obj)->work[0])
#define SAI_FADE_WORK_GET(obj) ((SAI_FADE_WORK *)&(obj)->work[0])
#define SAI_NUM_WORK_GET(obj) ((SAI_NUM_WORK *)&(obj)->work[0])
#define SAI_SNPC_NUM_WORK_GET(obj) ((SAI_SNPC_NUM_WORK *)&(obj)->work[0])

/* GwPlayer field not named in gamework.h: capsule slot in use, -1 for none. */

static void SaiExec(int playerNo, int diceType, s8 *valueTbl, int *tutorialVal, BOOL padWinF,
    BOOL waitF, HuVecF *pos, int color, SAI_BLOCK_DATA *data);
static SAI_WORK *SaiWorkGet(int playerNo);
static void SaiProcMain(void);
static void SaiProcDestroy(void);
static int SaiBlockExec(SAI_WORK *work);
static int SaiHelpWinCreate(SAI_WORK *work);
static void SaiObjCreate(SAI_WORK *work);
static void SaiObjUpdate(OMOBJ *obj);
static void SaiObjKillSet(OMOBJ *obj);
static void SaiObjFadeExec(OMOBJ *obj);
static void SaiKillSet(SAI_WORK *work);
static int SaiPadBtnMain(SAI_WORK *work);
static u16 SaiPadBtnHook(int playerNo);
static void SaiReadyWait(SAI_WORK *work);
static void SaiObjHit(SAI_WORK *work);
static void SaiNumObjExec(OMOBJ *obj);
static void SaiNumObjBendExec(OMOBJ *obj);
static void SaiNumObjBendTeamExec(OMOBJ *obj);
static void SaiNumObjShrinkExec(OMOBJ *obj);
static void SaiNumObjReset(int playerNo, HuVecF *pos);
static SAI_NUM_VTX *SaiNumObjMdlCopy(int modelId);
static void SaiNumObjMdlBend(int modelId, SAI_NUM_VTX *vtx, Mtx bottomMtx, Mtx topMtx);
static void SaiMatchBonus(SAI_WORK *work);
static void SaiMatchBonusTeam(SAI_WORK *work);
static void SaiMatchEffHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx);
static HU3D_MODELID SaiInEffCreate(ANIMDATA *anim);
static HU3D_MODELID SaiInDotEffCreate(ANIMDATA *anim);
static void SaiHitEffSet(HU3D_MODELID modelId);
static void SaiInEffHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx);
static void SaiInDotEffHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx);
static void SaiObjEffCreate(SAI_WORK *work);
static void SaiObjEffKill(SAI_WORK *work);
static void SaiObjEffPuffDraw(HU3D_MODEL *modelP, Mtx *mtx);
static void SaiObjEffTriDraw(HU3D_MODEL *modelP, Mtx *mtx);
static void SaiSNpcNumUpdate(OMOBJ *obj);

static const u32 SaiObjFileTbl[] = {
    DATANUM(8, 0x23), DATANUM(8, 0x24), DATANUM(8, 0x25), DATANUM(8, 0x28),
    DATANUM(8, 0x1C), DATANUM(8, 0x20), DATANUM(8, 0x29), DATANUM(8, 0x23),
    DATANUM(8, 0x1F), DATANUM(8, 0x23), DATANUM(6, 3), DATANUM(8, 0x1D),
    DATANUM(8, 0x1E), DATANUM(8, 0x27), DATANUM(8, 0x26), DATANUM(8, 0x23),
    DATANUM(8, 0x23), DATANUM(8, 0x23), 0
};

static const u8 SaiObjFadeFTbl[20] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0
};

static const int NumberFileTbl[] = {
    DATANUM(8, 0xB), DATANUM(8, 0xC), DATANUM(8, 0xD), DATANUM(8, 0xE), DATANUM(8, 0xF),
    DATANUM(8, 0x10), DATANUM(8, 0x11), DATANUM(8, 0x12), DATANUM(8, 0x13), DATANUM(8, 0x14)
};

static SAIHITHOOK SaiHitHook[SAI_PLAYERNUM] = {};
static SAIPADBTNHOOK SaiPadBtnHookTbl[SAI_PLAYERNUM] = {};
static SAIMOTHOOK SaiMotHook[SAI_PLAYERNUM] = {};
static OMOBJ *SaiNumObj[SAI_PLAYERNUM][SAI_NUM_MAX] = {};

static HuVecF Sai1PosTbl[] = { 0, 300, 0 };

static HuVecF Sai2PosTbl[] = { -200, 225, 0, 200, 225, 0 };

static HuVecF Sai3PosTbl[] = { -200, 225, 0, 200, 225, 0, 0, 375, 100 };

static HuVecF *SaiPosTbl[] = { Sai1PosTbl, Sai2PosTbl, Sai3PosTbl };

static HuVecF Sai1PlayerPosTbl[] = { -100, 300, 0 };

static HuVecF Sai2PlayerPosTbl[] = { -100, 300, -100, -200, 300, 100 };

static HuVecF Sai3PlayerPosTbl[] = { -100, 300, -100, -200, 300, 50, -100, 300, 200 };

static HuVecF *SaiPlayerPosTbl[] = { Sai1PlayerPosTbl, Sai2PlayerPosTbl, Sai3PlayerPosTbl };

static HUPROCESS *SaiProc[SAI_PLAYERNUM];
static OMOBJ *SaiFadeObj[SAI_PLAYERNUM];
static int SaiResult[SAI_PLAYERNUM];

static char SaiMatchCoinStr[8];

void MBSaiInit(void)
{
    int i;
    int j;

    for (i = 0; i < SAI_PLAYERNUM; i++) {
        SaiProc[i] = NULL;
        SaiHitHook[i] = NULL;
        SaiPadBtnHookTbl[i] = NULL;
        SaiMotHook[i] = NULL;
        SaiFadeObj[i] = NULL;
        for (j = 0; j < SAI_NUM_MAX; j++) {
            SaiNumObj[i][j] = NULL;
        }
    }
}

/* Starts the dice process for a player; waits for it to end when waitF is set. */
static void SaiExec(int playerNo, int diceType, s8 *valueTbl, int *tutorialVal, BOOL padWinF,
    BOOL waitF, HuVecF *pos, int color, SAI_BLOCK_DATA *data)
{
    SAI_WORK *work;
    SAI_WORK *oppWork;
    int i;
    HuVecF playerPos;

    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    SaiProc[playerNo] = HuPrcChildCreate(SaiProcMain, 8203, 24576, 0, MBMainProc);
    HuPrcDestructorSet2(SaiProc[playerNo], SaiProcDestroy);
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(SAI_WORK), 0x10000000);
    SaiProc[playerNo]->property = work;
    memset(work, 0, sizeof(SAI_WORK));
    work->playerNo = playerNo;
    work->no = 0;
    work->diceType = diceType;
    work->max = MBSaiMaxGet(diceType);
    work->leadF = FALSE;
    work->opp = NULL;
    if (work->playerNo < SAI_PLAYERNO_NULL) {
        oppWork = SaiWorkGet(MBPlayerGrpFindOpp(work->playerNo));
        if (work != oppWork && oppWork != NULL) {
            work->opp = oppWork;
            oppWork->opp = work;
        }
    }
    if (playerNo < SAI_PLAYERNO_NULL) {
        SaiPadBtnHookTbl[playerNo] = SaiPadBtnHook;
        SaiMotHook[playerNo] = MBPlayerSaiMotExec;
    } else {
        SaiPadBtnHookTbl[playerNo] = NULL;
        SaiMotHook[playerNo] = NULL;
    }
    if (pos == NULL) {
        if (playerNo < SAI_PLAYERNO_NULL) {
            MBPlayerPosGet(work->playerNo, &playerPos);
            work->pos.x = playerPos.x;
            work->pos.y = playerPos.y;
            work->pos.z = playerPos.z;
        } else {
            work->pos.x = work->pos.y = work->pos.z = 0;
        }
    } else {
        work->pos = *pos;
    }
    for (i = 0; valueTbl[i] >= 0; i++) {
        work->valueTbl[i] = (s8)valueTbl[i];
    }
    work->valueNum = i;
    if (tutorialVal != NULL) {
        work->tutorialVal[0] = tutorialVal[0];
        work->tutorialVal[1] = tutorialVal[1];
        work->tutorialVal[2] = tutorialVal[2];
    } else {
        work->tutorialVal[0] = work->tutorialVal[1] = work->tutorialVal[2] = -1;
    }
    work->padWinF = padWinF;
    work->color = color;
    if (playerNo < SAI_PLAYERNO_NULL) {
        GwPlayer[playerNo].unkD_0 = work->max;
    }
    if (diceType == SAITYPE_BLOCK) {
        work->data = data;
    }
    if (work->opp != NULL) {
        if (work->pos.x < work->opp->pos.x) {
            work->opp->leadF = TRUE;
        } else {
            work->leadF = TRUE;
        }
    }
    if (waitF) {
        while (!MBSaiKillCheck(playerNo)) {
            HuPrcVSleep();
        }
    }
}

int MBSaiMultiExec(int playerNo, int diceType, s8 *valueTbl, int *tutorialVal, BOOL padWinF,
    BOOL waitF, HuVecF *pos, int color)
{
    s8 valueTblNew[SAI_VALUENUM_MAX];
    int valueMax;
    int i;

    if (valueTbl == NULL) {
        valueMax = MBSaiValueMaxGet(diceType);
        for (i = 0; i < valueMax; i++) {
            valueTblNew[i] = i;
        }
        valueTblNew[i] = -1;
        SaiExec(playerNo, diceType, valueTblNew, tutorialVal, padWinF, waitF, pos, color, NULL);
    } else {
        SaiExec(playerNo, diceType, valueTbl, tutorialVal, padWinF, waitF, pos, color, NULL);
    }
    if (waitF) {
        return MBSaiResultGet(playerNo);
    }
    return -1;
}

/* Starts a roll with an optional forced first face. */
int MBSaiTutorialExec(int playerNo, int diceType, s8 *valueTbl, int tutorialVal, BOOL padWinF,
    BOOL waitF, HuVecF *pos, int color)
{
    int tutorialValData[SAI_NUM_MAX];

    if (tutorialVal < 0) {
        return MBSaiMultiExec(playerNo, diceType, valueTbl, NULL, padWinF, waitF, pos, color);
    }
    tutorialValData[0] = tutorialVal;
    tutorialValData[1] = -1;
    tutorialValData[2] = -1;
    return MBSaiMultiExec(playerNo, diceType, valueTbl, tutorialValData, padWinF, waitF, pos,
        color);
}

int MBSaiPlayerExec(int playerNo, int diceType)
{
    return MBSaiMultiExec(playerNo, diceType, NULL, NULL, TRUE, TRUE, NULL, SAI_COLOR_GREEN);
}

int MBSaiChanceTradeExec(int playerNo)
{
    s8 valueTbl[8];
    int i;

    for (i = 0; i < 7; i++) {
        valueTbl[i] = i;
    }
    valueTbl[i] = -1;
    SaiExec(playerNo, SAITYPE_CHANCE_TRADE, valueTbl, NULL, TRUE, TRUE, NULL, SAI_COLOR_GREEN,
        NULL);
    return MBSaiResultGet(playerNo);
}

int MBSaiChanceCharExec(int playerNo, int *playerNoTbl)
{
    s8 valueTbl[SAI_VALUENUM_MAX];
    int num;
    int i;

    for (num = 0, i = 0; i < MBPlayerNum; i++) {
        if (playerNoTbl[i] >= 0) {
            valueTbl[num++] = GwPlayer[playerNoTbl[i]].charNo;
        }
    }
    valueTbl[num] = -1;
    SaiExec(playerNo, SAITYPE_CHANCE_CHAR, valueTbl, NULL, TRUE, TRUE, NULL, SAI_COLOR_GREEN,
        NULL);
    return MBSaiResultGet(playerNo);
}

/* Rolls the block die described by data; the face values are the first valueNum entries. */
int MBSaiExec(int playerNo, SAI_BLOCK_DATA *data, s8 *valueTbl, int tutorialVal, HuVecF *pos)
{
    int tutorialValData[SAI_NUM_MAX];
    s8 valueTblNew[SAI_VALUENUM_MAX];
    int valueMax;
    int i;

    tutorialValData[0] = tutorialVal;
    tutorialValData[1] = -1;
    tutorialValData[2] = -1;
    if (valueTbl == NULL) {
        valueMax = data->valueNum;
        for (i = 0; i < valueMax; i++) {
            valueTblNew[i] = i;
        }
        valueTblNew[i] = -1;
        SaiExec(playerNo, SAITYPE_BLOCK, valueTblNew, tutorialValData, data->padWinF,
            data->waitF, pos, data->color, data);
    } else {
        SaiExec(playerNo, SAITYPE_BLOCK, valueTbl, tutorialValData, data->padWinF, data->waitF,
            pos, data->color, data);
    }
    if (data->waitF) {
        return MBSaiResultGet(playerNo);
    }
    return -1;
}

/* Rolls for both members of a team; the partner's die is rolled by a computer-style split. */
int MBSaiSingleExec(int playerNo, int diceType, int tutorialVal, BOOL padWinF, BOOL waitF,
    BOOL linkF, int color)
{
    int player;
    int other;
    int otherVal;
    int result;
    int val;
    int valueMax;
    int diff;
    int tmp;

    if (SaiTagFGet() && tutorialVal == 0) {
        OSReport("illegal SAMA 1 on TeamPlay\n");
        tutorialVal = 1;
    }
    player = MBPlayerGrpPlayerGet(playerNo);
    other = MBPlayerGrpPlayerGetOther(playerNo);
    if (other >= 0) {
        otherVal = -1;
        if (tutorialVal >= 0) {
            val = tutorialVal + 1;
            otherVal = 0;
            valueMax = MBSaiValueMaxGet(diceType);
            if (val > valueMax) {
                otherVal = val - valueMax;
                val = valueMax;
            }
            diff = val - otherVal;
            if (diff > 0) {
                tmp = MBRandMod(diff);
                val -= tmp;
                otherVal += tmp;
                if (MBRandMod(1000) < 500) {
                    tutorialVal = val;
                    val = otherVal;
                    otherVal = tutorialVal;
                }
                if (val == 0) {
                    val++;
                    otherVal--;
                } else if (otherVal == 0) {
                    val--;
                    otherVal++;
                }
            }
            tutorialVal = val - 1;
            otherVal--;
        }
        MBSaiTutorialExec(other, diceType, NULL, otherVal, FALSE, FALSE, NULL, color);
    }
    result = MBSaiTutorialExec(player, diceType, NULL, tutorialVal, padWinF, FALSE, NULL, color);
    if (linkF && other >= 0) {
        SaiWorkGet(player)->linkF = TRUE;
    }
    if (waitF) {
        while (!MBSaiOtherKillCheck(playerNo)) {
            HuPrcVSleep();
        }
        result = MBSaiOtherResultGet(playerNo);
    }
    return result;
}

static int SaiKuriboResultTbl[] = { 0, 3, 5, 10, 20, 30, 40 };

static int SaiPatapataResultTbl[] = { 1, 3, 5, 10, 15, 20, 25, -1 };

static s8 SaiMaxTbl[20] = { 1, 2, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 3, 1, 0 };

static s8 SaiValueMaxTbl[20] = { 10, 10, 10, 5, 10, 1, 1, 7, 0, 0, 1, 5, 5, 10, 10, 10, 10, 10, 1, 0 };

static s8 SaiTeamValueMaxTbl[20] = { 5, 5, 5, 3, 10, 1, 1, 7, 0, 0, 1, 5, 5, 5, 5, 10, 10, 10, 1, 0 };

static s8 SaiSingleValueMaxTbl[20] = { 6, 6, 6, 3, 10, 1, 1, 7, 0, 0, 1, 5, 5, 5, 6, 10, 10, 10, 1, 0 };

static s8 SaiRegularTbl[20] = { 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0 };

static s16 SaiMatchBonusTbl[8] = { 10, 30, 30, 50, 50, 50, 300, 300 };

static u8 SaiMatchEffAnimBankTbl[16] = { 0, 1, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 };

static float SaiMatchEffScale[4] = { 1.0f, 1.0f, 1.0f, 0.6f };

static GXColor SaiMatchEffColorTbl[8] = {
    { 220, 64, 64, 0 }, { 64, 220, 64, 0 }, { 220, 220, 64, 0 }, { 64, 64, 220, 0 },
    { 220, 64, 220, 0 }, { 64, 220, 220, 0 }, { 220, 120, 64, 0 }, { 64, 120, 220, 0 }
};

static float SaiInEffScaleRatio[5] = { 1.0f, 1.0f, 0.6f, 0.6f, 0.5f };

static GXColor SaiInEffColorTbl[8] = {
    { 220, 100, 100, 0 }, { 100, 220, 100, 0 }, { 220, 220, 100, 0 }, { 100, 100, 220, 0 },
    { 100, 160, 220, 0 }, { 100, 220, 220, 0 }, { 220, 150, 100, 0 }, { 100, 150, 220, 0 }
};

static float SaiInDotEffScaleRatio[5] = { 1.0f, 1.0f, 0.7f, 0.4f, 0.5f };

static GXColor SaiInDotEffColorTbl[8] = {
    { 220, 64, 64, 0 }, { 64, 220, 64, 0 }, { 220, 220, 64, 0 }, { 64, 64, 220, 0 },
    { 220, 64, 220, 0 }, { 64, 220, 220, 0 }, { 220, 120, 64, 0 }, { 64, 120, 220, 0 }
};

static float SaiInEffRotYRatio[3] = { 1.0f / 1.0f, 1.0f / 2.0f, 1.0f / 3.0f };

static GXColor BiriQWhite1 = { 255, 255, 255, 255 };
static GXColor BiriQWhite2 = { 255, 255, 255, 255 };
static GXColor BiriQBlack = { 0, 0, 0, 0 };

static SAI_WORK *SaiWorkGet(int playerNo)
{
    if (SaiProc[playerNo] == NULL) {
        return NULL;
    }
    return SaiProc[playerNo]->property;
}

/* Dice process entry point; runs each die, then totals the results. */
static void SaiProcMain(void)
{
    int i;
    int result;
    HuVecF pos;
    HuVecF oppPos;
    int slot;
    int k;
    SAI_WORK *work = HuPrcCurrentGet()->property;

    memset(&work->result[0], 0, SAI_NUM_MAX);
    SaiObjEffCreate(work);
    work->regularF = MBSaiRegularCheck(work->diceType);
    if (work->opp != NULL && MBPlayerMoveFlagCheck(work->playerNo)) {
        work->regularF = FALSE;
    }
    result = 0;
    for (i = 0; i < work->max; i++) {
        result = SaiBlockExec(work);
        if (result < 0) {
            break;
        }
        work->result[work->no] = result;
        work->no++;
    }
    work->doneF = TRUE;
    if (work->opp != NULL) {
        while (!work->opp->doneF) {
            HuPrcVSleep();
        }
        if (MBPlayerMoveFlagTeamCheck(work->playerNo)) {
            for (slot = 0; slot < SAI_NUM_MAX; slot++) {
                if (work->result[slot] == 0) {
                    break;
                }
            }
            for (k = 0; k < SAI_NUM_MAX && slot < SAI_NUM_MAX; k++, slot++) {
                work->result[slot] = work->opp->result[k];
                SaiNumObj[work->playerNo][slot] = SaiNumObj[work->opp->playerNo][k];
                SaiNumObj[work->opp->playerNo][k] = NULL;
            }
            work->max += work->opp->max;
        } else {
            HuPrcSleep(2);
            HuPrcEnd();
            return;
        }
    }
    if (result >= 0) {
        while (!MBSaiNumStopCheck(work->playerNo)) {
            HuPrcVSleep();
        }
        if (work->max >= 2 && _CheckFlag(0x10001) && work->diceType <= 14) {
            for (i = 0; i < work->max - 1; i++) {
                if (work->result[i] != work->result[i + 1]) {
                    break;
                }
            }
            if (i >= work->max - 1) {
                if (SaiTagFGet() && i <= 2) {
                    SaiMatchBonusTeam(work);
                } else {
                    SaiMatchBonus(work);
                }
            }
        }
        if (work->max >= 2) {
            HuPrcSleep(30);
            if (work->linkF && SaiTagFGet()) {
                MBPlayerPosGet(work->playerNo, &pos);
                MBPlayerPosGet(MBPlayerGrpFind(work->playerNo), &oppPos);
                VECAdd(&pos, &oppPos, &pos);
                VECScale(&pos, &pos, 0.5f);
            } else {
                SaiVecCopy(&work->pos, &pos);
            }
            pos.y += 300.0f;
            SaiNumObjReset(work->playerNo, &pos);
            while (!MBSaiNumStopCheck(work->playerNo)) {
                HuPrcVSleep();
            }
        }
        SaiResult[work->playerNo] = 0;
        for (i = 0; i < work->max; i++) {
            SaiResult[work->playerNo] += work->result[i];
        }
    } else {
        SaiResult[work->playerNo] = result;
    }
    HuPrcEnd();
}

static void SaiProcDestroy(void)
{
    SAI_WORK *work = HuPrcCurrentGet()->property;

    MBSaiKill(work->playerNo);
    SaiObjEffKill(work);
    if (work->opp != NULL) {
        work->opp->opp = NULL;
        work->opp = NULL;
    }
    SaiProc[work->playerNo] = NULL;
    SaiHitHook[work->playerNo] = NULL;
    SaiMotHook[work->playerNo] = NULL;
    SaiPadBtnHookTbl[work->playerNo] = NULL;
    HuMemDirectFree(work);
}

/* Runs one die from creation to its hit; returns the result or a negative shortcut code. */
static int SaiBlockExec(SAI_WORK *work)
{
    int btn;
    SAI_WORK *opp;

    work->curResult = 0;
    work->helpWinId = 0;
    if (work->padWinF) {
        work->helpWinId = SaiHelpWinCreate(work);
    }
    SaiObjCreate(work);
    SaiReadyWait(work);
    work->padTime = 0;
    btn = SaiPadBtnMain(work);
    if (work->helpWinId != 0) {
        MBWinKill(work->helpWinId);
    }
    work->helpWinId = 0;
    opp = work->opp;
    if (btn == 0) {
        if (opp != NULL) {
            opp->regularF = FALSE;
        }
        work->regularF = FALSE;
        if (SaiMotHook[work->playerNo] != NULL) {
            SaiMotHook[work->playerNo](work->playerNo);
        }
        while (work->obj != NULL) {
            HuPrcVSleep();
        }
        btn = work->curResult;
    } else {
        if (opp != NULL) {
            opp->cancelF = TRUE;
        }
        work->cancelF = TRUE;
    }
    return btn;
}

static int SaiHelpWinCreate(SAI_WORK *work)
{
    int winId;
    u32 mess;
    int capsuleNum;

    if (_CheckFlag(0x1000F)) {
        return 0;
    }
    if (!work->regularF) {
        mess = MESSNUM(MESS_BOARD_OPE, 17);
    } else {
        capsuleNum = MBPlayerCapsuleNumGet(work->playerNo);
        if (MBPlayerCapsuleUseGet() != -1 || capsuleNum == 0) {
            mess = MESSNUM(MESS_BOARD_OPE, 16);
        } else {
            mess = MESSNUM(MESS_BOARD_OPE, 15);
        }
    }
    winId = MBWinCreateHelp(mess);
    if (work->opp != NULL) {
        if (!GwPlayer[work->playerNo].comF && GwPlayer[work->opp->playerNo].comF) {
            MBWinPadStkInsertMesSet(winId, MBPadStkTypeGet(work->playerNo), 0);
        } else {
            MBWinPadStkInsertMesSet(winId, 3, 0);
        }
    } else {
        MBWinPadStkInsertMesSet(winId, MBPadStkTypeGet(work->playerNo), 0);
    }
    return winId;
}

/* Creates the animated die and its effects. */
static void SaiObjCreate(SAI_WORK *work)
{
    MBCAMERA *cameraP = MBCameraGet();
    OMOBJ *obj;
    SAI_OBJ_WORK *objWork;
    float time;
    HuVecF parManVec;
    ANIMDATA *anim;

    obj = work->obj = omAddObjEx(MBObjMan, 258, 5, 0, -1, SaiObjUpdate);
    omSetStatBit(obj, 0x100);
    obj->data = work;
    if (SaiObjFileTbl[work->diceType] != 0) {
        obj->mdlId[0] = MBModelCreate(MBBoardDataNumGet(SaiObjFileTbl[work->diceType]), NULL, FALSE);
    } else {
        obj->mdlId[0] = MBModelCreate(MBBoardDataNumGet(work->data->dataNum), NULL, FALSE);
    }
    MBModelLayerSet(obj->mdlId[0], 4);
    MBModelCameraSet(obj->mdlId[0], 2);
    MBAudFXPosPlay(32, &work->pos);
    if (MBMotionIDGet(obj->mdlId[0], 0) >= 0) {
        MBMotionSet(obj->mdlId[0], 0, 0);
        MBMotionSpeedSet(obj->mdlId[0], 0.0f);
    }
    time = MBRandMod(work->valueNum) + 0.5f;
    MBMotionTimeSet(obj->mdlId[0], time);
    MBModelAlphaSet(obj->mdlId[0], 0);
    objWork = SAI_OBJ_WORK_GET(obj);
    objWork->killF = FALSE;
    objWork->lockF = FALSE;
    objWork->fadeF = SaiObjFadeFTbl[work->diceType];
    objWork->mode = 0;
    objWork->no = work->no;
    objWork->time = 0;
    objWork->maxTime = 20;
    objWork->faceChangeTimer = 0;
    objWork->valueNo = time;
    if (work->data != NULL) {
        objWork->fadeF = work->data->unkC;
    }
    obj->trans.x = work->pos.x;
    obj->trans.y = work->pos.y + 250.0f;
    obj->trans.z = work->pos.z;
    MBModelPosSet(obj->mdlId[0], obj->trans.x, obj->trans.y, obj->trans.z);
    anim = HuSprAnimRead(MBDataRead(DATANUM(8, 0x79), 2));
    obj->mdlId[1] = SaiInEffCreate(anim);
    obj->mdlId[2] = SaiInDotEffCreate(anim);
    Hu3DModelPosSet(obj->mdlId[1], obj->trans.x, obj->trans.y, obj->trans.z);
    Hu3DModelPosSet(obj->mdlId[2], obj->trans.x, obj->trans.y, obj->trans.z);
    VECSubtract(&cameraP->eye, &obj->trans, &parManVec);
    obj->mdlId[3] = Hu3DHookFuncCreate(SaiObjEffPuffDraw);
    Hu3DModelCameraSet(obj->mdlId[3], 1);
    Hu3DModelLayerSet(obj->mdlId[3], 5);
    Hu3DModelAttrSet(obj->mdlId[3], 1);
    Hu3DData[obj->mdlId[3]].hookData = obj;
    work->puffTime = 0;
    obj->mdlId[4] = Hu3DHookFuncCreate(SaiObjEffTriDraw);
    Hu3DModelCameraSet(obj->mdlId[4], 1);
    Hu3DModelLayerSet(obj->mdlId[4], 5);
    Hu3DModelAttrSet(obj->mdlId[4], 1);
    Hu3DData[obj->mdlId[4]].hookData = obj;
    work->triTime = 0;
}

/* Object callback that advances and removes the animated die each frame. */
static void SaiObjUpdate(OMOBJ *obj)
{
    SAI_OBJ_WORK *objWork = SAI_OBJ_WORK_GET(obj);
    SAI_WORK *work = obj->data;
    int i;
    float time;
    float scale;
    HuVecF modelPos;
    HuVecF pos;
    HuVecF tmp;

    if (objWork->killF || MBKillCheck()) {
        if (objWork->seNo >= 0) {
            HuAudFXStop(objWork->seNo);
            objWork->seNo = -1;
        }
        if (obj->mdlId[0] >= 0) {
            MBModelKill(obj->mdlId[0]);
            obj->mdlId[0] = -1;
        }
        MBEffectKill(obj->mdlId[1]);
        MBEffectKill(obj->mdlId[2]);
        obj->mdlId[1] = -1;
        obj->mdlId[2] = -1;
        for (i = 3; i <= 4; i++) {
            if (obj->mdlId[i] >= 0) {
                Hu3DModelKill(obj->mdlId[i]);
                obj->mdlId[i] = -1;
            }
        }
        obj->data = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        work->obj = NULL;
        return;
    }
    switch (objWork->mode) {
        case 0:
            time = (float)objWork->time / objWork->maxTime;
            MBModelAlphaSet(obj->mdlId[0], time * 255.0f);
            if (++objWork->time > objWork->maxTime) {
                objWork->mode = 1;
                objWork->time = 0;
                objWork->maxTime = 12;
                objWork->seNo = MBAudFXPosPlay(26, &work->pos);
            }
            break;

        case 2:
            time = (float)objWork->time / objWork->maxTime;
            if (time > 1.0f) {
                time = 1.0f;
            }
            objWork->time++;
            scale = sin(M_PI * (time * 180.0f) / 180.0);
            MBModelScaleSet(obj->mdlId[0], 1.0f + scale, 1.0f - (0.5f * scale), 1.0f + scale);
            modelPos.y = obj->trans.y + (150.0f * scale);
            MBModelPosSet(obj->mdlId[0], obj->trans.x, modelPos.y, obj->trans.z);
            if (objWork->time == 8) {
                MBModelPosGet(obj->mdlId[0], &modelPos);
                if (work->diceType != SAITYPE_CHANCE_TRADE && work->diceType != SAITYPE_CHANCE_CHAR
                    && work->diceType != 11 && work->diceType != 12
                    && work->diceType != SAITYPE_EVENT && work->diceType != 10) {
                    if (work->playerNo < SAI_PLAYERNO_NULL) {
                        if (work->opp != NULL) {
                            MBPlayerPosGet(work->playerNo, &pos);
                            MBPlayerPosGet(work->opp->playerNo, &tmp);
                            VECAdd(&pos, &tmp, &tmp);
                            VECScale(&tmp, &pos, 0.5f);
                            if (work->leadF) {
                                SaiVecCopy(&SaiPlayerPosTbl[work->max - 1][work->no], &tmp);
                                tmp.x *= -1.0f;
                                VECAdd(&pos, &tmp, &pos);
                            } else {
                                VECAdd(&pos, &SaiPlayerPosTbl[work->max - 1][work->no], &pos);
                            }
                        } else {
                            MBPlayerPosGet(work->playerNo, &pos);
                            VECAdd(&pos, &SaiPosTbl[work->max - 1][work->no], &pos);
                        }
                    } else {
                        pos.x = work->pos.x;
                        pos.y = work->pos.y;
                        pos.z = work->pos.z;
                        VECAdd(&pos, &SaiPosTbl[work->max - 1][work->no], &pos);
                    }
                    if (work->diceType == SAITYPE_BLOCK) {
                        if (work->data->coinTbl != NULL) {
                            SaiNumObj[work->playerNo][work->no] = MBSaiNumObjCreate(
                                work->playerNo, &modelPos, &pos,
                                work->data->coinTbl[work->curResult], work->color, TRUE);
                        }
                    } else {
                        SaiNumObj[work->playerNo][work->no] = MBSaiNumObjCreate(work->playerNo,
                            &modelPos, &pos, work->curResult, work->color, TRUE);
                    }
                }
            }
            if (objWork->time > objWork->maxTime) {
                objWork->mode = 3;
                objWork->time = 0;
                objWork->maxTime = 18;
            }
            break;

        case 3:
            time = (float)objWork->time / 15.0f;
            if (time > 1.0f) {
                time = 1.0f;
            }
            if (++objWork->time > objWork->maxTime) {
                if (objWork->fadeF) {
                    SaiFadeObj[work->playerNo] = omAddObjEx(MBObjMan, 258, 2, 0, -1, SaiObjFadeExec);
                    omSetStatBit(SaiFadeObj[work->playerNo], 0x100);
                    SaiFadeObj[work->playerNo]->mdlId[0] = obj->mdlId[0];
                    obj->mdlId[0] = -1;
                }
                SaiObjKillSet(obj);
            }
            if (!objWork->fadeF) {
                MBModelAlphaSet(obj->mdlId[0], (1.0f - time) * 255.0f);
            }
            break;
    }
    if (!objWork->lockF && objWork->mode < 2 && work->valueNum > 1) {
        if (work->diceType != 14) {
            if (objWork->faceChangeTimer++ > 4) {
                s16 valueTbl[10];
                int valueNum;

                objWork->faceChangeTimer = 0;
                valueNum = 0;
                for (i = 0; i < work->valueNum; i++) {
                    if (i != objWork->valueNo) {
                        valueTbl[valueNum++] = i;
                    }
                }
                objWork->valueNo = valueTbl[MBRandMod(valueNum)];
            }
        } else {
            if (objWork->faceChangeTimer++ > 20) {
                objWork->faceChangeTimer = 0;
                objWork->valueNo++;
                if (objWork->valueNo >= work->valueNum) {
                    objWork->valueNo = 0;
                }
                if (objWork->seNo < 0) {
                    objWork->seNo = MBAudFXPosPlay(26, &work->pos);
                }
            }
            if (objWork->faceChangeTimer >= 9 && objWork->seNo >= 0) {
                MBAudFXStop(objWork->seNo);
                objWork->seNo = -1;
            }
        }
        MBMotionTimeSet(obj->mdlId[0], 0.5f + work->valueTbl[objWork->valueNo]);
    }
}

static void SaiObjKillSet(OMOBJ *obj)
{
    SAI_OBJ_WORK_GET(obj)->killF = TRUE;
}

/* Object callback that pulses and fades a die model retained after its hit. */
static void SaiObjFadeExec(OMOBJ *obj)
{
    SAI_FADE_WORK *work = SAI_FADE_WORK_GET(obj);
    float time;
    float scale;

    if (work->killF || MBKillCheck()) {
        if (obj->mdlId[0] >= 0) {
            MBModelKill(obj->mdlId[0]);
            obj->mdlId[0] = -1;
        }
        omDelObjEx(HuPrcCurrentGet(), obj);
        SaiFadeObj[work->playerNo] = NULL;
        return;
    }
    work->phase++;
    if (work->phase >= 30) {
        work->phase -= 30;
    }
    time = 0.033333335f;
    scale = time * (float)work->phase;
    scale = 1.15f + (0.15f * MBSinDeg((time = 360.0f * scale) - 90.0f));
    MBModelScaleSet(obj->mdlId[0], scale, scale, scale);
    if (work->fadeF) {
        time = (float)work->time / 15.0f;
        if (time > 1.0f) {
            time = 1.0f;
        }
        if (++work->time > 16) {
            work->killF = TRUE;
        }
        MBModelAlphaSet(obj->mdlId[0], (1.0f - time) * 255.0f);
    }
}

void MBSaiFadeSet(int playerNo)
{
    OMOBJ *obj;
    SAI_FADE_WORK *work;

    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    obj = SaiFadeObj[playerNo];
    if (obj != NULL) {
        work = SAI_FADE_WORK_GET(obj);
        work->fadeF = TRUE;
        work->time = 0;
    }
}

void MBSaiKill(int playerNo)
{
    if (SaiProc[playerNo] != NULL) {
        SaiKillSet(SaiProc[playerNo]->property);
        HuPrcKill(SaiProc[playerNo]);
    }
}

void MBSaiClose(void)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        MBSaiKill(i);
    }
}

static void SaiKillSet(SAI_WORK *work)
{
    if (work->obj != NULL) {
        SaiObjKillSet(work->obj);
    }
}

/* Waits for the stop input; returns 0 on A or a negative shortcut code. */
static int SaiPadBtnMain(SAI_WORK *work)
{
    u16 btn = 0;
    int ret = 0;
    int playerNo = work->playerNo;
    int capsuleNum;

    while (TRUE) {
        HuPrcVSleep();
        work->padTime++;
        if (work->cancelF) {
            ret = -1;
            break;
        }
        if (MBPauseProcCheck()) {
            continue;
        }
        if (SaiPadBtnHookTbl[playerNo] != NULL) {
            btn = SaiPadBtnHookTbl[playerNo](playerNo);
        }
        if (btn == 0x100) {
            break;
        }
        if (!work->regularF) {
            continue;
        }
        if (btn == 0x800) {
            ret = -4;
            MBAudFXPlay(38);
            break;
        }
        if (btn == 0x400) {
            ret = -3;
            MBAudFXPlay(38);
            break;
        }
        if (btn == 0x200 && playerNo < SAI_PLAYERNO_NULL) {
            capsuleNum = MBPlayerCapsuleNumGet(playerNo);
            if ((*(s16 *)((u8 *)&GwPlayer[playerNo] + 0x1A)) == -1 && capsuleNum != 0) {
                ret = -6;
                break;
            }
        }
    }
    return ret;
}

/* Reads human buttons; computers press A once the roll has run long enough. */
static u16 SaiPadBtnHook(int playerNo)
{
    u16 ret = 0;
    BOOL humanF = TRUE;
    int valueNo;
    SAI_WORK *opp;

    if (!GwPlayer[playerNo].comF) {
        ret = MBPadBtnDown(playerNo) & ~0x100;
        if (MBPadBtnADownOther(playerNo)) {
            ret = 0x100;
        }
    } else {
        humanF = TRUE;
        opp = SaiWorkGet(playerNo)->opp;
        if (opp != NULL) {
            if (!GwPlayer[opp->playerNo].comF && opp->regularF) {
                humanF = FALSE;
            }
        }
        if ((u32)SaiWorkGet(playerNo)->padTime >= 30 || (u32)MBRandMod(1000) < 70) {
            ret = 0x100;
        }
        if (humanF) {
            if (MBSaiTypeGet(playerNo) == 14 && MBSaiTutorialNumGet(playerNo) >= 0) {
                ret = 0x100;
                valueNo = MBSaiTutorialNumGet(playerNo) - 1;
                if (valueNo < 0) {
                    valueNo += MBSaiValueMaxGet(14);
                }
                if (valueNo != MBSaiValueNoGet(playerNo)) {
                    ret = 0;
                } else {
                    MBSaiTutorialNumSet(playerNo, -1);
                }
            }
        } else {
            ret = 0;
            SaiWorkGet(playerNo)->padTime = 0;
        }
    }
    return ret;
}

static void SaiReadyWait(SAI_WORK *work)
{
    OMOBJ *obj = work->obj;

    while (SAI_OBJ_WORK_GET(obj)->mode != 1) {
        HuPrcVSleep();
    }
}

/* Locks the current die, resolves its result and calls the hit hook. */
static void SaiObjHit(SAI_WORK *work)
{
    OMOBJ *obj = work->obj;
    SAI_OBJ_WORK *objWork = SAI_OBJ_WORK_GET(obj);

    objWork->mode = 2;
    objWork->lockF = TRUE;
    objWork->time = 0;
    objWork->maxTime = 12;
    if (work->playerNo >= 0 && work->playerNo < SAI_PLAYERNO_NULL) {
        omVibrate(work->playerNo, 20, 7, 3);
    }
    if (objWork->seNo >= 0) {
        HuAudFXStop(objWork->seNo);
        objWork->seNo = -1;
    }
    SaiHitEffSet(obj->mdlId[1]);
    SaiHitEffSet(obj->mdlId[2]);
    Hu3DModelAttrReset(obj->mdlId[4], 1);
    if (work->diceType != SAITYPE_CHANCE_TRADE && work->diceType != SAITYPE_CHANCE_CHAR
        && work->diceType != SAITYPE_BLOCK && work->diceType != 11 && work->diceType != 12) {
        if (work->tutorialVal[work->no] >= 0 && work->diceType != 14) {
            work->curResult = work->tutorialVal[work->no] + 1;
            MBMotionTimeSet(obj->mdlId[0], 0.5f + work->tutorialVal[work->no]);
        } else {
            work->curResult = work->valueTbl[objWork->valueNo] + 1;
        }
        if (work->diceType == SAITYPE_PATAPATA_COIN) {
            work->curResult = SaiPatapataResultTbl[work->curResult - 1];
        }
    } else {
        if (work->tutorialVal[work->no] >= 0) {
            work->curResult = work->tutorialVal[work->no];
            MBMotionTimeSet(obj->mdlId[0], 0.5f + work->curResult);
        } else {
            work->curResult = (s8)(MBMotionTimeGet(obj->mdlId[0]) + 0.5f);
        }
    }
    MBAudFXPosPlay(27, &work->pos);
    if (SaiHitHook[work->playerNo] != NULL) {
        SaiHitHook[work->playerNo](work->curResult);
    }
}

BOOL MBSaiKillCheck(int playerNo)
{
    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    return SaiProc[playerNo] == NULL;
}

BOOL MBSaiOtherKillCheck(int playerNo)
{
    return SaiProc[MBPlayerGrpPlayerGet(playerNo)] == NULL;
}

BOOL MBSaiKillCheckAll(void)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (!MBSaiKillCheck(i)) {
            return FALSE;
        }
    }
    return TRUE;
}

int MBSaiResultGet(int playerNo)
{
    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    return SaiResult[playerNo];
}

int MBSaiOtherResultGet(int playerNo)
{
    return SaiResult[MBPlayerGrpPlayerGet(playerNo)];
}

void MBSaiHitHookSet(int playerNo, SAIHITHOOK hook)
{
    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    SaiHitHook[playerNo] = hook;
}

void MBSaiObjHit(int playerNo)
{
    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    SaiObjHit(SaiProc[playerNo]->property);
}

void MBSaiPadBtnHookSet(int playerNo, SAIPADBTNHOOK hook)
{
    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    SaiPadBtnHookTbl[playerNo] = hook;
}

void MBSaiMotHookSet(int playerNo, SAIMOTHOOK hook)
{
    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    SaiMotHook[playerNo] = hook;
}

int MBSaiTypeGet(int playerNo)
{
    SAI_WORK *work;

    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    work = SaiProc[playerNo]->property;
    return work->diceType;
}

void MBSaiTutorialNumSet(int playerNo, int tutorialVal)
{
    SAI_WORK *work;

    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    work = SaiProc[playerNo]->property;
    work->tutorialVal[work->no] = tutorialVal;
}

int MBSaiTutorialNumGet(int playerNo)
{
    SAI_WORK *work;

    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    work = SaiProc[playerNo]->property;
    return work->tutorialVal[work->no];
}

int MBSaiValueNoGet(int playerNo)
{
    SAI_WORK *work;

    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    work = SaiProc[playerNo]->property;
    return SAI_OBJ_WORK_GET(work->obj)->valueNo;
}

int MBSaiMaxGet(int type)
{
    return SaiMaxTbl[type];
}

int MBSaiValueMaxGet(int type)
{
    s32 tagF = GwSystem.tagF;

    if (tagF) {
        return SaiTeamValueMaxTbl[type];
    } else {
        return SaiValueMaxTbl[type];
    }
}

BOOL MBSaiRegularCheck(int type)
{
    if (_CheckFlag(0x10001)) {
        return SaiRegularTbl[type];
    }
    return FALSE;
}

/* Projects a world-space result-number point to the camera's fixed-depth plane. */
static inline void SaiNumPosSet(HuVecF *src, HuVecF *dst)
{
    HU3D_CAMERA *cameraP = &Hu3DCamera[0];
    Mtx lookAt;
    HuVecF normPos;
    HuVecF camPos;
    float tanFov;
    float x;
    float y;

    MTXLookAt(lookAt, &cameraP->pos, &cameraP->up, &cameraP->target);
    MTXMultVec(lookAt, src, &camPos);
    tanFov = sin(M_PI * (cameraP->fov * 0.5f) / 180.0) / cos(M_PI * (cameraP->fov * 0.5f) / 180.0);
    x = camPos.x / (tanFov * camPos.z);
    y = camPos.y / (tanFov * camPos.z);
    normPos.x = -2000.0f * (x * tanFov);
    normPos.y = -2000.0f * (y * tanFov);
    normPos.z = -2000.0f;
    MTXInverse(lookAt, lookAt);
    MTXMultVec(lookAt, &normPos, dst);
}

/* Creates the digits that move from the die to the result position; values above 99 clamp. */
OMOBJ *MBSaiNumObjCreate(int playerNo, HuVecF *startPos, HuVecF *targetPos, int value, int color,
    BOOL followF)
{
    int modelNo;
    int digit;
    OMOBJ *obj;
    SAI_NUM_WORK *objWork;
    SAI_NUM_VTX **vtx;
    int modelId;
    HU3D_MODELID engineModelId;
    MBCAMERA *cameraP;
    Mtx rot;

    cameraP = MBCameraGet();
    if (value > 99) {
        value = 99;
    }
    obj = omAddObjEx(MBObjMan, 258, 3, 0, -1, SaiNumObjExec);
    omSetStatBit(obj, 0x100);
    obj->data = vtx = HuMemDirectMallocNum(HEAP_HEAP, sizeof(*vtx) * 2, 0x10000000);
    memset(obj->data, 0, sizeof(*vtx) * 2);
    objWork = SAI_NUM_WORK_GET(obj);
    objWork->killF = FALSE;
    objWork->rotF = FALSE;
    objWork->updateF = TRUE;
    objWork->value = value;
    objWork->time = 0;
    objWork->maxTime = 30;
    objWork->playerNo = playerNo;
    objWork->color = color;
    modelNo = 0;
    digit = value;
    MTXRotDeg(rot, 'y', cameraP->rot.y);
    while (TRUE) {
        modelId = MBModelCreate(MBBoardDataNumGet(NumberFileTbl[digit % 10]), NULL, FALSE);
        vtx[modelNo] = SaiNumObjMdlCopy(MBModelIDGet(modelId));
        MBModelPosSetV(modelId, startPos);
        MBMotionSet(modelId, 0, 0);
        MBMotionSpeedSet(modelId, 0.0f);
        MBMotionTimeSet(modelId, color + 0.5f);
        MBModelScaleSet(modelId, 1.0f, 1.0f, 1.0f);
        MBModelMtxSet(modelId, rot);
        engineModelId = MBModelIDGet(modelId);
        MBModelCameraSet(modelId, 2);
        Hu3DModelLayerSet(engineModelId, 4);
        MBModelBiriQCreate(modelId);
        {
            GXColor color = BiriQWhite1;

            MBModelBiriQColorSet(modelId, TRUE, 0.0f, &color);
        }
        obj->mdlId[modelNo] = modelId;
        modelNo++;
        digit /= 10;
        if (digit == 0) {
            break;
        }
    }
    objWork->digitCount = modelNo;
    for (; modelNo < 2; modelNo++) {
        obj->mdlId[modelNo] = -1;
    }
    obj->trans.x = obj->scale.x = startPos->x;
    obj->trans.y = obj->scale.y = startPos->y;
    obj->trans.z = obj->scale.z = startPos->z;
    if (targetPos != NULL) {
        obj->rot.x = targetPos->x;
        obj->rot.y = targetPos->y;
        obj->rot.z = targetPos->z;
    } else {
        obj->rot.x = startPos->x;
        obj->rot.y = startPos->y;
        obj->rot.z = startPos->z;
    }
    if (!followF) {
        SaiNumPosSet(&obj->rot, &obj->rot);
        SaiNumPosSet(&obj->trans, &obj->scale);
    }
    return obj;
}

/* Object callback that moves, rotates and removes result numbers. */
static void SaiNumObjExec(OMOBJ *obj)
{
    SAI_NUM_WORK *objWork = SAI_NUM_WORK_GET(obj);
    SAI_NUM_VTX **vtx = obj->data;
    float time;
    HuVecF modelPos;
    HuVecF bendPos;
    HuVecF basePos;
    HuVecF dir;
    int i;
    Mtx bottomRot;
    Mtx topRot;

    if (objWork->killF || MBKillCheck()) {
        MBSaiNumObjKill(obj);
        return;
    }
    if (!objWork->updateF) {
        return;
    }
    if (++objWork->time >= objWork->maxTime) {
        objWork->updateF = FALSE;
    }
    time = (float)objWork->time / objWork->maxTime;
    dir.z = cos(M_PI * (time * 90) / 180.0);
    dir.y = sin(M_PI * (time * 90) / 180.0);
    dir.x = sin(M_PI * (time * 180) / 180.0);
    for (i = 0; i < 2; i++) {
        float angle;

        if (obj->mdlId[i] < 0) {
            continue;
        }
        angle = 450 * time;
        if (angle > 360.0f) {
            angle = 360.0f;
        }
        MTXRotDeg(topRot, 'y', angle);
        angle = (450 * time) - 90;
        if (angle < 0) {
            angle = 0;
        }
        MTXRotDeg(bottomRot, 'y', angle);
        SaiNumObjMdlBend(MBModelIDGet(obj->mdlId[i]), vtx[i], bottomRot, topRot);
        if (objWork->digitCount < 2) {
            bendPos.x = obj->rot.x;
            bendPos.y = obj->rot.y;
            bendPos.z = obj->rot.z;
        } else {
            Mtx modelMtx;

            MBModelMtxGet(obj->mdlId[i], modelMtx);
            if (i != 0) {
                basePos.x = -60.000004f;
                basePos.y = basePos.z = 0;
            } else {
                basePos.x = 60.000004f;
                basePos.y = basePos.z = 0;
            }
            MTXMultVec(modelMtx, &basePos, &bendPos);
            bendPos.x += obj->rot.x;
            bendPos.y += obj->rot.y;
            bendPos.z += obj->rot.z;
        }
        modelPos.x = obj->trans.x + (time * (bendPos.x - obj->trans.x));
        if (!objWork->rotF) {
            modelPos.y = obj->trans.y + (time * (bendPos.y - obj->trans.y))
                + (100 * (1.1f * sin(M_PI * (time * 180) / 180.0)));
        } else {
            modelPos.y = obj->trans.y + (time * (bendPos.y - obj->trans.y));
        }
        modelPos.z = obj->trans.z + (time * (bendPos.z - obj->trans.z));
        MBModelPosSetV(obj->mdlId[i], &modelPos);
        if (objWork->rotF) {
            float alpha = time - 0.3f;

            if (alpha > 0) {
                alpha *= 2.5f;
                alpha *= alpha;
                if (alpha > 1) {
                    alpha = 1;
                }
                {
                    GXColor color = BiriQWhite2;

                    MBModelBiriQColorSet(obj->mdlId[i], TRUE, alpha, &color);
                }
            }
        }
    }
}

/* Bonus animation that bends the result digits while the match sparkles play. */
static void SaiNumObjBendExec(OMOBJ *obj)
{
    SAI_NUM_WORK *objWork = SAI_NUM_WORK_GET(obj);
    SAI_NUM_VTX **vtx = obj->data;
    float angle;
    float time;
    float rotAngle;
    float posY;
    float maxAngle;
    float colorTime;
    Mtx bottomRot;
    Mtx topRot;
    HuVecF pos;
    int i;

    if (objWork->killF || MBKillCheck()) {
        MBSaiNumObjKill(obj);
        return;
    }
    if (!objWork->updateF) {
        return;
    }
    colorTime = 0;
    switch (objWork->bendMode) {
        case 0:
            time = (float)objWork->time / objWork->maxTime;
            if (objWork->value == 10) {
                rotAngle = 30;
            } else {
                rotAngle = 60;
            }
            maxAngle = rotAngle;
            angle = time * 720;
            MTXRotDeg(topRot, 'z', maxAngle * sin(M_PI * angle / 180.0));
            MTXIdentity(bottomRot);
            posY = obj->rot.y;
            if (++objWork->time > objWork->maxTime) {
                if (objWork->bendF) {
                    objWork->bendMode = 1;
                    objWork->time = 0;
                    objWork->maxTime = 45;
                } else {
                    objWork->updateF = FALSE;
                }
            }
            colorTime = fmod(time * 2, 1);
            break;

        case 1:
            colorTime = time = (float)objWork->time / objWork->maxTime;
            angle = time * 450;
            if (angle > 360) {
                angle = 360;
            }
            MTXRotDeg(topRot, 'y', angle);
            angle = (450 * time) - 90;
            if (angle < 0) {
                angle = 0;
            }
            MTXRotDeg(bottomRot, 'y', angle);
            posY = obj->rot.y + (100 * (2 * sin(M_PI * (time * 180) / 180.0)));
            if (++objWork->time > objWork->maxTime) {
                if (objWork->bendF) {
                    objWork->bendMode = 0;
                    objWork->time = 0;
                    objWork->maxTime = 120;
                } else {
                    objWork->updateF = FALSE;
                }
            }
            break;
    }
    for (i = 0; i < 2; i++) {
        GXColor biriQColor = { 255, 255, 255, 255 };
        GXColor color;

        if (obj->mdlId[i] >= 0) {
            SaiNumObjMdlBend(MBModelIDGet(obj->mdlId[i]), vtx[i], bottomRot, topRot);
            MBModelPosGet(obj->mdlId[i], &pos);
            pos.y = posY;
            MBModelPosSetV(obj->mdlId[i], &pos);
            color = biriQColor;
            MBModelBiriQColorSet(obj->mdlId[i], TRUE, FloatAbs(0.4f * MBSinDeg(360 * colorTime)),
                &color);
        }
    }
    if (obj->mdlId[2] >= 0) {
        MBEFFECT *effP = Hu3DData[obj->mdlId[2]].hookData;

        effP->spawnOffsetY = posY - obj->rot.y;
    }
}

/* Team version of the bend: a short wobble that loops until the bonus ends. */
static void SaiNumObjBendTeamExec(OMOBJ *obj)
{
    SAI_NUM_WORK *objWork = SAI_NUM_WORK_GET(obj);
    SAI_NUM_VTX **vtx = obj->data;
    float maxAngle;
    float time;
    Mtx bottomRot;
    Mtx topRot;
    int i;

    if (objWork->killF || MBKillCheck()) {
        MBSaiNumObjKill(obj);
        return;
    }
    if (!objWork->updateF) {
        return;
    }
    objWork->maxTime = 60;
    if (objWork->value == 10) {
        maxAngle = 30;
    } else {
        maxAngle = 60;
    }
    MTXRotDeg(topRot, 'z', maxAngle * sin(M_PI * (time = 360.0f * ((float)objWork->time / objWork->maxTime)) / 180.0));
    MTXIdentity(bottomRot);
    if (++objWork->time > objWork->maxTime) {
        if (objWork->bendF) {
            objWork->time = 0;
        } else {
            objWork->updateF = FALSE;
        }
    }
    for (i = 0; i < 2; i++) {
        GXColor biriQColor = { 255, 255, 255, 255 };
        GXColor color;

        if (obj->mdlId[i] >= 0) {
            SaiNumObjMdlBend(MBModelIDGet(obj->mdlId[i]), vtx[i], bottomRot, topRot);
            color = biriQColor;
            MBModelBiriQColorSet(obj->mdlId[i], TRUE, FloatAbs(0.4f * MBSinDeg(time)), &color);
        }
    }
}

void MBSaiNumObjKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (obj->mdlId[i] != -1) {
            MBModelKill(obj->mdlId[i]);
        }
    }
    omDelObjEx(HuPrcCurrentGet(), obj);
}

/* Raises the digits while deforming them, then removes them. */
static void SaiNumObjShrinkExec(OMOBJ *obj)
{
    SAI_NUM_WORK *objWork = SAI_NUM_WORK_GET(obj);
    HuVecF pos;
    float time;
    float scaleX;
    float scaleY;
    float posY;
    int i;

    if (objWork->time > objWork->maxTime) {
        objWork->killF = TRUE;
    }
    if (objWork->killF || MBKillCheck()) {
        MBSaiNumObjKill(obj);
        return;
    }
    time = (float)(objWork->time++) / objWork->maxTime;
    scaleX = sin(M_PI * (time * 270) / 180.0);
    scaleY = sin(M_PI * ((time * 270) + 180) / 180.0);
    posY = obj->rot.y + (100 * time);
    for (i = 0; i < 2; i++) {
        if (obj->mdlId[i] >= 0) {
            MBModelScaleSet(obj->mdlId[i], 1 + scaleX, 1 + scaleY, 1);
            MBModelPosGet(obj->mdlId[i], &pos);
            pos.y = posY;
            MBModelPosSetV(obj->mdlId[i], &pos);
        }
    }
}

/* After a multi-die roll, moves the digits back toward a common point with a glow. */
static void SaiNumObjReset(int playerNo, HuVecF *pos)
{
    int i;

    for (i = 0; i < SAI_NUM_MAX; i++) {
        OMOBJ *obj = SaiNumObj[playerNo][i];

        if (obj != NULL) {
            SAI_NUM_WORK *work = SAI_NUM_WORK_GET(obj);

            work->rotF = TRUE;
            work->updateF = TRUE;
            work->time = 0;
            work->maxTime = 30;
            obj->trans.x = obj->rot.x;
            obj->trans.y = obj->rot.y;
            obj->trans.z = obj->rot.z;
            obj->rot.x = obj->scale.x = pos->x;
            obj->rot.y = obj->scale.y = pos->y;
            obj->rot.z = obj->scale.z = pos->z;
            obj->objFunc = SaiNumObjExec;
        }
    }
}

BOOL MBSaiNumStopCheck(int playerNo)
{
    int i;
    OMOBJ **objP = SaiNumObj[playerNo];

    for (i = 0; i < SAI_NUM_MAX; i++, objP++) {
        OMOBJ *obj = *objP;

        if (obj != NULL) {
            SAI_NUM_WORK *work = SAI_NUM_WORK_GET(obj);

            u32 upd = work->updateF;

            if (upd) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

void MBSaiNumKill(int playerNo)
{
    int i;

    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    for (i = 0; i < SAI_NUM_MAX; i++) {
        if (SaiNumObj[playerNo][i] != NULL) {
            SAI_NUM_WORK *work = SAI_NUM_WORK_GET(SaiNumObj[playerNo][i]);

            work->killF = TRUE;
            SaiNumObj[playerNo][i] = NULL;
        }
    }
}

/* Removes the result numbers of a player and of the team partner. */
void MBSaiNumTeamKill(int playerNo)
{
    int other = MBPlayerGrpPlayerGetOther(playerNo);

    if (other >= 0) {
        MBSaiNumKill(other);
    }
    MBSaiNumKill(MBPlayerGrpPlayerGet(playerNo));
}

void MBSaiNumShrinkSet(int playerNo)
{
    int i;

    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    for (i = 0; i < SAI_NUM_MAX; i++) {
        OMOBJ *obj = SaiNumObj[playerNo][i];

        if (obj != NULL) {
            SAI_NUM_WORK *work = SAI_NUM_WORK_GET(obj);

            work->time = 0;
            work->maxTime = 30;
            obj->objFunc = SaiNumObjShrinkExec;
        }
    }
}

void fn_8018F018(void)
{
}

/* Combines the roll's result numbers into the number shown beside an NPC. */
OMOBJ *MBSaiSNpcNumCreate(int playerNo, HuVecF *pos)
{
    OMOBJ *obj;
    int i;
    OMOBJ *snpcObj = NULL;
    int value = 0;
    int color = 0;
    BOOL createF = FALSE;
    HuVecF objPos;
    HuVecF offset;

    if (playerNo < 0) {
        playerNo = SAI_PLAYERNO_NULL;
    }
    for (i = 0; i < SAI_NUM_MAX; i++) {
        obj = SaiNumObj[playerNo][i];

        if (obj != NULL) {
            SAI_NUM_WORK *work = SAI_NUM_WORK_GET(obj);

            value += work->value;
            if (!createF) {
                color = work->color;
                SaiVecCopy(&obj->rot, &objPos);
                VECSubtract(&objPos, pos, &offset);
                createF = TRUE;
            }
            work->killF = TRUE;
            SaiNumObj[playerNo][i] = NULL;
        }
    }
    if (createF) {
        snpcObj = MBSaiSNpcNumObjCreate(pos, &offset, value, FALSE, color);
    }
    return snpcObj;
}

/* Starts the bend effect on every result number of the player. */
static void SaiNumObjBendStart(int playerNo, OMOBJFUNC objFunc)
{
    OMOBJ **objP;
    int i;
    OMOBJ *obj;
    SAI_NUM_WORK *numWork;

    for (i = 0, objP = SaiNumObj[playerNo]; i < SAI_NUM_MAX; objP++, i++) {
        obj = *objP;

        if (obj != NULL) {
            numWork = SAI_NUM_WORK_GET(obj);

            numWork->updateF = TRUE;
            numWork->bendF = TRUE;
            numWork->time = 0;
            numWork->maxTime = 120;
            obj->mdlId[2] = MBEffectColorCreate(
                HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(DATANUM(8, 0x75)),
                    0x10000000, HEAP_DATA)),
                100, SaiMatchEffHook, 5, 0);
            Hu3DModelCameraSet(obj->mdlId[2], 2);
            Hu3DModelPosSet(obj->mdlId[2], obj->rot.x, obj->rot.y + 30.000002f,
                obj->rot.z + 50.0f);
            obj->objFunc = objFunc;
        }
    }
}

/* Ends the bend effect on every result number of the player. */
static void SaiNumObjBendEnd(int playerNo)
{
    int i;
    OMOBJ *obj;
    int j;

    for (i = 0; i < SAI_NUM_MAX; i++) {
        obj = SaiNumObj[playerNo][i];

        if (obj != NULL) {
            for (j = 0; j < 2; j++) {
                if (obj->mdlId[j] > 0) {
                    GXColor color = BiriQBlack;

                    MBModelBiriQColorSet(obj->mdlId[j], FALSE, 0.0f, &color);
                }
            }
            if (obj->mdlId[2] >= 0) {
                MBEffectKill(obj->mdlId[2]);
                obj->mdlId[2] = -1;
            }
            SAI_NUM_WORK_GET(obj)->bendF = FALSE;
        }
    }
}

/* Bonus version of SaiNumObjBendEndBonus. */
// MATCH HACK
static void SaiNumObjBendEndBonus(int playerNo)
{
    int i;
    int j;
    OMOBJ *obj;

    for (i = 0; i < SAI_NUM_MAX; i++) {
        obj = SaiNumObj[playerNo][i];

        if (obj != NULL) {
            for (j = 0; j < 2; j++) {
                if (obj->mdlId[j] > 0) {
                    GXColor color = BiriQBlack;

                    MBModelBiriQColorSet(obj->mdlId[j], FALSE, 0.0f, &color);
                }
            }
            if (obj->mdlId[2] >= 0) {
                MBEffectKill(obj->mdlId[2]);
                obj->mdlId[2] = -1;
            }
            SAI_NUM_WORK_GET(obj)->bendF = FALSE;
        }
    }
}

// MATCH HACK
static BOOL SaiNumStopCheckBonus(int playerNo)
{
    int i;
    OMOBJ *obj;
    OMOBJ **objP = SaiNumObj[playerNo];

    for (i = 0; i < SAI_NUM_MAX; i++, objP++) {
        obj = *objP;
        if (obj != NULL) {
            if (SAI_NUM_WORK_GET(obj)->updateF) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

/* Bonus version of SaiNumObjBendStart, walking the slots by index. */
// MATCH HACK
static void SaiNumObjBendStartBonus(int playerNo)
{
    int i;
    OMOBJ *obj;
    SAI_NUM_WORK *numWork;


    for (i = 0; i < SAI_NUM_MAX; i++) {
        obj = SaiNumObj[playerNo][i];

        if (obj != NULL) {
            numWork = SAI_NUM_WORK_GET(obj);

            numWork->updateF = TRUE;
            numWork->bendF = TRUE;
            numWork->time = 0;
            numWork->maxTime = 120;
            obj->mdlId[2] = MBEffectColorCreate(
                HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(DATANUM(8, 0x75)),
                    0x10000000, HEAP_DATA)),
                100, SaiMatchEffHook, 5, 0);
            Hu3DModelCameraSet(obj->mdlId[2], 2);
            Hu3DModelPosSet(obj->mdlId[2], obj->rot.x, obj->rot.y + 30.000002f,
                obj->rot.z + 50.0f);
            obj->objFunc = SaiNumObjBendExec;
        }
    }
}

static void SaiMatchBonus(SAI_WORK *work)
{
    static char SaiMatchCoinFmt[4] = "%d";
    int bonusNo;
    HuVecF posPlayer;
    int coin;
    int jingleNo;

    switch (work->max) {
        case 2:
            bonusNo = 0;
            jingleNo = 0x60;
            break;

        default:
            bonusNo = 1;
            jingleNo = 0x61;
            break;

        case 4:
            bonusNo = 2;
            jingleNo = 0x60;
            break;

        case 6:
            bonusNo = 3;
            jingleNo = 0x61;
            break;
    }
    if (work->result[0] == 7) {
        coin = SaiMatchBonusTbl[bonusNo * 2 + 1];
    } else {
        coin = SaiMatchBonusTbl[bonusNo * 2];
    }
    sprintf(SaiMatchCoinStr, SaiMatchCoinFmt, coin);
    MBMusPauseFadeOut(0, TRUE, 1000);
    MBPlayerPosGet(work->playerNo, &posPlayer);
    SaiNumObjBendStartBonus(work->playerNo);
    HuPrcSleep(10);
    MBMusJingleWait(MBMusJinglePlay((s16)jingleNo));
    MBMusPauseFadeOut(0, FALSE, 1000);
    MBAudFXPlay(0x347);
    MBWinCreate(1, MESSNUM(MESS_BOARD_OPE, 7), MBGuideSpeakerNoGet());
    MBTopWinInsertMesSet((u32)SaiMatchCoinStr, 0);
    MBTopWinWait();
    MBCoinAddExec(0, GwPlayer[work->playerNo].grp, coin, coin, 0, 0, 1, 0, 1, 1);
    SaiNumObjBendEndBonus(work->playerNo);
    while (!SaiNumStopCheckBonus(work->playerNo)) {
        HuPrcVSleep();
    }
    MBMusBoardPlay();
}

/* Team version of the match bonus: a flat 5 coins for the pair. */
static void SaiMatchBonusTeam(SAI_WORK *work)
{
    char coinStr[2] = "5";

    SaiNumObjBendStart(work->playerNo, SaiNumObjBendTeamExec);
    MBAudFXPlay(0x347);
    MBWinCreate(1, MESSNUM(MESS_BOARD_OPE, 8), MBGuideSpeakerNoGet());
    MBTopWinInsertMesSet((u32)coinStr, 0);
    MBTopWinWait();
    MBCoinAddExec(0, GwPlayer[work->playerNo].grp, 5, 5, 0, 0, 1, 0, 1, 1);
    SaiNumObjBendEnd(work->playerNo);
    while (!SaiNumStopCheckBonus(work->playerNo)) {
        HuPrcVSleep();
    }
}

static float SaiEffSpeedUnused(void)
{
    float rnd = SAI_RANDF();

    return 800.0f * (0.7f * rnd);
}

/* Effect hook that emits and animates sparkles around the result numbers. */
static void SaiMatchEffHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx)
{
    int i;
    int createNum = 3;
    MBEFFECTDATA *data;
    int animBank;
    int colorNo;
    float angle;
    register float magnitude;
    register float pitch;
    float speed;
    float ratio;
    HuVecF vec;

    if (effP->count == 0 || effP->mode != 0) {
        createNum = 0.5f * effP->num;
        effP->count = 1;
        effP->mode = 0;
        effP->blendMode = 1;
        effP->spawnOffsetY = 0.0f;
    }
    data = effP->data;
    for (i = 0; i < effP->num; i++, data++) {
        if (createNum <= 0) {
            break;
        }
        if (data->time == 0) {
            animBank = SaiMatchEffAnimBankTbl[MBRandMod(16)];
            data->rndNo = animBank;
            data->pos.z = 0.0f;
            data->pos.y = 0.0f;
            data->pos.x = 0.0f;
            data->pos.y += effP->spawnOffsetY;
            angle = 360.0f * SAI_RANDF();
            pitch = (1.6f * SAI_RANDF()) - 0.8f;
            magnitude = FloatAbs(pitch);
            pitch = 90.0f * (pitch * magnitude);
            data->vel.x = sin(M_PI * angle / 180.0) * cos(M_PI * pitch / 180.0);
            data->vel.y = sin(M_PI * pitch / 180.0);
            data->vel.z = cos(M_PI * angle / 180.0) * cos(M_PI * pitch / 180.0);
            speed = 0.016666668f * (100.0f + (100.0f * (2.0f * SAI_RANDF())));
            VECScale(&data->vel, &data->vel, speed);
            VECScale(&data->vel, &vec, 20.0f);
            VECAdd(&data->pos, &vec, &data->pos);
            VECScale(&data->vel, &data->vel, 0.25f);
            data->scale = SaiMatchEffScale[animBank] * (25.0f * (0.5f + (0.5f * SAI_RANDF())));
            data->param.x = data->scale;
            colorNo = MBRandMod(8);
            ratio = 0.2f + (0.5f * SAI_RANDF());
            data->color.r = ratio * (255.0f - SaiMatchEffColorTbl[colorNo].r)
                + SaiMatchEffColorTbl[colorNo].r;
            data->color.g = ratio * (255.0f - SaiMatchEffColorTbl[colorNo].g)
                + SaiMatchEffColorTbl[colorNo].g;
            data->color.b = ratio * (255.0f - SaiMatchEffColorTbl[colorNo].b)
                + SaiMatchEffColorTbl[colorNo].b;
            data->color.a = 150 + MBRandMod(70);
            data->alphaF = data->color.a;
            data->color.a = 0;
            data->rot.z = 0.0f;
            if (data->rndNo < 3) {
                data->rot.z = 360.0f * SAI_RANDF();
            }
            data->time = 15 + MBRandMod(15);
            createNum--;
        }
    }
    switch (effP->time) {
        case 0:
            data = effP->data;
            for (i = 0; i < effP->num; i++, data++) {
                if (data->time != 0) {
                    VECScale(&data->vel, &data->vel, 0.96f);
                    VECAdd(&data->pos, &data->vel, &data->pos);
                    data->vel.y += 0.08333334f;
                    data->scale -= 0.4f;
                }
            }
            break;

        case 1:
            data = effP->data;
            for (i = 0; i < effP->num; i++, data++) {
                if (data->time != 0) {
                    VECAdd(&data->pos, &data->vel, &data->pos);
                    data->vel.y += -0.41666672f;
                }
            }
            break;
    }
    data = effP->data;
    for (i = 0; i < effP->num; i++, data++) {
        if (data->time != 0) {
            data->time--;
            if (data->time < 10) {
                data->scale *= 0.7f;
                if (data->time == 0) {
                    data->color.a = 0;
                    data->scale = 0.0f;
                }
            } else {
                ratio = data->color.a;
                ratio += 1.0f + (0.2f * (data->alphaF - ratio));
                data->color.a = ratio;
            }
        }
    }
}

static HU3D_MODELID SaiInEffCreate(ANIMDATA *anim)
{
    int modelId;

    modelId = MBEffectColorCreate(anim, 100, SaiInEffHook, 5, 1);
    MBEffectAttrSet(modelId, 0x10);
    return modelId;
}

static HU3D_MODELID SaiInDotEffCreate(ANIMDATA *anim)
{
    int modelId;

    modelId = MBEffectColorCreate(anim, 150, SaiInDotEffHook, 5, 0);
    return modelId;
}

static void SaiHitEffSet(HU3D_MODELID modelId)
{
    HU3D_MODEL *modelP = &Hu3DData[modelId];
    MBEFFECT *effP = modelP->hookData;

    effP->mode = 1;
    effP->time = 1;
}

/* Effect hook for the die's entrance and impact particles. */
static void SaiInEffHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx)
{
    static u8 SaiInEffAnimTbl[8] = { 0, 1, 2, 3, 3, 3, 3, 3 };
    int i;
    int animBank;
    MBEFFECTDATA *data;
    HuVecF angles;
    float ratio;
    float speed;
    int colorNo;

    if (!effP->count || effP->mode != 0) {
        data = effP->data;
        switch (effP->time) {
            case 0:
                for (i = 0; i < effP->num; i++, data++) {
                    animBank = SaiInEffAnimTbl[MBRandMod(4)];
                    data->rndNo = animBank;
                    data->pauseF = TRUE;
                    colorNo = MBRandMod(8);
                    data->color.r = SaiInEffColorTbl[colorNo].r + MBRandMod(20);
                    data->color.g = SaiInEffColorTbl[colorNo].g + MBRandMod(20);
                    data->color.b = SaiInEffColorTbl[colorNo].b + MBRandMod(20);
                    data->color.a = 250;
                    data->pos.z = 0.0f;
                    data->pos.y = 0.0f;
                    data->pos.x = 0.0f;
                    angles.y = 360.0f * SAI_RANDF();
                    angles.x = (1.6f * SAI_RANDF()) - 0.8f;
                    ratio = FloatAbs(angles.x);
                    angles.x = angles.x * ratio;
                    angles.x = 90.0f * angles.x;
                    data->vel.x = sin(M_PI * angles.y / 180.0) * cos(M_PI * angles.x / 180.0);
                    data->vel.y = sin(M_PI * angles.x / 180.0);
                    data->vel.z = cos(M_PI * angles.y / 180.0) * cos(M_PI * angles.x / 180.0);
                    speed = 0.016666668f * (800.0f + (100.0f * (8.0f * SAI_RANDF())));
                    VECScale(&data->vel, &data->vel, speed);
                    data->scale = 60.0f * (0.5f + (0.7f * SAI_RANDF())) * SaiInEffScaleRatio[animBank];
                    data->param.x = data->scale;
                    data->scaleAdd = 0.5f;
                    data->rot.x = 360.0f * SAI_RANDF();
                    data->rot.y = 360.0f * SAI_RANDF();
                    data->rotZStep = 7.0f;
                    data->time = 20 + MBRandMod(20);
                    data->param.y = 0.0f;
                    data->param.z = 0.93f;
                }
                break;

            case 1:
                for (i = 0; i < effP->num; i++, data++) {
                    data->pos.z = 0.0f;
                    data->pos.y = 0.0f;
                    data->pos.x = 0.0f;
                    data->pos.y += 50.0f;
                    angles.y = 360.0f * SAI_RANDF();
                    angles.x = 0.7f + (0.3f * SAI_RANDF());
                    ratio = FloatAbs(angles.x);
                    angles.x = angles.x * ratio;
                    angles.x = 90.0f * angles.x;
                    data->vel.x = sin(M_PI * angles.y / 180.0) * cos(M_PI * angles.x / 180.0);
                    data->vel.y = sin(M_PI * angles.x / 180.0);
                    data->vel.z = cos(M_PI * angles.y / 180.0) * cos(M_PI * angles.x / 180.0);
                    speed = 0.016666668f * (300.0f + (100.0f * (3.0f * SAI_RANDF())));
                    VECScale(&data->vel, &data->vel, speed);
                    data->vel.y *= 1.5f;
                    data->scale = 0.7f * data->param.x;
                    data->scaleAdd = 0.3f;
                    if (data->color.r < 150) {
                        data->color.r -= 30;
                    }
                    if (data->color.g < 150) {
                        data->color.g -= 30;
                    }
                    if (data->color.b < 150) {
                        data->color.b -= 30;
                    }
                    data->color.a = 255;
                    data->time = 20 + MBRandMod(20);
                    data->param.y = -0.66666675f;
                    data->param.z = 1.0f;
                }
                break;
        }
        effP->count = TRUE;
        effP->mode = 0;
    }
    data = effP->data;
    for (i = 0; i < effP->num; i++, data++) {
        if (data->time != 0) {
            VECScale(&data->vel, &data->vel, data->param.z);
            VECAdd(&data->pos, &data->vel, &data->pos);
            data->vel.y += data->param.y;
            data->scale += data->scaleAdd;
            data->rot.z += data->rotZStep;
            data->time--;
            if (data->time < 10) {
                data->color.a *= 0.8f;
                if (data->time == 0) {
                    data->color.a = 0;
                    data->scale = 0.0f;
                }
            }
        }
    }
}

/* Effect hook that scatters and fades dots around the moving or hit die. */
static void SaiInDotEffHook(HU3D_MODEL *modelP, MBEFFECT *effP, Mtx mtx)
{
    int i;
    MBEFFECTDATA *data;
    float *scaleRatio;
    HuVecF angles;
    float ratio;
    float speed;
    int colorNo;

    if (!effP->count || effP->mode != 0) {
        data = effP->data;
        switch (effP->time) {
            case 0:
                for (i = 0, scaleRatio = SaiInDotEffScaleRatio; i < effP->num; i++, data++) {
                    data->rndNo = 4;
                    data->pos.x = data->pos.y = data->pos.z = 0.0f;
                    angles.y = 360.0f * SAI_RANDF();
                    angles.x = (1.6f * SAI_RANDF()) - 0.8f;
                    ratio = FloatAbs(angles.x);
                    angles.x = angles.x * ratio;
                    angles.x = 90.0f * angles.x;
                    data->vel.x = sin(M_PI * angles.y / 180.0) * cos(M_PI * angles.x / 180.0);
                    data->vel.y = sin(M_PI * angles.x / 180.0);
                    data->vel.z = cos(M_PI * angles.y / 180.0) * cos(M_PI * angles.x / 180.0);
                    speed = 0.016666668f * (500.0f + (100.0f * (9.0f * SAI_RANDF())));
                    VECScale(&data->vel, &data->vel, speed);
                    data->scale = 60.0f * (0.5f + (0.7f * SAI_RANDF())) * scaleRatio[4];
                    data->param.x = data->scale;
                    colorNo = MBRandMod(8);
                    ratio = 0.2f + (0.4f * SAI_RANDF());
                    data->color.r = ratio * (255.0f - SaiInDotEffColorTbl[colorNo].r)
                        + SaiInDotEffColorTbl[colorNo].r;
                    data->color.g = ratio * (255.0f - SaiInDotEffColorTbl[colorNo].g)
                        + SaiInDotEffColorTbl[colorNo].g;
                    data->color.b = ratio * (255.0f - SaiInDotEffColorTbl[colorNo].b)
                        + SaiInDotEffColorTbl[colorNo].b;
                    data->color.a = 100 + MBRandMod(50);
                    data->time = 20 + MBRandMod(20);
                }
                break;

            case 1:
                for (i = 0; i < effP->num; i++, data++) {
                    data->pos.x = data->pos.y = data->pos.z = 0.0f;
                    data->pos.y += 50.0f;
                    angles.y = 360.0f * SAI_RANDF();
                    angles.x = 0.7f + (0.3f * SAI_RANDF());
                    ratio = FloatAbs(angles.x);
                    angles.x = angles.x * ratio;
                    angles.x = 90.0f * angles.x;
                    data->vel.x = sin(M_PI * angles.y / 180.0) * cos(M_PI * angles.x / 180.0);
                    data->vel.y = sin(M_PI * angles.x / 180.0);
                    data->vel.z = cos(M_PI * angles.y / 180.0) * cos(M_PI * angles.x / 180.0);
                    speed = 0.016666668f * (300.0f + (100.0f * (3.0f * SAI_RANDF())));
                    VECScale(&data->vel, &data->vel, speed);
                    data->vel.y *= 1.5f;
                    data->scale = 0.8f * data->param.x;
                    data->color.a = 120 + MBRandMod(50);
                    data->time = 20 + MBRandMod(10);
                }
                break;
        }
        effP->count = TRUE;
        effP->mode = 0;
        effP->blendMode = 1;
    }
    switch (effP->time) {
        case 0:
            data = effP->data;
            for (i = 0, ratio = 0.15f; i < effP->num; i++, data++) {
                if (data->time != 0) {
                    VECScale(&data->vel, &data->vel, 0.92f);
                    VECAdd(&data->pos, &data->vel, &data->pos);
                    data->vel.y += -0.22222224f;
                    data->scale -= ratio;
                }
            }
            break;

        case 1:
            data = effP->data;
            for (i = 0; i < effP->num; i++, data++) {
                if (data->time != 0) {
                    VECAdd(&data->pos, &data->vel, &data->pos);
                    data->vel.y += -0.41666672f;
                }
            }
            break;
    }
    data = effP->data;
    for (i = 0; i < effP->num; i++, data++) {
        if (data->time != 0) {
            data->time--;
            if (data->time < 6) {
                data->color.a *= 0.7f;
                if (data->time == 0) {
                    data->color.a = 0;
                    data->scale = 0.0f;
                }
            }
        }
    }
}

/* Builds the puff and triangle effect state and display lists once before the roll. */
static void SaiObjEffCreate(SAI_WORK *work)
{
    int hitOrderTbl[20] = { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2 };
    int i2;
    int i3;
    int i;
    u32 idx1;
    u32 idx2;
    int swapValue;
    float yawAngle;
    SAI_EFF *eff;
    void *effBuf;
    void *dlBuf;
    u8 *dlAlloc;

    effBuf = HuMemDirectMallocNum(HEAP_HEAP, (SAI_EFF_PUFF_MAX + SAI_EFF_TRI_MAX) * sizeof(SAI_EFF),
        0x10000000);
    work->eff = eff = effBuf;
    memset(eff, 0, (SAI_EFF_PUFF_MAX + SAI_EFF_TRI_MAX) * sizeof(SAI_EFF));
    for (i = 0; i < SAI_EFF_PUFF_MAX; i++, eff++) {
        eff->rot.x = (SAI_RANDF() * 15.0f) + 30.0f;
        eff->rot.y = SAI_RANDF() * 360.0f;
        eff->radius = (1.0f + SAI_RANDF()) * 100.0f;
    }
    for (i3 = 0; i3 < 100; i3++) {
        idx1 = MBRandMod(SAI_EFF_TRI_MAX);
        idx2 = MBRandMod(SAI_EFF_TRI_MAX);
        swapValue = hitOrderTbl[idx1];
        hitOrderTbl[idx1] = hitOrderTbl[idx2];
        hitOrderTbl[idx2] = swapValue;
    }
    yawAngle = 0.0f;
    for (i2 = 0; i2 < SAI_EFF_TRI_MAX; i2++, eff++) {
        eff->rot.x = 0.0f;
        eff->rot.y = yawAngle;
        eff->radius = 150.0f;
        eff->scale.x = SaiInEffRotYRatio[hitOrderTbl[i2]];
        eff->scale.y = 1.0f;
        eff->scale.z = 1.0f + (2.0f * SAI_RANDF());
        yawAngle += (360.0f * eff->scale.x) / 12.0f;
    }
    dlAlloc = HuMemDirectMallocNum(HEAP_HEAP, 4096, 0x10000000);
    dlBuf = dlAlloc;
    DCInvalidateRange(dlBuf, 4096);
    GXBeginDisplayList(dlBuf, 4096);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(-20.0f, 0.0f, -20.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(20.0f, 0.0f, -20.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(20.0f, 0.0f, 20.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(-20.0f, 0.0f, 20.0f);
    GXTexCoord2f32(0.0f, 1.0f);
    GXEnd();
    work->dlSize = GXEndDisplayList();
    work->dlBuf = HuMemDirectMallocNum(HEAP_HEAP, work->dlSize, 0x10000000);
    memcpy(work->dlBuf, dlBuf, work->dlSize);
    HuMemDirectFree(dlBuf);
    DCFlushRangeNoSync(work->dlBuf, work->dlSize);
    work->animEffPuff = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(DATANUM(8, 0x6E)),
        0x10000000, HEAP_DATA));
    work->animEffTri = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(DATANUM(8, 0x73)),
        0x10000000, HEAP_DATA));
}

static void SaiObjEffKill(SAI_WORK *work)
{
    if (work->dlBuf != NULL) {
        HuMemDirectFree(work->dlBuf);
        work->dlBuf = NULL;
    }
    if (work->eff != NULL) {
        HuMemDirectFree(work->eff);
        work->eff = NULL;
    }
    if (work->animEffPuff != NULL) {
        HuSprAnimKill(work->animEffPuff);
        work->animEffPuff = NULL;
    }
    if (work->animEffTri != NULL) {
        HuSprAnimKill(work->animEffTri);
        work->animEffTri = NULL;
    }
}

/* Model hook that draws the expanding puff around a die impact. */
static void SaiObjEffPuffDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    int i;
    OMOBJ *obj = modelP->hookData;
    SAI_WORK *work = obj->data;
    GXColor color = { 0, 0, 0, 255 };
    SAI_EFF *eff;
    float time = work->puffTime / 45.0f;

    if (time > 1.0f) {
        time = 1.0f;
    }
    HuSprTexLoad(work->animEffPuff, 0, GX_TEXMAP0, GX_REPEAT, GX_REPEAT, GX_NEAR);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP,
        GX_AF_NONE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ONE);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    color.a = (1.0f - time) * 255.0f;
    GXSetTevColor(GX_TEVREG0, color);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetCullMode(GX_CULL_NONE);
    for (eff = work->eff, i = 0; i < SAI_EFF_PUFF_MAX; i++, eff++) {
        Mtx modelview;
        Mtx rot;
        Mtx trans;
        HuVecF pos;
        static HuVecF back = { 0, 0, -1 };

        mtxRot(rot, eff->rot.x, eff->rot.y, eff->rot.z);
        MTXMultVec(rot, &back, &pos);
        VECScale(&pos, &pos, sin(M_PI * (time * 90.0f) / 180.0) * eff->radius);
        MTXTrans(trans, obj->trans.x + pos.x, obj->trans.y + pos.y + 50.0f, obj->trans.z + pos.z);
        MTXConcat(trans, rot, modelview);
        MTXConcat(*mtx, modelview, modelview);
        GXLoadPosMtxImm(modelview, GX_PNMTX0);
        GXCallDisplayList(work->dlBuf, work->dlSize);
    }
    if (!MBPauseFlagCheck()) {
        if (++work->puffTime >= 45u) {
            modelP->attr |= 1;
        }
    }
}

/* Model hook that draws the bright triangles around a die impact. */
static void SaiObjEffTriDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    int i;
    OMOBJ *obj = modelP->hookData;
    SAI_WORK *work = obj->data;
    GXColor color = { 255, 192, 64, 255 };
    float time = work->triTime / 16.0f;
    float alpha;
    SAI_EFF *eff;

    if (time > 1.0f) {
        time = 1.0f;
    }
    HuSprTexLoad(work->animEffTri, 0, GX_TEXMAP0, GX_REPEAT, GX_REPEAT, GX_NEAR);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP,
        GX_AF_NONE);
    alpha = 255.0f * (4.0f * (1.0f - time));
    if (alpha > 255.0f) {
        alpha = 255.0f;
    }
    color.a = alpha;
    GXSetChanMatColor(GX_COLOR0A0, color);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetCullMode(GX_CULL_BACK);
    for (eff = work->eff + SAI_EFF_PUFF_MAX, i = 0; i < SAI_EFF_TRI_MAX; i++, eff++) {
        Mtx modelview;
        Mtx trans;
        Mtx rot;
        Mtx scale;
        HuVecF pos;
        static HuVecF back = { 0, 0, -1 };

        MTXScale(scale, (2.0f * eff->scale.x) + time, 2.0f * eff->scale.y, 2.0f * eff->scale.z);
        mtxRot(rot, eff->rot.x, eff->rot.y, eff->rot.z);
        MTXMultVec(rot, &back, &pos);
        VECScale(&pos, &pos, sin(M_PI * (time * 90.0f) / 180.0) * eff->radius);
        MTXTrans(trans, obj->trans.x + pos.x, obj->trans.y + pos.y - 50.0f, obj->trans.z + pos.z);
        MTXConcat(rot, scale, modelview);
        MTXConcat(trans, modelview, modelview);
        MTXConcat(*mtx, modelview, modelview);
        GXLoadPosMtxImm(modelview, GX_PNMTX0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(-20.0f, 0.0f, -30.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(20.0f, 0.0f, -30.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(20.0f, 0.0f, 10.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(-20.0f, 0.0f, 10.0f);
        GXTexCoord2f32(0.0f, 1.0f);
        GXEnd();
    }
    if (!MBPauseFlagCheck()) {
        if (++work->triTime >= 16) {
            modelP->attr |= 1;
        }
    }
}

static float SaiCloudRotYRatio2[3] = { 1.0f / 1.0f, 1.0f / 2.0f, 1.0f / 3.0f };

/* Saves a digit mesh and its bottom-to-top bend weights. */
static SAI_NUM_VTX *SaiNumObjMdlCopy(int modelId)
{
    HU3D_MODEL *model = &Hu3DData[modelId];
    HSF_DATA *hsf = model->hsf;
    HSF_OBJECT *obj = hsf->object;
    HuVecF *pos;
    SAI_NUM_VTX *vtx;
    int size;
    SAI_NUM_VTX *vtxBuf;
    int i, j;
    float posMin;
    float posMax;
    float sizeY;

    for (i = 0; i < hsf->objectNum; i++, obj++) {
        if (obj->type == 2) {
            size = obj->mesh.vertex->count * sizeof(SAI_NUM_VTX);
            pos = obj->mesh.vertex->data;
            posMin = posMax = pos->y;
            pos++;
            for (j = 1; j < obj->mesh.vertex->count; j++, pos++) {
                if (pos->y > posMax) {
                    posMax = pos->y;
                }
                if (pos->y < posMin) {
                    posMin = pos->y;
                }
            }
            sizeY = posMax - posMin;
            vtxBuf = vtx = HuMemDirectMallocNum(HEAP_DATA, size, model->mallocNo);
            pos = obj->mesh.vertex->data;
            for (j = 0; j < obj->mesh.vertex->count; j++, pos++, vtx++) {
                vtx->pos = *pos;
                vtx->weight = (pos->y - posMin) / sizeY;
            }
            break;
        }
    }
    return vtxBuf;
}

/* Blends each vertex's bottom and top transforms every frame. */
static void SaiNumObjMdlBend(int modelId, SAI_NUM_VTX *vtx, Mtx bottomMtx, Mtx topMtx)
{
    HU3D_MODEL *model = &Hu3DData[modelId];
    HSF_DATA *hsf = model->hsf;
    int i, j;
    HSF_OBJECT *obj = hsf->object;

    for (i = 0; i < hsf->objectNum; i++, obj++) {
        if (obj->type == 2) {
            HuVecF *pos;

            pos = obj->mesh.vertex->data;
            for (j = 0; j < obj->mesh.vertex->count; j++, vtx++, pos++) {
                HuVecF bottomPos, topPos;

                MTXMultVec(bottomMtx, &vtx->pos, &bottomPos);
                MTXMultVec(topMtx, &vtx->pos, &topPos);
                pos->x = bottomPos.x + (vtx->weight * (topPos.x - bottomPos.x));
                pos->y = bottomPos.y + (vtx->weight * (topPos.y - bottomPos.y));
                pos->z = bottomPos.z + (vtx->weight * (topPos.z - bottomPos.z));
            }
            DCStoreRangeNoSync(obj->mesh.vertex->data, obj->mesh.vertex->count * sizeof(HuVecF));
            break;
        }
    }
}

/* Shows the roll's total as coin digits beside a board NPC. */
OMOBJ *MBSaiSNpcNumObjCreate(HuVecF *pos, HuVecF *offset, int value, BOOL flagF, int color)
{
    OMOBJ *obj;
    SAI_SNPC_NUM_WORK *work;
    HuVecF posSum;
    HuVecF posNorm;
    int i;
    HU3D_MODELID modelId;

    obj = omAddObjEx(MBObjMan, 32258, 20, 0, -1, SaiSNpcNumUpdate);
    omSetStatBit(obj, 0x100);
    work = SAI_SNPC_NUM_WORK_GET(obj);
    work->dispF = TRUE;
    work->killF = FALSE;
    work->unusedFlag = flagF;
    work->value = value;
    for (i = 0; i < 20; i++) {
        MBCoinMdlLayerSet(modelId = MBCoinMdlCreate(i % 10, color), 4);
        MBCoinMdlDispSet(modelId, FALSE);
        obj->mdlId[i] = modelId;
    }
    VECAdd(pos, offset, &posSum);
    MB3DtoPosNorm(&posSum, 1, &posNorm);
    obj->rot.z = posNorm.z;
    SaiVecCopy(pos, &obj->trans);
    SaiVecCopy(offset, &obj->scale);
    return obj;
}

static void SaiSNpcNumUpdate(OMOBJ *obj)
{
    int digitNum = 0;
    SAI_SNPC_NUM_WORK *work = SAI_SNPC_NUM_WORK_GET(obj);
    HU3D_CAMERA *cameraP = &Hu3DCamera[0];
    HU3D_CAMERA *camera2P = &Hu3DCamera[2];
    int i;
    HuVecF pos;
    HuVecF posNorm;
    float scaleX;
    float scaleY;
    float pitchAngle;
    float tanFov;
    float scale;

    if (work->killF || MBKillCheck()) {
        for (i = 0; i < 20; i++) {
            if (obj->mdlId[i] != -1) {
                MBCoinMdlNumDec(obj->mdlId[i]);
            }
        }
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (MBPauseFlagCheck()) {
        return;
    }
    VECAdd(&obj->trans, &obj->scale, &pos);
    MB3DtoPosNorm(&pos, 1, &posNorm);
    posNorm.z = obj->rot.z;
    tanFov = sin(M_PI * (camera2P->fov * 0.5f) / 180.0) / cos(M_PI * (camera2P->fov * 0.5f) / 180.0);
    scaleX = 1.2f * (tanFov * -posNorm.z);
    scaleY = tanFov * -posNorm.z;
    posNorm.x *= scaleX;
    posNorm.y *= scaleY;
    SaiVecCopy(&posNorm, &pos);
    MBCameraRotGet(&posNorm);
    pitchAngle = -posNorm.x;
    for (i = 0; i < 20; i++) {
        MBCoinMdlDispSet(obj->mdlId[i], FALSE);
    }
    if (work->dispF) {
        int modelNo;

        scale = sin(M_PI * (cameraP->fov * 0.5f) / 180.0) / cos(M_PI * (cameraP->fov * 0.5f) / 180.0);
        scale = tanFov / scale;
        modelNo = work->value / 10;
        if (modelNo != 0) {
            MBCoinMdlDispSet(obj->mdlId[modelNo], TRUE);
            MBCoinMdlPosSet(obj->mdlId[modelNo], pos.x - (60.000004f * scale), pos.y, pos.z);
            MBCoinMdlRotSet(obj->mdlId[modelNo], pitchAngle, 0.0f, 0.0f);
            MBCoinMdlScaleSet(obj->mdlId[modelNo], scale, scale, scale);
            digitNum++;
        }
        modelNo = (work->value % 10) + 10;
        if (modelNo != 0) {
            MBCoinMdlDispSet(obj->mdlId[modelNo], TRUE);
            if (digitNum == 0) {
                MBCoinMdlPosSet(obj->mdlId[modelNo], pos.x, pos.y, pos.z);
            } else {
                MBCoinMdlPosSet(obj->mdlId[modelNo], pos.x + (60.000004f * scale), pos.y, pos.z);
            }
            MBCoinMdlRotSet(obj->mdlId[modelNo], pitchAngle, 0.0f, 0.0f);
            MBCoinMdlScaleSet(obj->mdlId[modelNo], scale, scale, scale);
        }
    }
}

void MBSaiSNpcNumKill(OMOBJ *obj)
{
    SAI_SNPC_NUM_WORK_GET(obj)->killF = TRUE;
}

void MBSaiSNpcNumDispSet(OMOBJ *obj, BOOL dispF)
{
    SAI_SNPC_NUM_WORK_GET(obj)->dispF = dispF;
}

void MBSaiSNpcNumSet(OMOBJ *obj, int value)
{
    SAI_SNPC_NUM_WORK_GET(obj)->value = (u8)value;
}

void MBSaiSNpcNumPosSet(OMOBJ *obj, HuVecF *pos)
{
    SaiVecCopy(pos, &obj->trans);
}

void MBSaiSNpcNumOfsSet(OMOBJ *obj, HuVecF *offset)
{
    SaiVecCopy(offset, &obj->scale);
}

void MBSaiSNpcNumOfsGet(OMOBJ *obj, HuVecF *offset)
{
    SaiVecCopy(&obj->scale, offset);
}
