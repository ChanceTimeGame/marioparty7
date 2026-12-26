/* mgdecadll: Decathlon mode (ten minigames in random order, each result turned into up to 1000
 * points). This file: setup, main process, scenes. */
#include "REL/mgdecadll.h"

/* Declared here with int: the definitions take s8 and s16. */
void fn_1_67A8(s32 roundNo);
void fn_1_680C(s32 eventNo);
void fn_1_A24C(s16 eventNo, s32 playerNo);

/* .bss, declared last address first. */
DECA_WORK *lbl_1_bss_118; /* = MgModeWork */
OMOBJMAN *lbl_1_bss_114;
s32 lbl_1_bss_110; /* global light */
HU3D_MODELID lbl_1_bss_108[DECA_PLAYER_MAX]; /* player models */
s16 lbl_1_bss_100[DECA_PLAYER_MAX]; /* charNo per player */
HU3D_MOTIONID lbl_1_bss_B0[DECA_PLAYER_MAX][DECA_PLAYER_MOT_MAX]; /* made from lbl_1_data_7C */
HuVecF lbl_1_bss_80[DECA_PLAYER_MAX]; /* last position of each player */
f32 lbl_1_bss_70[DECA_PLAYER_MAX]; /* walking direction of each player in degrees */
HUPROCESS *lbl_1_bss_5C[DECA_ACTOR_MAX]; /* actor processes fn_1_44D8 */
HU3D_MODELID lbl_1_bss_5A; /* guide model */
HU3D_MOTIONID lbl_1_bss_48[DECA_GUIDE_MOT_MAX]; /* made from lbl_1_data_A8 */
HuVecF lbl_1_bss_3C; /* last position of the guide */
f32 lbl_1_bss_38; /* walking direction of the guide in degrees */
HU3D_MODELID lbl_1_bss_36; /* looping model of every scene, DECA_DATA(0xB), at a tenth of the speed; backdrop (guess) */
HU3D_MODELID lbl_1_bss_34; /* DECA_DATA(0xC), first scene only */
HU3D_MOTIONID lbl_1_bss_32; /* camera motion */
HU3D_MODELID lbl_1_bss_30; /* DECA_DATA(0x1C), loaded for the last round, shown in the ceremony */
HU3D_MODELID lbl_1_bss_2E; /* DECA_DATA(0x11), shown from flight frame 3980 */
s16 lbl_1_bss_2A[2]; /* esprites of the mode menu */
s8 lbl_1_bss_28; /* cursor of the mode menu, DECA_MODE_* */
s16 lbl_1_bss_20[DECA_PLAYER_MAX]; /* players ordered by the points of the last event */
s16 lbl_1_bss_18[DECA_PLAYER_MAX]; /* their ranks in the last event, ties share one */
s32 lbl_1_bss_14; /* sound handle of the opening */
s32 lbl_1_bss_10; /* never referenced */
HU3D_MODELID lbl_1_bss_E; /* stage part of flight frames 3640 to 4509 */
HU3D_MODELID lbl_1_bss_C; /* stage part of flight frames 2020 to 3639 */
HU3D_MODELID lbl_1_bss_A; /* stage part of flight frames 1420 to 2019 */
HU3D_MODELID lbl_1_bss_8; /* stage part of flight frames 0 to 1419 */
OMOBJ *lbl_1_bss_4; /* exit request object fn_1_122C */
s32 lbl_1_bss_0; /* never referenced */


