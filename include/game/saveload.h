#ifndef _GAME_SAVELOAD_H
#define _GAME_SAVELOAD_H

#include "dolphin.h"
#include "game/gamework.h"
#include "game/window.h"

#define SAVE_ROUNDUP(value, x) (((value) + ((x)-1)) & ~((x)-1))

#define SAVE_SECTOR_SIZE 8192
/* Backup boxes are aligned to 4 KB only (MP6 used the sector size). */
#define SAVE_BACKUP_ALIGN 4096

#define SAVE_COMMENT_OFS 0
#define SAVE_BANNER_OFS (SAVE_COMMENT_OFS + CARD_COMMENT_SIZE)
#define SAVE_COMMENT_DATE_OFS (CARD_COMMENT_SIZE / 2)

#define SAVE_BANNER_TLUT_OFS (SAVE_BANNER_OFS + (CARD_BANNER_WIDTH * CARD_BANNER_HEIGHT))
#define SAVE_ICON_OFS (SAVE_BANNER_TLUT_OFS + 512)
#define SAVE_ICON_TLUT_OFS (SAVE_ICON_OFS + (CARD_ICON_WIDTH * CARD_ICON_HEIGHT * 4))
/* MP7 stores the game language byte between the icon palette and the checksum. */
#define SAVE_LANGUAGE_OFS (SAVE_ICON_TLUT_OFS + 512)
#define SAVE_ICONBANNER_CHECKSUM_OFS (SAVE_LANGUAGE_OFS + 4)
#define SAVE_ICONBANNER_SIZE SAVE_ICONBANNER_CHECKSUM_OFS

/* One box holds GwCommon, GwSystem and eight players, then a 16-bit checksum. */
#define SAVE_BOX_SIZE \
    (SAVE_ROUNDUP(sizeof(GWCOMMON) + sizeof(GWSYSTEM) + (8 * sizeof(GWPLAYER)), 4) + 2)

#define SAVE_BOX_DATA_OFS (SAVE_ICONBANNER_CHECKSUM_OFS + 2)
#define SAVE_BOX_OFS(boxNo) (SAVE_BOX_DATA_OFS + (SAVE_BOX_SIZE * (boxNo)))

#define SAVE_BOX_MAX 3
#define SAVE_BOXNO_BACKUP SAVE_BOX_MAX

#define SAVE_BOXBACKUP_DATA_OFS SAVE_ROUNDUP(SAVE_BOX_OFS(SAVE_BOX_MAX), SAVE_BACKUP_ALIGN)
#define SAVE_BOXBACKUP_OFS(boxNo) (SAVE_BOXBACKUP_DATA_OFS + (SAVE_BOX_SIZE * (boxNo)))

#define SAVE_BUF_SIZE SAVE_ROUNDUP(SAVE_BOXBACKUP_OFS(SAVE_BOX_MAX), SAVE_SECTOR_SIZE)

extern u8 ATTRIBUTE_ALIGN(32) saveBuf[2][SAVE_BUF_SIZE];
extern u64 SLSerialNo[2];
extern BOOL SaveEnableF;
extern char SLSaveFileName[];
extern char SLEraseStr[];
extern HUWINID SLWinId;
extern CARDFileInfo curFileInfo;
extern GWCOMMON SLGwCommonBackup;
extern BOOL saveExecF;
extern u8 curBoxNo;
extern s16 curSlotNo;

void SLWinInit(void);
s32 SLFileOpen(char *fileName);
s32 SLFileCreate(char *fileName, u32 size, void *saveData);
s32 SLFileWrite(s32 length, void *saveData);
s32 SLFileRead(s32 length, void *readBuffer);
s32 SLFileClose(void);
void SLCurSlotNoSet(s16 slotNo);
s16 SLCurSlotNoGet(void);
void SLCurBoxNoSet(s32 boxNo);
s16 SLCurBoxNoGet(void);
void SLSaveFlagSet(BOOL saveFlag);
BOOL SLSaveFlagGet(void);
void SLSaveEmptySet(s16 slotNo, s16 boxNo);
void SLSaveDataSlotMake(s16 slotNo, BOOL eraseF, OSTime *saveTime);
void SLSaveDataMake(BOOL eraseF, OSTime *saveTime);
void SLSaveDataInfoSet(s16 slotNo, OSTime *saveTime);
s32 SLSaveLanguageGet(void);
void SLCommonSet(void);
void SLCommonSaveCopy(GWCOMMON *commonData, s16 slotNo, s16 boxNo);
void SLBoardSave(void);
s32 SLSave(void);
s32 SLLoad(void);
void SLCommonLoad(void);
void SLCommonLoadCopy(GWCOMMON *commonData, s16 slotNo, s16 boxNo);
void SLBoardLoad(void);
s32 SLSerialNoGet(void);
BOOL SLSerialNoCheck(void);
BOOL SLCheckSumBoxSlotCheck(s16 slotNo, s16 boxNo);
BOOL SLCheckSumCheck(void);
u16 SLCheckSumSlotGet(s16 slotNo, u32 offset, u32 byteCount);
u16 SLCheckSumGet(u32 offset, u32 byteCount);
void SLCheckSumBoxSet(void);
void SLCheckSumBoxAllSet(void);
void SLSaveBackup(void);
void SLBoxBackupSlotLoad(s16 slotNo, s16 boxNo);
void SLBoxBackupLoad(s16 boxNo);
u32 SLBoxDataOffsetGet(s16 boxNo);
s32 SLStatSet(BOOL errorOutF);
s32 SLFormat(s16 slotNo);
void SLWinIdSet(HUWINID winId);
void SLSaveBoardTurn(void);
void SLSaveBoardEnd(void);
/* mgriverDll keeps a dead copy of the result: its TU saw a non-void prototype. */
#if defined(MGRIVERDLL_IMPL)
s32 SLSaveMode(s16 mode);
#else
void SLSaveMode(s16 mode);
#endif
s32 SLSaveCheck(void);

#endif
