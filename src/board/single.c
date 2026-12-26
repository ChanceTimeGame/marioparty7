/* Board single-player mode: win/lose results and the bonus block spaces. */
#include "dolphin.h"
#include "string.h"
#include "game/gamework.h"
#include "game/flag.h"
#include "game/gamemes.h"
#include "game/process.h"

/* Board engine functions defined in other units (no MP7 board headers yet). */
extern HUPROCESS *MBMainProc;
double sin(double x);
void MBPauseDisableSet(BOOL value);
void MBPauseWatchStop(void);
s16 MBCameraPlayerViewAngleGet(s16 view);
void MBCameraPlayerViewSet(s16 player, s16 angle, s16 mode, float dist, float rot, s16 time);
void MBCameraViewSet(s32 player, s16 view);
void MBCameraMotionWait(void);
void MBMusFadeOutSpeed(s16 stream, s32 speed);
BOOL MBMusCheck(s16 stream);
void MBMusPlay(s16 stream, s16 musId, s16 vol, s16 flag);
void MBPlayerRotateStart(s32 player, s16 mode, s16 time);
BOOL MBPlayerRotateCheck(s32 player);
void MBPlayerRotYSet(s32 player, float rot);
s32 MBPlayerMotionCreate(s32 player, s32 dataNum);
void MBPlayerMotionSet(s32 player, s16 mode, u32 attr);
int MBPlayerMotionKill(s32 player, s32 motion);
void MBPlayerMotionShiftSet(s32 player, s32 motion, float start, float time, u32 attr);
BOOL MBPlayerMotionEndCheck(s32 player);
void MBPlayerCommonMotionCreate(s32 player, s16 no);
void MBPlayerPosGet(s32 player, Vec *pos);
BOOL MBPlayerAllComCheck(void);
s32 MBPlayerGrpFindPlayer(s32 grp, s16 index);
u16 MBPadBtnDown(s32 pad);
void MBEffConfettiCreate(Vec *pos, s16 num, float size);
void MBEffConfettiKill(void);
s32 MBWinCreateHelp(s32 messNo);
void MBWinKill(s16 id);
int MBAudFXPlay(s16 seId);
void MBWipeFadeOut(void);
void MBWipeFadeIn(void);
void MBWipeFadeOutTime(s16 time);
BOOL MBWipeSpecialStatGet(void);
void MBWipeDissolveFadeOut(void);
void MBWipeSpecialCreate(s16 a, s16 b, s16 time);
void MBWipeSpecialWait(void);
void MBWipeSpecialKill(void);
s32 MBMasuTypeTblGet(s16 type, s16 *out);
s32 MBMasuTypeGet(s16 masuId);
void MBMasuPosGet(s16 masuId, Vec *pos);
s32 MBBoardDataNumGet(s32 dataNum);
s16 MBModelCreate(s32 dataNum, void *motion, int mode);
void MBModelAttrSet(s16 model, u32 attr);
void MBModelAttrReset(s16 model, u32 attr);
void MBModelLayerSet(s16 model, s16 layer);
void MBModelPosSet(s16 model, float x, float y, float z);
void MBModelTPLvlSet(s16 model, float lvl);
void MBMotionTimeSet(s16 model, float time);
void MBWalkNumDispSet(s32 player, BOOL disp);
s32 MBSaiExec(s32 player, const void *saiData, const s8 *valueTbl, s16 value, s16 flag);
void MBSaiNumKill(s32 player);
int MBCoinAddProcExec(s32 a, s32 player, s32 coin, s32 coinTotal, s16 b, s16 c, s16 d, s16 e);
s32 CharFXPlay(s16 charNo, s16 seId);

void MBSingleStop(void);

typedef struct BonusBlock_s {
    /* 0x00 */ int active; /* block shown and bobbing */
    /* 0x04 */ int hitReady; /* set after the player has hit the block */
    /* 0x08 */ s16 modelId;
    /* 0x0A */ s16 masuId;
    /* 0x0C */ float alpha;
    /* 0x10 */ s16 angle;
} BONUSBLOCK;

typedef struct BonusBlockSaiData_s {
    /* 0x00 */ s32 dataNum;
    /* 0x04 */ s16 dispNum;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ const s8 *coinTbl;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
} BONUSBLOCK_SAIDATA;

static inline int SingleGrpGet(int player)
{
    return GwPlayer[player].grp;
}

static inline int SingleGrpLeaderGet(int grp)
{
    return MBPlayerGrpFindPlayer(grp, 0);
}

static inline int SingleGrpOwnerGet(int grp)
{
    return GwPlayer[SingleGrpLeaderGet(grp)].ownerNo;
}

static inline void SingleResultSet(int owner, int value)
{
    if (!_CheckFlag(0x10010)) {
        GwPlayer[owner].mgCoinBonus = value;
    }
}

static void SingleWinnerMain(int player);
static void SingleLoserMain(int player);
static void BonusBlockCreate(s16 masuId);
static void BonusBlockModelMain(void);

