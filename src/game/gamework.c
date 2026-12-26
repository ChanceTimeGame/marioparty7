/*
 * Stores shared save data, player totals, mode options, records, and unlock flags.
 *
 * Authored by Claude Sonnet 5.5 - Effort: not exposed to agent
 */
#include "game/gamework.h"
#include "game/flag.h"
#include "dolphin/os.h"
#include <string.h>

/* Defined in objsub.c as s16; the call site here treats the result as int. */
extern int omPadDisableChk(s16 padNo);

#define GW_FLAG_BIT_MASK 31
#define GW_MG_BASE 701
#define GW_MG_UNLOCK_BIT(mgNo) (1 << (((mgNo) - GW_MG_BASE) & GW_FLAG_BIT_MASK))
#define GW_FLAG_PRACTICE 0x10010
#define GW_BANK_STAR_MAX 99999

/* Definitions are in reverse address order. */
GW_DECA_SCORE GwMgDecaScore[4];
/* Minigame bits recorded during the current single-player board session. */
u32 GwSingleMgFlag[3];
/* Default save-state template copied into GwCommon at startup. */
GWCOMMON GwCommonOrig;
GWCOMMON GwCommon;
GWSYSTEM GwSystem;
GWPLAYER GwPlayer[8];
GWPLAYERCONF GwPlayerConf[8];

/* Prize bits earned during the current single-player board session. */
u32 GwSinglePrizeFlag[2];
static u16 SingleMgWinNum;
static u16 SingleMgRecordNum;
static u16 MgPlayNum;
s16 GwMgNightF;

s16 GwLanguage = 1;
/* Never referenced by code. */
#pragma force_active on
s16 GwLanguageSave = -1;
#pragma force_active reset
s32 GwPlayerNum = 4;

/* Called once at startup to reset game state and choose initial human or CPU slots. */
void GWInit(void)
{
    int slotNo;
    GwLanguage = 1;
    GWCommonInit();
    _InitFlag();
    memset(&GwPlayerConf[0], 0, sizeof(GwPlayerConf));
    memset(&GwPlayer[0], 0, sizeof(GwPlayer));
    memset(&GwSystem, 0, sizeof(GwSystem));
    for(slotNo=0; slotNo<8; slotNo++) {
        GWPLAYERCONF *playerConfig = &GwPlayerConf[slotNo];
        playerConfig->charNo = slotNo;
        playerConfig->padNo = slotNo & 3;
        playerConfig->dif = 0;
        playerConfig->grp = slotNo & 3;
        if(omPadDisableChk(playerConfig->padNo) == 0) {
            playerConfig->iscom = 0;
        } else {
            playerConfig->iscom = 1;
        }
    }
    GWLanguageSet(GwLanguage);
    GWVibrateSet(TRUE);
    GWMgInstDispSet(TRUE);
    GWMgComDispSet(TRUE);
    GWMessSpeedSet(1);
    GWSaveModeSet(0);
    GWPartySet(TRUE);
    GwPlayerNum = 4;
    for(slotNo=0; slotNo<4; slotNo++) {
        GwCommon.singleMgWinNum[slotNo] = 0;
    }
    for(slotNo=0; slotNo<3; slotNo++) {
        GwCommon.singleBoardPlayNum[slotNo] = 0;
        GwCommon.singleBoardFlag[slotNo] = 0;
    }
}

