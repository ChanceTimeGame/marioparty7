#ifndef _REL_MDMIC7DLL_H
#define _REL_MDMIC7DLL_H

#include "game/armem.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/hu3d.h"
#include "game/wipe.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/mgdata.h"
#include "game/saveload.h"

void GXSetTevIndWarp(GXTevStageID tev_stage, GXIndTexStageID ind_stage, GXBool signed_offset, GXBool replace_mode, GXIndTexMtxID matrix_sel);

/* Sprite group position, with the group's horizontal scale in the third slot. */
typedef struct MdmicSprXform_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 scale;
} MDMIC_SPRXFORM; /* size 0xC */

/* Mode settings (DlxSetting); field names follow the mdparty7dll twin, modeNo picks the data dir here. */
typedef struct MdmicSetting_s {
    /* 0x00 */ s8 modeNo;
    /* 0x01 */ s8 mode; /* 2 = 8 player teams */
    /* 0x02 */ s8 turnChoice;
    /* 0x03 */ s8 mgPack;
    /* 0x04 */ s8 bonusStar;
    /* 0x05 */ s8 unk5;
    /* 0x06 */ s8 unk6;
    /* 0x07 */ s8 unk7;
} MDMIC_SETTING; /* size 8 */

/* Per-slot character walker record (only the model id is mapped so far). */
typedef struct {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ s16 mtn[4]; /* motions: 0 stand, 1 to 3 the others of the owner */
    /* 0x0C */ s16 state; /* 0 pick the next state, 1 wait, 2 walk, 3 turn */
    /* 0x0E */ s16 subState;
    /* 0x10 */ s16 timer;
    /* 0x12 */ s16 side; /* walker 4: crossing direction */
    /* 0x14 */ u8 unk14[0x1C - 0x14];
    /* 0x1C */ f32 motStart; /* yaw range eased by state 3 */
    /* 0x20 */ f32 motEnd;
    /* 0x24 */ u8 unk24[0x2C - 0x24];
    /* 0x2C */ HuVecF pathA; /* walk endpoints of state 2 */
    /* 0x38 */ HuVecF pathB;
    /* 0x44 */ u8 unk44[0x5C - 0x44];
} MDMIC_WALKER; /* size 0x5C */

/* One entry of the sprite offset registry (DlxSprOfs). DlxSprOfsMain adds x/y to the position of the source
 * group every frame; member == -1 moves the whole group (same registry as mdparty7dll). */
typedef struct MdmicSprOfs_s {
    /* 0x00 */ s16 active; /* nonzero when the slot is in use */
    /* 0x02 */ s16 src; /* group whose position is the home of this entry */
    /* 0x04 */ s16 grp; /* sprite group id */
    /* 0x06 */ s16 member; /* member index, -1 for the whole group */
    /* 0x08 */ f32 x; /* offset added to the group x */
    /* 0x0C */ f32 y; /* offset added to the group y */
} MDMIC_SPROFS; /* size 0x10 */

/* Shadow camera vectors, 0x24 bytes; a constant copied to the stack by DlxShadowInit. */
typedef struct MdmicShadow_s {
    /* 0x00 */ HuVecF camPos;
    /* 0x0C */ HuVecF camUp;
    /* 0x18 */ HuVecF camTarget;
} MDMIC_SHADOW; /* size 0x24 */

/* One player slot (DlxPlayer, 8 slots); DlxPlayerLoad fills the player fields of entries 0-3 and counts in unk8. */
typedef struct MdmicPlayer_s {
    /* 0x00 */ s8 slot; /* slot index */
    /* 0x01 */ s8 team;
    /* 0x02 */ s8 comF;
    /* 0x03 */ s8 comDif;
    /* 0x04 */ s8 padNo;
    /* 0x05 */ s8 charNo;
    /* 0x06 */ s8 handicap;
    /* 0x07 */ s8 order; /* index copy of the slot */
    /* 0x08 */ s8 unk8; /* controllers of the team, 0 to 2 */
    /* 0x09 */ s8 unk9;
} MDMIC_PLAYER; /* size 0xA */

/* Dialog window state (DlxMesWin), built by DlxMesWinInit. Window 0 is the message window of DlxHelpWinSet,
 * windows 1 and 2 are the extended frames of DlxMesShow (same block as mdparty7dll DlxMesWin). */
