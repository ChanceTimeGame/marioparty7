#ifndef _BOARD_WINDOW_H
#define _BOARD_WINDOW_H

#include "game/process.h"
#include "game/window.h"

#define MBWIN_MAX 16

#define MBWIN_TYPE_NORMAL 0
#define MBWIN_TYPE_BLANK 1
#define MBWIN_TYPE_EVENT 2
#define MBWIN_TYPE_CAPSULE 4 /* Plain window using the stored frame. */
#define MBWIN_TYPE_HELP 5
#define MBWIN_TYPE_SIDE 6 /* Plain window using the side frame. */
#define MBWIN_TYPE_MAX 7

#define MBWIN_MES_NONE ((u32)-1)
#define MBWIN_NONE -1

typedef void (*MBWINCOMKEYHOOK)(void);

typedef struct MBWin_s {
    /* 0x00 */ HUPROCESS *proc;
    /* 0x04 */ int winId;
    /* 0x08 */ u32 mess;
    /* 0x0C */ u8 no;
    /* 0x0D */ s8 mesSpeed;
    /* 0x10 */ u32 attr;
    /* 0x14 */ int type;
    /* 0x18 */ s8 speakerNo;
    /* 0x1A */ s16 prio;
    /* 0x1C */ int playerNo;
    /* 0x20 */ HuVec2f pos;
    /* 0x28 */ HuVec2f size;
    /* 0x30 */ HuVec2f scale;
    /* 0x38 */ HuVec2f centerOfs;
    /* 0x40 */ BOOL pauseF;
    /* 0x44 */ BOOL choiceF;
    /* 0x48 */ int choiceNo;
    /* 0x4C */ BOOL choiceDisable[HUWIN_CHOICE_MAX];
    /* 0x8C */ u32 insertMes[HUWIN_INSERTMES_MAX];
    /* 0xCC */ MBWINCOMKEYHOOK comKeyHook;
    /* 0xD0 */ int frame;
    /* 0xD4 */ u8 padTrigMes[8]; /* Message bytes built by MBWinPadTrigInsertMesSet. */
    /* 0xDC */ u8 padStkMes[8]; /* Message bytes built by MBWinPadStkInsertMesSet. */
} MBWIN;

void MBWinInit(void);
void MBWinClose(void);
int MBWinCreate(int type, u32 mess, int speakerNo);
int MBWinCreateChoice(int type, u32 mess, int speakerNo, int choiceNo);
int MBWinCreateHelp(u32 mess);
int MBWinCreateFrame(int type, u32 mess, int speakerNo, int frame);
int MBWinCreateBlank(void);
int MBWinCreateBlankFrame(int frame);
MBWIN *MBWinGet(int winNo);
void MBWinKill(s16 winNo);
void MBTopWinKill(void);
void MBWinKillAll(void);

void MBWinPosSet(s16 winNo, s16 posX, s16 posY);
void MBTopWinPosSet(s16 posX, s16 posY);
void MBWinPosGet(s16 winNo, HuVec2f *pos);
void MBTopWinPosGet(HuVec2f *pos);
void MBWinSizeSet(s16 winNo, s16 sizeX, s16 sizeY);
void MBTopWinSizeSet(s16 sizeX, s16 sizeY);
void MBWinMesMaxSizeGet(s16 winNo, HuVec2f *size);
void MBTopWinMesMaxSizeGet(HuVec2f *size);
void MBWinScaleSet(s16 winNo, float scaleX, float scaleY);
void MBTopWinScaleSet(float scaleX, float scaleY);
void MBWinScaleGet(s16 winNo, HuVec2f *scale);
void MBTopWinScaleGet(HuVec2f *scale);
int MBTopWinChoiceGet(void);
int MBWinChoiceGet(s16 winNo);
void MBWinPause(s16 winNo);
void MBTopWinPause(void);
void MBWinInsertMesSet(s16 winNo, u32 insertMes, int insertMesNo);
void MBTopWinInsertMesSet(u32 insertMes, int insertMesNo);
BOOL MBWinDoneCheck(s16 winNo);
BOOL MBTopWinDoneCheck(void);
void MBWinWait(s16 winNo);
void MBTopWinWait(void);
void MBWinAttrSet(s16 winNo, u32 attr);
void MBTopWinAttrSet(u32 attr);
void MBWinAttrReset(s16 winNo, u32 attr);
void MBTopWinAttrReset(u32 attr);
void MBWinChoiceDisable(s16 winNo, int choiceNo);
void MBTopWinChoiceDisable(int choiceNo);
void MBWinMesSpeedSet(s16 winNo, int speed);
void MBTopWinMesSpeedSet(int speed);
void MBWinMesColSet(s16 winNo, int mesCol);
void MBTopWinMesColSet(int mesCol);
s16 MBWinChoiceNowGet(s16 winNo);
s16 MBTopWinChoiceNowGet(void);
void MBWinPriSet(s16 winNo, s16 prio);
void MBTopWinPriSet(s16 prio);
s16 MBWinChoiceNowGet2(s16 winNo);
s16 MBTopWinChoiceNowGet2(void);
void MBWinPlayerDisable(s16 winNo, int playerNo);
void MBTopWinPlayerDisable(int playerNo);
void MBTopWinComKeyHookSet(MBWINCOMKEYHOOK comKeyHook);
void MBWinDispSet(s16 winNo, BOOL dispF);
void MBTopWinDispSet(BOOL dispF);
void MBWinPauseHook(BOOL dispF);
HUWINID MBWinIDGet(s16 winNo);
HUWINID MBTopWinIDGet(void);
void MBWinCenterGet(s16 winNo, HuVec2f *pos);
void MBWinCenterInsertGet(s16 winNo, u32 mess);
void MBTopWinCenterInsertGet(u32 mess);
void MBWinPadTrigInsertMesSet(s16 winNo, int padType, int insertMesNo);
void MBWinPadStkInsertMesSet(s16 winNo, int padType, int insertMesNo);

#endif
