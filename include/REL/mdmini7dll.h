#ifndef _REL_MDMINI7DLL_H
#define _REL_MDMINI7DLL_H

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
typedef struct MdminiSprXform_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 scale;
} MDMINI_SPRXFORM; /* size 0xC */

/* Mode settings (MiniSetting); field names follow the mdparty7dll twin, modeNo picks the data dir here. */
typedef struct MdminiSetting_s {
    /* 0x00 */ s8 modeNo;
    /* 0x01 */ s8 mode; /* 2 = 8 player teams */
    /* 0x02 */ s8 turnChoice;
    /* 0x03 */ s8 mgPack;
    /* 0x04 */ s8 bonusStar;
    /* 0x05 */ s8 unk5;
    /* 0x06 */ s8 unk6;
    /* 0x07 */ s8 unk7;
} MDMINI_SETTING; /* size 8 */

/* Per-slot character walker record (only the model id is mapped so far). */
typedef struct {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ s16 mtnA; /* shape motion id copied from the owner mtnId[2] */
    /* 0x06 */ s16 mtnB; /* copied from mtnId[3] */
    /* 0x08 */ u8 unk8[4];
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
} MDMINI_WALKER; /* size 0x5C */

/* One entry of the sprite offset registry (MiniSprOfs). MiniSprOfsMain adds x/y to the position of the source
 * group every frame; member == -1 moves the whole group (same registry as mdparty7dll). */
typedef struct MdminiSprOfs_s {
    /* 0x00 */ s16 active; /* nonzero when the slot is in use */
    /* 0x02 */ s16 src; /* group whose position is the home of this entry */
    /* 0x04 */ s16 grp; /* sprite group id */
    /* 0x06 */ s16 member; /* member index, -1 for the whole group */
    /* 0x08 */ f32 x; /* offset added to the group x */
    /* 0x0C */ f32 y; /* offset added to the group y */
} MDMINI_SPROFS; /* size 0x10 */

/* Shadow camera vectors, 0x24 bytes; a constant copied to the stack by MiniShadowInit. */
typedef struct MdMiniShadow_s {
    /* 0x00 */ HuVecF camPos;
    /* 0x0C */ HuVecF camUp;
    /* 0x18 */ HuVecF camTarget;
} MDMINISHADOW; /* size 0x24 */

/* One player slot (MiniPlayer, 8 slots); MiniPlayerLoad fills the player fields of entries 0-3 and counts in unk8. */
typedef struct MdminiPlayer_s {
    /* 0x00 */ s8 slot; /* slot index */
    /* 0x01 */ s8 team;
    /* 0x02 */ s8 comF;
    /* 0x03 */ s8 comDif;
    /* 0x04 */ s8 padNo;
    /* 0x05 */ s8 charNo;
    /* 0x06 */ s8 handicap;
    /* 0x07 */ s8 order; /* index copy of the slot */
    /* 0x08 */ u8 unk8;
    /* 0x09 */ s8 unk9;
} MDMINI_PLAYER; /* size 0xA */

/* Dialog window state (MiniMesWin), built by MiniMesWinInit. Window 0 is the message window of MiniHelpWinSet,
 * windows 1 and 2 are the extended frames of MiniMesShow (same block as mdparty7dll MiniMesWin). */
typedef struct MdminiWinWork_s {
    /* 0x00 */ HUWINID ids[3];
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 msgWin; /* window opened by MiniHelpWinSet, -1 when none */
    /* 0x0A */ s16 curWin; /* window opened by MiniMesShow, -1 when none */
    /* 0x0C */ u32 msgMess; /* message last set by MiniHelpWinSet */
    /* 0x10 */ u32 curMess; /* message last set by MiniMesShow */
    /* 0x14 */ s32 unk14[4];
    /* 0x24 */ u8 unk24[0x54 - 0x24];
    /* 0x54 */ s16 padFlag; /* 1 when no human player takes part (windows get COM keys) */
    /* 0x56 */ s16 unk56;
} MDMINI_WINWORK; /* size 0x58 */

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
} MDMINI_FXENT;