/* Builds the default save state, copies it to GwCommon, and resets runtime options. */
void GWCommonInit(void)
{
    GWCOMMON *commonP = &GwCommonOrig;
    int entryNo;
    int boardNo;
    int charNo;
    memset(commonP, 0, sizeof(GWCOMMON));
    commonP->magic[0] = 0;
    commonP->unk4 = 0;
    commonP->language = GwLanguage;
    commonP->outputMode = 1;
    commonP->vibrateF = TRUE;
    commonP->mic = 1;
    commonP->time = 0;
    commonP->mgUnlock[0] = 0;
    commonP->mgUnlock[1] = 0;
    commonP->mgUnlock[2] = 0;
    commonP->mgUnlock[3] = 0;
    commonP->mgUnlock[0] |= GW_MG_UNLOCK_BIT(707);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(777);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(778);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(779);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(780);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(781);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(782);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(783);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(784);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(789);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(790);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(791);
    commonP->mgUnlock[0] |= GW_MG_UNLOCK_BIT(715);
    commonP->mgUnlock[0] |= GW_MG_UNLOCK_BIT(716);
    commonP->mgUnlock[0] |= GW_MG_UNLOCK_BIT(717);
    commonP->mgUnlock[0] |= GW_MG_UNLOCK_BIT(719);
    commonP->mgUnlock[0] |= GW_MG_UNLOCK_BIT(720);
    commonP->mgUnlock[0] |= GW_MG_UNLOCK_BIT(729);
    commonP->mgUnlock[0] |= GW_MG_UNLOCK_BIT(730);
    commonP->mgUnlock[0] |= GW_MG_UNLOCK_BIT(731);
    commonP->mgUnlock[0] |= GW_MG_UNLOCK_BIT(732);
    commonP->mgUnlock[2] |= GW_MG_UNLOCK_BIT(788);
    commonP->record[0] = 60*60;
    commonP->record[1] = 60*60;
    commonP->record[2] = 30*60;
    commonP->record[3] = 60*60;
    commonP->record[4] = 60*60;
    commonP->record[5] = 60*60;
    commonP->record[6] = 60*60;
    commonP->record[7] = 1000;
    commonP->record[8] = 60*60;
    commonP->record[9] = 60*60;
    commonP->record[10] = 60*60;
    commonP->record[11] = 4500;
    commonP->record[12] = 60*60;
    commonP->record[13] = 0;
    for(boardNo=0; boardNo<11; boardNo++) {
        for(charNo=0; charNo<15; charNo++) {
            commonP->charPlayNum[boardNo][charNo] = 0;
        }
        commonP->boardPlayNum[boardNo] = 0;
        for(entryNo=0; entryNo<15; entryNo++) {
            commonP->boardMaxStar[boardNo][entryNo] = 0;
            commonP->boardMaxCoin[boardNo][entryNo] = 0;
        }
    }
    commonP->saveEnableF = FALSE;
    commonP->map7Unlock = FALSE;
    commonP->veryHardUnlock = FALSE;
    commonP->m562VeryHardUnlock = FALSE;
    commonP->unkFlag4 = FALSE;
    commonP->viewOpening = FALSE;
    commonP->viewEnding = FALSE;
    commonP->storyMgInstDispF = commonP->partyMgInstDispF = TRUE;
    commonP->storyMgComDispF = commonP->partyMgComDispF = TRUE;
    commonP->storyMgPack = commonP->partyMgPack = 0;
    commonP->storyMessSpeed = commonP->partyMessSpeed = 1;
    commonP->storySaveMode = commonP->partySaveMode = 0;
    commonP->confTurnNum = 20;
    commonP->confBonusStar = TRUE;
    commonP->confTag = FALSE;
    commonP->confSingleDiff = 1;
    for(entryNo=0; entryNo<10; entryNo++) {
        commonP->decaScore[entryNo].charNo = -1;
    }
    commonP->decaMgRecord[0] = 60*60;
    commonP->decaMgRecord[1] = 60*60;
    commonP->decaMgRecord[2] = 60*60;
    commonP->decaMgRecord[3] = 60*60;
    commonP->decaMgRecord[4] = 60*60;
    commonP->decaMgRecord[5] = 60*60;
    commonP->decaMgRecord[6] = 60*60;
    commonP->decaMgRecord[7] = 60*60;
    commonP->decaMgRecord[8] = 60*60;
    commonP->decaMgRecord[9] = 60*60;
    commonP->singlePrizeFlag[0] = commonP->singlePrizeFlag[1] = 0;
    commonP->bankStar = 0;
    commonP->bankStarAward = 0;
    commonP->saveFlag[0] = commonP->saveFlag[1] = 0;
    commonP->pageReadFlag[0] = commonP->pageReadFlag[1] = 0;
    commonP->mikeActRecord[0] = commonP->mikeActRecord[1] = commonP->mikeActRecord[2] = 300*60;
    commonP->unkB34 = 0;
    commonP->lastBoard = -1;
    memcpy(&GwCommon, &GwCommonOrig, sizeof(GWCOMMON));
    GWVibrateSet(TRUE);
    GWMgInstDispSet(TRUE);
    GWMgComDispSet(TRUE);
    GWMessSpeedSet(1);
    GWSaveModeSet(0);
    for(entryNo=0; entryNo<4; entryNo++) {
        GwCommon.singleMgWinNum[entryNo] = 0;
    }
    for(entryNo=0; entryNo<3; entryNo++) {
        GwCommon.singleBoardPlayNum[entryNo] = 0;
        GwCommon.singleBoardFlag[entryNo] = 0;
    }
}

