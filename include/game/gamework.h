#ifndef _GAME_GAMEWORK_H
#define _GAME_GAMEWORK_H

#include "dolphin.h"

/* Character, controller, CPU difficulty and group for each slot; size 0xA. */
typedef struct PlayerConfig_s {
    /* 0x0 */ s16 charNo;
    /* 0x2 */ s16 padNo;
    /* 0x4 */ s16 dif;
    /* 0x6 */ s16 grp;
    /* 0x8 */ s16 iscom; /* "type" in MP6 */
} GWPLAYERCONF;

/* Per-player board state; size 0x110. The first bitfield run must all be u16 (as in MP5/MP6): GC/1.3.2
 * (RELs) packs a u8 run followed by a u16 run differently from GC/2.6 (DOL) and makes the struct 0x114. */
typedef struct PlayerState_s {
    /* 0x000 */ u16 comDif : 2;
    /* 0x000 */ u16 comF : 1;
    /* 0x000 */ u16 charNo : 4;
    /* 0x000 */ u16 unk0_7 : 1;
    /* 0x001 */ u16 statusEffNo : 6; /* status effect type, see MBPlayerStatusEffSet */
    /* 0x001 */ u16 team : 2;
    /* 0x002 */ u16 unk2_f : 1;
    /* 0x002 */ u16 playerNo : 3; /* slot in the turn order */
    /* 0x002 */ u16 biriQF : 1; /* Biri-Q effect active */
    /* 0x002 */ u16 metalF : 1; /* metal effect active, see MBPlayerMetalSet */
    /* 0x002 */ u16 ghostF : 1; /* ghost effect active */
    /* 0x002 */ u16 ownerNo : 2; /* player index of the group leader, see single.c */
    /* 0x002 */ u16 unk2_0 : 7;
    /* 0x004 */ s8 handicap; /* starting star handicap set by MBPartyConfigSet; cleared per player by MBSingleConfigSet */
    /* 0x005 */ s8 padNo;
    /* 0x006 */ s8 capsule[6]; /* -1 when empty */
    /* 0x00C */ u16 statusEff : 3; /* MBPlayerStatusEffSet */
    /* 0x00C */ u16 moveF : 1; /* walking, cleared by the walk object */
    /* 0x00C */ u16 unkC_4 : 1;
    /* 0x00C */ u16 lightF : 1;
    /* 0x00C */ u16 orderNo : 4; /* turn order slot */
    /* 0x00C */ u16 unkD_0 : 2; /* written by the dice block with its max value (sai.c) */
    /* 0x00C */ u16 level : 2; /* capsule tier, read by the shop and capsule weights */
    /* 0x00C */ u16 unkD_4 : 2;
    /* 0x00E */ u8 unkE_7 : 1;
    /* 0x00E */ u8 grp : 2;
    /* 0x00E */ u8 statusEffCnt : 3; /* turns left on the status effect */
    /* 0x00E */ u8 subF : 1; /* which member of a team plays first */
    /* 0x00E */ u8 unkE_0 : 1;
    /* 0x00F */ s8 walkNum; /* steps left, -1 before the dice roll */
    /* 0x010 */ s16 masuId; /* current space */
    /* 0x012 */ s16 masuPrev; /* space the player came from */
    union {
        /* 0x014 */ s16 masuIdNext; /* space the player moves to next */
        /* 0x014 */ s16 masuTarget; /* space being walked to */
    };
    union {
        /* 0x016 */ s16 masuNext; /* forced destination, 0 if none */
        /* 0x016 */ s16 masuSrc; /* space the walk started from */
    };
    union {
        /* 0x018 */ s16 unk18;
        /* 0x018 */ s16 walkTotal; /* steps walked, capped at 999 */
    };
    /* 0x01A */ s16 capsuleNo; /* capsule chosen this turn, -1 if none */
    /* 0x01C */ s8 blueMasuNum; /* spaces landed on, capped at 99 */
    /* 0x01D */ s8 redMasuNum;
    /* 0x01E */ s8 unk1E;
    /* 0x01F */ s8 hatenaMasuNum;
    /* 0x020 */ s8 koopaMasuNum;
    /* 0x021 */ s8 micMasuNum;
    /* 0x022 */ s8 unk22;
    /* 0x023 */ s8 duelMasuNum;
    /* 0x024 */ s8 donkeyMasuNum;
    /* 0x025 */ s8 unk25;
    /* 0x026 */ s16 coin;
    /* 0x028 */ s16 coinTotalMg;
    /* 0x02A */ s16 coinTotal;
    /* 0x02C */ s16 coinMax;
    /* 0x02E */ s16 coinBattle;
    /* 0x030 */ s16 mgCoin;
    /* 0x032 */ s16 mgCoinBonus;
    /* 0x034 */ s32 mgScore;
    /* 0x038 */ s16 star;
    /* 0x03A */ s16 starMax;
    /* 0x03C */ s16 capsuleUseNum;
    /* 0x03E */ s16 unk3E;
    /* 0x040 */ u16 starHist[52]; /* stars at the end of each turn (index turnNo - 1) */
    /* 0x0A8 */ u16 coinHist[52]; /* coins at the end of each turn */
} GWPLAYER;

