#include "dolphin.h"
#include "math.h"
#include "REL/mdmini7dll.h"

/* mdmini7dll: the Minigame Cruise menu (MP7-SYS). It asks for the number of controllers, the
 * characters and the cruise, then calls the overlay of the cruise. main.c is the menu; sub.c has
 * easing and model movement, message windows and the particle model. Functions are in address
 * order. */

/* Sprite sheets of the menu, in the order of MiniAnim. */
s32 MiniSprFileTbl[38] = {
    0x00B40011, 0x00B40012, 0x00B40013, 0x00B40014, 0x00B40015, 0x00B40016,
    0x00B40017, 0x00B40018, 0x00B40019, 0x00B4001A, 0x00B4001B, 0x00B4001C,
    0x00B4001D, 0x00B4001E, 0x00B4001F, 0x00B40020, 0x00B40021, 0x00B40022,
    0x00B40023, 0x00B40025, 0x00B40024, 0x00B40026, 0x00B40027, 0x00B40028,
    0x00B40029, 0x00B4002A, 0x00B4002B, 0x00B4002C, 0x00B4002D, 0x00B4002E,
    0x00B40030, 0x00B4002F, 0x00B40031, 0x00B40032, 0x00B40033, 0x00B40034,
    0x00B40035, 0x00B40011,
};
/* Member count of each sprite group of MiniGrp. */
s8 MiniGrpMemberNumTbl[43] = {
    1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 6,
    4, 16, 2, 4, 4, 4, 4, 4, 4, 4, 4,
};
/* The sprites of the menu; MiniSprInit changes the two sheets of the locked characters. */
MDMINI_SPRENTRY MiniSprTbl[125] = {
    { 0, 0, 23, 90, 0 },
    { 1, 0, 24, 90, 0 },
    { 2, 0, 25, 90, 0 },
    { 3, 0, 26, 90, 0 },
    { 4, 0, 0, 80, 0 },
    { 4, 1, 1, 80, 0 },
    { 4, 2, 2, 80, 0 },
    { 5, 0, 0, 80, 0 },
    { 5, 1, 1, 80, 0 },
    { 5, 2, 2, 80, 0 },
    { 6, 0, 0, 80, 0 },
    { 6, 1, 1, 80, 0 },
    { 6, 2, 2, 80, 0 },
    { 7, 0, 0, 80, 0 },
    { 7, 1, 1, 80, 0 },
    { 7, 2, 2, 80, 0 },
    { 8, 0, 0, 80, 0 },
    { 8, 1, 1, 80, 0 },
    { 8, 2, 2, 80, 0 },
    { 9, 0, 0, 80, 0 },
    { 9, 1, 1, 80, 0 },
    { 9, 2, 2, 80, 0 },
    { 10, 0, 0, 80, 0 },
    { 10, 1, 1, 80, 0 },
    { 10, 2, 2, 80, 0 },
    { 11, 0, 0, 80, 0 },
    { 11, 1, 1, 80, 0 },
    { 11, 2, 2, 80, 0 },
    { 12, 0, 0, 80, 0 },
    { 12, 1, 17, 80, 0 },
    { 13, 0, 0, 80, 0 },
    { 13, 1, 18, 80, 0 },
    { 14, 0, 0, 80, 0 },
    { 14, 1, 19, 80, 0 },
    { 15, 0, 0, 80, 0 },
    { 15, 1, 20, 80, 0 },
    { 16, 0, 0, 80, 0 },
    { 16, 1, 21, 80, 0 },
    { 17, 0, 0, 80, 0 },
    { 17, 1, 22, 80, 0 },
    { 18, 0, 0, 80, 0 },
    { 18, 1, 3, 80, 0 },
    { 19, 0, 0, 80, 0 },
    { 19, 1, 4, 80, 0 },
    { 20, 0, 0, 80, 0 },
    { 20, 1, 5, 80, 0 },
    { 21, 0, 0, 80, 0 },
    { 21, 1, 6, 80, 0 },
    { 22, 0, 0, 80, 0 },
    { 22, 1, 7, 80, 0 },
    { 23, 0, 0, 80, 0 },
    { 23, 1, 8, 80, 0 },
    { 24, 0, 0, 80, 0 },
    { 24, 1, 9, 80, 0 },
    { 25, 0, 0, 80, 0 },
    { 25, 1, 10, 80, 0 },
    { 26, 0, 0, 80, 0 },
    { 26, 1, 11, 80, 0 },
    { 27, 0, 0, 80, 0 },
    { 27, 1, 12, 80, 0 },
    { 28, 0, 0, 80, 0 },
    { 28, 1, 13, 80, 0 },
    { 29, 0, 0, 80, 0 },
    { 29, 1, 14, 80, 0 },
    { 30, 0, 27, 70, 0 },
    { 31, 0, 28, 70, 0 },
    { 31, 1, 29, 70, 0 },
    { 31, 2, 30, 70, 0 },
    { 31, 3, 31, 70, 0 },
    { 31, 4, 32, 70, 0 },
    { 31, 5, 33, 70, 0 },
    { 32, 0, 34, 0, 0 },
    { 32, 1, 34, 0, 1 },
    { 32, 2, 34, 0, 2 },
    { 32, 3, 34, 0, 3 },
    { 33, 0, 35, 5, 0 },
    { 33, 1, 35, 5, 0 },
    { 33, 2, 35, 5, 0 },
    { 33, 3, 35, 5, 0 },
    { 33, 4, 35, 5, 0 },
    { 33, 5, 35, 5, 0 },
    { 33, 6, 35, 5, 0 },
    { 33, 7, 35, 5, 0 },
    { 33, 8, 35, 5, 0 },
    { 33, 9, 35, 5, 0 },
    { 33, 10, 35, 5, 0 },
    { 33, 11, 35, 5, 0 },
    { 33, 12, 35, 5, 0 },
    { 33, 13, 35, 5, 0 },
    { 33, 14, 35, 5, 0 },
    { 33, 15, 35, 5, 0 },
    { 34, 0, 36, 20, 0 },
    { 34, 1, 36, 20, 0 },
    { 35, 0, 36, 12, 0 },
    { 35, 1, 36, 15, 0 },
    { 35, 2, 34, 10, 2 },
    { 35, 3, 34, 10, 3 },
    { 36, 0, 36, 12, 0 },
    { 36, 1, 36, 15, 0 },
    { 36, 2, 34, 10, 2 },
    { 36, 3, 34, 10, 3 },
    { 37, 0, 36, 12, 0 },
    { 37, 1, 36, 15, 0 },
    { 37, 2, 34, 10, 2 },
    { 37, 3, 34, 10, 3 },
    { 38, 0, 36, 12, 0 },
    { 38, 1, 36, 15, 0 },
    { 38, 2, 34, 10, 2 },
    { 38, 3, 34, 10, 3 },
    { 39, 0, 36, 12, 0 },
    { 39, 1, 36, 15, 0 },
    { 39, 2, 34, 10, 2 },
    { 39, 3, 34, 10, 3 },
    { 40, 0, 36, 12, 0 },
    { 40, 1, 36, 15, 0 },
    { 40, 2, 34, 10, 2 },
    { 40, 3, 34, 10, 3 },
    { 41, 0, 36, 12, 0 },
    { 41, 1, 36, 15, 0 },
    { 41, 2, 34, 10, 2 },
    { 41, 3, 34, 10, 3 },
    { 42, 0, 36, 12, 0 },
    { 42, 1, 36, 15, 0 },
    { 42, 2, 34, 10, 2 },
    { 42, 3, 34, 10, 3 },
};
/* Number plate bank of each slot: [0] 4 players, [1] 8 players (never used here). */
s8 MiniPlayerBankTbl[2][8] = {
    { 0, 1, 2, 3, 4, 5, 6, 7 },
    { 4, 6, 8, 10, 5, 7, 9, 11 },
};
/* Frame colours: the outer frame pulses from the first to the second one, the inner frame has the third. */
GXColor MiniColorTbl[11][3] = {
    { { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
    { { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
    { { 0xFF, 0xB2, 0xB4, 0x00 }, { 0xFF, 0x0F, 0x14, 0x00 }, { 0xFF, 0x0F, 0x14, 0x00 } }, /* player 1 */
    { { 0xAE, 0xDC, 0xFF, 0x00 }, { 0x10, 0x97, 0xFF, 0x00 }, { 0x10, 0x97, 0xFF, 0x00 } }, /* player 2 */
    { { 0xB0, 0xF6, 0xB3, 0x00 }, { 0x00, 0xF6, 0x0C, 0x00 }, { 0x00, 0xF6, 0x0C, 0x00 } }, /* player 3 */
    { { 0xFC, 0xF4, 0xB3, 0x00 }, { 0xFC, 0xE4, 0x19, 0x00 }, { 0xFC, 0xE4, 0x19, 0x00 } }, /* player 4 */
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } }, /* picked cruise panel */
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
};
/* Used by nothing. */
GXColor MiniColorWhite[5] = {
    { 0xFF, 0xFF, 0xFF, 0xFF }, { 0xFF, 0xFF, 0xFF, 0xFF }, { 0xFF, 0xFF, 0xFF, 0xFF }, { 0xFF, 0xFF, 0xFF, 0xFF }, { 0xFF, 0xFF, 0xFF, 0xFF },
};
/* Overlay of each cruise. */
s32 MiniOvlTbl[6] = {
    0x6B, /* 0: mgfreedll */
    0x6E, /* 1: mgkachidll */
    0x6C, /* 2: mggachidll */
    0x6F, /* 3: mgmitsudll */
    0x6A, /* 4: mgdecadll */
    0x70, /* 5: mgriverDll */
};
/* Data directory of each cruise, read before it starts. */
u32 MiniDirTbl[6] = {
    0x00BC0000, 0x00BF0000, 0x00BD0000, 0x00C00000, 0x00BB0000, 0x00C10000,
};

/* ---- .bss: the original declares the last address first ---- */
MDMINI_SPROFS MiniSprOfs[32];
ANIMDATA *MiniAnim[38];
s16 MiniGrp[43];
s16 MiniSpr[125];
MDMINI_SETTING MiniSetting;
MDMINI_PLAYER MiniPlayer[8];
s16 MiniCharUsedF[12]; /* 1: a player is on this character */
s16 MiniComNum;
s16 MiniComOrder[12]; /* slots that still pick a character, -1 ends the list */
s16 lbl_1_bss_404[4]; /* used by nothing, like 3F4 */
s32 lbl_1_bss_3F4[4];
s16 MiniArrowF[4];
f32 MiniArrowScale[4];
f32 MiniArrowScaleHome;
f32 MiniDifScale[8][2]; /* scale of the left and right level arrow of each slot */
MDMINI_WALKER MiniWalker[8];
void *MiniWarpBuf;
s16 MiniWarpCopyF;
s16 MiniWarpMdl[2]; /* particle model and screen copy model */
s8 MiniSlotMove[8][2]; /* [0]: 1 moves in, 2 is in, -1 moves out, -2 is out; [1]: frame */
u8 MiniSettingBackup[8];
u8 MiniPlayerBackup[8 * 10];
f32 MiniWarpScrollB;
f32 MiniWarpScrollA;
ANIMDATA *MiniWarpAnimB;
ANIMDATA *MiniWarpAnimA;
void *MiniFbBuf;
u8 MiniComDifMaxF; /* save flag 3: the fourth COM level is open */
u8 MiniChar11OpenF; /* save flag 2: character 11 is open */
u8 MiniChar10OpenF; /* save flag 1: character 10 is open */
s8 MiniOvlReadF;
s16 MiniColorTimer;
OMOBJ *MiniSprOfsObj;
OMOBJ *MiniCursorObj;
OMOBJ *MiniSlotObj;
OMOBJ *MiniPageObj;
OMOBJ *MiniWalkerObj;
OMOBJ *MiniGuideObj;
OMOBJ *MiniStageObj;
OMOBJMAN *MiniObjMan;
s32 MiniEvtStat;
s32 MiniEvtNo;

void MiniCharSePlay(s16 arg1)
{
    s32 se[12] = { 0x209, 0x1F1, 0x251, 0x2B1, 0x281, 0x1A9, 0x299, 0x1C1, 0x269, 0x1D9, 0x221, 0x239 };

    HuAudFXPlay(se[arg1]);
}

/* Loads data directory arg1: waits for the async read, copies it to ARAM and closes it (0x9C). */
void MiniDataDirLoad(s32 arg1)
{
    s16 statId;

    statId = HuDataDirReadAsync(arg1);
    while (HuDataGetAsyncStat(statId) == 0) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(arg1);
    while (HuARDMACheck() != 0) {
        HuPrcVSleep();
    }
    HuDataDirClose(arg1);
}

/* Overlay loader (0x114): inits character motions (all 12 when MiniSetting.modeNo is 5, else the 4 players' charNo), loads the data dir
   picked by MiniSetting.modeNo from MiniDirTbl, sets MiniOvlReadF, dumps the heaps and ends the process. */
void MiniOvlDataReadProc(void)
{
    s16 i;
    s16 statId;
    u32 dataNum;

    if (MiniSetting.modeNo == 5) {
        for (i = 0; i < 12; i++) {
            CharMotionInitAsync(i);
        }
    } else {
        for (i = 0; i < 4; i++) {
            CharMotionInitAsync(GwPlayer[i].charNo);
        }
    }
    dataNum = MiniDirTbl[MiniSetting.modeNo];
    statId = HuDataDirReadAsync(dataNum);
    while (HuDataGetAsyncStat(statId) == 0) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(dataNum);
    while (HuARDMACheck() != 0) {
        HuPrcVSleep();
    }
    HuDataDirClose(dataNum);
    MiniOvlReadF = 1;
    OSReport("\n# --------------------------------------------------\n");
    HuAMemDump();
    HuMemHeapDump(HuMemHeapPtrGet(3), -1);
    OSReport("# --------------------------------------------------\n\n");
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Spawns the loader MiniOvlDataReadProc as a child process under the parent in MiniObjMan (0x260). */
void MiniOvlDataReadStart(void)
{
    MiniOvlReadF = 0;
    HuDataDirClose(0x00B40000);
    HuPrcChildCreate(MiniOvlDataReadProc, 0x100, 0x4000, 0, (HUPROCESS *) MiniObjMan);
    OSReport("\n# --------------------------------------------------\n");
    HuAMemDump();
    HuMemHeapDump(HuMemHeapPtrGet(3), -1);
    OSReport("# --------------------------------------------------\n\n");
}

/* Cleanup (0x2EC): closes all char data, frees the AR dirs in MiniDirTbl, clears MiniOvlReadF and dumps the heaps. */
void MiniDataFree(void)
{
    s16 i;

    CharDataClose(-1);
    for (i = 0; i < 6; i++) {
        if (MiniDirTbl[i] != 0) {
            HuARDirFree(MiniDirTbl[i]);
        }
    }
    MiniOvlReadF = 0;
    OSReport("\n# --------------------------------------------------\n");
    HuAMemDump();
    HuMemHeapDump(HuMemHeapPtrGet(3), -1);
    OSReport("# --------------------------------------------------\n\n");
}

/* Waits for the vsync until the byte at MiniOvlReadF is set (0x3B0). */
void MiniOvlDataReadWait(void)
{
    do {
        HuPrcVSleep();
    } while (MiniOvlReadF == 0);
}

/* Cruise state: 0 not shown as open (its help text is another one), 1 locked, 2 open. */
u8 MiniModeOpen[6] = { 0, 0, 0, 0, 0, 0 };
/* Minigame numbers (-1 ends a list) that open the cruises, see MiniModeOpenCheck. */
s16 MiniMgList10[13] = { 701, 702, 703, 704, 706, 708, 709, 710, 711, 712, 713, 714, -1 };
s16 MiniMgList20[9] = { 721, 722, 723, 724, 725, 726, 728, 733, -1 };
s16 MiniMgList30[12] = { 734, 735, 736, 737, 739, 740, 741, 742, 743, 745, 775, -1 };
s16 MiniMgList40[11] = { 703, 704, 706, 711, 712, 713, 714, 748, 749, 756, -1 };
s16 MiniMgList50[13] = { 746, 747, 751, 752, 753, 754, 755, 758, 759, 760, 761, 762, -1 };
s16 MiniMgList60[33] = {
    701, 704, 712, 721, 725, 747, 751, 758, 761, 763, -1,
    706, 711, 713, 723, 724, 726, 752, 755, 760, 764, -1,
    702, 703, 708, 714, 722, 733, 753, 759, 762, 765, -1,
};

/* Unlock check (0x3E8): arg1 is the cruise. Cruises 1-3 and 2 scan id tables (-1 ends each) for the first unlocked id
   and report it; stages 4 and 5 report the first locked id. Returns 0 for an unknown stage. */
s32 MiniModeOpenCheck(s16 arg1)
{
    s16 i;

    switch (arg1) {
    case 0:
        return 2;
    case 1:
        for (i = 0;; i++) {
            if (MiniMgList10[i] == -1) {
                return 1;
            }
            if (GWMgUnlockGet(MiniMgList10[i]) == 0) {
                continue;
            }
            OSReport("1-10 :: %3d\n", MiniMgList10[i]);
            break;
        }
        for (i = 0;; i++) {
            if (MiniMgList20[i] == -1) {
                return 1;
            }
            if (GWMgUnlockGet(MiniMgList20[i]) == 0) {
                continue;
            }
            OSReport("1-20 :: %3d\n", MiniMgList20[i]);
            break;
        }
        for (i = 0;; i++) {
            if (MiniMgList30[i] == -1) {
                return 1;
            }
            if (GWMgUnlockGet(MiniMgList30[i]) == 0) {
                continue;
            }
            OSReport("1-30 :: %3d\n", MiniMgList30[i]);
            break;
        }
        OSReport("1 MODE OK!!\n");
        return 2;
    case 2:
        for (i = 0;; i++) {
            if (MiniMgList50[i] == -1) {
                return 1;
            }
            if (GWMgUnlockGet(MiniMgList50[i]) == 0) {
                continue;
            }
            OSReport("2-50 :: %3d\n", MiniMgList50[i]);
            break;
        }
        OSReport("2 MODE OK!!\n");
        return 2;
    case 3:
        for (i = 0;; i++) {
            if (MiniMgList10[i] == -1) {
                return 1;
            }
            if (GWMgUnlockGet(MiniMgList10[i]) == 0) {
                continue;
            }
            OSReport("3-10 :: %3d\n", MiniMgList10[i]);
            break;
        }
        OSReport("3 MODE OK!!\n");
        return 2;
    case 4:
        for (i = 0;; i++) {
            if (MiniMgList40[i] == -1) {
                OSReport("4 MODE OK!!\n");
                return 2;
            }
            if (GWMgUnlockGet(MiniMgList40[i]) == 0) {
                OSReport("4-40 :: %3d\n", MiniMgList40[i]);
                break;
            }
        }
        return 1;
    case 5:
        for (i = 0;; i++) {
            if (MiniMgList60[i] == -1) {
                OSReport("5 MODE OK!!\n");
                return 2;
            }
            if (GWMgUnlockGet(MiniMgList60[i]) == 0) {
                OSReport("5-60 :: %3d\n", MiniMgList60[i]);
                break;
            }
        }
        return 1;
    default:
        return 0;
    }
}

/* Save flag reader (0x868): sets the 0x2B-0x2D flags from save flags 1-3 and fills MiniModeOpen[] with the
   MiniModeOpenCheck stage results; stage 5 is only checked when save flag 4 was set. */
void MiniUnlockInit(void)
{
    MiniChar10OpenF = 0;
    MiniChar11OpenF = 0;
    MiniComDifMaxF = 0;
    MiniModeOpen[0] = 2;
    MiniModeOpen[1] = 1;
    MiniModeOpen[2] = 1;
    MiniModeOpen[3] = 1;
    MiniModeOpen[4] = 1;
    MiniModeOpen[5] = 0;
    if (GWSaveFlagGet(1)) {
        MiniChar10OpenF = 1;
    }
    if (GWSaveFlagGet(2)) {
        MiniChar11OpenF = 1;
    }
    if (GWSaveFlagGet(3)) {
        MiniComDifMaxF = 1;
    }
    if (GWSaveFlagGet(4)) {
        MiniModeOpen[5] = 1;
    }
    MiniModeOpen[1] = MiniModeOpenCheck(1);
    MiniModeOpen[2] = MiniModeOpenCheck(2);
    MiniModeOpen[3] = MiniModeOpenCheck(3);
    MiniModeOpen[4] = MiniModeOpenCheck(4);
    if (MiniModeOpen[5] == 1) {
        MiniModeOpen[5] = MiniModeOpenCheck(5);
    }
}

/* Empty stub; the caller only needs an address (0xA20). */
void fn_1_A20(void)
{
}

/* Player snapshot (0xA24): copies the overlay status into MiniSetting.modeNo, then records team, comF, comDif, padNo and charNo
   of players 0-3 in MiniPlayer and counts in unk08 the entries whose comF is 0 (entry i+4 also feeds entry i). */
void MiniPlayerLoad(void)
{
    s16 i;

    MiniSetting.modeNo = (s8) MiniEvtStat;
    for (i = 0; i < 4; i++) {
        MiniPlayer[i].team = GwPlayer[i].team;
        MiniPlayer[i].comF = GwPlayer[i].comF;
        MiniPlayer[i].comDif = GwPlayer[i].comDif;
        MiniPlayer[i].padNo = GwPlayer[i].padNo;
        MiniPlayer[i].charNo = GwPlayer[i].charNo;
    }
    for (i = 0; i < 4; i++) {
        if (MiniPlayer[i].comF == 0) {
            MiniPlayer[i].unk8++;
        }
        if (MiniPlayer[i + 4].comF == 0) {
            MiniPlayer[i].unk8++;
        }
    }
}

/* Stage reset (0xC20): redoes the save flag scan of MiniUnlockInit. */
void MiniWorkInit(void)
{
    MDMINI_SETTING *setting;
    s16 i;
    MDMINI_PLAYER *rec;

    setting = &MiniSetting;
    rec = MiniPlayer;
    MiniUnlockInit();
    memset(setting, 0, sizeof(MiniSetting));
    memset(rec, 0, sizeof(MiniPlayer));
    MiniSetting.mode = 0;
    for (i = 0; i < 8; i++, rec++) {
        rec->slot = i;
        rec->team = i % 4;
        rec->comF = 0;
        rec->comDif = 1;
        rec->padNo = i % 4;
        rec->charNo = i;
        rec->handicap = 0;
        rec->order = i;
    }
    if (MiniEvtNo == 1) {
        MiniPlayerLoad();
    }
}

/* Player write-back (0x10C0): copies the snapshot of MiniPlayer back into GwPlayer[0-3] and GwPlayerConf[0-3], then sets
   the bit of the cruise MiniSetting.modeNo in GwCommon.unk487[2]. */
void MiniPlayerStore(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        GwPlayer[i].team = MiniPlayer[i].team;
        GwPlayer[i].comF = MiniPlayer[i].comF;
        GwPlayer[i].comDif = MiniPlayer[i].comDif;
        GwPlayer[i].charNo = MiniPlayer[i].charNo;
        GwPlayer[i].padNo = MiniPlayer[i].padNo;
    }
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i].grp = MiniPlayer[i].team;
        GwPlayerConf[i].iscom = MiniPlayer[i].comF;
        GwPlayerConf[i].dif = MiniPlayer[i].comDif;
        GwPlayerConf[i].charNo = MiniPlayer[i].charNo;
        GwPlayerConf[i].padNo = MiniPlayer[i].padNo;
    }
    GwCommon.unk487[2] |= 1 << MiniSetting.modeNo;
}

