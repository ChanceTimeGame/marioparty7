
/* bdresultdll: end-of-game board result screen (Boardresult / "Bdr"): player rank summary, bonus
 * star announcements, fireworks and the winner pose. Function names are still fn_1_ADDR. The REL
 * has four C units: main.c (.text 0xA0..0x16BE4), sub.c, effect.c and host.c. */

#include "math.h"
#include "REL/bdresultdll.h"

/* Data (.data) */
u32 lbl_1_data_0[4] = { 0x40000, 0x40001, 0x40002, 0x40003 };
u32 lbl_1_data_10[12] = { 0x10000, 0x10001, 0x10002, 0x10003, 0x10004, 0x10005, 0x10006, 0x10007, 0x10008, 0x10009, 0x1000A, 0x1000B };
Vec lbl_1_data_40[10] = { { -225.0f, 0.0f, 0.0f }, { -50.0f, 0.0f, 0.0f }, { 125.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f }, { -100.0f, 0.0f, 0.0f }, { 100.0f, 0.0f, 0.0f }, { -200.0f, 0.0f, 0.0f }, { -25.0f, 0.0f, 0.0f }, { 150.0f, 0.0f, 0.0f }, { 325.0f, 0.0f, 0.0f } };
u32 lbl_1_data_B8[6] = { 0xB00000, 0xB00001, 0xB00003, 0xB0001D, 0xB0001E, 0xB0000B };
u32 lbl_1_data_D0[3] = { 0xB00000, 0xB0001F, 0x0 };
u32 lbl_1_data_DC[3] = { 0xB00000, 0xB0001F, 0x0 };
u32 lbl_1_data_E8[5] = { 0x30001, 0x30003, 0x30002, 0x30004, 0x30005 };
Vec lbl_1_data_FC = { 0.0f, 100.0f, 100.0f };
Vec lbl_1_data_108 = { 0.0f, 0.0f, 0.0f };
GXColor lbl_1_data_114 = { 0xFF, 0xFF, 0xFF, 0xFF };
Vec lbl_1_data_118 = { -100.0f, 2000.0f, 0.0f };
Vec lbl_1_data_124 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_130 = { 0.0f, 0.0f, 0.0f };
OMCAMERAVIEW lbl_1_data_13C = { { 135.0f, 2015.0f, -2425.0f }, { -11.7799997f, 13.3999996f, 0.0f }, 13640.0f };
OMCAMERAVIEW lbl_1_data_158 = { { 0.0f, -140.0f, -4540.0f }, { -3.79999995f, 0.0f, 0.0f }, 6022.0f };
OMCAMERAVIEW lbl_1_data_174 = { { 0.0f, 2895.0f, -4540.0f }, { 0.310000002f, 0.0f, 0.0f }, 6022.0f };
OMCAMERAVIEW lbl_1_data_190 = { { 0.0f, 3110.0f, -8365.0f }, { 0.310000002f, 0.0f, 0.0f }, 6024.0f };
OMCAMERAVIEW lbl_1_data_1AC = { { 0.0f, 1125.0f, -480.0f }, { 0.389999986f, 0.0f, 0.0f }, 5546.0f };
Vec lbl_1_data_1C8 = { -350.0f, 0.0f, 0.0f };
Vec lbl_1_data_1D4 = { 0.0f, 25.0f, 0.0f };
Vec lbl_1_data_1E0[4] = { { -225.0f, 25.0f, 0.0f }, { -50.0f, 25.0f, 0.0f }, { 125.0f, 25.0f, 0.0f }, { 300.0f, 25.0f, 0.0f } };
Vec lbl_1_data_210[4] = { { -125.0f, 25.0f, 0.0f }, { -75.0f, 100.0f, -100.0f }, { 125.0f, 25.0f, 0.0f }, { 175.0f, 100.0f, -100.0f } };
Vec lbl_1_data_240[8] = { { -225.0f, 25.0f, 0.0f }, { -50.0f, 25.0f, 0.0f }, { 125.0f, 25.0f, 0.0f }, { 300.0f, 25.0f, 0.0f }, { -175.0f, 100.0f, -100.0f }, { 0.0f, 100.0f, -100.0f }, { 175.0f, 100.0f, -100.0f }, { 350.0f, 100.0f, -100.0f } };
f32 lbl_1_data_2A0[9] = { 0.0f, 3000.0f, -3200.0f, -60.0f, 3000.0f, -3200.0f, 60.0f, 3000.0f, -3200.0f };
s16 lbl_1_data_2C4[10] = { 3, 3, 3, 3, 2, 3, 3, 3, 3, 0 };
BDR_SPRITE_INFO lbl_1_data_2D8[26] = {
    { 0, 0, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 0, 1, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 0, 2, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 1, 0, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 1, 1, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 1, 2, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 2, 0, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 2, 1, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 2, 2, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 3, 0, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 3, 1, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 3, 2, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 4, 0, 1, 0, 0, 0, 288.0f, 370.0f, 1.0f, 1.0f, 0.0f },
    { 4, 1, 2, 0, 0, 0, 288.0f, 370.0f, 1.0f, 1.0f, 0.0f },
    { 5, 0, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 5, 1, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 5, 2, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 6, 0, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 6, 1, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 6, 2, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 7, 0, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 7, 1, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 7, 2, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 8, 0, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 8, 1, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
    { 8, 2, 29, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
};
u32 lbl_1_data_618[30] = { 0x3001D, 0x30067, 0x30068, 0x30062, 0x30020, 0x30065, 0x30066, 0x3001F, 0x30021, 0x30024, 0x30025, 0x30026, 0x3002A, 0x3002B, 0x3002C, 0x3002D, 0x3002E, 0x3002F, 0x30030, 0x3003F, 0x30040, 0x30041, 0x30042, 0x30031, 0x30032, 0x30063, 0x30064, 0x30022, 0x30028, 0x3001E };
u32 lbl_1_data_690[6] = { 0x30051, 0x3004D, 0x3004F, 0x30052, 0x30050, 0x3004E };
u32 lbl_1_data_6A8[6] = { 0x30057, 0x30053, 0x30055, 0x30058, 0x30056, 0x30054 };
f32 lbl_1_data_6C0[9] = { -150.0f, 370.0f, 0.0f, 0.0f, 370.0f, 0.0f, 150.0f, 370.0f, 0.0f };
GXColor lbl_1_data_6E4[6] = { { 0xFE, 0x9E, 0x4D, 0x00 }, { 0x7C, 0xD0, 0xE6, 0x00 }, { 0x6A, 0xFF, 0x73, 0x00 }, { 0x91, 0xF7, 0xD1, 0x00 }, { 0xFF, 0x99, 0xCC, 0x00 }, { 0xE6, 0x6C, 0x68, 0x00 } };
s16 lbl_1_data_6FC = -1;
s16 lbl_1_data_6FE = -1;
f32 lbl_1_data_700[4] = { 0.0f, 30.0f, 60.0f, 90.0f };
f32 lbl_1_data_710[6] = { 0.0f, -40.0f, -20.0f, 0.0f, 0.0f, -20.0f };
GXColor lbl_1_data_728[12] = { { 0xE5, 0x1E, 0x46, 0x00 }, { 0x0F, 0x25, 0xED, 0x00 }, { 0x03, 0x7F, 0x3C, 0x00 }, { 0xDF, 0xD5, 0x25, 0x00 }, { 0xDD, 0xA3, 0xA6, 0x00 }, { 0x79, 0xA1, 0xF7, 0x00 }, { 0x5F, 0xC4, 0x8D, 0x00 }, { 0xD9, 0xE6, 0x91, 0x00 }, { 0xBE, 0x00, 0x00, 0x00 }, { 0x00, 0x01, 0x88, 0x00 }, { 0x19, 0x62, 0x30, 0x00 }, { 0xD9, 0xE6, 0x91, 0x00 } };
s16 lbl_1_data_758[6] = { 0x2E, 0x3A, 0x46, 0x52, 0x34, 0x4C };
char lbl_1_data_764[] = "******* Boardresult ObjectSetup *********\n";
char lbl_1_data_78F[] = "SELBONUS:%d %d %d\n";
char lbl_1_data_7A2[] = "PL:%d STAR:%d COIN:%d\n";
char lbl_1_data_7B9[] = "**************** Bdr ObjectSetup End ******************\n";
char lbl_1_data_7F2[] = "Entry2:%d\n";
char lbl_1_data_7FD[] = "\x83{\x81[\x83i\x83X\x83X\x83^\x81[\x94\xad\x95\x89\xb9\n";
char lbl_1_data_812[] = "Create FireWorksEntryProc\n";
char lbl_1_data_82D[] = "windat:%d\n";
char lbl_1_data_838[] = "WIN TEAM:%d\n";
char lbl_1_data_845[] = "%d\n";
char lbl_1_data_849[] = "\x97""D\x8f\x9f\x89\x89\x8fo\x89\xb9\n";
char lbl_1_data_855[] = ">>>Not Set BonusStars!!\n";
char lbl_1_data_86E[] = "\x83{\x81[\x83i\x83X\x83X\x83^\x81[\x8aY\x93\x96\x8e\xd2\x82\xc8\x82\xb5\x89\xb9\n";
char lbl_1_data_88A[] = "\x83{\x81[\x83i\x83X\x83X\x83^\x81[\x8c\x88\x92\xe8\x89\xb9\n";
char lbl_1_data_8A0[] = "%d, ";
char lbl_1_data_8A5[3] = "\n";
extern char lbl_1_data_C20[];


/* Read-only tables (.rodata) */
const u32 lbl_1_rodata_10[12] = { 0x2C302C1, 0x2C902D1, 0x2CD02BB, 0x2CF02BD, 0x2CC02BF, 0x2C502C7, 0x2C402C2, 0x2CA02D2, 0x2CE02BC, 0x2D002BE, 0x2CB02C0, 0x2C602C8 };
/* Work memory (.bss, reverse address order) */
ANIMDATA *lbl_1_bss_D7C[31];
HUSPR_GROUPID lbl_1_bss_D6A[9];
HUSPRID lbl_1_bss_D36[26];
s16 lbl_1_bss_D30[3];
s16 lbl_1_bss_D2A[3];
s16 lbl_1_bss_D24[3];
OMOBJMAN *lbl_1_bss_D20;
s32 lbl_1_bss_D1C;
s16 lbl_1_bss_D18;
GWPLAYERCONF lbl_1_bss_CC8[8];
u8 lbl_1_bss_C90[0x38];
BDR_SLOT lbl_1_bss_C30[8];
HU3D_MODELID lbl_1_bss_C20[8];
s16 lbl_1_bss_C10[8];
HU3D_MOTIONID lbl_1_bss_BB0[8][6];
s16 lbl_1_bss_B90[8][2];
s16 lbl_1_bss_B8E;
s16 lbl_1_bss_B84[5];
s16 lbl_1_bss_B82;
s16 lbl_1_bss_B80;
s16 lbl_1_bss_B7E;
s16 lbl_1_bss_B7C;
s16 lbl_1_bss_B7A;
s16 lbl_1_bss_B78;
s16 lbl_1_bss_B76;
s16 lbl_1_bss_B74;
s16 lbl_1_bss_B72;
s16 lbl_1_bss_B70;
s16 lbl_1_bss_B6E;
s16 lbl_1_bss_B6C;
s16 lbl_1_bss_B6A;
s16 lbl_1_bss_B68;
s16 lbl_1_bss_B66;
s16 lbl_1_bss_B64;
BDR_ENTRY lbl_1_bss_9C4[8];
s16 lbl_1_bss_9B4[8];
s32 lbl_1_bss_9B0;
s32 lbl_1_bss_99C[5];
s32 lbl_1_bss_998;
BDR_MOVE_WORK lbl_1_bss_7D8[7];
BDR_ORDER_SLOT lbl_1_bss_798[4];
BDR_PROP lbl_1_bss_708[9];
s16 lbl_1_bss_6FE[5];
s16 lbl_1_bss_6F6[4];
BDR_PANEL lbl_1_bss_63E[4];
BDR_HUD lbl_1_bss_3EA;
s16 lbl_1_bss_232[4][55];
s16 lbl_1_bss_7A[4][55];
s16 lbl_1_bss_78;
ANIMDATA *lbl_1_bss_74;
Vec lbl_1_bss_44[4];
s16 lbl_1_bss_40;
s16 lbl_1_bss_3E;
s16 lbl_1_bss_3C;
f32 lbl_1_bss_38;
f32 lbl_1_bss_34;
f32 lbl_1_bss_30;
OMOBJ *lbl_1_bss_2C;
OMOBJ *lbl_1_bss_28;
OMOBJ *lbl_1_bss_24;
OMOBJ *lbl_1_bss_20;
OMOBJ *lbl_1_bss_1C;
OMOBJ *lbl_1_bss_18;
OMOBJ *lbl_1_bss_14;
OMOBJ *lbl_1_bss_10;
HUPROCESS *lbl_1_bss_C;
s32 lbl_1_bss_8;
OMOBJ *lbl_1_bss_4;
OMOBJ *lbl_1_bss_0;

/* Plays the character voice FX of table row `sel` for character `chr`. */
void fn_1_A0(s16 chr, s16 sel)
{
    BDR_FXGRID tbl = *(BDR_FXGRID *)lbl_1_rodata_10;

    if (chr < 0 || chr > 12) {
        return;
    }
    HuAudFXPlay(tbl.fx[sel][chr]);
}

/* Panned FX 0x1A for a result slot; the pan is picked per layout. */
void fn_1_1D0(s32 slot)
{
    if (!lbl_1_bss_C90[3]) {
        lbl_1_bss_99C[slot] = HuAudFXPlayPan(0x1A, lbl_1_data_758[slot]);
    } else if (lbl_1_bss_C90[4]) {
        lbl_1_bss_99C[slot] = HuAudFXPlayPan(0x1A, lbl_1_data_758[slot]);
    } else {
        lbl_1_bss_99C[slot] = HuAudFXPlayPan(0x1A, lbl_1_data_758[slot + 4]);
    }
}

/* Panned FX 0x1B for a result slot. */
void fn_1_2BC(s32 slot)
{
    if (!lbl_1_bss_C90[3]) {
        HuAudFXPlayPan(0x1B, lbl_1_data_758[slot]);
    } else if (lbl_1_bss_C90[4]) {
        HuAudFXPlayPan(0x1B, lbl_1_data_758[slot]);
    } else if (slot == 0 || slot == 1) {
        HuAudFXPlayPan(0x1B, lbl_1_data_758[4]);
    } else {
        HuAudFXPlayPan(0x1B, lbl_1_data_758[5]);
    }
}

/* Loads data dir entry 3:num as a model and returns its id. */
#define BDR_MODEL_LOAD(num) Hu3DModelCreate(HuDataSelHeapReadNum(0x30000 + (num), BDR_HEAP_NUM, HEAP_DATA))

void ObjectSetup(void)
{
    OMOVLHIS *his;
    s32 i;

    OSReport(lbl_1_data_764);
    HuDataDirCloseAll();
    lbl_1_bss_D20 = omInitObjMan(200, 0x2000);
    if (!GwSystem.tagF && !GwSystem.team) {
        lbl_1_bss_D18 = BDR_MODE_SINGLE;
    } else if (GwSystem.tagF == 1 && !GwSystem.team) {
        lbl_1_bss_D18 = BDR_MODE_TAG;
    } else if (GwSystem.tagF == 1 && GwSystem.team == 1) {
        lbl_1_bss_D18 = BDR_MODE_TEAM8;
    }
    fn_1_16E20(lbl_1_bss_CC8, GwPlayerConf);
    his = omOvlHisGet(0);
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 26.5f, 10.0f, 50000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    lbl_1_bss_0 = omAddObjEx(lbl_1_bss_D20, 0x7FDA, 0, 0, -1, omOutViewMulti);
    lbl_1_bss_0->work[0] = 1;
    omCameraViewSetMulti(1, &lbl_1_data_13C);
    lbl_1_bss_4 = omAddObjEx(lbl_1_bss_D20, 100, 0, 0, -1, fn_1_10A0);
    lbl_1_bss_D1C = Hu3DGLightCreate(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    Hu3DGLightPosAimSetV(lbl_1_bss_D1C, &lbl_1_data_FC, &lbl_1_data_108);
    Hu3DGLightStaticSet(lbl_1_bss_D1C, 1);
    Hu3DGLightInfinitytSet(lbl_1_bss_D1C);
    Hu3DGLightColorSet(lbl_1_bss_D1C, lbl_1_data_114.r, lbl_1_data_114.g, lbl_1_data_114.b, lbl_1_data_114.a);
    Hu3DShadowCreate(45.0f, 10.0f, 10000.0f);
    Hu3DShadowPosSet(&lbl_1_data_118, &lbl_1_data_124, &lbl_1_data_130);
    Hu3DShadowTPLvlSet(0.3f);
    fn_1_4050();
    fn_1_3DF4();
    fn_1_16BE4();
    fn_1_1AA0();
    fn_1_1C304();
    lbl_1_bss_B82 = BDR_MODEL_LOAD(6);
    Hu3DModelAttrSet(lbl_1_bss_B82, HU3D_MOTATTR_LOOP);
    Hu3DModelShadowMapSet(lbl_1_bss_B82);
    Hu3DModelLayerSet(lbl_1_bss_B82, 1);
    lbl_1_bss_B7E = BDR_MODEL_LOAD(8);
    Hu3DModelAttrSet(lbl_1_bss_B7E, HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(lbl_1_bss_B7E, 1);
    lbl_1_bss_B7C = BDR_MODEL_LOAD(11);
    Hu3DModelAttrSet(lbl_1_bss_B7C, HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(lbl_1_bss_B7C, 1);
    lbl_1_bss_B7A = BDR_MODEL_LOAD(9);
    Hu3DModelAttrSet(lbl_1_bss_B7A, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(lbl_1_bss_B7A, 1);
    Hu3DModelLayerSet(lbl_1_bss_B7A, 1);
    lbl_1_bss_B78 = BDR_MODEL_LOAD(10);
    Hu3DModelLayerSet(lbl_1_bss_B78, 1);
    lbl_1_bss_B80 = BDR_MODEL_LOAD(7);
    Hu3DModelAttrSet(lbl_1_bss_B80, HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(lbl_1_bss_B80, 1);
    lbl_1_bss_B76 = BDR_MODEL_LOAD(15);
    Hu3DModelAttrSet(lbl_1_bss_B76, HU3D_MOTATTR_LOOP);
    Hu3DModelLayerSet(lbl_1_bss_B76, 1);
    lbl_1_bss_B74 = BDR_MODEL_LOAD(16);
    Hu3DModelAttrSet(lbl_1_bss_B74, HU3D_MOTATTR_LOOP);
    Hu3DModelLayerSet(lbl_1_bss_B74, 1);
    lbl_1_bss_B72 = BDR_MODEL_LOAD(17);
    Hu3DModelAttrSet(lbl_1_bss_B72, HU3D_MOTATTR_LOOP);
    Hu3DModelLayerSet(lbl_1_bss_B72, 1);
    lbl_1_bss_B70 = BDR_MODEL_LOAD(18);
    Hu3DModelAttrSet(lbl_1_bss_B70, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(lbl_1_bss_B70, 1);
    Hu3DModelLayerSet(lbl_1_bss_B70, 1);
    lbl_1_bss_B6E = BDR_MODEL_LOAD(19);
    Hu3DModelAttrSet(lbl_1_bss_B6E, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(lbl_1_bss_B6E, 1);
    Hu3DModelLayerSet(lbl_1_bss_B6E, 1);
    lbl_1_bss_B6C = BDR_MODEL_LOAD(20);
    Hu3DModelAttrSet(lbl_1_bss_B6C, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(lbl_1_bss_B6C, 1);
    Hu3DModelLayerSet(lbl_1_bss_B6C, 2);
    lbl_1_bss_B6A = BDR_MODEL_LOAD(21);
    Hu3DModelAttrSet(lbl_1_bss_B6A, HU3D_MOTATTR_LOOP);
    Hu3DModelLayerSet(lbl_1_bss_B6A, 1);
    if (lbl_1_bss_D18 == BDR_MODE_TAG) {
        lbl_1_bss_B64 = BDR_MODEL_LOAD(12);
    } else if (lbl_1_bss_D18 == BDR_MODE_TEAM8) {
        lbl_1_bss_B64 = BDR_MODEL_LOAD(13);
    } else {
        lbl_1_bss_B64 = BDR_MODEL_LOAD(14);
    }
    if (lbl_1_bss_B64 != -1) {
        Hu3DModelLayerSet(lbl_1_bss_B64, 1);
    }
    lbl_1_bss_B68 = BDR_MODEL_LOAD(25);
    Hu3DModelAttrSet(lbl_1_bss_B68, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(lbl_1_bss_B68, 1);
    Hu3DModelLayerSet(lbl_1_bss_B68, 1);
    lbl_1_bss_B66 = BDR_MODEL_LOAD(26);
    Hu3DModelAttrSet(lbl_1_bss_B66, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(lbl_1_bss_B66, 1);
    Hu3DModelLayerSet(lbl_1_bss_B66, 1);
    fn_1_15F54();
    lbl_1_bss_10 = omAddObjEx(lbl_1_bss_D20, 0x1000, 8, 8, -1, fn_1_612C);
    lbl_1_bss_14 = omAddObjEx(lbl_1_bss_D20, 0x1000, 8, 8, -1, fn_1_797C);
    lbl_1_bss_18 = omAddObjEx(lbl_1_bss_D20, 0x1000, 16, 16, -1, fn_1_A978);
    lbl_1_bss_1C = omAddObjEx(lbl_1_bss_D20, 0x1000, 32, 0, -1, fn_1_AB90);
    lbl_1_bss_20 = omAddObjEx(lbl_1_bss_D20, 0x1000, 1, 1, -1, fn_1_14EE0);
    lbl_1_bss_24 = omAddObjEx(lbl_1_bss_D20, 0x1000, 0, 0, -1, fn_1_CE44);
    lbl_1_bss_28 = omAddObjEx(lbl_1_bss_D20, 0x1000, 2, 2, -1, fn_1_D1FC);
    lbl_1_bss_2C = omAddObjEx(lbl_1_bss_D20, 0x1000, 0, 0, -1, fn_1_14A5C);
    HuPrcSleep(10);
    fn_1_1150();
    HuPrcChildCreate(fn_1_1BC8, 0x3000, 0x3000, 0, lbl_1_bss_D20);
    OSReport(lbl_1_data_78F, lbl_1_bss_D30[0], lbl_1_bss_D30[1], lbl_1_bss_D30[2]);
    if (lbl_1_bss_D18 == BDR_MODE_TEAM8) {
        for (i = 0; i < 8; i++) {
            OSReport(lbl_1_data_7A2, i, GwPlayer[i].star, GwPlayer[i].coin);
        }
    }
    OSReport(lbl_1_data_7B9);
}


void fn_1_1014(void)
{
    Hu3DModelKill(lbl_1_bss_B82);
    Hu3DModelKill(lbl_1_bss_B80);
    Hu3DModelKill(lbl_1_bss_B7E);
    Hu3DModelKill(lbl_1_bss_B7A);
    Hu3DModelKill(lbl_1_bss_B76);
    Hu3DModelKill(lbl_1_bss_B74);
    Hu3DModelKill(lbl_1_bss_B72);
}

/* Fade object: waits for the system exit request, then fades out and returns to the caller overlay. */
void fn_1_10A0(OMOBJ *obj)
{
    if (omSysExitReq) {
        HuAudSStreamFadeOut(lbl_1_bss_9B0, 1000);
        WipeCreate(2, 0, 60);
        obj->objFunc = fn_1_110C;
    }
}

void fn_1_110C(OMOBJ *obj)
{
    OMOVLHIS *his = omOvlHisGet(0);

    if (!WipeCheckEnd()) {
        omOvlReturnEx(1, 1);
    }
}

/* Creates a character model with its motions and two entry sprites for each result slot. */
void fn_1_1150(void)
{
    s32 count;
    s32 i;
    s32 j;

    if (lbl_1_bss_D18 == BDR_MODE_SINGLE || lbl_1_bss_D18 == BDR_MODE_TAG) {
        count = 4;
    } else {
        count = 8;
    }
    i = 0;
    while (i < count) {
        lbl_1_bss_C10[i] = lbl_1_bss_CC8[i].charNo;
        lbl_1_bss_C20[i] = CharModelCreate(lbl_1_bss_C10[i], 16);
        Hu3DModelShadowSet(lbl_1_bss_C20[i]);
        Hu3DModelAttrSet(lbl_1_bss_C20[i], 0x40000001);
        j = 0;
        while (j < 6) {
            lbl_1_bss_BB0[i][j] = CharMotionCreate(lbl_1_bss_C10[i], lbl_1_data_B8[j]);
            j++;
        }
        CharMotionSet(lbl_1_bss_C10[i], lbl_1_bss_BB0[i][0]);
        Hu3DModelCameraSet(lbl_1_bss_C20[i], 1);
        Hu3DModelLayerSet(lbl_1_bss_C20[i], 1);
        if (lbl_1_bss_D18 == BDR_MODE_SINGLE) {
            Hu3DModelPosSetV(lbl_1_bss_C20[i], &lbl_1_data_1E0[i]);
        } else if (lbl_1_bss_D18 == BDR_MODE_TAG) {
            Hu3DModelPosSetV(lbl_1_bss_C20[i], &lbl_1_data_210[i]);
        } else if (lbl_1_bss_D18 == BDR_MODE_TEAM8) {
            Hu3DModelPosSetV(lbl_1_bss_C20[i], &lbl_1_data_240[i]);
        }
        lbl_1_bss_B90[i][0] = espEntry(0x30060, 10, lbl_1_bss_C10[i]);
        lbl_1_bss_B90[i][1] = espEntry(0x30061, 10, lbl_1_bss_C10[i]);
        espDispOff(lbl_1_bss_B90[i][0]);
        espDispOff(lbl_1_bss_B90[i][1]);
        i++;
    }
}

/* Sets every character's default motion. */
void fn_1_1478(void)
{
    s32 count;
    s32 i;

    if (lbl_1_bss_D18 == BDR_MODE_SINGLE || lbl_1_bss_D18 == BDR_MODE_TAG) {
        count = 4;
    } else {
        count = 8;
    }
    for (i = 0; i < count; i++) {
        lbl_1_bss_C10[i] = lbl_1_bss_CC8[i].charNo;
        CharMotionSet(lbl_1_bss_C10[i], -1);
    }
}

void fn_1_1530(void)
{
    s32 i;
    s32 flag = 0;
    BDR_SLOT *slot;
    s32 count;
    s32 val;
    s32 idx;
    BDR_SLOT *other;

    if (lbl_1_bss_D18 == 0 || lbl_1_bss_D18 == 1) {
        count = 4;
    } else {
        count = 8;
    }
    i = 0;
    slot = lbl_1_bss_C30;
    while (i < count) {
        val = slot->unk_02[0];
        lbl_1_bss_C10[i] = lbl_1_bss_CC8[i].charNo;
        flag = 1;
        if (lbl_1_bss_D18 == 0) {
            if (i != lbl_1_data_6FC) {
                flag = 0;
            }
        } else if (lbl_1_bss_D18 == 1) {
            if ((i == 0 || i == 1) && lbl_1_data_6FC == 1) {
                flag = 0;
            } else if ((i == 2 || i == 3) && lbl_1_data_6FC == 0) {
                flag = 0;
            }
        } else if (lbl_1_bss_D18 == 2) {
            if (i % 4 != lbl_1_data_6FC) {
                flag = 0;
            }
        }
        if (flag) {
            OSReport(lbl_1_data_7F2, i);
            if (lbl_1_bss_C10[i] == 8) {
                lbl_1_bss_C20[i] = CharModelMotListCreate(lbl_1_bss_C10[i], 1, lbl_1_data_DC, lbl_1_bss_BB0[i]);
                CharMotionVoiceOnSet(lbl_1_bss_C10[i], lbl_1_data_DC[1], 0);
                Hu3DModelScaleSet(lbl_1_bss_C20[i], 0.9f, 0.9f, 0.9f);
            } else {
                lbl_1_bss_C20[i] = CharModelMotListCreate(lbl_1_bss_C10[i], 1, lbl_1_data_D0, lbl_1_bss_BB0[i]);
                CharMotionVoiceOnSet(lbl_1_bss_C10[i], lbl_1_data_D0[1], 0);
            }
            Hu3DModelShadowSet(lbl_1_bss_C20[i]);
            Hu3DModelAttrSet(lbl_1_bss_C20[i], 0x40000001);
            CharMotionSet(lbl_1_bss_C10[i], lbl_1_bss_BB0[i][0]);
            Hu3DModelCameraSet(lbl_1_bss_C20[i], 1);
            Hu3DModelLayerSet(lbl_1_bss_C20[i], 3);
            if (lbl_1_bss_D18 != 0) {
                idx = fn_1_1A0C(i, val);
                other = &lbl_1_bss_C30[idx];
            }
            if (lbl_1_bss_D18 == 0) {
                Hu3DModelPosSetV(lbl_1_bss_C20[i], (HuVecF *)lbl_1_data_2A0);
            } else if (lbl_1_bss_D18 == 1) {
                if (i == 0 || i == 2) {
                    Hu3DModelPosSetV(lbl_1_bss_C20[i], (HuVecF *)&lbl_1_data_2A0[3]);
                } else {
                    Hu3DModelPosSetV(lbl_1_bss_C20[i], (HuVecF *)&lbl_1_data_2A0[6]);
                }
            } else if (i == 0 || i == 1 || i == 2 || i == 3) {
                Hu3DModelPosSetV(lbl_1_bss_C20[i], (HuVecF *)&lbl_1_data_2A0[3]);
            } else {
                Hu3DModelPosSetV(lbl_1_bss_C20[i], (HuVecF *)&lbl_1_data_2A0[6]);
            }
        }
        i++;
        slot++;
    }
}

s32 fn_1_1A0C(s32 a, s32 b)
{
    s32 i;
    BDR_SLOT *slot;
    s32 count;

    if (lbl_1_bss_D18 == 0 || lbl_1_bss_D18 == 1) {
        count = 4;
    } else {
        count = 8;
    }
    i = 0;
    slot = lbl_1_bss_C30;
    while (i < count) {
        if (i != a && slot->unk_02[0] == b) {
            return i;
        }
        i++;
        slot++;
    }
    return a;
}

/* Creates the stage model with its joint motions (bss_B84). */
void fn_1_1AA0(void)
{
    s32 i;

    lbl_1_bss_B8E = Hu3DModelCreate(HuDataSelHeapReadNum(0x30000, BDR_HEAP_NUM, HEAP_DATA));
    for (i = 0; i < 5; i++) {
        lbl_1_bss_B84[i] = Hu3DJointMotion(lbl_1_bss_B8E, HuDataSelHeapReadNum(lbl_1_data_E8[i], BDR_HEAP_NUM, HEAP_DATA));
    }
    Hu3DModelShadowSet(lbl_1_bss_B8E);
    Hu3DModelAttrSet(lbl_1_bss_B8E, HU3D_MOTATTR_LOOP);
    Hu3DMotionSet(lbl_1_bss_B8E, lbl_1_bss_B84[0]);
    Hu3DModelCameraSet(lbl_1_bss_B8E, 1);
    Hu3DModelPosSetV(lbl_1_bss_B8E, &lbl_1_data_1C8);
    Hu3DModelRotSetV(lbl_1_bss_B8E, &lbl_1_data_1D4);
}

/* Result screen main process: intro camera, announcements, wait for A, then leave the overlay. */
void fn_1_1BC8(void)
{
    u8 mask = 0;
    OMCAMERAVIEW view;
    OMCAMERAVIEW *pv;
    s32 count;
    u16 total;
    s32 i;
    u8 *mode;

    mode = lbl_1_bss_C90;
    lbl_1_bss_9B0 = HuAudSStreamPlay(0x1B);
    view = lbl_1_data_158;
    pv = &view;
    fn_1_16BAC(pv, 180, 1);
    fn_1_16AC4();
    HuPrcSleep(36);
    Hu3DModelAttrSet(lbl_1_bss_B7E, 1);
    HuPrcSleep(84);
    Hu3DModelAttrReset(lbl_1_bss_B7E, 1);
    fn_1_1DC48();
    fn_1_1DC8C();
    HuAudFXPlay(0x392);
    fn_1_6C4C(0);
    HuPrcSleep(60);
    fn_1_1DCF4();
    fn_1_7938();
    HuAudFXPlay(0x392);
    HuPrcSleep(60);
    fn_1_1DD5C();
    HuAudFXPlay(0x393);
    fn_1_6C4C(1);
    HuPrcSleep(60);
    fn_1_1DDC4();
    fn_1_7938();
    HuAudFXPlay(0x393);
    HuPrcSleep(60);
    if (GwSystem.bonusStarF) {
        fn_1_1DE2C();
        HuAudFXPlay(0x396);
        OSReport(lbl_1_data_7FD);
        fn_1_7F80();
        fn_1_1DEC4(lbl_1_bss_D30[0], lbl_1_bss_D30[1], lbl_1_bss_D30[2]);
        fn_1_8158();
        fn_1_8FF0(lbl_1_bss_D30[0], 0);
        fn_1_8FF0(lbl_1_bss_D30[1], 1);
        fn_1_8FF0(lbl_1_bss_D30[2], 2);
    }
    fn_1_1E3E4();
    fn_1_A44C();
    lbl_1_data_6FE = fn_1_29E0(&mask);
    if (lbl_1_data_6FE) {
        HuAudSStreamPauseFadeOut(lbl_1_bss_9B0, 1, 1000);
        fn_1_2320(mask);
    } else {
        HuAudSStreamFadeOut(lbl_1_bss_9B0, 1000);
    }
    fn_1_2AF8();
    fn_1_16F00(0, 0);
    do {
        HuPrcVSleep();
    } while (!(HuPadBtnDown[0] & 0x100));
    HuAudFXPlay(0x27);
    fn_1_1F40();
    HuPrcKill(lbl_1_bss_C);
    lbl_1_bss_C = NULL;
    HuPrcSleep(90);
    HuAudFadeOut(1000);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    GWPlayNumAdd(mode[0], 1);
    if (lbl_1_bss_D18 == BDR_MODE_SINGLE || lbl_1_bss_D18 == BDR_MODE_TAG) {
        count = 4;
    } else {
        count = 8;
    }
    i = 0;
    total = 0;
    while ((u8)i < (u8)count) {
        total += GwPlayer[(u8)i].walkTotal;
        i++;
    }
    GWBankStarAdd(total);
    SLSaveBoardEnd();
    omOvlReturnEx(1, 1);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Post-result screens: page 0 (bonus/fireworks view), page 1 (second page), A advances, B goes back. */
void fn_1_1F40(void)
{
    s16 page = 0;

    do {
        HuPrcVSleep();
        switch (page) {
            case 0:
                HuPrcSleep(10);
                WipeCreate(2, 0x81, 60);
                while (WipeCheckEnd()) {
                    HuPrcVSleep();
                }
                fn_1_1700C();
                fn_1_170B0();
                omCameraViewSetMulti(1, &lbl_1_data_1AC);
                Hu3DCameraPerspectiveSet(1, 43.5f, 10.0f, 50000.0f, 1.2f);
                HuPrcSleep(10);
                CharModelKill(-1);
                if (lbl_1_bss_B64 != -1) {
                    Hu3DModelAttrSet(lbl_1_bss_B64, 1);
                }
                Hu3DModelAttrSet(lbl_1_bss_B8E, 1);
                fn_1_175A4(lbl_1_bss_D6A[4], 4);
                Hu3DModelAttrReset(lbl_1_bss_B68, 1);
                Hu3DMotionTimeSet(lbl_1_bss_B68, 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_B66, 1);
                Hu3DMotionTimeSet(lbl_1_bss_B66, 0.0f);
                if (!lbl_1_bss_C) {
                    lbl_1_bss_C = HuPrcChildCreate(fn_1_168D4, 0x3000, 0x3000, 0, lbl_1_bss_D20);
                    OSReport(lbl_1_data_812);
                }
                fn_1_CD6C();
                fn_1_D098();
                fn_1_14948();
                HuPrcSleep(10);
                WipeCreate(1, 0x81, 60);
                while (WipeCheckEnd()) {
                    HuPrcVSleep();
                }
                HuPrcSleep(10);
                fn_1_16F00(0, 0);
                do {
                    HuPrcVSleep();
                } while (!(HuPadBtnDown[0] & 0x100));
                HuAudFXPlay(0x27);
                page = 1;
                break;
            case 1:
                HuPrcSleep(10);
                WipeCreate(2, 0x81, 60);
                while (WipeCheckEnd()) {
                    HuPrcVSleep();
                }
                fn_1_170B0();
                fn_1_1700C();
                omCameraViewSetMulti(1, &lbl_1_data_1AC);
                Hu3DCameraPerspectiveSet(1, 43.5f, 10.0f, 50000.0f, 1.2f);
                HuPrcSleep(10);
                fn_1_175A4(lbl_1_bss_D6A[4], 4);
                fn_1_17048();
                fn_1_CD6C();
                fn_1_D108();
                fn_1_148BC();
                HuPrcSleep(10);
                WipeCreate(1, 0x81, 60);
                while (WipeCheckEnd()) {
                    HuPrcVSleep();
                }
                HuPrcSleep(10);
                fn_1_16F00(1, 1);
                while (1) {
                    HuPrcVSleep();
                    if (HuPadBtnDown[0] & 0x100) {
                        lbl_1_bss_24->objFunc = NULL;
                        lbl_1_bss_28->objFunc = NULL;
                        lbl_1_bss_2C->objFunc = NULL;
                        HuAudFXPlay(0x27);
                        page = 3;
                        break;
                    }
                    if (HuPadBtnDown[0] & 0x200) {
                        HuAudFXPlay(0x28);
                        page = 0;
                        break;
                    }
                }
                break;
        }
    } while (page != 3);
}

s32 fn_1_2320(u8 mask)
{
    s16 i;
    s16 winner = 0;
    s16 n;

    OSReport(lbl_1_data_82D, mask);
    HuPrcSleep(120);
    HuAudSStreamPauseFadeOut(lbl_1_bss_9B0, 0, 1000);
    if (lbl_1_bss_C90[3] == 0) {
        fn_1_1E44C(lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
        fn_1_16F00(2, 1);
        fn_1_B95C(mask);
        winner = fn_1_C8A4();
        fn_1_1700C();
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_9C4[i].rank == 0) {
                if (i == winner) {
                    fn_1_CB90(i, 3, 8.0f, 0);
                    lbl_1_bss_9C4[i].rank = 0;
                } else {
                    lbl_1_bss_9C4[i].rank = 1;
                }
            }
        }
        fn_1_171BC(((u32 *)(lbl_1_bss_C90 + winner * 4))[2], 0);
        HuPrcSleep(60);
        for (i = 0; i < 4; i++) {
            fn_1_CB90(i, 0, 8.0f, 0x40000001);
        }
    } else {
        fn_1_1E44C(lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
        fn_1_16F00(2, 1);
        if (lbl_1_bss_C90[4] != 0) {
            fn_1_B95C(mask);
        } else {
            fn_1_B95C(5);
        }
        winner = fn_1_C8A4();
        fn_1_1700C();
        OSReport(lbl_1_data_838, winner);
        fn_1_28AC(winner);
        if (winner == 0) {
            lbl_1_bss_9C4[0].rank = 0;
            lbl_1_bss_9C4[1].rank = 1;
            lbl_1_bss_9C4[2].rank = 1;
            lbl_1_bss_9C4[3].rank = 1;
            if (lbl_1_bss_C90[4] != 0) {
                fn_1_171BC(((u32 *)lbl_1_bss_C90)[2], 0);
                fn_1_171BC(((u32 *)lbl_1_bss_C90)[6], 1);
                fn_1_171BC(lbl_1_data_0[0], 2);
            } else {
                fn_1_171BC(((u32 *)lbl_1_bss_C90)[2], 0);
                fn_1_171BC(((u32 *)lbl_1_bss_C90)[3], 1);
                fn_1_171BC(lbl_1_data_0[0], 2);
            }
        } else if (winner == 1) {
            lbl_1_bss_9C4[0].rank = 1;
            lbl_1_bss_9C4[1].rank = 0;
            lbl_1_bss_9C4[2].rank = 1;
            lbl_1_bss_9C4[3].rank = 1;
            if (lbl_1_bss_C90[4] != 0) {
                fn_1_171BC(((u32 *)lbl_1_bss_C90)[3], 0);
                fn_1_171BC(((u32 *)lbl_1_bss_C90)[7], 1);
                fn_1_171BC(lbl_1_data_0[1], 2);
            } else {
                fn_1_171BC(((u32 *)lbl_1_bss_C90)[4], 0);
                fn_1_171BC(((u32 *)lbl_1_bss_C90)[5], 1);
                fn_1_171BC(lbl_1_data_0[1], 2);
            }
        } else if (winner == 2) {
            lbl_1_bss_9C4[0].rank = 1;
            lbl_1_bss_9C4[1].rank = 1;
            lbl_1_bss_9C4[2].rank = 0;
            lbl_1_bss_9C4[3].rank = 1;
            fn_1_171BC(((u32 *)lbl_1_bss_C90)[4], 0);
            fn_1_171BC(((u32 *)lbl_1_bss_C90)[8], 1);
            fn_1_171BC(lbl_1_data_0[2], 2);
        } else if (winner == 3) {
            lbl_1_bss_9C4[0].rank = 1;
            lbl_1_bss_9C4[1].rank = 1;
            lbl_1_bss_9C4[2].rank = 1;
            lbl_1_bss_9C4[3].rank = 0;
            fn_1_171BC(((u32 *)lbl_1_bss_C90)[5], 0);
            fn_1_171BC(((u32 *)lbl_1_bss_C90)[9], 1);
            fn_1_171BC(lbl_1_data_0[3], 2);
        }
        HuPrcSleep(60);
        if (lbl_1_bss_C90[4] != 0) {
            n = 8;
        } else {
            n = 4;
        }
        for (i = 0; i < n; i++) {
            fn_1_CB90(i, 0, 8.0f, 0x40000001);
        }
    }
    fn_1_C25C();
    fn_1_1E594();
    return 1;
}

void fn_1_28AC(s16 who)
{
    s32 i;

    if (lbl_1_bss_C90[3] != 0) {
        if (lbl_1_bss_C90[4] != 0) {
            for (i = 0; i < 4; i++) {
                if (who == i) {
                    fn_1_CB90(i, 3, 8.0f, 0);
                    fn_1_CB90(i + 4, 3, 8.0f, 0);
                }
            }
        } else if (who == 0) {
            fn_1_CB90(0, 3, 8.0f, 0);
            fn_1_CB90(1, 3, 8.0f, 0);
        } else {
            fn_1_CB90(2, 3, 8.0f, 0);
            fn_1_CB90(3, 3, 8.0f, 0);
        }
    }
}

/* Collects the entries still unranked (rank 0) into *mask; returns 0 if exactly one remains. */
s16 fn_1_29E0(u8 *mask)
{
    u8 bits = 0;
    s16 n = 4;
    s16 count = 0;
    s16 i;

    if (lbl_1_bss_C90[3] == 1) {
        if (lbl_1_bss_C90[4] == 1) {
            n = 4;
        } else {
            n = 2;
        }
    }
    for (i = 0; i < n; i++) {
        if (lbl_1_bss_9C4[i].rank == 0) {
            count++;
        }
    }
    if (count == 1) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (lbl_1_bss_9C4[i].rank == 0) {
            bits |= 1 << i;
        }
    }
    *mask = bits;
    return 1;
}

/* Finale: finds the winning entry, fades the board scene out for the winner stage, announces the winner by name and starts the celebration. */
void fn_1_2AF8(void)
{
    s32 k;
    s32 nameNo;
    s16 n = 4;
    s16 winner;
    s32 count;
    OMCAMERAVIEW *pView1;
    BDR_SLOT *slot;
    OMCAMERAVIEW *pView2;
    s16 i;

    if (lbl_1_bss_C90[3] == 1) {
        if (lbl_1_bss_C90[4]) {
            n = 4;
        } else {
            n = 2;
        }
    }
    for (i = 0; i < n; i++) {
        if (lbl_1_bss_9C4[i].rank == 0) {
            lbl_1_data_6FC = i;
            break;
        }
    }
    fn_1_CAEC(0, 8.0f, 0x40000001);
    fn_1_170B0();
    if (lbl_1_data_6FE) {
        HuAudSStreamFadeOut(lbl_1_bss_9B0, 1000);
    }
    HuAudFXPlay(0x398);
    Hu3DModelAttrReset(lbl_1_bss_B80, 0x40000002);
    Hu3DModelAttrReset(lbl_1_bss_B7A, 1);
    Hu3DModelAttrReset(lbl_1_bss_B7A, 0x40000002);
    fn_1_17B90(lbl_1_bss_B80);
    Hu3DMotionSpeedSet(lbl_1_bss_B72, 4.0f);
    fn_1_3A70();
    fn_1_3944();
    HuPrcSleep(30);
    lbl_1_bss_9B0 = HuAudSStreamPlay(0x1D);
    HuPrcSleep(15);
    HuPrcChildCreate(fn_1_364C, 0x3000, 0x3000, 0, lbl_1_bss_D20);
    {
        OMCAMERAVIEW view1 = lbl_1_data_174;
        pView1 = &view1;
        fn_1_16B4C(pView1, 600, 1);
    }
    {
        OMCAMERAVIEW view2 = lbl_1_data_190;
        pView2 = &view2;
        fn_1_16B4C(pView2, 60, 1);
    }
    HuPrcSleep(10);
    if (lbl_1_bss_D18 == 0 || lbl_1_bss_D18 == 1) {
        count = 4;
    } else {
        count = 8;
    }
    for (k = 0; k < count; k++) {
        lbl_1_bss_C10[k] = lbl_1_bss_CC8[k].charNo;
        CharMotionSet(lbl_1_bss_C10[k], -1);
    }
    CharModelKill(-1);
    HuPrcSleep(1);
    Hu3DModelKill(lbl_1_bss_B82);
    Hu3DModelKill(lbl_1_bss_B80);
    Hu3DModelKill(lbl_1_bss_B7E);
    Hu3DModelKill(lbl_1_bss_B7A);
    Hu3DModelKill(lbl_1_bss_B76);
    Hu3DModelKill(lbl_1_bss_B74);
    Hu3DModelKill(lbl_1_bss_B72);
    HuPrcSleep(1);
    fn_1_1530();
    Hu3DModelAttrReset(lbl_1_bss_B6E, 1);
    HuPrcSleep(90);
    Hu3DModelAttrSet(lbl_1_bss_B6E, 1);
    HuAudSStreamFadeOut(lbl_1_bss_9B0, 1000);
    HuAudFXPlay(0x398);
    Hu3DModelAttrReset(lbl_1_bss_B7C, 0x40000002);
    fn_1_17B90(lbl_1_bss_B7C);
    if (!lbl_1_bss_C90[3]) {
        fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 8 + lbl_1_data_6FC * 4), 0);
    } else if (lbl_1_bss_C90[4]) {
        if (lbl_1_data_6FC == 0) {
            fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 8), 0);
            fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 0x18), 1);
            fn_1_171BC(lbl_1_data_0[lbl_1_bss_9C4[0].player], 2);
        } else if (lbl_1_data_6FC == 1) {
            fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 0xC), 0);
            fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 0x1C), 1);
            fn_1_171BC(lbl_1_data_0[lbl_1_bss_9C4[1].player], 2);
        } else if (lbl_1_data_6FC == 2) {
            fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 0x10), 0);
            fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 0x20), 1);
            fn_1_171BC(lbl_1_data_0[lbl_1_bss_9C4[2].player], 2);
        } else if (lbl_1_data_6FC == 3) {
            fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 0x14), 0);
            fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 0x24), 1);
            fn_1_171BC(lbl_1_data_0[lbl_1_bss_9C4[3].player], 2);
        }
    } else {
        nameNo = 0;
        i = 0;
        slot = lbl_1_bss_C30;
        while (i < 4) {
            if (slot->unk_02[0] == lbl_1_data_6FC) {
                fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 8 + (s16)i * 4), nameNo);
                nameNo++;
            }
            i++;
            slot++;
        }
        if (lbl_1_data_6FC == 0) {
            fn_1_171BC(lbl_1_data_0[lbl_1_bss_9C4[0].player], 2);
        } else {
            fn_1_171BC(lbl_1_data_0[lbl_1_bss_9C4[1].player], 2);
        }
    }
    lbl_1_bss_9B0 = HuAudSStreamPlay(0x1E);
    fn_1_1E5F8(lbl_1_bss_C90[3]);
    fn_1_CAEC(0, 8.0f, 0x40000001);
    winner = fn_1_3248();
    fn_1_17B90(lbl_1_bss_C20[winner]);
    fn_1_170B0();
    HuPrcChildCreate(fn_1_3768, 0x3000, 0x3000, 0, lbl_1_bss_D20);
    HuPrcSleep(180);
}

