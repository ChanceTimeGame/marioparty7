#ifndef _REL_MDOPTION7DLL_H
#define _REL_MDOPTION7DLL_H

#include "game/audio.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mic.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

/* Sprite group position, with the group's horizontal scale in the third slot. */
typedef struct OptionSprXform_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 scale;
} OPTION_SPRXFORM; /* size 0xC */

/* One sprite of the menu: which group member it is and how to create it. */
typedef struct OptionSprEntry_s {
    /* 0x0 */ s8 grp;
    /* 0x1 */ s8 member;
    /* 0x2 */ s8 anim;
    /* 0x3 */ s8 prio;
    /* 0x4 */ s8 bank;
} OPTION_SPRENTRY; /* size 5 */

/* A sprite tied to a group (OptionSprOfs): follows the position of src every frame. */
typedef struct OptionSprOfs_s {
    /* 0x00 */ s16 active;
    /* 0x02 */ s16 src; /* group that is followed */
    /* 0x04 */ s16 grp;
    /* 0x06 */ s16 member; /* -1 for the whole group */
    /* 0x08 */ f32 x;
    /* 0x0C */ f32 y;
} OPTION_SPROFS; /* size 0x10 */

typedef struct OptionShadow_s {
    /* 0x00 */ HuVecF camPos;
    /* 0x0C */ HuVecF camUp;
    /* 0x18 */ HuVecF camTarget;
} OPTION_SHADOW; /* size 0x24 */

/* The settings as places in the menu, not as they are saved. */
typedef struct OptionSetting_s {
    /* 0x00 */ s8 item; /* 0 microphone, 1 rumble, 2 sound, 3 microphone test */
    /* 0x01 */ s8 mic; /* 0 use (saved as 1), 1 do not use (saved as 0), 2 (saved as 2) */
    /* 0x02 */ s8 rumble; /* 0 on, 1 off */
    /* 0x03 */ s8 sound; /* 0 mono, 1 stereo, 2 surround (GwCommon.outputMode) */
    /* 0x04 */ s8 unk4[2];
    /* 0x06 */ s8 prev; /* value of the open page before a change, for B */
    /* 0x07 */ s8 unk7;
} OPTION_SETTING; /* size 8 */

/* Characters that walk behind the menu. */
typedef struct OptionWalker_s {
    /* 0x00 */ HU3D_MODELID model;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ HU3D_MOTIONID mtn[3];
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ s16 state; /* 0 picks the next state */
    /* 0x0E */ s16 timer;
    /* 0x10 */ s16 dur;
    /* 0x12 */ s16 side; /* walker 3: direction */
    /* 0x14 */ u8 unk14[8];
    /* 0x1C */ f32 rotStart;
    /* 0x20 */ f32 rotEnd;
    /* 0x24 */ u8 unk24[8];
    /* 0x2C */ HuVecF start;
    /* 0x38 */ HuVecF end;
    /* 0x44 */ u8 unk44[0x18];
} OPTION_WALKER; /* size 0x5C */

/* One wave of the microphone test. */
typedef struct OptionWave_s {
    /* 0x00 */ s16 active;
    /* 0x02 */ s16 time;
    /* 0x04 */ s16 dur;
} OPTION_WAVE; /* size 6 */

/* Message windows (same block as in mdmini7dll). Window 0 is the button help, 1 and 2 are the guide's frames. */
typedef struct OptionWinWork_s {
    /* 0x00 */ HUWINID ids[3];
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 msgWin; /* window of OptionHelpWinSet, -1 when closed */
    /* 0x0A */ s16 curWin; /* window of OptionMesShow, -1 when closed */
    /* 0x0C */ u32 msgMess;
    /* 0x10 */ u32 curMess;
    /* 0x14 */ s32 unk14[4]; /* insert messages of curWin */
    /* 0x24 */ u8 unk24[0x54 - 0x24];
    /* 0x54 */ s16 padFlag; /* 1 when no human player takes part (windows get COM keys) */
    /* 0x56 */ s16 unk56;
} OPTION_WINWORK; /* size 0x58 */

