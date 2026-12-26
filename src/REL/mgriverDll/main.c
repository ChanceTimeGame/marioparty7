#define MGRIVERDLL_IMPL /* HuAudAUXSet with a result, see audio.h */
#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/misc.h"
#include "game/mgdata.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"
#include "game/saveload.h"
#include "game/pad.h"
#include "game/esprite.h"

/* mgriverDll: MRiver minigame module (MP7 REL). */

extern void *memset(void *dst, int val, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);
extern void OSReport(const char *fmt, ...);

/* Unlock table: 3 rows of 10 minigame numbers (MRiverUnlockTbl, rows at +0x0, +0x28, +0x50). */
const s32 MRiverUnlockTbl[3][10] = {
    { 0x2BD, 0x2C0, 0x2C8, 0x2D1, 0x2D5, 0x2EB, 0x2EF, 0x2F6, 0x2F9, 0x2FB },
    { 0x2C2, 0x2C7, 0x2C9, 0x2D3, 0x2D4, 0x2D6, 0x2F0, 0x2F3, 0x2F8, 0x2FC },
    { 0x2BE, 0x2BF, 0x2C4, 0x2CA, 0x2D2, 0x2DD, 0x2F1, 0x2F7, 0x2FA, 0x2FD },
};

/* Layout of the four player ranks (row of the table in fn_1_5338) per minigame of MRiverUnlockTbl. */
const s32 lbl_1_rodata_88[3][10] = {
    { 0, 0, 0, 1, 1, 2, 2, 2, 2, 3 },
    { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3 },
    { 0, 0, 0, 0, 1, 1, 2, 2, 2, 3 },
};

/* Settings block (MRiverConf, 0x30 bytes). */
typedef struct MRiverConf_s {
    /* 0x00 */ u8 state;      /* 0 fresh, 1 resume, 2 return from a sub-mode (ObjectSetup) */
    /* 0x01 */ u8 unk01;      /* difficulty picked in stage 9 (0..2); save flag 0x2E + unk01 is set when it is cleared */
    /* 0x02 */ u8 unk02[3];   /* per difficulty: 0 locked (save flags 0x2E, 0x2F), 1 open, 2 not all minigames unlocked */
    /* 0x05 */ u8 charNo;     /* character of player 0 (GwPlayerConf[0].charNo) */
    /* 0x06 */ u8 unk06;      /* GwPlayerConf[0] copy / count written back to it */
    /* 0x07 */ u8 unk07;      /* 1 when the third choice was taken at the challenge (argument of fn_1_5338) */
    /* 0x08 */ u8 unk08;      /* minigames done so far: host column = % 5, row = / 5 */
    /* 0x09 */ u8 unk09;      /* minigames won */
    /* 0x0A */ u8 unk0A;      /* current win streak */
    /* 0x0B */ u8 unk0B;      /* best win streak */
    /* 0x0C */ u8 unk0C;      /* wins in the current row of five */
    /* 0x0D */ u8 unk0D;      /* tries left (max 3) */
    /* 0x0E */ u8 unk0E;      /* rows cleared without a loss */
    /* 0x0F */ u8 unk0F;
    /* 0x10 */ u8 unk10[5];   /* per host column: 0 gone, 1 normal host, 2 special host */
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s16 unk1C;     /* MRiverUnlockTbl entry picked by fn_1_5238 */
    /* 0x1E */ u8 unk1E;      /* index picked by fn_1_5238 (0..9) */
    /* 0x1F */ u8 unk1F;      /* nonzero: fn_1_3C7C opens the esp panel */
    /* 0x20 */ u8 optA;       /* GwCommon byte 0xB04, bits 25..26 (IBM) */
    /* 0x21 */ u8 optB;       /* GwCommon byte 0xB05 (see MRiverSettingsLoad) */
    /* 0x22 */ u8 optC;       /* GwCommon byte 0xB04, bits 27..28 (IBM) */
    /* 0x23 */ u8 optD;       /* GwCommon byte 0xB08 */
    /* 0x24 */ u8 optE;       /* GwCommon byte 0xB04, bits 29..31 (IBM) */
    /* 0x25 */ u8 optF;       /* GwCommon byte 0xB06 */
    /* 0x26 */ u8 optG;       /* GwCommon byte 0xB07 */
    /* 0x27 */ u8 pad27;
    /* 0x28 */ s32 unk28;     /* GwCommon word 0xB0C */
    /* 0x2C */ u8 charNext[3]; /* (charNo + 1..3) % 10 */
    /* 0x2F */ u8 pad2F;
} MRiverSettings;

/* Slot pool element (0x50 bytes), filled by the spawn helpers. */
typedef struct MRiverSlot_s {
    /* 0x00 */ u32 flags;     /* bit 0x100 set by MRiverSlotSetPos */
    /* 0x04 */ f32 pos04;     /* x (fn_1878) */
    /* 0x08 */ f32 pos08;     /* x copy (fn_1878) */
    /* 0x0C */ f32 pos0C;     /* y (fn_1878) */
    /* 0x10 */ f32 pos10;     /* y copy (fn_1878) */
    /* 0x14 */ f32 pos14;     /* z (fn_1878) */
    /* 0x18 */ f32 pos18;     /* z copy (fn_1878) */
    /* 0x1C */ f32 heading1C; /* heading of the move (fn_2AD8) */
    /* 0x20 */ f32 heading20; /* same heading, second copy (fn_2AD8) */
    /* 0x24 */ f32 unk24;     /* scale of the vertical arc (fn_1_E0C) */
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ Vec ease;      /* shares of the duration spent easing in (x), moving (y) and easing out (z) */
} MRiverSlot; /* size 0x50 */

/* Work block (MRiverWork, memset to 0x142C in MRiverWorkInit). */
typedef struct MRiverWork_s {
    /* 0x00 */ f32 posX;      /* scene model position, blended by fn_1_E0C */
    /* 0x04 */ f32 posY;
    /* 0x08 */ f32 posZ;
    /* 0x0C */ f32 rotY;      /* scene model heading, blended by fn_1_E0C */
    /* 0x10 */ f32 lastX;     /* position of the last spawned slot (fn_1878) */
    /* 0x14 */ f32 lastY;
    /* 0x18 */ f32 lastZ;
    /* 0x1C */ f32 lastHeading; /* heading of the last move (fn_2AD8) */
    /* 0x20 */ s32 mode;      /* set from the argument of MRiverWorkInit */
    /* 0x24 */ MRiverSlot slots[0x40];
    /* 0x1424 */ s32 slotCount; /* MRiverSlotAlloc allocates slots[slotCount], max 0x40 */
    /* 0x1428 */ s32 unk1428;
} MRiverWork; /* size 0x142C */

/* Object pool entry (MRiverObjTbl, 8 entries of 0x14). */
typedef struct MRiverObjSlot_s {
    /* 0x00 */ s32 unk00;     /* 0 when free */
    /* 0x04 */ s32 unk04;     /* -1 when free */
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
} MRiverObjSlot; /* size 0x14 */


/* Prototypes for every function, address order. Unread functions are void(void) until their jobs. */
s32 MRiverUnlockAll(s32 group);
f32 MRiverModelPosX(s32 model);
void MRiverOvlHisReset(s32 unused);
void MRiverAudFadeAll(s32 speed);
s32 _prolog(void);
void _epilog(void);
void MRiverCamPadUpdate(void);
f32 fn_1_4C4(f32 t, f32 a, f32 b, f32 c);
f32 fn_1_777C(f32 t, f32 a, f32 b, f32 c);
s32 fn_1_5FAC(u32 mask);
void MRiverWinInit(s32 speakerNo);
void MRiverWinMesSet(s32 messNum);
void MRiverWinWait(void);
s16 MRiverWinChoiceGet(s16 choiceNo);
s16 MRiverWinChoiceOn(s16 choiceNo);
void MRiverWinInsertMes(s32 messNum, s16 insertNo);
void MRiverWinCloseKill(void);
s32 MRiverWinCreate(s32 idx, s32 x, s32 y, s32 messNum, s32 w, s32 h);
s32 MRiverWinPosSet(s32 idx, s32 x, s32 y);
void MRiverWinKill(s32 idx);
void MRiverWorkInit(MRiverWork *work, s32 mode);
void fn_1_E0C(MRiverWork *work);
s32 MRiverSlotCount(MRiverWork *work);
void MRiverSlotReset(MRiverWork *work);
MRiverSlot *MRiverSlotAlloc(MRiverWork *work);
MRiverSlot *fn_1_17D8(MRiverWork *work, s32 n);
MRiverSlot *fn_1_1878(MRiverWork *work, f32 x, f32 y, f32 z);
MRiverSlot *fn_1_198C(MRiverWork *work, f32 heading);
MRiverSlot *fn_1_1B88(MRiverWork *work, s32 a);
MRiverSlot *fn_1_1C54(MRiverWork *work, s32 a, s32 b, s32 c, s32 d);
MRiverSlot *fn_1_1D34(MRiverWork *work, s32 unused, s32 b, s32 c);
MRiverSlot *fn_1_1DFC(MRiverWork *work, s32 n);
MRiverSlot *fn_1_1EB0(MRiverWork *work, s32 n);
MRiverSlot *fn_1_1F64(MRiverWork *work, s32 a, s32 b);
MRiverSlot *MRiverSlotSetPos(MRiverSlot *slot, f32 x, f32 y, f32 z);
MRiverSlot *fn_1_2048(MRiverWork *work);
MRiverSlot *fn_1_20F0(MRiverWork *work, f32 x, f32 y, f32 z, s32 n);
MRiverSlot *fn_1_21F8(MRiverWork *work, f32 heading, s32 n);
MRiverSlot *fn_1_2408(MRiverWork *work, f32 x, f32 y, f32 z, s32 n);
MRiverSlot *fn_1_275C(MRiverWork *work, f32 x, f32 y, f32 z, f32 w, s32 n);
MRiverSlot *fn_1_2AD8(MRiverWork *work, f32 x, f32 y, f32 z, s32 n);
MRiverSlot *fn_1_2F84(MRiverWork *work, f32 x, f32 y, f32 z, f32 w, s32 n);
s32 fn_1_3424(s32 idx);
s32 fn_1_35AC(s32 idx);
s32 fn_1_3648(s32 model);
s32 fn_1_37C4(s32 unused);
void MRiverSetDir(s32 dir);
void fn_1_3A38(s32 model);
void MRiverSePlay(s32 seNo);
void fn_1_3AEC(s32 idx);
void MRiverSeStop(s32 idx);
void fn_1_3C7C(void);
void fn_1_43D8(void);
void MRiverSetFlag44(void);
void fn_1_490C(void);
void fn_1_49D8(void);
void fn_1_5238(void);
void fn_1_5338(s32 dispF);
void fn_1_5724(MRiverWork *work, s32 a, s32 c);
void MRiverSettingsLoad(void);
void MRiverSettingsApply(void);
void MRiverSettingsSave(void);
void MRiverSettingsRestore(void);
void MRiverSettingsInit(void);
void MRiverMainProc(OMOBJ *obj);
void MRiverGameMain(void);
void fn_1_11B24(void);
void fn_1_11C0C(s32 kind, f32 f1, f32 f2, f32 f3, f32 f4, f32 f5, f32 f6, f32 f7);
void fn_1_11D88(HU3D_MODEL *modelP, Mtx *mtx);
void fn_1_124E4(OMOBJ *obj);
void fn_1_13F14(s32 mode, s32 unit);
void ObjectSetup(void);
void MRiverPause(s32 pause);
void MRiverNop(void);
void fn_1_160BC(void);
void MRiverProcStart(void);
void MRiverSetFlag52(s16 value);
s16 MRiverPlayerCoinBonus(s32 playerNo);

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

/* Data block of the actor object (MRiverActor->data). */
typedef struct MRiverActorData_s {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 playerNo; /* player that omVibrate shakes */
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 charNo;
    /* 0x10 */ s32 padNo;    /* 0 for a COM player */
    /* 0x14 */ u8 unk14[0x4C];
} MRiverActorData; /* size 0x60 */


/* Sound pan (0..127, 64 is the middle) for a scene x position. */
#define MRIVER_PAN(x) ((s16)(0.5 + (64.0f + (24.0f * ((x) / 800.0f)))))


/* Ring buffer of 200 queued entries (0x24 bytes each), written by fn_1_11C0C. */
typedef struct MRiverQueueEntry_s {
    /* 0x00 */ s32 kind;
    /* 0x04 */ s32 active;
    /* 0x08 */ f32 f08;
    /* 0x0C */ f32 f0C;
    /* 0x10 */ f32 f10;
    /* 0x14 */ f32 f14;
    /* 0x18 */ f32 f18;
    /* 0x1C */ f32 f1C;
    /* 0x20 */ f32 f20;
} MRiverQueueEntry; /* size 0x24 */

typedef struct ESPRITE_s {
    /* 0x00 */ s16 groupMemberIndex;
    /* 0x02 */ s16 animationSlot;
} ESPRITE;

typedef struct ESPANIM_s {
    /* 0x00 */ u32 dataNumber;
    /* 0x04 */ u16 referenceCount;
    /* 0x08 */ ANIMDATA *animation;
} ESPANIM; /* size 0xC */

extern ESPRITE esprite[];
extern ESPANIM espanim[];


/* Option byte 0xB04 of GwCommon (see MRiverSettingsLoad). */
typedef struct MRiverSaveOpt_s {
    /* 0x0 */ u8 savedF : 1; /* saved options exist */
    /* 0x0 */ u8 optA : 2;
    /* 0x0 */ u8 optC : 2;
    /* 0x0 */ u8 optE : 3;
    /* 0x1 */ u8 optB;
    /* 0x2 */ u8 optF;
    /* 0x3 */ u8 optG;
    /* 0x4 */ u8 optD;
    /* 0x8 */ s32 unk28;
} MRiverSaveOpt;

/* Data, in section order. */
u32 lbl_1_data_0[14] = { /* data directories, not read in this module */
    0xAC0000, 0x4B0000, 0xDD0000, 0x1090000, 0x1010000, 0x200000, 0xFA0000,
    0x440000, 0xEA0000, 0xD60000, 0x3D0000, 0xD60000, 0xD60000, 0xD60000,
};
u32 lbl_1_data_38[16] = { /* character motion files of the player, the first 13 entries are used */
    0xB00000, 0xB00001, 0xB00002, 0xB00003, 0xB00004, 0xB00006, 0xB00014, 0xAA0031,
    0xB00028, 0xB0000D, 0xAA0028, 0xB0001D, 0xB00018, 0xFFFF0000, 0xFFFFFFFF, 0xFFFFFFFF,
};
s32 lbl_1_data_78 = 1;  /* history offset for omOvlReturnEx when the module ends */
s32 lbl_1_data_7C = -1; /* unit group (unit / 10) of the last mode 2 setup */
s32 lbl_1_data_80 = -1; /* unit variant ((unit % 10) / 5) of the last mode 2 setup */
/* Hook object names: host type 0, 1 and the special host (2). */
char MRiverHookName[3][0x20] = { "lance", "itemhook_R", "c010m1-itemhook-r" };
char lbl_1_data_E4[3][0x20] = { "lance", "itemhook_R", "c010m1-itemhook-r" }; /* object names read for the hook position */
s32 lbl_1_data_144 = 300; /* not read in this module */
s32 lbl_1_data_148[2] = { 0, 0 };  /* 1 while the vehicle follows its work block */
s32 MRiverSeId[2] = { -1, -1 };    /* sound effect ids, -1 when stopped */
HuVecF lbl_1_data_158 = { 0.0f, 5000.0f, 0.0f }; /* light position, direction and color, not read in this module */
HuVecF lbl_1_data_164 = { 0.0f, -0.5f, -1.0f };
GXColor lbl_1_data_170 = { 0xB0, 0xB0, 0xFF, 0xFF };
f32 lbl_1_data_174[3] = { 0.0f, 0.0f, 0.0f }; /* screen position of the row mark */
s32 MRiverDir = 2;
s32 lbl_1_data_184 = 1;
s32 lbl_1_data_188 = -1; /* optB value the esps in slots 21..23 were made for, -1 when none */
f32 lbl_1_data_18C[3] = { 0.625f, 0.625f, 0.625f }; /* scale of the three difficulty esps */
char lbl_1_data_198[2][0x20] = { "player", "guide" }; /* vehicle object names */

MRiverObjSlot MRiverObjTbl[8];
OMOBJMAN *MRiverObjMan;  /* object manager, set in ObjectSetup */
s16 MRiverWinInitArg;
s32 MRiverLight;
MRiverSettings MRiverConf;
char MRiverScoreStr[4][10]; /* number texts inserted into the result windows */
MRiverQueueEntry MRiverQueue[200];
s32 MRiverEspId[50];
MRiverWork MRiverPlayerWork;
MRiverWork MRiverGuideWork;
MRiverWork MRiverHostWork[5]; /* one per host column */
MRiverWork MRiverSpecialWork;
s16 MRiverWinNext;       /* window being built or opened, -1 when none */
s16 MRiverWinCur;        /* current window id, -1 when none */
s32 MRiverWinId[12];
s32 MRiverWinOfsX[12];
s32 MRiverWinOfsY[12];
s16 MRiverFlag52;
s16 lbl_1_bss_50;
s32 lbl_1_bss_4C;        /* 0..2 frame counter of the ending particles */
s32 lbl_1_bss_48;
s32 MRiverFlag44;
s32 lbl_1_bss_40;        /* tick counter of fn_1_43D8 */
s32 MRiverFlag3C;
f32 lbl_1_bss_38;        /* y speed of the row mark */
f32 lbl_1_bss_34;        /* y offset of the row mark */
HuVecF lbl_1_bss_28;     /* not used */
s32 lbl_1_bss_24;        /* 1 once the exit asked by omSysExitReq has started */
s32 MRiverQueueHead;     /* index of the next entry to write */
s32 lbl_1_bss_1C;        /* not used */
s32 lbl_1_bss_18;        /* frame of the ending camera move, 0 when it does not run */
s32 lbl_1_bss_14;        /* not used */
s32 MRiverFlag10;
s32 MRiverStage;
s32 lbl_1_bss_8;         /* not used */
OMOBJ *MRiverActor;      /* actor object pointer (fn_1_5724) */
HUPROCESS *lbl_1_bss_0;  /* process that runs MRiverGameMain, NULL until the first frame */

/* Random factor in [-1, 1]. */
#define MRIVER_RAND (2.0f * ((f32)rand8() / 255.0f) - 1.0f)

/* 0x0: 1 when all 10 minigames of group `group` are unlocked (scan stops at the first locked one). */
s32 MRiverUnlockAll(s32 group)
{
    s32 i = 0;
    while (i < 10) {
        if (GWMgUnlockGet(MRiverUnlockTbl[group][i]) == 0) {
            break;
        }
        i++;
    }
    return i == 10;
}

/* 0x78: x position of model `model`. */
f32 MRiverModelPosX(s32 model)
{
    HuVecF pos;

    Hu3DModelPosGet((HU3D_MODELID)model, &pos);
    return pos.x;
}

/* 0xAC: reset overlay history entry 0 to the current overlay with event 1. Callers pass 1, it is never read. */
void MRiverOvlHisReset(s32 unused)
{
    OMOVLHIS *his = omOvlHisGet(0);

    omOvlHisChg(0, his->ovl, 1, his->stat);
}

/* 0xF0: fade out sequence and stream audio. */
void MRiverAudFadeAll(s32 speed)
{
    HuAudSeqAllFadeOut(speed);
    HuAudSStreamAllFadeOut(speed);
}

/* REL entry: run the static constructors, then ObjectSetup. */
s32 _prolog(void)
{
    const VoidFunc *ctors = _ctors;
    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    ObjectSetup();
    return 0;
}

/* REL exit: run the static destructors. */
void _epilog(void)
{
    const VoidFunc *dtors = _dtors;
    while (*dtors != 0) {
        (**dtors)();
        dtors++;
    }
}

/* 0x1C8: camera pad input. Buttons 0x1/0x2 move Center.x and 0x4/0x8 move Center.y (5 and 25 per
 * frame); button 0x800 caps zoom-in above 25, button 0x400 steps CZoom by 25 and a zoom of 0 or
 * less resets to 25; the sub stick turns CRot. */
void MRiverCamPadUpdate(void)
{
    s32 zoomHold;
    f32 zoom;

    Center.x += 5.0 * (((HuPadBtn[0] & 0x2) != 0) - ((HuPadBtn[0] & 0x1) != 0));
    Center.y += 25.0 * (((HuPadBtn[0] & 0x8) != 0) - ((HuPadBtn[0] & 0x4) != 0));
    zoomHold = 0;
    if (HuPadBtn[0] & 0x800) {
        if (CZoom > 25.0f) {
            zoomHold = 1;
        }
    }
    CZoom += 25.0 * (((HuPadBtn[0] & 0x400) != 0) - zoomHold);
    if (CZoom <= 0.0f) {
        zoom = 25.0f;
    } else {
        zoom = CZoom;
    }
    CZoom = zoom;
    CRot.y += HuPadSubStkX[0] / 32.0;
    CRot.x += HuPadSubStkY[0] / -32.0;
}

/* 0x4C4: ease in, hold, ease out. Returns progress in [0, 1]. */
f32 fn_1_4C4(f32 t, f32 a, f32 b, f32 c)
{
    f32 total = c / 2.0f + (a / 2.0f + b);
    return t < a ? (1.0f + t) / 2.0f * t / a / total
        : t < a + b ? (1.0f + a) / 2.0f * a / a / total + (t - a) / total
        : t < c + (a + b) - 1.0f
        ? 1.0f - (1.0f + (c + (a + b) - t - 1.0f)) / 2.0f * (c + (a + b) - 1.0f - t - 1.0f) / (c - 1.0f) / total
        : 1.0f;
}

/* 0x688: message window setup. HuWinInit(1), then the main frame (0x1E0 x 0x40, frame 8, speaker
   ) at the 16.0f / 13C position goes into MRiverWinNext with attribute 0x10, speed 1,
   attribute 0x4000 and priority 0x2000. MRiverWinCur is set to -1. */
void MRiverWinInit(s32 speakerNo)
{
    HuWinInit(1);
    MRiverWinNext = HuWinExCreateFrame(16.0f, 358.0f, 0x1E0, 0x40, (s16)speakerNo, 8);
    HuWinAttrSet(MRiverWinNext, 0x10);
    HuWinMesSpeedSet(MRiverWinNext, 1);
    HuWinAttrSet(MRiverWinNext, 0x4000);
    HuWinPriSet(MRiverWinNext, 0x2000);
    MRiverWinCur = -1;
}

/* 0x74C: set the message of the window in MRiverWinNext. */
void MRiverWinMesSet(s32 messNum)
{
    HuWinMesSet(MRiverWinNext, messNum);
}

/* 0x780: open the pending window (MRiverWinNext) and make it the current one (MRiverWinCur). */
void MRiverWinOpen(void)
{
    if (MRiverWinCur != MRiverWinNext) {
        HuWinExOpen(MRiverWinNext);
        HuWinActivePadSet(MRiverWinNext, 1);
        MRiverWinCur = MRiverWinNext;
    }
}

