#include "dolphin.h"
#include "math.h"
#include "REL/mdsing7dll.h"

/* mdsing7dll: MP7 single mode REL (debug banner "MP7-D-103 SINGLE MODE"). _prolog runs the static
 * constructors, prints the banner, copies omovlevtno/omovlstat into bss, clears two flags and
 * calls ObjectSetup. _epilog runs the destructors. This file: records, name entry, scene, pages
 * and the menu itself. sub.c: easing, message windows, particles. */

/* Sprite sheets of the menu, in the order of SingAnim. */
s32 SingSprFileTbl[66] = {
    0x00B80021, 0x00B80037, 0x00B80038, 0x00B80039, 0x00B80022, 0x00B80023,
    0x00B80024, 0x00B80025, 0x00B80026, 0x00B80027, 0x00B80028, 0x00B80029,
    0x00B8002A, 0x00B8002B, 0x00B8002C, 0x00B8002D, 0x00B8002E, 0x00B8002F,
    0x00B80030, 0x00B80031, 0x00B80032, 0x00B80033, 0x00B80034, 0x00B80035,
    0x00B8003A, 0x00B8003B, 0x00B8003C, 0x00B8003D, 0x00B8003E, 0x00B8003F,
    0x00B80040, 0x00B80041, 0x00B80042, 0x00B80043, 0x00B80044, 0x00B80062,
    0x00B80047, 0x00B80048, 0x00B80054, 0x00B8005D, 0x00B8004B, 0x00B80057,
    0x00B80059, 0x00B8005B, 0x00B80056, 0x00B80058, 0x00B8005A, 0x00B8005F,
    0x00B80063, 0x00B80060, 0x00B8005E, 0x00B8004C, 0x00B8004D, 0x00B80051,
    0x00B8004E, 0x00B8004F, 0x00B8005C, 0x00B80055, 0x00B80049, 0x00B80020,
    0x00B80088, 0x00B80089, 0x00B80050, 0x00B80052, 0x00B80053, 0x00B80061,
};
/* Member count of each sprite group of SingGrp. */
s8 SingGrpMemberNumTbl[32] = {
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 1, 6, 4, 1, 2, 2, 3, 3, 3, 3, 2,
};
/* One sprite of the menu: which group member it is and how to create it. */
SprEntry SingSprTbl[72] = {
    { 0, 0, 0, 80, 0 },
    { 0, 1, 2, 80, 0 },
    { 1, 0, 0, 80, 0 },
    { 1, 1, 1, 80, 0 },
    { 2, 0, 0, 80, 0 },
    { 2, 1, 3, 80, 0 },
    { 3, 0, 0, 80, 0 },
    { 3, 1, 18, 80, 0 },
    { 4, 0, 0, 80, 0 },
    { 4, 1, 19, 80, 0 },
    { 5, 0, 0, 80, 0 },
    { 5, 1, 20, 80, 0 },
    { 6, 0, 0, 80, 0 },
    { 6, 1, 21, 80, 0 },
    { 7, 0, 0, 80, 0 },
    { 7, 1, 22, 80, 0 },
    { 8, 0, 0, 80, 0 },
    { 8, 1, 23, 80, 0 },
    { 9, 0, 0, 80, 0 },
    { 9, 1, 4, 80, 0 },
    { 10, 0, 0, 80, 0 },
    { 10, 1, 5, 80, 0 },
    { 11, 0, 0, 80, 0 },
    { 11, 1, 6, 80, 0 },
    { 12, 0, 0, 80, 0 },
    { 12, 1, 7, 80, 0 },
    { 13, 0, 0, 80, 0 },
    { 13, 1, 8, 80, 0 },
    { 14, 0, 0, 80, 0 },
    { 14, 1, 9, 80, 0 },
    { 15, 0, 0, 80, 0 },
    { 15, 1, 10, 80, 0 },
    { 16, 0, 0, 80, 0 },
    { 16, 1, 11, 80, 0 },
    { 17, 0, 0, 80, 0 },
    { 17, 1, 12, 80, 0 },
    { 18, 0, 0, 80, 0 },
    { 18, 1, 13, 80, 0 },
    { 19, 0, 0, 80, 0 },
    { 19, 1, 14, 80, 0 },
    { 20, 0, 0, 80, 0 },
    { 20, 1, 15, 80, 0 },
    { 21, 0, 24, 70, 0 },
    { 22, 0, 25, 0, 0 },
    { 22, 1, 26, 0, 0 },
    { 22, 2, 27, 0, 0 },
    { 22, 3, 28, 0, 0 },
    { 22, 4, 29, 0, 0 },
    { 22, 5, 30, 0, 0 },
    { 23, 0, 31, 0, 0 },
    { 23, 1, 31, 0, 1 },
    { 23, 2, 31, 0, 2 },
    { 23, 3, 31, 0, 3 },
    { 24, 0, 0, 0, 0 },
    { 25, 0, 33, 20, 0 },
    { 25, 1, 33, 20, 0 },
    { 26, 0, 33, 20, 0 },
    { 26, 1, 33, 20, 0 },
    { 27, 0, 34, 20, 0 },
    { 27, 1, 34, 20, 0 },
    { 27, 2, 32, 20, 0 },
    { 28, 0, 34, 20, 0 },
    { 28, 1, 34, 20, 0 },
    { 28, 2, 32, 20, 1 },
    { 29, 0, 33, 20, 0 },
    { 29, 1, 33, 20, 0 },
    { 29, 2, 32, 20, 0 },
    { 30, 0, 33, 20, 0 },
    { 30, 1, 33, 20, 0 },
    { 30, 2, 32, 20, 1 },
    { 31, 0, 34, 20, 2 },
    { 31, 1, 34, 20, 2 },
};
/* Not used: the numbers 0 to 7 and the even and odd ones of 4 to 11. */
s8 lbl_1_data_290[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
s8 lbl_1_data_298[2][4] = { { 4, 6, 8, 10 }, { 5, 7, 9, 11 } };
HuVecF lbl_1_data_2A0[8] = {
    { 152.0f, 76.0f, 0.0f },
    { 424.0f, 76.0f, 0.0f },
    { 152.0f, 148.0f, 0.0f },
    { 424.0f, 148.0f, 0.0f },
    { 152.0f, 220.0f, 0.0f },
    { 424.0f, 220.0f, 0.0f },
    { 152.0f, 292.0f, 0.0f },
    { 424.0f, 292.0f, 0.0f },
};
HuVecF lbl_1_data_300[5] = {
    { 100.0f, 164.0f, 0.0f },
    { 100.0f, 308.0f, 0.0f },
    { 100.0f, 308.0f, 0.0f },
    { 476.0f, 308.0f, 0.0f },
    { 100.0f, 218.0f, 0.0f },
};
HuVecF lbl_1_data_33C[5] = {
    { 288.0f, 92.0f, 0.0f },
    { 288.0f, 168.0f, 0.0f },
    { 288.0f, 205.0f, 0.0f },
    { 288.0f, 276.0f, 0.0f },
    { 288.0f, 313.0f, 0.0f },
};
HuVecF lbl_1_data_378[5] = {
    { 236.0f, 128.0f, 0.0f },
    { 236.0f, 200.0f, 0.0f },
    { 236.0f, 272.0f, 0.0f },
    { 100.0f, 236.0f, 0.0f },
    { 476.0f, 308.0f, 0.0f },
};
GXColor lbl_1_data_3B4[13][3] = {
    { { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
    { { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
    { { 0xFF, 0xB2, 0xB4, 0x00 }, { 0xFF, 0x0F, 0x14, 0x00 }, { 0xFF, 0x0F, 0x14, 0x00 } },
    { { 0xAE, 0xDC, 0xFF, 0x00 }, { 0x10, 0x97, 0xFF, 0x00 }, { 0x10, 0x97, 0xFF, 0x00 } },
    { { 0xB0, 0xF6, 0xB3, 0x00 }, { 0x00, 0xF6, 0x0C, 0x00 }, { 0x00, 0xF6, 0x0C, 0x00 } },
    { { 0xFC, 0xF4, 0xB3, 0x00 }, { 0xFC, 0xE4, 0x19, 0x00 }, { 0xFC, 0xE4, 0x19, 0x00 } },
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
    { { 0xFF, 0xB2, 0xB4, 0x00 }, { 0xFF, 0x0F, 0x14, 0x00 }, { 0xFF, 0x0F, 0x14, 0x00 } },
    { { 0xAE, 0xDC, 0xFF, 0x00 }, { 0x10, 0x97, 0xFF, 0x00 }, { 0x10, 0x97, 0xFF, 0x00 } },
    { { 0xFF, 0xB2, 0xB4, 0x00 }, { 0xFF, 0x0F, 0x14, 0x00 }, { 0xFF, 0x0F, 0x14, 0x00 } },
    { { 0xAE, 0xDC, 0xFF, 0x00 }, { 0x10, 0x97, 0xFF, 0x00 }, { 0x10, 0x97, 0xFF, 0x00 } },
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
};
s32 SingAmbientSe[5] = { -1, -1, -1, -1, -1 };
/* Name entry keyboard: which cells hold a key, and the character of each key. */
s16 SingKeyCellTbl[1][7][15] = {
    {
        { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
        { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
        { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
        { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
        { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
        { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
        { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 },
    },
};
u16 SingKeyCodeTbl[1][7][15] = {
    {
        { 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F },
        { 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x10, 0x10, 0x10, 0x10 },
        { 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F },
        { 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x10, 0x10, 0x10, 0x10 },
        { 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x86, 0x10, 0x10, 0x10, 0x10 },
        { 0xC2, 0xC3, 0x5B, 0x5C, 0x7E, 0x7F, 0x3C, 0x3D, 0x5F, 0x5D, 0x5E, 0x82, 0x85, 0x7D, 0x10 },
        { 0xE03, 0xE04, 0xE05, 0xE06, 0xE09, 0xE07, 0xE01, 0xE0B, 0xE12, 0xE13, 0x10, 0x10, 0xFFF0, 0xFFF0, 0xFFF0 },
    },
};
/* Overlay and data directory of each solo board. */
s32 SingBoardOvlTbl[6] = { 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F };
s32 SingBoardDirTbl[6] = { 0xF10000, 0xF20000, 0xF30000, 0xF40000, 0xF50000, 0xF60000 };
HuVecF lbl_1_data_638[2] = { { -900.0f, 0.0f, 295.0f }, { 900.0f, 0.0f, 295.0f } }; /* not used */
HuVecF lbl_1_data_650[2] = { { 30.0f, 0.0f, -370.0f }, { 550.0f, 0.0f, 10.0f } };

/* ---- .bss: the original declares the last address first ---- */
PosSlot lbl_1_bss_D70[32];
ANIMDATA *SingAnim[66];
s16 SingGrp[32];
s16 SingSpr[72];
SingSel SingSelect;
s16 lbl_1_bss_B70[12];
s16 lbl_1_bss_B64[6];
s16 lbl_1_bss_B44[8][2];
s16 lbl_1_bss_B3A[5];
s16 lbl_1_bss_B1E[14];
s16 lbl_1_bss_B1A[2];
s16 lbl_1_bss_B14[3];
s16 lbl_1_bss_AEC[20];
u8 SingKeyMes[124];
u16 SingKeyText[64];
MsgWork SingKeyWork;
RankRec SingRecord[8];
RankRec SingRecordSel[2];
u8 lbl_1_bss_2B2[4];
RankRec SingRecordBlank;
s16 SingRankOrder[8];
s16 SingRankedNum;
u8 SingEntryText[4][0x26];
s8 SingEntryCharNo;
s16 lbl_1_bss_148[4];
f32 lbl_1_bss_138[4];
f32 lbl_1_bss_134;
Walker lbl_1_bss_7C[2];
void *lbl_1_bss_78;
s16 lbl_1_bss_74;
s16 lbl_1_bss_70[2];
ScrollWin SingScrollWin[2];
s16 lbl_1_bss_3C;
s16 SingEndingF;
s16 lbl_1_bss_38;
u8 lbl_1_bss_37;
u8 lbl_1_bss_36;
u8 lbl_1_bss_35;
u8 SingBoardReadF;
s16 lbl_1_bss_32;
s16 lbl_1_bss_30;
s16 lbl_1_bss_28[4];
OMOBJ *SingPassSeObj;
OMOBJ *lbl_1_bss_20;
OMOBJ *lbl_1_bss_1C;
OMOBJ *SingPageObj;
OMOBJ *lbl_1_bss_14;
OMOBJ *lbl_1_bss_10;
OMOBJ *lbl_1_bss_C;
OMOBJMAN *SingObjMan;
s32 SingEvtStat;
s32 SingEvtNo;

/* Step of the page animation on fn_1_282D8. */
static inline s16 PageAnim(OMOBJ *obj, s16 mode) {
    obj->work[0] == 0; // MATCH HACK
    if (mode == 0 || mode == 2) {
        fn_1_282D8(1, obj->work[0], 30);
    }
    if (mode == 1 || mode == 3) {
        fn_1_282D8(0, obj->work[0], 30);
    }
    if (++obj->work[0] > 35) {
        return 1;
    }
    return 0;
}

typedef void (*VoidFunc)(void);
extern const VoidFunc _dtors[];

void SingSePlay(s16 idx) {
    s32 seId[12] = { 0x209, 0x1F1, 0x251, 0x2B1, 0x281, 0x1A9, 0x299, 0x1C1, 0x269, 0x1D9, 0x221, 0x239 };

    HuAudFXPlay(seId[idx]);
}

void fn_1_9C(void) {
    MsgWork *work = &SingKeyWork;
    HUSPR_GROUP *grp = &HuSprGrpData[work->sprGrp];
    HUSPRITE *spr = &HuSprData[grp->sprId[4]];
    Vec pos;

    pos.x = grp->pos.x + spr->pos.x - 210.0f - 1.0f;
    pos.y = grp->pos.y + spr->pos.y - 10.0f;
    HuWinPosSet(work->winId, pos.x, pos.y);
}

void SingKeyMesShow(void) {
    MsgWork *work = &SingKeyWork;
    HUSPR_GROUP *grp = &HuSprGrpData[work->sprGrp];
    s16 i;
    s16 n;

    for (i = 0; i < 0x78; i++) {
        SingKeyMes[i] = 0;
    }
    i = 0;
    n = 0;
    for (; i < 0x3C; i++) {
        if (SingKeyText[i] > 0xFF) {
            SingKeyMes[n++] = (SingKeyText[i] & 0xFF00) >> 8;
            SingKeyMes[n++] = SingKeyText[i];
        } else {
            SingKeyMes[n++] = SingKeyText[i];
        }
    }
    HuWinDispOn(work->winId);
    HuWinAttrSet(work->winId, 0x800);
    HuWinMesSet(work->winId, (u32)SingKeyMes);
    HuWinMesSpeedSet(work->winId, 0);
}

void fn_1_30C(void) {
    MsgWork *work = &SingKeyWork;

    HuWinMesSet(work->winId, (u32)SingKeyMes);
    HuWinMesSpeedSet(work->winId, 0);
}

void fn_1_354(u8 *str)
{
    s16 unused = 0;
    MsgWork *work = &SingKeyWork;
    s16 i;
    s16 n;

    for (i = 0; i < 0x78; i++) {
        SingKeyMes[i] = 0;
    }
    for (i = 0; i < 0x3C; i++) {
        SingKeyText[i] = 0;
    }
    for (i = 0, n = 0; i < 0x26; i++) {
        if (str[i] == 0xE) {
            SingKeyText[n++] = (str[i] << 8) | str[i + 1];
            i++;
        } else if (str[i] == 0) {
            SingKeyText[n++] = 0xBF;
            break;
        } else if (str[i + 1] == 0x80 || str[i + 1] == 0x81) {
            SingKeyText[n++] = (str[i] << 8) | str[i + 1];
            i++;
        } else {
            SingKeyText[n++] = str[i];
        }
    }
    SingKeyText[18] = 0;
    work->unk08 = n - 1;
    if (work->unk08 <= 0) {
        work->unk08 = 0;
    }
    for (i = 0, n = 0; i < 0x3C; i++) {
        if (SingKeyText[i] > 0xFF) {
            SingKeyMes[n++] = (SingKeyText[i] & 0xFF00) >> 8;
            SingKeyMes[n++] = SingKeyText[i];
        } else {
            SingKeyMes[n++] = SingKeyText[i];
        }
    }
    fn_1_30C();
}

void fn_1_680(u8 *str)
{
    s16 unused = 0;
    MsgWork *work = &SingKeyWork;
    s16 i;
    s16 n;

    for (i = 0; i < 0x78; i++) {
        SingKeyMes[i] = 0;
    }
    for (i = 0; i < 0x3C; i++) {
        SingKeyText[i] = 0;
    }
    for (i = 0, n = 0; i < 0x12; i++) {
        if (str[i] == 0xE) {
            SingKeyText[n++] = (str[i] << 8) | str[i + 1];
            i++;
        } else if (str[i] == 0) {
            SingKeyText[n++] = 0xBF;
            break;
        } else if (str[i + 1] == 0x80 || str[i + 1] == 0x81) {
            SingKeyText[n++] = (str[i] << 8) | str[i + 1];
            i++;
        } else {
            SingKeyText[n++] = str[i];
        }
    }
    SingKeyText[8] = 0;
    work->unk08 = n - 1;
    if (work->unk08 <= 0) {
        work->unk08 = 0;
    }
    for (i = 0, n = 0; i < 0x3C; i++) {
        if (SingKeyText[i] > 0xFF) {
            SingKeyMes[n++] = (SingKeyText[i] & 0xFF00) >> 8;
            SingKeyMes[n++] = SingKeyText[i];
        } else {
            SingKeyMes[n++] = SingKeyText[i];
        }
    }
    fn_1_30C();
}

/* Loads a message into the character buffer (letters only, up to 20) and shows it. */

void fn_1_9AC(u32 mess)
{
    MsgWork *work;
    u8 *p;
    s16 pad = 0;
    s16 i;
    s16 n;

    work = &SingKeyWork;
    p = (u8 *)HuWinMesPtrGet(mess);
    for (i = 0; i < 0x78; i++) {
        SingKeyMes[i] = 0;
    }
    for (i = 0; i < 0x3C; i++) {
        SingKeyText[i] = 0;
    }
    for (i = 0, n = 0; *p != 0; p++) {
        if (*p == 0x10 || *p == 0x20 || *p == 0x40 || *p >= 0x30) {
            if (*p == 0xE) {
                SingKeyText[n++] = (p[0] << 8) | p[1];
                p++;
            } else if (*p == 0) {
                SingKeyText[n++] = 0xBF;
                break;
            } else if (p[1] == 0x80 || p[0] == 0x81) {
                SingKeyText[n++] = (p[0] << 8) | p[1];
                p++;
            } else {
                SingKeyText[n++] = *p;
            }
            if (n >= 0x14) {
                break;
            }
        }
    }
    SingKeyText[18] = 0;
    if (work->unk08 <= 0) {
        work->unk08 = 0;
    }
    for (i = 0, n = 0; i < 0x3C; i++) {
        if (SingKeyText[i] > 0xFF) {
            SingKeyMes[n++] = (SingKeyText[i] & 0xFF00) >> 8;
            SingKeyMes[n++] = SingKeyText[i];
        } else {
            SingKeyMes[n++] = SingKeyText[i];
        }
    }
    fn_1_30C();
}

void fn_1_CE0(void) {
    HUSPRITE *spr;
    HUSPR_GROUP *grp;
    MsgWork *work2;
    Vec pos;
    s16 i;
    MsgWork *work;

    work = &SingKeyWork;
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
    work2 = &SingKeyWork;
    grp = &HuSprGrpData[work2->sprGrp];
    spr = &HuSprData[grp->sprId[4]];
    pos.x = grp->pos.x + spr->pos.x - 210.0f - 1.0f;
    pos.y = grp->pos.y + spr->pos.y - 10.0f;
    HuWinPosSet(work2->winId, pos.x, pos.y);
}

void fn_1_E64(s16 no) {
    MsgWork *work = &SingKeyWork;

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

void fn_1_F18(s16 mode, s16 sub) {
    MsgWork *work = &SingKeyWork;
    s16 x;
    s16 y;

    work->obj->objFunc = NULL;
    if (mode == 0) {
        HuWinHomeClear(work->winId);
        HuWinDispOff(work->winId);
        HuSprGrpAttrSet(work->sprGrp, HUSPR_ATTR_DISPOFF);
        return;
    }
    HuSprGrpAttrReset(work->sprGrp, HUSPR_ATTR_DISPOFF);
    HuSprDispOff(work->sprGrp, 0);
    HuSprDispOff(work->sprGrp, 1);
    HuSprDispOff(work->sprGrp, 2);
    HuSprDispOff(work->sprGrp, 9);
    HuSprDispOff(work->sprGrp, 10);
    HuSprDispOff(work->sprGrp, 11);
    HuSprDispOff(work->sprGrp, 12);
    HuSprDispOff(work->sprGrp, 13);
    HuSprDispOff(work->sprGrp, 14);
    switch (sub) {
    case 0:
        HuSprDispOn(work->sprGrp, 0);
        HuSprDispOn(work->sprGrp, 1);
        HuSprDispOn(work->sprGrp, 2);
        break;
    case 1:
        HuSprDispOn(work->sprGrp, 9);
        HuSprDispOn(work->sprGrp, 10);
        HuSprDispOn(work->sprGrp, 11);
        break;
    case 2:
        HuSprDispOn(work->sprGrp, 12);
        HuSprDispOn(work->sprGrp, 13);
        HuSprDispOn(work->sprGrp, 14);
        break;
    }
    HuSprBankSet(work->sprGrp, 4, work->bankNo);
    HuSprDispOff(work->sprGrp, 6);
    HuSprDispOff(work->sprGrp, 7);
    HuSprDispOff(work->sprGrp, 8);
    if (work->selNo == 0) {
        HuSprDispOn(work->sprGrp, 6);
    }
    if (work->selNo == 1) {
        HuSprDispOn(work->sprGrp, 7);
    }
    if (work->selNo == 2) {
        HuSprDispOn(work->sprGrp, 8);
    }
    HuSprDispOff(work->sprGrp, 1);
    HuSprDispOff(work->sprGrp, 2);
    HuSprDispOff(work->sprGrp, 10);
    HuSprDispOff(work->sprGrp, 11);
    HuSprDispOff(work->sprGrp, 13);
    HuSprDispOff(work->sprGrp, 14);
    if (work->cellX >= 12 && work->cellY == 6) {
        x = 0x8A;
        y = 0x5A;
        HuSprBankSet(work->sprGrp, 5, 0);
    } else {
        x = work->cellX * 22 - 154;
        y = work->cellY * 28 - 84;
        HuSprBankSet(work->sprGrp, 5, 0);
    }
    HuSprPosSet(work->sprGrp, 5, x, y);
    work->obj->objFunc = (OMOBJFUNC)fn_1_CE0;
}

void fn_1_12B4(s16 a0, s16 a1, s16 a2)
{
    MsgWork *work = &SingKeyWork;
    s16 i;
    Vec pos;

    for (i = 0; i < 0x3C; i++) {
        SingKeyText[i] = 0;
    }
    for (i = 0; i < 0x78; i++) {
        SingKeyMes[i] = 0;
    }
    SingKeyText[0] = 0xBF;
    work->bankNo = a1;
    work->unk0C = a0;
    work->unk08 = 0;
    work->selNo = 0;
    work->cellX = 0;
    work->cellY = 0;
    for (i = 0; i < 3; i++) {
        work->mark[i] = 10;
    }
    SingKeyMesShow();
    fn_1_F18(1, a2);
    HuSprGrpPosSet(work->sprGrp, 864.0f, 220.0f);
    for (i = 0; i <= 20; i++) {
        HuPrcVSleep();
        pos.x = SingEaseOut(864.0f, 288.0f, i, 20.0f);
        pos.y = 220.0f;
        HuSprGrpPosSet(work->sprGrp, pos.x, pos.y);
    }
}

void fn_1_15F0(s16 flag) {
    MsgWork *work = &SingKeyWork;
    s16 i;
    Vec pos;

    HuSprGrpPosSet(work->sprGrp, 288.0f, 220.0f);
    if (flag == 1) {
        for (i = 0; i <= 20; i++) {
            HuPrcVSleep();
            pos.x = SingEaseIn(288.0f, -288.0f, i, 20.0f);
            pos.y = 220.0f;
            HuSprGrpPosSet(work->sprGrp, pos.x, pos.y);
        }
    } else {
        for (i = 0; i <= 20; i++) {
            HuPrcVSleep();
            pos.x = SingEaseIn(288.0f, 864.0f, i, 20.0f);
            pos.y = 220.0f;
            HuSprGrpPosSet(work->sprGrp, pos.x, pos.y);
        }
    }
    fn_1_F18(0, 0);
}

s16 fn_1_1784(void)
{
    MsgWork *work = &SingKeyWork;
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

    if (work->bankNo == 0) {
        maxLen = 8;
    }
    if (work->bankNo == 1) {
        maxLen = 10;
    }
    if (work->bankNo == 2) {
        maxLen = 0x12;
    }
    padNo = work->unk0C;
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
        if (--work->selNo <= -1) {
            work->selNo += pageNum;
        }
        fn_1_E64(0);
        action = 7;
    } else if (pageNum > 1 && (HuPadBtnDown[padNo] & 0x20)) {
        HuAudFXPlay(0x2C);
        if (++work->selNo >= pageNum) {
            work->selNo -= pageNum;
        }
        fn_1_E64(1);
        action = 7;
    } else if (HuPadBtnDown[padNo] & 0x200) {
        HuAudFXPlay(0x28);
        action = 6;
    } else if (HuPadBtnDown[padNo] & 0x1000) {
        HuAudFXPlay(0x25);
        work->cellX = 13;
        work->cellY = 6;
        action = 8;
    } else if (HuPadBtnDown[padNo] & 0x100) {
        switch (SingKeyCodeTbl[work->selNo][work->cellY][work->cellX]) {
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
        if (work->unk08 < maxLen) {
            SingKeyText[work->unk08] = SingKeyCodeTbl[work->selNo][work->cellY][work->cellX];
            work->unk08++;
            SingKeyText[work->unk08] = 0xBF;
            SingKeyText[work->unk08 + 1] = 0;
            if (work->unk08 >= maxLen) {
                work->cellX = 13;
                work->cellY = 6;
                work->unk08 = maxLen;
                SingKeyText[work->unk08] = 0;
                action = 8;
            }
            ret = 5;
        } else {
            action = 8;
        }
        SingKeyMesShow();
    }
    if (action == 6) {
        work->unk08--;
        if (work->unk08 < 0) {
            work->unk08 = 0;
            ret = 4;
        } else {
            SingKeyText[work->unk08] = 0xBF;
            SingKeyText[work->unk08 + 1] = 0;
            ret = 6;
        }
        SingKeyMesShow();
    }
    if (action == 2) {
        if (work->unk08 == 0) {
            ret = 3;
        } else {
            for (j = 0; j < work->unk08; j++) {
                if (SingKeyText[j] == 0x10 || SingKeyText[j] == 0x20 || SingKeyText[j] == 0x40) {
                    continue;
                }
                break;
            }
            if (j == work->unk08) {
                ret = 3;
            } else {
                ret = 2;
            }
        }
    }
    if (action == 8 || action == 7) {
        do {
            work->cellX += moveX;
            if (work->cellX <= -1) {
                work->cellX += 15;
            }
            if (work->cellX >= 15) {
                work->cellX -= 15;
            }
            work->cellY += moveY;
            if (work->cellY <= -1) {
                work->cellY += 7;
            }
            if (work->cellY >= 7) {
                work->cellY -= 7;
            }
            if (moveY != 0 && SingKeyCellTbl[work->selNo][work->cellY][work->cellX] == 0) {
                work->cellX = 13;
                work->cellY = 6;
            }
        } while (SingKeyCellTbl[work->selNo][work->cellY][work->cellX] != 1);
        if (work->cellX >= 12 && work->cellY == 6) {
            posX = 0x8A;
            posY = 0x5A;
            HuSprBankSet(work->sprGrp, 5, 1);
        } else {
            posX = work->cellX * 0x16 - 0x9A;
            posY = work->cellY * 0x1C - 0x54;
            HuSprBankSet(work->sprGrp, 5, 0);
        }
        HuSprPosSet(work->sprGrp, 5, posX, posY);
    }
    if (action == 7) {
        HuSprAttrSet(work->sprGrp, 6, 4);
        HuSprAttrSet(work->sprGrp, 7, 4);
        HuSprAttrSet(work->sprGrp, 8, 4);
        if (work->selNo == 0) {
            HuSprAttrReset(work->sprGrp, 6, 4);
        }
        if (work->selNo == 1) {
            HuSprAttrReset(work->sprGrp, 7, 4);
        }
        if (work->selNo == 2) {
            HuSprAttrReset(work->sprGrp, 8, 4);
        }
    }
    return ret;
}

void fn_1_22A4(void)
{
    MsgWork *work = &SingKeyWork;
    HUSPR_GROUPID grp;
    ANIMDATA *anim;
    HUSPRID spr;
    HUWINID winId;
    HUWIN *win;

    grp = work->sprGrp = HuSprGrpCreate(20);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB8007C, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 50, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB8007F, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 40, 0);
    HuSprGrpMemberSet(grp, 1, spr);
    spr = HuSprCreate(anim, 40, 2);
    HuSprGrpMemberSet(grp, 2, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80082, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 20, 0);
    HuSprGrpMemberSet(grp, 3, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80083, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 20, 0);
    HuSprGrpMemberSet(grp, 4, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80084, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 20, 0);
    HuSprGrpMemberSet(grp, 5, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80087, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 30, 0);
    HuSprGrpMemberSet(grp, 6, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80087, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 30, 0);
    HuSprGrpMemberSet(grp, 7, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80087, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 30, 0);
    HuSprGrpMemberSet(grp, 8, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB8007D, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 50, 0);
    HuSprGrpMemberSet(grp, 9, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80080, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 40, 0);
    HuSprGrpMemberSet(grp, 10, spr);
    spr = HuSprCreate(anim, 40, 2);
    HuSprGrpMemberSet(grp, 11, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB8007E, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 50, 0);
    HuSprGrpMemberSet(grp, 12, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80081, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 40, 0);
    HuSprGrpMemberSet(grp, 13, spr);
    spr = HuSprCreate(anim, 40, 2);
    HuSprGrpMemberSet(grp, 14, spr);
    winId = work->winId = HuWinExCreateFrame(0.0f, 0.0f, 420, 32, -1, 0);
    HuWinHomeClear(winId);
    HuWinDispOff(winId);
    HuWinPriSet(winId, 10);
    HuWinBGTPLvlSet(winId, 0.0f);
    win = &winData[winId];
    win->mesRectX = 0;
    win->mesRectY = 0;
    work->obj = omAddObjEx((OMOBJMAN *)SingObjMan, 0x1000, 16, 16, -1, NULL);
    HuSprGrpPosSet(grp, 288.0f, 220.0f);
    HuSprPosSet(grp, 0, 0.0f, -16.0f);
    HuSprPosSet(grp, 1, 0.0f, -16.0f);
    HuSprPosSet(grp, 2, 0.0f, -16.0f);
    HuSprPosSet(grp, 3, 138.0f, 90.0f);
    HuSprPosSet(grp, 4, 0.0f, -136.0f);
    HuSprPosSet(grp, 9, 0.0f, -16.0f);
    HuSprPosSet(grp, 10, 0.0f, -16.0f);
    HuSprPosSet(grp, 11, 0.0f, -16.0f);
    HuSprPosSet(grp, 12, 0.0f, -16.0f);
    HuSprPosSet(grp, 13, 0.0f, -16.0f);
    HuSprPosSet(grp, 14, 0.0f, -16.0f);
    fn_1_F18(0, 0);
}

void SingRecordLoad(void) {
    RankRec *rec;
    RankSave *saved;
    u8 *dummy;
    u8 *dummy2;
    s16 i;
    s16 j;

    dummy = lbl_1_bss_2B2;
    dummy2 = (u8 *)&GwCommon + 0x48A;
    for (i = 0; i < 8; i++) {
        memcpy(&SingRecord[i], &SingRecordBlank, sizeof(RankRec));
    }
    for (i = 0; i < 8; i++) {
        rec = &SingRecord[i];
        saved = &((RankArea *)&GwCommon)->save[i];
        if (saved->active == 1) {
            rec->active = saved->active;
            rec->charNo = saved->charNo;
            rec->comCharNo = (s8)MgModeWork[0xDC + i];
            for (j = 0; j < 6; j++) {
                rec->clear[j] = saved->clear[j];
                rec->bestTurn[j] = saved->bestTurn[j];
                rec->playNum[j] = saved->playNum[j];
            }
            for (j = 0; j < 0x26; j++) {
                rec->text[0][j] = saved->text[0][j];
                rec->text[1][j] = saved->text[1][j];
                rec->text[2][j] = saved->text[2][j];
                rec->text[3][j] = saved->text[3][j];
            }
            rec->endingF = saved->endingF;
            rec->commentF = saved->commentF;
        }
    }
}

void SingRecordStore(void) {
    s16 i;
    s16 j;
    RankRec *src;
    RankSave *dst;
    u8 *dummy;
    u8 *dummy2;

    dummy = lbl_1_bss_2B2;
    dummy2 = (u8 *)&GwCommon + 0x48A;
    for (i = 0; i < 8; i++) {
        src = &SingRecord[i];
        dst = &((RankArea *)&GwCommon)->save[i];
        dst->active = src->active;
        dst->charNo = src->charNo;
        MgModeWork[0xDC + i] = (u8)src->comCharNo;
        for (j = 0; j < 6; j++) {
            dst->clear[j] = src->clear[j];
            dst->bestTurn[j] = src->bestTurn[j];
            dst->playNum[j] = src->playNum[j];
        }
        for (j = 0; j < 0x26; j++) {
            dst->text[0][j] = src->text[0][j];
            dst->text[1][j] = src->text[1][j];
            dst->text[2][j] = src->text[2][j];
            dst->text[3][j] = src->text[3][j];
        }
        dst->endingF = src->endingF;
        dst->commentF = src->commentF;
    }
    MgModeWork[0xD2] = (u8)SingSelect.mode;
    MgModeWork[0xD3] = (u8)SingSelect.courseNo;
    MgModeWork[0xD4] = (u8)SingSelect.recNo;
    MgModeWork[0xD5] = (u8)SingSelect.recNo2;
}

void SingSave(void)
{
    SingMesWinClose();
    SingHelpWinClose();
    SingRecordUpdate();
    SingRecordStore();
    SLSaveMode(-1);
}

void SingRecordRank(void) {
    s16 tbl28[8];
    s16 tbl18[8];
    s16 tbl8[8];
    s16 i;
    s16 j;
    s16 n;

    for (i = 0; i < 8; i++) {
        RankRec *rec = &SingRecord[i];
        rec->playTotal = 0;
        rec->turnTotal = 0;
        for (j = 0; j < 6; j++) {
            rec->playTotal += rec->playNum[j];
            rec->turnTotal += rec->bestTurn[j];
        }
        for (j = 0; j < 6; j++) {
            if (rec->clear[j] == 0) {
                break;
            }
        }
        if (j == 6) {
            rec->allClearF = 1;
        }
        tbl28[i] = i;
        tbl18[i] = rec->turnTotal;
        tbl8[i] = 0;
        if (rec->active == 0 || rec->allClearF == 0) {
            tbl18[i] = i + 0x7D0;
        }
    }
    for (i = 0; i < 8; i++) {
        for (j = i + 1; j < 8; j++) {
            if (tbl18[i] > tbl18[j]) {
                n = tbl18[i];
                tbl18[i] = tbl18[j];
                tbl18[j] = n;
                n = tbl28[i];
                tbl28[i] = tbl28[j];
                tbl28[j] = n;
            }
        }
    }
    for (i = 1, j = 0; i < 8; i++) {
        if (tbl18[i] != tbl18[i - 1]) {
            j = i;
        }
        tbl8[i] = j;
    }
    for (i = 0, n = 0; i < 8; i++) {
        SingRecord[tbl28[i]].rank = tbl8[i];
        if (tbl18[i] < 0x3E8) {
            n++;
        } else {
            SingRecord[tbl28[i]].rank = -1;
        }
        SingRankOrder[i] = tbl28[i];
    }
    SingRankedNum = n;
}

void SingRecordUpdate(void) {
    u8 *dummy;

    dummy = lbl_1_bss_2B2;
    SingRecordRank();
    memcpy(SingRecordSel, &SingRecord[SingSelect.recNo], sizeof(RankRec));
    memcpy(&SingRecordSel[1], &SingRecord[SingSelect.recNo2], sizeof(RankRec));
    MgModeWork[0xD2] = (u8)SingSelect.mode;
    MgModeWork[0xD3] = (u8)SingSelect.courseNo;
    MgModeWork[0xD4] = (u8)SingSelect.recNo;
    MgModeWork[0xD5] = (u8)SingSelect.recNo2;
}

void SingRecordBlankInit(void) {
    RankRec *rec = &SingRecordBlank;
    s16 j;

    rec->active = 0;
    rec->charNo = 0xE;
    rec->comCharNo = 0;
    for (j = 0; j < 6; j++) {
        rec->clear[j] = 0;
        rec->bestTurn[j] = 0;
        rec->playNum[j] = 0;
    }
    for (j = 0; j < 0x26; j++) {
        rec->text[0][j] = 0;
        rec->text[1][j] = 0;
        rec->text[2][j] = 0;
        rec->text[3][j] = 0;
    }
    for (j = 0; j < 8; j++) {
        rec->text[0][j] = 0xC3;
    }
    for (j = 0; j < 0x12; j++) {
        rec->text[1][j] = 0xC3;
        rec->text[2][j] = 0xC3;
        rec->text[3][j] = 0xC3;
    }
    rec->endingF = 0;
    rec->commentF = 0;
}

void fn_1_3300(void) {
    SingRecordBlankInit();
    SingRecordLoad();
    SingSelect.mode = 0;
    SingSelect.courseNo = 0;
    SingSelect.recNo = 0;
    SingSelect.recNo2 = 0;
}

void fn_1_3364(void) {
    u8 *dummy;

    dummy = lbl_1_bss_2B2;
    SingSelect.mode = MgModeWork[0xD2];
    SingSelect.courseNo = MgModeWork[0xD3];
    SingSelect.recNo = MgModeWork[0xD4];
    SingSelect.recNo2 = MgModeWork[0xD5];
}

void fn_1_33EC(void) {
    u8 *dummy;

    dummy = lbl_1_bss_2B2;
    SingRecordRank();
    memcpy(SingRecordSel, &SingRecord[SingSelect.recNo], sizeof(RankRec));
    memcpy(&SingRecordSel[1], &SingRecord[SingSelect.recNo2], sizeof(RankRec));
    MgModeWork[0xD2] = (u8)SingSelect.mode;
    MgModeWork[0xD3] = (u8)SingSelect.courseNo;
    MgModeWork[0xD4] = (u8)SingSelect.recNo;
    MgModeWork[0xD5] = (u8)SingSelect.recNo2;
    SingRecordStore();
}

void fn_1_34F0(void) {
    RankRec *rec;
    s16 i;

    rec = &SingRecord[SingSelect.recNo];
    for (i = 0; i < 0x24; i++) {
        if (SingKeyMes[i] == 0xBF) {
            rec->text[3][i] = 0;
        } else {
            rec->text[3][i] = SingKeyMes[i];
        }
    }
}

void fn_1_3594(s16 row)
{
    s16 j;
    s16 i;

    if (row == -1) {
        SingEntryCharNo = 0xE;
        for (j = 0; j < 3; j++) {
            for (i = 0; i < 0x26; i++) {
                SingEntryText[j][i] = 0;
            }
        }
        for (i = 0; i < 8; i++) {
            SingEntryText[0][i] = 0;
        }
        for (i = 0; i < 0x12; i++) {
            SingEntryText[1][i] = 0xC3;
            SingEntryText[2][i] = 0xC3;
            SingEntryText[3][i] = 0xC3;
        }
    } else if (row == 4) {
        SingEntryCharNo = SingSelect.pageSel;
    } else {
        j = row;
        for (i = 0; i < 0x24; i++) {
            if (SingKeyMes[i] == 0xBF) {
                SingEntryText[j][i] = 0;
            } else {
                SingEntryText[j][i] = SingKeyMes[i];
            }
        }
    }
}

void fn_1_3770(s16 no)
{
    RankRec *rec;
    s16 j;
    s16 i;

    SingRecordUpdate();
    if (no == 0) {
        rec = &SingRecordSel[0];
    } else if (no == 1) {
        rec = &SingRecordSel[1];
    }
    SingEntryCharNo = rec->charNo;
    for (j = 0; j < 3; j++) {
        for (i = 0; i < 0x26; i++) {
            SingEntryText[j][i] = 0;
        }
    }
    for (i = 0; i < 0x10; i++) {
        SingEntryText[0][i] = rec->text[0][i];
    }
    for (i = 0; i < 0x24; i++) {
        SingEntryText[1][i] = rec->text[1][i];
    }
    for (i = 0; i < 0x24; i++) {
        SingEntryText[2][i] = rec->text[2][i];
    }
    for (i = 0; i < 0x24; i++) {
        SingEntryText[3][i] = rec->text[3][i];
    }
}

void fn_1_3A08(s16 active, s16 no, s16 save)
{
    RankRec *rec;
    s16 i;
    s16 slot;

    if (no == 0) {
        slot = SingSelect.recNo;
    }
    if (no == 1) {
        slot = SingSelect.recNo2;
    }
    rec = &SingRecord[slot];
    if (active == 0) {
        memcpy(rec, &SingRecordBlank, sizeof(RankRec));
    } else {
        rec->active = active;
        rec->charNo = SingEntryCharNo;
        rec->comCharNo = 0;
        for (i = 0; i < 38; i++) {
            rec->text[0][i] = 0;
            rec->text[1][i] = 0;
            rec->text[2][i] = 0;
            if (rec->commentF == 0) {
                rec->text[3][i] = 0;
            }
        }
        for (i = 0; i < 36; i++) {
            rec->text[0][i] = SingEntryText[0][i];
            rec->text[1][i] = SingEntryText[1][i];
            rec->text[2][i] = SingEntryText[2][i];
            if (rec->commentF == 0) {
                rec->text[3][i] = SingEntryText[3][i];
            }
        }
    }
    SingRecordUpdate();
    if (save == 1) {
        SingSave();
    }
}

void fn_1_3DD0(void) {}

void fn_1_3DD4(void) {}

void fn_1_3DD8(s32 a0) {
    s16 id;

    id = HuDataDirReadAsync(a0);
    while (HuDataGetAsyncStat(id) == 0) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(a0);
    while (HuARDMACheck() != 0) {
        HuPrcVSleep();
    }
    HuDataDirClose(a0);
}

void fn_1_3E50(s32 a0) {
    s16 id;

    id = HuDataDirReadAsync(a0);
    while (HuDataGetAsyncStat(id) == 0) {
        HuPrcVSleep();
    }
}

void SingBoardReadProc(void) {
    s16 i;
    s16 n;
    s16 id0;
    s16 id1;
    s16 id2;
    s32 dataNum;

    n = 2;
    for (i = 0; i < n; i++) {
        CharMotionInitAsync((s16)GwPlayer[i].charNo);
    }
    id0 = HuDataDirReadAsync(0x90000);
    while (HuDataGetAsyncStat(id0) == 0) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(0x90000);
    while (HuARDMACheck() != 0) {
        HuPrcVSleep();
    }
    HuDataDirClose(0x90000);
    id1 = HuDataDirReadAsync(0xF0000);
    while (HuDataGetAsyncStat(id1) == 0) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(0xF0000);
    while (HuARDMACheck() != 0) {
        HuPrcVSleep();
    }
    HuDataDirClose(0xF0000);
    dataNum = SingBoardDirTbl[GwSystem.boardNo];
    id2 = HuDataDirReadAsync(dataNum);
    while (HuDataGetAsyncStat(id2) == 0) {
        HuPrcVSleep();
    }
    SingBoardReadF = 1;
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

void fn_1_3FE8(void) {
    SingBoardReadF = 0;
    HuDataDirClose(0xB80000);
    HuPrcChildCreate(SingBoardReadProc, 0x100, 0x4000, 0, (HUPROCESS *)SingObjMan);
}

void SingDataFree(void) {
    SingBoardReadF = 0;
    CharDataClose(-1);
    HuARDirFree(0x80000);
    HuARDirFree(0x90000);
    HuARDirFree(0xF0000);
}

void SingBoardReadWait(void) {
    do {
        HuPrcVSleep();
    } while ((s8)SingBoardReadF == 0);
}

void fn_1_40C4(void) {
    lbl_1_bss_35 = 0;
    lbl_1_bss_36 = 0;
    lbl_1_bss_37 = 0;
    if (GWSaveFlagGet(1)) {
        lbl_1_bss_35 = 1;
    }
    if (GWSaveFlagGet(2)) {
        lbl_1_bss_36 = 1;
    }
    if (GWSaveFlagGet(5)) {
        lbl_1_bss_37 = 1;
    }
}

void fn_1_4170(void) {}

void fn_1_4174(void) {
    u8 *dummy;

    lbl_1_bss_35 = 0;
    lbl_1_bss_36 = 0;
    lbl_1_bss_37 = 0;
    if (GWSaveFlagGet(1)) {
        lbl_1_bss_35 = 1;
    }
    if (GWSaveFlagGet(2)) {
        lbl_1_bss_36 = 1;
    }
    if (GWSaveFlagGet(5)) {
        lbl_1_bss_37 = 1;
    }
    SingRecordBlankInit();
    SingRecordLoad();
    SingSelect.mode = 0;
    SingSelect.courseNo = 0;
    SingSelect.recNo = 0;
    SingSelect.recNo2 = 0;
    if (SingEvtNo != 0) {
        dummy = lbl_1_bss_2B2;
        SingSelect.mode = MgModeWork[0xD2];
        SingSelect.courseNo = MgModeWork[0xD3];
        SingSelect.recNo = MgModeWork[0xD4];
        SingSelect.recNo2 = MgModeWork[0xD5];
    }
}

void MBSaveInit(s32 boardNo);
int MBStoryConfigSet();

/* Saves the records and sets the game up for the board: the player against player 2 or a computer. */

void SingBoardStart(void)
{
    s16 num = 4;
    s16 dif[6] = { 0, 0, 1, 1, 2, 2 };
    s16 i;
    RankRec *rec;
    RankRec *rec2;

    SingRecordUpdate();
    SingRecordStore();
    rec = SingRecordSel;
    rec2 = SingRecordSel + 1;
    GwSystem.bonusStarF = 0;
    GwSystem.mgPack = 0;
    GwSystem.turnNo = 1;
    GwSystem.turnMax = 30;
    GwSystem.boardNo = (u8)SingSelect.courseNo;
    for (i = 0; i < 8; i++) {
        GwPlayer[i].team = 3;
        GwPlayer[i].comF = 0;
        GwPlayer[i].comDif = 0;
        GwPlayer[i].charNo = 0;
        GwPlayer[i].padNo = i % 4;
        GwPlayer[i].handicap = 0;
        GwPlayerConf[i].grp = 3;
        GwPlayerConf[i].iscom = 0;
        GwPlayerConf[i].dif = 0;
        GwPlayerConf[i].charNo = 0;
        GwPlayerConf[i].padNo = 0;
    }
    GwPlayer[0].team = 0;
    GwPlayer[0].comF = 0;
    GwPlayer[0].comDif = 0;
    GwPlayer[0].charNo = (u8)rec->charNo;
    GwPlayer[0].padNo = 0;
    GwPlayer[0].handicap = 0;
    if (SingSelect.mode == 1) {
        GwPlayer[1].team = 1;
        GwPlayer[1].comF = 0;
        GwPlayer[1].comDif = 0;
        GwPlayer[1].charNo = (u8)rec2->charNo;
        GwPlayer[1].padNo = 1;
        GwPlayer[1].handicap = 0;
    } else {
        GwPlayer[1].team = 0;
        GwPlayer[1].comF = 1;
        GwPlayer[1].comDif = (u8)dif[SingSelect.courseNo];
        GwPlayer[1].charNo = (u8)rec->comCharNo;
        GwPlayer[1].padNo = 1;
        GwPlayer[1].handicap = 0;
    }
    for (i = 0; i < 2; i++) {
        GwPlayerConf[i].grp = GwPlayer[i].team;
        GwPlayerConf[i].iscom = GwPlayer[i].comF;
        GwPlayerConf[i].dif = GwPlayer[i].comDif;
        GwPlayerConf[i].charNo = GwPlayer[i].charNo;
        GwPlayerConf[i].padNo = GwPlayer[i].padNo;
    }
    MBStoryConfigSet(0, 0, 0);
    MBSaveInit(GwSystem.boardNo);
}

void SingCameraInit(void) {
    Hu3DCameraCreate(1);
}

void SingLightInit(void) {
    HU3D_LIGHTID lightId;

    lightId = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);
    Hu3DGLightInfinitytSet(lightId);
    Hu3DGLightStaticSet(lightId, 1);
}

void SingShadowInit(void) {
    HuVecF cam[3] = { { 0.0f, 3000.0f, 3000.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };

    Hu3DShadowCreate(30.0f, 10.0f, 10000.0f);
    Hu3DShadowPosSet(&cam[0], &cam[1], &cam[2]);
}

void SingGrpInfoGet(HUSPR_GROUPID grpId, Vec *out, s16 *prio) {
    HUSPR_GROUP *grp = &HuSprGrpData[grpId];
    HUSPRITE *spr = &HuSprData[grp->sprId[0]];

    out->x = grp->pos.x;
    out->y = grp->pos.y;
    out->z = grp->scale.x;
    if ((u32)prio != 0) {
        *prio = spr->prio;
    }
}

void SingGrpMemberInfoGet(HUSPR_GROUPID grpId, Vec *out, s16 *prio, s16 sprIdx) {
    HUSPR_GROUP *grp = &HuSprGrpData[grpId];
    HUSPRITE *spr = &HuSprData[grp->sprId[sprIdx]];

    out->x = grp->pos.x + spr->pos.x;
    out->y = grp->pos.y + spr->pos.y;
    out->z = grp->scale.x;
    if ((u32)prio != 0) {
        *prio = spr->prio;
    }
}

void fn_1_4BE8(s16 a0, s16 a1, s16 a2, f32 f1, f32 f2) {
    PosSlot *p;
    s16 i;

    i = 0;
    p = lbl_1_bss_D70;
    while (i < 32) {
        if (p->used != 0 && p->key0 == a0 && p->key1 == a1) {
            break;
        }
        i++;
        p++;
    }
    if (i == 32) {
        i = 0;
        p = lbl_1_bss_D70;
        while (i < 32) {
            if (p->used == 0) {
                break;
            }
            i++;
            p++;
        }
        if (i == 32) {
            return;
        }
    }
    p->used = 1;
    p->x = f1;
    p->y = f2;
    p->kind = a2;
    p->key0 = a0;
    p->key1 = a1;
}

void fn_1_4CC0(s16 a0, s16 a1) {
    PosSlot *p;
    s16 i;

    i = 0;
    p = lbl_1_bss_D70;
    while (i < 32) {
        if (p->used != 0 && p->key0 == a0 && p->key1 == a1) {
            p->used = 0;
        }
        i++;
        p++;
    }
}

void fn_1_4D3C(void) {
    PosSlot *p;
    s16 i;

    i = 0;
    p = lbl_1_bss_D70;
    while (i < 32) {
        p->used = 0;
        i++;
        p++;
    }
}

void fn_1_4D84(void)
{
    PosSlot *link;
    Vec xf;
    f32 x;
    f32 y;
    s16 i;

    for (i = 0, link = lbl_1_bss_D70; i < 0x20; i++, link++) {
        if (link->used == 0) {
            continue;
        }
        SingGrpInfoGet(link->kind, &xf, NULL);
        x = xf.x + link->x;
        y = xf.y + link->y;
        if (link->key1 == -1) {
            HuSprGrpPosSet(link->key0, x, y);
        } else {
            HuSprPosSet(link->key0, link->key1, x, y);
        }
    }
    SingCursorCopy();
}

void fn_1_4EB0(OMOBJ *obj)
{
    PosSlot *link;
    s16 i;

    for (i = 0, link = lbl_1_bss_D70; i < 0x20; i++, link++) {
        link->used = 0;
    }
    obj->objFunc = (OMOBJFUNC)fn_1_4D84;
}

#pragma dont_inline on
void SingSprInit(void)
{
    SprEntry *entry = SingSprTbl;
    s16 i;

    for (i = 0; i < 66; i++) {
        SingAnim[i] = HuSprAnimRead(HuDataSelHeapReadNum(SingSprFileTbl[i], HU_MEMNUM_OVL, 2));
    }
    for (i = 0; i < 32; i++) {
        SingGrp[i] = HuSprGrpCreate(SingGrpMemberNumTbl[i]);
    }
    for (i = 0; i < 72;) {
        if (entry->anim == 14 && !lbl_1_bss_35) {
            entry->anim = 16;
        }
        if (entry->anim == 15 && !lbl_1_bss_36) {
            entry->anim = 17;
        }
        SingSpr[i] = HuSprCreate(SingAnim[entry->anim], entry->prio, entry->bank);
        HuSprGrpMemberSet(SingGrp[entry->grp], entry->member, SingSpr[i]);
        HuSprPosSet(SingGrp[entry->grp], entry->member, 0.0f, 0.0f);
        HuSprScaleSet(SingGrp[entry->grp], entry->member, 1.0f, 1.0f);
        HuSprZRotSet(SingGrp[entry->grp], entry->member, 0.0f);
        if (entry->anim == 0) {
            HuSprTPLvlSet(SingGrp[entry->grp], entry->member, 0.9f);
        }
        i++;
        entry++;
    }
    for (i = 0; i < 32; i++) {
        HuSprGrpPosSet(SingGrp[i], 999.0f, 999.0f);
        HuSprGrpAttrSet(SingGrp[i], HUSPR_ATTR_DISPOFF);
    }
    omAddObjEx(SingObjMan, 0x4000, 2, 2, -1, fn_1_4EB0);
    HuSprExecLayerSet(64, 5);
}

void fn_1_5270(OMOBJ *obj) {
    f32 tp;

    tp = SingEaseOut(1.0f, 0.0f, (f32)obj->work[0], 30.0f);
    HuSprGrpTPLvlSet(SingGrp[21], tp);
    if (++obj->work[0] > 0x1E) {
        HuSprGrpTPLvlSet(SingGrp[21], 0.0f);
        HuSprGrpAttrSet(SingGrp[21], 4);
        obj->objFunc = NULL;
    }
}

#pragma dont_inline reset

void fn_1_5358(s16 a0) {
    OMOBJ *obj;

    obj = lbl_1_bss_C;
    if (SingEvtNo == 0) {
        obj->work[0] = 0;
        obj->work[1] = 0;
        obj->work[2] = 0;
        obj->work[3] = 0;
        HuSprGrpPosSet(SingGrp[21], 288.0f, 164.0f);
        HuSprGrpAttrReset(SingGrp[21], 4);
        HuSprBankSet(SingGrp[21], 0, 1);
        if (a0 == 0) {
            obj->objFunc = fn_1_5270;
        }
    }
}

#pragma dont_inline on
void fn_1_542C(OMOBJ *obj) {
    f32 tp;
    s16 i;

    switch ((s32)obj->work[1]) {
    case 1:
        tp = SingEaseOut(0.0f, 1.0f, (f32)obj->work[0], 10.0f);
        break;
    case 0:
        tp = SingEaseOut(1.0f, 0.0f, (f32)obj->work[0], 10.0f);
        break;
    }
    for (i = 0; i < 6; i++) {
        HuSprTPLvlSet(SingGrp[22], i, tp);
    }
    if (++obj->work[0] > 10) {
        obj->objFunc = NULL;
        if (obj->work[1] == 0) {
            HuSprGrpAttrSet(SingGrp[22], 4);
        }
    }
}

#pragma dont_inline reset

void fn_1_5598(s16 a0) {
    OMOBJ *obj;
    s16 i;

    obj = lbl_1_bss_C;
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    if (a0 != 0) {
        HuSprGrpPosSet(SingGrp[22], 392.0f, 92.0f);
    }
    for (i = 0; i < 6; i++) {
        if (i != SingSelect.courseNo) {
            HuSprAttrSet(SingGrp[22], i, 4);
        } else {
            HuSprAttrReset(SingGrp[22], i, 4);
        }
        HuSprTPLvlSet(SingGrp[22], i, 0.0f);
    }
    if (a0 != 0) {
        obj->work[1] = 1;
    }
    obj->objFunc = fn_1_542C;
}

void fn_1_56D8(u8 mask, s16 sheet, f32 offX, f32 offY, f32 spacingX, f32 spacingY) {
    Vec xf = { 0.0f, 0.0f, 0.0f };
    s16 i;

    if (sheet != -1) {
        SingGrpInfoGet(SingGrp[sheet], &xf, NULL);
    }
    for (i = 0; i < 4; i++) {
        if (mask & (1 << i)) {
            lbl_1_bss_148[i] = 1;
            HuSprAttrReset(SingGrp[23], i, 4);
            if (i == 0) {
                HuSprPosSet(SingGrp[23], 0, xf.x + offX, (xf.y + offY) - spacingY);
            }
            if (i == 1) {
                HuSprPosSet(SingGrp[23], 1, xf.x + offX, spacingY + (xf.y + offY));
            }
            if (i == 2) {
                HuSprPosSet(SingGrp[23], 2, (xf.x + offX) - spacingX, xf.y + offY);
            }
            if (i == 3) {
                HuSprPosSet(SingGrp[23], 3, spacingX + (xf.x + offX), xf.y + offY);
            }
        }
    }
}

void fn_1_5934(void) {
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_148[i] = 0;
        HuSprAttrSet(SingGrp[23], i, 4);
    }
}

void fn_1_59A4(void) {
    if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
        lbl_1_bss_138[0] = 2.0f * lbl_1_bss_134;
        if (lbl_1_bss_148[0] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
        lbl_1_bss_138[1] = 2.0f * lbl_1_bss_134;
        if (lbl_1_bss_148[1] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
        lbl_1_bss_138[2] = 2.0f * lbl_1_bss_134;
        if (lbl_1_bss_148[2] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
        lbl_1_bss_138[3] = 2.0f * lbl_1_bss_134;
        if (lbl_1_bss_148[3] != 0) {
            HuAudFXPlay(0x25);
        }
    }
}

void fn_1_5B3C(void) {
    if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
        lbl_1_bss_138[0] = 2.0f * lbl_1_bss_134;
    } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
        lbl_1_bss_138[1] = 2.0f * lbl_1_bss_134;
    } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
        lbl_1_bss_138[2] = 2.0f * lbl_1_bss_134;
    } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
        lbl_1_bss_138[3] = 2.0f * lbl_1_bss_134;
    }
}

void fn_1_5C4C(f32 value) {
    s16 i;

    lbl_1_bss_134 = value;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_138[i] = value;
    }
}

void fn_1_5C9C(void)
{
    s16 i;

    HuSprGrpPosSet(SingGrp[23], 0.0f, 0.0f);
    for (i = 0; i < 4; i++) {
        lbl_1_bss_138[i] = SingAverage(lbl_1_bss_138[i], lbl_1_bss_134, 5);
        HuSprScaleSet(SingGrp[23], i, lbl_1_bss_138[i], lbl_1_bss_138[i]);
    }
}

void fn_1_5D88(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_148[i] = 0;
        lbl_1_bss_138[i] = 1.0f;
    }
    lbl_1_bss_134 = 1.0f;
}

/* SingGrpInfoGet without the check for a missing prio. */
static inline void GetSprGrpInfo(HUSPR_GROUPID grpId, Vec *out, s16 *prio)
{
    HUSPR_GROUP *grp = &HuSprGrpData[grpId];
    HUSPRITE *spr = &HuSprData[grp->sprId[0]];

    out->x = grp->pos.x;
    out->y = grp->pos.y;
    out->z = grp->scale.x;
    *prio = spr->prio;
}

void SingCursorCopy(void)
{
    Vec pos;
    /* The original has 6 entries and uses tbl[6]: on GC that is the padding before the next local, so nothing breaks. */
#ifdef TARGET_PC
    s16 tbl[7] = { 0 };
#else
    s16 tbl[6] = { 0, 0, 0, 0, 0, 0 };
#endif
    s16 prio[1];
    s16 i;
    s16 n;
    s16 row;
    int r;
    int g;
    int b;

    tbl[0] = SingGrp[SingSelect.mode];
    tbl[1] = SingGrp[SingSelect.courseNo + 3];
    tbl[2] = lbl_1_bss_B44[SingSelect.recNo][0];
    tbl[3] = lbl_1_bss_B44[SingSelect.recNo2][0];
    tbl[4] = SingGrp[SingSelect.pageSel + 9];
    tbl[5] = SingGrp[SingSelect.pageSel + 9];
    n = SingRankOrder[lbl_1_bss_32 + lbl_1_bss_30];
    if (n <= 0) {
        n = 0;
    }
    if (n >= 7) {
        n = 7;
    }
    tbl[6] = lbl_1_bss_B44[n][0];
    for (i = 0; i < 7; i++) {
        GetSprGrpInfo(tbl[i], &pos, prio);
        HuSprGrpPosSet(SingGrp[i + 25], pos.x, pos.y);
        if (i == 4 || i == 5) {
            HuSprScaleSet(SingGrp[i + 25], 0, pos.z, pos.z);
            HuSprScaleSet(SingGrp[i + 25], 1, pos.z, pos.z);
        } else {
            HuSprGrpScaleSet(SingGrp[i + 25], pos.z, pos.z);
        }
        for (n = 0; n < 2; n++) {
            HuSprPriSet(SingGrp[i + 25], n, prio[0] + n - 5);
        }
        row = i + 6;
        r = lbl_1_data_3B4[row][2].r;
        g = lbl_1_data_3B4[row][2].g;
        b = lbl_1_data_3B4[row][2].b;
        HuSprColorSet(SingGrp[i + 25], 0, r, g, b);
        row = i + 6;
        r = fn_1_2CEF4(lbl_1_data_3B4[row][0].r, lbl_1_data_3B4[row][1].r, lbl_1_bss_28[0], 30.0f);
        g = fn_1_2CEF4(lbl_1_data_3B4[row][0].g, lbl_1_data_3B4[row][1].g, lbl_1_bss_28[0], 30.0f);
        b = fn_1_2CEF4(lbl_1_data_3B4[row][0].b, lbl_1_data_3B4[row][1].b, lbl_1_bss_28[0], 30.0f);
        HuSprColorSet(SingGrp[i + 25], 1, r, g, b);
    }
}

void fn_1_6444(s16 index, s32 unused, s8 flag)
{
    s16 i;

    i = index + 0x19;
    HuSprAttrSet(SingGrp[i], 0, 4);
    HuSprAttrSet(SingGrp[i], 1, 4);
    if (flag) {
        HuSprAttrReset(SingGrp[i], 1, 4);
    }
}

void fn_1_64F4(s16 no, s8 flag0, s8 flag1, s8 flag2)
{
    s16 grp;

    grp = no + 25;
    HuSprAttrSet(SingGrp[grp], 0, 4);
    HuSprAttrSet(SingGrp[grp], 1, 4);
    HuSprAttrSet(SingGrp[grp], 2, 4);
    if (flag0 != 0) {
        HuSprAttrReset(SingGrp[grp], 0, 4);
    }
    if (flag1 != 0) {
        HuSprAttrReset(SingGrp[grp], 1, 4);
    }
    if (flag2 != 0) {
        HuSprAttrReset(SingGrp[grp], 2, 4);
    }
    if (no == 2 || no == 3) {
        HuSprPosSet(SingGrp[grp], 2, -90.0f, -24.0f);
    } else {
        HuSprPosSet(SingGrp[grp], 2, 0.0f, -32.0f);
    }
}

void fn_1_66C8(void)
{
    s16 i;

    HuSprGrpPosSet(SingGrp[23], 0.0f, 0.0f);
    for (i = 0; i < 4; i++) {
        lbl_1_bss_138[i] = SingAverage(lbl_1_bss_138[i], lbl_1_bss_134, 5);
        HuSprScaleSet(SingGrp[23], i, lbl_1_bss_138[i], lbl_1_bss_138[i]);
    }
    if (++lbl_1_bss_28[0] > 30) {
        lbl_1_bss_28[0] = 0;
    }
}

void fn_1_67EC(OMOBJ *obj)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_148[i] = 0;
        lbl_1_bss_138[i] = 1.0f;
    }
    lbl_1_bss_134 = 1.0f;
    lbl_1_bss_28[0] = 0;
    obj->objFunc = (OMOBJFUNC)fn_1_66C8;
}

void fn_1_688C(s16 index, SprXform *xf, s16 mode)
{
    if (xf) {
        HuSprGrpPosSet(SingGrp[index], xf->x, xf->y);
        HuSprGrpScaleSet(SingGrp[index], xf->scale, xf->scale);
    }
    if (mode != -1) {
        if (mode == 0) {
            HuSprGrpAttrSet(SingGrp[index], 4);
        } else {
            HuSprGrpAttrReset(SingGrp[index], 4);
        }
    }
}

void fn_1_6978(s16 index, s16 memberA, s16 memberB)
{
    HuSprGrpAttrSet(SingGrp[index], 4);
    if (memberA != -1) {
        HuSprAttrReset(SingGrp[index], memberA, 4);
    }
    if (memberB != -1) {
        HuSprAttrReset(SingGrp[index], memberB, 4);
    }
}

void fn_1_6A38(s16 index, s16 member, f32 x, f32 y, f32 scale, s16 src)
{
    fn_1_4BE8(SingGrp[index], member, SingGrp[src], x, y);
    if (member == -1) {
        HuSprGrpScaleSet(SingGrp[index], scale, scale);
    } else {
        HuSprScaleSet(SingGrp[index], member, scale, scale);
    }
}

void fn_1_6BDC(s16 index, s16 member)
{
    s16 grp;
    PosSlot *link;
    s16 i;

    grp = SingGrp[index];
    for (i = 0, link = lbl_1_bss_D70; i < 0x20; i++, link++) {
        if (link->used != 0 && link->key0 == grp && link->key1 == member) {
            link->used = 0;
        }
    }
}

void fn_1_6C78(void)
{
    PosSlot *link;
    s16 i;

    for (i = 0, link = lbl_1_bss_D70; i < 0x20; i++, link++) {
        link->used = 0;
    }
}

void fn_1_6CC0(s16 index, s16 prio)
{
    HUSPR_GROUP *grp = &HuSprGrpData[SingGrp[index]];
    s16 i;

    for (i = 0; i < grp->sprNum; i++) {
        HuSprPriSet(SingGrp[index], i, prio);
    }
}

void fn_1_6D64(s16 index, s16 memberNo, s16 bank)
{
    HuSprBankSet(SingGrp[index], memberNo, bank);
}

void fn_1_6DB0(s16 index, s16 time, s16 dur, Vec *start, Vec *via, Vec *end)
{
    Vec v;

    if (!end) {
        if (time <= 0) {
            memcpy(&v, start, sizeof(Vec));
        } else if (time >= dur) {
            memcpy(&v, via, sizeof(Vec));
        } else {
            v.x = SingEaseOut(start->x, via->x, time, dur);
            v.y = SingEaseOut(start->y, via->y, time, dur);
            v.z = SingEaseOut(start->z, via->z, time, dur);
        }
    } else {
        if (time <= 0) {
            memcpy(&v, start, sizeof(Vec));
        } else if (time >= dur) {
            memcpy(&v, end, sizeof(Vec));
        } else if (time <= dur / 2) {
            v.x = SingEaseOut(start->x, via->x, time, dur / 2);
            v.y = SingEaseOut(start->y, via->y, time, dur / 2);
            v.z = SingEaseOut(start->z, via->z, time, dur / 2);
        } else {
            v.x = SingEaseOut(via->x, end->x, time - dur / 2, dur / 2);
            v.y = SingEaseOut(via->y, end->y, time - dur / 2, dur / 2);
            v.z = SingEaseOut(via->z, end->z, time - dur / 2, dur / 2);
        }
    }
    HuSprGrpPosSet(SingGrp[index], v.x, v.y);
    HuSprGrpScaleSet(SingGrp[index], v.z, v.z);
}

void SingPageStatSet(s16 value)
{
    OMOBJ *obj = SingPageObj;

    obj->mtnId[0] = value;
}

s16 SingPageStatGet(void)
{
    OMOBJ *obj = SingPageObj;

    if (obj->work[0] >= 10) {
        return TRUE;
    }
    return FALSE;
}

void SingPageExec(OMOBJFUNC callback)
{
    OMOBJ *obj = SingPageObj;

    SingPageStatSet(0);
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = callback;
    while (obj->mtnId[0] == 0) {
        HuPrcVSleep();
    }
}

void fn_1_73C8(void)
{
    SingPageObj = omAddObjEx(SingObjMan, 0x1000, 2, 2, -1, NULL);
    lbl_1_bss_1C = omAddObjEx(SingObjMan, 0x1000, 2, 2, -1, NULL);
    lbl_1_bss_20 = omAddObjEx(SingObjMan, 0x1000, 2, 2, -1, (OMOBJFUNC)fn_1_67EC);
}

void fn_1_7478(s16 mode)
{
    s16 i;
    OMOBJ *obj = lbl_1_bss_C;

    if (mode == 0) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrReset(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        }
        for (i = 0; i < 8; i++) {
            Hu3DModelAttrSet(obj->mdlId[i + 3], 1);
            Hu3DMotionShiftSet(obj->mdlId[i + 3], obj->mtnId[i + 3], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        }
    }
    if (mode == 1) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrSet(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        }
        for (i = 0; i < 8; i++) {
            Hu3DModelAttrReset(obj->mdlId[i + 3], 1);
            Hu3DMotionShiftSet(obj->mdlId[i + 3], obj->mtnId[i + 3], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        }
        for (i = 0; i < 6; i++) {
            if (i != SingSelect.courseNo) {
                Hu3DModelAttrSet(obj->mdlId[i + 5], 1);
            } else {
                Hu3DModelAttrReset(obj->mdlId[i + 5], 1);
            }
        }
    }
}

void fn_1_774C(OMOBJ *obj)
{
    s16 i;

    for (i = 0; i < 3; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB80000 + i, HU_MEMNUM_OVL, 2));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
    }
    for (i = 0; i < 8; i++) {
        obj->mdlId[i + 3] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB80003 + i, HU_MEMNUM_OVL, 2));
        obj->mtnId[i + 3] = Hu3DMotionIDGet(obj->mdlId[i + 3]);
    }
    Hu3DModelShadowMapSet(obj->mdlId[1]);
    fn_1_7478(0);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

void fn_1_787C(s16 flag)
{
    OMOBJ *obj = lbl_1_bss_10;

    if (flag == 0) {
        Hu3DModelAttrSet(obj->mdlId[0], 1);
    } else {
        Hu3DModelAttrReset(obj->mdlId[0], 1);
    }
}

void fn_1_78E0(OMOBJ *obj)
{
    PathPair path = { { { 0.0f, 0.0f, 300.0f }, { -290.0f, 0.0f, 800.0f } } };

    SingModelMoveLineTurn(obj->mdlId[0], &path.v[0], &path.v[1], (f32) obj->work[0], 60.0f, 30.0f);
    if (++obj->work[0] > 90) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 10.0f, 0x40000001);
        obj->work[0] = 0;
        obj->work[1] = 1;
        obj->objFunc = NULL;
    }
}

