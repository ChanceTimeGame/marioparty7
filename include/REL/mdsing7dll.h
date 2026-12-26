#ifndef _REL_MDSING7DLL_H
#define _REL_MDSING7DLL_H

#include "game/audio.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgdata.h"
#include "game/mgseq.h"
#include "game/object.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/pad.h"
#include "game/window.h"
#include "game/memory.h"
#include "game/data.h"
#include "game/armem.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/wipe.h"
#include "humath.h"


/* A sprite group's position (x, y) and scale. */
typedef struct SprXform_s {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 scale;
} SprXform;

typedef struct PathPair_s {
    /* 0x00 */ HuVecF v[2];
} PathPair;

typedef struct FxEnt_s {
    /* 0x00 */ u8 on;
    /* 0x01 */ u8 unk1[3];
    /* 0x04 */ float pos[3];
    /* 0x10 */ float vel[3];
    /* 0x1C */ float scale[3];
    /* 0x28 */ u8 color[4];
    /* 0x2C */ float unk2C[4][2];
    /* 0x4C */ s16 time;
    /* 0x4E */ s16 dur;
    /* 0x50 */ s16 state; /* 1 flying, 2 done */
    /* 0x52 */ u8 unk52[0x12];
    /* 0x64 */ float start[3];
    /* 0x70 */ float end[3];
    /* 0x7C */ float rotVel[3];
    /* 0x88 */ float period[3];
} FxEnt;

typedef struct FxWork_s {
    /* 0x00 */ s16 cnt;
    /* 0x02 */ u16 attr;
    /* 0x04 */ u16 type;
    /* 0x06 */ u8 pad6[2];
    /* 0x08 */ ANIMDATA *anim;
    /* 0x0C */ HU3D_PARTICLE_HOOK hook;
    /* 0x10 */ FxEnt *ent;
    /* 0x14 */ float *buf14;
    /* 0x18 */ float *buf18;
    /* 0x1C */ float *buf1C;
    /* 0x20 */ void *dl;
    /* 0x24 */ u32 dlSize;
    /* 0x28 */ float corners[12];
    /* 0x58 */ s16 state;
    /* 0x5A */ s16 variant;
    /* 0x5C */ s16 time;
    /* 0x5E */ s16 dur;
} FxWork;

/* A walking character model of the 3D background. */
typedef struct Walker_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 unk02[2];
    /* 0x04 */ s16 mtnA; /* idle motion, copied from the owner's mtnId[0] */
    /* 0x06 */ s16 mtnB; /* walk motion, copied from the owner's mtnId[1] */
    /* 0x08 */ u8 unk08[4];
    /* 0x0C */ s16 state; /* 0 pick the next state, 1 wait, 2 walk, 3 turn */
    /* 0x0E */ s16 subState;
    /* 0x10 */ s16 timer;
    /* 0x12 */ u8 unk12[0xA];
    /* 0x1C */ f32 motStart; /* yaw range eased by state 3 */
    /* 0x20 */ f32 motEnd;
    /* 0x24 */ u8 unk24[8];
    /* 0x2C */ HuVecF pathA; /* walk endpoints of state 2 */
    /* 0x38 */ HuVecF pathB;
    /* 0x44 */ u8 unk44[0x18];
} Walker;

/* A message window that follows a sprite and scrolls its text sideways. */
typedef struct ScrollWin_s {
    /* 0x00 */ s16 winId;
    /* 0x02 */ s16 grpId;
    /* 0x04 */ s16 sprNo; /* -1: follow the group itself */
    /* 0x06 */ s16 scroll;
    /* 0x08 */ s16 scrollMax;
    /* 0x0A */ s16 wait; /* 0 fixed, 1 scrolling, above 1 frames until it scrolls */
    /* 0x0C */ f32 clipX;
    /* 0x10 */ f32 ofsY;
    /* 0x14 */ f32 clipW;
} ScrollWin;

