#include "dolphin.h"
#include "string.h"
#include "game/audio.h"
#include "game/card.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/main.h"
#include "game/memory.h"
#include "game/mic.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

/* MP7 file select, save/load half (FileBoxInit and the memory card helpers). Was its own translation unit:
 * it has its own string and float pools (a second "%d", -10000.0f/160.0f and the int-to-float constant). */

#define FILESEL_RESULT_CANCEL -1234
#define FILESEL_BOX_NUM 4 /* bss box array holds 4 entries; 3 are save files */
#define FILESEL_FILE_NUM 3
#define FILESEL_FILENAME_LENGTH 20

extern void OSReport(const char *msg, ...);
extern int sprintf(char *buf, const char *fmt, ...);
extern void *memcpy(void *dst, const void *src, u32 n);

/* One save box (bss_1D0[4]). */
typedef struct FileBox_s {
    /* 0x00 */ s32 hasSave; /* 0 = empty box */
    /* 0x04 */ HUSPR_GROUPID sprGrp; /* date/number sprites; member 0 is the frame */
    /* 0x06 */ HUWINID winId; /* name window */
    /* 0x08 */ u8 unk8[0xA];
    /* 0x12 */ s16 unk12; /* cleared for all boxes when the screen closes */
    /* 0x14 */ s16 lastBoard;
    /* 0x16 */ u8 unk16[2];
    /* 0x18 */ u32 playCount; /* shown as %d (capped at 99999) */
    /* 0x1C */ u8 unk1C[4];
    /* 0x20 */ OSCalendarTime saveTime; /* mday/mon/year shown as %02d %02d %04d */
    /* 0x48 */ char name[0x14]; /* player name inserted into the window message */
    /* 0x5C */ ANIMDATA *texAnim; /* 320x50 RGB5A3 panel, copied from the framebuffer */
    /* 0x60 */ void *texBuf; /* backing buffer of texAnim */
    /* 0x64 */ u8 unk64[0x20];
} FILEBOX; /* size 0x84 */

extern FILEBOX lbl_1_bss_1D0[FILESEL_BOX_NUM];

/* From main.c */
void FileSeStop(void); /* 0x0000 */
void FileBoxUpdate(s16 boxNo); /* 0x1754 */

/* Prototypes in address order. */
s32 FileBoxInit(HUWINID srcWinId); /* 0x6A8C */
s32 FileCheckCardSpace(void); /* 0x73E0 */
s32 FileCardWarning(s16 winId); /* 0x74DC */
s32 FileTestOpen(void); /* 0x76BC */
extern BOOL SR_ExecResetMenu;
s32 FileCardErrorExec(s32 err, s16 winId); /* 0x7734 */
s32 FileCardOpen(const char *fileName); /* 0x7CDC */
s32 FileCardRead(s32 length, void *addr); /* 0x7E14 */
s32 FileCardClose(void); /* 0x7E9C */
s32 FileCardMount(s16 slot); /* 0x7EE8 */
s32 FileCardFormat(s16 slot); /* 0x800C */
s32 FileCardLoad(void); /* 0x81EC */
s32 FileCardCopy(const char *fileName, s32 size, void *addr); /* 0x8438 */
s32 FileClear(HUWINID winId); /* 0x878C */
s32 FileCardWrite(s32 length, const void *addr); /* 0x888C */
s32 FileSave(void); /* 0x899C */
s32 FileSaveMesOpen(s16 winId, s32 messId); /* 0x8D50 */
HUWINID FileStatusMesOpen(u32 mesId, u32 insMes0, u32 insMes1, s16 posY); /* 0x8E5C */
void FileStatusMesClose(HUWINID winId); /* 0x8FA0 */
HUWINID FileCardMesOpen(u32 mesId, u32 insMes0, u32 insMes1, s16 posY); /* 0x8FE4 */
void FileCardMesClose(HUWINID winId); /* 0x9168 */
s16 FileMessOut(s16 mode); /* 0x91C8 */
s32 FileCardChoice(s16 choiceFlags, s16 srcWinId); /* 0x9658 */

u32 lbl_1_data_268 = -1; /* save status message id (FileSave), -1 = none */