/* Hook objects of the actors in the flight model lbl_1_data_ADC: opening, then flight. */
char *lbl_1_data_2C[DECA_ACTOR_MAX] = { "player1a", "player2a", "player3a", "player4a", "guide1" };
char *lbl_1_data_68[DECA_ACTOR_MAX] = { "player1", "player2", "player3", "player4", "guide" };
/* Player motions: 0 idle, 2 run, 5 rank up, 6 rank down, 7 minigame start; 0 ends the list. */
u32 lbl_1_data_7C[DECA_PLAYER_MOT_MAX + 1] = {
    0xB00000, 0xB00001, 0xB00002, 0xB00003, 0xB00004, 0xB00006, 0xAA0031, 0xB00028, 0xAA004B, 0xAA008F, 0
};
u32 lbl_1_data_A8[DECA_GUIDE_MOT_MAX] = { /* guide motions: 0 idle */
    DECA_DATA(1), DECA_DATA(4), DECA_DATA(2), DECA_DATA(3), DECA_DATA(9),
    DECA_DATA(8), DECA_DATA(7), DECA_DATA(5), DECA_DATA(6)
};
HuVecF lbl_1_data_CC = { -10000.0f, 10000.0f, 0.0f }; /* light position */
HuVecF lbl_1_data_D8 = { 0.0f, 0.0f, 0.0f }; /* light aim */
GXColor lbl_1_data_E4 = { 0xFF, 0xFF, 0xFF, 0xFF }; /* light color */
OMCAMERAVIEW lbl_1_data_E8 = { { 0.0f, 80.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 770.0f }; /* never referenced */
DECA_MG lbl_1_data_104[DECA_MG_MAX] = {
    { 2, &MgDataTbl[2] }, { 3, &MgDataTbl[3] }, { 5, &MgDataTbl[5] }, { 10, &MgDataTbl[10] }, { 11, &MgDataTbl[11] },
    { 12, &MgDataTbl[12] }, { 13, &MgDataTbl[13] }, { 47, &MgDataTbl[47] }, { 48, &MgDataTbl[48] }, { 55, &MgDataTbl[55] }
};
/* Motion keys of the opening: player 1 to 4. */
DECA_MOTKEY lbl_1_data_154[6] = {
    { 2, 1 }, { 3, 219 }, { 0, 265 }, { 1, 280 }, { 0, 339 }, { 0, -1 }
};
DECA_MOTKEY lbl_1_data_184[6] = {
    { 2, 1 }, { 3, 207 }, { 0, 265 }, { 1, 280 }, { 0, 339 }, { 0, -1 }
};
DECA_MOTKEY lbl_1_data_1B4[5] = {
    { 2, 1 }, { 3, 226 }, { 1, 280 }, { 0, 339 }, { 0, -1 }
};
DECA_MOTKEY lbl_1_data_1DC[6] = {
    { 2, 1 }, { 3, 215 }, { 0, 270 }, { 1, 280 }, { 0, 339 }, { 0, -1 }
};
/* Motion keys of the flight: player 1 to 4, then the guide. */
DECA_MOTKEY lbl_1_data_20C[51] = {
    { 1, 1 }, { 3, 20 }, { 2, 60 }, { 0, 179 }, { 1, 230 }, { 2, 250 }, { 0, 825 }, { 2, 881 },
    { 0, 1100 }, { 2, 1121 }, { 3, 1315 }, { 2, 1345 }, { 0, 1375 }, { 2, 1421 }, { 0, 1478 }, { 2, 1490 },
    { 3, 1530 }, { 2, 1550 }, { 0, 1965 }, { 2, 2021 }, { 0, 2078 }, { 1, 2079 }, { 0, 2140 }, { 3, 2200 },
    { 2, 2310 }, { 0, 2350 }, { 2, 2461 }, { 0, 2518 }, { 1, 2680 }, { 0, 2710 }, { 2, 2770 }, { 0, 2970 },
    { 2, 3001 }, { 0, 3058 }, { 1, 3059 }, { 3, 3170 }, { 8, 3480 }, { 1, 3510 }, { 0, 3590 }, { 2, 3641 },
    { 0, 3698 }, { 9, 3880 }, { 0, 3940 }, { 2, 4000 }, { 3, 4060 }, { 1, 4120 }, { 0, 4190 }, { 2, 4330 },
    { 0, 4448 }, { 0, 4509 }, { 0, -1 }
};
DECA_MOTKEY lbl_1_data_3A4[51] = {
    { 1, 1 }, { 3, 20 }, { 2, 60 }, { 0, 179 }, { 1, 230 }, { 2, 250 }, { 0, 840 }, { 2, 881 },
    { 0, 1100 }, { 2, 1121 }, { 0, 1200 }, { 2, 1210 }, { 3, 1335 }, { 2, 1365 }, { 0, 1400 }, { 2, 1421 },
    { 3, 1550 }, { 2, 1570 }, { 0, 1985 }, { 2, 2021 }, { 0, 2078 }, { 1, 2079 }, { 0, 2140 }, { 3, 2240 },
    { 2, 2350 }, { 0, 2390 }, { 2, 2461 }, { 0, 2518 }, { 1, 2680 }, { 0, 2710 }, { 2, 2770 }, { 0, 2970 },
    { 2, 3001 }, { 0, 3058 }, { 1, 3059 }, { 3, 3190 }, { 8, 3500 }, { 1, 3530 }, { 0, 3610 }, { 2, 3641 },
    { 0, 3698 }, { 9, 3880 }, { 0, 3940 }, { 2, 4000 }, { 3, 4050 }, { 1, 4110 }, { 0, 4180 }, { 2, 4330 },
    { 0, 4448 }, { 0, 4509 }, { 0, -1 }
};
DECA_MOTKEY lbl_1_data_53C[49] = {
    { 1, 1 }, { 3, 20 }, { 2, 60 }, { 0, 179 }, { 1, 230 }, { 2, 250 }, { 0, 560 }, { 2, 575 },
    { 0, 855 }, { 2, 881 }, { 0, 1100 }, { 2, 1121 }, { 0, 1200 }, { 2, 1215 }, { 3, 1350 }, { 2, 1380 },
    { 3, 1570 }, { 2, 1590 }, { 0, 2078 }, { 1, 2079 }, { 0, 2140 }, { 3, 2280 }, { 2, 2390 }, { 0, 2430 },
    { 2, 2461 }, { 0, 2518 }, { 1, 2680 }, { 0, 2710 }, { 2, 2770 }, { 0, 2940 }, { 2, 3001 }, { 0, 3058 },
    { 1, 3059 }, { 3, 3210 }, { 8, 3520 }, { 1, 3550 }, { 0, 3630 }, { 2, 3641 }, { 0, 3698 }, { 9, 3880 },
    { 0, 3940 }, { 2, 4000 }, { 3, 4040 }, { 1, 4100 }, { 0, 4170 }, { 2, 4330 }, { 0, 4448 }, { 0, 4509 },
    { 0, -1 }
};
DECA_MOTKEY lbl_1_data_6C4[44] = {
    { 1, 1 }, { 3, 20 }, { 2, 60 }, { 0, 179 }, { 1, 230 }, { 2, 250 }, { 0, 560 }, { 2, 585 },
    { 0, 1100 }, { 2, 1121 }, { 0, 1200 }, { 2, 1220 }, { 3, 1365 }, { 2, 1395 }, { 0, 1500 }, { 2, 1510 },
    { 3, 1590 }, { 2, 1610 }, { 0, 2078 }, { 1, 2079 }, { 0, 2140 }, { 3, 2320 }, { 2, 2430 }, { 0, 2518 },
    { 1, 2680 }, { 0, 2710 }, { 2, 2770 }, { 0, 3058 }, { 1, 3059 }, { 3, 3230 }, { 8, 3540 }, { 1, 3570 },
    { 2, 3641 }, { 0, 3698 }, { 9, 3880 }, { 0, 3940 }, { 2, 4000 }, { 3, 4030 }, { 1, 4090 }, { 0, 4160 },
    { 2, 4330 }, { 0, 4448 }, { 0, 4510 }, { 0, -1 }
};
DECA_MOTKEY lbl_1_data_824[52] = {
    { 3, 1 }, { 0, 179 }, { 2, 230 }, { 3, 250 }, { 0, 530 }, { 3, 538 }, { 0, 810 }, { 3, 881 },
    { 0, 930 }, { 3, 938 }, { 0, 1055 }, { 3, 1121 }, { 0, 1170 }, { 3, 1178 }, { 4, 1305 }, { 0, 1335 },
    { 3, 1421 }, { 0, 1470 }, { 3, 1478 }, { 4, 1510 }, { 3, 1530 }, { 0, 1950 }, { 3, 2021 }, { 0, 2070 },
    { 4, 2160 }, { 3, 2270 }, { 0, 2310 }, { 3, 2461 }, { 0, 2510 }, { 2, 2680 }, { 0, 2710 }, { 3, 2770 },
    { 0, 2950 }, { 3, 3001 }, { 0, 3050 }, { 2, 3058 }, { 4, 3150 }, { 5, 3460 }, { 2, 3490 }, { 0, 3570 },
    { 3, 3641 }, { 0, 3690 }, { 6, 3880 }, { 0, 3940 }, { 3, 4000 }, { 4, 4020 }, { 2, 4080 }, { 0, 4120 },
    { 3, 4330 }, { 0, 4440 }, { 0, 4509 }, { 0, -1 }
};
/* Flight frames per round: scene start after a minigame, stop at the result platform, stop at the next minigame. */
s32 lbl_1_data_9C4[DECA_MG_MAX] = { 120, 480, 880, 1120, 1420, 2020, 2460, 3000, 3640, 4390 };
s32 lbl_1_data_9EC[DECA_MG_MAX] = { 180, 540, 940, 1180, 1480, 2080, 2520, 3060, 3700, 4450 };
s32 lbl_1_data_A14[DECA_MG_MAX] = { 480, 880, 1120, 1420, 2020, 2460, 3000, 3640, 4390, 4510 };
u32 lbl_1_data_A3C[DECA_MG_MAX] = { /* sign model per event */
    DECA_DATA(0x12), DECA_DATA(0x13), DECA_DATA(0x14), DECA_DATA(0x15), DECA_DATA(0x16),
    DECA_DATA(0x17), DECA_DATA(0x18), DECA_DATA(0x19), DECA_DATA(0x1A), DECA_DATA(0x1B)
};
HuVecF lbl_1_data_A64[DECA_MG_MAX] = { /* sign position per round */
    { 0.0f, 100.0f, -850.0f }, { 2700.0f, 1070.0f, -2500.0f },
    { 1000.0f, 1500.0f, -2400.0f }, { 1000.0f, 2050.0f, -4200.0f },
    { -1150.0f, 2550.0f, -2500.0f }, { 3730.0f, 2600.0f, -4500.0f },
    { 2500.0f, 4000.0f, -4500.0f }, { 1850.0f, 4700.0f, -5900.0f },
    { -2670.0f, 4650.0f, -3800.0f }, { -750.0f, 7800.0f, -4500.0f }
};
HU3D_MODELID lbl_1_data_ADC = -1; /* flight model: its objects carry the actors, its time is the flight frame */
HU3D_MODELID lbl_1_data_ADE = -1; /* camera model */
s32 lbl_1_data_AE0 = 1; /* 1 in the opening, 0 in the flight (fn_1_D74 waits for it) */
f32 lbl_1_data_AE4[2] = { 0.75f, 0.5f }; /* start scale of the two mode menu sprites */
s32 lbl_1_data_AEC[DECA_PLAYER_MAX] = { -1, -1, -1, -1 }; /* counting sound per player */
HuVec2f lbl_1_data_AFC[2] = { { 188.0f, 100.0f }, { 388.0f, 100.0f } }; /* never referenced */
s32 lbl_1_data_B0C[2] = { -1, -1 }; /* streams: 0 mode music, 1 ceremony music */

/* Module setup. omovlevtno is 0 for a new game and 1 on the way back from a minigame. */
void ObjectSetup(void)
{
    OMOVLHIS *his;
    s32 i;

    OSReport("******* Decathlon ObjectSetup *********\n");
    lbl_1_bss_114 = omInitObjMan(200, 0x2000);
    his = omOvlHisGet(0);
    lbl_1_bss_118 = (DECA_WORK *)MgModeWork;
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 10.0f, 20000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    lbl_1_bss_4 = omAddObjEx(lbl_1_bss_114, 100, 0, 0, -1, fn_1_122C);
    lbl_1_bss_110 = Hu3DGLightCreate(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    Hu3DGLightPosAimSetV(lbl_1_bss_110, &lbl_1_data_CC, &lbl_1_data_D8);
    Hu3DGLightStaticSet(lbl_1_bss_110, 1);
    Hu3DGLightInfinitytSet(lbl_1_bss_110);
    Hu3DGLightColorSet(lbl_1_bss_110, lbl_1_data_E4.r, lbl_1_data_E4.g, lbl_1_data_E4.b, lbl_1_data_E4.a);
    fn_1_12E4();
    fn_1_1544();
    switch (omovlevtno) {
        case 0:
            fn_1_1068();
            break;
    }
    lbl_1_bss_8 = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0xD), HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_A = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0xE), HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_C = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0xF), HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_E = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0x10), HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(lbl_1_bss_8, 1);
    Hu3DModelLayerSet(lbl_1_bss_A, 1);
    Hu3DModelLayerSet(lbl_1_bss_C, 1);
    Hu3DModelLayerSet(lbl_1_bss_E, 1);
    fn_1_5BDC(lbl_1_bss_8);
    fn_1_5BDC(lbl_1_bss_A);
    fn_1_5BDC(lbl_1_bss_C);
    fn_1_5BDC(lbl_1_bss_E);
    switch (omovlevtno) {
        case 0:
            lbl_1_bss_34 = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0xC), HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DModelLayerSet(lbl_1_bss_34, 0);
            Hu3DModelAttrSet(lbl_1_bss_34, HU3D_MOTATTR_LOOP);
            lbl_1_bss_32 = Hu3DMotionCreate(HuDataSelHeapReadNum(DECA_DATA(0x1E), HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_data_ADE = Hu3DModelCameraCreate(lbl_1_bss_32, 1);
            Hu3DCameraMotionStart(lbl_1_data_ADE, 1);
            fn_1_5BDC(lbl_1_data_ADE);
            lbl_1_data_AE0 = 1;
            lbl_1_data_ADC = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0x20), HU_MEMNUM_OVL, HEAP_DATA));
            fn_1_5BDC(lbl_1_data_ADC);
            HuPrcVSleep();
            fn_1_409C();
            break;
        case 1:
            HuPrcChildCreate(fn_1_938, 10, 0x3000, 0, lbl_1_bss_114);
            if (MgModePlayNum == DECA_MG_MAX - 1) {
                lbl_1_bss_30 = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0x1C), HU_MEMNUM_OVL, HEAP_DATA));
                Hu3DModelAttrSet(lbl_1_bss_30, 1);
                Hu3DModelAttrSet(lbl_1_bss_30, HU3D_MOTATTR_LOOP);
                {
                    HU3D_MODEL *modelP = &Hu3DData[lbl_1_bss_30];

                    Hu3DMotionAttrSet(modelP->motId, 1);
                }
            }
            lbl_1_bss_32 = Hu3DMotionCreate(HuDataSelHeapReadNum(DECA_DATA(0x1D), HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_data_ADE = Hu3DModelCameraCreate(lbl_1_bss_32, 1);
            Hu3DCameraMotionStart(lbl_1_data_ADE, 1);
            lbl_1_data_AE0 = 0;
            lbl_1_data_ADC = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0x1F), HU_MEMNUM_OVL, HEAP_DATA));
            fn_1_5CD4(lbl_1_data_ADE, lbl_1_data_9C4[MgModePlayNum]);
            fn_1_5CD4(lbl_1_data_ADC, lbl_1_data_9C4[MgModePlayNum]);
            HuPrcChildCreate(fn_1_D74, 100, 0x3000, 0, lbl_1_bss_114);
            fn_1_5BDC(lbl_1_data_ADE);
            fn_1_5BDC(lbl_1_data_ADC);
            HuPrcVSleep();
            fn_1_424C();
            break;
    }
    _SetFlag(0x30001);
    _SetFlag(0x30002);
    fn_1_7F2C();
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (GwPlayerConf[i].iscom) {
            lbl_1_bss_118->humanF[i] = 0;
        } else {
            lbl_1_bss_118->humanF[i] = 1;
        }
    }
    fn_1_5260();
    fn_1_65B4();
    fn_1_661C(1);
    lbl_1_bss_36 = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0xB), HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(lbl_1_bss_36, 0);
    Hu3DMotionSpeedSet(lbl_1_bss_36, 0.1f);
    Hu3DModelAttrSet(lbl_1_bss_36, HU3D_MOTATTR_LOOP);
    lbl_1_bss_2E = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0x11), HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(lbl_1_bss_2E, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(lbl_1_bss_2E, 1);
    HuPrcChildCreate(fn_1_16F0, 100, 0x3000, 0, lbl_1_bss_114);
    OSReport("**************** DE ObjectSetup End ******************\n");
}