/* Creates the 3D camera with bit 1 (0x1358). */
void MiniCameraInit(void)
{
    Hu3DCameraCreate(1);
}

/* Creates the stage light (0x137C): white point light at (0, 100, 100) aimed along (0, -1, -1), infinite and static. */
void MiniLightInit(void)
{
    HU3D_LIGHTID light;

    light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f,
                             -1.0f, 0xFF, 0xFF, 0xFF);
    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
}

/* Creates the shadow camera (0x1410) and sets its position, up and target from constants on the stack. */
void MiniShadowInit(void)
{
    MDMINISHADOW cam = { { 0.0f, 3000.0f, 3000.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };

    Hu3DShadowCreate(30.0f, 10.0f, 10000.0f);
    Hu3DShadowPosSet(&cam.camPos, &cam.camUp, &cam.camTarget);
}

/* Copies the position (x, y) and scale x of group arg1 into arg2 and, when arg3 is set, its sprite priority (0x14B4). */
void MiniSprGrpInfoGet(s16 arg1, MDMINI_SPRXFORM *arg2, s16 *arg3)
{
    HUSPR_GROUP *grp = &HuSprGrpData[arg1];
    HUSPRITE *spr = &HuSprData[grp->sprId[0]];
    arg2->x = grp->pos.x;
    arg2->y = grp->pos.y;
    arg2->scale = grp->scale.x;
    if (arg3) {
        *arg3 = spr->prio;
    }
}

/* Slot update (0x1528): updates the slot whose unk04 and unk06 match arg1 and arg2, else takes the first free slot
   (unk00 == 0); stores both floats, unk02 = arg3, and marks the slot in use (unk00 = 1). */
void MiniSprOfsSet(s16 arg1, s16 arg2, s16 arg3, f32 farg1, f32 farg2)
{
    MDMINI_SPROFS *slot;
    s16 i;

    i = 0;
    slot = MiniSprOfs;
    while (i < 0x20) {
        if (slot->active != 0) {
            if (slot->grp == arg1) {
                if (slot->member == arg2) {
                    break;
                }
            }
        }
        i++;
        slot++;
    }
    if (i == 0x20) {
        i = 0;
        slot = MiniSprOfs;
        while (i < 0x20) {
            if (slot->active == 0) {
                break;
            }
            i++;
            slot++;
        }
        if (i == 0x20) {
            return;
        }
    }
    slot->active = 1;
    slot->x = farg1;
    slot->y = farg2;
    slot->src = arg3;
    slot->grp = arg1;
    slot->member = arg2;
}

/* Clears the slots that match (arg1, arg2) in unk04 and unk06 when they are active (0x1600). */
void MiniSprOfsReset(s16 arg1, s16 arg2)
{
    MDMINI_SPROFS *slot;
    s16 i;

    i = 0;
    slot = MiniSprOfs;
    for (; i < 0x20; i++, slot++) {
        if (slot->active != 0 && slot->grp == arg1 && slot->member == arg2) {
            slot->active = 0;
        }
    }
}

/* Clears the first halfword of each of the 32 slots (0x167C). */
void MiniSprOfsClear(void)
{
    MDMINI_SPROFS *slot;
    s16 i;

    i = 0;
    slot = MiniSprOfs;
    for (; i < 0x20; i++, slot++) {
        slot->active = 0;
    }
}

/* Objfunc of the sprite offset object: moves every registered sprite to its source group's position
 * plus the entry offset, then runs the four player panel updates. */
void MiniSprOfsMain(OMOBJ *obj)
{
    MDMINI_SPROFS *ofs;
    MDMINI_SPRXFORM xform;
    float x;
    float y;
    s16 i;

    for (i = 0, ofs = MiniSprOfs; i < 32;) {
        if (ofs->active != 0) {
            MiniSprGrpInfoGet(ofs->src, &xform, NULL);
            x = xform.x + ofs->x;
            y = xform.y + ofs->y;
            if (ofs->member == -1) {
                HuSprGrpPosSet(ofs->grp, x, y);
            } else {
                HuSprPosSet(ofs->grp, ofs->member, x, y);
            }
        }
        i++;
        ofs++;
    }
    fn_1_2670();
    MiniModeCursorMain();
}

/* Clears every slot, then points the object's function at MiniSprOfsMain (0x17F4). */
void MiniSprOfsInit(OMOBJ *obj)
{
    MiniSprOfsClear();
    obj->objFunc = (OMOBJFUNC) MiniSprOfsMain;
}

/* Loads the 38 sprite sheets, creates the 43 sprite groups and fills them from the MiniSprTbl table
 * (5 bytes each: group, member, sheet, x, y), then creates the offset object. */
void MiniSprInit(void)
{
    MDMINI_SPRENTRY *ent = MiniSprTbl;
    s16 i;

    for (i = 0; i < 38; i++) {
        MiniAnim[i] = HuSprAnimRead(HuDataSelHeapReadNum(MiniSprFileTbl[i], HU_MEMNUM_OVL, 2));
    }
    for (i = 0; i < 43; i++) {
        MiniGrp[i] = HuSprGrpCreate(MiniGrpMemberNumTbl[i]);
    }
    for (i = 0; i < 125; i++, ent++) {
        if (ent->anim == 13 && MiniChar10OpenF == 0) {
            ent->anim = 15;
        }
        if (ent->anim == 14 && MiniChar11OpenF == 0) {
            ent->anim = 16;
        }
        MiniSpr[i] = HuSprCreate(MiniAnim[ent->anim], ent->prio, ent->bank);
        HuSprGrpMemberSet(MiniGrp[ent->grp], ent->member, MiniSpr[i]);
        HuSprPosSet(MiniGrp[ent->grp], ent->member, 0.0f, 0.0f);
        HuSprScaleSet(MiniGrp[ent->grp], ent->member, 1.0f, 1.0f);
        HuSprZRotSet(MiniGrp[ent->grp], ent->member, 0.0f);
        if (ent->anim == 0) {
            HuSprTPLvlSet(MiniGrp[ent->grp], ent->member, 0.9f);
        }
        if (ent->anim >= 23 && ent->anim <= 26) {
            HuSprPosSet(MiniGrp[ent->grp], ent->member, 0.0f, 0.0f);
            HuSprAttrReset(MiniGrp[ent->grp], ent->member, 8);
        }
    }
    for (i = 0; i < 43; i++) {
        HuSprGrpAttrSet(MiniGrp[i], 4);
    }
    MiniSprOfsObj = omAddObjEx(MiniObjMan, 0x4000, 2, 2, -1, MiniSprOfsInit);
}

/* Ramps the TP level of sprite group MiniGrp[30] over frames from work[0]; at 31 it zeroes the level, sets attr 4 and drops objFunc (0x1C0C). */
void MiniTitleFade(OMOBJ *obj)
{
    float f = MiniEaseOut(1.0f, 0.0f, (float)obj->work[0], 30.0f);
    HuSprGrpTPLvlSet(MiniGrp[30], f);
    if (++obj->work[0] > 30) {
        HuSprGrpTPLvlSet(MiniGrp[30], 0.0f);
        HuSprGrpAttrSet(MiniGrp[30], 4);
        obj->objFunc = NULL;
    }
}

/* Sprite group setup (0x1CF4): on MiniEvtNo == 0 it clears work[0-3] of the object in MiniStageObj, places group MiniGrp[30] at (288, 164), resets attr 4, sets bank 2, and when arg1 is 0 hooks objFunc to MiniTitleFade. */
void MiniTitleShow(s16 arg1)
{
    OMOBJ *obj;

    obj = MiniStageObj;
    if (MiniEvtNo == 0) {
        obj->work[0] = 0;
        obj->work[1] = 0;
        obj->work[2] = 0;
        obj->work[3] = 0;
        HuSprGrpPosSet(MiniGrp[30], 288.0f, 164.0f);
        HuSprGrpAttrReset(MiniGrp[30], 4);
        HuSprBankSet(MiniGrp[30], 0, 2);
        if (arg1 == 0) {
            obj->objFunc = MiniTitleFade;
        }
    }
}

/* Sprite group fade (0x1DC8), shared helper: work[1] picks the blend from work[0] (0 or 1), then all six members of MiniGrp[31] get that TP level; after 10 frames it drops objFunc and sets attr 4 when work[1] is 0. */
void MiniModeNameFade(OMOBJ *obj)
{
    float f;
    s16 i;
    switch (obj->work[1]) {
        case 1:
            f = MiniEaseOut(0.0f, 1.0f, (float)obj->work[0], 10.0f);
            break;
        case 0:
            f = MiniEaseOut(1.0f, 0.0f, (float)obj->work[0], 10.0f);
            break;
    }
    for (i = 0; i < 6; i++) {
        HuSprTPLvlSet(MiniGrp[31], i, f);
    }
    if (++obj->work[0] > 10) {
        obj->objFunc = NULL;
        if (obj->work[1] == 0) {
            HuSprGrpAttrSet(MiniGrp[31], 4);
        }
    }
}

/* Sprite group setup (0x1F34): clears work[0-3] of the object in MiniStageObj, places group MiniGrp[31] when arg1 is set, shows or hides members 0-5 against MiniSetting.modeNo, fades them with MiniModeNameFade and sets work[1] when arg1 is set. */
void MiniModeNameShow(s16 arg1)
{
    OMOBJ *obj;
    s16 i;

    obj = MiniStageObj;
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    if (arg1 != 0) {
        HuSprGrpPosSet(MiniGrp[31], 372.0f, 92.0f);
    }
    for (i = 0; i < 6; i++) {
        if (i != MiniSetting.modeNo) {
            HuSprAttrSet(MiniGrp[31], i, 4);
        } else {
            HuSprAttrReset(MiniGrp[31], i, 4);
        }
        HuSprTPLvlSet(MiniGrp[31], i, 0.0f);
    }
    if (arg1 != 0) {
        obj->work[1] = 1;
    }
    obj->objFunc = MiniModeNameFade;
}

/* Sprite setup for the four corner sprites of group MiniGrp[32] (0x2074): arg2 picks the group whose pos and scale.x offset the sprites; each bit of arg1 (0-3) marks MiniArrowF[i] and places member i at its corner (farg1-farg4 are the offsets). */
void MiniArrowShow(u8 arg1, s16 arg2, f32 farg1, f32 farg2, f32 farg3, f32 farg4)
{
    HuVecF pos = { 0.0f, 0.0f, 0.0f };
    s16 i;

    if (arg2 != -1) {
        MiniSprGrpInfoGet(MiniGrp[arg2], (MDMINI_SPRXFORM *)&pos, NULL);
    }
    for (i = 0; i < 4; i++) {
        if (arg1 & (1 << i)) {
            MiniArrowF[i] = 1;
            HuSprAttrReset(MiniGrp[32], i, HUSPR_ATTR_DISPOFF);
            if (i == 0) {
                HuSprPosSet(MiniGrp[32], 0, pos.x + farg1, pos.y + farg2 - farg4);
            }
            if (i == 1) {
                HuSprPosSet(MiniGrp[32], 1, pos.x + farg1, farg4 + (pos.y + farg2));
            }
            if (i == 2) {
                HuSprPosSet(MiniGrp[32], 2, (pos.x + farg1) - farg3, pos.y + farg2);
            }
            if (i == 3) {
                HuSprPosSet(MiniGrp[32], 3, farg3 + (pos.x + farg1), pos.y + farg2);
            }
        }
    }
}

/* Clears the four halfwords of MiniArrowF and sets attribute 4 on each of them in group MiniGrp[32] (0x22D0). */
void MiniArrowHide(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        MiniArrowF[i] = 0;
        HuSprAttrSet(MiniGrp[32], i, 4);
    }
}