/* Card/slot check and load of all box data. Returns 0 ok, -2 abort, -1 no save wanted, -1234 cancel. */
s32 FileBoxInit(HUWINID srcWinId)
{
    s32 broken = 0;
    s16 i;
    s16 winId;
    s32 result;
    u16 *sum;
    s32 boxStatus[3];
    OSTime time;
    extern int sprintf();

    UnMountCnt = 0;
    if (srcWinId == -1) {
        winId = HuWinWarningCreate(HUWIN_POS_CENTER, 160.0f, 478, 94);
    } else {
        winId = srcWinId;
    }
    SLWinIdSet(winId);
    SLCurSlotNoSet(0);
    while (1) {
        result = FileCardLoad();
        if (result == -4) {
            for (i = 0; i < FILESEL_FILE_NUM; i++) {
                lbl_1_bss_1D0[i].hasSave = 0;
            }
            result = FileCheckCardSpace();
            if (result == 0) {
                break;
            } else {
                goto cardError;
            }
        } else if (result != 0) {
cardError:
            result = FileCardErrorExec(result, winId);
            if (result == -3 || result == -4 || result == -5) {
                continue;
            }
            if (result == FILESEL_RESULT_CANCEL) {
                HuWinWarningOpen(winId);
                HuWinAttrSet(winId, 0x10);
                HuWinMesSet(winId, 0x90025);
                HuWinMesWait(winId);
                result = HuWinChoiceGet(winId, 0);
                HuWinWarningClose(winId);
                if (result != 0) {
                    continue;
                }
                result = -2;
            }
            goto cleanup;
        } else if (strncmp((char *) saveBuf[curSlotNo], "ERASE", 5) == 0) {
            time = OSGetTime();
            SLSaveDataMake(1, &time);
            for (i = 0; i < FILESEL_FILE_NUM; i++) {
                SLSaveEmptySet(curSlotNo, i);
                lbl_1_bss_1D0[i].hasSave = 0;
            }
            break;
        } else {
            broken = 0;
            for (i = 0; i < FILESEL_FILE_NUM; i++) {
                boxStatus[i] = 0;
            }
            sum = (u16 *) (saveBuf[curSlotNo] + SAVE_ICONBANNER_CHECKSUM_OFS);
            if (*sum != SLCheckSumGet(0, SAVE_ICONBANNER_SIZE)) {
                OSReport("IconBanner Area Broken!\n");
                time = OSGetTime();
                SLSaveDataMake(0, &time);
                broken = 1;
            }
            for (i = 0; i < FILESEL_FILE_NUM; i++) {
                SLCurBoxNoSet(i);
                if (strncmp((char *) (saveBuf[curSlotNo] + SLBoxDataOffsetGet(i)), "SAVE", 4) == 0
                    || strncmp((char *) (saveBuf[curSlotNo] + SLBoxDataOffsetGet(i + 3)), "SAVE", 4) == 0) {
                    if (SLCheckSumCheck() == 0) {
                        OSReport("Box%d Broken!\n", i);
                        SLBoxBackupLoad(i);
                        if (SLCheckSumCheck() == 0) {
                            SLSaveEmptySet(curSlotNo, i);
                            boxStatus[i] = 2;
                        } else {
                            boxStatus[i] = 1;
                        }
                    }
                } else if (strncmp((char *) (saveBuf[curSlotNo] + SLBoxDataOffsetGet(i)), "EMPT", 4) != 0
                    && strncmp((char *) (saveBuf[curSlotNo] + SLBoxDataOffsetGet(i + 3)), "EMPT", 4) != 0) {
                    boxStatus[i] = 3;
                    SLSaveEmptySet(curSlotNo, i);
                } else if (strncmp((char *) (saveBuf[curSlotNo] + SLBoxDataOffsetGet(i)), "EMPT", 4) == 0
                    || strncmp((char *) (saveBuf[curSlotNo] + SLBoxDataOffsetGet(i + 3)), "EMPT", 4) == 0) {
                    SLSaveEmptySet(curSlotNo, i);
                }
                SLCommonLoad();
                if (strncmp((char *) &GwCommon, "SAVE", 4) == 0) {
                    lbl_1_bss_1D0[i].hasSave = 1;
                    OSTicksToCalendarTime(GwCommon.time, &lbl_1_bss_1D0[i].saveTime);
                    memcpy(lbl_1_bss_1D0[i].name, GwCommon.unk10, 0x11);
                    lbl_1_bss_1D0[i].playCount = GWBankStarGet();
                    lbl_1_bss_1D0[i].lastBoard = (s8) GwCommon.lastBoard; // MATCH HACK
                } else {
                    lbl_1_bss_1D0[i].hasSave = 0;
                }
                GwCommon.language = GwLanguage;
            }
            if (broken == 0 && boxStatus[0] == 0 && boxStatus[1] == 0 && boxStatus[2] == 0) {
                break;
            }
            HuWinWarningOpen(winId);
            if (boxStatus[0] != 2 && boxStatus[0] != 3 && boxStatus[1] != 2 && boxStatus[1] != 3
                && boxStatus[2] != 2 && boxStatus[2] != 3) {
                HuWinInsertMesSet(winId, curSlotNo + 0x90036, 0);
                HuWinMesSet(winId, 0x90034);
                HuWinMesWait(winId);
            } else {
                for (i = 0; i < FILESEL_FILE_NUM; i++) {
                    char buf[8];

                    sprintf(buf, "%d", i + 1);
                    if (boxStatus[i] == 1) {
                        HuWinInsertMesSet(winId, (u32) buf, 0);
                        HuWinMesSet(winId, 0x90024);
                        HuWinMesWait(winId);
                    } else if (boxStatus[i] == 2) {
                        HuWinInsertMesSet(winId, (u32) buf, 0);
                        HuWinMesSet(winId, 0x90023);
                        HuWinMesWait(winId);
                    } else if (boxStatus[i] == 3) {
                        HuWinInsertMesSet(winId, curSlotNo + 0x90036, 0);
                        HuWinInsertMesSet(winId, (u32) buf, 1);
                        HuWinMesSet(winId, 0x90039);
                        HuWinMesWait(winId);
                    }
                }
            }
            HuWinWarningClose(winId);
            UnMountCnt = 0;
            result = FileSaveMesOpen(-1, 0x9002A);
            if (UnMountCnt != 0) {
                result = -4;
                UnMountCnt = 0;
            }
            if (result == FILESEL_RESULT_CANCEL) {
                HuWinWarningOpen(winId);
                HuWinAttrSet(winId, 0x10);
                HuWinMesSet(winId, 0x90025);
                HuWinMesWait(winId);
                result = HuWinChoiceGet(winId, 0);
                HuWinWarningClose(winId);
                if (result != 0) {
                    continue;
                }
                result = -2;
                goto cleanup;
            }
            if (result == -1) {
                goto cleanup;
            }
            if (result == -4) {
                continue;
            }
            if (result == -5) {
                continue;
            }
            break;
        }
    }
    result = 0;
    for (i = 0; i < FILESEL_FILE_NUM; i++) {
        FileBoxUpdate(i);
    }
cleanup:
    if (srcWinId == -1) {
        HuWinWarningClose(winId);
        SLWinIdSet(-1);
        HuWinWarningKill(winId);
    }
    return result;
}