/* Process: sounds and rumble at fixed frames of the flight. */
void fn_1_938(void)
{
    s32 time;

    while (TRUE) {
        if (lbl_1_data_ADC != -1) {
            time = Hu3DMotionTimeGet(lbl_1_data_ADC);
        }
        if (time == 181) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3DA);
        }
        if (time == 289) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3DB);
        }
        if (time == 1598) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3CE);
        }
        if (time == 1778) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3CF);
        }
        if (time == 2087) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3DC);
        }
        if (time == 2209) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D0);
        }
        if (time == 2249) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D0);
            omVibrate(0, 20, 4, 4);
        }
        if (time == 2289) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D0);
            omVibrate(1, 20, 4, 4);
        }
        if (time == 2329) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D0);
            omVibrate(2, 20, 4, 4);
        }
        if (time == 2369) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D0);
            omVibrate(3, 20, 4, 4);
        }
        if (time == 2642) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D1);
        }
        if (time == 3391) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D2);
        }
        if (time == 3463) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D3);
        }
        if (time == 3483) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D3);
            omVibrate(0, 30, 4, 4);
        }
        if (time == 3503) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D3);
            omVibrate(1, 30, 4, 4);
        }
        if (time == 3523) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D3);
            omVibrate(2, 30, 4, 4);
        }
        if (time == 3543) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D3);
            omVibrate(3, 30, 4, 4);
        }
        if (time == 3759) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D4);
            omVibrate(0, 180, 4, 4);
            omVibrate(1, 180, 4, 4);
            omVibrate(2, 180, 4, 4);
            omVibrate(3, 180, 4, 4);
        }
        if (time == 3877) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3DD);
        }
        if (time == 4213) {
            OSReport("FRM:%d\n", time);
            HuAudFXPlay(0x3D5);
        }
        if (time == 3980) {
            Hu3DModelAttrReset(lbl_1_bss_2E, HU3D_MOTATTR_PAUSE);
            Hu3DModelAttrReset(lbl_1_bss_2E, 1);
        }
        HuPrcVSleep();
    }
}

/* Process: keeps the four stage parts on the camera's time. Each part owns a range of flight frames;
 * parts already passed stay at their end, later ones at their start. */
void fn_1_D74(void)
{
    f32 time;

    while (TRUE) {
        if (lbl_1_data_AE0 == 1) {
            HuPrcVSleep();
            continue;
        }
        time = fn_1_5D50(lbl_1_data_ADE);
        if (time >= 0.0f && time <= 1419.0f) {
            fn_1_5CD4(lbl_1_bss_8, time);
            fn_1_5CD4(lbl_1_bss_A, 0.0f);
            fn_1_5CD4(lbl_1_bss_C, 0.0f);
            fn_1_5CD4(lbl_1_bss_E, 0.0f);
        } else if (time >= 1420.0f && time <= 2019.0f) {
            fn_1_5CD4(lbl_1_bss_A, time - 1420.0f);
            fn_1_5CD4(lbl_1_bss_8, fn_1_5DC0(lbl_1_bss_8));
            fn_1_5CD4(lbl_1_bss_C, 0.0f);
            fn_1_5CD4(lbl_1_bss_E, 0.0f);
        } else if (time >= 2020.0f && time <= 3639.0f) {
            fn_1_5CD4(lbl_1_bss_C, time - 2020.0f);
            fn_1_5CD4(lbl_1_bss_8, fn_1_5DC0(lbl_1_bss_8));
            fn_1_5CD4(lbl_1_bss_A, fn_1_5DC0(lbl_1_bss_A));
            fn_1_5CD4(lbl_1_bss_E, 0.0f);
        } else if (time >= 3640.0f && time <= 4509.0f) {
            fn_1_5CD4(lbl_1_bss_8, fn_1_5DC0(lbl_1_bss_8));
            fn_1_5CD4(lbl_1_bss_A, fn_1_5DC0(lbl_1_bss_A));
            fn_1_5CD4(lbl_1_bss_C, fn_1_5DC0(lbl_1_bss_C));
            fn_1_5CD4(lbl_1_bss_E, time - 3640.0f);
        }
        HuPrcVSleep();
    }
}

/* New game: clears the mode's state and shuffles the ten events. */
void fn_1_1068(void)
{
    s32 i;
    s32 no;

    lbl_1_bss_118->mode = DECA_MODE_FULL;
    lbl_1_bss_118->unk1 = 0;
    MgModePlayNum = 0;
    memset(MgModeScore, 0, sizeof(MgModeScore));
    MgGameNo = 10000;
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        MgModeOrder[i] = i;
    }
    memset(MgModeInt, 0, sizeof(MgModeInt));
    for (i = 0; i < DECA_MG_MAX; i++) {
        MgModeInt[i + 4] = DECA_RECORD_INIT;
    }
    memset(GwMgDecaScore, 0, sizeof(GwMgDecaScore));
    for (i = 0; i < DECA_MG_MAX; i++) {
        lbl_1_bss_118->mgOrder[i] = -1;
    }
    i = 0;
    do {
        do {
            no = frandmod(DECA_MG_MAX);
        } while (lbl_1_bss_118->mgOrder[no] != -1);
        lbl_1_bss_118->mgOrder[no] = i;
        i++;
    } while (i != DECA_MG_MAX);
    for (i = 0; i < DECA_MG_MAX; i++) {
        OSReport("MGNUM:%d\n", lbl_1_bss_118->mgOrder[i]);
    }
}