void fn_1_79F0(void)
{
    OMOBJ *obj;

    obj = lbl_1_bss_10;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[1], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSpeedSet(obj->mdlId[0], 2.0f);
    obj->work[0] = 0;
    obj->objFunc = fn_1_78E0;
    while (obj->objFunc) {
        HuPrcVSleep();
    }
    HuPrcSleep(60);
}

void fn_1_7A9C(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(obj->mdlId[0])) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[obj->work[0]], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->objFunc = NULL;
    }
}

void fn_1_7B24(s16 motion, f32 time, u32 attr, s16 next)
{
    OMOBJ *obj = lbl_1_bss_10;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[motion], 0.0f, time, attr);
    if (next != -1) {
        obj->work[0] = next;
        obj->objFunc = (OMOBJFUNC)fn_1_7A9C;
    }
}

void fn_1_7BBC(s16 mode)
{
    if (mode == 1) {
        HuAudFXPlay(0x347);
    }
    if (mode == 2) {
        HuAudFXPlay(0x348);
    }
    if (mode == 3) {
        HuAudFXPlay(0x349);
    }
    fn_1_7B24(2, 10.0f, 0, 0);
}

void fn_1_7C78(OMOBJ *obj)
{
    s16 i;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB8000F, HU_MEMNUM_OVL, 2));
    for (i = 0; i < 4; i++) {
        obj->mtnId[i] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB80010 + i, HU_MEMNUM_OVL, 2));
    }
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelShadowSet(obj->mdlId[0]);
    if (SingEvtNo == 0) {
        Hu3DModelPosSet(obj->mdlId[0], 0.0f, 0.0f, 300.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
    } else {
        Hu3DModelPosSet(obj->mdlId[0], -290.0f, 0.0f, 800.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 30.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
        obj->work[1] = 1;
    }
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

void fn_1_7EAC(s16 show)
{
    Walker *w = NULL;
    s16 i = 0;

    for (w = lbl_1_bss_7C; i < 2; i++, w++) {
        if (show == 0) {
            Hu3DModelAttrSet(w->model, 1);
        } else {
            Hu3DModelAttrReset(w->model, 1);
        }
    }
}

void fn_1_7F2C(Walker *walker, s16 stateNum, HuVecF *center, float radius)
{
    HuVecF v;
    float ang;
    float r;

    switch (walker->state) {
        case 0:
            walker->state = 2;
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
            } else {
                Hu3DMotionShapeSet(walker->model, walker->mtnA);
                Hu3DModelAttrSet(walker->model, HU3D_MOTATTR_SHAPE_LOOP);
            }
            break;
        case 1:
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
        case 2:
            SingModelMoveLineTurn(walker->model, &walker->pathA, &walker->pathB, walker->subState, walker->timer, 30.0f);
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
        case 3:
            ang = SingLerp(walker->motStart, walker->motEnd, walker->subState, walker->timer);
            Hu3DModelRotSet(walker->model, 0.0f, ang, 0.0f);
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
    }
}

void fn_1_8454(OMOBJ *obj)
{
    s16 i;
    Walker *walker;

    for (i = 0; i < 2; i++) {
        walker = &lbl_1_bss_7C[i];
        fn_1_7F2C(walker, 2, &lbl_1_data_650[i], 150.0f);
    }
}

void fn_1_84D8(OMOBJ *obj)
{
    s16 i;
    Walker *walker;
    float val;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB80014, HU_MEMNUM_OVL, 2));
    obj->mtnId[0] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB80017, HU_MEMNUM_OVL, 2));
    obj->mtnId[1] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB80018, HU_MEMNUM_OVL, 2));
    for (i = 0, walker = lbl_1_bss_7C; i < 2; i++, walker++) {
        walker->model = Hu3DModelCreate(HuDataSelHeapReadNum(0xB80014, HU_MEMNUM_OVL, 2));
        walker->mtnA = obj->mtnId[0];
        walker->mtnB = obj->mtnId[1];
        val = 1.0f + 0.2f * frandf();
        Hu3DModelPosSet(walker->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(walker->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(walker->model, val, val, val);
        Hu3DModelAttrSet(walker->model, 1);
        Hu3DMotionShapeSet(walker->model, walker->mtnA);
        Hu3DModelAttrSet(walker->model, HU3D_MOTATTR_SHAPE_LOOP);
        Hu3DModelShadowSet(walker->model);
    }
    for (i = 0; i < 2; i++) {
        walker = &lbl_1_bss_7C[i];
        val = 360.0f * frandf();
        Hu3DModelPosSetV(walker->model, &lbl_1_data_650[i]);
        Hu3DModelRotSet(walker->model, 0.0f, val, 0.0f);
        Hu3DModelAttrReset(walker->model, 1);
        Hu3DMotionShapeSet(walker->model, walker->mtnB);
        Hu3DModelAttrSet(walker->model, HU3D_MOTATTR_SHAPE_LOOP);
    }
    Hu3DModelAttrSet(obj->mdlId[0], 1);
    obj->objFunc = fn_1_8454;
    omSetStatBit(obj, 0x100);
}

void SingBgHide(s16 show)
{
    HU3D_MODEL *model = NULL;
    s16 *hook = NULL;
    s32 unused = 0;

    if (show == 0) {
        Hu3DModelAttrSet(lbl_1_bss_70[0], 1);
        Hu3DModelAttrSet(lbl_1_bss_70[1], 1);
        lbl_1_bss_74 = 0;
    } else {
        HuAudFXPlay(0x38C);
        HuAudFXPlay(0x38D);
        Hu3DModelAttrReset(lbl_1_bss_70[0], 1);
        Hu3DModelAttrReset(lbl_1_bss_70[1], 1);
        model = &Hu3DData[lbl_1_bss_70[0]];
        hook = model->hookData;
        hook[0x2C] = 1;
        lbl_1_bss_74 = 1;
        HuPrcVSleep();
        fn_1_7478(1);
        fn_1_787C(0);
        fn_1_7EAC(0);
        HuPrcSleep(300);
    }
}

void fn_1_88E0(HU3D_MODEL *model, FxWork *p)
{
    FxEnt *ent;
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
            v = SingEaseOut(0.0f, 450.0f, ent->time, ent->dur);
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
            Hu3DModelAttrSet(lbl_1_bss_70[1], 1);
        }
    }
    if (p->state == 3) {
        v = SingLerp(255.0f, 0.0f, p->time, p->dur);
        for (i = 0, ent = p->ent; i < p->cnt; i++, ent++) {
            ent->color[3] = (u8)v;
        }
        if (++p->time > p->dur) {
            p->state = 4;
            p->time = 0;
            p->dur = 60;
            Hu3DModelAttrSet(lbl_1_bss_70[0], 1);
        }
    }
}