static BONUSBLOCK bonusBlockWork[8];
static int BonusBlockNum;
static HUPROCESS *BonusBlockModelProc;

void MBSingleCreate(void)
{
}

void MBSingleKill(void)
{
    if (GwSystem.turnNo > GwSystem.turnMax) {
        MBSingleStop();
    }
}

void MBSingleWin(int player)
{
    MBPauseDisableSet(TRUE);
    SingleWinnerMain(player);
    SingleLoserMain(player ^ 1);
    MBPauseWatchStop();
    HuPrcSleep(-1);
}

void MBSingleQuit(void)
{
    if (!_CheckFlag(0x10010)) {
        GwPlayer[0].mgCoinBonus = -1;
    }
    if (!_CheckFlag(0x10010)) {
        GwPlayer[1].mgCoinBonus = -1;
    }
}

void MBSingleStop(void)
{
    if (!_CheckFlag(0x10010)) {
        GwPlayer[0].mgCoinBonus = 0;
    }
    if (!_CheckFlag(0x10010)) {
        GwPlayer[1].mgCoinBonus = 0;
    }
}

void MBSingleConfigSet(void)
{
    int i;

    GwSystem.partyF = 0;
    GwSystem.tagF = 0;
    GwSystem.bonusStarF = 0;
    GwSystem.mgPack = 0;
    for (i = 0; i < 8; i++) {
        GwPlayer[i].handicap = 0;
    }
    GwSystem.turnMax = 30;
    memset(GwPlayer, 0, sizeof(GwPlayer));
    _ClearFlag(0);
    _ClearFlag(1);
    _ClearFlag(2);
    _SetFlag(0x10011);
    _ClearFlag(0x1000F);
    _SetFlag(5);
    _ClearFlag(0x30002);
    _SetFlag(0x1000E);
}

static void SingleWinnerMain(int player)
{
    Vec pos;
    s16 motion;
    GMESID mes;
    s16 win;
    u16 btn;
    int i;
    int owner;

    MBCameraPlayerViewSet(player, MBCameraPlayerViewAngleGet(2), 0, 1600.0f, -1.0f, 30);
    MBCameraMotionWait();
    MBMusFadeOutSpeed(0, 1000);
    MBPlayerRotateStart(player, 0, 15);
    while (!MBPlayerRotateCheck(player)) {
        HuPrcVSleep();
    }
    motion = MBPlayerMotionCreate(player, 0xB00006);
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    MBMusPlay(0, 0x51, 0x7F, 0);
    MBPlayerMotionShiftSet(player, motion, 0.0f, 8.0f, 0);
    MBPlayerPosGet(player, &pos);
    pos.y += 800.0f;
    MBEffConfettiCreate(&pos, 200, 200.0f);
    mes = GMesCreate(4, 3, GwPlayer[player].charNo, -1, -1, -1, -1, -1, -1, -1);
    while (GMesStatGet(mes)) {
        HuPrcVSleep();
    }
    win = MBWinCreateHelp(0x100000);
    if (!MBPlayerAllComCheck()) {
        do {
            btn = 0;
            for (i = 0; i < 2; i++) {
                if (!GwPlayer[i].comF) {
                    btn |= MBPadBtnDown(i);
                }
            }
            HuPrcVSleep();
        } while (!(btn & 0x100));
    }
    MBWinKill(win);
    MBAudFXPlay(0x27);
    MBWipeFadeOut();
    MBPlayerMotionSet(player, 1, 0x40000001);
    MBPlayerMotionKill(player, motion);
    MBEffConfettiKill();
    owner = SingleGrpOwnerGet(SingleGrpGet(player));
    SingleResultSet(owner, 1);
}

