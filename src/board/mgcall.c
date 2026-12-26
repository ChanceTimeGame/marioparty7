/* Board minigame call: team layout, minigame type roll, minigame list roulette, battle, and handoff to the minigame overlay. */
#include "dolphin.h"
#include "dolphin/math.h"
#include "string.h"
#include "game/data.h"
#include "game/charman.h"
#include "game/esprite.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/memory.h"
#include "game/mic.h"
#include "game/mgdata.h"
#include "game/object.h"
#include "game/process.h"
#include "game/board/main.h"
#include "game/board/guide.h"
#include "game/board/model.h"
#include "game/board/window.h"

#define MG_LIST_PRIO 257
#define MG_OBJ_PRIO_TOP (-32768)
#define MG_EXPLODE_MAX 64
#define MG_FLAG_MIC_ONLY 0x200
#define MG_FLAG_NO_BOARD 0x80
#define MG_FLAG_LIST 0x1000

typedef struct MgCallWork_s {
    /* 0x00 */ int type;
    /* 0x04 */ int listType; /* type shown in the type telop and used to build the list */
    /* 0x08 */ s16 sprId[9];
    /* 0x1A */ s16 unk1A[3];
    /* 0x20 */ OMOBJ *listObj[4];
    /* 0x30 */ s16 battleSprId[3];
    /* 0x36 */ s16 battleNameSprId[3];
    /* 0x3C */ s16 battleWinId[3];
    /* 0x42 */ s16 masuNo;
} MGCALLWORK;

/* Work of one minigame name window in the roulette; lives in OMOBJ.data (0x18 bytes). */
typedef struct MgListWork_s {
    /* 0x00 */ unsigned killF : 1;
    /* 0x00 */ unsigned slideF : 1;
    /* 0x00 */ unsigned mode : 3;
    /* 0x00 */ unsigned no : 3;
    /* 0x01 */ unsigned dispF : 1;
    /* 0x02 */ s16 winNo;
    /* 0x04 */ s16 sprId;
    /* 0x06 */ s16 time;
    /* 0x08 */ s16 maxTime;
    /* 0x0C */ int hiddenMes;
    /* 0x10 */ float baseX;
    /* 0x14 */ float baseY;
} MGLISTWORK;

/* Work of the type telop and the VS banner; lives in OMOBJ.data. */
typedef struct MgTypeTelop_s {
    /* 0x00 */ int type;
    /* 0x04 */ int sprId;
    /* 0x08 */ int mode;
    /* 0x0C */ int time;
    /* 0x10 */ int unk10;
    /* 0x14 */ int flag;
    /* 0x18 */ float scaleBase;
} MGTYPETELOP;

/* One burst sprite of the VS banner explosion (64 per object). */
typedef struct MgCallExplode_s {
    /* 0x00 */ BOOL activeF;
    /* 0x04 */ int sprId;
    /* 0x08 */ int time;
    /* 0x0C */ int maxTime;
    /* 0x10 */ float scaleStep;
    /* 0x14 */ float scaleBase;
    /* 0x18 */ float zRotStep;
    /* 0x1C */ HuVecF pos;
    /* 0x28 */ HuVecF vel;
    /* 0x34 */ float scaleX;
    /* 0x38 */ float scaleY;
    /* 0x3C */ u32 unk3C;
    /* 0x40 */ u32 unk40;
    /* 0x44 */ u32 unk44;
    /* 0x48 */ float zRot;
} MGCALLEXPLODE;

extern GWPLAYER GwPlayer[8];
extern GWPLAYERCONF GwPlayerConf[8];

/* Board engine entry points used here. */
void *MBCameraGet(void);
void MBPauseDisableSet(BOOL disable);
void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
void MBStatusCapsuleDispSet(int no, BOOL dispF);
void MBStatusDispForceSetAll(BOOL dispF);
void MBPlayerDispSet(int playerNo, BOOL dispF);
u16 MBMasuMoveFlagGet(s16 masuId);
s32 MBMasuNumGet(void);
void MBCameraMasuViewSet(s16 masuId, int unk, HuVecF *offset, float zoom, float time, int frame);
void MBCameraMotionWait(void);
void MBWipeFadeIn(void);
void MBStatusPosOnGet(int no, HuVec2f *pos);
void MBStatusPosGet(int no, HuVec2f *pos);
void MBStatusMoveSet(int no, HuVec2f *from, HuVec2f *to, int mode, int time);
void MBStatusNoMoveSet(int no, HuVec2f *from, HuVec2f *to, int mode, int time);
BOOL MBStatusOffCheckAll(void);
int MBStatusColorGet(int no);
void MBStatusColorSet(int no, int color);
void MBStatusRainbowSet(int no, float rate, int color);
int MBAudFXPlay(s16 seId);
int MBPlayerMaxCoinGet(void);
void MBMusFadeOutSpeed(int streamNo, int speed);
void MBMusFadeOut(int streamNo);
BOOL MBMusCheck(int streamNo);
void MBMusPlay(int streamNo, int musNo, int vol, int unk);
void MBPlayerCoinAdd(int playerNo, int coin);
int MBGuideSpeakerNoGet(void);
void MBDataClose(void);
void MBOvlCall(OMOVL ovl);
s32 MBBoardDataNumGet(s32 dataNo);
BOOL MBKillCheck(void);
u32 MBRandMod(u32 range);
#define MBRandF() (MBRandMod(0x10000000) * (1.0f / (1 << 28)))
int MBLanguageGet(void);
int MBPlayerGrpFindPlayer(int grp, int idx);
BOOL MBPlayerMoveFlagTeamCheck(int playerNo);
void MBCapsuleEffColorSet(u8 *color, int no);
void MBCoinAddAllExec(int unk0, int *change, int *changeAlt, int unk3, int unk4, int unk5, int unk6, int unk7);
void MBStatusDispSetAll(BOOL dispF);
int MBPlayerCoinGet(int playerNo);
int MBPlayerGrpPlayerGet(int grp);
void MBWipeCreate(int type, int mode, int time);
void MBWipeSpecialWait(void);
int MBWipeSpecialStatGet(void);
void MBAudFXStopAll(int speed);
void MBDataAsyncWait(s32 statId);
s32 MBDataDirReadAsync(s32 dataNum);

#define MG_STATUS_MOVE_SIN 1
#define MG_MSG(grp, no) (((grp) << 16) | (no))

/* Team backup of the player (2 bits straddling GWPLAYER bytes 0xD and 0xE). */
static s32 MgCallMain(void);
static s32 MgCallSingleMain(void);
static int MgCallLayoutMain(int *colorIn);
static int MgCallMgTypeGet(int *color);
static int MgListExec(int type, MGCALLWORK *work);
static int MgMicListExec(int type, MGCALLWORK *work);
static int MgListMain(int type, MGCALLWORK *work, BOOL micF, BOOL listF);
static int MgListHeightGet(int type, int height, s16 *noTbl);
static int MgMicListHeightGet(int type, int height, s16 *noTbl);
static void MgListUpdate(OMOBJ *obj);
static void MgCallSlideSet(OMOBJ *obj);
static void MgCallFocusSet(OMOBJ *obj);
static BOOL MgCallSlideCheck(OMOBJ *obj);
static int MgCallBattleExec(MGCALLWORK *work);
static int MgCallBattleSelectExec(MGCALLWORK *work, int listNum, s16 *list);
static BOOL MgCallPlayCheck(int type, s16 no);
static int MgCallBattleCoinGet(void);
static void MgCallNext(int type, int mgNo);
static void BattleSelectShrinkStart(void);
static void BattleSelectShrinkUpdate(OMOBJ *obj);
static void BattleSelectSprSet(MGCALLWORK *work, int no, HuVec2f *pos, HuVec2f *winOfs, HuVec2f *winScale);
static void BattleSelectSprPriSet(MGCALLWORK *work, int no, int pri);
static void BattleSelectShrinkSet(MGCALLWORK *work, int no, float scaleMax, HuVec2f *pos, HuVec2f *winOfs, HuVec2f *winScale, int time);
u16 MBPadBtnDown(int padNo);
BOOL MBPadBtnADown(int padNo);
int sprintf(char *s, const char *fmt, ...);
static void MgCallExplodeUpdate(OMOBJ *obj);
int MBMgCallExplodeCreate(void);
int MBMgCallListHeightGet(int type, BOOL listF);
int MBMgCallListHeightGet2(int type);
void MBMgCallSingleFlag(int playerNo, BOOL flag);
static void MgCallExplodePosSet(float x, float y);
static int MgCallExplodeNumGet(void);
static void MgCallDataInit(MGCALLWORK *work);
static void MgCallDataClose(MGCALLWORK *work);
static int MgCallPlayerGet(int *playerTbl);
struct MgCallBattlePlayer_s;
static void BattleSelectKaoSprPosSet(struct MgCallBattlePlayer_s *battlePlayer, int x, int y);

static void MgCallGroupClear(void);
static void MgCallGroupFix(int type);
static int MgTypeTelopCreate(int type, int flag);
static void MgTypeTelopUpdate(OMOBJ *obj);
static void MgTypeTelopWait(void);
static void MgTypeTelopDrop(void);
static int MgCallVsSprCreate(void);
static void MgCallVsSprUpdate(OMOBJ *obj);
static void MgCallVsSprScale(void);
static void MgCallVsSprScaleRot(void);

static const HuVec2f StatusPos4PBase[4] = {
    { 176.0f, 184.0f },
    { 400.0f, 184.0f },
    { 176.0f, 296.0f },
    { 400.0f, 296.0f },
};

static const HuVec2f StatusPos1Vs3Base[4] = {
    { 176.0f, 240.0f },
    { 400.0f, 150.0f },
    { 400.0f, 240.0f },
    { 400.0f, 330.0f },
};

static const HuVec2f StatusPos2Vs2Base[4] = {
    { 176.0f, 190.0f },
    { 176.0f, 290.0f },
    { 400.0f, 190.0f },
    { 400.0f, 290.0f },
};

static const HuVec2f StatusPosKettouBase[2] = {
    { 152.0f, 240.0f },
    { 424.0f, 240.0f },
};

static s16 MgPlayListOfsTbl[12];
static s16 MgPlayListSingle[6];
static s16 MgPlayList4P[16];
static s16 MgPlayList1Vs3[6];
static s16 MgPlayList2Vs2[6];
static s16 MgPlayListDuel[14];
static HuVec2f MgStatusPos4P[4];
static HuVec2f MgStatusPos1Vs3[4];
static HuVec2f MgStatusPos2Vs2[4];
static s16 MgCallGrpNo[8];
static OMOBJ *MgListObj[4];

static s16 MgPlayListBattle[2];
static s16 MgCallListNo;
static OMOBJ *BattleSelectShrinkObj;
static OMOBJ *MgCallVsSprObj;
static OMOBJ *MgTypeTelopObj;
static OMOBJ *MgCallExplodeObj;
static s32 MgCallListF;
static s32 SingleLockUseF;

static s16 *MgCallPlayTbl[11] = {
    MgPlayList4P, MgPlayList1Vs3, MgPlayList2Vs2, MgPlayListBattle, NULL, NULL,
    MgPlayListDuel, NULL, MgPlayListSingle, NULL, NULL,
};

static int MgCallPlayNumTbl[11] = { 16, 6, 6, 2, 0, 0, 14, 0, 6, 0, 0 };

static int MgCallColorChanceTbl[6] = { 60, 10, 30, 30, 40, 30 };

static u32 MgCallDataDir = -1;
static char MgCallHiddenName[] = "\303\303\303\303\303\303\303";
static char MgCallHiddenNameJp[] = "]\303^";
static int MgCallLayoutData[2] = { 2, 1 };

typedef struct MgPackType_s {
    int pack;
    u8 flag;
} MGPACKTYPE;

/* One player (or team) cursor in the battle minigame selection; size 0x1C. */
typedef struct MgCallBattlePlayer_s {
    /* 0x00 */ unsigned killF : 1;
    /* 0x02 */ s16 cursorSprId;
    /* 0x04 */ s16 charSprId[2]; /* second one is -1 outside team mode */
    /* 0x08 */ s16 cursorPos;
    /* 0x0A */ s16 cursorPosPrev;
    /* 0x0C */ s16 time;
    /* 0x0E */ s16 maxTime;
    /* 0x10 */ s16 comSelectPos;
    /* 0x12 */ s16 comBtnTime;
    /* 0x14 */ s16 playerNo[2];
    /* 0x18 */ s16 comF;
    /* 0x1A */ s16 grp;
} MGCALLBATTLEPLAYER;

/* Work of the shrink-to-center object of the chosen battle minigame; lives in OMOBJ.data. */
typedef struct BattleSelectShrink_s {
    /* 0x00 */ MGCALLWORK *work;
    /* 0x04 */ int no;
    /* 0x08 */ float scaleMax;
    /* 0x0C */ HuVec2f pos;
    /* 0x14 */ HuVec2f winOfs;
    /* 0x1C */ HuVec2f winScale;
    /* 0x24 */ int time;
    /* 0x28 */ int maxTime;
    /* 0x2C */ BOOL stopF;
} BATTLESELECTSHRINK;

