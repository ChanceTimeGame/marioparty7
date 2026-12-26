#ifndef MGFREEDLL_H
#define MGFREEDLL_H

#include "dolphin.h"
#include "game/audio.h"
#include "game/esprite.h"
#include "game/gamework.h"
#include "game/mgdata.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mic.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"
#include "game/window.h"

/* One player in MGFREE_WORK. */
typedef struct MgfreePlayer_s {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 charNo;
    /* 0x04 */ s16 padNo;
    /* 0x06 */ s16 dif;
    /* 0x08 */ s16 iscom;
    /* 0x0A */ u8 unk0A[0x14 - 0x0A];
} MGFREE_PLAYER; /* size 0x14 */

/* Work block at bss_64. The setup menu part (grpId to menuGrpF) is shared with mgkachidll's work. */
typedef struct MgfreeWork_s {
    /* 0x00 */ MGFREE_PLAYER player[8]; /* 4 in the normal mode */
    /* 0xA0 */ u8 unkA0[0xB8 - 0xA0];
    /* 0xB8 */ HUSPR_GROUPID grpId; /* setup menu sprites, else -1 */
    /* 0xBA */ u8 unkBA[0xD4 - 0xBA];
    /* 0xD4 */ f32 teamScale; /* pulsing scale of sprite 10 */
    /* 0xD8 */ f32 nameScale[4]; /* sprites 0x17 + n, eased back to 1 */
    /* 0xE8 */ f32 arrowScale[2]; /* sprites 7 and 8, eased back to 1 */
    /* 0xF0 */ u8 teamScaleDownF : 1; /* bit 7 */
    /* 0xF0 */ u8 unkF0_6 : 1;
    /* 0xF0 */ u8 menuGrpF : 1; /* bit 5: grpId is alive */
    /* 0xF0 */ u8 unkF0_4 : 5;
    /* 0xF1 */ u8 unkF1[0x100 - 0xF1];
    /* 0x100 */ HUWINID winId; /* setup menu window */
    /* 0x102 */ u8 unk102[2];
} MGFREE_WORK; /* size 0x104 */

/* One minigame in a menu list. */
typedef struct MgfreeEntry_s {
    /* 0x00 */ s16 mgNo; /* index in the minigame table, -1 = empty slot */
    /* 0x02 */ s16 openF; /* unlocked: show the name */
    /* 0x04 */ s16 micF; /* 1 = needs the microphone */
} MGFREE_ENTRY; /* size 0x6 */

/* A copy of one GwPlayerConf slot, with its player number. */
typedef struct MgfreeSlot_s {
    /* 0x00 */ s16 playerNo;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 iscom;
    /* 0x06 */ s16 dif;
    /* 0x08 */ s16 charNo;
    /* 0x0A */ s16 padNo;
} MGFREE_SLOT; /* size 0xC */

#define MGFREE_CATEGORY_MAX 10
#define MGFREE_ENTRY_MAX 32
#define MGFREE_VIEW_MAX 8 /* entries on screen: 4 rows of 2 */

int sprintf(char *buf, const char *fmt, ...);

/* mgfreedll: MP7 minigame free-play menu REL (MINIGAME FREE PLAY). Object work structs are not
 * established yet. */

