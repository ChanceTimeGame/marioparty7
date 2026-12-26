#include "dolphin.h"
#include "math.h"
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

/* MP7 file select (SYS-050): three save boxes shown as 3D models with sprite/window overlays,
 * copy/erase/name-entry sub flows, and the memory card save/load helpers shared with MP6's
 * fileseldll. */

#define FILESEL_RESULT_CANCEL -1234
#define FILESEL_BOX_NUM 4 /* bss box array holds 4 entries; 3 are save files */
#define FILESEL_FILE_NUM 3
#define FILESEL_FILENAME_LENGTH 20

extern void OSReport(const char *msg, ...);
extern int sprintf(char *buf, const char *fmt, ...);
extern void *memcpy(void *dst, const void *src, u32 n);

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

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

/* Per-save-box 3D model work (bss_1C[3]). */
typedef struct FileMdl_s {
    /* 0x00 */ s16 model[8]; /* 0,1 box; 2..4 and 5..7 are two sets of three */
    /* 0x10 */ u8 unk10[4];
    /* 0x14 */ s16 motion[8];
    /* 0x24 */ s16 unk24;
    /* 0x26 */ s16 jointMotion;
    /* 0x28 */ s16 shown;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ f32 scale;
    /* 0x30 */ f32 unk30;
} FILEMDL; /* size 0x34 */

/* Name entry keyboard work (bss_B8). */
typedef struct NameWork_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ HUSPR_GROUPID sprGrp; /* keyboard sprites */
    /* 0x06 */ HUWINID winId; /* typed-name window */
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 bank; /* sprite bank of the keyboard cursor */
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 sel; /* selected cursor part 0..2 */
    /* 0x10 */ s16 col; /* cursor column */
    /* 0x12 */ s16 row; /* cursor row */
    /* 0x14 */ s16 mark[4]; /* press marks, cleared by NameMarkClear */
} NAMEWORK; /* size 0x1C */

extern GWCOMMON GwCommonOrig;

/* Sound effect ids started by the screen; -1 when not playing (stopped by FileSeStop). */
s32 lbl_1_data_0[5] = { -1, -1, -1, -1, -1 };
HUWINID lbl_1_data_14 = -1; /* window opened with HuWinExOpen (message window) */
HUWINID lbl_1_data_16 = -1;


/* .bss (emitted in reverse order of declaration) */
FILEBOX lbl_1_bss_1D0[FILESEL_BOX_NUM];
char lbl_1_bss_154[0x7C]; /* text built from the typed name for the window */
u16 lbl_1_bss_D4[0x40]; /* typed characters */
NAMEWORK lbl_1_bss_B8;
FILEMDL lbl_1_bss_1C[FILESEL_FILE_NUM];
s16 lbl_1_bss_18;
OMOBJ *lbl_1_bss_14; /* box model object (FileBoxModelInit) */
OMOBJ *lbl_1_bss_10; /* cursor model object (FileModelInit) */
OMOBJ *lbl_1_bss_C; /* background sprite object (FileBgInit) */
s32 lbl_1_bss_8; /* omovlstat on entry */
s32 lbl_1_bss_4; /* omovlevtno on entry */
OMOBJMAN *lbl_1_bss_0;

/* Prototypes in address order. */
void FileSeStop(void); /* 0x0000 */
void ObjectSetup(void); /* 0x00B8 */
int _prolog(void); /* 0x0268 */
void _epilog(void); /* 0x044C */
void FileselMain(void); /* 0x0498 process */
void FileMicOn(void); /* 0x08A4 */
void FileMicCheck(void); /* 0x08CC */
s32 FileselSelect(void); /* 0x09D4 */
void FileBoxCreate(void); /* 0x1208 */
void FileBoxFbCopy(s16 layerNo); /* 0x16B8 Hu3D layer hook, layer 2 */
void FileBoxUpdate(s16 boxNo); /* 0x1754 */
s32 FileselCopy(s16 boxNo); /* 0x1AE8 */
s32 FileselErase(s16 boxNo); /* 0x2134 */
void FileSoundModeInit(void); /* 0x242C */
void FileselExit(s16 boxNo, s32 selectedF); /* 0x24C8 */
f32 FileEaseSin(f32 start, f32 end, f32 time, f32 duration); /* 0x2570 */
f32 FileEaseCos(f32 start, f32 end, f32 time, f32 duration); /* 0x2658 */
f32 FileStepAvg(s16 n, f32 a, f32 b); /* 0x2750 */
void NameWinPosSync(void); /* 0x27D8 */
void NameTextSet(void); /* 0x28A4 */
void NameCursorUpdate(void); /* 0x2A48 */
void NameMarkClear(s16 no); /* 0x2BCC */
void NameCursorSet(s16 no); /* 0x2C80 */
void NameOpen(s16 no, s16 bank); /* 0x2E80 */
void NameClose(s16 no); /* 0x3294 */
s16 NameKeyboardLoop(void); /* 0x3604 */
void NameCreate(void); /* 0x4124 */
void NameCreateCall(void); /* 0x450C */
s16 NameEnterMain(s16 boxNo); /* 0x452C */
void FileCameraInit(void); /* 0x4A3C */
void FileLightInit(void); /* 0x4A60 */
void FileWinInit(void); /* 0x4AF4 */
void FileBgUpdate(OMOBJ *obj); /* 0x4C30 */
void FileBgSet(s16 mode, s16 arg); /* 0x4F28 */
void FileBgInit(OMOBJ *obj); /* 0x5068 */
void FileModelSeUpdate(OMOBJ *obj); /* 0x5158 */
void FileModelInit(OMOBJ *obj); /* 0x5230 */
void FileBoxModelUpdate(OMOBJ *obj); /* 0x5384 */
void FileBoxModelInit(OMOBJ *obj); /* 0x588C */
void FileBoxModelVisible(s16 boxNo); /* 0x5C74 -1 = all boxes */
void FileBoxModelSelect(s16 mode, s16 boxNo); /* 0x5D84 0 = hide box models, else show */
void FileBoxModelIdle(void); /* 0x6148 slides the three box models in */
void FileBoxModelLeave(s16 boxNo); /* 0x64D0 -1 = none selected */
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


/* Called from the save/load half (a separate TU originally). */
#pragma dont_inline on
void FileSeStop(void)
{
    if (lbl_1_data_0[0] != -1) {
        HuAudFXStop(lbl_1_data_0[0]);
        lbl_1_data_0[0] = -1;
    }
    if (lbl_1_data_0[1] != -1) {
        HuAudFXStop(lbl_1_data_0[1]);
        lbl_1_data_0[1] = -1;
    }
    if (lbl_1_data_0[2] != -1) {
        HuAudFXStop(lbl_1_data_0[2]);
        lbl_1_data_0[2] = -1;
    }
}
#pragma dont_inline reset
#pragma dont_inline reset

/* Creates the object manager, camera/light/windows and the three scene objects, then starts FileselMain. */
void ObjectSetup(void)
{
    s16 lang;

    OSReport("# --------------------------------------------------\n");
    OSReport("# MARIO PARTY 7 :: MP7-SYS-050 FILE SELECT\n");
    OSReport("# --------------------------------------------------\n");
    lbl_1_bss_4 = omovlevtno;
    lbl_1_bss_8 = omovlstat;
    lbl_1_bss_0 = omInitObjMan(50, 512);
    omGameSysInit(lbl_1_bss_0);
    lang = GwLanguage;
    GwCommon.language = lang;
    FileCameraInit();
    FileLightInit();
    FileWinInit();
    NameCreateCall();
    lbl_1_bss_C = omAddObjEx(lbl_1_bss_0, 0x1000, 0x20, 0x20, -1, FileBgInit);
    lbl_1_bss_10 = omAddObjEx(lbl_1_bss_0, 0x1000, 0x20, 0x20, -1, FileModelInit);
    lbl_1_bss_14 = omAddObjEx(lbl_1_bss_0, 0x1000, 0x20, 0x20, -1, FileBoxModelInit);
    HuPrcChildCreate(FileselMain, 0x3000, 0x3000, 0, HuPrcCurrentGet());
    OSReport("%d\n", 5778);
}

int _prolog(void)
{
    const VoidFunc *ctors = _ctors;
    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    ObjectSetup();
    return 0;
}

void _epilog(void)
{
    const VoidFunc *dtors = _dtors;
    while (*dtors != 0) {
        (**dtors)();
        dtors++;
    }
}

HUWINID lbl_1_data_7E = -1; /* warning window used by FileMicCheck */