typedef struct MgCallSingleType_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int type;
    /* 0x08 */ int dataNum;
    /* 0x0C */ int bank;
} MGCALLSINGLETYPE;

#define MG_GROUP_MOVE(src, dst, n, idx)                       \
    do {                                                      \
        GwPlayerConf[n] = (src)[idx];                         \
        MgCallGrpNo[n] = idx;                                 \
        n++;                                                  \
        (src)[idx].charNo = -1;                                  \
    } while (0)

/* View of GWPLAYER up to the word at 0xC; the team backup bits straddle the unkD and unkE bitfields. */
typedef struct MgPlayerView_s {
    /* 0x00 */ u8 pad[0xC];
    /* 0x0C */ u32 padC : 15;
    /* 0x0C */ u32 teamBackup : 2;
    /* 0x0C */ u32 padE : 15;
} MGPLAYERVIEW;

/* Fades out the board music (waiting up to 600 frames) and starts the minigame call music. */
static inline void MgCallMusChange(void)
{
    int i;

    MBMusFadeOutSpeed(0, 1000);
    for (i = 0; (u32)i < 600; i++) {
        if (!MBMusCheck(0)) {
            break;
        }
        HuPrcVSleep();
    }
    if (MBMusCheck(0)) {
        MBMusFadeOut(0);
    }
    MBMusPlay(0, 0x11, 127, 0);
}

static inline int MgComDifGet(void)
{
    return GwSystem.unk1;
}

static inline int MgPlayerGrpGet(int player)
{
    return GwPlayer[player].grp;
}

static inline void *MgMalloc(u32 size)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
}

static inline void MgPlayerTeamBackupSet(GWPLAYER *player, int team)
{
    ((MGPLAYERVIEW *)player)->teamBackup = team;
}

/* Saves the player's current team in the backup bits. */
static inline void MgPlayerTeamBackup(int player)
{
    MgPlayerTeamBackupSet(&GwPlayer[player], GwPlayer[player].team);
}


void MBMgCallInit(void)
{
    int i;

    for (i = 0; i < 12; i++) {
        MgPlayListOfsTbl[i] = 0;
    }
    memset(MgPlayListSingle, 0, sizeof(MgPlayListSingle));
    memset(MgPlayList4P, 0, sizeof(MgPlayList4P));
    memset(MgPlayList1Vs3, 0, sizeof(MgPlayList1Vs3));
    memset(MgPlayList2Vs2, 0, sizeof(MgPlayList2Vs2));
    memset(MgPlayListBattle, 0, sizeof(MgPlayListBattle));
    memset(MgPlayListDuel, 0, sizeof(MgPlayListDuel));
    memcpy(MgStatusPos4P, StatusPos4PBase, sizeof(MgStatusPos4P));
    memcpy(MgStatusPos1Vs3, StatusPos2Vs2Base, sizeof(MgStatusPos1Vs3));
    memcpy(MgStatusPos2Vs2, StatusPos1Vs3Base, sizeof(MgStatusPos2Vs2));
    for (i = 0; i < MBPlayerNum; i++) {
        MgCallGrpNo[i] = i;
    }
}

s32 MBMgCall(void)
{
    BOOL partyF;

    MBMusBoardPlay();
    partyF = GwSystem.partyF;
    if (partyF) {
        return MgCallMain();
    } else {
        return MgCallSingleMain();
    }
}

static s32 MgCallMain(void)
{
    MGCALLWORK work;
    MGCALLWORK *workP;
    void *cameraP;
    HuVec2f statusPos;
    HuVecF pos;
    int playerTbl0[8];
    int playerTbl1[8];
    BOOL micF;
    BOOL specialF;
    int result;
    int i;
    int spaceNo;
    BOOL battleF;
    int grp0Num;
    int grp1Num;
    BOOL micOkF;

    workP = &work;
    battleF = FALSE;
    micF = FALSE;
    micOkF = TRUE;
    specialF = FALSE;
    cameraP = MBCameraGet();
    MBPauseDisableSet(TRUE);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerMotionShiftSet(i, 1, 0.0f, 8.0f, (1 << 30) | (1 << 0));
    }
    MgCallDataInit(&work);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusCapsuleDispSet(i, FALSE);
    }
    MBStatusDispForceSetAll(TRUE);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    for (i = 1; i < MBMasuNumGet(); i++) {
        if (MBMasuMoveFlagGet(i) & 0x8000) {
            break;
        }
    }
    if (i < MBMasuNumGet()) {
        spaceNo = i;
    } else {
        spaceNo = 1;
    }
    pos.x = pos.z = 0.0f;
    pos.y = 100.0f;
    MBCameraMasuViewSet(spaceNo, 0, &pos, 1800.0f, -1.0f, -1);
    MBCameraMotionWait();
    workP->masuNo = spaceNo;
    MBWipeFadeIn();
    if (MBPlayerTurnNum != 2) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            MBStatusPosOnGet(i, &statusPos);
            MBStatusMoveSet(i, &statusPos, (HuVec2f *)&StatusPos4PBase[i], MG_STATUS_MOVE_SIN, 15);
        }
    } else {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            MBStatusPosOnGet(i, &statusPos);
            MBStatusNoMoveSet(i, &statusPos, (HuVec2f *)&StatusPosKettouBase[i], MG_STATUS_MOVE_SIN, 15);
        }
    }
    MBAudFXPlay(0x45B);
    MgCallVsSprCreate();
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    workP->type = MgCallLayoutMain(NULL);
    MBAudFXPlay(0x45C);
    MgCallVsSprScale();
    HuPrcSleep(24);
    specialF = FALSE;
    battleF = FALSE;
    micF = FALSE;
    micOkF = TRUE;
    if (HuMCMicGet() == 0) {
        micOkF = FALSE;
    }
    if (workP->type == MG_TYPE_1VS3) {
        grp0Num = grp1Num = 0;
        for (i = 0; i < MBPlayerNum; i++) {
            if (GwPlayerConf[i].grp == 0) {
                playerTbl0[grp0Num] = i;
                grp0Num++;
            }
            if (GwPlayerConf[i].grp == 1) {
                playerTbl1[grp1Num] = i;
                grp1Num++;
            }
        }
        if (grp0Num == 1 && GwPlayer[playerTbl0[0]].comF) {
            micOkF = FALSE;
        }
        if (grp1Num == 1 && GwPlayer[playerTbl1[0]].comF) {
            micOkF = FALSE;
        }
    }
    GwSystem.unkD_0++;
    if (GWTeamFGet() && MBPlayerTurnNum == 4) {
        if (MBRandMod(0x10000000) * (1.0f / (1 << 28)) * 100.0f < 30.0f || GwSystem.unkD_0 >= 3) {
            GwSystem.unkD_0 = 0;
            specialF = TRUE;
        }
    }
    if ((workP->type == MG_TYPE_4P || workP->type == MG_TYPE_1VS3) && micOkF) {
        if (MBRandMod(0x10000000) * (1.0f / (1 << 28)) * 100.0f < 20.0f) {
            micF = TRUE;
        }
    }
    if (workP->type == MG_TYPE_4P && MBPlayerTurnNum == 4) {
        if (MBRandMod(0x10000000) * (1.0f / (1 << 28)) * 100.0f < 10.0f && MBPlayerMaxCoinGet() >= 10) {
            battleF = TRUE;
        }
    }
    if (MBPlayerTurnNum < 4) {
        battleF = FALSE;
    }
    if (specialF) {
        workP->listType = 8;
    } else if (micF) {
        workP->listType = 11;
    } else if (battleF) {
        workP->listType = MG_TYPE_BATTLE;
    } else {
        workP->listType = workP->type;
    }
    if (workP->listType == 8 || workP->listType == MG_TYPE_BATTLE || workP->listType == 11) {
        MgTypeTelopCreate(workP->listType, TRUE);
    } else {
        MgTypeTelopCreate(workP->listType, FALSE);
    }
    MgTypeTelopWait();
    MBAudFXPlay(0x45D);
    MgCallVsSprScaleRot();
    MBMgCallExplodeCreate();
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusPosGet(i, &statusPos);
        if (statusPos.x >= 288.0f) {
            statusPos.x = 704.0f;
        } else {
            statusPos.x = -128.0f;
        }
        if (statusPos.y > 272.0f) {
            statusPos.y = 608.0f;
        } else if (statusPos.y < 208.0f) {
            statusPos.y = -128.0f;
        }
        MBStatusMoveSet(i, NULL, &statusPos, MG_STATUS_MOVE_SIN, 15);
    }
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    if (specialF) {
        MgCallMusChange();
        MBAudFXPlay(0x348);
        MBWinCreate(1, MG_MSG(0x1E, 6), MBGuideSpeakerNoGet());
        MBTopWinWait();
        MgTypeTelopDrop();
        HuPrcSleep(30);
        workP->type = 8;
        for (i = 0; i < MBPlayerNum; i++) {
            GwPlayerConf[i].grp = MgPlayerGrpGet(i);
        }
        result = MgListExec(workP->type, workP);
    } else if (micF) {
        MgCallMusChange();
        MBAudFXPlay(0x348);
        MBWinCreate(1, MG_MSG(0x1E, 5), MBGuideSpeakerNoGet());
        MBTopWinWait();
        MgTypeTelopDrop();
        HuPrcSleep(30);
        result = MgMicListExec(workP->type, workP);
    } else if (battleF) {
        MgCallMusChange();
        MBAudFXPlay(0x348);
        MBWinCreate(1, MG_MSG(0x1E, 0), MBGuideSpeakerNoGet());
        MBTopWinWait();
        MgTypeTelopDrop();
        HuPrcSleep(30);
        result = MgCallBattleExec(workP);
    } else {
        result = MgListExec(workP->type, workP);
    }
    if (result == -1) {
        MgCallDataClose(workP);
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, TRUE);
        }
        MBPlayerCoinAdd(frand() % MBPlayerNum, 10);
        return TRUE;
    }
    _SetFlag(MB_FLAG_EVENT_MG);
    GwSystem.mgPlayers = -1;
    MgCallNext(workP->type, result);
    MgCallDataClose(workP);
    return FALSE;
}

static s32 MgCallSingleMain(void)
{
    MGCALLWORK work;
    HuVec2f statusPos;
    HuVecF pos;
    int i;
    int spaceNo;
    int result;

    for (i = 0; i < MBPlayerNum; i++) {
        GwPlayerConf[i].grp = -1;
    }
    GwPlayerConf[0].grp = 0;
    GwPlayerConf[1].grp = 1;
    MBPauseDisableSet(TRUE);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerMotionShiftSet(i, 1, 0.0f, 8.0f, (1 << 30) | (1 << 0));
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusCapsuleDispSet(i, FALSE);
    }
    MBStatusDispForceSetAll(TRUE);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    for (i = 1; i < MBMasuNumGet(); i++) {

        if (MBMasuMoveFlagGet(i) & 0x8000) {
            break;
        }
    }
    if (i < MBMasuNumGet()) {
        spaceNo = i;
    } else {
        spaceNo = 1;
    }
    pos.x = pos.z = 0.0f;
    pos.y = 100.0f;
    MBCameraMasuViewSet(spaceNo, 0, &pos, 1800.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeFadeIn();
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusPosOnGet(i, &statusPos);
        MBStatusNoMoveSet(i, &statusPos, (HuVec2f *)&StatusPosKettouBase[i], MG_STATUS_MOVE_SIN, 15);
    }
    MgCallVsSprCreate();
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MgCallLayoutMain(MgCallLayoutData);
    MgCallVsSprScale();
    HuPrcSleep(24);
    MgTypeTelopCreate(MG_TYPE_KETTOU, FALSE);
    MgTypeTelopWait();
    MgCallVsSprScaleRot();
    MBMgCallExplodeCreate();
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusPosGet(i, &statusPos);
        if (statusPos.x >= 288.0f) {
            statusPos.x = 704.0f;
        } else {
            statusPos.x = -128.0f;
        }
        if (statusPos.y > 272.0f) {
            statusPos.y = 608.0f;
        } else if (statusPos.y < 208.0f) {
            statusPos.y = -128.0f;
        }
        MBStatusMoveSet(i, NULL, &statusPos, MG_STATUS_MOVE_SIN, 15);
    }
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MgCallDataInit(&work);
    work.listType = MG_TYPE_KETTOU;
    result = MgListExec(MG_TYPE_KETTOU, &work);
    if (result < 0) {
        MgCallDataClose(&work);
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, TRUE);
        }
        MBPlayerCoinAdd(frand() % MBPlayerNum, 10);
        return TRUE;
    }
    _SetFlag(MB_FLAG_EVENT_MG);
    MgCallNext(MG_TYPE_KETTOU, result);
    MgCallDataClose(&work);
    HuPrcSleep(-1);
    return FALSE;
}

