#ifndef _GAME_MGDATA_H
#define _GAME_MGDATA_H

/* Minigame metadata table (MgDataTbl, size 0x7C per entry). Layout from MP6 (game/mgdata.h). */
#include "dolphin.h"
#include "game/gamework.h"

#define MG_TYPE_4P 0
#define MG_TYPE_1VS3 1
#define MG_TYPE_2VS2 2
#define MG_TYPE_BATTLE 3
#define MG_TYPE_KUPA 4
#define MG_TYPE_LAST 5
#define MG_TYPE_KETTOU 6
#define MG_TYPE_DONKEY 7
#define MG_TYPE_678 8
#define MG_TYPE_NONE 9
#define MG_TYPE_MAX MG_TYPE_NONE

#define MG_TIME_DAY 0
#define MG_TIME_NIGHT 1
#define MG_TIME_MAX 2

#define MG_INST_TYPE_DAY 0
#define MG_INST_TYPE_NIGHT 1
#define MG_INST_TYPE_DECATHLON 2
#define MG_INST_TYPE_MAX 3

#define MG_INST_PAGE_MAX 5
#define MG_SUBGAME_MAX 3

typedef struct MgData_s {
    /* 0x00 */ u16 ovl;
    /* 0x02 */ u8 type;
    /* 0x04 */ u16 flag;
    /* 0x06 */ s8 recordNo;
    /* 0x08 */ u32 nameMes;
    /* 0x0C */ unsigned int dataDir;
    /* 0x10 */ unsigned int instPic[MG_TIME_MAX][MG_SUBGAME_MAX];
    /* 0x28 */ char *movie[MG_TIME_MAX][MG_SUBGAME_MAX];
    /* 0x40 */ u32 instMes[MG_INST_TYPE_MAX][MG_INST_PAGE_MAX];
} MGDATA;

extern MGDATA MgDataTbl[];
extern f32 MgModeFloat[16];
extern s32 MgModeInt[16];
extern GWCOMMON GwCommonBackup;
extern u8 MgModeWork[256];
extern s16 MgModeSubMode;
extern s16 MgModeScore[4];
extern s16 MgGameNo;
extern u8 MgModePlayNum;
extern u8 MgModeOrder[4];
extern int MgSubMode;
extern int MiracleBookEvtNo;
extern BOOL MgExitReq;
extern BOOL MgPauseExitF;
extern BOOL MgInstExitF;
extern BOOL MgBoard2Force;

s32 MgNoGet(s16 ovlNo);
int MgSubModeGet(void);
int MgDecaScoreCalc(int gameNo, int mgScore);

#endif