void FileselMain(void)
{
    s32 abortF = 1;
    s32 result;
    s16 i;
    s16 dirId;
    OMOVLHIS *his0;
    OMOVLHIS *his1;

    SLSaveFlagSet(1);
    HuAudBGMPlay(2);
    if (lbl_1_data_0[3] == -1) {
        lbl_1_data_0[3] = HuAudFXPlay(0x388);
    }
    WipeCreate(1, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuAudFXPlay(0x387);
    FileMicCheck();
    result = FileBoxInit(-1);
    if (result == -2) {
        goto finish;
    }
    if (result == -1) {
        FileBgSet(0, 0);
        GwCommon = GwCommonOrig;
        FileselExit(0, 0);
        SLSaveFlagSet(0);
        abortF = 0;
        goto finish;
    }
    HuWinExOpen(lbl_1_data_14);
    while (1) {
        result = FileselSelect();
        if (result == FILESEL_RESULT_CANCEL) {
            goto finish;
        }
        if (result == -3) {
            result = FileBoxInit(-1);
            if (result == -2) {
                goto finish;
            }
            if (result == -1) {
                FileBgSet(0, 0);
                GwCommon = GwCommonOrig;
                FileselExit(0, 0);
                SLSaveFlagSet(0);
                break;
            }
            for (i = 0; i < 3; i++) {
                FileBoxUpdate(i);
            }
            continue;
        }
        if (result == -1) {
            FileBgSet(0, 0);
            GwCommon = GwCommonOrig;
            FileselExit(0, 0);
            SLSaveFlagSet(0);
            abortF = 0;
            goto finish;
        }
        SLSaveFlagSet(1);
        FileBgSet(0, 0);
        FileselExit(result, 1);
        break;
    }
    abortF = 0;
finish:
    HuDataDirClose(0x1060000);
    HuDataDirClose(0x2B0000);
    HuDataDirClose(0x2D0000);
    if (abortF == 0) {
        his0 = omOvlHisGet(0);
        omOvlHisChg(0, his0->ovl, 1, result);
        dirId = HuDataDirReadAsync(0xB70000);
    } else {
        his1 = omOvlHisGet(0);
        omOvlHisChg(0, his1->ovl, 0, 0);
        dirId = HuDataDirReadAsync(0xF00000);
    }
    if (lbl_1_data_0[3] != -1) {
        HuAudFXFadeOut(lbl_1_data_0[3], 1000);
        lbl_1_data_0[3] = -1;
    }
    HuAudFadeOut(1000);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    if (SLSaveFlagGet() == 0) {
        FileMicOn();
    }
    while (HuDataGetAsyncStat(dirId) == 0) {
        HuPrcVSleep();
    }
    GXSetPixelFmt(0, 0);
    for (i = 0; i < FILESEL_BOX_NUM; i++) {
        HuMemDirectFree(lbl_1_bss_1D0[i].texAnim);
    }
    if (abortF != 0) {
        omOvlReturnEx(1, 1);
    } else {
        if (OSGetSoundMode() == 0) {
            msmSysSetOutputMode(0);
        } else if (GwCommon.outputMode == 2) {
            msmSysSetOutputMode(2);
        } else {
            msmSysSetOutputMode(1);
        }
        omOvlCallEx(0x67, 1, 0, 0);
    }
    while (1) {
        HuPrcVSleep();
    }
}

#pragma dont_inline on
void FileMicOn(void)
{
    HuMCMicSet(1);
    HuMCMicGet();
}
#pragma dont_inline reset

#pragma dont_inline on
void FileMicCheck(void)
{
    HuMCMicSet(1);
    HuMCInit(0);
    if (HuMCMount(1) == 0) {
        HuMCClose();
        return;
    }
    HuMCClose();
    if (lbl_1_data_7E == -1) {
        lbl_1_data_7E = HuWinWarningCreate(-10000.0f, 160.0f, 478, 146);
    }
    HuWinWarningOpen(lbl_1_data_7E);
    HuWinAttrSet(lbl_1_data_7E, 0x10);
    HuWinMesSet(lbl_1_data_7E, 0x90045);
    HuWinMesWait(lbl_1_data_7E);
    HuWinWarningClose(lbl_1_data_7E);
    HuWinWarningKill(lbl_1_data_7E);
    lbl_1_data_7E = -1;
}
#pragma dont_inline reset

/* Box selection loop. Result: box no, -1 cancel, -3 card changed, -1234 abort. */
s32 FileselSelect(void)
{
    s16 boxNo = 0;
    s16 filled;
    s16 i;
    s32 choice;
    s16 dir;
    s16 timer;
    s16 prev;
    s16 lang;
    s64 time;

    if (lbl_1_bss_4 == 1) {
        if ((u32) lbl_1_bss_8 == 0) {
            lbl_1_bss_8 = 0;
        }
        if ((u32) lbl_1_bss_8 >= 2) {
            lbl_1_bss_8 = 2;
        }
        boxNo = lbl_1_bss_8;
        lbl_1_bss_4 = 0;
        lbl_1_bss_8 = 0;
    }
    FileBgSet(1, 0);
    FileBoxModelIdle();
retry:
    i = filled = 0;
    for (; i < FILESEL_FILE_NUM; i++) {
        if (lbl_1_bss_1D0[i].hasSave != 0) {
            filled++;
        }
    }
    lbl_1_bss_1D0[boxNo].unk12 = 1;
    HuWinMesSet(lbl_1_data_14, 0x90008);
    HuWinMesWait(lbl_1_data_14);
    HuWinMesSet(lbl_1_data_16, 0x20004);
    HuWinDispOn(lbl_1_data_16);
    timer = 0;
    while (1) {
        HuPrcVSleep();
        if (UnMountCnt != 0) {
            HuWinMesSet(lbl_1_data_14, 0x90026);
            HuWinMesWait(lbl_1_data_14);
            UnMountCnt = 0;
            goto cardChanged;
        }
        dir = 0;
        if ((HuPadBtnDown[0] & 0x1100) != 0) {
            HuAudFXPlay(0x27);
            HuWinDispOff(lbl_1_data_16);
            SLCurBoxNoSet(boxNo);
            if (lbl_1_bss_1D0[boxNo].hasSave != 0) {
                if (filled >= 3) {
                    HuWinMesSet(lbl_1_data_14, 0x9003C);
                } else {
                    HuWinMesSet(lbl_1_data_14, 0x9003D);
                }
                HuWinMesWait(lbl_1_data_14);
                choice = (s16) HuWinChoiceGet(lbl_1_data_14, -1);
                if (UnMountCnt != 0) {
                    HuWinMesSet(lbl_1_data_14, 0x90026);
                    HuWinMesWait(lbl_1_data_14);
                    UnMountCnt = 0;
                    goto cardChanged;
                }
                if (choice == -1) {
                    goto retry;
                }
                if (choice == 0) {
                    SLCommonLoad();
                    lang = GwLanguage;
                    GwCommon.language = lang;
                    goto done;
                }
                if ((filled >= 3 && choice == 1) || (filled < 3 && choice == 2)) {
                    lbl_1_bss_1D0[boxNo].unk12 = 2;
                    choice = FileselErase(boxNo);
                    lbl_1_bss_1D0[boxNo].unk12 = 1;
                    if (choice == FILESEL_RESULT_CANCEL || choice == -4 || choice == -5) {
                        goto cardChanged;
                    }
                    if (choice == -1) {
                        goto cancel;
                    }
                    goto retry;
                }
                lbl_1_bss_1D0[boxNo].unk12 = 3;
                choice = FileselCopy(boxNo);
                lbl_1_bss_1D0[boxNo].unk12 = 1;
                if (choice == -4 || choice == -5) {
                    goto cardChanged;
                }
                if (choice == -1) {
                    goto cancel;
                }
                goto retry;
            }
            UnMountCnt = 0;
            FileSoundModeInit();
            choice = NameEnterMain(boxNo);
            if (choice == FILESEL_RESULT_CANCEL) {
                goto retry;
            }
            if (UnMountCnt != 0) {
                HuWinMesSet(lbl_1_data_14, 0x90026);
                HuWinMesWait(lbl_1_data_14);
                UnMountCnt = 0;
                goto cardChanged;
            }
            if (FileTestOpen() == 0) {
                time = OSGetTime();
                SLSaveDataMake(1, &time);
                SLCommonSet();
                for (i = 0; i < FILESEL_FILE_NUM; i++) {
                    if (i != boxNo) {
                        SLSaveEmptySet(curSlotNo, i);
                    }
                }
                if (lbl_1_data_0[2] == -1) {
                    lbl_1_data_0[2] = HuAudFXPlay(0x37D);
                }
                choice = FileClear(-1);
                if (lbl_1_data_0[2] != -1) {
                    HuAudFXStop(lbl_1_data_0[2]);
                    lbl_1_data_0[2] = -1;
                }
                if (choice == FILESEL_RESULT_CANCEL || choice == -4 || choice == -5) {
                    goto cardChanged;
                }
                if (choice == -1) {
                    goto cancel;
                }
            } else {
                time = OSGetTime();
                SLSaveDataMake(0, &time);
                SLCommonSet();
                if (lbl_1_data_0[2] == -1) {
                    lbl_1_data_0[2] = HuAudFXPlay(0x37D);
                }
                choice = FileSaveMesOpen(-1, 0x9002A);
                if (lbl_1_data_0[2] != -1) {
                    HuAudFXStop(lbl_1_data_0[2]);
                    lbl_1_data_0[2] = -1;
                }
                if (choice == FILESEL_RESULT_CANCEL || choice == -4 || choice == -5) {
                    goto cardChanged;
                }
                if (choice == -1) {
                    goto cancel;
                }
            }
            lbl_1_bss_1D0[boxNo].hasSave = 1;
            lbl_1_bss_1D0[boxNo].lastBoard = -1;
            lbl_1_bss_1D0[boxNo].playCount = 0;
            OSTicksToCalendarTime(GwCommon.time, &lbl_1_bss_1D0[boxNo].saveTime);
            FileBoxUpdate(boxNo);
            goto done;
        } else if ((HuPadBtnDown[0] & 0x200) != 0) {
            HuAudFXPlay(0x28);
            boxNo = FILESEL_RESULT_CANCEL;
            goto done;
        }
        if (timer++ < 10) {
            continue;
        }
        timer = 10;
        if (HuPadDStkDown[0] & 8) {
            dir = -1;
            timer = 0;
        }
        if (HuPadDStkDown[0] & 4) {
            dir = 1;
            timer = 0;
        }
        if (dir == 0) {
            continue;
        }
        prev = boxNo;
        boxNo += dir;
        if (boxNo < 0) {
            boxNo = 2;
        }
        if (boxNo > 2) {
            boxNo = 0;
        }
        HuAudFXPlay(0x25);
        lbl_1_bss_1D0[boxNo].unk12 = 1;
        lbl_1_bss_1D0[prev].unk12 = 0;
    }
done:
    return boxNo;
cardChanged:
    HuWinHomeClear(lbl_1_data_14);
    HuWinDispOff(lbl_1_data_16);
    FileBoxModelLeave(-1);
    for (i = 0; i < FILESEL_FILE_NUM; i++) {
        lbl_1_bss_1D0[i].unk12 = 0;
    }
    HuPrcSleep(30);
    return -3;
cancel:
    HuWinHomeClear(lbl_1_data_14);
    FileBoxModelLeave(-1);
    return -1;
}

void FileBoxCreate(void)
{
    FILEBOX *box;
    HUSPR_GROUPID grp;
    HUSPRID spr;
    ANIMDATA *frameAnim;
    ANIMDATA *nameAnim;
    ANIMDATA *digitAnim;
    ANIMDATA *dateAnim;
    HUWINID win;
    HUWIN *w;
    s16 i;
    s16 j;

    frameAnim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0017, 0x10000000, 2));
    nameAnim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0018, 0x10000000, 2));
    digitAnim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0019, 0x10000000, 2));
    dateAnim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D001A, 0x10000000, 2));
    for (i = 0; i < FILESEL_BOX_NUM; i++) {
        box = &lbl_1_bss_1D0[i];
        grp = box->sprGrp = HuSprGrpCreate(30);
        spr = HuSprCreate(frameAnim, 900, 0);
        HuSprGrpMemberSet(grp, 0, spr);
        spr = HuSprCreate(nameAnim, 800, 0);
        HuSprGrpMemberSet(grp, 1, spr);
        spr = HuSprCreate(dateAnim, 800, 0);
        HuSprGrpMemberSet(grp, 2, spr);
        for (j = 0; j < 10; j++) {
            spr = HuSprCreate(digitAnim, 800, 0);
            HuSprGrpMemberSet(grp, j + 3, spr);
        }
        for (j = 0; j < 5; j++) {
            spr = HuSprCreate(digitAnim, 800, 0);
            HuSprGrpMemberSet(grp, j + 13, spr);
        }
        HuSprPosSet(grp, 0, 148.0f, 0.0f);
        HuSprScaleSet(grp, 0, 1.15f, 1.25f);
        HuSprPosSet(grp, 1, 36.0f, 2.0f);
        HuSprPosSet(grp, 2, 75.0f, 24.0f);
        for (j = 0; j < 10; j++) {
            HuSprPosSet(grp, j + 3, j * 12 + 72, 2.0f);
        }
        for (j = 0; j < 5; j++) {
            HuSprPosSet(grp, j + 13, (j + 2) * 12 + 72, 24.0f);
        }
        HuSprGrpPosSet(grp, -8.0f, i * 128 + 40);
        win = box->winId = HuWinCreate(58.0f, 2.0f + (i * 128 + 40 - 36.0f), 256, 32, 0);
        box->texAnim = HuSprAnimMake(320, 80, 0);
        box->texBuf = box->texAnim->bmp->data = HuMemDirectMallocNum(0, GXGetTexBufferSize(320, 80, 6, 0, 0), 0x10000000);
        HuWinBGTPLvlSet(win, 0.0f);
        HuWinMesSpeedSet(win, 0);
        w = &winData[win];
        w->mesRectX = 0;
        w->mesRectY = 0;
        HuWinPriSet(win, 800);
        HuWinAttrSet(win, 1);
        HuWinDrawNoSet(win, 127);
        HuSprGrpDrawNoSet(grp, 127);
        FileBoxUpdate(i);
    }
    Hu3DLayerHookSet(2, FileBoxFbCopy);
}