s32 fn_1_3248(void)
{
    s32 i;
    s32 flag = 0;
    s32 result;
    s32 count;
    BDR_SLOT *slot;

    if (lbl_1_bss_D18 == 0 || lbl_1_bss_D18 == 1) {
        count = 4;
    } else {
        count = 8;
    }
    i = 0;
    slot = lbl_1_bss_C30;
    while (i < count) {
        lbl_1_bss_C10[i] = lbl_1_bss_CC8[i].charNo;
        flag = 1;
        if (lbl_1_bss_D18 == 0) {
            if (i != lbl_1_data_6FC) {
                flag = 0;
            }
        } else if (lbl_1_bss_D18 == 1) {
            if ((i == 0 || i == 1) && lbl_1_data_6FC == 1) {
                flag = 0;
            } else if ((i == 2 || i == 3) && lbl_1_data_6FC == 0) {
                flag = 0;
            }
        } else if (lbl_1_bss_D18 == 2) {
            if (i % 4 != lbl_1_data_6FC) {
                flag = 0;
            }
        }
        if (flag) {
            fn_1_CB90(i, 1, 8.0f, 0);
            if (lbl_1_bss_C90[3] == 0) {
                fn_1_A0(lbl_1_bss_C10[i], 0);
            } else {
                fn_1_A0(lbl_1_bss_C10[i], 1);
            }
            OSReport(lbl_1_data_845, lbl_1_bss_C10[i]);
            result = i;
        }
        i++;
        slot++;
    }
    return result;
}