/* Stick-down hit check (0x2340): the first of pad 0's down bits 0x8, 0x4, 0x1, 0x2 that is set stores 2 * MiniArrowScaleHome in MiniArrowScale[k] and plays sound 0x25 when MiniArrowF[k] is set. */
void MiniArrowPush(void)
{
    if ((HuPadDStkDown[0] & 0x8) != 0) {
        MiniArrowScale[0] = 2.0f * MiniArrowScaleHome;
        if (MiniArrowF[0] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if ((HuPadDStkDown[0] & 0x4) != 0) {
        MiniArrowScale[1] = 2.0f * MiniArrowScaleHome;
        if (MiniArrowF[1] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if ((HuPadDStkDown[0] & 0x1) != 0) {
        MiniArrowScale[2] = 2.0f * MiniArrowScaleHome;
        if (MiniArrowF[2] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if ((HuPadDStkDown[0] & 0x2) != 0) {
        MiniArrowScale[3] = 2.0f * MiniArrowScaleHome;
        if (MiniArrowF[3] != 0) {
            HuAudFXPlay(0x25);
        }
    }
}

/* Sets the three-float state at MiniArrowScaleHome and MiniArrowScale[0..3] to arg1 (0x24D8). */
void MiniArrowScaleSet(f32 farg1)
{
    s16 i;

    MiniArrowScaleHome = farg1;
    for (i = 0; i < 4; i++) {
        MiniArrowScale[i] = farg1;
    }
}

/* Sprite scale setter (0x2528): for members 0-3 of MiniGrp[32], eases MiniArrowScale[i] toward MiniArrowScaleHome with MiniAverage (arg 5) and sets the member scale to that value on both axes. */
void MiniArrowMain(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        MiniArrowScale[i] = MiniAverage(MiniArrowScale[i], MiniArrowScaleHome, 5);
        HuSprScaleSet(MiniGrp[32], i, MiniArrowScale[i], MiniArrowScale[i]);
    }
}

/* Resets the stick state (0x25EC): clears MiniArrowF[0-3], sets MiniArrowScale[0-3] and MiniArrowScaleHome to 1. */
void MiniArrowInit(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        MiniArrowF[i] = 0;
        MiniArrowScale[i] = 1.0f;
    }
    MiniArrowScaleHome = 1.0f;
}

void fn_1_2670(void)
{
    MDMINI_SPRXFORM xf;
    s16 i;
    float x;
    float y;
    for (i = 0; i < 8; i++) {
        MiniSprGrpInfoGet(MiniGrp[4 + i], &xf, NULL);
        x = xf.x;
        y = xf.y - 26.0f;
        HuSprPosSet(MiniGrp[33], i, x, y);
    }
}

/* Sprite attribute and bank setter (0x2790): arg1 0 shows members 0-7 of MiniGrp[33]; else resets members 0..n-1 (n is 8 when MiniSetting.mode is 2, else 4) and sets each bank from MiniPlayerBankTbl by the record's unk00 in MiniPlayer. */
void fn_1_2790(s16 arg1)
{
    MDMINI_PLAYER *rec;
    s16 n;
    s16 i;

    n = 4;
    rec = MiniPlayer;
    if (MiniSetting.mode == 2) {
        n = 8;
    }
    if (arg1 == 0) {
        for (i = 0; i < 8; i++) {
            HuSprAttrSet(MiniGrp[33], i, 4);
        }
        return;
    }
    for (i = 0; i < n; i++, rec++) {
        HuSprAttrReset(MiniGrp[33], i, 4);
        if (MiniSetting.mode == 2) {
            HuSprBankSet(MiniGrp[33], i, MiniPlayerBankTbl[1][rec->slot]);
        } else {
            HuSprBankSet(MiniGrp[33], i, MiniPlayerBankTbl[0][rec->slot]);
        }
    }
}

/* Shows the slot's cursor/frame: two sprites of the slot group (0x22 + slot, members 0 and 1, shown by showA and showB), copies the position and scale of the character's group (0x12 + charNo) onto it and
 * places the badge sprite (group 0x21) 32 above; state 2 banks the badge by COM level, otherwise by slot type. */
void fn_1_28E4(MDMINI_PLAYER *player, s8 showA, s8 showB, s8 state)
{
    s16 grp = 0x23 + player->slot;
    s16 src = 0x12 + player->charNo;
    s16 badge = 0x21;
    MDMINI_SPRXFORM xf;

    HuSprAttrSet(MiniGrp[grp], 0, 4);
    HuSprAttrSet(MiniGrp[grp], 1, 4);
    if (showA) {
        HuSprAttrReset(MiniGrp[grp], 0, 4);
    }
    if (showB) {
        HuSprAttrReset(MiniGrp[grp], 1, 4);
    }
    HuSprAttrSet(MiniGrp[badge], 8 + player->slot, 4);
    if (state) {
        HuSprAttrReset(MiniGrp[badge], 8 + player->slot, 4);
    }
    MiniSprGrpInfoGet(MiniGrp[src], &xf, NULL);
    HuSprGrpPosSet(MiniGrp[grp], xf.x, xf.y);
    HuSprGrpScaleSet(MiniGrp[grp], xf.scale, xf.scale);
    HuSprPosSet(MiniGrp[badge], 8 + player->slot, xf.x, xf.y - 32.0f);
    if (MiniSetting.mode == 2) {
        HuSprBankSet(MiniGrp[badge], 8 + player->slot, MiniPlayerBankTbl[1][player->slot]);
    } else {
        HuSprBankSet(MiniGrp[badge], 8 + player->slot, MiniPlayerBankTbl[0][player->slot]);
    }
    if (state == 2) {
        HuSprBankSet(MiniGrp[badge], 8 + player->slot, 13 + player->comDif);
    }
}

/* Sprite placement for one player record (0x2C54): group unk00 + 0x23 gets members 2 and 3 reset and placed, and member MiniGrp[33] gets bank unk00 + 8 with comDif + 0xD; the charNo + 0x12 local is computed but never read. */
void fn_1_2C54(MDMINI_PLAYER *rec)
{
    s16 grpNo;
    s16 bankGrp;
    s16 unused;

    grpNo = rec->slot + 0x23;
    unused = rec->charNo + 0x12;
    bankGrp = 0x21;
    HuSprAttrReset(MiniGrp[grpNo], 2, 4);
    HuSprAttrReset(MiniGrp[grpNo], 3, 4);
    HuSprPosSet(MiniGrp[grpNo], 2, -52.0f, -48.0f);
    HuSprPosSet(MiniGrp[grpNo], 3, 52.0f, -48.0f);
    HuSprBankSet(MiniGrp[bankGrp], rec->slot + 8, rec->comDif + 0xD);
}

/* Sprite attribute setter for one player record (0x2DA8): group unk00 + 0x23 gets members 2 and 3 set to attr 4; the charNo + 0x12 and 0x21 locals are computed but never read. */
void fn_1_2DA8(MDMINI_PLAYER *rec)
{
    s16 grpNo;
    s16 unused;
    s16 bankGrp;

    grpNo = rec->slot + 0x23;
    unused = rec->charNo + 0x12;
    bankGrp = 0x21;
    HuSprAttrSet(MiniGrp[grpNo], 2, 4);
    HuSprAttrSet(MiniGrp[grpNo], 3, 4);
}

/* Sprite bank and sound for one player record (0x2E4C): sets bank unk00 + 8 of MiniGrp[33] from comDif + 0xD, plays sound 0x25, and stores 2 in the arg2 float (0 or 1) of MiniDifScale[unk00]. */
void fn_1_2E4C(MDMINI_PLAYER *rec, s8 arg2)
{
    s16 grpIdx;
    s16 unused;
    s16 bankGrp;

    grpIdx = rec->slot + 0x23;
    unused = rec->charNo + 0x12;
    bankGrp = 0x21;
    HuSprBankSet(MiniGrp[bankGrp], rec->slot + 8, rec->comDif + 0xD);
    HuAudFXPlay(0x25);
    MiniDifScale[rec->slot][arg2] = 2.0f;
}

/* Per-player sprite scale and colour pass (0x2F28): for each of the 8 records, eases the x and y scale pair in MiniDifScale with MiniAverage, sets group MiniGrp[unk00 + 0x23] members 2 and 3 to those scales and member 1 of MiniGrp[33] to the larger one, then colours member 0 from the row MiniColorTbl[(i % 4) + 2] and member 1 from its fn_1_1B594 blend. */
void fn_1_2F28(void)
{
    s16 i;
    s16 row;
    s32 r;
    s32 g;
    s32 b;
    f32 sx;
    f32 sy;

    for (i = 0; i < 8; i++) {
        sx = MiniDifScale[i][0] = MiniAverage(MiniDifScale[i][0], 1.0f, 5);
        sy = MiniDifScale[i][1] = MiniAverage(MiniDifScale[i][1], 1.0f, 5);
        HuSprScaleSet(MiniGrp[0x23 + MiniPlayer[i].slot], 2, sx, sx);
        HuSprScaleSet(MiniGrp[0x23 + MiniPlayer[i].slot], 3, sy, sy);
        if (sx < sy) {
            HuSprScaleSet(MiniGrp[33], MiniPlayer[i].slot + 8, sy, sy);
        } else {
            HuSprScaleSet(MiniGrp[33], MiniPlayer[i].slot + 8, sx, sx);
        }
        row = (i % 4) + 2;
        r = MiniColorTbl[row][2].r;
        g = MiniColorTbl[row][2].g;
        b = MiniColorTbl[row][2].b;
        HuSprColorSet(MiniGrp[0x23 + MiniPlayer[i].slot], 0, r, g, b);
        row = (i % 4) + 2;
        r = fn_1_1B594(MiniColorTbl[row][0].r, MiniColorTbl[row][1].r, MiniColorTimer, 30.0f);
        g = fn_1_1B594(MiniColorTbl[row][0].g, MiniColorTbl[row][1].g, MiniColorTimer, 30.0f);
        b = fn_1_1B594(MiniColorTbl[row][0].b, MiniColorTbl[row][1].b, MiniColorTimer, 30.0f);
        HuSprColorSet(MiniGrp[0x23 + MiniPlayer[i].slot], 1, r, g, b);
    }
}

/* Stores the constant 1.0 in both floats of the eight pairs in MiniDifScale (0x346C). */
void fn_1_346C(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        MiniDifScale[i][0] = 1.0f;
        MiniDifScale[i][1] = 1.0f;
    }
}

/* Slot badge reset (0x34E0). */
void fn_1_34E0(s16 arg1)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        HuSprAttrReset(MiniGrp[33], (s16)i, 4); // MATCH HACK
        HuSprBankSet(MiniGrp[33], (s16)i, MiniPlayerBankTbl[0][i]); // MATCH HACK
        if (MiniPlayer[i].comF == 0) {
            HuSprAttrSet(MiniGrp[33], i + 8, 4);
        } else {
            HuSprAttrReset(MiniGrp[33], i + 8, 4);
        }
        HuSprColorSet(MiniGrp[MiniPlayer[i].charNo + 0x12], 1, 0xFF, 0xFF, 0xFF);
    }
    if (arg1 == 0 || MiniSetting.modeNo == 0) {
        return;
    }
    if (MiniSetting.modeNo == 5) {
        for (i = 0; i < 4; i++) {
            HuSprBankSet(MiniGrp[33], (s16)i, MiniPlayerBankTbl[0][i]); // MATCH HACK
            if (i > 0) {
                HuSprAttrSet(MiniGrp[33], (s16)i, 4); // MATCH HACK
                HuSprAttrSet(MiniGrp[33], i + 8, 4);
                HuSprColorSet(MiniGrp[MiniPlayer[i].charNo + 0x12], 1, 0x80, 0x80, 0x80);
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            HuSprBankSet(MiniGrp[33], (s16)i, MiniPlayerBankTbl[0][i]); // MATCH HACK
        }
    }
}

/* Panel update: for each of the 5 panel groups copies the position, scale and priority of the base group
 * (MiniGrp ids picked by board and mode) onto the overlay group (id 42 + i) and pulses its color with the
 * sine hump fn_1_1B594 between two rows of MiniColorTbl. */
void MiniModeCursorMain(void)
{
    MDMINI_SPRXFORM xf;
    s16 grps[6] = { 12, 12, 12, 12, 12, 34 };
    s16 prio;
    s16 i;
    s16 j;
    s16 row;
    s32 r;
    s32 g;
    s32 b;

    grps[0] += MiniSetting.modeNo;
    grps[1] += MiniSetting.mode;
    for (i = 0; i < 1; i++) {
        MiniSprGrpInfoGet(MiniGrp[grps[i]], &xf, &prio);
        HuSprGrpPosSet(MiniGrp[grps[5] + i], xf.x, xf.y);
        HuSprGrpScaleSet(MiniGrp[grps[5] + i], xf.scale, xf.scale);
        for (j = 0; j < 2; j++) {
            HuSprPriSet(MiniGrp[grps[5] + i], j, prio + j - 5);
        }
        row = i + 6;
        r = MiniColorTbl[row][2].r;
        g = MiniColorTbl[row][2].g;
        b = MiniColorTbl[row][2].b;
        HuSprColorSet(MiniGrp[grps[5] + i], 0, r, g, b);
        row = i + 6;
        r = fn_1_1B594(MiniColorTbl[row][0].r, MiniColorTbl[row][1].r, MiniColorTimer, 30.0f);
        g = fn_1_1B594(MiniColorTbl[row][0].g, MiniColorTbl[row][1].g, MiniColorTimer, 30.0f);
        b = fn_1_1B594(MiniColorTbl[row][0].b, MiniColorTbl[row][1].b, MiniColorTimer, 30.0f);
        HuSprColorSet(MiniGrp[grps[5] + i], 1, r, g, b);
    }
}

/* Sprite attribute helper (0x3C1C): group MiniGrp[0x22 + idx] gets members 0 and 1 set to attr 4; member 1 is reset to attr 4 when enable is set; unused is the (ignored) second argument. */
void fn_1_3C1C(s16 idx, s16 unused, s8 enable)
{
    s16 grp;

    grp = 0x22 + idx;
    HuSprAttrSet(MiniGrp[grp], 0, 4);
    HuSprAttrSet(MiniGrp[grp], 1, 4);
    if (enable) {
        HuSprAttrReset(MiniGrp[grp], 1, 4);
    }
}

/* Second help window (message 0x20008) and the sprite group behind it. */
s16 MiniSubWin = -1;
s16 MiniSubWinGrp = -1;

/* Window and sprite group setup (0x3CCC): creates window MiniSubWin (0xFC x 0x20, speaker -1, frame 0), sets its TP level, hides it and sets attr 0x4800. Then creates group MiniSubWinGrp with five slots, adds one sprite read from data 0xB40010, places the group at (372, 326) and sets attr 4. */
void MiniSubHelpWinInit(void)
{
    HUSPR_GROUPID grp;
    HUSPRID spr;
    ANIMDATA *anim;

    MiniSubWin = HuWinExCreateFrame(242.0f, 306.0f, 0xFC, 0x20, -1, 0);
    HuWinBGTPLvlSet(MiniSubWin, 0.0f);
    HuWinDispOff(MiniSubWin);
    HuWinAttrSet(MiniSubWin, 0x4800);
    grp = MiniSubWinGrp = HuSprGrpCreate(5);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB40010, 0x10000000, 2));
    spr = HuSprCreate(anim, 0x1770, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprGrpPosSet(grp, 372.0f, 326.0f);
    HuSprGrpAttrSet(grp, 4);
}

/* Window show/hide and message helper (0x3DFC): arg1 0 hides window MiniSubWin and sets attr 4 on group MiniSubWinGrp; otherwise shows the window, resets attr 4 on the group, and sets message arg2 with speed 0. */
void MiniSubHelpWinShow(s16 arg1, u32 arg2)
{
    if (arg1 == 0) {
        HuWinDispOff(MiniSubWin);
        HuSprGrpAttrSet(MiniSubWinGrp, 4);
    } else {
        HuWinDispOn(MiniSubWin);
        HuSprGrpAttrReset(MiniSubWinGrp, 4);
        HuWinMesSet(MiniSubWin, arg2);
        HuWinMesSpeedSet(MiniSubWin, 0);
    }
}

/* Per frame: eases the 8 slot portrait scales (380) toward 1.0, mirrors the larger axis onto the badge sprite, and pulses the portrait color (MiniColorTbl rows of 12: from rgb at +0, to rgb at +4, flash rgb at +8). */
void fn_1_3EA0(void)
{
    MiniArrowMain();
    fn_1_2F28();
    if (++MiniColorTimer > 30) {
        MiniColorTimer = 0;
    }
}

/* Module object init (0x44BC): clears the four MiniArrowF flags and sets the four MiniArrowScale values and MiniArrowScaleHome to 1; sets both members of the eight MiniDifScale pairs to it, clears MiniColorTimer and installs fn_1_3EA0 as the object's objFunc. */
void fn_1_44BC(OMOBJ *obj)
{
    MiniArrowInit();
    fn_1_346C();
    MiniColorTimer = 0;
    obj->objFunc = (OMOBJFUNC) fn_1_3EA0;
}

/* Sprite group position, scale and attribute helper (0x45C4): when posScale is not null, group MiniGrp[idx] gets position (posScale[0], posScale[1]) and scale posScale[2] on both axes. attrMode -1 does nothing; 0 sets attr 4 on the group and any other value resets it. */
void fn_1_45C4(s16 idx, f32 *posScale, s16 attrMode)
{
    if ((u32) posScale != 0) {
        HuSprGrpPosSet(MiniGrp[idx], posScale[0], posScale[1]);
        HuSprGrpScaleSet(MiniGrp[idx], posScale[2], posScale[2]);
    }
    if (attrMode != -1) {
        if (attrMode == 0) {
            HuSprGrpAttrSet(MiniGrp[idx], 4);
        } else {
            HuSprGrpAttrReset(MiniGrp[idx], 4);
        }
    }
}

/* Sprite group attribute helper (0x46B0): group MiniGrp[idx] gets attr 4 (HuSprGrpAttrSet); members member1 and member2 each get attr 4 reset (HuSprAttrReset), skipped when the member is -1. */
void fn_1_46B0(s16 idx, s16 member1, s16 member2)
{
    HuSprGrpAttrSet(MiniGrp[idx], 4);
    if (member1 != -1) {
        HuSprAttrReset(MiniGrp[idx], member1, 4);
    }
    if (member2 != -1) {
        HuSprAttrReset(MiniGrp[idx], member2, 4);
    }
}

/* Sprite slot record and scale helper (0x4770): finds the MiniSprOfs slot for group MiniGrp[grpIdx] and sprite sprNo, or the first free slot. Stores altIdx's group, the group, sprNo, posX and posY there. Then scales: sprNo -1 scales the whole group, otherwise member sprNo, both axes by scale. */
void fn_1_4770(s16 grpIdx, s16 sprNo, f32 posX, f32 posY, f32 scale, s16 altIdx)
{
    MiniSprOfsSet(MiniGrp[grpIdx], sprNo, MiniGrp[altIdx], posX, posY);
    if (sprNo == -1) {
        HuSprGrpScaleSet(MiniGrp[grpIdx], scale, scale);
    } else {
        HuSprScaleSet(MiniGrp[grpIdx], sprNo, scale, scale);
    }
}

/* Slot release (0x4914): clears unk00 of every MiniSprOfs slot that is in use for group MiniGrp[grpIdx] and sprite sprNo. */
void fn_1_4914(s16 grpIdx, s16 sprNo)
{
    MiniSprOfsReset(MiniGrp[grpIdx], sprNo);
}

/* Same as MiniSprOfsClear (0x49B0). */
void fn_1_49B0(void)
{
    MiniSprOfsClear();
}

/* Sprite priority setter (0x49F8): sets prio on every member of group MiniGrp[grpIdx], up to the member count (sprNum) of its HuSprGrpData entry. */
void fn_1_49F8(s16 grpIdx, s16 prio)
{
    HUSPR_GROUP *grp;
    s16 i;

    grp = &HuSprGrpData[MiniGrp[grpIdx]];
    for (i = 0; i < grp->sprNum; i++) {
        HuSprPriSet(MiniGrp[grpIdx], i, prio);
    }
}

/* Sets the bank of group MiniGrp[arg1] (0x4A9C). */
void fn_1_4A9C(s16 arg1, s16 arg2, s16 arg3)
{
    HuSprBankSet(MiniGrp[arg1], arg2, arg3);
}

/* Group path interpolation (0x4AE8): cur runs from 0 to end. Without to, the position lerps from from to mid; with to, it lerps from to mid over the first half and mid to to over the second. cur at or below 0 copies from, at or past end copies the last point. The result x, y set the group position and z sets its scale on both axes. */
void fn_1_4AE8(s16 grpIdx, s16 cur, s16 end, HuVecF *from, HuVecF *mid, HuVecF *to)
{
    HuVecF v;

    if (!to) {
        if (cur <= 0) {
            memcpy(&v, from, sizeof(HuVecF));
        } else if (cur >= end) {
            memcpy(&v, mid, sizeof(HuVecF));
        } else {
            v.x = MiniEaseOut(from->x, mid->x, cur, end);
            v.y = MiniEaseOut(from->y, mid->y, cur, end);
            v.z = MiniEaseOut(from->z, mid->z, cur, end);
        }
    } else {
        if (cur <= 0) {
            memcpy(&v, from, sizeof(HuVecF));
        } else if (cur >= end) {
            memcpy(&v, to, sizeof(HuVecF));
        } else if (cur <= end / 2) {
            v.x = MiniEaseOut(from->x, mid->x, cur, end / 2);
            v.y = MiniEaseOut(from->y, mid->y, cur, end / 2);
            v.z = MiniEaseOut(from->z, mid->z, cur, end / 2);
        } else {
            v.x = MiniEaseOut(mid->x, to->x, cur - end / 2, end / 2);
            v.y = MiniEaseOut(mid->y, to->y, cur - end / 2, end / 2);
            v.z = MiniEaseOut(mid->z, to->z, cur - end / 2, end / 2);
        }
    }
    HuSprGrpPosSet(MiniGrp[grpIdx], v.x, v.y);
    HuSprGrpScaleSet(MiniGrp[grpIdx], v.z, v.z);
}

/* Sets the 16-bit value through the module object's motion-id pointer (0x500C). */
void MiniPageStatSet(s16 arg1)
{
    OMOBJ *work;

    work = MiniPageObj;
    *work->mtnId = arg1;
}

/* Returns 1 once the module object's work[0] has reached 10 (0x5034). */
s16 MiniPageReadyCheck(void)
{
    OMOBJ *work;

    work = MiniPageObj;
    if ((u32) work->work[0] >= 10) {
        return 1;
    }
    return 0;
}

/* Module hand-off wait (0x506C): clears the module object's motion value, work[0-3] and objFunc, sets objFunc to func, then sleeps a frame at a time until the motion value is nonzero. */
void MiniPageExec(OMOBJFUNC func)
{
    OMOBJ *obj = MiniPageObj;

    MiniPageStatSet(0);
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = func;
    while (obj->mtnId[0] == 0) {
        HuPrcVSleep();
    }
}

/* Module object spawn (0x5100): adds the two plain objects MiniPageObj and MiniSlotObj in the object manager MiniObjMan (prio 0x1000, 2 models, 2 motions, no group, no callback), then adds MiniCursorObj the same way with fn_1_44BC as its callback. */
void MiniObjInit(void)
{
    MiniPageObj = omAddObjEx(MiniObjMan, 0x1000, 2, 2, -1, NULL);
    MiniSlotObj = omAddObjEx(MiniObjMan, 0x1000, 2, 2, -1, NULL);
    MiniCursorObj = omAddObjEx(MiniObjMan, 0x1000, 2, 2, -1, fn_1_44BC);
}

/* Indirect texture matrix of the warp. */
f32 MiniWarpIndMtx[2][3] = {
    { 0.03f, 0.0f, 0.0f },
    { 0.0f, 0.03f, 0.0f },
};

/* Material hook (0x51B0): copies the framebuffer into MiniFbBuf, loads it and the two sprite anims MiniWarpAnimA/MiniWarpAnimB as textures,
   projects texture 0 from the camera and scrolls an indirect warp (offsets MiniWarpScrollA/MiniWarpScrollB). */
void fn_1_51B0(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    Mtx modelMtx;
    Mtx texMtx;
    Mtx invCameraMtx;
    Mtx projMtx;
    HU3D_CAMERA *camera = &Hu3DCamera[Hu3DCameraNo];

    Hu3DFbCopyExec(0, 0, 640, 480, GX_TF_RGB565, 0, MiniFbBuf);
    GXPixModeSync();
    Hu3DTexLoad(MiniFbBuf, 640, 480, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, 1, GX_TEXMAP0);
    HuSprTexLoad(MiniWarpAnimA, 0, GX_TEXMAP1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    HuSprTexLoad(MiniWarpAnimB, 0, GX_TEXMAP2, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    C_MTXLightPerspective(projMtx, camera->fov, camera->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXInverse(Hu3DCameraMtx, invCameraMtx);
    PSMTXConcat(invCameraMtx, drawObj->matrix, modelMtx);
    PSMTXConcat(projMtx, Hu3DCameraMtx, texMtx);
    PSMTXConcat(texMtx, modelMtx, texMtx);
    GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX3x4);
    GXSetNumTexGens(2);
    GXSetNumTevStages(1);
    GXSetNumIndStages(1);
    GXSetNumChans(0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    PSMTXIdentity(texMtx);
    mtxTransCat(texMtx, MiniWarpScrollA, MiniWarpScrollB, 0.0f);
    MiniWarpScrollA += 0.0001f;
    MiniWarpScrollB += 0.0001f;
    mtxScaleCat(texMtx, 0.5f, 0.5f, 0.5f);
    GXLoadTexMtxImm(texMtx, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetIndTexMtx(GX_ITM_0, MiniWarpIndMtx, -1);
}

/* Model camera and attribute setter (0x554C): on mode 0 the first five models of MiniStageObj get camera bit 1 on model 0, attr reset on models 0-4, and attr set on models 5-8; mode 1 swaps the set and reset. Each model gets a Hu3DMotionShiftSet with attr 0x40001 and its motion id. */
void MiniStageSet(s16 mode)
{
    OMOBJ *obj;
    s16 i;

    obj = MiniStageObj;
    if (mode == 0) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 5; i++) {
            Hu3DModelAttrReset(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
        }
        for (i = 0; i < 4; i++) {
            Hu3DModelAttrSet(obj->mdlId[i + 5], 1);
            Hu3DMotionShiftSet(obj->mdlId[i + 5], obj->mtnId[i + 5], 0.0f, 0.0f, 0x40000001);
        }
    }
    if (mode == 1) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 5; i++) {
            Hu3DModelAttrSet(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
        }
        for (i = 0; i < 4; i++) {
            Hu3DModelAttrReset(obj->mdlId[i + 5], 1);
            Hu3DMotionShiftSet(obj->mdlId[i + 5], obj->mtnId[i + 5], 0.0f, 0.0f, 0x40000001);
        }
    }
}

/* Init objfunc of MiniStageObj (0x57B0): creates the nine stage models (0xB40000-8) with their motions, the shadow map on
   model 1, the two warp sprite anims and the framebuffer copy buffer, hooks fn_1_51B0 on model 8 (layer 1), then
   switches to the mode 0 view (MiniStageSet). */
void MiniStageInit(OMOBJ *obj)
{
    s16 i;

    for (i = 0; i < 5; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(i + 0xB40000, HU_MEMNUM_OVL, 2));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
    }
    for (i = 0; i < 4; i++) {
        obj->mdlId[i + 5] = Hu3DModelCreate(HuDataSelHeapReadNum(i + 0xB40005, HU_MEMNUM_OVL, 2));
        obj->mtnId[i + 5] = Hu3DMotionIDGet(obj->mdlId[i + 5]);
    }
    Hu3DModelShadowMapSet(obj->mdlId[1]);
    MiniWarpAnimA = HuSprAnimRead(HuDataSelHeapReadNum(0xB40037, HU_MEMNUM_OVL, 2));
    MiniWarpAnimB = HuSprAnimRead(HuDataSelHeapReadNum(0xB40037, HU_MEMNUM_OVL, 2));
    MiniFbBuf = HuMemDirectMallocNum(2, GXGetTexBufferSize(640, 480, GX_TF_RGB565, 0, 0), HU_MEMNUM_OVL);
    Hu3DModelMatHookSet(obj->mdlId[8], fn_1_51B0);
    Hu3DModelLayerSet(obj->mdlId[8], 1);
    MiniStageSet(0);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Sets (arg1 == 0) or resets the attribute 1 of the object's first model (0x5A98). */
void MiniGuideShow(s16 arg1)
{
    OMOBJ *obj;

    obj = MiniGuideObj;
    if (arg1 == 0) {
        Hu3DModelAttrSet(obj->mdlId[0], 1);
    } else {
        Hu3DModelAttrReset(obj->mdlId[0], 1);
    }
}

void fn_1_5AFC(OMOBJ *obj)
{
    HuVecF path[2] = { { 0.0f, 0.0f, 300.0f }, { -290.0f, 0.0f, 800.0f } };

    MiniModelMoveLineTurn(obj->mdlId[0], &path[0], &path[1], (f32) obj->work[0], 60.0f, 30.0f);
    if (++obj->work[0] > 90) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 10.0f, 0x40000001);
        obj->work[0] = 0;
        obj->work[1] = 1;
        obj->objFunc = NULL;
    }
}

/* Model motion shift and wait (0x5C0C): on the object in MiniGuideObj, shifts model 0 to motion 1 over 0 to 10 (attr 0x40000001) at speed 2, zeroes work[0] and sets objFunc to fn_1_5AFC, then sleeps a frame at a time until objFunc is cleared. */
void MiniGuideWalk(void)
{
    OMOBJ *obj;

    obj = MiniGuideObj;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[1], 0.0f, 10.0f, 0x40000001);
    Hu3DMotionShiftSpeedSet(obj->mdlId[0], 2.0f);
    obj->work[0] = 0;
    obj->objFunc = fn_1_5AFC;
    while ((u32) obj->objFunc != 0) {
        HuPrcVSleep();
    }
}

