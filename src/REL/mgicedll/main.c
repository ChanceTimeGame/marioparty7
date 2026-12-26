/* mgicedll: 8-player "Ice Battle" minigame (MP7_8M_801). Functions are in address order. */
#include "REL/mgicedll.h"

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

#define ICE_PLAYER_POS(no) (lbl_1_data_53C[lbl_1_bss_1338[no].posNo])

/* Initialized data (.data). */
OMOBJ *lbl_1_data_0[8] = { 0 };
u32 lbl_1_data_20[1] = { 0xFFFFFFFF };
s8 lbl_1_data_24[1] = { 0x04 };
s8 lbl_1_data_25[1] = { 0x05 }; /* ice blocks needed to win, 3 or 5 (chosen in fn_1_6528) */
u8 lbl_1_data_26[6] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
HuVecF lbl_1_data_2C[8][3] = {
    { { -466.0f, 0.0f, -384.0f }, { -389.0f, 0.0f, -321.0f }, { -312.0f, 0.0f, -257.0f } },
    { { -355.0f, 0.0f, -489.0f }, { -296.0f, 0.0f, -408.0f }, { -238.0f, 0.0f, -327.0f } },
    { { -221.0f, 0.0f, -562.0f }, { -185.0f, 0.0f, -469.0f }, { -148.0f, 0.0f, -376.0f } },
    { { -73.0f, 0.0f, -600.0f }, { -61.0f, 0.0f, -501.0f }, { -49.0f, 0.0f, -401.0f } },
    { { 73.0f, 0.0f, -600.0f }, { 61.0f, 0.0f, -501.0f }, { 49.0f, 0.0f, -401.0f } },
    { { 221.0f, 0.0f, -562.0f }, { 185.0f, 0.0f, -469.0f }, { 148.0f, 0.0f, -376.0f } },
    { { 355.0f, 0.0f, -489.0f }, { 296.0f, 0.0f, -408.0f }, { 238.0f, 0.0f, -327.0f } },
    { { 466.0f, 0.0f, -384.0f }, { 389.0f, 0.0f, -321.0f }, { 312.0f, 0.0f, -257.0f } },
};
HuVecF lbl_1_data_14C[8][5] = {
    { { -482.0f, 0.0f, -397.0f }, { -435.0f, 0.0f, -359.0f }, { -389.0f, 0.0f, -321.0f }, { -343.0f, 0.0f, -283.0f }, { -297.0f, 0.0f, -244.0f } },
    { { -367.0f, 0.0f, -505.0f }, { -332.0f, 0.0f, -457.0f }, { -296.0f, 0.0f, -408.0f }, { -261.0f, 0.0f, -360.0f }, { -226.0f, 0.0f, -311.0f } },
    { { -229.0f, 0.0f, -581.0f }, { -207.0f, 0.0f, -525.0f }, { -185.0f, 0.0f, -469.0f }, { -163.0f, 0.0f, -414.0f }, { -141.0f, 0.0f, -358.0f } },
    { { -76.0f, 0.0f, -620.0f }, { -68.0f, 0.0f, -560.0f }, { -61.0f, 0.0f, -501.0f }, { -54.0f, 0.0f, -441.0f }, { -46.0f, 0.0f, -382.0f } },
    { { 76.0f, 0.0f, -620.0f }, { 68.0f, 0.0f, -560.0f }, { 61.0f, 0.0f, -501.0f }, { 54.0f, 0.0f, -441.0f }, { 46.0f, 0.0f, -382.0f } },
    { { 229.0f, 0.0f, -581.0f }, { 207.0f, 0.0f, -525.0f }, { 185.0f, 0.0f, -469.0f }, { 163.0f, 0.0f, -414.0f }, { 141.0f, 0.0f, -358.0f } },
    { { 367.0f, 0.0f, -505.0f }, { 332.0f, 0.0f, -457.0f }, { 296.0f, 0.0f, -408.0f }, { 261.0f, 0.0f, -360.0f }, { 226.0f, 0.0f, -311.0f } },
    { { 482.0f, 0.0f, -397.0f }, { 435.0f, 0.0f, -359.0f }, { 389.0f, 0.0f, -321.0f }, { 343.0f, 0.0f, -283.0f }, { 297.0f, 0.0f, -244.0f } },
};
HuVecF lbl_1_data_32C[8] = {
    { 0.0f, 50.5f, 0.0f },
    { 0.0f, 36.0f, 0.0f },
    { 0.0f, 21.5f, 0.0f },
    { 0.0f, 7.0f, 0.0f },
    { 0.0f, -7.0f, 0.0f },
    { 0.0f, -21.5f, 0.0f },
    { 0.0f, -36.0f, 0.0f },
    { 0.0f, -50.5f, 0.0f },
};
HuVecF lbl_1_data_38C[4][3] = {
    { { -412.0f, 0.0f, -442.0f }, { -344.0f, 0.0f, -369.0f }, { -276.0f, 0.0f, -296.0f } },
    { { -151.0f, 0.0f, -585.0f }, { -126.0f, 0.0f, -488.0f }, { -101.0f, 0.0f, -392.0f } },
    { { 151.0f, 0.0f, -585.0f }, { 126.0f, 0.0f, -488.0f }, { 101.0f, 0.0f, -392.0f } },
    { { 412.0f, 0.0f, -442.0f }, { 344.0f, 0.0f, -369.0f }, { 276.0f, 0.0f, -296.0f } },
};
HuVecF lbl_1_data_41C[4][5] = {
    { { -426.0f, 0.0f, -457.0f }, { -385.0f, 0.0f, -413.0f }, { -344.0f, 0.0f, -369.0f }, { -303.0f, 0.0f, -325.0f }, { -262.0f, 0.0f, -281.0f } },
    { { -156.0f, 0.0f, -605.0f }, { -141.0f, 0.0f, -547.0f }, { -126.0f, 0.0f, -488.0f }, { -111.0f, 0.0f, -430.0f }, { -96.0f, 0.0f, -372.0f } },
    { { 156.0f, 0.0f, -605.0f }, { 141.0f, 0.0f, -547.0f }, { 126.0f, 0.0f, -488.0f }, { 111.0f, 0.0f, -430.0f }, { 96.0f, 0.0f, -372.0f } },
    { { 426.0f, 0.0f, -457.0f }, { 385.0f, 0.0f, -413.0f }, { 344.0f, 0.0f, -369.0f }, { 303.0f, 0.0f, -325.0f }, { 262.0f, 0.0f, -281.0f } },
};
HuVecF lbl_1_data_50C[4] = {
    { 0.0f, 43.0f, 0.0f },
    { 0.0f, 14.5f, 0.0f },
    { 0.0f, -14.5f, 0.0f },
    { 0.0f, -43.0f, 0.0f },
};
HuVecF lbl_1_data_53C[8] = {
    { -565.0f, 0.0f, -490.0f },
    { -430.0f, 0.0f, -610.0f },
    { -270.0f, 0.0f, -695.0f },
    { -95.0f, 0.0f, -745.0f },
    { 95.0f, 0.0f, -745.0f },
    { 270.0f, 0.0f, -695.0f },
    { 430.0f, 0.0f, -610.0f },
    { 565.0f, 0.0f, -490.0f },
};
HuVecF lbl_1_data_59C[8] = {
    { -235.0f, 0.0f, -180.0f },
    { -170.0f, 0.0f, -240.0f },
    { -110.0f, 0.0f, -275.0f },
    { -35.0f, 0.0f, -305.0f },
    { 35.0f, 0.0f, -305.0f },
    { 110.0f, 0.0f, -275.0f },
    { 170.0f, 0.0f, -240.0f },
    { 235.0f, 0.0f, -180.0f },
};
HuVecF lbl_1_data_5FC[8][8] = {
    { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
    { { -100.0f, 0.0f, 0.0f }, { 100.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
    { { -120.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 120.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
    { { -180.0f, 0.0f, 0.0f }, { -60.0f, 0.0f, 0.0f }, { 60.0f, 0.0f, 0.0f }, { 180.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
    { { -140.0f, 0.0f, 40.0f }, { -60.0f, 0.0f, -40.0f }, { 20.0f, 0.0f, 40.0f }, { 100.0f, 0.0f, -40.0f }, { 180.0f, 0.0f, 40.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
    { { -180.0f, 0.0f, 40.0f }, { -100.0f, 0.0f, -40.0f }, { -20.0f, 0.0f, 40.0f }, { 60.0f, 0.0f, -40.0f }, { 140.0f, 0.0f, 40.0f }, { 220.0f, 0.0f, -40.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
    { { -190.0f, 0.0f, 40.0f }, { -125.0f, 0.0f, -40.0f }, { -60.0f, 0.0f, 40.0f }, { 5.0f, 0.0f, -40.0f }, { 70.0f, 0.0f, 40.0f }, { 135.0f, 0.0f, -40.0f }, { 200.0f, 0.0f, 40.0f }, { 0.0f, 0.0f, 0.0f } },
    { { -210.0f, 0.0f, 40.0f }, { -150.0f, 0.0f, -40.0f }, { -90.0f, 0.0f, 40.0f }, { -30.0f, 0.0f, -40.0f }, { 30.0f, 0.0f, 40.0f }, { 90.0f, 0.0f, -40.0f }, { 150.0f, 0.0f, 40.0f }, { 210.0f, 0.0f, -40.0f } },
};
HuVecF lbl_1_data_8FC[8] = {
    { 0.0f, 50.5f, 0.0f },
    { 0.0f, 36.0f, 0.0f },
    { 0.0f, 21.5f, 0.0f },
    { 0.0f, 7.0f, 0.0f },
    { 0.0f, -7.0f, 0.0f },
    { 0.0f, -21.5f, 0.0f },
    { 0.0f, -36.0f, 0.0f },
    { 0.0f, -50.5f, 0.0f },
};
HuVecF lbl_1_data_95C = { 0.0f, 0.0f, 0.0f };
HuVecF lbl_1_data_968 = { 0.0f, 0.0f, 0.0f };
u32 lbl_1_data_974[12] = { 0x00560000, 0x009B0000, 0x00A00000, 0x00A10000, 0x00A20000, 0x00A80000, 0x009C0000, 0x009D0000, 0x009E0000, 0x009F0000, 0x00A70000, 0x00A90000 };
char lbl_1_data_9A4[28] = "*** Preread running... ***\n";
char lbl_1_data_9C0[22] = "*** Preread End. ***\n";
char lbl_1_data_9D6[54] = "# --------------------------------------------------\n";
char lbl_1_data_A0C[37] = "# IDX GRP COM DIF CHR PAD - CNT WIN\n";
char lbl_1_data_A31[37] = "# %3d %3d %3d %3d %3d %3d - %3d %3d\n";
char lbl_1_data_A56[10] = "# %3d \x81\xA9\n"; /* arrow at the current minigame */
char lbl_1_data_A60[8] = "# %3d\n";
HuVecF lbl_1_data_A68 = { 0.9f, 1.0f, 0.65f };
u32 lbl_1_data_A74[8] = { 0x00BE001F, 0x00BE0021, 0x00BE0022, 0x00BE0023, 0x00BE0020, 0x00BE0024, 0x00BE0025, 0x00000000 };
HuVecF lbl_1_data_A94[4] = {
    { 900.0f, 0.0f, -800.0f },
    { 0.0f, 0.0f, -900.0f },
    { -250.0f, 0.0f, -980.0f },
    { -270.0f, -230.0f, -980.0f },
};
char lbl_1_data_AC4[8] = "pengin1";
char lbl_1_data_ACC[8] = "pengin2";
char lbl_1_data_AD4[8] = "pengin3";
char lbl_1_data_ADC[8] = "pengin4";
char lbl_1_data_AE4[8] = "pengin5";
char lbl_1_data_AEC[8] = "pengin7";
s16 lbl_1_data_AF4[1] = { 0x003C };
BOOL lbl_1_data_AF8[5] = { 0x00000001, 0x00000001, 0x00000001, 0x00000001, 0x00000001 };
char lbl_1_data_B0C[12] = "ice-grid110";
char lbl_1_data_B18[16] = "ice-g020m0_obj1";
char lbl_1_data_B28[10] = "ice-cyl58";
s16 lbl_1_data_B32[1] = { -1 };
s16 lbl_1_data_B34[1] = { -1 };
u32 lbl_1_data_B38[3] = { 0x00BE0015, 0x00BE0016, 0x00BE0017 };
u32 lbl_1_data_B44[2] = { 0x00BE0013, 0x00BE0014 };
char lbl_1_data_B4C[136] = "# --------------------------------------------------\n# MP7_8M_801 : 8P Ice Battle\n# --------------------------------------------------\n";

/* .bss, declared last address first. */
ICEPLAYERREC lbl_1_bss_1338[8];
OMOBJ *lbl_1_bss_1334;
ICE10F4REC lbl_1_bss_10F4[18];
u8 lbl_1_bss_10B2[0x42];
s8 lbl_1_bss_10AA[8];
s8 lbl_1_bss_10A2[8];
s8 lbl_1_bss_109A[8];
s16 lbl_1_bss_1098;
ICESTAGEREC lbl_1_bss_D78[8][5];
ICESTAGEREC lbl_1_bss_BE8[4][5];
HuVecF lbl_1_bss_A08[8][5]; /* solo: curve start */
HuVecF lbl_1_bss_828[8][5]; /* solo: curve control 1 */
HuVecF lbl_1_bss_648[8][5]; /* solo: curve control 2 */
HuVecF lbl_1_bss_468[8][5]; /* solo: curve end (goal) */
HuVecF lbl_1_bss_378[4][5]; /* pair: curve start */
HuVecF lbl_1_bss_288[4][5]; /* pair: curve control 1 */
HuVecF lbl_1_bss_198[4][5]; /* pair: curve control 2 */
HuVecF lbl_1_bss_A8[4][5]; /* pair: curve end (goal) */
s32 lbl_1_bss_A0[2];
HuVecF lbl_1_bss_40[8];
s16 lbl_1_bss_3C;
s16 lbl_1_bss_3A;
s16 lbl_1_bss_38;
s32 lbl_1_bss_34;
s16 lbl_1_bss_30;
s8 lbl_1_bss_2F;
s8 lbl_1_bss_2E;
s8 lbl_1_bss_2D; /* players (solo) or pairs one block short of the goal, as last announced by fn_1_E29C */
s8 lbl_1_bss_2C;
u8 lbl_1_bss_2B;
u8 lbl_1_bss_2A;
u8 lbl_1_bss_29;
s8 lbl_1_bss_28;
s32 lbl_1_bss_24;
s32 lbl_1_bss_20;
OMOBJ *lbl_1_bss_18[2];
OMOBJ *lbl_1_bss_14;
OMOBJ *lbl_1_bss_10;
OMOBJ *lbl_1_bss_C;
OMOBJ *lbl_1_bss_8;
OMOBJ *lbl_1_bss_4;
OMOBJMAN *lbl_1_bss_0;

/* Pan of a sound at x position x (same formula as M778_PAN in m778). */
#define ICE_PAN(x) (0.5 + (64.0f + 63.0f * (0.25f * ((x) / 400.0f))))
/* Minigame bonus coins of a player. */
static inline s16 IceCoinBonusGet(s16 playerNo)
{
    return GwPlayer[playerNo].mgCoinBonus;
}

static inline void IceMgNoSet(s32 mgNo)
{
    GWMgUnlockSet(mgNo);
    GwSystem.mgNo = mgNo - 701;
}

#define ICE_VOL(z) (0.5 + (104.0f + 23.0f * (1.0f + (z) / 400.0f)))
/* Requests sound no (record of lbl_1_bss_10F4) at a position; fn_1_4 plays it on the next frame. */
#define ICE_SND_REQ_POS(no, x, z) \
    if (lbl_1_bss_10F4[no].count < 3) { \
        lbl_1_bss_10F4[no].a[lbl_1_bss_10F4[no].count] = (x); \
        lbl_1_bss_10F4[no].b[lbl_1_bss_10F4[no].count] = (z); \
        lbl_1_bss_10F4[no].count++; \
    }
#define ICE_SND_REQ(no) ICE_SND_REQ_POS(no, 0.0f, 0.0f)
#define ICE_ROUND_NAME(no) (lbl_1_bss_1338[lbl_1_bss_10AA[no]].charNo + 0x10000)
#define ICE_MES_WAIT(allCom) \
    if (allCom) { \
        HuPrcSleep(60); \
    } else { \
        fn_1_12A38(); \
    }
#define ICE_WIN_NAME(no) (lbl_1_bss_1338[lbl_1_bss_109A[no]].charNo + 0x10000)
#define ICE_WIN_PAD(no) (lbl_1_bss_1338[lbl_1_bss_109A[no]].padNo + 0x40000)
#define ICE_WIN_CHAR(no) (lbl_1_bss_109A[no] == -1 ? -1 : lbl_1_bss_1338[lbl_1_bss_109A[no]].charNo)

void fn_1_0(void)
{
}

/* Sound callback (fn_1_4, object in bss_1334): for each of the 18 sound slots in bss_10F4 (0x20-byte records, count at 0),
 * caps the count at 3, and while it is positive plays the slot's sound (seId, -1 is silent) and pans it by the
 * last a[] position, then counts the slot down. Then the eight player voices take the pan of their model's x position. */
void fn_1_4(void)
{
    s32 i;
    ICEPLAYERREC *rec;
    s32 snd;

    for (i = 0; i < 18; i++) {
        s32 seId[18] = { 0x000003EE, 0x000003EF, 0x000003F0, 0x000003F1, 0x000003F2, 0x000003AE, 0x000003AF, 0x000003B0,
                         0x000003B1, 0x000003B2, 0x000003B3, 0x00000025, 0x00000026, 0x00000028, 0x00000347, 0x00000348,
                         0x00000349, 0x0000036B };

        if (lbl_1_bss_10F4[i].count > 3) {
            lbl_1_bss_10F4[i].count = 3;
        }
        if (lbl_1_bss_10F4[i].count > 0) {
            if (seId[i] != -1) {
                f32 x = lbl_1_bss_10F4[i].a[lbl_1_bss_10F4[i].count - 1];
                f32 z = lbl_1_bss_10F4[i].b[lbl_1_bss_10F4[i].count - 1];

                snd = HuAudFXPlay(seId[i]);
                lbl_1_bss_10F4[i].snd = snd;
                HuAudFXPanning(snd, ICE_PAN(x));
            }
            lbl_1_bss_10F4[i].count--;
        }
    }
    for (i = 0; i < 8; i++) {
        HuVecF pos;
        f32 x;

        rec = &lbl_1_bss_1338[i];
        Hu3DModelPosGet(lbl_1_data_0[rec->playerNo]->mdlId[0], &pos);
        x = pos.x;
        CharModelVoicePanSet(rec->charNo, ICE_PAN(x));
    }
}

/* Maps a0 + 0x2BD to a code; unmatched values pass a0 through. */
s32 fn_1_2CC(s32 a0)
{
    switch (a0 + 0x2BD) {
    case 0x2C3: return 0x0D;
    case 0x309: return 0x52;
    case 0x30E: return 0x57;
    case 0x30F: return 0x58;
    case 0x310: return 0x59;
    case 0x316: return 0x5F;
    case 0x30A: return 0x53;
    case 0x30B: return 0x54;
    case 0x30C: return 0x55;
    case 0x30D: return 0x56;
    case 0x315: return 0x5E;
    case 0x317: return 0x60;
    }
    return a0;
}

/* Same case table as fn_1_2CC, returning the code in the high halfword; unmatched values pass a0 through. */
s32 fn_1_3A0(s32 a0)
{
    switch (a0 + 0x2BD) {
    case 0x2C3: return 0x00560000;
    case 0x309: return 0x009B0000;
    case 0x30E: return 0x00A00000;
    case 0x30F: return 0x00A10000;
    case 0x310: return 0x00A20000;
    case 0x316: return 0x00A80000;
    case 0x30A: return 0x009C0000;
    case 0x30B: return 0x009D0000;
    case 0x30C: return 0x009E0000;
    case 0x30D: return 0x009F0000;
    case 0x315: return 0x00A70000;
    case 0x317: return 0x00A90000;
    }
    return a0;
}

/* Async preload: picks a data id from the table at bss_10B2 (indexed by bss_2A) through the same case table, reads it, copies it to ARAM and ends the process. */
void fn_1_474(void)
{
    s32 code;
    s32 handle;
    s32 dataNum;
    s32 id;

    handle = -1;
    code = lbl_1_bss_10B2[lbl_1_bss_2A];
    switch (code + 0x2BD) {
    case 0x2C3: id = 0x00560000; break;
    case 0x309: id = 0x009B0000; break;
    case 0x30E: id = 0x00A00000; break;
    case 0x30F: id = 0x00A10000; break;
    case 0x310: id = 0x00A20000; break;
    case 0x316: id = 0x00A80000; break;
    case 0x30A: id = 0x009C0000; break;
    case 0x30B: id = 0x009D0000; break;
    case 0x30C: id = 0x009E0000; break;
    case 0x30D: id = 0x009F0000; break;
    case 0x315: id = 0x00A70000; break;
    case 0x317: id = 0x00A90000; break;
    }
    dataNum = id;
    OSReport(lbl_1_data_9A4);
    handle = HuDataDirReadAsync(dataNum);
    while (!HuDataGetAsyncStat(handle)) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(dataNum);
    while (HuARDMACheck() != 0) {
        HuPrcVSleep();
    }
    HuDataDirClose(dataNum);
    OSReport(lbl_1_data_9C0);
    HuPrcEnd();
}

void fn_1_60C(void)
{
    u32 i;

    for (i = 0; i < 12; i++) {
        HuARDirFree(lbl_1_data_974[i]);
    }
}

/* Ice-deck setup: builds a 12-entry order table (per lbl_1_bss_1098 mode), shuffles it, and copies the result to lbl_1_bss_10B2. */
void fn_1_65C(void)
{
    s16 order[64];
    s16 i;
    s16 t;

    lbl_1_bss_2A = 0;
    lbl_1_bss_2B = 12;
    order[0] = 6;
    order[1] = 0x4C;
    order[2] = 0x51;
    order[3] = 0x52;
    order[4] = 0x53;
    order[5] = 0x59;
    order[6] = 0x4D;
    order[7] = 0x4E;
    order[8] = 0x4F;
    order[9] = 0x50;
    order[10] = 0x58;
    order[11] = 0x5A;

    switch (lbl_1_bss_1098) {
    case 0:
        lbl_1_bss_2B = 6;
        order[0] = order[6];
        order[1] = order[7];
        order[2] = order[8];
        order[3] = order[9];
        order[4] = order[10];
        order[5] = order[11];
        order[6] = order[7] = order[8] = order[9] = order[10] = order[11] = 0;
        break;
    case 1:
        lbl_1_bss_2B = 6;
        order[6] = order[7] = order[8] = order[9] = order[10] = order[11] = 0;
        break;
    }

    if (lbl_1_bss_1098 == 0 || lbl_1_bss_1098 == 1) {
        for (i = 0; i < 16; i++) {
            fn_1_112A4(order, lbl_1_bss_2B);
        }
    } else {
        for (i = 0; i < 16; i++) {
            fn_1_112A4(order, lbl_1_bss_2B / 2);
        }
        for (i = 0; i < 16; i++) {
            fn_1_112A4(&order[6], lbl_1_bss_2B / 2);
        }
        for (i = 1; i < lbl_1_bss_2B / 2; i += 2) {
            t = order[i];
            order[i] = order[i + lbl_1_bss_2B / 2 - 1];
            order[i + lbl_1_bss_2B / 2 - 1] = t;
        }
    }

    for (i = 0; i < lbl_1_bss_2B; i++) {
        lbl_1_bss_10B2[i] = (u8)order[i];
    }
}

/* Per-player state init (called from 1138). For each of the eight slots fills its 9-byte bss_1338 record from GwPlayerConf
 * (byte 0 slot, 1 grp, 2 iscom, 3 dif, 4 charNo, 5 padNo) and sets byte 7 to the last other slot with the same pad.
 * Then prints the table with OSReport. With bss_20 == 1 it also collects the slots with the top mgCoinBonus into bss_10AA
 * (count bss_2E, last one in bss_28) and the rest into bss_10A2, bumps byte 6 of each top slot's record, sets bss_2C and
 * builds bss_109A (count bss_2F); both lists are sorted by grp. */
void fn_1_984(void)
{
    s16 i;
    s16 j;
    s16 bonus;
    s16 otherNum;
    ICEPLAYERREC *rec;
    s8 tmp;

    for (i = 0; i < 8; i++) {
        rec = &lbl_1_bss_1338[i];
        rec->playerNo = i;
        rec->grp = GwPlayerConf[rec->playerNo].grp;
        rec->iscom = GwPlayerConf[rec->playerNo].iscom;
        rec->dif = GwPlayerConf[rec->playerNo].dif;
        rec->charNo = GwPlayerConf[rec->playerNo].charNo;
        rec->padNo = GwPlayerConf[rec->playerNo].padNo;
        for (j = 0; j < 8; j++) {
            if (i != j && rec->padNo == GwPlayerConf[j].padNo) {
                rec->mate = j;
            }
        }
    }
    OSReport(lbl_1_data_9D6);
    OSReport(lbl_1_data_A0C);
    for (i = 0; i < 8; i++) {
        rec = &lbl_1_bss_1338[i];
        OSReport(lbl_1_data_A31, rec->playerNo, rec->grp, rec->iscom, rec->dif, rec->charNo, rec->padNo, rec->winCnt, IceCoinBonusGet(i));
    }
    OSReport(lbl_1_data_9D6);
    if (lbl_1_bss_20 != 1) {
        return;
    }
    lbl_1_bss_28 = -1;
    lbl_1_bss_2E = 0;
    memset(lbl_1_bss_10AA, -1, 8);
    memset(lbl_1_bss_10A2, -1, 8);
    memset(lbl_1_bss_109A, -1, 8);
    for (i = 0, bonus = 0; i < 8; i++) {
        if (bonus <= IceCoinBonusGet(i)) {
            bonus = IceCoinBonusGet(i);
        }
    }
    if (bonus >= 10) {
        for (i = 0, j = 0, otherNum = 0; i < 8; i++) {
            if (bonus == IceCoinBonusGet(i)) {
                lbl_1_bss_28 = i;
                lbl_1_bss_2E++;
                lbl_1_bss_10AA[j++] = i;
            } else {
                lbl_1_bss_10A2[otherNum++] = i;
            }
        }
        if (lbl_1_bss_2E == 0) {
            lbl_1_bss_28 = -1;
        } else {
            for (i = 0; i < 8; i++) {
                for (j = 0; j < lbl_1_bss_2E; j++) {
                    if (i == lbl_1_bss_10AA[j]) {
                        lbl_1_bss_1338[i].winCnt++;
                        if (lbl_1_data_25[0] == lbl_1_bss_1338[i].winCnt) {
                            lbl_1_bss_2C = 1;
                            lbl_1_bss_109A[lbl_1_bss_2F++] = i;
                        }
                        break;
                    }
                }
            }
        }
    }
    for (i = 0; i < lbl_1_bss_2E - 1; i++) {
        for (j = i + 1; j < lbl_1_bss_2E; j++) {
            if (lbl_1_bss_1338[lbl_1_bss_10AA[i]].grp > lbl_1_bss_1338[lbl_1_bss_10AA[j]].grp) {
                tmp = lbl_1_bss_10AA[i];
                lbl_1_bss_10AA[i] = lbl_1_bss_10AA[j];
                lbl_1_bss_10AA[j] = tmp;
            }
        }
    }
    if (lbl_1_bss_2C != 0) {
        for (i = 0; i < lbl_1_bss_2F - 1; i++) {
            for (j = i + 1; j < lbl_1_bss_2F; j++) {
                if (lbl_1_bss_1338[lbl_1_bss_109A[i]].grp > lbl_1_bss_1338[lbl_1_bss_109A[j]].grp) {
                    tmp = lbl_1_bss_109A[i];
                    lbl_1_bss_109A[i] = lbl_1_bss_109A[j];
                    lbl_1_bss_109A[j] = tmp;
                }
            }
        }
    }
}

/* Mode-data setup: clears MgModeWork, clears byte 6 of the eight 9-byte records at bss_1338, then runs the deck setup. */
void fn_1_10AC(void)
{
    s16 i;

    for (i = 0; i < 0x100; i++) {
        MgModeWork[i] = 0;
    }
    for (i = 0; i < 8; i++) {
        lbl_1_bss_1338[i].winCnt = 0;
    }
    fn_1_65C();
}

/* Per-match init: with bss_20 clear, zeroes MgModeWork and the bss_1338 flags and calls fn_1_65C. Otherwise reads MgModeWork back into the mode globals and the bss_10B2 list. Then prints the deck report. */
void fn_1_1138(void)
{
    s16 i;
    s16 k;

    if (lbl_1_bss_20 == 0) {
        fn_1_10AC();
    } else {
        lbl_1_bss_1098 = MgModeWork[0];
        lbl_1_bss_1338[0].winCnt = MgModeWork[1];
        lbl_1_bss_1338[1].winCnt = MgModeWork[2];
        lbl_1_bss_1338[2].winCnt = MgModeWork[3];
        lbl_1_bss_1338[3].winCnt = MgModeWork[4];
        lbl_1_bss_1338[4].winCnt = MgModeWork[5];
        lbl_1_bss_1338[5].winCnt = MgModeWork[6];
        lbl_1_bss_1338[6].winCnt = MgModeWork[7];
        lbl_1_bss_1338[7].winCnt = MgModeWork[8];
        lbl_1_data_24[0] = (s8)MgModeWork[9];
        lbl_1_data_25[0] = (s8)MgModeWork[10];
        lbl_1_bss_2A = MgModeWork[0x64];
        lbl_1_bss_2B = MgModeWork[0x65];
        for (i = 0, k = 0x66; i < lbl_1_bss_2B; i++) {
            lbl_1_bss_10B2[i] = MgModeWork[k++];
        }
        lbl_1_bss_2A++;
        if (lbl_1_bss_2A >= lbl_1_bss_2B) {
            fn_1_65C();
        }
        lbl_1_bss_2D = (s8)MgModeWork[0xC9];
        lbl_1_data_26[0] = MgModeWork[0xCA];
        lbl_1_data_26[1] = MgModeWork[0xCB];
        lbl_1_data_26[2] = MgModeWork[0xCC];
        lbl_1_data_26[3] = MgModeWork[0xCD];
        lbl_1_data_26[4] = MgModeWork[0xCE];
    }
    fn_1_984();
    OSReport(lbl_1_data_9D6);
    for (i = 0; i < lbl_1_bss_2B; i++) {
        if (i == lbl_1_bss_2A) {
            OSReport(lbl_1_data_A56, lbl_1_bss_10B2[i] + 0x2BD);
        } else {
            OSReport(lbl_1_data_A60, lbl_1_bss_10B2[i] + 0x2BD);
        }
    }
    OSReport(lbl_1_data_9D6);
}

/* Copies the mode data into MgModeWork: fixed slots 0-10 from bss_1098, bss_1338 and the data bytes, 0x64-0x65 from bss_2A/2B, the bss_10B2 list at 0x66, bss_2D at 0xC9, and six data bytes at 0xCA. */
void fn_1_1530(void)
{
    s16 i;
    s16 k;

    MgModeWork[0] = (u8)lbl_1_bss_1098;
    MgModeWork[1] = lbl_1_bss_1338[0].winCnt;
    MgModeWork[2] = lbl_1_bss_1338[1].winCnt;
    MgModeWork[3] = lbl_1_bss_1338[2].winCnt;
    MgModeWork[4] = lbl_1_bss_1338[3].winCnt;
    MgModeWork[5] = lbl_1_bss_1338[4].winCnt;
    MgModeWork[6] = lbl_1_bss_1338[5].winCnt;
    MgModeWork[7] = lbl_1_bss_1338[6].winCnt;
    MgModeWork[8] = lbl_1_bss_1338[7].winCnt;
    MgModeWork[9] = lbl_1_data_24[0];
    MgModeWork[10] = lbl_1_data_25[0];
    MgModeWork[0x64] = lbl_1_bss_2A;
    MgModeWork[0x65] = lbl_1_bss_2B;
    i = 0;
    k = 0x66;
    for (; i < lbl_1_bss_2B; i++) {
        MgModeWork[k++] = lbl_1_bss_10B2[i];
    }
    MgModeWork[0xC9] = (u8)lbl_1_bss_2D;
    MgModeWork[0xCA] = lbl_1_data_26[0];
    MgModeWork[0xCB] = lbl_1_data_26[1];
    MgModeWork[0xCC] = lbl_1_data_26[2];
    MgModeWork[0xCD] = lbl_1_data_26[3];
    MgModeWork[0xCE] = lbl_1_data_26[4];
}

/* Scene light: white infinite static global light. */
void fn_1_179C(void)
{
    HU3D_LIGHTID light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);

    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
}

/* Shadow map setup: create the shadow camera, set its TP level and size, then place its three vectors. */
void fn_1_1830(void)
{
    HuVecF cam[3] = {
        { 0.0f, 5000.0f, 100.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.0f, 0.0f, -500.0f },
    };

    Hu3DShadowCreate(20.407948f, 10.0f, 5100.0f);
    Hu3DShadowTPLvlSet(0.2f);
    Hu3DShadowSizeSet(0x1E0);
    Hu3DShadowPosSet(&cam[0], &cam[1], &cam[2]);
}

/* Camera model for the scene object: mode 0 creates the camera model from the motion id and sets its layer, time and attributes; mode 1 starts the camera motion. */
void fn_1_18EC(s16 mode)
{
    OMOBJ *obj;

    obj = lbl_1_bss_10;
    switch (mode) {
    case 0:
        *obj->mdlId = Hu3DModelCameraCreate(*obj->mtnId, 1);
        Hu3DModelLayerSet(*obj->mdlId, 0);
        Hu3DMotionTimeSet(*obj->mdlId, 0.0f);
        Hu3DModelAttrSet(*obj->mdlId, 0x40000002);
        break;
    case 1:
        Hu3DCameraMotionStart(*obj->mdlId, 1);
        break;
    }
}

/* Camera object (object slot bss_10, fn_1_19A4): creates the camera with bit 1 and the camera motion from the
 * 0xBE000B data into mtnId[0]. Then objFunc is cleared and stat bit 0x100 set. */
void fn_1_19A4(OMOBJ *obj)
{
    Hu3DCameraCreate(1);
    *obj->mtnId = Hu3DMotionCreate(HuDataSelHeapReadNum(0xBE000B, HU_MEMNUM_OVL, HEAP_DATA));
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Stage model set (object slot bss_14, fn_1_1A08). Mode 0 builds eight rows of three models from mdlId[0..2] (data 0xBE0018,
 * 0xBE001A, 0xBE001C) into bss_D78; any other mode builds four rows from mdlId[3..5] (0xBE0019, 0xBE001B, 0xBE001D) into bss_BE8.
 * The first model of each set is created at row 0, slot 0, and linked for the other slots. Models A and B get the row rotation.
 * With bss_20 == 1 each slot whose bit i of data_26[slot] is set gets its positions and attributes. objFunc is cleared and stat bit 0x100 set. */
void fn_1_1A08(OMOBJ *obj)
{
    s32 i;
    s32 j;

    if (lbl_1_bss_1098 == 0) {
        for (i = 0; i < 8; i++) {
            for (j = 0; j < lbl_1_data_25[0]; j++) {
                if (i == 0 && j == 0) {
                    lbl_1_bss_D78[i][j].mdlA = obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0018, HU_MEMNUM_OVL, HEAP_DATA));
                } else {
                    lbl_1_bss_D78[i][j].mdlA = Hu3DModelLink(obj->mdlId[0]);
                }
                Hu3DModelRotSetV(lbl_1_bss_D78[i][j].mdlA, &lbl_1_data_32C[i]);
                Hu3DModelAttrSet(lbl_1_bss_D78[i][j].mdlA, 1);
                if (lbl_1_data_25[0] == 5) {
                    Hu3DModelScaleSetV(lbl_1_bss_D78[i][j].mdlA, &lbl_1_data_A68);
                }

                if (i == 0 && j == 0) {
                    lbl_1_bss_D78[i][j].mdlB = obj->mdlId[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE001A, HU_MEMNUM_OVL, HEAP_DATA));
                } else {
                    lbl_1_bss_D78[i][j].mdlB = Hu3DModelLink(obj->mdlId[1]);
                }
                Hu3DModelRotSetV(lbl_1_bss_D78[i][j].mdlB, &lbl_1_data_32C[i]);
                Hu3DModelAttrSet(lbl_1_bss_D78[i][j].mdlB, 1);
                Hu3DModelAttrSet(lbl_1_bss_D78[i][j].mdlB, 0x40000002);
                Hu3DModelLayerSet(lbl_1_bss_D78[i][j].mdlB, 4);
                if (lbl_1_data_25[0] == 5) {
                    Hu3DModelScaleSetV(lbl_1_bss_D78[i][j].mdlB, &lbl_1_data_A68);
                    Hu3DModelPosSetV(lbl_1_bss_D78[i][j].mdlB, &lbl_1_data_14C[i][j]);
                } else {
                    Hu3DModelPosSetV(lbl_1_bss_D78[i][j].mdlB, &lbl_1_data_2C[i][j]);
                }

                if (i == 0 && j == 0) {
                    lbl_1_bss_D78[i][j].mdlC = obj->mdlId[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE001C, HU_MEMNUM_OVL, HEAP_DATA));
                } else {
                    lbl_1_bss_D78[i][j].mdlC = Hu3DModelLink(obj->mdlId[2]);
                }
                Hu3DModelRotSetV(lbl_1_bss_D78[i][j].mdlC, &lbl_1_data_32C[i]);
                Hu3DModelAttrSet(lbl_1_bss_D78[i][j].mdlC, 1);
                Hu3DModelAttrSet(lbl_1_bss_D78[i][j].mdlC, 0x40000002);
                Hu3DModelLayerSet(lbl_1_bss_D78[i][j].mdlC, 4);
                if (lbl_1_data_25[0] == 5) {
                    Hu3DModelScaleSetV(lbl_1_bss_D78[i][j].mdlC, &lbl_1_data_A68);
                    Hu3DModelPosSetV(lbl_1_bss_D78[i][j].mdlC, &lbl_1_data_14C[i][j]);
                } else {
                    Hu3DModelPosSetV(lbl_1_bss_D78[i][j].mdlC, &lbl_1_data_2C[i][j]);
                }
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            for (j = 0; j < lbl_1_data_25[0]; j++) {
                if (i == 0 && j == 0) {
                    lbl_1_bss_BE8[i][j].mdlA = obj->mdlId[3] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0019, HU_MEMNUM_OVL, HEAP_DATA));
                } else {
                    lbl_1_bss_BE8[i][j].mdlA = Hu3DModelLink(obj->mdlId[3]);
                }
                Hu3DModelRotSetV(lbl_1_bss_BE8[i][j].mdlA, &lbl_1_data_50C[i]);
                Hu3DModelAttrSet(lbl_1_bss_BE8[i][j].mdlA, 1);
                if (lbl_1_data_25[0] == 5) {
                    Hu3DModelScaleSetV(lbl_1_bss_BE8[i][j].mdlA, &lbl_1_data_A68);
                }

                if (i == 0 && j == 0) {
                    lbl_1_bss_BE8[i][j].mdlB = obj->mdlId[4] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE001B, HU_MEMNUM_OVL, HEAP_DATA));
                } else {
                    lbl_1_bss_BE8[i][j].mdlB = Hu3DModelLink(obj->mdlId[4]);
                }
                Hu3DModelRotSetV(lbl_1_bss_BE8[i][j].mdlB, &lbl_1_data_50C[i]);
                Hu3DModelAttrSet(lbl_1_bss_BE8[i][j].mdlB, 1);
                Hu3DModelAttrSet(lbl_1_bss_BE8[i][j].mdlB, 0x40000002);
                Hu3DModelLayerSet(lbl_1_bss_BE8[i][j].mdlB, 4);
                if (lbl_1_data_25[0] == 5) {
                    Hu3DModelScaleSetV(lbl_1_bss_BE8[i][j].mdlB, &lbl_1_data_A68);
                    Hu3DModelPosSetV(lbl_1_bss_BE8[i][j].mdlB, &lbl_1_data_41C[i][j]);
                } else {
                    Hu3DModelPosSetV(lbl_1_bss_BE8[i][j].mdlB, &lbl_1_data_38C[i][j]);
                }

                if (i == 0 && j == 0) {
                    lbl_1_bss_BE8[i][j].mdlC = obj->mdlId[5] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE001D, HU_MEMNUM_OVL, HEAP_DATA));
                } else {
                    lbl_1_bss_BE8[i][j].mdlC = Hu3DModelLink(obj->mdlId[5]);
                }
                Hu3DModelRotSetV(lbl_1_bss_BE8[i][j].mdlC, &lbl_1_data_50C[i]);
                Hu3DModelAttrSet(lbl_1_bss_BE8[i][j].mdlC, 1);
                Hu3DModelAttrSet(lbl_1_bss_BE8[i][j].mdlC, 0x40000002);
                Hu3DModelLayerSet(lbl_1_bss_BE8[i][j].mdlC, 4);
                if (lbl_1_data_25[0] == 5) {
                    Hu3DModelScaleSetV(lbl_1_bss_BE8[i][j].mdlC, &lbl_1_data_A68);
                    Hu3DModelPosSetV(lbl_1_bss_BE8[i][j].mdlC, &lbl_1_data_41C[i][j]);
                } else {
                    Hu3DModelPosSetV(lbl_1_bss_BE8[i][j].mdlC, &lbl_1_data_38C[i][j]);
                }
            }
        }
    }

    if (lbl_1_bss_20 == 1) {
        if (lbl_1_bss_1098 == 0) {
            for (i = 0; i < 8; i++) {
                for (j = 0; j < lbl_1_data_25[0]; j++) {
                    if ((lbl_1_data_26[j] >> i) & 1) {
                        if (lbl_1_data_25[0] == 5) {
                            Hu3DModelPosSetV(lbl_1_bss_D78[i][j].mdlA, &lbl_1_data_14C[i][j]);
                            Hu3DModelPosSetV(lbl_1_bss_D78[i][j].mdlB, &lbl_1_data_14C[i][j]);
                        } else {
                            Hu3DModelPosSetV(lbl_1_bss_D78[i][j].mdlA, &lbl_1_data_2C[i][j]);
                            Hu3DModelPosSetV(lbl_1_bss_D78[i][j].mdlB, &lbl_1_data_2C[i][j]);
                        }
                        Hu3DModelAttrReset(lbl_1_bss_D78[i][j].mdlA, 1);
                        Hu3DModelAttrReset(lbl_1_bss_D78[i][j].mdlB, 1);
                        Hu3DModelAttrReset(lbl_1_bss_D78[i][j].mdlB, 0x40000002);
                        Hu3DModelAttrSet(lbl_1_bss_D78[i][j].mdlB, 0x40000001);
                    }
                }
            }
        } else {
            for (i = 0; i < 4; i++) {
                for (j = 0; j < lbl_1_data_25[0]; j++) {
                    if ((lbl_1_data_26[j] >> i) & 1) {
                        if (lbl_1_data_25[0] == 5) {
                            Hu3DModelPosSetV(lbl_1_bss_BE8[i][j].mdlA, &lbl_1_data_41C[i][j]);
                            Hu3DModelPosSetV(lbl_1_bss_BE8[i][j].mdlB, &lbl_1_data_41C[i][j]);
                        } else {
                            Hu3DModelPosSetV(lbl_1_bss_BE8[i][j].mdlA, &lbl_1_data_38C[i][j]);
                            Hu3DModelPosSetV(lbl_1_bss_BE8[i][j].mdlB, &lbl_1_data_38C[i][j]);
                        }
                        Hu3DModelAttrReset(lbl_1_bss_BE8[i][j].mdlA, 1);
                        Hu3DModelAttrReset(lbl_1_bss_BE8[i][j].mdlB, 1);
                        Hu3DModelAttrReset(lbl_1_bss_BE8[i][j].mdlB, 0x40000002);
                        Hu3DModelAttrSet(lbl_1_bss_BE8[i][j].mdlB, 0x40000001);
                    }
                }
            }
        }
    }

    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Penguin object step (object slot bss_18, set by fn_1_30E4). Two independent parts:
 * - Jumping penguin (models 2 and 3): bss_30 counts the frames since the last jump. Past 30 frames there is a 1 in 10 chance
 *   to show it again, but not while the walking penguin is near the hole (states 3 and 4). Motion times 28 and 89 queue the
 *   sounds of records 3 and 4. At the end of the motion it is hidden on a new random hook, or for good once bss_34 is set.
 * - Walking penguin (model 4): work[0] is the state, work[1] the frame, work[2] the length of the state. It walks in,
 *   plays two motions, walks to the hole and drops out of view, then stands at the first position for good (state 5). */
void fn_1_284C(OMOBJ *obj)
{
    char *hook[6] = { lbl_1_data_AC4, lbl_1_data_ACC, lbl_1_data_AD4, lbl_1_data_ADC, lbl_1_data_AE4, lbl_1_data_AEC };

    if (lbl_1_bss_30 > 30) {
        lbl_1_bss_30 = 0;
        if ((u32)frandmod(10) == 9 && (obj->work[0] < 3 || obj->work[0] == 5)) {
            Hu3DModelAttrReset(obj->mdlId[3], HU3D_MOTATTR_PAUSE);
            Hu3DModelAttrReset(obj->mdlId[2], 1);
            Hu3DModelAttrReset(obj->mdlId[3], 1);
            Hu3DModelShadowSet(obj->mdlId[2]);
        }
    } else {
        if (Hu3DMotionTimeGet(obj->mdlId[3]) == 28.0f && lbl_1_bss_34 == 0) {
            ICE_SND_REQ_POS(3, 422.0054f, -950.0f);
        }
        if (Hu3DMotionTimeGet(obj->mdlId[3]) == 89.0f && lbl_1_bss_34 == 0) {
            ICE_SND_REQ_POS(4, -250.0f, -980.0f);
        }
        if (Hu3DMotionEndCheck(obj->mdlId[3])) {
            if (lbl_1_bss_34 == 0) {
                Hu3DMotionTimeSet(obj->mdlId[3], 0.0f);
                Hu3DModelAttrSet(obj->mdlId[3], HU3D_MOTATTR_PAUSE);
                Hu3DModelShadowReset(obj->mdlId[2]);
                Hu3DModelHookReset(obj->mdlId[3]);
                Hu3DModelHookSet(obj->mdlId[3], hook[frandmod(6)], obj->mdlId[2]);
            } else {
                Hu3DModelShadowReset(obj->mdlId[2]);
                Hu3DModelAttrSet(obj->mdlId[2], 1);
                Hu3DModelAttrSet(obj->mdlId[3], 1);
                lbl_1_bss_30 = -1;
            }
        }
        lbl_1_bss_30++;
    }

    switch (obj->work[0]) {
    case 0: /* walk in */
        if (obj->work[1] >= obj->work[2]) {
            Hu3DMotionShiftSet(obj->mdlId[4], obj->mtnId[5], 0.0f, 4.0f, 0);
            obj->work[0] = 1;
            obj->work[1] = 0;
            obj->work[2] = 300;
            if (lbl_1_bss_34 == 0) {
                ICE_SND_REQ_POS(17, lbl_1_data_A94[1].x, lbl_1_data_A94[1].z);
            }
        } else {
            fn_1_119DC(obj->mdlId[4], &lbl_1_data_A94[0], &lbl_1_data_A94[1], obj->work[1], obj->work[2], 30.0f);
            obj->work[1]++;
        }
        break;
    case 1: /* wait */
        if (obj->work[1] >= obj->work[2]) {
            Hu3DMotionShiftSet(obj->mdlId[4], obj->mtnId[6], 0.0f, 4.0f, 0);
            obj->work[0] = 2;
            obj->work[1] = 0;
            obj->work[2] = 60;
        } else {
            obj->work[1]++;
        }
        break;
    case 2: /* second motion */
        if (obj->work[1] >= obj->work[2]) {
            Hu3DMotionShiftSet(obj->mdlId[4], obj->mtnId[4], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            obj->work[0] = 3;
            obj->work[1] = 0;
            obj->work[2] = 300;
        } else {
            obj->work[1]++;
        }
        break;
    case 3: /* walk to the hole */
        if (obj->work[1] >= obj->work[2]) {
            if (lbl_1_bss_2C == 0) {
                ICE_SND_REQ_POS(4, -250.0f, -980.0f);
            }
            Hu3DMotionShiftSet(obj->mdlId[4], obj->mtnId[5], 0.0f, 4.0f, 0);
            Hu3DModelShadowReset(obj->mdlId[4]);
            Hu3DMotionTimeSet(obj->mdlId[5], 0.0f);
            Hu3DModelAttrReset(obj->mdlId[5], HU3D_MOTATTR_PAUSE);
            Hu3DModelAttrReset(obj->mdlId[5], 1);
            obj->work[0] = 4;
            obj->work[1] = 0;
            obj->work[2] = 60;
        } else {
            fn_1_119DC(obj->mdlId[4], &lbl_1_data_A94[1], &lbl_1_data_A94[2], obj->work[1], obj->work[2], 30.0f);
            obj->work[1]++;
        }
        break;
    case 4: /* drop into the hole, then back to the first position */
        if (obj->work[1] >= obj->work[2]) {
            Hu3DMotionShiftSet(obj->mdlId[4], obj->mtnId[4], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            Hu3DModelPosSetV(obj->mdlId[4], &lbl_1_data_A94[0]);
            Hu3DModelShadowSet(obj->mdlId[4]);
            obj->work[0] = 5;
            obj->work[1] = 0;
            obj->work[2] = 600;
        } else {
            fn_1_119DC(obj->mdlId[4], &lbl_1_data_A94[2], &lbl_1_data_A94[3], obj->work[1], obj->work[2], 30.0f);
            obj->work[1]++;
        }
        break;
    case 5: /* done: never left */
        break;
    }
}

/* Character model object (object slot bss_18, fn_1_30E4): models 0 and 1 are placed from a fixed table, with a random
 * time scale on model 1; model 2 is scaled and animated, model 3 (pengin1) is hooked to model 2, and model 4 gets
 * five motions and the frame counter work[2] = 600. Model 5 is positioned and rotated. objFunc becomes fn_1_284C. */
void fn_1_30E4(OMOBJ *obj)
{
    HuVecF pos[2] = { { -565.0f, 0.0f, -830.0f }, { -485.0f, 0.0f, -870.0f } };
    f32 div;
    s16 mtn;
    s16 mtn2;
    s32 i;

    for (i = 0; i < 2; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE001E, HU_MEMNUM_OVL, HEAP_DATA));
        mtn = Hu3DJointMotion(obj->mdlId[i], HuDataSelHeapReadNum(lbl_1_data_A74[3], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelPosSetV(obj->mdlId[i], &pos[i]);
        Hu3DModelRotSetV(obj->mdlId[i], &lbl_1_data_8FC[1]);
        Hu3DMotionSet(obj->mdlId[i], mtn);
        Hu3DModelAttrSet(obj->mdlId[i], 0x40000001);
        Hu3DModelShadowSet(obj->mdlId[i]);
    }
    div = (f32)(u32)(frandmod(4) + 1);
    Hu3DMotionTimeSet(obj->mdlId[1], Hu3DMotionMaxTimeGet(obj->mdlId[1]) / div);

    obj->mdlId[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE001E, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelScaleSet(obj->mdlId[2], 3.5f, 3.5f, 3.5f);
    Hu3DModelLayerSet(obj->mdlId[2], 3);
    mtn2 = Hu3DJointMotion(obj->mdlId[2], HuDataSelHeapReadNum(lbl_1_data_A74[1], HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(obj->mdlId[2], mtn2);
    Hu3DModelAttrSet(obj->mdlId[2], 0x40000001);
    Hu3DModelShadowSet(obj->mdlId[2]);

    obj->mdlId[3] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0026, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[3], 3);
    Hu3DModelHookSet(obj->mdlId[3], lbl_1_data_AC4, obj->mdlId[2]);
    lbl_1_bss_30 = 0;

    obj->mdlId[4] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE001E, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelScaleSet(obj->mdlId[4], 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(obj->mdlId[4], 3);
    obj->mtnId[4] = Hu3DJointMotion(obj->mdlId[4], HuDataSelHeapReadNum(lbl_1_data_A74[4], HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[5] = Hu3DJointMotion(obj->mdlId[4], HuDataSelHeapReadNum(lbl_1_data_A74[5], HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[6] = Hu3DJointMotion(obj->mdlId[4], HuDataSelHeapReadNum(lbl_1_data_A74[6], HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(obj->mdlId[4], obj->mtnId[4]);
    Hu3DModelAttrSet(obj->mdlId[4], 0x40000001);
    Hu3DModelShadowSet(obj->mdlId[4]);
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 600;
    Hu3DModelPosSetV(obj->mdlId[4], &lbl_1_data_A94[0]);

    obj->mdlId[5] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0027, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[5], 3);
    Hu3DModelAttrSet(obj->mdlId[5], 0x40000002);
    Hu3DModelAttrSet(obj->mdlId[5], 1);
    Hu3DModelPosSet(obj->mdlId[5], lbl_1_data_A94[2].x, 40.0f, lbl_1_data_A94[2].z);
    Hu3DModelRotSet(obj->mdlId[5], 0.0f, 50.0f, 0.0f);

    obj->objFunc = fn_1_284C;
    omSetStatBit(obj, 0x100);
}

/* Five-slot motion check: flags slots whose motion time is at or past 299 or exactly 0 (AF8), starts their motion at 0, and while bss_38 is past AF4 picks one flagged slot at random to reset. Otherwise bss_38 counts up. */
void fn_1_35C4(void)
{
    s32 i;
    s32 no;
    f32 time;

    for (i = 0; i < 5; i++) {
        time = Hu3DMotionTimeGet(lbl_1_bss_4->mdlId[i + 4]);
        lbl_1_data_AF8[i] = (time >= 299.0 || 0.0 == time) ? TRUE : FALSE;
        if (lbl_1_data_AF8[i]) {
            Hu3DMotionTimeSet(lbl_1_bss_4->mdlId[i + 4], 0.0f);
            Hu3DModelAttrSet(lbl_1_bss_4->mdlId[i + 4], HU3D_MOTATTR_PAUSE);
            Hu3DModelAttrSet(lbl_1_bss_4->mdlId[i + 4], 1);
        }
    }
    if (lbl_1_bss_38 > lbl_1_data_AF4[0]) {
        if (lbl_1_data_AF8[0] == TRUE || lbl_1_data_AF8[1] == TRUE || lbl_1_data_AF8[2] == TRUE || lbl_1_data_AF8[3] == TRUE || lbl_1_data_AF8[4] == TRUE) {
            if ((u32)frandmod(5) == 4) {
                do {
                    no = frandmod(5);
                    HuPrcVSleep();
                } while (!lbl_1_data_AF8[no]);
                Hu3DModelAttrReset(lbl_1_bss_4->mdlId[no + 4], HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrReset(lbl_1_bss_4->mdlId[no + 4], 1);
                lbl_1_data_AF8[no] = FALSE;
            }
        }
        lbl_1_bss_38 = 0;
    } else {
        lbl_1_bss_38++;
    }
    HuPrcVSleep();
}

/* Stage model object (object slot bss_4): creates the ten arena models in obj->mdlId, sets their layers and
 * attributes, and builds the shadow map. The ice grid and cylinder models (0, 1) take their shadow object names
 * here; model 1 also flags its "ice-g020m0_obj1" part. With lbl_1_bss_20 set, one of models 2 or 3 gets its
 * attribute reset (by lbl_1_bss_1098 mode). The object then clears its objFunc and gets stat bit 0x100. */
void fn_1_3894(OMOBJ *obj)
{
    HSF_OBJECT *part;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0001, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[0], 2);
    Hu3DModelAttrSet(obj->mdlId[0], 0x40000001);
    Hu3DModelShadowMapSet(obj->mdlId[0]);
    Hu3DModelShadowMapObjReset(obj->mdlId[0], lbl_1_data_B0C);

    obj->mdlId[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0003, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[1], 1);
    Hu3DModelShadowMapSet(obj->mdlId[1]);
    Hu3DModelShadowMapObjReset(obj->mdlId[1], lbl_1_data_B18);
    Hu3DModelShadowMapObjReset(obj->mdlId[1], lbl_1_data_B28);
    Hu3DModelAttrSet(obj->mdlId[1], 0x40000002);
    part = Hu3DModelObjPtrGet(obj->mdlId[1], lbl_1_data_B18);
    part->flags |= 0x400;

    obj->mdlId[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0004, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[2], 3);
    Hu3DModelShadowMapSet(obj->mdlId[2]);
    Hu3DModelAttrSet(obj->mdlId[2], 1);

    obj->mdlId[3] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0005, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[3], 3);
    Hu3DModelShadowMapSet(obj->mdlId[3]);
    Hu3DModelAttrSet(obj->mdlId[3], 1);

    if (lbl_1_bss_20 == 1) {
        switch (lbl_1_bss_1098) {
        case 0:
            Hu3DModelAttrReset(lbl_1_bss_4->mdlId[2], 1);
            break;
        default:
            Hu3DModelAttrReset(lbl_1_bss_4->mdlId[3], 1);
            break;
        }
    }

    obj->mdlId[4] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0006, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mdlId[5] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0007, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mdlId[6] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0008, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mdlId[7] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0009, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mdlId[8] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE000A, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[4], 3);
    Hu3DModelLayerSet(obj->mdlId[5], 3);
    Hu3DModelLayerSet(obj->mdlId[6], 3);
    Hu3DModelLayerSet(obj->mdlId[7], 3);
    Hu3DModelLayerSet(obj->mdlId[8], 3);
    Hu3DModelAttrSet(obj->mdlId[4], 0x40000002);
    Hu3DModelAttrSet(obj->mdlId[5], 0x40000002);
    Hu3DModelAttrSet(obj->mdlId[6], 0x40000002);
    Hu3DModelAttrSet(obj->mdlId[7], 0x40000002);
    Hu3DModelAttrSet(obj->mdlId[8], 0x40000002);
    Hu3DModelAttrSet(obj->mdlId[4], 1);
    Hu3DModelAttrSet(obj->mdlId[5], 1);
    Hu3DModelAttrSet(obj->mdlId[6], 1);
    Hu3DModelAttrSet(obj->mdlId[7], 1);
    Hu3DModelAttrSet(obj->mdlId[8], 1);

    obj->mdlId[9] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE0002, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[9], 3);
    Hu3DModelAttrSet(obj->mdlId[9], 0x40000002);

    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Walks the model along a fixed path for 180 frames, then shifts to its loop motion and clears the object function. */
void fn_1_3CC0(OMOBJ *obj)
{
    HuVecF v[2] = { { 0.0f, 0.0f, 0.0f }, { -300.0f, 0.0f, 0.0f } };

    fn_1_119DC(*obj->mdlId, &v[0], &v[1], (f32)obj->work[0], 120.0f, 10.0f);
    if (++obj->work[0] > 180) {
        Hu3DMotionShiftSet(*obj->mdlId, *obj->mtnId, 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->objFunc = NULL;
    }
}

/* Starts the walk: shifts the model to its second motion (looping), resets work[0] and hands the object to fn_1_3CC0. */
void fn_1_3DC0(void)
{
    OMOBJ *obj;

    obj = lbl_1_bss_8;
    Hu3DMotionShiftSet(*obj->mdlId, obj->mtnId[1], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    obj->work[0] = 0;
    obj->objFunc = fn_1_3CC0;
}

/* Once the current motion ends, shifts to the motion indexed by work[2] (looping) and clears work[2] and objFunc. */
void fn_1_3E38(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(*obj->mdlId)) {
        Hu3DMotionShiftSet(*obj->mdlId, obj->mtnId[obj->work[2]], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[2] = 0;
        obj->objFunc = NULL;
    }
}

/* Motion shift to mtnId[idx] over end frames; unless next is -1, chains to fn_1_3E38 with work[2] = next. */
void fn_1_3EC0(s16 idx, f32 end, u32 attr, s16 next)
{
    OMOBJ *obj;

    obj = lbl_1_bss_8;
    Hu3DMotionShiftSet(*obj->mdlId, obj->mtnId[idx], 0.0f, end, attr);
    if (next != -1) {
        obj->work[2] = next;
        obj->objFunc = fn_1_3E38;
    }
}

/* Model object (object slot bss_8): creates model 0 and its five joint motions, starts motion 0 looping at frame 0,
 * sets its position and rotation from the fixed vectors, shadows it, and clears objFunc and sets stat bit 0x100. */
void fn_1_3F58(OMOBJ *obj)
{
    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBE000D, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[0] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xBE000E, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[1] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xBE000F, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[2] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xBE0010, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[3] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xBE0011, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[4] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xBE0012, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, 0x40000001);
    Hu3DModelPosSetV(obj->mdlId[0], &lbl_1_data_95C);
    Hu3DModelRotSetV(obj->mdlId[0], &lbl_1_data_968);
    Hu3DModelShadowSet(obj->mdlId[0]);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Eases the model's rotation over a per-record path (record work[0] picks the start and end vectors), then loops motion 0 once the turn settles or after 90 frames. */
void fn_1_40F8(OMOBJ *obj)
{
    HuVecF rot;

    fn_1_119DC(obj->mdlId[0], &lbl_1_data_59C[lbl_1_bss_1338[obj->work[0]].posNo], &lbl_1_bss_40[lbl_1_bss_1338[obj->work[0]].posNo], obj->work[2], 60.0f, 0.0f);
    Hu3DModelRotGet(obj->mdlId[0], &rot);
    if (++obj->work[2] > 90 || (obj->work[2] > 60 && fabs(rot.y) < 0.01)) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->objFunc = NULL;
    }
}

/* Starts a player's path: shifts its model to motion 2 (looping), stores src as the path's end vector for the player's current record, resets work[2] and hands off to fn_1_40F8. */
void fn_1_427C(s16 idx, HuVecF *src)
{
    OMOBJ *obj;

    obj = lbl_1_data_0[idx];
    Hu3DMotionShiftSet(*obj->mdlId, obj->mtnId[2], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    lbl_1_bss_40[lbl_1_bss_1338[obj->work[0]].posNo] = *src;
    obj->work[2] = 0;
    obj->objFunc = fn_1_40F8;
}

/* Turns the model along its record's path over 90 frames (record work[0] picks the start and end vectors), then loops motion 0 and clears objFunc. */
void fn_1_4354(OMOBJ *obj)
{
    HuVecF rot;

    fn_1_119DC(*obj->mdlId,
               &lbl_1_data_53C[lbl_1_bss_1338[obj->work[0]].posNo],
               &lbl_1_data_59C[lbl_1_bss_1338[obj->work[0]].posNo],
               (f32)obj->work[2], 90.0f, 0.0f);
    Hu3DModelRotGet(*obj->mdlId, &rot);
    if (++obj->work[2] > 90) {
        Hu3DMotionShiftSet(*obj->mdlId, *obj->mtnId, 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->objFunc = NULL;
    }
}

/* Starts a player's turn motion: shifts its model to motion 2 (looping), resets work[2] and hands off to fn_1_4354. */
void fn_1_447C(s16 idx)
{
    OMOBJ *obj;

    obj = lbl_1_data_0[idx];
    Hu3DMotionShiftSet(*obj->mdlId, obj->mtnId[2], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    obj->work[2] = 0;
    obj->objFunc = fn_1_4354;
}

/* Per-frame wait for a character motion shift: when the model's motion ends, shifts the character to mtnId[work[2]] (looping), then clears work[2] and objFunc. */
void fn_1_4504(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(*obj->mdlId)) {
        CharMotionShiftSet((s16)obj->work[1], obj->mtnId[obj->work[2]], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[2] = 0;
        obj->objFunc = NULL;
    }
}

/* Character motion shift for player idx to its motion motIdx over time frames; unless next is -1, sets work[2] = next and hands off to fn_1_4504. */
void fn_1_458C(s16 idx, s16 motIdx, f32 time, u32 attr, s16 next)
{
    OMOBJ *obj;

    obj = lbl_1_data_0[idx];
    CharMotionShiftSet((s16)obj->work[1], obj->mtnId[motIdx], 0.0f, time, attr);
    if (next != -1) {
        obj->work[2] = next;
        obj->objFunc = fn_1_4504;
    }
}

/* Player object (fn_1_4634, one per player in data_0): work[0] is the player slot (GwPlayerConf index and 9-byte record
 * of bss_1338), work[1] the character. Creates the character model with its motion list, shifts the motion of the
 * slot's data_0 player to the idle motion, then places the model from the group table: the first record byte +7
 * decides whether the even or odd entry (grp * 2 or grp * 2 + 1) is used and is stored at record byte +8.
 * Then shadows the model, clears objFunc and sets stat bit 0x100. */
void fn_1_4634(OMOBJ *obj)
{
    s16 no = obj->work[0];
    s16 charNo = obj->work[1];
    u32 motNo[8] = { 0x00B00000, 0x00B00006, 0x00B00002, 0x00B0001D, 0x00B0001E, 0x00B00028, 0x00AA00C6, 0x00000000 };
    s16 i;

    obj->mdlId[0] = CharModelMotListCreate(charNo, 0x10, motNo, obj->mtnId);
    Hu3DModelLayerSet(obj->mdlId[0], 3);
    fn_1_458C(no, 0, 0.0f, HU3D_MOTATTR_LOOP, -1);
    for (i = 0; i < 4; i++) {
        if (i == GwPlayerConf[no].grp) {
            if (no < lbl_1_bss_1338[no].mate) {
                lbl_1_bss_1338[no].posNo = GwPlayerConf[no].grp * 2;
                Hu3DModelPosSetV(obj->mdlId[0], &lbl_1_data_53C[GwPlayerConf[no].grp * 2]);
                Hu3DModelRotSetV(obj->mdlId[0], &lbl_1_data_8FC[GwPlayerConf[no].grp * 2]);
            } else {
                lbl_1_bss_1338[no].posNo = GwPlayerConf[no].grp * 2 + 1;
                Hu3DModelPosSetV(obj->mdlId[0], &lbl_1_data_53C[GwPlayerConf[no].grp * 2 + 1]);
                Hu3DModelRotSetV(obj->mdlId[0], &lbl_1_data_8FC[GwPlayerConf[no].grp * 2 + 1]);
            }
            break;
        }
    }
    Hu3DModelShadowSet(obj->mdlId[0]);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Sprite group slide: mode 1 eases x from 288 to -312 (y fixed at 220), mode 0 eases y from -380 to 220 (x fixed at 288); work[1] counts up to work[2], then objFunc is cleared. */
void fn_1_491C(OMOBJ *obj)
{
    f32 pos;

    switch ((s32)obj->work[0]) {
    case 0:
        pos = fn_1_11064(-380.0f, 220.0f, (f32)obj->work[1], (f32)obj->work[2]);
        HuSprGrpPosSet((s16)obj->work[3], 288.0f, pos);
        break;
    case 1:
        pos = fn_1_111D8(288.0f, -312.0f, (f32)obj->work[1], (f32)obj->work[2]);
        HuSprGrpPosSet((s16)obj->work[3], pos, 220.0f);
        break;
    }
    if (++obj->work[1] > obj->work[2]) {
        obj->objFunc = NULL;
    }
}

/* Minigame sprite step (idx is the step, not a player). 0 requests sound 5, starts the cycle with fn_1_1335C(1) and slides the sprite in. 2 stops sound 5, requests sound 6, ends the cycle with fn_1_1335C(2) and returns. 1 slides the sprite out. Steps 0 and 1 request sound 7 and start the fn_1_491C slide (30 frames); idx 0 also resets the sprite group. */
void fn_1_4A9C(s16 idx)
{
    OMOBJ *obj;

    obj = lbl_1_bss_C;
    if (idx == 0) {
        ICE_SND_REQ(5);
        fn_1_1335C(1);
    }
    if (idx == 2) {
        if (lbl_1_bss_10F4[5].snd != -1) {
            HuAudFXStop(lbl_1_bss_10F4[5].snd);
        }
        ICE_SND_REQ(6);
        fn_1_1335C(2);
        return;
    }
    ICE_SND_REQ(7);
    obj->work[0] = idx;
    obj->work[1] = 0;
    obj->work[2] = 30;
    obj->objFunc = fn_1_491C;
    if (idx == 0) {
        HuSprGrpAttrReset((s16)obj->work[3], 4);
    }
}

/* Init of the sprite object (bss_C, fn_1_4CE8): fn_1_13040 builds the pop-up from bss_2B entries at bss_10B2 from
 * bss_2A on, and its group is kept in work[3]. A sprite from the 0xBE000C data is added as member 2 and the group
 * gets attribute 4. Then objFunc is cleared and stat bit 0x100 set. */
void fn_1_4CE8(OMOBJ *obj)
{
    HUSPR_GROUPID grp;
    HUSPRID spr;
    ANIMDATA *anim;

    grp = fn_1_13040((HUPROCESS *)lbl_1_bss_0, lbl_1_bss_2B, lbl_1_bss_10B2, lbl_1_bss_2A);
    obj->work[3] = grp;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xBE000C, HU_MEMNUM_OVL, HEAP_DATA));
    spr = HuSprCreate(anim, 0x64, 0);
    HuSprGrpMemberSet(grp, 2, spr);
    HuSprGrpAttrSet(grp, 4);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

void fn_1_4DC4(void)
{
    fn_1_1331C();
}

/* Sets the priority of the group's three members: memberNo gets 0x802, the others 0x803. */
void fn_1_4DE4(s16 grpNo, s16 memberNo)
{
    HUSPRITE *spr;
    s16 prio;
    s32 i;

    spr = HuSprData + HuSprGrpData[grpNo].sprId[memberNo];
    prio = spr->prio;
    for (i = 0; i < 3; i++) {
        if (i == memberNo) {
            HuSprPriSet(grpNo, i, 0x802);
        } else {
            HuSprPriSet(grpNo, i, 0x803);
        }
    }
}

/* Two-member version of fn_1_4DE4. */
void fn_1_4EAC(s16 grpNo, s16 memberNo)
{
    HUSPRITE *spr;
    s16 prio;
    s32 i;

    spr = HuSprData + HuSprGrpData[grpNo].sprId[memberNo];
    prio = spr->prio;
    for (i = 0; i < 2; i++) {
        if (i == memberNo) {
            HuSprPriSet(grpNo, i, 0x802);
        } else {
            HuSprPriSet(grpNo, i, 0x803);
        }
    }
}

/* Scale pulse: members near their target scale ease out; each step scales the active members by i/5 of their remaining delta, then sleeps a frame. */
void fn_1_4F74(s16 grpNo, s16 memberNo)
{
    f32 base[3];
    f32 delta[3];
    s32 active[3] = { 0, 0, 0 };
    HUSPRITE *spr;
    s32 i;
    s32 j;
    f32 x;

    for (i = 0; i < 3; i++) {
        spr = HuSprData + HuSprGrpData[grpNo].sprId[i];
        if (i == memberNo) {
            if (spr->scale.x < 0.8f) {
                base[i] = spr->scale.x;
                delta[i] = 0.8f - spr->scale.x;
                active[i] = 1;
            }
        } else {
            if (spr->scale.x > 0.6f) {
                base[i] = spr->scale.x;
                delta[i] = 0.6f - spr->scale.x;
                active[i] = 1;
            }
        }
    }
    for (i = 0; i <= 5; i++) {
        for (j = 0; j < 3; j++) {
            if (active[j] == 1) {
                x = ((f32)i * delta[j]) / 5.0f;
                HuSprScaleSet(grpNo, j, x + base[j], x + base[j]);
            }
        }
        HuPrcVSleep();
    }
}

/* Two-member version of fn_1_4F74: the same scale pulse for players 0 and 1, sleeping a frame after each of six steps. */
void fn_1_51A0(s16 grpNo, s16 memberNo)
{
    f32 base[2];
    f32 delta[2];
    s32 active[2] = { 0, 0 };
    HUSPRITE *spr;
    s32 i;
    s32 j;
    f32 x;

    for (i = 0; i < 2; i++) {
        spr = HuSprData + HuSprGrpData[grpNo].sprId[i];
        if (i == memberNo) {
            if (spr->scale.x < 0.8f) {
                base[i] = spr->scale.x;
                delta[i] = 0.8f - spr->scale.x;
                active[i] = 1;
            }
        } else {
            if (spr->scale.x > 0.6f) {
                base[i] = spr->scale.x;
                delta[i] = 0.6f - spr->scale.x;
                active[i] = 1;
            }
        }
    }
    for (i = 0; i <= 5; i++) {
        for (j = 0; j < 2; j++) {
            if (active[j] == 1) {
                x = ((f32)i * delta[j]) / 5.0f;
                HuSprScaleSet(grpNo, j, x + base[j], x + base[j]);
            }
        }
        HuPrcVSleep();
    }
}

/* Mode menu (three choices, message window 1): returns the choice 0 to 2, or -1 when B cancels.
 * Left and right move the choice and redraw the three sprites of group data_B32. A folds the sprites together, stores the
 * choice in bss_1098 and closes the windows; B folds them and slides the group out to the left. Only a human on pad 0 is
 * read: COM players have no path here. */
s16 fn_1_53C4(void)
{
    s32 mes[3] = { 0x2E0005, 0x2E0006, 0x2E0007 };
    s16 sel;
    s32 i;
    s32 j;
    s32 padNo;
    f32 x;

    sel = 0;
    fn_1_12790(0x20003, 0);
    fn_1_12B70(1, mes[sel], 0, 0);
    while (TRUE) {
        for (i = 0; i < 8; i++) {
            if (GwPlayerConf[i].iscom != 1 && GwPlayerConf[i].padNo == 0) {
                padNo = GwPlayerConf[i].padNo;
                if (HuPadBtnDown[padNo] & PAD_BUTTON_A) {
                    ICE_SND_REQ(12);
                    for (j = 0; j <= 15; j++) {
                        x = 140.0f * ((15 - j) / 15.0f);
                        HuSprPosSet(lbl_1_data_B32[0], 0, -x, 0.0f);
                        HuSprPosSet(lbl_1_data_B32[0], 2, x, 0.0f);
                        HuPrcVSleep();
                    }
                    lbl_1_bss_1098 = (u8)sel;
                    fn_1_12A38();
                    fn_1_129C0();
                    fn_1_1286C();
                    return sel;
                }
                if (HuPadBtnDown[padNo] & PAD_BUTTON_B) {
                    ICE_SND_REQ(13);
                    for (j = 0; j <= 15; j++) {
                        x = 140.0f * ((15 - j) / 15.0f);
                        HuSprPosSet(lbl_1_data_B32[0], 0, -x, 0.0f);
                        HuSprPosSet(lbl_1_data_B32[0], 2, x, 0.0f);
                        HuPrcVSleep();
                    }
                    for (j = 0; j < 15; j++) {
                        x = 288.0f - 576.0f * j / 15.0f;
                        HuSprGrpPosSet(lbl_1_data_B32[0], x, 240.0f);
                        HuPrcVSleep();
                    }
                    fn_1_1286C();
                    return -1;
                }
                if ((HuPadDStkRep[padNo] | HuPadBtnDown[padNo]) & PAD_BUTTON_LEFT) {
                    ICE_SND_REQ(11);
                    if (--sel < 0) {
                        sel = 2;
                    }
                    fn_1_12B70(1, mes[sel], 0, 0);
                    fn_1_4DE4(lbl_1_data_B32[0], sel);
                    fn_1_4F74(lbl_1_data_B32[0], sel);
                }
                if ((HuPadDStkRep[padNo] | HuPadBtnDown[padNo]) & PAD_BUTTON_RIGHT) {
                    ICE_SND_REQ(11);
                    if (++sel > 2) {
                        sel = 0;
                    }
                    fn_1_12B70(1, mes[sel], 0, 0);
                    fn_1_4DE4(lbl_1_data_B32[0], sel);
                    fn_1_4F74(lbl_1_data_B32[0], sel);
                }
            }
        }
        HuPrcVSleep();
    }
}

/* Mode menu screen: creates the three-member sprite group data_B32 on first use, slides it in from the left, spreads the
 * members, pulses member 0 up and runs the menu fn_1_53C4. Returns -1 when the menu is cancelled, else slides the group
 * out to the right and returns the chosen mode (bss_1098). */
s16 fn_1_5EF0(void)
{
    ANIMDATA *anim[3];
    s32 done;
    s16 grpNo;
    HUSPRITE *modeSpr;
    HUSPRITE *goalSpr;
    s16 modePrio;
    s16 goalPrio;
    s32 ret;
    s32 i;
    s32 j;
    f32 x;

    done = FALSE;
    if (lbl_1_data_B32[0] == -1) {
        lbl_1_data_B32[0] = grpNo = HuSprGrpCreate(3);
        HuSprGrpPosSet(grpNo, -288.0f, 240.0f);
        for (i = 0; i < 3; i++) {
            anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_B38[i], 0x10000000, 2));
            HuSprGrpMemberSet(grpNo, i, HuSprCreate(anim[i], 0x802, 0));
        }
    }
    for (i = 0; i < 3; i++) {
        HuSprScaleSet(lbl_1_data_B32[0], i, 0.6f, 0.6f);
    }
    modeSpr = HuSprData + HuSprGrpData[lbl_1_data_B32[0]].sprId[0];
    modePrio = modeSpr->prio;
    for (j = 0; j < 3; j++) {
        HuSprPriSet(lbl_1_data_B32[0], j, j + 0x802);
    }
    /* fn_1_912C runs fn_1_7078 first, so the block count group exists here. */
    goalSpr = HuSprData + HuSprGrpData[lbl_1_data_B34[0]].sprId[0];
    goalPrio = goalSpr->prio;
    for (j = 0; j < 2; j++) {
        HuSprPriSet(lbl_1_data_B34[0], j, j + 0x802);
    }
    do {
        HuSprAttrReset(lbl_1_data_B32[0], 0, 4);
        for (j = 0; j < 30; j++) {
            x = -288.0f + 576.0f * j / 30.0f;
            HuSprGrpPosSet(lbl_1_data_B32[0], x, 240.0f);
            HuPrcVSleep();
        }
        HuSprGrpPosSet(lbl_1_data_B32[0], 288.0f, 240.0f);
        for (j = 0; j <= 15; j++) {
            x = 140.0f * (j / 15.0f);
            HuSprPosSet(lbl_1_data_B32[0], 0, -x, 0.0f);
            HuSprPosSet(lbl_1_data_B32[0], 2, x, 0.0f);
            HuPrcVSleep();
        }
        fn_1_4F74(lbl_1_data_B32[0], 0);
        ret = fn_1_53C4();
        if (ret != -1) {
            done = TRUE;
        } else {
            return -1;
        }
    } while (!done);
    for (j = 0; j < 30; j++) {
        x = 288.0f + 576.0f * j / 30.0f;
        HuSprGrpPosSet(lbl_1_data_B32[0], x, 240.0f);
        HuPrcVSleep();
    }
    return lbl_1_bss_1098;
}

/* Block count menu (two choices, message window 1): returns 0 (three blocks) or 1 (five blocks), or -1 when B cancels.
 * Left and right move the choice and redraw the two sprites of group data_B34. A closes the sprites and window 0 and stores
 * the block count in data_25 and the count minus 1 in data_24. Only a human on pad 0 is read: COM players have no path here. */
s16 fn_1_6528(void)
{
    s32 mes[2] = { 0x2E002C, 0x2E002D };
    s16 sel;
    s32 i;
    s32 j;
    s32 padNo;
    f32 x;

    sel = 0;
    fn_1_12790(0x20003, 0);
    fn_1_12B70(1, mes[sel], 0, 0);
    while (TRUE) {
        for (i = 0; i < 8; i++) {
            if (GwPlayerConf[i].iscom != 1 && GwPlayerConf[i].padNo == 0) {
                padNo = GwPlayerConf[i].padNo;
                if (HuPadBtnDown[padNo] & PAD_BUTTON_A) {
                    ICE_SND_REQ(12);
                    for (j = 0; j <= 15; j++) {
                        x = 70.0f * ((15 - j) / 15.0f);
                        HuSprPosSet(lbl_1_data_B34[0], 0, -x, 0.0f);
                        HuSprPosSet(lbl_1_data_B34[0], 1, x, 0.0f);
                        HuPrcVSleep();
                    }
                    fn_1_1286C();
                    lbl_1_data_25[0] = (sel == 0) ? 3 : 5;
                    lbl_1_data_24[0] = lbl_1_data_25[0] - 1;
                    return sel;
                }
                if (HuPadBtnDown[padNo] & PAD_BUTTON_B) {
                    ICE_SND_REQ(13);
                    for (j = 0; j <= 15; j++) {
                        x = 70.0f * ((15 - j) / 15.0f);
                        HuSprPosSet(lbl_1_data_B34[0], 0, -x, 0.0f);
                        HuSprPosSet(lbl_1_data_B34[0], 1, x, 0.0f);
                        HuPrcVSleep();
                    }
                    for (j = 0; j < 30; j++) {
                        x = 288.0f - 576.0f * j / 30.0f;
                        HuSprGrpPosSet(lbl_1_data_B34[0], x, 240.0f);
                        HuPrcVSleep();
                    }
                    fn_1_1286C();
                    return -1;
                }
                if ((HuPadDStkRep[padNo] | HuPadBtnDown[padNo]) & PAD_BUTTON_LEFT) {
                    ICE_SND_REQ(11);
                    if (--sel < 0) {
                        sel = 1;
                    }
                    fn_1_12B70(1, mes[sel], 0, 0);
                    fn_1_4EAC(lbl_1_data_B34[0], sel);
                    fn_1_51A0(lbl_1_data_B34[0], sel);
                }
                if ((HuPadDStkRep[padNo] | HuPadBtnDown[padNo]) & PAD_BUTTON_RIGHT) {
                    ICE_SND_REQ(11);
                    if (++sel > 1) {
                        sel = 0;
                    }
                    fn_1_12B70(1, mes[sel], 0, 0);
                    fn_1_4EAC(lbl_1_data_B34[0], sel);
                    fn_1_51A0(lbl_1_data_B34[0], sel);
                }
            }
        }
        HuPrcVSleep();
    }
}

/* UI setup: creates the two-member sprite group on first use, places the members, then runs the slide-in and scale steps. Returns fn_1_6528's result, or -1 when it fails. */
s16 fn_1_7078(void)
{
    ANIMDATA *anim[2];
    s32 ret;
    s32 done;
    s16 grpNo;
    HUSPRITE *spr;
    s16 prio;
    s32 i;
    s32 j;
    f32 x;

    done = FALSE;
    if (lbl_1_data_B34[0] == -1) {
        lbl_1_data_B34[0] = grpNo = HuSprGrpCreate(2);
        HuSprGrpPosSet(grpNo, -288.0f, 240.0f);
        for (i = 0; i < 2; i++) {
            anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_B44[i], HU_MEMNUM_OVL, HEAP_DATA));
            HuSprGrpMemberSet(grpNo, i, HuSprCreate(anim[i], 0x802, 0));
        }
    }
    for (i = 0; i < 2; i++) {
        HuSprScaleSet(lbl_1_data_B34[0], i, 0.6f, 0.6f);
    }
    spr = HuSprData + HuSprGrpData[lbl_1_data_B34[0]].sprId[0];
    prio = spr->prio;
    for (j = 0; j < 2; j++) {
        HuSprPriSet(lbl_1_data_B34[0], j, j + 0x802);
    }
    do {
        HuSprAttrReset(lbl_1_data_B34[0], 0, 4);
        for (j = 0; j < 30; j++) {
            x = -288.0f + 576.0f * j / 30.0f;
            HuSprGrpPosSet(lbl_1_data_B34[0], x, 240.0f);
            HuPrcVSleep();
        }
        HuSprGrpPosSet(lbl_1_data_B34[0], 288.0f, 240.0f);
        for (j = 0; j <= 15; j++) {
            x = 70.0f * (j / 15.0f);
            HuSprPosSet(lbl_1_data_B34[0], 0, -x, 0.0f);
            HuSprPosSet(lbl_1_data_B34[0], 1, x, 0.0f);
            HuPrcVSleep();
        }
        fn_1_51A0(lbl_1_data_B34[0], 0);
        ret = fn_1_6528();
        if (ret != -1) {
            done = TRUE;
        } else {
            return -1;
        }
    } while (!done);
    for (j = 0; j < 30; j++) {
        x = 288.0f + 576.0f * j / 30.0f;
        HuSprGrpPosSet(lbl_1_data_B34[0], x, 240.0f);
        HuPrcVSleep();
    }
    return ret;
}

/* Pauses or unpauses everything: object stat bit 0x10 on objects without bits 0x21, then the 3D, sprite, window, audio and rumble systems. Stores the flag in bss_3A. */
void fn_1_7630(s32 flag)
{
    OMOBJWORK *work;
    s16 i;

    work = (OMOBJWORK *)((HUPROCESS *)lbl_1_bss_0)->property;
    for (i = 0; i < work->objMax; i++) {
        if ((work->objData[i].stat & 0x21) == 0) {
            if (flag != 0) {
                omSetStatBit(&work->objData[i], 0x10);
            } else {
                omResetStatBit(&work->objData[i], 0x10);
            }
        }
    }
    HuPrcAllPause(flag);
    Hu3DPauseSet(flag);
    HuSprPauseSet(flag);
    HuWinPauseSet(flag);
    HuAudFXPauseAll(flag);
    HuAudSeqPauseAll(flag);
    HuAudSStreamPauseAll(flag);
    HuPadRumbleAllStop();
    lbl_1_bss_3A = (s16)flag;
}

/* Intro and rules process (spawned by fn_1_7DA8): builds the intro sprite group and the message window, waits for START
   on a human pad, pauses the game and fades the intro in, asks for a choice. A choice other than 0 fades back out and
   waits for START again. Choice 0 wipes out, runs fn_1_1331C and ends the module through omOvlReturnEx. */
void fn_1_7738(void)
{
    ANIMDATA *anim;
    HUSPR_GROUPID grp;
    HUSPRID spr;
    HUWINID win;
    s16 i;
    s16 choice;

    anim = 0;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xBE0000, HU_MEMNUM_OVL, HEAP_DATA));
    grp = HuSprGrpCreate(1);
    spr = HuSprCreate(anim, 5, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprPosSet(grp, 0, 288.0f, 240.0f);
    HuSprScaleSet(grp, 0, 1.0f, 1.0f);
    HuSprZRotSet(grp, 0, 0.0f);
    HuSprTPLvlSet(grp, 0, 0.0f);
    HuSprGrpAttrSet(grp, 4);
    win = HuWinExCreateFrame(16.0f, 380.0f, 0xA0, 0x40, -1, 7);
    HuWinDispOff(win);
    HuWinPriSet(win, 0);

    for (;;) {
        HuPrcVSleep();
        for (;;) {
            HuPrcVSleep();
            if (lbl_1_bss_3C == 0) {
                continue;
            }
            if ((HuPadBtnDown[0] & 0x1000) && GwPlayerConf[0].iscom == 0) {
                HuWinActivePadSet(win, 1);
                break;
            }
            if ((HuPadBtnDown[1] & 0x1000) && GwPlayerConf[1].iscom == 0) {
                HuWinActivePadSet(win, 2);
                break;
            }
            if ((HuPadBtnDown[2] & 0x1000) && GwPlayerConf[2].iscom == 0) {
                HuWinActivePadSet(win, 4);
                break;
            }
            if ((HuPadBtnDown[3] & 0x1000) && GwPlayerConf[3].iscom == 0) {
                HuWinActivePadSet(win, 8);
                break;
            }
        }

        {
            OMOBJWORK *work;
            s16 j;

            work = (OMOBJWORK *)((HUPROCESS *)lbl_1_bss_0)->property;
            for (j = 0; j < work->objMax; j++) {
                if ((work->objData[j].stat & 0x21) == 0) {
                    omSetStatBit(&work->objData[j], 0x10);
                }
            }
            HuPrcAllPause(1);
            Hu3DPauseSet(1);
            HuSprPauseSet(1);
            HuWinPauseSet(1);
            HuAudFXPauseAll(1);
            HuAudSeqPauseAll(1);
            HuAudSStreamPauseAll(1);
            HuPadRumbleAllStop();
            lbl_1_bss_3A = 1;
        }
        HuPrcSleep(5);
        HuAudFXPlay(0x2A);
        HuSprTPLvlSet(grp, 0, 0.0f);
        HuSprGrpAttrReset(grp, 4);
        for (i = 0; i <= 0x1E; i++) {
            HuPrcVSleep();
            HuSprTPLvlSet(grp, 0, 0.033333335f * (f32)i);
        }
        HuSprTPLvlSet(grp, 0, 1.0f);
        HuPrcSleep(30);
        HuWinExOpen(win);
        HuWinAttrSet(win, 0x800);
        HuWinMesSet(win, 0x2E0002);
        choice = HuWinChoiceGet(win, -1);
        HuWinExClose(win);
        HuPrcSleep(30);

        if (choice != 0) {
            for (i = 0x1E; i >= 0; i--) {
                HuPrcVSleep();
                HuSprTPLvlSet(grp, 0, 0.033333335f * (f32)i);
            }
            HuSprGrpAttrSet(grp, 4);
            HuSprTPLvlSet(grp, 0, 0.0f);
            HuPrcSleep(5);
            {
                OMOBJWORK *work;
                s16 j;

                work = (OMOBJWORK *)((HUPROCESS *)lbl_1_bss_0)->property;
                for (j = 0; j < work->objMax; j++) {
                    if ((work->objData[j].stat & 0x21) == 0) {
                        omResetStatBit(&work->objData[j], 0x10);
                    }
                }
                HuPrcAllPause(0);
                Hu3DPauseSet(0);
                HuSprPauseSet(0);
                HuWinPauseSet(0);
                HuAudFXPauseAll(0);
                HuAudSeqPauseAll(0);
                HuAudSStreamPauseAll(0);
                HuPadRumbleAllStop();
                lbl_1_bss_3A = 0;
            }
            continue;
        }

        WipeCreate(2, 0, 0x3C);
        while (WipeCheckEnd() != 0) {
            HuPrcVSleep();
        }
        {
            OMOBJWORK *work;
            s16 j;

            work = (OMOBJWORK *)((HUPROCESS *)lbl_1_bss_0)->property;
            for (j = 0; j < work->objMax; j++) {
                if ((work->objData[j].stat & 0x21) == 0) {
                    omResetStatBit(&work->objData[j], 0x10);
                }
            }
            HuPrcAllPause(0);
            Hu3DPauseSet(0);
            HuSprPauseSet(0);
            HuWinPauseSet(0);
            HuAudFXPauseAll(0);
            HuAudSeqPauseAll(0);
            HuAudSStreamPauseAll(0);
            HuPadRumbleAllStop();
            lbl_1_bss_3A = 0;
        }
        fn_1_1331C();
        HuAudSStreamStop(lbl_1_data_20[0]);
        for (i = 0; i < 0x12; i++) {
            if (lbl_1_bss_10F4[i].snd != -1) {
                HuAudFXStop(lbl_1_bss_10F4[i].snd);
            }
        }
        omOvlReturnEx(1, 1);
        break;
    }
    HuPrcEnd();
    for (;;) {
        HuPrcVSleep();
    }
}

void fn_1_7DA8(void)
{
    HUPROCESS *proc = HuPrcChildCreate(fn_1_7738, 0x3000, 0x3000, 0, (HUPROCESS *)lbl_1_bss_0);

    HuPrcSetStat(proc, 0xC);
    lbl_1_bss_3C = 0;
}

void fn_1_7E10(s16 a0)
{
    lbl_1_bss_3C = a0;
}

void fn_1_7E20(void)
{
    fn_1_1331C();
    HuPrcKill((HUPROCESS *)lbl_1_bss_A0[0]);
}

/* Main mode process: runs the phase dispatcher (10A38), fades out and wipes, copies the mode state into MgModeWork and the GwSystem fields, then ends through the overlay calls (1 = to the next overlay, 2 = return, 0 = return only). */
void fn_1_7E50(void)
{
    s16 ret;
    s16 i;

    ret = fn_1_10A38();
    HuPrcSleep(5);
    lbl_1_bss_3C = 0;
    HuPrcSleep(5);
    WipeCreate(2, 0, 0x3C);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
    HuAudSStreamFadeOut(lbl_1_data_20[0], 1000);
    for (i = 0; i < 18; i++) {
        if (lbl_1_bss_10F4[i].snd != -1) {
            HuAudFXFadeOut(lbl_1_bss_10F4[i].snd, 1000);
        }
    }
    fn_1_7E20();

    switch (ret) {
    case 0:
        omOvlReturnEx(1, 1);
        break;
    case 1: {
        OMOVLHIS *his = omOvlHisGet(0);

        omOvlHisChg(0, his->ovl, 1, 0);
        fn_1_1530();
        MgInstExitF = 0;
        MgPauseExitF = 0;
        MgExitReq = 0;
        _SetFlag(0x30001);
        _ClearFlag(0x30002);
        _ClearFlag(0x30003);
        _ClearFlag(0x30004);
        switch (lbl_1_bss_1098) {
        case 0:
            _SetFlag(0x30005);
            break;
        case 1:
        case 2:
            _ClearFlag(0x30005);
            break;
        }
        GWMgInstDispSet(lbl_1_bss_29);
        IceMgNoSet(lbl_1_bss_10B2[lbl_1_bss_2A] + 701);
        omOvlCallEx(6, 1, 0, 0);
        break;
    }
    case 2: {
        OMOVLHIS *his = omOvlHisGet(0);
        omOvlHisChg(0, his->ovl, 0, 0);
        omOvlReturnEx(0, 1);
        break;
    }
    }
    HuPrcEnd();
    for (;;) {
        HuPrcVSleep();
    }
}

/* Module setup: object manager, lights, shadow map, the intro process, the window init (1138),
 * the object slots, the eight player objects (work[0] slot, work[1] character) and the main
 * process fn_1_7E50. */
void fn_1_832C(void)
{
    s16 i;

    lbl_1_bss_0 = omInitObjMan(0x20, 0x2000);
    fn_1_179C();
    fn_1_125C4(10);
    fn_1_1830();
    fn_1_7DA8();
    fn_1_1138();
    lbl_1_bss_4 = omAddObjEx(lbl_1_bss_0, 0x1000, 10, 10, -1, fn_1_3894);
    lbl_1_bss_8 = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_3F58);
    if (lbl_1_bss_20 == 1) {
        lbl_1_bss_C = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_4CE8);
    }
    lbl_1_bss_10 = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_19A4);
    lbl_1_bss_14 = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_1A08);
    lbl_1_bss_18[0] = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_30E4);

    for (i = 0; i < 8; i++) {
        lbl_1_data_0[i] = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 0x10, -1, fn_1_4634);
        lbl_1_data_0[i]->work[0] = i;
        lbl_1_data_0[i]->work[1] = lbl_1_bss_1338[i].charNo;
    }
    lbl_1_bss_1334 = omAddObjEx(lbl_1_bss_0, 0x1000, 0, 0, -1, (OMOBJFUNC)fn_1_4);
    HuPrcChildCreate(fn_1_7E50, 0x3000, 0x3000, 0, (HUPROCESS *)lbl_1_bss_0);
}

/* Module setup, banner variant: prints the MP7_8M_801 banner, saves omovlevtno and omovlstat to
 * bss_20 and bss_24, then runs fn_1_832C. */
void fn_1_872C(void)
{
    OSReport(lbl_1_data_B4C);
    lbl_1_bss_20 = omovlevtno;
    lbl_1_bss_24 = omovlstat;
    fn_1_832C();
}

int _prolog(void)
{
    const VoidFunc *ctors = _ctors;

    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    fn_1_872C();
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

/* Opening sequence: BGM start, wipe-in, camera model setup on bss_10, then the waits. Sets bss_3C to 1 at the end. Returns 0. */
s32 fn_1_902C(void)
{
    OMOBJ *obj;

    HuPrcSleep(5);
    if (lbl_1_bss_20 != 0) {
        lbl_1_data_20[0] = HuAudBGMPlay(0x4F);
    }
    WipeCreate(1, 0, 0x3C);
    obj = lbl_1_bss_10;
    *obj->mdlId = Hu3DModelCameraCreate(obj->mtnId[0], 1);
    Hu3DModelLayerSet(*obj->mdlId, 0);
    Hu3DMotionTimeSet(*obj->mdlId, 0.0f);
    Hu3DModelAttrSet(*obj->mdlId, 0x40000002);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
    HuPrcSleep(5);
    lbl_1_bss_3C = 1;
    HuPrcSleep(5);
    return 0;
}

/* Match setup (phase 1 of fn_1_10A38), all spoken by the host: asks question 0x2E0001 (choice 0 adds the message
 * 0x2E0026), then runs the block goal menu fn_1_7078 and the mode menu fn_1_5EF0. A cancelled mode menu goes back to
 * the goal menu. Behind a wipe it shows the stage model of the mode, builds the minigame order and creates the sprite object.
 * Returns 1 when the player confirms leaving, else 0. */
s16 fn_1_912C(void)
{
    s16 choice;

    if (lbl_1_bss_20 == 0) {
        lbl_1_data_20[0] = HuAudBGMPlay(0x4F);
    }
    fn_1_3EC0(2, 10.0f, 0, 0);
    ICE_SND_REQ(14);
    fn_1_12B70(1, 0x2E0000, 1, 0);
    fn_1_12A38();
    for (;;) {
        HuPrcVSleep();
        fn_1_3EC0(2, 10.0f, 0, 0);
        ICE_SND_REQ(15);
        fn_1_12B70(1, 0x2E0001, 1, 0);
        choice = fn_1_12ACC(1, -1);
        if (choice != -1) {
            break;
        }
        fn_1_3EC0(2, 10.0f, 0, 0);
        ICE_SND_REQ(16);
        fn_1_12B70(1, 0x2E0002, 1, 0);
        choice = fn_1_12ACC(1, 1);
        if (choice == 0) {
            return 1;
        }
    }
    if (choice == 0) {
        fn_1_3EC0(2, 10.0f, 0, 0);
        ICE_SND_REQ(15);
        fn_1_12B70(1, 0x2E0026, 1, 0);
        fn_1_12A38();
    }
    fn_1_12B70(1, 0x2E0003, 1, 0);
    fn_1_12A38();
    fn_1_129C0();
    HuPrcSleep(30);
    for (;;) {
        HuPrcVSleep();
        fn_1_1286C();
        fn_1_3EC0(2, 10.0f, 0, 0);
        ICE_SND_REQ(15);
        fn_1_12B70(1, 0x2E002B, 1, 0);
        fn_1_12A38();
        choice = fn_1_7078();
        if (choice == -1) {
            fn_1_3EC0(2, 10.0f, 0, 0);
            ICE_SND_REQ(16);
            fn_1_12B70(1, 0x2E0002, 1, 0);
            choice = fn_1_12ACC(1, 1);
            if (choice == 0) {
                return 1;
            }
            continue;
        }
        fn_1_3EC0(2, 10.0f, 0, 0);
        ICE_SND_REQ(15);
        fn_1_12B70(1, 0x2E0004, 1, 0);
        fn_1_12A38();
        choice = fn_1_5EF0();
        if (choice != -1) {
            break;
        }
    }
    HuPrcSleep(5);
    lbl_1_bss_3C = 0;
    HuPrcSleep(5);
    WipeCreate(2, 0, 30);
    HuPrcSleep(30);
    switch (choice) {
    case 0:
        Hu3DModelAttrReset(lbl_1_bss_4->mdlId[2], 1); /* show */
        break;
    default:
        Hu3DModelAttrReset(lbl_1_bss_4->mdlId[3], 1); /* show */
        break;
    }
    fn_1_65C();
    lbl_1_bss_C = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_4CE8);
    WipeCreate(1, 0, 30);
    HuPrcSleep(30);
    HuPrcSleep(5);
    lbl_1_bss_3C = 1;
    HuPrcSleep(5);
    fn_1_3EC0(2, 10.0f, 0, 0);
    ICE_SND_REQ(15);
    if (lbl_1_data_25[0] == 5) {
        fn_1_12B70(1, 0x2E002E, 1, 0);
    } else {
        fn_1_12B70(1, 0x2E0008, 1, 0);
    }
    fn_1_12A38();
    fn_1_129C0();
    HuPrcSleep(30);
    fn_1_3EC0(2, 10.0f, 0, 0);
    ICE_SND_REQ(15);
    fn_1_12B70(1, 0x2E0009, 1, 0);
    fn_1_12A38();
    return 0;
}

/* Volume of a sound at depth z: 127 at the front, falling toward the back. */

/* Minigame draw (phase 0x0A of fn_1_10A38): the sprite object slides in, cycles for 120 frames and stops on the drawn
 * minigame. The host names it and asks question 0x2E000C: choice 0 clears lbl_1_bss_29 (GwSystem.mgInstDispF), choice 2 sets it.
 * Then the sprite slides out and all eight characters cheer with a voice placed at their standing position.
 * Cancel or choice 1 asks for confirmation first. Returns 1 when leaving is confirmed, else 0 (start the minigame). */
s16 fn_1_9BC4(void)
{
    s16 i;
    s16 choice;
    s32 vol;

    fn_1_4A9C(0);
    HuPrcSleep(120);
    fn_1_4A9C(2);
    HuPrcSleep(60);
    fn_1_3EC0(2, 10.0f, 0, 0);
    fn_1_12CEC(1, MgDataTbl[lbl_1_bss_10B2[lbl_1_bss_2A]].nameMes, 0);
    fn_1_12B70(1, 0x2E000B, 1, 0);
    fn_1_12A38();
    for (;;) {
        HuPrcVSleep();
        fn_1_3EC0(2, 10.0f, 0, 0);
        ICE_SND_REQ(15);
        fn_1_12B70(1, 0x2E000C, 1, 0);
        choice = fn_1_12ACC(1, -1);
        if (choice != -1 && choice != 1) {
            break;
        }
        fn_1_3EC0(2, 10.0f, 0, 0);
        ICE_SND_REQ(16);
        fn_1_12B70(1, 0x2E0002, 1, 0);
        choice = fn_1_12ACC(1, 1);
        if (choice == 0) {
            return 1;
        }
    }
    if (choice == 0) {
        lbl_1_bss_29 = 0;
    } else {
        lbl_1_bss_29 = 1;
    }
    fn_1_129C0();
    fn_1_4A9C(1);
    HuPrcSleep(30);
    for (i = 0; i < 8; i++) {
        fn_1_458C(i, 5, 10.0f, 0, -1);
    }
    HuPrcSleep(54);
    for (i = 0; i < 8; i++) {
        vol = ICE_VOL(ICE_PLAYER_POS(i).z);
        vol = vol < 0 ? 0 : (vol >= 127 ? 127 : vol);
        CharFXPlayVolPan(GwPlayerConf[i].charNo, 0x20F, vol, ICE_PAN(ICE_PLAYER_POS(i).x));
    }
    return 0;
}

/* Intro step (the phase 0x14 body of 10A38 as its own function): scene object motion to fn_1_3E38, the first record and message, the player motions to fn_1_4504, a 0x5A frame wait, then the second scene motion and message. Returns 0. */
s16 fn_1_A3A0(void)
{
    s16 i;

    fn_1_3EC0(2, 10.0f, 0, 0);
    ICE_SND_REQ(16);
    fn_1_12B70(1, 0x2E000D, 1, 0);
    fn_1_12A38();
    fn_1_129C0();
    ICE_SND_REQ(9);
    for (i = 0; i < 8; i++) {
        fn_1_458C(i, 4, 10.0f, 0, 0);
    }
    HuPrcSleep(90);
    fn_1_3EC0(2, 10.0f, 0, 0);
    ICE_SND_REQ(15);
    fn_1_12B70(1, 0x2E000A, 1, 0);
    fn_1_12A38();
    return 0;
}

void fn_1_A6B8(s32 a0)
{
    if (a0 != 0) {
        HuPrcSleep(60);
    } else {
        fn_1_12A38();
    }
}

/* Message insert id (bank 1, by character) of entry no in the round winner list lbl_1_bss_10AA. */

/* Waits for the current message: a fixed 60 frames when only COM players won, else a key press of a winner. */

/* Winner announcement (phase 0x1E of fn_1_10A38): the host names the winners of the round (lbl_1_bss_10AA), at most three
 * per message in solo mode and one pair per message in the pair modes. Only the pads of human winners can advance the
 * messages; when every winner is a COM player each message stays for 60 frames. Always returns 0. */
s16 fn_1_A6F4(void)
{
    s32 allCom;
    s16 i;
    s16 padMask;

    allCom = 0;
    for (i = 0; i < lbl_1_bss_2E; i++) {
        if (GwPlayerConf[lbl_1_bss_10AA[i]].iscom == 0) {
            break;
        }
    }
    if (i == lbl_1_bss_2E) {
        allCom = 1;
        fn_1_12364(2, 0);
    } else {
        padMask = 0;
        for (i = 0; i < lbl_1_bss_2E; i++) {
            if (GwPlayerConf[lbl_1_bss_10AA[i]].iscom == 0) {
                padMask |= 1 << GwPlayerConf[lbl_1_bss_10AA[i]].padNo;
            }
        }
        fn_1_12364(4, padMask);
    }
    fn_1_3EC0(2, 10.0f, 0, 0);
    ICE_SND_REQ(14);
    switch (lbl_1_bss_1098) {
    case 0:
        switch (lbl_1_bss_2E) {
        case 0:
            break;
        case 1:
            fn_1_12CEC(1, ICE_ROUND_NAME(0), 0);
            fn_1_12B70(1, 0x2E000F, 1, 0);
            ICE_MES_WAIT(allCom);
            break;
        case 2:
            fn_1_12CEC(1, ICE_ROUND_NAME(0), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(1), 1);
            fn_1_12B70(1, 0x2E0010, 1, 0);
            ICE_MES_WAIT(allCom);
            break;
        case 3:
            fn_1_12CEC(1, ICE_ROUND_NAME(0), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(1), 1);
            fn_1_12CEC(1, ICE_ROUND_NAME(2), 2);
            fn_1_12B70(1, 0x2E0011, 1, 0);
            ICE_MES_WAIT(allCom);
            break;
        case 4:
            fn_1_12CEC(1, ICE_ROUND_NAME(0), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(1), 1);
            fn_1_12B70(1, 0x2E0012, 1, 0);
            ICE_MES_WAIT(allCom);
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(2), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(3), 1);
            fn_1_12B70(1, 0x2E0010, 1, 0);
            ICE_MES_WAIT(allCom);
            break;
        case 5:
            fn_1_12CEC(1, ICE_ROUND_NAME(0), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(1), 1);
            fn_1_12CEC(1, ICE_ROUND_NAME(2), 2);
            fn_1_12B70(1, 0x2E0013, 1, 0);
            ICE_MES_WAIT(allCom);
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(3), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(4), 1);
            fn_1_12B70(1, 0x2E0010, 1, 0);
            ICE_MES_WAIT(allCom);
            break;
        case 6:
            fn_1_12CEC(1, ICE_ROUND_NAME(0), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(1), 1);
            fn_1_12CEC(1, ICE_ROUND_NAME(2), 2);
            fn_1_12B70(1, 0x2E0013, 1, 0);
            ICE_MES_WAIT(allCom);
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(3), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(4), 1);
            fn_1_12CEC(1, ICE_ROUND_NAME(5), 2);
            fn_1_12B70(1, 0x2E0011, 1, 0);
            ICE_MES_WAIT(allCom);
            break;
        case 7:
            fn_1_12CEC(1, ICE_ROUND_NAME(0), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(1), 1);
            fn_1_12CEC(1, ICE_ROUND_NAME(2), 2);
            fn_1_12B70(1, 0x2E0013, 1, 0);
            ICE_MES_WAIT(allCom);
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(3), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(4), 1);
            fn_1_12CEC(1, ICE_ROUND_NAME(5), 2);
            fn_1_12B70(1, 0x2E0013, 1, 0);
            ICE_MES_WAIT(allCom);
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(6), 0);
            fn_1_12B70(1, 0x2E000F, 1, 0);
            ICE_MES_WAIT(allCom);
            break;
        case 8:
            fn_1_12B70(1, 0x2E0014, 1, 0);
            ICE_MES_WAIT(allCom);
            break;
        }
        break;
    case 1:
    case 2:
        switch (lbl_1_bss_2E / 2) {
        case 1:
            fn_1_12CEC(1, ICE_ROUND_NAME(0), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(1), 1);
            fn_1_12B70(1, 0x2E0015, 1, 0);
            ICE_MES_WAIT(allCom);
            break;
        case 2:
            fn_1_12CEC(1, ICE_ROUND_NAME(0), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(1), 1);
            fn_1_12B70(1, 0x2E0016, 1, 0);
            ICE_MES_WAIT(allCom);
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(2), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(3), 1);
            fn_1_12B70(1, 0x2E0015, 1, 0);
            ICE_MES_WAIT(allCom);
            break;
        case 3:
            fn_1_12CEC(1, ICE_ROUND_NAME(0), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(1), 1);
            fn_1_12B70(1, 0x2E0016, 1, 0);
            ICE_MES_WAIT(allCom);
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(2), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(3), 1);
            fn_1_12B70(1, 0x2E0017, 1, 0);
            ICE_MES_WAIT(allCom);
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(4), 0);
            fn_1_12CEC(1, ICE_ROUND_NAME(5), 1);
            fn_1_12B70(1, 0x2E0015, 1, 0);
            ICE_MES_WAIT(allCom);
            break;
        case 4:
            fn_1_12B70(1, 0x2E0018, 1, 0);
            fn_1_12A38();
            ICE_MES_WAIT(allCom);
            break;
        }
        break;
    }
    fn_1_129C0();
    return 0;
}