static int MgCallLayoutMain(int *colorIn)
{
    int colorTbl[8];
    int i;
    int origColor[8];
    int playerTbl[8];
    int j;
    int type;
    int colorP1;
    int colorNum;
    int statusNo;
    int playerNum;
    int teamF;
    BOOL colorChange;

    teamF = FALSE;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MgPlayerTeamBackup(i);
    }
    MgCallGroupClear();
    playerNum = MgCallPlayerGet(playerTbl);
    for (i = 0; i < playerNum; i++) {
        GwPlayerConf[playerTbl[i]].grp = MgPlayerGrpGet(playerTbl[i]);
    }
    if (MBPlayerTurnNum == 2) {
        teamF = TRUE;
    }
    if (GWPartyGet() != FALSE) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            colorTbl[i] = origColor[i] = MBStatusColorGet(i);
        }
    } else {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            colorTbl[i] = origColor[i] = (i == 0) ? 2 : 1;
        }
    }
    if (colorIn) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            MBStatusColorSet(i, colorIn[i]);
            origColor[i] = colorIn[i];
        }
    }
    type = MgCallMgTypeGet(origColor);
    if (!teamF) {
        colorNum = MBPlayerTurnNum;
    } else {
        if (type == MG_TYPE_1VS3) {
            type = (MBRandMod(0x10000000) * (1.0f / (1 << 28)) < 0.5f) ? MG_TYPE_2VS2 : MG_TYPE_4P;
        }
        if (GWPartyGet() == FALSE) {
            if (type == MG_TYPE_4P) {
                origColor[0] = 2;
                origColor[1] = 2;
            } else {
                origColor[0] = 2;
                origColor[1] = 1;
            }
        }
        colorNum = MBPlayerTurnNum;
    }
    colorChange = FALSE;
    for (i = 0; i < colorNum; i++) {
        if (colorTbl[i] != origColor[i]) {
            colorChange = TRUE;
        }
    }
    if (colorChange) {
        for (i = 0; (u32)i <= 60; i++) {
            for (j = 0; j < colorNum; j++) {
                if (colorTbl[j] != origColor[j]) {
                    MBStatusRainbowSet(j, i / 60.0f, origColor[j]);
                }
            }
            HuPrcVSleep();
        }
    }
    HuPrcSleep(30);
    if (teamF) {
        switch (type) {
        case MG_TYPE_2VS2:
            for (i = 0; i < playerNum; i++) {
                GwPlayerConf[playerTbl[i]].grp = MgPlayerGrpGet(playerTbl[i]);
            }
            break;
        case MG_TYPE_4P:
            for (i = 0; i < playerNum; i++) {
                GwPlayerConf[playerTbl[i]].grp = i;
            }
            break;
        }
        return type;
    }
    switch (type) {
    case MG_TYPE_1VS3:
        j = 0;
        colorP1 = origColor[0];
        for (i = 1; i < MBPlayerTurnNum; i++) {
            if (colorP1 == origColor[i]) {
                j |= 1 << i;
            }
        }
        if (j == 0) {
            i = 0;
        } else {
            for (i = 1; i < MBPlayerTurnNum; i++) {
                if ((j & (1 << i)) == 0) {
                    break;
                }
            }
        }
        colorP1 = origColor[i];
        statusNo = 0;
        MBStatusMoveSet(i, NULL, (HuVec2f *)&StatusPos1Vs3Base[statusNo++], MG_STATUS_MOVE_SIN, 15);
        GwPlayerConf[playerTbl[i]].grp = 0;
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (colorP1 != origColor[i]) {
                MBStatusMoveSet(i, NULL, (HuVec2f *)&StatusPos1Vs3Base[statusNo++], MG_STATUS_MOVE_SIN, 15);
                GwPlayerConf[playerTbl[i]].grp = 1;
            }
        }
        break;
    case MG_TYPE_2VS2:
        statusNo = 0;
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (origColor[i] == 2) {
                MBStatusMoveSet(i, NULL, (HuVec2f *)&StatusPos2Vs2Base[statusNo++], MG_STATUS_MOVE_SIN, 15);
                GwPlayerConf[playerTbl[i]].grp = 0;
            }
        }
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (origColor[i] == 1) {
                MBStatusMoveSet(i, NULL, (HuVec2f *)&StatusPos2Vs2Base[statusNo++], MG_STATUS_MOVE_SIN, 15);
                GwPlayerConf[playerTbl[i]].grp = 1;
            }
        }
        break;
    }
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    return type;
}

static int MgCallMgTypeGet(int *color)
{
    int i;
    int no;
    int blueNum;
    int redNum;
    int randomNum;
    int preferRedF;
    int playerNum;
    int chanceTotal;
    int type;
    int hatenaNum;
    int sameGrpF;
    int index1;
    int index2;
    int chance;
    int randomTypeTbl[12];
    int totalChanceTbl[12];
    int redPlayerTbl[8];
    int bluePlayerTbl[8];
    int hatenaPlayerTbl[8];

    playerNum = 0;
    hatenaNum = 0;
    blueNum = redNum = 0;
    randomNum = 0;
    sameGrpF = TRUE;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        switch (MBStatusColorGet(i)) {
        case 1:
            bluePlayerTbl[blueNum++] = i;
            if (redNum) {
                sameGrpF = FALSE;
            }
            playerNum++;
            break;
        case 2:
            redPlayerTbl[redNum++] = i;
            if (blueNum) {
                sameGrpF = FALSE;
            }
            playerNum++;
            break;
        default:
            hatenaPlayerTbl[hatenaNum++] = i;
            break;
        }
    }
    if (MBPlayerTurnNum == 2) {
        if (blueNum == 1 && redNum == 1) {
            type = MG_TYPE_2VS2;
        } else if (blueNum == 2 || redNum == 2) {
            type = MG_TYPE_4P;
        } else if (MBRandMod(0x10000000) * (1.0f / (1 << 28)) < 0.35f) {
            type = MG_TYPE_2VS2;
            if (blueNum != 0) {
                for (i = 0; i < hatenaNum; i++) {
                    redPlayerTbl[redNum++] = hatenaPlayerTbl[i];
                }
            } else if (redNum != 0) {
                for (i = 0; i < hatenaNum; i++) {
                    bluePlayerTbl[blueNum++] = hatenaPlayerTbl[i];
                }
            } else {
                bluePlayerTbl[blueNum++] = hatenaPlayerTbl[0];
                redPlayerTbl[redNum++] = hatenaPlayerTbl[1];
            }
        } else {
            type = MG_TYPE_4P;
            if (blueNum != 0) {
                for (i = 0; i < hatenaNum; i++) {
                    bluePlayerTbl[blueNum++] = hatenaPlayerTbl[i];
                }
            } else if (redNum != 0) {
                for (i = 0; i < hatenaNum; i++) {
                    redPlayerTbl[redNum++] = hatenaPlayerTbl[i];
                }
            } else {
                bluePlayerTbl[blueNum++] = hatenaPlayerTbl[0];
                bluePlayerTbl[blueNum++] = hatenaPlayerTbl[1];
            }
        }
    } else if (playerNum >= MBPlayerTurnNum) {
        if (sameGrpF) {
            type = MG_TYPE_4P;
        } else if (blueNum == redNum) {
            type = MG_TYPE_2VS2;
        } else {
            type = MG_TYPE_1VS3;
        }
    } else {
        if (sameGrpF) {
            randomTypeTbl[randomNum++] = MG_TYPE_4P;
            if (playerNum < 2) {
                randomTypeTbl[randomNum++] = MG_TYPE_2VS2;
            }
        } else {
            randomTypeTbl[randomNum++] = MG_TYPE_2VS2;
        }
        randomTypeTbl[randomNum++] = MG_TYPE_1VS3;
        chanceTotal = 0;
        for (i = 0; i < randomNum; i++) {
            chanceTotal += MgCallColorChanceTbl[randomTypeTbl[i]];
            totalChanceTbl[i] = chanceTotal;
        }
        chance = frandmod(chanceTotal);
        for (i = 0; i < randomNum; i++) {
            if (chance < totalChanceTbl[i]) {
                break;
            }
        }
        type = randomTypeTbl[i];
        for (i = 0; i < 100; i++) {
            index1 = frandmod(hatenaNum);
            index2 = frandmod(hatenaNum);
            no = hatenaPlayerTbl[index1];
            hatenaPlayerTbl[index1] = hatenaPlayerTbl[index2];
            hatenaPlayerTbl[index2] = no;
        }
        switch (type) {
        case MG_TYPE_4P:
            if (playerNum == 0) {
                preferRedF = (frandf() < 0.5f) ? FALSE : TRUE;
            } else {
                if (blueNum != 0) {
                    preferRedF = FALSE;
                } else {
                    preferRedF = TRUE;
                }
            }
            no = 0;
            if (!preferRedF) {
                for (i = blueNum; i < 4; i++) {
                    bluePlayerTbl[blueNum++] = hatenaPlayerTbl[no++];
                }
            } else {
                for (i = redNum; i < 4; i++) {
                    redPlayerTbl[redNum++] = hatenaPlayerTbl[no++];
                }
            }
            break;
        case MG_TYPE_1VS3:
            if (playerNum == 0) {
                preferRedF = (frandf() < 0.5f) ? FALSE : TRUE;
            } else if (blueNum >= 2) {
                preferRedF = FALSE;
            } else if (redNum >= 2) {
                preferRedF = TRUE;
            } else {
                preferRedF = (frandf() < 0.5f) ? FALSE : TRUE;
            }
            no = 0;
            if (!preferRedF) {
                for (i = blueNum; i < 4 - 1; i++) {
                    bluePlayerTbl[blueNum++] = hatenaPlayerTbl[no++];
                }
                for (i = redNum; i < 1; i++) {
                    redPlayerTbl[redNum++] = hatenaPlayerTbl[no++];
                }
            } else {
                for (i = blueNum; i < 1; i++) {
                    bluePlayerTbl[blueNum++] = hatenaPlayerTbl[no++];
                }
                for (i = redNum; i < 4 - 1; i++) {
                    redPlayerTbl[redNum++] = hatenaPlayerTbl[no++];
                }
            }
            break;
        case MG_TYPE_2VS2:
            no = 0;
            for (i = blueNum; i < 4 / 2; i++) {
                bluePlayerTbl[blueNum++] = hatenaPlayerTbl[no++];
            }
            for (i = redNum; i < 4 / 2; i++) {
                redPlayerTbl[redNum++] = hatenaPlayerTbl[no++];
            }
            break;
        }
    }
    for (i = 0; i < blueNum; i++) {
        color[bluePlayerTbl[i]] = 1;
    }
    for (i = 0; i < redNum; i++) {
        color[redPlayerTbl[i]] = 2;
    }
    return type;
}

static int MgListExec(int type, MGCALLWORK *work)
{
    return MgListMain(type, work, FALSE, FALSE);
}

static int MgMicListExec(int type, MGCALLWORK *work)
{
    return MgListMain(type, work, TRUE, FALSE);
}