/* Decathlon-style score entry; size 0x18. */
typedef struct DecaScore_s {
    /* 0x00 */ s8 charNo;
    /* 0x02 */ u16 mgScore[10];
    /* 0x16 */ u16 finalScore;
} GW_DECA_SCORE;

/* Bit names inferred from m785Dll use and the MP6 layout (GwSystem); size 0x2C8. */
typedef struct SystemState_s {
    /* 0x00 */ u8 partyF : 1;
    /* 0x00 */ u8 tagF : 1;
    /* 0x00 */ u8 unk0_2 : 6;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ u8 bonusStarF : 1;
    /* 0x02 */ u8 mgInstDispF : 1;
    /* 0x02 */ u8 mgComDispF : 1;
    /* 0x02 */ u8 mgPack : 3;
    /* 0x02 */ u8 messSpeed : 2;
    /* 0x03 */ u8 saveMode : 2;
    /* 0x03 */ u8 unk3_2 : 6;
    /* 0x04 */ u8 turnNo;
    /* 0x05 */ u8 turnMax;
    /* 0x06 */ u8 starFlag; /* bit per candidate Star space already used */
    /* 0x07 */ u8 starTotal;
    /* 0x08 */ u8 starPos : 3;
    /* 0x08 */ u8 boardNo : 5;
    /* 0x09 */ s8 last5Effect;
    /* 0x0A */ s8 turnPlayerNo;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ u8 unkC_0 : 1;
    /* 0x0C */ u8 team : 1; /* 8 player mode */
    /* 0x0C */ u8 turnParity : 1; /* toggles after each round */
    /* 0x0C */ u8 koopaTimeCnt : 3; /* turns since the last Koopa time event */
    /* 0x0C */ u8 unkC_6 : 2;
    /* 0x0D */ u8 unkD_0 : 4;
    /* 0x0D */ u8 shopNightF : 4; /* bit per shop index: night shop active */
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ u32 randSeed;
    /* 0x14 */ u8 unk14[0x18 - 0x14];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 koopaTimeEventNum;
    /* 0x1C */ u8 boardWork[0x20];
    /* 0x3C */ u8 comKeyDelay;
    /* 0x3D */ u8 unk3D;
    /* 0x3E */ s8 playerMode; /* turn state machine step, see PlayerTurnExec */
    /* 0x3F */ u8 unk3F;
    /* 0x40 */ u16 mgNo; /* current minigame, 0xFFFF if unselected */
    /* 0x42 */ s16 mgPlayers;
    /* 0x44 */ u8 unk44[0x46 - 0x44];
    /* 0x46 */ s16 masuCapsule[256]; /* capsule on each space, indexed by space id */
    /* 0x246 */ u8 flag[8][16];
    /* 0x2C6 */ u8 unk2C6[2];
} GWSYSTEM;