void FileBoxFbCopy(s16 layerNo)
{
    FILEBOX *box;
    s16 i;

    for (i = 0; i < FILESEL_BOX_NUM; i++) {
        box = &lbl_1_bss_1D0[i];
        Hu3DFbCopyExec(0, (i % 3) * 128, 320, 80, GX_TF_RGBA8, 0, box->texBuf);
    }
}

#pragma dont_inline on
void FileBoxUpdate(s16 boxNo)
{
    FILEBOX *box = &lbl_1_bss_1D0[boxNo];
    OSCalendarTime *time = &box->saveTime;
    HUSPR_GROUPID grp = box->sprGrp;
    HUWINID win = box->winId;
    char buf[0x10];
    s16 i;

    HuSprBankSet(grp, 1, boxNo % 3);
    if (box->hasSave == 0) {
        HuWinInsertMesSet(win, 0x90033, 0);
        HuWinMesSet(win, 0x90042);
        for (i = 0; i < 10; i++) {
            HuSprAttrReset(grp, i + 3, HUSPR_ATTR_DISPOFF);
            HuSprBankSet(grp, i + 3, 12);
        }
        HuSprBankSet(grp, 5, 11);
        HuSprBankSet(grp, 8, 11);
        for (i = 0; i < 5; i++) {
            HuSprAttrSet(grp, i + 13, HUSPR_ATTR_DISPOFF);
            HuSprBankSet(grp, i + 13, 0);
        }
        HuSprAttrReset(grp, 13, HUSPR_ATTR_DISPOFF);
    } else {
        HuWinInsertMesSet(win, (u32)box->name, 0);
        HuWinMesSet(win, 0x90042);
        HuSprBankSet(grp, 5, 11);
        HuSprBankSet(grp, 8, 11);
        sprintf(buf, "%02d", time->mon + 1);
        for (i = 0; i < 2; i++) {
            HuSprBankSet(grp, i + 3, buf[i] & 0xF);
        }
        sprintf(buf, "%02d", time->mday);
        for (i = 0; i < 2; i++) {
            HuSprBankSet(grp, i + 6, buf[i] & 0xF);
        }
        sprintf(buf, "%04d", time->year);
        for (i = 0; i < 4; i++) {
            HuSprBankSet(grp, i + 9, buf[i] & 0xF);
        }
        if (box->playCount == 0) {
            box->playCount = 0;
        }
        if (box->playCount >= 99999) {
            box->playCount = 99999;
        }
        sprintf(buf, "%d", box->playCount);
        for (i = 0; i < 5; i++) {
            HuSprAttrSet(grp, i + 13, HUSPR_ATTR_DISPOFF);
            HuSprBankSet(grp, i + 13, 0);
        }
        for (i = 0; i < 5; i++) {
            if (buf[i] == 0) {
                break;
            }
            HuSprAttrReset(grp, i + 13, HUSPR_ATTR_DISPOFF);
            HuSprBankSet(grp, i + 13, buf[i] & 0xF);
        }
    }
}
#pragma dont_inline reset

/* Keyboard cell valid mask, 7 rows x 15 columns. */
s16 lbl_1_data_8E[1][7][15] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0,
};

/* Keyboard cell codes (ASCII, 0x10 = blank, 0xE0x = window icons, 0xFFF0 = end). */
u16 lbl_1_data_160[1][7][15] = {
    0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x10, 0x10, 0x10, 0x10,
    0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x10, 0x10, 0x10, 0x10,
    0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x86, 0x10, 0x10, 0x10, 0x10,
    0xC2, 0xC3, 0x5B, 0x5C, 0x7E, 0x7F, 0x3C, 0x3D, 0x5F, 0x5D, 0x5E, 0x82, 0x85, 0x7D, 0x10,
    0xE03, 0xE04, 0xE05, 0xE06, 0xE09, 0xE07, 0xE01, 0xE0B, 0xE12, 0xE13, 0x10, 0x10, 0xFFF0, 0xFFF0, 0xFFF0,
};
s16 lbl_1_data_232 = -1; /* BG state last passed to FileBgSet */
Vec lbl_1_data_234[3] = { { 0.0f, 430.0f, 800.0f }, { 0.0f, 320.0f, 800.0f }, { 0.0f, 210.0f, 800.0f } };
char lbl_1_data_258[16] = "ci8Ticket01";