/* Returns the CPU input delay in frames; an invalid delay resets message speed to normal. */
int GWComKeyDelayGet(void)
{
    if(GwSystem.comKeyDelay > 48) {
        GWMessSpeedSet(1);
    }
    return GwSystem.comKeyDelay;
}

/* Stores a new record; practice results leave the saved record unchanged. */
void GWMgRecordSet(int recordNo, u32 recordValue)
{
    if(!_CheckFlag(GW_FLAG_PRACTICE)) {
        GwCommon.record[recordNo] = recordValue;
    }
}

u32 GWMgRecordGet(int recordNo)
{
    return GwCommon.record[recordNo];
}

/* Copies the character color; characters beyond the eight listed receive zero. */
void GWCharColorGet(int charNo, GXColor *colorOut)
{
    GXColor characterColors[15] = {
        { 227, 67, 67, 255 },
        { 68, 67, 227, 255 },
        { 241, 158, 220, 255 },
        { 67, 228, 68, 255 },
        { 138, 60, 180, 255 },
        { 146, 85, 55, 255 },
        { 227, 228, 68, 255 },
        { 40, 40, 40, 255 }
    };
    *colorOut = characterColors[charNo];
}

/* Sets a board play counter, limiting the supplied count to 99. */
void GWPlayNumSet(int boardNo, u8 playCount)
{
    if(playCount > 99) {
        playCount = 99;
    }
    GwCommon.boardPlayNum[boardNo] = playCount;
}

/* Adds to the board play count; the sum narrows to u8 before the cap of 99. */
void GWPlayNumAdd(int boardNo, u8 playCount)
{
    playCount += GwCommon.boardPlayNum[boardNo];
    if(playCount > 99) {
        playCount = 99;
    }
    GwCommon.boardPlayNum[boardNo] = playCount;
}

u16 GWPlayNumGet(int boardNo)
{
    return GwCommon.boardPlayNum[boardNo];
}

void GWBoardMaxStarSet(int boardNo, s32 starCount, u8 charNo)
{
    GwCommon.boardMaxStar[boardNo][charNo] = starCount;
}

u16 GWBoardMaxStarGet(int boardNo, u8 charNo)
{
    return GwCommon.boardMaxStar[boardNo][charNo];
}

void GWBoardMaxCoinSet(int boardNo, s32 coinCount, u8 charNo)
{
    GwCommon.boardMaxCoin[boardNo][charNo] = coinCount;
}

u16 GWBoardMaxCoinGet(int boardNo, u8 charNo)
{
    return GwCommon.boardMaxCoin[boardNo][charNo];
}

/* Increments a character's board counter, capped at 99, and returns the new count. */
int GWCharPlayNumInc(int charNo, int boardNo)
{
    int playCount = GwCommon.charPlayNum[boardNo][charNo]+1;
    if(playCount > 99) {
        playCount = 99;
    }
    GwCommon.charPlayNum[boardNo][charNo] = playCount;
    return playCount;
}

int GWCharPlayNumGet(int charNo, int boardNo)
{
    return GwCommon.charPlayNum[boardNo][charNo];
}

void GWCharPlayNumSet(int charNo, int boardNo, int playCount)
{
    GwCommon.charPlayNum[boardNo][charNo] = playCount;
}