typedef struct MdmicWinWork_s {
    /* 0x00 */ HUWINID ids[3];
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 msgWin; /* window opened by DlxHelpWinSet, -1 when none */
    /* 0x0A */ s16 curWin; /* window opened by DlxMesShow, -1 when none */
    /* 0x0C */ u32 msgMess; /* message last set by DlxHelpWinSet */
    /* 0x10 */ u32 curMess; /* message last set by DlxMesShow */
    /* 0x14 */ s32 unk14[4];
    /* 0x24 */ u8 unk24[0x54 - 0x24];
    /* 0x54 */ s16 padFlag; /* 1 when no human player takes part (windows get COM keys) */
    /* 0x56 */ s16 unk56;
} MDMIC_WINWORK; /* size 0x58 */

typedef struct {
    /* 0x00 */ u8 on;
    /* 0x01 */ u8 unk1[3];
    /* 0x04 */ float pos[3];
    /* 0x10 */ float vel[3];
    /* 0x1C */ float scale[3];
    /* 0x28 */ u8 color[4];
    /* 0x2C */ float unk2C[4][2];
    /* 0x4C */ s16 time;
    /* 0x4E */ s16 dur;
    /* 0x50 */ u8 unk50[0x44];
} MDMIC_FXENT;

typedef struct {
    /* 0x00 */ s16 cnt;
    /* 0x02 */ u16 attr; /* 0x10 refresh camera, 0x20 no dst alpha, 8 z write off, 4 unused, 1/2 blend mode */
    /* 0x04 */ u16 type; /* 1 = larger display list (needs the screen copy texture) */
    /* 0x06 */ u8 pad6[2];
    /* 0x08 */ ANIMDATA *anim;
    /* 0x0C */ HU3D_PARTICLE_HOOK hook;
    /* 0x10 */ MDMIC_FXENT *ent;
    /* 0x14 */ float *buf14; /* work buffer, maxCnt * 0x30 bytes */
    /* 0x18 */ float *buf18; /* quad corner table, 8 floats per particle */
    /* 0x1C */ float *buf1C; /* second corner table */
    /* 0x20 */ void *dl; /* display list */
    /* 0x24 */ u32 dlSize;
    /* 0x28 */ float corners[12]; /* copy of DlxQuadPos */
    /* 0x58 */ s16 state;
    /* 0x5A */ s16 variant;
    /* 0x5C */ s16 time;
    /* 0x5E */ s16 dur;
} MDMIC_FXP;

/* One sprite of the menu: which group member it is and how to create it. */
typedef struct MdmicSprEntry_s {
    /* 0x0 */ s8 grp;
    /* 0x1 */ s8 member;
    /* 0x2 */ s8 anim;
    /* 0x3 */ s8 prio;
    /* 0x4 */ s8 bank;
} MDMIC_SPRENTRY; /* size 5 */