/* Cubic Bezier point: out = B0*p0 + B1*p1 + B2*p2 + B3*p3 at parameter t (Bernstein weights, the 3t(1-t) term reused). */
void fn_1_B8F8(Vec *p0, Vec *p1, Vec *p2, Vec *p3, f32 t, Vec *out)
{
    Vec tmp;
    f32 u;
    f32 u2;
    f32 u3;
    f32 t2;
    f32 t3;
    f32 w;

    u = 1.0 - t;
    u2 = u * u;
    u3 = u2 * u;
    t2 = t * t;
    t3 = t2 * t;
    w = (3.0f * t) * u;

    PSVECScale(p0, out, u3);
    PSVECScale(p1, &tmp, w * u);
    PSVECAdd(out, &tmp, out);
    PSVECScale(p2, &tmp, w * t);
    PSVECAdd(out, &tmp, out);
    PSVECScale(p3, &tmp, t3);
    PSVECAdd(out, &tmp, out);
}

/* Gives each winner of the round (lbl_1_bss_10AA) an ice block: runs the whole 96-frame animation, sleeping once per frame.
 * The block drops in above the winner (frames 0 to 19; the winner's motion 6 starts at frame 5), settles with a pad vibration
 * (20 to 24), flies along a Bezier curve to its place in the winner's row (25 to 69), lands (70, adds a position to
 * lbl_1_bss_10F4) and bobs (to 90). From frame 91 the
 * block's bit is set in lbl_1_data_26. Mode 0 is solo (one block per player); modes 1 and 2 are pairs (one block per two list entries). */