void fn_1_364C(void)
{
    float level;
    s32 i;

    Hu3DModelAttrReset(lbl_1_bss_B70, 1);
    level = 0.0f;
    for (i = 0; i < 30; i++) {
        Hu3DModelTPLvlSet(lbl_1_bss_B70, level);
        level += 0.033333335f;
        HuPrcVSleep();
    }
    Hu3DModelTPLvlSet(lbl_1_bss_B70, 1.0f);
    HuPrcSleep(540);
    level = 1.0f;
    for (i = 0; i < 30; i++) {
        Hu3DModelTPLvlSet(lbl_1_bss_B70, level);
        level -= 0.033333335f;
        HuPrcVSleep();
    }
    Hu3DModelTPLvlSet(lbl_1_bss_B70, 0.0f);
    Hu3DModelAttrSet(lbl_1_bss_B70, 1);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

void fn_1_3768(void)
{
    s32 a;
    s32 i;
    s32 b;
    float scale = 0.0f;
    float t;

    if (lbl_1_bss_C90[3] == 0) {
        a = 0;
        b = 1;
    } else {
        a = 1;
        b = 0;
    }
    HuAudFXPlay(0x399);
    OSReport(lbl_1_data_849);
    fn_1_17624(lbl_1_bss_D6A[4], 4);
    HuSprAttrReset(lbl_1_bss_D6A[4], a, 4);
    HuSprAttrSet(lbl_1_bss_D6A[4], b, 4);
    Hu3DModelAttrReset(lbl_1_bss_B6C, 1);
    t = 0.0f;
    for (i = 0; i < 30; i++) {
        Hu3DModelScaleSet(lbl_1_bss_B6C, scale, 1.0f, 1.0f);
        HuSprScaleSet(lbl_1_bss_D6A[4], a, scale, scale);
        scale = sin(M_PI * t / 180.0);
        t += 3.0f;
        HuPrcVSleep();
    }
    Hu3DModelScaleSet(lbl_1_bss_B6C, 1.0f, 1.0f, 1.0f);
    HuSprScaleSet(lbl_1_bss_D6A[4], a, 1.0f, 1.0f);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

void fn_1_3944(void)
{
    HuPrcChildCreate(fn_1_3984, 0x3000, 0x3000, 0, lbl_1_bss_D20);
}

void fn_1_3984(void)
{
    Vec rot;
    Vec pos;

    Hu3DModelPosGet(lbl_1_bss_B8E, &pos);
    Hu3DModelRotGet(lbl_1_bss_B8E, &rot);
    fn_1_CAEC(1, 8.0f, 0x40000001);
    while (1) {
        rot.y += 4.5f;
        if (rot.y >= 135.0f) {
            break;
        }
        Hu3DModelRotSetV(lbl_1_bss_B8E, &rot);
        HuPrcVSleep();
    }
    rot.y = 135.0f;
    Hu3DModelRotSetV(lbl_1_bss_B8E, &rot);
    fn_1_CAEC(4, 8.0f, 0x40000001);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

void fn_1_3A70(void)
{
    s16 count = 4;
    HUPROCESS *proc = NULL;
    s16 i;

    if (lbl_1_bss_C90[3] == 1) {
        if (lbl_1_bss_C90[4] != 0) {
            count = 8;
        } else {
            count = 4;
        }
    }
    for (i = 0; i < count; i++) {
        proc = HuPrcChildCreate(fn_1_3B2C, 0x3000, 0x3000, 0, lbl_1_bss_D20);
        proc->property = (void *)(s32)i;
    }
}

void fn_1_3B2C(void)
{
    Vec rot;
    Vec pos;
    HUPROCESS *proc;
    s32 w;
    s16 idx;
    float height;
    float t;

    proc = HuPrcCurrentGet();
    w = (s32)proc->property;
    idx = w;
    Hu3DModelPosGet(lbl_1_bss_C20[idx], &pos);
    Hu3DModelRotGet(lbl_1_bss_C20[idx], &rot);
    fn_1_CB90(idx, 1, 8.0f, 0x40000001);
    while (1) {
        rot.y += 6.0f;
        if (rot.y >= 180.0f) {
            break;
        }
        Hu3DModelRotSetV(lbl_1_bss_C20[idx], &rot);
        HuPrcVSleep();
    }
    rot.y = 180.0f;
    Hu3DModelRotSetV(lbl_1_bss_C20[idx], &rot);
    if (lbl_1_bss_C90[3] != 0 && lbl_1_bss_C90[4] != 0 && idx >= 0 && idx <= 3) {
        fn_1_CB90(idx, 0, 8.0f, 0x40000001);
        HuPrcSleep(60);
    }
    fn_1_CB90(idx, 2, 8.0f, 0);
    height = t = 0.0f;
    while (1) {
        height = 150.0 * sin(M_PI * t / 180.0);
        if (pos.y + height < 0.0f) {
            break;
        }
        pos.z -= 5.0f;
        t += 3.0f;
        Hu3DModelPosSet(lbl_1_bss_C20[idx], pos.x, pos.y + height, pos.z);
        HuPrcVSleep();
    }
    pos.y = 0.0f;
    Hu3DModelPosSet(lbl_1_bss_C20[idx], pos.x, pos.y, pos.z);
    fn_1_CB90(idx, 0, 8.0f, 0x40000001);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Loads the sprite animations and builds the nine sprite groups used by the screens. */
void fn_1_3DF4(void)
{
    BDR_SPRITE_INFO *desc;
    s16 i;

    for (i = 0; i < 30; i++) {
        lbl_1_bss_D7C[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_618[i], BDR_HEAP_NUM, HEAP_DATA));
    }
    for (i = 0; i < 9; i++) {
        lbl_1_bss_D6A[i] = HuSprGrpCreate(lbl_1_data_2C4[i]);
    }
    i = 0;
    desc = lbl_1_data_2D8;
    while (i < 26) {
        lbl_1_bss_D36[i] = HuSprCreate(lbl_1_bss_D7C[desc->animNo], desc->priority + 6000, desc->bank);
        HuSprGrpMemberSet(lbl_1_bss_D6A[desc->groupNo], desc->memberNo, lbl_1_bss_D36[i]);
        HuSprPosSet(lbl_1_bss_D6A[desc->groupNo], desc->memberNo, desc->pos.x, desc->pos.y);
        HuSprScaleSet(lbl_1_bss_D6A[desc->groupNo], desc->memberNo, desc->scale.x, desc->scale.y);
        HuSprZRotSet(lbl_1_bss_D6A[desc->groupNo], desc->memberNo, desc->zRot);
        i++;
        desc++;
    }
    for (i = 0; i < 9; i++) {
        HuSprGrpDrawNoSet(lbl_1_bss_D6A[i], 64);
        fn_1_175A4(lbl_1_bss_D6A[i], HUSPR_ATTR_DISPOFF);
    }
    HuSprGrpDrawNoSet(lbl_1_bss_D6A[4], 0);
    HuSprExecLayerSet(64, 2);
}

/* Result table columns: X(width, BDR_ENTRY field, GwPlayer byte offset). */
#define BDR_ENTRY_COLUMNS(X) \
    X(unk_06, star) \
    X(scores[14], handicap) \
    X(unk_08, coin) \
    X(votes[0], coinTotalMg) \
    X(votes[1], capsuleUseNum) \
    X(votes[2], hatenaMasuNum) \
    X(votes[3], walkTotal) \
    X(unk_12[0], unk3E) \
    X(unk_12[1], redMasuNum) \
    X(scores[0], star) \
    X(scores[1], coin) \
    X(scores[2], coinTotalMg) \
    X(scores[3], unk3E) \
    X(scores[4], capsuleUseNum) \
    X(scores[5], walkTotal) \
    X(scores[6], blueMasuNum) \
    X(scores[7], redMasuNum) \
    X(scores[8], unk1E) \
    X(scores[9], hatenaMasuNum) \
    X(scores[10], duelMasuNum) \
    X(scores[11], micMasuNum) \
    X(scores[12], donkeyMasuNum) \
    X(scores[13], koopaMasuNum)

/* Fills the static work tables at startup: mode flags (bss_C90), player order, slot layout and the result table. */
void fn_1_4050(void)
{
    s16 b;
    s16 i;
    s16 a;
    s16 spare[2];
    u8 *mode = lbl_1_bss_C90;
    BDR_SLOT *slot;
    s16 count;
    s16 order[8];

    mode[0] = GwSystem.boardNo;
    mode[1] = GwSystem.turnMax;
    mode[2] = GwSystem.bonusStarF;
    mode[3] = GwSystem.tagF;
    mode[4] = GwSystem.team;
    if (mode[3] == 1 && mode[4] == 0) {
        b = a = 0;
        for (i = 0; i < 4; i++) {
            if (GwPlayer[i].team == 0) {
                order[b++] = i;
            } else {
                order[2 + a++] = i;
            }
        }
    } else if (mode[3] == 1 && mode[4] == 1) {
        b = a = spare[1] = spare[0] = 0;
        for (i = 0; i < 8; i++) {
            order[i] = i;
        }
    } else {
        for (i = 0; i < 4; i++) {
            order[i] = i;
        }
    }
    for (i = 0; i < 8; i++) {
        lbl_1_bss_9B4[i] = order[i];
    }
    if (!mode[4]) {
        i = 0;
        slot = lbl_1_bss_C30;
        while (i < 4) {
            slot->playerNo = order[i];
            slot->unk_02[0] = GwPlayerConf[slot->playerNo].grp;
            slot->unk_02[1] = GwPlayerConf[slot->playerNo].iscom;
            slot->unk_02[2] = GwPlayerConf[slot->playerNo].dif;
            slot->unk_02[3] = GwPlayerConf[slot->playerNo].charNo;
            slot->padBit = GwPlayerConf[slot->playerNo].padNo;
            *(u32 *)(mode + slot->unk_02[0] * 4 + 0x28) = lbl_1_data_0[slot->unk_02[0]];
            i++;
            slot++;
        }
        for (i = 0; i < 4; i++) {
            *(u32 *)(mode + i * 4 + 8) = lbl_1_data_10[lbl_1_bss_C30[i].unk_02[3]];
        }
    } else {
        i = 0;
        slot = lbl_1_bss_C30;
        while (i < 8) {
            slot->playerNo = order[i];
            slot->unk_02[0] = GwPlayerConf[slot->playerNo].grp;
            slot->unk_02[1] = GwPlayerConf[slot->playerNo].iscom;
            slot->unk_02[2] = GwPlayerConf[slot->playerNo].dif;
            slot->unk_02[3] = GwPlayerConf[slot->playerNo].charNo;
            slot->padBit = GwPlayerConf[slot->playerNo].padNo;
            *(u32 *)(mode + slot->unk_02[0] * 4 + 0x28) = lbl_1_data_0[slot->unk_02[0]];
            i++;
            slot++;
        }
        for (i = 0; i < 8; i++) {
            *(u32 *)(mode + i * 4 + 8) = lbl_1_data_10[lbl_1_bss_C30[i].unk_02[3]];
        }
    }
    if (!mode[3]) {
        for (i = 0; i < 4; i++) {
            lbl_1_bss_9C4[i].unk_00 = i;
            lbl_1_bss_9C4[i].player = 0;
            lbl_1_bss_9C4[i].rank = i;
#define X(f, o) lbl_1_bss_9C4[i].f = GwPlayer[order[i]].o;
            BDR_ENTRY_COLUMNS(X)
#undef X
        }
        return;
    }
    if (!mode[4]) {
        count = 4;
    } else if (mode[4] == 1) {
        count = 8;
    }
    for (i = 0; i < count; i++) {
        lbl_1_bss_9C4[i].unk_06 = 0;
        lbl_1_bss_9C4[i].scores[14] = 0;
    }
    for (i = 0; i < count / 2; i++) {
        lbl_1_bss_9C4[i].unk_00 = order[i * 2];
        lbl_1_bss_9C4[i].rank = i;
        if (!mode[4]) {
            lbl_1_bss_9C4[i].player = GwPlayer[order[i * 2 + 1]].ownerNo;
#define X(f, o) lbl_1_bss_9C4[i].f = GwPlayer[order[i * 2]].o + GwPlayer[order[i * 2 + 1]].o;
            BDR_ENTRY_COLUMNS(X)
#undef X
        } else {
            lbl_1_bss_9C4[i].player = GwPlayer[order[i + 4]].ownerNo;
#define X(f, o) lbl_1_bss_9C4[i].f = GwPlayer[order[i]].o + GwPlayer[order[i + 4]].o;
            BDR_ENTRY_COLUMNS(X)
#undef X
        }
    }
}

/* Object init for the 8 podium host models: loads two model sets with idle motion blends. */
void fn_1_612C(OMOBJ *obj)
{
    s16 i;

    omSetStatBit(obj, 0x100);
    for (i = 0; i < 4; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x3001C, BDR_HEAP_NUM, HEAP_DATA));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DModelLayerSet(obj->mdlId[i], 3);
        Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
        Hu3DModelAttrSet(obj->mdlId[i], 1);
    }
    for (i = 0; i < 4; i++) {
        obj->mdlId[i + 4] = Hu3DModelCreate(HuDataSelHeapReadNum(0x3001B, BDR_HEAP_NUM, HEAP_DATA));
        obj->mtnId[i + 4] = Hu3DMotionIDGet(obj->mdlId[i + 4]);
        Hu3DModelLayerSet(obj->mdlId[i + 4], 3);
        Hu3DMotionShiftSet(obj->mdlId[i + 4], obj->mtnId[i + 4], 0.0f, 0.0f, 0x40000001);
        Hu3DModelAttrSet(obj->mdlId[i + 4], 1);
    }
    obj->objFunc = NULL;
}

/* Kills the 8 models and motions of a work object, then deletes it. */
void fn_1_633C(OMOBJ *obj)
{
    s16 i;

    if (obj) {
        for (i = 0; i < 8; i++) {
            Hu3DMotionKill(obj->mtnId[i]);
            Hu3DModelKill(obj->mdlId[i]);
        }
        omDelObjEx(lbl_1_bss_D20, obj);
    }
    obj = NULL;
}

/* bss_10 state callback: state 0 pops one side's host models in (sine eased drop, spin and scale)
 * and then stops their emitters and parks the score sprites over them; state 1 slides the models
 * and score sprites into their final spots. Always re-aims the emitters at the models. */
void fn_1_63CC(OMOBJ *obj)
{
    s16 spriteX[3] = { -28, 0, 28 };
    Vec pos;
    Vec pos2d;
    u8 *mode = lbl_1_bss_C90;
    s16 i;
    s16 j;
    s16 n;
    s16 side;
    s16 teams;

    if (lbl_1_bss_D18 == BDR_MODE_SINGLE) {
        teams = 0;
        n = 4;
        side = obj->work[3];
    } else if (lbl_1_bss_D18 == BDR_MODE_TAG) {
        teams = 1;
        n = 2;
        side = obj->work[3];
    } else if (lbl_1_bss_D18 == BDR_MODE_TEAM8) {
        teams = 1;
        n = 4;
        side = obj->work[3];
    }
    switch (obj->work[2]) {
        case 0:
            for (i = 0; i < n; i++) {
                Hu3DModelPosGet(obj->mdlId[i + side * 4], &pos);
                pos.y = fn_1_1721C(0.0f, 375.0f, (u32)obj->work[0], (u32)obj->work[1]);
                Hu3DModelPosSetV(obj->mdlId[i + side * 4], &pos);
                Hu3DModelRotGet(obj->mdlId[i + side * 4], &pos);
                pos.y = fn_1_1721C(-1080.0f, 0.0f, (u32)obj->work[0], (u32)obj->work[1]);
                Hu3DModelRotSetV(obj->mdlId[i + side * 4], &pos);
                if (side == 0) {
                    pos.x = pos.y = pos.z = fn_1_1721C(0.0f, 1.0f, (u32)obj->work[0], (u32)obj->work[1]);
                } else {
                    pos.x = pos.y = pos.z = fn_1_1721C(0.0f, 0.9f, (u32)obj->work[0], (u32)obj->work[1]);
                }
                Hu3DModelScaleSetV(obj->mdlId[i + side * 4], &pos);
            }
            if (++obj->work[0] > obj->work[1]) {
                obj->work[0] = 0;
                obj->work[1] = 10;
                obj->work[2] = 1;
                for (i = 0; i < n; i++) {
                    fn_1_1CB20(i);
                    Hu3DModelPosGet(obj->mdlId[i + side * 4], &pos);
                    Hu3D3Dto2D(&pos, 1, &pos2d);
                    HuSprGrpPosSet(lbl_1_bss_D6A[i + 5], pos2d.x, pos2d.y);
                }
            }
            break;
        case 1:
            for (i = 0; i < n; i++) {
                Hu3DModelPosGet(obj->mdlId[i + side * 4], &pos);
                if (mode[3] == 1 && mode[4] == 1) {
                    pos.x = fn_1_1721C(lbl_1_data_40[i + 6].x, lbl_1_data_40[i + 6].x, (u32)obj->work[0], (u32)obj->work[1]);
                } else if (mode[3] == 1 && mode[4] == 0) {
                    pos.x = fn_1_1721C(lbl_1_data_40[i + 4].x, lbl_1_data_40[i + 4].x, (u32)obj->work[0], (u32)obj->work[1]);
                } else {
                    pos.x = fn_1_1721C(lbl_1_data_40[i].x, lbl_1_data_40[i].x, (u32)obj->work[0], (u32)obj->work[1]);
                }
                pos.y = fn_1_1721C(375.0f, 395.0f, (u32)obj->work[0], (u32)obj->work[1]);
                Hu3DModelPosSetV(obj->mdlId[i + side * 4], &pos);
                for (j = 0; j < 3; j++) {
                    pos.x = fn_1_1721C(0.0f, spriteX[j], (u32)obj->work[0], (u32)obj->work[1]);
                    pos.y = fn_1_1721C(0.0f, 40.0f, (u32)obj->work[0], (u32)obj->work[1]);
                    HuSprPosSet(lbl_1_bss_D6A[i + 5], j, pos.x, pos.y);
                }
            }
            if (++obj->work[0] > obj->work[1]) {
                obj->objFunc = NULL;
            }
            break;
    }
    for (i = 0; i < n; i++) {
        Hu3DModelPosGet(obj->mdlId[i + side * 4], &pos);
        fn_1_1CB9C(i, -1, &pos, -1.0f, NULL);
    }
}

/* Object init for the podium hosts: places one side's four models by player count, hides them,
 * starts their emitters and shows the score sprites, then hands off to fn_1_63CC. */
void fn_1_6C4C(s16 side)
{
    s16 tallyA[4];
    s16 tallyB[4];
    Vec pos;
    OMOBJ *obj = lbl_1_bss_10;
    u8 *mode = lbl_1_bss_C90;
    s16 i;
    s16 j;
    s16 n;
    s16 teams;

    if (lbl_1_bss_D18 == BDR_MODE_SINGLE) {
        teams = 0;
        n = 4;
    } else if (lbl_1_bss_D18 == BDR_MODE_TAG) {
        teams = 1;
        n = 2;
    } else if (lbl_1_bss_D18 == BDR_MODE_TEAM8) {
        teams = 1;
        n = 4;
    }
    i = 0;
    while (i < n) {
        tallyA[i] = lbl_1_bss_9C4[i].unk_06;
        tallyB[i] = lbl_1_bss_9C4[i].unk_08;
        i++;
    }
    obj->work[0] = 0;
    obj->work[1] = 50;
    obj->work[2] = 0;
    obj->work[3] = side;
    i = 0;
    while (i < n) {
        if (mode[3] == 1 && mode[4] == 1) {
            Hu3DModelPosSet(obj->mdlId[i + side * 4], lbl_1_data_40[i + 6].x, 0.0f, lbl_1_data_40[i + 6].z - 20.0f);
        } else if (mode[3] == 1 && mode[4] == 0) {
            Hu3DModelPosSet(obj->mdlId[i + side * 4], lbl_1_data_40[i + 4].x, 0.0f, lbl_1_data_40[i + 4].z - 20.0f);
        } else {
            Hu3DModelPosSet(obj->mdlId[i + side * 4], lbl_1_data_40[i].x, 0.0f, lbl_1_data_40[i].z - 20.0f);
        }
        Hu3DModelScaleSet(obj->mdlId[i + side * 4], 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrReset(obj->mdlId[i + side * 4], 1);
        {
            GXColor color = { 0xFF, 0xFF, 0xFF, 0x00 };

            Hu3DModelPosGet(obj->mdlId[i + side * 4], &pos);
            fn_1_1C998(i, 1, &pos, 50.0f, (u8 *)&color);
        }
        j = 0;
        while (j < 3) {
            HuSprPosSet(lbl_1_bss_D6A[i + 5], j, 0.0f, 0.0f);
            j++;
        }
        HuSprGrpPosSet(lbl_1_bss_D6A[i + 5], 0.0f, -1000.0f);
        HuSprGrpScaleSet(lbl_1_bss_D6A[i + 5], 1.0f, 1.0f);
        fn_1_17624(lbl_1_bss_D6A[i + 5], 4);
        if (side == 0) {
            fn_1_176A4(lbl_1_bss_D6A[i + 5], 0, tallyA[i]);
        } else {
            fn_1_176A4(lbl_1_bss_D6A[i + 5], 0, tallyB[i]);
        }
        i++;
    }
    obj->objFunc = fn_1_63CC;
}

/* bss_10 state callback, second phase: state 0 slides one side's host models up and the score sprites to their spots,
 * then starts the emitters; state 1 drops and spins the models out and stops the emitters. */
void fn_1_7160(OMOBJ *obj)
{
    s16 spriteX[3] = { -20, 0, 20 };
    Vec pos;
    Vec pos2;
    u8 *mode;
    s16 i;
    s16 j;
    s16 n;
    s16 side;
    s16 teams;

    mode = lbl_1_bss_C90;
    if (!lbl_1_bss_C90[3]) {
        teams = 0;
        n = 4;
        side = obj->work[3];
    } else {
        if (lbl_1_bss_C90[4]) {
            n = 4;
        } else {
            n = 2;
        }
        teams = 1;
        side = obj->work[3];
    }
    switch (obj->work[2]) {
        case 0:
            for (i = 0; i < n; i++) {
                Hu3DModelPosGet(obj->mdlId[i + side * 4], &pos);
                if (mode[3] == 1 && mode[4] == 1) {
                    pos.x = fn_1_17304(lbl_1_data_40[i + 6].x, lbl_1_data_40[i + 6].x, (u32)obj->work[0], (u32)obj->work[1]);
                } else if (mode[3] == 1 && mode[4] == 0) {
                    pos.x = fn_1_17304(lbl_1_data_40[i + 4].x, lbl_1_data_40[i + 4].x, (u32)obj->work[0], (u32)obj->work[1]);
                } else {
                    pos.x = fn_1_17304(lbl_1_data_40[i].x, lbl_1_data_40[i].x, (u32)obj->work[0], (u32)obj->work[1]);
                }
                pos.y = fn_1_1721C(395.0f, 375.0f, (u32)obj->work[0], (u32)obj->work[1]);
                Hu3DModelPosSetV(obj->mdlId[i + side * 4], &pos);
                for (j = 0; j < 3; j++) {
                    pos.x = fn_1_17304(spriteX[j], 0.0f, (u32)obj->work[0], (u32)obj->work[1]);
                    pos.y = fn_1_17304(30.0f, 0.0f, (u32)obj->work[0], (u32)obj->work[1]);
                    HuSprPosSet(lbl_1_bss_D6A[i + 5], j, pos.x, pos.y);
                }
            }
            if (++obj->work[0] > obj->work[1]) {
                obj->work[0] = 0;
                obj->work[1] = 50;
                obj->work[2] = 1;
                for (i = 0; i < n; i++) {
                    GXColor color = { 0xFF, 0xFF, 0xFF, 0x00 };

                    Hu3DModelPosGet(obj->mdlId[i + side * 4], &pos2);
                    fn_1_1C998(i, 1, &pos2, 50.0f, (u8 *)&color);
                }
                for (i = 0; i < n; i++) {
                    fn_1_175A4(lbl_1_bss_D6A[i + 5], 4);
                }
            }
            break;
        case 1:
            for (i = 0; i < n; i++) {
                Hu3DModelPosGet(obj->mdlId[i + side * 4], &pos);
                pos.y = fn_1_17304(375.0f, 800.0f, (u32)obj->work[0], (u32)obj->work[1]);
                Hu3DModelPosSetV(obj->mdlId[i + side * 4], &pos);
                Hu3DModelRotGet(obj->mdlId[i + side * 4], &pos);
                pos.y = fn_1_17304(0.0f, 1080.0f, (u32)obj->work[0], (u32)obj->work[1]);
                Hu3DModelRotSetV(obj->mdlId[i + side * 4], &pos);
            }
            if (++obj->work[0] > obj->work[1]) {
                obj->objFunc = NULL;
                for (i = 0; i < n; i++) {
                    Hu3DModelAttrSet(obj->mdlId[i + side * 4], 1);
                    fn_1_1CB20(i);
                }
            }
            break;
    }
    for (i = 0; i < n; i++) {
        Hu3DModelPosGet(obj->mdlId[i + side * 4], &pos);
        fn_1_1CB9C(i, -1, &pos, -1.0f, NULL);
    }
}

void fn_1_7938(void)
{
    OMOBJ *obj = lbl_1_bss_10;

    obj->work[0] = 0;
    obj->work[1] = 10;
    obj->work[2] = 0;
    obj->objFunc = fn_1_7160;
}

/* Manager object for the ranking stage: picks the three bonus star slots from GwSystem.unkB,
 * then creates the 3 podium models, 4 backdrop models and 3 glow models. */
void fn_1_797C(OMOBJ *obj)
{
    HSF_OBJECT *hobj;
    s16 count;
    s32 j;
    s16 mask;
    HSF_OBJECT *cur;
    s32 objNum;
    s16 i;

    omSetStatBit(obj, 0x100);
    mask = GwSystem.unkB;
    if (mask == 0) {
        OSReport(lbl_1_data_855);
        lbl_1_bss_D30[0] = 1;
        lbl_1_bss_D30[1] = 2;
        lbl_1_bss_D30[2] = 4;
    } else {
        i = count = 0;
        do {
            if ((1 << i) & mask) {
                lbl_1_bss_D30[count] = i;
                count++;
                if (count >= 3) {
                    break;
                }
            }
            i++;
        } while (i < 6);
    }
    for (i = 0; i < 3; i++) {
        obj->mdlId[i] = lbl_1_bss_D2A[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_690[lbl_1_bss_D30[i]], BDR_HEAP_NUM, HEAP_DATA));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DModelPosSetV(obj->mdlId[i], &((Vec *)lbl_1_data_6C0)[i]);
        Hu3DModelScaleSet(obj->mdlId[i], 0.0f, 0.0f, 0.0f);
        Hu3DModelLayerSet(obj->mdlId[i], 1);
        Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
        Hu3DModelAttrSet(obj->mdlId[i], 1);
        objNum = Hu3DData[obj->mdlId[i]].hsf->objectNum;
        hobj = Hu3DData[obj->mdlId[i]].hsf->object;
        for (j = 0; j < objNum; j++, hobj++) {
            cur = hobj;
            if (cur->type == 2) {
                cur->flags |= 0x400000;
            }
        }
        Hu3DBloomSet(1);
        Hu3DBloomFadeSet(1);
        Hu3DBloomPowerSet(0.45f);
    }
    for (i = 0; i < 4; i++) {
        obj->mdlId[i + 3] = Hu3DModelCreate(HuDataSelHeapReadNum(0x3001C, BDR_HEAP_NUM, HEAP_DATA));
        obj->mtnId[i + 3] = Hu3DMotionIDGet(obj->mdlId[i + 3]);
        Hu3DModelLayerSet(obj->mdlId[i + 3], 1);
        Hu3DMotionShiftSet(obj->mdlId[i + 3], obj->mtnId[i + 3], 0.0f, 0.0f, 0x40000001);
        Hu3DModelAttrSet(obj->mdlId[i + 3], 1);
        Hu3DModelScaleSet(obj->mdlId[i + 3], 0.5f, 0.5f, 0.5f);
    }
    for (i = 0; i < 3; i++) {
        obj->mdlId[i + 7] = lbl_1_bss_D24[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_6A8[lbl_1_bss_D30[i]], BDR_HEAP_NUM, HEAP_DATA));
        obj->mtnId[i + 7] = Hu3DMotionIDGet(obj->mdlId[i + 7]);
        Hu3DModelPosSetV(obj->mdlId[i + 7], &((Vec *)lbl_1_data_6C0)[i]);
        Hu3DModelScaleSet(obj->mdlId[i + 7], 0.0f, 0.0f, 0.0f);
        Hu3DModelLayerSet(obj->mdlId[i + 7], 1);
        Hu3DMotionShiftSet(obj->mdlId[i + 7], obj->mtnId[i + 7], 0.0f, 0.0f, 0x40000001);
        Hu3DModelAttrSet(obj->mdlId[i + 7], 0x40000001);
        Hu3DModelAttrSet(obj->mdlId[i + 7], 1);
    }
    obj->objFunc = NULL;
}

/* Pops the labels in: scales both label sets with a sine ease, then snaps to full size. */
void fn_1_7F80(void)
{
    f32 t = 0.0f;
    f32 scale;
    s32 i;

    while (1) {
        scale = 1.5 * sin(M_PI * t / 180.0);
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrReset(lbl_1_bss_D2A[i], 1);
            Hu3DModelAttrReset(lbl_1_bss_D24[i], 1);
            Hu3DModelScaleSet(lbl_1_bss_D2A[i], scale, scale, scale);
            Hu3DModelScaleSet(lbl_1_bss_D24[i], scale, scale, scale);
        }
        t += 4.5f;
        if (t >= 90.0f) {
            break;
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 3; i++) {
        Hu3DModelScaleSet(lbl_1_bss_D2A[i], 1.5f, 1.5f, 1.5f);
        Hu3DModelScaleSet(lbl_1_bss_D24[i], 1.5f, 1.5f, 1.5f);
    }
}