/* Copy flow: the first empty box is the target, left/right on the stick cycles between empty boxes. */
s32 FileselCopy(s16 boxNo)
{
    s16 dst = 0;
    s16 i;
    s16 timer;
    s32 ret;
    s16 dir;
    s16 emptyNum = 0;
    s16 prev = 0;
    u8 *src;

    FileBgSet(1, 1);
    HuWinInsertMesSet(lbl_1_data_14, (u32) lbl_1_bss_1D0[boxNo].name, 0);
    HuWinMesSet(lbl_1_data_14, 0x9000E);
    HuWinMesWait(lbl_1_data_14);
    HuWinMesSet(lbl_1_data_16, 0x20003);
    HuWinDispOn(lbl_1_data_16);
    for (i = 0; i < FILESEL_FILE_NUM; i++) {
        if (lbl_1_bss_1D0[i].hasSave == 0) {
            break;
        }
    }
    dst = i;
    emptyNum = 0;
    prev = i;
    for (i = 0; i < FILESEL_FILE_NUM; i++) {
        if (lbl_1_bss_1D0[i].hasSave == 0) {
            emptyNum++;
        }
    }
    lbl_1_bss_1D0[dst].unk12 = 1;
    timer = 0;
    while (1) {
        if (emptyNum > 1 && timer++ >= 10) {
            timer = 10;
            dir = 0;
            if (HuPadDStkDown[0] & 8) {
                dir = -1;
                timer = 0;
            } else if (HuPadDStkDown[0] & 4) {
                dir = 1;
                timer = 0;
            }
            if (dir != 0) {
                HuAudFXPlay(0x25);
                prev = dst;
                do {
                    dst += dir;
                    if (dst < 0) {
                        dst = 2;
                    }
                    if (dst > 2) {
                        dst = 0;
                    }
                } while (lbl_1_bss_1D0[dst].hasSave != 0);
                lbl_1_bss_1D0[dst].unk12 = 1;
                lbl_1_bss_1D0[prev].unk12 = 0;
            }
        }
        if (UnMountCnt != 0) {
            UnMountCnt = 0;
            HuWinHomeClear(lbl_1_data_16);
            HuWinMesSet(lbl_1_data_14, 0x90026);
            HuWinMesWait(lbl_1_data_14);
            lbl_1_bss_1D0[dst].unk12 = 0;
            FileBgSet(1, 0);
            return -4;
        }
        if (HuPadBtnDown[0] & 0x100) {
            HuAudFXPlay(0x27);
            break;
        }
        if (HuPadBtnDown[0] & 0x200) {
            HuAudFXPlay(0x28);
            goto cancel;
        }
        HuPrcVSleep();
    }
    HuWinHomeClear(lbl_1_data_14);
    HuWinHomeClear(lbl_1_data_16);
    FileBoxModelSelect(0, dst);
    lbl_1_bss_1D0[dst].unk12 = 0;
    src = saveBuf[curSlotNo] + SLBoxDataOffsetGet(boxNo);
    memcpy(saveBuf[curSlotNo] + SLBoxDataOffsetGet(dst), src, 0x1692);
    if (lbl_1_data_0[0] == -1) {
        lbl_1_data_0[0] = HuAudFXPlay(0x37D);
    }
    ret = FileSaveMesOpen(-1, 0x90028);
    if (lbl_1_data_0[0] != -1) {
        HuAudFXStop(lbl_1_data_0[0]);
        lbl_1_data_0[0] = -1;
    }
    if (ret == FILESEL_RESULT_CANCEL) {
        ret = -4;
    }
    if (ret == 0) {
        HuAudFXPlay(0x37E);
        lbl_1_bss_1D0[dst].hasSave = 1;
        lbl_1_bss_1D0[dst].lastBoard = lbl_1_bss_1D0[boxNo].lastBoard;
        lbl_1_bss_1D0[dst].saveTime = lbl_1_bss_1D0[boxNo].saveTime;
        lbl_1_bss_1D0[dst].playCount = lbl_1_bss_1D0[boxNo].playCount;
        memcpy(lbl_1_bss_1D0[dst].name, lbl_1_bss_1D0[boxNo].name, 0x11);
        FileBoxUpdate(dst);
        FileBoxModelVisible(dst);
        FileBoxModelSelect(1, dst);
        HuWinMesSet(lbl_1_data_14, 0x90010);
        HuWinMesWait(lbl_1_data_14);
        FileBgSet(1, 0);
    } else {
        FileBoxModelSelect(1, dst);
    }
    return ret;
cancel:
    lbl_1_bss_1D0[dst].unk12 = 0;
    FileBgSet(1, 0);
    HuWinHomeClear(lbl_1_data_16);
    return FILESEL_RESULT_CANCEL;
}

/* work[0] = mode (0 slide in, 1 slide out), work[1] = timer, work[2] = duration, work[3] = sprite
 * group. */
s32 FileselErase(s16 boxNo)
{
    HUWIN *w;
    s32 ret;

    w = &winData[lbl_1_data_14];
    FileBgSet(1, 2);
    HuWinInsertMesSet(lbl_1_data_14, (u32) lbl_1_bss_1D0[boxNo].name, 0);
    HuWinMesSet(lbl_1_data_14, 0x90013);
    HuWinMesWait(lbl_1_data_14);
    HuWinChoiceSet(lbl_1_data_14, -1);
    while (w->stat != 0) {
        if (UnMountCnt != 0) {
            UnMountCnt = 0;
            HuWinMesSet(lbl_1_data_14, 0x90026);
            HuWinMesWait(lbl_1_data_14);
            FileBgSet(1, 0);
            return -4;
        }
        HuPrcVSleep();
    }
    ret = w->choice;
    HuWinHomeClear(lbl_1_data_14);
    if (UnMountCnt != 0) {
        UnMountCnt = 0;
        HuWinMesSet(lbl_1_data_14, 0x90026);
        HuWinMesWait(lbl_1_data_14);
        FileBgSet(1, 0);
        return -4;
    }
    if (ret == 0) {
        if (lbl_1_data_0[1] == -1) {
            lbl_1_data_0[1] = HuAudFXPlay(0x37F);
        }
        SLSaveEmptySet(curSlotNo, boxNo);
        ret = FileSaveMesOpen(-1, 0x90029);
        if (lbl_1_data_0[1] != -1) {
            HuAudFXStop(lbl_1_data_0[1]);
            lbl_1_data_0[1] = -1;
        }
        if (ret == 0) {
            HuAudFXPlay(0x380);
            FileBoxModelSelect(0, boxNo);
            lbl_1_bss_1D0[boxNo].hasSave = 0;
            lbl_1_bss_1D0[boxNo].unk12 = 1;
            FileBoxUpdate(boxNo);
            FileBoxModelVisible(boxNo);
            FileBoxModelSelect(1, boxNo);
            HuWinMesSet(lbl_1_data_14, 0x90016);
            HuWinMesWait(lbl_1_data_14);
            FileBgSet(1, 0);
        }
    } else {
        FileBgSet(1, 0);
        ret = 0;
    }
    return ret;
}

void FileSoundModeInit(void)
{
    GwCommon = GwCommonOrig;
    if (OSGetSoundMode() == 0) {
        GwCommon.outputMode = 0;
    } else {
        GwCommon.outputMode = 1;
    }
    HuMCMicSet(1);
    HuMCMicGet();
}

#pragma dont_inline on
void FileselExit(s16 boxNo, s32 selectedF)
{
    s16 i;

    for (i = 0; i < 3; i++) {
        lbl_1_bss_1D0[i].unk12 = 0;
    }
    HuWinDispOff(lbl_1_data_16);
    HuWinExClose(lbl_1_data_14);
    HuAudFXPlay(0x387);
    if (selectedF == 0) {
        FileBoxModelLeave(-1);
    } else {
        FileBoxModelLeave(boxNo);
    }
}
#pragma dont_inline reset

f32 FileEaseSin(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / duration * time) / 180.0);
}

f32 FileEaseCos(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / duration * time) / 180.0));
}

#pragma dont_inline on
f32 FileStepAvg(s16 n, f32 a, f32 b)
{
    if (a == b || n <= 1) {
        return b;
    }
    return (b + a * (n - 1)) / n;
}

void NameWinPosSync(void)
{
    NAMEWORK *work = &lbl_1_bss_B8;
    HUSPR_GROUP *grp = &HuSprGrpData[work->sprGrp];
    HUSPRITE *spr = &HuSprData[grp->sprId[4]];
    Vec pos;

    pos.x = grp->pos.x + spr->pos.x - 210.0f - 1.0f;
    pos.y = grp->pos.y + spr->pos.y - 10.0f;
    HuWinPosSet(work->winId, pos.x, pos.y);
}

void NameTextSet(void)
{
    NAMEWORK *work = &lbl_1_bss_B8;
    HUSPR_GROUP *grp = &HuSprGrpData[work->sprGrp];
    s16 i;
    s16 n;

    for (i = 0; i < 0x78; i++) {
        lbl_1_bss_154[i] = 0;
    }
    i = 0;
    n = 0;
    for (; i < 0x3C; i++) {
        if (lbl_1_bss_D4[i] > 0xFF) {
            lbl_1_bss_154[n++] = (lbl_1_bss_D4[i] & 0xFF00) >> 8;
            lbl_1_bss_154[n++] = lbl_1_bss_D4[i];
        } else {
            lbl_1_bss_154[n++] = lbl_1_bss_D4[i];
        }
    }
    HuWinDispOn(work->winId);
    HuWinAttrSet(work->winId, 0x800);
    HuWinMesSet(work->winId, (u32) lbl_1_bss_154);
    HuWinMesSpeedSet(work->winId, 0);
}