/* Starts the exit when the game asks for a soft reset to the caller. */
void fn_1_122C(OMOBJ *obj)
{
    if (omSysExitReq != 0) {
        WipeCreate(2, 0, 60);
        obj->objFunc = fn_1_1284;
    }
}

/* Leaves to the calling overlay once the screen is black. */
void fn_1_1284(OMOBJ *obj)
{
    OMOVLHIS *his = omOvlHisGet(0);

    if (!WipeCheckEnd()) {
        omOvlHisChg(0, DECA_OVL_SELF, 0, his->stat);
        omOvlReturnEx(1, 1);
    }
}

/* Loads the player models and motions. */
void fn_1_12E4(void)
{
    HuVecF position[DECA_PLAYER_MAX] = { { -150.0f, 0.0f, 0.0f }, { -50.0f, 0.0f, 0.0f }, { 50.0f, 0.0f, 0.0f }, { 150.0f, 0.0f, 0.0f } };
    HuVecF rotation[DECA_PLAYER_MAX] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    s32 i;

    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        lbl_1_bss_100[i] = GwPlayerConf[i].charNo;
        lbl_1_bss_108[i] = CharModelMotListCreate(lbl_1_bss_100[i], 4, lbl_1_data_7C, lbl_1_bss_B0[i]);
        Hu3DModelLayerSet(lbl_1_bss_108[i], 0);
        Hu3DModelAttrSet(lbl_1_bss_108[i], HU3D_MOTATTR_LOOP);
        CharMotionSet(lbl_1_bss_100[i], lbl_1_bss_B0[i][0]);
        Hu3DModelCameraSet(lbl_1_bss_108[i], 1);
        if (lbl_1_bss_118->unk1 == 0) {
            Hu3DModelPosSetV(lbl_1_bss_108[i], &position[i]);
            Hu3DModelRotSetV(lbl_1_bss_108[i], &rotation[i]);
        }
    }
}

/* Loads the guide model and its motions. */
void fn_1_1544(void)
{
    HuVecF position = { 0.0f, 0.0f, 200.0f };
    HuVecF rotation = { 0.0f, 0.0f, 0.0f };
    s32 i;

    lbl_1_bss_5A = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0), HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(lbl_1_bss_5A, 0);
    for (i = 0; i < DECA_GUIDE_MOT_MAX; i++) {
        lbl_1_bss_48[i] = Hu3DJointMotion(lbl_1_bss_5A, HuDataSelHeapReadNum(lbl_1_data_A8[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    CharNpcDustSet(lbl_1_bss_5A, lbl_1_bss_48[2], 0, 6);
    CharNpcDustSet(lbl_1_bss_5A, lbl_1_bss_48[3], 1, 6);
    Hu3DModelAttrSet(lbl_1_bss_5A, HU3D_MOTATTR_LOOP);
    Hu3DMotionSet(lbl_1_bss_5A, lbl_1_bss_48[0]);
    Hu3DModelCameraSet(lbl_1_bss_5A, 1);
    Hu3DModelPosSetV(lbl_1_bss_5A, &position);
    Hu3DModelRotSetV(lbl_1_bss_5A, &rotation);
}

/* Main process: the whole flow. omovlevtno 0 is a new game, 1 the way back from a minigame. */
void fn_1_16F0(void)
{
    s32 i;
    OMOVLHIS *his = omOvlHisGet(0);
    s32 mode;
    s32 choice;

    if (omovlevtno == 0) {
        omOvlHisChg(0, his->ovl, 1, his->stat);
        fn_1_36E8();
        lbl_1_data_B0C[0] = HuAudSStreamPlay(0x29);
        fn_1_662C();
        while (TRUE) {
            choice = fn_1_6660();
            if (choice == 0) {
                fn_1_6D3C();
            } else if (choice == -1) {
                if (fn_1_66A0() != 0) {
                    continue;
                }
                HuAudSStreamFadeOut(lbl_1_data_B0C[0], 1000);
                lbl_1_data_B0C[0] = -1;
                fn_1_5A7C(0, 60);
                omOvlReturnEx(1, 1);
                HuPrcEnd();
                while (TRUE) {
                    HuPrcVSleep();
                }
            }
            break;
        }
        while (TRUE) {
            fn_1_66E0();
            mode = fn_1_26D0();
            if (mode == DECA_MODE_FULL) {
                lbl_1_bss_118->mode = DECA_MODE_FULL;
            } else if (mode == DECA_MODE_HALF) {
                lbl_1_bss_118->mode = DECA_MODE_HALF;
            } else if (mode == -1) {
                if (fn_1_66A0() != 0) {
                    continue;
                }
                HuAudSStreamFadeOut(lbl_1_data_B0C[0], 1000);
                lbl_1_data_B0C[0] = -1;
                fn_1_5A7C(0, 60);
                omOvlReturnEx(1, 1);
                HuPrcEnd();
                while (TRUE) {
                    HuPrcVSleep();
                }
            }
            break;
        }
        fn_1_6770();
        fn_1_57C8();
        fn_1_3840();
        fn_1_2320();
    } else if (omovlevtno == 1) {
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            MgModeInt[i] = fn_1_9E18(lbl_1_bss_118->mgOrder[MgModePlayNum], i);
            fn_1_A24C(lbl_1_bss_118->mgOrder[MgModePlayNum], i);
        }
        fn_1_9C30(lbl_1_bss_20, lbl_1_bss_18);
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            OSReport("mgplyNo:%d mgrankNo:%d mgwork:%d\n", lbl_1_bss_20[i], lbl_1_bss_18[i], MgModeInt[i]);
        }
        lbl_1_data_B0C[0] = HuAudSStreamPlay(0x29);
        fn_1_5A08(0, 60);
        fn_1_3AAC();
        fn_1_68B4();
        fn_1_A850();
        HuAudFXPlay(0x3D6);
        fn_1_9400();
        HuPrcSleep(120);
        if (!fn_1_B338()) {
            HuAudFXPlay(0x3D6);
            fn_1_95B0(1);
            HuPrcSleep(60);
            fn_1_B398();
            while (TRUE) {
                if (fn_1_B3F0()) {
                    break;
                }
                HuPrcVSleep();
            }
            HuPrcSleep(30);
            fn_1_95B0(0);
            fn_1_B46C();
            HuPrcSleep(30);
            fn_1_B414();
            while (TRUE) {
                if (fn_1_B3F0()) {
                    break;
                }
                HuPrcVSleep();
            }
            HuPrcSleep(50);
        }
        if ((lbl_1_bss_118->mode == DECA_MODE_FULL && MgModePlayNum == DECA_MG_MAX - 1)
            || (lbl_1_bss_118->mode == DECA_MODE_HALF && MgModePlayNum == DECA_MG_MAX / 2 - 1)) {
            /* Last round: ceremony, then play again or leave. */
            fn_1_661C(0);
            fn_1_1C6C();
            fn_1_AC30();
            fn_1_1E24();
            if (lbl_1_bss_118->mode == DECA_MODE_HALF) {
                fn_1_6D74();
            }
            fn_1_4BC0(0, 8.0f, HU3D_MOTATTR_LOOP);
            if (fn_1_6D04() == 0) {
                HuAudSStreamFadeOut(lbl_1_data_B0C[1], 1000);
                lbl_1_data_B0C[1] = -1;
                fn_1_5A7C(0, 60);
                if (lbl_1_bss_118->mode != DECA_MODE_HALF) {
                    fn_1_A3BC();
                }
                omOvlHisChg(0, DECA_OVL_SELF, 0, his->stat);
                omOvlReturnEx(0, 1);
                HuPrcEnd();
                while (TRUE) {
                    HuPrcVSleep();
                }
            }
            fn_1_4BC0(7, 8.0f, HU3D_MOTATTR_LOOP);
            HuPrcSleep(30);
            HuAudSStreamFadeOut(lbl_1_data_B0C[1], 1000);
            lbl_1_data_B0C[1] = -1;
            fn_1_5A7C(0, 60);
            if (lbl_1_bss_118->mode != DECA_MODE_HALF) {
                fn_1_A3BC();
            }
            omOvlHisChg(0, DECA_OVL_SELF, 0, his->stat);
            omOvlReturnEx(1, 1);
            HuPrcEnd();
            while (TRUE) {
                HuPrcVSleep();
            }
        }
        fn_1_1C6C();
        fn_1_AC30();
        fn_1_7334();
        fn_1_68EC();
        fn_1_57C8();
        fn_1_3D24();
        MgModePlayNum++;
        fn_1_2320();
    }
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Shows "press A" and waits for A of any human player. */
void fn_1_1C6C(void)
{
    s32 i;

    fn_1_56A8(0);
    while (TRUE) {
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            if (lbl_1_bss_118->humanF[i] && (HuPadBtnDown[i] & PAD_BUTTON_A)) {
                HuAudFXPlay(0x27);
                fn_1_5724();
                return;
            }
        }
        HuPrcVSleep();
    }
}

/* Plays the rank up and rank down motions; returns the last player whose rank changed, or -1. Unused. */
s32 fn_1_1D04(void)
{
    s32 i;
    DECA_BOARD *board;
    s32 no = -1;

    board = lbl_1_bss_140->data;
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        OSReport("IDX:%d\tOld:%d\tNow:%d\n", i, board[i].rankPrev, board[i].rank);
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (board[i].rankPrev > board[i].rank) {
            fn_1_4ACC(i, 5, 8.0f, 0);
            no = i;
        } else if (board[i].rankPrev < board[i].rank) {
            fn_1_4ACC(i, 6, 8.0f, 0);
            no = i;
        }
    }
    return no;
}