s32 FileCheckCardSpace(void)
{
    s32 result;
    u32 byteNotUsed;
    u32 filesNotUsed;

    result = FileCardMount(curSlotNo);
    if (result < 0) {
        return result;
    }
    result = HuCardSectorSizeGet(curSlotNo);
    if (result < 0 && result != 0x2000) {
        FileMessOut(8);
        return -128;
    }
    result = HuCardFreeSpaceGet(curSlotNo, &byteNotUsed, &filesNotUsed);
    if (filesNotUsed == 0 && byteNotUsed < 0xC000) {
        FileMessOut(4);
        return -9;
    }
    if (filesNotUsed == 0) {
        FileMessOut(2);
        return -9;
    }
    if (byteNotUsed < 0xC000) {
        FileMessOut(3);
        return -9;
    }
    return 0;
}

/* Same shape as MP6: opens (or repairs) the save file on the card, showing a warning window when winId is -1. */
s32 FileCardWarning(s16 winId)
{
    s32 warnId;
    s32 ret;
    s32 code;
    s32 status;
    u32 filesNotUsed;
    u32 byteNotUsed;

    if (winId == -1) {
        warnId = HuWinWarningCreate(-10000.0f, 160.0f, 478, 94);
    } else {
        warnId = winId;
    }
    SLWinIdSet(warnId);
    ret = HuCardMount(curSlotNo);
    if (ret == 0 && (ret = HuCardOpen(curSlotNo, SLSaveFileName, &curFileInfo)) == 0) {
        ret = 0;
    } else {
        status = FileCardMount(curSlotNo);
        if (status < 0) {
            code = status;
        } else {
            status = HuCardSectorSizeGet(curSlotNo);
            if (status < 0 && status != 0x2000) {
                FileMessOut(8);
                code = -128;
            } else {
                status = HuCardFreeSpaceGet(curSlotNo, &byteNotUsed, &filesNotUsed);
                if (filesNotUsed == 0 && byteNotUsed < 0xC000) {
                    FileMessOut(4);
                    code = -9;
                } else if (filesNotUsed == 0) {
                    FileMessOut(2);
                    code = -9;
                } else if (byteNotUsed < 0xC000) {
                    FileMessOut(3);
                    code = -9;
                } else {
                    code = 0;
                }
            }
        }
        ret = code;
        if (ret == 0) {
            ret = 0;
        } else {
            ret = FileCardErrorExec(ret, warnId);
        }
    }
    if (winId == -1) {
        SLWinIdSet(-1);
        HuWinWarningKill(warnId);
    }
    return ret;
}

/* True when the card is mounted and the save file opens. */
#pragma dont_inline on
s32 FileTestOpen(void)
{
    s32 ret;

    if ((ret = HuCardMount(curSlotNo)) == 0 && (ret = HuCardOpen(curSlotNo, SLSaveFileName, &curFileInfo)) == 0) {
        return 1;
    }
    return 0;
}
#pragma dont_inline reset