/* 0x7FC: close the current window (MRiverWinCur) if there is one. */
void MRiverWinClose(void)
{
    if (MRiverWinCur != -1) {
        HuWinExClose(MRiverWinCur);
        MRiverWinCur = -1;
    }
}

/* 0x84C: wait for the window in MRiverWinCur to finish its message. */
void MRiverWinWait(void)
{
    if (MRiverWinCur != -1) {
        HuWinMesWait(MRiverWinCur);
    }
}

/* 0x88C: reset attribute 0x10 on the current window and read a choice. */
s16 MRiverWinChoiceGet(s16 choiceNo)
{
    HuWinAttrReset(MRiverWinCur, 0x10);
    return HuWinChoiceGet(MRiverWinCur, choiceNo);
}

/* 0x8D4: set attribute 0x10 on the current window and read a choice. */
s16 MRiverWinChoiceOn(s16 choiceNo)
{
    HuWinAttrSet(MRiverWinCur, 0x10);
    return HuWinChoiceGet(MRiverWinCur, choiceNo);
}

/* 0x91C: insert message `messNum` (insert slot `insertNo`) into the window in MRiverWinNext. */
void MRiverWinInsertMes(s32 messNum, s16 insertNo)
{
    HuWinInsertMesSet(MRiverWinNext, messNum, insertNo);
}

/* 0x958: close the current window (MRiverWinCur) and kill the pending one (MRiverWinNext), then
 * set both to -1. See the notes (Open problems). */
void MRiverWinCloseKill(void)
{
    if (MRiverWinCur == -1) {
        if (MRiverWinCur != -1) {
            HuWinExClose(MRiverWinCur);
            MRiverWinCur = -1;
        }
    }
    HuWinExKill(MRiverWinNext);
    MRiverWinNext = -1;
}

/* 0x9DC: create window `idx` at (x, y) for message `messNum`. The max message size (HuWinMesMaxSizeGet
   with one message) sets the offsets: offset = pos - size * (0.5f * w or h). The window is
   created at the offset position with width maxX + 48.0f and height maxY. Its id goes to
   MRiverWinId[idx] (BG level 0.0f, speed 0, priority 0x50), and the id is returned. */
s32 MRiverWinCreate(s32 idx, s32 x, s32 y, s32 messNum, s32 w, s32 h)
{
    HuVec2f maxSize;

    HuWinMesMaxSizeGet(1, &maxSize, messNum);
    MRiverWinOfsX[idx] = (s32)((f32)x - maxSize.x * (0.5f * (f32)w));
    MRiverWinOfsY[idx] = (s32)((f32)y - maxSize.y * (0.5f * (f32)h));
    MRiverWinId[idx] = (s16)HuWinCreate((f32)MRiverWinOfsX[idx], (f32)MRiverWinOfsY[idx],
                                        (s16)(48.0f + maxSize.x), (s16)maxSize.y, 1);
    HuWinBGTPLvlSet((s16)MRiverWinId[idx], 0.0f);
    HuWinMesSpeedSet((s16)MRiverWinId[idx], 0);
    HuWinPriSet((s16)MRiverWinId[idx], 0x50);
    HuWinMesSet((s16)MRiverWinId[idx], messNum);
    return MRiverWinId[idx];
}

/* 0xCA8: move window idx to (x, y) plus its stored per-index offsets. Returns the window id of idx. */
s32 MRiverWinPosSet(s32 idx, s32 x, s32 y)
{
    HuWinPosSet((s16)MRiverWinId[idx], (f32)(x + MRiverWinOfsX[idx]), (f32)(y + MRiverWinOfsY[idx]));
    return MRiverWinId[idx];
}

/* 0xD88: close and kill window index `idx`. */
void MRiverWinKill(s32 idx)
{
    HuWinExKill(MRiverWinId[idx]);
}

/* 0xDC8: clear the work block and set its mode. */
void MRiverWorkInit(MRiverWork *work, s32 mode)
{
    memset(work, 0, sizeof(MRiverWork));
    work->mode = mode;
}

/* 0xE0C: scene model and motion update. Each frame the front slot of the pool gets its timer advanced
   and its position and heading blended between the slot's two ends by t = timer / duration; its flag bits
   then drive the model calls (see the cases). When the timer reaches the duration (and any motion has
   ended) the slot is removed by shifting the pool down; a slot with a positive duration ends the frame. */
void fn_1_E0C(MRiverWork *work)
{
    s32 dur;
    s32 done;
    s32 first;
    s32 i;
    s32 flags;
    MRiverSlot *slot;
    f32 rest;
    f32 diff;
    f32 t;

    while (work->slotCount != 0) {
        slot = &work->slots[0];
        flags = slot->flags;
        first = (slot->unk38 == 0);
        done = 1;
        slot->unk38++;
        t = (slot->unk3C == 0) ? 1.0f : (f32)slot->unk38 / (f32)slot->unk3C;
        if (flags & 0x100) {
            t = fn_1_4C4(slot->unk38, slot->unk3C * slot->ease.x, slot->unk3C * slot->ease.y, slot->unk3C * slot->ease.z);
            flags &= ~0x100;
        }
        if (flags & 0x200) {
            done = (!first && Hu3DMotionEndCheck((s16)work->mode)) ? 1 : 0;
            flags &= ~0x200;
        } else {
            done = 1;
        }
        t = (t > 1.0f) ? 1.0f : t;
        rest = 1.0f - t;

        for (i = 0; i < 16; i++) {
            if (flags & (1 << i)) {
                switch (flags & (1 << i)) {
                case 0x1:
                    work->posX = slot->pos04 * rest + t * slot->pos08;
                    work->posY = slot->pos0C * rest + t * slot->pos10;
                    work->posZ = slot->pos14 * rest + t * slot->pos18;
                    if (slot->flags & 0x40) {
                        work->posY += slot->unk24 * (1.0f - (t - 0.5f) * (t - 0.5f) / 0.25f);
                        flags &= ~0x40;
                    }
                    Hu3DModelPosSet((s16)work->mode, work->posX, work->posY, work->posZ);
                    break;
                case 0x2:
                    diff = slot->heading20 - slot->heading1C;
                    diff = (fabs(diff) <= 180.0) ? slot->heading1C
                        : (diff >= 180.0f)       ? 360.0f + slot->heading1C
                                                 : slot->heading1C - 360.0f;
                    work->rotY = diff * rest + t * slot->heading20;
                    Hu3DModelRotSet((s16)work->mode, 0.0f, work->rotY, 0.0f);
                    break;
                case 0x4:
                    if (first) {
                        Hu3DMotionShiftSet((s16)work->mode, (s16)slot->unk28, (f32)slot->unk2C,
                                           (f32)slot->unk2E, slot->unk30);
                    }
                    break;
                case 0x8:
                    if (first) {
                        if ((s16)Hu3DMotionShiftIDGet((s16)work->mode) != -1) {
                            Hu3DMotionShiftStartEndSet((s16)work->mode, (f32)slot->unk2C, (f32)slot->unk2E);
                        } else {
                            Hu3DMotionStartEndSet((s16)work->mode, (f32)slot->unk2C, (f32)slot->unk2E);
                        }
                    }
                    break;
                case 0x10:
                    if (first) {
                        Hu3DModelAttrSet((s16)work->mode, slot->unk40);
                    }
                    break;
                case 0x20:
                    if (first) {
                        Hu3DModelAttrReset((s16)work->mode, slot->unk40);
                    }
                    break;
                case 0x80:
                    if (first) {
                        work->unk1428 = ((s32 (*)(s32))slot->unk34)(slot->unk40);
                    }
                    break;
                default:
                    break;
                }
                flags &= ~(1L << i);
            }
            if (flags == 0) {
                break;
            }
        }

        if (slot->unk38 >= slot->unk3C && done) {
            dur = slot->unk3C;
            for (i = 0; i < work->slotCount - 1; i++) {
                memcpy(&work->slots[i], &work->slots[i + 1], sizeof(MRiverSlot));
            }
            memset(&work->slots[work->slotCount - 1], 0, sizeof(MRiverSlot));
            work->slotCount--;
            if (dur > 0) {
                return;
            }
        } else {
            return;
        }
    }
}

/* 0x1728: number of allocated slots (0 when the count is not positive). */
s32 MRiverSlotCount(MRiverWork *work)
{
    return (work->slotCount > 0) ? work->slotCount : 0;
}

/* 0x1758: allocate and clear the next slot, NULL when the pool is full. */
MRiverSlot *MRiverSlotAlloc(MRiverWork *work)
{
    MRiverSlot *slot;

    if (work->slotCount >= 0x40) {
        return NULL;
    }
    slot = &work->slots[work->slotCount];
    memset(slot, 0, sizeof(MRiverSlot));
    work->slotCount++;
    return slot;
}

/* 0x17CC: empty the slot pool. */
void MRiverSlotReset(MRiverWork *work)
{
    work->slotCount = 0;
}

/* 0x17D8: allocate a slot and set its 0x3C to n. Returns the slot; the pool-full path returns nothing, as in
   fn_1_2048. */
MRiverSlot *fn_1_17D8(MRiverWork *work, s32 n)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->unk3C = n;
    return slot;
}

/* 0x1878: allocate a slot, give it position (x, y, z) and remember that position in the work
 * block. The NULL path (pool full) falls off the end with no return value. */
MRiverSlot *fn_1_1878(MRiverWork *work, f32 x, f32 y, f32 z)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->flags |= 1;
    slot->pos04 = x;
    slot->pos0C = y;
    slot->pos14 = z;
    slot->pos08 = x;
    slot->pos10 = y;
    slot->pos18 = z;
    work->lastX = slot->pos08;
    work->lastY = slot->pos10;
    work->lastZ = slot->pos18;
    slot->unk3C = 0;
    return slot;
}

/* 0x198C: heading slot. Flag 2; the heading is wrapped into the rodata range as in fn_1_2AD8 and stored in
   0x1C and 0x20 and in work->lastHeading; 0x3C is 0. Returns the slot. */
MRiverSlot *fn_1_198C(MRiverWork *work, f32 heading)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->flags |= 2;
    heading = (heading < -180.0f)
        ? heading + (f32)((s32)(1.0f + (-heading - 180.0f) / 360.0f) * 0x168)
        : (heading >= 180.0f)
            ? heading - (f32)((s32)(1.0f + (heading - 180.0f) / 360.0f) * 0x168)
            : heading;
    work->lastHeading = heading;
    slot->heading20 = heading;
    slot->heading1C = heading;
    slot->unk3C = 0;
    return slot;
}

/* 0x1B88: allocate a slot and set flag 4, field 0x28 (a), 0x2C to 0, 0x2E to 8, 0x30 to 0 and clear 0x3C. Returns the slot, NULL when full. */
MRiverSlot *fn_1_1B88(MRiverWork *work, s32 a)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->flags |= 4;
    slot->unk28 = a;
    slot->unk2C = 0;
    slot->unk2E = 8;
    slot->unk30 = 0;
    slot->unk3C = 0;
    return slot;
}

/* 0x1C54: allocate a slot and set flag 4, fields 0x28 (a), 0x2C (b), 0x2E (c), 0x30 (d). Returns the slot, NULL when full. */
MRiverSlot *fn_1_1C54(MRiverWork *work, s32 a, s32 b, s32 c, s32 d)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->flags |= 4;
    slot->unk28 = a;
    slot->unk2C = (s16)b;
    slot->unk2E = (s16)c;
    slot->unk30 = d;
    slot->unk3C = 0;
    return slot;
}

/* 0x1D34: allocate a slot and set flag 8, fields 0x2C (b) and 0x2E (c) and clear 0x3C. Returns
 * the slot, NULL when full. The second argument is passed by the caller but never read. */
MRiverSlot *fn_1_1D34(MRiverWork *work, s32 unused, s32 b, s32 c)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->flags |= 8;
    slot->unk2C = (s16)b;
    slot->unk2E = (s16)c;
    slot->unk3C = 0;
    return slot;
}

/* 0x1DFC: allocate a slot, set flag 0x10, field 0x40 to n and clear 0x3C. Returns the slot; the pool-full
   path returns nothing, as in fn_1_1EB0. */
MRiverSlot *fn_1_1DFC(MRiverWork *work, s32 n)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->flags |= 0x10;
    slot->unk40 = n;
    slot->unk3C = 0;
    return slot;
}

/* 0x1EB0: allocate a slot, set flag 0x20, field 0x40 to n and clear 0x3C. Returns the slot; the pool-full
   path returns nothing, as in fn_1_2048. */
MRiverSlot *fn_1_1EB0(MRiverWork *work, s32 n)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->flags |= 0x20;
    slot->unk40 = n;
    slot->unk3C = 0;
    return slot;
}

/* 0x1F64: allocate a slot, set flag 0x80, fields 0x34 (a) and 0x40 (b), and clear 0x3C. Returns the slot;
   the pool-full path returns nothing, as in fn_1_2048. */
MRiverSlot *fn_1_1F64(MRiverWork *work, s32 a, s32 b)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->flags |= 0x80;
    slot->unk34 = a;
    slot->unk40 = b;
    slot->unk3C = 0;
    return slot;
}

/* 0x2024: set flag 0x100 and the position of a slot (NULL is ignored). */
MRiverSlot *MRiverSlotSetPos(MRiverSlot *slot, f32 x, f32 y, f32 z)
{
    if (slot) {
        slot->flags |= 0x100;
        slot->ease.x = x;
        slot->ease.y = y;
        slot->ease.z = z;
    }
    return slot;
}

/* 0x2048: allocate a slot, set flag 0x200 and 1 at 0x3C, and return it. The pool-full path returns nothing. */
MRiverSlot *fn_1_2048(MRiverWork *work)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->flags |= 0x200;
    slot->unk3C = 1;
    return slot;
}

/* 0x20F0: move slot. Flag 1; pos04, 0C and 14 take the last position, pos08, 10 and 18 take (x, y, z) and
   become the new last position; 0x38 is 0 and 0x3C is n. Returns the slot, as fn_1_2048 does. */
MRiverSlot *fn_1_20F0(MRiverWork *work, f32 x, f32 y, f32 z, s32 n)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->flags |= 1;
    slot->pos04 = work->lastX;
    slot->pos0C = work->lastY;
    slot->pos14 = work->lastZ;
    slot->pos08 = x;
    slot->pos10 = y;
    slot->pos18 = z;
    work->lastX = slot->pos08;
    work->lastY = slot->pos10;
    work->lastZ = slot->pos18;
    slot->unk38 = 0;
    slot->unk3C = n;
    return slot;
}

/* 0x21F8: heading spawn. Wraps `heading` into the rodata range into a flag 2 slot; the slot keeps the
   previous heading in 0x1C and the new one in 0x20, and the work block takes the new one. 0x3C is n. */
MRiverSlot *fn_1_21F8(MRiverWork *work, f32 heading, s32 n)
{
    MRiverSlot *slot;

    slot = MRiverSlotAlloc(work);
    if (!slot) {
        return;
    }
    slot->flags |= 2;
    heading = (heading < -180.0f)
        ? heading + (f32)((s32)(1.0f + (-heading - 180.0f) / 360.0f) * 0x168)
        : (heading >= 180.0f)
            ? heading - (f32)((s32)(1.0f + (heading - 180.0f) / 360.0f) * 0x168)
            : heading;
    slot->heading1C = work->lastHeading;
    slot->heading20 = heading;
    work->lastHeading = slot->heading20;
    slot->unk38 = 0;
    slot->unk3C = n;
    return slot;
}

/* 0x2408: move step without the w of fn_1_275C. Same heading part (flag 2 slot, wrapped into the
 * rodata range), then the step slot (flag 1) takes the positions and n at 0x3C. Returns the step
 * slot. */
MRiverSlot *fn_1_2408(MRiverWork *work, f32 x, f32 y, f32 z, s32 n)
{
    MRiverSlot *slot;
    f32 dx = x - work->lastX;
    f32 dz = z - work->lastZ;

    if (dx != 0.0f || dz != 0.0f) {
        fn_1_198C(work, (f32)(180.0 * (atan2(dx, dz) / M_PI)));
    }
    slot = fn_1_20F0(work, x, y, z, n);
    return slot;
}

/* 0x275C: move step with a heading. Same heading part as fn_1_2AD8 (flag 2 slot, wrapped into the rodata
   range); the step slot (flag 1) takes the positions and n at 0x3C, then also gets flag 0x40 and w at 0x24.
   Returns the step slot. */
MRiverSlot *fn_1_275C(MRiverWork *work, f32 x, f32 y, f32 z, f32 w, s32 n)
{
    MRiverSlot *slot;

    slot = fn_1_2408(work, x, y, z, n);
    if (slot) {
        slot->flags |= 0x40;
        slot->unk24 = w;
    }
    return slot;
}

/* 0x2AD8: move step. Heading from the move against the last position (atan2, wrapped into the
   rodata range) goes into a flag 2 slot; the step itself goes into a flag 1 slot whose 0x3C is
   the step length divided by n. Returns the step slot, NULL when the pool is full. */
MRiverSlot *fn_1_2AD8(MRiverWork *work, f32 x, f32 y, f32 z, s32 n)
{
    MRiverSlot *slot;
    f32 dx = x - work->lastX;
    f32 dz = z - work->lastZ;

    if (dx != 0.0f || dz != 0.0f) {
        fn_1_198C(work, (f32)(180.0 * (atan2(dx, dz) / M_PI)));
    }
    slot = fn_1_20F0(work, x, y, z, (s32)(sqrtf(dx * dx + dz * dz) / (f32)n));
    return slot;
}

/* 0x2F84: move step with a heading and w. Same as fn_1_2AD8 (heading slot flag 2, step slot flag 1 with
   the length over n) plus the step slot gets flag 0x40 and w at 0x24. Returns the step slot. */
MRiverSlot *fn_1_2F84(MRiverWork *work, f32 x, f32 y, f32 z, f32 w, s32 n)
{
    MRiverSlot *slot;

    slot = fn_1_2AD8(work, x, y, z, n);
    if (slot) {
        slot->flags |= 0x40;
        slot->unk24 = w;
    }
    return slot;
}

/* 0x3424: start the actor's motion for slot idx, play its sound and pan it by its position. For idx 0
   the player character is stepped too. Returns 0. */
s32 fn_1_3424(s32 idx)
{
    MRiverActorData *data = MRiverActor->data;

    lbl_1_data_148[idx] = 1;
    Hu3DMotionTimeSet(MRiverActor->mdlId[idx + 0xC], 0.0f);
    Hu3DMotionStartEndSet(MRiverActor->mdlId[idx + 0xC], 0.0f, 300.0f);
    HuAudFXPanning(HuAudFXPlay(0x3EA), MRIVER_PAN(MRiverModelPosX(MRiverActor->mdlId[idx + 0xC])));
    if (idx == 0) {
        CharModelStepSet(data->charNo, 1);
    }
    return 0;
}

/* 0x35AC: clear the flag of slot idx; for idx 0 step the player character (step 0 from stage 36 on, else 2).
   Returns 0. */
s32 fn_1_35AC(s32 idx)
{
    MRiverActorData *data = MRiverActor->data;

    lbl_1_data_148[idx] = 0;
    if (idx == 0) {
        CharModelStepSet(data->charNo, (MRiverStage >= 36) ? 0 : 2);
    }
    return 0;
}

/* 0x3648: start the motion of model `model`; when it is the actor model (or the stage is 20 or more) play a
   sound panned by the model position. Returns 0. */
s32 fn_1_3648(s32 model)
{
    Hu3DMotionTimeSet((s16)model, 30.0f);
    Hu3DMotionStartEndSet((s16)model, 0.0f, 60.0f);
    Hu3DModelAttrReset((s16)model, 0x40000001);
    Hu3DModelAttrReset((s16)model, 0x40000002);
    if (MRiverStage >= 0x14 || model == MRiverActor->mdlId[6]) {
        HuAudFXPanning(HuAudFXPlay((MRiverConf.unk08 / 10 == 1) ? 0x3E8 : 0x3E7), MRIVER_PAN(MRiverModelPosX(model)));
    }
    return 0;
}

/* 0x37C4: place the esp of the tracked model's label above it (3D to 2D), show it and scale it. */
s32 fn_1_37C4(s32 unused)
{
    HuVecF pos;
    HuVecF scr;

    Hu3DModelPosGet((s16)MRiverHostWork[4].mode, &pos);
    HuAudFXPanning(HuAudFXPlay(0x3E4), MRIVER_PAN(MRiverModelPosX(MRiverHostWork[4].mode)));
    pos.y += 30.0f;
    Hu3D3Dto2D(&pos, 1, &scr);
    espDispOn((s16)MRiverEspId[MRiverConf.unk0E + 15]);
    lbl_1_data_174[0] = scr.x;
    lbl_1_data_174[1] = scr.y;
    lbl_1_bss_34 = -9.0f;
    lbl_1_bss_38 = -5.0f;
    espPosSet((s16)MRiverEspId[MRiverConf.unk0E + 15], lbl_1_data_174[0], lbl_1_data_174[1]);
    espScaleSet((s16)MRiverEspId[MRiverConf.unk0E + 15], 0.5f, 0.5f);
    MRiverConf.unk0E++;
}

/* 0x39D8: store the direction (0 -> -1, 1 -> 1, else 0) and clear MRiverFlag3C. */
void MRiverSetDir(s32 dir)
{
    s32 v;
    s32 t;

    if (dir == 0) {
        v = -1;
    } else {
        if (dir == 1) {
            t = 1;
        } else {
            t = 0;
        }
        v = t;
    }
    MRiverDir = v;
    MRiverFlag3C = 0;
}

/* 0x3A38: set the motion overlay of model `model` from the actor's table entry 10, place the actor model at
   the rodata origin, and set lbl_1_bss_48. */
void fn_1_3A38(s32 model)
{
    Hu3DMotionOverlaySet((s16)model, (*(s16 **)((u8 *)MRiverActor + 0x48))[10]);
    Hu3DModelPosSet(((OMOBJ *)MRiverActor)->mdlId[18], 0.0f, 0.0f, 0.0f);
    lbl_1_bss_48 = 1;
}

/* 0x3AC4: play sound effect `seNo`. */
void MRiverSePlay(s32 seNo)
{
    HuAudFXPlay(seNo);
}

/* 0x3AEC: start sound effect slot idx if it is free, panned by the position of its model. */
void fn_1_3AEC(s32 idx)
{
    if (MRiverSeId[idx] == -1) {
        MRiverSeId[idx] = HuAudFXPlay(0x3DF);
        HuAudFXPanning(MRiverSeId[idx], MRIVER_PAN(MRiverModelPosX(MRiverActor->mdlId[idx + 0xC])));
    }
}

/* 0x3C08: stop the sound effect in slot `idx` (MRiverSeId) and mark the slot free. */
void MRiverSeStop(s32 idx)
{
    if (MRiverSeId[idx] != -1) {
        HuAudFXStop(MRiverSeId[idx]);
    }
    MRiverSeId[idx] = -1;
}