static int MgListMain(int type, MGCALLWORK *work, BOOL micF, BOOL listF)
{
    static int posYTbl[5][4] = {
        { 0, 0, 0, 0 },
        { 248, 0, 0, 0 },
        { 224, 272, 0, 0 },
        { 208, 248, 288, 0 },
        { 203, 233, 263, 293 },
    };
    static int defaultHeightTbl[9] = {
        4, 3, 3, 3, 3, 3, 3, 3, 3,
    };
    MGCALLWORK workLocal;
    MGLISTWORK *listWork;
    int i;
    int listNum;
    int delay;
    int nextMaxTime;
    int nextTime;
    int speed;
    int nextDelay;
    int focusNo;
    MGDATA *mgData;
    int focusOfs;
    int unused0 = 0;
    int unlockNum = 0;
    int unused1 = 0;
    BOOL unlocked;
    int playerTbl[8];
    int unlockTbl[16];
    s16 mgTbl[128];
    float weight;
    float scale;

    if (work == NULL) {
        work = &workLocal;
        MgCallDataInit(work);
    }
    listNum = defaultHeightTbl[type];
    MgCallPlayerGet(playerTbl);
    MgCallListF = listF;
    if (micF) {
        listNum = MgMicListHeightGet(type, listNum, mgTbl);
    } else {
        listNum = MgListHeightGet(type, listNum, mgTbl);
    }
    if (listNum <= 0) {
        return -1;
    }
    MgCallListF = FALSE;
    work->sprId[0] = MgTypeTelopCreate(work->listType, -1);
    espPosSet(work->sprId[0], 288.0f, 240.0f);
    espDrawNoSet(work->sprId[0], 32);
    espDispOff(work->sprId[0]);
    work->sprId[4] = espEntry(MBBoardDataNumGet(0x800B0), 200, 0);
    espPosSet(work->sprId[4], 288.0f, 240.0f);
    espDrawNoSet(work->sprId[4], 32);
    espDispOff(work->sprId[4]);
    work->sprId[5] = espEntry(MBBoardDataNumGet(0x800B1), 100, 0);
    espPosSet(work->sprId[5], 288.0f, 256.0f);
    espDrawNoSet(work->sprId[5], 32);
    espTPLvlSet(work->sprId[5], 0.5f);
    espDispOff(work->sprId[5]);
    for (i = 0; i < 4; i++) {
        MgListObj[i] = NULL;
    }
    unlockNum = 0;
    for (i = 0; i < listNum; i++) {
        mgData = &MgDataTbl[mgTbl[i]];
        work->listObj[i] = MgListObj[i] = omAddObjEx(MBObjMan, MG_LIST_PRIO, 0, 0, -1, MgListUpdate);
        listWork = MgMalloc(sizeof(MGLISTWORK));
        MgListObj[i]->data = listWork;
        memset(listWork, 0, sizeof(MGLISTWORK));
        listWork->dispF = TRUE;
        listWork->no = i;
        listWork->baseX = 240.0f;
        listWork->baseY = posYTbl[listNum][i];
        MgListObj[i]->trans.x = 288.0f;
        MgListObj[i]->trans.y = posYTbl[listNum][i];
        unlocked = FALSE;
        if (GWMgUnlockGet(mgTbl[i] + 701)) {
            unlocked = TRUE;
        }
        if (unlocked) {
            listWork->winNo = MBWinCreateHelp(mgData->nameMes);
            listWork->hiddenMes = -1;
        } else {
            if (MBLanguageGet() != 5) {
                listWork->winNo = MBWinCreateHelp((u32)MgCallHiddenName);
            } else {
                listWork->winNo = MBWinCreateHelp((u32)MgCallHiddenNameJp);
            }
            listWork->hiddenMes = mgData->nameMes;
            unlockTbl[unlockNum] = i;
            unlockNum++;
        }
        MBWinAttrSet(listWork->winNo, 0x800);
        MBWinPriSet(listWork->winNo, 90);
        MgCallSlideSet(MgListObj[i]);
    }
    espDispOn(work->sprId[4]);
    espDispOn(work->sprId[0]);
    for (i = 1; (u32)i <= 30; i++) {
        weight = i / 30.0f;
        scale = sin((M_PI * (90.0f * weight)) / 180.0);
        espScaleSet(work->sprId[4], scale, scale);
        espScaleSet(work->sprId[0], scale, scale);
        espPosSet(work->sprId[0], 288.0f, 240.0f - (90.0f * scale));
        HuPrcVSleep();
    }
    MgCallListNo = -1;
    while (!MgCallSlideCheck(MgListObj[0])) {
        HuPrcVSleep();
    }
    MgCallListNo = 0;
    focusNo = MBRandMod(listNum);
    delay = MBRandMod(30) + 90;
    focusOfs = (-5.0f + sqrtf((delay * 8.0f) + 25.0f)) / 2.0f;
    speed = (focusNo - focusOfs) % listNum;
    if (speed < 0) {
        speed += listNum;
    }
    nextDelay = (listNum * 3) + (speed * 3);
    nextTime = nextMaxTime = 3;
    for (i = 0; i < nextDelay + delay; i++) {
        if (--nextTime == 0) {
            MgCallListNo = (MgCallListNo + 1) % listNum;
            if (i > nextDelay) {
                nextMaxTime++;
                nextTime = nextMaxTime;
            } else {
                nextTime = nextMaxTime;
            }
            espPosSet(work->sprId[5], 288.0f, MgListObj[MgCallListNo]->trans.y);
            espDispOn(work->sprId[5]);
            MBAudFXPlay(0x42B);
        }
        HuPrcVSleep();
    }
    MgCallListNo = focusNo;
    espPosSet(work->sprId[5], 288.0f, MgListObj[MgCallListNo]->trans.y);
    MgCallFocusSet(MgListObj[MgCallListNo]);
    MBAudFXPlay(0x42C);
    HuPrcSleep(120);
    return mgTbl[MgCallListNo];
}

static int MgListHeightGet(int type, int height, s16 *noTbl)
{
    int temp;
    BOOL micF = FALSE;
    MGPACKTYPE packTbl[4] = {
        { 1, 0x08 },
        { 2, 0x01 },
        { 3, 0x02 },
        { 4, 0x04 },
    };
    s16 tempTbl[128];
    int randNo;
    int noNew;
    int historyNo;
    int i;
    int j;
    int no;
    int num;
    int packNo;
    BOOL skipF;
    MGDATA *mgData;

    for (packNo = 0; packNo < 4; packNo++) {
        if (packTbl[packNo].pack == GWMgPackGet()) {
            break;
        }
    }
    if (packNo >= 4) {
        packNo = -1;
    }
    no = 0;
    num = 0;
    for (mgData = MgDataTbl; mgData->ovl != (u16)-1; mgData++, no++) {
        if (mgData->type != type) {
            continue;
        }
        if (packNo >= 0 && !(mgData->flag & packTbl[packNo].flag)) {
            continue;
        }
        if (mgData->flag & MG_FLAG_MIC_ONLY) {
            continue;
        }
        if (mgData->flag & MG_FLAG_NO_BOARD) {
            continue;
        }
        if (MgCallListF) {
            if (!(mgData->flag & MG_FLAG_LIST)) {
                continue;
            }
        } else {
            if (mgData->flag & MG_FLAG_LIST) {
                continue;
            }
        }
        if (MgCallPlayCheck(type, no + 701)) {
            continue;
        }
        tempTbl[num++] = no;
    }
    if (num < height) {
        no = MgPlayListOfsTbl[type];
        for (i = 0; i < MgCallPlayNumTbl[type]; i++) {
            historyNo = MgCallPlayTbl[type][no];
            if (historyNo) {
                historyNo -= 701;
                skipF = FALSE;
                if (packNo >= 0 && !(MgDataTbl[historyNo].flag & packTbl[packNo].flag)) {
                    skipF = TRUE;
                }
                if (MgCallListF) {
                    if (!(MgDataTbl[historyNo].flag & MG_FLAG_LIST)) {
                        skipF = TRUE;
                    }
                } else {
                    if (MgDataTbl[historyNo].flag & MG_FLAG_LIST) {
                        skipF = TRUE;
                    }
                }
                if (!micF && (MgDataTbl[historyNo].flag & MG_FLAG_MIC_ONLY)) {
                    skipF = TRUE;
                }
                for (j = 0; j < num; j++) {
                    if (historyNo == tempTbl[j]) {
                        break;
                    }
                }
                if (j >= num && !skipF) {
                    tempTbl[num++] = historyNo;
                    if (num >= height) {
                        break;
                    }
                }
            }
            no = (no + 1) % MgCallPlayNumTbl[type];
        }
    }
    for (i = 0; i < 100; i++) {
        randNo = MBRandMod(num);
        noNew = MBRandMod(num);
        temp = tempTbl[randNo];
        tempTbl[randNo] = tempTbl[noNew];
        tempTbl[noNew] = temp;
    }
    if (num > height) {
        num = height;
    }
    for (i = 0; i < num; i++) {
        noTbl[i] = tempTbl[i];
    }
    for (; i < height; i++) {
        noTbl[i] = -1;
    }
    return num;
}

static int MgMicListHeightGet(int type, int height, s16 *noTbl)
{
    BOOL micF = FALSE;
    MGPACKTYPE packTbl[4] = {
        { 1, 0x08 },
        { 2, 0x01 },
        { 3, 0x02 },
        { 4, 0x04 },
    };
    s16 tempTbl[128];
    int temp;
    int i;
    int j;
    int no;
    int noNew;
    int num;
    int packNo;
    MGDATA *mgData;

    for (packNo = 0; packNo < 4; packNo++) {
        if (packTbl[packNo].pack == GWMgPackGet()) {
            break;
        }
    }
    if (packNo >= 4) {
        packNo = -1;
    }
    no = 0;
    num = 0;
    for (mgData = MgDataTbl; mgData->ovl != (u16)-1; mgData++, no++) {
        if (mgData->type != type) {
            continue;
        }
        if (packNo >= 0 && !(mgData->flag & packTbl[packNo].flag)) {
            continue;
        }
        if (!(mgData->flag & MG_FLAG_MIC_ONLY)) {
            continue;
        }
        if (mgData->flag & MG_FLAG_NO_BOARD) {
            continue;
        }
        tempTbl[num++] = no;
    }
    for (i = 0; i < 100; i++) {
        j = MBRandMod(num);
        noNew = MBRandMod(num);
        temp = tempTbl[j];
        tempTbl[j] = tempTbl[noNew];
        tempTbl[noNew] = temp;
    }
    if (num > height) {
        num = height;
    }
    for (i = 0; i < num; i++) {
        noTbl[i] = tempTbl[i];
    }
    for (; i < height; i++) {
        noTbl[i] = -1;
    }
    return num;
}

static void MgListUpdate(OMOBJ *obj)
{
    MGLISTWORK *work = (MGLISTWORK *)obj->data;
    float weight;
    float time;
    HuVec2f winSize;

    if (work->killF || MBKillCheck()) {
        MBWinKill(work->winNo);
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (work->dispF) {
        MBWinDispSet(work->winNo, TRUE);
    } else {
        MBWinDispSet(work->winNo, FALSE);
    }
    switch (work->mode) {
    case 0:
        if (work->time > work->maxTime) {
            work->slideF = FALSE;
            work->mode = 1;
        } else {
            weight = (float)work->time++ / work->maxTime;
            time = sin((M_PI * (90.0f * weight)) / 180.0);
            obj->trans.x = 288.0f;
            obj->trans.y = work->baseX + (time * (work->baseY - work->baseX));
            obj->scale.y = obj->scale.x = time;


        }
        break;
    case 1:
        if (work->no == MgCallListNo) {
            work->mode = 2;
        }
        break;
    case 2:
        if (work->no != MgCallListNo) {
            work->mode = 3;
            work->time = 0;
            work->maxTime = 8;
        }
        break;
    case 3:
        if (work->time > work->maxTime) {
            work->mode = 1;
        } else {
            weight = (float)work->time++ / work->maxTime;
        }
        break;
    case 4:
        if (work->time <= work->maxTime) {
            weight = (float)work->time++ / work->maxTime;
            obj->scale.x = obj->scale.y = (0.2f * sin((M_PI * (720.0f * (1.0f - weight))) / 180.0)) + 1.0f;
        }
        break;
    case 5:
        if (work->time <= work->maxTime) {
            weight = (float)work->time++ / work->maxTime;
            obj->trans.y = obj->rot.y + (weight * (96.0f - obj->rot.y));

            obj->scale.x = obj->scale.y = (0.5f * cos((M_PI * (90.0f * weight)) / 180.0)) + 0.5f;
        }
        break;
    }
    MBWinScaleSet(work->winNo, obj->scale.x, obj->scale.y);
    MBWinMesMaxSizeGet(work->winNo, &winSize);
    MBWinPosSet(work->winNo, (-4.0f + obj->trans.x) - ((winSize.x / 2.0f) * obj->scale.x),

        obj->trans.y - ((winSize.y / 2.0f) * obj->scale.y));
}

static void MgCallSlideSet(OMOBJ *obj)
{
    MGLISTWORK *work = (MGLISTWORK *)obj->data;

    work->slideF = TRUE;
    work->mode = 0;
    work->time = 0;
    work->maxTime = 30;
}

static void MgCallFocusSet(OMOBJ *obj)
{
    MGLISTWORK *work = (MGLISTWORK *)obj->data;

    work->mode = 4;
    work->time = 0;
    work->maxTime = 90;
    if (work->hiddenMes >= 0) {
        MBWinKill(work->winNo);
        work->winNo = MBWinCreateHelp(work->hiddenMes);
        MBWinAttrSet(work->winNo, 0x800);
        MBWinPriSet(work->winNo, 90);
    }
}

static BOOL MgCallSlideCheck(OMOBJ *obj)
{
    MGLISTWORK *work = (MGLISTWORK *)obj->data;

    if (work->slideF) {
        return FALSE;
    } else {
        return TRUE;
    }
}

void MBMgCallFocusKill(BOOL killF)
{
    MGLISTWORK *work = (MGLISTWORK *)MgListObj[MgCallListNo]->data;

    work->dispF = killF;
}

static int MgCallBattleExec(MGCALLWORK *workP)
{
    static int battleCoinTbl[6] = { 5, 10, 20, 30, 50, 50 };
    static int battleCoinChanceTbl[5] = { 6, 6, 3, 3, 1 };
    int i;
    int j;
    HuVecF pos;
    HuVecF viewOfs;
    char str[32];
    int coinAdd[8];
    s16 mgTbl[128];
    int coinType;
    int coinTotal;
    int delay;
    int coinNum;
    int speed;
    int nextMaxTime;
    int nextTime;
    int result;
    int battleCoin;
    int listNum;
    BOOL fastFocusF;
    s16 playerMaxSteal;
    float weight;
    float scale;
    BOOL coinHighF;
    int nextDelay;
    int unusedF;

    unusedF = 0;
    workP->type = 3;
    pos.x = 288.0f;
    pos.y = 240.0f;
    pos.z = 800.0f;
    HuPrcSleep(12);
    workP->sprId[6] = espEntry(MBBoardDataNumGet(0x800B2), 100, 0);
    workP->sprId[7] = espEntry(MBBoardDataNumGet(0x800B3), 99, 0);
    MBStatusDispForceSetAll(FALSE);
    MBStatusDispSetAll(TRUE);
    for (i = 1; (u32)i <= 30; i++) {
        weight = i / 30.0f;
        pos.x = 288.0 + 576.0 * cos((M_PI * (90.0f * weight)) / 180.0);
        pos.y = 240.0f;
        espPosSet(workP->sprId[6], pos.x, pos.y);
        espPosSet(workP->sprId[7], 32.0f + pos.x, pos.y);
        HuPrcVSleep();
    }
    fastFocusF = frand() < 0.1f;
    coinType = 0;
    battleCoin = MgCallBattleCoinGet();
    delay = MBRandMod(30) + 60;
    j = (-5.0f + sqrtf((delay * 8.0f) + 25.0f)) / 2.0f;
    speed = (battleCoin - j) % 5;
    if (fastFocusF) {
        speed--;
    }
    if (speed < 0) {
        speed += 5;
    }
    nextDelay = (speed * 3) + 45;
    nextTime = nextMaxTime = 3;
    for (i = 0; i < nextDelay + delay; i++) {
        if (--nextTime == 0) {
            coinType++;
            if (coinType > 5) {
                coinType = 0;
            }
            if (i > nextDelay) {
                nextMaxTime++;
                nextTime = nextMaxTime;
            } else {
                nextTime = nextMaxTime;
            }
            if (coinType == 4) {
                coinType = 5;
            }
            MBAudFXPlay(0x42B);
        }
        espBankSet(workP->sprId[7], coinType);
        HuPrcVSleep();
    }
    coinType = battleCoin;
    if (coinType == 4) {
        coinType = 5;
    }
    espBankSet(workP->sprId[7], coinType);
    MBAudFXPlay(0x42C);
    for (i = 0; i < 90; i++) {
        weight = i / 90.0f;
        scale = (0.2f * sin((M_PI * (1080.0f * (1.0f - weight))) / 180.0)) + 1.0f;
        espScaleSet(workP->sprId[7], scale, scale);
        espPosSet(workP->sprId[7], pos.x + (32.0f * scale), pos.y);
        HuPrcVSleep();
    }
    coinNum = battleCoinTbl[coinType];
    coinTotal = 0;
    coinHighF = TRUE;
    for (i = 0; i < MBPlayerNum; i++) {
        GwPlayer[i].coinBattle = 0;
    }
    for (j = 0; j < MBPlayerTurnNum; j++) {
        i = MBPlayerGrpPlayerGet(j);
        if (MBPlayerCoinGet(i) >= coinNum) {
            coinTotal += coinNum;
            GwPlayer[j].coinBattle = coinNum;
        } else {
            coinTotal += MBPlayerCoinGet(i);
            coinHighF = FALSE;
            playerMaxSteal = MBPlayerCoinGet(i);
            GwPlayer[j].coinBattle = playerMaxSteal;
        }
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        coinAdd[i] = -battleCoinTbl[coinType];
    }
    MBCoinAddAllExec(0, coinAdd, coinAdd, 0, 0, 0, 0, 0);
    for (i = 0; i < 30u; i++) {
        weight = i / 30.0f;
        pos.x = 288.0 + 576.0 * sin((M_PI * (90.0f * weight)) / 180.0);
        pos.y = 240.0f;
        espPosSet(workP->sprId[6], pos.x, pos.y);
        espPosSet(workP->sprId[7], 24.0f + pos.x, pos.y);
        HuPrcVSleep();
    }
    espDispOff(workP->sprId[6]);
    espDispOff(workP->sprId[7]);
    if (coinHighF) {
        MBWinCreate(1, MG_MSG(0x1E, 1), MBGuideSpeakerNoGet());
    } else {
        MBWinCreate(1, MG_MSG(0x1E, 2), MBGuideSpeakerNoGet());
    }
    sprintf(str, "%d", coinTotal);
    MBTopWinInsertMesSet((u32)str, 0);
    MBTopWinWait();
    MgCallListF = 0;
    listNum = MgListHeightGet(3, 3, mgTbl);
    if (listNum <= 0) {
        return -1;
    }
    espDispOff(workP->sprId[6]);
    espDispOff(workP->sprId[7]);
    result = MgCallBattleSelectExec(workP, listNum, mgTbl);
    MBAudFXPlay(0x348);
    MBWinCreate(1, MG_MSG(0x1E, 3), MBGuideSpeakerNoGet());
    MBTopWinWait();
    viewOfs.x = viewOfs.z = 0.0f;
    viewOfs.y = 100.0f;
    MBCameraMasuViewSet(workP->masuNo, 0, &viewOfs, 900.0f, -1.0f, 60);
    BattleSelectShrinkStart();
    return mgTbl[result];
}

static const u32 BattleCharFileTbl[12] = {
    0x800BB, 0x800BC, 0x800BD, 0x800BE, 0x800BF, 0x800C0,
    0x800C1, 0x800C2, 0x800C3, 0x800C4, 0x800C5, 0x800C6,
};

static const u32 BattleMgDataTbl[6][2] = {
    { 0x3002F, 0x800B4 },
    { 0x30030, 0x800B5 },
    { 0x30031, 0x800B6 },
    { 0x30037, 0x800B7 },
    { 0x30038, 0x800B8 },
    { -1, -1 },
};

static HuVec2f MgBattlePosTbl[4][3] = {
    { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f } },
    { { 288.0f, 240.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f } },
    { { 168.0f, 240.0f }, { 408.0f, 240.0f }, { 0.0f, 0.0f } },
    { { 118.0f, 240.0f }, { 288.0f, 240.0f }, { 458.0f, 240.0f } },
};