/* Ceremony: announces the winning score and the winners, plays win and lose motions and shows the
 * winner banner, then brings the board back. */
void fn_1_1E24(void)
{
    s16 playerNo[DECA_PLAYER_MAX];
    s16 rank[DECA_PLAYER_MAX];
    s16 winner[DECA_PLAYER_MAX]; /* charNo of the winners, -1 ends the list */
    s16 i;
    s16 num;
    GMESID gmesId;

    fn_1_9A4C(playerNo, rank);
    fn_1_6924(MgModeScore[playerNo[0]]);
    HuAudSStreamFadeOut(lbl_1_data_B0C[0], 1000);
    lbl_1_data_B0C[0] = -1;
    lbl_1_data_B0C[1] = HuAudSStreamPlay(0x30);
    if (rank[0] == 0 && rank[1] != 0 && rank[2] != 0 && rank[3] != 0) {
        fn_1_6984(lbl_1_bss_100[playerNo[0]]);
    } else if (rank[0] == 0 && rank[1] == 0 && rank[2] != 0 && rank[3] != 0) {
        fn_1_69E0(lbl_1_bss_100[playerNo[0]], lbl_1_bss_100[playerNo[1]]);
    } else if (rank[0] == 0 && rank[1] == 0 && rank[2] == 0 && rank[3] != 0) {
        fn_1_6A60(lbl_1_bss_100[playerNo[0]], lbl_1_bss_100[playerNo[1]], lbl_1_bss_100[playerNo[2]]);
    } else if (rank[0] == 0 && rank[1] == 0 && rank[2] == 0 && rank[3] == 0) {
        fn_1_6B04();
    }
    fn_1_4BC0(8, 8.0f, HU3D_MOTATTR_LOOP);
    if (lbl_1_bss_118->mode == DECA_MODE_FULL) {
        fn_1_5C58(lbl_1_data_ADE);
        while (TRUE) {
            if (Hu3DMotionEndCheck(lbl_1_data_ADE)) {
                break;
            }
            HuPrcVSleep();
        }
        HuAudFXPlay(0x3DE);
        Hu3DModelAttrReset(lbl_1_bss_30, 1);
        fn_1_5CD4(lbl_1_bss_30, 0.0f);
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        winner[i] = -1;
    }
    for (i = 0, num = 0; i < DECA_PLAYER_MAX; i++) {
        if (rank[i] == 0) {
            omVibrate(playerNo[i], 60, 20, 0);
            fn_1_4ACC(playerNo[i], 5, 8.0f, 0);
            winner[num] = lbl_1_bss_100[playerNo[i]];
            num++;
        } else {
            fn_1_4ACC(playerNo[i], 6, 8.0f, 0);
        }
    }
    gmesId = GMesCreate(GMES_MES_MG_WINNER, 3, winner[0], winner[1], winner[2], winner[3], -1, -1, -1, -1);
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        OSReport("P%d:%d\n", i, winner[i]);
    }
    HuPrcSleep(180);
    GMesKill(gmesId);
    fn_1_AA38();
    fn_1_545C();
    fn_1_5818();
}

/* Process: moves the confetti. Never started. */
void fn_1_2264(void)
{
    while (TRUE) {
        fn_1_B650();
        HuPrcVSleep();
    }
}

/* Process: drops confetti over the winners every 30 frames. Never started. */
void fn_1_227C(void)
{
    HuVecF pos;
    s16 playerNo[DECA_PLAYER_MAX];
    s16 rank[DECA_PLAYER_MAX];
    s16 i;

    fn_1_9A4C(playerNo, rank);
    while (TRUE) {
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            if (rank[i] == 0) {
                Hu3DModelPosGet(lbl_1_bss_108[i], &pos);
                fn_1_B8D4(pos.y);
                pos.y += 1000.0f;
                fn_1_B8E4(&pos, 5);
            }
        }
        HuPrcSleep(30);
    }
}

/* Announces the round, shows the sign and the record of its event and asks how to go on. */
void fn_1_2320(void)
{
    s32 i;
    HU3D_MODELID mdlId;
    s32 choice;
    f32 maxTime;

    fn_1_67A8(MgModePlayNum + 1);
    fn_1_57C8();
    mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_A3C[lbl_1_bss_118->mgOrder[MgModePlayNum]], HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelScaleSet(mdlId, 0.8f, 0.8f, 0.8f);
    Hu3DModelLayerSet(mdlId, 2);
    Hu3DModelPosSetV(mdlId, &lbl_1_data_A64[MgModePlayNum]);
    maxTime = Hu3DMotionShapeMaxTimeGet(mdlId);
    HuAudFXPlay(0x3CD);
    fn_1_680C(lbl_1_bss_118->mgOrder[MgModePlayNum]);
    while (TRUE) {
        if (maxTime <= Hu3DMotionShapeTimeGet(mdlId)) {
            break;
        }
        HuPrcVSleep();
    }
    while (TRUE) {
        choice = fn_1_6874();
        if (choice == 0) {
            for (i = 0; i < DECA_PLAYER_MAX; i++) {
                fn_1_4ACC(i, 7, 8.0f, 0);
                CharFXPlay(lbl_1_bss_100[i], 0x20F);
            }
            while (TRUE) {
                if (Hu3DMotionEndCheck(lbl_1_bss_108[0])) {
                    break;
                }
                HuPrcVSleep();
            }
            fn_1_25C8(0);
        } else if (choice == 1 || choice == -1) {
            if (fn_1_66A0() != 0) {
                continue;
            }
            HuAudSStreamFadeOut(lbl_1_data_B0C[0], 1000);
            lbl_1_data_B0C[0] = -1;
            fn_1_5A7C(0, 60);
            omOvlReturnEx(1, 1);
            HuPrcEnd();
            while (TRUE) {
                HuPrcVSleep();
            }
        } else if (choice == 2) {
            for (i = 0; i < DECA_PLAYER_MAX; i++) {
                fn_1_4ACC(i, 7, 8.0f, 0);
            }
            while (TRUE) {
                if (Hu3DMotionEndCheck(lbl_1_bss_108[0])) {
                    break;
                }
                HuPrcVSleep();
            }
            fn_1_25C8(1);
        }
        break;
    }
}

/* Starts the round's minigame through instdll. The history entry gets event 1, so this overlay
 * resumes with the result. */
void fn_1_25C8(s32 instDispF)
{
    OMOVLHIS *his = omOvlHisGet(0);
    s32 mgNo = lbl_1_data_104[lbl_1_bss_118->mgOrder[MgModePlayNum]].mgNo + 701;

    GWMgUnlockSet(mgNo);
    GwSystem.mgNo = mgNo - 701;
    GWMgInstDispSet(instDispF);
    omOvlHisChg(0, his->ovl, 1, his->stat);
    HuAudSStreamFadeOut(lbl_1_data_B0C[0], 1000);
    lbl_1_data_B0C[0] = -1;
    fn_1_5A7C(0, 60);
    omOvlCallEx(DECA_OVL_INST, 1, 0, 0);
}

/* Mode menu: both sprites slide in from the left as one, part, and wait for fn_1_3344. Then they close
 * again behind the chosen one and leave to the right, or to the left when cancelled.
 * Returns DECA_MODE_*, or -1 when cancelled. */