/* 0x3C7C: open the esp panel that shows the saved options (only when MRiverConf.unk1F is set). Closes a
   panel that is still up, then places the frame (slot 3), the optA picture (slots 0..2), optC copies of
   the optB picture (slots 21..23, remade when optB changed), optE marks (slots 24..29), the message
   window 0 and the two-digit count (slots 30 and 31), and starts the slide of fn_1_43D8 at tick 1. */
void fn_1_3C7C(void)
{
    HuVec2f size;
    f32 x;
    f32 y;
    s32 i;
    s32 id;

    x = 288.0f;
    y = 210.0f;
    if (MRiverConf.unk1F == 0) {
        return;
    }
    if (lbl_1_bss_40 > 0) {
        fn_1_490C();
    }
    MRiverFlag44 = 0;

    espDispOn((s16)MRiverEspId[3]);
    espPosSet((s16)MRiverEspId[3], x, y);
    espPriSet((s16)MRiverEspId[3], 0x80);
    espDispOn((s16)MRiverEspId[MRiverConf.optA]);
    espPosSet((s16)MRiverEspId[MRiverConf.optA], x - 130.0f, y);
    espColorSet((s16)MRiverEspId[0], 0xFF, 0xFF, 0xFF);
    espColorSet((s16)MRiverEspId[1], 0xFF, 0xFF, 0xFF);
    espColorSet((s16)MRiverEspId[2], 0xFF, 0xFF, 0xFF);

    for (i = 0; i < 3; i++) {
        id = MRiverEspId[i + 21];
        if (lbl_1_data_188 != MRiverConf.optB) {
            if (lbl_1_data_188 != -1) {
                espKill((s16)id);
            }
            id = espEntry(MRiverConf.optB + 0xC10049, 99, 0);
            MRiverEspId[i + 21] = id;
        }
        espPosSet((s16)id, 15.0f + (24.0f + x + (f32)(i * 35)), y - 48.0f);
        if (i < MRiverConf.optC) {
            espDispOn((s16)id);
        } else {
            espDispOff((s16)id);
        }
    }
    lbl_1_data_188 = MRiverConf.optB;

    for (i = 0; i < 6; i++) {
        id = MRiverEspId[i + 24];
        espPosSet((s16)id, x + (f32)(i * 42), 48.0f + y);
        espPriSet((s16)id, (s16)(i + 100));
        if (i < MRiverConf.optE) {
            espDispOn((s16)id);
        } else {
            espDispOff((s16)id);
        }
    }

    HuWinMesMaxSizeGet(1, &size, 0x240044);
    MRiverWinOfsX[0] = (f32)(s32)(64.0f + x) - size.x / 2.0f;
    MRiverWinOfsY[0] = (f32)(s32)y - size.y / 2.0f;
    MRiverWinId[0] = HuWinCreate(MRiverWinOfsX[0], MRiverWinOfsY[0], 48.0f + size.x, size.y, 1);
    HuWinBGTPLvlSet((s16)MRiverWinId[0], 0.0f);
    HuWinMesSpeedSet((s16)MRiverWinId[0], 0);
    HuWinPriSet((s16)MRiverWinId[0], 0x50);
    HuWinMesSet((s16)MRiverWinId[0], 0x240044);

    i = fn_1_5FAC(MRiverConf.unk28);
    espDispOn((s16)MRiverEspId[30]);
    espPosSet((s16)MRiverEspId[30], 192.0f + x, y - 1.0f);
    espBankSet((s16)MRiverEspId[30], (s16)(i % 10));
    if (i < 10) {
        espDispOff((s16)MRiverEspId[31]);
    } else {
        espDispOn((s16)MRiverEspId[31]);
        espPosSet((s16)MRiverEspId[31], 192.0f + x - 12.0f, y - 1.0f);
        espPosSet((s16)MRiverEspId[30], 26.0f + (192.0f + x) - 12.0f,
                  y - 1.0f);
        espBankSet((s16)MRiverEspId[31], (s16)(i / 10 % 10));
    }
    lbl_1_bss_40 = 1;
    fn_1_43D8();
}

/* 0x43D8: esp layout update. `lbl_1_bss_40` counts ticks; the progress goes 0..1 over 30 ticks, then
   falls off with a sign flip set by `progress < 0.0f`. Each tick places the esp ids of the
   three rows (slots 3, optA, 21..23, 24..29, 30..31) and the window 0 position. At tick 30 the window
   ready flag is checked, and at 60 the counter hits fn_1_490C. */
void fn_1_43D8(void)
{
    f32 slide;
    f32 x;
    f32 y;
    s32 i;

    slide = (lbl_1_bss_40 < 30) ? lbl_1_bss_40 / 30.0f - 1.0f : (lbl_1_bss_40 - 30) / 30.0f;
    slide = slide * slide * ((slide < 0.0f) ? -1 : 1);
    slide = -576.0f * slide;
    x = 288.0f + slide;
    y = 210.0f;
    if (lbl_1_bss_40 > 0) {
        espPosSet((s16)MRiverEspId[3], x, y);
        espPosSet((s16)MRiverEspId[MRiverConf.optA], x - 130.0f, y);
        for (i = 0; i < 3; i++) {
            espPosSet((s16)MRiverEspId[i + 21], 15.0f + (24.0f + x + (f32)(i * 35)), y - 48.0f);
        }
        for (i = 0; i < 6; i++) {
            s32 id = MRiverEspId[i + 24]; /* never read */

            espPosSet((s16)MRiverEspId[i + 24], x + (f32)(i * 42), 48.0f + y);
        }
        MRiverWinPosSet(0, slide, 0);
        i = fn_1_5FAC(MRiverConf.unk28);
        espPosSet((s16)MRiverEspId[30], 192.0f + x, y - 1.0f);
        if (i >= 10) {
            espPosSet((s16)MRiverEspId[31], 192.0f + x - 12.0f, y - 1.0f);
            espPosSet((s16)MRiverEspId[30], 26.0f + (192.0f + x) - 12.0f, y - 1.0f);
        }
        lbl_1_bss_40 += (lbl_1_bss_40 == 30 && MRiverFlag44 == 0) ? 0 : (lbl_1_bss_40 == 60) ? 0 : 1;
        if (lbl_1_bss_40 >= 60) {
            fn_1_490C();
        }
    }
}

/* 0x48F8: set the ready flag (MRiverFlag44). */
void MRiverSetFlag44(void)
{
    MRiverFlag44 = 1;
}

/* 0x490C: close window 0 and hide the effects in slots 0..3 and 21..49, then clear lbl_1_bss_40 and MRiverFlag44. */
void fn_1_490C(void)
{
    s32 i;

    HuWinExKill((s16)MRiverWinId[0]);
    for (i = 0; i < 3; i++) {
        espDispOff((s16)MRiverEspId[i]);
    }
    espDispOff((s16)MRiverEspId[3]);
    for (i = 21; i < 50; i++) {
        espDispOff((s16)MRiverEspId[i]);
    }
    lbl_1_bss_40 = 0;
    MRiverFlag44 = 0;
}

/* 0x49D8: esp per-frame update and draw. MRiverDir 2 hides the three rows and sets the counter to -1 when
   it is 0. Otherwise each of the three esp rows gets its on/colour state from MRiverConf group bytes, a
   sin-based position (from MRiverDir and MRiverFlag3C), a scale from lbl_1_data_18C, and a priority that
   drops for the player picked in MRiverConf.unk01. After the loop MRiverFlag3C advances and wraps to
   MRiverDir + 1 at 60. */
void fn_1_49D8(void)
{
    s32 i;
    s32 id;
    s32 alpha;
    f32 sinv;
    f32 f30;
    f32 f29;

    if (MRiverDir == 2) {
        for (i = 0; i < 3; i++) {
            if (lbl_1_bss_40 == 0) {
                espDispOff((s16)MRiverEspId[i]);
            }
            espColorSet((s16)MRiverEspId[i], 0xFF, 0xFF, 0xFF);
        }
        if (lbl_1_bss_40 == 0) {
            lbl_1_bss_40 = -1;
        }
        return;
    }

    for (i = 0; i < 3; i++) {
        id = MRiverEspId[i];
        alpha = (MRiverConf.unk02[i] == 1) ? 0xFF : 0x80;
        espDispOn((s16)id);
        espColorSet((s16)id, (u8)alpha, (u8)alpha, (u8)alpha);

        if (MRiverDir == -1) {
            if (MRiverFlag3C < 0x23) {
                f30 = (f32)MRiverFlag3C / 35.0f;
            } else {
                f30 = (f32)(MRiverFlag3C - 0x23) / 25.0f;
            }
            sinv = (f32)sin(M_PI * (90.0f * f30) / 180.0);
        } else if (MRiverDir == 1) {
            if (MRiverFlag3C < 0x19) {
                f29 = (f32)MRiverFlag3C / 25.0f;
            } else {
                f29 = (f32)(MRiverFlag3C - 0x19) / 35.0f;
            }
            sinv = (f32)sin(M_PI * (90.0f * f29) / 180.0);
        }

        if ((MRiverFlag3C < 0x23 && MRiverDir == -1) || (MRiverFlag3C >= 0x19 && MRiverDir == 1)) {
            espPosSet((s16)id, 288.0f + ((MRiverDir == -1) ? -450.0f + 450.0f * sinv : 0.0f)
                    - ((MRiverDir == 1) ? 450.0f * sinv * (f32)(-lbl_1_data_184) : 0.0f), 200.0f);
        } else if ((MRiverFlag3C >= 0x23 && MRiverDir == -1) || (MRiverFlag3C < 0x19 && MRiverDir == 1)) {
            espPosSet((s16)id, 288.0f + ((MRiverDir == -1) ? sinv * (f32)((i - 1) * 0x8C)
                        : (MRiverDir == 1) ? (f32)((i - 1) * 0x78) - sinv * (f32)((i - 1) * 0x78) : 0.0f), 200.0f);
        }

        if (MRiverDir == -1) {
            lbl_1_data_18C[i] = 0.625f;
        } else {
            lbl_1_data_18C[i] += 0.033333335f * ((MRiverConf.unk01 == i) ? 1 : -1);
            lbl_1_data_18C[i] = (lbl_1_data_18C[i] < 0.625f) ? 0.625f : (lbl_1_data_18C[i] > 1.0f) ? 1.0f : lbl_1_data_18C[i];
        }
        espScaleSet((s16)id, lbl_1_data_18C[i], lbl_1_data_18C[i]);
        espPriSet((s16)id, (s16)(99 - (MRiverConf.unk01 == i)));
    }

    MRiverFlag3C += (MRiverDir == -1 || MRiverDir == 1) && MRiverFlag3C < 60;
    if (MRiverFlag3C == 0x3C) {
        MRiverDir = MRiverDir + 1;
        MRiverFlag3C = 0;
    }
}

/* 0x5238: pick a random index (0..9) whose bit in unk18 is clear, from the row given by unk08 / 10; skip
   index 9 when unk08 % 10 is below 6. Stores the index in unk1E and the unlock entry in unk1C. */
void fn_1_5238(void)
{
    s32 group;
    s32 idx;

    group = MRiverConf.unk08 / 10;
    for (;;) {
        idx = (rand8() * 10) / 256;
        if ((u32)(MRiverConf.unk18 & (1 << (group * 10 + idx))) != 0) {
            continue;
        }
        if (MRiverConf.unk08 % 10 < 6 && idx == 9) {
            continue;
        }
        break;
    }
    MRiverConf.unk1E = idx;
    MRiverConf.unk1C = (s16)MRiverUnlockTbl[group][idx];
}

/* 0x5338: start the minigame picked by fn_1_5238. Copies the pick into the player config and the unlock
   bits, writes MRiverConf to MgModeWork, resets the exit flags and calls overlay 6. The argument's low bit
   goes to the mgInstDispF bit of GwSystem. */
void fn_1_5338(s32 dispF)
{
    s32 idx;
    s32 group = MRiverConf.unk08 / 10;
    s32 mgNo;
    s32 i;
    s32 grpTbl[4][4] = {
        { 0, 1, 2, 3 }, /* free for all */
        { 0, 1, 1, 1 }, /* 1 vs 3 */
        { 0, 1, 2, 2 },
        { 0, 1, 2, 3 },
    };
    OMOVLHIS *his;

    his = omOvlHisGet(0);
    omOvlHisChg(0, his->ovl, 1, 0);
    if (!_CheckFlag(0x10010)) {
        GwPlayer[0].mgCoinBonus = 0;
    }
    if (!_CheckFlag(0x10010)) {
        GwPlayer[1].mgCoinBonus = 0;
    }
    if (!_CheckFlag(0x10010)) {
        GwPlayer[2].mgCoinBonus = 0;
    }
    if (!_CheckFlag(0x10010)) {
        GwPlayer[3].mgCoinBonus = 0;
    }
    MRiverConf.unk06 = (u8)GwPlayerConf[0].charNo;
    GwPlayerConf[0].charNo = MRiverConf.charNo;
    idx = MRiverConf.unk1E;
    MRiverConf.unk18 |= 1 << (group * 10 + idx);
    mgNo = MRiverUnlockTbl[group][idx];
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i].grp = (s16)grpTbl[lbl_1_rodata_88[group][idx]][i];
        GwPlayerConf[i].padNo = (s16)i;
        GwPlayerConf[i].iscom = (i != 0);
        GwPlayerConf[i].dif = (MRiverConf.unk01 == 0) ? 0 : (MRiverConf.unk01 == 1) ? 1 : 1;
        if (i > 0) {
            GwPlayerConf[i].charNo = MRiverConf.charNext[i - 1];
        }
    }
    memcpy(MgModeWork, &MRiverConf, 0x30);
    GwSystem.mgInstDispF = dispF;
    MgInstExitF = 0;
    MgPauseExitF = 0;
    MgExitReq = 0;
    _SetFlag(0x30001);
    _ClearFlag(0x30002);
    _ClearFlag(0x30003);
    _ClearFlag(0x30004);
    GWMgUnlockSet(mgNo);
    GwSystem.mgNo = (u16)(mgNo - 0x2BD);
    omOvlCallEx((OMOVL)6, 1, 0, 0);
}

/* 0x5724: when the slot pool is empty, add three slots. Slot A takes table[a] (s16 table at actor+0x48) as
   its value with flag 4; slot B gets flag 0x200 and 1 at 0x3C; slot C takes table[c] with flag 4 and the
   word 0x40000001 at 0x30. Each slot takes a NULL allocation when the pool is full. */
void fn_1_5724(MRiverWork *work, s32 a, s32 c)
{
    if (MRiverSlotCount(work)) {
        return;
    }
    fn_1_1C54(work, MRiverActor->mtnId[a], 0, 12, 0);
    fn_1_2048(work);
    fn_1_1C54(work, MRiverActor->mtnId[c], 0, 12, 0x40000001);
}

/* 0x591C: copy the option bytes of GwCommon (0xB04..0xB08, 0xB0C word) into MRiverConf. Bit fields are
   IBM numbered within the 0xB04 byte. */
void MRiverSettingsLoad(void)
{
    MRiverSaveOpt *opt = (MRiverSaveOpt *)&GwCommon.unkB02[0xB04 - 0xB02];

    MRiverConf.optA = opt->optA;
    MRiverConf.optC = opt->optC;
    MRiverConf.optE = opt->optE;
    MRiverConf.optB = opt->optB;
    MRiverConf.optF = opt->optF;
    MRiverConf.optG = opt->optG;
    MRiverConf.optD = opt->optD;
    MRiverConf.unk28 = opt->unk28;
}

/* 0x59C8: copy the option fields of MRiverConf into their working bytes (optB goes to the 0x05 byte, which
   ObjectSetup fills with the character number; this step overwrites it), then store the low byte of
   fn_1_5FAC(unk28) at 0x08 and unk28 at 0x18. */
void MRiverSettingsApply(void)
{
    MRiverConf.unk01 = MRiverConf.optA;
    MRiverConf.unk0D = MRiverConf.optC;
    MRiverConf.unk0E = MRiverConf.optE;
    MRiverConf.charNo = MRiverConf.optB;
    MRiverConf.unk0A = MRiverConf.optF;
    MRiverConf.unk0B = MRiverConf.optG;
    MRiverConf.unk09 = MRiverConf.optD;
    MRiverConf.unk08 = (u8)fn_1_5FAC(MRiverConf.unk28);
    MRiverConf.unk18 = MRiverConf.unk28;
}

/* 0x5AC4: write the option fields of MRiverConf back into GwCommon (bytes 0xB04 to 0xB08 and word 0xB0C). */
void MRiverSettingsSave(void)
{
    MRiverSaveOpt *opt = (MRiverSaveOpt *)&GwCommon.unkB02[0xB04 - 0xB02];

    opt->optA = MRiverConf.optA;
    opt->optC = MRiverConf.optC;
    opt->optE = MRiverConf.optE;
    opt->optB = MRiverConf.optB;
    opt->optF = MRiverConf.optF;
    opt->optG = MRiverConf.optG;
    opt->optD = MRiverConf.optD;
    opt->unk28 = MRiverConf.unk28;
}

/* 0x5B7C: copy the working fields of MRiverConf back into its option fields (inverse of MRiverSettingsLoad). */
void MRiverSettingsRestore(void)
{
    MRiverConf.optA = MRiverConf.unk01;
    MRiverConf.optC = MRiverConf.unk0D;
    MRiverConf.optE = MRiverConf.unk0E;
    MRiverConf.optB = MRiverConf.charNo;
    MRiverConf.optF = MRiverConf.unk0A;
    MRiverConf.optG = MRiverConf.unk0B;
    MRiverConf.optD = MRiverConf.unk09;
    MRiverConf.unk28 = MRiverConf.unk18;
}

/* 0x5C40: clear MRiverConf and fill its unlock and player fields from the save flags and unlock
 * groups. */
void MRiverSettingsInit(void)
{
    memset(&MRiverConf, 0, sizeof(MRiverConf));
    MRiverConf.unk01 = 0;
    MRiverConf.unk02[0] = (MRiverUnlockAll(0) == 0) ? 1 : 1;
    MRiverConf.unk02[1] = (GWSaveFlagGet(0x2E) == 0) ? 0 : (MRiverUnlockAll(1) == 0) ? 2 : 1;
    MRiverConf.unk02[2] = (GWSaveFlagGet(0x2F) == 0) ? 0 : (MRiverUnlockAll(2) == 0) ? 2 : 1;
    MRiverConf.charNo = (u8)GwPlayerConf[0].charNo;
    MRiverConf.charNext[0] = (MRiverConf.charNo + 1) % 10;
    MRiverConf.charNext[1] = (MRiverConf.charNo + 2) % 10;
    MRiverConf.charNext[2] = (MRiverConf.charNo + 3) % 10;
    MRiverConf.unk07 = 0;
    MRiverConf.unk08 = 0;
    MRiverConf.unk0A = 0;
    MRiverConf.unk0B = 0;
    MRiverConf.unk0C = 0;
    MRiverConf.unk0D = 3;
    MRiverConf.unk0E = 0;
    MRiverConf.unk0F = 0;
    MRiverConf.unk10[0] = MRiverConf.unk10[1] = MRiverConf.unk10[2] = MRiverConf.unk10[3] = MRiverConf.unk10[4] = 0;
    MRiverConf.unk18 = 0;
}

/* 0x5FAC: count the set bits of the low 30 bits of `mask`, then round (count + 2) down to a multiple of 5. */
s32 fn_1_5FAC(u32 mask)
{
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < 30; i++) {
        count += (mask & (1 << i)) ? 1 : 0;
    }
    count = ((count + 2) / 5) * 5;
    return count;
}

/* 0x6030: per-frame update, called by the scene object with itself as argument. Starts the MRiverGameMain
   process on the first frame, then runs the ending particles, the pan of the looping sounds and the host
   sounds, the item held by the special pose (lbl_1_bss_48), the esp rows and the options panel, the queue, the
   character work blocks, the try and star marks, the two vehicles with their riders, the falling star mark, the
   ending camera move and the exit through omSysExitReq. */