s32 FileCardErrorExec(s32 err, s16 winId)
{
    s32 result;

    if (UnMountCnt != 0) {
        HuWinWarningOpen(winId);
        HuWinInsertMesSet(winId, curSlotNo + 0x90036, 0);
        HuWinMesSet(winId, 0x90026);
        HuWinMesWait(winId);
        HuWinWarningClose(winId);
        UnMountCnt = 0;
        return -4;
    }
    UnMountCnt = 0;
    if (err == -6) {
        for (;;) {
            result = FileCardChoice(0x17, winId);
            if (UnMountCnt != 0 && result == 2) {
                HuWinWarningOpen(winId);
                HuWinInsertMesSet(winId, curSlotNo + 0x90036, 0);
                HuWinMesSet(winId, 0x90026);
                HuWinMesWait(winId);
                HuWinWarningClose(winId);
                UnMountCnt = 0;
                return -4;
            }
            if (result == -1234) {
                HuWinWarningClose(winId);
                UnMountCnt = 0;
                return -1234;
            }
            if (result == 2) {
                HuWinWarningOpen(winId);
                HuWinInsertMesSet(winId, curSlotNo + 0x90036, 0);
                HuWinMesSet(winId, 0x9001A);
                HuWinMesWait(winId);
                result = HuWinChoiceGet(winId, 1);
                if (result == 0) {
                    result = FileCardFormat(curSlotNo);
                    HuWinWarningClose(winId);
                    return -3;
                }
                if (UnMountCnt != 0) {
                    HuWinInsertMesSet(winId, curSlotNo + 0x90036, 0);
                    HuWinMesSet(winId, 0x90026);
                    HuWinMesWait(winId);
                    HuWinWarningClose(winId);
                    UnMountCnt = 0;
                    return -4;
                }
                FileMessOut(5);
                continue;
            }
            if (result == 1) {
                HuWinWarningClose(winId);
                UnMountCnt = 0;
                return -1;
            }
            HuWinWarningOpen(winId);
            HuWinInsertMesSet(winId, curSlotNo + 0x90036, 0);
            HuWinMesSet(winId, 0x9001F);
            HuWinMesWait(winId);
            while ((HuPadBtnDown[0] & 0x100) == 0) {
                HuPrcVSleep();
            }
            HuAudFXPlay(0x27);
            HuWinWarningClose(winId);
            UnMountCnt = 0;
            return -5;
        }
    }
    if (err == -9) {
        for (;;) {
            result = FileCardChoice(0x1D, winId);
            if (result == -1234) {
                HuWinWarningClose(winId);
                UnMountCnt = 0;
                return -1234;
            }
            if (result == 1) {
                HuWinWarningClose(winId);
                UnMountCnt = 0;
                return -1;
            }
            if (result == 8) {
                HuWinWarningOpen(winId);
                HuWinMesSet(winId, 0x90020);
                HuWinMesWait(winId);
                result = HuWinChoiceGet(winId, 1);
                if (result != 0) {
                    UnMountCnt = 0;
                    continue;
                }
                WipeCreate(2, 0, 60);
                HuAudSStreamAllFadeOut(1000);
                while (WipeCheckEnd()) {
                    HuPrcVSleep();
                }
                HuSRDisableF = 0;
                SR_ExecResetMenu = 1;
                for (;;) {
                    HuPrcVSleep();
                }
            }
            HuWinWarningOpen(winId);
            HuWinInsertMesSet(winId, curSlotNo + 0x90036, 0);
            HuWinMesSet(winId, 0x9001F);
            HuWinMesWait(winId);
            while ((HuPadBtnDown[0] & 0x100) == 0) {
                HuPrcVSleep();
            }
            HuAudFXPlay(0x27);
            HuWinWarningClose(winId);
            UnMountCnt = 0;
            return -5;
        }
    }
    result = FileCardChoice(0x15, winId);
    if (result == -1234) {
        HuWinWarningClose(winId);
        UnMountCnt = 0;
        return -1234;
    }
    if (result == 1) {
        HuWinWarningClose(winId);
        UnMountCnt = 0;
        return -1;
    }
    HuWinWarningOpen(winId);
    HuWinInsertMesSet(winId, curSlotNo + 0x90036, 0);
    HuWinMesSet(winId, 0x9001F);
    HuWinMesWait(winId);
    while ((HuPadBtnDown[0] & 0x100) == 0) {
        HuPrcVSleep();
    }
    HuAudFXPlay(0x27);
    HuWinWarningClose(winId);
    UnMountCnt = 0;
    return -5;
}

s32 FileCardOpen(const char *fileName)
{
    s32 ret;

    if (SLSaveFlagGet() == 0) {
        return 0;
    }
    ret = FileCardMount(curSlotNo);
    if (ret < 0) {
        return ret;
    }
    ret = HuCardOpen(curSlotNo, fileName, &curFileInfo);
    if (ret == -4) {
        return -4;
    }
    if (ret == -2) {
        FileMessOut(7);
        return -128;
    }
    if (ret == -128) {
        FileMessOut(1);
        return -128;
    }
    if (ret == -3) {
        FileMessOut(0);
        return -3;
    }
    if (ret == -6) {
        ret = HuCardSectorSizeGet(curSlotNo);
        if (ret > 0 && ret != 0x2000) {
            FileMessOut(8);
            return -2;
        }
        UnMountCnt = 0;
        FileMessOut(5);
        return -6;
    }
    return 0;
}

s32 FileCardRead(s32 length, void *addr)
{
    s32 ret;

    if (SLSaveFlagGet() == 0) {
        return 0;
    }
    SLSerialNoGet();
    ret = HuCardRead(&curFileInfo, addr, length, 0);
    if (ret == -3) {
        FileMessOut(0);
    } else if (ret < 0) {
        FileMessOut(1);
    }
    return ret;
}