/* Bobs the label models up and down on a sine ease, then hides them. */
void fn_1_8158(void)
{
    Vec pos[3];
    f32 t = 0.0f;
    f32 height;
    s32 i;

    for (i = 0; i < 3; i++) {
        Hu3DModelPosGet(lbl_1_bss_D2A[i], &pos[i]);
        Hu3DModelPosGet(lbl_1_bss_D24[i], &pos[i]);
    }
    while (1) {
        height = 500.0 * sin(M_PI * t / 180.0);
        for (i = 0; i < 3; i++) {
            Hu3DModelPosSet(lbl_1_bss_D2A[i], pos[i].x, height + pos[i].y, pos[i].z);
            Hu3DModelPosSet(lbl_1_bss_D24[i], pos[i].x, height + pos[i].y, pos[i].z);
        }
        t += 3.0f;
        if (t >= 90.0f) {
            break;
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 3; i++) {
        Hu3DModelAttrSet(lbl_1_bss_D2A[i], 1);
        Hu3DModelAttrSet(lbl_1_bss_D24[i], 1);
    }
}

/* Finds the highest tally for `slot` among the active entries. Sets a bit in *mask for each
 * entry that ties for the top and returns how many did (0 when nobody scored). */
s32 fn_1_835C(s16 slot, u8 *mask)
{
    s16 tally[8];
    s16 n;
    s16 best = 0;
    s32 count = 0;
    s16 i;

    if (!lbl_1_bss_C90[3]) {
        n = 4;
    } else if (lbl_1_bss_C90[4]) {
        n = 4;
    } else {
        n = 2;
    }
    i = 0;
    while (i < n) {
        tally[i] = lbl_1_bss_9C4[i].votes[slot];
        i++;
    }
    *mask = 0;
    i = 0;
    best = 0;
    while (i < n) {
        if (best <= tally[i]) {
            best = tally[i];
        }
        i++;
    }
    i = 0;
    while (i < n) {
        if (best == tally[i]) {
            count++;
            *mask |= 1 << i;
        }
        i++;
    }
    if (best == 0) {
        count = 0;
        *mask = 0;
    }
    return count;
}

void fn_1_84E4(void)
{
    OMOBJ *obj = lbl_1_bss_14;

    do {
        HuPrcVSleep();
    } while (obj->objFunc != NULL);
}

/* Rank reveal emblem object update (bss_14): state 0 flies the emblem in along a Bezier path with a spin, state 1 waits, state 2 spins out the four trailing models with particles. */
void fn_1_8528(OMOBJ *obj)
{
    BDR_MOVE_WORK *work = &lbl_1_bss_7D8[obj->work[3]];
    BDR_MOVE_WORK *sub;
    Vec position;
    Vec scale;
    Vec particlePos;
    s16 i;

    switch (work->state) {
        case 0:
            fn_1_1794C(&position, &work->current, &work->middle, &work->target, fn_1_17A60(0.0f, 1.0f, work->time, work->duration));
            Hu3DModelPosSetV(obj->mdlId[obj->work[3]], &position);
            Hu3DModelPosSetV(obj->mdlId[obj->work[3] + 7], &position);
            Hu3DModelRotSet(obj->mdlId[obj->work[3]], 0.0f, fn_1_17A60(work->unk_30, 1080.0f, work->time, work->duration), 0.0f);
            Hu3DModelRotSet(obj->mdlId[obj->work[3] + 7], 0.0f, fn_1_17A60(work->unk_30, 1080.0f, work->time, work->duration), 0.0f);
            if ((work->time += 1.0f) > work->duration) {
                work->state = 1;
                work->time = 0.0f;
                work->duration = 60.0f;
                if (!obj->work[2]) {
                    obj->objFunc = NULL;
                }
            }
            break;
        case 1:
            if ((work->time += 1.0f) > work->duration) {
                work->state = 2;
                work->time = 0.0f;
                work->duration = 150.0f;
                i = 0;
                sub = &lbl_1_bss_7D8[3];
                while (i < 4) {
                    if (sub->state) {
                        Hu3DModelPosGet(obj->mdlId[obj->work[3]], &position);
                        Hu3DModelPosSetV(obj->mdlId[i + 3], &position);
                        Hu3DModelScaleSet(obj->mdlId[i + 3], 0.5f, 0.5f, 0.5f);
                        Hu3DModelAttrReset(obj->mdlId[i + 3], 1);
                        {
                            GXColor color = { 0xFF, 0xFF, 0xFF, 0x00 };

                            Hu3DModelPosGet(obj->mdlId[i + 3], &particlePos);
                            fn_1_1C998(i, 1, &particlePos, 50.0f, (u8 *)&color);
                        }
                        fn_1_17A50(&sub->current, position.x, position.y, position.z - 25.0f);
                    }
                    i++;
                    sub++;
                }
            }
            break;
        case 2:
            i = 0;
            sub = &lbl_1_bss_7D8[3];
            while (i < 4) {
                if (sub->state) {
                    fn_1_1794C(&position, &sub->current, &sub->middle, &sub->target, fn_1_1721C(0.0f, 1.0f, sub->time, sub->duration - 30.0f));
                    Hu3DModelPosSetV(obj->mdlId[i + 3], &position);
                    Hu3DModelRotGet(obj->mdlId[i + 3], &position);
                    position.y = fn_1_17A60(0.0f, 1440.0f, sub->time, sub->duration - 40.0f);
                    Hu3DModelRotSetV(obj->mdlId[i + 3], &position);
                    Hu3DModelPosGet(obj->mdlId[i + 3], &position);
                    fn_1_1CB9C(i, -1, &position, -1.0f, NULL);
                    if (sub->time > sub->duration - 20.0f) {
                        position.x = position.y = position.z = fn_1_1721C(0.5f, 0.0f, sub->time - (sub->duration - 20.0f), 20.0f);
                        Hu3DModelScaleSetV(obj->mdlId[i + 3], &position);
                    }
                    if ((sub->time += 1.0f) > sub->duration) {
                        Hu3DModelAttrSet(obj->mdlId[i + 3], 1);
                        fn_1_1CB20(i);
                    }
                }
                i++;
                sub++;
            }
            if ((work->time += 1.0f) > work->duration) {
                obj->objFunc = NULL;
            }
            break;
    }
    Hu3DModelPosGet(obj->mdlId[obj->work[3]], &position);
    fn_1_1CB9C((s16)(obj->work[3] + 4), -1, &position, -1.0f, NULL);
}

/* Sets up the emblem rank reveal for the slots in `mask`: average x of the selected slots, entry paths, then fn_1_8528. */
void fn_1_8B2C(s16 count, u8 mask)
{
    BDR_MOVE_WORK *work;
    OMOBJ *obj = lbl_1_bss_14;
    s16 n;
    s16 i;
    f32 x;
    Vec rot;

    work = &lbl_1_bss_7D8[obj->work[3]];
    n = 4;
    x = 0.0f;
    if (lbl_1_bss_C90[3]) {
        if (lbl_1_bss_C90[4]) {
            n = 4;
        } else {
            n = 2;
        }
    }
    work->state = 0;
    work->time = 0.0f;
    work->duration = 60.0f;
    for (i = 0; i < n; i++) {
        if (mask & (1 << i)) {
            if (!lbl_1_bss_C90[3]) {
                x += lbl_1_data_40[i].x;
            } else if (lbl_1_bss_C90[4]) {
                x += lbl_1_data_40[i + 6].x;
            } else {
                x += lbl_1_data_40[i + 4].x;
            }
        }
    }
    if (count) {
        x /= count;
    }
    if (count && count != n) {
        obj->work[2] = 1;
    } else {
        obj->work[2] = 0;
    }
    Hu3DModelPosGet(obj->mdlId[obj->work[3]], &work->current);
    fn_1_17A50(&work->middle, x, 2000.0f, 0.0f);
    fn_1_17A50(&work->target, x, 380.0f, 0.0f);
    Hu3DModelRotGet(obj->mdlId[obj->work[3]], &rot);
    work->unk_30 = rot.y;
    if (obj->work[2]) {
        i = 0;
        work = &lbl_1_bss_7D8[3];
        while (i < n) {
            if (mask & (1 << i)) {
                work->state = 1;
                work->time = 0.0f;
                work->duration = 120.0f;
                if (!lbl_1_bss_C90[3]) {
                    Hu3DModelPosGet(obj->mdlId[obj->work[3]], &work->current);
                    fn_1_17A50(&work->middle, lbl_1_data_40[i].x, 800.0f, 200.0f);
                    fn_1_17A50(&work->target, lbl_1_data_40[i].x, 90.0f, 100.0f);
                } else {
                    Hu3DModelPosGet(obj->mdlId[obj->work[3]], &work->current);
                    if (lbl_1_bss_C90[4]) {
                        fn_1_17A50(&work->middle, lbl_1_data_40[i + 6].x, 800.0f, 250.0f);
                        fn_1_17A50(&work->target, lbl_1_data_40[i + 6].x, 90.0f, 150.0f);
                    } else {
                        fn_1_17A50(&work->middle, lbl_1_data_40[i + 4].x, 800.0f, 250.0f);
                        fn_1_17A50(&work->target, lbl_1_data_40[i + 4].x, 90.0f, 150.0f);
                    }
                }
            }
            i++;
            work++;
        }
    }
    obj->objFunc = fn_1_8528;
}

/* Rank reveal step for one bonus-star slot (called 3 times from fn_1_1BC8): host line, tally of the winners, emblem flight, announce and award. */
void fn_1_8FF0(s16 slot, s16 kind)
{
    u8 count;
    s16 i;
    u8 mask;
    s32 n;
    s16 total;
    OMOBJ *obj;

    fn_1_1DF74(slot);
    fn_1_1E03C(slot, kind);
    HuAudSStreamParamSet(lbl_1_bss_9B0, 0x40, 1000);
    count = fn_1_835C(slot, &mask);
    fn_1_9FD0(kind);
    HuPrcSleep(60);
    lbl_1_bss_998 = HuAudFXPlay(0x15);
    HuPrcSleep(180);
    if (!lbl_1_bss_C90[3]) {
        i = 0;
        n = 0;
        while (i < 4) {
            if (mask & (1 << i)) {
                fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 8 + i * 4), (s32)(s16)n++); // MATCH HACK
            }
            i++;
        }
        switch (count) {
            case 2:
                fn_1_1E0B8(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                break;
            case 3:
                fn_1_1E0B8(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                break;
        }
        fn_1_8B2C(count, mask);
        HuPrcSleep(60);
        if (count == 0 || count == 4) {
            HuAudFXPlay(0x397);
            OSReport(lbl_1_data_86E);
            HuAudFXPlay(0x17);
        } else {
            HuAudFXPlay(0x395);
            OSReport(lbl_1_data_88A);
            HuAudFXPlay(0x16);
        }
        HuAudFXStop(lbl_1_bss_998);
        HuAudSStreamParamSet(lbl_1_bss_9B0, 0x7F, 1000);
        for (i = 0; i < 4; i++) {
            if ((mask & (1 << i)) && count != 4) {
                fn_1_CB90(i, 3, 8.0f, 0);
            }
        }
        HuPrcSleep(60);
        for (i = 0; i < 4; i++) {
            fn_1_CB90(i, 0, 8.0f, 0x40000001);
        }
        i = 0;
        n = 0;
        while (i < 4) {
            if (mask & (1 << i)) {
                fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 8 + i * 4), (s32)(s16)n++); // MATCH HACK
            }
            i++;
        }
        switch (count) {
            case 1:
                fn_1_1E1EC(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                break;
            case 0:
                fn_1_1E1EC(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                break;
            case 2:
                fn_1_1E1EC(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                break;
            case 3:
                fn_1_1E1EC(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                break;
            case 4:
                fn_1_1E1EC(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                break;
        }
        if (count != 0 && count != 4) {
            for (i = 0; i < 4; i++) {
                if (mask & (1 << i)) {
                    lbl_1_bss_9C4[i].unk_06++;
                }
            }
        }
    } else {
        fn_1_8B2C(count, mask);
        HuPrcSleep(60);
        if (lbl_1_bss_C90[4]) {
            if (count == 0 || count == 4) {
                HuAudFXPlay(0x397);
                OSReport(lbl_1_data_86E);
                HuAudFXPlay(0x17);
            } else {
                HuAudFXPlay(0x395);
                OSReport(lbl_1_data_88A);
                HuAudFXPlay(0x16);
            }
        } else {
            if (count == 0 || count == 2) {
                HuAudFXPlay(0x397);
                OSReport(lbl_1_data_86E);
                HuAudFXPlay(0x17);
            } else {
                HuAudFXPlay(0x395);
                OSReport(lbl_1_data_88A);
                HuAudFXPlay(0x16);
            }
        }
        HuAudFXStop(lbl_1_bss_998);
        HuAudSStreamParamSet(lbl_1_bss_9B0, 0x7F, 1000);
        fn_1_9A50(count, mask);
        HuPrcSleep(60);
        if (lbl_1_bss_C90[4]) {
            total = 8;
        } else {
            total = 4;
        }
        for (i = 0; i < total; i++) {
            fn_1_CB90(i, 0, 8.0f, 0x40000001);
        }
        if (lbl_1_bss_C90[4]) {
            if (count == 1) {
                for (i = 0; i < 4; i++) {
                    if (mask & (1 << i)) {
                        fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 8 + i * 4), 0);
                        fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 8 + (i + 4) * 4), 1);
                        fn_1_171BC(lbl_1_data_0[lbl_1_bss_9C4[i].player], 2);
                    }
                }
            } else {
                i = 0;
                n = 0;
                while (i < 4) {
                    if (mask & (1 << i)) {
                        fn_1_171BC(lbl_1_data_0[lbl_1_bss_9C4[i].player], (s32)(s16)n++); // MATCH HACK
                    }
                    i++;
                }
            }
        } else if (count == 1 || count == 0) {
            if (mask & 1) {
                fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 8), 0);
                fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 0xC), 1);
                fn_1_171BC(lbl_1_data_0[lbl_1_bss_9C4[0].player], 2);
            } else {
                fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 0x10), 0);
                fn_1_171BC(*(u32 *)(lbl_1_bss_C90 + 0x14), 1);
                fn_1_171BC(lbl_1_data_0[lbl_1_bss_9C4[1].player], 2);
            }
        }
        switch (count) {
            case 1:
                fn_1_1E1EC(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                break;
            case 0:
                fn_1_1E1EC(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                break;
            case 2:
                if (lbl_1_bss_C90[4]) {
                    fn_1_1E0B8(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                } else {
                    fn_1_1E1EC(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                }
                break;
            case 3:
                fn_1_1E0B8(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                break;
            case 4:
                fn_1_1E1EC(slot, count, lbl_1_bss_C90[3], lbl_1_bss_C90[4]);
                break;
        }
        if (lbl_1_bss_C90[4]) {
            if (count != 0 && count != 4) {
                for (i = 0; i < 4; i++) {
                    if (mask & (1 << i)) {
                        lbl_1_bss_9C4[i].unk_06++;
                    }
                }
            }
        } else if (count == 1) {
            for (i = 0; i < 2; i++) {
                if (mask & (1 << i)) {
                    lbl_1_bss_9C4[i].unk_06++;
                }
            }
        }
    }
    obj = lbl_1_bss_14;
    do {
        HuPrcVSleep();
    } while (obj->objFunc != NULL);
    fn_1_A35C();
    HuAudFXPlay(0x39B);
}

/* Resets the emblem motions for the slots in `mask` (skipped when `a` marks a no-op case for the layout). */
void fn_1_9A50(u8 a, u8 mask)
{
    s32 i;

    if (lbl_1_bss_C90[3]) {
        if (lbl_1_bss_C90[4]) {
            if (a != 4 && a != 0) {
                for (i = 0; i < 4; i++) {
                    if (mask & (1 << i)) {
                        fn_1_CB90(i, 3, 8.0f, 0);
                        fn_1_CB90(i + 4, 3, 8.0f, 0);
                    }
                }
            }
        } else if (a != 2 && a != 0) {
            if (mask & 1) {
                fn_1_CB90(0, 3, 8.0f, 0);
                fn_1_CB90(1, 3, 8.0f, 0);
            } else {
                fn_1_CB90(2, 3, 8.0f, 0);
                fn_1_CB90(3, 3, 8.0f, 0);
            }
        }
    }
}

/* Rank reveal object update: emblem model (and its twin, 7 models on) flies in along a Bezier path while growing, then hovers. */
void fn_1_9BD0(OMOBJ *obj)
{
    BDR_MOVE_WORK *work;
    Vec position;
    Vec target;
    Vec rotation;
    f32 time;
    f32 acceleration;

    work = &lbl_1_bss_7D8[obj->work[3]];
    acceleration = -1.0f;
    switch (work->state) {
    case 0:
        time = fn_1_1721C(0.0f, 1.0f, work->time, work->duration);
        acceleration = 150.0f * time;
        fn_1_1794C(&position, &work->current, &work->middle, &work->target, time);
        Hu3DModelPosSetV(obj->mdlId[obj->work[3]], &position);
        Hu3DModelPosSetV(obj->mdlId[obj->work[3] + 7], &position);
        Hu3DModelScaleSet(obj->mdlId[obj->work[3]], 1.5f * time, 1.5f * time, 1.5f * time);
        Hu3DModelScaleSet(obj->mdlId[obj->work[3] + 7], 1.5f * time, 1.5f * time, 1.5f * time);
        if ((work->time += 1.0f) > work->duration) {
            work->state = 1;
            work->time = 0.0f;
            work->duration = 60.0f;
        }
        break;
    case 1:
        time = fn_1_1721C(0.0f, 30.0f, work->time, work->duration);
        acceleration = -1.0f;
        if ((work->time += 1.0f) > work->duration) {
            work->time = 0.0f;
            work->duration = 60.0f;
        }
        if ((obj->work[0] += 1) > 20) {
            obj->work[0] = 0;
            work->targetX = lbl_1_data_40[rand8() % 4].x;
        }
        Hu3DModelPosGet(obj->mdlId[obj->work[3]], &position);
        target.x = work->targetX;
        target.y = position.y;
        target.z = 0.0f;
        fn_1_17BF8(&position, &target, 30.0f);
        Hu3DModelPosSetV(obj->mdlId[obj->work[3]], &position);
        Hu3DModelPosSetV(obj->mdlId[obj->work[3] + 7], &position);
        Hu3DModelRotGet(obj->mdlId[obj->work[3]], &position);
        position.y -= 20.0f;
        if (position.y > 360.0f) {
            position.y -= 360.0f;
        }
        Hu3DModelRotSetV(obj->mdlId[obj->work[3]], &position);
        Hu3DModelRotSetV(obj->mdlId[obj->work[3] + 7], &position);
        break;
    }
    Hu3DModelPosGet(obj->mdlId[obj->work[3]], &rotation);
    fn_1_1CB9C((s16)(obj->work[3] + 4), -1, &rotation, acceleration, NULL);
}

/* Sets up the rank reveal object for emblem `index`: entry path, hidden scale, particle emitter, then runs fn_1_9BD0. */
void fn_1_9FD0(s16 index)
{
    OMOBJ *obj = lbl_1_bss_14;
    BDR_MOVE_WORK *work = &lbl_1_bss_7D8[index];
    Vec position;

    obj->work[0] = 0;
    obj->work[3] = index;
    work->state = 0;
    work->time = 0.0f;
    work->duration = 60.0f;
    fn_1_17A50(&work->current, 0.0f, 380.0f, -900.0f);
    fn_1_17A50(&work->middle, 0.0f, 380.0f, -600.0f);
    fn_1_17A50(&work->target, 0.0f, 380.0f, -300.0f);
    Hu3DModelScaleSet(obj->mdlId[obj->work[3]], 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(obj->mdlId[obj->work[3] + 7], 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(obj->mdlId[obj->work[3]], 1);
    Hu3DModelAttrReset(obj->mdlId[obj->work[3] + 7], 1);
    Hu3DModelPosGet(obj->mdlId[obj->work[3]], &position);
    fn_1_1C998((s16)(obj->work[3] + 4), 2, &position, 1.0f, (u8 *)&lbl_1_data_6E4[lbl_1_bss_D30[obj->work[3]]]);
    obj->objFunc = fn_1_9BD0;
}

/* Rank reveal exit object update: emblem flies out along a Bezier path, then both models hide and the particles stop. */
void fn_1_A1FC(OMOBJ *obj)
{
    BDR_MOVE_WORK *work = &lbl_1_bss_7D8[obj->work[3]];
    Vec position;

    fn_1_1794C(&position, &work->current, &work->middle, &work->target, fn_1_1721C(0.0f, 1.0f, work->time, work->duration));
    Hu3DModelPosSetV(obj->mdlId[obj->work[3]], &position);
    Hu3DModelPosSetV(obj->mdlId[obj->work[3] + 7], &position);
    if ((work->time += 1.0f) > work->duration) {
        Hu3DModelAttrSet(obj->mdlId[obj->work[3]], 1);
        Hu3DModelAttrSet(obj->mdlId[obj->work[3] + 7], 1);
        obj->objFunc = NULL;
        fn_1_1CB20((s16)(obj->work[3] + 4));
    }
    Hu3DModelPosGet(obj->mdlId[obj->work[3]], &position);
    fn_1_1CB9C((s16)(obj->work[3] + 4), -1, &position, -1.0f, NULL);
}

/* Starts the exit flight of the selected emblem (bss_14) and installs fn_1_A1FC. */
void fn_1_A35C(void)
{
    OMOBJ *obj = lbl_1_bss_14;
    BDR_MOVE_WORK *work = &lbl_1_bss_7D8[obj->work[3]];

    work->state = 0;
    work->time = 0.0f;
    work->duration = 60.0f;
    Hu3DModelPosGet(obj->mdlId[obj->work[3]], &work->current);
    fn_1_17A50(&work->middle, 0.0f, 0.0f, 600.0f);
    fn_1_17A50(&work->target, 0.0f, 500.0f, 1000.0f);
    obj->objFunc = fn_1_A1FC;
}


/* Ranks the entries by unk_06 then unk_08 (ties share a rank) and prints the ranks. */
void fn_1_A44C(void)
{
    static const u32 lbl_1_rodata_170[4] = { 0x0, 0x1, 0x2, 0x3 };
    s32 order[4];
    s32 i;
    s32 j;
    s32 tmp;

    *(BDR_ORDER *)order = *(BDR_ORDER *)lbl_1_rodata_170;
    if (lbl_1_bss_C90[3] == 1 && !lbl_1_bss_C90[4]) {
        if (lbl_1_bss_9C4[0].unk_06 == lbl_1_bss_9C4[1].unk_06) {
            if (lbl_1_bss_9C4[0].unk_08 == lbl_1_bss_9C4[1].unk_08) {
                lbl_1_bss_9C4[0].rank = lbl_1_bss_9C4[1].rank = 0;
            } else if (lbl_1_bss_9C4[0].unk_08 > lbl_1_bss_9C4[1].unk_08) {
                lbl_1_bss_9C4[0].rank = 0;
                lbl_1_bss_9C4[1].rank = 1;
            } else if (lbl_1_bss_9C4[0].unk_08 < lbl_1_bss_9C4[1].unk_08) {
                lbl_1_bss_9C4[0].rank = 1;
                lbl_1_bss_9C4[1].rank = 0;
            }
        } else if (lbl_1_bss_9C4[0].unk_06 > lbl_1_bss_9C4[1].unk_06) {
            lbl_1_bss_9C4[0].rank = 0;
            lbl_1_bss_9C4[1].rank = 1;
        } else {
            lbl_1_bss_9C4[0].rank = 1;
            lbl_1_bss_9C4[1].rank = 0;
        }
        for (i = 0; i < 2; i++) {
            OSReport(lbl_1_data_845, lbl_1_bss_9C4[i].rank);
        }
    } else {
        for (i = 0; i < 4; i++) {
            for (j = i; j < 4; j++) {
                if (lbl_1_bss_9C4[order[j]].unk_06 >= lbl_1_bss_9C4[order[i]].unk_06) {
                    tmp = order[i];
                    order[i] = order[j];
                    order[j] = tmp;
                }
            }
        }
        for (i = 0; i < 4; i++) {
            for (j = i; j < 4; j++) {
                if (lbl_1_bss_9C4[order[j]].unk_06 == lbl_1_bss_9C4[order[i]].unk_06
                    && lbl_1_bss_9C4[order[j]].unk_08 >= lbl_1_bss_9C4[order[i]].unk_08) {
                    tmp = order[i];
                    order[i] = order[j];
                    order[j] = tmp;
                }
            }
        }
        j = 0;
        lbl_1_bss_9C4[order[0]].rank = j;
        for (i = 1; i < 4; i++) {
            j++;
            lbl_1_bss_9C4[order[i]].rank = j;
            if (lbl_1_bss_9C4[order[i]].unk_06 == lbl_1_bss_9C4[order[i - 1]].unk_06
                && lbl_1_bss_9C4[order[i]].unk_08 == lbl_1_bss_9C4[order[i - 1]].unk_08) {
                lbl_1_bss_9C4[order[i]].rank = lbl_1_bss_9C4[order[i - 1]].rank;
            }
        }
        for (i = 0; i < 4; i++) {
            OSReport(lbl_1_data_845, lbl_1_bss_9C4[i].rank);
        }
    }
}

/* Object init for the backdrop prop models: 4 animated, 9 posed on a fixed motion time. */
void fn_1_A978(OMOBJ *obj)
{
    s16 i;

    omSetStatBit(obj, 0x100);
    for (i = 0; i < 4; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x30029, BDR_HEAP_NUM, HEAP_DATA));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DModelLayerSet(obj->mdlId[i], 1);
        Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
        Hu3DModelAttrSet(obj->mdlId[i], 1);
    }
    for (i = 0; i < 9; i++) {
        obj->mdlId[i + 4] = Hu3DModelCreate(HuDataSelHeapReadNum(0x30044 + i, BDR_HEAP_NUM, HEAP_DATA));
        obj->mtnId[i + 4] = Hu3DMotionIDGet(obj->mdlId[i + 4]);
        Hu3DModelLayerSet(obj->mdlId[i + 4], 1);
        Hu3DMotionSpeedSet(obj->mdlId[i + 4], 0.0f);
        Hu3DMotionTimeSet(obj->mdlId[i + 4], 0.5f);
        Hu3DModelAttrSet(obj->mdlId[i + 4], 1);
    }
    fn_1_ACAC(obj);
    obj->objFunc = NULL;
}

/* Object init for the two rows of 11 hidden models. */
void fn_1_AB90(OMOBJ *obj)
{
    s16 i;
    s16 j;

    omSetStatBit(obj, 0x100);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 11; j++) {
            if (j == 10) {
                obj->mdlId[i * 11 + j] = Hu3DModelCreate(HuDataSelHeapReadNum(0x30044, BDR_HEAP_NUM, HEAP_DATA));
            } else {
                obj->mdlId[i * 11 + j] = Hu3DModelCreate(HuDataSelHeapReadNum(0x30043 + j, BDR_HEAP_NUM, HEAP_DATA));
            }
            Hu3DModelAttrSet(obj->mdlId[i * 11 + j], 1);
        }
    }
    obj->objFunc = NULL;
}

/* Builds a height-normalized vertex copy for each of the 9 prop models. */
void fn_1_ACAC(OMOBJ *obj)
{
    HU3D_MODEL *model = NULL;
    HSF_DATA *hsf = NULL;
    HSF_OBJECT *hobj = NULL;
    HuVecF *src;
    BDR_TINT_VTX *dst;
    BDR_TINT_VTX *buf;
    f32 range;
    f32 maxY;
    f32 minY;
    s16 size;
    s16 i;
    s16 j;
    s16 k;

    for (i = 0; i < 9; i++) {
        model = &Hu3DData[obj->mdlId[i + 4]];
        hsf = model->hsf;
        hobj = hsf->object;
        minY = 9999.0f;
        maxY = 0.0f;
        for (j = 0; j < hsf->objectNum; j++) {
            if (hobj->type == 2) {
                size = hobj->mesh.vertex->count << 4;
                src = hobj->mesh.vertex->positions;
                k = 0;
                while (k < hobj->mesh.vertex->count) {
                    if (src->y > maxY) {
                        maxY = src->y;
                    }
                    if (src->y < minY) {
                        minY = src->y;
                    }
                    k++;
                    src++;
                }
                range = maxY - minY;
                buf = HuMemDirectMallocNum(HEAP_DATA, size, BDR_HEAP_NUM);
                dst = buf;
                src = hobj->mesh.vertex->positions;
                k = 0;
                while (k < hobj->mesh.vertex->count) {
                    dst->pos = *src;
                    dst->height = (src->y - minY) / range;
                    k++;
                    src++;
                    dst++;
                }
                lbl_1_bss_708[i].tint = buf;
                break;
            }
        }
    }
    fn_1_AE90();
}

/* Shuffles a draw order of nine entries and assigns the first four to the order slots. */
void fn_1_AE90(void)
{
    s16 picked[9];
    s16 pool[9];
    s16 i;
    s16 j;

    for (i = 0; i < 9; i++) {
        pool[i] = i;
    }
    for (i = 0; i < 9; i++) {
        j = rand8() % (9 - i);
        picked[i] = pool[j];
        pool[j] = pool[8 - i];
    }
    for (i = 0; i < 4; i++) {
        lbl_1_bss_798[i].order = picked[i];
        OSReport(lbl_1_data_8A0, lbl_1_bss_798[i].order);
    }
    OSReport(lbl_1_data_8A5);
    if (lbl_1_bss_C90[3] == 1 && lbl_1_bss_798[0].order + lbl_1_bss_798[1].order == lbl_1_bss_798[2].order + lbl_1_bss_798[3].order) {
        if (rand8() % 2 == 0) {
            lbl_1_bss_798[0].order = 7;
            lbl_1_bss_798[1].order = 8;
            lbl_1_bss_798[2].order = 5;
            lbl_1_bss_798[3].order = 4;
        } else {
            lbl_1_bss_798[0].order = 4;
            lbl_1_bss_798[1].order = 6;
            lbl_1_bss_798[2].order = 5;
            lbl_1_bss_798[3].order = 8;
        }
    }
}

/* Places the two-digit counter models for one side (ones digit and optional tens digit). */
void fn_1_B0C4(s16 side, s16 value)
{
    OMOBJ *obj = lbl_1_bss_1C;
    Vec pos[2] = { { -180.0f, 320.0f, 0.0f }, { 180.0f, 320.0f, 0.0f } };
    s16 tens;
    s16 ones;

    value += 2;
    tens = value / 10;
    ones = value % 10;
    if (tens >= 1) {
        Hu3DModelPosSet(obj->mdlId[side * 11 + 10], pos[side].x - 55.0f, pos[side].y, pos[side].z);
        Hu3DModelAttrReset(obj->mdlId[side * 11 + 10], 1);
        Hu3DModelPosSet(obj->mdlId[ones + side * 11], 55.0f + pos[side].x, pos[side].y, pos[side].z);
        Hu3DModelAttrReset(obj->mdlId[ones + side * 11], 1);
    } else {
        Hu3DModelPosSet(obj->mdlId[ones + side * 11], pos[side].x, pos[side].y, pos[side].z);
        Hu3DModelAttrReset(obj->mdlId[ones + side * 11], 1);
    }
}

void fn_1_B324(void)
{
    OMOBJ *obj = lbl_1_bss_1C;
    s16 i;

    for (i = 0; i < 22; i++) {
        Hu3DModelAttrSet(obj->mdlId[i], 1);
    }
}

/* Kills the two rows of 11 models of a work object, then deletes it. */
void fn_1_B38C(OMOBJ *obj)
{
    s16 j;
    s16 i;

    if (obj) {
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 11; j++) {
                Hu3DModelKill(obj->mdlId[i * 11 + j]);
            }
        }
        omDelObjEx(lbl_1_bss_D20, obj);
    }
    obj = NULL;
}

/* Starts the slide-in of prop (index - 1) toward pos. */
void fn_1_B434(OMOBJ *obj, s16 index, Vec *pos)
{
    index--;
    lbl_1_bss_708[index].state = 1;
    lbl_1_bss_708[index].time = 0.0f;
    lbl_1_bss_708[index].duration = 30.0f;
    Hu3DModelPosSetV(obj->mdlId[index + 4], pos);
}

/* Animates the nine prop models: spins them in with a sine ease, bends the vertices between two rotations by height. */
void fn_1_B4F0(OMOBJ *obj)
{
    HU3D_MODEL *model = NULL;
    HSF_DATA *hsf = NULL;
    HSF_OBJECT *hobj = NULL;
    HSF_BUFFER *vertex;
    BDR_TINT_VTX *tint;
    HuVecF *dst;
    Mtx rotB;
    Mtx rotA;
    HuVecF outB;
    HuVecF outA;
    HuVecF pos;
    f32 ease;
    f32 angle;
    s16 i;
    s16 k;
    s16 j;

    i = 0;
    while (i < 9) {
        if (lbl_1_bss_708[i].state == 1) {
            model = &Hu3DData[obj->mdlId[i + 4]];
            hsf = model->hsf;
            hobj = hsf->object;
            Hu3DModelAttrReset(obj->mdlId[i + 4], 1);
            ease = fn_1_1721C(0.0f, 1.0f, lbl_1_bss_708[i].time, lbl_1_bss_708[i].duration);
            angle = 450.0f * ease;
            if (angle > 360.0f) {
                angle = 360.0f;
            }
            PSMTXRotRad(rotA, 'y', 0.017453292f * angle);
            angle = 450.0f * ease - 90.0f;
            if (angle < 0.0f) {
                angle = 0.0f;
            }
            PSMTXRotRad(rotB, 'y', 0.017453292f * angle);
            ease = fn_1_173FC(350.0f, 500.0f, lbl_1_bss_708[i].time, lbl_1_bss_708[i].duration);
            Hu3DModelPosGet(obj->mdlId[i + 4], &pos);
            pos.y = ease;
            Hu3DModelPosSetV(obj->mdlId[i + 4], &pos);
            if ((lbl_1_bss_708[i].time += 1.0f) > lbl_1_bss_708[i].duration) {
                lbl_1_bss_708[i].state = 0;
            }
            for (k = 0; k < hsf->objectNum; k++) {
                if (hobj->type == 2) {
                    tint = lbl_1_bss_708[i].tint;
                    dst = hobj->mesh.vertex->positions;
                    j = 0;
                    while (j < hobj->mesh.vertex->count) {
                        PSMTXMultVec(rotB, &tint->pos, &outB);
                        PSMTXMultVec(rotA, &tint->pos, &outA);
                        dst->x = outB.x + tint->height * (outA.x - outB.x);
                        dst->y = outB.y + tint->height * (outA.y - outB.y);
                        dst->z = outB.z + tint->height * (outA.z - outB.z);
                        j++;
                        dst++;
                        tint++;
                    }
                    DCStoreRangeNoSync(hobj->mesh.vertex->positions, hobj->mesh.vertex->count * sizeof(HuVecF));
                    break;
                }
            }
        }
        i++;
    }
}