void MRiverMainProc(OMOBJ *obj)
{
    s32 i;
    s32 seqNo;
    f32 t;
    MRiverActorData *data;

    data = obj->data;
    seqNo = data->unk00; /* never read */

    if (lbl_1_bss_0 == 0 && lbl_1_bss_24 == 0) {
        lbl_1_bss_0 = HuPrcChildCreate(MRiverGameMain, 0x3000, 0x2000, 0, (HUPROCESS *)MRiverObjMan);
    }
    Hu3DModelAttrReset(MRiverActor->mdlId[17], 1); /* show */

    /* Ending: one falling particle every third frame. */
    if (MRiverStage >= 36 && MRiverStage <= 41) {
        lbl_1_bss_4C++;
        lbl_1_bss_4C %= 3;
        if (lbl_1_bss_4C == 0) {
            fn_1_11C0C(2, 550.0f * (2.0f * ((f32)rand8() / 255.0f) - 1.0f), 25.0f + 500.0f * ((f32)rand8() / 255.0f),
                -1950.0f - 250.0f * ((f32)rand8() / 255.0f), 0.0f, 0.0f, 0.0f, 25.0f);
        }
    }

    for (i = 0; i < 2; i++) {
        if (MRiverSeId[i] != -1) {
            HuAudFXPanning(MRiverSeId[i], MRIVER_PAN(MRiverModelPosX(MRiverActor->mdlId[i + 12])));
        }
    }

    /* Host sound at frame 58 of the host motions; the second row of ten has none. */
    if (MRiverStage >= 20 && MRiverStage < 29 && MRiverConf.unk08 / 10 != 1) {
        for (i = 0; i < 5; i++) {
            s32 id = MRiverActor->mdlId[i + 4];

            if (58.0f == Hu3DMotionTimeGet((s16)id)) {
                HuAudFXPanning(HuAudFXPlay(0x3EB), MRIVER_PAN(MRiverModelPosX(id)));
            }
        }
    } else if (MRiverStage >= 13 && MRiverStage < 20 && MRiverConf.unk08 / 10 != 1) {
        s32 id = MRiverActor->mdlId[6];

        if (58.0f == Hu3DMotionTimeGet((s16)id)) {
            HuAudFXPanning(HuAudFXPlay(0x3EB), MRIVER_PAN(MRiverModelPosX(id)));
        }
    }

    /* Keep the item model in front of the hand of the character model. */
    if (lbl_1_bss_48 != 0) {
        s32 itemOfs[20] = { 25, 25, 15, 25, 25, 15, 20, 10, 5, 10, 15, 20, 25, 25, 25, 25, 25 };
        Mtx rotMtx;
        HuVecF hookPos;
        HuVecF rot;
        HuVecF ofs;

        if (MRiverConf.unk01 == 2) {
            itemOfs[6] += 15;
        }
        Hu3DModelObjPosGet(MRiverActor->mdlId[9], CharModelItemHookGet(MRiverActor->mdlId[9], 2, 0), &hookPos);
        Hu3DModelRotGet(MRiverActor->mdlId[9], &rot);
        Hu3DModelRotSet(MRiverActor->mdlId[18], rot.x, rot.y, rot.z);
        PSMTXRotRad(rotMtx, 'y', 0.017453292f * rot.y);
        ofs.x = 0.0f;
        ofs.y = 0.0f;
        ofs.z = itemOfs[MRiverConf.charNo];
        PSMTXMultVec(rotMtx, &ofs, &ofs);
        Hu3DModelPosSet(MRiverActor->mdlId[18], hookPos.x + ofs.x, hookPos.y + ofs.y, hookPos.z + ofs.z);
    }

    fn_1_49D8();
    fn_1_43D8();
    fn_1_11B24();
    fn_1_E0C(&MRiverPlayerWork);
    fn_1_E0C(&MRiverGuideWork);
    for (i = 0; i < 5; i++) {
        fn_1_E0C(&MRiverHostWork[i]);
    }
    fn_1_E0C(&MRiverSpecialWork);

    if (MRiverStage >= 13) {
        for (i = 0; i < 3; i++) {
            if (MRiverConf.unk0D > i) {
                espDispOn((s16)MRiverEspId[i + 12]);
            } else {
                espDispOff((s16)MRiverEspId[i + 12]);
            }
        }
        for (i = 0; i < 6; i++) {
            if (MRiverConf.unk0E > i) {
                espDispOn((s16)MRiverEspId[i + 15]);
            } else {
                espDispOff((s16)MRiverEspId[i + 15]);
            }
        }
    }

    /* The two vehicles (0 player, 1 guide): loop their motion and carry the riders. */
    for (i = 0; i < 2; i++) {
        s32 id = obj->mdlId[i + 12];
        MRiverWork *work = (i == 0) ? &MRiverPlayerWork : &MRiverGuideWork;
        s32 j;
        HU3D_MODEL *modelP = &Hu3DData[id];
        HuVecF pos;

        Hu3DModelObjPosGet((s16)id, lbl_1_data_198[i], &pos);
        if (modelP->motWork.time > 120.0f && modelP->motWork.time < 200.0f) {
            modelP->motWork.start = 115.0f;
        }
        if (i == 0) {
            for (j = 0; j < 3; j++) {
                f32 ofsX[3] = { -28.0f, -22.0f, 20.0f };
                f32 ofsZ[3] = { -50.0f, 50.0f, 0.0f };

                Hu3DModelPosSet(MRiverActor->mdlId[j + 14], 100.0f + pos.x + ofsX[j], pos.y, pos.z + ofsZ[j]);
            }
        }
        if (lbl_1_data_148[i] != 0) {
            Hu3DModelPosSet((s16)id, work->posX, 0.0f, work->posZ);
            Hu3DModelPosSet((s16)work->mode, work->posX, pos.y, work->posZ);
        }
    }

    /* Star mark falling to its place, set up by fn_1_37C4. */
    if (0.0f != lbl_1_bss_34 || 0.0f != lbl_1_bss_38) {
        lbl_1_bss_34 += lbl_1_bss_38;
        lbl_1_bss_38 += 0.25f;
        if (lbl_1_bss_34 >= 0.0f) {
            lbl_1_bss_34 = 0.0f;
            lbl_1_bss_38 *= -1.0f;
            lbl_1_bss_38 = -4.0f;
            HuAudFXPanning(HuAudFXPlay(0x3EC), MRIVER_PAN(MRiverModelPosX(MRiverHostWork[4].mode)));
        }
        espPosSet((s16)MRiverEspId[MRiverConf.unk0E + 14], lbl_1_data_174[0], lbl_1_data_174[1] + lbl_1_bss_34);
    }

    /* Ending camera move, 90 frames; the shadow camera follows in one step half way. */
    if (lbl_1_bss_18 > 0 && lbl_1_bss_18 <= 90) {
        t = fn_1_4C4(lbl_1_bss_18, 20.0f, 50.0f, 20.0f);
        lbl_1_bss_18++;
        Hu3DCameraPosSet(1, 0.0f, 550.0f, -90.0f + 2000.0f * (1.0f - t), 0.0f, 1.0f, 0.0f, 0.0f, 200.0f,
            -2000.0f + 2000.0f * (1.0f - t));
        if (lbl_1_bss_18 == 45) {
            HU3D_SHADOW *shadowP = &Hu3DShadowBuf[0];

            shadowP->camPos.z += -2000.0f;
            shadowP->camTarget.z += -2000.0f;
        }
    }

    /* Exit request: fade out and stop the main flow, then leave when the wipe is done. */
    if (omSysExitReq != 0 && WipeCheckEnd() == 0 && lbl_1_bss_24 == 0) {
        MRiverSetFlag52(0);
        lbl_1_bss_24 = 1;
        HuAudFadeOut(1000);
        WipeCreate(2, 0, 60);
        if (lbl_1_bss_0 != 0) {
            HuPrcKill(lbl_1_bss_0);
        }
    }
    if (omSysExitReq != 0 && WipeCheckEnd() == 0 && lbl_1_bss_24 != 0) {
        MRiverSetFlag52(0);
        if (lbl_1_bss_0 != 0) {
            HuPrcKill(lbl_1_bss_0);
        }
        if (MRiverWinInitArg >= 0) {
            GMesKill(MRiverWinInitArg);
        }
        GMesClose();
        HuAudAllStop();
        memset(MgModeWork, 0, sizeof(MgModeWork));
        omOvlReturnEx((s16)lbl_1_data_78, 1);
        return;
    }
}

/* 0x777C: same curve as fn_1_4C4 (identical code, second copy). Returns progress in [0, 1]. */
f32 fn_1_777C(f32 t, f32 a, f32 b, f32 c)
{
    f32 total = c / 2.0f + (a / 2.0f + b);
    return t < a ? (1.0f + t) / 2.0f * t / a / total
        : t < a + b ? (1.0f + a) / 2.0f * a / a / total + (t - a) / total
        : t < c + (a + b) - 1.0f
        ? 1.0f - (1.0f + (c + (a + b) - t - 1.0f)) / 2.0f * (c + (a + b) - 1.0f - t - 1.0f) / (c - 1.0f) / total
        : 1.0f;
}

/* 0x7940: main flow, one call per stage (MRiverStage). Stages: 0-3 fade in and greeting, 4-5 resume question,
   6-8 rules, 9-10 difficulty choice, 11-12 walk off or leave, 13-15 show the five hosts, 16-19 host challenge and
   minigame start, 20-22 return from the minigame, 23 won, 26-27 lost and retry, 28 next host, 24-25 row of five
   cleared, 29-35 rest stop (extra try, save), 36-41 ending and result. */