s32 FileCardClose(void)
{
    s32 ret;

    if (SLSaveFlagGet() == 0) {
        return 0;
    }
    ret = HuCardClose(&curFileInfo);
    return ret;
}

s32 FileCardMount(s16 slot)
{
    s32 ret;

    ret = HuCardMount(curSlotNo);
    if (ret == -2) {
        FileMessOut(7);
        return ret;
    } else if (ret == -128) {
        FileMessOut(1);
        return -128;
    } else if (ret == -3) {
        FileMessOut(0);
        return -3;
    } else if (ret == -6) {
        ret = HuCardSectorSizeGet(curSlotNo);
        if (ret > 0 && ret != 0x2000) {
            FileMessOut(8);
            return -2;
        } else {
            UnMountCnt = 0;
            FileMessOut(5);
            return -6;
        }
    } else {
        ret = HuCardSectorSizeGet(curSlotNo);
        if (ret < 0) {
            FileMessOut(1);
            return ret;
        } else {
            if (ret != 0x2000) {
                FileMessOut(8);
                return -2;
            }
            return 0;
        }
    }
}

s32 FileCardFormat(s16 slot)
{
    s16 ret;
    s16 win;
    OSTime time;

    if (UnMountCnt & (1 << curSlotNo)) {
        FileMessOut(12);
        UnMountCnt = 0;
        return 0;
    }
    win = FileCardMesOpen(0x9001B, slot + 0x90036, -1, 70);
    HuPrcSleep(30);
    if (UnMountCnt & (1 << curSlotNo)) {
        FileCardMesClose(win);
        FileMessOut(12);
        UnMountCnt = 0;
        return 0;
    }
    ret = HuCardFormat(curSlotNo);
    SLSerialNo[curSlotNo] = 0;
    if (ret < 0) {
        FileCardMesClose(win);
    }
    if (ret == -128) {
        FileMessOut(6);
        FileMessOut(1);
        return -128;
    }
    if (ret == -3) {
        FileMessOut(0);
        return -3;
    }
    if (ret == -2) {
        FileMessOut(7);
        return ret;
    }
    SLSerialNoGet();
    FileCardMesClose(win);
    SLCurBoxNoSet(0);
    time = OSGetTime();
    SLSaveDataMake(0, &time);
    SLCheckSumBoxAllSet();
    return ret;
}

s32 FileCardLoad(void)
{
    s32 rc;
    s32 err;
    s32 ret;
    s32 rd;
    u16 *p;
    s32 status;
    u16 sum;
    u8 *buf;

    if (SLSaveFlagGet() == 0) {
        err = 0;
    } else {
        rc = FileCardMount(curSlotNo);
        if (rc < 0) {
            err = rc;
        } else {
            rc = HuCardOpen(curSlotNo, SLSaveFileName, &curFileInfo);
            if (rc == -4) {
                err = -4;
            } else if (rc == -2) {
                FileMessOut(7);
                err = -128;
            } else if (rc == -128) {
                FileMessOut(1);
                err = -128;
            } else if (rc == -3) {
                FileMessOut(0);
                err = -3;
            } else if (rc == -6) {
                rc = HuCardSectorSizeGet(curSlotNo);
                if (rc > 0 && rc != 0x2000) {
                    FileMessOut(8);
                    err = -2;
                } else {
                    UnMountCnt = 0;
                    FileMessOut(5);
                    err = -6;
                }
            } else {
                err = 0;
            }
        }
    }
    ret = err;
    if (ret >= 0) {
        buf = saveBuf[curSlotNo];
        if (SLSaveFlagGet() == 0) {
            status = 0;
        } else {
            SLSerialNoGet();
            rd = HuCardRead(&curFileInfo, buf, 0xC000, 0);
            if (rd == -3) {
                FileMessOut(0);
            } else if (rd < 0) {
                FileMessOut(1);
            }
            status = rd;
        }
        ret = status;
        if (SLSaveFlagGet() != 0) {
            s32 closeRet = HuCardClose(&curFileInfo);
        }
        if (ret >= 0) {
            p = (u16 *) &saveBuf[curSlotNo][0x1692];
            sum = SLCheckSumGet(0, 0x1692);
            *p == sum;
        }
    }
    return ret;
}