/* Function prototypes in address order. */
void ObjectSetup(void);
void fn_1_F14(s32 slot);
void fn_1_FA0(void);
void EspSlotOn(s32 slot); /* 0x10AC 88 */
void EspSlotOff(s32 slot); /* 0x1104 88 */
void fn_1_115C(s32 slot);
void fn_1_11E8(void);
void CameraPresetA(void); /* 0x12EC 44 */
void CameraPresetB(void); /* 0x1318 44 */
void fn_1_1344(void);
void fn_1_1504(void);
void fn_1_1824(void);
void EspListShow(void);
void MenuExitStart(OMOBJ *obj); /* 0x1A40 88 */
void WipeReturnIfDone(OMOBJ *obj); /* 0x1A98 56 */
void fn_1_1AD0(void);
void fn_1_1BFC(void);
s32 fn_1_2564(void);
void EspSlotsOff(void); /* 0x2DF0 84 */
void fn_1_2E44(void);
void fn_1_2F9C(void);
s16 fn_1_3144(void);
s16 fn_1_35C4(void);
void fn_1_43A0(void);
void MgInstDispSetWipe(BOOL flag);
void fn_1_45A4(s32 motNo, f32 shiftTime, u32 attr);
s16 fn_1_4648(u16 ovl);
void fn_1_46F0(void);
void MenuTexLayerHook(s16 layerNo); /* 0x54A0 76 */
void fn_1_54EC(s16 x, s16 y, s32 wd, s32 ht, GXTexFmt fmt, void *dest);
void fn_1_556C(void);
void EspPromptOff(void); /* 0x5618 44 */
s16 fn_1_5644(void);
s16 fn_1_5830(void);
s16 fn_1_5A10(void);
void fn_1_5BF0(void);
void ChoiceShow2A(void);
void ChoiceHide2A(void);
void ChoiceShow2B(void);
void ChoiceHide2B(void);
void ChoiceShow3(void);
void ChoiceHide3(void);
void fn_1_6358(void);
void fn_1_6620(OMOBJ *obj);
s16 fn_1_6914(void);
BOOL fn_1_70D8(s16 pairNo);
BOOL fn_1_7214(s16 slotNo);
void fn_1_72A8(s16 orderNo, f32 x);
void fn_1_7D48(void);
void ThpPreviewClose(void);
void fn_1_8244(OMOBJ *obj);
void fn_1_8428(void);
void MenuTexFree(void); /* 0x84D8 44 */
void MenuTexCopyHook(s16 layerNo);
void fn_1_856C(s16 mode);
void fn_1_89B0(void);
void fn_1_8B64(void);
void WinAttrSet(u32 attr); /* 0x8D0C 52 */
void WinAttrReset(u32 attr); /* 0x8D40 52 */
void WinMesSet(u32 messNum); /* 0x8D74 52 */
void ConfirmWinOn(void); /* 0x8DA8 44 */
void ConfirmWinOff(void); /* 0x8DD4 44 */
void WinOpenIfChanged(void);
void WinCloseCurrent(void); /* 0x8E68 80 */
void WinWaitCurrent(void); /* 0x8EB8 64 */
s16 WinChoiceGet(s16 choiceNo); /* 0x8EF8 52 */
void WinInsertMesSet(u32 messNum, s16 insertMesNo); /* 0x8F2C 60 */
void MenuSleep120(void); /* 0x8F68 36 */
void fn_1_8F8C(void);
void WipeWait1(void); /* 0x9024 68 */
void WipeWait2(void); /* 0x9068 68 */
void CameraMoveWait(OMCAMERAVIEW *view, s32 frames, u32 cameraSelection); /* 0x90AC 96 */
void MenuMesShow(s32 mode); /* 0x910C 76 */
s16 MenuChoiceMesA(void); /* 0x9158 56 */
s16 MenuChoiceMesB(s32 mode);
void fn_1_920C(void);
void fn_1_93FC(void);
void fn_1_94E0(void);
void WinHideSet8(void);
u32 __cvt_fp2unsigned(f64 value); /* 0x95D0 92 */
s32 fn_1_9824(s32 a0, s32 a1, s32 a2, s32 a3);
s32 fn_1_9910(s32 a0, s32 a1, s32 a2, s32 a3);
s32 fn_1_9A48(s32 a0, s32 a1, s32 a2, s32 a3);
s32 fn_1_9B2C(s32 a0, s32 a1, s32 a2, s32 a3);
s64 fn_1_9C38(s64 value, s32 shift); /* 0x9C38 36 (runtime __shl2i shape) */
s64 fn_1_9C5C(s64 value, s32 shift); /* 0x9C5C 36 (runtime __shr2u shape) */
s64 fn_1_9C80(s64 value, s32 shift); /* 0x9C80 40 (runtime __shr2i shape) */
f32 fn_1_9CA8(s32 a0, s32 a1);
f32 fn_1_9D58(s32 a0, s32 a1);
f32 fn_1_9DF4(s32 a0, s32 a1);
f32 fn_1_9EA8(s32 a0, s32 a1);
s32 fn_1_9F48(f32 f0);

void MenuModelSetup(HU3D_MODELID *model, s32 dataNum, u32 attr, s16 cameraBit, s16 layerNo);

/* Globals used by more than one file. */
extern s32 lbl_1_data_3388;
extern HUWINID lbl_1_bss_AD8[6];
extern HUWINID lbl_1_bss_AE4[8];

#endif
