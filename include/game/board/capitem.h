#ifndef _GAME_BOARD_CAPITEM_H
#define _GAME_BOARD_CAPITEM_H

#include "dolphin.h"
#include "game/object.h"

/* Per-use capsule process work (HUPROCESS property). MP6 CAPWORK equivalent. */
typedef struct CapsuleWork_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int targetPlayerNo;
    /* 0x08 */ int capsuleNo;
    /* 0x0C */ int masuId;
    /* 0x10 */ int masuIdNext;
    /* 0x14 */ int unk14[3];
    /* 0x20 */ u8 objWork[0x1E8C];
    /* 0x1EAC */ int effectModelId;
    /* 0x1EB0 */ u8 unk1EB0[0x5C];
    /* 0x1F0C */ int processNo;
    /* 0x1F10 */ OMOBJ *explodeObj;
    /* 0x1F14 */ OMOBJ *boostObj;
    /* 0x1F18 */ OMOBJ *snowObj;
    /* 0x1F1C */ OMOBJ *glowObj;
    /* 0x1F20 */ OMOBJ *ringObj;
    /* 0x1F24 */ OMOBJ *coinObj;
    /* 0x1F28 */ OMOBJ *coinManObj;
    /* 0x1F2C */ OMOBJ *starManObj;
    /* 0x1F30 */ OMOBJ *capLoseObj;
    /* 0x1F34 */ int unk1F34;
} CAPSULEWORK;

void MBCapsuleKinoko(void);
void MBCapsuleKinokoDestroy(void);
void MBCapsuleSKinoko(void);
void MBCapsuleSKinokoDestroy(void);
void MBCapsulePKinoko(void);
void MBCapsulePKinokoDestroy(void);
void MBCapsuleMKinoko(void);
void MBCapsuleMKinokoDestroy(void);
void MBCapsuleHanachan(void);
void MBCapsuleHanachanTeam(void);
void MBCapsuleHanachanDestroy(void);
void MBCapsuleTaihou(void);
void MBCapsuleTaihouTeam(void);
void MBCapsuleTaihouDestroy(void);
void MBCapsuleTaihouFlagSet(int flag);
void MBCapsuleHone(void);
void MBCapsuleHoneDestroy(void);
OMOBJ *MBKinokoObjCreate(CAPSULEWORK *work, int capsuleNo);
void MBKinokoObjShrinkSet(OMOBJ *obj);

#endif