/* Save data; size 0xB48. Layout verified against GWCommonInit. */
typedef struct GameStat_s {
    /* 0x000 */ char magic[4];
    /* 0x004 */ u16 unk4;
    /* 0x006 */ u8 language : 3;
    /* 0x006 */ u8 outputMode : 2;
    /* 0x006 */ u8 vibrateF : 1;
    /* 0x006 */ u8 mic : 2;
    /* 0x008 */ OSTime time;
    /* 0x010 */ s8 unk10[0x24 - 0x10];
    /* 0x024 */ u32 mgUnlock[4];
    /* 0x034 */ u32 record[14];
    /* 0x06C */ u16 charPlayNum[11][15];
    /* 0x1B6 */ u16 boardPlayNum[11];
    /* 0x1CC */ u16 boardMaxStar[11][15];
    /* 0x316 */ u16 boardMaxCoin[11][15];
    /* 0x460 */ u8 singleMgWinNum[4];
    /* 0x464 */ u8 singleBoardPlayNum[3];
    /* 0x468 */ u64 singleBoardFlag[3];
    /* 0x480 */ u8 saveEnableF : 1;
    /* 0x480 */ u8 map7Unlock : 1;
    /* 0x480 */ u8 veryHardUnlock : 1;
    /* 0x480 */ u8 m562VeryHardUnlock : 1;
    /* 0x480 */ u8 unk480_4 : 1;
    /* 0x480 */ u8 unkFlag4 : 1;
    /* 0x480 */ u8 viewOpening : 1;
    /* 0x480 */ u8 viewEnding : 1;
    /* 0x481 */ u8 partyMgInstDispF : 1;
    /* 0x481 */ u8 partyMgComDispF : 1;
    /* 0x481 */ u8 partyMgPack : 3;
    /* 0x481 */ u8 partyMessSpeed : 2;
    /* 0x481 */ u8 unk481_0 : 1;
    /* 0x482 */ u8 partySaveMode : 2;
    /* 0x482 */ u8 storyMgInstDispF : 1;
    /* 0x482 */ u8 storyMgComDispF : 1;
    /* 0x482 */ u8 storyMgPack : 3;
    /* 0x482 */ u8 unk482_0 : 1;
    /* 0x483 */ u8 storyMessSpeed : 2;
    /* 0x483 */ u8 storySaveMode : 2;
    /* 0x483 */ u8 unk483_4 : 4;
    /* 0x484 */ u8 confTurnNum : 7;
    /* 0x484 */ u8 confBonusStar : 1;
    /* 0x485 */ u8 confTag : 1;
    /* 0x485 */ u8 confSingleDiff : 2;
    /* 0x485 */ u8 unk485_3 : 5;
    /* 0x486 */ s8 lastBoard;
    /* 0x487 */ u8 unk487[0x9FE - 0x487];
    /* 0x9FE */ GW_DECA_SCORE decaScore[10];
    /* 0xAEE */ u16 decaMgRecord[10];
    /* 0xB02 */ u8 unkB02[0xB10 - 0xB02];
    /* 0xB10 */ u32 bankStar;
    /* 0xB14 */ u16 bankStarAward;
    /* 0xB18 */ u32 saveFlag[2];
    /* 0xB20 */ u32 pageReadFlag[2];
    /* 0xB28 */ u32 mikeActRecord[3];
    /* 0xB34 */ u8 unkB34;
    /* 0xB38 */ u32 singlePrizeFlag[2];
    /* 0xB40 */ u8 unkB40[0xB48 - 0xB40];
} GWCOMMON;

extern GWSYSTEM GwSystem;
extern GWCOMMON GwCommon;
extern GWPLAYERCONF GwPlayerConf[8];
extern GWPLAYER GwPlayer[8];
extern GWCOMMON GwCommonOrig;
extern GW_DECA_SCORE GwMgDecaScore[4];
extern u32 GwSingleMgFlag[3];
extern u32 GwSinglePrizeFlag[2];
extern s16 GwLanguage;
extern s16 GwLanguageSave;
extern s32 GwPlayerNum;
extern s16 GwMgNightF;

#include "game/flag.h"

static inline s32 GWLanguageGet(void)
{
    return GwCommon.language;
}

static inline BOOL GWVibrateGet(void)
{
    return GwCommon.vibrateF;
}

static inline void GWLanguageSet(int languageNo)
{
    GwCommon.language = languageNo;
}

/* MP7 does not stop rumble here (MP6 does when value is FALSE). */
static inline void GWVibrateSet(BOOL value)
{
    GwCommon.vibrateF = value;
}

static inline void GWMgInstDispSet(BOOL flag)
{
    GwSystem.mgInstDispF = flag;
}

static inline void GWMgComDispSet(BOOL flag)
{
    GwSystem.mgComDispF = flag;
}

/* Message speed 0/1/2 selects a CPU key delay of 16/32/48 frames. */
static inline void GWMessSpeedSet(int value)
{
    GwSystem.messSpeed = value;
    switch (value) {
        case 0:
            GwSystem.comKeyDelay = 16;
            break;
        case 2:
            GwSystem.comKeyDelay = 48;
            break;
        default:
            GwSystem.comKeyDelay = 32;
            break;
    }
}