/* Frees the tinted vertex copies of all props. */
void fn_1_B8C8(void)
{
    s16 i;

    for (i = 0; i < 9; i++) {
        if (lbl_1_bss_708[i].tint) {
            HuMemDirectFree(lbl_1_bss_708[i].tint);
        }
        lbl_1_bss_708[i].tint = NULL;
    }
}

/* Starts the order slots selected by `mask`: arms the timer and restarts the model motions, then installs fn_1_BA78. */
void fn_1_B95C(u8 mask)
{
    BDR_ORDER_SLOT *slot;
    OMOBJ *obj = lbl_1_bss_18;
    s16 i;

    i = 0;
    slot = lbl_1_bss_798;
    while (i < 4) {
        if (mask & (1 << i)) {
            slot->state = 1;
            slot->time = 0.0f;
            slot->duration = 10.0f;
            Hu3DMotionSpeedSet(obj->mdlId[i], 1.0f);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        }
        i++;
        slot++;
    }
    obj->objFunc = fn_1_BA78;
}

/* bss_18 state callback: per order slot state machine: 1 pops the host in above its character, 2 waits for A (or a timeout for COM),
 * 3 plays the reaction motion, 4 squashes and bounces it, 5 fades it out, then returns to idle. */
void fn_1_BA78(OMOBJ *obj)
{
    BDR_ORDER_SLOT *slot;
    BDR_SLOT *padSlot;
    s16 i;
    s16 idx;
    f32 t;
    Vec pos;

    i = 0;
    slot = lbl_1_bss_798;
    padSlot = lbl_1_bss_C30;
    while (i < 4) {
        switch (slot->state) {
            case 1:
                Hu3DModelPosGet(lbl_1_bss_C20[i], &pos);
                pos.y += 270.0f;
                Hu3DModelPosSet(obj->mdlId[i], pos.x, pos.y, pos.z);
                if (slot->time == 0.0f) {
                    fn_1_1CE08(i, &pos);
                }
                t = fn_1_1721C(0.0f, 1.0f, slot->time, slot->duration);
                Hu3DModelScaleSet(obj->mdlId[i], t, t, t);
                Hu3DModelTPLvlSet(obj->mdlId[i], t);
                Hu3DModelAttrReset(obj->mdlId[i], 1);
                if ((slot->time += 1.0f) > slot->duration) {
                    fn_1_1D0(i);
                    slot->state = 2;
                    slot->time = 0.0f;
                    slot->duration = (rand8() % 120) + 60;
                }
                break;
            case 2:
                if ((padSlot->unk_02[1] == 0 && (HuPadBtnDown[padSlot->padBit] & 0x100))
                    || (padSlot->unk_02[1] != 0 && (slot->time += 1.0f) > slot->duration)) {
                    slot->state = 3;
                    slot->time = 0.0f;
                    slot->duration = 27.0f;
                    fn_1_CB90(i, 5, 8.0f, 0);
                }
                break;
            case 3:
                if ((slot->time += 1.0f) > slot->duration) {
                    HuAudFXStop(lbl_1_bss_99C[i]);
                    fn_1_2BC(i);
                    slot->state = 4;
                    slot->time = 0.0f;
                    slot->duration = 15.0f;
                    Hu3DModelPosGet(obj->mdlId[i], &pos);
                    Hu3DMotionSpeedSet(obj->mdlId[i], 0.0f);
                    Hu3DMotionTimeSet(obj->mdlId[i], 0.5f + lbl_1_bss_798[i].order);
                    idx = lbl_1_bss_798[i].order + 1;
                    idx--;
                    lbl_1_bss_708[idx].state = 1;
                    lbl_1_bss_708[idx].time = 0.0f;
                    lbl_1_bss_708[idx].duration = 30.0f;
                    Hu3DModelPosSetV(obj->mdlId[idx + 4], &pos);
                }
                break;
            case 4:
                t = fn_1_173FC(0.0f, 1.0f, slot->time, slot->duration);
                Hu3DModelPosGet(obj->mdlId[i], &pos);
                pos.y = 325.0f + 50.0f * t;
                Hu3DModelPosSetV(obj->mdlId[i], &pos);
                pos.x = 1.0f + t;
                pos.y = 1.0f - 0.5f * t;
                pos.z = 1.0f + t;
                Hu3DModelScaleSetV(obj->mdlId[i], &pos);
                if ((slot->time += 1.0f) > slot->duration) {
                    slot->state = 5;
                    slot->time = 0.0f;
                    slot->duration = 10.0f;
                }
                break;
            case 5:
                Hu3DModelTPLvlSet(obj->mdlId[i], fn_1_1721C(1.0f, 0.0f, slot->time, slot->duration));
                if ((slot->time += 1.0f) > slot->duration) {
                    slot->state = 6;
                    Hu3DModelAttrSet(obj->mdlId[i], 1);
                    fn_1_CB90(i, 0, 8.0f, 0x40000001);
                }
                break;
        }
        i++;
        slot++;
        padSlot++;
    }
    fn_1_B4F0(obj);
}

void fn_1_C25C(void)
{
    s16 i;
    OMOBJ *obj = lbl_1_bss_18;
    s16 j;
    OMOBJ *obj2;

    for (i = 0; i < 13; i++) {
        Hu3DModelAttrSet(obj->mdlId[i], 1);
    }
    obj2 = lbl_1_bss_1C;
    for (j = 0; j < 22; j++) {
        Hu3DModelAttrSet(obj2->mdlId[j], 1);
    }
    obj->objFunc = NULL;
}

/* Fades out the four team8 models while sliding them apart, then shows the two team totals
 * (digits of each pair's order sum plus 2) and waits one second. */
void fn_1_C318(void)
{
    s16 models[4];
    Vec pos;
    f32 fade;
    s16 frame;
    s16 i;

    models[0] = lbl_1_bss_18->mdlId[lbl_1_bss_798[0].order + 4];
    models[1] = lbl_1_bss_18->mdlId[lbl_1_bss_798[1].order + 4];
    models[2] = lbl_1_bss_18->mdlId[lbl_1_bss_798[2].order + 4];
    models[3] = lbl_1_bss_18->mdlId[lbl_1_bss_798[3].order + 4];
    for (frame = 0; frame < 30; frame++) {
        HuPrcVSleep();
        fade = fn_1_17A60(1.0f, 0.0f, frame, 30.0f);
        for (i = 0; i < 4; i++) {
            Hu3DModelTPLvlSet(models[i], fade);
            if (i % 2 == 0) {
                Hu3DModelPosGet(models[i], &pos);
                pos.x += 2.0f;
                Hu3DModelPosSetV(models[i], &pos);
            } else {
                Hu3DModelPosGet(models[i], &pos);
                pos.x -= 2.0f;
                Hu3DModelPosSetV(models[i], &pos);
            }
            Hu3DModelRotGet(models[i], &pos);
            pos.y += 12.0f;
            Hu3DModelRotSetV(models[i], &pos);
        }
    }
    fn_1_B0C4(0, lbl_1_bss_798[0].order + lbl_1_bss_798[1].order);
    fn_1_B0C4(1, lbl_1_bss_798[2].order + lbl_1_bss_798[3].order);
    HuPrcSleep(60);
}

s16 fn_1_C8A4(void)
{
    BDR_ORDER_SLOT *slot;
    s16 i;
    s16 best = 0;
    s16 winner = 0;

    while (1) {
        HuPrcVSleep();
        i = 0;
        slot = lbl_1_bss_798;
        while (i < 4) {
            if (slot->state != 0 && slot->state != 6) {
                break;
            }
            i++;
            slot++;
        }
        if (i == 4) {
            break;
        }
    }
    HuPrcSleep(60);
    if (lbl_1_bss_C90[3] == 1 && lbl_1_bss_C90[4] == 0) {
        if (lbl_1_bss_798[0].order > lbl_1_bss_798[2].order) {
            winner = 0;
        } else {
            winner = 1;
        }
    } else {
        i = 0;
        slot = lbl_1_bss_798;
        while (i < 4) {
            if (slot->state == 6 && best < slot->order) {
                best = slot->order;
                winner = i;
            }
            i++;
            slot++;
        }
    }
    return winner;
}

/* Frees prop buffers, kills the models and motions, then deletes the object. */
void fn_1_C9E4(OMOBJ *obj)
{
    s16 i;
    s16 j;

    if (obj) {
        for (i = 0; i < 9; i++) {
            if (lbl_1_bss_708[i].tint) {
                HuMemDirectFree(lbl_1_bss_708[i].tint);
            }
            lbl_1_bss_708[i].tint = NULL;
        }
        for (j = 0; j < 13; j++) {
            Hu3DMotionKill(obj->mtnId[j]);
            Hu3DModelKill(obj->mdlId[j]);
        }
        omDelObjEx(lbl_1_bss_D20, obj);
    }
    obj = NULL;
}

/* Shifts the stage model to joint motion `idx` unless it is already playing. */
void fn_1_CAEC(s32 idx, f32 speed, s32 attr)
{
    HU3D_MOTIONID motId = Hu3DMotionIDGet(lbl_1_bss_B8E);

    if (motId != lbl_1_bss_B84[idx]) {
        Hu3DMotionShiftSet(lbl_1_bss_B8E, lbl_1_bss_B84[idx], 0.0f, speed, attr);
    }
}

/* Shifts character slot `slot` to motion `motionNo` unless it is already playing. */
void fn_1_CB90(s32 slot, s32 motionNo, f32 speed, u32 attr)
{
    HU3D_MOTIONID motId = Hu3DMotionIDGet(lbl_1_bss_C20[slot]);

    if (motId != lbl_1_bss_BB0[slot][motionNo]) {
        CharMotionShiftSet(lbl_1_bss_C10[slot], lbl_1_bss_BB0[slot][motionNo], 0.0f, speed, attr);
    }
}

/* Sleeps, waits for the first character's motion to end, then shifts every character to its first motion. */
void fn_1_CC60(s32 count)
{
    s16 i;
    HU3D_MOTIONID motId;

    HuPrcSleep(10);
    while (1) {
        if (Hu3DMotionEndCheck(lbl_1_bss_C20[0])) {
            break;
        }
        HuPrcVSleep();
    }
    for (i = 0; i < count; i++) {
        motId = Hu3DMotionIDGet(lbl_1_bss_C20[i]);
        if (motId != lbl_1_bss_BB0[i][0]) {
            CharMotionShiftSet(lbl_1_bss_C10[i], lbl_1_bss_BB0[i][0], 0.0f, 8.0f, 0x40000001);
        }
    }
}

void fn_1_CD6C(void)
{
    s16 *grp = lbl_1_bss_6FE;
    s16 kind = lbl_1_bss_C90[0];
    s16 rank = (lbl_1_bss_C90[1] - 10) / 5;

    fn_1_17624(grp[0], 4);
    HuSprBankSet(grp[0], 2, kind);
    HuSprBankSet(grp[0], 3, rank);
}

void fn_1_CE0C(void)
{
    s16 *p = lbl_1_bss_6FE;

    fn_1_175A4(*p, 4);
}

/* Object init for the title banner: four sprites grouped and placed. */
void fn_1_CE44(OMOBJ *obj)
{
    s16 *grp;
    s16 i;
    s16 *q;

    grp = lbl_1_bss_6FE;
    grp[0] = HuSprGrpCreate(4);
    grp[1] = HuSprCreate(lbl_1_bss_D7C[3], 0, 0);
    grp[2] = HuSprCreate(lbl_1_bss_D7C[4], 0, 0);
    grp[3] = HuSprCreate(lbl_1_bss_D7C[5], 0, 0);
    grp[4] = HuSprCreate(lbl_1_bss_D7C[6], 0, 0);
    for (i = 0; i < 4; i++) {
        HuSprGrpMemberSet(grp[0], i, *(s16 *)((char *)grp + i * 2 + 2));
    }
    HuSprPosSet(grp[0], 0, 104.0f, 60.0f);
    HuSprPosSet(grp[0], 1, 432.0f, 56.0f);
    HuSprPosSet(grp[0], 2, 432.0f, 56.0f);
    HuSprPosSet(grp[0], 3, 432.0f, 88.0f);
    HuSprDrawNoSet(grp[0], 0, 64);
    HuSprDrawNoSet(grp[0], 1, 64);
    HuSprDrawNoSet(grp[0], 2, 64);
    HuSprDrawNoSet(grp[0], 3, 64);
    q = lbl_1_bss_6FE;
    fn_1_175A4(q[0], 4);
    obj->objFunc = NULL;
}

/* Per-mode dispatch: normal, team (8 player) or tag layouts share one code shape. */
void fn_1_D028(OMOBJ *obj)
{
    if (!lbl_1_bss_C90[3]) {
        fn_1_D3D4(obj);
    } else if (lbl_1_bss_C90[4]) {
        fn_1_FFF0(obj);
    } else {
        fn_1_E5A8(obj);
    }
}

void fn_1_D098(void)
{
    if (!lbl_1_bss_C90[3]) {
        fn_1_D4B4();
    } else if (lbl_1_bss_C90[4]) {
        fn_1_100D0();
    } else {
        fn_1_E688();
    }
    lbl_1_bss_28->objFunc = fn_1_D028;
}

/* Hides the layout specific pointer and the slot sprites that were shown, then ends object bss_28. */
void fn_1_D108(void)
{
    s32 i;
    s32 num;

    if (!lbl_1_bss_C90[3]) {
        fn_1_DE24();
    } else if (lbl_1_bss_C90[4]) {
        fn_1_10F48();
    } else {
        fn_1_F4E8();
    }
    if (lbl_1_bss_D18 == BDR_MODE_SINGLE || lbl_1_bss_D18 == BDR_MODE_TAG) {
        num = 4;
    } else {
        num = 8;
    }
    for (i = 0; i < num; i++) {
        espDispOff(lbl_1_bss_B90[i][0]);
        espDispOff(lbl_1_bss_B90[i][1]);
    }
    lbl_1_bss_28->objFunc = NULL;
}

/* Object init for the host dialogue models: builds two models, hides everything, then stops itself. */
void fn_1_D1FC(OMOBJ *obj)
{
    s32 count;
    s32 i;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x3001B, BDR_HEAP_NUM, HEAP_DATA));
    obj->mtnId[0] = Hu3DMotionIDGet(obj->mdlId[0]);
    obj->mdlId[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x3001C, BDR_HEAP_NUM, HEAP_DATA));
    obj->mtnId[1] = Hu3DMotionIDGet(obj->mdlId[1]);
    if (!lbl_1_bss_C90[3]) {
        fn_1_DE98(obj);
    } else if (lbl_1_bss_C90[4]) {
        fn_1_10FD0(obj);
    } else {
        fn_1_F570(obj);
    }
    Hu3DModelAttrSet(obj->mdlId[0], 1);
    Hu3DModelAttrSet(obj->mdlId[1], 1);
    if (!lbl_1_bss_C90[3]) {
        fn_1_DE24();
    } else if (lbl_1_bss_C90[4]) {
        fn_1_10F48();
    } else {
        fn_1_F4E8();
    }
    if (lbl_1_bss_D18 == BDR_MODE_SINGLE || lbl_1_bss_D18 == BDR_MODE_TAG) {
        count = 4;
    } else {
        count = 8;
    }
    i = 0;
    while (i < count) {
        espDispOff(lbl_1_bss_B90[i][0]);
        espDispOff(lbl_1_bss_B90[i][1]);
        i++;
    }
    lbl_1_bss_28->objFunc = NULL;
    obj->objFunc = NULL;
}

/* Spins the two models of every panel one degree per frame around Y (copy 1). */
void fn_1_D3D4(OMOBJ *obj)
{
    BDR_PANEL *panel;
    s16 i;
    s16 j;
    Vec rot;

    i = 0;
    panel = lbl_1_bss_63E;
    while (i < 4) {
        for (j = 0; j < 2; j++) {
            Hu3DModelRotGet(panel->mdl[j], &rot);
            rot.y -= 1.0f;
            if (rot.y < 0.0f) {
                rot.y += 360.0f;
            }
            Hu3DModelRotSetV(panel->mdl[j], &rot);
        }
        i++;
        panel++;
    }
}

/* Single layout: lays out the four result panels in rank order: positions the host models and sprite group, fills the three digit
 * banks of both tallies, the rank bank and the team color, shows the player name sprite for the first panel. */
void fn_1_D4B4(void)
{
    Vec pos[4] = {
        { 76.0f, 184.0f, 1000.0f },
        { 76.0f, 264.0f, 1000.0f },
        { 76.0f, 328.0f, 1000.0f },
        { 76.0f, 392.0f, 1000.0f },
    };
    Vec offset[4][2] = {
        { { 400.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f } },
        { { 400.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f } },
        { { 400.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f } },
        { { 400.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f } },
    };
    f32 scale[4][2] = {
        { 0.5f, 0.7f },
        { 0.5f, 0.7f },
        { 0.5f, 0.7f },
        { 0.5f, 0.7f },
    };
    s16 order[4];
    s16 rank[4];
    s16 player[4];
    s16 tallyA[4];
    s16 tallyB[4];
    s16 name[4];
    BDR_PANEL *panel;
    BDR_SLOT *slot;
    s16 i;
    s16 j;
    s16 n;
    s16 digit;

    n = 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (i == lbl_1_bss_9C4[j].rank) {
                order[n++] = j;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        player[i] = lbl_1_bss_9C4[order[i]].unk_00;
        rank[i] = lbl_1_bss_9C4[order[i]].rank;
        tallyA[i] = lbl_1_bss_9C4[order[i]].unk_06;
        if (tallyA[i] >= 999) {
            tallyA[i] = 999;
        }
        tallyB[i] = lbl_1_bss_9C4[order[i]].unk_08;
        if (tallyB[i] >= 999) {
            tallyB[i] = 999;
        }
        name[i] = *(u32 *)(lbl_1_bss_C90 + 8 + order[i] * 4);
    }
    i = 0;
    panel = lbl_1_bss_63E;
    while (i < 4) {
        HuSprGrpPosSet(panel->grpId, pos[i].x, pos[i].y);
        Hu3DModelAttrReset(panel->mdl[0], 1);
        Hu3DModelAttrReset(panel->mdl[1], 1);
        fn_1_17624(panel->grpId, 4);
        fn_1_17AA4(panel->mdl[0], &pos[i], &offset[i][0]);
        Hu3DModelScaleSet(panel->mdl[0], scale[i][0], scale[i][0], scale[i][0]);
        fn_1_17AA4(panel->mdl[1], &pos[i], &offset[i][1]);
        Hu3DModelScaleSet(panel->mdl[1], scale[i][1], scale[i][1], scale[i][1]);
        digit = tallyA[i] / 100;
        HuSprBankSet(panel->grpId, 0, digit);
        if (digit == 0) {
            HuSprBankSet(panel->grpId, 0, 11);
        }
        digit = (tallyA[i] - digit * 100) / 10;
        HuSprBankSet(panel->grpId, 1, digit);
        if (digit == 0 && tallyA[i] / 100 == 0) {
            HuSprAttrSet(panel->grpId, 1, 4);
        }
        digit = tallyA[i] % 10;
        HuSprBankSet(panel->grpId, 2, digit);
        digit = tallyB[i] / 100;
        HuSprBankSet(panel->grpId, 3, digit);
        if (digit == 0) {
            HuSprBankSet(panel->grpId, 3, 11);
        }
        digit = (tallyB[i] - digit * 100) / 10;
        HuSprBankSet(panel->grpId, 4, digit);
        if (digit == 0 && tallyB[i] / 100 == 0) {
            HuSprAttrSet(panel->grpId, 4, 4);
        }
        digit = tallyB[i] % 10;
        HuSprBankSet(panel->grpId, 5, digit);
        HuSprBankSet(panel->grpId, 6, rank[i]);
        slot = &lbl_1_bss_C30[order[i]];
        HuSprColorSet(panel->grpId, 7, lbl_1_data_728[slot->unk_02[0]].r, lbl_1_data_728[slot->unk_02[0]].g, lbl_1_data_728[slot->unk_02[0]].b);
        if (i == 0) {
            espScaleSet(lbl_1_bss_B90[player[i]][0], 0.7f, 0.7f);
            espPosSet(lbl_1_bss_B90[player[i]][0], 250.0f, 8.0f + (1.0f + (pos[i].y - 44.0f - 4.0f)));
            espDispOn(lbl_1_bss_B90[player[i]][0]);
        } else {
            espScaleSet(lbl_1_bss_B90[player[i]][1], 0.4f, 0.4f);
            espPosSet(lbl_1_bss_B90[player[i]][1], 250.0f, 7.0f + (1.0f + (pos[i].y - 20.0f - 6.0f)));
            espDispOn(lbl_1_bss_B90[player[i]][1]);
        }
        if (i != 0) {
            HuSprAttrSet(panel->grpId, 8, 4);
        }
        slot = &lbl_1_bss_C30[order[i]];
        if (slot->unk_02[1] == 0) {
            HuSprAttrSet(panel->grpId, 9, 4);
        }
        i++;
        panel++;
    }
}

/* Hides the four panel models and sprite groups. */
void fn_1_DE24(void)
{
    s16 i = 0;
    BDR_PANEL *panel = lbl_1_bss_63E;

    while (i < 4) {
        Hu3DModelAttrSet(panel->mdl[0], 1);
        Hu3DModelAttrSet(panel->mdl[1], 1);
        fn_1_175A4(panel->grpId, 4);
        i++;
        panel++;
    }
}

/* Builds the four per-player result panels (single layout): two linked host models and a 10 member sprite group each. */
void fn_1_DE98(OMOBJ *obj)
{
    BDR_SPR_DESC tbl[10] = {
        { 0, 10, 10, 0, 330.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 350.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 370.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 10, 0, 430.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 450.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 470.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 7, 10, 0, 0, 0.0f, -10.0f, 1.0f, 1.0f, 0.0f },
        { 8, 40, 0, 0, 273.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 9, 20, 0, 0, 0.0f, -10.0f, 1.0f, 1.0f, 0.0f },
        { 10, 5, 0, 0, 170.0f, 10.0f, 1.0f, 1.0f, 0.0f },
    };
    s16 a;
    s16 i;
    BDR_PANEL *panel;

    a = 0;
    panel = lbl_1_bss_63E;
    while (a < 4) {
        panel->mdl[0] = Hu3DModelLink(obj->mdlId[0]);
        Hu3DModelLayerSet(panel->mdl[0], 3);
        Hu3DMotionShiftSet(panel->mdl[0], obj->mtnId[0], 0.0f, 0.0f, 0x40000001);
        Hu3DModelRotSet(panel->mdl[0], 0.0f, (u32)frandmod(360), 0.0f);
        panel->mdl[1] = Hu3DModelLink(obj->mdlId[1]);
        Hu3DModelLayerSet(panel->mdl[1], 3);
        Hu3DMotionShiftSet(panel->mdl[1], obj->mtnId[1], 0.0f, 0.0f, 0x40000001);
        Hu3DModelRotSet(panel->mdl[1], 0.0f, (u32)frandmod(360), 0.0f);
        panel->grpId = HuSprGrpCreate(10);
        for (i = 0; i < 10; i++) {
            if (tbl[i].animNo == -1) {
                continue;
            }
            panel->unk_08[i] = HuSprCreate(lbl_1_bss_D7C[tbl[i].animNo], tbl[i].prio, tbl[i].bank);
            HuSprGrpMemberSet(panel->grpId, i, panel->unk_08[i]);
            switch (i) {
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                    HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, tbl[i].scale.y);
                    HuSprPosSet(panel->grpId, i, tbl[i].pos.x, tbl[i].pos.y);
                    break;
                case 6:
                    HuSprPosSet(panel->grpId, i, tbl[i].pos.x + lbl_1_data_700[a], tbl[i].pos.y);
                    if (a == 0) {
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, tbl[i].scale.y);
                    } else {
                        HuSprScaleSet(panel->grpId, i, 0.8f, 0.8f);
                    }
                    break;
                case 7:
                    HuSprColorSet(panel->grpId, i, lbl_1_data_728[a].r, lbl_1_data_728[a].g, lbl_1_data_728[a].b);
                    HuSprPosSet(panel->grpId, i, tbl[i].pos.x + lbl_1_data_700[a], tbl[i].pos.y);
                    if (a == 0) {
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, tbl[i].scale.y);
                    } else {
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, 0.8f);
                    }
                    break;
                case 8:
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, tbl[i].pos.y);
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, 0.8f);
                    } else {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, 8.0f + tbl[i].pos.y);
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, 0.6f);
                    }
                    break;
                case 9:
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, 3.0f + tbl[i].pos.y);
                    } else {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, tbl[i].pos.y);
                    }
                    break;
            }
        }
        HuSprDrawNoSet(panel->grpId, 6, 0x40);
        HuSprDrawNoSet(panel->grpId, 7, 0x40);
        HuSprDrawNoSet(panel->grpId, 8, 0x40);
        a++;
        panel++;
    }
}

/* Kills the three models of each of the four panels. */
void fn_1_E518(OMOBJ *obj)
{
    BDR_PANEL *panel;
    s16 i;
    s16 j;

    for (i = 0, panel = lbl_1_bss_63E; i < 4; i++, panel++) {
        for (j = 0; j < 3; j++) {
            Hu3DModelKill(obj->mdlId[j]);
        }
    }
}

/* Spins the two models of the first two panels one degree per frame around Y (copy 3). */
void fn_1_E5A8(OMOBJ *obj)
{
    BDR_PANEL *panel;
    s16 i;
    s16 j;
    Vec rot;

    i = 0;
    panel = lbl_1_bss_63E;
    while (i < 2) {
        for (j = 0; j < 2; j++) {
            Hu3DModelRotGet(panel->mdl[j], &rot);
            rot.y -= 1.0f;
            if (rot.y < 0.0f) {
                rot.y += 360.0f;
            }
            Hu3DModelRotSetV(panel->mdl[j], &rot);
        }
        i++;
        panel++;
    }
}