void NameCursorUpdate(void)
{
    HUSPRITE *spr;
    HUSPR_GROUP *grp;
    NAMEWORK *work2;
    HuVec2f pos;
    s16 i;
    NAMEWORK *work;

    work = &lbl_1_bss_B8;
    for (i = 0; i < 4; i++) {
        if (++work->mark[i] >= 5) {
            work->mark[i] = 10;
            if (i == 0) {
                HuSprBankSet(work->sprGrp, 1, 0);
            }
            if (i == 1) {
                HuSprBankSet(work->sprGrp, 2, 2);
            }
            i == 2;
            i == 3;
        }
    }
    work2 = &lbl_1_bss_B8;
    grp = &HuSprGrpData[work2->sprGrp];
    spr = &HuSprData[grp->sprId[4]];
    pos.x = grp->pos.x + spr->pos.x - 210.0f - 1.0f;
    pos.y = grp->pos.y + spr->pos.y - 10.0f;
    HuWinPosSet(work2->winId, pos.x, pos.y);
}

void NameMarkClear(s16 no)
{
    NAMEWORK *work = &lbl_1_bss_B8;

    work->mark[no] = 0;
    if (no == 0) {
        HuSprBankSet(work->sprGrp, 1, 1);
    }
    if (no == 1) {
        HuSprBankSet(work->sprGrp, 2, 3);
    }
    no == 2;
    no == 3;
}

void NameCursorSet(s16 no)
{
    NAMEWORK *work = &lbl_1_bss_B8;
    s16 x;
    s16 y;

    work->obj->objFunc = NULL;
    if (no == 0) {
        HuWinDispOff(work->winId);
        HuSprGrpAttrSet(work->sprGrp, HUSPR_ATTR_DISPOFF);
        return;
    }
    HuSprGrpAttrReset(work->sprGrp, HUSPR_ATTR_DISPOFF);
    HuSprBankSet(work->sprGrp, 4, work->bank);
    HuSprAttrSet(work->sprGrp, 6, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(work->sprGrp, 7, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(work->sprGrp, 8, HUSPR_ATTR_DISPOFF);
    if (work->sel == 0) {
        HuSprAttrReset(work->sprGrp, 6, HUSPR_ATTR_DISPOFF);
    }
    if (work->sel == 1) {
        HuSprAttrReset(work->sprGrp, 7, HUSPR_ATTR_DISPOFF);
    }
    if (work->sel == 2) {
        HuSprAttrReset(work->sprGrp, 8, HUSPR_ATTR_DISPOFF);
    }
    HuSprAttrSet(work->sprGrp, 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(work->sprGrp, 2, HUSPR_ATTR_DISPOFF);
    if (work->col >= 12 && work->row == 6) {
        x = 138;
        y = 90;
        HuSprBankSet(work->sprGrp, 5, 0);
    } else {
        x = work->col * 22 - 154;
        y = work->row * 28 - 84;
        HuSprBankSet(work->sprGrp, 5, 0);
    }
    HuSprPosSet(work->sprGrp, 5, x, y);
    work->obj->objFunc = (OMOBJFUNC)NameCursorUpdate;
}

void NameOpen(s16 no, s16 bank)
{
    NAMEWORK *work2;
    HUSPR_GROUP *grp;
    Vec pos;
    f32 res;
    s16 i;
    s16 j;
    s16 n;
    NAMEWORK *work;

    work = &lbl_1_bss_B8;
    for (i = 0; i < 0x3C; i++) {
        lbl_1_bss_D4[i] = 0;
    }
    for (i = 0; i < 0x78; i++) {
        lbl_1_bss_154[i] = 0;
    }
    lbl_1_bss_D4[0] = 0xBF;
    work->bank = bank;
    work->unkC = no;
    work->unk8 = 0;
    work->sel = 0;
    work->col = 0;
    work->row = 0;
    for (i = 0; i < 3; i++) {
        work->mark[i] = 10;
    }
    work2 = &lbl_1_bss_B8;
    grp = &HuSprGrpData[work2->sprGrp];
    for (j = 0; j < 0x78; j++) {
        lbl_1_bss_154[j] = 0;
    }
    j = 0;
    n = 0;
    for (; j < 0x3C; j++) {
        if (lbl_1_bss_D4[j] > 0xFF) {
            lbl_1_bss_154[n++] = (lbl_1_bss_D4[j] & 0xFF00) >> 8;
            lbl_1_bss_154[n++] = lbl_1_bss_D4[j];
        } else {
            lbl_1_bss_154[n++] = lbl_1_bss_D4[j];
        }
    }
    HuWinDispOn(work2->winId);
    HuWinAttrSet(work2->winId, 0x800);
    HuWinMesSet(work2->winId, (u32) lbl_1_bss_154);
    HuWinMesSpeedSet(work2->winId, 0);
    NameCursorSet(1);
    HuSprGrpPosSet(work->sprGrp, 864.0f, 220.0f);
    for (i = 0; i <= 20; i++) {
        HuPrcVSleep();
        if ((f32) i <= 0.0f) {
            res = 864.0f;
        } else if ((f32) i >= 20.0f) {
            res = 288.0f;
        } else {
            res = 864.0 + (288.0 - 864.0) * sin(M_PI * (4.5f * (f32) i) / 180.0);
        }
        pos.x = res;
        pos.y = 220.0f;
        HuSprGrpPosSet(work->sprGrp, pos.x, pos.y);
    }
}

void NameClose(s16 no)
{
    NAMEWORK *work = &lbl_1_bss_B8;
    HuVec2f pos;
    f32 res0, res1;
    s16 i;

    HuSprGrpPosSet(work->sprGrp, 288.0f, 220.0f);
    if (no == 1) {
        for (i = 0; i <= 20; i++) {
            HuPrcVSleep();
            if ((f32) i <= 0.0f) {
                res0 = 288.0f;
            } else if ((f32) i >= 20.0f) {
                res0 = -288.0f;
            } else {
                res0 = 288.0 + -576.0 * (1.0 - cos(M_PI * (4.5f * (f32) i) / 180.0));
            }
            pos.x = res0;
            pos.y = 220.0f;
            HuSprGrpPosSet(work->sprGrp, pos.x, pos.y);
        }
    } else {
        for (i = 0; i <= 20; i++) {
            HuPrcVSleep();
            if ((f32) i <= 0.0f) {
                res1 = 288.0f;
            } else if ((f32) i >= 20.0f) {
                res1 = 864.0f;
            } else {
                res1 = 288.0 + 576.0 * (1.0 - cos(M_PI * (4.5f * (f32) i) / 180.0));
            }
            pos.x = res1;
            pos.y = 220.0f;
            HuSprGrpPosSet(work->sprGrp, pos.x, pos.y);
        }
    }
    NameCursorSet(0);
}
#pragma dont_inline reset

/* Runs name entry for one box. Returns 0 when a name was entered, FILESEL_RESULT_CANCEL when backed out. */
/* One keyboard step. Returns 0 nothing, 1 moved, 2 confirm, 3 confirm refused (empty name), 4 backspace at start,
 * 5 character added, 6 character removed. Actions: 5 add, 6 delete, 2 confirm, 7 page change, 8 cursor move. */
/* Inlinable copies of NameTextSet/NameMarkClear (the originals sit in a dont_inline region). */
static inline void NameTextSetInline(void)
{
    NAMEWORK *work = &lbl_1_bss_B8;
    HUSPR_GROUP *grp = &HuSprGrpData[work->sprGrp];
    s16 i;
    s16 n;

    for (i = 0; i < 0x78; i++) {
        lbl_1_bss_154[i] = 0;
    }
    i = 0;
    n = 0;
    for (; i < 0x3C; i++) {
        if (lbl_1_bss_D4[i] > 0xFF) {
            lbl_1_bss_154[n++] = (lbl_1_bss_D4[i] & 0xFF00) >> 8;
            lbl_1_bss_154[n++] = lbl_1_bss_D4[i];
        } else {
            lbl_1_bss_154[n++] = lbl_1_bss_D4[i];
        }
    }
    HuWinDispOn(work->winId);
    HuWinAttrSet(work->winId, 0x800);
    HuWinMesSet(work->winId, (u32) lbl_1_bss_154);
    HuWinMesSpeedSet(work->winId, 0);
}

static inline void NameMarkClearInline(s16 no)
{
    NAMEWORK *work = &lbl_1_bss_B8;

    work->mark[no] = 0;
    if (no == 0) {
        HuSprBankSet(work->sprGrp, 1, 1);
    }
    if (no == 1) {
        HuSprBankSet(work->sprGrp, 2, 3);
    }
    no == 2;
    no == 3;
}

s16 NameKeyboardLoop(void)
{
    NAMEWORK *work = &lbl_1_bss_B8;
    s16 posX;
    s16 posY;
    s16 moveX = 0;
    s16 moveY = 0;
    s16 action = 0;
    s16 ret = 0;
    s16 maxLen = 8;
    s16 padNo = 0;
    s16 pageNum = 1;
    s16 j;

    if (work->bank == 0) {
        maxLen = 8;
    }
    if (work->bank == 1) {
        maxLen = 10;
    }
    if (work->bank == 2) {
        maxLen = 0x12;
    }
    padNo = work->unkC;
    if (HuPadDStkDown[padNo] & 1) {
        HuAudFXPlay(0x25);
        moveX = -1;
        action = 8;
    } else if (HuPadDStkDown[padNo] & 2) {
        HuAudFXPlay(0x25);
        moveX = 1;
        action = 8;
    } else if (HuPadDStkDown[padNo] & 8) {
        HuAudFXPlay(0x25);
        moveY = -1;
        action = 8;
    } else if (HuPadDStkDown[padNo] & 4) {
        HuAudFXPlay(0x25);
        moveY = 1;
        action = 8;
    } else if (pageNum > 1 && (HuPadBtnDown[padNo] & 0x40)) {
        HuAudFXPlay(0x2C);
        if (--work->sel <= -1) {
            work->sel += pageNum;
        }
        NameMarkClearInline(0);
        action = 7;
    } else if (pageNum > 1 && (HuPadBtnDown[padNo] & 0x20)) {
        HuAudFXPlay(0x2C);
        if (++work->sel >= pageNum) {
            work->sel -= pageNum;
        }
        NameMarkClearInline(1);
        action = 7;
    } else if (HuPadBtnDown[padNo] & 0x200) {
        HuAudFXPlay(0x28);
        action = 6;
    } else if (HuPadBtnDown[padNo] & 0x1000) {
        HuAudFXPlay(0x25);
        work->col = 13;
        work->row = 6;
        action = 8;
    } else if (HuPadBtnDown[padNo] & 0x100) {
        switch (lbl_1_data_160[work->sel][work->row][work->col]) {
            case 0xFFF0:
                action = 2;
                break;
            default:
                HuAudFXPlay(0x26);
                action = 5;
                break;
        }
    }
    if (action == 0) {
        return 0;
    }
    ret = 1;
    if (action == 5) {
        if (work->unk8 < maxLen) {
            lbl_1_bss_D4[work->unk8] = lbl_1_data_160[work->sel][work->row][work->col];
            work->unk8++;
            lbl_1_bss_D4[work->unk8] = 0xBF;
            lbl_1_bss_D4[work->unk8 + 1] = 0;
            if (work->unk8 >= maxLen) {
                work->col = 13;
                work->row = 6;
                work->unk8 = maxLen;
                lbl_1_bss_D4[work->unk8] = 0;
                action = 8;
            }
            ret = 5;
        } else {
            action = 8;
        }
        NameTextSetInline();
    }
    if (action == 6) {
        work->unk8--;
        if (work->unk8 < 0) {
            work->unk8 = 0;
            ret = 4;
        } else {
            lbl_1_bss_D4[work->unk8] = 0xBF;
            lbl_1_bss_D4[work->unk8 + 1] = 0;
            ret = 6;
        }
        NameTextSetInline();
    }
    if (action == 2) {
        if (work->unk8 == 0) {
            ret = 3;
        } else {
            for (j = 0; j < work->unk8; j++) {
                if (lbl_1_bss_D4[j] == 0x10 || lbl_1_bss_D4[j] == 0x20 || lbl_1_bss_D4[j] == 0x40) {
                    continue;
                }
                break;
            }
            if (j == work->unk8) {
                ret = 3;
            } else {
                ret = 2;
            }
        }
    }
    if (action == 8 || action == 7) {
        do {
            work->col += moveX;
            if (work->col <= -1) {
                work->col += 15;
            }
            if (work->col >= 15) {
                work->col -= 15;
            }
            work->row += moveY;
            if (work->row <= -1) {
                work->row += 7;
            }
            if (work->row >= 7) {
                work->row -= 7;
            }
            if (moveY != 0 && lbl_1_data_8E[work->sel][work->row][work->col] == 0) {
                work->col = 13;
                work->row = 6;
            }
        } while (lbl_1_data_8E[work->sel][work->row][work->col] != 1);
        if (work->col >= 12 && work->row == 6) {
            posX = 0x8A;
            posY = 0x5A;
            HuSprBankSet(work->sprGrp, 5, 1);
        } else {
            posX = work->col * 0x16 - 0x9A;
            posY = work->row * 0x1C - 0x54;
            HuSprBankSet(work->sprGrp, 5, 0);
        }
        HuSprPosSet(work->sprGrp, 5, posX, posY);
    }
    if (action == 7) {
        HuSprAttrSet(work->sprGrp, 6, 4);
        HuSprAttrSet(work->sprGrp, 7, 4);
        HuSprAttrSet(work->sprGrp, 8, 4);
        if (work->sel == 0) {
            HuSprAttrReset(work->sprGrp, 6, 4);
        }
        if (work->sel == 1) {
            HuSprAttrReset(work->sprGrp, 7, 4);
        }
        if (work->sel == 2) {
            HuSprAttrReset(work->sprGrp, 8, 4);
        }
    }
    return ret;
}

void NameCreate(void)
{
    NAMEWORK *work = &lbl_1_bss_B8;
    HUSPR_GROUPID grp;
    ANIMDATA *anim;
    HUSPRID spr;
    HUWINID win;
    HUWIN *w;

    grp = work->sprGrp = HuSprGrpCreate(20);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0000, 0x10000000, 2));
    spr = HuSprCreate(anim, 500, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0001, 0x10000000, 2));
    spr = HuSprCreate(anim, 400, 0);
    HuSprGrpMemberSet(grp, 1, spr);
    spr = HuSprCreate(anim, 400, 2);
    HuSprGrpMemberSet(grp, 2, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0002, 0x10000000, 2));
    spr = HuSprCreate(anim, 200, 0);
    HuSprGrpMemberSet(grp, 3, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0003, 0x10000000, 2));
    spr = HuSprCreate(anim, 200, 0);
    HuSprGrpMemberSet(grp, 4, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0004, 0x10000000, 2));
    spr = HuSprCreate(anim, 200, 0);
    HuSprGrpMemberSet(grp, 5, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0007, 0x10000000, 2));
    spr = HuSprCreate(anim, 300, 0);
    HuSprGrpMemberSet(grp, 6, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0007, 0x10000000, 2));
    spr = HuSprCreate(anim, 300, 0);
    HuSprGrpMemberSet(grp, 7, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0007, 0x10000000, 2));
    spr = HuSprCreate(anim, 300, 0);
    HuSprGrpMemberSet(grp, 8, spr);
    win = work->winId = HuWinExCreateFrame(0.0f, 0.0f, 420, 32, -1, 0);
    HuWinDispOff(win);
    HuWinPriSet(win, 100);
    HuWinBGTPLvlSet(win, 0.0f);
    w = &winData[win];
    w->mesRectX = 0;
    w->mesRectY = 0;
    work->obj = omAddObjEx(lbl_1_bss_0, 0x1000, 0x10, 0x10, -1, NULL);
    HuSprGrpPosSet(grp, 288.0f, 220.0f);
    HuSprPosSet(grp, 0, 0.0f, -16.0f);
    HuSprPosSet(grp, 1, 0.0f, -16.0f);
    HuSprPosSet(grp, 2, 0.0f, -16.0f);
    HuSprPosSet(grp, 3, 138.0f, 90.0f);
    HuSprPosSet(grp, 4, 0.0f, -136.0f);
    NameCursorSet(0);
}