static HuVec2f MgBattleCursorOfsTbl[4] = {
    { -56.0f, -16.0f },
    { -38.0f, -48.0f },
    { 6.0f, -48.0f },
    { 24.0f, -16.0f },
};

static int MgCallBattleSelectExec(MGCALLWORK *work, int listNum, s16 *list)
{
    int i;
    MGCALLBATTLEPLAYER *battlePlayer;
    u16 btn;
    int result;
    int j;
    int cursorDupeNum;
    int ignoreNum;
    int selectNum;
    int helpWinNo;
    s16 playerDoneNum;
    void *cameraP;
    MGCALLBATTLEPLAYER playerAll[8];
    int ignoreTbl[3];
    int selectTbl[3];
    HuVec2f winScale[3];
    HuVec2f winPosOfs[3];
    HuVec2f startPos[3];
    s16 cursorNumTbl[3];
    HuVec2f winSize;
    HuVec2f scale;
    HuVec2f pos;
    float moveWeight;
    float weight;
    float time;
    float posX;
    float posY;
    float offset;

    cameraP = MBCameraGet();
    for (i = 0; i < listNum; i++) {
        for (j = 0;; j++) {
            if (BattleMgDataTbl[j][0] == MgDataTbl[list[i]].nameMes) {
                break;
            }
        }
        work->battleSprId[i] = espEntry(MBBoardDataNumGet(BattleMgDataTbl[j][1]), (i * 100) + 200, 0);
        work->battleNameSprId[i] = espEntry(MBBoardDataNumGet(0x800B9), (i * 100) + 210, 0);
        work->battleWinId[i] = MBWinCreateHelp(BattleMgDataTbl[j][0]);
        MBWinPriSet(work->battleWinId[i], (i * 100) + 205);
        MBWinMesMaxSizeGet(work->battleWinId[i], &winSize);
        MBWinAttrSet(work->battleWinId[i], 0x800);
        winScale[i].x = winScale[i].y = 1.0f;
        if (winSize.x > 160.0f) {
            scale.x = 160.0f / winSize.x;
            scale.y = scale.x + (0.5f * (1.0f - scale.x));
            MBWinScaleSet(work->battleWinId[i], scale.x, scale.y);
            winSize.x *= scale.x;
            winSize.y *= scale.y;
            winScale[i] = scale;
        }
        winPosOfs[i].x = 2.0f + -(winSize.x / 2) - 4.0f;
        winPosOfs[i].y = 80.0f - (winSize.y / 2);
        pos.x = MgBattlePosTbl[listNum][i].x;
        pos.y = MgBattlePosTbl[listNum][i].y;
        BattleSelectSprSet(work, i, &pos, &winPosOfs[i], &winScale[i]);
        BattleSelectSprPriSet(work, i, (i * 100) + 200);
    }
    for (j = 1; (u32)j <= 30; j++) {
        weight = j / 30.0f;
        weight = 640.0 * cos((M_PI * (90.0f * weight)) / 180.0);
        for (i = 0; i < listNum; i++) {
            offset = weight + (i * 32);
            startPos[i].x = MgBattlePosTbl[1][0].x + offset;
            startPos[i].y = MgBattlePosTbl[1][0].y;
            BattleSelectSprSet(work, i, &startPos[i], &winPosOfs[i], &winScale[i]);
        }
        HuPrcVSleep();
    }
    for (j = 1; (u32)j <= 15; j++) {
        weight = j / 15.0f;
        for (i = 0; i < listNum; i++) {
            pos.x = startPos[i].x + (weight * (MgBattlePosTbl[listNum][i].x - startPos[i].x));
            pos.y = startPos[i].y + (weight * (MgBattlePosTbl[listNum][i].y - startPos[i].y));
            BattleSelectSprSet(work, i, &pos, &winPosOfs[i], &winScale[i]);
        }
        HuPrcVSleep();
    }
    helpWinNo = MBWinCreateHelp(MG_MSG(0x1E, 4));
    MBWinMesMaxSizeGet(helpWinNo, &winSize);
    MBWinPosSet(helpWinNo, 288.0f - (winSize.x / 2), 340);
    MBWinPadTrigInsertMesSet(helpWinNo, 3, 0);
    MBWinPadStkInsertMesSet(helpWinNo, 3, 1);
    for (battlePlayer = &playerAll[0], i = 0; i < MBPlayerTurnNum; i++, battlePlayer++) {
        if (!GWTeamFGet()) {
            battlePlayer->grp = i;
            battlePlayer->playerNo[0] = i;
            battlePlayer->playerNo[1] = i;
            battlePlayer->comF = GwPlayer[i].comF;
            battlePlayer->cursorSprId = espEntry(MBBoardDataNumGet(0x800BA), (i * 3) + 81, 0);
            battlePlayer->charSprId[0] = espEntry(MBBoardDataNumGet(BattleCharFileTbl[GwPlayer[i].charNo]), (i * 3) + 80, 0);
            battlePlayer->charSprId[1] = -1;
        } else {
            battlePlayer->grp = i;
            battlePlayer->playerNo[0] = MBPlayerGrpFindPlayer(i, 0);
            battlePlayer->playerNo[1] = MBPlayerGrpFindPlayer(i, 1);
            if (GwPlayer[battlePlayer->playerNo[0]].comF && GwPlayer[battlePlayer->playerNo[1]].comF) {
                battlePlayer->comF = 1;
            } else {
                battlePlayer->comF = 0;
            }
            battlePlayer->cursorSprId = espEntry(MBBoardDataNumGet(0x800BA), (i * 3) + 81, 1);
            battlePlayer->charSprId[0] = espEntry(MBBoardDataNumGet(BattleCharFileTbl[GwPlayer[battlePlayer->playerNo[0]].charNo]), (i * 3) + 80, 0);
            battlePlayer->charSprId[1] = espEntry(MBBoardDataNumGet(BattleCharFileTbl[GwPlayer[battlePlayer->playerNo[1]].charNo]), (i * 3) + 80, 0);
        }
        battlePlayer->killF = FALSE;
        battlePlayer->cursorPos = battlePlayer->cursorPosPrev = listNum / 2;
        battlePlayer->time = 0;
        battlePlayer->maxTime = 18;
        battlePlayer->comSelectPos = MBRandMod(listNum);
        battlePlayer->comBtnTime = 120.0f + (60.0f * MBRandF());
        BattleSelectKaoSprPosSet(battlePlayer, MgBattlePosTbl[listNum][battlePlayer->cursorPos].x,
            MgBattlePosTbl[listNum][battlePlayer->cursorPos].y);
    }
    for (i = 0; i < listNum; i++) {
        cursorNumTbl[i] = 0;
    }
    HuPrcVSleep(10);
    for (playerDoneNum = 0; playerDoneNum < MBPlayerTurnNum;) {
        for (i = 0; i < listNum; i++) {
            MBWinScaleSet(work->battleWinId[i], winScale[i].x, winScale[i].y);
        }
        for (battlePlayer = &playerAll[0], i = 0; i < MBPlayerTurnNum; i++, battlePlayer++) {
            if (battlePlayer->killF) {
                continue;
            }
            if (battlePlayer->cursorPos != battlePlayer->cursorPosPrev) {
                moveWeight = (float)(++battlePlayer->time) / battlePlayer->maxTime;
                time = sin((M_PI * (90.0f * moveWeight)) / 180.0);
                posX = MgBattlePosTbl[listNum][battlePlayer->cursorPosPrev].x
                    + (time * (MgBattlePosTbl[listNum][battlePlayer->cursorPos].x - MgBattlePosTbl[listNum][battlePlayer->cursorPosPrev].x));
                posY = MgBattlePosTbl[listNum][battlePlayer->cursorPosPrev].y;
                BattleSelectKaoSprPosSet(battlePlayer, posX, posY);
                if (battlePlayer->time >= battlePlayer->maxTime) {
                    battlePlayer->cursorPosPrev = battlePlayer->cursorPos;
                    battlePlayer->time = 0;
                }
            } else {
                if (battlePlayer->comF == 0) {
                    if (!GWTeamFGet()) {
                        btn = MBPadBtnDown(i);
                    } else {
                        btn = 0;
                        if (!GwPlayer[battlePlayer->playerNo[0]].comF) {
                            btn |= MBPadBtnDown(battlePlayer->playerNo[0]);
                        }
                        if (!GwPlayer[battlePlayer->playerNo[1]].comF) {
                            btn |= MBPadBtnDown(battlePlayer->playerNo[1]);
                        }
                        if (!GwPlayer[battlePlayer->playerNo[0]].comF) {
                            if (MBPadBtnADown(battlePlayer->playerNo[0])) {
                                btn |= PAD_BUTTON_A;
                            }
                        }
                        if (!GwPlayer[battlePlayer->playerNo[1]].comF) {
                            if (MBPadBtnADown(battlePlayer->playerNo[1])) {
                                btn |= PAD_BUTTON_A;
                            }
                        }
                    }
                } else {
                    btn = 0;
                    if (battlePlayer->comBtnTime == 0) {
                        btn = PAD_BUTTON_A;
                    } else {
                        if (frand() % 64 == 0) {
                            battlePlayer->comSelectPos = MBRandMod(listNum);
                        }
                        if (battlePlayer->cursorPos != battlePlayer->comSelectPos) {
                            if (battlePlayer->cursorPos > battlePlayer->comSelectPos) {
                                btn |= PAD_BUTTON_LEFT;
                            } else {
                                btn |= PAD_BUTTON_RIGHT;
                            }
                        }
                    }
                }
                if (btn & PAD_BUTTON_LEFT) {
                    if (battlePlayer->cursorPos > 0) {
                        MBAudFXPlay(0x25);
                        battlePlayer->cursorPos--;
                    }
                }
                if (btn & PAD_BUTTON_RIGHT) {
                    if (battlePlayer->cursorPos < listNum - 1) {
                        MBAudFXPlay(0x25);
                        battlePlayer->cursorPos++;
                    }
                }
                if (btn & PAD_BUTTON_A) {
                    battlePlayer->killF = TRUE;
                    cursorNumTbl[battlePlayer->cursorPos]++;
                    playerDoneNum++;
                    espDispOff(battlePlayer->cursorSprId);
                    espDispOff(battlePlayer->charSprId[0]);
                    if (battlePlayer->charSprId[1] >= 0) {
                        espDispOff(battlePlayer->charSprId[1]);
                    }
                    MBAudFXPlay(0x26);
                }
            }
            if (battlePlayer->comBtnTime) {
                battlePlayer->comBtnTime--;
            }
        }
        HuPrcVSleep();
    }
    MBWinKill(helpWinNo);
    for (battlePlayer = &playerAll[0], i = 0; i < MBPlayerTurnNum; i++, battlePlayer++) {
        espKill(battlePlayer->cursorSprId);
        espKill(battlePlayer->charSprId[0]);
        if (battlePlayer->charSprId[1] >= 0) {
            espKill(battlePlayer->charSprId[1]);
        }
    }
    ignoreNum = 0;
    selectNum = 0;
    for (i = 0; i < listNum; i++) {
        cursorDupeNum = 0;
        for (j = 0; j < listNum; j++) {
            if (i != j && cursorNumTbl[i] < cursorNumTbl[j]) {
                cursorDupeNum++;
            }
        }
        if (cursorDupeNum == 0) {
            ignoreTbl[ignoreNum++] = i;
        } else {
            selectTbl[selectNum++] = i;
        }
    }
    if (ignoreNum == 1) {
        result = ignoreTbl[0];
    } else {
        result = selectTbl[MBRandMod(selectNum)];
    }
    for (i = 0; i < listNum; i++) {
        if (i == result) {
            BattleSelectSprPriSet(work, i, 200);
        } else {
            BattleSelectSprPriSet(work, i, (i * 100) + 300);
        }
    }
    for (j = 1; (u32)j <= 30; j++) {
        weight = j / 30.0f;
        for (i = 0; i < listNum; i++) {
            pos.x = MgBattlePosTbl[listNum][i].x + (weight * (MgBattlePosTbl[1][0].x - MgBattlePosTbl[listNum][i].x));
            pos.y = MgBattlePosTbl[listNum][i].y + (weight * (MgBattlePosTbl[1][0].y - MgBattlePosTbl[listNum][i].y));
            BattleSelectSprSet(work, i, &pos, &winPosOfs[i], &winScale[i]);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < listNum; i++) {
        if (i != result) {
            pos.x = 1152.0f;
            pos.y = 960.0f;
            BattleSelectSprSet(work, i, &pos, &winPosOfs[i], &winScale[i]);
        }
    }
    BattleSelectShrinkSet(work, result, 3.0f, &MgBattlePosTbl[1][0], &winPosOfs[result], &winScale[result], 60);
    return result;
}

static BOOL MgCallPlayCheck(int type, s16 no)
{
    s16 i;

    if (MgCallPlayTbl[type] == NULL) {
        return FALSE;
    }
    for (i = 0; i < MgCallPlayNumTbl[type]; i++) {
        if (no == MgCallPlayTbl[type][i]) {
            return TRUE;
        }
    }
    return FALSE;
}

static int MgCallBattleCoinGet(void)
{
    static int maxTurnTbl[9] = { 10, 15, 20, 25, 30, 35, 40, 45, 50 };
    static int turnTbl[9][2] = {
        { 3, 6 },
        { 5, 10 },
        { 5, 15 },
        { 8, 16 },
        { 10, 20 },
        { 10, 20 },
        { 13, 26 },
        { 15, 30 },
        { 15, 35 },
    };
    static int totalCoinTbl[3] = { 20, 30, 50 };
    static int battleCoinTbl[4][3][5] = {
        { { 10, 85, 5, 0, 0 }, { 10, 75, 15, 0, 0 }, { 10, 65, 25, 0, 0 } },
        { { 5, 70, 20, 5, 0 }, { 5, 60, 25, 10, 0 }, { 5, 50, 30, 15, 0 } },
        { { 5, 60, 20, 10, 5 }, { 5, 45, 30, 15, 5 }, { 5, 35, 30, 20, 10 } },
        { { 5, 45, 30, 15, 5 }, { 5, 30, 35, 20, 10 }, { 5, 20, 35, 25, 15 } },
    };
    int no;
    int i;
    int totalChance;
    int part;
    int maxCoin;
    int chanceGrp;
    int chance;
    int gamePart;
    int gameLen;
    int typeChanceTbl[5];

    for (i = 0; i < 8u; i++) {
        if (GwSystem.turnMax <= maxTurnTbl[i]) {
            break;
        }
    }
    gameLen = i;
    for (i = 0; i < 2; i++) {
        if (GwSystem.turnNo <= turnTbl[gameLen][i]) {
            break;
        }
    }
    gamePart = i;
    part = gamePart;
    maxCoin = MBPlayerMaxCoinGet();
    for (no = 0; no < 3; no++) {
        if (maxCoin < totalCoinTbl[no]) {
            break;
        }
    }
    chanceGrp = no;
    totalChance = 0;
    for (no = 0; no < 5; no++) {
        totalChance += battleCoinTbl[chanceGrp][part][no];
        typeChanceTbl[no] = totalChance;
    }
    chance = MBRandMod(totalChance);
    for (no = 0; no < 4; no++) {
        if (chance < typeChanceTbl[no]) {
            break;
        }
    }
    return no;
}

void MBMgCallDuel(void)
{
    MGCALLWORK work;
    int mgNo;
    int result;

    _SetFlag(0x10013);
    MBPauseDisableSet(TRUE);
    _SetFlag(MB_FLAG_DUEL_EVENT_MG);
    MgCallDataInit(&work);
    work.listType = 6;
    result = MgListMain(6, &work, FALSE, FALSE);
    mgNo = result;
    MgCallNext(6, mgNo);
    MgCallDataClose(&work);
    HuPrcSleep(-1);
}

void MBMgCallDonkey(BOOL listF)
{
    MGCALLWORK work;
    int mgNo;

    MBPauseDisableSet(TRUE);
    _SetFlag(MB_FLAG_DONKEY_EVENT_MG);
    MgCallDataInit(&work);
    work.listType = 7;
    if (listF == FALSE) {
        int result0;

        result0 = MgListMain(7, &work, FALSE, FALSE);
        mgNo = result0;
    } else {
        int result1;

        result1 = MgListMain(7, &work, FALSE, TRUE);
        mgNo = result1;
    }
    MgCallNext(7, mgNo);
    MgCallDataClose(&work);
    HuPrcSleep(-1);
}

void MBMgCallKoopa(BOOL listF)
{
    MGCALLWORK work;
    int mgNo;

    MBPauseDisableSet(TRUE);
    _SetFlag(MB_FLAG_KOOPA_EVENT_MG);
    MgCallDataInit(&work);
    work.listType = 4;
    if (listF == FALSE) {
        int result0;

        result0 = MgListMain(4, &work, FALSE, FALSE);
        mgNo = result0;
    } else {
        int result1;

        result1 = MgListMain(4, &work, FALSE, TRUE);
        mgNo = result1;
    }
    MgCallNext(4, mgNo);
    MgCallDataClose(&work);
    HuPrcSleep(-1);
}

int MBMgMicNoGet(void)
{
    int i;

    for (i = 0; MgDataTbl[i].ovl != (u16)-1; i++) {
        if (MgDataTbl[i].ovl == 90) {
            break;
        }
    }
    if (MgDataTbl[i].ovl == (u16)-1) {
        return -1;
    }
    return i;
}

void MBMgCallMic(void)
{
    MGCALLWORK work;
    int i;
    int result;
    int mgNo;

    MBPauseDisableSet(TRUE);
    _SetFlag(MB_FLAG_MIC_EVENT_MG);
    MgCallDataInit(&work);
    for (i = 0; MgDataTbl[i].ovl != (u16)-1; i++) {
        if (MgDataTbl[i].ovl == 90) {
            break;
        }
    }
    if (MgDataTbl[i].ovl == (u16)-1) {
        result = -1;
    } else {
        result = i;
    }
    mgNo = result;
    MgCallDataClose(&work);
    MgCallNext(-1, mgNo);
    HuPrcSleep(-1);
}

void MBMgCallLast(int playerNo)
{
    MGCALLWORK work;
    int i;
    int j;
    int result;
    int mgNo;

    for (i = 0; i < MBPlayerNum; i++) {
        GwPlayerConf[i].grp = -1;
    }
    GwPlayerConf[playerNo].grp = 0;
    MBPauseDisableSet(TRUE);
    _SetFlag(MB_FLAG_KOOPA_MG_RETURN);
    MgCallDataInit(&work);
    for (j = 0; MgDataTbl[j].ovl != (u16)-1; j++) {
        if (MgDataTbl[j].ovl == 91) {
            break;
        }
    }
    if (MgDataTbl[j].ovl == (u16)-1) {
        result = -1;
    } else {
        result = j;
    }
    mgNo = result;
    MgCallDataClose(&work);
    MgCallNext(-1, mgNo);
    HuPrcSleep(-1);
}

void MBMgCallSingle(int playerNo)
{
    MBMgCallSingleFlag(playerNo, FALSE);
}

static MGCALLSINGLETYPE MgCallSingleTypeTbl[] = {
    { 0, 0, 0x800A7, 0 },
    { 1, 1, 0x800A7, 1 },
    { 2, 2, 0x800A7, 2 },
    { 3, 3, 0x800A7, 3 },
    { 6, 6, 0x800A7, 4 },
    { 4, 4, 0x800A7, 0 },
    { -1, -1, -1, -1 },
};

void MBMgCallSingleFlag(int playerNo, BOOL flag)
{
    MGCALLWORK *workP;
    int i;
    int result;
    int no;
    int noNew;
    int temp;
    MGDATA *mgData;
    int sprId;
    MGCALLWORK work;
    int charNo;
    int mgTbl[16];
    int charTbl[3];
    int mgNum;
    int mgCount;
    int type;
    MGCALLSINGLETYPE *singleType;

    mgData = MgDataTbl;
    singleType = MgCallSingleTypeTbl;
    workP = &work;
    sprId = -1;
    charNo = -1;
    MgCallDataInit(workP);
    _SetFlag(0x10013);
    SingleLockUseF = flag;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        GwPlayerConf[i].dif = MgComDifGet();
    }
    if (playerNo == 2) {
        charNo = 0;
        GwPlayerConf[1].charNo = charNo;
        GwPlayerConf[1].dif = 2;
        charTbl[0] = 12;
        charTbl[1] = 13;
        charTbl[2] = 14;
        for (i = 0; i < 64; i++) {
            no = i % 3;
            noNew = MBRandMod(3);
            if (no != noNew) {
                temp = charTbl[no];
                charTbl[no] = charTbl[noNew];
                charTbl[noNew] = temp;
            }
        }
        GwPlayerConf[2].charNo = charTbl[0];
        GwPlayerConf[3].charNo = charTbl[1];
    } else {
        GwPlayerConf[1].charNo = 12;
        GwPlayerConf[2].charNo = 13;
        GwPlayerConf[3].charNo = 14;
    }
    switch (playerNo) {
        case 0:
            for (i = 0; i < MBPlayerTurnNum; i++) {
                GwPlayerConf[i].grp = i;
            }
            break;
        case 1:
            GwPlayerConf[0].grp = 0;
            GwPlayerConf[1].grp = 1;
            GwPlayerConf[2].grp = 1;
            GwPlayerConf[3].grp = 1;
            break;
        case 2:
            GwPlayerConf[0].grp = 0;
            GwPlayerConf[1].grp = 0;
            GwPlayerConf[2].grp = 1;
            GwPlayerConf[3].grp = 1;
            break;
        case 3:
            for (i = 0; i < MBPlayerTurnNum; i++) {
                GwPlayerConf[i].grp = i;
            }
            break;
        case 4:
            for (i = 0; i < MBPlayerTurnNum; i++) {
                GwPlayerConf[i].grp = i;
            }
            break;
        case 5:
            break;
        case 6:
            for (i = 0; i < MBPlayerTurnNum; i++) {
                GwPlayerConf[i].grp = 2;
            }
            GwPlayerConf[0].grp = 0;
            GwPlayerConf[1].grp = 1;
            GwPlayerConf[1].charNo = 0;
            break;
        case -1:
            for (i = 0; i < MBPlayerTurnNum; i++) {
                GwPlayerConf[i].grp = i;
            }
            break;
    }
    if (playerNo == -1) {
        switch (GwSystem.boardNo) {
            case 6:
                mgNum = 1;
                break;
            case 7:
                mgNum = 2;
                break;
            default:
                mgNum = 3;
                break;
        }
        for (i = 0, mgCount = 0; mgData->ovl != (u16)-1; i++, mgData++) {
            if (mgData->flag & MG_FLAG_NO_BOARD) {
                mgTbl[mgCount] = i;
                mgCount++;
            }
        }
        if (mgCount < mgNum) {
            result = 0;
        } else {
            result = mgTbl[mgNum - 1];
        }
        type = MgDataTbl[mgNum].type;
    } else {
        for (i = 0; i < 5; i++, singleType++) {
            if (singleType->playerNo == playerNo) {
                break;
            }
        }
        MBPauseDisableSet(TRUE);
        result = MgListExec(singleType->type, workP);
        type = singleType->type;
    }
    MgCallNext(type, result);
    MBDataClose();
    if (charNo != -1) {
        CharMotionInit(charNo);
    }
    if (sprId != -1) {
        espKill(sprId);
    }
    HuPrcSleep(-1);
}