void MRiverGameMain(void)
{
    s32 wonF = 0;
    s32 col = 0;
    MRiverActorData *data = MRiverActor->data;
    char objName[2][0x20] = { "player", "guide" };
    MRiverSaveOpt *opt = (MRiverSaveOpt *)&GwCommon.unkB02[0xB04 - 0xB02];
    s32 i; /* loop counter, also the menu choice */
    MRiverWork *host;
    s32 j;
    s32 id; /* model or esp id in use */
    HSF_OBJECT *hook;
    HuVecF pos;

    col = MRiverConf.unk08 % 5;
    switch (MRiverStage) {
    case 0:
        Hu3DCameraPosSet(1, 0.0f, 730.0f, 3210.0f, 0.0f, 1.0f, 0.0f, 0.0f, 130.0f, 0.0f);
        fn_1_13F14(1, 0);
        HuPrcVSleep();
        fn_1_1878(&MRiverPlayerWork, 175.0f, 50.0f, 1700.0f);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[2], 0, 0, HU3D_MOTATTR_LOOP);
        fn_1_2AD8(&MRiverPlayerWork, 0.0f, 50.0f, 1000.0f, 9);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[1], 0, 8, HU3D_MOTATTR_LOOP);
        MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 0.0f, 0x28), 0.5f, 0.0f, 0.5f);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 8, HU3D_MOTATTR_LOOP);
        HuAudAUXSet(0, -1);
        HuPrcVSleep();
        WipeCreate(1, 0, 0x3C);
        MRiverSetFlag52(0);
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    case 1:
        if (WipeCheckEnd() != 0) {
            break;
        }
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    case 2:
        MRiverSetFlag52(1);
        MRiverWinOpen();
        HuAudSStreamPlay(0x2A);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[17], 0, 4, 0);
        MRiverWinMesSet(0x240000);
        HuAudFXPlay(0x347);
        MRiverWinWait();
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 0xF, HU3D_MOTATTR_LOOP);
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    case 3:
        MRiverConf.unk1F = opt->savedF;
        if ((opt->savedF == 0) || (SLSaveFlagGet() == 0)) {
            MRiverStage = 6;
            MRiverFlag10 = 0;
        } else {
            MRiverSettingsLoad();
            fn_1_3C7C();
            MRiverStage += 1;
            MRiverFlag10 = 0;
        }
        break;
    case 4: {
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(0x240001);
        HuAudFXPlay(0x348);
        MRiverWinWait();
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(0x240002);
        i = MRiverWinChoiceGet(-1);
        if (i == 0) {
            MRiverStage += 1;
            MRiverFlag10 = 0;
        } else if (i == -1) {
            fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
            MRiverWinMesSet(0x240030);
            HuAudFXPlay(0x349);
            if (MRiverWinChoiceGet(-1) != 0) {
                break;
            }
            MRiverStage = 0xC;
            MRiverFlag10 = 0;
        } else {
            fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
            MRiverWinMesSet(0x240003);
            if (MRiverWinChoiceGet(-1) != 0) {
                break;
            }
            MRiverStage = 6;
            MRiverFlag10 = 0;
            MRiverSetFlag44();
        }
        break;
    }
    case 5:
        MRiverSetFlag52(0);
        WipeCreate(2, 0, 0x3C);
        HuAudSStreamAllFadeOut(0x3E8);
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        MRiverSetFlag44();
        MRiverSettingsApply();
        MRiverConf.state = 2;
        memcpy(MgModeWork, &MRiverConf, sizeof(MRiverConf));
        MRiverOvlHisReset(1);
        omOvlReturnEx(0, 1);
        break;
    case 6: {
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(0x240009);
        HuAudFXPlay(0x348);
        i = MRiverWinChoiceGet(-1);
        if (i == -1) {
            fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
            MRiverWinMesSet(0x240030);
            HuAudFXPlay(0x349);
            if (MRiverWinChoiceGet(-1) != 0) {
                break;
            }
            MRiverStage = 0xC;
            MRiverFlag10 = 0;
        } else if (i != 0) {
            MRiverStage = 8;
            MRiverFlag10 = 0;
        } else {
            MRiverStage += 1;
            MRiverFlag10 = 0;
        }
        break;
    }
    case 7:
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(0x24000A);
        HuAudFXPlay(0x348);
        MRiverWinWait();
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    case 8:
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(0x24000B);
        HuAudFXPlay(0x348);
        MRiverWinWait();
        lbl_1_data_184 = -1;
        MRiverSetDir(0);
        HuPrcSleep(0x3C);
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    case 9: {
        s32 move;

        MRiverWinCreate(0, 0x120, 0x15A, 0x20001, 1, 1);
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(MRiverConf.unk01 + 0x24000C);
        while (1) {
            move = (((HuPadDStkDown[0] & 2) != 0) ? 1 : 0) - (((HuPadDStkDown[0] & 1) != 0) ? 1 : 0);
            MRiverConf.unk01 = (u8)(((MRiverConf.unk01 + move) < 0) ? 2 : ((MRiverConf.unk01 + move) >= 3) ? 0 : MRiverConf.unk01 + move);
            if (move != 0) {
                MRiverWinMesSet(MRiverConf.unk01 + 0x24000C);
                HuAudFXPlay(0x25);
            }
            if ((HuPadBtnDown[0] & 0x100) != 0) {
                if (MRiverConf.unk02[MRiverConf.unk01] == 1) {
                    MRiverStage += 1;
                    MRiverFlag10 = 0;
                    MRiverWinKill(0);
                    HuAudFXPlay(0x27);
                    break;
                } else {
                    if (MRiverConf.unk02[MRiverConf.unk01] == 2) {
                        HuAudFXPlay(0x27);
                        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
                        MRiverWinMesSet(0x240033);
                        MRiverWinWait();
                        MRiverWinMesSet(MRiverConf.unk01 + 0x24000C);
                    } else {
                        HuAudFXPlay(0x27);
                        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
                        MRiverWinMesSet(0x24000F);
                        MRiverWinWait();
                        MRiverWinMesSet(MRiverConf.unk01 + 0x24000C);
                    }
                }
            } else if ((HuPadBtnDown[0] & 0x200) != 0) {
                HuAudFXPlay(0x28);
                MRiverWinKill(0);
                lbl_1_data_184 = -1;
                MRiverSetDir(1);
                HuPrcSleep(0x3C);
                for (i = 0; i < 3; i++) {
                    espDispOff(MRiverEspId[i]);
                }
                fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
                MRiverWinMesSet(0x240030);
                HuAudFXPlay(0x349);
                if (MRiverWinChoiceGet(-1) == 0) {
                    MRiverWinClose();
                    MRiverStage = 0xC;
                    MRiverFlag10 = 0;
                } else {
                    MRiverStage = 8;
                    MRiverFlag10 = 0;
                }
                break;
            }
            HuPrcVSleep();
        }
        break;
    }
    case 10:
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(((MRiverConf.unk01 == 0) ? 0x240010 : (MRiverConf.unk01 == 1) ? 0x240011 : 0x240012));
        if (MRiverWinChoiceGet(-1) != 0) {
            MRiverStage = 9;
            MRiverFlag10 = 0;
        } else {
            MRiverStage += 1;
            MRiverFlag10 = 0;
        }
        break;
    case 11: {
        lbl_1_data_184 = 1;
        MRiverSetDir(1);
        HuPrcSleep(0x3C);
        for (i = 0; i < 3; i++) {
            espDispOff(MRiverEspId[i]);
        }
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[11], 0, 4, 0);
        fn_1_2048(&MRiverPlayerWork);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 4, HU3D_MOTATTR_LOOP);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[23], 0, 4, 0);
        MRiverWinMesSet(0x240013);
        HuAudFXPlay(0x347);
        MRiverWinWait();
        MRiverWinClose();
        HuPrcSleep(0xF);
        while (MRiverSlotCount(&MRiverPlayerWork) != 0 || MRiverSlotCount(&MRiverGuideWork) != 0) {
            HuPrcVSleep();
        }
        Hu3DModelObjPosGet(MRiverActor->mdlId[12], objName[0], &pos);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[2], 0, 4, HU3D_MOTATTR_LOOP);
        fn_1_2AD8(&MRiverPlayerWork, (0.6f * MRiverPlayerWork.lastX) + (0.4f * pos.x), MRiverPlayerWork.lastY, (0.6f * MRiverPlayerWork.lastZ) + (0.4f * pos.z), 0xB);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[3], 3, 0, 0);
        fn_1_275C(&MRiverPlayerWork, pos.x, pos.y, pos.z, 175.0f, 0x2D);
        fn_1_1F64(&MRiverPlayerWork, (s32)fn_1_3424, 0);
        Hu3DModelObjPosGet(MRiverActor->mdlId[13], objName[1], &pos);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[14], 0, 0, HU3D_MOTATTR_LOOP);
        fn_1_2AD8(&MRiverGuideWork, (0.6f * MRiverGuideWork.lastX) + (0.4f * pos.x), MRiverGuideWork.lastY, (0.6f * MRiverGuideWork.lastZ) + (0.4f * pos.z), 5);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[20], 0xA, 0xA, 0);
        fn_1_17D8(&MRiverGuideWork, 0xA);
        fn_1_275C(&MRiverGuideWork, pos.x, pos.y, pos.z, 140.0f, 0x28);
        fn_1_1F64(&MRiverGuideWork, (s32)fn_1_3424, 1);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[4], 4, 0, 0);
        fn_1_17D8(&MRiverPlayerWork, 0xA);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0xF, HU3D_MOTATTR_LOOP);
        fn_1_21F8(&MRiverPlayerWork, -90.0f, 0x14);
        fn_1_17D8(&MRiverGuideWork, 5);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 0xF, HU3D_MOTATTR_LOOP);
        fn_1_21F8(&MRiverGuideWork, -90.0f, 0x14);
        while (MRiverSlotCount(&MRiverPlayerWork) != 0 || MRiverSlotCount(&MRiverGuideWork) != 0) {
            HuPrcVSleep();
        }
        fn_1_17D8(&MRiverPlayerWork, 5);
        fn_1_1F64(&MRiverPlayerWork, (s32)fn_1_3AEC, 0);
        MRiverSlotSetPos(fn_1_20F0(&MRiverPlayerWork, MRiverPlayerWork.lastX - 1000.0f, MRiverPlayerWork.lastY, MRiverPlayerWork.lastZ, 0xF0), 0.25f, 0.75f, 0.0f);
        fn_1_1F64(&MRiverGuideWork, (s32)fn_1_3AEC, 1);
        MRiverSlotSetPos(fn_1_20F0(&MRiverGuideWork, MRiverGuideWork.lastX - 1000.0f, MRiverGuideWork.lastY, MRiverGuideWork.lastZ, 0xF0), 0.25f, 0.75f, 0.0f);
        HuPrcSleep(0x3C);
        MRiverSetFlag52(0);
        WipeCreate(2, 0, 0x3C);
        HuAudSStreamAllFadeOut(0x3E8);
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        MRiverStage = 0xD;
        MRiverFlag10 = 0;
        break;
    }
    case 12:
        MRiverSetFlag52(0);
        WipeCreate(2, 0, 0x3C);
        MRiverAudFadeAll(0x3E8);
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        GMesClose();
        HuAudAllStop();
        memset(MgModeWork, 0, sizeof(MgModeWork));
        omOvlReturnEx((s16)lbl_1_data_78, 1);
        break;
    case 13: {
        s32 charNo;

        for (i = 1; i < 4; i++) {
            do {
                GwPlayerConf[i].charNo = rand8() % 10;
                for (j = 0; j < i; j++) {
                    charNo = (j == 0) ? MRiverConf.charNo : GwPlayerConf[j].charNo;
                    if (charNo == GwPlayerConf[i].charNo) {
                        break;
                    }
                }
            } while (j != i);
            MRiverConf.charNext[i - 1] = GwPlayerConf[i].charNo;
        }
        Hu3DCameraPosSet(1, 0.0f, 1100.0f, 2950.0f, 0.0f, 1.0f, 0.0f, 0.0f, 360.0f, 0.0f);
        MRiverConf.unk0F = 0;
        MRiverConf.unk10[0] = MRiverConf.unk10[1] = MRiverConf.unk10[2] = MRiverConf.unk10[3] = MRiverConf.unk10[4] = 0;
        fn_1_13F14(2, MRiverConf.unk08);
        espDispOn(MRiverEspId[8]);
        espDispOff(MRiverEspId[9]);
        MRiverSlotReset(&MRiverPlayerWork);
        MRiverSlotReset(&MRiverGuideWork);
        lbl_1_data_148[0] = lbl_1_data_148[1] = 1;
        Hu3DMotionTimeSet(MRiverActor->mdlId[12], (f32)(((rand8() * 0xB4) / 255) + 0x78));
        Hu3DMotionTimeSet(MRiverActor->mdlId[13], (f32)(((rand8() * 0xB4) / 255) + 0x78));
        MRiverSlotReset(&MRiverPlayerWork);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0, HU3D_MOTATTR_LOOP);
        fn_1_1878(&MRiverPlayerWork, 1100.0f, 0.0f, 0.0f);
        fn_1_198C(&MRiverPlayerWork, -90.0f);
        MRiverSlotSetPos(fn_1_20F0(&MRiverPlayerWork, (f32)((col * 300) + 600), 0.0f, 0.0f, 0x78), 0.001f, 0.25f, 0.75f);
        fn_1_1F64(&MRiverPlayerWork, (s32)MRiverSeStop, 0);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[1], 0xB, 8, HU3D_MOTATTR_LOOP);
        MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 180.0f, 0x2D), 0.333f, 0.333f, 0.334f);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 8, HU3D_MOTATTR_LOOP);
        MRiverSlotReset(&MRiverGuideWork);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 0, HU3D_MOTATTR_LOOP);
        fn_1_1878(&MRiverGuideWork, (f32)((((col % 5) != 0) ? 0x32 : 0) + 1160), 0.0f, 300.0f);
        fn_1_198C(&MRiverGuideWork, -150.0f);
        MRiverSlotSetPos(fn_1_20F0(&MRiverGuideWork, (f32)(660 + (((col % 5) != 0) ? 0x32 : 0) + (col * 300)), 0.0f, 300.0f, 0x78), 0.001f, 0.25f, 0.75f);
        fn_1_1F64(&MRiverGuideWork, (s32)MRiverSeStop, 1);
        for (i = 0; i < 5; i++) {
            MRiverSlotReset(&MRiverHostWork[i]);
            fn_1_1C54(&MRiverHostWork[i], MRiverActor->mtnId[(lbl_1_data_80 != 0) ? 0x23 : 0x20], 0, 0, HU3D_MOTATTR_LOOP);
            fn_1_1878(&MRiverHostWork[i], (f32)(600 - (i * 300)), 350.0f, -1700.0f);
        }
        HuAudAUXSet(1, -1);
        HuPrcVSleep();
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    }
    case 14:
        MRiverWinCloseKill();
        WipeCreate(1, 0, 0x3C);
        HuAudSStreamPlay((s16)((MRiverConf.unk08 < 0xA) ? 0x2C : (MRiverConf.unk08 < 0x14) ? 0x2D : 0x2E));
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        MRiverSetFlag52(1);
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    case 15: {
        for (i = 0; i < 5; i++) {
            fn_1_1EB0(&MRiverHostWork[i], 1);
            fn_1_1C54(&MRiverHostWork[i], MRiverActor->mtnId[(lbl_1_data_80 != 0) ? 0x24 : 0x21], 0, 0, HU3D_MOTATTR_LOOP);
            fn_1_2AD8(&MRiverHostWork[i], (f32)(600 - (i * 300)), 350.0f, -600.0f, 0xA);
            id = MRiverActor->mdlId[i + 4];
            Hu3DModelAttrReset(id, HU3D_MOTATTR_PAUSE);
            Hu3DMotionStartEndSet(id, 0.0f, 30.0f);
        }
        HuAudFXPlay((((MRiverConf.unk08 / 10) == 1) ? 0x3E8 : 0x3E7));
        while (MRiverSlotCount(MRiverHostWork) != 0) {
            HuPrcVSleep();
        }
        CharEffectLayerSet(3);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[12], 0, 5, 0);
        omVibrate(data->playerNo, 0x14, 4, 4);
        MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 180.0f, 0xA), 0.5f, 0.0f, 0.5f);
        fn_1_2048(&MRiverPlayerWork);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 5, 0);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[21], 0, 5, 0);
        MRiverSlotSetPos(fn_1_21F8(&MRiverGuideWork, -150.0f, 0xA), 0.5f, 0.0f, 0.5f);
        fn_1_2048(&MRiverGuideWork);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 5, 0);
        for (i = 0; i < 5; i++) {
            fn_1_1C54(&MRiverHostWork[i], MRiverActor->mtnId[(lbl_1_data_80 != 0) ? 0x25 : 0x25], 0, 0xC, 0);
            if (i == 0) {
                fn_1_1F64(&MRiverHostWork[i], (s32)MRiverSePlay, 0x339);
            }
            fn_1_2048(&MRiverHostWork[i]);
            fn_1_1C54(&MRiverHostWork[i], MRiverActor->mtnId[(lbl_1_data_80 != 0) ? 0x23 : 0x20], 0, 0x18, HU3D_MOTATTR_LOOP);
        }
        MRiverWinInit(((lbl_1_data_80 == 0) ? 0x12 : 0x1B));
        MRiverWinOpen();
        MRiverWinMesSet(0x240014);
        MRiverWinWait();
        for (i = 1; i < 5; i++) {
            fn_1_1C54(&MRiverHostWork[i], MRiverActor->mtnId[(lbl_1_data_80 != 0) ? 0x24 : 0x21], 0, 0, HU3D_MOTATTR_LOOP);
            fn_1_2AD8(&MRiverHostWork[i], (f32)(600 - (i * 300)), 350.0f, -1700.0f, 0xA);
            fn_1_1C54(&MRiverHostWork[i], MRiverActor->mtnId[(lbl_1_data_80 != 0) ? 0x23 : 0x20], 0, 8, HU3D_MOTATTR_LOOP);
            fn_1_1F64(&MRiverHostWork[i], (s32)fn_1_3648, (s32)MRiverActor->mdlId[i + 4]);
            fn_1_17D8(&MRiverHostWork[i], 0x1E);
            fn_1_1DFC(&MRiverHostWork[i], 1);
        }
        MRiverConf.unk10[0] = 1;
        MRiverWinClose();
        MRiverWinCloseKill();
        HuPrcVSleep();
        MRiverWinInit(0);
        MRiverWinOpen();
        fn_1_5238();
        CharEffectLayerSet(0);
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    }
    case 16: {
        host = (MRiverConf.unk1E == 9) ? &MRiverSpecialWork : &MRiverHostWork[col];
        if (MRiverConf.unk1E == 9) {
            while (MRiverSlotCount(host) != 0) {
                HuPrcVSleep();
            }
            CharEffectLayerSet(3);
            omVibrate(data->playerNo, 0x14, 4, 4);
            MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 180.0f, 0xA), 0.5f, 0.0f, 0.5f);
            fn_1_2048(&MRiverPlayerWork);
            fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 5, 0);
            fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[21], 0, 5, 0);
            MRiverSlotSetPos(fn_1_21F8(&MRiverGuideWork, -150.0f, 0xA), 0.5f, 0.0f, 0.5f);
            fn_1_2048(&MRiverGuideWork);
            fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 5, 0);
            MRiverWinCloseKill();
            HuPrcVSleep();
            MRiverWinInit(0x15);
            MRiverWinOpen();
            MRiverWinMesSet(0x240041);
            HuAudFXPlay(0x35D);
            MRiverWinWait();
            MRiverWinClose();
            MRiverWinCloseKill();
            HuPrcVSleep();
            Hu3DMotionSet(MRiverActor->mdlId[11], MRiverActor->mtnId[31]);
            HuAudFXPlay(0x35D);
            MRiverWinInit(0);
            MRiverWinOpen();
            CharEffectLayerSet(0);
        } else {
            fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk1E == 9) ? 0x1F : (lbl_1_data_80 != 0) ? 0x25 : 0x25], 0, 8, HU3D_MOTATTR_LOOP);
        }
        while (MRiverSlotCount(host) != 0) {
            HuPrcVSleep();
        }
        MRiverWinOpen();
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(0x240015);
        HuAudFXPlay(0x348);
        MRiverWinWait();
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    }
    case 17:
        HuPrcSleep(4);
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    case 18: {
        s32 itemMdl;
        HuVecF hookPos;
        f32 x;
        f32 y;
        f32 z;
        f32 rotX;
        f32 ofsX;
        f32 ofsY;
        f32 ofsZ;
        f32 arc;
        f32 t;
        f32 inv;

        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[8], 0, 5, 0);
        MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 180.0f, 0x14), 0.5f, 0.0f, 0.5f);
        while (1) {
            fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
            MRiverWinMesSet(0x240032);
            MRiverWinInsertMes(MRiverConf.unk1C + 0x2FD43, 0);
            i = MRiverWinChoiceGet(-1);
            if (i == 0 || i == 2) {
                MRiverConf.unk07 = i == 2;
                MRiverStage += 1;
                MRiverFlag10 = 0;
                MRiverWinClose();
                host = (MRiverConf.unk1E == 9) ? &MRiverSpecialWork : &MRiverHostWork[col];
                if (MRiverConf.unk1E == 9) {
                    fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk1E == 9) ? 0x1E : 0x27], 0, 8, 0);
                    fn_1_17D8(host, 0xF);
                    while (MRiverSlotCount(host) != 0) {
                        HuPrcVSleep();
                    }
                    fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk1E == 9) ? 0x18 : 0x20], 0, 0xF, 0);
                } else {
                    fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk1E == 9) ? 0x1A : 0x26], 0, 8, 0);
                    fn_1_2048(host);
                    while (MRiverSlotCount(host) != 0) {
                        HuPrcVSleep();
                    }
                    fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk1E == 9) ? 0x1E : 0x27], 0, 0, 0);
                    fn_1_2048(host);
                    fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk1E == 9) ? 0x18 : 0x20], 0, 0xF, 0);
                }
                MRiverSetFlag52(0);
                WipeCreate(2, 0, 0x3C);
                MRiverAudFadeAll(0x3E8);
                id = MRiverActor->mdlId[(MRiverConf.unk1E == 9) ? 0xB : col + 0x13];
                i = 0;
                itemMdl = MRiverActor->mdlId[col + 0x18];
                hook = Hu3DModelObjPtrGet(id, MRiverHookName[(MRiverConf.unk1E == 9) ? 2 : lbl_1_data_80]);
                ofsX = hook->mesh.base.pos.x;
                ofsY = hook->mesh.base.pos.y;
                ofsZ = hook->mesh.base.pos.z;
                Hu3DModelHookReset(id);
                Hu3DModelPosGet(id, &hookPos);
                hookPos.x = hookPos.x + hook->mesh.base.pos.x;
                hookPos.y += hook->mesh.base.pos.y;
                hookPos.z += hook->mesh.base.pos.z;
                if (lbl_1_data_80 == 0) {
                    hookPos.x = hookPos.x - 35.0f;
                }
                if ((MRiverConf.unk1E != 9) && (lbl_1_data_80 == 0)) {
                    Hu3DMotionForceSet(id, MRiverHookName[(MRiverConf.unk1E == 9) ? 2 : lbl_1_data_80], 0x100000, 0.0f);
                    Hu3DMotionForceSet(id, MRiverHookName[(MRiverConf.unk1E == 9) ? 2 : lbl_1_data_80], 0x200000, 0.0f);
                    Hu3DMotionForceSet(id, MRiverHookName[(MRiverConf.unk1E == 9) ? 2 : lbl_1_data_80], 0x400000, 0.0f);
                    hook->mesh.base.scale.x = hook->mesh.base.scale.y = hook->mesh.base.scale.z = 0.0f;
                }
                Hu3DModelAttrReset(itemMdl, 1);
                HuAudFXPanning(HuAudFXPlay(0x3E0), (s16)(0.5 + (f64)(64.0f + (24.0f * (hookPos.x / 800.0f)))));
                while (WipeCheckEnd() != 0) {
                    t = 0.93333334f * ((f32)i / 60.0f);
                    inv = 1.0f - t;
                    arc = 1.0f - (((t - 0.5f) * (t - 0.5f)) / 0.25f);
                    x = (inv * hookPos.x) + (t * (f32)((col - 2) * 5));
                    y = (80.0f * arc) + ((1090.0f * t) + (inv * hookPos.y));
                    z = (2900.0f * t) + (inv * hookPos.z);
                    rotX = 65.0f + (25.0f * t);
                    Hu3DModelPosSet(itemMdl, x, y, z);
                    Hu3DModelRotSet(itemMdl, rotX, (f32)((col * 5) - 0xA), 0.0f);
                    i += i < 0x3C;
                    HuPrcVSleep();
                }
                fn_1_5338(MRiverConf.unk07);
                break;
            } else if (i == 1 || i == -1) {
                fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
                MRiverWinMesSet(0x240030);
                HuAudFXPlay(0x349);
                i = MRiverWinChoiceGet(-1);
                if (i == 0) {
                    MRiverStage = 0x13;
                    MRiverFlag10 = 0;
                    MRiverWinClose();
                    break;
                }
            }
        }
        break;
    }
    case 19: {
        host = (MRiverConf.unk1E == 9) ? &MRiverSpecialWork : &MRiverHostWork[col];
        MRiverSetFlag52(0);
        WipeCreate(2, 0, 0x3C);
        MRiverAudFadeAll(0x3E8);
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        GMesClose();
        HuAudAllStop();
        memset(MgModeWork, 0, sizeof(MgModeWork));
        omOvlReturnEx((s16)lbl_1_data_78, 1);
        break;
    }
    case 20: {
        s32 hostMdl;
        HSF_OBJECT *hook;
        HuVecF hookPos;

        Hu3DCameraPosSet(1, 0.0f, 1100.0f, 2950.0f, 0.0f, 1.0f, 0.0f, 0.0f, 360.0f, 0.0f);
        espDispOn(MRiverEspId[8]);
        espDispOff(MRiverEspId[9]);
        fn_1_13F14(2, MRiverConf.unk08);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0, HU3D_MOTATTR_LOOP);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 0, HU3D_MOTATTR_LOOP);
        Hu3DMotionTimeSet(MRiverActor->mdlId[12], (f32)(((rand8() * 0xB4) / 255) + 0x78));
        Hu3DMotionTimeSet(MRiverActor->mdlId[13], (f32)(((rand8() * 0xB4) / 255) + 0x78));
        wonF = MRiverPlayerCoinBonus(0) > 0;
        lbl_1_data_148[0] = lbl_1_data_148[1] = 1;
        MRiverSlotReset(&MRiverPlayerWork);
        fn_1_1878(&MRiverPlayerWork, (f32)(600 - (col * 300)), 0.0f, 0.0f);
        fn_1_198C(&MRiverPlayerWork, 180.0f);
        MRiverSlotReset(&MRiverGuideWork);
        fn_1_1878(&MRiverGuideWork, (f32)(((((col % 5) != 0) ? 0x32 : 0) + 660) - (col * 300)), 0.0f, 300.0f);
        fn_1_198C(&MRiverGuideWork, 180.0f);
        for (i = 0; i < 5; i++) {
            host = (MRiverConf.unk10[i] == 2) ? &MRiverSpecialWork : &MRiverHostWork[i];
            if (MRiverConf.unk10[i] != 0) {
                fn_1_1EB0(host, 1);
                fn_1_1878(host, (f32)(600 - (i * 300)), 350.0f, -600.0f);
                if ((MRiverConf.unk08 % 5) == i) {
                    fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk10[i] == 2) ? 0x1A : (lbl_1_data_80 != 0) ? 0x23 : 0x20], 0, 0, HU3D_MOTATTR_LOOP);
                    if (MRiverConf.unk10[i] == 2) {
                        Hu3DModelHookReset(MRiverActor->mdlId[i + 0x13]);
                        Hu3DModelHookSet(MRiverActor->mdlId[11], MRiverHookName[(MRiverConf.unk10[i] == 2) ? 2 : lbl_1_data_80], MRiverActor->mdlId[i + 0x18]);
                    }
                } else {
                    fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk10[i] == 2) ? 0x1C : 0x22], 0, 0, HU3D_MOTATTR_LOOP);
                    Hu3DModelAttrSet(MRiverActor->mdlId[i + 0x18], 1);
                    if ((lbl_1_data_80 == 0) && (MRiverConf.unk10[i] != 2)) {
                        hostMdl = MRiverActor->mdlId[i + 0x13];
                        hook = Hu3DModelObjPtrGet(hostMdl, MRiverHookName[(MRiverConf.unk10[i] == 2) ? 2 : lbl_1_data_80]);
                        Hu3DModelObjPosGet(hostMdl, lbl_1_data_E4[lbl_1_data_80], &hookPos);
                        Hu3DMotionForceSet(hostMdl, MRiverHookName[lbl_1_data_80], 0x100000, 0.0f);
                        Hu3DMotionForceSet(hostMdl, MRiverHookName[lbl_1_data_80], 0x200000, 0.0f);
                        Hu3DMotionForceSet(hostMdl, MRiverHookName[lbl_1_data_80], 0x400000, 0.0f);
                        hook->mesh.base.scale.x = hook->mesh.base.scale.y = hook->mesh.base.scale.z = 0.0f;
                    }
                }
                id = MRiverActor->mdlId[i + 4];
                Hu3DMotionTimeSet(id, 30.0f);
                Hu3DMotionStartEndSet(id, 0.0f, 30.0f);
                Hu3DModelAttrSet(id, HU3D_MOTATTR_PAUSE);
            } else {
                fn_1_1878(host, (f32)(600 - (i * 300)), 350.0f, -1700.0f);
                fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk10[i] == 2) ? 0x1A : (lbl_1_data_80 != 0) ? 0x23 : 0x20], 0, 8, HU3D_MOTATTR_LOOP);
            }
        }
        HuAudAUXSet(1, -1);
        WipeCreate(1, 0, 0x3C);
        if ((MRiverPlayerCoinBonus(0) > 0) || (MRiverConf.unk0D > 1)) {
            HuAudSStreamPlay((s16)((MRiverConf.unk08 < 0xA) ? 0x2C : (MRiverConf.unk08 < 0x14) ? 0x2D : 0x2E));
        }
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    }
    case 21:
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        MRiverSetFlag52(1);
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    case 22:
        MRiverStage = ((MRiverPlayerCoinBonus(0) > 0) ? 0x17 : 0x1A);
        MRiverFlag10 = 0;
        break;
    case 23: {
        MRiverConf.unk0A += 1;
        MRiverConf.unk0C += 1;
        MRiverConf.unk0B = ((MRiverConf.unk0A > MRiverConf.unk0B) ? MRiverConf.unk0A : MRiverConf.unk0B);
        MRiverConf.unk09 += 1;
        MRiverConf.unk10[col] = 0;
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[1], 0xB, 8, HU3D_MOTATTR_LOOP);
        MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 0.0f, 0x37), 0.333f, 0.333f, 0.334f);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[11], 0, 8, 0);
        fn_1_2048(&MRiverPlayerWork);
        fn_1_17D8(&MRiverPlayerWork, 0x1E);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 4, 0);
        while (MRiverSlotCount(&MRiverPlayerWork) != 0) {
            HuPrcVSleep();
        }
        host = (MRiverConf.unk1E == 9) ? &MRiverSpecialWork : &MRiverHostWork[col];
        if (MRiverConf.unk1E == 9) {
            fn_1_1C54(host, MRiverActor->mtnId[29], 0, 8, 0);
            HuAudFXPlay(0x35E);
            fn_1_2048(host);
            fn_1_1C54(host, MRiverActor->mtnId[24], 0, 8, HU3D_MOTATTR_LOOP);
            fn_1_2048(host);
            MRiverWinCloseKill();
            HuPrcVSleep();
            MRiverWinInit(0x15);
            MRiverWinOpen();
            MRiverWinMesSet(0x240043);
            MRiverWinWait();
            MRiverWinClose();
            MRiverWinCloseKill();
            HuPrcVSleep();
            MRiverWinInit(0);
            MRiverWinOpen();
        } else {
            fn_1_1C54(host, MRiverActor->mtnId[40], 0, 8, 0);
            fn_1_1F64(host, (s32)MRiverSePlay, 0x33B);
            fn_1_2048(host);
            fn_1_1C54(host, MRiverActor->mtnId[(lbl_1_data_80 != 0) ? 0x23 : 0x20], 0, 5, HU3D_MOTATTR_LOOP);
            fn_1_17D8(host, 5);
        }
        if ((col == 4) && (MRiverConf.unk0C >= 5)) {
            fn_1_1F64(host, (s32)fn_1_37C4, host->mode);
        }
        fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk1E == 9) ? 0x1B : (lbl_1_data_80 != 0) ? 0x24 : 0x21], 0, 0, HU3D_MOTATTR_LOOP);
        fn_1_2AD8(host, (f32)(600 - (col * 300)), 350.0f, -1700.0f, 0xC);
        fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk1E == 9) ? 0x1A : (lbl_1_data_80 != 0) ? 0x23 : 0x20], 0, 8, HU3D_MOTATTR_LOOP);
        fn_1_1F64(host, (s32)fn_1_3648, (s32)MRiverActor->mdlId[col + 4]);
        fn_1_17D8(host, 0x1E);
        fn_1_1DFC(host, 1);
        MRiverWinOpen();
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[22], 0, 0x1E, HU3D_MOTATTR_LOOP);
        MRiverWinMesSet(MRiverConf.unk0C + 0x240015);
        HuAudFXPlay(0x347);
        MRiverWinWait();
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 0x1E, HU3D_MOTATTR_LOOP);
        MRiverStage = 0x1C;
        MRiverFlag10 = 0;
        break;
    }
    case 28: {
        MRiverConf.unk08 += 1;
        col = MRiverConf.unk08 % 5;
        if (col == 0) {
            MRiverStage = 0x18;
            MRiverFlag10 = 0;
        } else {
            fn_1_5238();
            MRiverConf.unk10[col] = (u8)((MRiverConf.unk1E == 9) ? 2 : 1);
            fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[1], 0xB, 8, HU3D_MOTATTR_LOOP);
            MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, -90.0f, 0x2D), 0.333f, 0.333f, 0.334f);
            fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 8, HU3D_MOTATTR_LOOP);
            fn_1_1F64(&MRiverPlayerWork, (s32)fn_1_3AEC, 0);
            MRiverSlotSetPos(fn_1_20F0(&MRiverPlayerWork, (f32)(600 - (col * 300)), 0.0f, 0.0f, 0x64), 0.333f, 0.333f, 0.334f);
            fn_1_1F64(&MRiverPlayerWork, (s32)MRiverSeStop, 0);
            fn_1_17D8(&MRiverGuideWork, 0x14);
            fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[14], 0, 8, HU3D_MOTATTR_LOOP);
            MRiverSlotSetPos(fn_1_21F8(&MRiverGuideWork, -90.0f, 0x2D), 0.333f, 0.333f, 0.334f);
            fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 8, HU3D_MOTATTR_LOOP);
            fn_1_1F64(&MRiverGuideWork, (s32)fn_1_3AEC, 1);
            MRiverSlotSetPos(fn_1_20F0(&MRiverGuideWork, (f32)(((((s32)(col % 5) != 0) ? 0x32 : 0) + 660) - (col * 300)), 0.0f, 300.0f, 0x64), 0.333f, 0.333f, 0.334f);
            fn_1_1F64(&MRiverGuideWork, (s32)MRiverSeStop, 1);
            MRiverWinClose();
            if (MRiverConf.unk1E == 9) {
                fn_1_17D8(&MRiverPlayerWork, 0xA);
                fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[12], 0, 4, 0);
                MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 180.0f, 0xF), 0.333f, 0.333f, 0.334f);
                fn_1_2048(&MRiverPlayerWork);
                fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 8, HU3D_MOTATTR_LOOP);
            } else {
                fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[1], 0xB, 8, HU3D_MOTATTR_LOOP);
                MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 180.0f, 0x2D), 0.333f, 0.333f, 0.334f);
                fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 8, HU3D_MOTATTR_LOOP);
            }
            fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[14], 0xB, 8, HU3D_MOTATTR_LOOP);
            MRiverSlotSetPos(fn_1_21F8(&MRiverGuideWork, -150.0f, 0x2D), 0.333f, 0.333f, 0.334f);
            fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 8, HU3D_MOTATTR_LOOP);
            host = (MRiverConf.unk1E == 9) ? &MRiverSpecialWork : &MRiverHostWork[col];
            fn_1_1878(host, (f32)(600 - (col * 300)), 350.0f, -1700.0f);
            if (MRiverConf.unk1E == 9) {
                Hu3DModelHookReset(MRiverActor->mdlId[col + 0x13]);
                Hu3DModelHookSet(MRiverActor->mdlId[11], MRiverHookName[(MRiverConf.unk1E == 9) ? 2 : lbl_1_data_80], MRiverActor->mdlId[col + 0x18]);
            }
            fn_1_1EB0(host, 1);
            id = MRiverActor->mdlId[col + 4];
            Hu3DMotionTimeSet(id, 0.0f);
            Hu3DMotionStartEndSet(id, 0.0f, 30.0f);
            Hu3DModelAttrReset(id, HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(id, HU3D_MOTATTR_PAUSE);
            HuAudFXPanning(HuAudFXPlay((((MRiverConf.unk08 / 10) == 1) ? 0x3E8 : 0x3E7)), (s16)(0.5 + (f64)(64.0f + (24.0f * (MRiverModelPosX((s32)id) / 800.0f)))));
            fn_1_17D8(host, 0x1E);
            fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk1E == 9) ? 0x1B : (lbl_1_data_80 != 0) ? 0x24 : 0x21], 0, 0, HU3D_MOTATTR_LOOP);
            fn_1_2AD8(host, (f32)(600 - (col * 300)), 350.0f, -600.0f, 9);
            fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk1E == 9) ? 0x1A : (lbl_1_data_80 != 0) ? 0x23 : 0x20], 0, 8, HU3D_MOTATTR_LOOP);
            MRiverStage = 0x10;
            MRiverFlag10 = 0;
        }
        break;
    }
    case 24: {
        f32 startX;
        f32 startY;
        f32 minScale;
        f32 t;
        f32 ease;
        f32 scale;

        if (MRiverConf.unk0C >= 5) {
            fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[1], 0xB, 8, HU3D_MOTATTR_LOOP);
            MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 180.0f, 0x2D), 0.333f, 0.333f, 0.334f);
            fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0x19, HU3D_MOTATTR_LOOP);
            fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
            MRiverWinMesSet(0x240020);
            MRiverWinWait();
            while (MRiverSlotCount(&MRiverHostWork[4]) != 0) {
                HuPrcVSleep();
            }
            id = MRiverEspId[MRiverConf.unk0E + 0xE];
            espPosGet((s16)id, &startX, &startY);
            lbl_1_bss_34 = lbl_1_bss_38 = 0.0f;
            minScale = 0.5f;
            HuAudFXPanning(HuAudFXPlay(0x3ED), (s16)(0.5 + (f64)(64.0f + (24.0f * (MRiverModelPosX(MRiverHostWork[4].mode) / 800.0f)))));
            for (i = 0; i <= 0x1E; i++) {
                f32 z; /* only the disabled code below uses it */
                f32 x;
                f32 y;
                s32 k;

                t = (f32)i / 30.0f;
                /* MATCH HACK */
                if (0) {
                    z = 0.0f;
                    espPosSet((s16)id, z, z);
                }
                ease = 1.0f - (1.0f - t) * (1.0f - t);
                ease = (0.75f * ease) + (0.25f * t);
                scale = ease + ((1.0f - ease) * minScale);
                x = (t * (f32)(523 - ((MRiverConf.unk0E - 1) * 0x1E))) + ((1.0f - t) * startX);
                y = (64.0f * ease) + ((1.0f - ease) * startY);
                espPosSet((s16)id, x, y);
                espScaleSet((s16)id, scale, scale);
                if (i < 0x1E) {
                    for (k = 0; k < rand8() % 2 + 1; k++) {
                        fn_1_11C0C(3, x + (30.0f * scale * MRIVER_RAND), y + (30.0f * scale * MRIVER_RAND), 0.0f, 0.0f, 0.5f, 0.0f, 2.0f * (6.0f * scale));
                    }
                }
                HuPrcVSleep();
                if (i == 0x19) {
                    omVibrate(data->playerNo, 0x14, 7, 3);
                }
            }
            HuAudFXPlay(0x3E5);
        } else {
            fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0x14, HU3D_MOTATTR_LOOP);
            fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
            MRiverWinMesSet(0x240021);
            MRiverWinWait();
        }
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    }
    case 25:
        MRiverWinClose();
        MRiverConf.unk0C = 0;
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[1], 0, 8, HU3D_MOTATTR_LOOP);
        MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, -90.0f, 0x2D), 0.333f, 0.333f, 0.334f);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0x14, HU3D_MOTATTR_LOOP);
        fn_1_1F64(&MRiverPlayerWork, (s32)fn_1_3AEC, 0);
        MRiverSlotSetPos(fn_1_20F0(&MRiverPlayerWork, -1500.0f, 0.0f, 0.0f, 0x96), 0.75f, 0.25f, 0.001f);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[14], 0, 8, HU3D_MOTATTR_LOOP);
        MRiverSlotSetPos(fn_1_21F8(&MRiverGuideWork, -90.0f, 0x2D), 0.333f, 0.333f, 0.334f);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 8, HU3D_MOTATTR_LOOP);
        fn_1_1F64(&MRiverGuideWork, (s32)fn_1_3AEC, 1);
        MRiverSlotSetPos(fn_1_20F0(&MRiverGuideWork, (f32)((((col % 5) != 0) ? 0x32 : 0) - 1440), 0.0f, 300.0f, 0x96), 0.75f, 0.25f, 0.001f);
        HuPrcSleep(0x1E);
        MRiverSetFlag52(0);
        WipeCreate(2, 0, 0x3C);
        HuAudSStreamAllFadeOut(0x3E8);
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        MRiverStage = ((MRiverConf.unk08 >= (s32)((MRiverConf.unk01 * 0xA) + 0xA)) ? 0x24 : 0x1D);
        MRiverFlag10 = 0;
        break;
    case 26: {
        s32 itemMdl;
        HSF_OBJECT *hook;
        HuVecF hookPos;
        f32 ofsX;
        f32 ofsY;
        f32 ofsZ;
        f32 t;
        f32 inv;
        f32 arc;
        f32 scale;

        MRiverConf.unk0A = 0;
        MRiverConf.unk0C = 0;
        host = (MRiverConf.unk1E == 9) ? &MRiverSpecialWork : &MRiverHostWork[col];
        if (MRiverConf.unk1E == 9) {
            fn_1_1C54(host, MRiverActor->mtnId[30], 0, 4, 0);
            fn_1_17D8(host, 0xF);
            while (MRiverSlotCount(host) != 0) {
                HuPrcVSleep();
            }
        } else {
            fn_1_1C54(host, MRiverActor->mtnId[38], 0, 8, 0);
            fn_1_2048(host);
            fn_1_1C54(host, MRiverActor->mtnId[39], 0, 4, 0);
            while (MRiverSlotCount(host) != 0) {
                HuPrcVSleep();
            }
        }
        fn_1_2048(host);
        HuPrcSleep(4);
        id = MRiverActor->mdlId[(MRiverConf.unk1E == 9) ? 0xB : col + 0x13];
        itemMdl = MRiverActor->mdlId[col + 0x18];
        hook = Hu3DModelObjPtrGet(id, MRiverHookName[(MRiverConf.unk1E == 9) ? 2 : lbl_1_data_80]);
        ofsX = hook->mesh.base.pos.x;
        ofsY = hook->mesh.base.pos.y;
        ofsZ = hook->mesh.base.pos.z;
        Hu3DModelHookReset(id);
        Hu3DModelPosGet(id, &hookPos);
        hookPos.x = hookPos.x + hook->mesh.base.pos.x;
        hookPos.y += hook->mesh.base.pos.y;
        hookPos.z += hook->mesh.base.pos.z;
        if ((MRiverConf.unk1E != 9) && (lbl_1_data_80 == 0)) {
            Hu3DMotionForceSet(id, MRiverHookName[(MRiverConf.unk1E == 9) ? 2 : lbl_1_data_80], 0x100000, 0.0f);
            Hu3DMotionForceSet(id, MRiverHookName[(MRiverConf.unk1E == 9) ? 2 : lbl_1_data_80], 0x200000, 0.0f);
            Hu3DMotionForceSet(id, MRiverHookName[(MRiverConf.unk1E == 9) ? 2 : lbl_1_data_80], 0x400000, 0.0f);
            hook->mesh.base.scale.x = hook->mesh.base.scale.y = hook->mesh.base.scale.z = 0.0f;
        }
        Hu3DModelAttrReset(itemMdl, 1);
        HuAudFXPanning(HuAudFXPlay(0x3E0), (s16)(0.5 + (f64)(64.0f + (24.0f * (hookPos.x / 800.0f)))));
        for (i = 0; i < 0x18; i++) {
            t = (f32)i / 25.0f;
            inv = 1.0f - t;
            arc = 1.0f - (((t - 0.5f) * (t - 0.5f)) / 0.25f);
            Hu3DModelPosSet(itemMdl, (t * (f32)((col - 2) * 5)) + (((100.0f + (10.0f + MRiverPlayerWork.lastX)) * t) + (inv * hookPos.x)), (70.0f * arc) + ((50.0f * t) + (inv * hookPos.y)), ((MRiverPlayerWork.lastZ - 40.0f) * t) + (inv * hookPos.z));
            Hu3DModelRotSet(itemMdl, 90.0f + (35.0f * t), 15.0f, 0.0f);
            HuPrcVSleep();
        }
        Hu3DModelAttrSet(itemMdl, 1);
        MRiverConf.unk0D -= 1;
        HuAudFXPanning(HuAudFXPlay(0x3E3), (s16)(0.5 + (f64)(64.0f + (24.0f * ((40.0f + MRiverPlayerWork.posX) / 800.0f)))));
        Hu3DMotionTimeSet(MRiverActor->mdlId[12], 0.0f);
        Hu3DMotionStartEndSet(MRiverActor->mdlId[12], 0.0f, 300.0f);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[9], 0, 0, 0);
        omVibrate(data->playerNo, 0x14, 7, 3);
        fn_1_2048(&MRiverPlayerWork);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[21], 0, 4, 0);
        fn_1_2048(&MRiverGuideWork);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 8, 0);
        id = MRiverActor->mdlId[MRiverConf.unk0D + 0xE];
        Hu3DMotionTimeSet(id, Hu3DMotionMaxTimeGet(id) * rand8() / 256.0f);
        Hu3DModelAttrReset(id, 1);
        for (i = 0; i <= 0x1E; i++) {
            scale = (1.0 + cos(M_PI * (180.0f + 180.0f * ((f32)i / 30.0f)) / 180.0)) / 2.0;
            Hu3DModelScaleSet(id, scale, scale, scale);
            HuPrcVSleep();
        }
        id = MRiverActor->mdlId[(MRiverConf.unk1E == 9) ? 0xB : col + 0x13];
        while (MRiverSlotCount(&MRiverPlayerWork) != 0) {
            HuPrcVSleep();
        }
        fn_1_1C54(host, MRiverActor->mtnId[(MRiverConf.unk1E == 9) ? 0x1C : 0x22], 0, 8, HU3D_MOTATTR_LOOP);
        if (MRiverConf.unk1E == 9) {
            HuAudFXPlay(0x35D);
        } else {
            HuAudFXPlay(0x339);
        }
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[6], 0, 8, HU3D_MOTATTR_LOOP);
        if (MRiverConf.unk0D == 0) {
            HuAudSStreamPlay(0x2F);
        }
        HuPrcSleep(0x1E);
        fn_1_17D8(host, 0x1E);
        fn_1_17D8(&MRiverPlayerWork, 0x1E);
        if (MRiverConf.unk1E == 9) {
            MRiverWinCloseKill();
            HuPrcVSleep();
            MRiverWinInit(0x15);
            MRiverWinOpen();
            MRiverWinMesSet(0x240042);
            MRiverWinWait();
            MRiverWinClose();
            MRiverWinCloseKill();
            HuPrcVSleep();
            MRiverWinInit(0);
        }
        if (MRiverConf.unk0D != 0) {
            MRiverWinOpen();
            fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
            MRiverWinMesSet((MRiverConf.unk0D == 1) + 0x24001B);
            HuAudFXPlay(0x349);
            MRiverWinWait();
            fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0x14, HU3D_MOTATTR_LOOP);
            MRiverStage = 0x1C;
            MRiverFlag10 = 0;
        } else {
            fn_1_17D8(&MRiverPlayerWork, 0x1E);
            HuPrcSleep(0x3C);
            for (i = 0; i < 5; i++) {
                if (MRiverConf.unk10[i] == 1) {
                    fn_1_1EB0(&MRiverHostWork[i], HU3D_MOTATTR_LOOP);
                    fn_1_2048(&MRiverHostWork[i]);
                } else if (MRiverConf.unk10[i] == 2) {
                    fn_1_1EB0(&MRiverSpecialWork, HU3D_MOTATTR_LOOP);
                    fn_1_2048(&MRiverSpecialWork);
                }
            }
            while (1) {
                j = !MRiverSlotCount(&MRiverPlayerWork);
                j = 0;
                for (i = 0; i < 5; i++) {
                    if (((MRiverConf.unk10[i] == 1) && (MRiverSlotCount(&MRiverHostWork[i]) == 0)) || ((MRiverConf.unk10[i] == 2) && (MRiverSlotCount(&MRiverSpecialWork) == 0))) {
                        j = 1;
                    }
                }
                if (j != 0) {
                    break;
                }
                HuPrcVSleep();
            }
            HuPrcSleep(0x14);
            fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[1], 0, 0xF, 0);
            MRiverSlotSetPos(fn_1_21F8(&MRiverGuideWork, 0.0f, 0x2D), 0.5f, 0.0f, 0.5f);
            fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 8, 0);
            fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[14], 0, 8, 0);
            MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 0.0f, 0x2D), 0.5f, 0.0f, 0.5f);
            fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 8, 0);
            MRiverWinOpen();
            while (MRiverSlotCount(&MRiverPlayerWork) != 0 || MRiverSlotCount(&MRiverGuideWork) != 0) {
                HuPrcVSleep();
            }
            fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[7], 0, 0xA, 0);
            fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[19], 0, 0xA, 0);
            for (i = 0; i < 5; i++) {
                if (MRiverConf.unk10[i] == 1) {
                    fn_1_1C54(&MRiverHostWork[i], MRiverActor->mtnId[34], 0, 8, HU3D_MOTATTR_LOOP);
                } else if (MRiverConf.unk10[i] == 2) {
                    fn_1_1C54(&MRiverSpecialWork, MRiverActor->mtnId[28], 0, 8, HU3D_MOTATTR_LOOP);
                }
            }
            MRiverStage = 0x1B;
            MRiverFlag10 = 0;
        }
        break;
    }
    case 27: {
        s32 saveF;

        saveF = (opt->savedF != 0) && (SLSaveFlagGet() != 0);
        while (1) {
            fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[15], 0, 0xA, 0);
            MRiverWinMesSet(!saveF + 0x24001D);
            HuAudFXPlay(0x349);
            i = MRiverWinChoiceGet(-1);
            if ((i == 0) && (saveF != 0)) {
                MRiverSettingsLoad();
                fn_1_3C7C();
                MRiverWinMesSet(0x240008);
                i = MRiverWinChoiceGet(-1);
                if (i == 0) {
                    fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[16], 0, 0x1E, HU3D_MOTATTR_LOOP);
                    MRiverWinClose();
                    MRiverSetFlag52(0);
                    WipeCreate(2, 0, 0x3C);
                    MRiverAudFadeAll(0x3E8);
                    while (WipeCheckEnd() != 0) {
                        HuPrcVSleep();
                    }
                    MRiverSettingsApply();
                    MRiverConf.state = 2;
                    memcpy(MgModeWork, &MRiverConf, sizeof(MRiverConf));
                    MRiverOvlHisReset(1);
                    omOvlReturnEx(0, 1);
                    break;
                }
                MRiverSetFlag44();
            } else if ((i == 0) && (saveF == 0)) {
                fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[16], 0, 0x1E, HU3D_MOTATTR_LOOP);
                MRiverWinClose();
                MRiverSetFlag52(0);
                WipeCreate(2, 0, 0x3C);
                MRiverAudFadeAll(0x3E8);
                while (WipeCheckEnd() != 0) {
                    HuPrcVSleep();
                }
                MRiverSettingsInit();
                MRiverConf.unk06 = GwPlayerConf[0].charNo;
                MRiverConf.state = 1;
                memcpy(MgModeWork, &MRiverConf, sizeof(MRiverConf));
                omOvlReturnEx(0, 1);
                break;
            } else if ((i == 1) || (i == -1)) {
                fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[16], 0, 0x1E, HU3D_MOTATTR_LOOP);
                MRiverWinClose();
                MRiverAudFadeAll(0x3E8);
                MRiverSetFlag52(0);
                WipeCreate(2, 0, 0x3C);
                while (WipeCheckEnd() != 0) {
                    HuPrcVSleep();
                }
                HuAudAllStop();
                memset(MgModeWork, 0, sizeof(MgModeWork));
                omOvlReturnEx(1, 1);
                break;
            }
        }
        break;
    }
    case 29:
        Hu3DCameraPosSet(1, 0.0f, 730.0f, 3210.0f, 0.0f, 1.0f, 0.0f, 0.0f, 130.0f, 0.0f);
        espDispOn(MRiverEspId[8]);
        espDispOff(MRiverEspId[9]);
        fn_1_13F14(1, MRiverConf.unk08);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0, HU3D_MOTATTR_LOOP);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 0, HU3D_MOTATTR_LOOP);
        lbl_1_data_148[0] = lbl_1_data_148[1] = 1;
        Hu3DMotionTimeSet(MRiverActor->mdlId[12], (f32)(((rand8() * 0xB4) / 255) + 0x78));
        Hu3DMotionTimeSet(MRiverActor->mdlId[13], (f32)(((rand8() * 0xB4) / 255) + 0x78));
        MRiverSlotReset(&MRiverPlayerWork);
        fn_1_1878(&MRiverPlayerWork, 900.0f, 0.0f, 0.0f);
        fn_1_198C(&MRiverPlayerWork, -90.0f);
        MRiverSlotSetPos(fn_1_20F0(&MRiverPlayerWork, 200.0f, 0.0f, 0.0f, 0xD2), 0.001f, 0.25f, 0.75f);
        fn_1_1F64(&MRiverPlayerWork, (s32)MRiverSeStop, 0);
        fn_1_198C(&MRiverPlayerWork, 0.0f);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[4], 0x78, 6, 0);
        fn_1_17D8(&MRiverPlayerWork, 0xA);
        fn_1_1F64(&MRiverPlayerWork, (s32)fn_1_35AC, 0);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[3], 0xA, 4, 0);
        fn_1_275C(&MRiverPlayerWork, 100.0f, 50.0f, 700.0f, 150.0f, 0x28);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[4], 5, 0, 0);
        fn_1_2048(&MRiverPlayerWork);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0xF, HU3D_MOTATTR_LOOP);
        MRiverSlotReset(&MRiverGuideWork);
        fn_1_1878(&MRiverGuideWork, 500.0f, 0.0f, 0.0f);
        fn_1_198C(&MRiverGuideWork, -90.0f);
        fn_1_1F64(&MRiverGuideWork, (s32)MRiverSeStop, 1);
        MRiverSlotSetPos(fn_1_20F0(&MRiverGuideWork, -200.0f, 0.0f, 0.0f, 0xC8), 0.001f, 0.25f, 0.75f);
        fn_1_1F64(&MRiverGuideWork, (s32)fn_1_35AC, 1);
        fn_1_198C(&MRiverGuideWork, 0.0f);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[20], 0xA, 0xA, 0);
        fn_1_17D8(&MRiverGuideWork, 0xA);
        fn_1_275C(&MRiverGuideWork, -100.0f, 50.0f, 700.0f, 130.0f, 0x28);
        fn_1_17D8(&MRiverGuideWork, 0x14);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 0xF, HU3D_MOTATTR_LOOP);
        HuAudAUXSet(0, -1);
        HuPrcVSleep();
        HuAudSStreamPlay(0x2A);
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    case 30:
        WipeCreate(1, 0, 0x3C);
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        while (MRiverSlotCount(&MRiverPlayerWork) != 0 || MRiverSlotCount(&MRiverGuideWork) != 0) {
            HuPrcVSleep();
        }
        MRiverWinOpen();
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(0x24001F);
        HuAudFXPlay(0x348);
        MRiverWinWait();
        MRiverStage = ((MRiverConf.unk0D < 3) ? 0x1F : 0x20);
        MRiverFlag10 = 0;
        break;
    case 31: {
        f32 t;
        f32 x;
        f32 y;

        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(0x240022);
        HuAudFXPlay(0x348);
        MRiverWinWait();
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[11], 0, 5, 0);
        fn_1_2048(&MRiverPlayerWork);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 8, HU3D_MOTATTR_LOOP);
        MRiverConf.unk0D += 1;
        HuAudFXPlay(0x3E6);
        for (i = 0; i <= 0xB4; i++) {
            t = (i > 0xB4) ? 1.0f : (f32)i / 180.0f;
            espDispOn(MRiverEspId[0xB]);
            t = (i < 0x1E) ? (f32)i / 30.0f : (i < 0x96) ? 1.0f : 1.0f - ((f32)(i - 0x96) / 30.0f);
            espTPLvlSet(MRiverEspId[0xB], t);
            espScaleSet(MRiverEspId[0xB], 1.3f * t, 1.3f * t);
            espZRotSet(MRiverEspId[0xB], 360.0f * ((f32)i / 180.0f));
            espPosGet(MRiverEspId[MRiverConf.unk0D + 0xB], &x, &y);
            espPosSet(MRiverEspId[0xB], x, y);
            espTPLvlSet(MRiverEspId[MRiverConf.unk0D + 0xB], ((i < 0x3C) ? (f32)i / 60.0f : 1.0f));
            t = (i < 0x3C) ? 1.0f - ((f32)i / 60.0f) : 0.0f;
            espScaleSet(MRiverEspId[MRiverConf.unk0D + 0xB], 1.0f + (0.8f * t), 1.0f + (0.8f * t));
            t = (i > 0x3C) ? 1.0f : (f32)i / 60.0f;
            t = cos((3.141592653589793 * (90.0f * t)) / 180.0);
            Hu3DModelScaleSet(MRiverActor->mdlId[MRiverConf.unk0D + 0xD], t, t, t);
            HuPrcVSleep();
        }
        Hu3DModelAttrSet(MRiverActor->mdlId[MRiverConf.unk0D + 0xD], 1);
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    }
    case 32:
        if (SLSaveFlagGet() == 0) {
            MRiverStage = 0x22;
            MRiverFlag10 = 0;
        } else {
            fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
            MRiverWinMesSet(0x240004);
            i = MRiverWinChoiceGet(-1);
            if (i == 0) {
                MRiverStage += 1;
                MRiverFlag10 = 0;
            } else {
                fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
                MRiverWinMesSet(0x240007);
                i = MRiverWinChoiceGet(-1);
                MRiverStage = (i == 0) ? 0x22 : 0x20;
                MRiverFlag10 = 0;
            }
        }
        break;
    case 33: {
        MRiverWinClose();
        MRiverSettingsRestore();
        MRiverConf.unk1F = 1;
        opt->savedF = MRiverConf.unk1F;
        MRiverSettingsSave();
        SLSaveMode(-1);
        fn_1_3C7C();
        HuPrcSleep(0x14);
        MRiverWinOpen();
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(0x240006);
        i = MRiverWinChoiceOn(-1);
        if (i == 0) {
            MRiverSetFlag44();
        }
        MRiverStage = ((i == 0) ? 0x22 : 0x23);
        MRiverFlag10 = 0;
        break;
    }
    case 35:
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[16], 0, 0xA, HU3D_MOTATTR_LOOP);
        MRiverSlotSetPos(fn_1_21F8(&MRiverGuideWork, 5.0f, 0x3C), 0.333f, 0.333f, 0.334f);
        MRiverSetFlag52(0);
        WipeCreate(2, 0, 0x3C);
        MRiverAudFadeAll(0x3E8);
        MRiverWinClose();
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        GMesClose();
        HuAudAllStop();
        memset(MgModeWork, 0, sizeof(MgModeWork));
        omOvlReturnEx((s16)lbl_1_data_78, 1);
        break;
    case 34: {
        i = (MRiverConf.unk08 / 5) - 1;
        i = (i < 0) ? 0 : (i >= 5) ? 4 : i;
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(i + 0x240023);
        HuAudFXPlay(0x347);
        MRiverWinWait();
        MRiverWinClose();
        HuPrcSleep(0xF);
        fn_1_17D8(&MRiverPlayerWork, 5);
        Hu3DModelObjPosGet(MRiverActor->mdlId[12], objName[0], &pos);
        fn_1_198C(&MRiverPlayerWork, 180.0f);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[4], 0x78, 6, 0);
        fn_1_17D8(&MRiverPlayerWork, 0xA);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[3], 3, 0, 0);
        fn_1_275C(&MRiverPlayerWork, pos.x, pos.y, pos.z, 175.0f, 0x2D);
        fn_1_1F64(&MRiverPlayerWork, (s32)fn_1_3424, 0);
        Hu3DModelObjPosGet(MRiverActor->mdlId[13], objName[1], &pos);
        fn_1_198C(&MRiverGuideWork, 180.0f);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[20], 0xA, 0xA, 0);
        fn_1_17D8(&MRiverGuideWork, 0xA);
        fn_1_275C(&MRiverGuideWork, pos.x, pos.y, pos.z, 140.0f, 0x28);
        fn_1_1F64(&MRiverGuideWork, (s32)fn_1_3424, 1);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[4], 4, 0, 0);
        fn_1_17D8(&MRiverPlayerWork, 0xA);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0xF, HU3D_MOTATTR_LOOP);
        fn_1_21F8(&MRiverPlayerWork, -90.0f, 0x14);
        fn_1_17D8(&MRiverGuideWork, 5);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 0xF, HU3D_MOTATTR_LOOP);
        fn_1_21F8(&MRiverGuideWork, -90.0f, 0x14);
        while (MRiverSlotCount(&MRiverPlayerWork) != 0 || MRiverSlotCount(&MRiverGuideWork) != 0) {
            HuPrcVSleep();
        }
        fn_1_1F64(&MRiverPlayerWork, (s32)fn_1_3AEC, 0);
        MRiverSlotSetPos(fn_1_20F0(&MRiverPlayerWork, MRiverPlayerWork.lastX - 1200.0f, MRiverPlayerWork.lastY, MRiverPlayerWork.lastZ, 0xF0), 0.25f, 0.75f, 0.0f);
        fn_1_1F64(&MRiverGuideWork, (s32)fn_1_3AEC, 1);
        MRiverSlotSetPos(fn_1_20F0(&MRiverGuideWork, MRiverGuideWork.lastX - 1200.0f, MRiverGuideWork.lastY, MRiverGuideWork.lastZ, 0xF0), 0.25f, 0.75f, 0.0f);
        HuPrcSleep(0x3C);
        MRiverSetFlag52(0);
        WipeCreate(2, 0, 0x3C);
        HuAudSStreamAllFadeOut(0x3E8);
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        MRiverStage = 0xD;
        MRiverFlag10 = 0;
        break;
    }
    case 36:
        Hu3DCameraPosSet(1, 0.0f, 550.0f, 1910.0f, 0.0f, 1.0f, 0.0f, 0.0f, 200.0f, 0.0f);
        MRiverConf.unk0F = 0;
        MRiverConf.unk10[0] = MRiverConf.unk10[1] = MRiverConf.unk10[2] = MRiverConf.unk10[3] = MRiverConf.unk10[4] = 0;
        espDispOn(MRiverEspId[8]);
        espDispOff(MRiverEspId[9]);
        fn_1_13F14(3, MRiverConf.unk08);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0, HU3D_MOTATTR_LOOP);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 0, HU3D_MOTATTR_LOOP);
        lbl_1_data_148[0] = lbl_1_data_148[1] = 1;
        Hu3DMotionTimeSet(MRiverActor->mdlId[12], (f32)(((rand8() * 0xB4) / 255) + 0x78));
        Hu3DMotionTimeSet(MRiverActor->mdlId[13], (f32)(((rand8() * 0xB4) / 255) + 0x78));
        MRiverSlotReset(&MRiverPlayerWork);
        fn_1_1878(&MRiverPlayerWork, 900.0f, 0.0f, -300.0f);
        fn_1_198C(&MRiverPlayerWork, -90.0f);
        MRiverSlotSetPos(fn_1_20F0(&MRiverPlayerWork, 200.0f, 0.0f, -300.0f, 0xD2), 0.001f, 0.25f, 0.75f);
        fn_1_1F64(&MRiverPlayerWork, (s32)MRiverSeStop, 0);
        MRiverSlotSetPos(fn_1_198C(&MRiverPlayerWork, 0.0f), 0.333f, 0.333f, 0.334f);
        MRiverSlotReset(&MRiverGuideWork);
        fn_1_1878(&MRiverGuideWork, 500.0f, 0.0f, -300.0f);
        fn_1_198C(&MRiverGuideWork, -90.0f);
        MRiverSlotSetPos(fn_1_20F0(&MRiverGuideWork, -200.0f, 0.0f, -300.0f, 0xC8), 0.001f, 0.25f, 0.75f);
        fn_1_1F64(&MRiverGuideWork, (s32)MRiverSeStop, 1);
        MRiverSlotSetPos(fn_1_198C(&MRiverGuideWork, 0.0f), 0.333f, 0.333f, 0.334f);
        HuAudAUXSet(1, -1);
        HuPrcVSleep();
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    case 37:
        WipeCreate(1, 0, 0x3C);
        HuAudSStreamPlay(0x2A);
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        HuAudFXPlay(0x3E9);
        Hu3DModelAttrReset(MRiverActor->mdlId[4], HU3D_MOTATTR_PAUSE);
        HuPrcSleep(0x78);
        lbl_1_bss_18 = 1;
        fn_1_198C(&MRiverPlayerWork, 180.0f);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[4], 0x78, 6, 0);
        fn_1_17D8(&MRiverPlayerWork, 0xA);
        fn_1_1F64(&MRiverPlayerWork, (s32)fn_1_35AC, 0);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[3], 0xA, 4, 0);
        fn_1_275C(&MRiverPlayerWork, 100.0f, 100.0f, -1500.0f, 150.0f, 0x28);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[4], 5, 0, 0);
        fn_1_2048(&MRiverPlayerWork);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0xF, HU3D_MOTATTR_LOOP);
        fn_1_17D8(&MRiverPlayerWork, 0x2D);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[1], 0, 4, HU3D_MOTATTR_LOOP);
        fn_1_2AD8(&MRiverPlayerWork, 0.0f, 100.0f, -2000.0f, 5);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 8, HU3D_MOTATTR_LOOP);
        MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 180.0f, 0x1E), 0.333f, 0.333f, 0.334f);
        fn_1_198C(&MRiverGuideWork, 180.0f);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[20], 0xA, 0xA, 0);
        fn_1_17D8(&MRiverGuideWork, 0xA);
        fn_1_1F64(&MRiverGuideWork, (s32)fn_1_35AC, 1);
        fn_1_275C(&MRiverGuideWork, -100.0f, 100.0f, -1500.0f, 130.0f, 0x28);
        fn_1_17D8(&MRiverGuideWork, 0x14);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 0xF, HU3D_MOTATTR_LOOP);
        fn_1_17D8(&MRiverGuideWork, 0x2D);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[14], 0, 4, HU3D_MOTATTR_LOOP);
        fn_1_2AD8(&MRiverGuideWork, -300.0f, 100.0f, -1900.0f, 5);
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 8, HU3D_MOTATTR_LOOP);
        MRiverSlotSetPos(fn_1_21F8(&MRiverGuideWork, 90.0f, 0x1E), 0.333f, 0.333f, 0.334f);
        MRiverWinOpen();
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(0x240028);
        HuAudFXPlay(0x347);
        MRiverWinWait();
        HuAudSStreamAllFadeOut(0x3E8);
        MRiverWinClose();
        while (MRiverSlotCount(&MRiverPlayerWork) != 0) {
            HuPrcVSleep();
        }
        MRiverWinOpen();
        MRiverStage = 0x26;
        MRiverFlag10 = 0;
        break;
    case 38: {
        f32 t;
        f32 arc;
        f32 x;
        f32 y;
        f32 z;
        f32 inv;

        id = MRiverActor->mdlId[18];
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[18], 0, 8, HU3D_MOTATTR_LOOP);
        MRiverWinMesSet(((MRiverConf.unk01 == 0) ? 0x24002A : (MRiverConf.unk01 == 1) ? 0x24002C : 0x24002E));
        HuAudSStreamPlay(0x30);
        HuAudFXPlay(0x347);
        for (i = 0; i <= 0x5A; i++) {
            t = (f32)i / 90.0f;
            inv = 1.0f - t;
            arc = t - 0.5f;
            arc = 1.0f - ((arc * arc) / 0.25f);
            x = 0.0f;
            y = (200.0f * arc) + ((275.0f * inv) + (130.0f * t));
            z = (-2300.0f * inv) + (t * (f32)(((data->charNo == 6) ? -75 : 0) - 2035));
            Hu3DModelPosSet(id, x, y, z);
            Hu3DModelRotSet(id, 0.0f, 900.0f * t, 0.0f);
            if ((s32)(i % 3) == 1) {
                fn_1_11C0C(1, x + (45.0f * MRIVER_RAND), 20.0f + y + (45.0f * MRIVER_RAND), z + (20.0f * MRIVER_RAND), 0.0f, -2.0f, 0.0f, 25.0f);
            }
            HuPrcVSleep();
        }
        omVibrate(data->playerNo, 0x14, 0x14, 0);
        fn_1_1F64(&MRiverPlayerWork, (s32)fn_1_3A38, MRiverPlayerWork.mode);
        fn_1_17D8(&MRiverPlayerWork, 0xA);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[1], 0, 8, HU3D_MOTATTR_LOOP);
        MRiverSlotSetPos(fn_1_21F8(&MRiverPlayerWork, 0.0f, 75), 0.333f, 0.333f, 0.334f);
        fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 8, HU3D_MOTATTR_LOOP);
        MRiverWinWait();
        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        if (GWSaveFlagGet(MRiverConf.unk01 + 0x2E) == 0) {
            MRiverWinMesSet(((MRiverConf.unk01 == 0) ? 0x24002B : (MRiverConf.unk01 == 1) ? 0x24002D : 0x24002F));
            MRiverWinWait();
        } else {
            MRiverWinMesSet(0x240045);
            MRiverWinWait();
        }
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    }
    case 39: {
        f32 espX;
        f32 espY;
        s32 espId;
        s32 row;
        s32 total;

        fn_1_5724(&MRiverGuideWork, 0xF, 0xD);
        MRiverWinMesSet(0x240040);
        HuAudFXPlay(0x348);
        MRiverWinWait();
        MRiverWinClose();
        espDispOn(MRiverEspId[5]);
        espDispOn(MRiverEspId[6]);
        sprintf(MRiverScoreStr[0], "%d", MRiverConf.unk09);
        sprintf(MRiverScoreStr[1], "%d", MRiverConf.unk0B);
        sprintf(MRiverScoreStr[2], "%d", MRiverConf.unk0D);
        sprintf(MRiverScoreStr[3], "%d", MRiverConf.unk0E);
        MRiverWinCreate(0, 0x120, 0x70, 0x240034, 1, 1);
        for (i = 0; i < 0x1E; i++) {
            f32 t = fn_1_4C4((f32)i, 1.0f, 14.0f, 15.0f);

            espPosSet(MRiverEspId[5], 288.0f + (576.0f * (1.0f - t)), 249.0f);
            espPosSet(MRiverEspId[6], 288.0f, 62.0f - (100.0f * (1.0f - t)));
            espPosSet(MRiverEspId[7], 306.0f + (576.0f * (1.0f - t)), 387.0f);
            for (j = 0; j < 4; j++) {
                espPosSet(MRiverEspId[j + 0x1E], 40.0f + (304.0f + (576.0f * (1.0f - t)) + (f32)(j * 0x1A)), 387.0f);
            }
            for (j = 0; j < 1; j++) {
                MRiverWinPosSet(j, (s32)(576.0f * (1.0f - t)), 0);
            }
            for (j = 0; j < 0xA; j++) {
                espId = (j < 6) ? j + 0xF : (j < 9) ? j + 6 : 8;
                espPosGet((s16)espId, &espX, &espY);
                espPosSet((s16)espId, espX, espY - 3.0f);
            }
            HuPrcVSleep();
        }
        for (j = 0; j < 0xA; j++) {
            espDispOff((s16)((j < 6) ? j + 0xF : (j < 9) ? j + 6 : 8));
        }
        for (i = 0; i < 4; i++) {
            row = (i == 0) ? 0 : (i == 1) ? 2 : (i == 2) ? 3 : 1;
            MRiverWinCreate(i + 1, 0x38, ((i + 1) * 0x30) + 0x70, (row * 2) + 0x240038, 0, 0);
            HuWinInsertMesSet(MRiverWinCreate(i + 5, 0x14E, ((i + 1) * 0x30) + 0x70, (row * 2) + 0x240039, 0, 0), (u32)MRiverScoreStr[i], 0);
            HuPrcSleep(0x1E);
        }
        HuPrcSleep(0xA);
        MRiverWinCreate(9, 0xA0, 0x16E, 0x240037, 0, 0);
        espDispOn(MRiverEspId[7]);
        total = MRiverConf.unk09 * 50 + MRiverConf.unk0E * 300 + MRiverConf.unk0B * 50 + MRiverConf.unk0D * 50;
        i = id = 0;
        while (i < total) {
            i += 0x64;
            i = (total < i) ? total : i;
            id = i;
            for (j = 0; j < 4; j++) {
                if ((id > 0) || (j == 0)) {
                    espDispOn(MRiverEspId[0x21 - j]);
                } else {
                    espDispOff(MRiverEspId[0x21 - j]);
                }
                espBankSet(MRiverEspId[0x21 - j], (s16)(id % 10));
                id = (s32)(id / 10);
            }
            HuPrcVSleep();
        }
        GWBankStarAdd((u16)total);
        HuPrcSleep(0x1E);
        MRiverWinCreate(0xA, 0x120, 0x198, 0x20002, 1, 0);
        while ((HuPadBtnDown[0] & 0x100) == 0) {
            HuPrcVSleep();
        }
        MRiverWinKill(0xA);
        for (i = 0; i < 0x19; i++) {
            f32 t = fn_1_4C4((f32)i, 5.0f, 19.0f, 1.0f);

            espPosSet(MRiverEspId[5], 288.0f - (576.0f * t), 249.0f);
            espPosSet(MRiverEspId[6], 288.0f, 62.0f - (100.0f * t));
            espPosSet(MRiverEspId[7], 304.0f - (576.0f * t), 387.0f);
            for (j = 0; j < 4; j++) {
                espPosSet(MRiverEspId[j + 0x1E], 40.0f + ((304.0f - (576.0f * t)) + (f32)(j * 0x1A)), 387.0f);
            }
            for (j = 0; j < 0xA; j++) {
                MRiverWinPosSet(j, (s32)(-576.0f * t), 0);
            }
            HuPrcVSleep();
        }
        for (i = 0; i < 0xA; i++) {
            MRiverWinKill(i);
        }
        espDispOff(MRiverEspId[5]);
        espDispOff(MRiverEspId[6]);
        espDispOff(MRiverEspId[7]);
        for (i = 0; i < 4; i++) {
            espDispOff(MRiverEspId[i + 0x1E]);
        }
        fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[16], 0, 0x1E, HU3D_MOTATTR_LOOP);
        MRiverSlotSetPos(fn_1_21F8(&MRiverGuideWork, 10.0f, 0x3C), 0.333f, 0.333f, 0.334f);
        MRiverWinOpen();
        MRiverWinMesSet(0x240029);
        HuAudFXPlay(0x347);
        MRiverWinWait();
        MRiverWinClose();
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    }
    case 40:
        MRiverStage += 1;
        MRiverFlag10 = 0;
        break;
    case 41:
        HuPrcSleep(0x14);
        MRiverSetFlag52(0);
        WipeCreate(2, 0, 0x3C);
        MRiverAudFadeAll(0x3E8);
        MRiverWinClose();
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        GMesClose();
        HuAudAllStop();
        GWSaveFlagSet(MRiverConf.unk01 + 0x2E);
        opt->savedF = 0;
        SLSaveMode(0);
        memset(MgModeWork, 0, sizeof(MgModeWork));
        omOvlReturnEx((s16)lbl_1_data_78, 1);
        break;
    case 42: /* no stage, but the jump table has it */
        break;
    }
    HuPrcVSleep();
}