void fn_1_8DC4(void)
{
    if (lbl_1_bss_78 && lbl_1_bss_74 == 0) {
        Hu3DFbCopyExec(0, 0, 0x280, 0x1E0, 4, 1, lbl_1_bss_78);
    }
}

void fn_1_8E30(HU3D_MODEL *model, Mtx *mtx)
{
    Mtx pos;
    Mtx44 proj;

    if (lbl_1_bss_78) {
        C_MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 10.0f);
        GXSetProjection(proj, GX_ORTHOGRAPHIC);
        Hu3DTexLoad(lbl_1_bss_78, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE, GX_TEXMAP0);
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

void fn_1_91E4(void)
{
    ANIMDATA *anim;
    s16 m;

    fn_1_30794(3);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80045, HU_MEMNUM_OVL, 2));
    m = SingParticleCreate(anim, 0x51, (HU3D_PARTICLE_HOOK)fn_1_88E0, 1);
    Hu3DModelAttrSet(m, 1);
    Hu3DModelLayerSet(m, 6);
    lbl_1_bss_70[0] = m;
    lbl_1_bss_78 = HuMemDirectMallocNum(0, GXGetTexBufferSize(320, 240, 4, 0, 0), HU_MEMNUM_OVL);
    Hu3DLayerHookSet(4, (HU3D_LAYER_HOOK)fn_1_8DC4);
    m = Hu3DHookFuncCreate(fn_1_8E30);
    Hu3DModelAttrSet(m, 1);
    Hu3DModelLayerSet(m, 5);
    lbl_1_bss_70[1] = m;
    lbl_1_bss_74 = 0;
}

#include "game/frand.h"

s32 lbl_1_data_668 = -1;
s32 lbl_1_data_66C = -1;

/* Plays the passing sound twice per motion loop and pans it across the screen. */

void SingPassSeMain(OMOBJ *obj)
{
    f32 time;
    s16 pan;

    time = Hu3DMotionTimeGet(lbl_1_bss_C->mdlId[2]);
    if (time >= 100.0f && obj->work[0] == 0) {
        obj->work[0] = 1;
        obj->work[2] = 0;
        lbl_1_data_668 = HuAudFXPlay(0x390);
    }
    if (time >= 2100.0f && obj->work[1] == 0) {
        obj->work[1] = 1;
        obj->work[3] = 0;
        lbl_1_data_66C = HuAudFXPlay(0x390);
    }
    if (obj->work[0] == 1) {
        pan = SingLerp(40.0f, 88.0f, obj->work[2]++, 360.0f);
        if (lbl_1_data_668 != -1 && obj->work[2] <= 360) {
            HuAudFXPanning(lbl_1_data_668, pan);
        } else {
            obj->work[2] = 500;
        }
    }
    if (obj->work[1] == 1) {
        pan = SingLerp(40.0f, 88.0f, obj->work[3]++, 360.0f);
        if (lbl_1_data_66C != -1 && obj->work[3] <= 360) {
            HuAudFXPanning(lbl_1_data_66C, pan);
        } else {
            obj->work[3] = 500;
        }
    }
    if (time <= 10.0f) {
        obj->work[0] = 0;
        obj->work[1] = 0;
    }
}

void SingPassSeSet(s16 start)
{
    OMOBJ *obj = SingPassSeObj;

    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    if (start == 0) {
        obj->objFunc = NULL;
    } else {
        obj->objFunc = SingPassSeMain;
    }
}

void fn_1_95CC(void) {}