/* Returns the saved unlock bit for a minigame number. */
BOOL GWMgUnlockGet(int mgNo)
{
    int wordIndex;
    int bitIndex;
    mgNo -= GW_MG_BASE;
    wordIndex = mgNo >> 5;
    bitIndex = mgNo % 32;
    if(GwCommon.mgUnlock[wordIndex] & (1 << bitIndex)) {
        return TRUE;
    } else {
        return FALSE;
    }
}

void GWMgUnlockSet(int mgNo)
{
    int wordIndex;
    int bitIndex;
    mgNo -= GW_MG_BASE;
    wordIndex = mgNo >> 5;
    bitIndex = mgNo % 32;
    GwCommon.mgUnlock[wordIndex] |= (1 << bitIndex);
}

BOOL GWMgCustomGet(int mgNo)
{

}

void GWMgCustomSet(int mgNo)
{

}

void GWMgCustomReset(int mgNo)
{

}

s16 GWPlayerCoinGet(int playerNo)
{
    return GwPlayer[playerNo].coin;
}

/* Practice mode skips the update; otherwise clamps to 0..999 and tracks the maximum. */
void GWPlayerCoinSet(int playerNo, s16 coin)
{
    if(!_CheckFlag(GW_FLAG_PRACTICE)) {
        if(coin < 0) {
            coin = 0;
        }
        if(coin > 999) {
            coin = 999;
        }
        if(coin > GwPlayer[playerNo].coinMax) {
            GwPlayer[playerNo].coinMax = coin;
        }
        GwPlayer[playerNo].coin = coin;
    }
}

void GWPlayerCoinAdd(int playerNo, s16 coin)
{
    GWPlayerCoinSet(playerNo, coin+GwPlayer[playerNo].coin);
}

/* Clamps stars to 0..999 and tracks the maximum. */
void GWPlayerStarSet(int playerNo, s16 star)
{
    if(star < 0) {
        star = 0;
    }
    if(star > 999) {
        star = 999;
    }
    if(star > GwPlayer[playerNo].starMax) {
        GwPlayer[playerNo].starMax = star;
    }
    GwPlayer[playerNo].star = star;
}

void GWPlayerStarAdd(int playerNo, s16 star)
{
    GWPlayerStarSet(playerNo, star+GwPlayer[playerNo].star);
}

int GWPlayerStarGet(int playerNo)
{
    return GwPlayer[playerNo].star;
}

void GWSinglePrizeFlagSet(int flag)
{
    if(flag > 63) {
        return;
    }
    GwSinglePrizeFlag[flag >> 5] |= 1 << (flag & GW_FLAG_BIT_MASK);
}

BOOL GWSinglePrizeFlagGet(int flag)
{
    if(flag > 63) {
        return FALSE;
    }
    return (1 << (flag & GW_FLAG_BIT_MASK)) & GwSinglePrizeFlag[flag >> 5];
}

/* Clears session prizes, minigame bits, wins, and records. */
void GWSingleDataInit(void)
{
    GwSinglePrizeFlag[0] = GwSinglePrizeFlag[1] = 0;
    GwSingleMgFlag[0] = GwSingleMgFlag[1] = GwSingleMgFlag[2] = 0;
    SingleMgWinNum = SingleMgRecordNum = 0;
}

/* Copies session prize bits into the saved prize set. */
void GWSinglePrizeSaveFlagSet(void)
{
    GwCommon.singlePrizeFlag[0] |= GwSinglePrizeFlag[0];
    GwCommon.singlePrizeFlag[1] |= GwSinglePrizeFlag[1];
}

BOOL GWSinglePrizeSaveFlagGet(int flag)
{
    if(flag > 63) {
        return FALSE;
    }
    return GwCommon.singlePrizeFlag[flag >> 5] & (1 << (flag & GW_FLAG_BIT_MASK));
}

/* Despite the symbol name this only queries the session minigame bit (MP6 fn_8003D12C). */
BOOL GWSingleMgFlagSet(int mgNo)
{
    mgNo -= GW_MG_BASE;
    if(mgNo >= 96 || mgNo < 0) {
        return FALSE;
    }
    return (1 << (mgNo & GW_FLAG_BIT_MASK)) & GwSingleMgFlag[mgNo >> 5];
}