void fn_1_BA4C(void)
{
    s32 i;
    s32 frame;

    frame = 0;
    switch (lbl_1_bss_1098) {
    case 0:
        while (frame <= 95) {
            for (i = 0; i < lbl_1_bss_2E; i++) {
                HuVecF pos;
                s16 blockNo = lbl_1_bss_1338[lbl_1_bss_10AA[i]].winCnt;
                s16 row = lbl_1_bss_1338[lbl_1_bss_10AA[i]].posNo;

                    if (frame == 0) {
                        if (blockNo > 0 && !((lbl_1_data_26[blockNo - 1] >> row) & 1)) {
                            Hu3DModelAttrReset(lbl_1_bss_D78[row][blockNo - 1].mdlA, 1);
                            lbl_1_bss_A08[row][blockNo - 1] = ICE_PLAYER_POS(lbl_1_bss_10AA[i]);
                            lbl_1_bss_A08[row][blockNo - 1].y += 725.0;
                            Hu3DModelPosSetV(lbl_1_bss_D78[row][blockNo - 1].mdlA, &lbl_1_bss_A08[row][blockNo - 1]);
                        }
                    } else if (frame > 0 && frame < 20) {
                        f32 t = frame / 19.0f; /* unused */

                        lbl_1_bss_A08[row][blockNo - 1].y -= 500.0 / 19.0;
                        lbl_1_bss_D78[row][blockNo - 1].pos = lbl_1_bss_A08[row][blockNo - 1];
                        Hu3DModelPosSetV(lbl_1_bss_D78[row][blockNo - 1].mdlA, &lbl_1_bss_D78[row][blockNo - 1].pos);
                        if (blockNo > 0 && !((lbl_1_data_26[blockNo - 1] >> row) & 1)) {
                            if (20 - frame == 15) {
                                fn_1_458C(lbl_1_bss_10AA[i], 6, 4.0f, 0, 0);
                            }
                        }
                    } else if (frame == 20) {
                        if (blockNo > 0 && !((lbl_1_data_26[blockNo - 1] >> row) & 1)) {
                            omVibrate(lbl_1_bss_1338[lbl_1_bss_10AA[i]].playerNo, 20, 7, 3);
                            lbl_1_bss_A08[row][blockNo - 1] = ICE_PLAYER_POS(lbl_1_bss_10AA[i]);
                            lbl_1_bss_A08[row][blockNo - 1].y += 225.0;
                            Hu3DModelPosSetV(lbl_1_bss_D78[row][blockNo - 1].mdlA, &lbl_1_bss_A08[row][blockNo - 1]);
                        }
                    } else if (frame > 20 && frame < 25) {
                        f32 t = frame / 4.0f; /* unused */

                        lbl_1_bss_A08[row][blockNo - 1].y -= 2.5;
                        lbl_1_bss_D78[row][blockNo - 1].pos = lbl_1_bss_A08[row][blockNo - 1];
                        Hu3DModelPosSetV(lbl_1_bss_D78[row][blockNo - 1].mdlA, &lbl_1_bss_D78[row][blockNo - 1].pos);
                    } else if (frame == 25) {
                        if (blockNo > 0 && !((lbl_1_data_26[blockNo - 1] >> row) & 1)) {
                            HuVecF diff;
                            HuVecF dir;
                            f32 mag;

                            lbl_1_bss_A08[row][blockNo - 1] = ICE_PLAYER_POS(lbl_1_bss_10AA[i]);
                            lbl_1_bss_A08[row][blockNo - 1].y += 215.0;
                            if (lbl_1_data_25[0] == 5) {
                                lbl_1_bss_468[row][blockNo - 1] = lbl_1_data_14C[row][blockNo - 1];
                            } else {
                                lbl_1_bss_468[row][blockNo - 1] = lbl_1_data_2C[row][blockNo - 1];
                            }
                            PSVECSubtract(&lbl_1_bss_468[row][blockNo - 1], &lbl_1_bss_A08[row][blockNo - 1], &diff);
                            mag = PSVECMag(&diff);
                            PSVECNormalize(&diff, &dir);
                            PSVECScale(&dir, &diff, mag / 3.0);
                            PSVECAdd(&lbl_1_bss_A08[row][blockNo - 1], &diff, &lbl_1_bss_828[row][blockNo - 1]);
                            lbl_1_bss_828[row][blockNo - 1].y += 400.0;
                            PSVECScale(&dir, &diff, 2.0 * mag / 3.0);
                            PSVECAdd(&lbl_1_bss_A08[row][blockNo - 1], &diff, &lbl_1_bss_648[row][blockNo - 1]);
                            lbl_1_bss_648[row][blockNo - 1].y += 400.0;
                            Hu3DModelPosSetV(lbl_1_bss_D78[row][blockNo - 1].mdlA, &lbl_1_bss_A08[row][blockNo - 1]);
                        }
                    } else if (frame > 25 && frame < 70) {
                        f32 t = (frame - 25) / 45.0f;

                        fn_1_B8F8(&lbl_1_bss_A08[row][blockNo - 1], &lbl_1_bss_828[row][blockNo - 1], &lbl_1_bss_648[row][blockNo - 1], &lbl_1_bss_468[row][blockNo - 1], t, &pos);
                        lbl_1_bss_D78[row][blockNo - 1].pos = pos;
                        Hu3DModelPosSetV(lbl_1_bss_D78[row][blockNo - 1].mdlA, &lbl_1_bss_D78[row][blockNo - 1].pos);
                    } else if (frame == 70) {
                        Hu3DModelAttrReset(lbl_1_bss_D78[row][blockNo - 1].mdlB, 1);
                        Hu3DModelAttrReset(lbl_1_bss_D78[row][blockNo - 1].mdlB, HU3D_MOTATTR_PAUSE);
                        Hu3DModelAttrReset(lbl_1_bss_D78[row][blockNo - 1].mdlC, 1);
                        Hu3DModelAttrReset(lbl_1_bss_D78[row][blockNo - 1].mdlC, HU3D_MOTATTR_PAUSE);
                        Hu3DModelAttrSet(lbl_1_bss_D78[row][blockNo - 1].mdlB, HU3D_MOTATTR_LOOP);
                        if (lbl_1_data_25[0] == 3) {
                            ICE_SND_REQ_POS(0, lbl_1_data_2C[row][blockNo - 1].x, lbl_1_data_2C[row][blockNo - 1].z);
                        } else {
                            ICE_SND_REQ_POS(0, lbl_1_data_14C[row][blockNo - 1].x, lbl_1_data_14C[row][blockNo - 1].z);
                        }
                    } else if (frame > 70 && frame <= 90) {
                        f32 t = (frame - 70) / 20.0f;

                        pos = lbl_1_bss_468[row][blockNo - 1];
                        pos.y += -20.0 * (1.0f - t) * sin(M_PI * (360.0 * t) / 180.0);
                        Hu3DModelPosSetV(lbl_1_bss_D78[row][blockNo - 1].mdlA, &pos);
                    } else if (frame > 90) {
                        if (blockNo > 0 && !((lbl_1_data_26[blockNo - 1] >> row) & 1)) {
                            lbl_1_data_26[blockNo - 1] |= 1 << row;
                        }
                    }
            }
            frame++;
            HuPrcVSleep();
        }
        break;
    case 1:
    case 2:
        while (frame <= 95) {
            for (i = 0; i < lbl_1_bss_2E; i += 2) {
                HuVecF pos;
                s16 blockNo = lbl_1_bss_1338[lbl_1_bss_10AA[i]].winCnt;
                s16 row = lbl_1_bss_1338[lbl_1_bss_10AA[i]].posNo;

                /* two neighbouring positions share a row */
                switch (row) {
                case 0:
                case 1:
                    row = 0;
                    break;
                case 2:
                case 3:
                    row = 1;
                    break;
                case 4:
                case 5:
                    row = 2;
                    break;
                case 6:
                case 7:
                    row = 3;
                    break;
                }
                    if (frame == 0) {
                        if (blockNo > 0 && !((lbl_1_data_26[blockNo - 1] >> row) & 1)) {
                            Hu3DModelAttrReset(lbl_1_bss_BE8[row][blockNo - 1].mdlA, 1);
                            lbl_1_bss_378[row][blockNo - 1] = ICE_PLAYER_POS(lbl_1_bss_10AA[i]);
                            lbl_1_bss_378[row][blockNo - 1].y += 725.0;
                            lbl_1_bss_378[row][blockNo - 1].x = (ICE_PLAYER_POS(lbl_1_bss_10AA[i]).x + ICE_PLAYER_POS(lbl_1_bss_10AA[i + 1]).x) / 2.0f;
                            lbl_1_bss_378[row][blockNo - 1].z = (ICE_PLAYER_POS(lbl_1_bss_10AA[i]).z + ICE_PLAYER_POS(lbl_1_bss_10AA[i + 1]).z) / 2.0f;
                            Hu3DModelPosSetV(lbl_1_bss_BE8[row][blockNo - 1].mdlA, &lbl_1_bss_378[row][blockNo - 1]);
                        }
                    } else if (frame > 0 && frame < 20) {
                        f32 t = frame / 19.0f; /* unused */

                        lbl_1_bss_378[row][blockNo - 1].y -= 500.0 / 19.0;
                        lbl_1_bss_BE8[row][blockNo - 1].pos = lbl_1_bss_378[row][blockNo - 1];
                        Hu3DModelPosSetV(lbl_1_bss_BE8[row][blockNo - 1].mdlA, &lbl_1_bss_BE8[row][blockNo - 1].pos);
                        if (20 - frame == 15) {
                            if (blockNo > 0 && !((lbl_1_data_26[blockNo - 1] >> row) & 1)) {
                                fn_1_458C(lbl_1_bss_10AA[i], 6, 4.0f, 0, 0);
                                fn_1_458C(lbl_1_bss_10AA[i + 1], 6, 4.0f, 0, 0);
                            }
                        }
                    } else if (frame == 20) {
                        if (blockNo > 0 && !((lbl_1_data_26[blockNo - 1] >> row) & 1)) {
                            omVibrate(lbl_1_bss_1338[lbl_1_bss_10AA[i]].playerNo, 20, 7, 3);
                            omVibrate(lbl_1_bss_1338[lbl_1_bss_10AA[i]].mate, 20, 7, 3);
                            lbl_1_bss_378[row][blockNo - 1] = ICE_PLAYER_POS(lbl_1_bss_10AA[i]);
                            lbl_1_bss_378[row][blockNo - 1].y += 225.0;
                            lbl_1_bss_378[row][blockNo - 1].x = (ICE_PLAYER_POS(lbl_1_bss_10AA[i]).x + ICE_PLAYER_POS(lbl_1_bss_10AA[i + 1]).x) / 2.0f;
                            lbl_1_bss_378[row][blockNo - 1].z = (ICE_PLAYER_POS(lbl_1_bss_10AA[i]).z + ICE_PLAYER_POS(lbl_1_bss_10AA[i + 1]).z) / 2.0f;
                            Hu3DModelPosSetV(lbl_1_bss_BE8[row][blockNo - 1].mdlA, &lbl_1_bss_378[row][blockNo - 1]);
                        }
                    } else if (frame > 20 && frame < 25) {
                        f32 t = frame / 4.0f; /* unused */

                        lbl_1_bss_378[row][blockNo - 1].y -= 2.5;
                        lbl_1_bss_BE8[row][blockNo - 1].pos = lbl_1_bss_378[row][blockNo - 1];
                        Hu3DModelPosSetV(lbl_1_bss_BE8[row][blockNo - 1].mdlA, &lbl_1_bss_BE8[row][blockNo - 1].pos);
                    } else if (frame == 25) {
                        if (blockNo > 0 && !((lbl_1_data_26[blockNo - 1] >> row) & 1)) {
                            HuVecF diff;
                            HuVecF dir;
                            f32 mag;

                            lbl_1_bss_378[row][blockNo - 1] = ICE_PLAYER_POS(lbl_1_bss_10AA[i]);
                            lbl_1_bss_378[row][blockNo - 1].y += 215.0;
                            lbl_1_bss_378[row][blockNo - 1].x = (ICE_PLAYER_POS(lbl_1_bss_10AA[i]).x + ICE_PLAYER_POS(lbl_1_bss_10AA[i + 1]).x) / 2.0f;
                            lbl_1_bss_378[row][blockNo - 1].z = (ICE_PLAYER_POS(lbl_1_bss_10AA[i]).z + ICE_PLAYER_POS(lbl_1_bss_10AA[i + 1]).z) / 2.0f;
                            if (lbl_1_data_25[0] == 5) {
                                lbl_1_bss_A8[row][blockNo - 1] = lbl_1_data_41C[row][blockNo - 1];
                            } else {
                                lbl_1_bss_A8[row][blockNo - 1] = lbl_1_data_38C[row][blockNo - 1];
                            }
                            PSVECSubtract(&lbl_1_bss_A8[row][blockNo - 1], &lbl_1_bss_378[row][blockNo - 1], &diff);
                            mag = PSVECMag(&diff);
                            PSVECNormalize(&diff, &dir);
                            PSVECScale(&dir, &diff, mag / 3.0);
                            PSVECAdd(&lbl_1_bss_378[row][blockNo - 1], &diff, &lbl_1_bss_288[row][blockNo - 1]);
                            lbl_1_bss_288[row][blockNo - 1].y += 400.0;
                            PSVECScale(&dir, &diff, 2.0 * mag / 3.0);
                            PSVECAdd(&lbl_1_bss_378[row][blockNo - 1], &diff, &lbl_1_bss_198[row][blockNo - 1]);
                            lbl_1_bss_198[row][blockNo - 1].y += 400.0;
                            Hu3DModelPosSetV(lbl_1_bss_BE8[row][blockNo - 1].mdlA, &lbl_1_bss_378[row][blockNo - 1]);
                        }
                    } else if (frame > 25 && frame < 70) {
                        f32 t = (frame - 25) / 45.0f;

                        fn_1_B8F8(&lbl_1_bss_378[row][blockNo - 1], &lbl_1_bss_288[row][blockNo - 1], &lbl_1_bss_198[row][blockNo - 1], &lbl_1_bss_A8[row][blockNo - 1], t, &pos);
                        lbl_1_bss_BE8[row][blockNo - 1].pos = pos;
                        Hu3DModelPosSetV(lbl_1_bss_BE8[row][blockNo - 1].mdlA, &lbl_1_bss_BE8[row][blockNo - 1].pos);
                    } else if (frame == 70) {
                        Hu3DModelAttrReset(lbl_1_bss_BE8[row][blockNo - 1].mdlB, 1);
                        Hu3DModelAttrReset(lbl_1_bss_BE8[row][blockNo - 1].mdlB, HU3D_MOTATTR_PAUSE);
                        Hu3DModelAttrReset(lbl_1_bss_BE8[row][blockNo - 1].mdlC, 1);
                        Hu3DModelAttrReset(lbl_1_bss_BE8[row][blockNo - 1].mdlC, HU3D_MOTATTR_PAUSE);
                        Hu3DModelAttrSet(lbl_1_bss_BE8[row][blockNo - 1].mdlB, HU3D_MOTATTR_LOOP);
                        if (lbl_1_data_25[0] == 3) {
                            ICE_SND_REQ_POS(1, lbl_1_data_38C[row][blockNo - 1].x, lbl_1_data_38C[row][blockNo - 1].z);
                        } else {
                            ICE_SND_REQ_POS(1, lbl_1_data_41C[row][blockNo - 1].x, lbl_1_data_41C[row][blockNo - 1].z);
                        }
                    } else if (frame > 70 && frame <= 90) {
                        f32 t = (frame - 70) / 20.0f;

                        pos = lbl_1_bss_A8[row][blockNo - 1];
                        pos.y += -20.0 * (1.0f - t) * sin(M_PI * (360.0 * t) / 180.0);
                        Hu3DModelPosSetV(lbl_1_bss_BE8[row][blockNo - 1].mdlA, &pos);
                    } else if (frame > 90) {
                        if (blockNo > 0 && !((lbl_1_data_26[blockNo - 1] >> row) & 1)) {
                            lbl_1_data_26[blockNo - 1] |= 1 << row;
                        }
                    }
            }
            frame++;
            HuPrcVSleep();
        }
        break;
    }
}