void NameCreateCall(void)
{
    NameCreate();
}

/* NameClose with FileEaseCos. */
static inline void NameCloseInline(s16 no)
{
    NAMEWORK *work = &lbl_1_bss_B8;
    Vec pos;
    s16 i;

    HuSprGrpPosSet(work->sprGrp, 288.0f, 220.0f);
    if (no == 1) {
        for (i = 0; i <= 20; i++) {
            HuPrcVSleep();
            pos.x = FileEaseCos(288.0f, -288.0f, i, 20.0f);
            pos.y = 220.0f;
            HuSprGrpPosSet(work->sprGrp, pos.x, pos.y);
        }
    } else {
        for (i = 0; i <= 20; i++) {
            HuPrcVSleep();
            pos.x = FileEaseCos(288.0f, 864.0f, i, 20.0f);
            pos.y = 220.0f;
            HuSprGrpPosSet(work->sprGrp, pos.x, pos.y);
        }
    }
    NameCursorSet(0);
}

s16 NameEnterMain(s16 boxNo)
{
    s16 result;
    s16 i;

    NameOpen(0, 0);
    HuWinMesSet(lbl_1_data_14, 0x90009);
    HuWinMesSet(lbl_1_data_16, 0x20003);
    HuWinDispOn(lbl_1_data_16);
    while (1) {
        HuPrcVSleep();
        result = NameKeyboardLoop();
        if (result == 3) {
            HuAudFXPlay(0x29);
            continue;
        }
        if (result == 2) {
            HuAudFXPlay(0x27);
            for (i = 0; i < 0x11; i++) {
                GwCommon.unk10[i] = lbl_1_bss_1D0[boxNo].name[i] = 0;
            }
            for (i = 0; i < 0x11; i++) {
                if (lbl_1_bss_154[i] == 0xBF) {
                    break;
                }
                if (lbl_1_bss_154[i] == 0) {
                    break;
                }
                GwCommon.unk10[i] = lbl_1_bss_1D0[boxNo].name[i] = lbl_1_bss_154[i];
            }
            result = 0;
            break;
        }
        if (result == 4) {
            result = FILESEL_RESULT_CANCEL;
            break;
        }
    }
    HuWinHomeClear(lbl_1_data_16);
    HuWinHomeClear(lbl_1_data_14);
    if (result == 0) {
        NameCloseInline(1);
    } else {
        NameCloseInline(0);
    }
    return result;
}

void FileCameraInit(void)
{
    Hu3DCameraCreate(1);
}

void FileLightInit(void)
{
    HU3D_LIGHTID light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);

    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
}