static void MgCallNext(int type, int mgNo)
{
    int i;
    s32 readStat;
    int dataNum;
    int no;
    int id;

    id = mgNo + 701;


    GWMgUnlockSet(id);
    GwSystem.mgNo = id - 701;
    if (type >= 0 && MgCallPlayTbl[type] != NULL) {
        for (i = 0; i < MgCallPlayNumTbl[type]; i++) {
            if ((s16)id == MgCallPlayTbl[type][i]) {

                MgCallPlayTbl[type][i] = 0;
            }
        }
        MgCallPlayTbl[type][MgPlayListOfsTbl[type]] = id;
        if (++MgPlayListOfsTbl[type] >= MgCallPlayNumTbl[type]) {
            MgPlayListOfsTbl[type] = 0;
        }
    }
    dataNum = 0x300000;
    MgCallDataDir = MgDataTbl[mgNo].dataDir;
    MBDataClose();
    readStat = MBDataDirReadAsync(dataNum);

    if (MBWipeSpecialStatGet() == 0) {
        MBWipeCreate(2, 0, 60);
    }
    MBMusFadeOutSpeed(0, 1000);
    MBMusFadeOutSpeed(1, 1000);
    MBAudFXStopAll(1000);
    MBDataAsyncWait(readStat);
    MBWipeSpecialWait();
    MgCallGroupFix(type);
    for (no = 0; no < MBPlayerNum; no++) {
        if (!_CheckFlag(MB_FLAG_PRACTICE)) {
            GwPlayer[no].mgCoinBonus = 0;

        }
    }
    MBOvlCall(6);
}