static inline int GWMessSpeedGet(void)
{
    if (GwSystem.messSpeed == 3) {
        GwSystem.messSpeed = 1;
    }
    return GwSystem.messSpeed;
}

static inline void GWSaveModeSet(int value)
{
    GwSystem.saveMode = value;
}

/* Mode 3 (unset) is rewritten to 1 (never save) on read. */
static inline int GWSaveModeGet(void)
{
    if (GwSystem.saveMode == 3) {
        GwSystem.saveMode = 1;
    }
    return GwSystem.saveMode;
}

static inline BOOL GWPartyGet(void)
{
    return GwSystem.partyF;
}

static inline BOOL GWTeamFGet(void)
{
    return GwSystem.tagF;
}

static inline BOOL GWMgInstDispGet(void)
{
    return GwSystem.mgInstDispF;
}

static inline BOOL GWMgComDispGet(void)
{
    return GwSystem.mgComDispF;
}

/* Out-of-range pack (5+) is rewritten to 0 on read. */
static inline int GWMgPackGet(void)
{
    if (GwSystem.mgPack >= 5) {
        GwSystem.mgPack = 0;
    }
    return GwSystem.mgPack;
}

static inline int GWBoardNoGet(void)
{
    return GwSystem.boardNo;
}

static inline void GWPartySet(BOOL flag)
{
    GwSystem.partyF = flag;
}

void GWInit(void);
void GWCommonInit(void);
int GWComKeyDelayGet(void);
void GWMgRecordSet(int recordNo, u32 recordValue);
u32 GWMgRecordGet(int recordNo);
void GWCharColorGet(int charNo, GXColor *colorOut);
void GWPlayNumSet(int boardNo, u8 playCount);
void GWPlayNumAdd(int boardNo, u8 playCount);
u16 GWPlayNumGet(int boardNo);
void GWBoardMaxStarSet(int boardNo, s32 starCount, u8 charNo);
u16 GWBoardMaxStarGet(int boardNo, u8 charNo);
void GWBoardMaxCoinSet(int boardNo, s32 coinCount, u8 charNo);
u16 GWBoardMaxCoinGet(int boardNo, u8 charNo);
int GWCharPlayNumInc(int charNo, int boardNo);
int GWCharPlayNumGet(int charNo, int boardNo);
void GWCharPlayNumSet(int charNo, int boardNo, int playCount);
BOOL GWMgUnlockGet(int mgNo);
void GWMgUnlockSet(int mgNo);
BOOL GWMgCustomGet(int mgNo);
void GWMgCustomSet(int mgNo);
void GWMgCustomReset(int mgNo);
s16 GWPlayerCoinGet(int playerNo);
void GWPlayerCoinSet(int playerNo, s16 coin);
void GWPlayerCoinAdd(int playerNo, s16 coin);
void GWPlayerStarSet(int playerNo, s16 star);
void GWPlayerStarAdd(int playerNo, s16 star);
int GWPlayerStarGet(int playerNo);
void GWSinglePrizeFlagSet(int flag);
BOOL GWSinglePrizeFlagGet(int flag);
void GWSingleDataInit(void);
void GWSinglePrizeSaveFlagSet(void);
BOOL GWSinglePrizeSaveFlagGet(int flag);
BOOL GWSingleMgFlagSet(int mgNo); /* behaves as a getter */
void GWBankStarAdd(u16 starCount);
void GWBankStarSub(u16 starCount);
u32 GWBankStarGet(void);
u16 GWBankStarAwardGet(void);
void GWBankStarAwardReset(void);
void GWSaveFlagSet(int flag);
void GWSaveFlagReset(int flag);
BOOL GWSaveFlagGet(int flag);
void GWPageReadFlagSet(int flag);
BOOL GWPageReadFlagGet(int flag);
void GWMgPlayNumSet(u16 playCount);
u16 GWMgPlayNumGet(void);
void GWMgPlayNumAdd(s16 playCountDelta);
void GWMikeActRecordSet(s16 recordNo, u32 recordValue);
u32 GWMikeActRecordGet(s16 recordNo);
u16 GWSingleMgWinNumGet(void);
void GWSingleMgWinNumSet(u16 winCount);
u16 GWSingleMgRecordNumGet(void);
void GWSingleMgRecordNumSet(u16 recordCount);
void GWSaveDebugSet(void);
void HuPadRumbleSet(s16 padNo, s16 maxTime, s16 offTime, s16 onTime);
s16 HuPadStatGet(s16 padNo);

#endif