/* Per-slot record, 0xB6 bytes; eight slots from 0x422 (rank sort in SingRecordRank). */
typedef struct RankRec_s {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 clear[6]; /* board won */
    /* 0x07 */ s8 charNo; /* 14: none */
    /* 0x08 */ s8 comCharNo; /* rival of the solo board */
    /* 0x09 */ u8 text[4][0x26]; /* 0 name, 1 to 3 comments */
    /* 0xA1 */ s8 bestTurn[6]; /* fewest turns of a win */
    /* 0xA7 */ s8 playNum[6];
    /* 0xAD */ u8 endingF : 1; /* ending was shown */
    /* 0xAD */ u8 commentF : 1; /* first place comment was written */
    /* 0xAD */ u8 unkAD : 6;
    /* 0xAE */ s16 allClearF;
    /* 0xB0 */ s16 turnTotal;
    /* 0xB2 */ s16 playTotal;
    /* 0xB4 */ s16 rank; /* 0 first, -1 not ranked */
} RankRec;

/* Copy of a RankRec without the sum/flag/rank tail (0xAE bytes), stored at GwCommon 0x48E. */
typedef struct RankSave_s {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 clear[6]; /* board won */
    /* 0x07 */ s8 charNo; /* 14: none */
    /* 0x08 */ s8 comCharNo; /* rival of the solo board */
    /* 0x09 */ u8 text[4][0x26]; /* 0 name, 1 to 3 comments */
    /* 0xA1 */ s8 bestTurn[6]; /* fewest turns of a win */
    /* 0xA7 */ s8 playNum[6];
    /* 0xAD */ u8 endingF : 1; /* ending was shown */
    /* 0xAD */ u8 commentF : 1; /* first place comment was written */
    /* 0xAD */ u8 unkAD : 6;
} RankSave;

/* The rank records' place in GwCommon. */
typedef struct RankArea_s {
    /* 0x000 */ u8 unk0[0x48E];
    /* 0x48E */ RankSave save[8];
} RankArea;

typedef struct MsgWork_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ HUSPR_GROUPID sprGrp;
    /* 0x06 */ HUWINID winId;
    /* 0x08 */ s16 unk08;
    /* 0x0A */ s16 bankNo;
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 selNo;
    /* 0x10 */ s16 cellX;
    /* 0x12 */ s16 cellY;
    /* 0x14 */ s16 mark[4];
} MsgWork;

/* Sprite groups, message windows and models of the result screen. */
typedef struct ResultWork_s {
    /* 0x00 */ s16 grpId[2];
    /* 0x04 */ s16 winId[2];
    /* 0x08 */ s16 model[3];
    /* 0x0E */ s16 unk0E[5];
    /* 0x18 */ s16 motion[3];
} ResultWork;

/* One 0x10-byte entry of lbl_1_bss_D70 (32 entries, keyed by key0 and key1). */
typedef struct PosSlot_s {
    /* 0x00 */ s16 used;
    /* 0x02 */ s16 kind;
    /* 0x04 */ s16 key0;
    /* 0x06 */ s16 key1;
    /* 0x08 */ f32 x;
    /* 0x0C */ f32 y;
} PosSlot;

typedef struct WinSlotWork_s {
    /* 0x00 */ HUWINID winId[4];
    /* 0x08 */ s16 unk08;
    /* 0x0A */ s16 cur;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14[4];
    /* 0x24 */ u8 unk24[0x54 - 0x24];
    /* 0x54 */ s16 padFlag;
    /* 0x56 */ s16 unk56;
} WinSlotWork;

/* One sprite of the menu table: which group member it is and how to create it. */
typedef struct SprEntry_s {
    /* 0x0 */ s8 grp;
    /* 0x1 */ s8 member;
    /* 0x2 */ s8 anim;
    /* 0x3 */ s8 prio;
    /* 0x4 */ s8 bank;
} SprEntry;