void fn_1_5CB0(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(obj->mdlId[0])) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[obj->work[0]], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->objFunc = NULL;
    }
}

void fn_1_5D38(s16 motion, f32 time, u32 attr, s16 next)
{
    OMOBJ *obj = MiniGuideObj;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[motion], 0.0f, time, attr);
    if (next != -1) {
        obj->work[0] = next;
        obj->objFunc = (OMOBJFUNC)fn_1_5CB0;
    }
}

void MiniGuideTalk(s16 mode)
{
    OMOBJ *obj;

    if (mode == 1) {
        HuAudFXPlay(0x347);
    }
    if (mode == 2) {
        HuAudFXPlay(0x348);
    }
    if (mode == 3) {
        HuAudFXPlay(0x349);
    }
    obj = MiniGuideObj;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[2], 0.0f, 10.0f, 0);
    obj->work[0] = 0;
    obj->objFunc = (OMOBJFUNC)fn_1_5CB0;
}

/* Init objfunc of the guide object (MiniGuideObj): creates the guide model and its three motions, puts
 * it on the shadow layer and places it (a different spot when the menu is entered fresh). */
void MiniGuideInit(OMOBJ *obj)
{
    s16 i;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB40009, HU_MEMNUM_OVL, 2));
    for (i = 0; i < 3; i++) {
        obj->mtnId[i] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB4000A + i, HU_MEMNUM_OVL, 2));
    }
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelShadowSet(obj->mdlId[0]);
    if (MiniEvtNo == 0) {
        Hu3DModelPosSet(obj->mdlId[0], 0.0f, 0.0f, 300.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
    } else {
        Hu3DModelPosSet(obj->mdlId[0], -290.0f, 0.0f, 800.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 30.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
    }
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Shows (nonzero) or hides (0) the eight walker models. */
void MiniWalkerShow(s16 show)
{
    MDMINI_WALKER *w = NULL;
    s16 i = 0;

    for (w = MiniWalker; i < 8; i++, w++) {
        if (show == 0) {
            Hu3DModelAttrSet(w->model, 1);
        } else {
            Hu3DModelAttrReset(w->model, 1);
        }
    }
}

/* Walker step (0x6138): state 0 picks a random next state (1 wait, 2 walk to a random point around center, 3 turn),
   1 waits, 2 walks pathA -> pathB with MiniModelMoveLineTurn, 3 eases the yaw from motStart to motEnd. */
void fn_1_6138(MDMINI_WALKER *walker, s16 stateNum, HuVecF *center, float radius)
{
    HuVecF v;
    float ang;
    float r;
    switch (walker->state) {
        case 0:
            walker->state = frandmod(stateNum) + 1;
            walker->subState = 0;
            walker->timer = frandmod(180) + 180;
            Hu3DModelPosGet(walker->model, &walker->pathA);
            ang = 360.0f * frandf();
            r = radius + 50.0f * frandf();
            walker->pathB.x = center->x + r * sin(M_PI * ang / 180.0);
            walker->pathB.y = center->y;
            walker->pathB.z = center->z + r * cos(M_PI * ang / 180.0);
            Hu3DModelRotGet(walker->model, &v);
            if (v.y < 0.0f) {
                v.y += 360.0f;
            }
            if (v.y >= 360.0f) {
                v.y -= 360.0f;
            }
            Hu3DModelRotSetV(walker->model, &v);
            walker->motStart = v.y;
            walker->motEnd = v.y + (180.0f * frandf() - 90.0f);
            if (radius == 0.0f && walker->state == 2) {
                walker->state = 3;
            }
            if (walker->state == 2) {
                v.x = walker->pathA.x - walker->pathB.x;
                v.y = walker->pathA.y - walker->pathB.y;
                v.z = walker->pathA.z - walker->pathB.z;
                walker->timer = 0.75f * sqrtf(v.x * v.x + v.z * v.z);
                if (walker->timer <= 30) {
                    walker->state = 1;
                    walker->subState = 0;
                    walker->timer = frandmod(180) + 180;
                    Hu3DMotionShiftSet(walker->model, walker->mtnA, 0.0f, 10.0f, 0x40000001);
                    ang = 1.0f + frandf();
                    Hu3DMotionShiftSpeedSet(walker->model, ang);
                } else {
                    Hu3DMotionShiftSet(walker->model, walker->mtnB, 0.0f, 10.0f, 0x40000001);
                }
            } else {
                Hu3DMotionShiftSet(walker->model, walker->mtnA, 0.0f, 10.0f, 0x40000001);
                ang = 1.0f + frandf();
                Hu3DMotionShiftSpeedSet(walker->model, ang);
            }
            break;
        case 1:
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
        case 2:
            MiniModelMoveLineTurn(walker->model, &walker->pathA, &walker->pathB, walker->subState, walker->timer, 30.0f);
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
        case 3:
            ang = MiniLerp(walker->motStart, walker->motEnd, walker->subState, walker->timer);
            Hu3DModelRotSet(walker->model, 0.0f, ang, 0.0f);
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
    }
}

/* The two ends of the way of walker 4. */
HuVecF MiniWalkerCrossPos[2] = {
    { 501.0f, 1174.0f, -4200.0f },
    { -1580.0f, 1174.0f, -627.0f },
};
/* Home of walkers 0 to 3. */
HuVecF MiniWalkerPos[4] = {
    { 950.0f, 0.0f, -1500.0f },
    { 500.0f, 0.0f, 0.0f },
    { -1320.0f, 245.0f, -2180.0f },
    { -715.0f, 370.0f, -1750.0f },
};

/* Walker objfunc (0x674C): walkers 0-3 wander around their MiniWalkerPos spot (0 and 1 within radius 150); walker 4 crosses
   between the two MiniWalkerCrossPos points in a random direction (state 1), rests 3600 frames (2) and starts over (0). */
void MiniWalkerMain(OMOBJ *obj)
{
    MDMINI_WALKER *w;
    s16 i;

    for (i = 0; i < 4; i++) {
        w = &MiniWalker[i];
        if (i == 0 || i == 1) {
            fn_1_6138(w, 3, &MiniWalkerPos[i], 150.0f);
        } else {
            fn_1_6138(w, 3, &MiniWalkerPos[i], 0.0f);
        }
    }
    i = 4;
    w = &MiniWalker[i];
    switch (w->state) {
        case 0:
            w->state = 1;
            w->subState = 0;
            w->timer = 1800;
            w->side = frandmod(2);
            if (w->side == 0) {
                Hu3DModelPosSetV(w->model, &MiniWalkerCrossPos[0]);
            } else {
                Hu3DModelPosSetV(w->model, &MiniWalkerCrossPos[1]);
            }
            Hu3DModelAttrReset(w->model, 1);
            break;
        case 1:
            if (w->side == 0) {
                MiniModelMoveLineTurn(w->model, &MiniWalkerCrossPos[0], &MiniWalkerCrossPos[1], w->subState, w->timer, 30.0f);
            } else {
                MiniModelMoveLineTurn(w->model, &MiniWalkerCrossPos[1], &MiniWalkerCrossPos[0], w->subState, w->timer, 30.0f);
            }
            if (++w->subState > w->timer) {
                w->state = 2;
                w->subState = 0;
                w->timer = 3600;
            }
            break;
        case 2:
            if (++w->subState > w->timer) {
                w->state = 0;
            }
            break;
    }
}

/* Init objfunc of MiniWalkerObj: creates its model and two joint motions, then 8 walker models (random scale, shadowed, hidden);
 * walkers 0-3 are shown at MiniWalkerPos with a random yaw, walker 4 at z 10000 with the second motion. */
void MiniWalkerInit(OMOBJ *obj)
{
    MDMINI_WALKER *w;
    s16 i;
    float val;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB4000D, HU_MEMNUM_OVL, 2));
    obj->mtnId[0] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB4000E, HU_MEMNUM_OVL, 2));
    obj->mtnId[1] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB4000F, HU_MEMNUM_OVL, 2));
    for (i = 0, w = MiniWalker; i < 8; i++, w++) {
        w->model = Hu3DModelCreate(HuDataSelHeapReadNum(0xB4000D, HU_MEMNUM_OVL, 2));
        w->mtnA = obj->mtnId[0];
        w->mtnB = obj->mtnId[1];
        val = 1.0f + 0.2f * frandf();
        Hu3DModelPosSet(w->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(w->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(w->model, val, val, val);
        Hu3DModelAttrSet(w->model, 1);
        Hu3DMotionShiftSet(w->model, w->mtnA, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        Hu3DModelShadowSet(w->model);
    }
    for (i = 0; i < 4; i++) {
        w = &MiniWalker[i];
        val = 360.0f * frandf();
        Hu3DModelPosSetV(w->model, &MiniWalkerPos[i]);
        Hu3DModelRotSet(w->model, 0.0f, val, 0.0f);
        Hu3DModelAttrReset(w->model, 1);
        Hu3DMotionShiftSet(w->model, w->mtnA, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    }
    i = 4;
    w = &MiniWalker[i];
    val = 360.0f * frandf();
    Hu3DModelPosSet(w->model, 0.0f, 0.0f, 10000.0f);
    Hu3DModelRotSet(w->model, 0.0f, val, 0.0f);
    Hu3DModelAttrReset(w->model, 1);
    Hu3DMotionShiftSet(w->model, w->mtnB, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(obj->mdlId[0], 1);
    obj->objFunc = MiniWalkerMain;
    omSetStatBit(obj, 0x100);
}

/* Stage model switch (0x6D9C): mode 0 hides the two MiniWarpMdl models and clears MiniWarpCopyF. Otherwise it plays 0x38C and
   0x38E, shows them, sets the halfword at +0x58 of the first model's hook work, sets MiniWarpCopyF, waits a frame, hides
   models 0-4 of MiniStageObj and shows 5-8 (each shifted to its motion), hides the MiniGuideObj model and the eight walkers,
   and sleeps 300 frames. */
void MiniWarpExec(s16 mode)
{
    HU3D_MODEL *model = NULL;
    MDMINI_FXP *fx = NULL;
    s32 unused = 0;

    if (mode == 0) {
        Hu3DModelAttrSet(MiniWarpMdl[0], 1);
        Hu3DModelAttrSet(MiniWarpMdl[1], 1);
        MiniWarpCopyF = 0;
    } else {
        HuAudFXPlay(0x38C);
        HuAudFXPlay(0x38E);
        Hu3DModelAttrReset(MiniWarpMdl[0], 1);
        Hu3DModelAttrReset(MiniWarpMdl[1], 1);
        model = &Hu3DData[MiniWarpMdl[0]];
        fx = model->hookData;
        fx->state = 1;
        MiniWarpCopyF = 1;
        HuPrcVSleep();
        MiniStageSet(1);
        MiniGuideShow(0);
        MiniWalkerShow(0);
        HuPrcSleep(300);
    }
}

void MiniWarpHook(HU3D_MODEL *model, MDMINI_FXP *p)
{
    MDMINI_FXENT *ent;
    s16 i;
    float v;

    if (p->state == 0) {
        return;
    }
    p->attr = 12;
    if (p->state == 1) {
        p->variant = frandmod(4);
        for (i = 0, ent = p->ent; i < p->cnt; i++, ent++) {
            ent->on = 1;
            ent->pos[0] = (float)((i % 9) * 200 - 0x32A);
            ent->pos[1] = (float)(0x43C - (i / 9) * 200);
            ent->pos[2] = -300.0f;
            ent->vel[0] = 0.0f;
            ent->vel[1] = 0.0f;
            ent->vel[2] = 0.0f;
            ent->scale[0] = 0.0f;
            ent->scale[1] = 0.0f;
            ent->scale[2] = 0.0f;
            ent->unk2C[0][0] = ent->unk2C[0][1] = 0.0f;
            ent->unk2C[1][0] = ent->unk2C[1][1] = 0.0f;
            ent->unk2C[2][0] = ent->unk2C[2][1] = 0.0f;
            ent->unk2C[3][0] = ent->unk2C[3][1] = 0.0f;
            ent->color[0] = 0xFF;
            ent->color[1] = 0xFF;
            ent->color[2] = 0xFF;
            ent->color[3] = 0xFF;
            ent->time = 0;
            switch (p->variant) {
            case 0:
                ent->time = i * -1;
                break;
            case 1:
                ent->time = (0x50 - i) * -1;
                break;
            case 2:
                ent->time = i * -1;
                break;
            case 3:
                ent->time = (0x50 - i) * -1;
                break;
            default:
                ent->time = i * -1;
                break;
            }
            ent->dur = 60;
        }
        p->state = 2;
        p->time = 0;
        p->dur = 180;
    }
    if (p->state == 2) {
        for (i = 0, ent = p->ent; i < p->cnt; i++, ent++) {
            v = MiniEaseOut(0.0f, 450.0f, ent->time, ent->dur);
            ent->scale[0] = v;
            ent->scale[1] = v;
            ent->scale[2] = v;
            if (++ent->time > ent->dur) {
                ent->time = ent->dur + 10;
            }
        }
        if (++p->time > p->dur) {
            p->state = 3;
            p->time = 0;
            p->dur = 60;
            Hu3DModelAttrSet(MiniWarpMdl[1], 1);
        }
    }
    if (p->state == 3) {
        v = MiniLerp(255.0f, 0.0f, p->time, p->dur);
        for (i = 0, ent = p->ent; i < p->cnt; i++, ent++) {
            ent->color[3] = (u8)v;
        }
        if (++p->time > p->dur) {
            p->state = 4;
            p->time = 0;
            p->dur = 60;
            Hu3DModelAttrSet(MiniWarpMdl[0], 1);
        }
    }
}

/* Copies the frame to the FB buffer when MiniWarpBuf is set and MiniWarpCopyF is 0 (0x74E8). */
void fn_1_74E8(void)
{
    if ((u32) MiniWarpBuf != 0 && MiniWarpCopyF == 0) {
        Hu3DFbCopyExec(0, 0, 0x280, 0x1E0, 4, 1, MiniWarpBuf);
    }
}

void fn_1_7554(HU3D_MODEL *model, Mtx *mtx)
{
    Mtx pos;
    Mtx44 proj;

    if (MiniWarpBuf) {
        C_MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 10.0f);
        GXSetProjection(proj, GX_ORTHOGRAPHIC);
        Hu3DTexLoad(MiniWarpBuf, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE, GX_TEXMAP0);
        GXSetNumChans(0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        PSMTXIdentity(pos);
        GXLoadPosMtxImm(pos, GX_PNMTX0);
        GXSetZCompLoc(GX_FALSE);
        GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
        GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXSetCullMode(GX_CULL_NONE);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(0.0f, 0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(640.0f, 0.0f, 0.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(640.0f, 480.0f, 0.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(0.0f, 480.0f, 0.0f);
        GXTexCoord2f32(0.0f, 1.0f);
    }
}

/* Setup-scene effect: particle grid model plus the framebuffer-copy hook layer. */
void MiniWarpInit(void)
{
    ANIMDATA *anim;
    s16 m;

    fn_1_1EE34(4);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB40036, HU_MEMNUM_OVL, 2));
    m = MiniParticleCreate(anim, 0x51, (HU3D_PARTICLE_HOOK)MiniWarpHook, 1);
    Hu3DModelAttrSet(m, 1);
    Hu3DModelLayerSet(m, 7);
    MiniWarpMdl[0] = m;
    MiniWarpBuf = HuMemDirectMallocNum(0, GXGetTexBufferSize(320, 240, 4, 0, 0), HU_MEMNUM_OVL);
    Hu3DLayerHookSet(5, (HU3D_LAYER_HOOK)fn_1_74E8);
    m = Hu3DHookFuncCreate(fn_1_7554);
    Hu3DModelAttrSet(m, 1);
    Hu3DModelLayerSet(m, 6);
    MiniWarpMdl[1] = m;
    MiniWarpCopyF = 0;
}

/* Shutdown (0x7A20): stops the objfuncs of the module objects, hides all 43 sprite groups, closes the window and the
   guide, then waits 5 frames. */
void MiniClose(void)
{
    s16 i;

    MiniStageObj->objFunc = NULL;
    MiniGuideObj->objFunc = NULL;
    MiniWalkerObj->objFunc = NULL;
    MiniPageObj->objFunc = NULL;
    MiniSlotObj->objFunc = NULL;
    MiniCursorObj->objFunc = NULL;
    MiniSprOfsObj->objFunc = NULL;
    for (i = 0; i < 43; i++) {
        HuSprGrpAttrSet(MiniGrp[i], 4);
    }
    MiniHelpWinClose();
    MiniMesWinClose();
    HuPrcSleep(5);
}

/* Empty stub (0x7B18). */
void fn_1_7B18(void)
{
}

/* Main process (0x7B1C): runs the setup (MiniMenuMain), fades out, clears the minigame exit flags, then by result
   returns to the caller after banking the play count (0) or starts the picked board's minigame overlay once the
   preload is done (1). */
void MiniMenuProc(void)
{
    s16 result;
    OMOVLHIS *his;

    result = MiniMenuMain();
    HuAudSStreamAllFadeOut(1000);
    WipeCreate(WIPE_MODE_IN + 1, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    MgInstExitF = 0;
    MgPauseExitF = 0;
    MgExitReq = 0;
    _ClearFlag(0x30001);
    _ClearFlag(0x30002);
    _ClearFlag(0x30003);
    _ClearFlag(0x30004);
    _ClearFlag(0x30005);
    GwSystem.mgInstDispF = 1;
    switch (result) {
        case 0:
            MiniClose();
            OSReport("\n# !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
            OSReport("# SAVE :: Mileage point (%5d)\n", GWMgPlayNumGet() * 10);
            OSReport("# !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n\n");
            GWBankStarAdd(GWMgPlayNumGet() * 10);
            SLSaveMode(0);
            omOvlReturnEx(1, 1);
            break;
        case 1:
            his = omOvlHisGet(0);
            omOvlHisChg(0, his->ovl, 1, MiniSetting.modeNo);
            if (MiniSetting.modeNo == 0) {
                MgModeWork[0] = 0;
            }
            _SetFlag(0x30001);
            MiniOvlDataReadWait();
            omOvlCallEx(MiniOvlTbl[MiniSetting.modeNo], 1, 0, 0);
            break;
    }
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Main process setup: object manager, default setup values, camera, light, shadow, the script/page/guide objects,
 * the hook model of the scene effect, the dialog window frame and the 3 D background sprite, then the main
 * process fn_1_78E0. */
void MiniInit(void)
{
    MiniObjMan = omInitObjMan(0x20, 0x2000);
    omGameSysInit(MiniObjMan);
    MiniWorkInit();
    MiniCameraInit();
    MiniLightInit();
    MiniShadowInit();
    MiniSprInit();
    MiniMesWinInit(10);
    MiniObjInit();
    MiniWarpInit();
    MiniSubHelpWinInit();
    MiniStageObj = omAddObjEx(MiniObjMan, 0x1000, 0x10, 0x10, -1, MiniStageInit);
    MiniGuideObj = omAddObjEx(MiniObjMan, 0x1000, 0x10, 0x10, -1, MiniGuideInit);
    MiniWalkerObj = omAddObjEx(MiniObjMan, 0x1000, 0x10, 0x10, -1, MiniWalkerInit);
    HuPrcChildCreate(MiniMenuProc, 0x3000, 0x3000, 0, MiniObjMan);
}

/* Module setup (0x870C): logs the overlay state, frees the AR directories and starts MiniInit. */
void ObjectSetup(void)
{
    OSReport("# --------------------------------------------------\n");
    OSReport("# MARIO PARTY 7 :: MP7-SYS-\?\?\? MINIGAME MODE\n");
    OSReport("# --------------------------------------------------\n");
    MiniEvtNo = omovlevtno;
    MiniEvtStat = omovlstat;
    if (MiniEvtNo == 0) {
        GWMgPlayNumSet(0);
    }
    MiniDataFree();
    MiniInit();
}

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

/* REL entry (0x8850): runs the static constructors, then the module setup. Same shape as REL/executor.c. */
s32 _prolog(void)
{
    const VoidFunc *ctors = _ctors;

    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    ObjectSetup();
    return 0;
}

/* REL exit (0x88A4): runs the static destructors. */
void _epilog(void)
{
    const VoidFunc *dtors = _dtors;

    while (*dtors != 0) {
        (**dtors)();
        dtors++;
    }
}

/* Places of the sprite groups: x, y and the scale in z. */
HuVecF MiniLayoutTbl[54] = {
    { 162.0f, 200.0f, 0.65f }, /* 0x00 */
    { 246.0f, 200.0f, 0.65f }, /* 0x01 */
    { 330.0f, 200.0f, 0.65f }, /* 0x02 */
    { 414.0f, 200.0f, 0.65f }, /* 0x03 */
    { 100.0f, 92.0f, 1.0f }, /* 0x04 */
    { 100.0f, 164.0f, 1.0f }, /* 0x05 */
    { 100.0f, 236.0f, 1.0f }, /* 0x06 */
    { 100.0f, 308.0f, 1.0f }, /* 0x07 */
    { 246.0f, 104.0f, 0.65f }, /* 0x08 */
    { 330.0f, 104.0f, 0.65f }, /* 0x09 */
    { 414.0f, 104.0f, 0.65f }, /* 0x0A */
    { 498.0f, 104.0f, 0.65f }, /* 0x0B */
    { 246.0f, 182.0f, 0.65f }, /* 0x0C */
    { 330.0f, 182.0f, 0.65f }, /* 0x0D */
    { 414.0f, 182.0f, 0.65f }, /* 0x0E */
    { 498.0f, 182.0f, 0.65f }, /* 0x0F */
    { 246.0f, 260.0f, 0.65f }, /* 0x10 */
    { 330.0f, 260.0f, 0.65f }, /* 0x11 */
    { 414.0f, 260.0f, 0.65f }, /* 0x12 */
    { 498.0f, 260.0f, 0.65f }, /* 0x13 */
    { 100.0f, 92.0f, 0.45f }, /* 0x14 */
    { 100.0f, 164.0f, 0.45f }, /* 0x15 */
    { 100.0f, 236.0f, 0.45f }, /* 0x16 */
    { 100.0f, 308.0f, 0.45f }, /* 0x17 */
    { 100.0f, 92.0f, 0.45f }, /* 0x18 */
    { 100.0f, 164.0f, 0.45f }, /* 0x19 */
    { 100.0f, 236.0f, 0.45f }, /* 0x1A */
    { 100.0f, 308.0f, 0.45f }, /* 0x1B */
    { 260.0f, 185.0f, 0.85f }, /* 0x1C */
    { 372.0f, 185.0f, 0.85f }, /* 0x1D */
    { 484.0f, 185.0f, 0.85f }, /* 0x1E */
    { 260.0f, 287.0f, 0.85f }, /* 0x1F */
    { 372.0f, 287.0f, 0.85f }, /* 0x20 */
    { 484.0f, 287.0f, 0.85f }, /* 0x21 */
    { 744.0f, 92.0f, 1.0f }, /* 0x22 */
    { 744.0f, 164.0f, 1.0f }, /* 0x23 */
    { 744.0f, 236.0f, 1.0f }, /* 0x24 */
    { 744.0f, 308.0f, 1.0f }, /* 0x25 */
    { 708.0f, 182.0f, 0.65f }, /* 0x26 */
    { 372.0f, 182.0f, 0.65f }, /* 0x27 */
    { 708.0f, 236.0f, 0.85f }, /* 0x28 */
    { 372.0f, 236.0f, 0.85f }, /* 0x29 */
    { 160.0f, 92.0f, 1.0f }, /* 0x2A */
    { 160.0f, 164.0f, 1.0f }, /* 0x2B */
    { 160.0f, 236.0f, 1.0f }, /* 0x2C */
    { 160.0f, 308.0f, 1.0f }, /* 0x2D */
    { 372.0f, 236.0f, 1.25f }, /* 0x2E */
    { -168.0f, 92.0f, 1.0f }, /* 0x2F */
    { -168.0f, 164.0f, 1.0f }, /* 0x30 */
    { -168.0f, 236.0f, 1.0f }, /* 0x31 */
    { -168.0f, 308.0f, 1.0f }, /* 0x32 */
    { 708.0f, 236.0f, 1.25f }, /* 0x33 */
    { 708.0f, 200.0f, 0.65f }, /* 0x34 */
    { 288.0f, 200.0f, 0.65f }, /* 0x35 */
};

/* Shared page layout animator step. Moves and scales the page sprite group a2 along the MiniLayoutTbl rows a4 -> a5
 * (-> a6 when a6 != -1) at the frame obj->work[0]; a3 selects the staggered form (20 frames, delayed by five
 * frames times the slot index obj->work[2]) over the plain 30 frame form, and obj->work[1] overrides the length. */
void fn_1_88F0(OMOBJ *obj, s16 a2, s16 a3, s16 a4, s16 a5, s16 a6)
{
    s16 time = obj->work[0];
    s16 dur = 30;
    s16 delay;

    if (a3) {
        dur = 20;
    }
    delay = 0;
    if (a3) {
        delay = obj->work[2];
    }
    if (a6 == -1) {
        fn_1_4AE8(a2, time - delay * 5, dur, &MiniLayoutTbl[a4],
            &MiniLayoutTbl[a5], NULL);
    } else {
        fn_1_4AE8(a2, time - delay * 5, dur, &MiniLayoutTbl[a4],
            &MiniLayoutTbl[a5], &MiniLayoutTbl[a6]);
    }
}

/* Page 5 slot animator: for mode 0/2 slides the four slot groups (4-7) in, for 1/3 slides them out. Shows the
 * active slot count (unk6) and clears the sprite offset registry on the first and last frame. Returns 1 after
 * 36 frames. */
s16 fn_1_9734(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 4; i++) {
            fn_1_49F8(4 + i, 80 + i * 10);
        }
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 4; i++) {
                if (i < MiniSetting.unk6) {
                    fn_1_46B0(4 + i, 0, 1);
                } else {
                    fn_1_46B0(4 + i, 0, 2);
                }
            }
            fn_1_2790(0);
            MiniSprOfsClear();
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 4; i++) {
            fn_1_88F0(obj, 4 + i, 0, 0x34, 0x35, 0 + i); // MATCH HACK
        }
    }
    if (mode == 1 || mode == 3) {
        for (i = 0; i < 4; i++) {
            fn_1_88F0(obj, 4 + i, 0, 0 + i, 0x35, 0x34); // MATCH HACK
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 1 || mode == 3) {
            for (i = 0; i < 4; i++) {
                fn_1_45C4(4 + i, NULL, 0);
            }
            fn_1_2790(0);
            MiniSprOfsClear();
        }
        return 1;
    }
    return 0;
}

/* Page 5 input objfunc (number of COM players): the highest value is the number of free pads (HuPadStatGet == 0, at
 * least 1). Left/right steps MiniSetting.unk6 inside 1..that count (wrapping), the first unk6 panels show the human
 * icon and the rest the COM icon, the slot flag `order` marks which panels take a free pad, and the arrow sprites
 * (members 2/3 beside the page) show when more than one choice exists. work[1] = value changed. */
void fn_1_9C00(OMOBJ *obj)
{
    s16 num = 1;
    s16 cnt = 0;
    s16 i;

    obj->work[1] = 0;
    for (i = 0; i < 4; i++) {
        if (HuPadStatGet(i) == 0) {
            cnt++;
        }
    }
    if (cnt < num) {
        cnt = num;
    }
    if (cnt >= MiniSetting.unk6) {
        if (++obj->work[0] > 10) {
            obj->work[0] = 100;
            if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
                if (--MiniSetting.unk6 < num) {
                    MiniSetting.unk6 = cnt;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
                if (++MiniSetting.unk6 > cnt) {
                    MiniSetting.unk6 = num;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        }
    } else {
        MiniSetting.unk6 = cnt;
        obj->work[0] = 0;
    }
    for (i = 0, num = MiniSetting.unk6; i < 4; i++) {
        if (i < MiniSetting.unk6) {
            fn_1_46B0(i + 4, 0, 1);
        } else {
            fn_1_46B0(i + 4, 0, 2);
        }
        if (i == 0 || (num > 0 && HuPadStatGet(i) == 0)) {
            num--;
            MiniPlayer[i].order = 0;
        } else {
            MiniPlayer[i].order = 1;
        }
    }
    MiniArrowHide();
    if (cnt > 1) {
        MiniArrowShow(0xC, -1, 288.0f, 200.0f, 198.0f, 0.0f);
    }
    if (obj->work[1] == 1) {
        MiniArrowPush();
    }
}

/* Page 4 init: resets the pop scales and installs the page 4 input objfunc. */
void fn_1_A324(OMOBJ *obj)
{

    MiniArrowScaleSet(1.5f);
    obj->objFunc = fn_1_9C00;
    MiniPageStatSet(1);
}

void fn_1_A3B8(OMOBJ *obj)
{

    MiniArrowHide();
    obj->objFunc = NULL;
    MiniPageStatSet(1);
}

/* Page 5 step 0: counts the connected controllers into unk6 (at least 1) on the first frame, then runs the animator in mode 0. */
void fn_1_A45C(OMOBJ *obj)
{
    s16 i;

    if (obj->work[0] == 0) {
        MiniSetting.unk6 = 0;
        for (i = 0; i < 4; i++) {
            if (HuPadStatGet(i) == 0) {
                MiniSetting.unk6++;
            }
        }
        if (MiniSetting.unk6 < 1) {
            MiniSetting.unk6 = 1;
        }
    }
    if (fn_1_9734(obj, 0)) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page 5 step 1: resets the 8 player slots to COM defaults (team = slot, slot 0 stays human) and runs the animator in mode 1. */
void fn_1_A550(OMOBJ *obj)
{
    s16 i;

    if (obj->work[0] == 0) {
        for (i = 0; i < 4; i++) {
            MiniPlayer[i].comF = 1;
            MiniPlayer[i].comDif = 1;
            MiniPlayer[i].team = i;
            if (MiniPlayer[i].order == 0) {
                MiniPlayer[i].comF = 0;
            } else {
                MiniPlayer[i].comF = 1;
            }
            MiniPlayer[i].order = i;
        }
    }
    if (fn_1_9734(obj, 1)) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page 5 step 0: counts the connected controllers into unk6 (at least 1) on the first frame, then runs the animator in mode 0. */
void fn_1_A6B4(OMOBJ *obj)
{
    s16 i;

    if (obj->work[0] == 0) {
        MiniSetting.unk6 = 0;
        for (i = 0; i < 4; i++) {
            if (HuPadStatGet(i) == 0) {
                MiniSetting.unk6++;
            }
        }
        if (MiniSetting.unk6 < 1) {
            MiniSetting.unk6 = 1;
        }
    }
    if (fn_1_9734(obj, 2)) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Same as fn_1_B640 with fn_1_9734 kind 3 (0xA7A8). */
void fn_1_A7A8(OMOBJ *obj)
{
    if (fn_1_9734(obj, 3) != 0) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page 7 element animator (player slot panels 0-3 with their character icons 4-11). Mode 0 sets the panels up
 * (priorities, variant banks, character icons placed beside their panel through the sprite offset registry, the
 * COM state decides which icon members show) and slides them in, 3 slides them out and hides everything again
 * (clearing the registry), 1 and 2 slide the panels between the layouts. Returns 1 after 36 frames. */
s16 fn_1_A810(OMOBJ *obj, s16 mode)
{
    s16 lo = 0;
    s16 count = 4;
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (MiniSetting.mode == 1) {
        lo = 1;
        count = 2;
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < count; i++) {
            fn_1_49F8(i, 0x5A);
        }
        for (i = 0; i < 4; i++) {
            fn_1_49F8(i + 4, 0x50);
        }
        if (mode == 0) {
            if (MiniSetting.mode == 0) {
                for (i = 0; i < count; i++) {
                    fn_1_4A9C(i, 0, 2);
                    fn_1_45C4(i, NULL, 1);
                }
                for (i = 0; i < 4; i++) {
                    fn_1_4770(i + 4, -1, 0.0f, 0.0f, 0.45f, i);
                    if (MiniPlayer[i].comF == 0) {
                        fn_1_46B0(i + 4, 0, 1);
                    } else {
                        fn_1_46B0(i + 4, 0, 2);
                    }
                }
            } else {
                for (i = 0; i < count; i++) {
                    fn_1_4A9C(i, 0, 0);
                    fn_1_45C4(i, NULL, 1);
                }
                for (i = 0; i < 4; i++) {
                    if (MiniPlayer[i].order % 2 == 0) {
                        fn_1_4770(i + 4, -1, -30.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                    } else {
                        fn_1_4770(i + 4, -1, 30.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                    }
                    if (MiniPlayer[i].comF == 0) {
                        fn_1_46B0(i + 4, 0, 1);
                    } else {
                        fn_1_46B0(i + 4, 0, 2);
                    }
                }
            }
            fn_1_2790(1);
        }
    }
    if (mode == 0) {
        for (i = 0; i < count; i++) {
            obj->work[2] = i;
            fn_1_88F0(obj, (s32)i, 1, 0x22 + lo + i, 4 + lo + i, -1); // MATCH HACK
        }
    }
    if (mode == 2) {
        for (i = 0; i < count; i++) {
            obj->work[2] = i;
            fn_1_88F0(obj, (s32)i, 1, 4 + lo + i, 0x22 + lo + i, -1); // MATCH HACK
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 3) {
            for (i = 0; i < 4; i++) {
                fn_1_45C4(i, NULL, 0);
            }
            for (i = 0; i < 8; i++) {
                fn_1_45C4(i + 4, NULL, 0);
            }
            fn_1_2790(0);
            MiniSprOfsClear();
        }
        return 1;
    }
    return 0;
}

/* Empty stub (0xB5D4). */
void fn_1_B5D4(void)
{
}

/* Clears the object's function and sets the motion-id value to 1 (0xB5D8). */
void fn_1_B5D8(OMOBJ *obj)
{
    obj->objFunc = NULL;
    MiniPageStatSet(1);
}

/* Same as fn_1_B5D8 (0xB60C). */
void fn_1_B60C(OMOBJ *obj)
{
    obj->objFunc = NULL;
    MiniPageStatSet(1);
}

/* Clears the function and sets the motion id when fn_1_A810 (kind 0) is nonzero (0xB640). */
void fn_1_B640(OMOBJ *obj)
{
    if (fn_1_A810(obj, 0) != 0) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Same as fn_1_B640 with fn_1_A810 kind 1 (0xB6A8). */
void fn_1_B6A8(OMOBJ *obj)
{
    if (fn_1_A810(obj, 1) != 0) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Same as fn_1_B640 with fn_1_A810 kind 2 (0xB710). */
void fn_1_B710(OMOBJ *obj)
{
    if (fn_1_A810(obj, 2) != 0) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Same as fn_1_B640 with fn_1_A810 kind 3 (0xB778). */
void fn_1_B778(OMOBJ *obj)
{
    if (fn_1_A810(obj, 3) != 0) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page 2 element animator (board panels 0xC-0x11 and the player slot panels): when work[0] is 0 it sets the board
 * panel priorities (the picked cruise on top), greys out cruises not unlocked (MiniModeOpen != 2) and in mode 0 shows the
 * panels. Mode 0 slides the board panels in, 3 slides them out together with the player panels, hiding each
 * player's character and slot sprites as its panel passes; at the end mode 3 hides the board, character and slot
 * groups and frees their offset slots. 1 and 2 finish at once. Returns 1 when done. */
s16 fn_1_B7E0(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 6; i++) {
            fn_1_49F8(i + 0xC, i * 10 + 0x50);
        }
        fn_1_49F8(MiniSetting.modeNo + 0xC, 0x46);
        for (i = 0; i < 6; i++) {
            if (MiniModeOpen[i] != 2) {
                HuSprColorSet(MiniGrp[i + 0xC], 1, 0x80, 0x80, 0x80);
            } else {
                HuSprColorSet(MiniGrp[i + 0xC], 1, 0xFF, 0xFF, 0xFF);
            }
        }
        if (mode == 0) {
            for (i = 0; i < 6; i++) {
                fn_1_45C4(i + 0xC, NULL, 1);
            }
        }
    }
    if (mode == 0) {
        for (i = 0; i < 6; i++) {
            fn_1_88F0(obj, i + 0xC, 0, 0x28, 0x29, i + 0x1C);
        }
    }
    if (mode == 3) {
        for (i = 0; i < 6; i++) {
            fn_1_88F0(obj, i + 0xC, 0, i + 0x1C, 0x29, 0x28);
        }
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_88F0(obj, 0 + i, 1, i + 4, i + 0x2F, i + 4); // MATCH HACK
            if (obj->work[0] - i * 5 == 10) {
                if (MiniSetting.mode == 0) {
                    fn_1_45C4(MiniPlayer[i].charNo + 0x12, NULL, 0);
                    fn_1_28E4(&MiniPlayer[i], 0, 0, 0);
                } else {
                    fn_1_45C4(MiniPlayer[i].charNo + 0x12, NULL, 0);
                    fn_1_28E4(&MiniPlayer[i], 0, 0, 0);
                    fn_1_45C4(MiniPlayer[i + 4].charNo + 0x12, NULL, 0);
                    fn_1_28E4(&MiniPlayer[i + 4], 0, 0, 0);
                }
            }
        }
    }
    if (mode == 1) {
        obj->work[0] = 40;
    }
    if (mode == 2) {
        obj->work[0] = 40;
    }
    if (++obj->work[0] > 35) {
        if (mode == 3) {
            for (i = 0; i < 6; i++) {
                fn_1_45C4(i + 0xC, NULL, 0);
            }
            for (i = 0; i < 12; i++) {
                fn_1_45C4(i + 0x12, NULL, 0);
                fn_1_4914(i + 0x12, -1);
            }
            for (i = 0; i < 8; i++) {
                fn_1_28E4(&MiniPlayer[i], 0, 0, 0);
                fn_1_4914(i + 0x23, -1);
                fn_1_4914(33, i + 8);
            }
        }
        return 1;
    }
    return 0;
}

/* Page 2 input objfunc: the D-pad moves the board selection on a 2x3 grid (up/down by 3, left/right by 1, wrapping),
 * then refreshes the board sheet highlight and keeps group 42 hidden. */
void fn_1_CD08(OMOBJ *obj)
{
    s16 grp;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            MiniSetting.modeNo -= 3;
            if (MiniSetting.modeNo <= -1) {
                MiniSetting.modeNo += 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            MiniSetting.modeNo += 3;
            if (MiniSetting.modeNo >= 6) {
                MiniSetting.modeNo -= 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if ((MiniSetting.modeNo -= 1) <= -1) {
                MiniSetting.modeNo += 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if ((MiniSetting.modeNo += 1) >= 6) {
                MiniSetting.modeNo -= 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        }
    }
    if (obj->work[1] == 1) {
        MiniModeNameShow(1);
        fn_1_34E0(1);
    }
    grp = 34;
    HuSprAttrSet(MiniGrp[grp], 0, 4);
    HuSprAttrSet(MiniGrp[grp], 1, 4);
    HuSprAttrReset(MiniGrp[grp], 1, 4);
}

/* Sets the object's function to fn_1_CD08 and the motion id to 1 (0xD0D4). */
void fn_1_D0D4(OMOBJ *obj)
{
    obj->objFunc = (OMOBJFUNC) fn_1_CD08;
    MiniPageStatSet(1);
}

/* Cursor hide objfunc (page 2): hides members 0 and 1 of panel group 42 and tells the script object to go on. */
void fn_1_D10C(OMOBJ *obj)
{
    s16 grp = 34;

    HuSprAttrSet(MiniGrp[grp], 0, 4);
    HuSprAttrSet(MiniGrp[grp], 1, 4);
    obj->objFunc = NULL;
    MiniPageStatSet(1);
}

/* Page 2 step 0: resets the selection, parks the element sheet and slides the elements in. */
void fn_1_D1B0(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        MiniSetting.modeNo = 0;
        MiniModeNameShow(1);
    }
    if (fn_1_B7E0(obj, 0)) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page 3 step 1: hides the member sheet group 43 and runs the animator in mode 1. */
void fn_1_D334(OMOBJ *obj)
{
    s16 grp;

    if (obj->work[0] == 0) {
        grp = 34;
        HuSprAttrSet(MiniGrp[grp], 0, 4);
        HuSprAttrSet(MiniGrp[grp], 1, 4);
    }
    if (fn_1_B7E0(obj, 1)) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Same as fn_1_B640 with fn_1_B7E0 kind 2 (0xD3FC). */
void fn_1_D3FC(OMOBJ *obj)
{
    if (fn_1_B7E0(obj, 2) != 0) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page 2 step 3: slides the elements out. */
void fn_1_D464(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        MiniModeNameShow(0);
        fn_1_34E0(0);
    }
    if (fn_1_B7E0(obj, 3)) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page element animator (0xD5B0): mode 0 slides the four player panels and the six board panels in, 3 slides them
   out, 1 moves them to the side; past 35 frames mode 1 hides every sprite group and clears the offset slots.
   Returns 1 when done. */
s16 fn_1_D5B0(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (mode == 0) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_88F0(obj, (s32)i, 1, i + 4, i + 0x2A, -1); // MATCH HACK
        }
        for (i = 0; i < 6; i++) {
            fn_1_88F0(obj, i + 0xC, 0, i + 0x1C, 0x29, 0x2E);
        }
    }
    if (mode == 3) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_88F0(obj, (s32)i, 1, i + 0x2A, i + 4, -1); // MATCH HACK
        }
        for (i = 0; i < 6; i++) {
            fn_1_88F0(obj, i + 0xC, 0, 0x2E, 0x29, i + 0x1C);
        }
    }
    if (mode == 1) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_88F0(obj, (s32)i, 1, i + 0x2A, i + 0x2F, -1); // MATCH HACK
        }
        for (i = 0; i < 6; i++) {
            fn_1_88F0(obj, i + 0xC, 0, 0x2E, 0x33, -1);
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 1) {
            for (i = 0; i < 43; i++) {
                HuSprGrpAttrSet(MiniGrp[i], 4);
            }
            MiniSprOfsClear();
        }
        return 1;
    }
    return 0;
}

/* Clears the object's function and sets the motion id to 1 when fn_1_D5B0 returns nonzero (0xD860). */
void fn_1_D860(OMOBJ *obj)
{
    if (fn_1_D5B0(obj, 0) != 0) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page 2 step 3: slides the elements out. */
void fn_1_D8C8(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        MiniModeNameShow(0);
    }
    if (fn_1_D5B0(obj, 1)) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Same as fn_1_B640 with fn_1_D5B0 kind 3 (0xDA0C). */
void fn_1_DA0C(OMOBJ *obj)
{
    if (fn_1_D5B0(obj, 3) != 0) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page 2 entry animator (from the page 8 side): when work[0] is 0 it greys out the locked boards, shows the board
 * panels and the four player panels, attaches each player's character icon, character group, slot group and
 * badge to its panel through the sprite offset registry and shows the slot markers. Mode 0 then slides the player
 * panels to the side and the board panels in. Returns 1 after 36 frames. */
s16 fn_1_DA74(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 6; i++) {
            if (MiniModeOpen[i] != 2) {
                HuSprColorSet(MiniGrp[i + 0xC], 1, 0x80, 0x80, 0x80);
            } else {
                HuSprColorSet(MiniGrp[i + 0xC], 1, 0xFF, 0xFF, 0xFF);
            }
        }
        for (i = 0; i < 6; i++) {
            fn_1_49F8(i + 0xC, 0x50);
            fn_1_45C4(i + 0xC, NULL, 1);
        }
        for (i = 0; i < 4; i++) {
            fn_1_4A9C(i, 0, 2);
            fn_1_49F8(i, 0x5A);
            fn_1_45C4(i, NULL, 1);
        }
        for (i = 0; i < 4; i++) {
            fn_1_4770(i + 4, -1, 0.0f, 0.0f, 0.45f, i);
            if (MiniPlayer[i].comF == 0) {
                fn_1_46B0(i + 4, 0, 1);
            } else {
                fn_1_46B0(i + 4, 0, 2);
            }
        }
        fn_1_2790(1);
        for (i = 0; i < 4; i++) {
            fn_1_49F8(MiniPlayer[i].charNo + 0x12, 0x46);
            fn_1_45C4(MiniPlayer[i].charNo + 0x12, NULL, 1);
            fn_1_4770(MiniPlayer[i].charNo + 0x12, -1, 0.0f, 0.0f, 0.45f, MiniPlayer[i].team);
            fn_1_4770(MiniPlayer[i].slot + 0x23, -1, 0.0f, 0.0f, 0.45f, MiniPlayer[i].team);
            fn_1_4770(0x21, MiniPlayer[i].slot + 8, 0.0f, 24.0f, 1.0f, MiniPlayer[i].team);
            fn_1_28E4(&MiniPlayer[i], 1, 0, 2);
        }
        fn_1_34E0(1);
    }
    if (mode == 0) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_88F0(obj, i, 1, i + 0x2F, i + 4, -1);
        }
        for (i = 0; i < 6; i++) {
            fn_1_88F0(obj, i + 0xC, 0, 0x28, 0x29, i + 0x1C);
        }
    }
    if (++obj->work[0] > 35) {
        return 1;
    }
    return 0;
}

/* Page 2 step 2: slides the elements in without moving the group. */
void fn_1_EBEC(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        MiniModeNameShow(1);
    }
    if (fn_1_DA74(obj, 0)) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page 8 slot list objfunc (script object MiniSlotObj): every slot whose MiniSlotMove state is 1 (sliding in) or -1 (sliding
 * out) moves its character group, its slot group and its slot marker along the MiniLayoutTbl rows (charNo + 0x1F ->
 * order + the first row of the party mode) over 10 frames, easing in or out and sinking the marker by a scale
 * term; when the ten frames are done the state becomes 2 (in) or -2 (out, which also resets the character
 * priority). */
void fn_1_ED60(OMOBJ *obj)
{
    Vec out;
    s16 t;
    s16 pri;
    HUSPR_GROUP *grpData;
    s16 i;
    s16 k;
    s16 grp;
    MDMINI_PLAYER *p;
    Vec from;
    HUSPR_GROUP *grpData2;
    Vec to;
    s16 homeRow = 8;
    s16 k2;
    s16 dur;
    s16 grp2;
    s16 slotRow = 0x14;

    switch (MiniSetting.mode) {
        case 0:
            slotRow = 0x14;
            break;
        case 1:
            slotRow = 0x14;
            break;
        case 2:
            slotRow = 0x14;
            break;
    }
    for (i = 0; i < 8; i++) {
        p = &MiniPlayer[i];
        if (MiniSlotMove[i][0] == 1 || MiniSlotMove[i][0] == -1) {
            from.x = MiniLayoutTbl[homeRow + p->charNo].x;
            from.y = MiniLayoutTbl[homeRow + p->charNo].y;
            from.z = MiniLayoutTbl[homeRow + p->charNo].z;
            to.x = MiniLayoutTbl[slotRow + p->order].x;
            to.y = MiniLayoutTbl[slotRow + p->order].y;
            to.z = MiniLayoutTbl[slotRow + p->order].z;
            t = MiniSlotMove[p->slot][1];
            dur = 10;
            if (MiniSlotMove[i][0] == 1) {
                out.x = MiniEaseOut(from.x, to.x, t, dur);
                out.y = MiniEaseOut(from.y, to.y, t, dur);
                out.z = MiniEaseOut(from.z, to.z, t, dur);
            } else {
                out.x = MiniEaseIn(to.x, from.x, t, dur);
                out.y = MiniEaseIn(to.y, from.y, t, dur);
                out.z = MiniEaseIn(to.z, from.z, t, dur);
            }
            HuSprGrpPosSet(MiniGrp[p->charNo + 0x12], out.x, out.y);
            HuSprGrpScaleSet(MiniGrp[p->charNo + 0x12], out.z, out.z);
            HuSprGrpPosSet(MiniGrp[p->slot + 0x23], out.x, out.y);
            HuSprGrpScaleSet(MiniGrp[p->slot + 0x23], out.z, out.z);
            if (p->comF == 1) {
                if (MiniSlotMove[i][0] == 1) {
                    out.z = MiniEaseOut(-32.0f, 24.0f, t, dur);
                } else {
                    out.z = MiniEaseIn(24.0f, -32.0f, t, dur);
                }
            } else {
                if (MiniSlotMove[i][0] == 1) {
                    out.z = MiniEaseOut(-26.0f, 24.0f, t, dur);
                } else {
                    out.z = MiniEaseIn(-26.0f, -32.0f, t, dur);
                }
            }
            HuSprPosSet(MiniGrp[33], p->slot + 8, out.x, out.y + out.z);
            grp = p->charNo + 0x12;
            grpData = &HuSprGrpData[MiniGrp[grp]];
            for (k = 0; k < grpData->sprNum; k++) {
                HuSprPriSet(MiniGrp[grp], k, 0x32);
            }
            if (++MiniSlotMove[i][1] > 10) {
                if (MiniSlotMove[i][0] == 1) {
                    MiniSlotMove[i][0] = 2;
                } else {
                    MiniSlotMove[i][0] = -2;
                    pri = p->charNo + 0x3C;
                    grp2 = p->charNo + 0x12;
                    grpData2 = &HuSprGrpData[MiniGrp[grp2]];
                    for (k2 = 0; k2 < grpData2->sprNum; k2++) {
                        HuSprPriSet(MiniGrp[grp2], k2, pri);
                    }
                }
            }
        }
    }
}

/* Clears the eight byte pairs of MiniSlotMove to (-2, 0) and points MiniSlotObj's function at fn_1_ED60 (0xF654). */
void fn_1_F654(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        MiniSlotMove[i][0] = -2;
        MiniSlotMove[i][1] = 0;
    }
    MiniSlotObj->objFunc = (OMOBJFUNC) fn_1_ED60;
}

/* Page 8 slot table check: returns 1 when the page object has finished, otherwise stops it once every slot is
 * unused or empty and returns 0. */
s16 fn_1_F6D0(void)
{
    s16 count = 4;
    s16 i;

    if (MiniSetting.mode == 2) {
        count = 8;
    }
    if (MiniSlotObj->objFunc == NULL) {
        return 1;
    }
    for (i = 0; i < count; i++) {
        if (MiniSlotMove[i][0] != 2 && MiniSlotMove[i][0] != -2) {
            break;
        }
    }
    if (i == count) {
        MiniSlotObj->objFunc = NULL;
    }
    return 0;
}

/* Page 8 slot table check: returns 1 when the page object has finished or every slot is unused or empty. */
s16 fn_1_F7BC(void)
{
    s16 count = 4;
    s16 i;

    if (MiniSetting.mode == 2) {
        count = 8;
    }
    if (MiniSlotObj->objFunc == NULL) {
        return 1;
    }
    for (i = 0; i < count; i++) {
        if (MiniSlotMove[i][0] != 2 && MiniSlotMove[i][0] != -2) {
            break;
        }
    }
    if (i == count) {
        return 1;
    }
    return 0;
}

/* Page 8 slot table setter: stores val for slot *slot unless it already points that way (negative with -1,
 * positive with 1), and clears the second byte. */
void fn_1_F89C(s8 *slot, s8 val)
{
    if (MiniSlotMove[*slot][0] >= 0 || val != -1) {
        if (MiniSlotMove[*slot][0] <= 0 || val != 1) {
            MiniSlotMove[*slot][0] = val;
            MiniSlotMove[*slot][1] = 0;
        }
    }
}

/* Page 8 element animator. Per mode: 0 and 2 slide the twelve character sprite groups (0x12..0x1D) in from the
 * MiniLayoutTbl rows 0x2B/0x2C, 3 slides them out again, 1 slides in the characters nobody picked and first places
 * the picked ones (character group, slot marker group and the slot's bank sprite of group 33) next to the team
 * group of their slot through the sprite offset registry. Mode 3 first undoes those registry entries and moves
 * the slot marker groups onto the characters. Returns 1 after 36 frames. */
s16 fn_1_F944(OMOBJ *obj, s16 mode)
{
    s16 k;
    s16 lo = 0;
    s16 hi = 4;
    s16 count = 4;
    HUSPR_GROUP *grp;
    s16 i;
    s16 j;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (MiniSetting.mode == 2) {
        count = 8;
    }
    if (MiniSetting.mode == 1) {
        lo = 1;
        hi = 2;
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 12; i++) {
            grp = &HuSprGrpData[MiniGrp[(s16)(0x12 + i)]];
            for (j = 0; j < grp->sprNum; j++) {
                HuSprPriSet(MiniGrp[(s16)(0x12 + i)], j, 0x3C + i);
            }
        }
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 12; i++) {
                fn_1_45C4(0x12 + i, NULL, 1);
            }
        }
        if (mode == 3) {
            for (i = 0; i < 8; i++) {
                fn_1_28E4(&MiniPlayer[i], 0, 0, 0);
                fn_1_4914(i + 0x23, -1);
                fn_1_4914(33, i + 8);
            }
        }
        if (mode == 1) {
            switch (MiniSetting.mode) {
                case 0:
                    for (i = 0; i < 4; i++) {
                        fn_1_4770(MiniPlayer[i].charNo + 0x12, -1, 0.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                        fn_1_4770(MiniPlayer[i].slot + 0x23, -1, 0.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                        fn_1_4770(33, MiniPlayer[i].slot + 8, 0.0f, 24.0f, 1.0f, MiniPlayer[i].team);
                    }
                    break;
                case 1:
                    for (i = 0; i < 4; i++) {
                        if (MiniPlayer[i].order % 2 == 0) {
                            fn_1_4770(MiniPlayer[i].charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                            fn_1_4770(MiniPlayer[i].slot + 0x23, -1, -30.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                            fn_1_4770(33, MiniPlayer[i].slot + 8, -30.0f, 24.0f, 1.0f, MiniPlayer[i].team);
                        } else {
                            fn_1_4770(MiniPlayer[i].charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                            fn_1_4770(MiniPlayer[i].slot + 0x23, -1, 30.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                            fn_1_4770(33, MiniPlayer[i].slot + 8, 30.0f, 24.0f, 1.0f, MiniPlayer[i].team);
                        }
                    }
                    break;
                case 2:
                    for (i = 0; i < 4; i++) {
                        fn_1_4770(MiniPlayer[i].charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                        fn_1_4770(MiniPlayer[i].slot + 0x23, -1, -30.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                        fn_1_4770(33, MiniPlayer[i].slot + 8, -30.0f, 24.0f, 1.0f, MiniPlayer[i].team);
                        fn_1_4770(MiniPlayer[i + 4].charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                        fn_1_4770(MiniPlayer[i + 4].slot + 0x23, -1, 30.0f, 0.0f, 0.45f, MiniPlayer[i].team);
                        fn_1_4770(33, MiniPlayer[i + 4].slot + 8, 30.0f, 24.0f, 1.0f, MiniPlayer[i].team);
                    }
                    break;
            }
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 12; i++) {
            fn_1_88F0(obj, 0x12 + i, 0, 0x26, 0x27, 8 + i);
        }
    }
    if (mode == 3) {
        for (i = 0; i < 12; i++) {
            fn_1_88F0(obj, 0x12 + i, 0, 8 + i, 0x27, 0x26);
        }
    }
    if (mode == 1) {
        for (i = 0; i < 12; i++) {
            for (k = 0; k < count; k++) {
                if (i == MiniPlayer[k].charNo) {
                    break;
                }
            }
            if (k == count) {
                fn_1_88F0(obj, 0x12 + i, 0, 8 + i, 0x27, 0x26);
            }
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 3) {
            for (i = 0; i < 12; i++) {
                fn_1_45C4(0x12 + i, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

/* Per slot sprite state of the player pages (fn_1_28E4 with fixed flags): mode 0 hides the slot marker, 1 shows
 * the second marker member and the badge, 2 and 4 show the first member and the badge banked by COM level, 3 shows
 * the first member only. The slot table entry MiniSlotMove (see fn_1_F89C) is set to -1 for modes 0 to 2 and to 1 for
 * 3 and 4. */
void fn_1_11CB0(MDMINI_PLAYER *player, s8 mode)
{
    switch (mode) {
        case 0:
            fn_1_28E4(player, 0, 0, 0);
            fn_1_F89C(&player->slot, -1);
            break;
        case 1:
            fn_1_28E4(player, 0, 1, 1);
            fn_1_F89C(&player->slot, -1);
            break;
        case 2:
            fn_1_28E4(player, 1, 0, 2);
            fn_1_F89C(&player->slot, -1);
            break;
        case 3:
            fn_1_28E4(player, 1, 0, 0);
            fn_1_F89C(&player->slot, 1);
            break;
        case 4:
            fn_1_28E4(player, 1, 0, 2);
            fn_1_F89C(&player->slot, 1);
            break;
    }
}

/* Moves the cell cursor (12 cells, 4 per row) with the d-stick of pad, skipping to the next candidate. Returns 0 if the
 * cursor did not move, 1 if it did. */
s16 fn_1_12D60(s8 pad, MDMINI_SETTING *rules)
{
    s16 ret = 1;
    s16 j;
    s16 dx = 0;
    s16 dy = 0;
    s16 idx = rules->unk5;

    if (HuPadDStkDown[pad] & PAD_BUTTON_UP) {
        dy = -1;
    } else if (HuPadDStkDown[pad] & PAD_BUTTON_DOWN) {
        dy = 1;
    } else if (HuPadDStkDown[pad] & PAD_BUTTON_LEFT) {
        dx = -1;
    } else if (HuPadDStkDown[pad] & PAD_BUTTON_RIGHT) {
        dx = 1;
    }
    if (dx == 0 && dy == 0) {
        return 0;
    }
    MiniCharUsedF[rules->unk5] = 0;
    while (TRUE) {
        idx += dx;
        idx = idx + dy * 4;
        if (idx <= -1) {
            idx += 12;
        }
        if (idx >= 12) {
            idx -= 12;
        }
        if (idx == rules->unk5) {
            break;
        }
        for (j = 0; j < 12; j++) {
            if (MiniCharUsedF[idx] == 0) {
                break;
            }
        }
        if (j != 12) {
            break;
        }
    }
    if (idx == rules->unk5) {
        ret = 0;
    }
    rules->unk5 = idx;
    MiniCharUsedF[rules->unk5] = 1;
    return ret;
}

/* Page 8 step 0: on the first frame frees every cell, resets the 8 slots to human setup (comDif 1, charNo = slot,
 * unk9 = 0) and installs the page animator, then runs the page 8 animator in mode 0. */
void fn_1_12F44(OMOBJ *obj)
{
    MDMINI_PLAYER *p;
    s16 i;
    s16 j;
    s16 k;

    if (obj->work[0] == 0) {
        for (i = 0; i < 12; i++) {
            MiniCharUsedF[i] = 0;
            HuSprColorSet(MiniGrp[0x12 + i], 1, 0xFF, 0xFF, 0xFF);
        }
        for (i = 0; i < 8; i++) {
            p = &MiniPlayer[i];
            p->comDif = 1;
            p->charNo = i;
            p->unk9 = 0;
        }
        fn_1_F654();
    }
    if (fn_1_F944(obj, 0)) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page 8 step 1: once every used slot (4, or 8 in mode 2) is placed (MiniSlotMove[i][0] is 2 or -2) it releases the page
 * animator; otherwise it keeps running the page 8 animator in mode 1. */
void fn_1_130C8(OMOBJ *obj)
{
    s16 run;
    s16 unused = 4;
    s16 count = 4;
    s16 i;

    if (MiniSetting.mode == 2) {
        count = 8;
    }
    if (MiniSlotObj->objFunc == NULL) {
        run = 1;
    } else {
        for (i = 0; i < count; i++) {
            if (MiniSlotMove[i][0] != 2 && MiniSlotMove[i][0] != -2) {
                break;
            }
        }
        if (i == count) {
            MiniSlotObj->objFunc = NULL;
        }
        run = 0;
    }
    if (run) {
        if (fn_1_F944(obj, 1)) {
            obj->objFunc = NULL;
            MiniPageStatSet(1);
        }
    }
}

/* Page 8 step 2: like step 0 but only clears the cells and the slot placement (unk9), then runs the page 8 animator
 * in mode 2. */
void fn_1_13214(OMOBJ *obj)
{
    MDMINI_PLAYER *p;
    s16 i;
    s16 j;
    s16 k;

    if (obj->work[0] == 0) {
        for (i = 0; i < 12; i++) {
            MiniCharUsedF[i] = 0;
        }
        for (i = 0; i < 8; i++) {
            p = &MiniPlayer[i];
            p->unk9 = 0;
        }
        fn_1_F654();
    }
    if (fn_1_F944(obj, 2)) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Same as fn_1_B640 with fn_1_F944 kind 3 (0x13358). */
void fn_1_13358(OMOBJ *obj)
{
    if (fn_1_F944(obj, 3) != 0) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

void fn_1_133C0(MDMINI_PLAYER *player)
{
    s16 i;

    for (i = 0; i < 12; i++) {
        if (MiniCharUsedF[i] == 0) {
            MiniCharUsedF[i] = 1;
            break;
        }
    }
    player->charNo = i;
    fn_1_11CB0(player, 1);
}

/* Page 8b main objfunc A (character pick for the human slots, one cooldown counter work[slot] per pad). unk9 is the
 * slot state: 0 browsing the character cells (d-stick via fn_1_12D60, A takes the cell unless it is a locked
 * character, then goes to the COM level state, or straight to "ready" for a COM slot), 1 choosing the COM level
 * (left/right, A confirms, B goes back), 2 ready (B releases the pick; in mode 2 the second slot of the pair is
 * handled through the flag). Afterwards MiniSetting.unk5 is set to 1 when every human slot is ready, which also makes
 * the next input pass run at once. */
void fn_1_1345C(OMOBJ *obj)
{
    MDMINI_PLAYER *p;
    s16 n;
    s16 flag;
    s16 i;
    s16 ch;

    n = 3;
    if (MiniComDifMaxF == 1) {
        n = 4;
    }
    for (i = 0; i < 4; i++) {
        p = &MiniPlayer[i];
        if (p->comF == 1) {
            continue;
        }
        flag = 0;
        if (p->unk9 == 2 && MiniSetting.mode == 2) {
            flag = 1;
            p = &MiniPlayer[i + 4];
        }
        if (++obj->work[i] <= 10) {
            continue;
        }
        obj->work[i] = 100;
        switch (p->unk9) {
            case 0:
                if (fn_1_12D60(p->padNo, (MDMINI_SETTING *)p)) {
                    fn_1_11CB0(p, 1);
                    obj->work[i] = 0;
                    HuAudFXPlay(0x25);
                } else if (HuPadBtnDown[p->padNo] & PAD_BUTTON_A) {
                    if (p->charNo == 10 && MiniChar10OpenF == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    if (p->charNo == 11 && MiniChar11OpenF == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    ch = p->charNo;
                    MiniCharSePlay(ch);
                    MiniCharUsedF[p->charNo] = 1;
                    p->unk9 = 2;
                    if (p->comF == 1) {
                        p->unk9 = 1;
                    }
                    if (p->unk9 == 2) {
                        if (flag == 0 && MiniSetting.mode == 2) {
                            fn_1_133C0(&MiniPlayer[i + 4]);
                        }
                        fn_1_11CB0(p, 3);
                    } else {
                        fn_1_11CB0(p, 2);
                        fn_1_2C54(p);
                    }
                    obj->work[i] = 0;
                } else if (flag == 1) {
                    if (HuPadBtnDown[p->padNo] & PAD_BUTTON_B) {
                        HuAudFXPlay(0x28);
                        MiniCharUsedF[p->charNo] = 0;
                        p->unk9 = 0;
                        fn_1_11CB0(p, 0);
                        obj->work[i] = 0;
                        p = &MiniPlayer[i];
                        MiniCharUsedF[p->charNo] = 1;
                        p->unk9 = 0;
                        fn_1_11CB0(p, 1);
                    }
                }
                break;
            case 1:
                if (HuPadDStkDown[p->padNo] & PAD_BUTTON_LEFT) {
                    if (--p->comDif <= -1) {
                        p->comDif += n;
                    }
                    fn_1_11CB0(p, 2);
                    fn_1_2E4C(p, 0);
                    obj->work[i] = 0;
                } else if (HuPadDStkDown[p->padNo] & PAD_BUTTON_RIGHT) {
                    if (++p->comDif >= n) {
                        p->comDif -= n;
                    }
                    fn_1_11CB0(p, 2);
                    fn_1_2E4C(p, 1);
                    obj->work[i] = 0;
                } else if (HuPadBtnDown[p->padNo] & PAD_BUTTON_A) {
                    HuAudFXPlay(0x26);
                    p->unk9 = 2;
                    fn_1_11CB0(p, 4);
                    fn_1_2DA8(p);
                    obj->work[i] = 0;
                } else if (HuPadBtnDown[p->padNo] & PAD_BUTTON_B) {
                    HuAudFXPlay(0x28);
                    p->unk9 = 0;
                    fn_1_11CB0(p, 1);
                    fn_1_2DA8(p);
                    obj->work[i] = 0;
                }
                break;
            case 2:
                if (HuPadBtnDown[p->padNo] & PAD_BUTTON_B) {
                    HuAudFXPlay(0x28);
                    if (p->comF == 0) {
                        p->unk9 = 0;
                        fn_1_11CB0(p, 1);
                        obj->work[i] = 0;
                    } else if (p->comF == 1) {
                        p->unk9 = 1;
                        fn_1_11CB0(p, 2);
                        fn_1_2C54(p);
                        obj->work[i] = 0;
                    }
                }
                break;
        }
    }
    n = 4;
    if (MiniSetting.mode == 2) {
        n = 8;
    }
    MiniSetting.unk5 = 0;
    if (MiniPlayer[0].unk9 == 0) {
        MiniSetting.unk5 = -1;
    }
    for (i = 0; i < n; i++) {
        if (MiniPlayer[i % 4].comF == 0 && MiniPlayer[i].unk9 != 2) {
            break;
        }
    }
    if (i == n) {
        MiniSetting.unk5 = 1;
    }
    if (MiniSetting.unk5 == 1) {
        obj->work[0] = 100;
    }
}

/* Page 8b init objfunc B: for each of the 4 human setup slots, assigns the first free cell if the slot is unplaced
 * (unk9 == 0), or, if it is placed (unk9 == 1), refreshes its sprite group from the cell group and sets the face/ready
 * banks. Then switches to the page 8b main objfunc (fn_1_1345C) and sets the guide motion. */
void fn_1_14014(OMOBJ *obj)
{
    MDMINI_PLAYER *p;
    OMOBJ *guide;
    s16 j;
    s16 i;

    for (i = 0; i < 4; i++) {
        p = &MiniPlayer[i];
        if (p->comF == 1) {
            continue;
        }
        if (p->unk9 == 2 && MiniSetting.mode == 2) {
            p = &MiniPlayer[i + 4];
        }
        if (p->unk9 == 0) {
            for (j = 0; j < 12; j++) {
                if (MiniCharUsedF[j] == 0) {
                    MiniCharUsedF[j] = 1;
                    break;
                }
            }
            p->charNo = j;
            fn_1_11CB0(p, 1);
        } else if (p->unk9 == 1) {
            fn_1_28E4(p, 1, 0, 2);
            fn_1_2C54(p);
        }
    }
    obj->objFunc = fn_1_1345C;
    guide = MiniPageObj;
    guide->mtnId[0] = 1;
}

/* Page 8b exit objfunc: frees the cell of each unplaced slot (unk9 == 0), hides the ready markers of placed slots
 * (unk9 == 1), then ends itself and sets the guide motion. */
void fn_1_14568(OMOBJ *obj)
{
    MDMINI_PLAYER *p;
    s16 i;
    for (i = 0; i < 4; i++) {
        p = &MiniPlayer[i];
        if (p->comF == 1) {
            continue;
        }
        if (p->unk9 == 2 && MiniSetting.mode == 2) {
            p = &MiniPlayer[i + 4];
        }
        if (p->unk9 == 0) {
            MiniCharUsedF[p->charNo] = 0;
            fn_1_11CB0(p, 0);
        } else if (p->unk9 == 1) {
            fn_1_2DA8(p);
        }
    }
    obj->objFunc = NULL;
    MiniPageStatSet(1);
}

/* Clears the two flags of MiniSetting, zeroes the object's function and sets the motion id to 1 (0x146F8). */
void fn_1_146F8(OMOBJ *obj)
{
    MiniSetting.unk7 = 0;
    MiniSetting.unk5 = 0;
    obj->objFunc = NULL;
    MiniPageStatSet(1);
}

/* Page 8b init objfunc: clears the cursor state and every slot's marker, then ends itself 16 frames later. */
void fn_1_1474C(OMOBJ *obj)
{
    MDMINI_PLAYER *player;
    s16 i;

    if (obj->work[0] == 0) {
        MiniSetting.unk7 = 0;
        MiniSetting.unk5 = 0;
        for (i = 0; i < 12; i++) {
            MiniCharUsedF[i] = 0;
        }
        for (i = 0; i < 8; i++) {
            player = &MiniPlayer[i];
            player->unk9 = 0;
            fn_1_11CB0(player, 0);
        }
    }
    if (++obj->work[0] > 15) {
        obj->objFunc = NULL;
        MiniPageStatSet(1);
    }
}

/* Page 8c main objfunc (character pick for the extra slots of mode 2, one slot at a time: MiniSetting.unk7 indexes the
 * pick order MiniComOrder, MiniComNum is the number of picks). Same slot states as fn_1_1345C but on pad 0 only: 0 browsing the
 * cells (A takes the cell, B steps back to the previous slot or, from the first, leaves with unk5 = -1), 1 choosing
 * the COM level (A confirms and advances to the next slot, or finishes with unk5 = 1; B goes back). Hands control to
 * fn_1_150B8 for each new slot and removes itself when done. */
void fn_1_14860(OMOBJ *obj)
{
    s16 n;
    MDMINI_PLAYER *p;
    s16 ch;

    n = 3;
    p = &MiniPlayer[MiniComOrder[MiniSetting.unk7]];
    if (MiniComDifMaxF == 1) {
        n = 4;
    }
    MiniSetting.unk5 = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        switch (p->unk9) {
            case 0:
                if (fn_1_12D60(0, (MDMINI_SETTING *)p)) {
                    fn_1_11CB0(p, 1);
                    obj->work[0] = 0;
                    HuAudFXPlay(0x25);
                } else if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                    if (p->charNo == 10 && MiniChar10OpenF == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    if (p->charNo == 11 && MiniChar11OpenF == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    ch = p->charNo;
                    MiniCharSePlay(ch);
                    MiniCharUsedF[p->charNo] = 1;
                    p->unk9 = 1;
                    fn_1_11CB0(p, 2);
                    fn_1_2C54(p);
                    obj->work[0] = 0;
                } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                    HuAudFXPlay(0x28);
                    MiniCharUsedF[p->charNo] = 0;
                    p->unk9 = 0;
                    fn_1_11CB0(p, 0);
                    obj->work[0] = 0;
                    if (--MiniSetting.unk7 >= 0) {
                        p = &MiniPlayer[MiniComOrder[MiniSetting.unk7]];
                        MiniCharUsedF[p->charNo] = 1;
                        p->unk9 = 1;
                        obj->objFunc = fn_1_150B8;
                    } else {
                        MiniSetting.unk7 = -1;
                        MiniSetting.unk5 = -1;
                        obj->objFunc = NULL;
                    }
                }
                break;
            case 1:
                if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
                    if (--p->comDif <= -1) {
                        p->comDif += n;
                    }
                    fn_1_11CB0(p, 2);
                    fn_1_2E4C(p, 0);
                    obj->work[0] = 0;
                } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
                    if (++p->comDif >= n) {
                        p->comDif -= n;
                    }
                    fn_1_11CB0(p, 2);
                    fn_1_2E4C(p, 1);
                    obj->work[0] = 0;
                } else if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                    HuAudFXPlay(0x26);
                    p->unk9 = 2;
                    fn_1_11CB0(p, 4);
                    fn_1_2DA8(p);
                    obj->work[0] = 0;
                    if (++MiniSetting.unk7 < MiniComNum) {
                        obj->objFunc = fn_1_150B8;
                    } else {
                        MiniSetting.unk7 = -1;
                        MiniSetting.unk5 = 1;
                        obj->objFunc = NULL;
                    }
                } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                    HuAudFXPlay(0x28);
                    p->unk9 = 0;
                    fn_1_11CB0(p, 1);
                    fn_1_2DA8(p);
                    obj->work[0] = 0;
                }
                break;
        }
        if (MiniSetting.unk5 == 1 || MiniSetting.unk5 == -1) {
            obj->work[0] = 100;
        }
    }
}

/* Page 8c init objfunc B: for the slot under the cursor assigns the first free cell if unplaced (unk9 == 0), or, if
 * placed (unk9 == 1), refreshes its sprite group from the cell group and sets the face/ready banks. Then switches to
 * the page 8c main objfunc (fn_1_14860) and sets the guide motion. */
void fn_1_150B8(OMOBJ *obj)
{
    MDMINI_PLAYER *p;
    OMOBJ *guide;
    s16 j;

    p = &MiniPlayer[MiniComOrder[MiniSetting.unk7]];
    if (p->unk9 == 0) {
        for (j = 0; j < 12; j++) {
            if (MiniCharUsedF[j] == 0) {
                MiniCharUsedF[j] = 1;
                break;
            }
        }
        p->charNo = j;
        fn_1_11CB0(p, 1);
    } else if (p->unk9 == 1) {
        fn_1_11CB0(p, 2);
        fn_1_28E4(p, 1, 0, 2);
        fn_1_2C54(p);
    }
    obj->objFunc = fn_1_14860;
    guide = MiniPageObj;
    guide->mtnId[0] = 1;
}

/* Page 8c exit objfunc: for the slot under the cursor frees its cell if unplaced (unk9 == 0) or hides its ready
 * markers if placed (unk9 == 1), then ends itself and sets the guide motion. */
void fn_1_155D0(OMOBJ *obj)
{
    MDMINI_PLAYER *p;

    p = &MiniPlayer[MiniComOrder[MiniSetting.unk7]];
    if (p->unk9 == 0) {
        MiniCharUsedF[p->charNo] = 0;
        fn_1_11CB0(p, 0);
    } else if (p->unk9 == 1) {
        fn_1_2DA8(p);
    }
    obj->objFunc = NULL;
    MiniPageStatSet(1);
}

/* Page 8c init objfunc: builds the list of slots (MiniComOrder, count in MiniComNum, -1 terminated) that are not already set
 * to unk9 == 2, in the display order for the current mode (4 slots, or 8 in mode 2). Ends itself and sets the guide
 * motion. */
void fn_1_15728(OMOBJ *obj)
{
    s16 count = 4;
    s16 num;
    s16 i;
    s16 order[3][8] = {
        { 0, 1, 2, 3, 4, 5, 6, 7 },
        { 0, 1, 2, 3, 4, 5, 6, 7 },
        { 0, 4, 1, 5, 2, 6, 3, 7 },
    };

    MiniSetting.unk7 = 0;
    MiniSetting.unk5 = 0;
    if (MiniSetting.mode == 2) {
        count = 8;
    }
    for (i = 0, num = 0; i < count; i++) {
        if (MiniPlayer[order[MiniSetting.mode][i]].unk9 != 2) {
            MiniComOrder[num++] = order[MiniSetting.mode][i];
        }
    }
    MiniComNum = num;
    MiniComOrder[num] = -1;
    obj->objFunc = NULL;
    MiniPageStatSet(1);
}

/* Guide reaction (type 0 also plays SE 0x28) and the window prompt 0x80037 with a yes/no choice. */
void fn_1_15954(s16 type)
{
    if (type == 0) {
        HuAudFXPlay(0x28);
    }
    MiniGuideTalk(3);
    MiniMesShow(2, 0x8003D, 1, -1);
    MiniMesChoiceGet(1, 1);
}

/* Page 0 intro: waits five frames, on a first entry (evtno 0) clears the setup object and shows sprite group 30 at (288, 164),
 * starts BGM 4, runs the camera script (MiniWarpExec) and fades in. Returns 1. */
s16 MiniOpen(void)
{
    HuPrcSleep(5);
    MiniTitleShow(1);
    HuAudBGMPlay(4);
    WipeCreate(WIPE_MODE_IN, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    return 1;
}

/* Intro line (skipped when re-entering from a mode): guide greeting (SE 0x347), window message 0x80000, then shows
 * sprite group 30, starts the page object (MiniTitleFade) and walks the guide (MiniGuideWalk), waits 60 frames. Returns 1. */
s16 MiniGreeting(void)
{
    if (MiniEvtNo == 1) {
        return 1;
    }
    MiniGuideTalk(1);
    MiniMesShow(1, 0x8003B, 1, -1);
    MiniMesKeyWait();
    MiniMesWinClose();
    MiniTitleShow(0);
    MiniGuideWalk();
    HuPrcSleep(60);
    return 1;
}

/* Page 5a flow (not for mode 2): animates the page in (step 0 or 1), then asks about the controller count (unk6)
 * with A (confirm), B (back) or X (help). Returns 1 for confirm, 0 for back. */
s16 MiniPadNumSelect(s16 step)
{
    s16 choice;

    if (step == 1) {
        MiniPageExec(fn_1_B710);
    }
    if (step == 0) {
        MiniPageExec(fn_1_A45C);
    } else if (step == 1) {
        MiniPageExec(fn_1_A6B4);
    }
    while (1) {
        HuPrcVSleep();
        MiniPageExec(fn_1_A324);
        MiniHelpWinSet(0x20000, 1);
        MiniGuideTalk(2);
        MiniMesShow(2, 0x8001E + MiniSetting.unk6, 0, -1);
        while (1) {
            HuPrcVSleep();
            MiniMesShow(2, 0x8001E + MiniSetting.unk6, 0, -1);
            if (!MiniPageReadyCheck()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                choice = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 3;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            }
        }
        MiniHelpWinClose();
        MiniPageExec(fn_1_A3B8);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            MiniGuideTalk(3);
            MiniMesShow(2, 0x8003D, 1, -1);
            if (MiniMesChoiceGet(1, 1)) {
                continue;
            }
        }
        if (choice == 1) {
            MiniPageExec(fn_1_A550);
        } else if (choice == 0) {
            MiniPageExec(fn_1_A7A8);
        }
        break;
    }
    if (choice == 1) {
        MiniPageExec(fn_1_B640);
    }
    return choice;
}

/* Shows the setup window with message 0x20008 and the guide prompt 0x80039. */
static inline void fn_1_162E0_MesOpen(void)
{
    MiniHelpWinSet(0x20000, 1);
    HuWinDispOn(MiniSubWin);
    HuSprGrpAttrReset(MiniSubWinGrp, 4);
    HuWinMesSet(MiniSubWin, 0x20008);
    HuWinMesSpeedSet(MiniSubWin, 0);
    MiniGuideTalk(2);
    MiniMesShow(2, 0x80039, 0, -1);
}

/* Guide reaction 3 and the yes/no prompt 0x8003D. */
static inline void fn_1_162E0_RetryAsk(void)
{
    MiniGuideTalk(3);
    MiniMesShow(2, 0x8003D, 1, -1);
}

/* Closes the setup window and asks the 0x8003D question. */
static inline void fn_1_162E0_Retry(void)
{
    MiniHelpWinClose();
    HuWinDispOff(MiniSubWin);
    HuSprGrpAttrSet(MiniSubWinGrp, 4);
    HuAudFXPlay(0x28);
    fn_1_162E0_RetryAsk();
}

/* Page 8 character picker (shared by page flows 7a/7b). Gives every slot a character (kept ones, unk9 2 or 3, stay;
 * the rest get a random free one), shows the slot sprites for the mode (mode 1 splits slots by order parity, mode 2 puts
 * slots 4..7 on the right), then waits for a button: R resets the unlocked slots and restarts, A confirms (returns 1),
 * B restores the saved settings and returns 0, X asks a help question and returns 3 when answered no.
 * unk9: 0 free, 1 placed, 2 random pick, 3 kept. */
s16 MiniCharRandomSelect(void)
{
    MDMINI_PLAYER *p;
    s16 ret;
    s16 count;
    s16 used[12];
    s16 i;

    ret = 0;
    memcpy(MiniSettingBackup, &MiniSetting, 8);
    for (i = 0; i < 8; i++) {
        memcpy(&MiniPlayerBackup[i * 10], &MiniPlayer[i], 10);
    }
    fn_1_162E0_MesOpen();
    do {
        for (i = 0; i < 12; i++) {
            used[i] = 0;
        }
        if (MiniChar10OpenF == 0) {
            used[10] = 1;
        }
        if (MiniChar11OpenF == 0) {
            used[11] = 1;
        }
        if (MiniSetting.mode == 2) {
            count = 8;
        } else {
            count = 4;
        }
        for (i = 0; i < count; i++) {
            p = &MiniPlayer[i];
            if (p->unk9 == 2 || p->unk9 == 3) {
                used[p->charNo] = 1;
                p->unk9 = 3;
            }
        }
        for (i = 0; i < count; i++) {
            p = &MiniPlayer[i];
            if (p->unk9 != 3) {
                p->comDif = 1;
                p->unk9 = 2;
                do {
                    p->charNo = frandmod(12);
                } while (used[p->charNo] != 0);
                used[p->charNo] = 1;
            }
        }
        switch (MiniSetting.mode) {
            case 0:
                for (i = 0; i < 4; i++) {
                    p = &MiniPlayer[i];
                    if (p->comF == 1) {
                        fn_1_28E4(p, 1, 0, 2);
                    } else {
                        fn_1_28E4(p, 1, 0, 0);
                    }
                    fn_1_4770(p->charNo + 0x12, -1, 0.0f, 0.0f, 0.45f, p->team);
                    fn_1_4770(p->slot + 0x23, -1, 0.0f, 0.0f, 0.45f, p->team);
                    fn_1_4770(33, p->slot + 8, 0.0f, 24.0f, 1.0f, p->team);
                }
                break;
            case 1:
                for (i = 0; i < 4; i++) {
                    p = &MiniPlayer[i];
                    if (p->comF == 1) {
                        fn_1_28E4(p, 1, 0, 2);
                    } else {
                        fn_1_28E4(p, 1, 0, 0);
                    }
                    if (MiniPlayer[i].order % 2 == 0) {
                        fn_1_4770(p->charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, p->team);
                        fn_1_4770(p->slot + 0x23, -1, -30.0f, 0.0f, 0.45f, p->team);
                        fn_1_4770(33, p->slot + 8, -30.0f, 24.0f, 1.0f, p->team);
                    } else {
                        fn_1_4770(p->charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, p->team);
                        fn_1_4770(p->slot + 0x23, -1, 30.0f, 0.0f, 0.45f, p->team);
                        fn_1_4770(33, p->slot + 8, 30.0f, 24.0f, 1.0f, p->team);
                    }
                }
                break;
            case 2:
                for (i = 0; i < 4; i++) {
                    p = &MiniPlayer[i];
                    if (p->comF == 1) {
                        fn_1_28E4(p, 1, 0, 2);
                    } else {
                        fn_1_28E4(p, 1, 0, 0);
                    }
                    fn_1_4770(p->charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, p->team);
                    fn_1_4770(p->slot + 0x23, -1, -30.0f, 0.0f, 0.45f, p->team);
                    fn_1_4770(33, p->slot + 8, -30.0f, 24.0f, 1.0f, p->team);
                    p = &MiniPlayer[i + 4];
                    if (p->comF == 1) {
                        fn_1_28E4(p, 1, 0, 2);
                    } else {
                        fn_1_28E4(p, 1, 0, 0);
                    }
                    fn_1_4770(p->charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, p->team);
                    fn_1_4770(p->slot + 0x23, -1, 30.0f, 0.0f, 0.45f, p->team);
                    fn_1_4770(33, p->slot + 8, 30.0f, 24.0f, 1.0f, p->team);
                }
                break;
        }
        while (1) {
            HuPrcVSleep();
            if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
                HuAudFXPlay(0x2C);
                for (i = 0; i < count; i++) {
                    p = &MiniPlayer[i];
                    if (p->unk9 != 3) {
                        fn_1_28E4(p, 0, 0, 0);
                        fn_1_4914(p->charNo + 0x12, -1);
                        fn_1_4914(p->slot + 0x23, -1);
                        fn_1_4914(33, p->slot + 8);
                        HuSprGrpPosSet(MiniGrp[p->charNo + 0x12],
                            MiniLayoutTbl[p->charNo + 8].x,
                            MiniLayoutTbl[p->charNo + 8].y);
                        HuSprGrpScaleSet(MiniGrp[p->charNo + 0x12],
                            MiniLayoutTbl[p->charNo + 8].z,
                            MiniLayoutTbl[p->charNo + 8].z);
                        p->unk9 = 0;
                    }
                }
                ret = 5;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                ret = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                for (i = 0; i < count; i++) {
                    p = &MiniPlayer[i];
                    if (p->unk9 != 3) {
                        fn_1_28E4(p, 0, 0, 0);
                        fn_1_4914(p->charNo + 0x12, -1);
                        fn_1_4914(p->slot + 0x23, -1);
                        fn_1_4914(33, p->slot + 8);
                        HuSprGrpPosSet(MiniGrp[p->charNo + 0x12],
                            MiniLayoutTbl[p->charNo + 8].x,
                            MiniLayoutTbl[p->charNo + 8].y);
                        HuSprGrpScaleSet(MiniGrp[p->charNo + 0x12],
                            MiniLayoutTbl[p->charNo + 8].z,
                            MiniLayoutTbl[p->charNo + 8].z);
                        p->unk9 = 0;
                    } else {
                        fn_1_4914(p->charNo + 0x12, -1);
                        fn_1_4914(p->slot + 0x23, -1);
                        fn_1_4914(33, p->slot + 8);
                        p->unk9 = 2;
                    }
                }
                memcpy(&MiniSetting, MiniSettingBackup, 8);
                for (i = 0; i < 8; i++) {
                    memcpy(&MiniPlayer[i], &MiniPlayerBackup[i * 10], 10);
                }
                ret = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                fn_1_162E0_Retry();
                if (MiniMesChoiceGet(1, 1) != 0) {
                    fn_1_162E0_MesOpen();
                } else {
                    ret = 3;
                    break;
                }
            }
        }
    } while (ret == 5);
    if (ret != 0) {
        MiniHelpWinClose();
        HuWinDispOff(MiniSubWin);
        HuSprGrpAttrSet(MiniSubWinGrp, 4);
    }
    return ret;
}

/* Page 7a flow: slides the page in (step 0 or 1), shows the player slot help window and lets the player confirm
 * (unk5 == 1), go back (B, only with unk5 == -1), ask for help (X) or open the slot setup with R (when every slot
 * is placed). The slot setup MiniCharRandomSelect returns 1 (done, flow result 7) or 3 (help). Returns 0 back, 1 or 7 done,
 * 3 help. */
s16 MiniCharSelectHuman(s16 step)
{
    s16 choice;

    if (step == 0) {
        MiniPageExec(fn_1_146F8);
    } else if (step == 1) {
        MiniPageExec(fn_1_1474C);
    }
    while (1) {
        HuPrcVSleep();
        MiniPageExec(fn_1_14014);
        MiniHelpWinSet(0x20000, 1);
        MiniSubHelpWinShow(1, 0x20008);
        MiniGuideTalk(2);
        if (MiniSetting.mode != 2) {
            MiniMesShow(2, 0x80026, 0, -1);
        } else {
            MiniMesShow(2, 0x80027, 0, -1);
        }
        while (1) {
            HuPrcVSleep();
            if (MiniSetting.mode != 2) {
                MiniMesShow(2, 0x80026, 0, -1);
            } else {
                MiniMesShow(2, 0x80027, 0, -1);
            }
            if (!MiniPageReadyCheck()) {
                continue;
            }
            if (MiniSetting.unk5 == 1) {
                choice = 1;
                break;
            } else if (MiniSetting.unk5 == -1 && (HuPadBtnDown[0] & PAD_BUTTON_B)) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            } else if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
                if (fn_1_F7BC()) {
                    HuAudFXPlay(0x2C);
                    choice = 5;
                    break;
                }
            }
        }
        if (choice != 5 && choice != 1) {
            MiniHelpWinClose();
            MiniSubHelpWinShow(0, 0);
        }
        MiniPageExec(fn_1_14568);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            MiniGuideTalk(3);
            MiniMesShow(2, 0x8003D, 1, -1);
            if (MiniMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        if (choice == 5) {
            choice = MiniCharRandomSelect();
            if (choice == 1) {
                choice = 5;
            } else if (choice != 3) {
                continue;
            }
        }
        break;
    }
    return choice;
}

/* Page 7b flow: like page 7a for a single slot (rules.unk7 indexes the slot order list MiniComOrder). A free slot
 * (unk9 == 0) shows its numbered help, otherwise the text 0x80031. Returns 0 back, 1 or 7 done, 3 help. */
s16 MiniCharSelectCom(s16 step)
{
    s16 choice;

    if (step == 0) {
        MiniPageExec(fn_1_15728);
    }
    while (1) {
        HuPrcVSleep();
        MiniPageExec(fn_1_150B8);
        MiniHelpWinSet(0x20000, 1);
        MiniSubHelpWinShow(1, 0x20008);
        MiniGuideTalk(2);
        if (MiniPlayer[MiniComOrder[MiniSetting.unk7]].unk9 == 0) {
            MiniMesInsert(2, 0x80028 + MiniComNum - MiniSetting.unk7, 0);
            MiniMesShow(2, 0x80028, 0, -1);
        } else {
            MiniMesShow(2, 0x80031, 0, -1);
        }
        while (1) {
            HuPrcVSleep();
            if (MiniSetting.unk5 != -1) {
                if (MiniPlayer[MiniComOrder[MiniSetting.unk7]].unk9 == 0) {
                    MiniMesInsert(2, 0x80028 + MiniComNum - MiniSetting.unk7, 0);
                    MiniMesShow(2, 0x80028, 0, -1);
                } else {
                    MiniMesShow(2, 0x80031, 0, -1);
                }
            }
            if (!MiniPageReadyCheck()) {
                continue;
            }
            if (MiniSetting.unk5 == 1) {
                choice = 1;
                break;
            } else if (MiniSetting.unk5 == -1) {
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            } else if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
                if (fn_1_F7BC()) {
                    HuAudFXPlay(0x2C);
                    choice = 5;
                    break;
                }
            }
        }
        if (choice != 5) {
            MiniHelpWinClose();
            MiniSubHelpWinShow(0, 0);
        }
        MiniPageExec(fn_1_155D0);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            MiniGuideTalk(3);
            MiniMesShow(2, 0x8003D, 1, -1);
            if (MiniMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        if (choice == 5) {
            choice = MiniCharRandomSelect();
            if (choice == 1) {
                choice = 5;
            } else if (choice != 3) {
                continue;
            }
        }
        break;
    }
    return choice;
}

/* Page 8 flow: animates the page in (step 0 or 1) and, when no slot is a COM player, runs the slot picker once;
 * otherwise runs it (and the follow up picker) until the user confirms. Returns 1 to confirm, 0 to go back. */
s16 MiniCharSelect(s16 step)
{
    s16 count = 0;
    s16 ret;
    s16 i;

    if (step == 0) {
        MiniPageExec(fn_1_12F44);
    } else if (step == 1) {
        MiniPageExec(fn_1_13214);
    }
    for (i = 0; i < 4; i++) {
        if (MiniPlayer[i].comF == 1) {
            count++;
        }
    }
    if (count == 0) {
        ret = MiniCharSelectHuman(0);
        if (ret == 5) {
            ret = 1;
        }
        MiniHelpWinClose();
        MiniSubHelpWinShow(0, 0);
    } else {
        while (1) {
            HuPrcVSleep();
            ret = MiniCharSelectHuman(step);
            step = 0;
            if (ret == 5) {
                ret = 1;
            } else if (ret == 1) {
                ret = MiniCharSelectCom(0);
                if (ret == 0) {
                    step = 1;
                    continue;
                } else if (ret == 5) {
                    ret = 1;
                }
            }
            break;
        }
        MiniHelpWinClose();
        MiniSubHelpWinShow(0, 0);
    }
    if (ret == 1) {
        MiniPageExec(fn_1_130C8);
    } else if (ret == 0) {
        MiniPageExec(fn_1_13358);
    }
    return ret;
}

/* Page 2 flow: slides the element page in (step 0 or 1), lets the player pick a board with the D-pad objfunc and
 * A (locked boards refuse), B (back) or X (help). Returns 1 for a pick, 0 for back, 3 when help was shown. */
s16 MiniModeSelect(s16 step)
{
    s16 choice;

    if (step == 0) {
        MiniPageExec(fn_1_D1B0);
    } else if (step == 1) {
        MiniPageExec(fn_1_D3FC);
    } else if (step == 2) {
        MiniPageExec(fn_1_EBEC);
    }
    while (1) {
        HuPrcVSleep();
        MiniPageExec(fn_1_D0D4);
        MiniHelpWinSet(0x20000, 1);
        MiniGuideTalk(2);
        if (MiniModeOpen[MiniSetting.modeNo] == 2) {
            MiniMesShow(2, 0x8003E + MiniSetting.modeNo, 0, -1);
        } else if (MiniModeOpen[MiniSetting.modeNo] == 1) {
            MiniMesShow(2, 0x80044, 0, -1);
        } else {
            MiniMesShow(2, 0x80045, 0, -1);
        }
        while (1) {
            HuPrcVSleep();
            if (MiniModeOpen[MiniSetting.modeNo] == 2) {
                MiniMesShow(2, 0x8003E + MiniSetting.modeNo, 0, -1);
            } else if (MiniModeOpen[MiniSetting.modeNo] == 1) {
                MiniMesShow(2, 0x80044, 0, -1);
            } else {
                MiniMesShow(2, 0x80045, 0, -1);
            }
            if (!MiniPageReadyCheck()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                if (MiniModeOpen[MiniSetting.modeNo] == 2) {
                    HuAudFXPlay(0x26);
                    choice = 1;
                    break;
                }
                HuAudFXPlay(0x29);
                continue;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            }
        }
        MiniHelpWinClose();
        MiniPageExec(fn_1_D10C);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            MiniGuideTalk(3);
            MiniMesShow(2, 0x8003D, 1, -1);
            if (MiniMesChoiceGet(1, 1)) {
                continue;
            }
        }
        if (choice == 1) {
            MiniPageExec(fn_1_D334);
        } else if (choice == 0) {
            MiniPageExec(fn_1_D464);
        }
        break;
    }
    return choice;
}

/* Page 2 confirm flow: waits for the board page intro, then asks whether to start on the picked board. Yes (0)
 * writes the players back, starts the board loader and returns 4 after the guide's line; 1 returns 0 (back);
 * 2 resets the settings and players and returns 2. Results 2 and 4 close the window and run the page exit. */
s16 MiniStartAsk(s16 back)
{
    s16 result;
    s16 i;
    MDMINI_SETTING *setting;
    MDMINI_PLAYER *rec;

    MiniPageExec(fn_1_D860);
    while (1) {
        HuPrcVSleep();
        MiniGuideTalk(2);
        MiniMesShow(2, 0x80034, 1, -1);
        result = MiniMesChoiceGet(1, 1);
        if (result == 0) {
            HuAudFXPlay(0x27);
            MiniPlayerStore();
            MiniOvlDataReadStart();
            MiniGuideTalk(1);
            MiniMesShow(2, 0x8003C, 1, -1);
            HuPrcSleep(180);
            result = 4;
            break;
        }
        if (result == 1) {
            result = 0;
            break;
        }
        if (result == 2) {
            result = 2;
            break;
        }
    }
    if (result == 2 || result == 4) {
        MiniMesWinClose();
        MiniPageExec(fn_1_D8C8);
    }
    if (result == 0) {
        MiniPageExec(fn_1_DA0C);
    }
    if (result == 2) {
        setting = &MiniSetting;
        rec = MiniPlayer;
        MiniUnlockInit();
        memset(setting, 0, sizeof(MiniSetting));
        memset(rec, 0, sizeof(MiniPlayer));
        MiniSetting.mode = 0;
        for (i = 0; i < 8; i++, rec++) {
            rec->slot = i;
            rec->team = i % 4;
            rec->comF = 0;
            rec->comDif = 1;
            rec->padNo = i % 4;
            rec->charNo = i;
            rec->handicap = 0;
            rec->order = i;
        }
        if (MiniEvtNo == 1) {
            MiniPlayerLoad();
        }
    }
    return result;
}

/* Stage switch to the play view (0x1AB70): MiniWarpExec mode 1; returns 1. */
s16 MiniGameWarp(void)
{
    MiniWarpExec(1);
    return 1;
}

/* Setup dispatcher (0x1AD90): plays the intro (MiniOpen, MiniGreeting), then walks the pages by step number
 * (20 controllers, 30 page 3, 40 board pick, 50 confirm) with a "came back" flag until a page returns an exit
 * code: 3 leaves (returns 0), 4 switches to the play view (MiniGameWarp) and returns 1. */
s16 MiniMenuMain(void)
{
    s16 ret = 0;
    s16 step = 20;
    s16 back = 0;

    MiniOpen();
    MiniGreeting();
    if (MiniEvtNo == 0) {
        step = 20;
        back = 0;
    } else {
        step = 40;
        back = 2;
    }
    while (1) {
        HuPrcVSleep();
        switch (step) {
            case 20:
                ret = MiniPadNumSelect(back);
                if (ret == 1) {
                    back = 0;
                    step = 30;
                }
                break;
            case 30:
                ret = MiniCharSelect(back);
                if (ret == 1) {
                    back = 0;
                    step = 40;
                }
                if (ret == 0) {
                    back = 1;
                    step = 20;
                }
                break;
            case 40:
                ret = MiniModeSelect(back);
                if (ret == 1) {
                    back = 0;
                    step = 50;
                }
                if (ret == 0) {
                    back = 1;
                    step = 30;
                }
                break;
            case 50:
                ret = MiniStartAsk(back);
                if (ret == 2) {
                    back = 0;
                    step = 20;
                }
                if (ret == 0) {
                    back = 1;
                    step = 40;
                }
                break;
        }
        if (ret == 3) {
            return 0;
        }
        if (ret == 4) {
            MiniGameWarp();
            return 1;
        }
    }
}