void FileWinInit(void)
{
    HuWinInit(0);
    HuWinMesLanguageSet(GwLanguage);
    HuWinMesRead();
    lbl_1_data_14 = HuWinExCreateFrame(16.0f, 380.0f, 160, 64, -1, 7);
    lbl_1_data_16 = HuWinExCreateFrame(16.0f, 346.0f, 544, 32, -1, 0);
    HuWinAttrSet(lbl_1_data_14, 0x800);
    HuWinAttrSet(lbl_1_data_16, 0x800);
    HuWinActivePadSet(lbl_1_data_14, 1);
    HuWinActivePadSet(lbl_1_data_16, 1);
    HuWinMesSpeedSet(lbl_1_data_14, 0);
    HuWinMesSpeedSet(lbl_1_data_16, 0);
    HuWinBGTPLvlSet(lbl_1_data_16, 0.0f);
}

void FileBgUpdate(OMOBJ *obj)
{
    Vec pos;
    f32 dur0, res0, time0;
    f32 dur1, res1, time1;

    switch (obj->work[0]) {
        case 0:
            dur0 = obj->work[2];
            time0 = obj->work[1];
            if (time0 <= 0.0f) {
                res0 = 104.0f;
            } else if (time0 >= dur0) {
                res0 = -472.0f;
            } else {
                res0 = 104.0f + (-472.0f - 104.0f) * (1.0 - cos(M_PI * (90.0f / dur0 * time0) / 180.0));
            }
            pos.x = res0;
            pos.y = 60.0f;
            HuSprGrpPosSet(obj->work[3], pos.x, pos.y);
            break;
        case 1:
            dur1 = obj->work[2];
            time1 = obj->work[1];
            if (time1 <= 0.0f) {
                res1 = -472.0f;
            } else if (time1 >= dur1) {
                res1 = 104.0f;
            } else {
                res1 = -472.0f + (104.0f - -472.0f) * sin(M_PI * (90.0f / dur1 * time1) / 180.0);
            }
            pos.x = res1;
            pos.y = 60.0f;
            HuSprGrpPosSet(obj->work[3], pos.x, pos.y);
            break;
    }
    if (++obj->work[1] > obj->work[2]) {
        obj->objFunc = NULL;
    }
}

#pragma dont_inline on
void FileBgSet(s16 mode, s16 arg)
{
    OMOBJ *bg = lbl_1_bss_C;
    s16 i;

    if (mode == 1 && lbl_1_data_232 == arg) {
        return;
    }
    bg->work[0] = mode;
    bg->work[1] = 0;
    bg->work[2] = 10;
    bg->objFunc = FileBgUpdate;
    if (mode != 0) {
        lbl_1_data_232 = arg;
        HuSprGrpPosSet(bg->work[3], 999.0f, 60.0f);
        for (i = 0; i < 3; i++) {
            HuSprAttrSet(bg->work[3], i, HUSPR_ATTR_DISPOFF);
        }
        HuSprAttrReset(bg->work[3], arg, HUSPR_ATTR_DISPOFF);
    } else {
        HuSprGrpPosSet(bg->work[3], 104.0f, 60.0f);
    }
}
#pragma dont_inline reset

void FileBgInit(OMOBJ *obj)
{
    HUSPR_GROUPID grp;
    HUSPRID spr;
    ANIMDATA *anim;
    s16 i;

    grp = obj->work[3] = HuSprGrpCreate(10);
    for (i = 0; i < 3; i++) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0x2D0008 + i, 0x10000000, 2));
        spr = HuSprCreate(anim, 1100, 0);
        HuSprGrpMemberSet(grp, i, spr);
    }
    HuSprGrpPosSet(grp, 999.0f, 999.0f);
    HuSprGrpAttrSet(grp, HUSPR_ATTR_DISPOFF);
    lbl_1_data_232 = -1;
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

void FileModelSeUpdate(OMOBJ *obj)
{
    f32 time = Hu3DMotionTimeGet(obj->mdlId[2]);

    if (time >= 25.0f && obj->work[0] == 0) {
        obj->work[0] = 1;
        HuAudFXPlay(0x38A);
    }
    if (time >= 120.0f && obj->work[1] == 0) {
        obj->work[1] = 1;
        HuAudFXPlay(0x389);
    }
    if (time <= 10.0f) {
        obj->work[0] = 0;
        obj->work[1] = 0;
    }
}

void FileModelInit(OMOBJ *obj)
{
    s16 i;

    for (i = 0; i < 3; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x2D000B + i, 0x10000000, 2));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DModelCameraSet(obj->mdlId[i], 1);
        Hu3DModelLayerSet(obj->mdlId[i], 5);
        Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
    }
    Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = FileModelSeUpdate;
    omSetStatBit(obj, 0x100);
}

/* Inlinable copy of FileStepAvg (defined later, in a dont_inline region). */
static inline f32 FileStepAvgInline(s16 n, f32 a, f32 b)
{
    if (a == b || n <= 1) {
        return b;
    }
    return (b + a * (n - 1)) / n;
}

void FileBoxModelUpdate(OMOBJ *obj)
{
    FILEMDL *mdl;
    FILEBOX *box;
    f32 s;
    HuVecF pos;
    HuVecF scl;
    s16 i;
    s16 j;

    for (i = 0; i < 3; i++) {
        mdl = &lbl_1_bss_1C[i];
        box = &lbl_1_bss_1D0[i];
        s = mdl->scale = FileStepAvgInline(5, mdl->scale, 0.9f);
        if (obj->work[3] == 1) {
            Hu3DModelScaleSet(mdl->model[0], s, s, s);
            Hu3DModelScaleSet(mdl->model[1], s, s, s);
            Hu3DModelPosGet(mdl->model[0], &pos);
            Hu3DModelScaleGet(mdl->model[0], &scl);
            for (j = 0; j < 3; j++) {
                Hu3DModelPosSet(mdl->model[j + 2], pos.x, pos.y, pos.z - 2.0f);
                Hu3DModelScaleSet(mdl->model[j + 2], 0.92f, 0.92f, 0.92f);
                Hu3DModelAttrSet(mdl->model[j + 2], 1);
                Hu3DModelPosSet(mdl->model[j + 5], pos.x, pos.y, pos.z - 2.0f);
                Hu3DModelScaleSet(mdl->model[j + 5], 0.92f, 0.92f, 0.92f);
                Hu3DModelAttrSet(mdl->model[j + 5], 1);
            }
        } else {
            Hu3DModelPosGet(mdl->model[0], &pos);
            Hu3DModelScaleGet(mdl->model[0], &scl);
            for (j = 0; j < 3; j++) {
                Hu3DModelPosSet(mdl->model[j + 2], pos.x, pos.y, pos.z - 2.0f);
                Hu3DModelScaleSetV(mdl->model[j + 2], &scl);
                Hu3DModelAttrSet(mdl->model[j + 2], 1);
                Hu3DModelPosSet(mdl->model[j + 5], pos.x, pos.y, pos.z - 2.0f);
                Hu3DModelScaleSetV(mdl->model[j + 5], &scl);
                Hu3DModelAttrSet(mdl->model[j + 5], 1);
            }
        }
        if (box->hasSave == 0) {
            j = 2;
        } else {
            j = 5;
        }
        switch (box->unk12) {
            case 0:
                Hu3DModelAttrSet(mdl->model[j], 1);
                Hu3DModelAttrSet(mdl->model[j + 1], 1);
                Hu3DModelAttrSet(mdl->model[j + 2], 1);
                mdl->shown = 0;
                break;
            case 1:
                Hu3DModelAttrReset(mdl->model[j], 1);
                Hu3DModelAttrSet(mdl->model[j + 1], 1);
                Hu3DModelAttrSet(mdl->model[j + 2], 1);
                if (mdl->shown == 0) {
                    mdl->scale = 1.1f;
                    mdl->unk30 = 1.0f;
                }
                mdl->shown = 1;
                break;
            case 3:
                Hu3DModelAttrSet(mdl->model[j], 1);
                Hu3DModelAttrReset(mdl->model[j + 1], 1);
                Hu3DModelAttrSet(mdl->model[j + 2], 1);
                mdl->shown = 0;
                break;
            case 2:
                Hu3DModelAttrSet(mdl->model[j], 1);
                Hu3DModelAttrSet(mdl->model[j + 1], 1);
                Hu3DModelAttrReset(mdl->model[j + 2], 1);
                mdl->shown = 0;
                break;
        }
    }
}