/* Adds to the bank balance and award counter, saturating each at GW_BANK_STAR_MAX. */
void GWBankStarAdd(u16 starCount)
{
    if(GwCommon.bankStar+starCount > GW_BANK_STAR_MAX) {
        GwCommon.bankStar = GW_BANK_STAR_MAX;
    } else {
        GwCommon.bankStar += starCount;
    }
    if(GwCommon.bankStarAward+starCount > GW_BANK_STAR_MAX) {
        GwCommon.bankStarAward = GW_BANK_STAR_MAX;
    } else {
        GwCommon.bankStarAward += starCount;
    }
}

void GWBankStarSub(u16 starCount)
{
    if(GwCommon.bankStar < starCount) {
        GwCommon.bankStar = 0;
    } else {
        GwCommon.bankStar -= starCount;
    }
}

u32 GWBankStarGet(void)
{
    return GwCommon.bankStar;
}

u16 GWBankStarAwardGet(void)
{
    return GwCommon.bankStarAward;
}

void GWBankStarAwardReset(void)
{
    GwCommon.bankStarAward = 0;
}

void GWSaveFlagSet(int flag)
{
    if(flag > 63) {
        return;
    }
    GwCommon.saveFlag[flag >> 5] |= 1 << (flag & GW_FLAG_BIT_MASK);
}

void GWSaveFlagReset(int flag)
{
    if(flag > 63) {
        return;
    }
    GwCommon.saveFlag[flag >> 5] &= ~(1 << (flag & GW_FLAG_BIT_MASK));
}

BOOL GWSaveFlagGet(int flag)
{
    if(flag > 63) {
        return FALSE;
    }
    return GwCommon.saveFlag[flag >> 5] & (1 << (flag & GW_FLAG_BIT_MASK));
}

void GWPageReadFlagSet(int flag)
{
    if(flag > 63) {
        return;
    }
    GwCommon.pageReadFlag[flag >> 5] |= 1 << (flag & GW_FLAG_BIT_MASK);
}

BOOL GWPageReadFlagGet(int flag)
{
    if(flag > 63) {
        return FALSE;
    }
    return GwCommon.pageReadFlag[flag >> 5] & (1 << (flag & GW_FLAG_BIT_MASK));
}

void GWMgPlayNumSet(u16 playCount)
{
    MgPlayNum = playCount;
}

u16 GWMgPlayNumGet(void)
{
    return MgPlayNum;
}

/* Adjusts the play counter; negative underflow clamps to zero, the total caps at 10000. */
void GWMgPlayNumAdd(s16 playCountDelta)
{
    if(playCountDelta < 0 && MgPlayNum < -playCountDelta) {
        MgPlayNum = 0;
        return;
    }
    MgPlayNum += playCountDelta;
    if(MgPlayNum > 10000) {
        MgPlayNum = 10000;
    }
}

void GWMikeActRecordSet(s16 recordNo, u32 recordValue)
{
    GwCommon.mikeActRecord[recordNo] = recordValue;
}

u32 GWMikeActRecordGet(s16 recordNo)
{
    return GwCommon.mikeActRecord[recordNo];
}

u16 GWSingleMgWinNumGet(void)
{
    return SingleMgWinNum;
}

void GWSingleMgWinNumSet(u16 winCount)
{
    SingleMgWinNum = winCount;
}

u16 GWSingleMgRecordNumGet(void)
{
    return SingleMgRecordNum;
}

void GWSingleMgRecordNumSet(u16 recordCount)
{
    SingleMgRecordNum = recordCount;
}

/* Debug save setup: unlocks every minigame and the listed options, and sets the bank balance. */
void GWSaveDebugSet(void)
{
    s16 wordIndex;
    for(wordIndex=0; wordIndex<4; wordIndex++) {
        GwCommon.mgUnlock[wordIndex] = ~0U;
    }
    GwCommon.map7Unlock = TRUE;
    GwCommon.veryHardUnlock = TRUE;
    GwCommon.m562VeryHardUnlock = TRUE;
    GwCommon.bankStar = 46490;
}