s32 fn_1_26D0(void)
{
    s32 unused1[2] = { 10, 5 };
    s32 unused2[2] = { 2, 1 };
    u32 dataNum[2] = { DECA_DATA(0x21), DECA_DATA(0x22) };
    s32 i;
    u32 angle; /* degrees; unsigned, so each step loses its fraction */
    u32 offset;
    u32 range;

    for (i = 0; i < 2; i++) {
        if (i == 0) {
            lbl_1_bss_2A[i] = espEntry(dataNum[i], 255, 0);
        } else {
            lbl_1_bss_2A[i] = espEntry(dataNum[i], 256, 0);
        }
        espPosSet(lbl_1_bss_2A[i], -160.0f, 150.0f);
        espScaleSet(lbl_1_bss_2A[i], lbl_1_data_AE4[i], lbl_1_data_AE4[i]);
    }
    lbl_1_bss_28 = DECA_MODE_FULL;

    range = 448;
    angle = 0;
    while (TRUE) {
        offset = range * sin(M_PI * angle / 180.0);
        for (i = 0; i < 2; i++) {
            /* unsigned: below 160 this wraps to a huge x, still off screen */
            espPosSet(lbl_1_bss_2A[i], offset - 160, 150.0f);
        }
        angle += 2.25f;
        if (angle >= 90.0f) {
            break;
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        espPosSet(lbl_1_bss_2A[i], 288.0f, 150.0f);
    }

    range = 70;
    angle = 0;
    while (TRUE) {
        offset = range * sin(M_PI * angle / 180.0);
        espPosSet(lbl_1_bss_2A[0], 288.0f - offset, 150.0f);
        espPosSet(lbl_1_bss_2A[1], 288.0f + offset, 150.0f);
        angle += 4.5f;
        if (angle >= 90.0f) {
            break;
        }
        HuPrcVSleep();
    }
    espPosSet(lbl_1_bss_2A[0], 288.0f - range, 150.0f);
    espPosSet(lbl_1_bss_2A[1], 288.0f + range, 150.0f);

    fn_1_56A8(1);
    if (fn_1_3344() == -1) {
        fn_1_5724();
        espPriSet(lbl_1_bss_2A[lbl_1_bss_28], 255);
        range = 70;
        angle = 0;
        while (TRUE) {
            offset = range * sin(M_PI * angle / 180.0);
            espPosSet(lbl_1_bss_2A[0], 218.0f + offset, 150.0f);
            espPosSet(lbl_1_bss_2A[1], 358.0f - offset, 150.0f);
            angle += 4.5f;
            if (angle >= 90.0f) {
                break;
            }
            HuPrcVSleep();
        }
        espPosSet(lbl_1_bss_2A[0], 288.0f, 150.0f);
        espPosSet(lbl_1_bss_2A[1], 288.0f, 150.0f);
        range = 448;
        angle = 0;
        while (TRUE) {
            offset = range * sin(M_PI * angle / 180.0);
            for (i = 0; i < 2; i++) {
                espPosSet(lbl_1_bss_2A[i], 288.0f - offset, 150.0f);
            }
            angle += 2.25f;
            if (angle >= 90.0f) {
                break;
            }
            HuPrcVSleep();
        }
        for (i = 0; i < 2; i++) {
            espKill(lbl_1_bss_2A[i]);
        }
        return -1;
    }

    fn_1_5724();
    espPriSet(lbl_1_bss_2A[lbl_1_bss_28], 255);
    range = 70;
    angle = 0;
    while (TRUE) {
        offset = range * sin(M_PI * angle / 180.0);
        espPosSet(lbl_1_bss_2A[0], 218.0f + offset, 150.0f);
        espPosSet(lbl_1_bss_2A[1], 358.0f - offset, 150.0f);
        angle += 4.5f;
        if (angle >= 90.0f) {
            break;
        }
        HuPrcVSleep();
    }
    espPosSet(lbl_1_bss_2A[0], 288.0f, 150.0f);
    espPosSet(lbl_1_bss_2A[1], 288.0f, 150.0f);
    range = 448;
    angle = 0;
    while (TRUE) {
        offset = range * sin(M_PI * angle / 180.0);
        for (i = 0; i < 2; i++) {
            espPosSet(lbl_1_bss_2A[i], 288.0f + offset, 150.0f);
        }
        angle += 2.25f;
        if (angle >= 90.0f) {
            break;
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        espKill(lbl_1_bss_2A[i]);
    }
    return lbl_1_bss_28;
}

/* Input of the mode menu, pad 0 only: 0 when a mode (lbl_1_bss_28) is chosen, -1 when cancelled. */
s32 fn_1_3344(void)
{
    fn_1_6718();
    while (TRUE) {
        HuPrcVSleep();
        if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            HuAudFXPlay(0x25);
            lbl_1_bss_28--;
            if (lbl_1_bss_28 < DECA_MODE_FULL) {
                lbl_1_bss_28 = DECA_MODE_HALF;
            }
            if (lbl_1_bss_28 == DECA_MODE_FULL) {
                fn_1_6718();
                fn_1_3518(lbl_1_bss_28);
            } else {
                fn_1_6744();
                fn_1_3518(lbl_1_bss_28);
            }
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            HuAudFXPlay(0x25);
            lbl_1_bss_28++;
            if (lbl_1_bss_28 > DECA_MODE_HALF) {
                lbl_1_bss_28 = DECA_MODE_FULL;
            }
            if (lbl_1_bss_28 == DECA_MODE_FULL) {
                fn_1_6718();
                fn_1_3518(lbl_1_bss_28);
            } else {
                fn_1_6744();
                fn_1_3518(lbl_1_bss_28);
            }
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_A) {
            HuAudFXPlay(0x27);
            return 0;
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_B) {
            HuAudFXPlay(0x28);
            return -1;
        }
    }
}

/* Grows the sprite of the chosen mode and shrinks the other one, over 10 frames. */
void fn_1_3518(s32 mode)
{
    f32 step[2];
    f32 scale[2];
    s32 i;

    if (mode == DECA_MODE_FULL) {
        scale[0] = 0.5f;
        scale[1] = 0.75f;
        step[0] = 0.025f;
        step[1] = -0.025f;
    } else {
        scale[0] = 0.75f;
        scale[1] = 0.5f;
        step[0] = -0.025f;
        step[1] = 0.025f;
    }
    for (i = 0; i < 10; i++) {
        espScaleSet(lbl_1_bss_2A[0], scale[0], scale[0]);
        espScaleSet(lbl_1_bss_2A[1], scale[1], scale[1]);
        scale[0] += step[0];
        scale[1] += step[1];
        HuPrcVSleep();
    }
    if (mode == DECA_MODE_FULL) {
        espScaleSet(lbl_1_bss_2A[0], 0.75f, 0.75f);
        espScaleSet(lbl_1_bss_2A[1], 0.5f, 0.5f);
    } else {
        espScaleSet(lbl_1_bss_2A[0], 0.5f, 0.5f);
        espScaleSet(lbl_1_bss_2A[1], 0.75f, 0.75f);
    }
}

/* Opening scene: the actors walk in along the opening model, which is killed at the end. */
void fn_1_36E8(void)
{
    fn_1_437C(0);
    fn_1_5BDC(lbl_1_bss_8);
    fn_1_5C58(lbl_1_data_ADC);
    fn_1_5C58(lbl_1_data_ADE);
    Hu3DCameraMotionStart(lbl_1_data_ADE, 1);
    lbl_1_bss_14 = HuAudFXPlay(0x3D9);
    fn_1_5A08(0, 60);
    while (TRUE) {
        if (Hu3DMotionEndCheck(lbl_1_data_ADC)) {
            break;
        }
        fn_1_5CD4(lbl_1_bss_8, 0.0f);
        HuPrcVSleep();
    }
    fn_1_5CD4(lbl_1_data_ADC, 2.0f + Hu3DMotionMaxTimeGet(lbl_1_data_ADC));
    HuPrcVSleep();
    Hu3DModelKill(lbl_1_data_ADC);
    lbl_1_data_ADC = -1;
    Hu3DModelKill(lbl_1_data_ADE);
    lbl_1_data_ADE = -1;
    Hu3DMotionKill(lbl_1_bss_32);
    fn_1_4468(0);
    HuPrcSleep(8);
}

/* Loads the flight model and camera and moves everybody to the first stop, then kills the
 * camera model again (lbl_1_data_ADE = 0, not -1). */
void fn_1_3840(void)
{
    s32 i;

    lbl_1_bss_32 = Hu3DMotionCreate(HuDataSelHeapReadNum(DECA_DATA(0x1D), HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_data_ADE = Hu3DModelCameraCreate(lbl_1_bss_32, 1);
    fn_1_5BDC(lbl_1_data_ADE);
    Hu3DCameraMotionStart(lbl_1_data_ADE, 1);
    lbl_1_data_AE0 = 0;
    lbl_1_data_ADC = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0x1F), HU_MEMNUM_OVL, HEAP_DATA));
    fn_1_5BDC(lbl_1_data_ADC);
    HuPrcVSleep();
    fn_1_5C58(lbl_1_data_ADC);
    fn_1_437C(1);
    HuPrcChildCreate(fn_1_938, 10, 0x3000, 0, lbl_1_bss_114);
    while (TRUE) {
        if (118.0f == Hu3DMotionTimeGet(lbl_1_data_ADC)) {
            break;
        }
        HuPrcVSleep();
    }
    for (i = 0; i < DECA_ACTOR_MAX; i++) {
        if (i != 4) {
            fn_1_4ACC(i, 0, 8.0f, HU3D_MOTATTR_LOOP);
        } else {
            fn_1_4BC0(0, 8.0f, HU3D_MOTATTR_LOOP);
        }
    }
    fn_1_5BDC(lbl_1_data_ADE);
    fn_1_5CD4(lbl_1_data_ADE, 119.0f);
    Hu3DModelKill(lbl_1_data_ADC);
    lbl_1_data_ADC = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0x1F), HU_MEMNUM_OVL, HEAP_DATA));
    fn_1_5BDC(lbl_1_data_ADC);
    fn_1_5CD4(lbl_1_data_ADC, 119.0f);
    HuPrcVSleep();
    fn_1_4468(1);
    HuPrcSleep(8);
    Hu3DModelKill(lbl_1_data_ADE);
    lbl_1_data_ADE = 0;
    Hu3DMotionKill(lbl_1_bss_32);
    HuPrcVSleep();
}