/* Tag layout of fn_1_D4B4: lays out the two team panels in rank order (two player name sprites per team, name window, tallies, team color). */
void fn_1_E688(void)
{
    Vec pos[2] = {
        { 76.0f, 214.0f, 1000.0f },
        { 76.0f, 353.0f, 1000.0f },
    };
    Vec offset[2][2] = {
        { { 400.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f } },
        { { 400.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f } },
    };
    f32 scale[2][2] = {
        { 0.5f, 0.7f },
        { 0.5f, 0.7f },
    };
    s16 pl[2][2];
    u32 grp[2];
    s16 order[2];
    s16 player[2];
    s16 tallyA[2];
    s16 tallyB[2];
    BDR_PANEL *panel;
    BDR_SLOT *slot;
    s16 i;
    s16 j;
    s16 n;
    s16 digit;

    n = 0;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            if (i == lbl_1_bss_9C4[j].rank) {
                order[n++] = j;
            }
        }
    }
    for (i = 0; i < 2; i++) {
        pl[i][0] = order[i] * 2;
        pl[i][1] = order[i] * 2 + 1;
        player[i] = lbl_1_bss_9C4[order[i]].player;
        grp[i] = *(u32 *)(lbl_1_bss_C90 + 0x28 + order[i] * 4);
        tallyA[i] = lbl_1_bss_9C4[order[i]].unk_06;
        if (tallyA[i] >= 999) {
            tallyA[i] = 999;
        }
        tallyB[i] = lbl_1_bss_9C4[order[i]].unk_08;
        if (tallyB[i] >= 999) {
            tallyB[i] = 999;
        }
    }
    i = 0;
    panel = lbl_1_bss_63E;
    while (i < 2) {
        HuSprGrpPosSet(panel->grpId, pos[i].x, pos[i].y);
        Hu3DModelAttrReset(panel->mdl[0], 1);
        Hu3DModelAttrReset(panel->mdl[1], 1);
        fn_1_17624(panel->grpId, 4);
        fn_1_17AA4(panel->mdl[0], &pos[i], &offset[i][0]);
        Hu3DModelScaleSet(panel->mdl[0], scale[i][0], scale[i][0], scale[i][0]);
        fn_1_17AA4(panel->mdl[1], &pos[i], &offset[i][1]);
        Hu3DModelScaleSet(panel->mdl[1], scale[i][1], scale[i][1], scale[i][1]);
        if (i == 0) {
            espScaleSet(lbl_1_bss_B90[pl[i][0]][0], 0.7f, 0.7f);
            espPosSet(lbl_1_bss_B90[pl[i][0]][0], 174.0f + lbl_1_data_710[i + 4], 8.0f + (pos[i].y - 44.0f - 3.0f));
            espDispOn(lbl_1_bss_B90[pl[i][0]][0]);
            slot = &lbl_1_bss_C30[pl[i][0]];
            if (slot->unk_02[1] == 0) {
                HuSprAttrSet(panel->grpId, 9, 4);
            }
            espScaleSet(lbl_1_bss_B90[pl[i][1]][0], 0.7f, 0.7f);
            espPosSet(lbl_1_bss_B90[pl[i][1]][0], 266.0f + lbl_1_data_710[i + 4], 8.0f + (pos[i].y - 44.0f - 3.0f));
            espDispOn(lbl_1_bss_B90[pl[i][1]][0]);
            slot = &lbl_1_bss_C30[pl[i][1]];
            if (slot->unk_02[1] == 0) {
                HuSprAttrSet(panel->grpId, 10, 4);
            }
        } else {
            espScaleSet(lbl_1_bss_B90[pl[i][0]][1], 0.4f, 0.4f);
            espPosSet(lbl_1_bss_B90[pl[i][0]][1], 222.0f + lbl_1_data_710[i + 4], 7.0f + (pos[i].y - 20.0f - 6.0f));
            espDispOn(lbl_1_bss_B90[pl[i][0]][1]);
            slot = &lbl_1_bss_C30[pl[i][0]];
            if (slot->unk_02[1] == 0) {
                HuSprAttrSet(panel->grpId, 9, 4);
            }
            espScaleSet(lbl_1_bss_B90[pl[i][1]][1], 0.4f, 0.4f);
            espPosSet(lbl_1_bss_B90[pl[i][1]][1], 278.0f + lbl_1_data_710[i + 4], 7.0f + (pos[i].y - 20.0f - 6.0f));
            espDispOn(lbl_1_bss_B90[pl[i][1]][1]);
            slot = &lbl_1_bss_C30[pl[i][1]];
            if (slot->unk_02[1] == 0) {
                HuSprAttrSet(panel->grpId, 10, 4);
            }
        }
        digit = tallyA[i] / 100;
        HuSprBankSet(panel->grpId, 0, digit);
        if (digit == 0) {
            HuSprBankSet(panel->grpId, 0, 11);
        }
        digit = (tallyA[i] - digit * 100) / 10;
        HuSprBankSet(panel->grpId, 1, digit);
        if (digit == 0 && tallyA[i] / 100 == 0) {
            HuSprAttrSet(panel->grpId, 1, 4);
        }
        digit = tallyA[i] % 10;
        HuSprBankSet(panel->grpId, 2, digit);
        digit = tallyB[i] / 100;
        HuSprBankSet(panel->grpId, 3, digit);
        if (digit == 0) {
            HuSprBankSet(panel->grpId, 3, 11);
        }
        digit = (tallyB[i] - digit * 100) / 10;
        HuSprBankSet(panel->grpId, 4, digit);
        if (digit == 0 && tallyB[i] / 100 == 0) {
            HuSprAttrSet(panel->grpId, 4, 4);
        }
        digit = tallyB[i] % 10;
        HuSprBankSet(panel->grpId, 5, digit);
        HuSprBankSet(panel->grpId, 6, i);
        slot = &lbl_1_bss_C30[pl[i][0]];
        HuSprColorSet(panel->grpId, 7, lbl_1_data_728[slot->unk_02[0]].r, lbl_1_data_728[slot->unk_02[0]].g, lbl_1_data_728[slot->unk_02[0]].b);
        HuSprColorSet(panel->grpId, 11, lbl_1_data_728[slot->unk_02[0]].r, lbl_1_data_728[slot->unk_02[0]].g, lbl_1_data_728[slot->unk_02[0]].b);
        if (i != 0) {
            HuSprAttrSet(panel->grpId, 8, 4);
        }
        if (i == 0) {
            HuWinPosSet(panel->win[i], 305.0f + pos[i].x - 34.0f - 3.0f, pos[i].y - 56.0f);
        } else {
            HuWinPosSet(panel->win[i], 305.0f + pos[i].x - 34.0f, pos[i].y - 39.0f);
        }
        HuWinDispOn(panel->win[i]);
        HuWinMesSet(panel->win[i], lbl_1_data_0[player[i]]);
        HuWinMesSpeedSet(panel->win[i], 0);
        if (i != 0) {
            HuWinScaleSet(panel->win[i], 0.6f, 0.6f);
        }
        HuSprBankSet(panel->grpId, 12, player[i]);
        i++;
        panel++;
    }
}

/* Same as fn_1_10F48 but for the first two panels only. */
void fn_1_F4E8(void)
{
    s16 i = 0;
    BDR_PANEL *panel = lbl_1_bss_63E;

    while (i < 2) {
        Hu3DModelAttrSet(panel->mdl[0], 1);
        Hu3DModelAttrSet(panel->mdl[1], 1);
        fn_1_175A4(panel->grpId, 4);
        HuWinDispOff(panel->win[i]);
        i++;
        panel++;
    }
}

/* Builds the two per-team result panels (tag layout): host models, a name window and a 13 member sprite group each. */
void fn_1_F570(OMOBJ *obj)
{
    BDR_SPR_DESC tbl[13] = {
        { 0, 10, 10, 0, 330.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 350.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 370.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 10, 0, 430.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 450.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 470.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 7, 10, 0, 0, 0.0f, -10.0f, 1.0f, 1.0f, 0.0f },
        { 8, 40, 0, 0, 273.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 9, 20, 0, 0, 0.0f, -10.0f, 1.0f, 1.0f, 0.0f },
        { 10, 5, 0, 0, 94.0f, 10.0f, 1.0f, 1.0f, 0.0f },
        { 10, 5, 0, 0, 206.0f, 10.0f, 1.0f, 1.0f, 0.0f },
        { 8, 40, 0, 0, 580.0f, -38.0f, 1.0f, 1.0f, 0.0f },
        { 11, 10, 0, 0, 261.0f, -38.0f, 1.0f, 1.0f, 0.0f },
    };
    s16 a;
    s16 i;
    BDR_PANEL *panel;

    a = 0;
    panel = lbl_1_bss_63E;
    while (a < 2) {
        panel->mdl[0] = Hu3DModelLink(obj->mdlId[0]);
        Hu3DModelLayerSet(panel->mdl[0], 3);
        Hu3DMotionShiftSet(panel->mdl[0], obj->mtnId[0], 0.0f, 0.0f, 0x40000001);
        Hu3DModelRotSet(panel->mdl[0], 0.0f, (u32)frandmod(360), 0.0f);
        panel->mdl[1] = Hu3DModelLink(obj->mdlId[1]);
        Hu3DModelLayerSet(panel->mdl[1], 3);
        Hu3DMotionShiftSet(panel->mdl[1], obj->mtnId[1], 0.0f, 0.0f, 0x40000001);
        Hu3DModelRotSet(panel->mdl[1], 0.0f, (u32)frandmod(360), 0.0f);
        panel->grpId = HuSprGrpCreate(13);
        panel->win[a] = HuWinExCreateFrame(0.0f, 0.0f, 240, 42, -1, 0);
        HuWinDispOff(panel->win[a]);
        HuWinBGTPLvlSet(panel->win[a], 0.0f);
        HuWinPriSet(panel->win[a], 0);
        for (i = 0; i < 13; i++) {
            if (tbl[i].animNo == -1) {
                continue;
            }
            panel->unk_08[i] = HuSprCreate(lbl_1_bss_D7C[tbl[i].animNo], tbl[i].prio, tbl[i].bank);
            HuSprGrpMemberSet(panel->grpId, i, panel->unk_08[i]);
            switch (i) {
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                    HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, tbl[i].scale.y);
                    HuSprPosSet(panel->grpId, i, tbl[i].pos.x, tbl[i].pos.y);
                    break;
                case 6:
                    HuSprPosSet(panel->grpId, i, tbl[i].pos.x + lbl_1_data_700[a], tbl[i].pos.y);
                    if (a == 0) {
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, tbl[i].scale.y);
                    } else {
                        HuSprScaleSet(panel->grpId, i, 0.8f, 0.8f);
                    }
                    break;
                case 7:
                    HuSprColorSet(panel->grpId, i, lbl_1_data_728[a].r, lbl_1_data_728[a].g, lbl_1_data_728[a].b);
                    HuSprPosSet(panel->grpId, i, tbl[i].pos.x + lbl_1_data_700[a], tbl[i].pos.y);
                    if (a == 0) {
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, tbl[i].scale.y);
                    } else {
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, 0.8f);
                    }
                    break;
                case 8:
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, tbl[i].pos.y);
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, 0.8f);
                    } else {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, 8.0f + tbl[i].pos.y);
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, 0.6f);
                    }
                    break;
                case 9:
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x + lbl_1_data_710[a + 4], 3.0f + tbl[i].pos.y);
                    } else {
                        HuSprPosSet(panel->grpId, i, 20.0f + (28.0f + tbl[i].pos.x) + lbl_1_data_710[a + 4], tbl[i].pos.y);
                    }
                    break;
                case 10:
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, -20.0f + tbl[i].pos.x + lbl_1_data_710[a + 4], 3.0f + tbl[i].pos.y);
                    } else {
                        HuSprPosSet(panel->grpId, i, 20.0f + (tbl[i].pos.x - 28.0f) + lbl_1_data_710[a + 4], tbl[i].pos.y);
                    }
                    break;
                case 11:
                    HuSprColorSet(panel->grpId, i, lbl_1_data_728[a].r, lbl_1_data_728[a].g, lbl_1_data_728[a].b);
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, tbl[i].pos.y);
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, tbl[i].scale.y);
                    } else {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, 10.0f + tbl[i].pos.y);
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, 0.6f);
                    }
                    break;
                case 12:
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, tbl[i].pos.y);
                    } else {
                        HuSprScaleSet(panel->grpId, i, 0.8f, 0.8f);
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, 8.0f + tbl[i].pos.y);
                    }
                    break;
            }
        }
        HuSprDrawNoSet(panel->grpId, 6, 0x40);
        HuSprDrawNoSet(panel->grpId, 7, 0x40);
        HuSprDrawNoSet(panel->grpId, 8, 0x40);
        HuSprDrawNoSet(panel->grpId, 11, 0x40);
        a++;
        panel++;
    }
}

void fn_1_FFEC(void) {}

/* Spins the two models of every panel one degree per frame around Y (copy 2). */
void fn_1_FFF0(OMOBJ *obj)
{
    BDR_PANEL *panel;
    s16 i;
    s16 j;
    Vec rot;

    i = 0;
    panel = lbl_1_bss_63E;
    while (i < 4) {
        for (j = 0; j < 2; j++) {
            Hu3DModelRotGet(panel->mdl[j], &rot);
            rot.y -= 1.0f;
            if (rot.y < 0.0f) {
                rot.y += 360.0f;
            }
            Hu3DModelRotSetV(panel->mdl[j], &rot);
        }
        i++;
        panel++;
    }
}

/* Team8 layout of fn_1_D4B4: four team panels in rank order, two player name sprites per team (slots order and order + 4). */
void fn_1_100D0(void)
{
    Vec pos[4] = {
        { 76.0f, 184.0f, 1000.0f },
        { 76.0f, 264.0f, 1000.0f },
        { 76.0f, 328.0f, 1000.0f },
        { 76.0f, 392.0f, 1000.0f },
    };
    Vec offset[4][2] = {
        { { 400.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f } },
        { { 400.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f } },
        { { 400.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f } },
        { { 400.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f } },
    };
    f32 scale[4][2] = {
        { 0.5f, 0.7f },
        { 0.5f, 0.7f },
        { 0.5f, 0.7f },
        { 0.5f, 0.7f },
    };
    s16 order[4];
    s16 pl[4][2];
    s16 player[4];
    u32 grp[4];
    s16 tallyA[4];
    s16 tallyB[4];
    BDR_PANEL *panel;
    BDR_SLOT *slot;
    s16 i;
    s16 j;
    s16 n;
    s16 digit;

    n = 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (i == lbl_1_bss_9C4[j].rank) {
                order[n++] = j;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        pl[i][0] = order[i];
        pl[i][1] = order[i] + 4;
        player[i] = lbl_1_bss_9C4[order[i]].player;
        grp[i] = *(u32 *)(lbl_1_bss_C90 + 0x28 + order[i] * 4);
        tallyA[i] = lbl_1_bss_9C4[order[i]].unk_06;
        if (tallyA[i] >= 999) {
            tallyA[i] = 999;
        }
        tallyB[i] = lbl_1_bss_9C4[order[i]].unk_08;
        if (tallyB[i] >= 999) {
            tallyB[i] = 999;
        }
    }
    i = 0;
    panel = lbl_1_bss_63E;
    while (i < 4) {
        HuSprGrpPosSet(panel->grpId, pos[i].x, pos[i].y);
        Hu3DModelAttrReset(panel->mdl[0], 1);
        Hu3DModelAttrReset(panel->mdl[1], 1);
        fn_1_17624(panel->grpId, 4);
        fn_1_17AA4(panel->mdl[0], &pos[i], &offset[i][0]);
        Hu3DModelScaleSet(panel->mdl[0], scale[i][0], scale[i][0], scale[i][0]);
        fn_1_17AA4(panel->mdl[1], &pos[i], &offset[i][1]);
        Hu3DModelScaleSet(panel->mdl[1], scale[i][1], scale[i][1], scale[i][1]);
        if (i == 0) {
            espScaleSet(lbl_1_bss_B90[pl[i][0]][0], 0.7f, 0.7f);
            espPosSet(lbl_1_bss_B90[pl[i][0]][0], 174.0f + lbl_1_data_710[i], 8.0f + (pos[i].y - 44.0f - 3.0f));
            espDispOn(lbl_1_bss_B90[pl[i][0]][0]);
            slot = &lbl_1_bss_C30[pl[i][0]];
            if (slot->unk_02[1] == 0) {
                HuSprAttrSet(panel->grpId, 9, 4);
            }
            espScaleSet(lbl_1_bss_B90[pl[i][1]][0], 0.7f, 0.7f);
            espPosSet(lbl_1_bss_B90[pl[i][1]][0], 266.0f + lbl_1_data_710[i], 8.0f + (pos[i].y - 44.0f - 3.0f));
            espDispOn(lbl_1_bss_B90[pl[i][1]][0]);
            slot = &lbl_1_bss_C30[pl[i][1]];
            if (slot->unk_02[1] == 0) {
                HuSprAttrSet(panel->grpId, 10, 4);
            }
        } else {
            espScaleSet(lbl_1_bss_B90[pl[i][0]][1], 0.4f, 0.4f);
            espPosSet(lbl_1_bss_B90[pl[i][0]][1], 222.0f + lbl_1_data_710[i], 7.0f + (1.0f + (pos[i].y - 20.0f - 6.0f)));
            espDispOn(lbl_1_bss_B90[pl[i][0]][1]);
            slot = &lbl_1_bss_C30[pl[i][0]];
            if (slot->unk_02[1] == 0) {
                HuSprAttrSet(panel->grpId, 9, 4);
            }
            espScaleSet(lbl_1_bss_B90[pl[i][1]][1], 0.4f, 0.4f);
            espPosSet(lbl_1_bss_B90[pl[i][1]][1], 278.0f + lbl_1_data_710[i], 7.0f + (1.0f + (pos[i].y - 20.0f - 6.0f)));
            espDispOn(lbl_1_bss_B90[pl[i][1]][1]);
            slot = &lbl_1_bss_C30[pl[i][1]];
            if (slot->unk_02[1] == 0) {
                HuSprAttrSet(panel->grpId, 10, 4);
            }
        }
        digit = tallyA[i] / 100;
        HuSprBankSet(panel->grpId, 0, digit);
        if (digit == 0) {
            HuSprBankSet(panel->grpId, 0, 11);
        }
        digit = (tallyA[i] - digit * 100) / 10;
        HuSprBankSet(panel->grpId, 1, digit);
        if (digit == 0 && tallyA[i] / 100 == 0) {
            HuSprAttrSet(panel->grpId, 1, 4);
        }
        digit = tallyA[i] % 10;
        HuSprBankSet(panel->grpId, 2, digit);
        digit = tallyB[i] / 100;
        HuSprBankSet(panel->grpId, 3, digit);
        if (digit == 0) {
            HuSprBankSet(panel->grpId, 3, 11);
        }
        digit = (tallyB[i] - digit * 100) / 10;
        HuSprBankSet(panel->grpId, 4, digit);
        if (digit == 0 && tallyB[i] / 100 == 0) {
            HuSprAttrSet(panel->grpId, 4, 4);
        }
        digit = tallyB[i] % 10;
        HuSprBankSet(panel->grpId, 5, digit);
        HuSprBankSet(panel->grpId, 6, i);
        slot = &lbl_1_bss_C30[pl[i][0]];
        HuSprColorSet(panel->grpId, 7, lbl_1_data_728[slot->unk_02[0]].r, lbl_1_data_728[slot->unk_02[0]].g, lbl_1_data_728[slot->unk_02[0]].b);
        HuSprColorSet(panel->grpId, 11, lbl_1_data_728[slot->unk_02[0]].r, lbl_1_data_728[slot->unk_02[0]].g, lbl_1_data_728[slot->unk_02[0]].b);
        if (i != 0) {
            HuSprAttrSet(panel->grpId, 8, 4);
        }
        if (i == 0) {
            HuWinPosSet(panel->win[i], 305.0f + pos[i].x - 34.0f - 3.0f, pos[i].y - 56.0f);
        } else {
            HuWinPosSet(panel->win[i], 305.0f + pos[i].x - 34.0f, pos[i].y - 39.0f);
        }
        HuWinDispOn(panel->win[i]);
        HuWinMesSet(panel->win[i], lbl_1_data_0[player[i]]);
        HuWinMesSpeedSet(panel->win[i], 0);
        if (i != 0) {
            HuWinScaleSet(panel->win[i], 0.6f, 0.6f);
        }
        HuSprBankSet(panel->grpId, 12, player[i]);
        i++;
        panel++;
    }
}

/* Hides the four panel models and sprite groups, and turns the panel windows off. */
void fn_1_10F48(void)
{
    s16 i = 0;
    BDR_PANEL *panel = lbl_1_bss_63E;

    while (i < 4) {
        Hu3DModelAttrSet(panel->mdl[0], 1);
        Hu3DModelAttrSet(panel->mdl[1], 1);
        fn_1_175A4(panel->grpId, 4);
        HuWinDispOff(panel->win[i]);
        i++;
        panel++;
    }
}

/* Builds the four per-player result panels (team layout): host models, a name window and a 13 member sprite group each. */
void fn_1_10FD0(OMOBJ *obj)
{
    BDR_SPR_DESC tbl[13] = {
        { 0, 10, 10, 0, 330.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 350.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 370.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 10, 0, 430.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 450.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0, 10, 0, 0, 470.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 7, 10, 0, 0, 0.0f, -10.0f, 1.0f, 1.0f, 0.0f },
        { 8, 40, 0, 0, 273.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 9, 20, 0, 0, 0.0f, -10.0f, 1.0f, 1.0f, 0.0f },
        { 10, 5, 0, 0, 94.0f, 10.0f, 1.0f, 1.0f, 0.0f },
        { 10, 5, 0, 0, 206.0f, 10.0f, 1.0f, 1.0f, 0.0f },
        { 8, 40, 0, 0, 580.0f, -38.0f, 1.0f, 1.0f, 0.0f },
        { 11, 10, 0, 0, 261.0f, -38.0f, 1.0f, 1.0f, 0.0f },
    };
    s16 a;
    s16 i;
    BDR_PANEL *panel;

    a = 0;
    panel = lbl_1_bss_63E;
    while (a < 4) {
        panel->mdl[0] = Hu3DModelLink(obj->mdlId[0]);
        Hu3DModelLayerSet(panel->mdl[0], 3);
        Hu3DMotionShiftSet(panel->mdl[0], obj->mtnId[0], 0.0f, 0.0f, 0x40000001);
        Hu3DModelRotSet(panel->mdl[0], 0.0f, (u32)frandmod(360), 0.0f);
        panel->mdl[1] = Hu3DModelLink(obj->mdlId[1]);
        Hu3DModelLayerSet(panel->mdl[1], 3);
        Hu3DMotionShiftSet(panel->mdl[1], obj->mtnId[1], 0.0f, 0.0f, 0x40000001);
        Hu3DModelRotSet(panel->mdl[1], 0.0f, (u32)frandmod(360), 0.0f);
        panel->grpId = HuSprGrpCreate(13);
        panel->win[a] = HuWinExCreateFrame(0.0f, 0.0f, 240, 42, -1, 0);
        HuWinDispOff(panel->win[a]);
        HuWinBGTPLvlSet(panel->win[a], 0.0f);
        HuWinPriSet(panel->win[a], 0);
        for (i = 0; i < 13; i++) {
            if (tbl[i].animNo == -1) {
                continue;
            }
            panel->unk_08[i] = HuSprCreate(lbl_1_bss_D7C[tbl[i].animNo], tbl[i].prio, tbl[i].bank);
            HuSprGrpMemberSet(panel->grpId, i, panel->unk_08[i]);
            switch (i) {
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                    HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, tbl[i].scale.y);
                    HuSprPosSet(panel->grpId, i, tbl[i].pos.x, tbl[i].pos.y);
                    break;
                case 6:
                    HuSprPosSet(panel->grpId, i, tbl[i].pos.x + lbl_1_data_700[a], tbl[i].pos.y);
                    if (a == 0) {
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, tbl[i].scale.y);
                    } else {
                        HuSprScaleSet(panel->grpId, i, 0.8f, 0.8f);
                    }
                    break;
                case 7:
                    HuSprColorSet(panel->grpId, i, lbl_1_data_728[a].r, lbl_1_data_728[a].g, lbl_1_data_728[a].b);
                    HuSprPosSet(panel->grpId, i, tbl[i].pos.x + lbl_1_data_700[a], tbl[i].pos.y);
                    if (a == 0) {
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, tbl[i].scale.y);
                    } else {
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, 0.8f);
                    }
                    break;
                case 8:
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, tbl[i].pos.y);
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, 0.8f);
                    } else {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, 8.0f + tbl[i].pos.y);
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, 0.6f);
                    }
                    break;
                case 9:
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x + lbl_1_data_710[a], 3.0f + tbl[i].pos.y);
                    } else {
                        HuSprPosSet(panel->grpId, i, 20.0f + (28.0f + tbl[i].pos.x) + lbl_1_data_710[a], tbl[i].pos.y);
                    }
                    break;
                case 10:
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, -20.0f + tbl[i].pos.x + lbl_1_data_710[a], 3.0f + tbl[i].pos.y);
                    } else {
                        HuSprPosSet(panel->grpId, i, 20.0f + (tbl[i].pos.x - 28.0f) + lbl_1_data_710[a], tbl[i].pos.y);
                    }
                    break;
                case 11:
                    HuSprColorSet(panel->grpId, i, lbl_1_data_728[a].r, lbl_1_data_728[a].g, lbl_1_data_728[a].b);
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, tbl[i].pos.y);
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, tbl[i].scale.y);
                    } else {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, 10.0f + tbl[i].pos.y);
                        HuSprScaleSet(panel->grpId, i, tbl[i].scale.x, 0.6f);
                    }
                    break;
                case 12:
                    if (a == 0) {
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, tbl[i].pos.y);
                    } else {
                        HuSprScaleSet(panel->grpId, i, 0.8f, 0.8f);
                        HuSprPosSet(panel->grpId, i, tbl[i].pos.x, 8.0f + tbl[i].pos.y);
                    }
                    break;
            }
        }
        HuSprDrawNoSet(panel->grpId, 6, 0x40);
        HuSprDrawNoSet(panel->grpId, 7, 0x40);
        HuSprDrawNoSet(panel->grpId, 8, 0x40);
        HuSprDrawNoSet(panel->grpId, 11, 0x40);
        a++;
        panel++;
    }
}

s16 lbl_1_data_910[6] = { 0xE, 0xE, 0xE, 0xE, 0xE, 0xE };
u32 lbl_1_data_91C[168] = { 0x0, 0xA0052, 0x10000, 0xA0053, 0x20000, 0xA0054, 0x30000, 0xA0055, 0x40000, 0xA0056, 0x50000, 0xA0057, 0x60000, 0xA0058, 0x70000, 0xA0059, 0x80000, 0xA005A, 0x90000, 0xA005B, 0xA0000, 0xA005C, 0xB0000, 0xA005D, 0xC0000, 0xA005F, 0xD0000, 0xA005E, 0x0, 0xA0052, 0x10000, 0xA0053, 0x20000, 0xA0054, 0x30000, 0xA0055, 0x40000, 0xA0056, 0x50000, 0xA0057, 0x60000, 0xA0058, 0x70000, 0xA0059, 0x80000, 0xA005A, 0x90000, 0xA005B, 0xA0000, 0xA005C, 0xB0000, 0xA005D, 0xC0000, 0xA005F, 0xD0000, 0xA005E, 0x0, 0xA0052, 0x10000, 0xA0053, 0x20000, 0xA0054, 0x30000, 0xA0055, 0x40000, 0xA0056, 0x50000, 0xA0057, 0x60000, 0xA0058, 0x70000, 0xA0059, 0x80000, 0xA005A, 0x90000, 0xA005B, 0xA0000, 0xA005C, 0xB0000, 0xA005D, 0xC0000, 0xA005F, 0xD0000, 0xA005E, 0x0, 0xA0052, 0x10000, 0xA0053, 0x20000, 0xA0054, 0x30000, 0xA0055, 0x40000, 0xA0056, 0x50000, 0xA0057, 0x60000, 0xA0058, 0x70000, 0xA0059, 0x80000, 0xA005A, 0x90000, 0xA005B, 0xA0000, 0xA005C, 0xB0000, 0xA005D, 0xC0000, 0xA005F, 0xD0000, 0xA005E, 0x0, 0xA0052, 0x10000, 0xA0053, 0x20000, 0xA0054, 0x30000, 0xA0055, 0x40000, 0xA0056, 0x50000, 0xA0057, 0x60000, 0xA0058, 0x70000, 0xA0059, 0x80000, 0xA005A, 0x90000, 0xA005B, 0xA0000, 0xA005C, 0xB0000, 0xA005D, 0xC0000, 0xA005F, 0xD0000, 0xA005E, 0x0, 0xA0052, 0x10000, 0xA0053, 0x20000, 0xA0054, 0x30000, 0xA0055, 0x40000, 0xA0056, 0x50000, 0xA0057, 0x60000, 0xA0058, 0x70000, 0xA0059, 0x80000, 0xA005A, 0x90000, 0xA005B, 0xA0000, 0xA005C, 0xB0000, 0xA005D, 0xC0000, 0xA005F, 0xD0000, 0xA005E };
f32 lbl_1_data_BBC[1] = { 182.0f };
f32 lbl_1_data_BC0[18] = { 73.0f, 157.0f, 1500.0f, 73.0f, 205.0f, 1500.0f, 73.0f, 253.0f, 1500.0f, 73.0f, 301.0f, 1500.0f, 73.0f, 181.0f, 1500.0f, 73.0f, 277.0f, 1500.0f };
f32 lbl_1_data_C08[1] = { 182.0f };
f32 lbl_1_data_C0C[1] = { 182.0f };
GXColor lbl_1_data_C10[4] = { { 0xE5, 0x1E, 0x46, 0xFF }, { 0x0F, 0x25, 0xED, 0xFF }, { 0x03, 0x7F, 0x3C, 0xFF }, { 0xDF, 0xD5, 0x25, 0xFF } };
char lbl_1_data_C20[] = "================ %d,%d\n";
char lbl_1_data_C38[16] = "X:%d, Z:%d\n";

void fn_1_11A3C(void) {}

