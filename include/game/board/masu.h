#ifndef _GAME_BOARD_MASU_H
#define _GAME_BOARD_MASU_H

#include "humath.h"

#define MASU_LINK_MAX 5
#define MASU_MAX 256
#define MASU_NULL -1

#define MASU_LAYER_DEFAULT 0
#define MASU_LAYER_MAX 2

/* Space type ids stored in MASU.type are board-defined; see MBMasuTypeGet. */

typedef struct Masu_s {
    /* 0x00 */ u8 useMtxF : 1; /* Use matrix instead of pos/rot. */
    /* 0x00 */ u8 unk00_1 : 7;
    /* 0x01 */ u8 unk01;
    /* 0x02 */ s16 id;
    /* 0x04 */ HuVecF pos;
    /* 0x10 */ u16 flag; /* Movement flags (MoveFlag in the API). */
    /* 0x12 */ u16 unk12;
    /* 0x14 */ u32 mAttr; /* Extra flags (Flag in the API). */
    /* 0x18 */ HuVecF scale;
    /* 0x24 */ HuVecF rot;
    /* 0x30 */ u16 type;
    /* 0x32 */ s16 capsuleNo;
    /* 0x34 */ Mtx matrix;
    /* 0x64 */ u16 linkNum;
    /* 0x66 */ u16 linkTbl[MASU_LINK_MAX];
} MASU;

typedef int (*MASUPATHCHECKHOOK)(s16 id, u32 mAttr, s16 *linkTbl, BOOL endF);
typedef int (*MASUEVENTHOOK)(int playerNo, int id);