/* After a minigame: everybody runs to the result platform of the round. */
void fn_1_3AAC(void)
{
    s32 i;

    fn_1_437C(1);
    fn_1_5C58(lbl_1_data_ADE);
    fn_1_5C58(lbl_1_data_ADC);
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        fn_1_4ACC(i, 2, 8.0f, HU3D_MOTATTR_LOOP);
    }
    fn_1_4BC0(3, 8.0f, HU3D_MOTATTR_LOOP);
    while (TRUE) {
        if (lbl_1_data_9EC[MgModePlayNum] - 1.0f - 1.0f == Hu3DMotionTimeGet(lbl_1_data_ADC)) {
            break;
        }
        HuPrcVSleep();
    }
    fn_1_5BDC(lbl_1_data_ADE);
    fn_1_5BDC(lbl_1_data_ADC);
    fn_1_5CD4(lbl_1_data_ADE, lbl_1_data_9EC[MgModePlayNum] - 1.0f);
    fn_1_5CD4(lbl_1_data_ADC, lbl_1_data_9EC[MgModePlayNum] - 1.0f);
    HuPrcVSleep();
    fn_1_4468(1);
    for (i = 0; i < DECA_ACTOR_MAX; i++) {
        if (i != 4) {
            fn_1_4ACC(i, 0, 8.0f, HU3D_MOTATTR_LOOP);
        } else {
            fn_1_4BC0(0, 8.0f, HU3D_MOTATTR_LOOP);
        }
    }
    HuPrcSleep(8);
}

/* Runs on from the result platform to the next minigame. */
void fn_1_3D24(void)
{
    s32 i;
    f32 time;

    for (i = 0; i < DECA_ACTOR_MAX; i++) {
        if (i != 4) {
            fn_1_4ACC(i, 0, 8.0f, HU3D_MOTATTR_LOOP);
        } else {
            fn_1_4BC0(0, 8.0f, HU3D_MOTATTR_LOOP);
        }
    }
    HuPrcSleep(8);
    fn_1_437C(1);
    fn_1_5C58(lbl_1_data_ADE);
    fn_1_5C58(lbl_1_data_ADC);
    time = fn_1_5D50(lbl_1_data_ADC);
    if (time >= 0.0f && time <= 1419.0f) {
        fn_1_5C58(lbl_1_bss_8);
    } else if (time >= 1420.0f && time <= 2019.0f) {
        fn_1_5C58(lbl_1_bss_A);
    } else if (time >= 2020.0f && time <= 4509.0f) {
        fn_1_5C58(lbl_1_bss_C);
    }
    while (TRUE) {
        if (lbl_1_data_A14[MgModePlayNum] - 1.0f - 1.0f == Hu3DMotionTimeGet(lbl_1_data_ADC)) {
            break;
        }
        HuPrcVSleep();
    }
    for (i = 0; i < DECA_ACTOR_MAX; i++) {
        if (i != 4) {
            fn_1_4ACC(i, 0, 8.0f, HU3D_MOTATTR_LOOP);
        } else {
            fn_1_4BC0(0, 8.0f, HU3D_MOTATTR_LOOP);
        }
    }
    fn_1_5BDC(lbl_1_data_ADE);
    fn_1_5BDC(lbl_1_data_ADC);
    fn_1_5CD4(lbl_1_data_ADE, lbl_1_data_A14[MgModePlayNum] - 1.0f);
    fn_1_5CD4(lbl_1_data_ADC, lbl_1_data_A14[MgModePlayNum] - 1.0f);
    HuPrcVSleep();
    fn_1_4468(1);
    HuPrcSleep(8);
}

/* Puts the actors on their hooks in the opening model. */
void fn_1_409C(void)
{
    Mtx mtx;
    HuVecF pos;
    HuVecF rot;
    s32 i;

    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        Hu3DModelObjMtxGet(lbl_1_data_ADC, lbl_1_data_2C[i], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        Hu3DModelPosSet(lbl_1_bss_108[i], pos.x, pos.y, pos.z);
        Hu3DModelRotSet(lbl_1_bss_108[i], rot.x, rot.y, rot.z);
        lbl_1_bss_80[i] = pos;
        lbl_1_bss_70[i] = 0.0f;
    }
    Hu3DModelObjMtxGet(lbl_1_data_ADC, lbl_1_data_2C[4], mtx);
    Hu3DMtxTransGet(mtx, &pos);
    Hu3DMtxRotGet(mtx, &rot);
    Hu3DModelPosSet(lbl_1_bss_5A, pos.x, pos.y, pos.z);
    Hu3DModelRotSet(lbl_1_bss_5A, rot.x, rot.y, rot.z);
    lbl_1_bss_3C = pos;
    lbl_1_bss_38 = 0.0f;
}

/* Puts the actors on their hooks in the flight model. */
void fn_1_424C(void)
{
    Mtx mtx;
    HuVecF pos;
    HuVecF rot;
    s32 i;

    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        Hu3DModelObjMtxGet(lbl_1_data_ADC, lbl_1_data_68[i], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        Hu3DModelPosSet(lbl_1_bss_108[i], pos.x, pos.y, pos.z);
        Hu3DModelRotSet(lbl_1_bss_108[i], rot.x, rot.y, rot.z);
    }
    Hu3DModelObjMtxGet(lbl_1_data_ADC, lbl_1_data_68[4], mtx);
    Hu3DMtxTransGet(mtx, &pos);
    Hu3DMtxRotGet(mtx, &rot);
    Hu3DModelPosSet(lbl_1_bss_5A, pos.x, pos.y, pos.z);
    Hu3DModelRotSet(lbl_1_bss_5A, rot.x, rot.y, rot.z);
}

/* Starts the actor processes: the players, and the guide too in the flight. */
void fn_1_437C(s32 flightF)
{
    HUPROCESS *process = NULL;
    s32 i;

    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        process = HuPrcChildCreate(fn_1_44D8, 0xFFFF, 0x4000, 0, lbl_1_bss_114);
        lbl_1_bss_5C[i] = process;
        process->property = (void *)((i << 16) | (flightF & 0xFFFF));
    }
    if (flightF == 1) {
        process = HuPrcChildCreate(fn_1_44D8, 0xFFFF, 0x4000, 0, lbl_1_bss_114);
        lbl_1_bss_5C[4] = process;
        process->property = (void *)((4 << 16) | (flightF & 0xFFFF));
    }
}

/* Stops the actor processes of fn_1_437C. */
void fn_1_4468(s32 flightF)
{
    s32 i;

    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        HuPrcKill(lbl_1_bss_5C[i]);
    }
    if (flightF == 1) {
        HuPrcKill(lbl_1_bss_5C[4]);
    }
}