void MBMgCallDataClose(void)
{
    if (MgCallDataDir != -1) {
        HuDataDirClose(MgCallDataDir);
    }
}

static void MgCallExplodeUpdate(OMOBJ *obj)
{
    MGCALLEXPLODE *work = (MGCALLEXPLODE *)obj->data;
    int i;
    float weight;
    float scale;

    if (obj->work[3] != 0 && MgCallExplodeNumGet() <= 0) {
        MgCallExplodeObj = NULL;
    }
    if (MBKillCheck() || MgCallExplodeObj == NULL) {
        for (i = 0; i < MG_EXPLODE_MAX; i++, work++) {
            espKill(work->sprId);
        }
        omDelObjEx(MBObjMan, obj);
        MgCallExplodeObj = NULL;
        return;
    }
    for (i = 0; i < MG_EXPLODE_MAX; i++, work++) {
        if (work->activeF) {
            weight = (float)++work->time / work->maxTime;
            PSVECAdd(&work->pos, &work->vel, &work->pos);
            work->zRot += work->zRotStep;
            scale = work->scaleBase + (weight * work->scaleStep);
            espPosSet(work->sprId, work->pos.x, work->pos.y);
            espScaleSet(work->sprId, work->scaleX * scale, work->scaleY * scale);
            espZRotSet(work->sprId, work->zRot);
            espTPLvlSet(work->sprId, cos((M_PI * (90.0f * weight)) / 180.0));
            if (weight >= 1.0f) {
                work->activeF = FALSE;
                espDispOff(work->sprId);
            }
        }
    }
}

static void MgCallExplodePosSet(float x, float y)
{
    OMOBJ *obj = MgCallExplodeObj;
    MGCALLEXPLODE *work = (MGCALLEXPLODE *)obj->data;
    int i;
    float angle;
    float speed;
    float scaleBase;
    u8 color[3];

    for (i = 0; i < MG_EXPLODE_MAX; i++, work++) {
        if (!work->activeF) {
            angle = 360.0f * MBRandF();
            speed = 15.0f * (0.3f + (0.7f * MBRandF()));
            work->activeF = TRUE;
            work->time = 0;
            work->maxTime = (int)(60.0f * (0.5f + (0.5f * MBRandF())));
            work->scaleStep = 0.5f + (0.5f * MBRandF());
            work->scaleBase = 0.2f + (0.2f * MBRandF());
            work->zRotStep = 3.0f * (MBRandF() - 0.5f);
            work->pos.x = x;
            work->pos.y = y;
            work->vel.x = speed * sin((M_PI * angle) / 180.0);
            work->vel.y = speed * cos((M_PI * angle) / 180.0);
            work->scaleX = 1.0f + MBRandF();
            work->scaleY = 1.0f + MBRandF();
            work->zRot = MBRandF();
            MBCapsuleEffColorSet(color, frand() % 7);
            scaleBase = work->scaleBase;
            espPosSet(work->sprId, work->pos.x, work->pos.y);
            espScaleSet(work->sprId, work->scaleX * scaleBase, work->scaleY * scaleBase);
            espZRotSet(work->sprId, work->zRot);
            espColorSet(work->sprId, color[0], color[1], color[2]);
            espTPLvlSet(work->sprId, 1.0f);
            espDispOn(work->sprId);
        }
    }
}

static int MgCallExplodeNumGet(void)
{
    OMOBJ *obj = MgCallExplodeObj;
    MGCALLEXPLODE *work;
    int i;
    int num;

    if (MgCallExplodeObj == NULL) {
        return 0;
    }
    work = (MGCALLEXPLODE *)obj->data;
    for (i = 0, num = 0; i < MG_EXPLODE_MAX; i++, work++) {
        if (work->activeF) {
            num++;
        }
    }
    return num;
}

int MBMgCallExplodeCreate(void)
{
    OMOBJ *obj;
    MGCALLEXPLODE *workP;
    MGCALLEXPLODE *work;
    int i;

    obj = MgCallExplodeObj = omAddObjEx(MBObjMan, MG_OBJ_PRIO_TOP, 0, 0, -1, MgCallExplodeUpdate);
    workP = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(MGCALLEXPLODE) * MG_EXPLODE_MAX, 0x10000000);
    obj->data = workP;
    work = workP;
    memset(work, 0, sizeof(MGCALLEXPLODE) * MG_EXPLODE_MAX);
    obj->work[0] = obj->work[1] = obj->work[2] = obj->work[3] = 0;
    for (i = 0; i < MG_EXPLODE_MAX; i++, work++) {
        work->activeF = FALSE;
        work->sprId = espEntry(MBBoardDataNumGet(0xF003E), 99, i % 6);
        espDispOff(work->sprId);
        work->time = 0;
        work->maxTime = 0;
        work->scaleStep = 1.0f;
        work->scaleBase = 1.0f;
        work->zRotStep = 0.0f;
    }
    MgCallExplodePosSet(288.0f, 240.0f);
    MgCallExplodeObj->work[3] = TRUE;
    return 60;
}

BOOL MBMgCallSingleOnCheck(u16 ovl)
{
    return TRUE;
}

int MBMgCallListHeightGet2(int type)
{
    return MBMgCallListHeightGet(type, FALSE);
}

int MBMgCallListHeightGet(int type, BOOL listF)
{
    static int defaultHeightTbl[12] = { 4, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 };
    s16 mgTbl[128];
    int height = defaultHeightTbl[type];

    MgCallListF = listF;
    height = MgListHeightGet(type, height, mgTbl);
    return height;
}

static void MgCallDataInit(MGCALLWORK *work)
{
    int i;

    memset(work, 0, sizeof(MGCALLWORK));
    for (i = 0; i < 9; i++) {
        work->sprId[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        work->listObj[i] = NULL;
    }
    for (i = 0; i < 3; i++) {
        work->battleSprId[i] = -1;
        work->battleNameSprId[i] = -1;
        work->battleWinId[i] = -1;
    }
}

static void MgCallDataClose(MGCALLWORK *work)
{
    int i;
    int j;

    for (i = 0; i < 9; i++) {
        if (work->sprId[i] >= 0) {
            espKill(work->sprId[i]);
        }
    }
    for (i = 0; i < 4; i++) {
        if (work->listObj[i] != NULL) {
            OMOBJ *listObj = work->listObj[i];
            MGLISTWORK *listWork = (MGLISTWORK *)listObj->data;

            listWork->killF = TRUE;
        }
    }
    for (i = 0; i < 3; i++) {
        if (work->battleSprId[i] >= 0) {
            espKill(work->battleSprId[i]);
        }
        if (work->battleNameSprId[i] >= 0) {
            espKill(work->battleNameSprId[i]);
        }
        if (work->battleWinId[i] >= 0) {
            MBWinKill(work->battleWinId[i]);
        }
    }
    memset(work, 0, sizeof(MGCALLWORK));
    for (j = 0; j < 9; j++) {
        work->sprId[j] = -1;
    }
    for (j = 0; j < 4; j++) {
        work->listObj[j] = NULL;
    }
    for (j = 0; j < 3; j++) {
        work->battleSprId[j] = -1;
        work->battleNameSprId[j] = -1;
        work->battleWinId[j] = -1;
    }
}

static int MgCallPlayerGet(int *jTbl)
{
    int i;
    int n;
    int j;
    int grpNum;

    if (GWTeamFGet() && MBPlayerTurnNum == 4) {
        for (i = 0, n = 0; i < MBPlayerTurnNum; n++, i++) {
            j = MBPlayerGrpFindPlayer(i, 0);
            if (MBPlayerMoveFlagTeamCheck(j)) {
                jTbl[n] = j;
            } else {
                jTbl[n] = MBPlayerGrpFindPlayer(i, 1);
            }
        }
        return MBPlayerTurnNum;
    } else {
        if (GWTeamFGet()) {
            grpNum = 2;
        } else {
            grpNum = 1;
        }
        for (i = 0, n = 0; i < MBPlayerTurnNum; i++) {
            for (j = 0; j < grpNum; n++, j++) {
                jTbl[n] = MBPlayerGrpFindPlayer(i, j);
            }
        }
        return MBPlayerNum;
    }
}

static void MgCallGroupClear(void)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        GwPlayerConf[i].grp = -1;
    }
}

static void MgCallGroupFix(int type)
{
    GWPLAYERCONF conf[8];
    int grpNum;
    int i;
    int j;
    int n;
    int player;

    if (GWTeamFGet()) {
        grpNum = 2;
    } else {
        grpNum = 1;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        conf[i] = GwPlayerConf[i];
    }
    if (type == 8) {
        for (i = 0, n = 0; i < MBPlayerNum; i++) {
            player = i;
            if (conf[player].grp != -1) {
                MG_GROUP_MOVE(conf, GwPlayerConf, n, player);
            }
        }
        for (i = 0; i < MBPlayerNum; i++) {
            player = i;
            if (conf[player].charNo != -1) {
                MG_GROUP_MOVE(conf, GwPlayerConf, n, player);
            }
        }
    } else {
        for (i = 0, n = 0; i < MBPlayerTurnNum; i++) {
            for (j = 0; j < grpNum; j++) {
                player = MBPlayerGrpFindPlayer(i, j);
                if (conf[player].grp != -1) {
                    MG_GROUP_MOVE(conf, GwPlayerConf, n, player);
                }
            }
        }
        for (i = 0; i < MBPlayerTurnNum; i++) {
            for (j = 0; j < grpNum; j++) {
                player = MBPlayerGrpFindPlayer(i, j);
                if (conf[player].charNo != -1) {
                    MG_GROUP_MOVE(conf, GwPlayerConf, n, player);
                }
            }
        }
    }
}