/* Block award (phase 0x1F of fn_1_10A38): fn_1_BA4C gives the round winners their ice blocks, then the winners and the
 * other players react. When the match is decided (lbl_1_bss_2C) the host says so and 2 is returned, which leads to the
 * ceremony fn_1_EB1C. Otherwise he warns when more players (or pairs) than before are one block short of the goal, and
 * 0 leads to the next minigame. */
s16 fn_1_E29C(void)
{
    s16 i;
    s16 num;
    s16 j;

    fn_1_BA4C();
    ICE_SND_REQ(10);
    for (i = 0; i < 8; i++) {
        for (j = 0; j < lbl_1_bss_2E; j++) {
            if (i == lbl_1_bss_10AA[j]) {
                fn_1_458C(i, 3, 10.0f, 0, 0);
            }
        }
    }
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8 - lbl_1_bss_2E; j++) {
            if (i == lbl_1_bss_10A2[j]) {
                fn_1_458C(i, 4, 10.0f, 0, 0);
            }
        }
    }
    HuPrcSleep(120);
    if (lbl_1_bss_2C != 0) {
        fn_1_3EC0(2, 10.0f, 0, 0);
        ICE_SND_REQ(14);
        fn_1_12364(1, 0);
        switch (lbl_1_bss_1098) {
        case 0:
            fn_1_12B70(1, 0x2E0027, 1, 0);
            break;
        default:
            fn_1_12B70(1, 0x2E0028, 1, 0);
            break;
        }
        fn_1_12A38();
        return 2;
    }
    fn_1_3EC0(2, 10.0f, 0, 0);
    ICE_SND_REQ(14);
    /* Looks for a human winner, but the target never uses the result. */
    for (i = 0; i < lbl_1_bss_2E; i++) {
        if (GwPlayerConf[lbl_1_bss_10AA[i]].iscom == 0) {
            break;
        }
    }
    fn_1_12364(1, 0);
    switch (lbl_1_bss_1098) {
    case 0:
        for (i = 0, num = 0; i < 8; i++) {
            if (lbl_1_data_24[0] == lbl_1_bss_1338[i].winCnt) {
                num++;
            }
        }
        if (lbl_1_bss_2D < num) {
            if (lbl_1_bss_2D == 0) {
                fn_1_12B70(1, 0x2E0021, 1, 0);
                fn_1_12A38();
                fn_1_3EC0(2, 10.0f, 0, 0);
                fn_1_12B70(1, 0x2E0025, 1, 0);
                fn_1_12A38();
            } else {
                fn_1_12B70(1, 0x2E0023, 1, 0);
                fn_1_12A38();
                fn_1_3EC0(2, 10.0f, 0, 0);
                fn_1_12B70(1, 0x2E0025, 1, 0);
                fn_1_12A38();
            }
        }
        lbl_1_bss_2D = num;
        break;
    case 1:
    case 2:
        for (i = 0, num = 0; i < 8; i++) {
            if (lbl_1_data_24[0] == lbl_1_bss_1338[i].winCnt) {
                num++;
            }
        }
        num /= 2;
        if (lbl_1_bss_2D < num) {
            if (lbl_1_bss_2D == 0) {
                fn_1_12B70(1, 0x2E0022, 1, 0);
                fn_1_12A38();
                fn_1_3EC0(2, 10.0f, 0, 0);
                fn_1_12B70(1, 0x2E0025, 1, 0);
                fn_1_12A38();
            } else {
                fn_1_12B70(1, 0x2E0024, 1, 0);
                fn_1_12A38();
                fn_1_3EC0(2, 10.0f, 0, 0);
                fn_1_12B70(1, 0x2E0025, 1, 0);
                fn_1_12A38();
            }
        }
        lbl_1_bss_2D = num;
        break;
    }
    fn_1_12364(1, 0);
    fn_1_12B70(1, 0x2E000A, 1, 0);
    fn_1_12A38();
    return 0;
}