/* Per-frame update of the single-player HUD: D-pad scrolls the list or switches tab, Z cycles the page. */
void fn_1_11A40(OMOBJ *obj)
{
    BDR_HUD *hud = &lbl_1_bss_3EA; /* unk_24C: cursor row, scroll offset, tab, page */

    if (obj->work[0]++ > 10) {
        if (hud->unk_24C[3] == 0 && (HuPadDStkDown[0] & 1)) {
            hud->unk_24C[0]--;
            obj->work[0] = 0;
            if (hud->unk_24C[0] < 0) {
                hud->unk_24C[0] = 0;
                hud->unk_24C[1]--;
                if (hud->unk_24C[1] < 0) {
                    hud->unk_24C[1] = 0;
                    obj->work[0] = 20;
                }
            }
            if (obj->work[0] == 0) {
                fn_1_16728(hud->grpA, 1);
            }
            if (obj->work[0] == 0) {
                HuAudFXPlay(0x25);
            }
        } else if (hud->unk_24C[3] == 0 && (HuPadDStkDown[0] & 2)) {
            hud->unk_24C[0]++;
            obj->work[0] = 0;
            if (hud->unk_24C[0] > 5) {
                hud->unk_24C[0] = 5;
                hud->unk_24C[1]++;
                if (hud->unk_24C[1] > lbl_1_data_910[lbl_1_bss_C90[0]] - 6) {
                    hud->unk_24C[1] = lbl_1_data_910[lbl_1_bss_C90[0]] - 6;
                    obj->work[0] = 20;
                }
            }
            if (obj->work[0] == 0) {
                fn_1_16728(hud->grpA, 2);
            }
            if (obj->work[0] == 0) {
                HuAudFXPlay(0x25);
            }
        } else if (hud->unk_24C[3] != 0 && (HuPadDStkDown[0] & 8)) {
            fn_1_16728(hud->grpA, 5);
            HuAudFXPlay(0x25);
            hud->unk_24C[2]--;
            if (hud->unk_24C[2] < 0) {
                hud->unk_24C[2] = 3;
            }
            fn_1_14C1C(hud->unk_24C[2]);
            obj->work[0] = 0;
        } else if (hud->unk_24C[3] != 0 && (HuPadDStkDown[0] & 4)) {
            fn_1_16728(hud->grpA, 6);
            HuAudFXPlay(0x25);
            hud->unk_24C[2]++;
            if (hud->unk_24C[2] > 3) {
                hud->unk_24C[2] = 0;
            }
            fn_1_14C1C(hud->unk_24C[2]);
            obj->work[0] = 0;
        } else if (HuPadBtnDown[0] & 0x20) {
            HuAudFXPlay(0x2C);
            hud->unk_24C[3]++;
            hud->unk_24C[3] = hud->unk_24C[3] % 3;
            fn_1_11F78();
            obj->work[0] = 0;
        }
    }
    if (hud->unk_24C[3] == 0) {
        fn_1_16EB4(((u32 *)((u8 *)lbl_1_data_91C + lbl_1_bss_C90[0] * 0x70 + (hud->unk_24C[0] + hud->unk_24C[1]) * 8))[1], 0);
    } else if (hud->unk_24C[3] == 1) {
        fn_1_171BC(((u32 *)(lbl_1_bss_C90 + hud->unk_24C[2] * 4))[2], 0);
        fn_1_16EB4(0xA0060, 0);
    } else if (hud->unk_24C[3] == 2) {
        fn_1_171BC(((u32 *)(lbl_1_bss_C90 + hud->unk_24C[2] * 4))[2], 0);
        fn_1_16EB4(0xA0061, 0);
    }
    lbl_1_data_BBC[0] = fn_1_17BC8(lbl_1_data_BBC[0], hud->unk_24C[0] * 67 + 182, 3.0f);
    lbl_1_bss_30 = fn_1_17BC8(lbl_1_bss_30, -(hud->unk_24C[1] * 67), 3.0f);
    HuSprPosSet(hud->grpA, 3, lbl_1_data_BBC[0], 231.0f);
    HuSprPosSet(hud->grpA, 1, lbl_1_data_BBC[0] - 34.0f, 353.0f);
    HuSprPosSet(hud->grpA, 2, 34.0f + lbl_1_data_BBC[0], 353.0f);
    HuSprGrpPosSet(hud->grpB, lbl_1_bss_30, -15.0f);
}

void fn_1_11F78(void)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;
    s16 i;
    s16 j;
    s16 mode;
    s16 tbl[4][15];

    fn_1_1234C();
    fn_1_17624(hud->grpA, 4);
    fn_1_17624(hud->grpB, 4);
    mode = lbl_1_bss_C90[0];
    for (i = 0; i < 4; i++) {
        lbl_1_bss_9C4[i].scores[0] = lbl_1_bss_9C4[i].unk_06;
        for (j = 0; j < lbl_1_data_910[mode]; j++) {
            tbl[i][j] = lbl_1_bss_9C4[i].scores[j];
            if (tbl[i][j] >= 999) {
                tbl[i][j] = 999;
            }
            fn_1_177F8(hud->grpB, (s16)(j * 3 + i * 15 * 3), tbl[i][j]);
        }
    }
    for (j = 0; j < lbl_1_data_910[mode]; j++) {
        HuSprBankSet(hud->grpB, j + 0xB4, *(s16 *)((u8 *)lbl_1_data_91C + mode * 0x70 + j * 8));
    }
    HuSprBankSet(hud->grpA, 0xB, lbl_1_bss_C90[0]);
    HuSprBankSet(hud->grpA, 0xC, (lbl_1_bss_C90[1] - 10) / 5);
    for (i = 0; i < 4; i++) {
        HuSprBankSet(hud->grpA, i + 0x11, lbl_1_bss_C30[i].unk_02[3]);
    }
    if (hud->unk_24C[3] == 0) {
        fn_1_14E60();
    } else if (hud->unk_24C[3] == 1) {
        fn_1_17624(hud->grpC, 4);
        HuSprAttrSet(hud->grpA, 1, 4);
        HuSprAttrSet(hud->grpA, 2, 4);
        HuSprAttrSet(hud->grpA, 3, 4);
        HuSprAttrSet(hud->grpC, 0, 4);
        i = 0xB4;
        j = 0;
        while (i < 0xC3) {
            HuSprAttrSet(hud->grpB, i, 4);
            i++;
            j++;
        }
        fn_1_166BC();
        fn_1_14CE0(hud->unk_24C[2]);
    } else if (hud->unk_24C[3] == 2) {
        fn_1_17624(hud->grpC, 4);
        HuSprAttrSet(hud->grpA, 1, 4);
        HuSprAttrSet(hud->grpA, 2, 4);
        HuSprAttrSet(hud->grpA, 3, 4);
        HuSprAttrSet(hud->grpC, 1, 4);
        i = 0xB4;
        j = 0;
        while (i < 0xC3) {
            HuSprAttrSet(hud->grpB, i, 4);
            i++;
            j++;
        }
        fn_1_166BC();
        fn_1_14CE0(hud->unk_24C[2]);
    }
}

/* Hides the HUD sprite groups, then the pointer model (the 4 player layout of fn_1_14948). */
void fn_1_1234C(void)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;

    fn_1_175A4(hud->grpA, 4);
    fn_1_175A4(hud->grpB, 4);
    fn_1_175A4(hud->grpC, 4);
    fn_1_166F4();
    fn_1_14E60();
}

void fn_1_123A4(OMOBJ *obj)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;
    BDR_SPR_DESC tbl[22] = {
    { 12, 90, 0, 0, 288.0f, 200.0f, 1.0f, 1.0f, 0.0f },
    { 19, 9, 2, 0, 327.0f, 231.0f, 0.8f, 0.8f, 0.0f },
    { 19, 9, 3, 0, 327.0f, 231.0f, 0.8f, 0.8f, 0.0f },
    { 13, 10, 0, 0, 327.0f, 231.0f, 1.0f, 1.0f, 0.0f },
    { 28, 10, 0, 0, 73.0f, 157.0f, 1.0f, 1.0f, 0.0f },
    { 19, 9, 0, 0, 73.0f, 157.0f, 0.8f, 0.8f, 0.0f },
    { 19, 9, 1, 0, 73.0f, 157.0f, 0.8f, 0.8f, 0.0f },
    { 14, 93, 0, 0, 336.0f, 172.0f, 1.0f, 1.0f, 0.0f },
    { 15, 93, 0, 0, 336.0f, 220.0f, 1.0f, 1.0f, 0.0f },
    { 16, 93, 0, 0, 336.0f, 268.0f, 1.0f, 1.0f, 0.0f },
    { 17, 93, 0, 0, 336.0f, 316.0f, 1.0f, 1.0f, 0.0f },
    { 25, 89, 0, 0, 86.0f, 124.0f, 1.0f, 1.0f, 0.0f },
    { 26, 89, 0, 0, 473.0f, 75.0f, 1.0f, 1.0f, 0.0f },
    { 27, 85, 0, 0, 73.0f, 174.0f, 1.0f, 1.0f, 0.0f },
    { 27, 85, 2, 0, 73.0f, 222.0f, 1.0f, 1.0f, 0.0f },
    { 27, 85, 4, 0, 73.0f, 270.0f, 1.0f, 1.0f, 0.0f },
    { 27, 85, 6, 0, 73.0f, 318.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 73.0f, 172.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 73.0f, 220.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 73.0f, 268.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 73.0f, 316.0f, 1.0f, 1.0f, 0.0f },
    { 3, 80, 0, 0, 104.0f, 75.0f, 1.0f, 1.0f, 0.0f },
    };
    s16 i;
    s16 k;
    s16 a;
    s16 b;

    hud->grpA = HuSprGrpCreate(22);
    hud->grpB = HuSprGrpCreate(0x158);
    hud->grpC = HuSprGrpCreate(2);
    for (i = 0; i < 22; i++) {
        if (tbl[i].animNo == -1) {
            continue;
        }
        hud->sprA[i] = HuSprCreate(lbl_1_bss_D7C[tbl[i].animNo], tbl[i].prio, tbl[i].bank);
        HuSprGrpMemberSet(hud->grpA, i, hud->sprA[i]);
        HuSprPosSet(hud->grpA, i, tbl[i].pos.x, tbl[i].pos.y);
        HuSprScaleSet(hud->grpA, i, tbl[i].scale.x, tbl[i].scale.y);
        HuSprZRotSet(hud->grpA, i, tbl[i].zRot);
    }
    HuSprAttrSet(hud->grpA, 4, 4);
    HuSprAttrSet(hud->grpA, 5, 4);
    HuSprAttrSet(hud->grpA, 6, 4);
    b = a = 0;
    i = 0;
    k = 0;
    while (i < 180) {
        if (k % 45 < 45) {
            hud->sprB[i] = HuSprCreate(lbl_1_bss_D7C[24], 0x5c, 0);
            HuSprGrpMemberSet(hud->grpB, i, hud->sprB[i]);
            if (k != 0 && k % 3 == 0) {
                b++;
            }
            if (k != 0 && k % 45 == 0) {
                a++;
                b = 0;
            }
            HuSprPosSet(hud->grpB, i, 0xa3 + (k % 3) * 20 + b * 0x43, a * 0x30 + 0xab);
        }
        i++;
        k++;
    }
    b = a = 0;
    i = 180;
    k = 0;
    while (i < 195) {
        hud->sprB[i] = HuSprCreate(lbl_1_bss_D7C[23], 0x59, 0);
        HuSprGrpMemberSet(hud->grpB, i, hud->sprB[i]);
        if (k != 0) {
            b++;
        }
        HuSprPosSet(hud->grpB, i, b * 0x43 + 0xb7, 124.0f);
        i++;
        k++;
    }
    hud->sprC[0] = HuSprCreate(lbl_1_bss_D7C[22], 0x5b, 0);
    HuSprGrpMemberSet(hud->grpC, 0, hud->sprC[0]);
    HuSprPosSet(hud->grpC, 0, 335.0f, 244.0f);
    hud->sprC[1] = HuSprCreate(lbl_1_bss_D7C[21], 0x5b, 0);
    HuSprGrpMemberSet(hud->grpC, 1, hud->sprC[1]);
    HuSprPosSet(hud->grpC, 1, 335.0f, 244.0f);
    HuSprGrpPosSet(hud->grpA, 0.0f, -15.0f);
    HuSprGrpPosSet(hud->grpB, 0.0f, -15.0f);
    HuSprGrpPosSet(hud->grpC, 0.0f, -15.0f);
    HuSprGrpDrawNoSet(hud->grpA, 0x40);
    HuSprGrpDrawNoSet(hud->grpB, 0x40);
    HuSprGrpDrawNoSet(hud->grpC, 0x40);
    HuSprGrpScissorSet(hud->grpB, 0xa2, 0x52, 0x1c3, 0x12c);
    hud->unk_24C[0] = 0;
    hud->unk_24C[1] = 0;
    hud->unk_24C[2] = 0;
    hud->unk_24C[3] = 0;
}

void fn_1_12958(void)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;
}

/* Per-frame update of the tag HUD (two tabs instead of four). */
void fn_1_12970(OMOBJ *obj)
{
    BDR_HUD *hud = &lbl_1_bss_3EA; /* unk_24C: cursor row, scroll offset, tab, page */

    if (obj->work[0]++ > 10) {
        if (hud->unk_24C[3] == 0 && (HuPadDStkDown[0] & 1)) {
            hud->unk_24C[0]--;
            obj->work[0] = 0;
            if (hud->unk_24C[0] < 0) {
                hud->unk_24C[0] = 0;
                hud->unk_24C[1]--;
                if (hud->unk_24C[1] < 0) {
                    hud->unk_24C[1] = 0;
                    obj->work[0] = 20;
                }
            }
            if (obj->work[0] == 0) {
                fn_1_16728(hud->grpA, 1);
            }
            if (obj->work[0] == 0) {
                HuAudFXPlay(0x25);
            }
        } else if (hud->unk_24C[3] == 0 && (HuPadDStkDown[0] & 2)) {
            hud->unk_24C[0]++;
            obj->work[0] = 0;
            if (hud->unk_24C[0] > 5) {
                hud->unk_24C[0] = 5;
                hud->unk_24C[1]++;
                if (hud->unk_24C[1] > lbl_1_data_910[lbl_1_bss_C90[0]] - 6) {
                    hud->unk_24C[1] = lbl_1_data_910[lbl_1_bss_C90[0]] - 6;
                    obj->work[0] = 20;
                }
            }
            if (obj->work[0] == 0) {
                fn_1_16728(hud->grpA, 2);
            }
            if (obj->work[0] == 0) {
                HuAudFXPlay(0x25);
            }
        } else if (hud->unk_24C[3] != 0 && (HuPadDStkDown[0] & 8)) {
            fn_1_16728(hud->grpA, 5);
            HuAudFXPlay(0x25);
            hud->unk_24C[2]--;
            if (hud->unk_24C[2] < 0) {
                hud->unk_24C[2] = 1;
            }
            fn_1_14C1C(hud->unk_24C[2]);
            obj->work[0] = 0;
        } else if (hud->unk_24C[3] != 0 && (HuPadDStkDown[0] & 4)) {
            fn_1_16728(hud->grpA, 6);
            HuAudFXPlay(0x25);
            hud->unk_24C[2]++;
            if (hud->unk_24C[2] > 1) {
                hud->unk_24C[2] = 0;
            }
            fn_1_14C1C(hud->unk_24C[2]);
            obj->work[0] = 0;
        } else if (HuPadBtnDown[0] & 0x20) {
            HuAudFXPlay(0x2C);
            hud->unk_24C[3]++;
            hud->unk_24C[3] = hud->unk_24C[3] % 3;
            fn_1_12ED0();
            obj->work[0] = 0;
        }
    }
    if (hud->unk_24C[3] == 0) {
        fn_1_16EB4(((u32 *)((u8 *)lbl_1_data_91C + lbl_1_bss_C90[0] * 0x70 + (hud->unk_24C[0] + hud->unk_24C[1]) * 8))[1], 0);
    } else if (hud->unk_24C[3] == 1) {
        fn_1_171BC(((u32 *)(lbl_1_bss_C90 + lbl_1_bss_9C4[hud->unk_24C[2]].player * 4))[10], 0);
        fn_1_16EB4(0xA0062, 0);
    } else if (hud->unk_24C[3] == 2) {
        fn_1_171BC(((u32 *)(lbl_1_bss_C90 + lbl_1_bss_9C4[hud->unk_24C[2]].player * 4))[10], 0);
        fn_1_16EB4(0xA0063, 0);
    }
    lbl_1_data_C08[0] = fn_1_17BC8(lbl_1_data_C08[0], hud->unk_24C[0] * 67 + 182, 3.0f);
    lbl_1_bss_34 = fn_1_17BC8(lbl_1_bss_34, -(hud->unk_24C[1] * 67), 3.0f);
    HuSprPosSet(hud->grpA, 3, lbl_1_data_C08[0], 231.0f);
    HuSprPosSet(hud->grpA, 1, lbl_1_data_C08[0] - 34.0f, 353.0f);
    HuSprPosSet(hud->grpA, 2, 34.0f + lbl_1_data_C08[0], 353.0f);
    HuSprGrpPosSet(hud->grpB, lbl_1_bss_34, -15.0f);
}

void fn_1_12ED0(void)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;
    s16 i;
    s16 j;
    BDR_HUD *hud2 = &lbl_1_bss_3EA;
    s16 mode;
    s16 tbl[4][15];

    fn_1_175A4(hud2->grpA, 4);
    fn_1_175A4(hud2->grpB, 4);
    fn_1_175A4(hud2->grpC, 4);
    fn_1_166F4();
    fn_1_14E60();
    fn_1_17624(hud->grpA, 4);
    fn_1_17624(hud->grpB, 4);
    mode = lbl_1_bss_C90[0];
    for (i = 0; i < 2; i++) {
        lbl_1_bss_9C4[i].scores[0] = lbl_1_bss_9C4[i].unk_06;
        for (j = 0; j < lbl_1_data_910[mode]; j++) {
            tbl[i][j] = lbl_1_bss_9C4[i].scores[j];
            if (tbl[i][j] >= 999) {
                tbl[i][j] = 999;
            }
            fn_1_177F8(hud->grpB, (s16)(j * 3 + i * 15 * 3), tbl[i][j]);
        }
    }
    for (j = 0; j < lbl_1_data_910[mode]; j++) {
        HuSprBankSet(hud->grpB, j + 0xB4, *(s16 *)((u8 *)lbl_1_data_91C + mode * 0x70 + j * 8));
    }
    HuSprBankSet(hud->grpA, 0xB, lbl_1_bss_C90[0]);
    HuSprBankSet(hud->grpA, 0xC, (lbl_1_bss_C90[1] - 10) / 5);
    for (i = 0; i < 4; i++) {
        HuSprBankSet(hud->grpA, i + 0x11, lbl_1_bss_C30[i].unk_02[3]);
    }
    if (hud->unk_24C[3] == 0) {
        fn_1_14E60();
    } else if (hud->unk_24C[3] == 1) {
        fn_1_17624(hud->grpC, 4);
        HuSprAttrSet(hud->grpA, 1, 4);
        HuSprAttrSet(hud->grpA, 2, 4);
        HuSprAttrSet(hud->grpA, 3, 4);
        HuSprAttrSet(hud->grpC, 0, 4);
        i = 0xB4;
        j = 0;
        while (i < 0xC3) {
            HuSprAttrSet(hud->grpB, i, 4);
            i++;
            j++;
        }
        fn_1_166BC();
        fn_1_14CE0(hud->unk_24C[2]);
    } else if (hud->unk_24C[3] == 2) {
        fn_1_17624(hud->grpC, 4);
        HuSprAttrSet(hud->grpA, 1, 4);
        HuSprAttrSet(hud->grpA, 2, 4);
        HuSprAttrSet(hud->grpA, 3, 4);
        HuSprAttrSet(hud->grpC, 1, 4);
        i = 0xB4;
        j = 0;
        while (i < 0xC3) {
            HuSprAttrSet(hud->grpB, i, 4);
            i++;
            j++;
        }
        fn_1_166BC();
        fn_1_14CE0(hud->unk_24C[2]);
    }
}

void fn_1_132C4(void)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;

    fn_1_175A4(hud->grpA, 4);
    fn_1_175A4(hud->grpB, 4);
    fn_1_175A4(hud->grpC, 4);
    fn_1_166F4();
    fn_1_14E60();
}

void fn_1_1331C(OMOBJ *obj)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;
    BDR_SPR_DESC tbl[22] = {
    { 12, 90, 0, 0, 288.0f, 200.0f, 1.0f, 1.0f, 0.0f },
    { 19, 9, 2, 0, 327.0f, 231.0f, 0.8f, 0.8f, 0.0f },
    { 19, 9, 3, 0, 327.0f, 231.0f, 0.8f, 0.8f, 0.0f },
    { 13, 10, 0, 0, 327.0f, 231.0f, 1.0f, 1.0f, 0.0f },
    { 28, 10, 0, 0, 73.0f, 157.0f, 1.0f, 1.0f, 0.0f },
    { 19, 9, 0, 0, 73.0f, 157.0f, 0.8f, 0.8f, 0.0f },
    { 19, 9, 1, 0, 73.0f, 157.0f, 0.8f, 0.8f, 0.0f },
    { 14, 93, 0, 0, 336.0f, 172.0f, 1.0f, 1.0f, 0.0f },
    { 14, 93, 0, 0, 336.0f, 220.0f, 1.0f, 1.0f, 0.0f },
    { 15, 93, 0, 0, 336.0f, 268.0f, 1.0f, 1.0f, 0.0f },
    { 15, 93, 0, 0, 336.0f, 316.0f, 1.0f, 1.0f, 0.0f },
    { 25, 89, 0, 0, 86.0f, 124.0f, 1.0f, 1.0f, 0.0f },
    { 26, 89, 0, 0, 473.0f, 75.0f, 1.0f, 1.0f, 0.0f },
    { -1, 85, 5, 0, 73.0f, 174.0f, 1.0f, 1.0f, 0.0f },
    { 27, 85, 1, 0, 73.0f, 198.0f, 1.0f, 1.0f, 0.0f },
    { 27, 85, 3, 0, 73.0f, 294.0f, 1.0f, 1.0f, 0.0f },
    { -1, 85, 7, 0, 73.0f, 318.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 49.0f, 196.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 97.0f, 196.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 49.0f, 292.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 97.0f, 292.0f, 1.0f, 1.0f, 0.0f },
    { 3, 80, 0, 0, 104.0f, 75.0f, 1.0f, 1.0f, 0.0f },
    };
    s16 i;
    s16 k;
    s16 a;
    s16 b;

    hud->grpA = HuSprGrpCreate(22);
    hud->grpB = HuSprGrpCreate(0x158);
    hud->grpC = HuSprGrpCreate(2);
    for (i = 0; i < 22; i++) {
        if (tbl[i].animNo == -1) {
            continue;
        }
        hud->sprA[i] = HuSprCreate(lbl_1_bss_D7C[tbl[i].animNo], tbl[i].prio, tbl[i].bank);
        HuSprGrpMemberSet(hud->grpA, i, hud->sprA[i]);
        HuSprPosSet(hud->grpA, i, tbl[i].pos.x, tbl[i].pos.y);
        HuSprScaleSet(hud->grpA, i, tbl[i].scale.x, tbl[i].scale.y);
        HuSprZRotSet(hud->grpA, i, tbl[i].zRot);
    }
    HuSprAttrSet(hud->grpA, 4, 4);
    HuSprAttrSet(hud->grpA, 5, 4);
    HuSprAttrSet(hud->grpA, 6, 4);
    b = a = 0;
    i = 0;
    k = 0;
    while (i < 90) {
        if (k % 45 < 45) {
            hud->sprB[i] = HuSprCreate(lbl_1_bss_D7C[24], 0x5c, 0);
            HuSprGrpMemberSet(hud->grpB, i, hud->sprB[i]);
            if (k != 0 && k % 3 == 0) {
                b++;
            }
            if (k != 0 && k % 45 == 0) {
                a++;
                b = 0;
            }
            HuSprPosSet(hud->grpB, i, 0xa3 + (k % 3) * 20 + b * 0x43, a * 0x60 + 0xc2);
        }
        i++;
        k++;
    }
    b = a = 0;
    i = 180;
    k = 0;
    while (i < 195) {
        hud->sprB[i] = HuSprCreate(lbl_1_bss_D7C[23], 0x59, 0);
        HuSprGrpMemberSet(hud->grpB, i, hud->sprB[i]);
        if (k != 0) {
            b++;
        }
        HuSprPosSet(hud->grpB, i, b * 0x43 + 0xb7, 124.0f);
        i++;
        k++;
    }
    hud->sprC[0] = HuSprCreate(lbl_1_bss_D7C[22], 0x5b, 0);
    HuSprGrpMemberSet(hud->grpC, 0, hud->sprC[0]);
    HuSprPosSet(hud->grpC, 0, 335.0f, 244.0f);
    hud->sprC[1] = HuSprCreate(lbl_1_bss_D7C[21], 0x5b, 0);
    HuSprGrpMemberSet(hud->grpC, 1, hud->sprC[1]);
    HuSprPosSet(hud->grpC, 1, 335.0f, 244.0f);
    HuSprGrpPosSet(hud->grpA, 0.0f, -15.0f);
    HuSprGrpPosSet(hud->grpB, 0.0f, -15.0f);
    HuSprGrpPosSet(hud->grpC, 0.0f, -15.0f);
    HuSprGrpDrawNoSet(hud->grpA, 0x40);
    HuSprGrpDrawNoSet(hud->grpB, 0x40);
    HuSprGrpDrawNoSet(hud->grpC, 0x40);
    HuSprGrpScissorSet(hud->grpB, 0xa2, 0x52, 0x1c3, 0x12c);
    hud->unk_24C[0] = 0;
    hud->unk_24C[1] = 0;
    hud->unk_24C[2] = 0;
    hud->unk_24C[3] = 0;
}

void fn_1_138D0(void)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;
}

/* Per-frame update of the team8 HUD (four tabs; tab names come through the rank table). */
void fn_1_138E8(OMOBJ *obj)
{
    BDR_HUD *hud = &lbl_1_bss_3EA; /* unk_24C: cursor row, scroll offset, tab, page */

    if (obj->work[0]++ > 10) {
        if (hud->unk_24C[3] == 0 && (HuPadDStkDown[0] & 1)) {
            hud->unk_24C[0]--;
            obj->work[0] = 0;
            if (hud->unk_24C[0] < 0) {
                hud->unk_24C[0] = 0;
                hud->unk_24C[1]--;
                if (hud->unk_24C[1] < 0) {
                    hud->unk_24C[1] = 0;
                    obj->work[0] = 20;
                }
            }
            if (obj->work[0] == 0) {
                fn_1_16728(hud->grpA, 1);
            }
            if (obj->work[0] == 0) {
                HuAudFXPlay(0x25);
            }
        } else if (hud->unk_24C[3] == 0 && (HuPadDStkDown[0] & 2)) {
            hud->unk_24C[0]++;
            obj->work[0] = 0;
            if (hud->unk_24C[0] > 5) {
                hud->unk_24C[0] = 5;
                hud->unk_24C[1]++;
                if (hud->unk_24C[1] > lbl_1_data_910[lbl_1_bss_C90[0]] - 6) {
                    hud->unk_24C[1] = lbl_1_data_910[lbl_1_bss_C90[0]] - 6;
                    obj->work[0] = 20;
                }
            }
            if (obj->work[0] == 0) {
                fn_1_16728(hud->grpA, 2);
            }
            if (obj->work[0] == 0) {
                HuAudFXPlay(0x25);
            }
        } else if (hud->unk_24C[3] != 0 && (HuPadDStkDown[0] & 8)) {
            fn_1_16728(hud->grpA, 5);
            HuAudFXPlay(0x25);
            hud->unk_24C[2]--;
            if (hud->unk_24C[2] < 0) {
                hud->unk_24C[2] = 3;
            }
            fn_1_14C1C(hud->unk_24C[2]);
            obj->work[0] = 0;
        } else if (hud->unk_24C[3] != 0 && (HuPadDStkDown[0] & 4)) {
            fn_1_16728(hud->grpA, 6);
            HuAudFXPlay(0x25);
            hud->unk_24C[2]++;
            if (hud->unk_24C[2] > 3) {
                hud->unk_24C[2] = 0;
            }
            fn_1_14C1C(hud->unk_24C[2]);
            obj->work[0] = 0;
        } else if (HuPadBtnDown[0] & 0x20) {
            HuAudFXPlay(0x25);
            hud->unk_24C[3]++;
            hud->unk_24C[3] = hud->unk_24C[3] % 3;
            fn_1_11F78();
            obj->work[0] = 0;
        }
    }
    if (hud->unk_24C[3] == 0) {
        fn_1_16EB4(((u32 *)((u8 *)lbl_1_data_91C + lbl_1_bss_C90[0] * 0x70 + (hud->unk_24C[0] + hud->unk_24C[1]) * 8))[1], 0);
    } else if (hud->unk_24C[3] == 1) {
        fn_1_171BC(((u32 *)(lbl_1_bss_C90 + lbl_1_bss_9C4[hud->unk_24C[2]].player * 4))[10], 0);
        fn_1_16EB4(0xA0062, 0);
    } else if (hud->unk_24C[3] == 2) {
        fn_1_171BC(((u32 *)(lbl_1_bss_C90 + lbl_1_bss_9C4[hud->unk_24C[2]].player * 4))[10], 0);
        fn_1_16EB4(0xA0063, 0);
    }
    lbl_1_data_C0C[0] = fn_1_17BC8(lbl_1_data_C0C[0], hud->unk_24C[0] * 67 + 182, 3.0f);
    lbl_1_bss_38 = fn_1_17BC8(lbl_1_bss_38, -(hud->unk_24C[1] * 67), 3.0f);
    HuSprPosSet(hud->grpA, 3, lbl_1_data_C0C[0], 231.0f);
    HuSprPosSet(hud->grpA, 1, lbl_1_data_C0C[0] - 34.0f, 353.0f);
    HuSprPosSet(hud->grpA, 2, 34.0f + lbl_1_data_C0C[0], 353.0f);
    HuSprGrpPosSet(hud->grpB, lbl_1_bss_38, -15.0f);
}