int MBMgCallGrpNoGet(int grp)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (grp == MgCallGrpNo[i]) {
            return i;
        }
    }
    return 0;
}

int MBMgCoinResultGet(int grp)
{
    int playerNo;
    int i;
    int no;
    s16 coin;

    for (i = 0; i < MBPlayerNum; i++) {
        if (grp == MgCallGrpNo[i]) {
            playerNo = i;
            goto found;
        }
    }
    playerNo = 0;
found:
    no = playerNo;
    coin = GwPlayer[no].mgCoinBonus;
    return coin;
}

void MBMgCoinResultSet(int grp, int coin)
{
    int playerNo;
    int i;
    int no;

    for (i = 0; i < MBPlayerNum; i++) {
        if (grp == MgCallGrpNo[i]) {
            playerNo = i;
            goto found;
        }
    }
    playerNo = 0;
found:
    no = playerNo;
    if (!_CheckFlag(MB_FLAG_PRACTICE)) {
        GwPlayer[no].mgCoinBonus = coin;
    }
}

static int MgTypeTelopTbl[10][2] = {
    { 0, 0x800A7 },
    { 1, 0x800A9 },
    { 2, 0x800AA },
    { 3, 0x800AB },
    { 4, 0x800AE },
    { 6, 0x800AC },
    { 7, 0x800AF },
    { 8, 0x800A8 },
    { 11, 0x800AD },
    { -1, -1 },
};

static int MgTypeTelopCreate(int type, int flag)
{
    OMOBJ *obj;
    MGTYPETELOP *work;
    MGTYPETELOP *data;
    int i;

    for (i = 0; MgTypeTelopTbl[i][0] != -1; i++) {
        if (type == MgTypeTelopTbl[i][0]) {
            break;
        }
    }
    if (flag == -1) {
        return (s16)espEntry(MBBoardDataNumGet(MgTypeTelopTbl[i][1]), 100, 0);
    }
    obj = MgTypeTelopObj = omAddObjEx(MBObjMan, MG_OBJ_PRIO_TOP, 0, 0, -1, MgTypeTelopUpdate);
    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(MGTYPETELOP), 0x10000000);
    obj->data = data;
    work = data;
    memset(work, 0, sizeof(MGTYPETELOP));
    work->type = type;
    work->sprId = (s16)espEntry(MBBoardDataNumGet(MgTypeTelopTbl[i][1]), 100, 0);
    work->mode = 0;
    work->time = 0;
    work->unk10 = 0;
    work->flag = flag;
    work->scaleBase = 3.0f;
    espPosSet(work->sprId, 288.0f, 240.0f);
    espScaleSet(work->sprId, work->scaleBase, work->scaleBase);
    espTPLvlSet(work->sprId, 0.0f);
    espDispOn(work->sprId);
    return work->sprId;
}

static void MgTypeTelopUpdate(OMOBJ *obj)
{
    MGTYPETELOP *work = (MGTYPETELOP *)obj->data;
    float weight;
    float scale;

    if (MBKillCheck() || obj->work[3]) {
        espKill(work->sprId);
        omDelObjEx(MBObjMan, obj);
        MgTypeTelopObj = NULL;
        return;
    }
    switch (work->mode) {
    case 0:
        weight = (float)++work->time / 30.0f;
        scale = work->scaleBase + (weight * (1.0f - work->scaleBase));
        espScaleSet(work->sprId, scale, scale);
        espTPLvlSet(work->sprId, sin((M_PI * (90.0f * weight)) / 180.0));
        if (weight >= 1.0f) {
            if (work->flag) {
                work->mode += 1;
            } else {
                work->mode += 2;
            }
            work->time = 0;
        }
        break;
    case 2:
        weight = (float)++work->time / 15.0f;
        scale = 1.0f - weight;
        espScaleSet(work->sprId, scale, scale);
        if (weight >= 1.0f) {
            work->mode = 0;
            work->time = 0;
            obj->work[3] = TRUE;
        }
        break;
    }
}

static void MgTypeTelopWait(void)
{
    OMOBJ *obj = MgTypeTelopObj;
    MGTYPETELOP *work;

    if (obj != NULL) {
        work = (MGTYPETELOP *)obj->data;
        while (work->mode <= 0) {
            HuPrcVSleep();
        }
    }
}

static void MgTypeTelopDrop(void)
{
    OMOBJ *obj = MgTypeTelopObj;
    MGTYPETELOP *work;

    if (obj != NULL) {
        work = (MGTYPETELOP *)obj->data;
        if (work->mode == 1) {
            work->mode++;
        }
    }
}

static int MgCallVsSprCreate(void)
{
    OMOBJ *obj;
    MGTYPETELOP *work;
    MGTYPETELOP *data;

    obj = MgCallVsSprObj = omAddObjEx(MBObjMan, MG_OBJ_PRIO_TOP, 0, 0, -1, MgCallVsSprUpdate);
    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(MGTYPETELOP), 0x10000000);
    obj->data = data;
    work = data;
    memset(work, 0, sizeof(MGTYPETELOP));
    work->type = 0;
    work->sprId = (s16)espEntry(MBBoardDataNumGet(0x800A6), 200, 0);
    work->mode = 0;
    work->time = 0;
    work->unk10 = 0;
    work->flag = 1;
    work->scaleBase = 0.4f;
    espPosSet(work->sprId, 288.0f, 240.0f);
    espScaleSet(work->sprId, work->scaleBase, work->scaleBase);
    espTPLvlSet(work->sprId, 1.0f);
    espDispOn(work->sprId);
    return work->sprId;
}

static void MgCallVsSprUpdate(OMOBJ *obj)
{
    MGTYPETELOP *work = (MGTYPETELOP *)obj->data;
    float weight;
    float scale;
    float posX;
    float posY;

    if (MBKillCheck() || obj->work[3]) {
        espKill(work->sprId);
        omDelObjEx(MBObjMan, obj);
        MgCallVsSprObj = NULL;
        return;
    }
    switch (work->mode) {
    case 0:
        weight = (float)++work->time / 30.0f;
        scale = work->scaleBase * sin((M_PI * (90.0f * weight)) / 180.0);
        espScaleSet(work->sprId, scale, scale);
        if (weight >= 1.0f) {
            work->mode++;
            work->time = 0;
        }
        break;
    case 2:
        weight = (float)++work->time / 24.0f;
        scale = work->scaleBase * ((1.0 + (0.5 * sin((M_PI * (90.0f * weight)) / 180.0))) + sin((M_PI * (180.0f * weight)) / 180.0));
        espScaleSet(work->sprId, scale, scale);
        if (weight >= 1.0f) {
            work->mode++;
            work->time = 0;
        }
        break;
    case 4:
        weight = (float)++work->time / 60.0f;
        scale = work->scaleBase * (1.5 * cos((M_PI * (90.0f * weight)) / 180.0));
        posX = 0.75 * (576.0 * sin((M_PI * (90.0f * weight)) / 180.0));
        posY = 0.75 * (480.0 * sin((M_PI * (90.0f * weight)) / 180.0));
        espPosSet(work->sprId, 288.0f + posX, 240.0f - posY);
        espScaleSet(work->sprId, scale, scale);
        espZRotSet(work->sprId, 360.0f * weight);
        if (weight >= 1.0f) {
            work->mode = 0;
            work->time = 0;
            obj->work[3] = TRUE;
        }
        break;
    }
}

static void MgCallVsSprScale(void)
{
    OMOBJ *obj = MgCallVsSprObj;
    MGTYPETELOP *work;

    if (obj != NULL) {
        work = (MGTYPETELOP *)obj->data;
        if (work->mode == 1) {
            work->mode++;
        }
    }
}

static void MgCallVsSprScaleRot(void)
{
    OMOBJ *obj = MgCallVsSprObj;
    MGTYPETELOP *work;

    if (obj != NULL) {
        work = (MGTYPETELOP *)obj->data;
        if (work->mode == 3) {
            work->mode++;
        }
    }
}

static void BattleSelectKaoSprPosSet(MGCALLBATTLEPLAYER *battlePlayer, int x, int y)
{
    if (!GWTeamFGet()) {
        static HuVec2f kaoSprPos[4] = {
            { -40.0f, -16.0f },
            { -22.0f, -48.0f },
            { 22.0f, -48.0f },
            { 40.0f, -16.0f },
        };
        x = x + kaoSprPos[battlePlayer->grp].x;
        y = y + kaoSprPos[battlePlayer->grp].y;
        espPosSet(battlePlayer->cursorSprId, x, y);
        espPosSet(battlePlayer->charSprId[0], x, y - 2.0f);
    } else {
        static HuVec2f kaoSprPos[4] = {
            { -48.0f, -28.0f },
            { -32.0f, -64.0f },
            { 32.0f, -64.0f },
            { 48.0f, -28.0f },
        };
        x = x + kaoSprPos[battlePlayer->grp].x;
        y = y + kaoSprPos[battlePlayer->grp].y;
        espPosSet(battlePlayer->cursorSprId, x, y);
        espPosSet(battlePlayer->charSprId[0], x - 12.0f, y - 2.0f);
        espPosSet(battlePlayer->charSprId[1], 12.0f + x, y - 2.0f);
    }
}

static void BattleSelectSprSet(MGCALLWORK *work, int no, HuVec2f *pos, HuVec2f *winOfs, HuVec2f *winScale)
{
    HuVec2f p;

    p.x = pos->x;
    p.y = pos->y;
    espPosSet(work->battleSprId[no], p.x, p.y);
    p.x = pos->x;
    p.y = 80.0f + pos->y;
    espPosSet(work->battleNameSprId[no], p.x, p.y);
    p.x = pos->x + winOfs->x;
    p.y = pos->y + winOfs->y;
    MBWinPosSet(work->battleWinId[no], p.x, p.y);
    MBWinScaleSet(work->battleWinId[no], winScale->x, winScale->y);
}

static void BattleSelectSprPriSet(MGCALLWORK *work, int no, int pri)
{
    espPriSet(work->battleSprId[no], pri + 6);
    espPriSet(work->battleNameSprId[no], pri + 3);
    MBWinPriSet(work->battleWinId[no], pri);
}

static void BattleSelectShrinkSet(MGCALLWORK *work, int no, float scaleMax, HuVec2f *pos, HuVec2f *winOfs, HuVec2f *winScale, int time)
{
    OMOBJ *obj;
    BATTLESELECTSHRINK *shrink;
    BATTLESELECTSHRINK *shrinkP;

    obj = BattleSelectShrinkObj = omAddObjEx(MBObjMan, MG_OBJ_PRIO_TOP, 0, 0, -1, BattleSelectShrinkUpdate);
    shrinkP = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(BATTLESELECTSHRINK), 0x10000000);
    obj->data = shrinkP;
    shrink = shrinkP;
    memset(shrink, 0, sizeof(BATTLESELECTSHRINK));
    shrink->work = work;
    shrink->no = no;
    shrink->scaleMax = scaleMax;
    shrink->pos = *pos;
    shrink->winOfs = *winOfs;
    shrink->winScale = *winScale;
    shrink->time = 0;
    shrink->maxTime = time;
    shrink->stopF = TRUE;
}

static void BattleSelectShrinkStart(void)
{
    OMOBJ *obj = BattleSelectShrinkObj;
    BATTLESELECTSHRINK *shrink;

    if (obj != NULL) {
        shrink = (BATTLESELECTSHRINK *)obj->data;
        shrink->stopF = FALSE;
    }
}

static void BattleSelectShrinkUpdate(OMOBJ *obj)
{
    BATTLESELECTSHRINK *shrink = (BATTLESELECTSHRINK *)obj->data;
    MGCALLWORK *work;
    int no;
    float weight;
    float scale;
    HuVec2f pos;

    if (MBKillCheck() || obj->work[3] || shrink->work->battleSprId[shrink->no] == -1) {
        BattleSelectShrinkObj = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (shrink->stopF) {
        return;
    }
    weight = (float)++shrink->time / shrink->maxTime;
    scale = 1.0f + (weight * shrink->scaleMax);
    no = shrink->no;
    work = shrink->work;
    pos.x = shrink->pos.x;
    pos.y = shrink->pos.y;
    espPosSet(work->battleSprId[no], pos.x, pos.y);
    espScaleSet(work->battleSprId[no], scale, scale);
    pos.x = shrink->pos.x;
    pos.y = shrink->pos.y + (80.0f * scale);
    espPosSet(work->battleNameSprId[no], pos.x, pos.y);
    espScaleSet(work->battleNameSprId[no], scale, scale);
    pos.x = shrink->pos.x + (shrink->winOfs.x * scale);
    pos.y = shrink->pos.y + (shrink->winOfs.y * scale);
    MBWinPosSet(work->battleWinId[no], pos.x, pos.y);
    MBWinScaleSet(work->battleWinId[no], shrink->winScale.x * scale, shrink->winScale.y * scale);
    if (weight >= 1.0f) {
        obj->work[3] = TRUE;
    }
}
