#ifndef _GAME_BOARD_MAIN_H
#define _GAME_BOARD_MAIN_H

#include "game/object.h"
#include "game/process.h"
#include "game/gamework.h"

/* Flag ids understood by _CheckFlag/_SetFlag: (group << 16) | index. */
#define MB_FLAG_SAVE_INIT 0x10000 /* board save data already set up */
#define MB_FLAG_BOARD_INIT 0x10001 /* board intro and starting coins already done */
#define MB_FLAG_EVENT_MG 0x10002 /* generic event minigame return */
#define MB_FLAG_KOOPA_EVENT_MG 0x10003
#define MB_FLAG_KOOPA_MG_RETURN 0x10004 /* runs KoopaMgReturnHook */
#define MB_FLAG_DUEL_EVENT_MG 0x10005
#define MB_FLAG_DONKEY_EVENT_MG 0x10006
#define MB_FLAG_MIC_EVENT_MG 0x10007
#define MB_FLAG_TUTORIAL 0x1000F
#define MB_FLAG_PRACTICE 0x10010
#define MB_FLAG_CREATED 0x10015
#define MB_FLAG_PAUSE 0x10017
#define MB_FLAG_RETURN_PREV_OVL 0x10021

typedef void (*MBHOOK)(void);

extern OMOBJMAN *MBObjMan;
extern HUPROCESS *MBMainProc;
extern s32 MBSaveNewF;
extern s32 MBPlayerNum;
extern s32 MBPlayerTurnNum;

void MBObjectSetup(s32 boardNo, MBHOOK createHook, MBHOOK killHook);
void MBOvlCall(OMOVL ovl);
BOOL MBEventMgCheck(void);
void MBEventMgClear(void);
void MBDataClose(void);
void MBLightHookSet(MBHOOK lightSetHook, MBHOOK lightResetHook);
void MBLightSet(void);
void MBLightReset(void);
void MBPauseFlagSet(void);
void MBPauseFlagReset(void);
BOOL MBPauseFlagCheck(void);
s32 MBDataDirReadAsync(s32 dataNum);
void MBDataAsyncWait(s32 statId);
void *MBDataRead(s32 dataNum, s32 heap);
void MBPreTurnHookSet(MBHOOK hook);
void MBPostTurnHookSet(MBHOOK hook);
void MBKoopaMgReturnHookSet(MBHOOK hook);
void MBKoopaTimeEventHookSet(void *table);
void MBSaveInit(s32 boardNo);
void MBStoryConfigSet(void);
void MBPartyConfigSet(BOOL teamF, BOOL bonusStarF, s32 mgPack, s32 turnMax, s32 handicap0, s32 handicap1,
    s32 handicap2, s32 handicap3);

#endif