/* What the menu has selected so far. */
typedef struct SingSel_s {
    /* 0x0 */ s8 mode; /* 0 solo, 1 duel, 2 records */
    /* 0x1 */ s8 turnNo; /* turns of the board just played, 0 to 30 */
    /* 0x2 */ s8 courseNo; /* 0 to 5: board */
    /* 0x3 */ s8 recNo; /* save record of player 1 */
    /* 0x4 */ s8 recNo2; /* save record of player 2 (duel) */
    /* 0x5 */ s8 winner; /* 0 or 1, -1 draw */
    /* 0x6 */ s8 entryNo; /* player who picks a record */
    /* 0x7 */ s8 pageSel; /* cursor of the current page */
    /* 0x8 */ s8 tieF; /* more than one record holds first place */
    /* 0x9 */ s8 showRec2F; /* the record page shows recNo2 */
    /* 0xA */ s8 slotSel; /* cursor of the record pages */
    /* 0xB */ s8 unk0B;
    /* 0xC */ s16 starNum; /* points earned on the board, banked with GWBankStarAdd */
} SingSel;

/* ---- prototypes: every function in address order (main.c section) ---- */
/* 0x0 */ void SingSePlay(s16 idx);
/* 0x9C */ void fn_1_9C(void);
/* 0x168 */ void SingKeyMesShow(void);
/* 0x30C */ void fn_1_30C(void);
void fn_1_354(u8 *str);
void fn_1_680(u8 *str);
void fn_1_9AC(u32 mess);
/* 0xCE0 */ void fn_1_CE0(void);
/* 0xE64 */ void fn_1_E64(s16 no);
/* 0xF18 */ void fn_1_F18(s16 mode, s16 sub);
void fn_1_12B4(s16 a0, s16 a1, s16 a2);
/* 0x15F0 */ void fn_1_15F0(s16 flag);
/* 0x1784 */ s16 fn_1_1784(void);
void fn_1_22A4(void);
/* 0x28BC */ void SingRecordLoad(void);
/* 0x2ACC */ void SingRecordStore(void);
/* 0x2CF4 */ void SingSave(void);
/* 0x2D28 */ void SingRecordRank(void);
/* 0x3094 */ void SingRecordUpdate(void);
/* 0x3194 */ void SingRecordBlankInit(void);
/* 0x3300 */ void fn_1_3300(void);
/* 0x3364 */ void fn_1_3364(void);
/* 0x33EC */ void fn_1_33EC(void);
/* 0x34F0 */ void fn_1_34F0(void);
void fn_1_3594(s16 row);
void fn_1_3770(s16 no);
/* 0x3A08 */ void fn_1_3A08(s16 active, s16 no, s16 save);
/* 0x3DD0 */ void fn_1_3DD0(void);
/* 0x3DD4 */ void fn_1_3DD4(void);
/* 0x3DD8 */ void fn_1_3DD8(s32 a0);
/* 0x3E50 */ void fn_1_3E50(s32 a0);
/* 0x3E9C */ void SingBoardReadProc(void);
/* 0x3FE8 */ void fn_1_3FE8(void);
/* 0x4040 */ void SingDataFree(void);
/* 0x408C */ void SingBoardReadWait(void);
/* 0x40C4 */ void fn_1_40C4(void);
/* 0x4170 */ void fn_1_4170(void);
/* 0x4174 */ void fn_1_4174(void);
void SingBoardStart(void);
/* 0x498C */ void SingCameraInit(void);
/* 0x49B0 */ void SingLightInit(void);
/* 0x4A44 */ void SingShadowInit(void);
/* 0x4AE8 */ void SingGrpInfoGet(HUSPR_GROUPID grpId, Vec *out, s16 *prio);
/* 0x4B5C */ void SingGrpMemberInfoGet(HUSPR_GROUPID grpId, Vec *out, s16 *prio, s16 sprIdx);
/* 0x4BE8 */ void fn_1_4BE8(s16 a0, s16 a1, s16 a2, f32 f1, f32 f2);
/* 0x4CC0 */ void fn_1_4CC0(s16 a0, s16 a1);
/* 0x4D3C */ void fn_1_4D3C(void);
/* 0x4D84 */ void fn_1_4D84(void);
/* 0x4EB0 */ void fn_1_4EB0(OMOBJ *obj);
/* 0x4F04 */ void SingSprInit(void);
/* 0x5270 */ void fn_1_5270(OMOBJ *obj);
/* 0x5358 */ void fn_1_5358(s16 a0);
/* 0x542C */ void fn_1_542C(OMOBJ *obj);
/* 0x5598 */ void fn_1_5598(s16 a0);
/* 0x56D8 */ void fn_1_56D8(u8 mask, s16 sheet, f32 offX, f32 offY, f32 spacingX, f32 spacingY);
/* 0x5934 */ void fn_1_5934(void);
/* 0x59A4 */ void fn_1_59A4(void);
/* 0x5B3C */ void fn_1_5B3C(void);
/* 0x5C4C */ void fn_1_5C4C(f32 value);
/* 0x5C9C */ void fn_1_5C9C(void);
/* 0x5D88 */ void fn_1_5D88(void);
void SingCursorCopy(void);
/* 0x6444 */ void fn_1_6444(s16 index, s32 unused, s8 flag);
void fn_1_64F4(s16 no, s8 flag0, s8 flag1, s8 flag2);
/* 0x66C8 */ void fn_1_66C8(void);
/* 0x67EC */ void fn_1_67EC(OMOBJ *obj);
/* 0x688C */ void fn_1_688C(s16 index, SprXform *xf, s16 mode);
/* 0x6978 */ void fn_1_6978(s16 index, s16 memberA, s16 memberB);
/* 0x6A38 */ void fn_1_6A38(s16 index, s16 member, f32 x, f32 y, f32 scale, s16 src);
/* 0x6BDC */ void fn_1_6BDC(s16 index, s16 member);
/* 0x6C78 */ void fn_1_6C78(void);
/* 0x6CC0 */ void fn_1_6CC0(s16 index, s16 prio);
/* 0x6D64 */ void fn_1_6D64(s16 index, s16 memberNo, s16 bank);
/* 0x6DB0 */ void fn_1_6DB0(s16 index, s16 time, s16 dur, Vec *start, Vec *via, Vec *end);
/* 0x72D4 */ void SingPageStatSet(s16 value);
/* 0x72FC */ s16 SingPageStatGet(void);
/* 0x7334 */ void SingPageExec(OMOBJFUNC callback);
/* 0x73C8 */ void fn_1_73C8(void);
/* 0x7478 */ void fn_1_7478(s16 mode);
/* 0x774C */ void fn_1_774C(OMOBJ *obj);
/* 0x787C */ void fn_1_787C(s16 flag);
/* 0x78E0 */ void fn_1_78E0(OMOBJ *obj);
/* 0x79F0 */ void fn_1_79F0(void);
/* 0x7A9C */ void fn_1_7A9C(OMOBJ *obj);
/* 0x7B24 */ void fn_1_7B24(s16 motion, f32 time, u32 attr, s16 next);
/* 0x7BBC */ void fn_1_7BBC(s16 mode);
void fn_1_7C78(OMOBJ *obj);
/* 0x7EAC */ void fn_1_7EAC(s16 show);
/* 0x7F2C */ void fn_1_7F2C(Walker *walker, s16 stateNum, HuVecF *center, float radius);
/* 0x8454 */ void fn_1_8454(OMOBJ *obj);
/* 0x84D8 */ void fn_1_84D8(OMOBJ *obj);
/* 0x8780 */ void SingBgHide(s16 show);
/* 0x88E0 */ void fn_1_88E0(HU3D_MODEL *model, FxWork *p);
/* 0x8DC4 */ void fn_1_8DC4(void);
/* 0x8E30 */ void fn_1_8E30(HU3D_MODEL *model, Mtx *mtx);
void fn_1_91E4(void);
void SingPassSeMain(OMOBJ *obj);
/* 0x9568 */ void SingPassSeSet(s16 start);
/* 0x95CC */ void fn_1_95CC(void);
/* 0x95D0 */ void SingMenuProc(void);
/* 0x9728 */ void ObjectSetup(void);
/* 0x9DD8 */ void SingInit(void);
int _prolog(void);
/* 0x9F3C */ void _epilog(void);
void SingFadeSprInit(void);
void fn_1_A238(s16 mode);
void SingEndingInit(void);
void SingEndingMain(void);
void SingEndingExec(void);
/* 0xB46C */ void fn_1_B46C(OMOBJ *obj, s16 index, s16 b, s16 c, s16 d, s16 e);
/* 0xC2A8 */ s16 fn_1_C2A8(OMOBJ *obj, s16 mode);
void fn_1_C5E8(OMOBJ *obj);
/* 0xCB24 */ void fn_1_CB24(OMOBJ *obj);
/* 0xCBB8 */ void fn_1_CBB8(OMOBJ *obj);
/* 0xCCB0 */ void fn_1_CCB0(OMOBJ *obj);
/* 0xCD34 */ void fn_1_CD34(OMOBJ *obj);
/* 0xCDFC */ void fn_1_CDFC(OMOBJ *obj);
/* 0xCE64 */ void fn_1_CE64(OMOBJ *obj);
/* 0xCECC */ s16 fn_1_CECC(OMOBJ *obj, s16 mode);
void fn_1_CF8C(OMOBJ *obj);
/* 0xD284 */ void fn_1_D284(OMOBJ *obj);
void fn_1_D2BC(OMOBJ *obj);
void fn_1_D3BC(OMOBJ *obj);
void fn_1_D5C4(OMOBJ *obj);
void fn_1_D760(OMOBJ *obj);
void fn_1_D7DC(OMOBJ *obj);
/* 0xD880 */ s16 fn_1_D880(OMOBJ *obj, s16 mode);
void fn_1_D940(OMOBJ *obj);
/* 0xDCD8 */ void fn_1_DCD8(OMOBJ *obj);
void fn_1_DD10(OMOBJ *obj);
void fn_1_DE10(OMOBJ *obj);
void fn_1_DEE4(OMOBJ *obj);
void fn_1_E08C(OMOBJ *obj);
void fn_1_E314(OMOBJ *obj);
s16 fn_1_E390(OMOBJ *obj, s16 mode);
void fn_1_E448(OMOBJ *obj);
/* 0xE740 */ void fn_1_E740(OMOBJ *obj);
void fn_1_E778(OMOBJ *obj);
/* 0xE878 */ void fn_1_E878(OMOBJ *obj);
/* 0xEA80 */ void fn_1_EA80(OMOBJ *obj);
/* 0xEC28 */ void fn_1_EC28(OMOBJ *obj);
/* 0xEDD0 */ void fn_1_EDD0(OMOBJ *obj);
/* 0xEE74 */ s16 fn_1_EE74(OMOBJ *obj, s16 mode);
void fn_1_F314(OMOBJ *obj);
/* 0xF6D0 */ void fn_1_F6D0(OMOBJ *obj);
void fn_1_F708(OMOBJ *obj);
void fn_1_F87C(OMOBJ *obj);
void fn_1_FBA0(OMOBJ *obj);
/* 0xFD80 */ s16 fn_1_FD80(OMOBJ *obj, s16 mode);
void fn_1_10200(OMOBJ *obj);
/* 0x10584 */ void fn_1_10584(OMOBJ *obj);
void fn_1_105BC(OMOBJ *obj);
void fn_1_10660(OMOBJ *obj);
void fn_1_1090C(OMOBJ *obj);
/* 0x10A78 */ void fn_1_10A78(OMOBJ *obj);
/* 0x10BF8 */ void fn_1_10BF8(OMOBJ *obj);
void fn_1_10C60(OMOBJ *obj);
void fn_1_10EFC(OMOBJ *obj);
/* 0x11040 */ s16 fn_1_11040(OMOBJ *obj, s16 mode);
/* 0x11100 */ void fn_1_11100(OMOBJ *obj);
/* 0x111A8 */ void fn_1_111A8(OMOBJ *obj);
/* 0x11250 */ s16 fn_1_11250(OMOBJ *obj, s16 mode);
/* 0x11310 */ void fn_1_11310(OMOBJ *obj);
/* 0x113B8 */ void fn_1_113B8(OMOBJ *obj);
/* 0x11460 */ s16 fn_1_11460(OMOBJ *obj, s16 mode);
/* 0x11538 */ void fn_1_11538(OMOBJ *obj);
/* 0x115E0 */ void fn_1_115E0(OMOBJ *obj);
/* 0x11688 */ void fn_1_11688(OMOBJ *obj);
/* 0x11730 */ s16 fn_1_11730(OMOBJ *obj, s16 mode);
/* 0x117E8 */ void fn_1_117E8(OMOBJ *obj);
/* 0x1188C */ void fn_1_1188C(OMOBJ *obj);
void fn_1_11930(OMOBJ *obj);
/* 0x11C3C */ void fn_1_11C3C(OMOBJ *obj);
/* 0x11DE0 */ s16 fn_1_11DE0(s16 type);
/* 0x11E98 */ s16 SingOpen(void);
/* 0x11FF4 */ s16 SingGreeting(void);
/* 0x121E8 */ s16 SingAskPlay(void);
s16 fn_1_123D8(void);
s16 SingModeSelect(s16 back);
/* 0x12CE8 */ s16 fn_1_12CE8(s16 no);
s16 fn_1_13050(s16 player);
s16 fn_1_13500(s16 a0, s16 a1);
s16 fn_1_13904(s16 a0);
void fn_1_13CE4(void);
void fn_1_13D50(void);
/* 0x13E28 */ s16 fn_1_13E28(s16 mode);
/* 0x14E88 */ s16 SingRecordSelectDuel1(s16 mode);
s16 SingRecordSelectDuel2(s16 mode);
s16 SingRecordSelectSolo(s16 mode);
/* 0x1625C */ void fn_1_1625C(void);
s32 fn_1_16260(void);
/* 0x163A4 */ s16 fn_1_163A4(s16 dir);
/* 0x16508 */ s16 fn_1_16508(void);
void fn_1_1656C(void);
s16 SingRankTop(s16 cont);
s32 fn_1_16CAC(void);
s16 fn_1_16D30(void);
s16 fn_1_17358(void);
/* 0x173AC */ s16 SingRankList(s16 back);
s16 SingCourseSelect(s16 mode);
s16 SingStartAsk(void);
s16 SingClose(void);
s16 SingResult(s16 back);
s32 SingNewRecord(s16 a0);
s16 SingRankSlotGet(s16 mode);
s16 fn_1_1A1D4(s16 a0);
/* 0x1A580 */ s16 SingRankUp(s16 a0, s16 a1);
s16 SingEndingCheck(void);
s16 SingAgainAsk(void);
/* 0x1AF44 */ s16 SingMenuMain(void);
/* 0x1C974 */ void SingConfettiHook(HU3D_MODEL *model, FxWork *work);
/* 0x1D320 */ void SingStarHook(HU3D_MODEL *model, FxWork *work);
void SingEffectShow(s16 show);
void SingEffectInit(void);
void fn_1_1DB74(s16 grp, s16 no, s16 digits, s16 val, s16 x, s16 y, s16 w, s16 center);
void fn_1_1E188(s16 grp, s16 no, s16 digits, s16 val);
HUWINID SingWinCreate(s16 w, s16 h, s16 pri);
void fn_1_1E490(HUWINID winId, s16 flag);
void fn_1_1E4F4(HUWINID win, u32 mess, s16 dark, s16 center);
void fn_1_1E5E0(HUWINID win, u32 mess, s16 dark, s16 center);
void fn_1_1E648(HUWINID winId, u32 mess, s16 flag);
/* 0x1E724 */ void fn_1_1E724(HUWINID obj);
/* 0x1E75C */ void fn_1_1E75C(s16 charNo);
/* 0x1EC3C */ void fn_1_1EC3C(s16 show);
void fn_1_1ECEC(void);
void fn_1_1EE88(void);
void fn_1_1F4D4(s16 show, s16 no);
/* 0x1F840 */ void fn_1_1F840(s16 a0);
/* 0x1F8B0 */ void fn_1_1F8B0(s16 show, s16 time, s16 dur, s16 no);
/* 0x20500 */ void fn_1_20500(s16 show);
void fn_1_205D8(s16 a0, s16 a1, s16 a2);
/* 0x20A64 */ void fn_1_20A64(void);
/* 0x20F50 */ void fn_1_20F50(s16 show, s16 time, s16 dur);
/* 0x218F4 */ void fn_1_218F4(void);
/* 0x2206C */ void fn_1_2206C(void);
/* 0x224E8 */ void fn_1_224E8(s16 show, s16 time);
/* 0x22940 */ void fn_1_22940(void);
/* 0x22E68 */ void fn_1_22E68(s16 show, s16 time, s16 dur);
void fn_1_238C8(void);
/* 0x23D74 */ void fn_1_23D74(s16 show, s16 time, s16 dur);
/* 0x245F4 */ void fn_1_245F4(void);
/* 0x24B1C */ void fn_1_24B1C(s16 show, s16 time);
/* 0x24DA4 */ void fn_1_24DA4(void);
/* 0x24DA8 */ void fn_1_24DA8(void);
/* 0x24DAC */ void fn_1_24DAC(void);
void fn_1_25424(void);
void fn_1_258BC(void);
void fn_1_261C4(s16 show, s16 mode);
/* 0x26414 */ void fn_1_26414(s16 show, s16 time, s16 dur, s16 mode);
void fn_1_26FD8(void);
void fn_1_27204(void);
void fn_1_27458(s16 a0);
void fn_1_275E4(void);
void fn_1_2780C(void);
void fn_1_27F20(s16 show);
/* 0x282D8 */ void fn_1_282D8(s16 show, s16 time, s16 dur);
/* 0x28D1C */ void fn_1_28D1C(s16 show, s16 player);
/* 0x29108 */ void fn_1_29108(s16 show, s16 time, s16 dur, s16 sel);
/* 0x29708 */ void fn_1_29708(s16 showList);
/* 0x29C68 */ void fn_1_29C68(s16 show);
void fn_1_2A0F8(s16 show, s16 time, s16 dur);
/* 0x2A51C */ void fn_1_2A51C(void);
/* 0x2AF84 */ void fn_1_2AF84(void);
/* 0x2B008 */ void fn_1_2B008(s16 grpId, s16 sprNo, u8 *mess, s16 grpId2, s16 sprNo2, u8 *mess2, s16 flag, s16 ofsY);
/* 0x2B5E8 */ void fn_1_2B5E8(void);
void fn_1_2B838(void);
void fn_1_2B958(void);
void fn_1_2C15C(void);
/* 0x2CCE4 */ f32 fn_1_2CCE4(f32 p0, f32 p1, f32 p2, f32 t);
/* 0x2CD40 */ f32 SingAverage(f32 a, f32 b, s16 n);
/* 0x2CDC8 */ f32 SingLerp(f32 start, f32 end, f32 time, f32 duration);
/* 0x2CE0C */ f32 SingEaseOut(f32 f1, f32 f2, f32 f3, f32 f4);
/* 0x2CEF4 */ float fn_1_2CEF4(float start, float end, float time, float maxTime);
/* 0x2CFD0 */ float fn_1_2CFD0(float start, float end, float time, float maxTime);
/* 0x2D0AC */ f32 SingEaseIn(f32 f1, f32 f2, f32 f3, f32 f4);
/* 0x2D1A4 */ void fn_1_2D1A4(s16 *list, s16 num);
/* 0x2D2A0 */ void SingModelMoveLine(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration);
/* 0x2D594 */ void SingModelMoveCurve(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration);
/* 0x2D960 */ void SingModelTurn(HU3D_MODELID model, f32 rotY);
/* 0x2DAA4 */ void SingModelMoveLineTurn(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration, f32 rotY);
/* 0x2DEC4 */ void SingModelMoveCurveTurn(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration, f32 rotY);
/* 0x2E3CC */ void fn_1_2E3CC(s16 win);
/* 0x2E434 */ void fn_1_2E434(s16 win);
/* 0x2E49C */ void fn_1_2E49C(s16 win);
/* 0x2E524 */ s16 fn_1_2E524(s16 win, s16 attr, s16 choices);
/* 0x2E5D4 */ void fn_1_2E5D4(s16 win, u32 mess, s16 speed, s16 flag);
/* 0x2E6A0 */ void fn_1_2E6A0(s16 win, u32 mess, s16 insert);
/* 0x2E708 */ void fn_1_2E708(s16 mode, s16 pad);
/* 0x2E898 */ void fn_1_2E898(s16 prio);
/* 0x2E8FC */ void fn_1_2E8FC(s16 win, s16 x, s16 y, s16 w, s16 h);
/* 0x2E978 */ void SingMesWinInit(s16 prio);
/* 0x2EB30 */ void SingHelpWinSet(u32 mess, s16 align);
/* 0x2EC08 */ void SingHelpWinClose(void);
/* 0x2EC9C */ void fn_1_2EC9C(s16 win);
/* 0x2EDDC */ void SingMesWinClose(void);
/* 0x2EEA4 */ void SingMesKeyWait(void);
/* 0x2EF50 */ s16 SingMesChoiceGet(s16 noCancel, s16 dflt);
/* 0x2F018 */ void SingMesShow(s16 win, u32 mess, s16 speed, s16 align);
/* 0x2F21C */ void SingMesInsert(s16 win, u32 mess, s16 insert);
/* 0x2F3E4 */ void SingScreenMtxSet(void);
/* 0x2F56C */ void SingScreenPosGet(Vec *in, Vec *out);
/* 0x2F680 */ void SingParticleDraw(HU3D_MODEL *model, Mtx *mtx);
/* 0x300F0 */ s16 SingParticleCreate(ANIMDATA *anim, s16 maxCnt, HU3D_PARTICLE_HOOK hook, u8 type);
/* 0x3073C */ void fn_1_3073C(void);
/* 0x30794 */ void fn_1_30794(s16 arg);
/* 0x3081C */ s32 fn_1_3081C(f32 f1);