/* ---- main.c ---- */
/* 0x0 */ void DlxCharSePlay(s16 arg1);
/* 0x9C */ void DlxDataDirLoad(s32 arg1);
/* 0x114 */ void DlxOvlDataReadProc(void);
/* 0x214 */ void DlxOvlDataReadStart(void);
/* 0x290 */ void DlxDataFree(void);
/* 0x344 */ void DlxOvlDataReadWait(void);
/* 0x37C */ void DlxUnlockInit(void);
/* 0x448 */ void fn_1_448(void);
/* 0x44C */ void DlxPlayerLoad(void);
/* 0x648 */ void DlxWorkInit(void);
/* 0x9FC */ void DlxPlayerStore(void);
/* 0xC94 */ void DlxCameraInit(void);
/* 0xCB8 */ void DlxLightInit(void);
/* 0xD4C */ void DlxShadowInit(void);
/* 0xDF0 */ void DlxSprGrpInfoGet(s16 arg1, MDMIC_SPRXFORM *arg2, s16 *arg3);
/* 0xE64 */ void DlxSprOfsSet(s16 arg1, s16 arg2, s16 arg3, f32 farg1, f32 farg2);
/* 0xF3C */ void DlxSprOfsReset(s16 arg1, s16 arg2);
/* 0xFB8 */ void DlxSprOfsClear(void);
/* 0x1000 */ void DlxSprOfsMain(OMOBJ *obj);
/* 0x1130 */ void DlxSprOfsInit(OMOBJ *obj);
/* 0x1184 */ void DlxSprInit(void);
/* 0x1548 */ void DlxTitleFade(OMOBJ *obj);
/* 0x1630 */ void DlxTitleShow(s16 arg1);
/* 0x1704 */ void DlxModeNameFade(OMOBJ *obj);
/* 0x1870 */ void DlxModeNameShow(s16 arg1);
/* 0x19B0 */ void DlxArrowShow(u8 arg1, s16 arg2, f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x1C0C */ void DlxArrowHide(void);
/* 0x1C7C */ void DlxArrowPush(void);
/* 0x1E14 */ void DlxArrowScaleSet(f32 farg1);
/* 0x1E64 */ void DlxArrowMain(void);
/* 0x1F28 */ void DlxArrowInit(void);
/* 0x1FAC */ void fn_1_1FAC(void);
/* 0x20CC */ void fn_1_20CC(s16 arg1);
/* 0x2220 */ void fn_1_2220(MDMIC_PLAYER *player, s8 showA, s8 showB, s8 state);
/* 0x2590 */ void fn_1_2590(MDMIC_PLAYER *rec);
/* 0x26E4 */ void fn_1_26E4(MDMIC_PLAYER *rec);
/* 0x2788 */ void fn_1_2788(MDMIC_PLAYER *rec, s8 arg2);
/* 0x2864 */ void fn_1_2864(void);
/* 0x2DA8 */ void fn_1_2DA8(void);
/* 0x2E1C */ void DlxModeCursorMain(void);
/* 0x32D8 */ void fn_1_32D8(s16 idx, s16 unused, s8 enable);
/* 0x3388 */ void DlxSubHelpWinInit(void);
/* 0x34B8 */ void DlxSubHelpWinShow(s16 arg1, u32 arg2);
/* 0x355C */ void fn_1_355C(void);
/* 0x3B78 */ void fn_1_3B78(OMOBJ *obj);
/* 0x3C80 */ void fn_1_3C80(s16 idx, f32 *posScale, s16 attrMode);
/* 0x3D6C */ void fn_1_3D6C(s16 idx, s16 member1, s16 member2);
/* 0x3E2C */ void fn_1_3E2C(s16 grpIdx, s16 sprNo, f32 posX, f32 posY, f32 scale, s16 altIdx);
/* 0x3FD0 */ void fn_1_3FD0(s16 grpIdx, s16 sprNo);
/* 0x406C */ void fn_1_406C(void);
/* 0x40B4 */ void fn_1_40B4(s16 grpIdx, s16 prio);
/* 0x4158 */ void fn_1_4158(s16 arg1, s16 arg2, s16 arg3);
/* 0x41A4 */ void fn_1_41A4(s16 grpIdx, s16 cur, s16 end, HuVecF *from, HuVecF *mid, HuVecF *to);
/* 0x46C8 */ void DlxPageStatSet(s16 arg1);
/* 0x46F0 */ s16 DlxPageReadyCheck(void);
/* 0x4728 */ void DlxPageExec(OMOBJFUNC func);
/* 0x47BC */ void DlxObjInit(void);
/* 0x486C */ void DlxStageSet(s16 mode);
/* 0x4AD0 */ void DlxStageInit(OMOBJ *obj);
/* 0x4D18 */ void DlxGuideShow(s16 arg1);
/* 0x4D7C */ void fn_1_4D7C(OMOBJ *obj);
/* 0x4E84 */ void DlxGuideWalk(void);
/* 0x4F28 */ void fn_1_4F28(OMOBJ *obj);
/* 0x4FB0 */ void fn_1_4FB0(s16 motion, f32 time, u32 attr, s16 next);
/* 0x5048 */ void DlxGuideTalk(s16 mode);
/* 0x5104 */ void DlxGuideInit(OMOBJ *obj);
/* 0x5330 */ void DlxWalkerShow(s16 mode);
/* 0x53D8 */ void fn_1_53D8(MDMIC_WALKER *walker, s16 stateNum, HuVecF *center, float radius);
/* 0x59EC */ void DlxWalkerMain(OMOBJ *obj);
/* 0x5E1C */ void DlxWalkerInit(OMOBJ *obj);
/* 0x63B0 */ void DlxWarpExec(s16 mode);
/* 0x662C */ void DlxWarpHook(HU3D_MODEL *model, MDMIC_FXP *p);
/* 0x6B10 */ void fn_1_6B10(void);
/* 0x6B7C */ void fn_1_6B7C(HU3D_MODEL *model, Mtx *mtx);
/* 0x6F30 */ void DlxWarpInit(void);
/* 0x7048 */ void DlxClose(void);
/* 0x7140 */ void fn_1_7140(void);
/* 0x7144 */ void DlxMenuProc(void);
/* 0x7454 */ void DlxInit(void);
/* 0x7C74 */ void ObjectSetup(void);
/* 0x7E48 */ void fn_1_7E48(OMOBJ *obj, s16 a2, s16 a3, s16 a4, s16 a5, s16 a6);
/* 0x8C8C */ s16 fn_1_8C8C(OMOBJ *obj, s16 mode);
/* 0x9804 */ void fn_1_9804(OMOBJ *obj);
/* 0xA524 */ void fn_1_A524(OMOBJ *obj);
/* 0xA5B8 */ void fn_1_A5B8(OMOBJ *obj);
/* 0xA65C */ void fn_1_A65C(OMOBJ *obj);
/* 0xA760 */ void fn_1_A760(OMOBJ *obj);
/* 0xAA3C */ void fn_1_AA3C(OMOBJ *obj);
/* 0xAAC0 */ void fn_1_AAC0(OMOBJ *obj);
/* 0xAB28 */ s16 fn_1_AB28(OMOBJ *obj, s16 mode);
/* 0xBFB8 */ void fn_1_BFB8(OMOBJ *obj);
/* 0xC274 */ void fn_1_C274(OMOBJ *obj);
/* 0xC2AC */ void fn_1_C2AC(OMOBJ *obj);
/* 0xC350 */ void fn_1_C350(OMOBJ *obj);
/* 0xC4D4 */ void fn_1_C4D4(OMOBJ *obj);
/* 0xC59C */ void fn_1_C59C(OMOBJ *obj);
/* 0xC604 */ void fn_1_C604(OMOBJ *obj);
/* 0xC748 */ s16 fn_1_C748(OMOBJ *obj, s16 mode);
/* 0xC9F8 */ void fn_1_C9F8(OMOBJ *obj);
/* 0xCA60 */ void fn_1_CA60(OMOBJ *obj);
/* 0xCBA4 */ void fn_1_CBA4(OMOBJ *obj);
/* 0xCC0C */ s32 fn_1_CC0C(OMOBJ *obj, s16 mode);
/* 0xF2F0 */ void fn_1_F2F0(OMOBJ *obj);
/* 0xF464 */ void fn_1_F464(OMOBJ *obj);
/* 0xFD58 */ void fn_1_FD58(void);
/* 0xFDD4 */ s16 fn_1_FDD4(void);
/* 0xFEC0 */ s16 fn_1_FEC0(void);
/* 0xFFA0 */ void fn_1_FFA0(s8 *slot, s8 val);
/* 0x10048 */ s16 fn_1_10048(OMOBJ *obj, s16 mode);
/* 0x123B4 */ void fn_1_123B4(MDMIC_PLAYER *player, s8 mode);
/* 0x13464 */ s16 fn_1_13464(s8 pad, MDMIC_SETTING *rules);
/* 0x13648 */ void fn_1_13648(OMOBJ *obj);
/* 0x1379C */ void fn_1_1379C(OMOBJ *obj);
/* 0x138E8 */ void fn_1_138E8(OMOBJ *obj);
/* 0x13A2C */ void fn_1_13A2C(OMOBJ *obj);
/* 0x13A94 */ void fn_1_13A94(MDMIC_PLAYER *player);
/* 0x13B30 */ void fn_1_13B30(OMOBJ *obj);
/* 0x146E8 */ void fn_1_146E8(OMOBJ *obj);
/* 0x14C3C */ void fn_1_14C3C(OMOBJ *obj);
/* 0x14DCC */ void fn_1_14DCC(OMOBJ *obj);
/* 0x14E20 */ void fn_1_14E20(OMOBJ *obj);
/* 0x14F34 */ void fn_1_14F34(OMOBJ *obj);
/* 0x1578C */ void fn_1_1578C(OMOBJ *obj);
/* 0x15CA4 */ void fn_1_15CA4(OMOBJ *obj);
/* 0x15DFC */ void fn_1_15DFC(OMOBJ *obj);
/* 0x16028 */ void fn_1_16028(s16 type);
/* 0x160E0 */ s16 DlxOpen(void);
/* 0x161FC */ void fn_1_161FC(void);
/* 0x16444 */ s16 DlxGreeting(void);
/* 0x1684C */ s16 DlxPadNumSelect(s16 step);
/* 0x16D68 */ s16 DlxCharRandomSelect(void);
/* 0x195B4 */ s16 DlxCharSelectHuman(s16 step);
/* 0x19BB4 */ s16 DlxCharSelectCom(s16 step);
/* 0x1A1E0 */ s16 DlxCharSelect(s16 step);
/* 0x1A510 */ s16 DlxModeSelect(s16 step);
/* 0x1AB38 */ s16 DlxStartAsk(s16 back);
/* 0x1B474 */ s16 DlxGameWarp(s16 step);
/* 0x1B6E0 */ s16 DlxMenuMain(void);
/* 0x1BD30 */ f32 DlxBezier(f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x1BD8C */ f32 DlxAverage(f32 farg1, f32 farg2, s16 arg1);
/* 0x1BE14 */ f32 DlxLerp(f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x1BE58 */ f32 DlxEaseOut(f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x1BF40 */ f32 fn_1_1BF40(f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x1C01C */ f32 fn_1_1C01C(f32 start, f32 end, f32 time, f32 duration);
/* 0x1C0F8 */ f32 DlxEaseIn(f32 start, f32 end, f32 time, f32 duration);
/* 0x1C1F0 */ void fn_1_1C1F0(s16 *list, s16 num);
/* 0x1C2EC */ void DlxModelMoveLine(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration);
/* 0x1C5E0 */ void DlxModelMoveCurve(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration);
/* 0x1C9AC */ void DlxModelTurn(HU3D_MODELID model, float rotY);
/* 0x1CAF0 */ void DlxModelMoveLineTurn(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration, float rotY);
/* 0x1CF10 */ void DlxModelMoveCurveTurn(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration, float rotY);
/* 0x1D418 */ void fn_1_1D418(s16 arg1);
/* 0x1D480 */ void fn_1_1D480(s16 arg1);
/* 0x1D4E8 */ void fn_1_1D4E8(s16 win);
/* 0x1D570 */ s16 fn_1_1D570(s16 win, s16 attr, s16 choices);
/* 0x1D620 */ void fn_1_1D620(s16 win, u32 mess, s16 speed, s16 flag);
/* 0x1D6EC */ void fn_1_1D6EC(s16 arg1, u32 arg2, s16 arg3);
/* 0x1D754 */ void fn_1_1D754(s16 mode, s16 pad);
/* 0x1D8E4 */ void fn_1_1D8E4(s16 arg1);
/* 0x1D948 */ void fn_1_1D948(s16 arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5);
/* 0x1D9C4 */ void DlxMesWinInit(s16 prio);
/* 0x1DB7C */ void DlxHelpWinSet(u32 mess, s16 align);
/* 0x1DC54 */ void DlxHelpWinClose(void);
/* 0x1DCE8 */ void fn_1_1DCE8(s16 win);
/* 0x1DE28 */ void DlxMesWinClose(void);
/* 0x1DEF0 */ void DlxMesKeyWait(void);
/* 0x1DF9C */ s16 DlxMesChoiceGet(s16 noCancel, s16 dflt);
/* 0x1E064 */ void DlxMesShow(s16 win, u32 mess, s16 speed, s16 align);
/* 0x1E268 */ void DlxMesInsert(s16 win, u32 mess, s16 insert);
/* 0x1E430 */ void DlxScreenMtxSet(void);
/* 0x1E5B8 */ void DlxScreenPosGet(Vec *in, Vec *out);
/* 0x1E6CC */ void DlxParticleDraw(HU3D_MODEL *model, Mtx *mtx);
/* 0x1F13C */ s16 DlxParticleCreate(ANIMDATA *anim, s16 maxCnt, HU3D_PARTICLE_HOOK hook, u8 type);
/* 0x1F788 */ void fn_1_1F788(void);
/* 0x1F7E0 */ void fn_1_1F7E0(s16 arg);

#endif