typedef struct {
    /* 0x00 */ s16 cnt;
    /* 0x02 */ u16 attr; /* 0x10 refresh camera, 0x20 no dst alpha, 8 z write off, 4 unused, 1/2 blend mode */
    /* 0x04 */ u16 type; /* 1 = larger display list (needs the screen copy texture) */
    /* 0x06 */ u8 pad6[2];
    /* 0x08 */ ANIMDATA *anim;
    /* 0x0C */ HU3D_PARTICLE_HOOK hook;
    /* 0x10 */ MDMINI_FXENT *ent;
    /* 0x14 */ float *buf14; /* work buffer, maxCnt * 0x30 bytes */
    /* 0x18 */ float *buf18; /* quad corner table, 8 floats per particle */
    /* 0x1C */ float *buf1C; /* second corner table */
    /* 0x20 */ void *dl; /* display list */
    /* 0x24 */ u32 dlSize;
    /* 0x28 */ float corners[12]; /* copy of MiniQuadPos */
    /* 0x58 */ s16 state;
    /* 0x5A */ s16 variant;
    /* 0x5C */ s16 time;
    /* 0x5E */ s16 dur;
} MDMINI_FXP;

/* One sprite of the menu: which group member it is and how to create it. */
typedef struct MdminiSprEntry_s {
    /* 0x0 */ s8 grp;
    /* 0x1 */ s8 member;
    /* 0x2 */ s8 anim;
    /* 0x3 */ s8 prio;
    /* 0x4 */ s8 bank;
} MDMINI_SPRENTRY; /* size 5 */