/* Message insert ids: bank 1 by character, bank 4 by pad (presumably the team name), for entry no in the match winner list lbl_1_bss_109A. */
/* Character of entry no for the winner banner, -1 for an empty entry. */

/* End of the match (phase 0x28 of fn_1_10A38): the host and the match winners (lbl_1_bss_109A, count lbl_1_bss_2F) walk out,
 * the ice scene plays while host and winners follow the height of its object ice-cyl57, the winner banner and the names are shown, and the host asks what to do next.
 * Returns 0 for choice 0 and 1 for any other choice. */
s16 fn_1_EB1C(void)
{
    s32 i;
    s32 row;
    s32 col;
    s32 j;
    HSF_OBJECT *objPtr;
    HuVecF objPos;
    HuVecF pos;
    s16 choice;
    GMESID mesId;

    HuPrcSleep(5);
    lbl_1_bss_3C = 0;
    HuPrcSleep(5);
    switch (lbl_1_bss_1098) {
    case 0:
        for (i = 0; i < 8; i++) {
            for (j = 0; j < lbl_1_data_25[0]; j++) {
                Hu3DModelShadowMapSet(lbl_1_bss_D78[i][j].mdlA);
            }
        }
        break;
    case 1:
    case 2:
        for (i = 0; i < 4; i++) {
            for (j = 0; j < lbl_1_data_25[0]; j++) {
                Hu3DModelShadowMapSet(lbl_1_bss_BE8[i][j].mdlA);
            }
        }
        break;
    }

    fn_1_3DC0();
    for (i = 0; i < lbl_1_bss_2F; i++) {
        fn_1_447C(lbl_1_bss_109A[i]);
    }
    HuPrcSleep(90);
    for (i = 0; i < lbl_1_bss_2F; i++) {
        HuPrcSleep(10);
        fn_1_427C(lbl_1_bss_109A[i], &lbl_1_data_5FC[lbl_1_bss_2F - 1][i]);
    }
    HuPrcSleep(120);
    fn_1_3EC0(2, 10.0f, 0, 0);
    ICE_SND_REQ(15);
    switch (lbl_1_bss_1098) {
    case 0:
        fn_1_12B70(1, 0x2E0029, 1, 0);
        break;
    case 1:
    case 2:
        fn_1_12B70(1, 0x2E002A, 1, 0);
        break;
    }
    fn_1_12A38();
    lbl_1_bss_34 = 1;
    HuAudSStreamFadeOut(lbl_1_data_20[0], 1000);
    for (i = 0; i < 18; i++) {
        if (lbl_1_bss_10F4[i].snd != -1) {
            HuAudFXFadeOut(lbl_1_bss_10F4[i].snd, 1000);
        }
    }
    HuPrcSleep(120);
    fn_1_129C0();

    fn_1_18EC(1); /* start the camera motion */
    Hu3DModelAttrReset(lbl_1_bss_4->mdlId[9], HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(lbl_1_bss_4->mdlId[9], HU3D_MOTATTR_LOOP);
    objPtr = Hu3DModelObjPtrGet(lbl_1_bss_4->mdlId[1], lbl_1_data_B18);
    objPtr->flags &= ~0x400;
    Hu3DModelAttrReset(lbl_1_bss_4->mdlId[1], HU3D_MOTATTR_PAUSE);
    ICE_SND_REQ(2);
    Hu3DModelAttrSet(lbl_1_bss_4->mdlId[1], HU3D_MOTATTR_LOOP);
    Hu3DMotionAttrSet(lbl_1_bss_4->mdlId[1], 1);
    /* The winners and the host stand on the moving ice: copy the height of its object. */
    while (Hu3DMotionTimeGet(lbl_1_bss_4->mdlId[1]) <= 150.0f) {
        Hu3DModelObjPosGet(lbl_1_bss_4->mdlId[1], "ice-cyl57", &objPos);
        for (i = 0; i < lbl_1_bss_2F; i++) {
            Hu3DModelPosGet(*lbl_1_data_0[lbl_1_bss_109A[i]]->mdlId, &pos);
            pos.y = objPos.y;
            Hu3DModelPosSetV(*lbl_1_data_0[lbl_1_bss_109A[i]]->mdlId, &pos);
        }
        Hu3DModelPosGet(*lbl_1_bss_8->mdlId, &pos);
        pos.y = objPos.y;
        Hu3DModelPosSetV(*lbl_1_bss_8->mdlId, &pos);
        HuPrcVSleep();
    }

    if (lbl_1_bss_1098 == 0) {
        for (row = 0; row < 8; row++) {
            for (col = 0; col < lbl_1_data_25[0]; col++) {
                Hu3DModelAttrSet(lbl_1_bss_D78[row][col].mdlA, 1);
                Hu3DModelAttrSet(lbl_1_bss_D78[row][col].mdlB, 1);
                Hu3DModelAttrSet(lbl_1_bss_D78[row][col].mdlC, 1);
            }
        }
    } else {
        for (row = 0; row < 4; row++) {
            for (col = 0; col < lbl_1_data_25[0]; col++) {
                Hu3DModelAttrSet(lbl_1_bss_BE8[row][col].mdlA, 1);
                Hu3DModelAttrSet(lbl_1_bss_BE8[row][col].mdlB, 1);
                Hu3DModelAttrSet(lbl_1_bss_BE8[row][col].mdlC, 1);
            }
        }
    }
    HuPrcSleep(60);
    lbl_1_bss_A0[0] = (s32)HuPrcChildCreate(fn_1_35C4, 0x3000, 0x3000, 0, (HUPROCESS *)lbl_1_bss_0);
    lbl_1_data_20[0] = HuAudBGMPlay(0x30);
    for (i = 0; i < lbl_1_bss_2F; i++) {
        fn_1_458C(lbl_1_data_0[lbl_1_bss_109A[i]]->work[0], 1, 10.0f, 0, -1);
        omVibrate(lbl_1_bss_1338[lbl_1_bss_109A[i]].playerNo, 20, 20, 0);
    }
    fn_1_3EC0(3, 10.0f, HU3D_MOTATTR_LOOP, 0);
    ICE_SND_REQ(14);
    mesId = GMesCreate(GMES_MES_MG_WINNER, 3, ICE_WIN_CHAR(0), ICE_WIN_CHAR(1), ICE_WIN_CHAR(2), ICE_WIN_CHAR(3),
                       ICE_WIN_CHAR(4), ICE_WIN_CHAR(5), ICE_WIN_CHAR(6), ICE_WIN_CHAR(7));
    fn_1_12364(1, 0);
    switch (lbl_1_bss_1098) {
    case 0:
        /* Solo: name every winner, at most three names per message. */
        switch (lbl_1_bss_2F) {
        case 0:
            break;
        case 1:
            fn_1_12CEC(1, ICE_WIN_NAME(0), 0);
            fn_1_12B70(1, 0x2E0019, 1, 0);
            fn_1_12A38();
            break;
        case 2:
            fn_1_12CEC(1, ICE_WIN_NAME(0), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(1), 1);
            fn_1_12B70(1, 0x2E001A, 1, 0);
            fn_1_12A38();
            break;
        case 3:
            fn_1_12CEC(1, ICE_WIN_NAME(0), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(1), 1);
            fn_1_12CEC(1, ICE_WIN_NAME(2), 2);
            fn_1_12B70(1, 0x2E001B, 1, 0);
            fn_1_12A38();
            break;
        case 4:
            fn_1_12CEC(1, ICE_WIN_NAME(0), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(1), 1);
            fn_1_12B70(1, 0x2E0012, 1, 0);
            fn_1_12A38();
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_WIN_NAME(2), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(3), 1);
            fn_1_12B70(1, 0x2E001A, 1, 0);
            fn_1_12A38();
            break;
        case 5:
            fn_1_12CEC(1, ICE_WIN_NAME(0), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(1), 1);
            fn_1_12CEC(1, ICE_WIN_NAME(2), 2);
            fn_1_12B70(1, 0x2E0013, 1, 0);
            fn_1_12A38();
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_WIN_NAME(3), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(4), 1);
            fn_1_12B70(1, 0x2E001A, 1, 0);
            fn_1_12A38();
            break;
        case 6:
            fn_1_12CEC(1, ICE_WIN_NAME(0), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(1), 1);
            fn_1_12CEC(1, ICE_WIN_NAME(2), 2);
            fn_1_12B70(1, 0x2E0013, 1, 0);
            fn_1_12A38();
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_WIN_NAME(3), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(4), 1);
            fn_1_12CEC(1, ICE_WIN_NAME(5), 2);
            fn_1_12B70(1, 0x2E001B, 1, 0);
            fn_1_12A38();
            break;
        case 7:
            fn_1_12CEC(1, ICE_WIN_NAME(0), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(1), 1);
            fn_1_12CEC(1, ICE_WIN_NAME(2), 2);
            fn_1_12B70(1, 0x2E0013, 1, 0);
            fn_1_12A38();
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_WIN_NAME(3), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(4), 1);
            fn_1_12CEC(1, ICE_WIN_NAME(5), 2);
            fn_1_12B70(1, 0x2E0013, 1, 0);
            fn_1_12A38();
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_WIN_NAME(6), 0);
            fn_1_12B70(1, 0x2E0019, 1, 0);
            fn_1_12A38();
            break;
        case 8:
            fn_1_12B70(1, 0x2E001C, 1, 0);
            fn_1_12A38();
            break;
        }
        break;
    case 1:
    case 2:
        /* Pairs: two names and the pad of each winning pair. */
        switch (lbl_1_bss_2F / 2) {
        case 1:
            fn_1_12CEC(1, ICE_WIN_NAME(0), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(1), 1);
            fn_1_12CEC(1, ICE_WIN_PAD(0), 2);
            fn_1_12B70(1, 0x2E001D, 1, 0);
            fn_1_12A38();
            break;
        case 2:
            fn_1_12CEC(1, ICE_WIN_NAME(0), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(1), 1);
            fn_1_12CEC(1, ICE_WIN_PAD(0), 2);
            fn_1_12B70(1, 0x2E001E, 1, 0);
            fn_1_12A38();
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_WIN_NAME(2), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(3), 1);
            fn_1_12CEC(1, ICE_WIN_PAD(2), 2);
            fn_1_12B70(1, 0x2E001D, 1, 0);
            fn_1_12A38();
            break;
        case 3:
            fn_1_12CEC(1, ICE_WIN_NAME(0), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(1), 1);
            fn_1_12CEC(1, ICE_WIN_PAD(0), 2);
            fn_1_12B70(1, 0x2E001E, 1, 0);
            fn_1_12A38();
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_WIN_NAME(2), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(3), 1);
            fn_1_12CEC(1, ICE_WIN_PAD(2), 2);
            fn_1_12B70(1, 0x2E001F, 1, 0);
            fn_1_12A38();
            fn_1_3EC0(2, 10.0f, 0, 0);
            fn_1_12CEC(1, ICE_WIN_NAME(4), 0);
            fn_1_12CEC(1, ICE_WIN_NAME(5), 1);
            fn_1_12CEC(1, ICE_WIN_PAD(4), 2);
            fn_1_12B70(1, 0x2E001D, 1, 0);
            fn_1_12A38();
            break;
        case 4:
            fn_1_12B70(1, 0x2E0020, 1, 0);
            fn_1_12A38();
            break;
        }
        break;
    }
    fn_1_12A38();
    fn_1_129C0();
    if (GMesStatGet(mesId) != 0) {
        fn_1_129C0();
    }
    while (GMesStatGet(mesId) != 0) {
        HuPrcVSleep();
    }
    fn_1_3EC0(2, 10.0f, 0, 0);
    fn_1_12364(1, 0);
    fn_1_12B70(1, 0x2E000E, 1, 0);
    choice = fn_1_12ACC(1, 1);
    if (choice == 0) {
        return 0;
    }
    fn_1_3EC0(4, 10.0f, HU3D_MOTATTR_LOOP, 0);
    return 1;
}

