#ifndef _GAME_BOARD_PLAYER_H
#define _GAME_BOARD_PLAYER_H

#include "dolphin.h"
#include "humath.h"
#include "game/object.h"
#include "game/process.h"
#include "game/board/model.h"

typedef BOOL (*MBPLAYERTURNHOOK)(int playerNo);
typedef BOOL (*MBPLAYERHOOK)(int playerNo);
typedef void (*MBPLAYERWALKHOOK)(int playerNo);

typedef struct MbPlayerWork_s MBPLAYERWORK;

/* Per-player board work; size 0x84. */
struct MbPlayerWork_s {
    /* 0x00 */ MBMODELID modelId;
    /* 0x02 */ s16 motNo;
    /* 0x04 */ u8 playerNo;
    /* 0x05 */ u8 charNo;
    /* 0x06 */ u8 unk06;
    /* 0x07 */ u8 cornerNo;
    /* 0x08 */ u8 corner;
    /* 0x09 */ u8 unk09;
    /* 0x0A */ s16 masuId;
    /* 0x0C */ s16 unk0C; /* masu the player was last position-fixed on */
    /* 0x0E */ s16 masuNext;
    /* 0x10 */ s16 masuPrev;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 state;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ u8 idleF : 1;
    /* 0x18 */ u8 unk18_6 : 1;
    /* 0x18 */ u8 moveEndF : 1;
    /* 0x18 */ u8 moveF : 1; /* also marks the second (sub) team member, see PlayerMotReset and MBPlayerMoveFlagTeamCheck */
    /* 0x18 */ u8 waitF : 1;
    /* 0x18 */ u8 turnF : 1;
    /* 0x18 */ u8 subF : 1;
    /* 0x18 */ u8 unk18_1 : 1;
    /* 0x19 */ u8 unk19[3];
    /* 0x1C */ OMOBJ *rotateObj;
    /* 0x20 */ OMOBJ *moveObj;
    /* 0x24 */ OMOBJ *unk24;
    /* 0x28 */ OMOBJ *walkNumObj;
    /* 0x2C */ OMOBJ *posFixObj;
    /* 0x30 */ OMOBJ *metalObj;
    /* 0x34 */ OMOBJ *biriQObj;
    /* 0x38 */ OMOBJ *ghostObj;
    /* 0x3C */ MBPLAYERHOOK preTurnHook;
    /* 0x40 */ MBPLAYERHOOK postTurnHook;
    /* 0x44 */ MBPLAYERWALKHOOK walkHook;
    /* 0x48 */ HuVecF posFixLocal;
    /* 0x54 */ HuVecF posFixOfs;
    /* 0x60 */ s16 walkQueue[8];
    /* 0x70 */ int walkQueueNum;
    /* 0x74 */ HUPROCESS *walkProc;
    /* 0x78 */ HUPROCESS *cmdProc;
    /* 0x7C */ void *cmdBuf;
    /* 0x80 */ MBPLAYERWORK *otherP;
};

MBPLAYERWORK *MBPlayerWorkGet(int playerNo);

#endif
