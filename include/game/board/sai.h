#ifndef _GAME_BOARD_SAI_H
#define _GAME_BOARD_SAI_H

/* Board dice ("sai") rolls, result numbers and the NPC coin number. */
#include "dolphin.h"
#include "game/hu3d.h"
#include "game/object.h"

#define SAI_PLAYERNO_NULL 8 /* Slot used when a roll has no player (playerNo < 0). */

#define SAITYPE_EVENT 6
#define SAITYPE_PATAPATA_COIN 7
#define SAITYPE_CHANCE_TRADE 8
#define SAITYPE_CHANCE_CHAR 9
#define SAITYPE_BLOCK 18

#define SAI_COLOR_GREEN 0

typedef void (*SAIHITHOOK)(int result);
typedef u16 (*SAIPADBTNHOOK)(int playerNo);
typedef void (*SAIMOTHOOK)(int playerNo);

/* Dice block description passed to MBSaiExec for the block die (type 18). */
typedef struct SaiBlockData_s {
    /* 0x00 */ s32 dataNum; /* Board data number (DATANUM) of the die model. */
    /* 0x04 */ s16 valueNum; /* Faces on the block die. */
    /* 0x06 */ s16 color;
    /* 0x08 */ const s8 *coinTbl; /* Number shown for each face, indexed by result. */
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 padWinF;
    /* 0x14 */ s32 waitF;
} SAI_BLOCK_DATA;

void MBSaiInit(void);
void MBSaiClose(void);
int MBSaiMultiExec(int playerNo, int diceType, s8 *valueTbl, int *tutorialVal, BOOL padWinF,
    BOOL waitF, HuVecF *pos, int color);
int MBSaiTutorialExec(int playerNo, int diceType, s8 *valueTbl, int tutorialVal, BOOL padWinF,
    BOOL waitF, HuVecF *pos, int color);
int MBSaiPlayerExec(int playerNo, int diceType);
int MBSaiChanceTradeExec(int playerNo);
int MBSaiChanceCharExec(int playerNo, int *playerNoTbl);
int MBSaiExec(int playerNo, SAI_BLOCK_DATA *data, s8 *valueTbl, int tutorialVal, HuVecF *pos);
int MBSaiSingleExec(int playerNo, int diceType, int tutorialVal, BOOL padWinF, BOOL waitF,
    BOOL linkF, int color);
void MBSaiFadeSet(int playerNo);
void MBSaiKill(int playerNo);
BOOL MBSaiKillCheck(int playerNo);
BOOL MBSaiOtherKillCheck(int playerNo);
BOOL MBSaiKillCheckAll(void);
int MBSaiResultGet(int playerNo);
int MBSaiOtherResultGet(int playerNo);
void MBSaiHitHookSet(int playerNo, SAIHITHOOK hook);
void MBSaiObjHit(int playerNo);
void MBSaiPadBtnHookSet(int playerNo, SAIPADBTNHOOK hook);
void MBSaiMotHookSet(int playerNo, SAIMOTHOOK hook);
int MBSaiTypeGet(int playerNo);
void MBSaiTutorialNumSet(int playerNo, int tutorialVal);
int MBSaiTutorialNumGet(int playerNo);
int MBSaiValueNoGet(int playerNo);
int MBSaiMaxGet(int diceType);
int MBSaiValueMaxGet(int diceType);
BOOL MBSaiRegularCheck(int diceType);
OMOBJ *MBSaiNumObjCreate(int playerNo, HuVecF *startPos, HuVecF *targetPos, int value, int color,
    BOOL followF);
void MBSaiNumObjKill(OMOBJ *obj);
BOOL MBSaiNumStopCheck(int playerNo);
void MBSaiNumKill(int playerNo);
void MBSaiNumTeamKill(int playerNo);
void MBSaiNumShrinkSet(int playerNo);
OMOBJ *MBSaiSNpcNumCreate(int playerNo, HuVecF *pos);
OMOBJ *MBSaiSNpcNumObjCreate(HuVecF *pos, HuVecF *offset, int value, BOOL flagF, int color);
void MBSaiSNpcNumKill(OMOBJ *obj);
void MBSaiSNpcNumDispSet(OMOBJ *obj, BOOL dispF);
void MBSaiSNpcNumSet(OMOBJ *obj, int value);
void MBSaiSNpcNumPosSet(OMOBJ *obj, HuVecF *pos);
void MBSaiSNpcNumOfsSet(OMOBJ *obj, HuVecF *offset);
void MBSaiSNpcNumOfsGet(OMOBJ *obj, HuVecF *offset);

#endif
