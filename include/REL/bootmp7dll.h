#ifndef BOOTMP7DLL_H
#define BOOTMP7DLL_H

/* bootmp7Dll: the boot overlay of MP7's debug/PAL-style boot. It is MP6's bootDll (boot.c +
 * opening.c) with an MP7 title: warning screen, Nintendo logo, a scripted opening movie
 * (OpeningExec runs OpeningEventExec, which spawns OpeningEvt_* callbacks through EventCreate)
 * and the title screen (TitleObj, 19 models + a sprite group). LanguageSelect, CameraMove and
 * SaveLanguageGet are not called from BootExec. Roles and flow. */

enum {
    TITLE_MODEL_NUM = 19, /* models hidden/shown by TitleShow/TitleHide (TitleObj->mdlId) */
    TITLE_WAIT_FRAMES = 0x708, /* title idle time before it fades back to the intro */
    TITLE_START_BTN = 0x1100, /* A or Start */
    LANG_NUM = 5, /* languages offered by LanguageSelect */
    OPENING_MODEL_NUM = 0x1D, /* model ids kept in OpeningMdl (0x3A bytes) */
    OPENING_WIN_NUM = 1,
    OPENING_SE_NUM = 4
};

typedef void (*EVENTFUNC)(s32 frames);

/* .data defined in main.c, used by opening.c */
extern f32 OpeningLightTbl[30];
extern s16 OpeningWaitTbl[1];

/* .bss (defined in main.c and opening.c) */
extern OMOBJMAN *BootObjMan; /* 0x80 */
extern HuVecF LangCamRot[2]; /* 0x64 camera rotations (symbol is 0x1C long, only [0] is used) */
extern HuVecF LangCamView[2]; /* 0x4C camera centers */
extern f32 LangCamAngle[2]; /* 0x44 camera zoom distances */
extern s16 BootLightId[6]; /* 0x38 infinity lights */
extern s32 BootFrameCount; /* 0x34 frames since ObjectSetup, bumped by BootCounterExec */
extern HUPROCESS *BootCounterProc; /* 0x30 child process running BootCounterExec */
extern s32 TitleVar2C; /* 0x2C */
extern s16 TitleSprGrp; /* 0x28 title sprite group id */
extern s32 TitleVar24; /* 0x24 */
extern s16 TitleVar22; /* 0x22 */
extern s16 TitleVar20; /* 0x20 */
extern f32 TitleVar1C; /* 0x1C */
extern s16 TitleVar1A; /* 0x1A */
extern s16 TitleVar18; /* 0x18 */
extern f32 TitleVar14; /* 0x14 */
extern s16 TitleVar10; /* 0x10 */
extern s16 TitleVar0E; /* 0x0E */
extern s16 TitleVar0C; /* 0x0C title animation state, reset by TitleExec */
extern OMOBJ *TitleObj; /* 0x08 */
extern s32 CameraMoveEnable[2]; /* 0x00 */
extern s16 OpeningMdl[OPENING_MODEL_NUM]; /* 0xF0 model ids of the opening scene and its cameras */
extern s16 OpeningWinId[OPENING_WIN_NUM]; /* 0xEE message windows; MessStart indexes it */
extern s16 OpeningCharMdl[12]; /* 0xD6 */
extern s16 OpeningMdlCC[5]; /* 0xCC */
extern s16 OpeningMdlBC[8]; /* 0xBC */
extern s16 OpeningMdlB0[6]; /* 0xB0 */
extern s16 OpeningBss9C[10]; /* 0x9C joint motion ids of the title character models (OpeningMdl[19..28]) */
extern s32 OpeningSeId[OPENING_SE_NUM]; /* 0x8C sound effect handles */
extern s32 OpeningEventProc; /* 0x88 set when the opening event script finishes */
/* title character models in OpeningMdl[19..28]; unsigned like the original loop bounds */
#define TITLE_CHAR_NUM (sizeof(OpeningBss9C) / sizeof(OpeningBss9C[0]))

/* main.dol globals */
extern s32 NintendoDispF; /* set once the Nintendo logo has been shown */