void MBMasuInit(int dataNum);
void MBMasuClose(void);
BOOL MBMasuDataRead(int dataNum);
void MBMasuNextSet(s16 id);
void MBMasuNextDispSet(BOOL dispF);
int MBMasuWalk(int playerNo, s16 id);
int MBMasuWalkEnd(int playerNo, s16 id);
int MBMasuWalkEndEvent(int playerNo, s16 id);
int MBMasuWalkPostEvent(int playerNo);
int MBMasuNumGet(void);
int MBMasuRawNumGet(void);
MASU *MBMasuGet(s16 id);
void MBMasuLayerSet(int layer);
int MBMasuLayerGet(void);
u16 MBMasuMoveFlagGet(s16 id);
void MBMasuMoveFlagSet(s16 id, u16 flag);
void MBMasuMoveFlagReset(s16 id, u16 flag);
u32 MBMasuFlagGet(s16 id);
void MBMasuFlagSet(s16 id, u32 flag);
void MBMasuFlagReset(s16 id, u32 flag);
u32 MBMasuEventValueGet(u32 outMask, u32 inMask);
u32 MBMasuEventBitGet(int outMask, u32 inMask);
int MBMasuTypeGet(s16 id);
void MBMasuTypeSet(s16 id, int type);
void MBMasuTypeChange(u16 oldType, u16 newType);
BOOL MBMasuDispCheck(s16 id);
void MBMasuCapsuleReset(void);
int MBMasuCapsuleGet(s16 id);
void MBMasuCapsuleSet(s16 id, int capsuleNo);
void MBMasuPosGet(s16 id, HuVecF *pos);
void MBMasuPosSet(s16 id, float x, float y, float z);
void MBMasuPosSetV(s16 id, HuVecF *pos);
void MBMasuCornerRotPosGet(s16 id, int cornerNo, HuVecF *pos);
void MBMasuCornerPosGet(s16 id, int cornerNo, HuVecF *pos);
void MBMasuRotGet(s16 id, HuVecF *rot);
void MBMasuRotSet(s16 id, float x, float y, float z);
void MBMasuRotSetV(s16 id, HuVecF *rot);
void MBMasuMtxGet(s16 id, Mtx matrix);
void MBMasuMtxSet(s16 id, Mtx matrix);
BOOL MBMasuDispGet(void);
void MBMasuDispSet(BOOL dispF);
void MBMasuDispMoveSet(u16 attr);
void MBMasuDispMoveReset(u16 attr);
u16 MBMasuDispMoveGet(void);
void MBMasuDispFlagSet(u32 attr);
void MBMasuDispFlagReset(u32 attr);
u32 MBMasuDispFlagGet(void);
void MBMasuModelDispSet(BOOL dispF);
void MBMasuFlowerSkipSet(s16 id, BOOL skipF);
BOOL MBMasuFlowerSkipGet(s16 id);
s16 MBMasuLinkGet(s16 id, int linkNo);
s16 MBMasuLinkNumGet(s16 id);
int MBMasuPathNoLoopCheck(s16 id, s16 *linkTbl);
int MBMasuPathCheck(s16 id, s16 *linkTbl, BOOL hookF);
s16 MBMasuMoveFlagFindLink(s16 id, u16 attr);
s16 MBMasuMoveFlagMatchFindLink(s16 id, u16 attr, u16 mask);
s16 MBMasuFlagFindLink(s16 id, u32 attr);
s16 MBMasuFlagMatchFindLink(s16 id, u32 attr, u32 mask);
s16 MBMasuTypeFindLink(s16 id, int type);
s16 MBMasuLinkSrcGet(s16 id, s16 *linkTbl);
int MBMasuTypeSearch(s16 id, s16 type);
int MBMasuTypeSearchEnd(s16 id, s16 type, BOOL hookF, BOOL dispF);
int MBMasuMoveFlagSearch(s16 id, u16 attr);
int MBMasuMoveFlagMatchSearch(s16 id, u16 attrValue, u16 attrMask);
int MBMasuMoveFlagSearchEnd(s16 id, u16 attrValue, u16 attrMask, BOOL hookF, BOOL dispF);
int MBMasuFlagSearch(s16 id, u32 attr);
int MBMasuFlagMatchSearch(s16 id, u32 mAttrValue, u32 mAttrMask);
int MBMasuFlagSearchEnd(s16 id, u32 mAttrValue, u32 mAttrMask, BOOL hookF, BOOL dispF);
int MBMasuIdSearch(s16 id, s16 targetId);
int MBMasuIdSearchEnd(s16 id, s16 targetId, BOOL hookF, BOOL dispF);
s16 MBMasuTypeFindPath(s16 id, s16 type);
s16 MBMasuTypeFindPathEnd(s16 id, s16 type, BOOL hookF, BOOL dispF);
s16 MBMasuMoveFlagFindPath(s16 id, u16 attr);
s16 MBMasuMoveFlagMatchFindPath(s16 id, u16 attrValue, u16 attrMask);
s16 MBMasuMoveFlagMatchFindPathEnd(s16 id, u16 attrValue, u16 attrMask, BOOL hookF, BOOL dispF);
s16 MBMasuFlagFindPath(s16 id, u32 attr);
s16 MBMasuFlagMatchFindPath(s16 id, u32 mAttrValue, u32 mAttrMask);
s16 MBMasuFlagMatchFindPathEnd(s16 id, u32 mAttrValue, u32 mAttrMask, BOOL hookF, BOOL dispF);
int MBMasuTypeTblGet(s16 type, s16 *list);
int MBMasuMoveFlagTblGet(u16 attr, s16 *list);
int MBMasuMoveFlagMatchTblGet(u16 attr, u16 mask, s16 *list);
int MBMasuFlagTblGet(u32 attr, s16 *list);
int MBMasuFlagMatchTblGet(u32 attr, u32 mask, s16 *list);
int MBMasuTypePathTblGet(s16 id, s16 type, s16 *list);
int MBMasuTypePathTblGetEnd(s16 id, s16 type, BOOL hookF, BOOL dispF, s16 *list);
int MBMasuMoveFlagPathLenGet(s16 id, u16 attr, u32 unused);
int MBMasuMoveFlagMatchPathLenGet(s16 id, u16 attrValue, u16 attrMask, u32 unused);
int MBMasuMoveFlagMatchPathLenGetEnd(s16 id, u16 attrValue, u16 attrMask, BOOL hookF, BOOL dispF, u32 unused);
s16 MBMasuMoveFlagFindPath2(s16 id, u32 attr);
int MBMasuFlagPathTblGet(s16 id, u32 mAttrValue, u32 mAttrMask, s16 *list);
int MBMasuFlagPathTblGetEnd(s16 id, u32 mAttrValue, u32 mAttrMask, BOOL hookF, BOOL dispF, s16 *list);
int MBMasuIdPathTblGet(s16 id, s16 targetId, s16 *list);
int MBMasuIdPathTblGetEnd(s16 id, s16 targetId, BOOL hookF, BOOL dispF, s16 *list);
void MBMasuWalkPostHookSet(MASUEVENTHOOK hook);
void MBMasuWalkPreHookSet(MASUEVENTHOOK hook);
void MBMasuHatenaHookSet(MASUEVENTHOOK hook);
void MBMasuPathCheckHookSet(MASUPATHCHECKHOOK hook);
int MBMasuSelfCapsulePassCheck(int playerNo, s16 id);
int MBMasuSelfCapsuleLandCheck(int playerNo, s16 id);
void MBMasuCapsuleLandExec(int playerNo);
void MBMasuCapsuleDispSet(BOOL dispF);
void MBMasuCapsuleFadeOnSet(BOOL fadeF);
void MBMasuPrizeReset(int playerNo);
int MBMasuPKinokoValueGet(int playerNo, s16 id);
int fn_8017E8CC(void);

#endif