static void SingleLoserMain(int player)
{
    int owner;

    if (!MBWipeSpecialStatGet()) {
        MBWipeDissolveFadeOut();
    }
    MBCameraPlayerViewSet(player, MBCameraPlayerViewAngleGet(2), 0, 1600.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBPlayerRotYSet(player, 0.0f);
    MBWipeFadeIn();
    MBPlayerCommonMotionCreate(player, 0xD);
    MBPlayerMotionShiftSet(player, 0xD, 0.0f, 8.0f, 0);
    CharFXPlay(GwPlayer[player].charNo, 0x207);
    while (!MBPlayerMotionEndCheck(player)) {
        HuPrcVSleep();
    }
    MBMusFadeOutSpeed(0, 2000);
    MBWipeSpecialCreate(1, 7, 120);
    MBWipeSpecialWait();
    MBWipeFadeOutTime(1);
    MBWipeSpecialKill();
    owner = SingleGrpOwnerGet(SingleGrpGet(player));
    SingleResultSet(owner, 0);
}

void MBBonusBlockInit(void)
{
    s16 masuTbl[8];
    int num;
    int i;

    BonusBlockNum = 0;
    num = MBMasuTypeTblGet(12, masuTbl);
    memset(bonusBlockWork, 0, sizeof(bonusBlockWork));
    for (i = 0; i < num; i++) {
        BonusBlockCreate(masuTbl[i]);
    }
    BonusBlockModelProc = HuPrcChildCreate(BonusBlockModelMain, HuPrcCurrentGet()->prio, 0x6000, 0, MBMainProc);
}

static void BonusBlockCreate(s16 masuId)
{
    BONUSBLOCK *block;
    Vec pos;

    block = &bonusBlockWork[BonusBlockNum++];
    block->modelId = MBModelCreate(MBBoardDataNumGet(0x8002B), NULL, 1);
    MBModelAttrSet(block->modelId, 0x40000002);
    MBModelLayerSet(block->modelId, 4);
    block->active = 1;
    block->masuId = masuId;
    block->alpha = 1.0f;
    MBMasuPosGet(masuId, &pos);
    MBModelPosSet(block->modelId, pos.x, 250.0f + pos.y, pos.z);
}

static const s8 bonusBlockValueTbl[4] = { 2, 3, 4, -1 };
static const s8 bonusBlockCoinTbl[8] = { 0, 1, 3, 5, 10, 20, 30, 0 };

static const BONUSBLOCK_SAIDATA bonusBlockSaiData = {
    0x8002A, 2, 1, bonusBlockCoinTbl, 0, 1, 1
};

void MBBonusBlockEvent(int player, s16 masuId)
{
    BONUSBLOCK *block;
    int i;
    int result;
    int coin;

    block = bonusBlockWork;
    for (i = 0; i < BonusBlockNum; i++, block++) {
        if (masuId == block->masuId) {
            break;
        }
    }
    MBWalkNumDispSet(player, FALSE);
    MBPlayerRotateStart(player, 0, 15);
    while (!MBPlayerRotateCheck(player)) {
        HuPrcVSleep();
    }
    MBCameraViewSet(player, 1);
    MBCameraMotionWait();
    MBModelAttrReset(block->modelId, 0x40000002);
    block->active = 0;
    result = MBSaiExec(player, &bonusBlockSaiData, bonusBlockValueTbl, -1, 0);
    coin = bonusBlockCoinTbl[result];
    MBCoinAddProcExec(0, player, coin, coin, 0, 0, 1, 0);
    MBSaiNumKill(player);
    MBPlayerMotionShiftSet(player, 9, 0.0f, 8.0f, 0);
    CharFXPlay(GwPlayer[player].charNo, 0x1FD);
    while (!MBPlayerMotionEndCheck(player)) {
        HuPrcVSleep();
    }
    MBCameraViewSet(player, 2);
    MBCameraMotionWait();
    MBWalkNumDispSet(player, TRUE);
    block->hitReady = 1;
    MBMotionTimeSet(block->modelId, 0.0f);
    MBModelAttrSet(block->modelId, 0x40000002);
}

static void BonusBlockModelMain(void)
{
    BONUSBLOCK *block;
    int turnPlayer;
    int i;
    Vec pos;

    while (1) {
        turnPlayer = GwSystem.turnPlayerNo;
        block = bonusBlockWork;
        for (i = 0; i < BonusBlockNum; i++, block++) {
            if (MBMasuTypeGet(block->masuId) != 12) {
                block->alpha = 0.0f;
            } else {
                if (block->hitReady && turnPlayer >= 0 && block->masuId != GwPlayer[turnPlayer].masuId) {
                    block->active = 1;
                    block->hitReady = 0;
                }
                if (block->active) {
                    if (block->alpha < 1.0f) {
                        block->alpha += 0.05f;
                        if (block->alpha > 1.0f) {
                            block->alpha = 1.0f;
                        }
                    }
                } else if (block->alpha > 0.0f) {
                    block->alpha -= 0.033333335f;
                    if (block->alpha < 0.0f) {
                        block->alpha = 0.0f;
                    }
                }
            }
            MBModelTPLvlSet(block->modelId, block->alpha);
            MBMasuPosGet(block->masuId, &pos);
            MBModelPosSet(block->modelId, pos.x,
                (250.0f + pos.y) + 100.0 * (0.1f * sin(3.141592653589793 * block->angle / 180.0)), pos.z);
            block->angle = (block->angle + 3) % 360;
        }
        HuPrcVSleep();
    }
}

void MBBonusBlockFadeSet(BOOL fade)
{
    BONUSBLOCK *block;
    int i;

    block = bonusBlockWork;
    for (i = 0; i < BonusBlockNum; i++, block++) {
        block->active = fade;
    }
}

void MBBonusBlockDispSet(BOOL disp)
{
    BONUSBLOCK *block;
    int i;

    block = bonusBlockWork;
    for (i = 0; i < BonusBlockNum; i++, block++) {
        block->active = disp;
        if (disp) {
            block->alpha = 1.0f;
        } else {
            block->alpha = 0.0f;
        }
        MBModelTPLvlSet(block->modelId, block->alpha);
    }
}