void SingMenuProc(void)
{
    s16 result;
    OMOVLHIS *his;

    result = SingMenuMain();
    if (SingAmbientSe[0] != -1) {
        HuAudFXStop(SingAmbientSe[0]);
        SingAmbientSe[0] = -1;
    }
    HuAudSStreamAllFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    SingBoardStart();
    switch (result) {
        case 0:
            omOvlReturnEx(1, 1);
            break;
        case 1:
        case 2:
            _ClearFlag(0x1000F);
            do {
                HuPrcVSleep();
            } while ((s8)SingBoardReadF == 0);
            his = omOvlHisGet(0);
            omOvlHisChg(0, SingBoardOvlTbl[GwSystem.boardNo], his->evtno, his->stat);
            omOvlGotoEx(SingBoardOvlTbl[GwSystem.boardNo], 1, 0, 0);
            break;
    }
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

static inline s16 PlayerBonusGet(int player)
{
    return GwPlayer[player].mgCoinBonus;
}

void ObjectSetup(void)
{
    OMOVLHIS *his;

    SingObjMan = omInitObjMan(32, 8192);
    fn_1_4174();
    if (SingEvtNo == 1 && SingSelect.mode == 0 && SingSelect.courseNo == 5) {
        GwPlayerConf[0].charNo = SingRecord[SingSelect.recNo].charNo;
        if (PlayerBonusGet(0) == 1) {
            his = omOvlHisGet(0);
            omOvlHisChg(0, 0x68, 2, 0);
            omOvlCallEx(4, 1, 0, 0);
            return;
        }
    }
    if (SingEvtNo == 2) {
        GWSaveFlagSet(0x32);
        if (!_CheckFlag(0x10010)) {
            GwPlayer[0].mgCoinBonus = 1;
        }
        if (!_CheckFlag(0x10010)) {
            GwPlayer[1].mgCoinBonus = 0;
        }
        SingEvtNo = 1;
    }
    SingDataFree();
    SingCameraInit();
    SingLightInit();
    SingShadowInit();
    SingSprInit();
    SingMesWinInit(10);
    fn_1_73C8();
    fn_1_91E4();
    lbl_1_bss_C = omAddObjEx(SingObjMan, 0x1000, 16, 16, -1, fn_1_774C);
    lbl_1_bss_10 = omAddObjEx(SingObjMan, 0x1000, 16, 16, -1, fn_1_7C78);
    lbl_1_bss_14 = omAddObjEx(SingObjMan, 0x1000, 16, 16, -1, fn_1_84D8);
    SingPassSeObj = omAddObjEx(SingObjMan, 0x1000, 0, 0, -1, NULL);
    HuPrcChildCreate(SingMenuProc, 0x4000, 0x3000, 0, SingObjMan);
    fn_1_2C15C();
    fn_1_22A4();
    SingFadeSprInit();
}

void SingInit(void)
{
    OSReport("# --------------------------------------------------\n");
    OSReport("# MARIO PARTY 7 :: MP7-D-103 SINGLE MODE\n");
    OSReport("# --------------------------------------------------\n");
    SingEvtNo = omovlevtno;
    SingEvtStat = omovlstat;
    _ClearFlag(0x1000F);
    _ClearFlag(0x10023);
    ObjectSetup();
}

extern const VoidFunc _ctors[];

int _prolog(void)
{
    const VoidFunc *ctors = _ctors;

    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    OSReport("# --------------------------------------------------\n");
    OSReport("# MARIO PARTY 7 :: MP7-D-103 SINGLE MODE\n");
    OSReport("# --------------------------------------------------\n");
    SingEvtNo = omovlevtno;
    SingEvtStat = omovlstat;
    _ClearFlag(0x1000F);
    _ClearFlag(0x10023);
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

/* Sprite group, models, motions and message windows of the ending. */
s16 lbl_1_data_6D0 = -1;
s16 lbl_1_data_6D2 = -1;
s16 lbl_1_data_6D4 = -1;
s16 lbl_1_data_6D6[4] = { -1, -1, -1, -1 };
s16 lbl_1_data_6DE[4] = { -1, -1, -1, -1 };
s16 lbl_1_data_6E6[2] = { -1, -1 };

/* Creates the full-screen fade sprites. */

void SingFadeSprInit(void)
{
    s16 grp;
    s16 spr;
    s16 i;

    grp = lbl_1_data_6D0 = HuSprGrpCreate(10);
    spr = HuSprCreate(SingAnim[61], 6900, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprPosSet(grp, 0, 288.0f, 240.0f);
    HuSprScaleSet(grp, 0, 50.0f, 50.0f);
    HuSprTPLvlSet(grp, 0, 1.0f);
    HuSprDrawNoSet(grp, 0, 64);
    spr = HuSprCreate(SingAnim[59], 6900, 0);
    HuSprGrpMemberSet(grp, 1, spr);
    spr = HuSprCreate(SingAnim[51], 6900, 0);
    HuSprGrpMemberSet(grp, 2, spr);
    spr = HuSprCreate(SingAnim[51], 6900, 0);
    HuSprGrpMemberSet(grp, 3, spr);
    spr = HuSprCreate(SingAnim[51], 6900, 0);
    HuSprGrpMemberSet(grp, 4, spr);
    spr = HuSprCreate(SingAnim[51], 6900, 0);
    HuSprGrpMemberSet(grp, 5, spr);
    for (i = 0; i < 5; i++) {
        HuSprPosSet(grp, i + 1, 288.0f, 240.0f);
        HuSprScaleSet(grp, i + 1, 0.0f, 0.0f);
        HuSprTPLvlSet(grp, i + 1, 1.0f);
        HuSprColorSet(grp, i + 1, 0, 0, 0);
    }
    for (i = 1; i < 5; i++) {
        HuSprScaleSet(grp, i + 1, 50.0f, 50.0f);
    }
    HuSprGrpAttrSet(grp, HUSPR_ATTR_DISPOFF);
}

void fn_1_A238(s16 mode)
{
    s16 i = 0;
    s16 time = 30;
    f32 scale;

    if (mode == 0) {
        HuAudFXPlay(0x3AA);
        for (i = 0; i <= time; i++) {
            HuPrcVSleep();
            scale = SingEaseIn(2.0f, 0.0f, i, time);
            HuSprScaleSet(lbl_1_data_6D0, 1, scale, scale);
            scale = 64.0f * scale;
            HuSprPosSet(lbl_1_data_6D0, 1, 288.0f, 240.0f);
            HuSprPosSet(lbl_1_data_6D0, 2, 688.0f + scale, 240.0f);
            HuSprPosSet(lbl_1_data_6D0, 3, -112.0f - scale, 240.0f);
            HuSprPosSet(lbl_1_data_6D0, 4, 288.0f, 640.0f + scale);
            HuSprPosSet(lbl_1_data_6D0, 5, 288.0f, -160.0f - scale);
        }
    } else {
        HuSprPosSet(lbl_1_data_6D0, 2, 288.0f, 240.0f);
        HuSprAttrReset(lbl_1_data_6D0, 1, 4);
        HuSprAttrReset(lbl_1_data_6D0, 2, 4);
        HuSprAttrReset(lbl_1_data_6D0, 3, 4);
        HuSprAttrReset(lbl_1_data_6D0, 4, 4);
        HuSprAttrReset(lbl_1_data_6D0, 5, 4);
        HuAudFXPlay(0x3A9);
        for (i = 0; i <= time; i++) {
            HuPrcVSleep();
            scale = SingEaseOut(0.0f, 2.0f, i, time);
            HuSprScaleSet(lbl_1_data_6D0, 1, scale, scale);
            scale = 64.0f * scale;
            HuSprPosSet(lbl_1_data_6D0, 1, 288.0f, 240.0f);
            HuSprPosSet(lbl_1_data_6D0, 2, 688.0f + scale, 240.0f);
            HuSprPosSet(lbl_1_data_6D0, 3, -112.0f - scale, 240.0f);
            HuSprPosSet(lbl_1_data_6D0, 4, 288.0f, 640.0f + scale);
            HuSprPosSet(lbl_1_data_6D0, 5, 288.0f, -160.0f - scale);
        }
    }
}

/* Leaves the menu scene for the ending: loads the two event models and the two message windows. */
void SingEndingInit(void)
{
    s16 win;
    s16 i;
    HUWIN *winP;

    HuPrcSleep(60);
    HuPrcSleep(10);
    HuAudSStreamAllFadeOut(1000);
    if (SingAmbientSe[0] != -1) {
        HuAudFXStop(SingAmbientSe[0]);
        SingAmbientSe[0] = -1;
    }
    SingPassSeSet(0);
    WipeCreate(WIPE_MODE_IN + 1, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuPrcSleep(10);
    Hu3DZClearLayerSet(2);
    lbl_1_data_6D2 = Hu3DModelCreate(HuDataSelHeapReadNum(0xB80019, HU_MEMNUM_OVL, 2));
    lbl_1_data_6D6[0] = Hu3DJointMotion(lbl_1_data_6D2, HuDataSelHeapReadNum(0xB8001A, HU_MEMNUM_OVL, 2));
    lbl_1_data_6D6[1] = Hu3DJointMotion(lbl_1_data_6D2, HuDataSelHeapReadNum(0xB8001C, HU_MEMNUM_OVL, 2));
    lbl_1_data_6D6[2] = Hu3DJointMotion(lbl_1_data_6D2, HuDataSelHeapReadNum(0xB8001B, HU_MEMNUM_OVL, 2));
    Hu3DModelPosSet(lbl_1_data_6D2, 0.0f, -175.0f, 0.0f);
    Hu3DModelScaleSet(lbl_1_data_6D2, 3.0f, 3.0f, 3.0f);
    Hu3DMotionShiftSet(lbl_1_data_6D2, lbl_1_data_6D6[0], 0.0f, 0.0f, 0x40000001);
    lbl_1_data_6D4 = Hu3DModelCreate(HuDataSelHeapReadNum(0xB8001D, HU_MEMNUM_OVL, 2));
    lbl_1_data_6DE[0] = Hu3DJointMotion(lbl_1_data_6D4, HuDataSelHeapReadNum(0xB8001E, HU_MEMNUM_OVL, 2));
    lbl_1_data_6DE[1] = Hu3DJointMotion(lbl_1_data_6D4, HuDataSelHeapReadNum(0xB8001F, HU_MEMNUM_OVL, 2));
    Hu3DModelScaleSet(lbl_1_data_6D4, 1.0f, 1.0f, 1.0f);
    Hu3DMotionShiftSet(lbl_1_data_6D4, lbl_1_data_6DE[0], 0.0f, 0.0f, 0x40000002);
    Hu3DModelLayerSet(lbl_1_data_6D2, 6);
    Hu3DModelAttrSet(lbl_1_data_6D2, 1);
    Hu3DModelLayerSet(lbl_1_data_6D4, 6);
    Hu3DModelAttrSet(lbl_1_data_6D4, 1);
    HuSprColorSet(lbl_1_data_6D0, 0, 0, 0, 0);
    HuSprAttrReset(lbl_1_data_6D0, 0, 4);
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            win = lbl_1_data_6E6[0] = HuWinExCreateFrame(108.0f, 75.0f, 360, 300, -1, 0);
        } else {
            win = lbl_1_data_6E6[1] = HuWinExCreateFrame(108.0f, 400.0f, 360, 32, -1, 0);
            HuWinAttrSet(win, HUWIN_ATTR_ALIGN_CENTER);
        }
        HuWinHomeClear(win);
        HuWinDispOff(win);
        HuWinPriSet(win, 0);
        HuWinBGTPLvlSet(win, 0.0f);
        winP = &winData[win];
        winP->mesRectX = 0;
        winP->mesRectY = 0;
    }
    HuPrcSleep(10);
    HuAudBGMPlay(0x21);
    HuAudFXPlay(0x3A5);
    WipeCreate(WIPE_MODE_IN, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuPrcSleep(10);
}

/* Ending scene: the letter opens, waits for A, then the second model plays its motions. */

void SingEndingMain(void)
{
    RankRec *rec;
    s16 i;

    HuPrcSleep(10);
    SingPassSeSet(0);
    HuAudSStreamAllFadeOut(1000);
    HuPrcSleep(30);
    rec = &SingRecord[SingSelect.recNo];
    rec->playNum[SingSelect.courseNo]++;
    for (i = 0; i < 6; i++) {
        if (rec->bestTurn[i] <= 0) {
            rec->bestTurn[i] = 0;
        }
        if (rec->bestTurn[i] >= 99) {
            rec->bestTurn[i] = 99;
        }
        if (rec->playNum[i] <= 0) {
            rec->playNum[i] = 0;
        }
        if (rec->playNum[i] >= 99) {
            rec->playNum[i] = 99;
        }
    }
    GWBankStarAdd(SingSelect.starNum);
    SingMesWinClose();
    SingHelpWinClose();
    SingRecordUpdate();
    SingRecordStore();
    SLSaveMode(-1);
    SingSelect.starNum = 0;
    HuPrcSleep(30);
    WipeCreate(2, 0, 5);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuPrcSleep(10);
    Hu3DLayerHookReset(2);
    if (lbl_1_data_6D4 != -1) {
        Hu3DModelKill(lbl_1_data_6D2);
        Hu3DMotionKill(lbl_1_data_6D6[0]);
        Hu3DMotionKill(lbl_1_data_6D6[1]);
        Hu3DMotionKill(lbl_1_data_6D6[2]);
        lbl_1_data_6D2 = -1;
        lbl_1_data_6D6[0] = -1;
        lbl_1_data_6D6[1] = -1;
        lbl_1_data_6D6[2] = -1;
    }
    if (lbl_1_data_6D4 != -1) {
        Hu3DModelKill(lbl_1_data_6D4);
        Hu3DMotionKill(lbl_1_data_6DE[0]);
        Hu3DMotionKill(lbl_1_data_6DE[1]);
        lbl_1_data_6D4 = -1;
        lbl_1_data_6DE[0] = -1;
        lbl_1_data_6DE[1] = -1;
    }
    HuWinKill(lbl_1_data_6E6[0]);
    HuWinKill(lbl_1_data_6E6[1]);
    lbl_1_data_6E6[0] = -1;
    lbl_1_data_6E6[1] = -1;
    HuSprGrpAttrSet(lbl_1_data_6D0, 4);
    HuPrcSleep(10);
    HuAudBGMPlay(5);
    if (SingAmbientSe[0] == -1) {
        SingAmbientSe[0] = HuAudFXPlay(0x391);
    }
    SingPassSeSet(1);
    WipeCreate(1, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuPrcSleep(10);
}

void SingEndingExec(void)
{
    SingEndingInit();
    HuSprColorSet(lbl_1_data_6D0, 0, 0, 0, 0);
    HuAudFXPlay(0x3A6);
    Hu3DModelAttrReset(lbl_1_data_6D4, 1);
    Hu3DMotionShiftSet(lbl_1_data_6D4, lbl_1_data_6DE[0], 0.0f, 0.0f, 0);
    Hu3DMotionShiftSpeedSet(lbl_1_data_6D4, 1.3f);
    HuPrcSleep(30);
    do {
        HuPrcVSleep();
    } while (!Hu3DMotionEndCheck(lbl_1_data_6D4));
    HuAudFXPlay(0x3A7);
    HuPrcSleep(30);
    HuWinDispOn(lbl_1_data_6E6[0]);
    HuWinDispOn(lbl_1_data_6E6[1]);
    HuWinMesSet(lbl_1_data_6E6[0], 0x80099);
    HuWinMesSpeedSet(lbl_1_data_6E6[0], 0);
    HuPrcSleep(180);
    HuWinMesSet(lbl_1_data_6E6[1], 0x20002);
    HuWinMesSpeedSet(lbl_1_data_6E6[1], 0);
    do {
        HuPrcVSleep();
    } while (!(HuPadBtnDown[0] & PAD_BUTTON_A));
    HuAudFXPlay(0x3A8);
    HuWinHomeClear(lbl_1_data_6E6[0]);
    HuWinDispOff(lbl_1_data_6E6[0]);
    HuWinHomeClear(lbl_1_data_6E6[1]);
    HuWinDispOff(lbl_1_data_6E6[1]);
    Hu3DMotionShiftSet(lbl_1_data_6D4, lbl_1_data_6DE[1], 0.0f, 0.0f, 0);
    HuPrcSleep(60);
    Hu3DModelAttrSet(lbl_1_data_6D4, 1);
    HuSprColorSet(lbl_1_data_6D0, 0, 0xFF, 0, 0);
    Hu3DModelAttrReset(lbl_1_data_6D2, 1);
    fn_1_A238(1);
    HuAudFXPlay(0x34F);
    Hu3DMotionShiftSet(lbl_1_data_6D2, lbl_1_data_6D6[1], 0.0f, 10.0f, 0);
    HuPrcSleep(15);
    do {
        HuPrcVSleep();
    } while (!Hu3DMotionEndCheck(lbl_1_data_6D2));
    Hu3DMotionShiftSet(lbl_1_data_6D2, lbl_1_data_6D6[2], 0.0f, 10.0f, 0);
    HuPrcSleep(20);
    HuAudFXPlay(0x34D);
    do {
        HuPrcVSleep();
    } while (!Hu3DMotionEndCheck(lbl_1_data_6D2));
    Hu3DMotionShiftSet(lbl_1_data_6D2, lbl_1_data_6D6[2], 0.0f, 10.0f, 0);
    HuPrcSleep(15);
    do {
        HuPrcVSleep();
    } while (!Hu3DMotionEndCheck(lbl_1_data_6D2));
    Hu3DMotionShiftSet(lbl_1_data_6D2, lbl_1_data_6D6[2], 0.0f, 10.0f, 0);
    HuPrcSleep(30);
    fn_1_A238(0);
    Hu3DModelAttrSet(lbl_1_data_6D2, 1);
    SingEndingMain();
}

/* Sprite group positions (x, y, scale) of the character pages. */
HuVecF lbl_1_data_6EC[27] = {
    { 176.0f, 200.0f, 0.85f },
    { 288.0f, 200.0f, 0.85f },
    { 400.0f, 200.0f, 0.85f },
    { 708.0f, 200.0f, 0.85f },
    { 288.0f, 200.0f, 0.85f },
    { 280.0f, 185.0f, 0.85f },
    { 392.0f, 185.0f, 0.85f },
    { 504.0f, 185.0f, 0.85f },
    { 280.0f, 287.0f, 0.85f },
    { 392.0f, 287.0f, 0.85f },
    { 504.0f, 287.0f, 0.85f },
    { 708.0f, 236.0f, 0.85f },
    { 392.0f, 236.0f, 0.85f },
    { 162.0f, 122.0f, 0.65f },
    { 246.0f, 122.0f, 0.65f },
    { 330.0f, 122.0f, 0.65f },
    { 414.0f, 122.0f, 0.65f },
    { 162.0f, 200.0f, 0.65f },
    { 246.0f, 200.0f, 0.65f },
    { 330.0f, 200.0f, 0.65f },
    { 414.0f, 200.0f, 0.65f },
    { 162.0f, 278.0f, 0.65f },
    { 246.0f, 278.0f, 0.65f },
    { 330.0f, 278.0f, 0.65f },
    { 414.0f, 278.0f, 0.65f },
    { 708.0f, 200.0f, 0.65f },
    { 288.0f, 200.0f, 0.65f },
};

void fn_1_B46C(OMOBJ *obj, s16 index, s16 b, s16 c, s16 d, s16 e)
{
    s16 time = obj->work[0];
    s16 dur = 30;
    s16 base = 0;

    if (b) {
        dur = 20;
        base = obj->work[2];
    }
    if (e == -1) {
        fn_1_6DB0(index, time - base * 5, dur, &lbl_1_data_6EC[c], &lbl_1_data_6EC[d], NULL);
    } else {
        fn_1_6DB0(index, time - base * 5, dur, &lbl_1_data_6EC[c], &lbl_1_data_6EC[d],
                  &lbl_1_data_6EC[e]);
    }
}

s16 fn_1_C2A8(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        for (i = 0; i < 3; i++) {
            fn_1_6CC0(i + 0, i * 10 + 0x50);
        }
        fn_1_6CC0(SingSelect.mode + 0, 0x46);
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 3; i++) {
                fn_1_688C(i + 0, NULL, 1);
            }
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 3; i++) {
            fn_1_B46C(obj, i + 0, 0, 3, 4, i);
        }
    }
    if (mode == 1 || mode == 3) {
        for (i = 0; i < 3; i++) {
            fn_1_B46C(obj, i + 0, 0, i, 4, 3);
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 1 || mode == 3) {
            for (i = 0; i < 3; i++) {
                fn_1_688C(i + 0, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

void fn_1_C5E8(OMOBJ *obj)
{
    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if ((SingSelect.mode -= 1) <= -1) {
                SingSelect.mode += 3;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if ((SingSelect.mode += 1) >= 3) {
                SingSelect.mode -= 3;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        }
    }
    fn_1_56D8(0xC, -1, 288.0f, 200.0f, 198.0f, 0.0f);
    if (obj->work[1] == 1) {
        fn_1_59A4();
    }
    {
        s16 grp;

        grp = 25;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrReset(SingGrp[grp], 1, 4);
    }
}

void fn_1_CB24(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    lbl_1_bss_134 = 1.5f;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_138[i] = 1.5f;
    }
    obj->objFunc = fn_1_C5E8;
    script = SingPageObj;
    script->mtnId[0] = 1;
}

void fn_1_CBB8(OMOBJ *obj)
{
    s16 i;
    s16 grp;
    OMOBJ *script;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_148[i] = 0;
        HuSprAttrSet(SingGrp[23], i, 4);
    }
    grp = 25;
    HuSprAttrSet(SingGrp[grp], 0, 4);
    HuSprAttrSet(SingGrp[grp], 1, 4);
    obj->objFunc = NULL;
    script = SingPageObj;
    script->mtnId[0] = 1;
}

void fn_1_CCB0(OMOBJ *obj)
{
    OMOBJ *script;

    if (obj->work[0] == 0) {
        SingSelect.mode = 0;
    }
    if (fn_1_C2A8(obj, 0)) {
        obj->objFunc = NULL;
        script = SingPageObj;
        script->mtnId[0] = 1;
    }
}

void fn_1_CD34(OMOBJ *obj)
{
    s16 grp;
    OMOBJ *script;

    if (obj->work[0] == 0) {
        grp = 25;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
    }
    if (fn_1_C2A8(obj, 1)) {
        obj->objFunc = NULL;
        script = SingPageObj;
        script->mtnId[0] = 1;
    }
}

void fn_1_CDFC(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_C2A8(obj, 2)) {
        obj->objFunc = NULL;
        script = SingPageObj;
        script->mtnId[0] = 1;
    }
}

void fn_1_CE64(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_C2A8(obj, 3)) {
        obj->objFunc = NULL;
        script = SingPageObj;
        script->mtnId[0] = 1;
    }
}

s16 fn_1_CECC(OMOBJ *obj, s16 mode)
{
    if (obj->work[0] == 0 && (mode == 1 || mode == 2)) {
        return 1;
    }
    if (mode == 0) {
        fn_1_282D8(1, obj->work[0], 30);
    }
    if (mode == 3) {
        fn_1_282D8(0, obj->work[0], 30);
    }
    if (++obj->work[0] > 35) {
        return 1;
    }
    return 0;
}

void fn_1_CF8C(OMOBJ *obj)
{
    s16 grp;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            SingSelect.recNo -= 2;
            if (SingSelect.recNo <= -1) {
                SingSelect.recNo += 8;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            SingSelect.recNo += 2;
            if (SingSelect.recNo >= 8) {
                SingSelect.recNo -= 8;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if (--SingSelect.recNo <= -1) {
                SingSelect.recNo += 8;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if (++SingSelect.recNo >= 8) {
                SingSelect.recNo -= 8;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        }
    }
    grp = 27;
    HuSprAttrSet(SingGrp[grp], 0, 4);
    HuSprAttrSet(SingGrp[grp], 1, 4);
    HuSprAttrSet(SingGrp[grp], 2, 4);
    HuSprAttrReset(SingGrp[grp], 1, 4);
    HuSprAttrReset(SingGrp[grp], 2, 4);
    HuSprPosSet(SingGrp[grp], 2, (-90.0f), -24.0f);
}

void fn_1_D284(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = fn_1_CF8C;
    script = SingPageObj;
    script->mtnId[0] = 1;
}

void fn_1_D2BC(OMOBJ *obj)
{
    s16 grp;

    grp = 27;
    HuSprAttrSet(SingGrp[grp], 0, 4);
    HuSprAttrSet(SingGrp[grp], 1, 4);
    HuSprAttrSet(SingGrp[grp], 2, 4);
    HuSprPosSet(SingGrp[grp], 2, -90.0f, -24.0f);
    obj->objFunc = NULL;
    SingPageStatSet(1);
}

void fn_1_D3BC(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        s16 grp;
        s16 grp1;

        SingSelect.recNo = 0;
        grp = 27;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrSet(SingGrp[grp], 2, 4);
        HuSprPosSet(SingGrp[grp], 2, (-90.0f), -24.0f);
        grp1 = 28;
        HuSprAttrSet(SingGrp[grp1], 0, 4);
        HuSprAttrSet(SingGrp[grp1], 1, 4);
        HuSprAttrSet(SingGrp[grp1], 2, 4);
        HuSprPosSet(SingGrp[grp1], 2, (-90.0f), -24.0f);
    }
    if (fn_1_CECC(obj, 0)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_D5C4(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        s16 grp;

        grp = 27;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrSet(SingGrp[grp], 2, 4);
        HuSprAttrReset(SingGrp[grp], 0, 4);
        HuSprAttrReset(SingGrp[grp], 2, 4);
        HuSprPosSet(SingGrp[grp], 2, (-90.0f), -24.0f);
    }
    if (fn_1_CECC(obj, 1)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_D760(OMOBJ *obj)
{
    if (fn_1_CECC(obj, 2)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_D7DC(OMOBJ *obj)
{
    if (fn_1_CECC(obj, 3)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

s16 fn_1_D880(OMOBJ *obj, s16 mode)
{
    if (obj->work[0] == 0 && (mode == 0 || mode == 3)) {
        return 1;
    }
    if (mode == 2) {
        fn_1_282D8(1, obj->work[0], 30);
    }
    if (mode == 1) {
        fn_1_282D8(0, obj->work[0], 30);
    }
    if (++obj->work[0] > 35) {
        return 1;
    }
    return 0;
}

void fn_1_D940(OMOBJ *obj)
{
    s16 grp;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[1] & PAD_BUTTON_UP) {
            do {
                SingSelect.recNo2 -= 2;
                if (SingSelect.recNo2 <= -1) {
                    SingSelect.recNo2 += 8;
                }
            } while (SingSelect.recNo2 == SingSelect.recNo);
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[1] & PAD_BUTTON_DOWN) {
            do {
                SingSelect.recNo2 += 2;
                if (SingSelect.recNo2 >= 8) {
                    SingSelect.recNo2 -= 8;
                }
            } while (SingSelect.recNo2 == SingSelect.recNo);
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[1] & PAD_BUTTON_LEFT) {
            do {
                if (--SingSelect.recNo2 <= -1) {
                    SingSelect.recNo2 += 8;
                }
            } while (SingSelect.recNo2 == SingSelect.recNo);
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[1] & PAD_BUTTON_RIGHT) {
            do {
                if (++SingSelect.recNo2 >= 8) {
                    SingSelect.recNo2 -= 8;
                }
            } while (SingSelect.recNo2 == SingSelect.recNo);
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        }
    }
    grp = 28;
    HuSprAttrSet(SingGrp[grp], 0, 4);
    HuSprAttrSet(SingGrp[grp], 1, 4);
    HuSprAttrSet(SingGrp[grp], 2, 4);
    HuSprAttrReset(SingGrp[grp], 1, 4);
    HuSprAttrReset(SingGrp[grp], 2, 4);
    HuSprPosSet(SingGrp[grp], 2, -90.0f, -24.0f);
}

void fn_1_DCD8(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = fn_1_D940;
    script = SingPageObj;
    script->mtnId[0] = 1;
}

void fn_1_DD10(OMOBJ *obj)
{
    s16 grp;

    grp = 28;
    HuSprAttrSet(SingGrp[grp], 0, 4);
    HuSprAttrSet(SingGrp[grp], 1, 4);
    HuSprAttrSet(SingGrp[grp], 2, 4);
    HuSprPosSet(SingGrp[grp], 2, -90.0f, -24.0f);
    obj->objFunc = NULL;
    SingPageStatSet(1);
}

void fn_1_DE10(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        s16 i;

        for (i = 0; i < 8; i++) {
            if (i != SingSelect.recNo) {
                break;
            }
        }
        SingSelect.recNo2 = i;
    }
    if (fn_1_D880(obj, 0)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_DEE4(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        s16 grp;

        grp = 28;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrSet(SingGrp[grp], 2, 4);
        HuSprAttrReset(SingGrp[grp], 0, 4);
        HuSprAttrReset(SingGrp[grp], 2, 4);
        HuSprPosSet(SingGrp[grp], 2, -90.0f, -24.0f);
    }
    if (fn_1_D880(obj, 1)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_E08C(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        s16 grp;
        s16 grp1;

        grp = 27;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrSet(SingGrp[grp], 2, 4);
        HuSprAttrReset(SingGrp[grp], 0, 4);
        HuSprAttrReset(SingGrp[grp], 2, 4);
        HuSprPosSet(SingGrp[grp], 2, (-90.0f), -24.0f);
        grp1 = 28;
        HuSprAttrSet(SingGrp[grp1], 0, 4);
        HuSprAttrSet(SingGrp[grp1], 1, 4);
        HuSprAttrSet(SingGrp[grp1], 2, 4);
        HuSprAttrReset(SingGrp[grp1], 0, 4);
        HuSprAttrReset(SingGrp[grp1], 2, 4);
        HuSprPosSet(SingGrp[grp1], 2, (-90.0f), -24.0f);
    }
    if (fn_1_D880(obj, 2)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_E314(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_D880(obj, 0)) {
        obj->objFunc = NULL;
        script = SingPageObj;
        script->mtnId[0] = 1;
    }
}

s16 fn_1_E390(OMOBJ *obj, s16 mode)
{
    obj->work[0] == 0; // MATCH HACK
    if (mode == 0 || mode == 2) {
        fn_1_282D8(1, obj->work[0], 30);
    }
    if (mode == 1 || mode == 3) {
        fn_1_282D8(0, obj->work[0], 30);
    }
    if (++obj->work[0] > 35) {
        return 1;
    }
    return 0;
}

void fn_1_E448(OMOBJ *obj)
{
    s16 grp;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            SingSelect.recNo -= 2;
            if (SingSelect.recNo <= -1) {
                SingSelect.recNo += 8;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            SingSelect.recNo += 2;
            if (SingSelect.recNo >= 8) {
                SingSelect.recNo -= 8;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if (--SingSelect.recNo <= -1) {
                SingSelect.recNo += 8;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if (++SingSelect.recNo >= 8) {
                SingSelect.recNo -= 8;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        }
    }
    grp = 27;
    HuSprAttrSet(SingGrp[grp], 0, 4);
    HuSprAttrSet(SingGrp[grp], 1, 4);
    HuSprAttrSet(SingGrp[grp], 2, 4);
    HuSprAttrReset(SingGrp[grp], 1, 4);
    HuSprAttrReset(SingGrp[grp], 2, 4);
    HuSprPosSet(SingGrp[grp], 2, -90.0f, -24.0f);
}

void fn_1_E740(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = fn_1_E448;
    script = SingPageObj;
    script->mtnId[0] = 1;
}

void fn_1_E778(OMOBJ *obj)
{
    s16 grp;

    grp = 27;
    HuSprAttrSet(SingGrp[grp], 0, 4);
    HuSprAttrSet(SingGrp[grp], 1, 4);
    HuSprAttrSet(SingGrp[grp], 2, 4);
    HuSprPosSet(SingGrp[grp], 2, (-90.0f), -24.0f);
    obj->objFunc = NULL;
    SingPageStatSet(1);
}

void fn_1_E878(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        s16 grp;
        s16 grp1;

        SingSelect.recNo = 0;
        grp = 27;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrSet(SingGrp[grp], 2, 4);
        HuSprPosSet(SingGrp[grp], 2, -90.0f, -24.0f);
        grp1 = 28;
        HuSprAttrSet(SingGrp[grp1], 0, 4);
        HuSprAttrSet(SingGrp[grp1], 1, 4);
        HuSprAttrSet(SingGrp[grp1], 2, 4);
        HuSprPosSet(SingGrp[grp1], 2, -90.0f, -24.0f);
    }
    if (PageAnim(obj, 0)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_EA80(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        s16 grp;

        grp = 27;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrSet(SingGrp[grp], 2, 4);
        HuSprAttrReset(SingGrp[grp], 0, 4);
        HuSprAttrReset(SingGrp[grp], 2, 4);
        HuSprPosSet(SingGrp[grp], 2, -90.0f, -24.0f);
    }
    if (PageAnim(obj, 1)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_EC28(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        s16 grp;

        grp = 27;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrSet(SingGrp[grp], 2, 4);
        HuSprAttrReset(SingGrp[grp], 0, 4);
        HuSprAttrReset(SingGrp[grp], 2, 4);
        HuSprPosSet(SingGrp[grp], 2, -90.0f, -24.0f);
    }
    if (PageAnim(obj, 0)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_EDD0(OMOBJ *obj)
{
    if (PageAnim(obj, 1)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

s16 fn_1_EE74(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        for (i = 0; i < 12; i++) {
            fn_1_6CC0(i + 9, i * 10 + 0x50);
            if (lbl_1_bss_B70[i] == 1) {
                HuSprColorSet(SingGrp[i + 9], 1, 0x80, 0x80, 0x80);
            } else {
                HuSprColorSet(SingGrp[i + 9], 1, 0xff, 0xff, 0xff);
            }
        }
        fn_1_6CC0(SingSelect.pageSel + 9, 0x46);
        if (lbl_1_bss_B70[SingSelect.pageSel] == 1) {
            HuSprColorSet(SingGrp[SingSelect.pageSel + 9], 1, 0x80, 0x80, 0x80);
        } else {
            HuSprColorSet(SingGrp[SingSelect.pageSel + 9], 1, 0xff, 0xff, 0xff);
        }
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 12; i++) {
                fn_1_688C(i + 9, NULL, 1);
            }
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 12; i++) {
            fn_1_B46C(obj, i + 9, 0, 25, 26, i + 13);
        }
    }
    if (mode == 1 || mode == 3) {
        for (i = 0; i < 12; i++) {
            fn_1_B46C(obj, i + 9, 0, i + 13, 26, 25);
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 1 || mode == 3) {
            for (i = 0; i < 12; i++) {
                fn_1_688C(i + 9, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

void fn_1_F314(OMOBJ *obj)
{
    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[SingSelect.entryNo] & PAD_BUTTON_UP) {
            SingSelect.pageSel -= 4;
            if (SingSelect.pageSel <= -1) {
                SingSelect.pageSel += 12;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[SingSelect.entryNo] & PAD_BUTTON_DOWN) {
            SingSelect.pageSel += 4;
            if (SingSelect.pageSel >= 12) {
                SingSelect.pageSel -= 12;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[SingSelect.entryNo] & PAD_BUTTON_LEFT) {
            if (--SingSelect.pageSel <= -1) {
                SingSelect.pageSel += 12;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[SingSelect.entryNo] & PAD_BUTTON_RIGHT) {
            if (++SingSelect.pageSel >= 12) {
                SingSelect.pageSel -= 12;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        }
    }
    fn_1_64F4(SingSelect.entryNo + 4, 0, 1, 1);
}

void fn_1_F6D0(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = fn_1_F314;
    script = SingPageObj;
    script->mtnId[0] = 1;
}

void fn_1_F708(OMOBJ *obj)
{
    s16 no;

    no = SingSelect.entryNo + 4;
    fn_1_64F4(no, 0, 0, 0);
    obj->objFunc = NULL;
    SingPageStatSet(1);
}

void fn_1_F87C(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        s16 i;
        s16 grp;
        s16 grp1;

        for (i = 0; i < 12; i++) {
            lbl_1_bss_B70[i] = 0;
        }
        for (i = 0; i < 8; i++) {
            if (SingRecord[i].active == 1) {
                if (SingSelect.entryNo == 0 && SingSelect.recNo == i) {
                    continue;
                }
                if (SingSelect.entryNo == 1 && SingSelect.recNo2 == i) {
                    continue;
                }
                lbl_1_bss_B70[SingRecord[i].charNo] = 1;
            }
        }
        if (!lbl_1_bss_35) {
            lbl_1_bss_B70[10] = 2;
        }
        if (!lbl_1_bss_36) {
            lbl_1_bss_B70[11] = 2;
        }
        grp = 29;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrSet(SingGrp[grp], 2, 4);
        HuSprPosSet(SingGrp[grp], 2, 0.0f, -32.0f);
        grp1 = 30;
        HuSprAttrSet(SingGrp[grp1], 0, 4);
        HuSprAttrSet(SingGrp[grp1], 1, 4);
        HuSprAttrSet(SingGrp[grp1], 2, 4);
        HuSprPosSet(SingGrp[grp1], 2, 0.0f, -32.0f);
        SingSelect.pageSel = 0;
    }
    if (fn_1_EE74(obj, 0)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_FBA0(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        s16 grp;
        s16 no;

        no = SingSelect.entryNo + 4;
        grp = no + 25;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrSet(SingGrp[grp], 2, 4);
        HuSprAttrReset(SingGrp[grp], 0, 4);
        HuSprAttrReset(SingGrp[grp], 2, 4);
        if (no == 2 || no == 3) {
            HuSprPosSet(SingGrp[grp], 2, (-90.0f), -24.0f);
        } else {
            HuSprPosSet(SingGrp[grp], 2, 0.0f, -32.0f);
        }
    }
    if (fn_1_EE74(obj, 1)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

s16 fn_1_FD80(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        for (i = 0; i < 6; i++) {
            fn_1_6CC0(i + 3, i * 10 + 0x50);
        }
        fn_1_6CC0(SingSelect.courseNo + 3, 0x46);
        for (i = 0; i < 6; i++) {
            if (lbl_1_bss_B64[i] == 1) {
                HuSprColorSet(SingGrp[i + 3], 1, 0x80, 0x80, 0x80);
            } else {
                HuSprColorSet(SingGrp[i + 3], 1, 0xff, 0xff, 0xff);
            }
        }
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 6; i++) {
                fn_1_688C(i + 3, NULL, 1);
            }
        }
        if (mode == 1 || mode == 3) {
            fn_1_27458(0);
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 6; i++) {
            fn_1_B46C(obj, i + 3, 0, 0xb, 0xc, i + 5);
        }
        fn_1_26414(1, obj->work[0], 30, 2);
    }
    if (mode == 1 || mode == 3) {
        for (i = 0; i < 6; i++) {
            fn_1_B46C(obj, i + 3, 0, i + 5, 0xc, 0xb);
        }
        fn_1_26414(0, obj->work[0], 30, 2);
    }
    if (++obj->work[0] > 35) {
        if (mode == 1 || mode == 3) {
            for (i = 0; i < 6; i++) {
                fn_1_688C(i + 3, NULL, 0);
            }
        }
        if (mode == 0 || mode == 2) {
            fn_1_27458(1);
        }
        return 1;
    }
    return 0;
}

/* Board cursor of the board selection page. */

void fn_1_10200(OMOBJ *obj)
{
    OMOBJ *setup;
    s16 i;
    s16 grp;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            SingSelect.courseNo -= 3;
            if (SingSelect.courseNo <= -1) {
                SingSelect.courseNo += 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            SingSelect.courseNo += 3;
            if (SingSelect.courseNo >= 6) {
                SingSelect.courseNo -= 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if ((SingSelect.courseNo -= 1) <= -1) {
                SingSelect.courseNo += 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if ((SingSelect.courseNo += 1) >= 6) {
                SingSelect.courseNo -= 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        }
    }
    if (obj->work[1] == 1) {
        setup = lbl_1_bss_C;
        setup->work[0] = 0;
        setup->work[1] = 0;
        setup->work[2] = 0;
        setup->work[3] = 0;
        HuSprGrpPosSet(SingGrp[22], 392.0f, 92.0f);
        for (i = 0; i < 6; i++) {
            if (i != SingSelect.courseNo) {
                HuSprAttrSet(SingGrp[22], i, HUSPR_ATTR_DISPOFF);
            } else {
                HuSprAttrReset(SingGrp[22], i, HUSPR_ATTR_DISPOFF);
            }
            HuSprTPLvlSet(SingGrp[22], i, 0.0f);
        }
        setup->work[1] = 1;
        setup->objFunc = fn_1_542C;
    }
    grp = 26;
    HuSprAttrSet(SingGrp[grp], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(SingGrp[grp], 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(SingGrp[grp], 1, HUSPR_ATTR_DISPOFF);
}

void fn_1_10584(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = fn_1_10200;
    script = SingPageObj;
    script->mtnId[0] = 1;
}

void fn_1_105BC(OMOBJ *obj)
{
    s16 grp = 26;
    OMOBJ *scr;

    HuSprAttrSet(SingGrp[grp], 0, 4);
    HuSprAttrSet(SingGrp[grp], 1, 4);
    obj->objFunc = NULL;
    scr = SingPageObj;
    scr->mtnId[0] = 1;
}

static inline void SetCourseLocks(void)
{
    s16 i;
    s16 count;

    for (i = 0; i < 6; i++) {
        lbl_1_bss_B64[i] = 0;
    }
    if (SingSelect.mode != 1) {
        for (i = 0; i < 5; i++) {
            if (!SingRecord[SingSelect.recNo].clear[i]) {
                break;
            }
        }
        count = i;
        for (i = 0; i < 6; i++) {
            if (i <= count) {
                lbl_1_bss_B64[i] = 0;
            } else {
                lbl_1_bss_B64[i] = 1;
            }
        }
    } else if (GWSaveFlagGet(0x32)) {
        lbl_1_bss_B64[5] = 0;
    } else {
        lbl_1_bss_B64[5] = 1;
    }
}

void fn_1_10660(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        SetCourseLocks();
        SingSelect.courseNo = 0;
        fn_1_5598(1);
    }
    if (fn_1_FD80(obj, 0)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_1090C(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;
    s16 n;

    if (obj->work[0] == 0) {
        for (i = 0; i < 6; i++) {
            lbl_1_bss_B64[i] = 0;
        }
        for (i = 0; i < 5; i++) {
            if (SingRecord[SingSelect.recNo].clear[i] == 0) {
                break;
            }
        }
        n = i;
        for (i = 0; i < 6; i++) {
            if (i <= n) {
                lbl_1_bss_B64[i] = 0;
            } else {
                lbl_1_bss_B64[i] = 1;
            }
        }
    }
    if (fn_1_FD80(obj, 0)) {
        obj->objFunc = NULL;
        script = SingPageObj;
        script->mtnId[0] = 1;
    }
}

void fn_1_10A78(OMOBJ *obj)
{
    s16 grp;
    OMOBJ *script;

    if (obj->work[0] == 0) {
        grp = 26;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        fn_1_5598(0);
    }
    if (fn_1_FD80(obj, 1)) {
        obj->objFunc = NULL;
        script = SingPageObj;
        script->mtnId[0] = 1;
    }
}

void fn_1_10BF8(OMOBJ *obj)
{
    OMOBJ *work;

    if (fn_1_FD80(obj, 1) != 0) {
        obj->objFunc = NULL;
        work = SingPageObj;
        *work->mtnId = 1;
    }
}

void fn_1_10C60(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        fn_1_5598(1);
        SetCourseLocks();
    }
    if (fn_1_FD80(obj, 2)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_10EFC(OMOBJ *obj)
{
    OMOBJ *setup;
    OMOBJ *script;
    s16 i;
    s16 grp;

    if (obj->work[0] == 0) {
        setup = lbl_1_bss_C;
        setup->work[0] = 0;
        setup->work[1] = 0;
        setup->work[2] = 0;
        setup->work[3] = 0;
        for (i = 0; i < 6; i++) {
            if (i != SingSelect.courseNo) {
                HuSprAttrSet(SingGrp[22], i, HUSPR_ATTR_DISPOFF);
            } else {
                HuSprAttrReset(SingGrp[22], i, HUSPR_ATTR_DISPOFF);
            }
            HuSprTPLvlSet(SingGrp[22], i, 0.0f);
        }
        setup->objFunc = fn_1_542C;
    }
    if (fn_1_FD80(obj, 3)) {
        obj->objFunc = NULL;
        script = SingPageObj;
        script->mtnId[0] = 1;
    }
}

s16 fn_1_11040(OMOBJ *obj, s16 mode)
{
    obj->work[0] == 0; // MATCH HACK
    if (mode == 0 || mode == 2) {
        fn_1_26414(1, obj->work[0], 30, 3);
    }
    if (mode == 1 || mode == 3) {
        fn_1_26414(0, obj->work[0], 30, 3);
    }
    if (++obj->work[0] > 35) {
        return 1;
    }
    return 0;
}

void fn_1_11100(OMOBJ *obj)
{
    if (fn_1_11040(obj, 0)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_111A8(OMOBJ *obj)
{
    if (fn_1_11040(obj, 1)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

s16 fn_1_11250(OMOBJ *obj, s16 mode)
{
    obj->work[0] == 0; // MATCH HACK
    if (mode == 0 || mode == 2) {
        fn_1_26414(1, obj->work[0], 30, 1);
    }
    if (mode == 1 || mode == 3) {
        fn_1_26414(0, obj->work[0], 30, 1);
    }
    if (++obj->work[0] > 35) {
        return 1;
    }
    return 0;
}

void fn_1_11310(OMOBJ *obj)
{
    if (fn_1_11250(obj, 0)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_113B8(OMOBJ *obj)
{
    if (fn_1_11250(obj, 1)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

s16 fn_1_11460(OMOBJ *obj, s16 mode)
{
    obj->work[0] == 0; // MATCH HACK
    if (mode == 0) {
        fn_1_26414(1, obj->work[0], 30, 4);
    }
    if (mode == 1 || mode == 3) {
        fn_1_26414(0, obj->work[0], 30, 4);
    }
    if (mode == 2) {
        fn_1_26414(1, obj->work[0], 30, 5);
    }
    if (++obj->work[0] > 35) {
        return 1;
    }
    return 0;
}

void fn_1_11538(OMOBJ *obj)
{
    if (fn_1_11460(obj, 0)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_115E0(OMOBJ *obj)
{
    if (fn_1_11460(obj, 1)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_11688(OMOBJ *obj)
{
    if (fn_1_11460(obj, 2)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

s16 fn_1_11730(OMOBJ *obj, s16 mode)
{
    obj->work[0] == 0; // MATCH HACK
    if (mode == 0 || mode == 2) {
        fn_1_205D8(1, obj->work[0], 30);
    }
    if (mode == 1 || mode == 3) {
        fn_1_205D8(0, obj->work[0], 30);
    }
    if (++obj->work[0] > 35) {
        return 1;
    }
    return 0;
}

void fn_1_117E8(OMOBJ *obj)
{
    if (fn_1_11730(obj, 0)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_1188C(OMOBJ *obj)
{
    if (fn_1_11730(obj, 1)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_11930(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        s16 grp;

        SetCourseLocks();
        fn_1_5598(1);
        grp = 26;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrReset(SingGrp[grp], 1, 4);
    }
    if (fn_1_FD80(obj, 0)) {
        obj->objFunc = NULL;
        SingPageStatSet(1);
    }
}

void fn_1_11C3C(OMOBJ *obj)
{
    s16 grp;
    OMOBJ *script;

    if (obj->work[0] == 0) {
        fn_1_5598(0);
        grp = 26;
        HuSprAttrSet(SingGrp[grp], 0, 4);
        HuSprAttrSet(SingGrp[grp], 1, 4);
        HuSprAttrReset(SingGrp[grp], 1, 4);
    }
    if (fn_1_FD80(obj, 3)) {
        obj->objFunc = NULL;
        script = SingPageObj;
        script->mtnId[0] = 1;
    }
}

s16 fn_1_11DE0(s16 type)
{
    if (type == 0) {
        HuAudFXPlay(0x28);
    }
    fn_1_7BBC(3);
    SingMesShow(2, 0x8006C, 1, -1);
    return SingMesChoiceGet(1, 1);
}

s16 SingOpen(void)
{
    HuPrcSleep(10);
    fn_1_5358(1);
    HuAudBGMPlay(5);
    if (SingAmbientSe[0] == -1) {
        SingAmbientSe[0] = HuAudFXPlay(0x391);
    }
    SingPassSeSet(1);
    WipeCreate(WIPE_MODE_IN, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    return 1;
}

s16 SingGreeting(void)
{
    if (SingEvtNo != 0) {
        return 1;
    }
    fn_1_7BBC(1);
    SingMesShow(1, 0x80066, 1, -1);
    SingMesKeyWait();
    SingMesWinClose();
    fn_1_5358(0);
    fn_1_79F0();
    return 1;
}

static inline void QuitMessage(void)
{
    fn_1_7BBC(3);
    SingMesShow(2, 0x8006C, 1, -1);
}

s16 SingAskPlay(void)
{
    s16 ret;

    while (TRUE) {
        HuPrcVSleep();
        fn_1_7BBC(2);
        SingMesShow(2, 0x80003, 1, -1);
        ret = SingMesChoiceGet(1, 2);
        if (ret == 0) {
            fn_1_7BBC(2);
            SingMesShow(2, 0x80067, 1, -1);
            SingMesKeyWait();
            break;
        }
        if (ret == 1) {
            break;
        }
        if (ret == 2) {
            QuitMessage();
            if (SingMesChoiceGet(1, 1) == 0) {
                return 3;
            }
        }
    }
    return 1;
}

s16 fn_1_123D8(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        if (SingRecord[i].allClearF != 0) {
            break;
        }
    }
    if (i == 8) {
        return 0;
    }
    return 1;
}

/* First page: play mode choice. Mode 1 needs a second pad, mode 2 needs a record. */

s16 SingModeSelect(s16 back)
{
    s16 ret;

    if (back == 0) {
        SingPageExec(fn_1_CCB0);
    } else if (back == 1) {
        SingPageExec(fn_1_CDFC);
    }
    while (1) {
        HuPrcVSleep();
        SingPageExec(fn_1_CB24);
        SingHelpWinSet(0x20000, 1);
        fn_1_7BBC(2);
        SingMesShow(2, SingSelect.mode + 0x80068, 0, -1);
        while (1) {
            HuPrcVSleep();
            SingMesShow(2, SingSelect.mode + 0x80068, 0, -1);
            if (!SingPageStatGet()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                if (SingSelect.mode == 1 && (s16)HuPadStatGet(1) != 0) {
                    SingHelpWinClose();
                    SingPageExec(fn_1_CBB8);
                    HuAudFXPlay(0x29);
                    fn_1_7BBC(2);
                    SingMesShow(2, 0x80092, 1, -1);
                    SingMesKeyWait();
                    SingPageExec(fn_1_CB24);
                    SingHelpWinSet(0x20000, 1);
                } else if (SingSelect.mode == 2 && !fn_1_123D8()) {
                    SingHelpWinClose();
                    SingPageExec(fn_1_CBB8);
                    HuAudFXPlay(0x29);
                    fn_1_7BBC(2);
                    SingMesShow(2, 0x8007C, 1, -1);
                    SingMesKeyWait();
                    SingPageExec(fn_1_CB24);
                    SingHelpWinSet(0x20000, 1);
                } else {
                    HuAudFXPlay(0x26);
                    ret = 1;
                    break;
                }
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                ret = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                ret = 3;
                break;
            }
        }
        SingHelpWinClose();
        SingPageExec(fn_1_CBB8);
        if (ret == 3) {
            HuAudFXPlay(0x28);
            fn_1_7BBC(3);
            SingMesShow(2, 0x8006C, 1, -1);
            if (SingMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    if (ret == 1) {
        SingPageExec(fn_1_CD34);
    } else if (ret == 0) {
        SingPageExec(fn_1_CE64);
    }
    return ret;
}

/* Character selection for a player: 1 for the chosen one, 0 for back. */

s16 fn_1_12CE8(s16 no)
{
    s16 ret;

    fn_1_12B4(no, 0, 0);
    fn_1_680(SingEntryText[0]);
    while (1) {
        HuPrcVSleep();
        SingHelpWinSet(0x20003, 1);
        fn_1_7BBC(2);
        SingMesShow(2, 0x80070, 0, -1);
        while (1) {
            HuPrcVSleep();
            ret = fn_1_1784();
            if (ret == 3) {
                HuAudFXPlay(0x29);
                continue;
            }
            if (ret == 2) {
                HuAudFXPlay(0x27);
                ret = 1;
                break;
            }
            if (ret == 4) {
                ret = 0;
                break;
            }
        }
        SingHelpWinClose();
        if (ret == 3) {
            HuAudFXPlay(0x28);
            fn_1_7BBC(3);
            SingMesShow(2, 0x8006C, 1, -1);
            if (SingMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    if (ret != 3) {
        if (ret == 1) {
            fn_1_15F0(1);
        } else {
            fn_1_15F0(0);
        }
    }
    return ret;
}

s16 fn_1_13050(s16 player)
{
    s16 ret;

    SingSelect.entryNo = player;
    SingSelect.pageSel = 0;
    SingPageExec(fn_1_F87C);
    while (1) {
        HuPrcVSleep();
        SingPageExec(fn_1_F6D0);
        SingHelpWinSet(0x20003, 1);
        fn_1_7BBC(2);
        SingMesShow(2, 0x80071, 0, -1);
        while (1) {
            HuPrcVSleep();
            if (!SingPageStatGet()) {
                continue;
            }
            if (HuPadBtnDown[player] & PAD_BUTTON_A) {
                if (lbl_1_bss_B70[SingSelect.pageSel] == 1) {
                    HuAudFXPlay(0x29);
                    continue;
                }
                if (lbl_1_bss_B70[SingSelect.pageSel] == 2) {
                    HuAudFXPlay(0x29);
                    continue;
                }
                SingSePlay(SingSelect.pageSel);
                ret = 1;
                break;
            }
            if (HuPadBtnDown[player] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                ret = 0;
                break;
            }
        }
        SingHelpWinClose();
        SingPageExec(fn_1_F708);
        if (ret == 3) {
            HuAudFXPlay(0x28);
            fn_1_7BBC(3);
            SingMesShow(2, 0x8006C, 1, -1);
            if (SingMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    if (ret != 3) {
        SingPageExec(fn_1_FBA0);
    }
    return ret;
}

s16 fn_1_13500(s16 a0, s16 a1)
{
    RankRec *rec;
    s16 no;
    s16 ret;

    if (a0 == 0) {
        rec = &SingRecordSel[0];
    } else if (a0 == 1) {
        rec = &SingRecordSel[1];
    }
    fn_1_12B4(a0, 2, 2);
    if (a1 == 0) {
        fn_1_354(rec->text[1]);
    } else {
        fn_1_354(SingEntryText[1]);
    }
    no = SingEntryCharNo;
    if (no <= 0) {
        no = 0;
    }
    if (no >= 11) {
        no = 11;
    }
    while (1) {
        HuPrcVSleep();
        SingHelpWinSet(0x20003, 1);
        fn_1_7BBC(2);
        SingMesShow(2, 0x80072, 0, -1);
        while (1) {
            HuPrcVSleep();
            ret = fn_1_1784();
            if (ret == 3) {
                HuAudFXPlay(0x27);
                fn_1_9AC(0x800A9 + no * 3);
                HuPrcSleep(30);
                ret = 1;
                break;
            }
            if (ret == 2) {
                HuAudFXPlay(0x27);
                ret = 1;
                break;
            }
            if (ret == 4) {
                ret = 0;
                break;
            }
        }
        SingHelpWinClose();
        if (ret == 3) {
            HuAudFXPlay(0x28);
            fn_1_7BBC(3);
            SingMesShow(2, 0x8006C, 1, -1);
            if (SingMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    if (ret != 3) {
        if (ret == 1) {
            fn_1_15F0(1);
        } else {
            fn_1_15F0(0);
        }
    }
    return ret;
}

s16 fn_1_13904(s16 a0)
{
    RankRec *rec;
    s16 no;
    s16 ret;

    if (a0 == 0) {
        rec = &SingRecordSel[0];
    } else if (a0 == 1) {
        rec = &SingRecordSel[1];
    }
    fn_1_12B4(a0, 2, 1);
    fn_1_354(rec->text[2]);
    no = SingEntryCharNo;
    if (no <= 0) {
        no = 0;
    }
    if (no >= 11) {
        no = 11;
    }
    while (1) {
        HuPrcVSleep();
        SingHelpWinSet(0x20003, 1);
        fn_1_7BBC(2);
        SingMesShow(2, 0x80073, 0, -1);
        while (1) {
            HuPrcVSleep();
            ret = fn_1_1784();
            if (ret == 3) {
                HuAudFXPlay(0x27);
                fn_1_9AC(0x800AA + no * 3);
                HuPrcSleep(30);
                ret = 1;
                break;
            }
            if (ret == 2) {
                HuAudFXPlay(0x27);
                ret = 1;
                break;
            }
            if (ret == 4) {
                ret = 0;
                break;
            }
        }
        SingHelpWinClose();
        if (ret == 3) {
            HuAudFXPlay(0x28);
            fn_1_7BBC(3);
            SingMesShow(2, 0x8006C, 1, -1);
            if (SingMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    if (ret != 3) {
        if (ret == 1) {
            fn_1_15F0(1);
        } else {
            fn_1_15F0(0);
        }
    }
    return ret;
}

void fn_1_13CE4(void)
{
    s16 no;

    no = SingEntryCharNo;
    if (no <= 0) {
        no = 0;
    }
    if (no >= 11) {
        no = 11;
    }
    fn_1_9AC(no * 3 + 0x800AB);
    fn_1_3594(3);
}

void fn_1_13D50(void)
{
    s16 no;
    s16 no2;

    no = SingEntryCharNo;
    if (no <= 0) {
        no = 0;
    }
    if (no >= 11) {
        no = 11;
    }
    fn_1_9AC(0x800A9 + no * 3);
    fn_1_3594(1);
    fn_1_9AC(0x800AA + no * 3);
    fn_1_3594(2);
    no2 = SingEntryCharNo;
    if (no2 <= 0) {
        no2 = 0;
    }
    if (no2 >= 11) {
        no2 = 11;
    }
    fn_1_9AC(0x800AB + no2 * 3);
    fn_1_3594(3);
}

s16 fn_1_13E28(s16 mode)
{
    RankRec *rec;
    s16 ret = 4;
    s16 state = 0;
    s16 editState = 0;
    s16 kb = 0;
    s16 oldMode;
    s16 oldNo;
    s16 i;

    SingRecordUpdate();
    fn_1_3594(-1);
    if (mode == 0) {
        rec = &SingRecordSel[0];
    } else if (mode == 1) {
        rec = &SingRecordSel[1];
    }
    fn_1_64F4(mode + 2, 1, 0, 1);
    while (1) {
        HuPrcVSleep();
        if (!rec->active) {
            fn_1_7BBC(2);
            SingMesShow(2, 0x8006F, 1, -1);
            ret = SingMesChoiceGet(1, 1);
            if (ret == 0) {
                state = 0;
                for (i = 0; i <= 30; i++) {
                    HuPrcVSleep();
                    fn_1_282D8(0, i, 30);
                }
                while (1) {
                    HuPrcVSleep();
                    switch (state) {
                    case 0:
                        ret = fn_1_12CE8(mode);
                        if (ret == 1) {
                            state = 1;
                            fn_1_3594(0);
                        }
                        if (ret == 0) {
                            state = 10;
                        }
                        if (ret == 3) {
                            state = 12;
                        }
                        break;
                    case 1:
                        ret = fn_1_13050(mode);
                        if (ret == 1) {
                            state = 2;
                            fn_1_3594(4);
                        }
                        if (ret == 0) {
                            state = 0;
                        }
                        if (ret == 3) {
                            state = 12;
                        }
                        break;
                    case 2:
                        {
                            s16 no;

                            no = SingEntryCharNo;
                            if (no <= 0) {
                                no = 0;
                            }
                            if (no >= 11) {
                                no = 11;
                            }
                            fn_1_9AC(0x800A9 + no * 3);
                            fn_1_3594(1);
                            fn_1_9AC(0x800AA + no * 3);
                            fn_1_3594(2);
                        }
                        {
                            s16 no;

                            no = SingEntryCharNo;
                            if (no <= 0) {
                                no = 0;
                            }
                            if (no >= 11) {
                                no = 11;
                            }
                            fn_1_9AC(0x800AB + no * 3);
                            fn_1_3594(3);
                        }
                        state = 3;
                        break;
                    case 3:
                        fn_1_3A08(1, mode, 0);
                        for (i = 0; i <= 30; i++) {
                            HuPrcVSleep();
                            fn_1_29108(1, i, 30, mode);
                        }
                        while (1) {
                            HuPrcVSleep();
                            fn_1_7BBC(2);
                            SingMesShow(2, 0x800A6, 1, -1);
                            ret = SingMesChoiceGet(1, 3);
                            if (ret == 0) {
                                state = 11;
                                break;
                            }
                            if (ret == 1) {
                                editState = 2;
                                for (i = 0; i <= 30; i++) {
                                    HuPrcVSleep();
                                    fn_1_29108(0, i, 30, mode);
                                }
                                kb = 0;
                                while (1) {
                                    HuPrcVSleep();
                                    switch (editState) {
                                    case 2:
                                        ret = fn_1_13500(mode, kb);
                                        if (ret == 1) {
                                            editState = 3;
                                            fn_1_3594(1);
                                        }
                                        if (ret == 0) {
                                            editState = 10;
                                        }
                                        if (ret == 3) {
                                            editState = 12;
                                        }
                                        break;
                                    case 3:
                                        ret = fn_1_13904(mode);
                                        if (ret == 1) {
                                            editState = 11;
                                            fn_1_3594(2);
                                        }
                                        if (ret == 0) {
                                            editState = 2;
                                            kb = 1;
                                        }
                                        if (ret == 3) {
                                            editState = 12;
                                        }
                                        break;
                                    }
                                    if (editState == 10) {
                                        ret = 0;
                                        break;
                                    } else if (editState == 11) {
                                        ret = 1;
                                        break;
                                    } else if (editState == 12) {
                                        return 3;
                                    }
                                }
                                if (ret == 1) {
                                    fn_1_3A08(1, mode, 0);
                                }
                                for (i = 0; i <= 30; i++) {
                                    HuPrcVSleep();
                                    fn_1_29108(1, i, 30, mode);
                                }
                            } else if (ret == 2) {
                                fn_1_7BBC(2);
                                SingMesShow(2, 0x800A5, 1, -1);
                                SingMesKeyWait();
                            } else if (ret == 3) {
                                for (i = 0; i <= 30; i++) {
                                    HuPrcVSleep();
                                    fn_1_29108(0, i, 30, mode);
                                }
                                state = 1;
                                break;
                            }
                        }
                        break;
                    }
                    if (state == 10) {
                        ret = 0;
                        break;
                    } else if (state == 11) {
                        ret = 1;
                        break;
                    } else if (state == 12) {
                        return 3;
                    }
                }
                if (ret == 0) {
                    fn_1_3A08(0, mode, 0);
                    for (i = 0; i <= 30; i++) {
                        HuPrcVSleep();
                        fn_1_282D8(1, i, 30);
                    }
                    return 0;
                } else if (ret == 1) {
                    fn_1_7BBC(2);
                    SingMesInsert(2, (u32)rec->text[0], 0);
                    SingMesShow(2, 0x80074, 1, -1);
                    SingMesKeyWait();
                    for (i = 0; i <= 30; i++) {
                        HuPrcVSleep();
                        fn_1_29108(0, i, 30, mode);
                    }
                    fn_1_3A08(1, mode, 1);
                    for (i = 0; i <= 30; i++) {
                        HuPrcVSleep();
                        fn_1_282D8(1, i, 30);
                    }
                }
            } else {
                return 0;
            }
        } else {
            fn_1_7BBC(2);
            SingMesInsert(2, (u32)rec->text[0], 0);
            SingMesShow(2, 0x8006E, 1, -1);
            ret = SingMesChoiceGet(1, 3);
            if (ret == 0) {
                return 1;
            }
            if (ret == 1) {
                for (i = 0; i <= 30; i++) {
                    HuPrcVSleep();
                    fn_1_282D8(0, i, 30);
                }
                for (i = 0; i <= 30; i++) {
                    HuPrcVSleep();
                    fn_1_29108(1, i, 30, mode);
                }
                while (1) {
                    fn_1_7BBC(2);
                    SingMesShow(2, 0x800A7, 1, -1);
                    ret = SingMesChoiceGet(1, 0);
                    if (ret == 0) {
                        for (i = 0; i <= 30; i++) {
                            HuPrcVSleep();
                            fn_1_29108(0, i, 30, mode);
                        }
                        for (i = 0; i <= 30; i++) {
                            HuPrcVSleep();
                            fn_1_282D8(1, i, 30);
                        }
                        break;
                    }
                    if (ret == 1) {
                        fn_1_3770(mode);
                        for (i = 0; i <= 30; i++) {
                            HuPrcVSleep();
                            fn_1_29108(0, i, 30, mode);
                        }
                        state = 2;
                        kb = 0;
                        while (1) {
                            HuPrcVSleep();
                            switch (state) {
                            case 2:
                                ret = fn_1_13500(mode, kb);
                                if (ret == 1) {
                                    state = 3;
                                    fn_1_3594(1);
                                }
                                if (ret == 0) {
                                    state = 10;
                                }
                                if (ret == 3) {
                                    state = 12;
                                }
                                break;
                            case 3:
                                ret = fn_1_13904(mode);
                                if (ret == 1) {
                                    state = 11;
                                    fn_1_3594(2);
                                }
                                if (ret == 0) {
                                    state = 2;
                                    kb = 1;
                                }
                                if (ret == 3) {
                                    state = 12;
                                }
                                break;
                            }
                            if (state == 10) {
                                ret = 0;
                                break;
                            } else if (state == 11) {
                                ret = 1;
                                break;
                            } else if (state == 12) {
                                return 3;
                            }
                        }
                        if (ret == 1) {
                            fn_1_3A08(1, mode, 1);
                        }
                        for (i = 0; i <= 30; i++) {
                            HuPrcVSleep();
                            fn_1_29108(1, i, 30, mode);
                        }
                    }
                }
            } else if (ret == 2) {
                for (i = 0; i <= 30; i++) {
                    HuPrcVSleep();
                    fn_1_282D8(0, i, 30);
                }
                oldMode = SingSelect.mode;
                oldNo = SingSelect.recNo;
                SingSelect.mode = 0;
                if (mode == 0) {
                    SingSelect.recNo = SingSelect.recNo;
                }
                if (mode == 1) {
                    SingSelect.recNo = SingSelect.recNo2;
                    SingSelect.showRec2F = 1;
                }
                SingPageExec(fn_1_1090C);
                fn_1_7BBC(2);
                SingMesShow(2, 0x80076, 1, -1);
                ret = SingMesChoiceGet(1, 1);
                SingPageExec(fn_1_10BF8);
                SingSelect.mode = oldMode;
                SingSelect.recNo = oldNo;
                if (ret == 0) {
                    fn_1_3A08(0, mode, 1);
                    for (i = 0; i <= 30; i++) {
                        HuPrcVSleep();
                        fn_1_282D8(1, i, 30);
                    }
                    return 0;
                }
                for (i = 0; i <= 30; i++) {
                    HuPrcVSleep();
                    fn_1_282D8(1, i, 30);
                }
            } else if (ret == 3) {
                return 0;
            }
        }
    }
}

s16 SingRecordSelectDuel1(s16 mode)
{
    s16 ret;

    SingSelect.pageSel = 0;
    SingSelect.entryNo = 0;
    if (mode == 0) {
        SingPageExec(fn_1_D3BC);
    } else if (mode == 1) {
        SingPageExec(fn_1_D760);
    }
    while (1) {
        HuPrcVSleep();
        SingPageExec(fn_1_D284);
        SingHelpWinSet(0x20000, 1);
        fn_1_7BBC(2);
        SingMesShow(2, 0x8006D, 0, -1);
        while (1) {
            HuPrcVSleep();
            SingMesShow(2, 0x8006D, 0, -1);
            if (!SingPageStatGet()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                SingHelpWinClose();
                SingPageExec(fn_1_D2BC);
                ret = fn_1_13E28(0);
                if (ret == 1) {
                    break;
                }
                if (ret == 3) {
                    return 3;
                }
                SingPageExec(fn_1_D284);
                SingHelpWinSet(0x20000, 1);
                fn_1_7BBC(2);
                SingMesShow(2, 0x8006D, 0, -1);
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                ret = 0;
                break;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                ret = 3;
                break;
            }
        }
        SingHelpWinClose();
        SingPageExec(fn_1_D2BC);
        if (ret == 3) {
            HuAudFXPlay(0x28);
            fn_1_7BBC(3);
            SingMesShow(2, 0x8006C, 1, -1);
            if (SingMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    if (ret == 1) {
        SingPageExec(fn_1_D5C4);
    } else if (ret == 0) {
        SingPageExec(fn_1_D7DC);
    }
    SingSelect.showRec2F = 0;
    return ret;
}

s16 SingRecordSelectDuel2(s16 mode)
{
    s16 ret;

    SingSelect.pageSel = 0;
    SingSelect.entryNo = 1;
    if (mode == 0) {
        SingPageExec(fn_1_DE10);
    } else if (mode == 1) {
        SingPageExec(fn_1_E08C);
    }
    fn_1_2E708(3, 1);
    while (1) {
        HuPrcVSleep();
        SingPageExec(fn_1_DCD8);
        SingHelpWinSet(0x20000, 1);
        fn_1_7BBC(2);
        SingMesShow(2, 0x8006D, 0, -1);
        while (1) {
            HuPrcVSleep();
            SingMesShow(2, 0x8006D, 0, -1);
            if (!SingPageStatGet()) {
                continue;
            }
            if (HuPadBtnDown[1] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                SingHelpWinClose();
                SingPageExec(fn_1_DD10);
                ret = fn_1_13E28(1);
                if (ret == 1) {
                    break;
                }
                if (ret == 3) {
                    return 3;
                }
                SingPageExec(fn_1_DCD8);
                SingHelpWinSet(0x20000, 1);
                fn_1_7BBC(2);
                SingMesShow(2, 0x8006D, 0, -1);
                continue;
            }
            if (HuPadBtnDown[1] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                ret = 0;
                break;
            }
            if (HuPadBtnDown[1] & PAD_BUTTON_X) {
                ret = 3;
                break;
            }
        }
        SingHelpWinClose();
        SingPageExec(fn_1_DD10);
        if (ret == 3) {
            HuAudFXPlay(0x28);
            fn_1_7BBC(3);
            SingMesShow(2, 0x8006C, 1, -1);
            if (SingMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    fn_1_2E708(3, 0);
    if (ret == 1) {
        SingPageExec(fn_1_DEE4);
    } else if (ret == 0) {
        SingPageExec(fn_1_E314);
    }
    SingSelect.showRec2F = 0;
    return ret;
}

s16 SingRecordSelectSolo(s16 mode)
{
    s16 ret;

    SingSelect.pageSel = 0;
    SingSelect.entryNo = 0;
    if (mode == 0) {
        SingPageExec(fn_1_E878);
    } else if (mode == 1) {
        SingPageExec(fn_1_EC28);
    }
    while (1) {
        HuPrcVSleep();
        SingPageExec(fn_1_E740);
        SingHelpWinSet(0x20000, 1);
        fn_1_7BBC(2);
        SingMesShow(2, 0x8006D, 0, -1);
        while (1) {
            HuPrcVSleep();
            SingMesShow(2, 0x8006D, 0, -1);
            if (!SingPageStatGet()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                SingHelpWinClose();
                SingPageExec(fn_1_E778);
                ret = fn_1_13E28(0);
                if (ret == 1) {
                    break;
                }
                if (ret == 3) {
                    return 3;
                }
                SingPageExec(fn_1_E740);
                SingHelpWinSet(0x20000, 1);
                fn_1_7BBC(2);
                SingMesShow(2, 0x8006D, 0, -1);
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                ret = 0;
                break;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                ret = 3;
                break;
            }
        }
        SingHelpWinClose();
        SingPageExec(fn_1_E778);
        if (ret == 3) {
            HuAudFXPlay(0x28);
            fn_1_7BBC(3);
            SingMesShow(2, 0x8006C, 1, -1);
            if (SingMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    if (ret == 1) {
        SingPageExec(fn_1_EA80);
    } else if (ret == 0) {
        SingPageExec(fn_1_EDD0);
    }
    SingSelect.showRec2F = 0;
    return ret;
}

void fn_1_1625C(void) {}

s32 fn_1_16260(void)
{
    s16 i;
    s16 n;

    for (i = 0; i < 8; i++) {
        if (SingRecord[i].rank == 0) {
            break;
        }
    }
    if (i < 0) {
        i = 0;
    }
    if (i > 7) {
        i = 7;
    }
    SingSelect.slotSel = i;
    for (i = 0, n = 0; i < 8; i++) {
        if (SingRecord[i].rank == 0) {
            n++;
        }
    }
    if (n == 1) {
        SingSelect.tieF = 0;
    } else {
        SingSelect.tieF = 1;
    }
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_1F8B0(1, i, 30, SingSelect.slotSel);
    }
    return 1;
}

#pragma dont_inline on
s16 fn_1_163A4(s16 dir)
{
    s16 no;

    no = SingSelect.slotSel;
    do {
        no += dir;
        if (no < 0) {
            no = 7;
        }
        if (no > 7) {
            no = 0;
        }
        if (no == SingSelect.slotSel) {
            return 0;
        }
    } while (SingRecord[no].rank != 0);
    if (no < 0) {
        no = 0;
    }
    if (no > 7) {
        no = 7;
    }
    SingSelect.slotSel = no;
    HuAudFXPlay(0x2C);
    SingHelpWinClose();
    for (no = 0; no <= 30; no++) {
        HuPrcVSleep();
        fn_1_1F8B0(0, no, 30, SingSelect.slotSel);
    }
    HuPrcSleep(10);
    for (no = 0; no <= 30; no++) {
        HuPrcVSleep();
        fn_1_1F8B0(1, no, 30, SingSelect.slotSel);
    }
    return 1;
}
#pragma dont_inline reset

s16 fn_1_16508(void)
{
    s16 i;

    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_1F8B0(0, i, 30, SingSelect.slotSel);
    }
    return 1;
}

/* Result jingle: fades the stream, plays the win or lose jingle, then resumes the stream. */
void fn_1_1656C(void)
{
    HuAudSStreamPauseFadeOut(0, 1, 100);
    HuPrcSleep(10);
    if (GWSaveFlagGet(5)) {
        HuAudJinglePlay(0x5D);
        HuPrcSleep(360);
    } else {
        HuAudJinglePlay(0x6E);
        HuPrcSleep(300);
    }
    HuAudSStreamPauseFadeOut(0, 0, 1000);
}

s16 SingRankTop(s16 cont)
{
    s16 sel;
    s16 i;

    if (cont == 0) {
        SingPageExec(fn_1_117E8);
    }
    fn_1_16260();
    fn_1_7B24(3, 10.0f, HU3D_MOTATTR_LOOP, -1);
    SingMesInsert(2, (u32)SingRecord[SingSelect.slotSel].text[0], 0);
    SingMesShow(2, 0x8007D, 0, -1);
    fn_1_1656C();
    while (1) {
        HuPrcVSleep();
        if (SingSelect.tieF == 0) {
            SingHelpWinSet(0x20009, 1);
        } else {
            SingHelpWinSet(0x2000A, 1);
        }
        fn_1_7B24(3, 10.0f, HU3D_MOTATTR_LOOP, -1);
        SingMesInsert(2, (u32)SingRecord[SingSelect.slotSel].text[0], 0);
        SingMesShow(2, 0x8007D, 0, -1);
        while (1) {
            HuPrcVSleep();
            SingMesInsert(2, (u32)SingRecord[SingSelect.slotSel].text[0], 0);
            SingMesShow(2, 0x8007D, 0, -1);
            if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
                if (fn_1_163A4(1) == 1) {
                    SingMesInsert(2, (u32)SingRecord[SingSelect.slotSel].text[0], 0);
                    SingMesShow(2, 0x8007D, 0, -1);
                    fn_1_1656C();
                    if (SingSelect.tieF == 0) {
                        SingHelpWinSet(0x20009, 1);
                    } else {
                        SingHelpWinSet(0x2000A, 1);
                    }
                }
            } else if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                sel = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                sel = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                sel = 3;
                break;
            }
        }
        SingHelpWinClose();
        if (sel != 3) {
            break;
        }
        HuAudFXPlay(0x28);
        fn_1_7BBC(3);
        SingMesShow(2, 0x8006C, 1, -1);
        if (SingMesChoiceGet(1, 1) == 0) {
            return 3;
        }
    }
    fn_1_7B24(0, 10.0f, HU3D_MOTATTR_LOOP, -1);
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_1F8B0(0, i, 30, SingSelect.slotSel);
    }
    if (sel == 0) {
        SingPageExec(fn_1_1188C);
    }
    return sel;
}

s32 fn_1_16CAC(void)
{
    s16 i;

    SingSelect.slotSel = 0;
    lbl_1_bss_30 = 0;
    lbl_1_bss_32 = 0;
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_2A0F8(1, i, 30);
    }
    return 1;
}

/* Record viewer: pages the boards, X swaps between the two totals; 1 for back, 3 for quit. */

s16 fn_1_16D30(void)
{
    s16 i;

    SingSelect.courseNo = 0;
    SingSelect.recNo = SingRankOrder[lbl_1_bss_32 + lbl_1_bss_30];
    SingSelect.recNo2 = 0;
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_2A0F8(0, i, 30);
    }
    SingSelect.slotSel = 0;
    fn_1_29708(1);
    SingPageExec(fn_1_10660);
    SingPageExec(fn_1_10584);
    SingHelpWinSet(0x2000C, 1);
    fn_1_7BBC(2);
    SingMesInsert(2, SingSelect.courseNo + 0x80093, 0);
    if (SingSelect.slotSel == 0) {
        SingMesShow(2, 0x8007F, 0, -1);
    } else {
        SingMesShow(2, 0x80081, 0, -1);
    }
    while (1) {
        HuPrcVSleep();
        SingHelpWinSet(0x2000C, 1);
        SingMesInsert(2, SingSelect.courseNo + 0x80093, 0);
        if (SingSelect.slotSel == 0) {
            SingMesShow(2, 0x8007F, 0, -1);
        } else {
            SingMesShow(2, 0x80081, 0, -1);
        }
        if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
            HuAudFXPlay(0x2C);
            SingSelect.slotSel++;
            SingSelect.slotSel %= 2;
            fn_1_29708(1);
            continue;
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_B) {
            HuAudFXPlay(0x28);
            break;
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_X) {
            SingPageExec(fn_1_105BC);
            SingHelpWinClose();
            HuAudFXPlay(0x28);
            fn_1_7BBC(3);
            SingMesShow(2, 0x8006C, 1, -1);
            if (SingMesChoiceGet(1, 1) != 0) {
                SingPageExec(fn_1_10584);
                continue;
            }
            return 3;
        }
    }
    SingPageExec(fn_1_105BC);
    SingPageExec(fn_1_10A78);
    SingSelect.slotSel = 0;
    fn_1_29708(1);
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_2A0F8(1, i, 30);
    }
    return 1;
}

s16 fn_1_17358(void)
{
    s16 i;

    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_2A0F8(0, i, 30);
    }
    return 1;
}

/* Start confirmation: 4 starts the board, 2 goes back to the first page, 0 to the previous one. */

/* Board selection page: 1 for the chosen board, 0 for back, 3 for quit. */

/* Slides the rank list in or out over 30 frames. */
static inline void RankListSlide(s16 show)
{
    s16 i;

    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_2A0F8(show, i, 30);
    }
}

/* Shows one of the two members of sprite group 31, or neither for -1. */
static inline void PageMemberShow(s16 member)
{
    s16 index = 31;

    HuSprAttrSet(SingGrp[index], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(SingGrp[index], 1, HUSPR_ATTR_DISPOFF);
    if (member != -1) {
        HuSprAttrReset(SingGrp[index], member, HUSPR_ATTR_DISPOFF);
    }
}

s16 SingRankList(s16 back)
{
    s16 ret;

    SingSelect.slotSel = 0;
    lbl_1_bss_30 = 0;
    lbl_1_bss_32 = 0;
    RankListSlide(1);
    fn_1_5C4C(1.5f);
    while (1) {
        HuPrcVSleep();
        SingHelpWinSet(0x2000B, 1);
        fn_1_7BBC(2);
        if (SingRankedNum > 3) {
            if (lbl_1_bss_32 == SingRankedNum - 3) {
                fn_1_56D8(1, -1, 332.0f, 210.0f, 0.0f, 122.0f);
            } else if (lbl_1_bss_32 == 0) {
                fn_1_56D8(2, -1, 332.0f, 210.0f, 0.0f, 122.0f);
            } else {
                fn_1_56D8(3, -1, 332.0f, 210.0f, 0.0f, 122.0f);
            }
        }
        if (SingSelect.slotSel == 0) {
            SingMesShow(2, 0x8007E, 0, -1);
        } else {
            SingMesShow(2, 0x80080, 0, -1);
        }
        PageMemberShow(1);
        while (1) {
            HuPrcVSleep();
            SingHelpWinSet(0x2000B, 1);
            if (SingSelect.slotSel == 0) {
                SingMesShow(2, 0x8007E, 0, -1);
            } else {
                SingMesShow(2, 0x80080, 0, -1);
            }
            fn_1_2A51C();
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                fn_1_5934();
                ret = fn_1_16D30();
                if (ret == 3) {
                    return 3;
                }
                if (SingRankedNum > 3) {
                    if (lbl_1_bss_32 == SingRankedNum - 3) {
                        fn_1_56D8(1, -1, 332.0f, 210.0f, 0.0f, 122.0f);
                    } else if (lbl_1_bss_32 == 0) {
                        fn_1_56D8(2, -1, 332.0f, 210.0f, 0.0f, 122.0f);
                    } else {
                        fn_1_56D8(3, -1, 332.0f, 210.0f, 0.0f, 122.0f);
                    }
                }
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                ret = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                ret = 3;
                break;
            }
        }
        fn_1_5934();
        SingHelpWinClose();
        PageMemberShow(-1);
        if (ret == 3) {
            HuAudFXPlay(0x28);
            fn_1_7BBC(3);
            SingMesShow(2, 0x8006C, 1, -1);
            if (SingMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    if (ret != 3) {
        RankListSlide(0);
    }
    return ret;
}

s16 SingCourseSelect(s16 mode)
{
    s16 ret;
    RankRec *rec;

    SingSelect.slotSel = 0;
    if (SingSelect.mode == 0) {
        rec = &SingRecord[SingSelect.recNo];
        while (1) {
            rec->comCharNo = frandmod(12);
            if (rec->comCharNo == 10 && lbl_1_bss_35 == 0) {
                continue;
            }
            if (rec->comCharNo == 11 && lbl_1_bss_36 == 0) {
                continue;
            }
            if (rec->charNo != rec->comCharNo) {
                break;
            }
        }
    }
    if (mode == 0) {
        SingPageExec(fn_1_10660);
    } else if (mode == 1) {
        SingPageExec(fn_1_10C60);
    }
    while (1) {
        HuPrcVSleep();
        SingPageExec(fn_1_10584);
        SingHelpWinSet(0x20000, 1);
        fn_1_7BBC(2);
        if (lbl_1_bss_B64[SingSelect.courseNo] == 1) {
            if (SingSelect.mode == 0) {
                SingMesShow(2, 0x800A8, 0, -1);
            } else {
                SingMesShow(2, 0x8000A, 0, -1);
            }
        } else {
            SingMesShow(2, SingSelect.courseNo + 0x80082, 0, -1);
        }
        while (1) {
            HuPrcVSleep();
            if (lbl_1_bss_B64[SingSelect.courseNo] == 1) {
                if (SingSelect.mode == 0) {
                    SingMesShow(2, 0x800A8, 0, -1);
                } else {
                    SingMesShow(2, 0x8000A, 0, -1);
                }
            } else {
                SingMesShow(2, SingSelect.courseNo + 0x80082, 0, -1);
            }
            if (!SingPageStatGet()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                if (lbl_1_bss_B64[SingSelect.courseNo] == 1) {
                    HuAudFXPlay(0x29);
                    continue;
                }
                HuAudFXPlay(0x26);
                ret = 1;
                break;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                ret = 0;
                break;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                ret = 3;
                break;
            }
        }
        SingHelpWinClose();
        SingPageExec(fn_1_105BC);
        if (ret == 3) {
            HuAudFXPlay(0x28);
            fn_1_7BBC(3);
            SingMesShow(2, 0x8006C, 1, -1);
            if (SingMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    if (ret == 1) {
        SingPageExec(fn_1_10A78);
    } else if (ret == 0) {
        SingPageExec(fn_1_10EFC);
    }
    return ret;
}

s16 SingStartAsk(void)
{
    s16 ret;

    SingPageExec(fn_1_11100);
    while (TRUE) {
        HuPrcVSleep();
        fn_1_7BBC(2);
        SingMesShow(2, 0x80034, 1, -1);
        ret = SingMesChoiceGet(1, 1);
        if (ret == 0) {
            SingBoardStart();
            SingBoardReadF = 0;
            HuDataDirClose(0xB80000);
            HuPrcChildCreate(SingBoardReadProc, 0x100, 0x4000, 0, SingObjMan);
            fn_1_7BBC(1);
            SingMesShow(2, 0x8006B, 1, -1);
            HuPrcSleep(180);
            ret = 4;
            break;
        }
        if (ret == 1) {
            ret = 0;
            break;
        }
        if (ret == 2) {
            ret = 2;
            break;
        }
    }
    if (ret != 0) {
        SingMesWinClose();
    }
    SingPageExec(fn_1_111A8);
    return ret;
}

/* Leaves the menu: stops the ambient sound and plays the transition effect. */

s16 SingClose(void)
{
    if (SingAmbientSe[0] != -1) {
        HuAudFXStop(SingAmbientSe[0]);
        SingAmbientSe[0] = -1;
    }
    SingPassSeSet(0);
    SingBgHide(1);
    return 1;
}

s16 SingRankOld = -1;

/* Result page: works out the winner and the stars, tells the result, banks and saves, then asks to play again. */

s16 SingResult(s16 back)
{
    s16 ret;
    RankRec *rec;
    s16 bonus0;
    s16 bonus1;
    RankRec *rec2;

    SingRecordUpdate();
    SingSelect.winner = 0;
    SingSelect.turnNo = GwSystem.turnNo;
    SingSelect.starNum = 0;
    SingRankOld = SingRecord[SingSelect.recNo].rank;
    if (SingSelect.turnNo <= 0) {
        SingSelect.turnNo = 0;
    }
    if (SingSelect.turnNo >= 30) {
        SingSelect.turnNo = 30;
    }
    bonus0 = PlayerBonusGet(0);
    bonus1 = PlayerBonusGet(1);
    if (bonus0 == 0 && bonus1 == 0) {
        OSReport("DRAW!!\n");
        SingSelect.winner = -1;
    }
    if (bonus0 == -1 && bonus1 == -1) {
        OSReport("OVL RETURN!!\n");
        SingSelect.winner = 1;
    }
    if (bonus0 == 1) {
        SingSelect.winner = 0;
    }
    if (bonus1 == 1) {
        SingSelect.winner = 1;
    }
    if (SingSelect.mode == 0) {
        rec = SingRecordSel;
        if (bonus0 == 1) {
            SingSelect.starNum += 500;
        }
        SingSelect.starNum += GwPlayer[0].walkTotal;
        SingSelect.starNum += GwPlayer[1].walkTotal;
    } else {
        rec = SingRecordSel;
        rec2 = SingRecordSel + 1;
        SingSelect.starNum += GwPlayer[0].walkTotal;
        SingSelect.starNum += GwPlayer[1].walkTotal;
    }
    SingPageExec(fn_1_11538);
    fn_1_7BBC(2);
    SingMesShow(2, 0x8009A, 1, -1);
    SingMesKeyWait();
    SingPageExec(fn_1_11688);
    fn_1_7BBC(2);
    if (SingSelect.mode == 1) {
        if (SingSelect.winner != -1) {
            if (SingSelect.winner == 0) {
                SingMesInsert(2, (u32)rec->text[0], 0);
            } else {
                SingMesInsert(2, (u32)rec2->text[0], 0);
            }
        }
    } else if (SingSelect.winner != -1) {
        if (SingSelect.winner == 0) {
            SingMesInsert(2, (u32)rec->text[0], 0);
        } else {
            SingMesInsert(2, rec->comCharNo + 0x10000, 0);
        }
    }
    if (SingSelect.winner == -1) {
        SingMesShow(2, 0x8009B, 1, -1);
        SingMesKeyWait();
    } else {
        SingMesShow(2, 0x80088, 1, -1);
        SingMesKeyWait();
    }
    SingPageExec(fn_1_115E0);
    if (SingSelect.mode == 1) {
        GWBankStarAdd(SingSelect.starNum);
        SingSave();
        SingSelect.starNum = 0;
        fn_1_7BBC(2);
        SingMesShow(2, 0x80089, 1, -1);
        ret = SingMesChoiceGet(1, 1);
        if (ret == 0) {
            ret = 1;
        } else {
            ret = 0;
        }
    } else {
        ret = 1;
    }
    return ret;
}

/* Gives the completion reward once, when all six boards of the record are cleared. */

s32 SingNewRecord(s16 a0)
{
    SingRecordUpdate();
    SingPageExec(fn_1_11930);
    if (a0 == 0) {
        fn_1_7BBC(2);
        SingMesShow(2, 0x8008A, 1, -1);
        SingMesKeyWait();
    } else {
        fn_1_7BBC(2);
        SingMesShow(2, 0x8009C, 1, -1);
        SingMesKeyWait();
    }
    fn_1_218F4();
    fn_1_7BBC(2);
    SingMesShow(2, 0x8008B, 1, -1);
    SingMesKeyWait();
    SingPageExec(fn_1_11C3C);
    return 1;
}

static inline void ShowRankBar(void)
{
    s16 grp = 31;

    HuSprAttrSet(SingGrp[grp], 0, 4);
    HuSprAttrSet(SingGrp[grp], 1, 4);
    HuSprAttrReset(SingGrp[grp], 1, 4);
}

static inline void HideRankBar(void)
{
    s16 grp = 31;

    HuSprAttrSet(SingGrp[grp], 0, 4);
    HuSprAttrSet(SingGrp[grp], 1, 4);
}

s16 SingRankSlotGet(s16 mode)
{
    s16 i;

    SingRecordUpdate();
    for (i = 0; i < 6; i++) {
        if (!SingRecord[SingSelect.recNo].clear[i]) {
            break;
        }
    }
    if (i != 6) {
        return 1;
    }
    for (i = 0; i < 8; i++) {
        if (SingSelect.recNo == SingRankOrder[i]) {
            break;
        }
    }
    OSReport("RANK :: %d\n", i);
    lbl_1_bss_32 = i;
    if (lbl_1_bss_32 >= SingRankedNum - 3) {
        lbl_1_bss_32 = SingRankedNum - 3;
    }
    if (lbl_1_bss_32 <= 0) {
        lbl_1_bss_32 = 0;
    }
    OSReport("G_CURSOR :: %d\n", lbl_1_bss_32);
    lbl_1_bss_30 = i - lbl_1_bss_32;
    if (lbl_1_bss_30 >= 2) {
        lbl_1_bss_30 = 2;
    }
    if (lbl_1_bss_30 <= 0) {
        lbl_1_bss_30 = 0;
    }
    OSReport("L_CURSOR :: %d\n", lbl_1_bss_30);
    if (mode == 0) {
        fn_1_7BBC(2);
        SingMesShow(2, 0x8009E, 1, -1);
        SingMesKeyWait();
    }
    ShowRankBar();
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_2A0F8(1, i, 30);
    }
    if (mode == 0) {
        fn_1_7BBC(1);
        SingMesShow(2, 0x8009F, 1, -1);
        SingMesKeyWait();
    } else if (SingRankOld == SingRecord[SingSelect.recNo].rank) {
        fn_1_7BBC(2);
        SingMesShow(2, 0x800A0, 1, -1);
        SingMesKeyWait();
    } else {
        fn_1_7BBC(1);
        SingMesShow(2, 0x8008C, 1, -1);
        SingMesKeyWait();
    }
    if (SingRecord[SingSelect.recNo].rank == 0 && lbl_1_bss_38 == 0) {
        HuAudSStreamPauseFadeOut(0, 1, 1000);
        lbl_1_bss_38 = 1;
    }
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_2A0F8(0, i, 30);
    }
    HideRankBar();
    return 1;
}

/* Comment entry after a cleared record. */

s16 fn_1_1A1D4(s16 a0)
{
    s16 ret;
    s16 no;

    no = SingRecord[SingSelect.recNo].charNo;
    if (no <= 0) {
        no = 0;
    }
    if (no >= 11) {
        no = 11;
    }
    fn_1_12B4(a0, 2, 0);
    fn_1_354(SingRecord[SingSelect.recNo].text[3]);
    HuPrcVSleep();
    SingHelpWinSet(0x20003, 1);
    SingMesShow(2, 0x8008E, 0, -1);
    while (1) {
        HuPrcVSleep();
        ret = fn_1_1784();
        if (ret == 3) {
            HuAudFXPlay(0x27);
            fn_1_9AC(no * 3 + 0x800AB);
            HuPrcSleep(30);
            ret = 1;
            break;
        }
        if (ret == 2) {
            HuAudFXPlay(0x27);
            SingRecord[SingSelect.recNo].commentF = 1;
            ret = 1;
            break;
        }
        if (ret == 4) {
            ret = 0;
            break;
        }
    }
    SingHelpWinClose();
    if (ret == 1) {
        fn_1_34F0();
    }
    if (ret == 1) {
        fn_1_15F0(1);
    } else {
        fn_1_15F0(0);
    }
    return ret;
}

s16 SingRankUp(s16 a0, s16 a1)
{
    s16 i;
    s16 ret;

    SingRecordUpdate();
    for (i = 0; i < 6; i++) {
        if (!SingRecord[SingSelect.recNo].clear[i]) {
            break;
        }
    }
    if (i != 6) {
        return 1;
    }
    if (SingRecord[SingSelect.recNo].rank != 0) {
        fn_1_7BBC(2);
        SingMesShow(2, 0x800A1, 1, -1);
        SingMesKeyWait();
        return 1;
    }
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_1F8B0(1, i, 30, SingSelect.recNo);
    }
    fn_1_7B24(3, 10.0f, HU3D_MOTATTR_LOOP, -1);
    if (lbl_1_bss_38 == 1) {
        if (GWSaveFlagGet(5)) {
            HuAudJinglePlay(93);
            HuPrcSleep(360);
        } else {
            HuAudJinglePlay(110);
            HuPrcSleep(300);
        }
        HuAudSStreamPauseFadeOut(0, 0, 1000);
        lbl_1_bss_38 = 0;
    }
    HuAudFXPlay(0x347);
    if (SingRankOld == SingRecord[SingSelect.recNo].rank) {
        SingMesShow(2, 0x800A3, 1, -1);
        SingMesKeyWait();
    } else {
        SingMesShow(2, 0x800A2, 1, -1);
        SingMesKeyWait();
    }
    while (1) {
        HuPrcVSleep();
        SingMesShow(2, 0x8008D, 1, -1);
        ret = SingMesChoiceGet(1, 1);
        if (ret != 0) {
            break;
        }
        ret = fn_1_1A1D4(0);
        if (ret == 1) {
            fn_1_1F840(SingSelect.recNo);
            break;
        }
    }
    SingMesShow(2, 0x8008F, 1, -1);
    SingMesKeyWait();
    fn_1_7B24(0, 10.0f, HU3D_MOTATTR_LOOP, -1);
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        fn_1_1F8B0(0, i, 30, SingSelect.recNo);
    }
    return 1;
}

s16 SingEndingCheck(void)
{
    s16 i;

    SingEndingF = 0;
    SingRecordUpdate();
    for (i = 0; i < 5; i++) {
        if (SingRecord[SingSelect.recNo].clear[i] == 0) {
            break;
        }
    }
    if (i != 5) {
        return 1;
    }
    if (SingRecord[SingSelect.recNo].clear[5] != 0) {
        return 1;
    }
    if (SingRecord[SingSelect.recNo].endingF == 1) {
        return 1;
    }
    SingMesWinClose();
    SingEndingExec();
    SingRecord[SingSelect.recNo].endingF = 1;
    SingEndingF = 1;
    return 1;
}

/* Counts the play, banks the earned stars, saves, then asks whether to play again. */

s16 SingAgainAsk(void)
{
    s16 ret;
    s16 i;
    RankRec *rec;

    SingMesWinClose();
    HuPrcSleep(30);
    if (SingEndingF == 0) {
        rec = &SingRecord[SingSelect.recNo];
        rec->playNum[SingSelect.courseNo]++;
        for (i = 0; i < 6; i++) {
            if (rec->bestTurn[i] <= 0) {
                rec->bestTurn[i] = 0;
            }
            if (rec->bestTurn[i] >= 99) {
                rec->bestTurn[i] = 99;
            }
            if (rec->playNum[i] <= 0) {
                rec->playNum[i] = 0;
            }
            if (rec->playNum[i] >= 99) {
                rec->playNum[i] = 99;
            }
        }
        GWBankStarAdd(SingSelect.starNum);
        SingSave();
        SingSelect.starNum = 0;
        HuPrcSleep(30);
    }
    fn_1_7BBC(2);
    SingMesShow(2, 0x80089, 1, -1);
    ret = SingMesChoiceGet(1, 1);
    if (ret == 0) {
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

/* The menu as a state machine. Returns 0: leave, 1 or 2: start the board. */
s16 SingMenuMain(void)
{
    s16 back;
    s16 ret;
    s16 state;

    ret = 0;
    state = 0x14;
    back = 0;
    SingEndingF = 0;
    SingOpen();
    SingGreeting();
    if (SingEvtNo == 0) {
        state = 0x14;
        back = 0;
    } else {
        state = 0x1F4;
        back = 0;
    }
    while (1) {
        HuPrcVSleep();
        switch (state) {
            case 0x14:
                ret = SingAskPlay();
                if (ret == 1) {
                    back = 0;
                    state = 0x1E;
                }
                break;
            case 0x1E:
                ret = SingModeSelect(back);
                if (ret == 1) {
                    back = 0;
                    state = 0x28;
                }
                if (ret == 0) {
                    back = 1;
                    state = 0x14;
                }
                break;
            case 0x28:
                if (back == 1) {
                    back = 1;
                    state = 0x1E;
                    break;
                }
                if (SingSelect.mode == 1) {
                    back = 0;
                    state = 0x64;
                }
                if (SingSelect.mode == 0) {
                    back = 0;
                    state = 0xC8;
                }
                if (SingSelect.mode == 2) {
                    back = 0;
                    state = 0x12C;
                }
                break;
            case 0x64:
                ret = SingRecordSelectDuel1(back);
                if (ret == 1) {
                    back = 0;
                    state = 0x6E;
                }
                if (ret == 0) {
                    back = 1;
                    state = 0x28;
                }
                break;
            case 0x6E:
                ret = SingRecordSelectDuel2(back);
                if (ret == 1) {
                    back = 0;
                    state = 0x78;
                }
                if (ret == 0) {
                    back = 1;
                    state = 0x64;
                }
                break;
            case 0x78:
                ret = SingCourseSelect(back);
                if (ret == 1) {
                    back = 0;
                    state = 0x82;
                }
                if (ret == 0) {
                    back = 1;
                    state = 0x6E;
                }
                break;
            case 0x82:
                ret = SingStartAsk();
                if (ret == 2) {
                    back = 0;
                    state = 0x1E;
                }
                if (ret == 0) {
                    back = 1;
                    state = 0x78;
                }
                break;
            case 0xC8:
                ret = SingRecordSelectSolo(back);
                if (ret == 1) {
                    back = 0;
                    state = 0xE6;
                }
                if (ret == 0) {
                    back = 1;
                    state = 0x28;
                }
                break;
            case 0xD2:
                break;
            case 0xDC:
                break;
            case 0xE6:
                ret = SingCourseSelect(back);
                if (ret == 1) {
                    back = 0;
                    state = 0xF0;
                }
                if (ret == 0) {
                    back = 1;
                    state = 0xC8;
                }
                break;
            case 0xF0:
                ret = SingStartAsk();
                if (ret == 2) {
                    back = 0;
                    state = 0x1E;
                }
                if (ret == 0) {
                    back = 1;
                    state = 0xE6;
                }
                break;
            case 0x12C:
                ret = SingRankTop(back);
                if (ret == 1) {
                    back = 0;
                    state = 0x136;
                }
                if (ret == 0) {
                    back = 1;
                    state = 0x28;
                }
                break;
            case 0x136:
                ret = SingRankList(back);
                if (ret == 0) {
                    back = 1;
                    state = 0x12C;
                }
                break;
            case 0x1F4:
                ret = SingResult(back);
                if (ret == 1) {
                    if (SingSelect.mode == 1) {
                        back = 1;
                        state = 0x78;
                    }
                    if (SingSelect.mode == 0) {
                        back = 0;
                        state = 0x1FE;
                    }
                }
                if (ret == 0) {
                    back = 1;
                    state = 0x1E;
                }
                break;
            case 0x1FE:
                if (SingSelect.winner == 0) {
                    if (SingRecord[SingSelect.recNo].clear[SingSelect.courseNo] == 0 || SingRecord[SingSelect.recNo].bestTurn[SingSelect.courseNo] > SingSelect.turnNo) {
                        if (SingRecord[SingSelect.recNo].clear[SingSelect.courseNo] == 0) {
                            back = 0;
                        } else {
                            back = 1;
                        }
                        SingPageExec(fn_1_117E8);
                        lbl_1_bss_38 = 0;
                        SingNewRecord(back);
                        SingRankUp(back, SingRankSlotGet(back));
                        if (lbl_1_bss_38 == 1) {
                            HuAudSStreamPause(0, 0);
                            lbl_1_bss_38 = 0;
                        }
                        SingPageExec(fn_1_1188C);
                    } else {
                        fn_1_7BBC(2);
                        SingMesShow(2, 0x8009D, 1, -1);
                        SingMesKeyWait();
                    }
                    SingEndingCheck();
                }
                ret = SingAgainAsk();
                if (ret == 1) {
                    back = 1;
                    state = 0xE6;
                }
                if (ret == 0) {
                    back = 1;
                    state = 0x1E;
                }
                break;
        }
        if (ret == 3) {
            return 0;
        }
        if (ret == 4) {
            SingClose();
            return 1;
        }
        if (ret == 5) {
            SingClose();
            return 2;
        }
    }
}

/* Particle hook: sparks drop from above, drift on a sine path and fade out. */
void SingConfettiHook(HU3D_MODEL *model, FxWork *work)
{
    s16 i;
    s16 color;
    s16 num = 0;
    FxEnt *ent = NULL;
    u8 colorTbl[4][4] = { { 0xFF, 0x80, 0x80, 0xFF }, { 0xFF, 0xFF, 0x00, 0xFF }, { 0x00, 0x80, 0xFF, 0xFF }, { 0x80, 0xFF, 0x80, 0xFF } };
    f32 val;

    work->attr = 0x29;
    work->state++;
    work->state %= 2;
    for (i = 0, ent = work->ent; i < work->cnt; i++, ent++) {
        if (ent->on == 0 && num == 0 && work->state == 0) {
            num++;
            ent->on = 1;
            ent->pos[0] = 800.0f * frandf() - 400.0f;
            ent->pos[1] = 1000.0f;
            ent->pos[2] = 500.0f * frandf() - 250.0f;
            ent->vel[0] = 0.0f;
            ent->vel[1] = 0.0f;
            ent->vel[2] = 0.0f;
            val = 15.0f + 5.0f * frandf();
            ent->scale[0] = val;
            ent->scale[1] = val;
            ent->scale[2] = val;
            ent->unk2C[0][0] = ent->unk2C[0][1] = 0.02f * frandf();
            ent->unk2C[1][0] = ent->unk2C[1][1] = 0.02f * frandf();
            ent->unk2C[2][0] = ent->unk2C[2][1] = 0.02f * frandf();
            ent->unk2C[3][0] = ent->unk2C[3][1] = 0.02f * frandf();
            color = frandmod(4);
            ent->color[0] = colorTbl[color][0];
            ent->color[1] = colorTbl[color][1];
            ent->color[2] = colorTbl[color][2];
            ent->color[3] = 255;
            ent->time = 0;
            ent->dur = frandmod(180) + 180;
            ent->state = 1;
            ent->start[0] = 20.0f * frandf() - 10.0f;
            ent->start[1] = 20.0f * frandf() - 10.0f;
            ent->start[2] = 20.0f * frandf() - 10.0f;
            ent->end[0] = 5.0f * frandf() - 2.0f;
            ent->end[1] = 5.0f * frandf() - 2.0f;
            ent->end[2] = 5.0f * frandf() - 2.0f;
            ent->rotVel[0] = 0.0f;
            ent->rotVel[1] = 0.0f;
            ent->rotVel[2] = 0.0f;
            ent->period[0] = 180.0f + 180.0f * frandf();
            ent->period[1] = 180.0f + 180.0f * frandf();
            ent->period[2] = 180.0f + 180.0f * frandf();
        } else if (ent->state == 3) {
            ent->on = 0;
        } else if (ent->state == 2) {
            ent->vel[0] = ent->period[0] = SingAverage(ent->period[0], 90.0f, 5);
            ent->vel[1] = ent->period[1] = SingAverage(ent->period[1], 0.0f, 5);
            ent->vel[2] = ent->period[2] = SingAverage(ent->period[2], 0.0f, 5);
            ent->color[3] = SingLerp(255.0f, 0.0f, ent->time, ent->dur);
            if (++ent->time > ent->dur) {
                ent->state = 3;
            }
        } else if (ent->state == 1) {
            ent->pos[1] = SingLerp(1000.0f, 0.0f, ent->time, ent->dur);
            ent->pos[0] += fn_1_2CFD0(0.0f, ent->end[0], ent->rotVel[0], ent->period[0]);
            ent->pos[1] += fn_1_2CFD0(0.0f, ent->end[1], ent->rotVel[1], ent->period[1]);
            ent->pos[2] += fn_1_2CFD0(0.0f, ent->end[2], ent->rotVel[2], ent->period[2]);
            ent->vel[0] += 5.0f * ent->end[0];
            ent->vel[1] += 5.0f * ent->end[1];
            ent->vel[2] += 5.0f * ent->end[2];
            if (ent->vel[0] >= 180.0f) {
                ent->vel[0] -= 360.0f;
            }
            if (ent->vel[1] >= 180.0f) {
                ent->vel[1] -= 360.0f;
            }
            if (ent->vel[2] >= 180.0f) {
                ent->vel[2] -= 360.0f;
            }
            if (ent->vel[0] < -180.0f) {
                ent->vel[0] += 360.0f;
            }
            if (ent->vel[1] < -180.0f) {
                ent->vel[1] += 360.0f;
            }
            if (ent->vel[2] < -180.0f) {
                ent->vel[2] += 360.0f;
            }
            if ((ent->rotVel[0] += 1.0f) > ent->period[0]) {
                ent->rotVel[0] = 0.0f;
                ent->period[0] = 180.0f + 180.0f * frandf();
            }
            if ((ent->rotVel[1] += 1.0f) > ent->period[1]) {
                ent->rotVel[1] = 0.0f;
                ent->period[1] = 180.0f + 180.0f * frandf();
            }
            if ((ent->rotVel[2] += 1.0f) > ent->period[2]) {
                ent->rotVel[2] = 0.0f;
                ent->period[2] = 180.0f + 180.0f * frandf();
            }
            if (++ent->time > ent->dur) {
                ent->time = 0;
                ent->dur = frandmod(30) + 30;
                ent->state = 2;
                ent->period[0] = ent->vel[0];
                ent->period[1] = ent->vel[1];
                ent->period[2] = ent->vel[2];
            }
        }
    }
}

void SingStarHook(HU3D_MODEL *model, FxWork *work)
{
    s16 i;
    s16 color;
    s16 num = 0;
    FxEnt *ent = NULL;
    u8 colorTbl[4][4] = { { 0xFF, 0x80, 0x80, 0xFF }, { 0xFF, 0xFF, 0x00, 0xFF }, { 0x00, 0x80, 0xFF, 0xFF }, { 0x80, 0xFF, 0x80, 0xFF } };
    f32 val;

    work->attr = 0x29;
    work->state++;
    work->state %= 2;
    for (i = 0, ent = work->ent; i < work->cnt; i++, ent++) {
        if ((ent->on == 0 && num == 0 && work->state == 0) || work->variant == 0) {
            num++;
            ent->on = 1;
            ent->pos[0] = 0.0f;
            ent->pos[1] = 400.0f;
            ent->pos[2] = -500.0f;
            ent->vel[0] = 0.0f;
            ent->vel[1] = 0.0f;
            ent->vel[2] = 0.0f;
            val = 150.0f + 50.0f * frandf();
            ent->scale[0] = val;
            ent->scale[1] = val;
            ent->scale[2] = val;
            ent->unk2C[0][0] = ent->unk2C[0][1] = 0.02f * frandf();
            ent->unk2C[1][0] = ent->unk2C[1][1] = 0.02f * frandf();
            ent->unk2C[2][0] = ent->unk2C[2][1] = 0.02f * frandf();
            ent->unk2C[3][0] = ent->unk2C[3][1] = 0.02f * frandf();
            color = frandmod(4);
            ent->color[0] = colorTbl[color][0];
            ent->color[1] = colorTbl[color][1];
            ent->color[2] = colorTbl[color][2];
            ent->color[3] = 255;
            ent->time = 0;
            ent->dur = frandmod(120) + 60;
            ent->state = 1;
            ent->start[0] = 0.0f;
            ent->start[1] = 400.0f;
            ent->start[2] = 50.0f * frandf() - 25.0f - 500.0f;
            val = 360.0f * frandf();
            ent->end[0] = 2000.0 * sin(M_PI * val / 180.0);
            ent->end[1] = 400.0 + 2000.0 * cos(M_PI * val / 180.0);
            ent->end[2] = 50.0f * frandf() - 25.0f - 500.0f;
            ent->rotVel[0] = 0.0f;
            ent->rotVel[1] = 0.0f;
            ent->rotVel[2] = 20.0f * frandf() - 10.0f;
        } else if (ent->state == 2) {
            ent->on = 0;
        } else if (ent->state == 1) {
            ent->pos[0] = SingEaseOut(ent->start[0], ent->end[0], ent->time, ent->dur);
            ent->pos[1] = SingEaseOut(ent->start[1], ent->end[1], ent->time, ent->dur);
            ent->pos[2] = SingEaseOut(ent->start[2], ent->end[2], ent->time, ent->dur);
            ent->vel[0] += ent->rotVel[0];
            ent->vel[1] += ent->rotVel[1];
            ent->vel[2] += ent->rotVel[2];
            if (++ent->time > ent->dur) {
                ent->state = 2;
            }
        }
    }
    work->variant = 1;
}

s16 lbl_1_data_874 = -1;

/* Shows or hides the confetti and restarts it. */
void SingEffectShow(s16 show)
{
    HU3D_MODEL *model = &Hu3DData[lbl_1_data_874];
    FxWork *work = NULL;
    FxEnt *ent = NULL;
    s16 i;

    if (show == 0) {
        Hu3DModelAttrSet(lbl_1_data_874, 1);
        Hu3DBloomSet(FALSE);
    } else {
        Hu3DModelAttrReset(lbl_1_data_874, 1);
        Hu3DBloomSet(TRUE);
    }
    work = model->hookData;
    work->state = 0;
    work->variant = 0;
    for (i = 0, ent = work->ent; i < work->cnt; i++, ent++) {
        ent->on = 0;
    }
}

/* Creates the confetti model (stars instead when save flag 5 is set). */

void SingEffectInit(void)
{
    ANIMDATA *anim;
    s16 model;

    if (lbl_1_bss_37 == 0) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80046, HU_MEMNUM_OVL, 2));
        model = SingParticleCreate(anim, 255, (HU3D_PARTICLE_HOOK)SingConfettiHook, 1);
        Hu3DModelAttrSet(model, 1);
        Hu3DModelLayerSet(model, 6);
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80045, HU_MEMNUM_OVL, 2));
        model = SingParticleCreate(anim, 255, (HU3D_PARTICLE_HOOK)SingStarHook, 1);
        Hu3DModelAttrSet(model, 1);
        Hu3DModelLayerSet(model, 5);
    }
    lbl_1_data_874 = model;
    SingEffectShow(0);
}

/* Places the 2 or 3 digit sprites of a number around x, w apart; center keeps the full width. */

void fn_1_1DB74(s16 grp, s16 no, s16 digits, s16 val, s16 x, s16 y, s16 w, s16 center)
{
    s16 x2;
    s16 x1;
    s16 max;
    s16 x0;

    x0 = 10000;
    x1 = 10000;
    x2 = 10000;

    if (val < 0) {
        return;
    }
    if (digits == 3) {
        max = 999;
    } else {
        max = 99;
    }
    if (val <= 0) {
        val = 0;
    }
    if (val >= max) {
        val = max;
    }
    if (center == 0) {
        if (val >= 100) {
            x0 = (f32)x - (f32)w;
            x1 = x;
            x2 = (f32)x + (f32)w;
        } else if (val >= 10) {
            x1 = x - 0.5f * w;
            x2 = x + 0.5f * w;
        } else {
            x2 = x;
        }
    } else if (digits == 3) {
        x0 = (f32)x - (f32)w;
        x1 = x;
        x2 = (f32)x + (f32)w;
    } else {
        x1 = x - 0.5f * w;
        x2 = x + 0.5f * w;
    }
    if (digits == 3) {
        HuSprPosSet(grp, no + 0, x0, y);
        HuSprPosSet(grp, no + 1, x1, y);
        HuSprPosSet(grp, no + 2, x2, y);
    } else {
        HuSprPosSet(grp, no + 0, x1, y);
        HuSprPosSet(grp, no + 1, x2, y);
    }
}

/* Sets the 2 or 3 digit sprites of a number; leading zeros are hidden. */

void fn_1_1E188(s16 grp, s16 no, s16 digits, s16 val)
{
    s16 rest;
    s16 d100;
    s16 d10;
    s16 max;
    s16 d1;

    if (val < 0) {
        return;
    }
    if (digits == 3) {
        max = 999;
    } else {
        max = 99;
    }
    if (val <= 0) {
        val = 0;
    }
    if (val >= max) {
        val = max;
    }
    rest = val;
    d100 = rest / 100;
    rest = val - d100 * 100;
    d10 = rest / 10;
    rest = val;
    d1 = rest % 10;
    if (digits == 3) {
        HuSprAttrReset(grp, no + 0, 4);
        HuSprAttrReset(grp, no + 1, 4);
        HuSprAttrReset(grp, no + 2, 4);
        if (d100 == 0) {
            HuSprAttrSet(grp, no + 0, 4);
        } else {
            HuSprBankSet(grp, no + 0, d100);
        }
        if (d100 == 0 && d10 == 0) {
            HuSprAttrSet(grp, no + 1, 4);
        } else {
            HuSprBankSet(grp, no + 1, d10);
        }
        HuSprBankSet(grp, no + 2, d1);
    } else {
        HuSprAttrReset(grp, no + 0, 4);
        HuSprAttrReset(grp, no + 1, 4);
        if (d10 == 0) {
            HuSprAttrSet(grp, no + 0, 4);
        } else {
            HuSprBankSet(grp, no + 0, d10);
        }
        HuSprBankSet(grp, no + 1, d1);
    }
}

HUWINID SingWinCreate(s16 w, s16 h, s16 pri)
{
    HUWINID winId;
    HUWIN *win;

    winId = HuWinExCreateFrame(0.0f, 0.0f, w, h, -1, 0);
    HuWinHomeClear(winId);
    HuWinDispOff(winId);
    HuWinPriSet(winId, pri);
    HuWinBGTPLvlSet(winId, 0.0f);
    win = &winData[winId];
    win->mesRectX = 0;
    win->mesRectY = 0;
    OSReport("DUEL WINDOW : %3d\n", winId);
    return winId;
}

void fn_1_1E490(HUWINID winId, s16 flag)
{
    HUWIN *win = &winData[winId];

    if (flag == 1) {
        win->mesCol = 0;
        win->mesColShadow = 7;
    } else {
        win->mesCol = 7;
        win->mesColShadow = 0;
    }
    win->attr |= 0x80;
}

/* Shows a message in a window, dark on light or light on dark, optionally centered. */

void fn_1_1E4F4(HUWINID win, u32 mess, s16 dark, s16 center)
{
    HuWinDispOn(win);
    if (center) {
        HuWinAttrSet(win, HUWIN_ATTR_ALIGN_CENTER);
    }
    if (dark) {
        fn_1_1E490(win, 1);
    } else {
        fn_1_1E490(win, 0);
    }
    HuWinMesSet(win, mess);
    HuWinMesSpeedSet(win, 0);
}

void fn_1_1E5E0(HUWINID win, u32 mess, s16 dark, s16 center)
{
    HuWinDispOn(win);
    if (center) {
        HuWinAttrSet(win, HUWIN_ATTR_ALIGN_CENTER);
    }
    HuWinMesSet(win, mess);
    HuWinMesSpeedSet(win, 0);
}

void fn_1_1E648(HUWINID winId, u32 mess, s16 flag)
{
    HuWinDispOn(winId);
    HuWinAttrSet(winId, 0x800);
    if (flag != 0) {
        fn_1_1E490(winId, 1);
    } else {
        fn_1_1E490(winId, 0);
    }
    HuWinMesSet(winId, mess);
    HuWinMesSpeedSet(winId, 0);
}

void fn_1_1E724(HUWINID obj)
{
    HuWinHomeClear(obj);
    HuWinDispOff(obj);
}

void fn_1_1E75C(s16 charNo)
{
    s16 i;

    for (i = 0; i < 3; i++) {
        if (((ResultWork *)lbl_1_bss_AEC)->model[i] != -1) {
            Hu3DModelKill(((ResultWork *)lbl_1_bss_AEC)->model[i]);
        }
        if (((ResultWork *)lbl_1_bss_AEC)->motion[i] != -1) {
            Hu3DMotionKill(((ResultWork *)lbl_1_bss_AEC)->motion[i]);
        }
        ((ResultWork *)lbl_1_bss_AEC)->model[i] = -1;
        ((ResultWork *)lbl_1_bss_AEC)->motion[i] = -1;
    }
    charNo %= 12;
    ((ResultWork *)lbl_1_bss_AEC)->model[0] = Hu3DModelCreate(HuDataSelHeapReadNum(charNo + 0xB80064, HU_MEMNUM_OVL, 2));
    ((ResultWork *)lbl_1_bss_AEC)->motion[0] = Hu3DJointMotion(((ResultWork *)lbl_1_bss_AEC)->model[0], HuDataSelHeapReadNum(charNo + 0xB80070, HU_MEMNUM_OVL, 2));
    if (lbl_1_bss_37 == 0) {
        ((ResultWork *)lbl_1_bss_AEC)->model[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB8000B, HU_MEMNUM_OVL, 2));
        ((ResultWork *)lbl_1_bss_AEC)->motion[1] = Hu3DJointMotion(((ResultWork *)lbl_1_bss_AEC)->model[1], HuDataSelHeapReadNum(0xB8000C, HU_MEMNUM_OVL, 2));
    } else {
        ((ResultWork *)lbl_1_bss_AEC)->model[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB8000D, HU_MEMNUM_OVL, 2));
        ((ResultWork *)lbl_1_bss_AEC)->motion[1] = Hu3DJointMotion(((ResultWork *)lbl_1_bss_AEC)->model[1], HuDataSelHeapReadNum(0xB8000E, HU_MEMNUM_OVL, 2));
    }
    for (i = 0; i < 3; i++) {
        if (((ResultWork *)lbl_1_bss_AEC)->model[i] != -1) {
            Hu3DModelPosSet(((ResultWork *)lbl_1_bss_AEC)->model[i], 0.0f, 100.0f, 0.0f);
            Hu3DModelRotSet(((ResultWork *)lbl_1_bss_AEC)->model[i], 15.0f, 0.0f, 0.0f);
            Hu3DModelScaleSet(((ResultWork *)lbl_1_bss_AEC)->model[i], 3.0f, 3.0f, 3.0f);
            if (lbl_1_bss_37 == 1) {
                Hu3DModelLayerSet(((ResultWork *)lbl_1_bss_AEC)->model[i], 6);
                Hu3DModelAttrSet(((ResultWork *)lbl_1_bss_AEC)->model[i], 1);
            } else {
                Hu3DModelLayerSet(((ResultWork *)lbl_1_bss_AEC)->model[i], 5);
                Hu3DModelAttrSet(((ResultWork *)lbl_1_bss_AEC)->model[i], 1);
            }
            Hu3DMotionShiftSet(((ResultWork *)lbl_1_bss_AEC)->model[i], ((ResultWork *)lbl_1_bss_AEC)->motion[i], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        }
    }
    if (lbl_1_bss_37 == 1) {
        Hu3DModelPosSet(((ResultWork *)lbl_1_bss_AEC)->model[1], 0.0f, 400.0f, -100.0f);
        Hu3DModelScaleSet(((ResultWork *)lbl_1_bss_AEC)->model[1], 3.5f, 3.5f, 3.5f);
    }
    if (((ResultWork *)lbl_1_bss_AEC)->model[0] != -1) {
        Hu3DMotionShiftStartEndSet(((ResultWork *)lbl_1_bss_AEC)->model[0], 30.0f, 90.0f);
    }
}

void fn_1_1EC3C(s16 show)
{
    s16 i;

    for (i = 0; i < 3; i++) {
        if (((ResultWork *)lbl_1_bss_AEC)->model[i] != -1) {
            if (show) {
                Hu3DModelAttrReset(((ResultWork *)lbl_1_bss_AEC)->model[i], 1);
            } else {
                Hu3DModelAttrSet(((ResultWork *)lbl_1_bss_AEC)->model[i], 1);
            }
        }
    }
}

void fn_1_1ECEC(void)
{
    Vec pos;
    Vec winPos;

    SingGrpInfoGet(lbl_1_bss_AEC[1], &pos, NULL);
    winPos.x = pos.x - 84.0f;
    winPos.y = pos.y - 12.0f;
    HuWinPosSet(lbl_1_bss_AEC[2], winPos.x, winPos.y);
    SingGrpMemberInfoGet(lbl_1_bss_AEC[0], &pos, NULL, 1);
    winPos.x = pos.x - 105.0f;
    winPos.y = pos.y - 19.0f;
    HuWinPosSet(lbl_1_bss_AEC[3], winPos.x, winPos.y);
}

typedef struct PageRgb_s {
    /* 0x0 */ u8 c[4][4];
} PageRgb;

void fn_1_1EE88(void)
{
    PageRgb color = { { { 0xE5, 0x1E, 0x46, 0xFF }, { 0x0F, 0x25, 0xED, 0xFF }, { 0x03, 0x7F, 0x3C, 0xFF }, { 0xDF, 0xD5, 0x25, 0xFF } } };
    s16 grp;
    s16 spr;
    s16 win;
    ANIMDATA *anim;
    s16 model;

    grp = lbl_1_bss_AEC[0] = HuSprGrpCreate(20);
    spr = HuSprCreate(SingAnim[51], 900, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    spr = HuSprCreate(SingAnim[40], 700, 0);
    HuSprGrpMemberSet(grp, 1, spr);
    spr = HuSprCreate(SingAnim[62], 900, 0);
    HuSprGrpMemberSet(grp, 2, spr);
    HuSprPosSet(grp, 0, 288.0f, 240.0f);
    HuSprScaleSet(grp, 0, 50.0f, 50.0f);
    HuSprTPLvlSet(grp, 0, 0.0f);
    HuSprDrawNoSet(grp, 0, 0x40);
    grp = lbl_1_bss_AEC[1] = HuSprGrpCreate(20);
    spr = HuSprCreate(SingAnim[38], 800, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    spr = HuSprCreate(SingAnim[63], 700, 0);
    HuSprGrpMemberSet(grp, 1, spr);
    spr = HuSprCreate(SingAnim[64], 800, 0);
    HuSprGrpMemberSet(grp, 2, spr);
    spr = HuSprCreate(SingAnim[64], 800, 0);
    HuSprGrpMemberSet(grp, 3, spr);
    spr = HuSprCreate(SingAnim[64], 800, 0);
    HuSprGrpMemberSet(grp, 4, spr);
    spr = HuSprCreate(SingAnim[49], 800, 0);
    HuSprGrpMemberSet(grp, 5, spr);
    HuSprPosSet(grp, 0, 144.0f, 0.0f);
    HuSprPosSet(grp, 1, -126.0f, -6.0f);
    HuSprColorSet(grp, 0, color.c[3][0], color.c[3][1], color.c[3][2]);
    win = lbl_1_bss_AEC[2] = SingWinCreate(168, 32, 700);
    lbl_1_bss_AEC[3] = win = SingWinCreate(210, 32, 700);
    lbl_1_bss_AEC[4] = -1;
    lbl_1_bss_AEC[5] = -1;
    lbl_1_bss_AEC[6] = -1;
    lbl_1_bss_AEC[12] = -1;
    lbl_1_bss_AEC[13] = -1;
    lbl_1_bss_AEC[14] = -1;
    if (!lbl_1_bss_37) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80046, HU_MEMNUM_OVL, 2));
        model = SingParticleCreate(anim, 0xFF, (HU3D_PARTICLE_HOOK)SingConfettiHook, 1);
        Hu3DModelAttrSet(model, 1);
        Hu3DModelLayerSet(model, 6);
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB80045, HU_MEMNUM_OVL, 2));
        model = SingParticleCreate(anim, 0xFF, (HU3D_PARTICLE_HOOK)SingStarHook, 1);
        Hu3DModelAttrSet(model, 1);
        Hu3DModelLayerSet(model, 5);
    }
    lbl_1_data_874 = model;
    SingEffectShow(0);
}

void fn_1_1F4D4(s16 show, s16 no)
{
    RankRec *rec;
    s16 i;

    SingRecordUpdate();
    if (no == -1) {
        for (i = 0; i < 8; i++) {
            if (SingRecord[i].rank == 0) {
                no = i;
                break;
            }
        }
    }
    if (no <= 0) {
        no = 0;
    }
    if (no >= 7) {
        no = 7;
    }
    rec = &SingRecord[no];
    fn_1_1E75C(rec->charNo % 12);
    fn_1_1E724(lbl_1_bss_AEC[2]);
    fn_1_1E724(lbl_1_bss_AEC[3]);
    HuSprPosSet(lbl_1_bss_AEC[0], 1, 1000.0f, 1000.0f);
    HuSprAttrSet(lbl_1_bss_AEC[0], 1, 4);
    HuSprGrpAttrSet(lbl_1_bss_AEC[1], 4);
    if (show) {
        HuSprAttrReset(lbl_1_bss_AEC[0], 1, 4);
        HuSprGrpAttrReset(lbl_1_bss_AEC[1], 4);
        fn_1_1E648(lbl_1_bss_AEC[2], (u32)rec->text[0], 0);
        HuSprPosSet(lbl_1_bss_AEC[1], 5, 136.5f, 0.0f);
        fn_1_1E188(lbl_1_bss_AEC[1], 2, 3, rec->turnTotal);
        fn_1_1DB74(lbl_1_bss_AEC[1], 2, 3, rec->turnTotal, 226, -6, 30, 1);
    }
}

void fn_1_1F840(s16 no)
{
    RankRec *rec = &SingRecord[no];

    fn_1_2AF84();
    HuPrcVSleep();
    fn_1_2B008(lbl_1_bss_AEC[0], 1, rec->text[3], -1, -1, NULL, 1, -7);
}

/* Shows or hides the three rank panel models. */
static inline void RankModelDispSet(s16 show)
{
    s16 i;

    for (i = 0; i < 3; i++) {
        if (((ResultWork *)lbl_1_bss_AEC)->model[i] != -1) {
            if (show) {
                Hu3DModelAttrReset(((ResultWork *)lbl_1_bss_AEC)->model[i], 1);
            } else {
                Hu3DModelAttrSet(((ResultWork *)lbl_1_bss_AEC)->model[i], 1);
            }
        }
    }
}

void fn_1_1F8B0(s16 show, s16 time, s16 dur, s16 no)
{
    Vec tbl[4] = { { 104.0f, 60.0f, 0.0f }, { -472.0f, 60.0f, 0.0f }, { 288.0f, 326.0f, 0.0f }, { 864.0f, 326.0f, 0.0f } };
    Vec pos;
    RankRec *rec;

    if (show != 0 && time == 0) {
        fn_1_1F4D4(show, no);
    }
    if (show == 0 && time == dur) {
        fn_1_1F4D4(show, no);
    }
    rec = &SingRecord[no];
    if (show != 0) {
        pos.x = SingEaseOut(tbl[3].x, tbl[2].x, time, 20.0f);
        pos.y = SingEaseOut(tbl[3].y, tbl[2].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(((ResultWork *)lbl_1_bss_AEC)->grpId[1], pos.x, pos.y);
    } else {
        pos.x = SingEaseIn(tbl[2].x, tbl[3].x, time, 20.0f);
        pos.y = SingEaseIn(tbl[2].y, tbl[3].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(((ResultWork *)lbl_1_bss_AEC)->grpId[1], pos.x, pos.y);
    }
    if (show != 0 && time == 20) {
        if (lbl_1_bss_37 == 1) {
            WipeCreate(WIPE_MODE_IN, 6, 30);
        }
        RankModelDispSet(1);
        SingEffectShow(1);
        HuSprPosSet(((ResultWork *)lbl_1_bss_AEC)->grpId[0], 1, 432.0f, 80.0f);
        HuSprAttrReset(((ResultWork *)lbl_1_bss_AEC)->grpId[0], 1, HUSPR_ATTR_DISPOFF);
    }
    if (show == 0 && time == 0) {
        RankModelDispSet(0);
        SingEffectShow(0);
        HuSprPosSet(((ResultWork *)lbl_1_bss_AEC)->grpId[0], 1, 999.0f, 999.0f);
        HuSprAttrSet(((ResultWork *)lbl_1_bss_AEC)->grpId[0], 1, HUSPR_ATTR_DISPOFF);
        fn_1_2AF84();
    }
    if (show != 0 && time == dur) {
        fn_1_2B008(((ResultWork *)lbl_1_bss_AEC)->grpId[0], 1, rec->text[3], -1, -1, NULL, 1, -7);
    }
}

void fn_1_20500(s16 show)
{
    HuSprAttrSet(lbl_1_bss_AEC[0], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(lbl_1_bss_AEC[0], 2, HUSPR_ATTR_DISPOFF);
    if (show == 0) {
        Hu3DLayerHookReset(2);
        Hu3DModelLayerSet(lbl_1_bss_10->mdlId[0], 0);
        return;
    }
    Hu3DZClearLayerSet(2);
    Hu3DModelLayerSet(lbl_1_bss_10->mdlId[0], 7);
    HuSprAttrReset(lbl_1_bss_AEC[0], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_AEC[0], 2, HUSPR_ATTR_DISPOFF);
}

static inline void SetModelView(s16 front)
{
    HuSprAttrSet(lbl_1_bss_AEC[0], 0, 4);
    HuSprAttrSet(lbl_1_bss_AEC[0], 2, 4);
    if (front == 0) {
        Hu3DLayerHookReset(2);
        Hu3DModelLayerSet(lbl_1_bss_10->mdlId[0], 0);
    } else {
        Hu3DZClearLayerSet(2);
        Hu3DModelLayerSet(lbl_1_bss_10->mdlId[0], 7);
        HuSprAttrReset(lbl_1_bss_AEC[0], 0, 4);
        HuSprAttrReset(lbl_1_bss_AEC[0], 2, 4);
    }
}

void fn_1_205D8(s16 a0, s16 a1, s16 a2)
{
    PathPair path = { { { 104.0f, 60.0f, 0.0f }, { -472.0f, 60.0f, 0.0f } } };
    f32 level;
    Vec pos;

    if (a0 != 0 && a1 == 0) {
        SetModelView(a0);
    }
    if (a0 == 0 && a1 == a2) {
        SetModelView(a0);
    }
    if (a0 != 0) {
        level = 0.8f * SingEaseOut(0.0f, 1.0f, a1, 20.0f);
        HuSprTPLvlSet(lbl_1_bss_AEC[0], 0, level);
        pos.x = SingEaseOut(path.v[1].x, path.v[0].x, a1, 20.0f);
        pos.y = SingEaseOut(path.v[1].y, path.v[0].y, a1, 20.0f);
        pos.z = 0.0f;
        HuSprPosSet(lbl_1_bss_AEC[0], 2, pos.x, pos.y);
    } else {
        level = 0.8f * SingEaseIn(1.0f, 0.0f, a1, 20.0f);
        HuSprTPLvlSet(lbl_1_bss_AEC[0], 0, level);
        pos.x = SingEaseIn(path.v[0].x, path.v[1].x, a1, 20.0f);
        pos.y = SingEaseIn(path.v[0].y, path.v[1].y, a1, 20.0f);
        pos.z = 0.0f;
        HuSprPosSet(lbl_1_bss_AEC[0], 2, pos.x, pos.y);
    }
}

void fn_1_20A64(void)
{
    RankRec *recA = &SingRecordSel[0];
    RankRec *recB = &SingRecordSel[1];
    s16 no = SingSelect.recNo;

    fn_1_24DAC();
    HuSprAttrReset(lbl_1_bss_B1E[0], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[0], 2, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[0], 4, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[0], 7, HUSPR_ATTR_DISPOFF);
    HuSprBankSet(lbl_1_bss_B1E[0], 4, recA->charNo % 12);
    HuSprBankSet(lbl_1_bss_B1E[0], 7, 0);
    fn_1_1E648(lbl_1_bss_B1E[1], (u32)recA->text[0], 0);
    HuSprAttrReset(lbl_1_bss_B1E[7], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[7], 2, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[7], 4, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[7], 7, HUSPR_ATTR_DISPOFF);
    HuSprBankSet(lbl_1_bss_B1E[7], 4, recA->comCharNo % 12);
    HuSprBankSet(lbl_1_bss_B1E[7], 7, 12);
    fn_1_1E648(lbl_1_bss_B1E[8], recA->comCharNo + 0x10000, 0);
    HuSprPosSet(lbl_1_bss_B1E[0], 0, -220.0f, 0.0f);
    HuSprScaleSet(lbl_1_bss_B1E[0], 0, -1.0f, 1.0f);
    HuSprPosSet(lbl_1_bss_B1E[7], 0, 220.0f, 0.0f);
    HuSprScaleSet(lbl_1_bss_B1E[7], 0, 1.0f, 1.0f);
    HuSprAttrReset(lbl_1_bss_B1A[0], 2, HUSPR_ATTR_DISPOFF);
    HuSprBankSet(lbl_1_bss_B1A[0], 2, SingSelect.courseNo);
    HuSprPosSet(lbl_1_bss_B1A[0], 2, 288.0f, 308.0f);
    HuSprAttrReset(lbl_1_bss_B44[no][0], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B44[no][0], 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B44[no][0], 2, HUSPR_ATTR_DISPOFF);
    HuSprBankSet(lbl_1_bss_B44[no][0], 2, recA->charNo % 15);
    fn_1_1E648(lbl_1_bss_B44[no][1], (u32)recA->text[0], 0);
}

void fn_1_20F50(s16 show, s16 time, s16 dur)
{
    Vec tbl[4] = { { 288.0f, 92.0f, 0.0f }, { 288.0f, 92.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 5.0f, 5.0f, 0.0f } };
    Vec pos;
    s16 no = SingSelect.recNo;

    if (show != 0) {
        pos.x = SingEaseOut(lbl_1_data_300[2].x - 576.0f, lbl_1_data_300[2].x, time, 20.0f);
        pos.y = SingEaseOut(lbl_1_data_300[2].y, lbl_1_data_300[2].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[0], pos.x, pos.y);
        pos.x = SingEaseOut(576.0f + lbl_1_data_300[3].x, lbl_1_data_300[3].x, time - 5, 20.0f);
        pos.y = SingEaseOut(lbl_1_data_300[3].y, lbl_1_data_300[3].y, time - 5, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[7], pos.x, pos.y);
        pos.x = SingEaseOut(576.0f + tbl[0].x, tbl[0].x, time, 20.0f);
        pos.y = SingEaseOut(tbl[0].y, tbl[0].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B44[no][0], pos.x, pos.y);
        pos.x = 0.75f * SingEaseOut(tbl[3].x, tbl[2].x, time, 15.0f);
        pos.y = 0.75f * SingEaseOut(tbl[3].y, tbl[2].y, time, 15.0f);
        pos.z = SingEaseOut(tbl[3].z, tbl[2].z, time, 15.0f);
        HuSprScaleSet(lbl_1_bss_B1A[0], 2, pos.x, pos.x);
        HuSprTPLvlSet(lbl_1_bss_B1A[0], 2, pos.z);
    } else {
        pos.x = SingEaseIn(lbl_1_data_300[2].x, lbl_1_data_300[2].x - 576.0f, time, 20.0f);
        pos.y = SingEaseIn(lbl_1_data_300[2].y, lbl_1_data_300[2].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[0], pos.x, pos.y);
        pos.x = SingEaseIn(lbl_1_data_300[3].x, 576.0f + lbl_1_data_300[3].x, time - 5, 20.0f);
        pos.y = SingEaseIn(lbl_1_data_300[3].y, lbl_1_data_300[3].y, time - 5, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[7], pos.x, pos.y);
        pos.x = SingEaseIn(tbl[0].x, tbl[0].x - 576.0f, time, 20.0f);
        pos.y = SingEaseIn(tbl[0].y, tbl[0].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B44[no][0], pos.x, pos.y);
        pos.x = 0.75f * SingEaseIn(tbl[2].x, tbl[3].x, time, 15.0f);
        pos.y = 0.75f * SingEaseIn(tbl[2].y, tbl[3].y, time, 15.0f);
        pos.z = SingEaseIn(tbl[2].z, tbl[3].z, time, 15.0f);
        HuSprScaleSet(lbl_1_bss_B1A[0], 2, pos.x, pos.x);
        HuSprTPLvlSet(lbl_1_bss_B1A[0], 2, pos.z);
    }
    if (show != 0 && time == 20) {
        HuSprAttrReset(lbl_1_bss_B1A[0], 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1A[0], 7, HUSPR_ATTR_DISPOFF);
        HuSprPosSet(lbl_1_bss_B1A[0], 0, 288.0f, 200.0f);
        HuSprPosSet(lbl_1_bss_B1A[0], 7, 244.0f, 200.0f);
        fn_1_1E188(lbl_1_bss_B1A[0], 5, 2, SingSelect.turnNo);
        fn_1_1DB74(lbl_1_bss_B1A[0], 5, 2, SingSelect.turnNo, 319, 200, 30, 1);
    }
    if (show == 0 && time == 0) {
        HuSprAttrSet(lbl_1_bss_B1A[0], 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(lbl_1_bss_B1A[0], 5, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(lbl_1_bss_B1A[0], 6, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(lbl_1_bss_B1A[0], 7, HUSPR_ATTR_DISPOFF);
    }
}

void fn_1_218F4(void)
{
    RankRec *recA;
    RankRec *recB;
    s16 i;
    s16 score;
    f32 scale;

    for (i = 0; i < 120; i++) {
        HuPrcVSleep();
        score = frandmod(999) + 100;
        if (score >= 999) {
            score = 999;
        }
        if (score <= 0) {
            score = 0;
        }
        HuSprPosSet(lbl_1_bss_B1E[7], 14, -40.0f, 8.0f);
        fn_1_1E188(lbl_1_bss_B1E[7], 11, 3, score);
        fn_1_1DB74(lbl_1_bss_B1E[7], 11, 3, score, 50, 8, 30, 1);
        SingRecord[SingSelect.recNo].bestTurn[SingSelect.courseNo] = frandmod(90) + 10;
        if (SingRecord[SingSelect.recNo].bestTurn[SingSelect.courseNo] <= 0) {
            SingRecord[SingSelect.recNo].bestTurn[SingSelect.courseNo] = 0;
        }
        if (SingRecord[SingSelect.recNo].bestTurn[SingSelect.courseNo] >= 99) {
            SingRecord[SingSelect.recNo].bestTurn[SingSelect.courseNo] = 99;
        }
        SingRecordUpdate();
    }
    HuAudFXPlay(1);
    SingRecord[SingSelect.recNo].bestTurn[SingSelect.courseNo] = SingSelect.turnNo;
    SingRecord[SingSelect.recNo].clear[SingSelect.courseNo] = 1;
    SingRecordUpdate();
    recA = &SingRecordSel[0];
    recB = &SingRecordSel[1];
    HuSprPosSet(lbl_1_bss_B1E[7], 14, -40.0f, 8.0f);
    fn_1_1E188(lbl_1_bss_B1E[7], 11, 3, recA->turnTotal);
    fn_1_1DB74(lbl_1_bss_B1E[7], 11, 3, recA->turnTotal, 50, 8, 30, 1);
    for (i = 0; i <= 60; i++) {
        HuPrcVSleep();
        scale = fn_1_2CFD0(1.0f, 1.5f, i % 30, 30.0f);
        HuSprScaleSet(lbl_1_bss_B14[0], SingSelect.courseNo * 2, scale, scale);
        HuSprScaleSet(lbl_1_bss_B14[0], SingSelect.courseNo * 2 + 1, scale, scale);
        HuSprScaleSet(lbl_1_bss_B1E[7], 11, scale, scale);
        HuSprScaleSet(lbl_1_bss_B1E[7], 12, scale, scale);
        HuSprScaleSet(lbl_1_bss_B1E[7], 13, scale, scale);
    }
    HuSprScaleSet(lbl_1_bss_B14[0], SingSelect.courseNo * 2, 1.0f, 1.0f);
    HuSprScaleSet(lbl_1_bss_B14[0], SingSelect.courseNo * 2 + 1, 1.0f, 1.0f);
    HuSprScaleSet(lbl_1_bss_B1E[7], 11, 1.0f, 1.0f);
    HuSprScaleSet(lbl_1_bss_B1E[7], 12, 1.0f, 1.0f);
    HuSprScaleSet(lbl_1_bss_B1E[7], 13, 1.0f, 1.0f);
}

void fn_1_2206C(void)
{
    RankRec *recA = &SingRecordSel[0];
    RankRec *recB = &SingRecordSel[1];

    fn_1_24DAC();
    HuSprAttrReset(lbl_1_bss_B1E[0], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[0], 2, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[0], 3, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[0], 7, HUSPR_ATTR_DISPOFF);
    HuSprBankSet(lbl_1_bss_B1E[0], 3, recA->charNo % 12);
    HuSprBankSet(lbl_1_bss_B1E[0], 7, 0);
    if (SingSelect.showRec2F == 1) {
        HuSprColorSet(lbl_1_bss_B1E[0], 0, 15, 37, 237);
        HuSprBankSet(lbl_1_bss_B1E[0], 2, 1);
        HuSprBankSet(lbl_1_bss_B1E[0], 7, 1);
    }
    fn_1_1E648(lbl_1_bss_B1E[1], (u32)recA->text[0], 0);
    if (SingSelect.mode == 1) {
        HuSprAttrReset(lbl_1_bss_B1E[7], 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 2, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 3, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 7, HUSPR_ATTR_DISPOFF);
        HuSprBankSet(lbl_1_bss_B1E[7], 3, recB->charNo % 12);
        HuSprBankSet(lbl_1_bss_B1E[7], 7, 1);
        fn_1_1E648(lbl_1_bss_B1E[8], (u32)recB->text[0], 0);
    } else {
        HuSprAttrReset(lbl_1_bss_B1E[7], 9, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 10, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 14, HUSPR_ATTR_DISPOFF);
        HuSprPosSet(lbl_1_bss_B1E[7], 14, -40.0f, 8.0f);
        fn_1_1E188(lbl_1_bss_B1E[7], 11, 3, recA->turnTotal);
        fn_1_1DB74(lbl_1_bss_B1E[7], 11, 3, recA->turnTotal, 50, 8, 30, 1);
    }
    HuSprPosSet(lbl_1_bss_B1E[0], 0, -220.0f, 0.0f);
    HuSprScaleSet(lbl_1_bss_B1E[0], 0, -1.0f, 1.0f);
    HuSprPosSet(lbl_1_bss_B1E[7], 0, -220.0f, 0.0f);
    HuSprScaleSet(lbl_1_bss_B1E[7], 0, -1.0f, 1.0f);
    fn_1_29708(0);
}

void fn_1_224E8(s16 show, s16 time)
{
    Vec pos;
    s16 no;

    if (SingSelect.mode == 1) {
        no = 0;
    } else {
        no = 4;
    }
    if (show != 0) {
        pos.x = SingEaseOut(lbl_1_data_300[no].x - 576.0f, lbl_1_data_300[no].x, time, 20.0f);
        pos.y = SingEaseOut(lbl_1_data_300[no].y, lbl_1_data_300[no].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[0], pos.x, pos.y);
        pos.x = SingEaseOut(lbl_1_data_300[1].x - 576.0f, lbl_1_data_300[1].x, time - 5, 20.0f);
        pos.y = SingEaseOut(lbl_1_data_300[1].y, lbl_1_data_300[1].y, time - 5, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[7], pos.x, pos.y);
    } else {
        pos.x = SingEaseIn(lbl_1_data_300[no].x, lbl_1_data_300[no].x - 576.0f, time, 20.0f);
        pos.y = SingEaseIn(lbl_1_data_300[no].y, lbl_1_data_300[no].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[0], pos.x, pos.y);
        pos.x = SingEaseIn(lbl_1_data_300[1].x, lbl_1_data_300[1].x - 576.0f, time - 5, 20.0f);
        pos.y = SingEaseIn(lbl_1_data_300[1].y, lbl_1_data_300[1].y, time - 5, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[7], pos.x, pos.y);
    }
}

void fn_1_22940(void)
{
    RankRec *recA = &SingRecordSel[0];
    RankRec *recB = &SingRecordSel[1];

    fn_1_24DAC();
    HuSprAttrReset(lbl_1_bss_B1E[0], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[0], 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[0], 2, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[0], 4, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1E[0], 7, HUSPR_ATTR_DISPOFF);
    HuSprBankSet(lbl_1_bss_B1E[0], 4, recA->charNo % 12);
    HuSprBankSet(lbl_1_bss_B1E[0], 7, 0);
    fn_1_1E648(lbl_1_bss_B1E[1], (u32)recA->text[0], 0);
    if (SingSelect.mode == 1) {
        HuSprAttrReset(lbl_1_bss_B1E[7], 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 1, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 2, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 4, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 7, HUSPR_ATTR_DISPOFF);
        HuSprBankSet(lbl_1_bss_B1E[7], 4, recB->charNo % 12);
        HuSprBankSet(lbl_1_bss_B1E[7], 7, 1);
        fn_1_1E648(lbl_1_bss_B1E[8], (u32)recB->text[0], 0);
    } else {
        HuSprAttrReset(lbl_1_bss_B1E[7], 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 2, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 4, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 7, HUSPR_ATTR_DISPOFF);
        HuSprBankSet(lbl_1_bss_B1E[7], 4, recA->comCharNo % 12);
        HuSprBankSet(lbl_1_bss_B1E[7], 7, 12);
        fn_1_1E648(lbl_1_bss_B1E[8], recA->comCharNo + 0x10000, 0);
    }
    HuSprPosSet(lbl_1_bss_B1E[0], 0, -220.0f, 0.0f);
    HuSprScaleSet(lbl_1_bss_B1E[0], 0, -1.0f, 1.0f);
    HuSprPosSet(lbl_1_bss_B1E[7], 0, 220.0f, 0.0f);
    HuSprScaleSet(lbl_1_bss_B1E[7], 0, 1.0f, 1.0f);
    HuSprAttrReset(lbl_1_bss_B1A[0], 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1A[0], 2, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B1A[0], 3, HUSPR_ATTR_DISPOFF);
    HuSprBankSet(lbl_1_bss_B1A[0], 2, SingSelect.courseNo);
    WipeCreate(WIPE_MODE_IN, 6, 30);
}

void fn_1_22E68(s16 show, s16 time, s16 dur)
{
    Vec tbl[6] = { { 90.0f, 92.0f, 0.0f }, { 90.0f, 92.0f, 0.0f }, { 50.0f, 6.0f, 0.0f }, { 50.0f, 0.0f, 0.0f },
        { 1.0f, 1.0f, 1.0f }, { 5.0f, 5.0f, 0.0f } };
    Vec pos;
    RankRec *recA = &SingRecordSel[0];
    RankRec *recB = &SingRecordSel[1];

    if (show != 0) {
        pos.x = SingEaseOut(lbl_1_data_300[2].x - 576.0f, lbl_1_data_300[2].x, time, 20.0f);
        pos.y = SingEaseOut(lbl_1_data_300[2].y, lbl_1_data_300[2].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[0], pos.x, pos.y);
        pos.x = SingEaseOut(576.0f + lbl_1_data_300[3].x, lbl_1_data_300[3].x, time - 5, 20.0f);
        pos.y = SingEaseOut(lbl_1_data_300[3].y, lbl_1_data_300[3].y, time - 5, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[7], pos.x, pos.y);
        pos.x = SingEaseOut(576.0f + tbl[0].x, tbl[0].x, time, 15.0f);
        pos.y = SingEaseOut(tbl[0].y, tbl[0].y, time, 15.0f);
        pos.z = 0.0f;
        HuSprPosSet(lbl_1_bss_B1A[0], 2, pos.x, pos.y);
        pos.x = SingEaseOut(tbl[3].x, tbl[2].x, time, 15.0f);
        pos.y = SingEaseOut(tbl[3].y, tbl[2].y, time, 15.0f);
        pos.z = 0.0f;
        HuSprScaleSet(lbl_1_bss_B1A[0], 1, pos.x, pos.y);
        pos.x = 0.5f * SingEaseOut(tbl[5].x, tbl[4].x, time, 15.0f);
        pos.y = 0.5f * SingEaseOut(tbl[5].y, tbl[4].y, time, 15.0f);
        pos.z = SingEaseOut(tbl[5].z, tbl[4].z, time, 15.0f);
        HuSprScaleSet(lbl_1_bss_B1A[0], 3, pos.x, pos.x);
        HuSprTPLvlSet(lbl_1_bss_B1A[0], 3, pos.z);
    } else {
        pos.x = SingEaseIn(lbl_1_data_300[2].x, lbl_1_data_300[2].x - 576.0f, time, 20.0f);
        pos.y = SingEaseIn(lbl_1_data_300[2].y, lbl_1_data_300[2].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[0], pos.x, pos.y);
        pos.x = SingEaseIn(lbl_1_data_300[3].x, 576.0f + lbl_1_data_300[3].x, time - 5, 20.0f);
        pos.y = SingEaseIn(lbl_1_data_300[3].y, lbl_1_data_300[3].y, time - 5, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[7], pos.x, pos.y);
        pos.x = SingEaseIn(tbl[0].x, 576.0f + tbl[0].x, time, 15.0f);
        pos.y = SingEaseIn(tbl[0].y, tbl[0].y, time, 15.0f);
        pos.z = 0.0f;
        HuSprPosSet(lbl_1_bss_B1A[0], 2, pos.x, pos.y);
        pos.x = SingEaseIn(tbl[2].x, tbl[3].x, time, 15.0f);
        pos.y = SingEaseIn(tbl[2].y, tbl[3].y, time, 15.0f);
        pos.z = 0.0f;
        HuSprScaleSet(lbl_1_bss_B1A[0], 1, pos.x, pos.y);
        pos.x = 0.5f * SingEaseIn(tbl[4].x, tbl[5].x, time, 15.0f);
        pos.y = 0.5f * SingEaseIn(tbl[4].y, tbl[5].y, time, 15.0f);
        pos.z = SingEaseIn(tbl[4].z, tbl[5].z, time, 15.0f);
        HuSprScaleSet(lbl_1_bss_B1A[0], 3, pos.x, pos.x);
        HuSprTPLvlSet(lbl_1_bss_B1A[0], 3, pos.z);
    }
    if (show != 0 && time == dur) {
        if (SingSelect.mode == 1) {
            fn_1_2B008(lbl_1_bss_B1E[0], 1, recA->text[1], lbl_1_bss_B1E[7], 1, recB->text[1], 1, -7);
        } else {
            fn_1_2B008(lbl_1_bss_B1E[0], 1, recA->text[1], -1, -1, NULL, 1, -7);
        }
        fn_1_1E5E0(lbl_1_bss_B1A[1], SingSelect.courseNo + 0xD0024, 0, 0);
    }
    if (show == 0 && time == 0) {
        fn_1_2AF84();
        fn_1_1E724(lbl_1_bss_B1A[1]);
    }
}

void fn_1_238C8(void)
{
    RankRec *recA = &SingRecordSel[0];
    RankRec *recB = &SingRecordSel[1];

    fn_1_24DAC();
    HuSprAttrReset(lbl_1_bss_B1E[0], 0, 4);
    HuSprAttrReset(lbl_1_bss_B1E[0], 2, 4);
    HuSprAttrReset(lbl_1_bss_B1E[0], 4, 4);
    HuSprAttrReset(lbl_1_bss_B1E[0], 7, 4);
    HuSprBankSet(lbl_1_bss_B1E[0], 4, recA->charNo % 12);
    HuSprBankSet(lbl_1_bss_B1E[0], 7, 0);
    fn_1_1E648(lbl_1_bss_B1E[1], (u32)recA->text[0], 0);
    if (SingSelect.mode == 1) {
        HuSprAttrReset(lbl_1_bss_B1E[7], 0, 4);
        HuSprAttrReset(lbl_1_bss_B1E[7], 2, 4);
        HuSprAttrReset(lbl_1_bss_B1E[7], 4, 4);
        HuSprAttrReset(lbl_1_bss_B1E[7], 7, 4);
        HuSprBankSet(lbl_1_bss_B1E[7], 4, recB->charNo % 12);
        HuSprBankSet(lbl_1_bss_B1E[7], 7, 1);
        fn_1_1E648(lbl_1_bss_B1E[8], (u32)recB->text[0], 0);
    } else {
        HuSprAttrReset(lbl_1_bss_B1E[7], 0, 4);
        HuSprAttrReset(lbl_1_bss_B1E[7], 2, 4);
        HuSprAttrReset(lbl_1_bss_B1E[7], 4, 4);
        HuSprAttrReset(lbl_1_bss_B1E[7], 7, 4);
        HuSprBankSet(lbl_1_bss_B1E[7], 4, recA->comCharNo % 12);
        HuSprBankSet(lbl_1_bss_B1E[7], 7, 12);
        fn_1_1E648(lbl_1_bss_B1E[8], recA->comCharNo + 0x10000, 0);
    }
    HuSprPosSet(lbl_1_bss_B1E[0], 0, -220.0f, 0.0f);
    HuSprScaleSet(lbl_1_bss_B1E[0], 0, -1.0f, 1.0f);
    HuSprPosSet(lbl_1_bss_B1E[7], 0, 220.0f, 0.0f);
    HuSprScaleSet(lbl_1_bss_B1E[7], 0, 1.0f, 1.0f);
    HuSprAttrReset(lbl_1_bss_B1A[0], 3, 4);
    HuSprAttrReset(lbl_1_bss_B1A[0], 4, 4);
}

void fn_1_23D74(s16 show, s16 time, s16 dur)
{
    Vec tbl[4] = { { 104.0f, 60.0f, 0.0f }, { 104.0f, 60.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 5.0f, 5.0f, 0.0f } };
    Vec pos;

    if (show != 0) {
        pos.x = SingEaseOut(lbl_1_data_300[2].x - 576.0f, lbl_1_data_300[2].x, time, 20.0f);
        pos.y = SingEaseOut(lbl_1_data_300[2].y, lbl_1_data_300[2].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[0], pos.x, pos.y);
        pos.x = SingEaseOut(576.0f + lbl_1_data_300[3].x, lbl_1_data_300[3].x, time - 5, 20.0f);
        pos.y = SingEaseOut(lbl_1_data_300[3].y, lbl_1_data_300[3].y, time - 5, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[7], pos.x, pos.y);
        pos.x = SingEaseOut(tbl[0].x - 576.0f, tbl[0].x, time, 15.0f);
        pos.y = SingEaseOut(tbl[0].y, tbl[0].y, time, 15.0f);
        pos.z = 0.0f;
        HuSprPosSet(lbl_1_bss_B1A[0], 4, pos.x, pos.y);
        pos.x = 0.5f * SingEaseOut(tbl[3].x, tbl[2].x, time, 15.0f);
        pos.y = 0.5f * SingEaseOut(tbl[3].y, tbl[2].y, time, 15.0f);
        pos.z = SingEaseOut(tbl[3].z, tbl[2].z, time, 15.0f);
        HuSprScaleSet(lbl_1_bss_B1A[0], 3, pos.x, pos.x);
        HuSprTPLvlSet(lbl_1_bss_B1A[0], 3, pos.z);
    } else {
        pos.x = SingEaseIn(lbl_1_data_300[2].x, lbl_1_data_300[2].x - 576.0f, time, 20.0f);
        pos.y = SingEaseIn(lbl_1_data_300[2].y, lbl_1_data_300[2].y, time, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[0], pos.x, pos.y);
        pos.x = SingEaseIn(lbl_1_data_300[3].x, 576.0f + lbl_1_data_300[3].x, time - 5, 20.0f);
        pos.y = SingEaseIn(lbl_1_data_300[3].y, lbl_1_data_300[3].y, time - 5, 20.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B1E[7], pos.x, pos.y);
        pos.x = SingEaseIn(tbl[0].x, tbl[0].x - 576.0f, time, 15.0f);
        pos.y = SingEaseIn(tbl[0].y, tbl[0].y, time, 15.0f);
        pos.z = 0.0f;
        HuSprPosSet(lbl_1_bss_B1A[0], 4, pos.x, pos.y);
        pos.x = 0.5f * SingEaseIn(tbl[2].x, tbl[3].x, time, 15.0f);
        pos.y = 0.5f * SingEaseIn(tbl[2].y, tbl[3].y, time, 15.0f);
        pos.z = SingEaseIn(tbl[2].z, tbl[3].z, time, 15.0f);
        HuSprScaleSet(lbl_1_bss_B1A[0], 3, pos.x, pos.x);
        HuSprTPLvlSet(lbl_1_bss_B1A[0], 3, pos.z);
    }
    if (show == 0 && time == 0) {
        HuSprAttrSet(lbl_1_bss_B1A[0], 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(lbl_1_bss_B1A[0], 5, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(lbl_1_bss_B1A[0], 6, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(lbl_1_bss_B1A[0], 7, HUSPR_ATTR_DISPOFF);
        fn_1_2AF84();
    }
}

void fn_1_245F4(void)
{
    RankRec *recA = &SingRecordSel[0];
    RankRec *recB = &SingRecordSel[1];

    fn_1_24DAC();
    fn_1_238C8();
    if (SingSelect.winner == -1) {
        if (SingSelect.mode == 1) {
            HuSprAttrReset(lbl_1_bss_B1E[0], 6, HUSPR_ATTR_DISPOFF);
            HuSprAttrReset(lbl_1_bss_B1E[7], 6, HUSPR_ATTR_DISPOFF);
            HuSprBankSet(lbl_1_bss_B1E[0], 6, recA->charNo % 12);
            HuSprBankSet(lbl_1_bss_B1E[7], 6, recB->charNo % 12);
        } else {
            HuSprAttrReset(lbl_1_bss_B1E[0], 6, HUSPR_ATTR_DISPOFF);
            HuSprAttrReset(lbl_1_bss_B1E[7], 6, HUSPR_ATTR_DISPOFF);
            HuSprBankSet(lbl_1_bss_B1E[0], 6, recA->charNo % 12);
            HuSprBankSet(lbl_1_bss_B1E[7], 6, recA->comCharNo % 12);
        }
    } else if (SingSelect.winner == 0) {
        HuSprAttrReset(lbl_1_bss_B1E[0], 1, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[0], 5, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 6, HUSPR_ATTR_DISPOFF);
        HuSprBankSet(lbl_1_bss_B1E[0], 5, recA->charNo % 12);
        HuSprBankSet(lbl_1_bss_B1E[7], 6, recA->comCharNo % 12);
        if (SingSelect.mode == 1) {
            HuSprBankSet(lbl_1_bss_B1E[7], 6, recB->charNo % 12);
        }
    } else if (SingSelect.winner == 1) {
        if (SingSelect.mode == 1) {
            HuSprAttrReset(lbl_1_bss_B1E[7], 1, HUSPR_ATTR_DISPOFF);
        }
        HuSprAttrReset(lbl_1_bss_B1E[0], 6, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1E[7], 5, HUSPR_ATTR_DISPOFF);
        HuSprBankSet(lbl_1_bss_B1E[0], 6, recA->charNo % 12);
        HuSprBankSet(lbl_1_bss_B1E[7], 5, recA->comCharNo % 12);
        if (SingSelect.mode == 1) {
            HuSprBankSet(lbl_1_bss_B1E[7], 5, recB->charNo % 12);
        }
    }
    HuAudFXPlay(20);
    WipeCreate(WIPE_MODE_IN, 6, 30);
    if (SingSelect.winner == 0) {
        fn_1_2B008(lbl_1_bss_B1E[0], 1, recA->text[2], -1, -1, NULL, 1, -7);
    } else if (SingSelect.winner == 1 && SingSelect.mode == 1) {
        fn_1_2B008(-1, -1, NULL, lbl_1_bss_B1E[7], 1, recB->text[2], 1, -7);
    }
}

void fn_1_24B1C(s16 show, s16 time)
{
    f32 level;

    if (show != 0) {
        level = SingLerp(0.0f, 1.0f, time, 10.0f);
        HuSprTPLvlSet(lbl_1_bss_B1E[0], 5, level);
        HuSprTPLvlSet(lbl_1_bss_B1E[0], 6, level);
        HuSprTPLvlSet(lbl_1_bss_B1E[7], 5, level);
        HuSprTPLvlSet(lbl_1_bss_B1E[7], 6, level);
        level = SingLerp(1.0f, 0.0f, time, 10.0f);
        HuSprTPLvlSet(lbl_1_bss_B1E[0], 4, level);
        HuSprTPLvlSet(lbl_1_bss_B1E[7], 4, level);
    }
    if (show != 0 && time == 0) {
        HuSprAttrReset(lbl_1_bss_B1A[0], 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_B1A[0], 7, HUSPR_ATTR_DISPOFF);
        HuSprPosSet(lbl_1_bss_B1A[0], 0, 288.0f, 110.0f);
        HuSprPosSet(lbl_1_bss_B1A[0], 7, 244.0f, 110.0f);
        fn_1_1E188(lbl_1_bss_B1A[0], 5, 2, SingSelect.turnNo);
        fn_1_1DB74(lbl_1_bss_B1A[0], 5, 2, SingSelect.turnNo, 319, 110, 30, 1);
    }
}

void fn_1_24DA4(void) {}

void fn_1_24DA8(void) {}

/* Places the score digits next to the six list entries. */

void fn_1_24DAC(void)
{
    u8 color[16] = { 0xE5, 0x1E, 0x46, 0xFF, 0x0F, 0x25, 0xED, 0xFF, 0x03, 0x7F, 0x3C, 0xFF, 0xDF, 0xD5, 0x25, 0xFF };
    s16 i;

    for (i = 0; i < 2; i++) {
        HuSprScaleSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 3, 0.8f, 0.8f);
        HuSprScaleSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 4, 0.8f, 0.8f);
        HuSprScaleSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 5, 0.8f, 0.8f);
        HuSprScaleSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 6, 0.8f, 0.8f);
        HuSprPosSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 2, 0.0f, -62.0f);
        HuSprPosSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 3, 0.0f, -82.0f);
        HuSprPosSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 4, 0.0f, -82.0f);
        HuSprPosSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 5, 0.0f, -82.0f);
        HuSprPosSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 6, 0.0f, -82.0f);
        HuSprPosSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 7, 0.0f, -24.0f);
        HuSprTPLvlSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 3, 1.0f);
        HuSprTPLvlSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 4, 1.0f);
        HuSprTPLvlSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 5, 1.0f);
        HuSprTPLvlSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 6, 1.0f);
        if (i == 0) {
            HuSprPosSet(lbl_1_bss_B1E[0], 1, 48.0f, -128.0f);
            HuSprPosSet(lbl_1_bss_B1E[0], 8, 96.0f, -64.0f);
            HuSprBankSet(lbl_1_bss_B1E[0], 1, 1);
            HuSprBankSet(lbl_1_bss_B1E[0], 2, 0);
        } else {
            HuSprPosSet(lbl_1_bss_B1E[7], 1, -48.0f, -128.0f);
            HuSprPosSet(lbl_1_bss_B1E[7], 8, -96.0f, -64.0f);
            HuSprPosSet(lbl_1_bss_B1E[7], 10, 0.0f, -36.0f);
            HuSprBankSet(lbl_1_bss_B1E[7], 1, 3);
            HuSprBankSet(lbl_1_bss_B1E[7], 2, 1);
        }
    }
    HuSprColorSet(lbl_1_bss_B1E[0], 0, color[0], color[1], color[2]);
    HuSprColorSet(lbl_1_bss_B1E[7], 0, color[4], color[5], color[6]);
    HuSprPosSet(lbl_1_bss_B1A[0], 1, 288.0f, 92.0f);
    HuSprPosSet(lbl_1_bss_B1A[0], 2, 288.0f, 92.0f);
    HuSprPosSet(lbl_1_bss_B1A[0], 3, 288.0f, 308.0f);
    HuSprPosSet(lbl_1_bss_B1A[0], 4, 104.0f, 60.0f);
    HuSprTPLvlSet(lbl_1_bss_B1A[0], 2, 1.0f);
    HuSprTPLvlSet(lbl_1_bss_B1A[0], 3, 1.0f);
    HuSprScaleSet(lbl_1_bss_B1A[0], 2, 0.55f, 0.55f);
    HuSprScaleSet(lbl_1_bss_B1A[0], 3, 0.55f, 0.55f);
}

void fn_1_25424(void)
{
    s16 i;
    Vec pos;
    Vec winPos;

    for (i = 0; i < 2; i++) {
        SingGrpInfoGet(((s16(*)[7])lbl_1_bss_B1E)[i][0], &pos, NULL);
        winPos.x = pos.x - 84.0f;
        winPos.y = pos.y - 12.0f;
        HuWinPosSet(((s16(*)[7])lbl_1_bss_B1E)[i][1], winPos.x, winPos.y);
        SingGrpMemberInfoGet(((s16(*)[7])lbl_1_bss_B1E)[i][0], &pos, NULL, 1);
        winPos.x = pos.x - 105.0f;
        winPos.y = pos.y - 19.0f;
        HuWinPosSet(((s16(*)[7])lbl_1_bss_B1E)[i][2], winPos.x, winPos.y);
        SingGrpMemberInfoGet(((s16(*)[7])lbl_1_bss_B1E)[i][0], &pos, NULL, 1);
        winPos.x = 105.0f + pos.x;
        winPos.y = pos.y - 19.0f;
        winPos.x -= ((s16(*)[7])lbl_1_bss_B1E)[i][5];
        if (((s16(*)[7])lbl_1_bss_B1E)[i][4] >= 1) {
            if (((s16(*)[7])lbl_1_bss_B1E)[i][4] == 1) {
                ((s16(*)[7])lbl_1_bss_B1E)[i][5] += 1;
                if (((s16(*)[7])lbl_1_bss_B1E)[i][5] >= ((s16(*)[7])lbl_1_bss_B1E)[i][6]) {
                    ((s16(*)[7])lbl_1_bss_B1E)[i][5] = 0;
                }
            } else {
                ((s16(*)[7])lbl_1_bss_B1E)[i][4] -= 1;
            }
        }
        HuWinPosSet(((s16(*)[7])lbl_1_bss_B1E)[i][3], winPos.x, winPos.y);
    }
    SingGrpMemberInfoGet(lbl_1_bss_B1A[0], &pos, NULL, 1);
    winPos.x = 161.0f;
    winPos.y = pos.y - 37.5f;
    HuWinPosSet((&lbl_1_bss_B1A[0])[1], winPos.x, winPos.y);
}

void fn_1_258BC(void)
{
    s16 i;
    s16 grp;
    s16 spr;
    s16 win;

    for (i = 0; i < 2; i++) {
        grp = ((s16(*)[7])lbl_1_bss_B1E)[i][0] = HuSprGrpCreate(20);
        spr = HuSprCreate(SingAnim[38], 800, 0);
        HuSprGrpMemberSet(grp, 0, spr);
        spr = HuSprCreate(SingAnim[40], 700, 0);
        HuSprGrpMemberSet(grp, 1, spr);
        spr = HuSprCreate(SingAnim[57], 990, 0);
        HuSprGrpMemberSet(grp, 2, spr);
        spr = HuSprCreate(SingAnim[41], 900, 0);
        HuSprGrpMemberSet(grp, 3, spr);
        if (i == 0) {
            spr = HuSprCreate(SingAnim[41], 900, 0);
            HuSprGrpMemberSet(grp, 4, spr);
            spr = HuSprCreate(SingAnim[42], 900, 0);
            HuSprGrpMemberSet(grp, 5, spr);
            spr = HuSprCreate(SingAnim[43], 900, 0);
            HuSprGrpMemberSet(grp, 6, spr);
        } else {
            spr = HuSprCreate(SingAnim[44], 900, 0);
            HuSprGrpMemberSet(grp, 4, spr);
            spr = HuSprCreate(SingAnim[45], 900, 0);
            HuSprGrpMemberSet(grp, 5, spr);
            spr = HuSprCreate(SingAnim[46], 900, 0);
            HuSprGrpMemberSet(grp, 6, spr);
        }
        spr = HuSprCreate(SingAnim[32], 700, 0);
        HuSprGrpMemberSet(grp, 7, spr);
        spr = HuSprCreate(SingAnim[56], 100, 0);
        HuSprGrpMemberSet(grp, 8, spr);
        if (i == 1) {
            spr = HuSprCreate(SingAnim[39], 900, 0);
            HuSprGrpMemberSet(grp, 9, spr);
            spr = HuSprCreate(SingAnim[47], 800, 0);
            HuSprGrpMemberSet(grp, 10, spr);
            spr = HuSprCreate(SingAnim[48], 800, 0);
            HuSprGrpMemberSet(grp, 11, spr);
            spr = HuSprCreate(SingAnim[48], 800, 0);
            HuSprGrpMemberSet(grp, 12, spr);
            spr = HuSprCreate(SingAnim[48], 800, 0);
            HuSprGrpMemberSet(grp, 13, spr);
            spr = HuSprCreate(SingAnim[49], 800, 0);
            HuSprGrpMemberSet(grp, 14, spr);
            spr = HuSprCreate(SingAnim[65], 800, 0);
            HuSprGrpMemberSet(grp, 15, spr);
        }
        win = ((s16(*)[7])lbl_1_bss_B1E)[i][1] = SingWinCreate(168, 32, 600);
        win = ((s16(*)[7])lbl_1_bss_B1E)[i][2] = SingWinCreate(210, 32, 600);
        win = ((s16(*)[7])lbl_1_bss_B1E)[i][3] = SingWinCreate(420, 32, 600);
        HuSprGrpPosSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 1000.0f, 1000.0f);
    }
    grp = lbl_1_bss_B1A[0] = HuSprGrpCreate(20);
    spr = HuSprCreate(SingAnim[50], 900, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    spr = HuSprCreate(SingAnim[51], 900, 0);
    HuSprGrpMemberSet(grp, 1, spr);
    spr = HuSprCreate(SingAnim[52], 100, 0);
    HuSprGrpMemberSet(grp, 2, spr);
    spr = HuSprCreate(SingAnim[54], 200, 0);
    HuSprGrpMemberSet(grp, 3, spr);
    spr = HuSprCreate(SingAnim[55], 900, 0);
    HuSprGrpMemberSet(grp, 4, spr);
    spr = HuSprCreate(SingAnim[48], 800, 0);
    HuSprGrpMemberSet(grp, 5, spr);
    spr = HuSprCreate(SingAnim[48], 800, 0);
    HuSprGrpMemberSet(grp, 6, spr);
    spr = HuSprCreate(SingAnim[49], 800, 0);
    HuSprGrpMemberSet(grp, 7, spr);
    win = lbl_1_bss_B1A[1] = SingWinCreate(420, 128, 600);
    HuSprPosSet(grp, 1, 288.0f, 92.0f);
    HuSprPosSet(grp, 2, 104.0f, 92.0f);
    HuSprPosSet(grp, 3, 288.0f, 308.0f);
    HuSprPosSet(grp, 4, 104.0f, 60.0f);
    HuSprTPLvlSet(grp, 1, 0.5f);
}

void fn_1_261C4(s16 show, s16 mode)
{
    s16 i;

    SingRecordUpdate();
    for (i = 0; i < 2; i++) {
        fn_1_1E724(((s16(*)[7])lbl_1_bss_B1E)[i][1]);
        fn_1_1E724(((s16(*)[7])lbl_1_bss_B1E)[i][2]);
        fn_1_1E724(((s16(*)[7])lbl_1_bss_B1E)[i][3]);
        HuSprGrpAttrSet(((s16(*)[7])lbl_1_bss_B1E)[i][0], 4);
    }
    HuSprGrpAttrSet(lbl_1_bss_B1A[0], 4);
    if (show) {
        if (mode == 1) {
            fn_1_20A64();
        }
        if (mode == 2) {
            fn_1_2206C();
        }
        if (mode == 3) {
            fn_1_22940();
        }
        if (mode == 4) {
            fn_1_238C8();
        }
        if (mode == 5) {
            fn_1_245F4();
        }
        mode == 6; // MATCH HACK
    }
}

void fn_1_26414(s16 show, s16 time, s16 dur, s16 mode)
{
    if (show != 0 && time == 0) {
        fn_1_261C4(1, mode);
    }
    if (show == 0 && time == dur) {
        fn_1_261C4(0, mode);
    }
    if (show != 0) {
        if (mode == 1) {
            fn_1_20F50(1, time, dur);
        }
        if (mode == 2) {
            fn_1_224E8(1, time);
        }
        if (mode == 3) {
            fn_1_22E68(1, time, dur);
        }
        if (mode == 4) {
            fn_1_23D74(1, time, dur);
        }
        if (mode == 5) {
            fn_1_24B1C(1, time);
        }
        mode == 6; // MATCH HACK
    } else {
        if (mode == 1) {
            fn_1_20F50(0, time, dur);
        }
        if (mode == 2) {
            fn_1_224E8(0, time);
        }
        if (mode == 3) {
            fn_1_22E68(0, time, dur);
        }
        if (mode == 4) {
            fn_1_23D74(0, time, dur);
        }
        if (mode == 5) {
            fn_1_24B1C(0, time);
        }
        mode == 6; // MATCH HACK
    }
}

void fn_1_26FD8(void)
{
    RankRec *rec = SingRecordSel;
    Vec pos;
    Vec num;
    s16 i;

    for (i = 0; i < 6; i++) {
        SingGrpInfoGet(SingGrp[i + 3], &pos, NULL);
        num.x = pos.x;
        num.y = 34.0f + pos.y;
        if (lbl_1_bss_B14[2] == 1) {
            if (SingSelect.slotSel == 0) {
                if (rec->bestTurn[i] > 0) {
                    fn_1_1E188(lbl_1_bss_B14[0], i * 2, 2, rec->bestTurn[i]);
                    fn_1_1DB74(lbl_1_bss_B14[0], i * 2, 2, rec->bestTurn[i], num.x, num.y, 30, 0);
                }
            } else {
                fn_1_1E188(lbl_1_bss_B14[0], i * 2, 2, rec->playNum[i]);
                fn_1_1DB74(lbl_1_bss_B14[0], i * 2, 2, rec->playNum[i], num.x, num.y, 30, 0);
            }
        }
    }
}

void fn_1_27204(void)
{
    s16 grp;
    s16 spr;

    grp = lbl_1_bss_B14[0] = HuSprGrpCreate(20);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 1, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 2, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 3, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 4, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 5, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 6, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 7, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 8, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 9, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 10, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 11, spr);
}

void fn_1_27458(s16 a0)
{
    RankRec *rec = SingRecordSel;

    s16 i;

    SingRecordUpdate();
    for (i = 0; i < 6; i++) {
        HuSprGrpAttrSet(lbl_1_bss_B14[0], 4);
    }
    if (a0 == 0 || SingSelect.mode == 1) {
        lbl_1_bss_B14[2] = 0;
    } else {
        lbl_1_bss_B14[2] = 1;
    }
}

void fn_1_275E4(void)
{
    Vec pos;
    Vec winPos;
    s16 i;

    for (i = 0; i < 8; i++) {
        SingGrpInfoGet(lbl_1_bss_B44[i][0], &pos, NULL);
        winPos.x = pos.x - 52.5f;
        winPos.y = pos.y;
        HuWinPosSet(lbl_1_bss_B44[i][1], winPos.x, winPos.y);
    }
    for (i = 0; i < 4; i++) {
        SingGrpMemberInfoGet(lbl_1_bss_B3A[0], &pos, NULL, i);
        if (i % 2 == 0) {
            winPos.x = pos.x - 325.5f;
            winPos.y = pos.y - 12.0f;
        } else {
            winPos.x = pos.x - 105.0f;
            winPos.y = pos.y;
        }
        HuWinPosSet((&lbl_1_bss_B3A[1])[i], winPos.x, winPos.y);
    }
}

void fn_1_2780C(void)
{
    s16 grp;
    s16 spr;
    s16 i;
    s16 win;

    for (i = 0; i < 8; i++) {
        grp = lbl_1_bss_B44[i][0] = HuSprGrpCreate(20);
        spr = HuSprCreate(SingAnim[36], 900, 0);
        HuSprGrpMemberSet(grp, 0, spr);
        spr = HuSprCreate(SingAnim[0], 800, 0);
        HuSprGrpMemberSet(grp, 1, spr);
        spr = HuSprCreate(SingAnim[37], 700, 0);
        HuSprGrpMemberSet(grp, 2, spr);
        spr = HuSprCreate(SingAnim[63], 700, 0);
        HuSprGrpMemberSet(grp, 3, spr);
        spr = HuSprCreate(SingAnim[48], 700, 0);
        HuSprGrpMemberSet(grp, 4, spr);
        spr = HuSprCreate(SingAnim[48], 700, 0);
        HuSprGrpMemberSet(grp, 5, spr);
        spr = HuSprCreate(SingAnim[48], 700, 0);
        HuSprGrpMemberSet(grp, 6, spr);
        spr = HuSprCreate(SingAnim[49], 700, 0);
        HuSprGrpMemberSet(grp, 7, spr);
        spr = HuSprCreate(SingAnim[65], 700, 0);
        HuSprGrpMemberSet(grp, 8, spr);
        lbl_1_bss_B44[i][1] = win = SingWinCreate(168, 32, 700);
        HuSprPosSet(grp, 1, -90.0f, 4.0f);
        HuSprPosSet(grp, 2, -90.0f, 4.0f);
        HuSprPosSet(grp, 3, -165.0f, 4.0f);
        HuSprScaleSet(grp, 1, 0.45f, 0.45f);
        HuSprScaleSet(grp, 2, 0.45f, 0.45f);
        HuSprTPLvlSet(grp, 1, 0.9f);
    }
    grp = lbl_1_bss_B3A[0] = HuSprGrpCreate(20);
    spr = HuSprCreate(SingAnim[58], 900, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    spr = HuSprCreate(SingAnim[36], 900, 1);
    HuSprGrpMemberSet(grp, 1, spr);
    spr = HuSprCreate(SingAnim[58], 900, 1);
    HuSprGrpMemberSet(grp, 2, spr);
    spr = HuSprCreate(SingAnim[36], 900, 1);
    HuSprGrpMemberSet(grp, 3, spr);
    lbl_1_bss_B3A[1] = win = SingWinCreate(672, 32, 700);
    lbl_1_bss_B3A[2] = win = SingWinCreate(210, 32, 700);
    lbl_1_bss_B3A[3] = win = SingWinCreate(672, 32, 700);
    win = SingWinCreate(210, 32, 700);
    lbl_1_bss_B3A[4] = win;
}

void fn_1_27F20(s16 show)
{
    RankRec *rec;
    s16 i;

    SingRecordUpdate();
    fn_1_1E724(lbl_1_bss_B3A[1]);
    fn_1_1E724(lbl_1_bss_B3A[2]);
    fn_1_1E724(lbl_1_bss_B3A[3]);
    fn_1_1E724(lbl_1_bss_B3A[4]);
    HuSprGrpAttrSet(lbl_1_bss_B3A[0], 4);
    for (i = 0; i < 8; i++) {
        fn_1_1E724(lbl_1_bss_B44[i][1]);
        HuSprGrpPosSet(lbl_1_bss_B44[i][0], 1000.0f, 1000.0f);
        HuSprGrpAttrSet(lbl_1_bss_B44[i][0], 4);
    }
    if (show) {
        for (i = 0; i < 8; i++) {
            rec = &SingRecord[i];
            HuSprAttrReset(lbl_1_bss_B44[i][0], 0, 4);
            HuSprAttrReset(lbl_1_bss_B44[i][0], 1, 4);
            HuSprAttrReset(lbl_1_bss_B44[i][0], 2, 4);
            HuSprBankSet(lbl_1_bss_B44[i][0], 0, 0);
            HuSprBankSet(lbl_1_bss_B44[i][0], 2, rec->charNo % 15);
            fn_1_1E648(lbl_1_bss_B44[i][1], (u32)rec->text[0], 0);
        }
    }
}

void fn_1_282D8(s16 show, s16 time, s16 dur)
{
    s16 i;
    Vec pos;

    if (show != 0 && time == 0) {
        fn_1_27F20(show);
    }
    if (show == 0 && time == dur) {
        fn_1_27F20(show);
    }
    if (show != 0) {
        for (i = 0; i < 8; i++) {
            pos.x = SingEaseOut(576.0f + lbl_1_data_2A0[i].x, lbl_1_data_2A0[i].x, time - i, 20.0f);
            pos.y = SingEaseOut(lbl_1_data_2A0[i].y, lbl_1_data_2A0[i].y, time - i, 20.0f);
            pos.z = 0.0f;
            HuSprGrpPosSet(lbl_1_bss_B44[i][0], pos.x, pos.y);
        }
    } else {
        for (i = 0; i < 8; i++) {
            pos.x = SingEaseIn(lbl_1_data_2A0[i].x, lbl_1_data_2A0[i].x - 576.0f, time - i, 20.0f);
            pos.y = SingEaseIn(lbl_1_data_2A0[i].y, lbl_1_data_2A0[i].y, time - i, 20.0f);
            pos.z = 0.0f;
            HuSprGrpPosSet(lbl_1_bss_B44[i][0], pos.x, pos.y);
        }
    }
}

void fn_1_28D1C(s16 show, s16 player)
{
    RankRec *rec;
    s16 no;

    SingRecordUpdate();
    if (player == 0) {
        rec = &SingRecordSel[0];
        no = SingSelect.recNo;
    }
    if (player == 1) {
        rec = &SingRecordSel[1];
        no = SingSelect.recNo2;
    }
    HuSprAttrReset(lbl_1_bss_B3A[0], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B3A[0], 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B3A[0], 2, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B3A[0], 3, HUSPR_ATTR_DISPOFF);
    fn_1_1E648(lbl_1_bss_B3A[1], 0x80090, 0);
    fn_1_1E648(lbl_1_bss_B3A[3], 0x80091, 0);
    HuSprAttrReset(lbl_1_bss_B44[no][0], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B44[no][0], 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_B44[no][0], 2, HUSPR_ATTR_DISPOFF);
    HuSprBankSet(lbl_1_bss_B44[no][0], 0, 0);
    HuSprBankSet(lbl_1_bss_B44[no][0], 2, rec->charNo % 15);
    fn_1_1E648(lbl_1_bss_B44[no][1], (u32)rec->text[0], 0);
}

void fn_1_29108(s16 show, s16 time, s16 dur, s16 sel)
{
    s16 no;
    RankRec *rec;
    Vec pos;
    s16 i;

    if (show != 0 && time == 0) {
        fn_1_28D1C(show, sel);
    }
    if (show == 0 && time == dur) {
        fn_1_28D1C(show, sel);
    }
    if (sel == 0) {
        rec = &SingRecordSel[0];
        no = SingSelect.recNo;
    }
    if (sel == 1) {
        rec = &SingRecordSel[1];
        no = SingSelect.recNo2;
    }
    if (show != 0) {
        pos.x = SingEaseOut(576.0f + lbl_1_data_33C[0].x, lbl_1_data_33C[0].x, time, 25.0f);
        pos.y = SingEaseOut(lbl_1_data_33C[0].y, lbl_1_data_33C[0].y, time, 25.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B44[no][0], pos.x, pos.y);
        for (i = 0; i < 4; i++) {
            pos.x = SingEaseOut(576.0f + lbl_1_data_33C[i + 1].x, lbl_1_data_33C[i + 1].x,
                time - i / 2 - 1, 25.0f);
            pos.y = SingEaseOut(lbl_1_data_33C[i + 1].y, lbl_1_data_33C[i + 1].y,
                time - i / 2 - 1, 25.0f);
            pos.z = 0.0f;
            HuSprPosSet(lbl_1_bss_B3A[0], i, pos.x, pos.y);
        }
    } else {
        pos.x = SingEaseIn(lbl_1_data_33C[0].x, lbl_1_data_33C[0].x - 576.0f, time, 25.0f);
        pos.y = SingEaseIn(lbl_1_data_33C[0].y, lbl_1_data_33C[0].y, time, 25.0f);
        pos.z = 0.0f;
        HuSprGrpPosSet(lbl_1_bss_B44[no][0], pos.x, pos.y);
        for (i = 0; i < 4; i++) {
            pos.x = SingEaseIn(lbl_1_data_33C[i + 1].x, lbl_1_data_33C[i + 1].x - 576.0f,
                time - i / 2 - 1, 25.0f);
            pos.y = SingEaseIn(lbl_1_data_33C[i + 1].y, lbl_1_data_33C[i + 1].y,
                time - i / 2 - 1, 25.0f);
            pos.z = 0.0f;
            HuSprPosSet(lbl_1_bss_B3A[0], i, pos.x, pos.y);
        }
    }
    if (show != 0 && time == dur) {
        fn_1_2B008(lbl_1_bss_B3A[0], 1, rec->text[1], lbl_1_bss_B3A[0], 3, rec->text[2], 0, 12);
    }
    if (show == 0 && time == 0) {
        fn_1_2AF84();
    }
}

void fn_1_29708(s16 showList)
{
    RankRec *rec;
    RankRec *recA;
    s16 i;

    SingRecordUpdate();
    recA = &SingRecordSel[0];
    if (SingSelect.mode == 1) {
        return;
    }
    HuSprAttrSet(lbl_1_bss_B1E[7], 14, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(lbl_1_bss_B1E[7], 15, HUSPR_ATTR_DISPOFF);
    if (SingSelect.slotSel == 0) {
        HuSprAttrReset(lbl_1_bss_B1E[7], 14, HUSPR_ATTR_DISPOFF);
        HuSprPosSet(lbl_1_bss_B1E[7], 14, -40.0f, 8.0f);
        fn_1_1E188(lbl_1_bss_B1E[7], 11, 3, recA->turnTotal);
        fn_1_1DB74(lbl_1_bss_B1E[7], 11, 3, recA->turnTotal, 50, 8, 30, 1);
    } else {
        HuSprAttrReset(lbl_1_bss_B1E[7], 15, HUSPR_ATTR_DISPOFF);
        HuSprPosSet(lbl_1_bss_B1E[7], 15, 52.0f, 8.0f);
        fn_1_1E188(lbl_1_bss_B1E[7], 11, 3, recA->playTotal);
        fn_1_1DB74(lbl_1_bss_B1E[7], 11, 3, recA->playTotal, -38, 8, 30, 1);
    }
    if (showList) {
        for (i = 0; i < 8; i++) {
            rec = &SingRecord[i];
            if (rec->rank == -1) {
                continue;
            }
            HuSprAttrSet(lbl_1_bss_B44[i][0], 7, HUSPR_ATTR_DISPOFF);
            HuSprAttrSet(lbl_1_bss_B44[i][0], 8, HUSPR_ATTR_DISPOFF);
            if (SingSelect.slotSel == 0) {
                HuSprAttrReset(lbl_1_bss_B44[i][0], 7, HUSPR_ATTR_DISPOFF);
                HuSprPosSet(lbl_1_bss_B44[i][0], 7, 164.0f, 12.0f);
                fn_1_1E188(lbl_1_bss_B44[i][0], 4, 3, rec->turnTotal % 999);
                fn_1_1DB74(lbl_1_bss_B44[i][0], 4, 3, rec->turnTotal % 999, 254, 12, 30, 1);
            } else {
                HuSprAttrReset(lbl_1_bss_B44[i][0], 8, HUSPR_ATTR_DISPOFF);
                HuSprPosSet(lbl_1_bss_B44[i][0], 8, 256.0f, 12.0f);
                fn_1_1E188(lbl_1_bss_B44[i][0], 4, 3, rec->playTotal % 999);
                fn_1_1DB74(lbl_1_bss_B44[i][0], 4, 3, rec->playTotal % 999, 166, 12, 30, 1);
            }
        }
    }
}

void fn_1_29C68(s16 show)
{
    RankRec *rec;
    s16 i;

    SingRecordUpdate();
    for (i = 0; i < 8; i++) {
        fn_1_1E724(lbl_1_bss_B44[i][1]);
        HuSprGrpPosSet(lbl_1_bss_B44[i][0], 1000.0f, 1000.0f);
        HuSprGrpAttrSet(lbl_1_bss_B44[i][0], HUSPR_ATTR_DISPOFF);
    }
    if (show) {
        for (i = 0; i < 8; i++) {
            rec = &SingRecord[i];
            if (rec->rank == -1) {
                continue;
            }
            HuSprAttrReset(lbl_1_bss_B44[i][0], 0, HUSPR_ATTR_DISPOFF);
            HuSprAttrReset(lbl_1_bss_B44[i][0], 1, HUSPR_ATTR_DISPOFF);
            HuSprAttrReset(lbl_1_bss_B44[i][0], 2, HUSPR_ATTR_DISPOFF);
            HuSprAttrReset(lbl_1_bss_B44[i][0], 3, HUSPR_ATTR_DISPOFF);
            HuSprBankSet(lbl_1_bss_B44[i][0], 0, 2);
            HuSprBankSet(lbl_1_bss_B44[i][0], 2, rec->charNo % 15);
            HuSprBankSet(lbl_1_bss_B44[i][0], 3, rec->rank % 8);
            fn_1_1E648(lbl_1_bss_B44[i][1], (u32)rec->text[0], 0);
            HuSprPosSet(lbl_1_bss_B44[i][0], 7, 164.0f, 12.0f);
            fn_1_1E188(lbl_1_bss_B44[i][0], 4, 3, rec->turnTotal % 999);
            fn_1_1DB74(lbl_1_bss_B44[i][0], 4, 3, rec->turnTotal % 999, 254, 12, 30, 1);
        }
        fn_1_29708(1);
    }
}

void fn_1_2A0F8(s16 show, s16 time, s16 dur)
{
    Vec pos;
    s16 i;
    s16 slot;

    if (show != 0 && time == 0) {
        fn_1_29C68(show);
    }
    if (show == 0 && time == dur) {
        fn_1_29C68(show);
    }
    if (lbl_1_bss_32 >= SingRankedNum - 3) {
        lbl_1_bss_32 = SingRankedNum - 3;
    }
    if (lbl_1_bss_32 <= 0) {
        lbl_1_bss_32 = 0;
    }
    if (lbl_1_bss_30 >= 2) {
        lbl_1_bss_30 = 2;
    }
    if (lbl_1_bss_30 <= 0) {
        lbl_1_bss_30 = 0;
    }
    if (show != 0) {
        for (i = 0; i < 3; i++) {
            slot = SingRankOrder[i + lbl_1_bss_32];
            pos.x = SingEaseOut(576.0f + lbl_1_data_378[i].x, lbl_1_data_378[i].x, time - i, 20.0f);
            pos.y = SingEaseOut(lbl_1_data_378[i].y, lbl_1_data_378[i].y, time - i, 20.0f);
            pos.z = 0.0f;
            HuSprGrpPosSet(lbl_1_bss_B44[slot][0], pos.x, pos.y);
        }
    } else {
        for (i = 0; i < 3; i++) {
            slot = SingRankOrder[i + lbl_1_bss_32];
            pos.x = SingEaseIn(lbl_1_data_378[i].x, 576.0f + lbl_1_data_378[i].x, time - i, 20.0f);
            pos.y = SingEaseIn(lbl_1_data_378[i].y, lbl_1_data_378[i].y, time - i, 20.0f);
            pos.z = 0.0f;
            HuSprGrpPosSet(lbl_1_bss_B44[slot][0], pos.x, pos.y);
        }
    }
}

void fn_1_2A51C(void)
{
    s16 changed;
    s16 oldCursor;
    s16 oldTop;
    s16 num;

    changed = 0;
    oldCursor = lbl_1_bss_30;
    oldTop = lbl_1_bss_32;
    if (lbl_1_bss_3C < 0) {
        lbl_1_bss_3C = 0;
    }
    if (lbl_1_bss_3C >= 10) {
        lbl_1_bss_3C = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            if (--lbl_1_bss_30 < 0) {
                lbl_1_bss_30 = 0;
                if (--lbl_1_bss_32 < 0) {
                    lbl_1_bss_32 = 0;
                }
            }
            fn_1_29C68(1);
            fn_1_2A0F8(1, 35, 30);
            changed = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            num = SingRankedNum;
            if (num >= 3) {
                num = 3;
            }
            if (++lbl_1_bss_30 >= num) {
                lbl_1_bss_30 = num - 1;
                if (lbl_1_bss_30 <= 0) {
                    lbl_1_bss_30 = 0;
                }
                if (++lbl_1_bss_32 > SingRankedNum - 3) {
                    lbl_1_bss_32 = SingRankedNum - 3;
                    if (lbl_1_bss_32 <= 0) {
                        lbl_1_bss_32 = 0;
                    }
                }
            }
            changed = 1;
            fn_1_29C68(1);
            fn_1_2A0F8(1, 35, 30);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
        }
        if (oldCursor != lbl_1_bss_30 || oldTop != lbl_1_bss_32) {
            HuAudFXPlay(0x25);
            if (SingRankedNum > 3) {
                fn_1_5934();
                if (lbl_1_bss_32 == SingRankedNum - 3) {
                    fn_1_56D8(1, -1, 332.0f, 210.0f, 0.0f, 122.0f);
                } else if (lbl_1_bss_32 == 0) {
                    fn_1_56D8(2, -1, 332.0f, 210.0f, 0.0f, 122.0f);
                } else {
                    fn_1_56D8(3, -1, 332.0f, 210.0f, 0.0f, 122.0f);
                }
            }
            if (oldTop != lbl_1_bss_32) {
                fn_1_5B3C();
            }
            lbl_1_bss_3C = 0;
        }
    }
    lbl_1_bss_3C++;
}

void fn_1_2AF84(void)
{
    fn_1_1E724(SingScrollWin[0].winId);
    fn_1_1E724(SingScrollWin[1].winId);
    SingScrollWin[0].wait = 0;
    SingScrollWin[1].wait = 0;
}

/* Points the two scroll windows at messages and places each beside a sprite group or member. */
void fn_1_2B008(s16 grpId, s16 sprNo, u8 *mess, s16 grpId2, s16 sprNo2, u8 *mess2, s16 flag, s16 ofsY)
{
    ScrollWin *work = NULL;
    HuVec2f size;
    Vec pos;

    work = &SingScrollWin[0];
    work->grpId = -1;
    work->sprNo = -1;
    if (grpId != -1) {
        work->grpId = grpId;
        work->sprNo = sprNo;
        fn_1_1E4F4(work->winId, (u32)mess, flag, 0);
        HuWinMesMaxSizeGet(1, &size, (u32)mess);
        work->scrollMax = 210.0f + size.x;
        if (work->sprNo == -1) {
            SingGrpInfoGet(work->grpId, &pos, NULL);
        } else {
            SingGrpMemberInfoGet(work->grpId, &pos, NULL, work->sprNo);
        }
        work->clipX = 1.1111f * (pos.x - 105.0f);
        work->ofsY = ofsY;
        work->clipW = 233.331f;
    }
    work = &SingScrollWin[1];
    work->grpId = -1;
    work->sprNo = -1;
    if (grpId2 != -1) {
        work->grpId = grpId2;
        work->sprNo = sprNo2;
        fn_1_1E4F4(work->winId, (u32)mess2, flag, 0);
        HuWinMesMaxSizeGet(1, &size, (u32)mess2);
        work->scrollMax = 210.0f + size.x;
        if (work->sprNo == -1) {
            SingGrpInfoGet(work->grpId, &pos, NULL);
        } else {
            SingGrpMemberInfoGet(work->grpId, &pos, NULL, work->sprNo);
        }
        work->clipX = 1.1111f * (pos.x - 105.0f);
        work->ofsY = ofsY;
        work->clipW = 233.331f;
    }
    HuWinPosSet(SingScrollWin[0].winId, 1000.0f, 1000.0f);
    HuWinPosSet(SingScrollWin[1].winId, 1000.0f, 1000.0f);
    SingScrollWin[0].wait = 0;
    SingScrollWin[1].wait = 0;
    SingScrollWin[0].scroll = 10000;
    SingScrollWin[1].scroll = 10000;
    HuPrcVSleep();
    SingScrollWin[0].wait = 120;
    SingScrollWin[1].wait = 120;
    SingScrollWin[0].scroll = 210;
    SingScrollWin[1].scroll = 210;
}

void fn_1_2B5E8(void)
{
    Vec pos;
    Vec winPos;
    s16 i;
    ScrollWin *work = NULL;

    for (i = 0; i < 2; i++) {
        work = &SingScrollWin[i];
        if (work->grpId == -1) {
            continue;
        }
        if (work->sprNo == -1) {
            SingGrpInfoGet(work->grpId, &pos, NULL);
        } else {
            SingGrpMemberInfoGet(work->grpId, &pos, NULL, work->sprNo);
        }
        winPos.x = 105.0f + pos.x;
        winPos.y = pos.y - 12.0f + work->ofsY;
        winPos.x -= work->scroll;
        if (work->wait >= 1) {
            if (work->wait == 1) {
                work->scroll++;
                if (work->scroll >= work->scrollMax) {
                    work->scroll = 0;
                }
            } else {
                work->wait--;
            }
        }
        HuWinPosSet(work->winId, winPos.x, winPos.y);
        HuWinScissorSet(work->winId, work->clipX, 0, work->clipW, 480);
    }
}

static inline void UpdateScoreMarks(void)
{
    RankRec *rec = SingRecordSel;
    s16 i;
    Vec pos;
    Vec numPos;

    for (i = 0; i < 6; i++) {
        SingGrpInfoGet(SingGrp[i + 3], &pos, NULL);
        numPos.x = pos.x;
        numPos.y = 34.0f + pos.y;
        if (lbl_1_bss_B14[2] == 1) {
            if (SingSelect.slotSel == 0) {
                if (rec->bestTurn[i] > 0) {
                    fn_1_1E188(lbl_1_bss_B14[0], i * 2, 2, rec->bestTurn[i]);
                    fn_1_1DB74(lbl_1_bss_B14[0], i * 2, 2, rec->bestTurn[i], numPos.x, numPos.y, 30, 0);
                }
            } else {
                fn_1_1E188(lbl_1_bss_B14[0], i * 2, 2, rec->playNum[i]);
                fn_1_1DB74(lbl_1_bss_B14[0], i * 2, 2, rec->playNum[i], numPos.x, numPos.y, 30, 0);
            }
        }
    }
}

void fn_1_2B838(void)
{
    ScrollWin *work = NULL;
    s16 i;

    for (i = 0; i < 2; i++) {
        work = &SingScrollWin[i];
        work->winId = SingWinCreate(420, 32, 90);
        work->grpId = -1;
        work->sprNo = -1;
        work->scroll = 0;
        work->scrollMax = 0;
    }
}

void fn_1_2B958(void)
{
    fn_1_275E4();
    UpdateScoreMarks();
    fn_1_25424();
    fn_1_1ECEC();
    fn_1_2B5E8();
}

void fn_1_2C15C(void)
{
    s16 spr;
    s16 grp;

    fn_1_2780C();
    grp = lbl_1_bss_B14[0] = HuSprGrpCreate(20);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 1, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 2, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 3, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 4, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 5, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 6, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 7, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 8, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 9, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 10, spr);
    spr = HuSprCreate(SingAnim[35], 0, 0);
    HuSprGrpMemberSet(grp, 11, spr);
    fn_1_258BC();
    fn_1_1EE88();
    fn_1_2B838();
    fn_1_27F20(0);
    fn_1_27458(0);
    fn_1_261C4(0, 0);
    fn_1_1F4D4(0, -1);
    SetModelView(0);
    fn_1_2AF84();
    omAddObjEx(SingObjMan, 0x1000, 0x10, 0x10, -1, (OMOBJFUNC)fn_1_2B958);
}