/* ---- main.c ---- */
/* 0x0 */ void MiniCharSePlay(s16 arg1);
/* 0x9C */ void MiniDataDirLoad(s32 arg1);
/* 0x114 */ void MiniOvlDataReadProc(void);
/* 0x260 */ void MiniOvlDataReadStart(void);
/* 0x2EC */ void MiniDataFree(void);
/* 0x3B0 */ void MiniOvlDataReadWait(void);
/* 0x3E8 */ s32 MiniModeOpenCheck(s16 arg1);
/* 0x868 */ void MiniUnlockInit(void);
/* 0xA20 */ void fn_1_A20(void);
/* 0xA24 */ void MiniPlayerLoad(void);
/* 0xC20 */ void MiniWorkInit(void);
/* 0x10C0 */ void MiniPlayerStore(void);
/* 0x1358 */ void MiniCameraInit(void);
/* 0x137C */ void MiniLightInit(void);
/* 0x1410 */ void MiniShadowInit(void);
/* 0x14B4 */ void MiniSprGrpInfoGet(s16 arg1, MDMINI_SPRXFORM *arg2, s16 *arg3);
/* 0x1528 */ void MiniSprOfsSet(s16 arg1, s16 arg2, s16 arg3, f32 farg1, f32 farg2);
/* 0x1600 */ void MiniSprOfsReset(s16 arg1, s16 arg2);
/* 0x167C */ void MiniSprOfsClear(void);
/* 0x16C4 */ void MiniSprOfsMain(OMOBJ *obj);
/* 0x17F4 */ void MiniSprOfsInit(OMOBJ *obj);
/* 0x1848 */ void MiniSprInit(void);
/* 0x1C0C */ void MiniTitleFade(OMOBJ *obj);
/* 0x1CF4 */ void MiniTitleShow(s16 arg1);
/* 0x1DC8 */ void MiniModeNameFade(OMOBJ *obj);
/* 0x1F34 */ void MiniModeNameShow(s16 arg1);
/* 0x2074 */ void MiniArrowShow(u8 arg1, s16 arg2, f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x22D0 */ void MiniArrowHide(void);
/* 0x2340 */ void MiniArrowPush(void);
/* 0x24D8 */ void MiniArrowScaleSet(f32 farg1);
/* 0x2528 */ void MiniArrowMain(void);
/* 0x25EC */ void MiniArrowInit(void);
/* 0x2670 */ void fn_1_2670(void);
/* 0x2790 */ void fn_1_2790(s16 arg1);
/* 0x28E4 */ void fn_1_28E4(MDMINI_PLAYER *player, s8 showA, s8 showB, s8 state);
/* 0x2C54 */ void fn_1_2C54(MDMINI_PLAYER *rec);
/* 0x2DA8 */ void fn_1_2DA8(MDMINI_PLAYER *rec);
/* 0x2E4C */ void fn_1_2E4C(MDMINI_PLAYER *rec, s8 arg2);
/* 0x2F28 */ void fn_1_2F28(void);
/* 0x346C */ void fn_1_346C(void);
/* 0x34E0 */ void fn_1_34E0(s16 arg1);
/* 0x3760 */ void MiniModeCursorMain(void);
/* 0x3C1C */ void fn_1_3C1C(s16 idx, s16 unused, s8 enable);
/* 0x3CCC */ void MiniSubHelpWinInit(void);
/* 0x3DFC */ void MiniSubHelpWinShow(s16 arg1, u32 arg2);
/* 0x3EA0 */ void fn_1_3EA0(void);
/* 0x44BC */ void fn_1_44BC(OMOBJ *obj);
/* 0x45C4 */ void fn_1_45C4(s16 idx, f32 *posScale, s16 attrMode);
/* 0x46B0 */ void fn_1_46B0(s16 idx, s16 member1, s16 member2);
/* 0x4770 */ void fn_1_4770(s16 grpIdx, s16 sprNo, f32 posX, f32 posY, f32 scale, s16 altIdx);
/* 0x4914 */ void fn_1_4914(s16 grpIdx, s16 sprNo);
/* 0x49B0 */ void fn_1_49B0(void);
/* 0x49F8 */ void fn_1_49F8(s16 grpIdx, s16 prio);
/* 0x4A9C */ void fn_1_4A9C(s16 arg1, s16 arg2, s16 arg3);
/* 0x4AE8 */ void fn_1_4AE8(s16 grpIdx, s16 cur, s16 end, HuVecF *from, HuVecF *mid, HuVecF *to);
/* 0x500C */ void MiniPageStatSet(s16 arg1);
/* 0x5034 */ s16 MiniPageReadyCheck(void);
/* 0x506C */ void MiniPageExec(OMOBJFUNC func);
/* 0x5100 */ void MiniObjInit(void);
/* 0x51B0 */ void fn_1_51B0(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
/* 0x554C */ void MiniStageSet(s16 mode);
/* 0x57B0 */ void MiniStageInit(OMOBJ *obj);
/* 0x5A98 */ void MiniGuideShow(s16 arg1);
/* 0x5AFC */ void fn_1_5AFC(OMOBJ *obj);
/* 0x5C0C */ void MiniGuideWalk(void);
/* 0x5CB0 */ void fn_1_5CB0(OMOBJ *obj);
/* 0x5D38 */ void fn_1_5D38(s16 motion, f32 time, u32 attr, s16 next);
/* 0x5DD0 */ void MiniGuideTalk(s16 mode);
/* 0x5E8C */ void MiniGuideInit(OMOBJ *obj);
/* 0x60B8 */ void MiniWalkerShow(s16 show);
/* 0x6138 */ void fn_1_6138(MDMINI_WALKER *walker, s16 stateNum, HuVecF *center, float radius);
/* 0x674C */ void MiniWalkerMain(OMOBJ *obj);
/* 0x6A20 */ void MiniWalkerInit(OMOBJ *obj);
/* 0x6D9C */ void MiniWarpExec(s16 mode);
/* 0x7004 */ void MiniWarpHook(HU3D_MODEL *model, MDMINI_FXP *p);
/* 0x74E8 */ void fn_1_74E8(void);
/* 0x7554 */ void fn_1_7554(HU3D_MODEL *model, Mtx *mtx);
/* 0x7908 */ void MiniWarpInit(void);
/* 0x7A20 */ void MiniClose(void);
/* 0x7B18 */ void fn_1_7B18(void);
/* 0x7B1C */ void MiniMenuProc(void);
/* 0x7E00 */ void MiniInit(void);
/* 0x870C */ void ObjectSetup(void);
/* 0x8850 */ s32 _prolog(void);
/* 0x88A4 */ void _epilog(void);
/* 0x88F0 */ void fn_1_88F0(OMOBJ *obj, s16 a2, s16 a3, s16 a4, s16 a5, s16 a6);
/* 0x9734 */ s16 fn_1_9734(OMOBJ *obj, s16 mode);
/* 0x9C00 */ void fn_1_9C00(OMOBJ *obj);
/* 0xA324 */ void fn_1_A324(OMOBJ *obj);
/* 0xA3B8 */ void fn_1_A3B8(OMOBJ *obj);
/* 0xA45C */ void fn_1_A45C(OMOBJ *obj);
/* 0xA550 */ void fn_1_A550(OMOBJ *obj);
/* 0xA6B4 */ void fn_1_A6B4(OMOBJ *obj);
/* 0xA7A8 */ void fn_1_A7A8(OMOBJ *obj);
/* 0xA810 */ s16 fn_1_A810(OMOBJ *obj, s16 mode);
/* 0xB5D4 */ void fn_1_B5D4(void);
/* 0xB5D8 */ void fn_1_B5D8(OMOBJ *obj);
/* 0xB60C */ void fn_1_B60C(OMOBJ *obj);
/* 0xB640 */ void fn_1_B640(OMOBJ *obj);
/* 0xB6A8 */ void fn_1_B6A8(OMOBJ *obj);
/* 0xB710 */ void fn_1_B710(OMOBJ *obj);
/* 0xB778 */ void fn_1_B778(OMOBJ *obj);
/* 0xB7E0 */ s16 fn_1_B7E0(OMOBJ *obj, s16 arg2);
/* 0xCD08 */ void fn_1_CD08(OMOBJ *obj);
/* 0xD0D4 */ void fn_1_D0D4(OMOBJ *obj);
/* 0xD10C */ void fn_1_D10C(OMOBJ *obj);
/* 0xD1B0 */ void fn_1_D1B0(OMOBJ *obj);
/* 0xD334 */ void fn_1_D334(OMOBJ *obj);
/* 0xD3FC */ void fn_1_D3FC(OMOBJ *obj);
/* 0xD464 */ void fn_1_D464(OMOBJ *obj);
/* 0xD5B0 */ s16 fn_1_D5B0(OMOBJ *obj, s16 arg2);
/* 0xD860 */ void fn_1_D860(OMOBJ *obj);
/* 0xD8C8 */ void fn_1_D8C8(OMOBJ *obj);
/* 0xDA0C */ void fn_1_DA0C(OMOBJ *obj);
/* 0xDA74 */ s16 fn_1_DA74(OMOBJ *obj, s16 arg2);
/* 0xEBEC */ void fn_1_EBEC(OMOBJ *obj);
/* 0xED60 */ void fn_1_ED60(OMOBJ *obj);
/* 0xF654 */ void fn_1_F654(void);
/* 0xF6D0 */ s16 fn_1_F6D0(void);
/* 0xF7BC */ s16 fn_1_F7BC(void);
/* 0xF89C */ void fn_1_F89C(s8 *slot, s8 val);
/* 0xF944 */ s16 fn_1_F944(OMOBJ *obj, s16 mode);
/* 0x11CB0 */ void fn_1_11CB0(MDMINI_PLAYER *player, s8 mode);
/* 0x12D60 */ s16 fn_1_12D60(s8 pad, MDMINI_SETTING *rules);
/* 0x12F44 */ void fn_1_12F44(OMOBJ *obj);
/* 0x130C8 */ void fn_1_130C8(OMOBJ *obj);
/* 0x13214 */ void fn_1_13214(OMOBJ *obj);
/* 0x13358 */ void fn_1_13358(OMOBJ *obj);
/* 0x133C0 */ void fn_1_133C0(MDMINI_PLAYER *player);
/* 0x1345C */ void fn_1_1345C(OMOBJ *obj);
/* 0x14014 */ void fn_1_14014(OMOBJ *obj);
/* 0x14568 */ void fn_1_14568(OMOBJ *obj);
/* 0x146F8 */ void fn_1_146F8(OMOBJ *obj);
/* 0x1474C */ void fn_1_1474C(OMOBJ *obj);
/* 0x14860 */ void fn_1_14860(OMOBJ *obj);
/* 0x150B8 */ void fn_1_150B8(OMOBJ *obj);
/* 0x155D0 */ void fn_1_155D0(OMOBJ *obj);
/* 0x15728 */ void fn_1_15728(OMOBJ *obj);
/* 0x15954 */ void fn_1_15954(s16 type);
/* 0x15A0C */ s16 MiniOpen(void);
/* 0x15B00 */ s16 MiniGreeting(void);
/* 0x15CF4 */ s16 MiniPadNumSelect(s16 step);
/* 0x162E0 */ s16 MiniCharRandomSelect(void);
/* 0x18B2C */ s16 MiniCharSelectHuman(s16 step);
/* 0x1912C */ s16 MiniCharSelectCom(s16 step);
/* 0x19758 */ s16 MiniCharSelect(s16 step);
/* 0x19A88 */ s16 MiniModeSelect(s16 step);
/* 0x1A138 */ s16 MiniStartAsk(s16 back);
/* 0x1AB70 */ s16 MiniGameWarp(void);
/* 0x1AD90 */ s16 MiniMenuMain(void);

/* ---- sub.c ---- */
/* 0x1B384 */ f32 MiniBezier(f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x1B3E0 */ f32 MiniAverage(f32 farg1, f32 farg2, s16 arg1);
/* 0x1B468 */ f32 MiniLerp(f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x1B4AC */ f32 MiniEaseOut(f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x1B594 */ f32 fn_1_1B594(f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x1B670 */ f32 fn_1_1B670(f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x1B74C */ f32 MiniEaseIn(f32 farg1, f32 farg2, f32 farg3, f32 farg4);
/* 0x1B844 */ void fn_1_1B844(s16 *list, s16 num);
/* 0x1B940 */ void MiniModelMoveLine(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration);
/* 0x1BC34 */ void MiniModelMoveCurve(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration);
/* 0x1C000 */ void MiniModelTurn(HU3D_MODELID model, float rotY);
/* 0x1C144 */ void MiniModelMoveLineTurn(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration, float rotY);
/* 0x1C564 */ void MiniModelMoveCurveTurn(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration, float rotY);
/* 0x1CA6C */ void fn_1_1CA6C(s16 arg1);
/* 0x1CAD4 */ void fn_1_1CAD4(s16 arg1);
/* 0x1CB3C */ void fn_1_1CB3C(s16 win);
/* 0x1CBC4 */ s16 fn_1_1CBC4(s16 win, s16 attr, s16 choices);
/* 0x1CC74 */ void fn_1_1CC74(s16 win, u32 mess, s16 speed, s16 flag);
/* 0x1CD40 */ void fn_1_1CD40(s16 arg1, u32 arg2, s16 arg3);
/* 0x1CDA8 */ void fn_1_1CDA8(s16 mode, s16 pad);
/* 0x1CF38 */ void fn_1_1CF38(s16 arg1);
/* 0x1CF9C */ void fn_1_1CF9C(s16 arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5);
/* 0x1D018 */ void MiniMesWinInit(s16 prio);
/* 0x1D1D0 */ void MiniHelpWinSet(u32 mess, s16 align);
/* 0x1D2A8 */ void MiniHelpWinClose(void);
/* 0x1D33C */ void fn_1_1D33C(s16 win);
/* 0x1D47C */ void MiniMesWinClose(void);
/* 0x1D544 */ void MiniMesKeyWait(void);
/* 0x1D5F0 */ s16 MiniMesChoiceGet(s16 noCancel, s16 dflt);
/* 0x1D6B8 */ void MiniMesShow(s16 win, u32 mess, s16 speed, s16 align);
/* 0x1D8BC */ void MiniMesInsert(s16 win, u32 mess, s16 insert);
/* 0x1DA84 */ void MiniScreenMtxSet(void);
/* 0x1DC0C */ void MiniScreenPosGet(Vec *in, Vec *out);
/* 0x1DD20 */ void MiniParticleDraw(HU3D_MODEL *model, Mtx *mtx);
/* 0x1E790 */ s16 MiniParticleCreate(ANIMDATA *anim, s16 maxCnt, HU3D_PARTICLE_HOOK hook, u8 type);
/* 0x1EDDC */ void fn_1_1EDDC(void);
/* 0x1EE34 */ void fn_1_1EE34(s16 arg);

#endif