void FileBoxModelInit(OMOBJ *obj)
{
    FILEMDL *mdl = NULL;
    s16 i;
    s16 j;

    for (i = 0; i < 3; i++) {
        mdl = &lbl_1_bss_1C[i];
        mdl->shown = 0;
        mdl->unk2A = 0;
        mdl->scale = 0.9f;
        mdl->unk30 = 0.9f;
        mdl->model[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x2D000E, 0x10000000, 2));
        mdl->motion[0] = Hu3DMotionIDGet(mdl->model[0]);
        mdl->jointMotion = Hu3DJointMotion(mdl->model[0], HuDataSelHeapReadNum(0x2D000F, 0x10000000, 2));
        mdl->model[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x2D0010, 0x10000000, 2));
        mdl->motion[1] = Hu3DMotionIDGet(mdl->model[1]);
        mdl->model[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0x2D0011, 0x10000000, 2));
        mdl->motion[2] = Hu3DMotionIDGet(mdl->model[2]);
        mdl->model[3] = Hu3DModelCreate(HuDataSelHeapReadNum(0x2D0015, 0x10000000, 2));
        mdl->motion[3] = Hu3DMotionIDGet(mdl->model[3]);
        mdl->model[4] = Hu3DModelCreate(HuDataSelHeapReadNum(0x2D0013, 0x10000000, 2));
        mdl->motion[4] = Hu3DMotionIDGet(mdl->model[4]);
        mdl->model[5] = Hu3DModelCreate(HuDataSelHeapReadNum(0x2D0012, 0x10000000, 2));
        mdl->motion[5] = Hu3DMotionIDGet(mdl->model[5]);
        mdl->model[6] = Hu3DModelCreate(HuDataSelHeapReadNum(0x2D0016, 0x10000000, 2));
        mdl->motion[6] = Hu3DMotionIDGet(mdl->model[6]);
        mdl->model[7] = Hu3DModelCreate(HuDataSelHeapReadNum(0x2D0014, 0x10000000, 2));
        mdl->motion[7] = Hu3DMotionIDGet(mdl->model[7]);
        for (j = 0; j < 8; j++) {
            Hu3DModelPosSet(mdl->model[j], 9999.0f, 9999.0f, 9999.0f);
            Hu3DModelScaleSet(mdl->model[j], 1.0f, 1.0f, 1.0f);
            Hu3DModelCameraSet(mdl->model[j], 1);
            Hu3DModelLayerSet(mdl->model[j], 5);
            if (j <= 1) {
                Hu3DMotionShiftSet(mdl->model[j], mdl->motion[j], 0.0f, 0.0f, 0x40000002);
            } else {
                Hu3DModelAttrSet(mdl->model[j], 1);
                Hu3DMotionShiftSet(mdl->model[j], mdl->motion[j], 0.0f, 0.0f, 0x40000001);
            }
        }
    }
    FileBoxCreate();
    Hu3DAnimCreate(lbl_1_bss_1D0[0].texAnim, lbl_1_bss_1C[0].model[0], lbl_1_data_258);
    Hu3DAnimCreate(lbl_1_bss_1D0[1].texAnim, lbl_1_bss_1C[1].model[0], lbl_1_data_258);
    Hu3DAnimCreate(lbl_1_bss_1D0[2].texAnim, lbl_1_bss_1C[2].model[0], lbl_1_data_258);
    lbl_1_bss_18 = 0;
    obj->objFunc = FileBoxModelUpdate;
    omSetStatBit(obj, 0x100);
}

void FileBoxModelVisible(s16 boxNo)
{
    OMOBJ *obj = lbl_1_bss_14;
    FILEMDL *mdl;
    s16 i;

    if (boxNo == -1) {
        for (i = 0; i < 3; i++) {
            mdl = &lbl_1_bss_1C[i];
            if (lbl_1_bss_1D0[i].hasSave != 0) {
                Hu3DModelAttrSet(mdl->model[1], 1);
            } else {
                Hu3DModelAttrReset(mdl->model[1], 1);
            }
        }
    } else {
        mdl = &lbl_1_bss_1C[boxNo];
        if (lbl_1_bss_1D0[boxNo].hasSave != 0) {
            Hu3DModelAttrSet(mdl->model[1], 1);
        } else {
            Hu3DModelAttrReset(mdl->model[1], 1);
        }
    }
}

void FileBoxModelSelect(s16 mode, s16 boxNo)
{
    OMOBJ *obj = lbl_1_bss_14;
    FILEMDL *mdl = &lbl_1_bss_1C[boxNo];
    s16 i;
    f32 scale, res0, res1;

    if (mode == 0) {
        obj->work[3] = 0;
        HuPrcVSleep();
        HuAudFXPlay(0x382);
        for (i = 0; i <= 10; i++) {
            HuPrcVSleep();
            if ((f32) i <= 0.0f) {
                res0 = 1.0f;
            } else if ((f32) i >= 10.0f) {
                res0 = 0.0f;
            } else {
                res0 = 1.0f + (0.0f - 1.0f) * (1.0 - cos(M_PI * (90.0f / 10.0f * (f32) i) / 180.0));
            }
            scale = res0;
            scale = 0.9f * scale;
            Hu3DModelScaleSet(mdl->model[0], scale, scale, scale);
            Hu3DModelScaleSet(mdl->model[1], scale, scale, scale);
        }
    } else {
        HuAudFXPlay(0x381);
        for (i = 0; i <= 10; i++) {
            HuPrcVSleep();
            scale = FileEaseSin(0.0f, 1.0f, i, 10.0f);
            scale = 0.9f * scale;
            Hu3DModelScaleSet(mdl->model[0], scale, scale, scale);
            Hu3DModelScaleSet(mdl->model[1], scale, scale, scale);
        }
        HuPrcVSleep();
        obj->work[3] = 1;
    }
}

void FileBoxModelIdle(void)
{
    OMOBJ *obj = lbl_1_bss_14;
    FILEMDL *mdl;
    HuVecF pos;
    f32 end, res, scale;
    s16 i, j;

    if (lbl_1_bss_18 != 1) {
        obj->work[3] = 1;
        FileBoxModelVisible(-1);
        for (i = 0; i <= 60; i++) {
            for (j = 0; j < 3; j++) {
                mdl = &lbl_1_bss_1C[j];
                if (i - j * 10 == 0) {
                    Hu3DMotionShiftSet(mdl->model[0], mdl->jointMotion, 0.0f, 0.0f, 0);
                    Hu3DMotionShiftSpeedSet(mdl->model[0], 3.5f);
                }
                end = lbl_1_data_234[j].x;
                if ((f32) (i - j * 10) <= 0.0f) {
                    res = 1000.0f;
                } else if ((f32) (i - j * 10) >= 30.0f) {
                    res = end;
                } else {
                    res = 1000.0 + (end - 1000.0f) * sin(M_PI * (90.0f / 30.0f * (f32) (i - j * 10)) / 180.0);
                }
                pos.x = res;
                pos.y = lbl_1_data_234[j].y;
                pos.z = lbl_1_data_234[j].z;
                Hu3DModelPosSetV(mdl->model[0], &pos);
                Hu3DModelPosSetV(mdl->model[1], &pos);
                scale = 0.9f;
                Hu3DModelScaleSet(mdl->model[0], scale, scale, scale);
                Hu3DModelScaleSet(mdl->model[1], scale, scale, scale);
            }
            HuPrcVSleep();
        }
        lbl_1_bss_18 = 1;
    }
}

void FileBoxModelLeave(s16 boxNo)
{
    OMOBJ *obj = lbl_1_bss_14;
    FILEMDL *mdl;
    HuVecF pos;
    f32 scale, res0, res1, res2, y;
    s16 i, j;

    if (lbl_1_bss_18 != 0) {
        obj->work[3] = 0;
        HuPrcVSleep();
        if (boxNo == -1) {
            HuAudFXPlay(0x382);
        } else {
            HuAudFXPlay(0x385);
        }
        for (i = 0; i <= 10; i++) {
            HuPrcVSleep();
            for (j = 0; j < 3; j++) {
                mdl = &lbl_1_bss_1C[j];
                if (j != boxNo) {
                    if ((f32) i <= 0.0f) {
                        res0 = 1.0f;
                    } else if ((f32) i >= 10.0f) {
                        res0 = 0.0f;
                    } else {
                        res0 = 1.0f + (0.0f - 1.0f) * (1.0 - cos(M_PI * (90.0f / 10.0f * (f32) i) / 180.0));
                    }
                    scale = res0;
                    scale = 0.9f * scale;
                    Hu3DModelScaleSet(mdl->model[0], scale, scale, scale);
                    Hu3DModelScaleSet(mdl->model[1], scale, scale, scale);
                }
            }
        }
        if (boxNo != -1) {
            mdl = &lbl_1_bss_1C[boxNo];
            Hu3DMotionShiftSet(mdl->model[0], mdl->motion[0], 0.0f, 0.0f, 0);
            Hu3DMotionShiftSet(mdl->model[1], mdl->motion[1], 0.0f, 0.0f, 0);
            Hu3DModelPosGet(mdl->model[0], &pos);
            for (i = 0; i <= 180; i++) {
                HuPrcVSleep();
                if ((f32) i <= 0.0f) {
                    res1 = 0.9f;
                } else if ((f32) i >= 180.0f) {
                    res1 = 0.0f;
                } else {
                    res1 = 0.9f + (0.0f - 0.9f) * (1.0 - cos(M_PI * (90.0f / 180.0f * (f32) i) / 180.0));
                }
                scale = res1;
                Hu3DModelScaleSet(mdl->model[0], scale, scale, scale);
                y = pos.y;
                if ((f32) i <= 0.0f) {
                    res2 = y;
                } else if ((f32) i >= 180.0f) {
                    res2 = 320.0f;
                } else {
                    res2 = y + (320.0f - y) * (1.0 - cos(M_PI * (90.0f / 180.0f * (f32) i) / 180.0));
                }
                scale = res2;
                Hu3DModelPosSet(mdl->model[0], pos.x, scale, pos.z);
            }
        }
        lbl_1_bss_18 = 0;
    }
}