/* Phase dispatcher for the Ice Battle main loop: runs one phase per frame (1 setup, 0x0A menu, 0x14 and 0x1E intro, 0x1F and 0x28 play and end) and returns 0, 1 or 2 when the module should hand off. */
s16 fn_1_10A38(void)
{
    s16 ret;
    s16 state;

    state = 1;
    fn_1_12364(1, 0);
    if (lbl_1_bss_20 == 1) {
        if (lbl_1_bss_28 == -1) {
            state = 0x14;
        } else {
            state = 0x1E;
        }
    }
    HuPrcSleep(5);
    if (lbl_1_bss_20 != 0) {
        lbl_1_data_20[0] = HuAudBGMPlay(0x4F);
    }
    WipeCreate(1, 0, 0x3C);
    fn_1_18EC(0);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
    HuPrcSleep(5);
    lbl_1_bss_3C = 1;
    HuPrcSleep(5);

    for (;;) {
        HuPrcVSleep();
        switch (state) {
        case 1:
            ret = fn_1_912C();
            if (ret == 1) {
                return 0;
            }
            state = 0x0A;
            break;
        case 0x0A:
            ret = fn_1_9BC4();
            if (ret == 1) {
                return 0;
            }
            return 1;
        case 0x14:
            ret = fn_1_A3A0();
            state = 0x0A;
            break;
        case 0x1E:
            ret = fn_1_A6F4();
            state = 0x1F;
            break;
        case 0x1F:
            ret = fn_1_E29C();
            if (ret == 1) {
                return 0;
            }
            if (ret == 2) {
                state = 0x28;
            } else {
                state = 0x0A;
            }
            break;
        case 0x28:
            ret = fn_1_EB1C();
            if (ret == 1) {
                return 0;
            }
            return 2;
        default:
            break;
        }
    }
}