s32 FileCardCopy(const char *fileName, s32 size, void *addr)
{
    s32 warnA;
    s32 warnB;
    s32 ret;
    void *buf;
    u32 byteNotUsed;
    u32 filesNotUsed;

    if (SLSaveFlagGet() == 0) {
        return 0;
    }
    SLCheckSumBoxAllSet();
    SLSaveBackup();
    ret = FileCardMount(curSlotNo);
    if (ret < 0) {
        return ret;
    }
    ret = HuCardSectorSizeGet(curSlotNo);
    if (ret < 0 && ret != 0x2000) {
        FileMessOut(8);
        return -128;
    }
    ret = HuCardFreeSpaceGet(curSlotNo, &byteNotUsed, &filesNotUsed);
    if (filesNotUsed == 0 && size > byteNotUsed) {
        FileMessOut(4);
        return -9;
    }
    if (filesNotUsed == 0) {
        FileMessOut(2);
        return -9;
    }
    if (size > byteNotUsed) {
        FileMessOut(3);
        return -9;
    }
    warnA = FileCardMesOpen(0x90007, curSlotNo + 0x90036, -1, 160);
    warnB = FileStatusMesOpen(0x9002A, curSlotNo + 0x90036, -1, 70);
    HuSRDisableF = 1;
    ret = HuCardCreate(curSlotNo, fileName, size, &curFileInfo);
    if (ret < 0) {
        FileCardMesClose(warnA);
        FileCardMesClose(warnB);
        HuSRDisableF = 0;
    }
    if (ret == -3) {
        FileMessOut(0);
        return ret;
    }
    if (ret == -6) {
        FileMessOut(5);
        return ret;
    }
    if (ret < 0) {
        FileMessOut(1);
        return ret;
    }
    SLSerialNoGet();
    buf = HuMemDirectMalloc(0, size);
    memset(buf, size, 0);
    memcpy(buf, SLEraseStr, 6);
    ret = HuCardWriteSleep(&curFileInfo, buf, size, 0);
    if (ret == 0) {
        ret = HuCardWriteSleep(&curFileInfo, addr, size, 0);
    }
    HuMemDirectFree(buf);
    if (ret < 0) {
        FileCardMesClose(warnA);
        FileCardMesClose(warnB);
        HuSRDisableF = 0;
    }
    if (ret == -3) {
        FileMessOut(0);
        return ret;
    }
    if (ret == -6) {
        FileMessOut(5);
        return ret;
    }
    if (ret < 0) {
        FileMessOut(1);
        return ret;
    }
    ret = SLStatSet(0);
    HuSRDisableF = 0;
    FileCardMesClose(warnA);
    FileCardMesClose(warnB);
    if (ret < 0) {
        return ret;
    }
    return 0;
}

s32 FileClear(HUWINID winId)
{
    s32 warnId;
    s32 ret;

    if (winId == -1) {
        warnId = HuWinWarningCreate(-10000.0f, 160.0f, 478, 94);
    } else {
        warnId = winId;
    }
    SLWinIdSet(warnId);
    do {
        ret = FileCardCopy(SLSaveFileName, SAVE_BUF_SIZE, saveBuf[curSlotNo]);
        if (ret == 0) {
            ret = 0;
            break;
        }
        ret = FileCardErrorExec(ret, warnId);
    } while (ret == -3);
    if (winId == -1) {
        SLWinIdSet(-1);
        HuWinWarningKill(warnId);
    }
    return ret;
}

s32 FileCardWrite(s32 length, const void *addr)
{
    s32 winId;
    s32 ret;

    if (SLSaveFlagGet() == 0) {
        return 0;
    }
    if (lbl_1_data_268 != -1) {
        winId = (s16) FileStatusMesOpen(lbl_1_data_268, curSlotNo + 0x90036, -1, 70);
    }
    HuSRDisableF = 1;
    HuPrcSleep(60);
    SLSerialNoGet();
    ret = HuCardWriteSleep(&curFileInfo, addr, length, 0);
    if (lbl_1_data_268 != -1) {
        FileStatusMesClose(winId);
    }
    if (ret == 0) {
        ret = SLStatSet(0);
    }
    HuSRDisableF = 0;
    return ret;
}

s32 FileSave(void)
{
    s32 rv;
    s32 ret;
    s32 stat;
    s32 wstat;
    s32 wret;
    s32 winId1;
    s32 winId2;
    u8 *buf;
    s32 closeRet;

    SLCheckSumBoxAllSet();
    SLSaveBackup();
    if (SLSaveFlagGet() == 0) {
        stat = 0;
    } else {
        ret = FileCardMount(curSlotNo);
        if (ret < 0) {
            stat = ret;
        } else {
            ret = HuCardOpen(curSlotNo, SLSaveFileName, &curFileInfo);
            if (ret == -4) {
                stat = -4;
            } else if (ret == -2) {
                FileMessOut(7);
                stat = -128;
            } else if (ret == -128) {
                FileMessOut(1);
                stat = -128;
            } else if (ret == -3) {
                FileMessOut(0);
                stat = -3;
            } else if (ret == -6) {
                ret = HuCardSectorSizeGet(curSlotNo);
                if (ret > 0 && ret != 0x2000) {
                    FileMessOut(8);
                    stat = -2;
                } else {
                    UnMountCnt = 0;
                    FileMessOut(5);
                    stat = -6;
                }
            } else {
                stat = 0;
            }
        }
    }
    rv = stat;
    if (rv == -4) {
        if (SLSerialNoCheck() == 0) {
            FileMessOut(9);
        } else {
            rv = FileCardCopy(SLSaveFileName, 0xC000, saveBuf[curSlotNo]);
            if (rv >= 0) {
                SLSerialNoGet();
            }
        }
    } else if (rv >= 0) {
        if (SLSerialNoCheck() == 0) {
            FileMessOut(9);
        } else {
            winId1 = (s16) FileCardMesOpen(0x9000B, curSlotNo + 0x90036, -1, 70);
            buf = saveBuf[curSlotNo];
            if (SLSaveFlagGet() == 0) {
                wret = 0;
            } else {
                if (lbl_1_data_268 != -1) {
                    winId2 = (s16) FileStatusMesOpen(lbl_1_data_268, curSlotNo + 0x90036, -1, 70);
                }
                HuSRDisableF = 1;
                HuPrcSleep(60);
                SLSerialNoGet();
                wstat = HuCardWriteSleep(&curFileInfo, buf, 0xC000, 0);
                if (lbl_1_data_268 != -1) {
                    FileStatusMesClose(winId2);
                }
                if (wstat == 0) {
                    wstat = SLStatSet(0);
                }
                HuSRDisableF = 0;
                wret = wstat;
            }
            rv = wret;
            FileCardMesClose(winId1);
            if (rv == -3) {
                FileMessOut(0);
            } else if (rv == -2) {
                FileMessOut(7);
            } else if (rv == -6) {
                rv = HuCardSectorSizeGet(curSlotNo);
                if (rv > 0 && rv != 0x2000) {
                    FileMessOut(8);
                } else {
                    FileMessOut(5);
                    return -6;
                }
            } else if (rv < 0) {
                FileMessOut(1);
            }
        }
    }
    if (SLSaveFlagGet() != 0) {
        closeRet = HuCardClose(&curFileInfo);
    }
    return rv;
}

