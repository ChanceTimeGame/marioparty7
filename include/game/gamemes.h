#ifndef _GAME_GAMEMES_H
#define _GAME_GAMEMES_H

/* Game message system (game/gamemes.c): timers, minigame notices, pause prompt, score boxes.
 * Layout from MP6 (game/gamemes.h). */
#include "dolphin.h"
#include "humath.h"
#include "stdarg.h"
#include "game/object.h"
#include "game/sprite.h"

#define GMES_ID_NONE -1
#define GMES_MAX 8
#define GMES_SPRMAX 16

#define GMES_MES_NULL 0
#define GMES_MES_TIMER 1
#define GMES_MES_MG 2
#define GMES_MES_MG_2VS2 3
#define GMES_MES_MG_WINNER 4
#define GMES_MES_MG_1VS3 5
#define GMES_MES_MG_BATTLE 6
#define GMES_MES_MG_4P 7
#define GMES_MES_MG_KUPA 8
#define GMES_MES_MG_LAST 9
#define GMES_MES_MG_KETTOU 10
#define GMES_MES_MG_DONKEY 11
#define GMES_MES_MG_SD 12
#define GMES_MES_MG_DRAW 13
#define GMES_MES_MG_RECORD 14

#define GMES_STAT_NONE 0
#define GMES_STAT_EXIST (1 << 0)
#define GMES_STAT_TIMEEND (1 << 2)
#define GMES_STAT_KILL (1 << 3)
#define GMES_STAT_FXPLAY (1 << 4)

#define GMES_DISP_NONE 0
#define GMES_DISP_UPDATE 1
#define GMES_DISP_SET 2
#define GMES_DISP_HIDE 3

typedef s16 GMESID;
typedef struct GMes_s GAMEMES;
typedef BOOL (*GMESEXEC)(GAMEMES *mes);
typedef BOOL (*GMESCREATE)(GAMEMES *mes, va_list args);

/* Size 0x80. */
struct GMes_s {
    /* 0x00 */ GMESEXEC exec;
    /* 0x04 */ void *buf;
    /* 0x08 */ HuVec2f pos;
    /* 0x10 */ HuVec2f scale;
    /* 0x18 */ float unk18;
    /* 0x1C */ float angle;
    /* 0x20 */ float winScale;
    /* 0x24 */ float unk24;
    /* 0x28 */ s16 time;
    /* 0x2A */ s16 timeMax;
    /* 0x2C */ s16 timerVal;
    /* 0x2E */ s16 subMode;
    /* 0x30 */ s16 work;
    /* 0x32 */ s16 charNum;
    /* 0x34 */ s16 dispMode;
    /* 0x36 */ s16 dispValue;
    /* 0x38 */ s16 mesMode;
    /* 0x3A */ HUSPR_GROUPID grpId[GMES_SPRMAX];
    /* 0x5A */ HUSPRID sprId[GMES_SPRMAX];
    /* 0x7A */ u8 mesNo;
    /* 0x7B */ u8 stat;
    /* 0x7C */ GXColor color;
};

extern GAMEMES GMesData[GMES_MAX];
extern s16 GMesTime;
extern u8 GMesCloseF;
extern u8 GMesDebugF;
extern unsigned int GMesVWait;
extern int GMesLanguageNo;
extern OMOVL GMesOvlPrev;

void GMesInit(void);
void *GMesDataRead(unsigned int dataNum);
void GMesExec(void);
GMESID GMesCreate(s16 mesNo, ...);
GAMEMES *GMesGet(GMESID id);
u8 GMesStatGet(GMESID id);
void GMesPosSet(GMESID id, float posX, float posY);
void GMesDispSet(GMESID id, s16 mode, s16 value);
void GMesKill(GMESID id);
void GMesClose(void);
BOOL GMesKillCheck(void);
void GMesStub(void);
void GMesSprKill(GAMEMES *mes);
BOOL GMesTimerInit(GAMEMES *mes, va_list args);
BOOL GMesTimerExec(GAMEMES *mes);
int GMesStrCreate(GAMEMES *mes, char *str, s16 flag);
int GMesStrCopy(GAMEMES *mes, s16 id);
void GMesPauseCreate(void);
void GMesPauseCancel(void);
void GMesPauseEnable(BOOL enable);
void GMesPracticeCreate(void);
void GMesEnd(void);
void GMesExitCheck(OMOBJ *obj);
GMESID GMesStrWinCreate(GAMEMES *mes, u32 winMessId);

/* Minigame notice callbacks (game/mggamemes.c), referenced by GMesTbl. */
BOOL GMesMg4PInit(GAMEMES *mes, va_list args);
BOOL GMesMg4PExec(GAMEMES *mes);
BOOL GMesMg2Vs2Init(GAMEMES *mes, va_list args);
BOOL GMesMg2Vs2Exec(GAMEMES *mes);
BOOL GMesMgWinInit(GAMEMES *mes, va_list args);
BOOL GMesMgWinExec(GAMEMES *mes);
BOOL GMesMg1Vs3Init(GAMEMES *mes, va_list args);
BOOL GMesMg1Vs3Exec(GAMEMES *mes);
BOOL GMesMgBattleInit(GAMEMES *mes, va_list args);
BOOL GMesMgBattleExec(GAMEMES *mes);
BOOL GMesMgKoopaInit(GAMEMES *mes, va_list args);
BOOL GMesMgKoopaExec(GAMEMES *mes);
BOOL GMesMgRareInit(GAMEMES *mes, va_list args);
BOOL GMesMgRareExec(GAMEMES *mes);
BOOL GMesMgKettouInit(GAMEMES *mes, va_list args);
BOOL GMesMgKettouExec(GAMEMES *mes);
BOOL GMesMgDonkeyInit(GAMEMES *mes, va_list args);
BOOL GMesMgDonkeyExec(GAMEMES *mes);
BOOL GMesMgSdInit(GAMEMES *mes, va_list args);
BOOL GMesMgSdExec(GAMEMES *mes);
BOOL GMesMgDrawInit(GAMEMES *mes, va_list args);
BOOL GMesMgDrawExec(GAMEMES *mes);
BOOL GMesMgRecordInit(GAMEMES *mes, va_list args);
BOOL GMesMgRecordExec(GAMEMES *mes);

/* Score boxes. */
void MgScoreBoxInit(void);
HUSPR_GROUPID MgScoreBoxCreate(s16 sizeX, s16 sizeY);
HUSPR_GROUPID MgScoreBoxCreateRound(s16 sizeX, s16 sizeY, s16 round);
HUSPR_GROUPID MgScoreBoxCreateChar(s16 sizeX, s16 sizeY, s16 charNo);
HUSPR_GROUPID MgScoreBoxCreateCharMulti(s16 sizeX, s16 sizeY, s16 num, u8 *charNo);
void MgScoreBoxKill(HUSPR_GROUPID gid);
void MgScoreBoxColorSet(HUSPR_GROUPID gid, u8 r, u8 g, u8 b);
void MgScoreBoxCharColorSet(HUSPR_GROUPID gid, s16 charNo);
void MgScoreBoxTPLvlSet(HUSPR_GROUPID gid, float tpLvl);
void MgScoreBoxPosSet(HUSPR_GROUPID gid, float posX, float posY);
void MgScoreBoxDispSet(HUSPR_GROUPID gid, BOOL disp);

#endif