/* ---- main.c ---- */
/* 0x0 */ void OptionCharSePlay(s16 charNo);
/* 0x9C */ void fn_1_9C(void);
/* 0xA0 */ void OptionWorkInit(void);
/* 0x220 */ void OptionCameraInit(void);
/* 0x274 */ void OptionLightInit(void);
/* 0x308 */ void OptionShadowInit(void);
/* 0x3AC */ void OptionSprGrpInfoGet(s16 grpId, OPTION_SPRXFORM *xform, s16 *prio);
/* 0x420 */ void OptionSprOfsSet(s16 grpId, s16 member, s16 src, f32 x, f32 y);
/* 0x4F8 */ void OptionSprOfsReset(s16 grpId, s16 member);
/* 0x574 */ void OptionSprOfsClear(void);
/* 0x5BC */ void OptionSprOfsMain(OMOBJ *obj);
/* 0x6E8 */ void OptionSprOfsInit(OMOBJ *obj);
/* 0x73C */ void OptionSprInit(void);
/* 0xA7C */ void OptionTitleFade(OMOBJ *obj);
/* 0xB64 */ void OptionTitleShow(s16 stay);
/* 0xC38 */ void OptionArrowShow(u8 mask, s16 grpNo, f32 x, f32 y, f32 distX, f32 distY);
/* 0xE94 */ void OptionArrowHide(void);
/* 0xF04 */ void OptionArrowPush(void);
/* 0x109C */ void OptionArrowScaleSet(f32 scale);
/* 0x10EC */ void OptionArrowMain(void);
/* 0x11B0 */ void OptionArrowInit(void);
/* 0x1234 */ void OptionFrameMain(void);
/* 0x1704 */ void OptionFrameShow(s16 itemNo, s16 unused, s8 dispF);
/* 0x17B4 */ void OptionCursorMain(OMOBJ *obj);
/* 0x18B0 */ void OptionCursorInit(OMOBJ *obj);
/* 0x1950 */ void OptionGrpSet(s16 grpNo, OPTION_SPRXFORM *xform, s16 dispF);
/* 0x1A3C */ void OptionGrpMemberShow(s16 grpNo, s16 member1, s16 member2);
/* 0x1AFC */ void OptionGrpOfsSet(s16 grpNo, s16 member, f32 x, f32 y, f32 scale, s16 srcNo);
/* 0x1CA0 */ void OptionGrpOfsReset(s16 grpNo, s16 member);
/* 0x1D3C */ void OptionGrpOfsClear(void);
/* 0x1D84 */ void OptionGrpPriSet(s16 grpNo, s16 prio);
/* 0x1E28 */ void OptionGrpBankSet(s16 grpNo, s16 member, s16 bank);
/* 0x1E74 */ void OptionGrpMove(s16 grpNo, s16 time, s16 dur, HuVecF *start, HuVecF *via, HuVecF *end);
/* 0x2398 */ void OptionPageStatSet(s16 stat);
/* 0x23C0 */ s16 OptionPageReadyCheck(void);
/* 0x23F8 */ void OptionPageExec(OMOBJFUNC func);
/* 0x248C */ void OptionObjInit(void);
/* 0x253C */ void OptionStageSet(s16 mode);
/* 0x2620 */ void OptionStageInit(OMOBJ *obj);
/* 0x278C */ void OptionGuideShow(s16 dispF);
/* 0x27F0 */ void OptionGuideWalkMain(OMOBJ *obj);
/* 0x2900 */ void OptionGuideWalk(void);
/* 0x29A4 */ void OptionGuideMotionMain(OMOBJ *obj);
/* 0x2A2C */ void OptionGuideMotionSet(s16 motion, f32 shift, u32 attr, s16 next);
/* 0x2AC4 */ void OptionGuideTalk(s16 voice);
/* 0x2B80 */ void OptionGuideInit(OMOBJ *obj);
/* 0x2DAC */ void OptionWalkerShow(s16 dispF);
/* 0x2E2C */ void OptionWalkerMain(OMOBJ *obj);
/* 0x3658 */ void OptionWalkerInit(OMOBJ *obj);
/* 0x3A28 */ void OptionMeterMain(OMOBJ *obj);
/* 0x4068 */ void OptionMeterInit(OMOBJ *obj);
/* 0x4298 */ void OptionMeterSet(s16 mode);
/* 0x43AC */ void OptionStageSeMain(OMOBJ *obj);
/* 0x4524 */ void OptionStageSeSet(s16 mode);
/* 0x4588 */ void OptionClose(void);
/* 0x46BC */ void fn_1_46BC(void);
/* 0x46C0 */ void OptionMenuProc(void);
/* 0x48A0 */ void OptionInit(void);
/* 0x4D44 */ void ObjectSetup(void);
/* 0x5248 */ s32 _prolog(void);
/* 0x5780 */ void _epilog(void);
/* 0x57CC */ void OptionPanelMove(OMOBJ *obj, s16 grpNo, s16 fastF, s16 start, s16 via, s16 end);
/* 0x6610 */ s16 OptionPanelAnim(OMOBJ *obj, s16 mode);
/* 0x7F34 */ void OptionItemMain(OMOBJ *obj);
/* 0x84F4 */ void OptionItemStart(OMOBJ *obj);
/* 0x8588 */ void OptionItemEnd(OMOBJ *obj);
/* 0x8688 */ void OptionItemIn(OMOBJ *obj);
/* 0x86F0 */ void OptionItemOpen(OMOBJ *obj);
/* 0x87D0 */ void OptionItemReturn(OMOBJ *obj);
/* 0x8838 */ void OptionItemOut(OMOBJ *obj);
/* 0x88A0 */ s16 fn_1_88A0(void);
/* 0x88A8 */ void OptionMicMain(OMOBJ *obj);
/* 0x8DC4 */ void OptionMicStart(OMOBJ *obj);
/* 0x8E58 */ void OptionMicEnd(OMOBJ *obj);
/* 0x8F50 */ void OptionMicIn(OMOBJ *obj);
/* 0x8F84 */ void OptionMicNext(OMOBJ *obj);
/* 0x8FB8 */ void OptionMicReturn(OMOBJ *obj);
/* 0x8FEC */ void OptionMicOut(OMOBJ *obj);
/* 0x9090 */ s16 fn_1_9090(void);
/* 0x9098 */ void OptionRumbleMain(OMOBJ *obj);
/* 0x95B4 */ void OptionRumbleStart(OMOBJ *obj);
/* 0x9648 */ void OptionRumbleEnd(OMOBJ *obj);
/* 0x9740 */ void OptionRumbleIn(OMOBJ *obj);
/* 0x9774 */ void OptionRumbleNext(OMOBJ *obj);
/* 0x97A8 */ void OptionRumbleReturn(OMOBJ *obj);
/* 0x97DC */ void OptionRumbleOut(OMOBJ *obj);
/* 0x9880 */ s16 fn_1_9880(void);
/* 0x9888 */ void OptionSoundMain(OMOBJ *obj);
/* 0x9DA4 */ void OptionSoundStart(OMOBJ *obj);
/* 0x9E38 */ void OptionSoundEnd(OMOBJ *obj);
/* 0x9F30 */ void OptionSoundIn(OMOBJ *obj);
/* 0x9F64 */ void OptionSoundNext(OMOBJ *obj);
/* 0x9F98 */ void OptionSoundReturn(OMOBJ *obj);
/* 0x9FCC */ void OptionSoundOut(OMOBJ *obj);
/* 0xA070 */ s16 OptionMicTestAnim(OMOBJ *obj, s16 mode);
/* 0xA2EC */ void OptionMicTestMain(OMOBJ *obj);
/* 0xA2F8 */ void OptionMicTestStart(OMOBJ *obj);
/* 0xA330 */ void OptionMicTestEnd(OMOBJ *obj);
/* 0xA364 */ void OptionMicTestIn(OMOBJ *obj);
/* 0xA3CC */ void OptionMicTestNext(OMOBJ *obj);
/* 0xA434 */ void OptionMicTestReturn(OMOBJ *obj);
/* 0xA49C */ void OptionMicTestOut(OMOBJ *obj);
/* 0xA504 */ void OptionQuitAsk(s16 type);
/* 0xA5BC */ s16 OptionOpen(void);
/* 0xA6F0 */ s16 OptionGreeting(void);
/* 0xA8C8 */ s16 OptionItemSelect(s16 step);
/* 0xB0F0 */ s16 OptionMicSelect(s16 step);
/* 0xB980 */ s16 OptionRumbleSelect(s16 step);
/* 0xC024 */ s16 OptionSoundSelect(s16 step);
/* 0xC6AC */ s16 OptionMicTest(s16 step);
/* 0xCDA8 */ s16 OptionMenuMain(void);