s32 FileSaveMesOpen(s16 sourceWindowId, s32 statusMessageId)
{
    s32 winId;
    s32 ret;

    if (sourceWindowId == -1) {
        winId = HuWinWarningCreate(-10000.0f, 160.0f, 478, 94);
    } else {
        winId = sourceWindowId;
    }
    SLWinIdSet(winId);
    lbl_1_data_268 = statusMessageId;
    do {
        ret = FileSave();
        if (SLSerialNoCheck() != 0) {
            if (ret == 0) {
                ret = 0;
                break;
            }
        } else {
            if (ret == 0) {
                ret = -5;
                break;
            }
        }
        ret = FileCardErrorExec(ret, winId);
    } while (ret == -3);
    if (sourceWindowId == -1) {
        SLWinIdSet(-1);
        HuWinWarningKill(winId);
    }
    lbl_1_data_268 = -1;
    return ret;
}

HUWINID FileStatusMesOpen(u32 mesId, u32 insMes0, u32 insMes1, s16 posY)
{
    HuVec2f maxSize;
    HUWINID winId;

    if (insMes0 != -1) {
        HuWinInsertMesSizeGet(insMes0, 0);
    }
    if (insMes1 != -1) {
        HuWinInsertMesSizeGet(insMes1, 1);
    }
    HuWinMesMaxSizeGet(1, &maxSize, mesId);
    winId = HuWinWarningCreate(-10000.0f, posY, maxSize.x, maxSize.y);
    HuWinWarningOpen(winId);
    if (insMes0 != -1) {
        HuWinInsertMesSet(winId, insMes0, 0);
    }
    if (insMes1 != -1) {
        HuWinInsertMesSet(winId, insMes1, 1);
    }
    HuWinMesSet(winId, mesId);
    HuWinMesWait(winId);
    return winId;
}
#pragma dont_inline reset