void fn_1_13E48(void)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;
    s16 i;
    s16 j;
    BDR_HUD *hud2 = &lbl_1_bss_3EA;
    s16 mode;
    s16 tbl[4][15];

    fn_1_175A4(hud2->grpA, 4);
    fn_1_175A4(hud2->grpB, 4);
    fn_1_175A4(hud2->grpC, 4);
    fn_1_166F4();
    fn_1_14E60();
    fn_1_17624(hud->grpA, 4);
    fn_1_17624(hud->grpB, 4);
    mode = lbl_1_bss_C90[0];
    for (i = 0; i < 4; i++) {
        lbl_1_bss_9C4[i].scores[0] = lbl_1_bss_9C4[i].unk_06;
        for (j = 0; j < lbl_1_data_910[mode]; j++) {
            tbl[i][j] = lbl_1_bss_9C4[i].scores[j];
            if (tbl[i][j] >= 999) {
                tbl[i][j] = 999;
            }
            fn_1_177F8(hud->grpB, (s16)(j * 3 + i * 15 * 3), tbl[i][j]);
        }
    }
    for (j = 0; j < lbl_1_data_910[mode]; j++) {
        HuSprBankSet(hud->grpB, j + 0xB4, *(s16 *)((u8 *)lbl_1_data_91C + mode * 0x70 + j * 8));
    }
    HuSprBankSet(hud->grpA, 0xB, lbl_1_bss_C90[0]);
    HuSprBankSet(hud->grpA, 0xC, (lbl_1_bss_C90[1] - 10) / 5);
    for (i = 0; i < 8; i++) {
        HuSprBankSet(hud->grpA, i + 0x11, lbl_1_bss_C30[i].unk_02[3]);
    }
    if (hud->unk_24C[3] == 0) {
        fn_1_14E60();
    } else if (hud->unk_24C[3] == 1) {
        fn_1_17624(hud->grpC, 4);
        HuSprAttrSet(hud->grpA, 1, 4);
        HuSprAttrSet(hud->grpA, 2, 4);
        HuSprAttrSet(hud->grpA, 3, 4);
        HuSprAttrSet(hud->grpC, 0, 4);
        i = 0xB4;
        j = 0;
        while (i < 0xC3) {
            HuSprAttrSet(hud->grpB, i, 4);
            i++;
            j++;
        }
        fn_1_166BC();
        fn_1_14CE0(hud->unk_24C[2]);
    } else if (hud->unk_24C[3] == 2) {
        fn_1_17624(hud->grpC, 4);
        HuSprAttrSet(hud->grpA, 1, 4);
        HuSprAttrSet(hud->grpA, 2, 4);
        HuSprAttrSet(hud->grpA, 3, 4);
        HuSprAttrSet(hud->grpC, 1, 4);
        i = 0xB4;
        j = 0;
        while (i < 0xC3) {
            HuSprAttrSet(hud->grpB, i, 4);
            i++;
            j++;
        }
        fn_1_166BC();
        fn_1_14CE0(hud->unk_24C[2]);
    }
}

void fn_1_1423C(void)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;

    fn_1_175A4(hud->grpA, 4);
    fn_1_175A4(hud->grpB, 4);
    fn_1_175A4(hud->grpC, 4);
    fn_1_166F4();
    fn_1_14E60();
}

void fn_1_14294(OMOBJ *obj)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;
    BDR_SPR_DESC tbl[26] = {
    { 12, 90, 0, 0, 288.0f, 200.0f, 1.0f, 1.0f, 0.0f },
    { 19, 9, 2, 0, 327.0f, 231.0f, 0.8f, 0.8f, 0.0f },
    { 19, 9, 3, 0, 327.0f, 231.0f, 0.8f, 0.8f, 0.0f },
    { 13, 10, 0, 0, 327.0f, 231.0f, 1.0f, 1.0f, 0.0f },
    { 28, 10, 0, 0, 73.0f, 157.0f, 1.0f, 1.0f, 0.0f },
    { 19, 9, 0, 0, 73.0f, 157.0f, 0.8f, 0.8f, 0.0f },
    { 19, 9, 1, 0, 73.0f, 157.0f, 0.8f, 0.8f, 0.0f },
    { 14, 93, 0, 0, 336.0f, 172.0f, 1.0f, 1.0f, 0.0f },
    { 15, 93, 0, 0, 336.0f, 220.0f, 1.0f, 1.0f, 0.0f },
    { 16, 93, 0, 0, 336.0f, 268.0f, 1.0f, 1.0f, 0.0f },
    { 17, 93, 0, 0, 336.0f, 316.0f, 1.0f, 1.0f, 0.0f },
    { 25, 89, 0, 0, 86.0f, 124.0f, 1.0f, 1.0f, 0.0f },
    { 26, 89, 0, 0, 473.0f, 75.0f, 1.0f, 1.0f, 0.0f },
    { 27, 85, 1, 0, 73.0f, 174.0f, 1.0f, 1.0f, 0.0f },
    { 27, 85, 3, 0, 73.0f, 222.0f, 1.0f, 1.0f, 0.0f },
    { 27, 85, 5, 0, 73.0f, 270.0f, 1.0f, 1.0f, 0.0f },
    { 27, 85, 7, 0, 73.0f, 318.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 49.0f, 172.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 49.0f, 220.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 49.0f, 268.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 49.0f, 316.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 97.0f, 172.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 97.0f, 220.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 97.0f, 268.0f, 1.0f, 1.0f, 0.0f },
    { 18, 80, 0, 0, 97.0f, 316.0f, 1.0f, 1.0f, 0.0f },
    { 3, 80, 0, 0, 104.0f, 75.0f, 1.0f, 1.0f, 0.0f },
    };
    s16 i;
    s16 k;
    s16 a;
    s16 b;

    hud->grpA = HuSprGrpCreate(26);
    hud->grpB = HuSprGrpCreate(0x158);
    hud->grpC = HuSprGrpCreate(2);
    for (i = 0; i < 26; i++) {
        if (tbl[i].animNo == -1) {
            continue;
        }
        hud->sprA[i] = HuSprCreate(lbl_1_bss_D7C[tbl[i].animNo], tbl[i].prio, tbl[i].bank);
        HuSprGrpMemberSet(hud->grpA, i, hud->sprA[i]);
        HuSprPosSet(hud->grpA, i, tbl[i].pos.x, tbl[i].pos.y);
        HuSprScaleSet(hud->grpA, i, tbl[i].scale.x, tbl[i].scale.y);
        HuSprZRotSet(hud->grpA, i, tbl[i].zRot);
    }
    HuSprAttrSet(hud->grpA, 4, 4);
    HuSprAttrSet(hud->grpA, 5, 4);
    HuSprAttrSet(hud->grpA, 6, 4);
    b = a = 0;
    i = 0;
    k = 0;
    while (i < 180) {
        if (k % 45 < 45) {
            hud->sprB[i] = HuSprCreate(lbl_1_bss_D7C[24], 0x5c, 0);
            HuSprGrpMemberSet(hud->grpB, i, hud->sprB[i]);
            if (k != 0 && k % 3 == 0) {
                b++;
            }
            if (k != 0 && k % 45 == 0) {
                a++;
                b = 0;
            }
            HuSprPosSet(hud->grpB, i, 0xa3 + (k % 3) * 20 + b * 0x43, a * 0x30 + 0xab);
        }
        i++;
        k++;
    }
    b = a = 0;
    i = 180;
    k = 0;
    while (i < 195) {
        hud->sprB[i] = HuSprCreate(lbl_1_bss_D7C[23], 0x59, 0);
        HuSprGrpMemberSet(hud->grpB, i, hud->sprB[i]);
        if (k != 0) {
            b++;
        }
        HuSprPosSet(hud->grpB, i, b * 0x43 + 0xb7, 124.0f);
        i++;
        k++;
    }
    hud->sprC[0] = HuSprCreate(lbl_1_bss_D7C[22], 0x5b, 0);
    HuSprGrpMemberSet(hud->grpC, 0, hud->sprC[0]);
    HuSprPosSet(hud->grpC, 0, 335.0f, 244.0f);
    hud->sprC[1] = HuSprCreate(lbl_1_bss_D7C[21], 0x5b, 0);
    HuSprGrpMemberSet(hud->grpC, 1, hud->sprC[1]);
    HuSprPosSet(hud->grpC, 1, 335.0f, 244.0f);
    HuSprGrpPosSet(hud->grpA, 0.0f, -15.0f);
    HuSprGrpPosSet(hud->grpB, 0.0f, -15.0f);
    HuSprGrpPosSet(hud->grpC, 0.0f, -15.0f);
    HuSprGrpDrawNoSet(hud->grpA, 0x40);
    HuSprGrpDrawNoSet(hud->grpB, 0x40);
    HuSprGrpDrawNoSet(hud->grpC, 0x40);
    HuSprGrpScissorSet(hud->grpB, 0xa2, 0x52, 0x1c3, 0x12c);
    hud->unk_24C[0] = 0;
    hud->unk_24C[1] = 0;
    hud->unk_24C[2] = 0;
    hud->unk_24C[3] = 0;
}

void fn_1_14848(void) {}

void fn_1_1484C(OMOBJ *obj)
{
    if (!lbl_1_bss_C90[3]) {
        fn_1_11A40(obj);
    } else if (lbl_1_bss_C90[4]) {
        fn_1_138E8(obj);
    } else {
        fn_1_12970(obj);
    }
}

void fn_1_148BC(void)
{
    s16 *p;

    if (!lbl_1_bss_C90[3]) {
        fn_1_11F78();
    } else if (lbl_1_bss_C90[4]) {
        fn_1_13E48();
    } else {
        fn_1_12ED0();
    }
    p = lbl_1_bss_6FE;
    fn_1_175A4(*p, 4);
    lbl_1_bss_2C->objFunc = fn_1_1484C;
}

/* Hides the HUD per layout (single, team8, tag; all three copies are identical), then ends the HUD object. */
void fn_1_14948(void)
{
    BDR_HUD *hud;

    if (!lbl_1_bss_C90[3]) {
        hud = &lbl_1_bss_3EA;
        fn_1_175A4(hud->grpA, 4);
        fn_1_175A4(hud->grpB, 4);
        fn_1_175A4(hud->grpC, 4);
        fn_1_166F4();
        fn_1_14E60();
    } else if (lbl_1_bss_C90[4]) {
        BDR_HUD *hud2 = &lbl_1_bss_3EA;
        fn_1_175A4(hud2->grpA, 4);
        fn_1_175A4(hud2->grpB, 4);
        fn_1_175A4(hud2->grpC, 4);
        fn_1_166F4();
        fn_1_14E60();
    } else {
        BDR_HUD *hud3 = &lbl_1_bss_3EA;
        fn_1_175A4(hud3->grpA, 4);
        fn_1_175A4(hud3->grpB, 4);
        fn_1_175A4(hud3->grpC, 4);
        fn_1_166F4();
        fn_1_14E60();
    }
    lbl_1_bss_2C->objFunc = NULL;
}

/* Object init for the HUD: builds the sprites for the current mode, hides the groups and hands off. */
void fn_1_14A5C(OMOBJ *obj)
{
    BDR_HUD *hud;

    if (!lbl_1_bss_C90[3]) {
        fn_1_123A4(obj);
    } else if (lbl_1_bss_C90[4]) {
        fn_1_14294(obj);
    } else {
        fn_1_1331C(obj);
    }
    if (!lbl_1_bss_C90[3]) {
        hud = &lbl_1_bss_3EA;
        fn_1_175A4(hud->grpA, 4);
        fn_1_175A4(hud->grpB, 4);
        fn_1_175A4(hud->grpC, 4);
        fn_1_166F4();
        fn_1_14E60();
    } else if (lbl_1_bss_C90[4]) {
        BDR_HUD *hud2 = &lbl_1_bss_3EA;
        fn_1_175A4(hud2->grpA, 4);
        fn_1_175A4(hud2->grpB, 4);
        fn_1_175A4(hud2->grpC, 4);
        fn_1_166F4();
        fn_1_14E60();
    } else {
        BDR_HUD *hud3 = &lbl_1_bss_3EA;
        fn_1_175A4(hud3->grpA, 4);
        fn_1_175A4(hud3->grpB, 4);
        fn_1_175A4(hud3->grpC, 4);
        fn_1_166F4();
        fn_1_14E60();
    }
    lbl_1_bss_2C->objFunc = NULL;
    obj->objFunc = NULL;
}

void fn_1_14BCC(void)
{
    if (!lbl_1_bss_C90[3]) {
        BDR_HUD *hud = &lbl_1_bss_3EA;
    } else if (!lbl_1_bss_C90[4]) {
        BDR_HUD *hud = &lbl_1_bss_3EA;
    }
}

/* Converts the screen anchor of slot `slotNo` of the current layout to 3D and stores it in bss_44[0]. */
void fn_1_14C1C(s16 slotNo)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;
    s32 base;
    Vec pos;

    if (!lbl_1_bss_C90[3]) {
        base = 0;
    } else if (lbl_1_bss_C90[4]) {
        base = 0;
    } else {
        base = 4;
    }
    Hu3D2Dto3D(&((Vec *)lbl_1_data_BC0)[slotNo + base], 1, &pos);
    lbl_1_bss_44[0].x = pos.x;
    lbl_1_bss_44[0].y = pos.y;
    lbl_1_bss_44[0].z = pos.z;
}

/* Shows the HUD pointer: places the pointer model at slot `slotNo` and remembers its position in bss_44[0]. */
void fn_1_14CE0(s16 slotNo)
{
    BDR_HUD *hud = &lbl_1_bss_3EA;
    OMOBJ *other = lbl_1_bss_20;
    s32 base;
    Vec pos;

    if (!lbl_1_bss_C90[3]) {
        base = 0;
    } else if (lbl_1_bss_C90[4]) {
        base = 0;
    } else {
        base = 4;
    }
    HuSprAttrReset(hud->grpA, 4, 4);
    HuSprAttrReset(hud->grpA, 5, 4);
    HuSprAttrReset(hud->grpA, 6, 4);
    fn_1_17AA4(other->mdlId[0], &((Vec *)lbl_1_data_BC0)[slotNo + base], NULL);
    Hu3DModelRotSet(other->mdlId[0], 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(other->mdlId[0], 0.4f, 0.4f, 0.4f);
    Hu3DModelPosGet(other->mdlId[0], &pos);
    lbl_1_bss_44[0].x = pos.x;
    lbl_1_bss_44[0].y = pos.y;
    lbl_1_bss_44[0].z = pos.z;
}

/* Shows the pointer model and the three label sprites. */
void fn_1_14E60(void)
{
    OMOBJ *other = lbl_1_bss_20;
    HUSPR_GROUPID *grp = &lbl_1_bss_3EA.grpA;

    Hu3DModelAttrSet(other->mdlId[0], 1);
    HuSprAttrSet(*grp, 4, 4);
    HuSprAttrSet(*grp, 5, 4);
    HuSprAttrSet(*grp, 6, 4);
}

/* Object init for the pointer model: model, idle motion, hidden until positioned. */
void fn_1_14EE0(OMOBJ *obj)
{
    OMOBJ *other;
    HUSPR_GROUPID *grp;

    omSetStatBit(obj, 0x100);
    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x30023, BDR_HEAP_NUM, HEAP_DATA));
    obj->mtnId[0] = Hu3DMotionIDGet(obj->mdlId[0]);
    Hu3DModelLayerSet(obj->mdlId[0], 3);
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, 0x40000001);
    Hu3DModelScaleSet(obj->mdlId[0], 0.5f, 0.5f, 0.5f);
    other = lbl_1_bss_20;
    grp = &lbl_1_bss_3EA.grpA;
    Hu3DModelAttrSet(other->mdlId[0], 1);
    HuSprAttrSet(*grp, 4, 4);
    HuSprAttrSet(*grp, 5, 4);
    HuSprAttrSet(*grp, 6, 4);
    obj->objFunc = fn_1_1502C;
}

/* Per-frame update for the pointer model: eases it toward its target and places the labels. */
void fn_1_1502C(OMOBJ *obj)
{
    HUSPR_GROUPID *grp = &lbl_1_bss_3EA.grpA;
    Vec pos;
    Vec out;

    Hu3DModelPosGet(obj->mdlId[0], &pos);
    fn_1_17BF8(&pos, lbl_1_bss_44, 3.0f);
    Hu3DModelPosSetV(obj->mdlId[0], &pos);
    Hu3D3Dto2D(&pos, 1, &out);
    if (0.0f == pos.x && 0.0f == pos.y && 0.0f == pos.z) {
        HuSprDrawNoSet(*grp, 4, 127);
        HuSprDrawNoSet(*grp, 5, 127);
        HuSprDrawNoSet(*grp, 6, 127);
    } else {
        HuSprDrawNoSet(*grp, 4, 0);
        HuSprDrawNoSet(*grp, 5, 0);
        HuSprDrawNoSet(*grp, 6, 0);
        HuSprPosSet(*grp, 4, 8.0f + out.x, 15.0f + out.y);
        HuSprPosSet(*grp, 5, 62.0f + out.x, 15.0f + out.y - 20.0f);
        HuSprPosSet(*grp, 6, 62.0f + out.x, 20.0f + (15.0f + out.y));
    }
}

/* Custom sprite draw callback for the stats graph: scales the per player history into the
 * graph area and draws a textured line strip per player (the selected tab is opaque). */
void fn_1_15218(HUSPRITE *sp)
{
    s16 i;
    Mtx matrix;
    Vec points[55];
    f32 max;
    Vec direction;
    Vec offsets[55][2];
    u8 alpha;
    s16 j;
    s16 playerCount = 0;
    s16 graphCount;
    BDR_HUD *hud = &lbl_1_bss_3EA;

    PSMTXScale(matrix, sp->scale.x, sp->scale.y, 1.0f);
    mtxTransCat(matrix, sp->pos.x, sp->pos.y, 0.0f);
    PSMTXConcat(*sp->groupMtx, matrix, matrix);
    GXLoadPosMtxImm(matrix, GX_PNMTX0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    HuSprTexLoad(lbl_1_bss_74, 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    graphCount = lbl_1_bss_C90[1];
    if (lbl_1_bss_C90[2] == 1 && hud->unk_24C[3] == 1) {
        graphCount++;
    }
    lbl_1_bss_3C = hud->unk_24C[2];
    if (lbl_1_bss_C90[3] == 1) {
        if (lbl_1_bss_C90[4]) {
            playerCount = 4;
        } else {
            playerCount = 2;
        }
    } else {
        playerCount = 4;
    }
    max = 0.0f;
    for (i = 0; i < playerCount; i++) {
        for (j = 0; j <= graphCount; j++) {
            if (hud->unk_24C[3] == 1) {
                if (max < lbl_1_bss_7A[i][j]) {
                    max = lbl_1_bss_7A[i][j];
                }
            } else if (max < lbl_1_bss_232[i][j]) {
                max = lbl_1_bss_232[i][j];
            }
        }
    }
    max = 184.0f / max;

    for (i = 0; i < playerCount; i++) {
        for (j = 0; j <= graphCount; j++) {
            points[j].x = (f32)j * (400.0f / (f32)graphCount);
            if (hud->unk_24C[3] == 1) {
                points[j].y = (f32)(-lbl_1_bss_7A[i][j]);
                points[j].y *= max;
                lbl_1_bss_3E = 1;
            } else {
                points[j].y = (f32)(-lbl_1_bss_232[i][j]);
                points[j].y *= max;
                lbl_1_bss_40 = 1;
            }
            points[j].z = 0.0f;
        }

        for (j = 0; j <= graphCount; j++) {
            if (j < graphCount) {
                direction.x = points[j + 1].x - points[j].x;
                direction.y = points[j + 1].y - points[j].y;
                direction.z = 0.0f;
                PSVECNormalize(&direction, &direction);
            }
            offsets[j][0].x = 3.0f * -direction.y;
            offsets[j][0].y = 3.0f * direction.x;
            offsets[j][1].x = 3.0f * direction.y;
            offsets[j][1].y = 3.0f * -direction.x;
        }

        alpha = 0x20;
        if (i == lbl_1_bss_3C) {
            alpha = 0xFF;
        }

        for (j = 0; j < graphCount; j++) {
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            direction.x = points[j].x + offsets[j][0].x;
            direction.y = points[j].y + offsets[j][0].y;
            GXPosition3f32(direction.x, direction.y, 0.0f);
            GXColor4u8(lbl_1_data_C10[i].r, lbl_1_data_C10[i].g, lbl_1_data_C10[i].b, alpha);
            GXTexCoord2f32(0.0f, 1.0f);
            direction.x = points[j].x + offsets[j][1].x;
            direction.y = points[j].y + offsets[j][1].y;
            GXPosition3f32(direction.x, direction.y, 0.0f);
            GXColor4u8(lbl_1_data_C10[i].r, lbl_1_data_C10[i].g, lbl_1_data_C10[i].b, alpha);
            GXTexCoord2f32(0.0f, 0.0f);
            direction.x = points[j + 1].x + offsets[j][1].x;
            direction.y = points[j + 1].y + offsets[j][1].y;
            GXPosition3f32(direction.x, direction.y, 0.0f);
            GXColor4u8(lbl_1_data_C10[i].r, lbl_1_data_C10[i].g, lbl_1_data_C10[i].b, alpha);
            GXTexCoord2f32(1.0f, 0.0f);
            direction.x = points[j + 1].x + offsets[j][0].x;
            direction.y = points[j + 1].y + offsets[j][0].y;
            GXPosition3f32(direction.x, direction.y, 0.0f);
            GXColor4u8(lbl_1_data_C10[i].r, lbl_1_data_C10[i].g, lbl_1_data_C10[i].b, alpha);
            GXTexCoord2f32(1.0f, 1.0f);
        }
    }
}

/* Creates the host sprite group with its draw callback, anim and starting position. */
void fn_1_15F54(void)
{
    HUSPRID sprId;

    lbl_1_bss_78 = HuSprGrpCreate(2);
    sprId = HuSprFuncCreate(fn_1_15218, 0);
    lbl_1_bss_74 = HuSprAnimRead(HuDataSelHeapReadNum(0x30027, BDR_HEAP_NUM, HEAP_DATA));
    HuSprGrpMemberSet(lbl_1_bss_78, 0, sprId);
    HuSprPosSet(lbl_1_bss_78, 0, 148.0f, 320.0f);
    HuSprAttrSet(lbl_1_bss_78, 0, 4);
}


/* Builds the per-entry star and coin history tables (bss_7A, bss_232): one column per turn, then a final column with the end totals. */
void fn_1_16020(void)
{
    s16 i;
    s16 j;

    if (!lbl_1_bss_C90[3]) {
        for (i = 0; i < 4; i++) {
            for (j = 0; j <= lbl_1_bss_C90[1]; j++) {
                lbl_1_bss_7A[i][j] = GwPlayer[i].starHist[j];
                lbl_1_bss_232[i][j] = GwPlayer[i].coinHist[j];
            }
            lbl_1_bss_7A[i][0] = lbl_1_bss_9C4[i].scores[14];
            lbl_1_bss_232[i][0] = 10;
            if (lbl_1_bss_C90[2] == 1) {
                lbl_1_bss_7A[i][j] = lbl_1_bss_9C4[i].unk_06;
            }
        }
    } else if (lbl_1_bss_C90[4]) {
        for (i = 0; i < 4; i++) {
            OSReport(lbl_1_data_C20, lbl_1_bss_9B4[i], lbl_1_bss_9B4[i + 4]);
            for (j = 0; j <= lbl_1_bss_C90[1]; j++) {
                lbl_1_bss_7A[i][j] = GwPlayer[lbl_1_bss_9B4[i]].starHist[j] + GwPlayer[lbl_1_bss_9B4[i + 4]].starHist[j];
                lbl_1_bss_232[i][j] = GwPlayer[lbl_1_bss_9B4[i]].coinHist[j] + GwPlayer[lbl_1_bss_9B4[i + 4]].coinHist[j];
            }
            lbl_1_bss_7A[i][0] = lbl_1_bss_9C4[i].scores[14];
            lbl_1_bss_232[i][0] = 20;
            if (lbl_1_bss_C90[2] == 1) {
                lbl_1_bss_7A[i][j] = lbl_1_bss_9C4[i].unk_06;
            }
        }
    } else {
        for (i = 0; i < 2; i++) {
            OSReport(lbl_1_data_C20, lbl_1_bss_9B4[i * 2], lbl_1_bss_9B4[i * 2 + 1]);
            for (j = 0; j <= lbl_1_bss_C90[1]; j++) {
                lbl_1_bss_7A[i][j] = GwPlayer[lbl_1_bss_9B4[i * 2]].starHist[j] + GwPlayer[lbl_1_bss_9B4[i * 2 + 1]].starHist[j];
                lbl_1_bss_232[i][j] = GwPlayer[lbl_1_bss_9B4[i * 2]].coinHist[j] + GwPlayer[lbl_1_bss_9B4[i * 2 + 1]].coinHist[j];
            }
            lbl_1_bss_7A[i][0] = lbl_1_bss_9C4[i].scores[14];
            lbl_1_bss_232[i][0] = 20;
            if (lbl_1_bss_C90[2] == 1) {
                lbl_1_bss_7A[i][j] = lbl_1_bss_9C4[i].unk_06;
            }
        }
    }
}

void fn_1_166BC(void)
{
    fn_1_16020();
    HuSprAttrReset(lbl_1_bss_78, 0, 4);
}

void fn_1_166F4(void)
{
    HuSprAttrSet(lbl_1_bss_78, 0, 4);
}

/* Spawns the sprite pulse process for sprite (hi16 group, lo16 member). */
void fn_1_16728(s32 groupId, s32 memberNo)
{
    HUPROCESS *proc = NULL;

    proc = HuPrcChildCreate(fn_1_16798, 0x3000, 0x3000, 0, lbl_1_bss_D20);
    proc->property = (void *)((groupId << 16) | (u16)memberNo);
}

/* Process: pulses the sprite scale around 0.8 over a half sine, then ends. */
void fn_1_16798(void)
{
    HUPROCESS *proc = HuPrcCurrentGet();
    u32 prop = (u32)proc->property;
    s16 groupId = prop >> 16;
    s16 memberNo = (u16)prop;
    f32 angle = 0.0f;
    f32 pulse;

    HuSprScaleSet(groupId, memberNo, 0.8f, 0.8f);
    for (;;) {
        pulse = 0.49999995231628414 * sin(M_PI * angle / 180.0);
        HuSprScaleSet(groupId, memberNo, 0.8f + pulse, 0.8f + pulse);
        angle += 22.5f;
        if (angle >= 180.0f) {
            break;
        }
        HuPrcVSleep();
    }
    HuSprScaleSet(groupId, memberNo, 0.8f, 0.8f);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Child process: starts one fireworks entry process (up to 5) every 60 frames. */
void fn_1_168D4(void)
{
    while (1) {
        if (lbl_1_bss_8 < 5) {
            lbl_1_bss_8++;
            HuPrcChildCreate(fn_1_16944, 0x3000, 0x3000, 0, lbl_1_bss_D20);
        } else {
            HuPrcSleep(60);
        }
    }
}

/* Spawns a one-shot effect model at a random spot, plays it to its end, then frees the process. */
void fn_1_16944(void)
{
    s32 x;
    s32 z;
    HU3D_MODELID mdl;
    s32 kind;

    HuPrcSleep((u32)frandmod(60));
    kind = (u32)frandmod(3);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x30016 + kind, BDR_HEAP_NUM, HEAP_DATA));
    x = (u32)frandmod(4000) - 2000;
    z = -(u32)frandmod(1500);
    OSReport(lbl_1_data_C38, x, z);
    Hu3DModelPosSet(mdl, x, 0.0f, z);
    Hu3DMotionTimeSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrReset(mdl, 0x40000002);
    Hu3DModelLayerSet(mdl, 1);
    HuAudFXPlay(0x39A);
    while (1) {
        if (Hu3DMotionEndCheck(mdl)) {
            break;
        }
        HuPrcVSleep();
    }
    Hu3DModelKill(mdl);
    lbl_1_bss_8--;
    HuPrcEnd();
}

/* Wipe out (type 1) and wait for it to finish. */
void fn_1_16AC4(void)
{
    WipeCreate(1, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
}

void fn_1_16B08(void)
{
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
}

void fn_1_16B4C(OMCAMERAVIEW *view, s32 frames, u32 cameraSelection)
{
    s32 i;

    omCameraViewMoveSimpleMulti(cameraSelection, view, frames);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
    }
}

void fn_1_16BAC(OMCAMERAVIEW *view, s32 frames, u32 cameraSelection)
{
    omCameraViewMoveSimpleMulti(cameraSelection, view, frames);
}