/* 0x11B24: tick every live queue entry: step its position, count its age, and clear it at its kind's limit. */
void fn_1_11B24(void)
{
    MRiverQueueEntry *e;
    s32 i;

    for (i = 0; i < 200; i++) {
        e = &MRiverQueue[i];
        if (e->active != 0 && e->kind != 0) {
            s32 limit[4] = { 0, 90, 15, 90 }; /* lifetime in frames per kind */

            e->active++;
            e->f08 = e->f08 + e->f14;
            e->f0C = e->f0C + e->f18;
            e->f10 = e->f10 + e->f1C;
            if (e->active >= limit[e->kind]) {
                e->active = 0;
                e->kind = 0;
            }
        }
    }
}

/* 0x11C0C: append an entry to the ring buffer (kind, then seven floats) and advance the head. */
void fn_1_11C0C(s32 kind, f32 f1, f32 f2, f32 f3, f32 f4, f32 f5, f32 f6, f32 f7)
{
    MRiverQueue[MRiverQueueHead].kind = kind;
    MRiverQueue[MRiverQueueHead].active = 1;
    MRiverQueue[MRiverQueueHead].f08 = f1;
    MRiverQueue[MRiverQueueHead].f0C = f2;
    MRiverQueue[MRiverQueueHead].f10 = f3;
    MRiverQueue[MRiverQueueHead].f14 = f4;
    MRiverQueue[MRiverQueueHead].f18 = f5;
    MRiverQueue[MRiverQueueHead].f1C = f6;
    MRiverQueue[MRiverQueueHead].f20 = f7;
    MRiverQueueHead = MRiverQueueHead + 1;
    MRiverQueueHead = MRiverQueueHead % 200;
}

