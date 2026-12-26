#ifndef _GAME_BOARD_COIN_H
#define _GAME_BOARD_COIN_H

#include "game/hu3d.h"

#define MB_COIN_TYPE_COIN 0
#define MB_COIN_TYPE_STAR 1

/* Transform and alpha state of one coin/digit/star model slot; size 0x40. */
typedef struct MBCoinObj_s {
    /* 0x00 */ HuVecF pos;
    /* 0x0C */ HuVecF rot;
    /* 0x18 */ HuVecF scale;
    /* 0x24 */ float alpha;
    /* 0x28 */ u32 work[6]; /* Coin rain state, see COINRAINWORK in coin.c. */
} MBCOINOBJ;

void MBCoinInit(void);
void MBCoinClose(void);
s16 MBCoinObjCreate(void);
s16 MBCoinObjCreate2(void);
s16 MBCoinMdlCreate(int modelNo, int motNo);
s16 MBCoinMdlCreate2(int modelNo, int motNo);
s16 MBStarMdlCreate(void);
s16 MBStarMdlCreate2(void);
MBCOINOBJ *MBCoinMdlGet(s16 objId);
void MBCoinMdlNumDec(s16 objId);
void MBCoinMdlKill(s16 objId);
void MBCoinMdlPosSet(s16 objId, float x, float y, float z);
void MBCoinMdlPosSetV(s16 objId, HuVecF *pos);
void MBCoinMdlPosGet(s16 objId, HuVecF *pos);
void MBCoinMdlRotSet(s16 objId, float x, float y, float z);
void MBCoinMdlRotSetV(s16 objId, HuVecF *rot);
void MBCoinMdlRotGet(s16 objId, HuVecF *rot);
void MBCoinMdlScaleSet(s16 objId, float x, float y, float z);
void MBCoinMdlScaleSetV(s16 objId, HuVecF *scale);
void MBCoinMdlScaleGet(s16 objId, HuVecF *scale);
void MBCoinMdlAlphaSet(s16 objId, float alpha);
float MBCoinMdlAlphaGet(s16 objId);
void MBCoinMdlDispSet(s16 objId, BOOL dispF);
BOOL MBCoinMdlDispGet(s16 objId);
void MBCoinMdlLayerSet(s16 objId, u16 layer);
void MBCoinMdlMotSet(s16 objId, int motNo);

void MBCoinEffCreate(HuVecF *pos);
void MBCoinCollectEffCreate(HuVecF *pos);
void MBCoin3EffCreate(HuVecF *pos);

s16 MBCoinDispCreate(int type, HuVecF *pos, int coinNum, int sign, BOOL playSe);
s16 MBCoinDispPlayerCreate(int type, int playerNo, int coinNum, int sign, BOOL playSe);
void MBCoinDispKill(s16 id);
BOOL MBCoinDispKillCheck(s16 id);
BOOL MBCoinDispKillAllCheck(void);

int MBCoinAddProcExec(int type, int playerNo, int num, int sign, BOOL dispF, BOOL fastF,
    BOOL rainF, BOOL waitF);
int MBCoinAddExec(int type, int grpNo, int num, int sign, BOOL dispF, BOOL fastF, BOOL rainF,
    BOOL waitF, int unused, int splitF);
void MBCoinAddAllProcExec(int type, int *addNum, int *sign, BOOL dispF, BOOL fastF, BOOL rainF,
    BOOL waitF);
void MBCoinAddAllExec(int type, int *addNum, int *sign, BOOL dispF, BOOL fastF, BOOL rainF,
    BOOL waitF, int *splitF);

#endif