#pragma dont_inline on
void FileStatusMesClose(HUWINID winId)
{
    if (winId >= 0) {
        HuWinWarningClose(winId);
        HuWinWarningKill(winId);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
HUWINID FileCardMesOpen(u32 mesId, u32 insMes0, u32 insMes1, s16 posY)
{
    HuVec2f maxSize;
    HUWINID winId;

    if (SLWinId == -1) {
        HuWinInit(1);
    }
    if (insMes0 != -1) {
        HuWinInsertMesSizeGet(insMes0, 0);
    }
    if (insMes1 != -1) {
        HuWinInsertMesSizeGet(insMes1, 1);
    }
    HuWinMesMaxSizeGet(1, &maxSize, mesId);
    if (SLWinId == -1) {
        winId = HuWinWarningCreate(-10000.0f, posY, maxSize.x, maxSize.y);
    } else {
        winId = SLWinId;
    }
    HuWinWarningOpen(winId);
    if (insMes0 != -1) {
        HuWinInsertMesSet(winId, insMes0, 0);
    }
    if (insMes1 != -1) {
        HuWinInsertMesSet(winId, insMes1, 1);
    }
    HuWinMesSet(winId, mesId);
    HuWinMesWait(winId);
    return winId;
}

/* Closes a temporary card message window, keeping the shared save window. */
#pragma dont_inline on
void FileCardMesClose(HUWINID winId)
{
    if (SLWinId != winId && winId >= 0) {
        HuWinWarningClose(winId);
        HuWinWarningKill(winId);
    }
}
#pragma dont_inline reset

s16 FileMessOut(s16 mode)
{
    s16 warnId;
    s16 choice;
    u32 mesId;
    u32 insertMesId;
    s32 flag;
    HUWIN *winP;
    f32 pos[2];

    choice = -1;
    insertMesId = 0;
    flag = 0;
    FileSeStop();
    if (SLWinId == -1) {
        HuWinInit(1);
    }
    switch (mode) {
        case 0:
            mesId = 0x90001;
            HuWinInsertMesSizeGet(curSlotNo + 0x90036, 0);
            insertMesId = curSlotNo + 0x90036;
            UnMountCnt = 0;
            break;
        case 1:
            mesId = 0x90004;
            HuWinInsertMesSizeGet(curSlotNo + 0x90036, 0);
            insertMesId = curSlotNo + 0x90036;
            break;
        case 2:
            HuWinInsertMesSizeGet(curSlotNo + 0x90036, 0);
            insertMesId = curSlotNo + 0x90036;
            mesId = 0x90006;
            break;
        case 3:
            mesId = 0x90005;
            HuWinInsertMesSizeGet(curSlotNo + 0x90036, 0);
            insertMesId = curSlotNo + 0x90036;
            break;
        case 4:
            mesId = 0x90035;
            HuWinInsertMesSizeGet(curSlotNo + 0x90036, 0);
            insertMesId = curSlotNo + 0x90036;
            break;
        case 5:
            HuWinInsertMesSizeGet(curSlotNo + 0x90036, 0);
            insertMesId = curSlotNo + 0x90036;
            mesId = 0x90002;
            break;
        case 6:
            mesId = 0x9001C;
            break;
        case 7:
            HuWinInsertMesSizeGet(curSlotNo + 0x90036, 0);
            insertMesId = curSlotNo + 0x90036;
            mesId = 0x90003;
            break;
        case 8:
            HuWinInsertMesSizeGet(curSlotNo + 0x90036, 0);
            insertMesId = curSlotNo + 0x90036;
            mesId = 0x90021;
            break;
        case 9:
            mesId = 0x90044;
            break;
        case 10:
            mesId = 0x90018;
            flag = 1;
            break;
        case 11:
            HuWinInsertMesSizeGet(curSlotNo + 0x90036, 0);
            insertMesId = curSlotNo + 0x90036;
            mesId = 0x9003A;
            break;
        case 12:
            mesId = 0x90026;
            break;
    }
    if (SLWinId == -1) {
        pos[0] = 478.0f;
        pos[1] = 94.0f;
        warnId = HuWinWarningCreate(-10000.0f, 160.0f, pos[0], pos[1]);
    } else {
        warnId = SLWinId;
    }
    winP = &winData[warnId];
    winP->padMask = 1;
    if (insertMesId != 0) {
        HuWinInsertMesSet(warnId, insertMesId, 0);
    }
    HuWinAttrSet(warnId, 0x10);
    HuWinWarningOpen(warnId);
    HuWinMesSet(warnId, mesId);
    HuWinMesWait(warnId);
    if (flag != 0) {
        choice = HuWinChoiceGet(warnId, 1);
        /* Only mode 10 sets flag, so this mode-5 confirmation branch is never reached. */
        if (mode == 5 && choice == 0) {
            HuWinInsertMesSet(warnId, curSlotNo + 0x90036, 0);
            HuWinMesSet(warnId, 0x9001A);
            HuWinMesWait(warnId);
            choice = HuWinChoiceGet(warnId, 1);
        }
    }
    if (mode == 11) {
        while ((HuPadBtnDown[0] & 0x100) == 0) {
            HuPrcVSleep();
        }
        HuAudFXPlay(0x27);
    }
    if (SLWinId == -1) {
        HuWinWarningClose(warnId);
        HuWinWarningKill(warnId);
    }
    return choice;
}

s32 FileCardChoice(s16 choiceFlags, s16 srcWinId)
{
    s16 choices[10];
    HuVec2f maxSize;
    s32 msgId;
    HUWINID winId;
    s16 choice;
    s16 v;
    HUWIN *w;

    v = choiceFlags & ~0x10;
    if (v == 7) {
        msgId = 0x9003F;
        choices[0] = 1;
        choices[1] = 4;
        choices[2] = 2;
    } else if (v == 13) {
        msgId = 0x90040;
        choices[0] = 1;
        choices[1] = 4;
        choices[2] = 8;
    } else if (v == 5) {
        msgId = 0x90041;
        choices[0] = 1;
        choices[1] = 4;
    }
    HuWinMesMaxSizeGet(1, &maxSize, msgId);
    w = &winData[srcWinId];
    if ((f32) w->winH < maxSize.y) {
        HuWinWarningClose(srcWinId);
        winId = HuWinWarningCreate(-10000.0f, 160.0f, (s16) maxSize.x, (s16) maxSize.y);
    } else {
        winId = srcWinId;
    }
    HuWinWarningOpen(winId);
    if ((choiceFlags & 0x10) == 0) {
        HuWinAttrSet(winId, 0x10);
    }
    HuWinMesSet(winId, msgId);
    HuWinMesWait(winId);
    choice = HuWinChoiceGet(winId, 0);
    if (srcWinId != winId) {
        HuWinWarningClose(winId);
        HuWinWarningKill(winId);
    }
    if (choice == -1) {
        return FILESEL_RESULT_CANCEL;
    }
    return choices[choice];
}