/* 0x11D88: GX setup for the scene (TEV, texgen, channels, vertex format) and the effect texture, then one
   textured quad per queue entry of each kind, in three passes (kinds 1, 2, 3). */
void fn_1_11D88(HU3D_MODEL *modelP, Mtx *mtx)
{
    MRiverQueueEntry *e;
    Mtx identity;
    Mtx ortho;
    s32 k;
    s32 i;
    s32 j;
    s32 alpha;
    f32 progress;
    f32 scale;

    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_TRUE);
    GXSetCullMode(GX_CULL_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    HuSprTexLoad(espanim[esprite[MRiverEspId[10]].animationSlot].animation, 0, GX_TEXMAP0, GX_CLAMP,
                 GX_CLAMP, GX_LINEAR);

    for (k = 0; k < 3; k++) {
        s32 kinds[3] = { 1, 2, 3 };

        for (i = 0; i < 200; i++) {
            f32 texS[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
            f32 texT[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
            f32 quadX[4] = { -1.0f, 1.0f, 1.0f, -1.0f };
            f32 quadY[4] = { -1.0f, -1.0f, 1.0f, 1.0f };

            e = &MRiverQueue[i];
            if (e->active != 0 && e->kind == kinds[k]) {
                progress = (f32)e->active / 15.0f;
                alpha = 0xff;
                scale = 1.0f;
                scale = (kinds[k] == 2) ? e->f20 * (1.0f - (progress - 0.5f) * (progress - 0.5f) / 0.25f) * ((f32)rand8() / 255.0f)
                                        : e->f20 * (1.0f - (f32)e->active / 90.0f) * ((f32)rand8() / 255.0f);

                GXBegin(GX_QUADS, GX_VTXFMT0, 4);
                for (j = 0; j < 4; j++) {
                    if (e->kind == 3) {
                        GXPosition3f32((e->f08 + scale * quadX[j]) / 576.0f, (e->f0C + scale * quadY[j]) / 480.0f, e->f10);
                    } else {
                        GXPosition3f32(e->f08 + scale * quadX[j], e->f0C - scale * quadY[j], e->f10);
                    }
                    GXColor4u8(0xff, 0xff, 0xff, alpha);
                    GXTexCoord2f32(texS[j], texT[j]);
                }
            }
        }

        if (kinds[k + 1] == 3) {
            GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        }
        if (kinds[k + 1] == 3) {
            C_MTXOrtho(ortho, 0.0f, 1.0f, 0.0f, 1.0f,
                       0.0f, -1.0f);
            GXSetProjection(ortho, GX_ORTHOGRAPHIC);
            PSMTXIdentity(identity);
            GXLoadPosMtxImm(identity, GX_PNMTX0);
        }
    }
}

/* 0x124E4: first call of the scene object. Fills its data block from the player settings, creates the models,
   motions and esps of the scene, sets up the player, guide and special host work blocks, then hands the object
   over to MRiverMainProc. */
void fn_1_124E4(OMOBJ *obj)
{
    s32 i;
    s32 id; /* model id in use */
    MRiverActorData *data;
    s32 order[4] = { 0, 1, 2, 3 }; /* player numbers sorted by group */
    s32 num = 0;
    s32 j;

    data = obj->data;
    memset(data, 0, sizeof(MRiverActorData));
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (i == GwPlayerConf[j].grp) {
                order[num] = j;
                num++;
            }
        }
    }
    data->unk00 = obj->work[0];
    data->playerNo = order[data->unk00];
    if (data->playerNo == 4) {
        data->playerNo = data->unk00;
    }
    data->charNo = MRiverConf.charNo;
    data->unk08 = data->charNo;
    data->padNo = GwPlayerConf[data->playerNo].iscom ? 0 : GwPlayerConf[data->playerNo].padNo;

    for (i = 0; i < 0x1D; i++) {
        obj->mdlId[i] = -1;
    }
    for (i = 0; i < 0x29; i++) {
        obj->mtnId[i] = -1;
    }

    id = obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xC10000, 0x10000000, 2));
    Hu3DModelAttrSet(id, HU3D_MOTATTR_LOOP);
    Hu3DModelLayerSet(id, 0);
    Hu3DModelShadowMapSet(id);

    id = 0x11;
    MRiverActor->mdlId[id] = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)fn_1_11D88);
    Hu3DModelLayerSet(MRiverActor->mdlId[id], 2);

    /* one model per try, shown (attribute 1 clear) only for the tries already lost */
    for (i = 0; i < 3; i++) {
        id = obj->mdlId[i + 14] = Hu3DModelCreate(HuDataSelHeapReadNum(0xC10012, 0x10000000, 2));
        if (MRiverConf.unk0D <= i) {
            Hu3DModelAttrReset(id, 1);
        } else {
            Hu3DModelAttrSet(id, 1);
        }
        Hu3DModelAttrSet(id, HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(id, 1);
        Hu3DMotionTimeSet(id, Hu3DMotionMaxTimeGet(id) * rand8() / 256.0f);
    }

    /* player and guide characters */
    obj->mdlId[9] = CharModelCreate(data->charNo, 2);
    for (i = 0; i < 13; i++) {
        obj->mtnId[i] = CharMotionCreate(data->charNo, lbl_1_data_38[i]);
    }
    id = obj->mdlId[10] = Hu3DModelCreate(HuDataSelHeapReadNum(0xC10013, 0x10000000, 2));
    obj->mtnId[13] = Hu3DJointMotion(id, HuDataSelHeapReadNum(0xC10014, 0x10000000, 2));
    obj->mtnId[14] = Hu3DJointMotion(id, HuDataSelHeapReadNum(0xC10015, 0x10000000, 2));
    obj->mtnId[15] = Hu3DJointMotion(id, HuDataSelHeapReadNum(0xC10016, 0x10000000, 2));
    obj->mtnId[16] = Hu3DJointMotion(id, HuDataSelHeapReadNum(0xC10017, 0x10000000, 2));
    obj->mtnId[17] = Hu3DJointMotion(id, HuDataSelHeapReadNum(0xC10018, 0x10000000, 2));
    obj->mtnId[18] = Hu3DJointMotion(id, HuDataSelHeapReadNum(0xC10019, 0x10000000, 2));
    obj->mtnId[19] = Hu3DJointMotion(id, HuDataSelHeapReadNum(0xC1001A, 0x10000000, 2));
    obj->mtnId[20] = Hu3DJointMotion(id, HuDataSelHeapReadNum(0xC1001B, 0x10000000, 2));
    obj->mtnId[21] = Hu3DJointMotion(id, HuDataSelHeapReadNum(0xC1001C, 0x10000000, 2));
    obj->mtnId[22] = Hu3DJointMotion(id, HuDataSelHeapReadNum(0xC1001D, 0x10000000, 2));
    obj->mtnId[23] = Hu3DJointMotion(id, HuDataSelHeapReadNum(0xC1001E, 0x10000000, 2));

    id = obj->mdlId[9];
    Hu3DModelPosSet(id, 0.0f, 50.0f, 1000.0f);
    Hu3DModelRotSet(id, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(id, 0);
    CharEffectLayerSet(0);
    CharModelStepSet(data->charNo, 2);
    Hu3DModelShadowSet(id);
    Hu3DModelAttrSet(id, 1);

    id = obj->mdlId[10];
    Hu3DModelPosSet(id, -200.0f, 50.0f, 900.0f);
    Hu3DModelRotSet(id, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(id, 0);
    Hu3DModelShadowSet(id);
    Hu3DModelAttrSet(id, 1);

    MRiverWorkInit(&MRiverPlayerWork, MRiverActor->mdlId[9]);
    fn_1_1878(&MRiverPlayerWork, 0.0f, 50.0f, 1000.0f);
    fn_1_198C(&MRiverPlayerWork, 0.0f);
    fn_1_1C54(&MRiverPlayerWork, MRiverActor->mtnId[0], 0, 0, HU3D_MOTATTR_LOOP);
    fn_1_1EB0(&MRiverPlayerWork, 1);

    MRiverWorkInit(&MRiverGuideWork, MRiverActor->mdlId[10]);
    fn_1_1878(&MRiverGuideWork, -200.0f, 50.0f, 900.0f);
    fn_1_198C(&MRiverGuideWork, 0.0f);
    fn_1_1C54(&MRiverGuideWork, MRiverActor->mtnId[13], 0, 0, HU3D_MOTATTR_LOOP);
    fn_1_1EB0(&MRiverGuideWork, 1);

    /* vehicles: 0 player, 1 guide */
    for (i = 0; i < 2; i++) {
        s32 file[2] = { 0xC1000F, 0xC10010 };

        id = obj->mdlId[i + 12] = Hu3DModelCreate(HuDataSelHeapReadNum(file[i], 0x10000000, 2));
        Hu3DModelPosSet(id, (i == 0) ? 200 : -200, 0.0f, 0.0f);
        Hu3DModelRotSet(id, 0.0f, 0.0f, 0.0f);
        Hu3DModelLayerSet(id, 0);
        Hu3DModelAttrSet(id, HU3D_MOTATTR_LOOP);
        Hu3DMotionStartEndSet(id, 115.0f, 300.0f);
        Hu3DModelShadowMapSet(id);
    }

    /* special host, hidden until its stage */
    id = obj->mdlId[11] = Hu3DModelCreate(HuDataSelHeapReadNum(0xC10033, 0x10000000, 2));
    for (i = 0; i < 8; i++) {
        obj->mtnId[i + 24] = Hu3DJointMotion(id, HuDataSelHeapReadNum(i + 0xC10034, 0x10000000, 2));
    }
    Hu3DModelPosSet(id, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(id, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(id, 0);
    Hu3DModelShadowSet(id);
    Hu3DModelAttrSet(id, 1);
    MRiverWorkInit(&MRiverSpecialWork, MRiverActor->mdlId[11]);
    fn_1_1878(&MRiverSpecialWork, 0.0f, 0.0f, 0.0f);
    fn_1_198C(&MRiverSpecialWork, 0.0f);
    fn_1_1C54(&MRiverSpecialWork, MRiverActor->mtnId[26], 0, 0, HU3D_MOTATTR_LOOP);
    fn_1_1DFC(&MRiverSpecialWork, 1);

    /* esps: 12..14 try marks, 15..20 row marks, 21..23 optB picture (made later), 24..49 option marks and digits */
    for (i = 0; i < 50; i++) {
        s32 file[50] = { 0xC1003C, 0xC1003D, 0xC1003E, 0xC10040, 0xC10042, 0xC10043,
                         0xC10048, 0xC10058, 0xC10044, 0xC10045, 0xC10046, 0xC10047 };

        if (i >= 30) {
            file[i] = 0xC10041;
        } else if (i >= 24) {
            file[i] = 0xC1003F;
        } else if (i >= 21) {
            file[i] = -1;
        } else if (i >= 15) {
            file[i] = 0xC1003F;
        } else if (i >= 12) {
            file[i] = data->charNo + 0xC10049;
        }
        if (file[i] == -1) {
            MRiverEspId[i] = -1;
        } else {
            MRiverEspId[i] = espEntry(file[i], 0x63, 0);
            espDispOff(MRiverEspId[i]);
            if (i >= 15) {
                espPosSet(MRiverEspId[i], 0x20B - (i - 15) * 0x1E, 64.0f);
            } else if (i >= 12) {
                espPriSet(MRiverEspId[i], 0x5C);
                espPosSet(MRiverEspId[i], (i - 12) * 0x23 + 0x30, 64.0f);
            }
        }
    }
    espPriSet(MRiverEspId[11], 0x5F);
    espPriSet(MRiverEspId[8], 0x64);
    espPriSet(MRiverEspId[7], 0x5A);
    espPosSet(MRiverEspId[8], 84.0f, 64.0f);
    espPosSet(MRiverEspId[9], 448.0f, 64.0f);
    espDispOff(MRiverEspId[9]);
    obj->objFunc = MRiverMainProc;
}

/* 0x13F14: model setup of the scene actor for one unit (unit / 10 = group, unit % 10 = index). Every mode first
   sets the attribute bits of the actor's model table. mode 1 resets the base model. mode 2 rebuilds the models of
   the group when it changed, then the motion table and the slot pools for the unit. mode 3 kills the group models
   and creates the two spare models. */
void fn_1_13F14(s32 mode, s32 unit)
{
    s32 i;
    s32 m;
    s32 j;
    s32 fileNo;
    s32 created;
    s32 motion;

    Hu3DModelAttrSet(MRiverActor->mdlId[0], 1);
    Hu3DModelAttrSet(MRiverActor->mdlId[11], 1);
    for (i = 0; i < 8; i++) {
        m = MRiverActor->mdlId[i + 1];
        if (m != -1) {
            Hu3DModelAttrSet(m, 1);
        }
    }
    for (i = 0; i < 5; i++) {
        m = MRiverActor->mdlId[i + 4];
        if (m != -1) {
            Hu3DModelAttrSet(m, 1);
        }
        if (MRiverActor->mdlId[i + 0x13] != -1) {
            Hu3DModelAttrSet(MRiverActor->mdlId[i + 0x13], 1);
        }
        if (MRiverActor->mdlId[i + 0x18] != -1) {
            Hu3DModelAttrSet(MRiverActor->mdlId[i + 0x18], 1);
        }
    }

    if (mode == 1) {
        Hu3DModelAttrReset(MRiverActor->mdlId[0], 1);
        return;
    }

    if (mode == 2) {
        s32 fileTbl[3][4] = {
            { 0xC10001, 0xC10002, 0xC10003, 0xC10004 },
            { 0xC10005, 0xC10006, 0xC10007, 0xC10008 },
            { 0xC10009, 0xC1000A, 0xC1000B, 0xC1000C },
        };

        if (lbl_1_data_7C != unit / 10) {
            lbl_1_data_7C = unit / 10;
            for (i = 4; i >= 0; i--) {
                m = MRiverActor->mdlId[i + 4];
                if (m != -1) {
                    Hu3DModelKill(m);
                    MRiverActor->mdlId[i + 4] = -1;
                }
            }
            for (i = 0; i < 3; i++) {
                m = MRiverActor->mdlId[i + 1];
                if (m != -1) {
                    Hu3DModelKill(m);
                }
            }
            for (i = 0; i < 3; i++) {
                created = Hu3DModelCreate(HuDataSelHeapReadNum(fileTbl[lbl_1_data_7C][i], 0x10000000, 2));
                if (created != -1) {
                    m = MRiverActor->mdlId[i + 1] = created;
                    Hu3DModelAttrSet(m, 0x40000001);
                    Hu3DModelLayerSet(m, 0);
                    if (i == 1 || i == 2) {
                        Hu3DModelShadowMapSet(m);
                    }
                }
            }
            for (i = 0; i < 5; i++) {
                m = MRiverActor->mdlId[i + 4] = (i == 0)
                    ? Hu3DModelCreate(HuDataSelHeapReadNum(fileTbl[lbl_1_data_7C][3], 0x10000000, 2))
                    : Hu3DModelLink(MRiverActor->mdlId[4]);
                Hu3DModelAttrSet(m, 0x40000002);
                Hu3DModelAttrReset(m, 0x40000001);
                Hu3DModelPosSet(m, (f32)(600 - i * 300), 0.0f, 0.0f);
                Hu3DModelLayerSet(m, 0);
            }
        }

        Hu3DModelAttrReset(MRiverActor->mdlId[1], 1);
        Hu3DModelAttrReset(MRiverActor->mdlId[2 + (unit % 10) / 5], 1);
        Hu3DModelAttrSet(MRiverActor->mdlId[2 + ((unit % 10) / 5 == 0)], 1);
        for (i = 0; i < 5; i++) {
            Hu3DModelAttrReset(MRiverActor->mdlId[i + 4], 1);
            Hu3DMotionTimeSet(MRiverActor->mdlId[i + 4], 0.0f);
            Hu3DModelAttrSet(MRiverActor->mdlId[i + 4], 0x40000002);
        }

        if (lbl_1_data_80 == (unit % 10) / 5) {
            return;
        }
        lbl_1_data_80 = (unit % 10) / 5;
        for (i = 0; i < 9; i++) {
            motion = MRiverActor->mtnId[i + 0x20];
            if (motion != -1) {
                Hu3DMotionKill(motion);
                MRiverActor->mtnId[i + 0x20] = -1;
            }
        }
        for (i = 4; i >= 0; i--) {
            if (MRiverActor->mdlId[i + 0x13] != -1) {
                Hu3DModelHookReset(MRiverActor->mdlId[i + 0x13]);
                Hu3DModelKill(MRiverActor->mdlId[i + 0x18]);
                Hu3DModelKill(MRiverActor->mdlId[i + 0x13]);
                MRiverActor->mtnId[i + 0x13] = MRiverActor->mtnId[i + 0x18] = -1;
            }
        }

        for (i = 0; i < 5; i++) {
            s32 hostFile[2] = { 0xC1001F, 0xC10028 };
            s32 propFile[2] = { 0xC10027, 0xC10032 };

            m = MRiverActor->mdlId[i + 0x13] = Hu3DModelCreate(HuDataSelHeapReadNum(hostFile[lbl_1_data_80], 0x10000000, 2));
            Hu3DModelAttrSet(m, 1);
            Hu3DModelShadowSet(m);
            MRiverWorkInit(&MRiverHostWork[i], m);
            fn_1_1878(&MRiverHostWork[i], (f32)(600 - i * 300), 350.0f, -550.0f);
            fn_1_198C(&MRiverHostWork[i], 0.0f);
            fn_1_1EB0(&MRiverPlayerWork, 1);
            m = MRiverActor->mdlId[i + 0x18] = (i == 0)
                ? Hu3DModelCreate(HuDataSelHeapReadNum(propFile[lbl_1_data_80], 0x10000000, 2))
                : Hu3DModelLink(MRiverActor->mdlId[0x18]);
            if (lbl_1_data_80 == 1) {
                Hu3DModelHookSet(MRiverActor->mdlId[i + 0x13], MRiverHookName[lbl_1_data_80], m);
            } else {
                Hu3DModelAttrSet(m, 1);
            }
        }

        fileNo = 0;
        for (j = 0; j < 9; j++) {
            s32 motFile[2] = { 0xC10020, 0xC10029 };

            if (lbl_1_data_80 == 0 && j + 0x20 >= 0x23 && j + 0x20 <= 0x24) {
                MRiverActor->mtnId[j + 0x20] = -1;
            } else {
                MRiverActor->mtnId[j + 0x20] = Hu3DJointMotion(MRiverActor->mdlId[0x13],
                                                             HuDataSelHeapReadNum(motFile[lbl_1_data_80] + fileNo, 0x10000000, 2));
                fileNo++;
            }
        }
        return;
    }

    if (mode == 3) {
        for (i = 4; i >= 0; i--) {
            m = MRiverActor->mdlId[i + 4];
            if (m != -1) {
                Hu3DModelKill(m);
                MRiverActor->mdlId[i + 4] = -1;
            }
        }
        for (i = 0; i < 3; i++) {
            m = MRiverActor->mdlId[i + 1];
            if (m != -1) {
                Hu3DModelKill(m);
            }
        }
        m = MRiverActor->mdlId[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xC1000D, 0x10000000, 2));
        Hu3DModelAttrSet(m, 0x40000001);
        Hu3DModelLayerSet(m, 0);
        Hu3DModelShadowMapSet(m);

        m = MRiverActor->mdlId[4] = Hu3DModelCreate(HuDataSelHeapReadNum(0xC1000E, 0x10000000, 2));
        Hu3DModelAttrSet(m, 0x40000002);
        Hu3DModelAttrReset(m, 0x40000001);
        Hu3DModelLayerSet(m, 0);

        m = MRiverActor->mdlId[0x12] = Hu3DModelCreate(HuDataSelHeapReadNum(0xC10055 + MRiverConf.unk01, 0x10000000, 2));
        Hu3DModelPosSet(m, 0.0f, 275.0f, -2300.0f);
        Hu3DModelAttrSet(m, 0x40000002);
        Hu3DModelLayerSet(m, 0);
    }
}

/* ObjectSetup (0x14FB8): module entry. */
void ObjectSetup(void)
{
    s32 i;
    s32 j;
    OMOBJ *obj;

    OSReport("******* MRiver ObjectSetup *********\n");
    /* MATCH HACK */
    if (0) {
        for (j = 0; j < 8; j++) {
            MRiverObjTbl[j].unk00 = 0;
            MRiverObjTbl[j].unk10 = -1;
        }
    }
    if (omovlevtno == 0) {
        memset(MgModeWork, 0, sizeof(MgModeWork));
    }
    memcpy(&MRiverConf, MgModeWork, sizeof(MRiverConf));
    if (MRiverConf.state == 0 && omovlevtno == 0) {
        memset(MgModeWork, 0, sizeof(MgModeWork));
    }

    /* 0xD: resume a saved run, 0: first entry, 0x14: back from a minigame. */
    MRiverStage = (MRiverConf.state == 2) ? 0xD : (omovlevtno == 0 || MRiverConf.state == 1) ? 0 : 0x14;
    MRiverFlag10 = 0;
    if (MRiverConf.state == 2) {
        MRiverSettingsInit();
        MRiverConf.state = 2;
        MRiverSettingsLoad();
        MRiverSettingsApply();
    }

    /* The character of player 0 survives a minigame in unk06. */
    if (omovlevtno != 0) {
        GwPlayerConf[0].charNo = MRiverConf.unk06;
    } else {
        MRiverConf.unk06 = (u8)GwPlayerConf[0].charNo;
    }
    if (MRiverConf.state != 2 && (omovlevtno == 0 || MRiverConf.state == 1)) {
        MRiverSettingsInit();
        MRiverConf.charNo = (u8)GwPlayerConf[0].charNo;
    } else {
        memcpy(&MRiverConf, MgModeWork, sizeof(MRiverConf));
        MRiverConf.unk0F = 1;
    }
    MRiverConf.state = 0;

    MRiverObjMan = omInitObjMan(600, 0x2000);
    omSystemKeyCheckSetup(MRiverObjMan);
    omSysPauseEnable(FALSE);
    for (i = 0; i < 8; i++) {
        MRiverObjTbl[i].unk00 = 0;
        MRiverObjTbl[i].unk10 = -1;
    }

    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 25.0f, 10.0f, 15000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    Hu3DCameraPosSet(1, 0.0f, 1100.0f, 2950.0f, 0.0f, 1.0f, 0.0f, 0.0f, 360.0f, 0.0f);
    Hu3DLighInit();
    {
        HuVecF lightPos = { 0.0f, 5000.0f, 0.0f };
        HuVecF lightDir = { 0.125f, -1.0f, -0.5f };
        HuVecF lightDir2 = { 0.0f, -1.0f, -1.0f }; /* unused */
        HuVecF shadowPos;
        HuVecF shadowUp;
        HuVecF shadowTarget;
        GXColor lightColor = { 0xFF, 0xFF, 0xFF, 0xFF };
        GXColor lightColor2 = { 0xC0, 0xC0, 0xFF, 0xFF }; /* unused */

        MRiverLight = Hu3DGLightCreateV(&lightPos, &lightDir, &lightColor);
        Hu3DGLightStaticSet(MRiverLight, TRUE);
        Hu3DGLightInfinitytSet(MRiverLight);
        shadowPos.x = 0.0f;
        shadowPos.y = 20000.0f;
        shadowPos.z = 0.0f;
        shadowUp.x = 0.0f;
        shadowUp.y = 1.0f;
        shadowUp.z = 0.0f;
        shadowTarget.x = 0.0f;
        shadowTarget.y = 0.0f;
        shadowTarget.z = -0.01f;
        Hu3DShadowMultiCreate(10.0f, 15000.0f, 23000.0f, 1);
        Hu3DShadowMultiTPLvlSet(0.5f, 1);
        Hu3DShadowMultiPosSet(&shadowPos, &shadowUp, &shadowTarget, 1);
        Hu3DShadowMultiColSet(0, 0, 0, 1);
    }

    MRiverWinInitArg = -1;
    HuWinInit(0);
    obj = MRiverActor = omAddObjEx(MRiverObjMan, 100, 0x1D, 0x29, 0, fn_1_124E4);
    obj->data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MRiverActorData), HU_MEMNUM_OVL);
    obj->work[0] = 0;
    MRiverWinInit(0);
    _ClearFlag(0x10010);
    MRiverProcStart();
}

/* 0x15FB0: empty callback. */
void MRiverNop(void)
{
}

/* 0x15FB4: pause (nonzero) or resume the scene. Sets or clears stat bit 0x10 on every object with neither
   0x20 nor 0x01 set, pauses or resumes the process, 3D, sprite, window and audio systems, then stores the
   flag in lbl_1_bss_50 and stops the pad rumble. */
void MRiverPause(s32 pause)
{
    OMOBJWORK *objWork;
    s16 i;

    objWork = (OMOBJWORK *)MRiverObjMan->property;
    for (i = 0; i < objWork->objMax; i++) {
        if ((objWork->objData[i].stat & 0x21) == 0) {
            if (pause != 0) {
                omSetStatBit(&objWork->objData[i], 0x10);
            } else {
                omResetStatBit(&objWork->objData[i], 0x10);
            }
        }
    }
    HuPrcAllPause(pause);
    Hu3DPauseSet(pause);
    HuSprPauseSet(pause);
    HuWinPauseSet(pause);
    HuAudFXPauseAll(pause);
    HuAudSeqPauseAll(pause);
    HuAudSStreamPauseAll(pause);
    HuPadRumbleAllStop();
    lbl_1_bss_50 = (s16)pause;
}

/* 0x160BC: scene process. Builds the sprite and choice window, fades in, shows the choice,
   then either ends the minigame (choice 0) or fades back out and waits for the next start. */
void fn_1_160BC(void)
{
    ANIMDATA *anim = NULL;
    HUSPR_GROUPID grp;
    HUSPRID spr;
    HUWINID win;
    s16 i;
    s16 choice;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xBD0014, HU_MEMNUM_OVL, HEAP_DATA));
    grp = HuSprGrpCreate(1);
    spr = HuSprCreate(anim, 5, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprPosSet(grp, 0, 288.0f, 240.0f);
    HuSprScaleSet(grp, 0, 1.0f, 1.0f);
    HuSprZRotSet(grp, 0, 0.0f);
    HuSprTPLvlSet(grp, 0, 0.0f);
    HuSprGrpAttrSet(grp, 4);
    win = HuWinExCreateFrame(16.0f, 380.0f, 0xA0, 0x40, -1, 7);
    HuWinDispOff(win);
    HuWinPriSet(win, 0);
    HuWinActivePadSet(win, 1);

    for (;;) {
        HuPrcVSleep();
        do {
            HuPrcVSleep();
        } while (MRiverFlag52 == 0 || (HuPadBtnDown[0] & 0x1000) == 0);

        MRiverPause(1);
        HuPrcSleep(5);
        HuAudFXPlay(0x2A);
        HuSprTPLvlSet(grp, 0, 0.0f);
        HuSprGrpAttrReset(grp, 4);
        for (i = 0; i <= 30; i++) {
            HuPrcVSleep();
            HuSprTPLvlSet(grp, 0, 0.033333335f * (f32)i);
        }
        HuSprTPLvlSet(grp, 0, 1.0f);
        HuPrcSleep(30);
        HuWinExOpen(win);
        HuWinAttrSet(win, 0x800);
        HuWinMesSet(win, 0x240031);
        choice = HuWinChoiceGet(win, -1);
        HuWinExClose(win);
        HuPrcSleep(30);

        if (choice != 0) {
            for (i = 30; i >= 0; i--) {
                HuPrcVSleep();
                HuSprTPLvlSet(grp, 0, 0.033333335f * (f32)i);
            }
            HuSprGrpAttrSet(grp, 4);
            HuSprTPLvlSet(grp, 0, 0.0f);
            HuPrcSleep(5);
            MRiverPause(0);
        } else {
            HuAudSeqAllFadeOut(1000);
            HuAudSStreamAllFadeOut(1000);
            WipeCreate(2, 0, 60);
            while (WipeCheckEnd() != 0) {
                HuPrcVSleep();
            }
            MRiverPause(0);
            omOvlReturnEx(1, 1);
            HuPrcEnd();
            while (1) {
                HuPrcVSleep();
            }
        }
    }
}

/* 0x16610: start the scene process (fn_1_160BC) under the object manager and clear MRiverFlag52. */
void MRiverProcStart(void)
{
    HUPROCESS *proc;

    proc = HuPrcChildCreate(fn_1_160BC, 0x3000, 0x3000, 0, (HUPROCESS *)MRiverObjMan);
    HuPrcSetStat(proc, 0xC);
    MRiverFlag52 = 0;
}

/* 0x16678: set MRiverFlag52. */
void MRiverSetFlag52(s16 value)
{
    MRiverFlag52 = value;
}

/* 0x16688: mgCoinBonus field of player `playerNo`. */
s16 MRiverPlayerCoinBonus(s32 playerNo)
{
    return GwPlayer[playerNo].mgCoinBonus;
}