/* 0x30878 */ void __save_fpr(void);
/* 0x308C4 */ void _savevr(void);
/* 0x30928 */ void __restore_fpr(void);
/* 0x30974 */ void __save_gpr(void);
/* 0x309C0 */ void __restore_gpr(void);
/* 0x30A0C */ void _restorevr(void);
/* 0x30A70 */ s32 fn_1_30A70(s32 a0, s32 a1, s32 a2, s32 a3);
/* 0x30B5C */ s32 fn_1_30B5C(s32 a0, s32 a1, s32 a2, s32 a3);
/* 0x30C94 */ s32 fn_1_30C94(s32 a0, s32 a1, s32 a2, s32 a3);
/* 0x30D78 */ s32 fn_1_30D78(s32 a0, s32 a1, s32 a2, s32 a3);
/* 0x30E84 */ s32 fn_1_30E84(s32 a0, s32 a1, s32 a2);
/* 0x30EA8 */ s32 fn_1_30EA8(s32 a0, s32 a1, s32 a2);
/* 0x30ECC */ s32 fn_1_30ECC(s32 a0, s32 a1, s32 a2);
/* 0x30EF4 */ f32 fn_1_30EF4(s32 a0, s32 a1);
/* 0x30FA4 */ f32 fn_1_30FA4(s32 a0, s32 a1);
/* 0x31040 */ f32 fn_1_31040(s32 a0, s32 a1);
/* 0x310F4 */ f32 fn_1_310F4(s32 a0, s32 a1);
/* 0x31194 */ s32 fn_1_31194(f32 f1);

#endif