/* 0xA0 */ void BootCounterExec(void);
/* 0xDC */ void ObjectSetup(void);
/* 0x288 */ void BootExec(void);
/* 0xD70 */ void BootProgExec(void);
/* 0x14A4 */ void CameraOutView(OMOBJ *obj);
/* 0x1858 */ void CameraMove(OMOBJ *obj);
/* 0x23E0 */ void *NintendoDataDecode(void);
/* 0x2464 */ void *WarningDataDecode(u32 *src);
/* 0x24E4 */ void BootWarningExec(void);
/* 0x28B0 */ f32 EaseSin360(f32 start, f32 end, f32 time, f32 duration);
/* 0x298C */ void TitleObjUpdate(OMOBJ *obj);
/* 0x3854 */ void TitleObjInit(OMOBJ *obj);
/* 0x3ED0 */ void TitleShow(void);
/* 0x4444 */ void TitleHide(void);
/* 0x4660 */ void TitleCreate(void);
/* 0x46CC */ s32 TitleExec(s32 firstRun);
/* 0x49C0 */ void CubicBezierVec(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out, f32 t);
/* 0x4B10 */ f32 QuadBezier(f32 p0, f32 p1, f32 p2, f32 t);
/* 0x4B6C */ f32 Smooth(f32 cur, f32 target, s16 frames);
/* 0x4BF4 */ f32 LerpClamp(f32 start, f32 end, f32 time, f32 duration);
/* 0x4C38 */ void ModelMoveLine(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration);
/* 0x4F2C */ void ModelMoveBezier(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration);
/* 0x5384 */ void ModelFaceRotY(HU3D_MODELID model, f32 rotY);
/* 0x54C8 */ void ModelMoveLineFace(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration, f32 rotY);
/* 0x58E8 */ void ModelMoveBezierFace(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration, f32 rotY);
/* 0x5E98 */ void OpeningEvt_5E98(s32 frames);
/* 0x65E8 */ void OpeningEvt_65E8(s32 arg);
/* 0x68CC */ void OpeningEvt_68CC(s32 arg);
/* 0x6A6C */ void OpeningEvt_6A6C(s32 frames);
/* 0x7278 */ void OpeningEvt_7278(s32 arg);
/* 0x7398 */ void OpeningEvt_7398(s32 arg);
/* 0x7438 */ void OpeningEvt_7438(s32 frames);
/* 0x7854 */ void OpeningEvt_7854(s32 frames);
/* 0x7A70 */ void OpeningEvt_7A70(s32 frames);
/* 0x7BE0 */ void OpeningEvt_7BE0(s32 frames);
/* 0x827C */ void OpeningEvt_827C(s32 arg);
/* 0x8830 */ void OpeningEvt_8830(s32 arg);
/* 0x8C5C */ void OpeningEvt_8C5C(s32 frames);
/* 0x8DB8 */ void OpeningEvt_8DB8(s32 frames);
/* 0x8F28 */ void OpeningEvt_8F28(s32 frames);
/* 0x90C0 */ void OpeningEvt_90C0(s32 frames);
/* 0x9484 */ void OpeningEvt_9484(s32 frames);
/* 0x9704 */ void OpeningEvt_9704(s32 frames);
/* 0x9A3C */ void OpeningEvt_9A3C(s32 frames);
/* 0x9CA0 */ void OpeningEvt_9CA0(s32 frames);
/* 0x9ED4 */ void OpeningEvt_9ED4(s32 arg);
/* 0xA318 */ void OpeningEvt_A318(s32 frames);
/* 0xA4D8 */ void OpeningEvt_A4D8(s32 frames);
/* 0xA650 */ void OpeningEvt_A650(s32 frames);
/* 0xA6F4 */ void OpeningEvt_A6F4(s32 frames);
/* 0xA7F0 */ void OpeningEvt_A7F0(s32 frames);
/* 0xAF48 */ void OpeningCreate(void);
/* 0xB4E0 */ void OpeningDispOff(void);
/* 0xB61C */ void OpeningExec(s32 enablePrompt);
/* 0xB958 */ void OpeningEventExec(void);
/* 0xCF00 */ void OpeningKill(void);
/* 0xCF04 */ void MessStart(s16 windowIndex, u32 message, s16 frameCount);
/* 0xCFFC */ void EventExec(void);
/* 0xD04C */ void EventDestroy(void);
/* 0xD080 */ void EventCreate(EVENTFUNC callback, s32 arg0, s32 arg1);
/* 0xD118 */ void OpeningCameraSet(HuVecF *pos, HuVecF *target, f32 fov);
/* 0xD428 */ void OpeningCamMotionOff(void);
/* 0xD4A4 */ s32 LanguageSelect(void);
void GMesInit(void);
/* 0xE490 */ s32 SaveLanguageGet(void);

#endif