/* Process: one actor. Follows its hook object and changes its motion by the key table. */
void fn_1_44D8(void)
{
    Mtx mtx;
    HuVecF dir;
    HuVecF pos;
    HuVecF rot;
    s32 actorNo;
    DECA_MOTKEY *key;
    s32 i;
    s32 time;
    HUPROCESS *process = HuPrcCurrentGet();
    u32 property = (u32)process->property;
    s32 flightF;
    s32 unused;
    f32 offsetY;

    actorNo = property >> 16;
    flightF = property & 0xFFFF;
    offsetY = 0.0f;
    if (flightF == 0) {
        if (actorNo == 0) {
            key = lbl_1_data_154;
        } else if (actorNo == 1) {
            key = lbl_1_data_184;
        } else if (actorNo == 2) {
            key = lbl_1_data_1B4;
        } else if (actorNo == 3) {
            key = lbl_1_data_1DC;
        }
    } else {
        if (actorNo == 0) {
            key = lbl_1_data_20C;
        } else if (actorNo == 1) {
            key = lbl_1_data_3A4;
        } else if (actorNo == 2) {
            key = lbl_1_data_53C;
        } else if (actorNo == 3) {
            key = lbl_1_data_6C4;
        } else if (actorNo == 4) {
            key = lbl_1_data_824;
        }
    }
    while (TRUE) {
        if (lbl_1_data_ADC != 0) {
            time = Hu3DMotionTimeGet(lbl_1_data_ADC);
        }
        i = 0;
        while (TRUE) {
            if (key[i].frame == -1) {
                break;
            }
            if (key[i + 1].frame == -1) {
                fn_1_4A20(actorNo, key[i].motNo);
                break;
            }
            if (key[i].frame - 1 <= time && key[i + 1].frame > time) {
                if (time == 3510) {
                    unused = 0;
                }
                fn_1_4A20(actorNo, key[i].motNo);
                break;
            }
            i++;
        }
        if (lbl_1_data_ADC != 0) {
            if (flightF == 0) {
                Hu3DModelObjMtxGet(lbl_1_data_ADC, lbl_1_data_2C[actorNo], mtx);
            } else {
                Hu3DModelObjMtxGet(lbl_1_data_ADC, lbl_1_data_68[actorNo], mtx);
            }
            Hu3DMtxTransGet(mtx, &pos);
            Hu3DMtxRotGet(mtx, &rot);
            if (time >= 3879 && time <= 3935) {
                offsetY = 30.0f;
            } else if (time >= 3940 && time <= 3999) {
                offsetY = -15.0f;
            } else {
                offsetY = 0.0f;
            }
            /* The original takes pos.x, not pos.z, for dir.z, and needs all three coordinates to change. */
            if (actorNo != 4) {
                Hu3DModelPosSet(lbl_1_bss_108[actorNo], pos.x, pos.y + offsetY, pos.z);
                Hu3DModelRotSet(lbl_1_bss_108[actorNo], rot.x, rot.y, rot.z);
                if (pos.x != lbl_1_bss_80[actorNo].x && pos.y != lbl_1_bss_80[actorNo].y && pos.z != lbl_1_bss_80[actorNo].z) {
                    dir.x = lbl_1_bss_80[actorNo].x - pos.x;
                    dir.y = 0.0f;
                    dir.z = lbl_1_bss_80[actorNo].z - pos.x;
                    PSVECNormalize(&dir, &dir);
                    lbl_1_bss_70[actorNo] = 180.0 * (atan2(dir.x, dir.z) / M_PI);
                    lbl_1_bss_80[actorNo] = pos;
                }
            } else {
                Hu3DModelPosSet(lbl_1_bss_5A, pos.x, pos.y, pos.z);
                Hu3DModelRotSet(lbl_1_bss_5A, rot.x, rot.y, rot.z);
                if (pos.x != lbl_1_bss_3C.x && pos.y != lbl_1_bss_3C.y && pos.z != lbl_1_bss_3C.z) {
                    dir.x = lbl_1_bss_3C.x - pos.x;
                    dir.y = 0.0f;
                    dir.z = lbl_1_bss_3C.z - pos.x;
                    PSVECNormalize(&dir, &dir);
                    lbl_1_bss_38 = 180.0 * (atan2(dir.x, dir.z) / M_PI);
                    lbl_1_bss_3C = pos;
                }
            }
        }
        HuPrcVSleep();
    }
}

/* Changes the motion of an actor (4 is the guide). Player motion 3 and guide motion 4 play once. */
void fn_1_4A20(s32 actorNo, s32 motNo)
{
    u32 attr;

    if (actorNo != 4) {
        if (motNo == 3) {
            attr = 0;
        } else {
            attr = HU3D_MOTATTR_LOOP;
        }
        fn_1_4ACC(actorNo, motNo, 8.0f, attr);
    } else {
        if (motNo == 4) {
            attr = 0;
        } else {
            attr = HU3D_MOTATTR_LOOP;
        }
        fn_1_4BC0(motNo, 8.0f, attr);
    }
}

/* Blends a player to a motion unless it already plays or a blend is running. */
void fn_1_4ACC(s32 playerNo, s32 motNo, f32 shiftTime, u32 attr)
{
    HU3D_MOTIONID motId = Hu3DMotionIDGet(lbl_1_bss_108[playerNo]);

    if (Hu3DMotionShiftIDGet(lbl_1_bss_108[playerNo]) == -1 && motId != lbl_1_bss_B0[playerNo][motNo]) {
        CharMotionShiftSet(lbl_1_bss_100[playerNo], lbl_1_bss_B0[playerNo][motNo], 0.0f, shiftTime, attr);
    }
}

/* Blends the guide to a motion unless it already plays. */
void fn_1_4BC0(s32 motNo, f32 shiftTime, u32 attr)
{
    HU3D_MOTIONID motId = Hu3DMotionIDGet(lbl_1_bss_5A);

    if (motId != lbl_1_bss_48[motNo]) {
        Hu3DMotionShiftSet(lbl_1_bss_5A, lbl_1_bss_48[motNo], 0.0f, shiftTime, attr);
    }
}

/* Turns every actor from its walking direction to the given angle in 30 frames in motion 1 (guide 2),
 * then goes back to the idle motion. Unused. */
void fn_1_4C64(f32 rot1, f32 rot2, f32 rot3, f32 rot4, f32 rotGuide)
{
    HuVecF rot[DECA_ACTOR_MAX];
    f32 step[DECA_ACTOR_MAX];
    f32 target[DECA_ACTOR_MAX];
    s32 i;
    s32 j;

    target[0] = rot1;
    target[1] = rot2;
    target[2] = rot3;
    target[3] = rot4;
    target[4] = rotGuide;
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        rot[i].y = lbl_1_bss_70[i];
        rot[i].x = rot[i].z = 0.0f;
        step[i] = fn_1_515C(rot[i].y, target[i], 30);
        if (0.0f != step[i]) {
            fn_1_4ACC(i, 1, 8.0f, HU3D_MOTATTR_LOOP);
        }
        OSReport("Player%d X:%f Y:%f Z:%f\n", i, rot[i].x, rot[i].y, rot[i].z);
    }
    rot[4].y = lbl_1_bss_38;
    rot[4].x = rot[4].z = 0.0f;
    step[4] = fn_1_515C(rot[4].y, target[4], 30);
    if (0.0f != step[4]) {
        fn_1_4BC0(2, 8.0f, HU3D_MOTATTR_LOOP);
    }
    OSReport("GC    4 X:%f Y:%f Z:%f\n", rot[4].x, rot[4].y, rot[4].z);
    for (i = 0; i < 30; i++) {
        for (j = 0; j < DECA_PLAYER_MAX; j++) {
            rot[j].y += step[j];
            Hu3DModelRotSetV(lbl_1_bss_108[j], &rot[j]);
        }
        rot[4].y += step[4];
        Hu3DModelRotSetV(lbl_1_bss_5A, &rot[4]);
        HuPrcVSleep();
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        rot[i].y = target[i];
        Hu3DModelRotSetV(lbl_1_bss_108[i], &rot[i]);
        fn_1_4ACC(i, 0, 8.0f, HU3D_MOTATTR_LOOP);
    }
    rot[4].y = target[4];
    Hu3DModelRotSetV(lbl_1_bss_5A, &rot[4]);
    fn_1_4BC0(0, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcVSleep();
}

/* Step per frame to turn from start to end the short way in time frames, 0 to 360 (a turn backwards
 * is a step just below 360). */
f32 fn_1_515C(f32 start, f32 end, s32 time)
{
    f32 diff;
    f32 step;

    diff = fmod(end - start, 360.0);
    if (0.0f > diff) {
        diff += 360.0f;
    }
    if (180.0f < diff) {
        diff -= 360.0f;
    }
    step = diff / time;
    if (0.0f > step) {
        step += 360.0f;
    }
    return step;
}