/* ---- sub.c ---- */
/* 0xD1B0 */ f32 OptionBezier(f32 p0, f32 p1, f32 p2, f32 t);
/* 0xD20C */ f32 OptionAverage(f32 value, f32 target, s16 num);
/* 0xD294 */ f32 OptionLerp(f32 start, f32 end, f32 time, f32 duration);
/* 0xD2D8 */ f32 OptionEaseOut(f32 start, f32 end, f32 time, f32 duration);
/* 0xD3C0 */ f32 OptionEaseWave(f32 start, f32 end, f32 time, f32 duration);
/* 0xD49C */ f32 OptionEaseTurn(f32 start, f32 end, f32 time, f32 duration);
/* 0xD578 */ f32 OptionEaseIn(f32 start, f32 end, f32 time, f32 duration);
/* 0xD670 */ void OptionShuffle(s16 *list, s16 num);
/* 0xD76C */ void OptionModelMoveLine(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration);
/* 0xDA60 */ void OptionModelMoveCurve(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration);
/* 0xDE2C */ void OptionModelTurn(HU3D_MODELID model, float rotY);
/* 0xDF70 */ void OptionModelMoveLineTurn(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration, float rotY);
/* 0xE390 */ void OptionModelMoveCurveTurn(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration, float rotY);
/* 0xE898 */ void OptionWinOpen(s16 win);
/* 0xE900 */ void OptionWinClose(s16 win);
/* 0xE968 */ void OptionWinMesWait(s16 win);
/* 0xE9F0 */ s16 OptionWinChoiceGet(s16 win, s16 cancelF, s16 dflt);
/* 0xEAA0 */ void OptionWinMesSet(s16 win, u32 mess, s16 speed, s16 align);
/* 0xEB6C */ void OptionWinInsertMesSet(s16 win, u32 mess, s16 insert);
/* 0xEBD4 */ void OptionWinPadSet(s16 mode, s16 pad);
/* 0xED64 */ void OptionWinPriSet(s16 prio);
/* 0xEDC8 */ void OptionWinMesRectSet(s16 win, s16 x, s16 y, s16 w, s16 h);
/* 0xEE44 */ void OptionMesWinInit(s16 prio);
/* 0xEFFC */ void OptionHelpWinSet(u32 mess, s16 align);
/* 0xF0D4 */ void OptionHelpWinClose(void);
/* 0xF168 */ void OptionMesWinChange(s16 win);
/* 0xF2A8 */ void OptionMesWinClose(void);
/* 0xF370 */ void OptionMesKeyWait(void);
/* 0xF41C */ s16 OptionMesChoiceGet(s16 cancelF, s16 dflt);
/* 0xF4E4 */ void OptionMesShow(s16 win, u32 mess, s16 speed, s16 align);
/* 0xF6E8 */ void OptionMesInsert(s16 win, u32 mess, s16 insert);

#endif
