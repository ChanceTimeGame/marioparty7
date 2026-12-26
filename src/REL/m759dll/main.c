#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgseq.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/wipe.h"
#include "game/printfunc.h"

/*
 * m759dll: MP7 minigame REL. Every function has a body; fn_1_1AA8
 * (the MgSeq main callback) is a cleaned m2c draft, not yet byte-exact.
 */

/* Engine callbacks: MGSEQFUNC is (s16 mode, s16 frame). */
void ObjectSetup(void);
void fn_1_184(s16 mode, s16 frame);
void fn_1_13B0(s16 mode, s16 frame);
void fn_1_1A54(s16 mode, s16 frame);
void fn_1_1AA8(s16 mode, s16 frame);
void fn_1_26FA4(s16 mode, s16 frame);
void fn_1_27A84(s16 mode, s16 frame);
void fn_1_293CC(s16 mode, s16 frame);
void fn_1_296CC(OMOBJ *obj);
void fn_1_2AA18(s32 arg0 );
void fn_1_2BE7C(s32 idx);
void fn_1_2C260(s32 idx);
void fn_1_2C644(void);
s32 fn_1_2D138(s32 seId, Vec pos);
void fn_1_2D24C(Vec *in, Vec *out);
HuVecF fn_1_2D3FC(HU3D_MODELID modelId, HuVecF scale);
HuVecF fn_1_2D4F4(HU3D_MODELID modelId, HuVecF scale);
double fn_1_2D5EC(double x);

extern const u32 pad_03_00000000_rodata[4];
extern const HuVecF lbl_1_rodata_10[4];
extern const HuVecF lbl_1_rodata_40[2];
extern const f32 lbl_1_rodata_58[4];
extern const f32 lbl_1_rodata_68;
extern const f32 lbl_1_rodata_6C;
extern const f32 lbl_1_rodata_70;
extern const f32 lbl_1_rodata_7C;
extern const f32 lbl_1_rodata_80;
extern const f32 lbl_1_rodata_84;
extern const f32 lbl_1_rodata_88;
extern const f32 lbl_1_rodata_8C;
extern const f32 lbl_1_rodata_90;
extern const f32 lbl_1_rodata_94;
extern const f32 lbl_1_rodata_98;
extern const f32 lbl_1_rodata_9C;
extern const f32 lbl_1_rodata_A0;
extern const f32 lbl_1_rodata_A4;
extern const f32 lbl_1_rodata_A8;
extern const f32 lbl_1_rodata_AC;
extern const f32 lbl_1_rodata_B0;
extern const f32 lbl_1_rodata_B4;
extern const f32 lbl_1_rodata_B8;
extern const f64 lbl_1_rodata_C0[1];
typedef struct M759Angles {
    /* 0x0 */ f32 v[4];
} M759Angles;
extern const M759Angles lbl_1_rodata_C8;
extern const f64 lbl_1_rodata_D8[1];
extern const f64 lbl_1_rodata_E0[1];
extern const f32 lbl_1_rodata_E8;
extern const f64 lbl_1_rodata_F0[1];
extern const f32 lbl_1_rodata_F8;
extern const f32 lbl_1_rodata_FC;
extern const f64 lbl_1_rodata_100[1];
extern const f64 lbl_1_rodata_108[1];
extern const f64 lbl_1_rodata_110[1];
extern const f64 lbl_1_rodata_118[1];
extern const f64 lbl_1_rodata_120[1];
extern const f64 lbl_1_rodata_128[1];
extern const f64 lbl_1_rodata_130[1];
extern const f64 lbl_1_rodata_138[1];
extern const f64 lbl_1_rodata_140[1];
extern const f64 lbl_1_rodata_148[1];
/* Two 4-entry s32 tables copied into unused locals of fn_1_27A84. */
typedef struct M759Table4 {
    /* 0x0 */ s32 v[4];
} M759Table4;
extern const M759Table4 lbl_1_rodata_150;
extern const M759Table4 lbl_1_rodata_160;
extern const f32 lbl_1_rodata_170;
extern const f32 lbl_1_rodata_174;
extern const f32 lbl_1_rodata_178;
extern const f32 lbl_1_rodata_17C;
extern const f32 lbl_1_rodata_180;
extern const f32 lbl_1_rodata_184;
extern const f64 lbl_1_rodata_188[1];
extern const f64 lbl_1_rodata_190[1];
extern const f64 lbl_1_rodata_198[1];
extern const f64 lbl_1_rodata_1A0[1];
extern const f32 lbl_1_rodata_1A8;
extern const f32 lbl_1_rodata_1AC;
extern const f64 lbl_1_rodata_1B0[1];
extern const f64 lbl_1_rodata_1B8[1];
extern const f64 lbl_1_rodata_1C0[1];
extern const f64 lbl_1_rodata_1C8[1];
extern const f64 lbl_1_rodata_1D0[1];
extern const f64 lbl_1_rodata_1D8[1];
extern const f32 lbl_1_rodata_1E0;
extern const f32 lbl_1_rodata_1E4;
extern const f64 lbl_1_rodata_1E8[1];
extern const f64 lbl_1_rodata_1F0[1];
extern const f64 lbl_1_rodata_1F8[1];
extern const f64 lbl_1_rodata_200[1];
extern const f64 lbl_1_rodata_208[3];

s16 lbl_1_data_0[2] = { 0, 0 };
u32 lbl_1_data_4[2] = { 0xffffffff, 0xffffffff };
u32 lbl_1_data_C[2] = { 0xffffffff, 0xffffffff };
s32 lbl_1_data_14[6] = { 0xa, 0x14, 0x1e, 0x28, 0x32, 0x3c };
s32 lbl_1_data_2C[2] = { 0x0, 0x0 };
s32 lbl_1_data_34[2] = { 0x0, 0x0 };
s32 lbl_1_data_3C[2] = { 0x0, 0x0 };
u32 lbl_1_data_44[2] = { 0x2, 0x2 };
u32 lbl_1_data_4C[2] = { 0x0, 0x0 };
s32 lbl_1_data_54[3] = { 0x0, 0x0, 0x1 };
u32 lbl_1_data_60[2] = { 0xc8, 0xc8 };
u32 lbl_1_data_68[2] = { 0x3c, 0x3c };
s32 lbl_1_data_70 = 0xffffffff;
s32 lbl_1_data_74 = 0xffffffff;
s32 lbl_1_data_78[2][4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 } };
s32 lbl_1_data_98[2] = { 0, 0 };
HuVecF lbl_1_data_A0[2] = { { 0.0f, 2.0f, 0.0f }, { 0.0f, 2.0f, 0.0f } };
HuVecF lbl_1_data_B8 = { 1.0f, 0.0f, 1.0f };
char lbl_1_data_EC[] = "mg759-kuri-null07";
char lbl_1_data_FE[] = "mg759-kuri-null10";
char lbl_1_data_110[] = "mg759-kuri-null06";
char lbl_1_data_122[] = "mg759-kuri-null1";
char lbl_1_data_133[] = "mg759-kuri-null05";
char lbl_1_data_145[] = "mg759-kuri-null04";
char lbl_1_data_157[] = "mg759-kuri-null15";
char lbl_1_data_169[] = "mg759-kuri-null11";
char lbl_1_data_17B[] = "mg759-kuri-null03";
char lbl_1_data_18D[] = "mg759-kuri-null08";
char lbl_1_data_19F[] = "mg759-kuri-null09";
char lbl_1_data_1B1[] = "mg759-kuri-null12";
char lbl_1_data_1C3[] = "mg759-kuri-null14";
char lbl_1_data_1D5[] = "mg759-kuri-null2";
char lbl_1_data_1E6[] = "mg759-kuri-null16";
char lbl_1_data_1F8[] = "mg759-kuri-null13";
u32 lbl_1_data_24C[6] = { 0xaa003a, 0xb00000, 0xb00004, 0xb00006, 0xb00007, 0x0 };
char lbl_1_data_264[] = "mg759-hook";
char lbl_1_data_26F[] = "%f,%f,%f";
s16 lbl_1_bss_0;
s16 lbl_1_bss_2;
s32 lbl_1_bss_4;
s32 lbl_1_bss_8;
s32 lbl_1_bss_C;
s32 lbl_1_bss_10;
s32 lbl_1_bss_14;
s32 lbl_1_bss_18;
s32 lbl_1_bss_1C;
s32 lbl_1_bss_20[0x3];
s32 lbl_1_bss_2C;
s32 lbl_1_bss_30;
s32 lbl_1_bss_34[0x3];
s32 lbl_1_bss_40;
s32 lbl_1_bss_44;
s16 lbl_1_bss_48[0x12];
f32 lbl_1_bss_6C;
f32 lbl_1_bss_70;
f32 lbl_1_bss_74;
HuVecF lbl_1_bss_78[2];
HuVecF lbl_1_bss_90[6];
HuVecF lbl_1_bss_D8;
HuVecF lbl_1_bss_E4;
HuVecF lbl_1_bss_F0;
HuVecF lbl_1_bss_FC;
HuVecF lbl_1_bss_108;
HuVecF lbl_1_bss_114;
f32 lbl_1_bss_120[0x2];
f32 lbl_1_bss_128[0x2];
s32 lbl_1_bss_130[2];
s32 lbl_1_bss_138[2];
s32 lbl_1_bss_140[10];
s32 lbl_1_bss_168;
s32 lbl_1_bss_16C[0x2];
s32 lbl_1_bss_174[0x2];
s32 lbl_1_bss_17C;
s32 lbl_1_bss_180;
s32 lbl_1_bss_184[0x24];
s32 lbl_1_bss_214[0x24];
s32 lbl_1_bss_2A4;
s32 lbl_1_bss_2A8[0x4];
s32 lbl_1_bss_2B8[0x2];
s32 lbl_1_bss_2C0[2];
s32 lbl_1_bss_2C8[2];
s32 lbl_1_bss_2D0[2];
s32 lbl_1_bss_2D8[6];
s32 lbl_1_bss_2F0;
s32 lbl_1_bss_2F4[2];
s32 lbl_1_bss_2FC[2];
s32 lbl_1_bss_304[0x2];
s32 lbl_1_bss_30C[0x2];
s32 lbl_1_bss_314[0x2];
s32 lbl_1_bss_31C[2][4];
s32 lbl_1_bss_33C[0x2];
s32 lbl_1_bss_344[0x2];
s16 lbl_1_bss_34C;
s16 lbl_1_bss_34E[2][4];
s16 lbl_1_bss_35E[2];
s16 lbl_1_bss_362[2];
s16 lbl_1_bss_366[2];
s16 lbl_1_bss_36A[0x3];
s16 lbl_1_bss_370[0x8];
s16 lbl_1_bss_380[0x4];
s16 lbl_1_bss_388[0x24];
s16 lbl_1_bss_3D0[3][0x24];
s16 lbl_1_bss_4A8;
s16 lbl_1_bss_4AA[0x2];
s16 lbl_1_bss_4AE[2][5];
s16 lbl_1_bss_4C2[0x3];
OMOBJMAN *lbl_1_bss_4C8;

/* Pointer tables (declared last so every referenced symbol is already known). */
/* Hook object names for the two team models (copied to a local in fn_1_184). */
typedef struct M759HookNames {
    /* 0x0 */ char *name[2];
} M759HookNames;
const M759HookNames lbl_1_rodata_74 = { { lbl_1_data_264, lbl_1_data_264 } };
char *lbl_1_data_20C[16] = { lbl_1_data_EC, lbl_1_data_FE, lbl_1_data_110, lbl_1_data_122, lbl_1_data_133, lbl_1_data_145, lbl_1_data_157, lbl_1_data_169, lbl_1_data_17B, lbl_1_data_18D, lbl_1_data_19F, lbl_1_data_1B1, lbl_1_data_1C3, lbl_1_data_1D5, lbl_1_data_1E6, lbl_1_data_1F8 };

/* lbl_1_data_C4: MGSEQPARAM for the module (maxTime 30 s, timer at bottom). */
MGSEQPARAM lbl_1_data_C4 = {
    /* 0x00 */ 30,
    /* 0x02 */ MGTIMER_POS_BOTTOM,
    /* 0x04 */ fn_1_184,
    /* 0x08 */ fn_1_13B0,
    /* 0x0C */ fn_1_1A54,
    /* 0x10 */ fn_1_1AA8,
    /* 0x14 */ fn_1_26FA4,
    /* 0x18 */ fn_1_27A84,
    /* 0x1C */ fn_1_293CC,
    /* 0x20 */ NULL,
    /* 0x24 */ NULL,
};

void ObjectSetup(void)
{
    HU3D_LIGHTID light;

    lbl_1_bss_4C8 = omInitObjMan(0x32, 0x2000);
    omGameSysInit(lbl_1_bss_4C8);
    light = Hu3DGLightCreate(lbl_1_rodata_68, lbl_1_rodata_6C, lbl_1_rodata_6C, lbl_1_rodata_68,
                             lbl_1_rodata_70, lbl_1_rodata_70, 0xFF, 0xFF, 0xFF);
    Hu3DGLightInfinitytSet(light);
    omAddObjEx(lbl_1_bss_4C8, 0x7FDA, 0, 0, -1, fn_1_296CC);
    MgSeqCreate(&lbl_1_data_C4);
}

void fn_1_1A54(s16 mode, s16 frame)
{
    if (lbl_1_data_74 == -1 && frame == 2) {
        lbl_1_data_74 = HuAudBGMPlay(0x3C);
    }
}

double fn_1_2D5EC(double x)
{
    return __fabs(x);
}

/* Nudges a model scale (x and z up, y down by 0.05), stores it to the model and returns it. */
HuVecF fn_1_2D3FC(HU3D_MODELID modelId, HuVecF scale)
{
    scale.x = scale.x + lbl_1_rodata_1F8[0];
    scale.y = scale.y - lbl_1_rodata_1F8[0];
    scale.z = scale.z + lbl_1_rodata_1F8[0];
    if (scale.x > lbl_1_rodata_148[0]) {
        (void)0; // MATCH HACK
    }
    if (scale.y < lbl_1_rodata_148[0]) {
        (void)0; // MATCH HACK
    }
    if (scale.z > lbl_1_rodata_148[0]) {
        (void)0; // MATCH HACK
    }
    Hu3DModelScaleSetV(modelId, &scale);
    return scale;
}

/* MgSeq winner callback: the team with the higher score celebrates and each of its players gets the 10 coin bonus, a tie plays the draw text. */
void fn_1_293CC(s16 mode, s16 frame)
{
    s16 none = -1;
    s32 i;
    s16 id2;
    s16 id;

    lbl_1_bss_40 = 1;
    if (frame == 1) {
        if (lbl_1_bss_8 > lbl_1_bss_C) {
            CharMotionShiftSet(lbl_1_bss_362[0], lbl_1_bss_4AE[0][3], lbl_1_rodata_68, lbl_1_rodata_184, 0);
            CharMotionShiftSet(lbl_1_bss_362[1], lbl_1_bss_4AE[1][4], lbl_1_rodata_68, lbl_1_rodata_184, 0);
            for (i = 0; i < 4; i++) {
                if (GwPlayerConf[i].grp == 0) {
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[i].mgCoinBonus = 10;
                    }
                    id = GMesCreate(4, 3, GwPlayerConf[i].charNo, none, none, none, none, none, none, none);
                }
            }
            HuAudJinglePlay(0x68);
        } else if (lbl_1_bss_C > lbl_1_bss_8) {
            CharMotionShiftSet(lbl_1_bss_362[0], lbl_1_bss_4AE[0][4], lbl_1_rodata_68, lbl_1_rodata_184, 0);
            CharMotionShiftSet(lbl_1_bss_362[1], lbl_1_bss_4AE[1][3], lbl_1_rodata_68, lbl_1_rodata_184, 0);
            for (i = 0; i < 4; i++) {
                if (GwPlayerConf[i].grp == 1) {
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[i].mgCoinBonus = 10;
                    }
                    id2 = GMesCreate(4, 3, GwPlayerConf[i].charNo, none, none, none, none, none, none, none);
                }
            }
            HuAudJinglePlay(0x68);
        } else {
            GMesCreate(2, 2);
            lbl_1_bss_30 = 1;
            HuAudJinglePlay(0x6A);
        }
    }
}

/* OMOBJ callback: rotates two models while lbl_1_bss_30 is 1, then runs the phase tables (lbl_1_bss_44 vs lbl_1_data_14[k]) that reposition model rows 0..2 and swap the shown model of each pair. */
void fn_1_296CC(OMOBJ *obj)
{
    s32 i;

    if (lbl_1_bss_30 == 1) {
        lbl_1_bss_128[0] += lbl_1_rodata_188[0];
        lbl_1_bss_128[1] += lbl_1_rodata_188[0];
        Hu3DModelRotSet(lbl_1_bss_4AA[0], lbl_1_rodata_68, lbl_1_bss_128[0], lbl_1_rodata_68);
        Hu3DModelRotSet(lbl_1_bss_4AA[1], lbl_1_rodata_68, lbl_1_bss_128[1], lbl_1_rodata_68);
    }

    if (lbl_1_bss_40 == 1 && lbl_1_bss_C > lbl_1_bss_8) {
        if (lbl_1_bss_44 == lbl_1_data_14[0]) {
            for (i = 0; i < 6; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[2][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                } else {
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                }
            }
            lbl_1_data_14[0] += 0x3c;
        } else if (lbl_1_bss_44 == lbl_1_data_14[1]) {
            for (i = 6; i < 12; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[2][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                } else {
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                }
            }
            lbl_1_data_14[1] += 0x3c;
        } else if (lbl_1_bss_44 == lbl_1_data_14[2]) {
            for (i = 12; i < 18; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[2][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                } else {
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                }
            }
            lbl_1_data_14[2] += 0x3c;
        } else if (lbl_1_bss_44 == lbl_1_data_14[3]) {
            for (i = 18; i < 24; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[2][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                } else {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                }
            }
            lbl_1_data_14[3] += 0x3c;
        } else if (lbl_1_bss_44 == lbl_1_data_14[4]) {
            for (i = 24; i < 30; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[2][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                } else {
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                }
            }
            lbl_1_data_14[4] += 0x3c;
        } else if (lbl_1_bss_44 == lbl_1_data_14[5]) {
            for (i = 30; i < 36; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[2][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                } else {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                }
            }
            lbl_1_data_14[5] += 0x3c;
        }
        lbl_1_bss_44++;
    } else if (lbl_1_bss_40 == 1 && lbl_1_bss_C < lbl_1_bss_8) {
        if (lbl_1_bss_44 == lbl_1_data_14[0]) {
            for (i = 0; i < 6; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[1][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                } else {
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                }
            }
            lbl_1_data_14[0] += 0x3c;
        } else if (lbl_1_bss_44 == lbl_1_data_14[1]) {
            for (i = 6; i < 12; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[1][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                } else {
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                }
            }
            lbl_1_data_14[1] += 0x3c;
        } else if (lbl_1_bss_44 == lbl_1_data_14[2]) {
            for (i = 12; i < 18; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[1][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                } else {
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                }
            }
            lbl_1_data_14[2] += 0x3c;
        } else if (lbl_1_bss_44 == lbl_1_data_14[3]) {
            for (i = 18; i < 24; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[1][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                } else {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                }
            }
            lbl_1_data_14[3] += 0x3c;
        } else if (lbl_1_bss_44 == lbl_1_data_14[4]) {
            for (i = 24; i < 30; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[1][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                } else {
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                }
            }
            lbl_1_data_14[4] += 0x3c;
        } else if (lbl_1_bss_44 == lbl_1_data_14[5]) {
            for (i = 30; i < 36; i++) {
                Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[1][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                } else {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                }
            }
            lbl_1_data_14[5] += 0x3c;
        }
        lbl_1_bss_44++;
    }
}

/* Second model scale nudge: x and z up, y down by 0.05, clamps tested but empty, applies via Hu3DModelScaleSetV and returns it. */
HuVecF fn_1_2D4F4(HU3D_MODELID modelId, HuVecF scale)
{
    scale.x = scale.x - lbl_1_rodata_1F8[0];
    scale.y = scale.y + lbl_1_rodata_1F8[0];
    scale.z = scale.z - lbl_1_rodata_1F8[0];
    if (scale.x < lbl_1_rodata_140[0]) {
        (void)0; // MATCH HACK
    }
    if (scale.y > lbl_1_rodata_200[0]) {
        (void)0; // MATCH HACK
    }
    if (scale.z < lbl_1_rodata_140[0]) {
        (void)0; // MATCH HACK
    }
    Hu3DModelScaleSetV(modelId, &scale);
    return scale;
}

/* Steps one rotation track (angle lbl_1_bss_128[idx], target lbl_1_bss_120[idx]) toward its target by 10 degrees and applies it to the model. */
void fn_1_2BE7C(s32 idx)
{
    if (lbl_1_bss_128[idx] <= lbl_1_rodata_E8 && lbl_1_bss_120[idx] == lbl_1_rodata_F8) {
        lbl_1_bss_128[idx] = lbl_1_rodata_1A8;
    } else if (lbl_1_bss_128[idx] >= lbl_1_rodata_FC && lbl_1_rodata_68 == lbl_1_bss_120[idx]) {
        lbl_1_bss_120[idx] = lbl_1_rodata_1A8;
    } else if (lbl_1_bss_128[idx] >= lbl_1_rodata_F8 && lbl_1_rodata_68 == lbl_1_bss_120[idx]) {
        lbl_1_bss_120[idx] = lbl_1_rodata_1A8;
    } else if (lbl_1_bss_128[idx] >= lbl_1_rodata_F8 && lbl_1_rodata_E8 == lbl_1_bss_120[idx]) {
        lbl_1_bss_120[idx] = lbl_1_rodata_1AC;
    }
    if (lbl_1_bss_128[idx] < lbl_1_bss_120[idx]) {
        lbl_1_bss_128[idx] += lbl_1_rodata_1B0[0];
        Hu3DModelRotSet(lbl_1_bss_4AA[idx], lbl_1_rodata_68, lbl_1_bss_128[idx], lbl_1_rodata_68);
    } else if (lbl_1_bss_128[idx] > lbl_1_bss_120[idx]) {
        lbl_1_bss_128[idx] -= lbl_1_rodata_1B0[0];
        Hu3DModelRotSet(lbl_1_bss_4AA[idx], lbl_1_rodata_68, lbl_1_bss_128[idx], lbl_1_rodata_68);
    }
    if (lbl_1_bss_128[idx] == lbl_1_bss_120[idx]) {
        lbl_1_data_54[idx] = 0;
        if (lbl_1_bss_128[idx] >= lbl_1_rodata_1A8) {
            lbl_1_bss_128[idx] -= lbl_1_rodata_1A8;
        }
    }
}

/* Identical to fn_1_2BE7C. */
void fn_1_2C260(s32 idx)
{
    if (lbl_1_bss_128[idx] <= lbl_1_rodata_E8 && lbl_1_bss_120[idx] == lbl_1_rodata_F8) {
        lbl_1_bss_128[idx] = lbl_1_rodata_1A8;
    } else if (lbl_1_bss_128[idx] >= lbl_1_rodata_FC && lbl_1_rodata_68 == lbl_1_bss_120[idx]) {
        lbl_1_bss_120[idx] = lbl_1_rodata_1A8;
    } else if (lbl_1_bss_128[idx] >= lbl_1_rodata_F8 && lbl_1_rodata_68 == lbl_1_bss_120[idx]) {
        lbl_1_bss_120[idx] = lbl_1_rodata_1A8;
    } else if (lbl_1_bss_128[idx] >= lbl_1_rodata_F8 && lbl_1_rodata_E8 == lbl_1_bss_120[idx]) {
        lbl_1_bss_120[idx] = lbl_1_rodata_1AC;
    }
    if (lbl_1_bss_128[idx] < lbl_1_bss_120[idx]) {
        lbl_1_bss_128[idx] += lbl_1_rodata_1B0[0];
        Hu3DModelRotSet(lbl_1_bss_4AA[idx], lbl_1_rodata_68, lbl_1_bss_128[idx], lbl_1_rodata_68);
    } else if (lbl_1_bss_128[idx] > lbl_1_bss_120[idx]) {
        lbl_1_bss_128[idx] -= lbl_1_rodata_1B0[0];
        Hu3DModelRotSet(lbl_1_bss_4AA[idx], lbl_1_rodata_68, lbl_1_bss_128[idx], lbl_1_rodata_68);
    }
    if (lbl_1_bss_128[idx] == lbl_1_bss_120[idx]) {
        lbl_1_data_54[idx] = 0;
        if (lbl_1_bss_128[idx] >= lbl_1_rodata_1A8) {
            lbl_1_bss_128[idx] -= lbl_1_rodata_1A8;
        }
    }
}

/* Normalizes the XZ part of in into out (y is zeroed); a zero XZ length gives a zero vector. */
void fn_1_2D24C(Vec *in, Vec *out)
{
    f32 mag = sqrtf(in->x * in->x + in->z * in->z);

    if (mag == 0.0f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    } else {
        f32 inv = 1.0f / mag;

        out->x = in->x * inv;
        out->y = 0.0f;
        out->z = in->z * inv;
    }
}

#pragma dont_inline on
/* Plays sound seId panned by where pos sits relative to the camera (horizontal look-at, XZ direction, 127 volume). */
s32 fn_1_2D138(s32 seId, Vec pos)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec rel;
    Mtx mtx;
    f32 pan;
    s16 ret;
    s32 vol = 0x7F;
    s32 cam = 1;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(&pos, &camPos, &dir);
    dir.y = lbl_1_rodata_68;
    fn_1_2D24C(&dir, &rel);
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &rel, &rel);
    pan = lbl_1_rodata_1E0 * (lbl_1_rodata_80 + rel.x) / 2.0f;
    ret = HuAudFXPlayVolPan(seId, vol, pan);
    return ret;
}
#pragma dont_inline reset

#pragma dont_inline on
/* MgSeq fadeIn callback: places the two team models, grows them in from frame 60 to 79, then hides the floor tiles under them. */
void fn_1_13B0(s16 mode, s16 frame)
{
    s32 i;

    Hu3DModelPosSet(lbl_1_bss_4AA[0], lbl_1_bss_344[0], lbl_1_rodata_B4, lbl_1_bss_33C[0]);
    Hu3DModelPosSet(lbl_1_bss_366[0], lbl_1_bss_344[0], lbl_1_rodata_B4, lbl_1_bss_33C[0]);
    Hu3DModelPosSet(lbl_1_bss_4AA[1], lbl_1_bss_344[1], lbl_1_rodata_B4, lbl_1_bss_33C[1]);
    Hu3DModelPosSet(lbl_1_bss_366[1], lbl_1_bss_344[1], lbl_1_rodata_B4, lbl_1_bss_33C[1]);
    if (frame >= 60 && frame <= 79) {
        for (i = 0; i < 2; i++) {
            lbl_1_data_A0[i] = fn_1_2D3FC(lbl_1_bss_4AA[i], lbl_1_data_A0[i]);
        }
        if (frame == 60) {
            HuAudFXPlay(0x6AF);
            Hu3DModelAttrReset(lbl_1_bss_4AA[0], 1);
            Hu3DModelAttrReset(lbl_1_bss_4AA[1], 1);
            Hu3DModelAttrReset(lbl_1_bss_366[0], 1);
            Hu3DModelAttrReset(lbl_1_bss_366[1], 1);
            Hu3DMotionTimeSet(lbl_1_bss_36A[0], lbl_1_rodata_68);
            Hu3DModelAttrReset(lbl_1_bss_36A[0], 1);
            Hu3DMotionTimeSet(lbl_1_bss_36A[1], lbl_1_rodata_68);
            Hu3DModelAttrReset(lbl_1_bss_36A[1], 1);
        }
    }
    if (lbl_1_data_54[0] == 1) {
        fn_1_2BE7C(0);
    }
    if (lbl_1_data_54[1] == 1) {
        fn_1_2C260(1);
    }
    Hu3DModelPosGet(lbl_1_bss_4AA[0], &lbl_1_bss_108);
    Hu3DModelPosGet(lbl_1_bss_4AA[1], &lbl_1_bss_114);
    if (frame > 90) {
        for (i = 0; i < 36; i++) {
            Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
            if (lbl_1_bss_FC.x == lbl_1_bss_108.x && lbl_1_bss_FC.z == lbl_1_bss_108.z) {
                Hu3DModelAttrSet(lbl_1_bss_3D0[0][i], 1);
                Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1);
                if (lbl_1_bss_16C[0] != i) {
                    Hu3DMotionTimeSet(lbl_1_bss_388[i], lbl_1_rodata_68);
                    Hu3DModelAttrReset(lbl_1_bss_388[i], 1);
                    lbl_1_bss_16C[0] = i;
                }
            }
            if (lbl_1_bss_FC.x == lbl_1_bss_114.x && lbl_1_bss_FC.z == lbl_1_bss_114.z) {
                Hu3DModelAttrSet(lbl_1_bss_3D0[0][i], 1);
                Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
                Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1);
                if (lbl_1_bss_16C[1] != i) {
                    Hu3DMotionTimeSet(lbl_1_bss_388[i], lbl_1_rodata_68);
                    Hu3DModelAttrReset(lbl_1_bss_388[i], 1);
                    lbl_1_bss_16C[1] = i;
                }
            }
        }
    }
    if (frame >= 135) {
        MgSeqModeNext();
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* MgSeq finish callback: shrinks each team model back, wraps a model that left the field to the opposite edge, regrows it, and fades the BGM once the timer message is done. */
void fn_1_1AA8(s16 mode, s16 frame)
{
    M759Angles angles = lbl_1_rodata_C8;
    Vec pos[2];
    s32 rows[2];
    f64 dist;
    s32 padNo;
    s32 dif;
    s32 dir;
    s32 dir2;
    s32 k;
    s32 j;
    s32 i;

    mode = MgSeqModeGet();
    if ((frame >= 0) && (frame < 0xA)) {
        lbl_1_data_B8.y += lbl_1_rodata_D8[0];
        for (k = 0; k < 4; k++) {
            if (frame == 0) {
                Hu3DModelAttrSet(lbl_1_bss_370[k], 0x40000001U);
                Hu3DModelAttrReset(lbl_1_bss_370[k], 1U);
            }
            Hu3DModelScaleSet(lbl_1_bss_370[k], lbl_1_data_B8.x, lbl_1_data_B8.y, lbl_1_data_B8.z);
        }
    }
    Hu3DModelPosGet(lbl_1_bss_4AA[0], &lbl_1_bss_108);
    Hu3DModelPosGet(lbl_1_bss_4AA[1], &lbl_1_bss_114);
    rows[0] = 1;
    rows[1] = 2;
    lbl_1_bss_4 = 0;
    lbl_1_data_3C[0] = 0;
    lbl_1_data_3C[1] = 0;
    for (i = 0; i < 2; i++) {
        lbl_1_bss_2D8[i] = 0;
        lbl_1_bss_2D0[i] = 0;
        lbl_1_bss_2C8[i] = 0;
        lbl_1_bss_2C0[i] = 0;
    }
    for (i = 0; i < 0x24; i++) {
        if (Hu3DModelAttrGet(lbl_1_bss_3D0[1][i]) != 1) {
            lbl_1_data_3C[0] += 1;
        } else if (Hu3DModelAttrGet(lbl_1_bss_3D0[0][i]) != 1) {
            lbl_1_bss_4 += 1;
        } else if (Hu3DModelAttrGet(lbl_1_bss_3D0[2][i]) != 1) {
            lbl_1_data_3C[1] += 1;
        }
    }
    if ((s32) lbl_1_bss_10 == 0) {
        for (i = 0; i < 2; i++) {
            if (GwPlayerConf[lbl_1_bss_174[i]].iscom != 0) {
                padNo = -1;
            } else {
                padNo = GwPlayerConf[lbl_1_bss_174[i]].padNo;
            }
            lbl_1_bss_2F0 = padNo;
            if (((s32) lbl_1_bss_2F0 == -1) && (i == 0)) {
                lbl_1_data_44[0] = (u32) lbl_1_bss_174[0];
                lbl_1_data_4C[0] = 1;
            } else if (((s32) lbl_1_bss_2F0 == -1) && (i == 1)) {
                lbl_1_data_44[1] = (u32) lbl_1_bss_174[1];
                lbl_1_data_4C[1] = 1;
            }
            if ((s32) lbl_1_bss_2F0 == -1) {
                dif = GwPlayerConf[lbl_1_data_44[i]].dif;
                if (i == 0) {
                    lbl_1_data_44[i] = 0;
                } else if (i == 1) {
                    lbl_1_data_44[i] = 1;
                }
            }
            if (dif == 0) {
                lbl_1_bss_2FC[i] = 0x12C;
                lbl_1_bss_2F4[i] = 0x1E;
                lbl_1_bss_2A8[i] = 0x3C;
                lbl_1_bss_138[i] = 7;
                lbl_1_bss_130[i] = 0;
            } else if (dif == 1) {
                lbl_1_bss_2FC[i] = 0x78;
                lbl_1_bss_2F4[i] = 0x10;
                lbl_1_bss_2A8[i] = 0x1E;
                lbl_1_bss_138[i] = 4;
                lbl_1_bss_130[i] = 2;
            } else if (dif == 2) {
                lbl_1_bss_2FC[i] = 0x3C;
                lbl_1_bss_2F4[i] = 8;
                lbl_1_bss_2A8[i] = 0xF;
                lbl_1_bss_138[i] = 2;
                lbl_1_bss_130[i] = 5;
            } else if (dif == 3) {
                lbl_1_bss_2FC[i] = 1;
                lbl_1_bss_2F4[i] = 6;
                lbl_1_bss_2A8[i] = 1;
                lbl_1_bss_138[i] = 1;
                lbl_1_bss_130[i] = 5;
            }
        }
        lbl_1_bss_10 = 1;
    }
    if (mode != 5) {

    } else {
        if (((s32) lbl_1_data_4C[0] == 0) && ((s32) (lbl_1_bss_31C[0][0] + lbl_1_bss_31C[0][1] + lbl_1_bss_31C[0][2] + lbl_1_bss_31C[0][3]) <= 2) && ((s32) lbl_1_data_2C[0] == 0)) {
            if (HuPadStkX[lbl_1_bss_35E[0]] > lbl_1_rodata_E0[0]) {
                if (((s32) lbl_1_bss_31C[0][0] == 0) && ((s32) lbl_1_bss_31C[0][1] == 0) && ((s32) lbl_1_bss_31C[0][2] == 0) && ((s32) lbl_1_bss_31C[0][3] == 0)) {
                    if ((f32) lbl_1_bss_344[0] > lbl_1_rodata_58[0]) {
                        lbl_1_bss_14 = 1;
                    } else if (((f32) lbl_1_bss_33C[0] > lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[0] < -lbl_1_rodata_58[0])) {
                        lbl_1_bss_18 = 1;
                    } else {
                        lbl_1_bss_31C[0][0] = 1;
                        lbl_1_bss_120[0] = lbl_1_rodata_E8;
                        lbl_1_data_54[0] = 1;
                    }
                    if ((s32) lbl_1_data_78[0][0] == 0) {
                        pos[0].x = (f32) lbl_1_bss_344[0];
                        pos[0].y = lbl_1_rodata_68;
                        pos[0].z = (f32) lbl_1_bss_33C[0];
                        lbl_1_bss_34E[0][0] = fn_1_2D138(0x6B0, pos[0]);
                        lbl_1_data_78[0][0] = 1;
                    }
                } else {
                    if (((f32) lbl_1_bss_344[0] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_344[0] <= lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[0] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[0] <= lbl_1_rodata_58[0]) & (lbl_1_bss_31C[0][1] == 1 || lbl_1_bss_31C[0][2] == 1 || lbl_1_bss_31C[0][3] == 1)) {
                        lbl_1_data_4[0] = 0;
                        lbl_1_bss_120[0] = lbl_1_rodata_E8;
                        lbl_1_data_54[0] = 1;
                    }
                }
                if ((s32) lbl_1_data_78[0][0] == 0) {
                    pos[0].x = (f32) lbl_1_bss_344[0];
                    pos[0].y = lbl_1_rodata_68;
                    pos[0].z = (f32) lbl_1_bss_33C[0];
                    lbl_1_bss_34E[0][0] = fn_1_2D138(0x6B0, pos[0]);
                    lbl_1_data_78[0][0] = 1;
                }
            } else if (HuPadStkX[lbl_1_bss_35E[0]] < lbl_1_rodata_F0[0]) {
                if (((s32) lbl_1_bss_31C[0][0] == 0) && ((s32) lbl_1_bss_31C[0][1] == 0) && ((s32) lbl_1_bss_31C[0][2] == 0) && ((s32) lbl_1_bss_31C[0][3] == 0)) {
                    if ((f32) lbl_1_bss_344[0] < -lbl_1_rodata_58[0]) {
                        lbl_1_bss_14 = 1;
                    } else if (((f32) lbl_1_bss_33C[0] > lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[0] < -lbl_1_rodata_58[0])) {
                        lbl_1_bss_18 = 1;
                    } else {
                        lbl_1_bss_31C[0][1] = 1;
                        lbl_1_bss_120[0] = lbl_1_rodata_F8;
                        lbl_1_data_54[0] = 1;
                    }
                    if ((s32) lbl_1_data_78[0][1] == 0) {
                        pos[0].x = (f32) lbl_1_bss_344[0];
                        pos[0].y = lbl_1_rodata_68;
                        pos[0].z = (f32) lbl_1_bss_33C[0];
                        lbl_1_bss_34E[0][1] = fn_1_2D138(0x6B0, pos[0]);
                        lbl_1_data_78[0][1] = 1;
                    }
                } else {
                    if (((f32) lbl_1_bss_344[0] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_344[0] <= lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[0] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[0] <= lbl_1_rodata_58[0]) & (lbl_1_bss_31C[0][0] == 1 || lbl_1_bss_31C[0][2] == 1 || lbl_1_bss_31C[0][3] == 1)) {
                        lbl_1_data_4[0] = 1;
                        lbl_1_bss_120[0] = lbl_1_rodata_F8;
                        lbl_1_data_54[0] = 1;
                    }
                }
                if ((s32) lbl_1_data_78[0][1] == 0) {
                    pos[0].x = (f32) lbl_1_bss_344[0];
                    pos[0].y = lbl_1_rodata_68;
                    pos[0].z = (f32) lbl_1_bss_33C[0];
                    lbl_1_bss_34E[0][1] = fn_1_2D138(0x6B0, pos[0]);
                    lbl_1_data_78[0][1] = 1;
                }
            } else if (HuPadStkY[lbl_1_bss_35E[0]] > lbl_1_rodata_E0[0]) {
                if (((s32) lbl_1_bss_31C[0][1] == 0) && ((s32) lbl_1_bss_31C[0][0] == 0) && ((s32) lbl_1_bss_31C[0][2] == 0) && ((s32) lbl_1_bss_31C[0][3] == 0)) {
                    if (((f32) lbl_1_bss_344[0] > lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[0] < -lbl_1_rodata_58[0])) {
                        lbl_1_bss_14 = 1;
                    } else if ((f32) lbl_1_bss_33C[0] < -lbl_1_rodata_58[0]) {
                        lbl_1_bss_18 = 1;
                    } else {
                        lbl_1_bss_31C[0][2] = 1;
                        lbl_1_bss_120[0] = lbl_1_rodata_FC;
                        lbl_1_data_54[0] = 1;
                    }
                    if ((s32) lbl_1_data_78[0][2] == 0) {
                        pos[0].x = (f32) lbl_1_bss_344[0];
                        pos[0].y = lbl_1_rodata_68;
                        pos[0].z = (f32) lbl_1_bss_33C[0];
                        lbl_1_bss_34E[0][2] = fn_1_2D138(0x6B0, pos[0]);
                        lbl_1_data_78[0][2] = 1;
                    }
                } else {
                    if (((f32) lbl_1_bss_344[0] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_344[0] <= lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[0] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[0] <= lbl_1_rodata_58[0]) & (lbl_1_bss_31C[0][1] == 1 || lbl_1_bss_31C[0][0] == 1 || lbl_1_bss_31C[0][3] == 1)) {
                        lbl_1_data_C[0] = 2;
                        lbl_1_bss_120[0] = lbl_1_rodata_FC;
                        lbl_1_data_54[0] = 1;
                    }
                }
                if ((s32) lbl_1_data_78[0][2] == 0) {
                    pos[0].x = (f32) lbl_1_bss_344[0];
                    pos[0].y = lbl_1_rodata_68;
                    pos[0].z = (f32) lbl_1_bss_33C[0];
                    lbl_1_bss_34E[0][2] = fn_1_2D138(0x6B0, pos[0]);
                    lbl_1_data_78[0][2] = 1;
                }
            } else if (HuPadStkY[lbl_1_bss_35E[0]] < lbl_1_rodata_F0[0]) {
                if (((s32) lbl_1_bss_31C[0][1] == 0) && ((s32) lbl_1_bss_31C[0][2] == 0) && ((s32) lbl_1_bss_31C[0][0] == 0) && ((s32) lbl_1_bss_31C[0][3] == 0)) {
                    if (((f32) lbl_1_bss_344[0] > lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[0] < -lbl_1_rodata_58[0])) {
                        lbl_1_bss_14 = 1;
                    } else if ((f32) lbl_1_bss_33C[0] > lbl_1_rodata_58[0]) {
                        lbl_1_bss_18 = 1;
                    } else {
                        lbl_1_bss_31C[0][3] = 1;
                        lbl_1_bss_120[0] = lbl_1_rodata_68;
                        lbl_1_data_54[0] = 1;
                    }
                    if ((s32) lbl_1_data_78[0][3] == 0) {
                        pos[0].x = (f32) lbl_1_bss_344[0];
                        pos[0].y = lbl_1_rodata_68;
                        pos[0].z = (f32) lbl_1_bss_33C[0];
                        lbl_1_bss_34E[0][3] = fn_1_2D138(0x6B0, pos[0]);
                        lbl_1_data_78[0][3] = 1;
                    }
                } else {
                    if (((f32) lbl_1_bss_344[0] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_344[0] <= lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[0] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[0] <= lbl_1_rodata_58[0]) & (lbl_1_bss_31C[0][1] == 1 || lbl_1_bss_31C[0][2] == 1 || lbl_1_bss_31C[0][0] == 1)) {
                        lbl_1_data_C[0] = 3;
                        lbl_1_bss_120[0] = lbl_1_rodata_68;
                        lbl_1_data_54[0] = 1;
                    }
                }
                if ((s32) lbl_1_data_78[0][3] == 0) {
                    pos[0].x = (f32) lbl_1_bss_344[0];
                    pos[0].y = lbl_1_rodata_68;
                    pos[0].z = (f32) lbl_1_bss_33C[0];
                    lbl_1_bss_34E[0][3] = fn_1_2D138(0x6B0, pos[0]);
                    lbl_1_data_78[0][3] = 1;
                }
            }
        }
        if (((s32) lbl_1_data_4C[1] == 0) && ((s32) (lbl_1_bss_31C[1][0] + lbl_1_bss_31C[1][1] + lbl_1_bss_31C[1][2] + lbl_1_bss_31C[1][3]) <= 2) && ((s32) lbl_1_data_2C[1] == 0)) {
            if (HuPadStkX[lbl_1_bss_35E[1]] > lbl_1_rodata_E0[0]) {
                if (((s32) lbl_1_bss_31C[1][0] == 0) && ((s32) lbl_1_bss_31C[1][1] == 0) && ((s32) lbl_1_bss_31C[1][2] == 0) && ((s32) lbl_1_bss_31C[1][3] == 0)) {
                    if ((f32) lbl_1_bss_344[1] > lbl_1_rodata_58[0]) {
                        lbl_1_bss_14 = 1;
                    } else if (((f32) lbl_1_bss_33C[1] > lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[1] < -lbl_1_rodata_58[0])) {
                        lbl_1_bss_18 = 1;
                    } else {
                        lbl_1_bss_31C[1][0] = 1;
                        lbl_1_bss_120[1] = lbl_1_rodata_E8;
                        lbl_1_data_54[1] = 1;
                    }
                    if ((s32) lbl_1_data_78[1][0] == 0) {
                        pos[1].x = (f32) lbl_1_bss_344[1];
                        pos[1].y = lbl_1_rodata_68;
                        pos[1].z = (f32) lbl_1_bss_33C[1];
                        lbl_1_bss_34E[1][0] = fn_1_2D138(0x6B0, pos[1]);
                        lbl_1_data_78[1][0] = 1;
                    }
                } else {
                    if (((f32) lbl_1_bss_344[1] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_344[1] <= lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[1] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[1] <= lbl_1_rodata_58[0]) & (lbl_1_bss_31C[1][1] == 1 || lbl_1_bss_31C[1][2] == 1 || lbl_1_bss_31C[1][3] == 1)) {
                        lbl_1_data_4[1] = 0;
                        lbl_1_bss_120[1] = lbl_1_rodata_E8;
                        lbl_1_data_54[1] = 1;
                    }
                }
                if ((s32) lbl_1_data_78[1][0] == 0) {
                    pos[1].x = (f32) lbl_1_bss_344[1];
                    pos[1].y = lbl_1_rodata_68;
                    pos[1].z = (f32) lbl_1_bss_33C[1];
                    lbl_1_bss_34E[1][0] = fn_1_2D138(0x6B0, pos[1]);
                    lbl_1_data_78[1][0] = 1;
                }
            } else if (HuPadStkX[lbl_1_bss_35E[1]] < lbl_1_rodata_F0[0]) {
                if (((s32) lbl_1_bss_31C[1][0] == 0) && ((s32) lbl_1_bss_31C[1][1] == 0) && ((s32) lbl_1_bss_31C[1][2] == 0) && ((s32) lbl_1_bss_31C[1][3] == 0)) {
                    if ((f32) lbl_1_bss_344[1] < -lbl_1_rodata_58[0]) {
                        lbl_1_bss_14 = 1;
                    } else if (((f32) lbl_1_bss_33C[1] > lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[1] < -lbl_1_rodata_58[0])) {
                        lbl_1_bss_18 = 1;
                    } else {
                        lbl_1_bss_31C[1][1] = 1;
                        lbl_1_bss_120[1] = lbl_1_rodata_F8;
                        lbl_1_data_54[1] = 1;
                    }
                    if ((s32) lbl_1_data_78[1][1] == 0) {
                        pos[1].x = (f32) lbl_1_bss_344[1];
                        pos[1].y = lbl_1_rodata_68;
                        pos[1].z = (f32) lbl_1_bss_33C[1];
                        lbl_1_bss_34E[1][1] = fn_1_2D138(0x6B0, pos[1]);
                        lbl_1_data_78[1][1] = 1;
                    }
                } else {
                    if (((f32) lbl_1_bss_344[1] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_344[1] <= lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[1] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[1] <= lbl_1_rodata_58[0]) & (lbl_1_bss_31C[1][0] == 1 || lbl_1_bss_31C[1][2] == 1 || lbl_1_bss_31C[1][3] == 1)) {
                        lbl_1_data_4[1] = 1;
                        lbl_1_bss_120[1] = lbl_1_rodata_F8;
                        lbl_1_data_54[1] = 1;
                    }
                }
                if ((s32) lbl_1_data_78[1][1] == 0) {
                    pos[1].x = (f32) lbl_1_bss_344[1];
                    pos[1].y = lbl_1_rodata_68;
                    pos[1].z = (f32) lbl_1_bss_33C[1];
                    lbl_1_bss_34E[1][1] = fn_1_2D138(0x6B0, pos[1]);
                    lbl_1_data_78[1][1] = 1;
                }
            } else if (HuPadStkY[lbl_1_bss_35E[1]] > lbl_1_rodata_E0[0]) {
                if (((s32) lbl_1_bss_31C[1][0] == 0) && ((s32) lbl_1_bss_31C[1][1] == 0) && ((s32) lbl_1_bss_31C[1][2] == 0) && ((s32) lbl_1_bss_31C[1][3] == 0)) {
                    if (((f32) lbl_1_bss_344[1] > lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[1] < -lbl_1_rodata_58[0])) {
                        lbl_1_bss_14 = 1;
                    } else if ((f32) lbl_1_bss_33C[1] < -lbl_1_rodata_58[0]) {
                        lbl_1_bss_18 = 1;
                    } else {
                        lbl_1_bss_31C[1][2] = 1;
                        lbl_1_bss_120[1] = lbl_1_rodata_FC;
                        lbl_1_data_54[1] = 1;
                    }
                    if ((s32) lbl_1_data_78[1][2] == 0) {
                        pos[1].x = (f32) lbl_1_bss_344[1];
                        pos[1].y = lbl_1_rodata_68;
                        pos[1].z = (f32) lbl_1_bss_33C[1];
                        lbl_1_bss_34E[1][2] = fn_1_2D138(0x6B0, pos[1]);
                        lbl_1_data_78[1][2] = 1;
                    }
                } else {
                    if (((f32) lbl_1_bss_344[1] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_344[1] <= lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[1] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[1] <= lbl_1_rodata_58[0]) & (lbl_1_bss_31C[1][0] == 1 || lbl_1_bss_31C[1][1] == 1 || lbl_1_bss_31C[1][3] == 1)) {
                        lbl_1_data_C[1] = 2;
                        lbl_1_bss_120[1] = lbl_1_rodata_FC;
                        lbl_1_data_54[1] = 1;
                    }
                }
                if ((s32) lbl_1_data_78[1][2] == 0) {
                    pos[1].x = (f32) lbl_1_bss_344[1];
                    pos[1].y = lbl_1_rodata_68;
                    pos[1].z = (f32) lbl_1_bss_33C[1];
                    lbl_1_bss_34E[1][2] = fn_1_2D138(0x6B0, pos[1]);
                    lbl_1_data_78[1][2] = 1;
                }
            } else if (HuPadStkY[lbl_1_bss_35E[1]] < lbl_1_rodata_F0[0]) {
                if (((s32) lbl_1_bss_31C[1][0] == 0) && ((s32) lbl_1_bss_31C[1][1] == 0) && ((s32) lbl_1_bss_31C[1][2] == 0) && ((s32) lbl_1_bss_31C[1][3] == 0)) {
                    if (((f32) lbl_1_bss_344[1] > lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[1] < -lbl_1_rodata_58[0])) {
                        lbl_1_bss_14 = 1;
                    } else if ((f32) lbl_1_bss_33C[1] > lbl_1_rodata_58[0]) {
                        lbl_1_bss_18 = 1;
                    } else {
                        lbl_1_bss_31C[1][3] = 1;
                        lbl_1_bss_120[1] = lbl_1_rodata_68;
                        lbl_1_data_54[1] = 1;
                    }
                    if ((s32) lbl_1_data_78[1][3] == 0) {
                        pos[1].x = (f32) lbl_1_bss_344[1];
                        pos[1].y = lbl_1_rodata_68;
                        pos[1].z = (f32) lbl_1_bss_33C[1];
                        lbl_1_bss_34E[1][3] = fn_1_2D138(0x6B0, pos[1]);
                        lbl_1_data_78[1][3] = 1;
                    }
                } else {
                    if (((f32) lbl_1_bss_344[1] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_344[1] <= lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[1] >= -lbl_1_rodata_58[0] && (f32) lbl_1_bss_33C[1] <= lbl_1_rodata_58[0]) & (lbl_1_bss_31C[1][0] == 1 || lbl_1_bss_31C[1][1] == 1 || lbl_1_bss_31C[1][2] == 1)) {
                        lbl_1_data_C[1] = 3;
                        lbl_1_bss_120[1] = lbl_1_rodata_68;
                        lbl_1_data_54[1] = 1;
                    }
                }
                if ((s32) lbl_1_data_78[1][3] == 0) {
                    pos[1].x = (f32) lbl_1_bss_344[1];
                    pos[1].y = lbl_1_rodata_68;
                    pos[1].z = (f32) lbl_1_bss_33C[1];
                    lbl_1_bss_34E[1][3] = fn_1_2D138(0x6B0, pos[1]);
                    lbl_1_data_78[1][3] = 1;
                }
            }
        }
        if (((s32) lbl_1_data_4[0] > -1) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_30C[0])) {
            lbl_1_bss_31C[0][lbl_1_data_4[0]] = 1;
            pos[0].x = (f32) lbl_1_bss_344[0];
            pos[0].y = lbl_1_rodata_68;
            pos[0].z = (f32) lbl_1_bss_33C[1];
            for (i = 0; i < 4; i++) {
                if (i != (s32) lbl_1_data_4[0]) {
                    lbl_1_bss_31C[0][i] = 0;
                    lbl_1_data_78[0][i] = 0;
                    HuAudFXStop((s32) lbl_1_bss_34E[0][i]);
                }
            }
            lbl_1_data_4[0] = -1U;
        }
        if (((s32) lbl_1_data_C[0] > -1) && ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_314[0])) {
            pos[0].x = (f32) lbl_1_bss_344[0];
            pos[0].y = lbl_1_rodata_68;
            pos[1].z = (f32) lbl_1_bss_33C[0];
            lbl_1_bss_31C[0][lbl_1_data_C[0]] = 1;
            for (i = 0; i < 4; i++) {
                if (i != (s32) lbl_1_data_C[0]) {
                    lbl_1_bss_31C[0][i] = 0;
                    lbl_1_data_78[0][i] = 0;
                    HuAudFXStop((s32) lbl_1_bss_34E[0][i]);
                }
            }
            lbl_1_data_C[0] = -1U;
        }
        if (((s32) lbl_1_data_4[1] > -1) && ((s32) lbl_1_bss_33C[1] == (s32) lbl_1_bss_30C[1])) {
            pos[1].x = (f32) lbl_1_bss_344[1];
            pos[1].y = lbl_1_rodata_68;
            pos[1].z = (f32) lbl_1_bss_33C[1];
            lbl_1_bss_34E[1][lbl_1_data_4[1]] = fn_1_2D138(0x6B0, pos[1]);
            lbl_1_bss_31C[1][lbl_1_data_4[1]] = 1;
            for (i = 0; i < 4; i++) {
                if (i != (s32) lbl_1_data_4[1]) {
                    lbl_1_bss_31C[1][i] = 0;
                    lbl_1_data_78[1][i] = 0;
                    HuAudFXStop((s32) lbl_1_bss_34E[1][i]);
                }
            }
            lbl_1_data_4[1] = -1U;
        }
        if (((s32) lbl_1_data_C[1] > -1) && ((s32) lbl_1_bss_344[1] == (s32) lbl_1_bss_314[1])) {
            pos[1].x = (f32) lbl_1_bss_344[1];
            pos[1].y = lbl_1_rodata_68;
            pos[1].z = (f32) lbl_1_bss_33C[1];
            lbl_1_bss_34E[1][lbl_1_data_C[1]] = fn_1_2D138(0x6B0, pos[1]);
            lbl_1_bss_31C[1][lbl_1_data_C[1]] = 1;
            for (i = 0; i < 4; i++) {
                if (i != (s32) lbl_1_data_C[1]) {
                    lbl_1_bss_31C[1][i] = 0;
                    lbl_1_data_78[1][i] = 0;
                    HuAudFXStop((s32) lbl_1_bss_34E[1][i]);
                }
            }
            lbl_1_data_C[1] = -1U;
        }
        if ((s32) (lbl_1_bss_31C[0][0] + lbl_1_bss_31C[0][1] + lbl_1_bss_31C[0][2] + lbl_1_bss_31C[0][3]) == 0) {
            for (i = 0; i < 4; i++) {
                HuAudFXStop((s32) lbl_1_bss_34E[0][i]);
            }
        }
        if ((s32) (lbl_1_bss_31C[1][0] + lbl_1_bss_31C[1][1] + lbl_1_bss_31C[1][2] + lbl_1_bss_31C[1][3]) == 0) {
            for (i = 0; i < 4; i++) {
                HuAudFXStop((s32) lbl_1_bss_34E[1][i]);
            }
        }
        for (i = 0; i < 0x24; i++) {
            Hu3DModelPosGet((*lbl_1_bss_3D0)[i], &lbl_1_bss_FC);
            if (((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_FC.x) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_FC.z)) {
                lbl_1_bss_2B8[0] = i;
            }
            if (((s32) lbl_1_bss_344[1] == (s32) lbl_1_bss_FC.x) && ((s32) lbl_1_bss_33C[1] == (s32) lbl_1_bss_FC.z)) {
                lbl_1_bss_2B8[1] = i;
            }
        }
        for (i = 0; i < 2; i++) {
            if ((s32) lbl_1_data_4C[i] == 1) {
                if (((s32) lbl_1_bss_2B8[i] >= 0) && ((s32) lbl_1_bss_2B8[i] <= 5)) {
                    for (j = 0; j < (s32) lbl_1_bss_2B8[i]; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D8[i] += 1;
                        }
                    }
                    for (j = lbl_1_bss_2B8[i]; j <= 5; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D0[i] += 1;
                        }
                    }
                } else if (((s32) lbl_1_bss_2B8[i] >= 6) && ((s32) lbl_1_bss_2B8[i] <= 0xB)) {
                    for (j = 6; j < (s32) lbl_1_bss_2B8[i]; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D8[i] += 1;
                        }
                    }
                    for (j = lbl_1_bss_2B8[i]; j <= 0xB; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D0[i] += 1;
                        }
                    }
                } else if (((s32) lbl_1_bss_2B8[i] >= 0xC) && ((s32) lbl_1_bss_2B8[i] <= 0x11)) {
                    for (j = 0xC; j < (s32) lbl_1_bss_2B8[i]; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D8[i] += 1;
                        }
                    }
                    for (j = lbl_1_bss_2B8[i]; j <= 0x11; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D0[i] += 1;
                        }
                    }
                } else if (((s32) lbl_1_bss_2B8[i] >= 0x12) && ((s32) lbl_1_bss_2B8[i] <= 0x17)) {
                    for (j = 0x12; j < (s32) lbl_1_bss_2B8[i]; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D8[i] += 1;
                        }
                    }
                    for (j = lbl_1_bss_2B8[i]; j <= 0x17; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D0[i] += 1;
                        }
                    }
                } else if (((s32) lbl_1_bss_2B8[i] >= 0x18) && ((s32) lbl_1_bss_2B8[i] < 0x1D)) {
                    for (j = 0x18; j < (s32) lbl_1_bss_2B8[i]; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D8[i] += 1;
                        }
                    }
                    for (j = lbl_1_bss_2B8[i]; j <= 0x1D; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D0[i] += 1;
                        }
                    }
                } else if (((s32) lbl_1_bss_2B8[i] >= 0x1E) && ((s32) lbl_1_bss_2B8[i] <= 0x23)) {
                    for (j = 0x1E; j < (s32) lbl_1_bss_2B8[i]; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D8[i] += 1;
                        }
                    }
                    for (j = lbl_1_bss_2B8[i]; j <= 0x23; j++) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2D0[i] += 1;
                        }
                    }
                }
                if ((s32) lbl_1_bss_2B8[i] > 5) {
                    for (j = lbl_1_bss_2B8[i]; j >= 0; j -= 6) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2C8[i] += 1;
                        }
                    }
                } else {
                    lbl_1_bss_2C8[i] = 0;
                }
                if ((s32) lbl_1_bss_2B8[i] < 0x1C) {
                    for (j = lbl_1_bss_2B8[i]; j <= 0x23; j += 6) {
                        if (Hu3DModelAttrGet(lbl_1_bss_3D0[rows[i]][j]) == 1) {
                            lbl_1_bss_2C0[i] += 1;
                        }
                    }
                } else {
                    lbl_1_bss_2C0[i] = 0;
                }
            }
        }
        for (i = 0; i < 2; i++) {
            if (i == 0) {
                lbl_1_bss_304[0] = 1;
            } else if (i == 1) {
                lbl_1_bss_304[0] = 0;
            }
            if (((s32) lbl_1_data_4C[i] == 1) && ((s32) lbl_1_data_2C[i] == 0) && ((s32) lbl_1_data_34[i] == 0)) {
                if (((s32) *lbl_1_bss_31C[lbl_1_data_44[i]] == 0) && ((s32) lbl_1_bss_31C[lbl_1_data_44[i]][1] == 0) && ((s32) lbl_1_bss_31C[lbl_1_data_44[i]][2] == 0) && ((s32) lbl_1_bss_31C[lbl_1_data_44[i]][3] == 0)) {
                    if ((f32) lbl_1_bss_344[i] >= -lbl_1_rodata_58[0]) {
                        if ((f32) lbl_1_bss_344[i] <= lbl_1_rodata_58[0]) {
                            if ((f32) lbl_1_bss_33C[i] >= -lbl_1_rodata_58[0]) {
                                if ((f32) lbl_1_bss_33C[i] <= lbl_1_rodata_58[0]) {
                                    if ((s32) lbl_1_data_3C[*lbl_1_bss_304] < (s32) lbl_1_bss_2F4[i]) {
                                        if ((s32) lbl_1_data_60[i] == 0) {
                                            lbl_1_data_60[i] = 1;
                                        } else if (((s32) lbl_1_data_60[i] >= 1) && ((s32) lbl_1_data_60[i] < (s32) lbl_1_bss_2FC[i])) {
                                            lbl_1_data_60[i] += 1;
                                        } else if ((s32) lbl_1_data_60[i] >= (s32) lbl_1_bss_2FC[i]) {
                                            lbl_1_data_60[i] = 0;
                                            *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                                            lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                                            lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                                            lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                                            dir = frandmod(4);
                                            lbl_1_bss_31C[lbl_1_data_44[i]][dir] = 1;
                                            lbl_1_bss_34E[lbl_1_data_44[i]][dir] = fn_1_2D138(0x6B0, pos[lbl_1_data_44[i]]);
                                            if (dir == 0) {
                                                lbl_1_bss_120[i] = lbl_1_rodata_E8;
                                                lbl_1_data_54[i] = 1;
                                            }
                                            if (dir == 1) {
                                                lbl_1_bss_120[i] = lbl_1_rodata_F8;
                                                lbl_1_data_54[i] = 1;
                                            }
                                            if (dir == 2) {
                                                lbl_1_bss_120[i] = lbl_1_rodata_FC;
                                                lbl_1_data_54[i] = 1;
                                            }
                                            if (dir == 3) {
                                                lbl_1_bss_120[i] = lbl_1_rodata_68;
                                                lbl_1_data_54[i] = 1;
                                            }
                                        }
                                    }
                                    if (((s32) lbl_1_bss_344[i] == -0x258) && (frandmod(0xA) < (s32) lbl_1_bss_138[i])) {
                                        *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                                        lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                                        lbl_1_bss_31C[lbl_1_data_44[i]][2] = 1;
                                        lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                                        lbl_1_bss_120[i] = lbl_1_rodata_FC;
                                        lbl_1_data_54[i] = 1;
                                    }
                                    if (((s32) lbl_1_bss_33C[i] == 0x258) && (frandmod(0xA) < (s32) lbl_1_bss_138[i])) {
                                        *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                                        lbl_1_bss_31C[lbl_1_data_44[i]][1] = 1;
                                        lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                                        lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                                        lbl_1_bss_120[i] = lbl_1_rodata_F8;
                                        lbl_1_data_54[i] = 1;
                                    }
                                }
                            }
                        }
                    }
                }
                if (((s32) lbl_1_bss_14 == 0) && ((lbl_1_bss_344[i] <= lbl_1_rodata_100[0])) && ((s32) lbl_1_bss_344[*lbl_1_bss_304] <= -0x1E0) && ((s32) lbl_1_bss_33C[*lbl_1_bss_304] >= 0x1E0)) {
                    lbl_1_bss_14 = 1;
                    *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                    lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                    lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                    lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                    lbl_1_data_54[i] = 0;
                } else if (((s32) lbl_1_bss_14 == 0) && ((lbl_1_bss_344[i] >= lbl_1_rodata_108[0])) && ((s32) lbl_1_bss_344[*lbl_1_bss_304] >= 0x1E0) && ((s32) lbl_1_bss_33C[*lbl_1_bss_304] <= -0x1E0)) {
                    lbl_1_bss_14 = 1;
                    *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                    lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                    lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                    lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                    lbl_1_data_54[i] = 0;
                } else if (((s32) lbl_1_bss_18 == 0) && ((lbl_1_bss_33C[i] <= lbl_1_rodata_100[0])) && ((s32) lbl_1_bss_344[*lbl_1_bss_304] <= -0x1E0) && ((s32) lbl_1_bss_33C[*lbl_1_bss_304] <= -0x1E0)) {
                    lbl_1_bss_18 = 1;
                    *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                    lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                    lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                    lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                    lbl_1_data_54[i] = 0;
                } else if ((s32) lbl_1_bss_18 == 0) {
                    if ((lbl_1_bss_33C[i] >= lbl_1_rodata_108[0]) && ((s32) lbl_1_bss_344[*lbl_1_bss_304] >= 0x1E0) && ((s32) lbl_1_bss_33C[*lbl_1_bss_304] >= 0x1E0)) {
                        lbl_1_bss_18 = 1;
                        *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                        lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                        lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                        lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                        lbl_1_data_54[i] = 0;
                    }
                }
                if ((f32) lbl_1_bss_344[i] >= -lbl_1_rodata_58[0]) {
                    if ((f32) lbl_1_bss_344[i] <= lbl_1_rodata_58[0]) {
                        if ((f32) lbl_1_bss_33C[i] >= -lbl_1_rodata_58[0]) {
                            if ((f32) lbl_1_bss_33C[i] <= lbl_1_rodata_58[0]) {
                                if (lbl_1_bss_90[i].x == (f32) lbl_1_bss_344[i]) {
                                    if ((lbl_1_bss_90[i].z == (f32) lbl_1_bss_33C[i]) && ((s32) (lbl_1_bss_140[i] + lbl_1_bss_2A8[lbl_1_data_44[i]] + 0xF) <= frame)) {
                                        *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                                        lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                                        lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                                        lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                                        dir2 = frandmod(4);
                                        lbl_1_bss_31C[lbl_1_data_44[i]][dir2] = 1;
                                        lbl_1_bss_34E[lbl_1_data_44[i]][dir2] = fn_1_2D138(0x6B0, pos[lbl_1_data_44[i]]);
                                        lbl_1_bss_120[i] = angles.v[dir2];
                                        lbl_1_data_54[i] = 1;
                                    }
                                }
                                if ((lbl_1_bss_90[i].x != (f32) lbl_1_bss_344[i]) || (lbl_1_bss_90[i].z != (f32) lbl_1_bss_33C[i])) {
                                    lbl_1_bss_90[i].x = (f32) lbl_1_bss_344[i];
                                    lbl_1_bss_90[i].z = (f32) lbl_1_bss_33C[i];
                                    lbl_1_bss_140[i] = (s32) frame;
                                }
                            }
                        }
                    }
                }
                if ((frandmod(0xA) < (s32) lbl_1_bss_130[i]) && (lbl_1_rodata_110[0] == lbl_1_bss_344[i]) && ((s32) lbl_1_bss_33C[i] == -0x78)) {
                    if (((s32) lbl_1_bss_2D0[i] > (s32) lbl_1_bss_2D8[i]) && ((s32) lbl_1_bss_2D0[i] > (s32) lbl_1_bss_2C8[i]) && ((s32) lbl_1_bss_2D0[i] > (s32) lbl_1_bss_2C0[i])) {
                        *lbl_1_bss_31C[lbl_1_data_44[i]] = 1;
                        lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                        lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                        lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                        lbl_1_bss_120[i] = lbl_1_rodata_E8;
                        lbl_1_data_54[i] = 1;
                    }
                } else if ((frandmod(0xA) < (s32) lbl_1_bss_130[i]) && (lbl_1_rodata_118[0] == lbl_1_bss_344[i]) && ((s32) lbl_1_bss_33C[i] == 0x78)) {
                    if (((s32) lbl_1_bss_2D8[i] > (s32) lbl_1_bss_2D0[i]) && ((s32) lbl_1_bss_2D8[i] > (s32) lbl_1_bss_2C8[i]) && ((s32) lbl_1_bss_2D8[i] > (s32) lbl_1_bss_2C0[i])) {
                        *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                        lbl_1_bss_31C[lbl_1_data_44[i]][1] = 1;
                        lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                        lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                        lbl_1_bss_120[i] = lbl_1_rodata_F8;
                        lbl_1_data_54[i] = 1;
                    }
                } else if ((frandmod(0xA) < (s32) lbl_1_bss_130[i]) && ((s32) lbl_1_bss_344[i] == 0x78) && ((s32) lbl_1_bss_33C[i] == -0x258)) {
                    if (((s32) lbl_1_bss_2C0[i] > (s32) lbl_1_bss_2D0[i]) && ((s32) lbl_1_bss_2C0[i] > (s32) lbl_1_bss_2C8[i]) && ((s32) lbl_1_bss_2C0[i] > (s32) lbl_1_bss_2D8[i])) {
                        *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                        lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                        lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                        lbl_1_bss_31C[lbl_1_data_44[i]][3] = 1;
                        lbl_1_bss_120[i] = lbl_1_rodata_68;
                        lbl_1_data_54[i] = 1;
                    }
                } else if ((frandmod(0xA) < (s32) lbl_1_bss_130[i]) && ((s32) lbl_1_bss_344[i] == -0x78) && ((s32) lbl_1_bss_33C[i] == 0x258) && ((s32) lbl_1_bss_2C8[i] > (s32) lbl_1_bss_2D0[i]) && ((s32) lbl_1_bss_2C8[i] > (s32) lbl_1_bss_2C0[i]) && ((s32) lbl_1_bss_2C8[i] > (s32) lbl_1_bss_2D8[i])) {
                    *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                    lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                    lbl_1_bss_31C[lbl_1_data_44[i]][2] = 1;
                    lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                    lbl_1_bss_120[i] = lbl_1_rodata_FC;
                    lbl_1_data_54[i] = 1;
                }
                if ((s32) lbl_1_data_3C[*lbl_1_bss_304] >= (s32) lbl_1_bss_2F4[i]) {
                    if (lbl_1_bss_344[i] >= lbl_1_rodata_110[0]) {
                        if (lbl_1_bss_344[i] <= lbl_1_rodata_118[0]) {
                            if (lbl_1_bss_33C[i] >= lbl_1_rodata_110[0]) {
                                if (lbl_1_bss_33C[i] <= lbl_1_rodata_118[0]) {
                                    lbl_1_bss_2A4 = 0;
                                    if (((s32) lbl_1_bss_2D8[i] > (s32) lbl_1_bss_2D0[i]) && ((s32) lbl_1_bss_2D8[i] > (s32) lbl_1_bss_2C8[i]) && ((s32) lbl_1_bss_2D8[i] > (s32) lbl_1_bss_2C0[i])) {
                                        if ((-lbl_1_rodata_58[1] == (f32) lbl_1_bss_33C[i]) || (-lbl_1_rodata_58[0] == (f32) lbl_1_bss_33C[i]) || (-lbl_1_rodata_58[3] == (f32) lbl_1_bss_33C[i]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[i]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[i]) || (lbl_1_rodata_58[3] == (f32) lbl_1_bss_33C[i]) || ((f32) lbl_1_bss_33C[i] == lbl_1_rodata_58[0])) {
                                            if (lbl_1_rodata_120[0] <= fn_1_2D5EC((f64) (lbl_1_bss_78[i].x - (f32) lbl_1_bss_344[i]))) {
                                                lbl_1_bss_34E[lbl_1_data_44[i]][1] = fn_1_2D138(0x6B0, pos[lbl_1_data_44[i]]);
                                                *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                                                lbl_1_bss_31C[lbl_1_data_44[i]][1] = 1;
                                                lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                                                lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                                                lbl_1_bss_120[i] = lbl_1_rodata_F8;
                                                lbl_1_data_54[i] = 1;
                                                lbl_1_bss_78[i].x = (f32) lbl_1_bss_344[i];
                                                lbl_1_bss_78[i].z = (f32) lbl_1_bss_33C[i];
                                            }
                                        }
                                    } else if (((s32) lbl_1_bss_2D0[i] > (s32) lbl_1_bss_2D8[i]) && ((s32) lbl_1_bss_2D0[i] > (s32) lbl_1_bss_2C8[i]) && ((s32) lbl_1_bss_2D0[i] > (s32) lbl_1_bss_2C0[i])) {
                                        if ((-lbl_1_rodata_58[1] == (f32) lbl_1_bss_33C[i]) || (-lbl_1_rodata_58[0] == (f32) lbl_1_bss_33C[i]) || (-lbl_1_rodata_58[3] == (f32) lbl_1_bss_33C[i]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[i]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[i]) || (lbl_1_rodata_58[3] == (f32) lbl_1_bss_33C[i]) || ((f32) lbl_1_bss_33C[i] == lbl_1_rodata_58[0])) {
                                            if (lbl_1_rodata_120[0] <= fn_1_2D5EC((f64) (lbl_1_bss_78[i].x - (f32) lbl_1_bss_344[i]))) {
                                                *lbl_1_bss_34E[lbl_1_data_44[i]] = fn_1_2D138(0x6B0, pos[lbl_1_data_44[i]]);
                                                *lbl_1_bss_31C[lbl_1_data_44[i]] = 1;
                                                lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                                                lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                                                lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                                                lbl_1_bss_120[i] = lbl_1_rodata_E8;
                                                lbl_1_data_54[i] = 1;
                                                lbl_1_bss_78[i].x = (f32) lbl_1_bss_344[i];
                                                lbl_1_bss_78[i].z = (f32) lbl_1_bss_33C[i];
                                            }
                                        }
                                    } else if (((s32) lbl_1_bss_2C8[i] > (s32) lbl_1_bss_2D0[i]) && ((s32) lbl_1_bss_2C8[i] > (s32) lbl_1_bss_2D8[i]) && ((s32) lbl_1_bss_2C8[i] > (s32) lbl_1_bss_2C0[i])) {
                                        if ((-lbl_1_rodata_58[1] == (f32) lbl_1_bss_344[i]) || (-lbl_1_rodata_58[0] == (f32) lbl_1_bss_344[i]) || (-lbl_1_rodata_58[3] == (f32) lbl_1_bss_344[i]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[i]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[i]) || (lbl_1_rodata_58[3] == (f32) lbl_1_bss_344[i]) || ((f32) lbl_1_bss_344[i] == lbl_1_rodata_58[0])) {
                                            if (lbl_1_rodata_120[0] <= fn_1_2D5EC((f64) (lbl_1_bss_78[i].z - (f32) lbl_1_bss_33C[i]))) {
                                                lbl_1_bss_34E[lbl_1_data_44[i]][2] = fn_1_2D138(0x6B0, pos[lbl_1_data_44[i]]);
                                                *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                                                lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                                                lbl_1_bss_31C[lbl_1_data_44[i]][2] = 1;
                                                lbl_1_bss_31C[lbl_1_data_44[i]][3] = 0;
                                                lbl_1_bss_120[i] = lbl_1_rodata_FC;
                                                lbl_1_data_54[i] = 1;
                                                lbl_1_bss_78[i].z = (f32) lbl_1_bss_33C[i];
                                                lbl_1_bss_78[i].x = (f32) lbl_1_bss_344[i];
                                            }
                                        }
                                    } else if (((s32) lbl_1_bss_2C0[i] > (s32) lbl_1_bss_2D8[i]) && ((s32) lbl_1_bss_2C0[i] > (s32) lbl_1_bss_2D0[i]) && ((s32) lbl_1_bss_2C0[i] > (s32) lbl_1_bss_2C8[i]) && ((-lbl_1_rodata_58[1] == (f32) lbl_1_bss_344[i]) || (-lbl_1_rodata_58[0] == (f32) lbl_1_bss_344[i]) || (-lbl_1_rodata_58[3] == (f32) lbl_1_bss_344[i]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[i]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[i]) || (lbl_1_rodata_58[3] == (f32) lbl_1_bss_344[i]) || ((f32) lbl_1_bss_344[i] == lbl_1_rodata_58[0]))) {
                                        if (lbl_1_rodata_120[0] <= fn_1_2D5EC((f64) (lbl_1_bss_78[i].z - (f32) lbl_1_bss_33C[i]))) {
                                            lbl_1_bss_34E[lbl_1_data_44[i]][3] = fn_1_2D138(0x6B0, pos[lbl_1_data_44[i]]);
                                            *lbl_1_bss_31C[lbl_1_data_44[i]] = 0;
                                            lbl_1_bss_31C[lbl_1_data_44[i]][1] = 0;
                                            lbl_1_bss_31C[lbl_1_data_44[i]][2] = 0;
                                            lbl_1_bss_31C[lbl_1_data_44[i]][3] = 1;
                                            lbl_1_bss_120[i] = lbl_1_rodata_68;
                                            lbl_1_data_54[i] = 1;
                                            lbl_1_bss_78[i].z = (f32) lbl_1_bss_33C[i];
                                            lbl_1_bss_78[i].x = (f32) lbl_1_bss_344[i];
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        if (((s32) lbl_1_bss_14 == 1) || ((s32) lbl_1_bss_18 == 1)) {
            for (i = 0; i < 2; i++) {
                if (((f32) lbl_1_bss_344[i] > lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[i] < -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[i] > lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[i] < -lbl_1_rodata_58[0])) {
                    fn_1_2AA18(i);
                }
            }
        }
        if ((s32) lbl_1_data_54[0] == 1) {
            fn_1_2BE7C(0);
        }
        if ((s32) lbl_1_data_54[1] == 1) {
            fn_1_2C260(1);
        }
        if ((s32) lbl_1_bss_31C[0][0] == 1) {
            if (((s32) lbl_1_bss_344[0] > -0x258) && ((s32) lbl_1_bss_31C[1][1] == 1) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) && ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_314[0]) && (240.0f > (f32) (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_344[0]) - (f32) lbl_1_bss_344[1])))) {
                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                lbl_1_bss_344[0] = lbl_1_bss_314[0];
                if ((s32) lbl_1_data_4C[0] == 1) {
                    if ((s32) lbl_1_data_68[0] == 0) {
                        lbl_1_data_68[0] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                        lbl_1_data_68[0] += 1;
                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                        lbl_1_bss_31C[0][0] = 0;
                        lbl_1_data_68[0] = 0;
                    }
                } else {
                    lbl_1_bss_31C[0][0] = 0;
                }
            } else {
                if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[3]) && (((f32) lbl_1_bss_344[1] > lbl_1_rodata_58[0])) && ((s32) lbl_1_bss_31C[1][1] == 1)) {
                    Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                    Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                    lbl_1_bss_344[0] = lbl_1_bss_314[0];
                    if ((s32) lbl_1_data_4C[0] == 1) {
                        if ((s32) lbl_1_data_68[0] == 0) {
                            lbl_1_data_68[0] = 1;
                            HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                            lbl_1_data_68[0] += 1;
                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                            lbl_1_bss_31C[0][0] = 0;
                            lbl_1_data_68[0] = 0;
                        }
                    } else {
                        lbl_1_bss_31C[0][0] = 0;
                    }
                } else {
                    if (((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[3])) && (((f32) lbl_1_bss_33C[1] > lbl_1_rodata_58[0])) && ((s32) lbl_1_bss_31C[1][2] == 1)) {
                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                        lbl_1_bss_344[0] = lbl_1_bss_314[0];
                        if ((s32) lbl_1_data_4C[0] == 1) {
                            if ((s32) lbl_1_data_68[0] == 0) {
                                lbl_1_data_68[0] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                            } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                lbl_1_data_68[0] += 1;
                            } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                lbl_1_bss_31C[0][0] = 0;
                                lbl_1_data_68[0] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[0][0] = 0;
                        }
                    } else {
                        if (((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_344[0])) <= 240.0f) && ((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_33C[0])) < 240.0f) && ((s32) lbl_1_bss_344[0] < (s32) lbl_1_bss_344[1])) {
                            if ((s32) lbl_1_bss_31C[1][2] == 1) {
                                if ((s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[1] - 240.0f) - (f32) lbl_1_bss_33C[1])) < (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[0]) - (f32) lbl_1_bss_344[0]))) {
                                    Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                    Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                    lbl_1_bss_344[0] = lbl_1_bss_314[0];
                                    if ((s32) lbl_1_data_4C[0] == 1) {
                                        if ((s32) lbl_1_data_68[0] == 0) {
                                            lbl_1_data_68[0] = 1;
                                            HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                            lbl_1_data_68[0] += 1;
                                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                            lbl_1_bss_31C[0][0] = 0;
                                            lbl_1_data_68[0] = 0;
                                        }
                                    } else {
                                        lbl_1_bss_31C[0][0] = 0;
                                    }
                                } else if ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) {
                                    Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                    Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                    lbl_1_bss_344[0] = lbl_1_bss_314[0];
                                    if ((s32) lbl_1_data_4C[0] == 1) {
                                        if ((s32) lbl_1_data_68[0] == 0) {
                                            lbl_1_data_68[0] = 1;
                                            HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                            lbl_1_data_68[0] += 1;
                                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                            lbl_1_bss_31C[0][0] = 0;
                                            lbl_1_data_68[0] = 0;
                                        }
                                    } else {
                                        lbl_1_bss_31C[0][0] = 0;
                                    }
                                }
                            } else if ((s32) lbl_1_bss_31C[1][3] == 1) {
                                if ((s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[1]) - (f32) lbl_1_bss_33C[1])) < (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[0]) - (f32) lbl_1_bss_344[0]))) {
                                    Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                    Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                    lbl_1_bss_344[0] = lbl_1_bss_314[0];
                                    if ((s32) lbl_1_data_4C[0] == 1) {
                                        if ((s32) lbl_1_data_68[0] == 0) {
                                            lbl_1_data_68[0] = 1;
                                            HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                            lbl_1_data_68[0] += 1;
                                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                            lbl_1_bss_31C[0][0] = 0;
                                            lbl_1_data_68[0] = 0;
                                        }
                                    } else {
                                        lbl_1_bss_31C[0][0] = 0;
                                    }
                                } else if ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) {
                                    Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                    Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                    lbl_1_bss_344[0] = lbl_1_bss_314[0];
                                    if ((s32) lbl_1_data_4C[0] == 1) {
                                        if ((s32) lbl_1_data_68[0] == 0) {
                                            lbl_1_data_68[0] = 1;
                                            HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                            lbl_1_data_68[0] += 1;
                                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                            lbl_1_bss_31C[0][0] = 0;
                                            lbl_1_data_68[0] = 0;
                                        }
                                    } else {
                                        lbl_1_bss_31C[0][0] = 0;
                                    }
                                }
                            } else if ((f32) lbl_1_bss_33C[0] == lbl_1_bss_114.z) {
                                if (240.0f >= (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_114.x - (f32) lbl_1_bss_344[0]))) {
                                    if ((s32) fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_314[0])) <= (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[0]) - (f32) lbl_1_bss_344[0]))) {
                                        dist = fn_1_2D5EC((f64) (lbl_1_bss_314[0] - lbl_1_bss_344[0]));
                                        if (fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[0] - 240.0f) - (f32) lbl_1_bss_344[0])) < dist) {
                                            lbl_1_bss_314[0] -= 240.0f;
                                        }
                                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                        lbl_1_bss_344[0] = lbl_1_bss_314[0];
                                        if ((s32) lbl_1_data_4C[0] == 1) {
                                            if ((s32) lbl_1_data_68[0] == 0) {
                                                lbl_1_data_68[0] = 1;
                                                HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                                            } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                                lbl_1_data_68[0] += 1;
                                            } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                                lbl_1_bss_31C[0][0] = 0;
                                                lbl_1_data_68[0] = 0;
                                            }
                                        } else {
                                            lbl_1_bss_31C[0][0] = 0;
                                        }
                                    } else {
                                        lbl_1_bss_344[0] += 0x14;
                                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                    }
                                }
                            }
                            if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[0]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0])) {
                                lbl_1_bss_314[0] = lbl_1_bss_344[0];
                            }
                        } else {
                            if (((f32) lbl_1_bss_33C[0] > -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[0] <= lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_344[0] < lbl_1_rodata_58[0]))) {
                                if (((s32) lbl_1_data_34[0] >= 1) && ((s32) lbl_1_data_34[0] <= 0x14)) {
                                    lbl_1_data_A0[0] = fn_1_2D3FC(lbl_1_bss_4AA[0], lbl_1_data_A0[0]);
                                    lbl_1_data_34[0] += 1;
                                } else if ((s32) lbl_1_data_34[0] > 0x14) {
                                    lbl_1_bss_34E[0][0] = fn_1_2D138(0x6B0, pos[0]);
                                    lbl_1_data_A0->x = lbl_1_rodata_80;
                                    lbl_1_data_A0->y = lbl_1_rodata_80;
                                    lbl_1_data_A0->z = lbl_1_rodata_80;
                                    Hu3DModelScaleSet(lbl_1_bss_4AA[0], lbl_1_data_A0->x, lbl_1_data_A0->y, lbl_1_data_A0->z);
                                    lbl_1_data_34[0] = 0;
                                } else if ((s32) lbl_1_data_34[0] == 0) {
                                    if ((240.0f > (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1]))) && (((240.0f + (f32) lbl_1_bss_344[0]) == (f32) lbl_1_bss_344[1]))) {
                                        if ((s32) lbl_1_data_4C[0] == 1) {
                                            if ((s32) lbl_1_data_68[0] == 0) {
                                                lbl_1_data_68[0] = 1;
                                                HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                                            } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                                lbl_1_data_68[0] += 1;
                                            } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                                lbl_1_bss_31C[0][0] = 0;
                                                lbl_1_data_68[0] = 0;
                                            }
                                        } else {
                                            lbl_1_bss_31C[0][0] = 0;
                                        }
                                    } else if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[1]) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) && (lbl_1_rodata_128[0] > fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1])))) {
                                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                        lbl_1_bss_344[0] = lbl_1_bss_314[0];
                                        if ((s32) lbl_1_data_4C[0] == 1) {
                                            if ((s32) lbl_1_data_68[0] == 0) {
                                                lbl_1_data_68[0] = 1;
                                                HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                                            } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                                lbl_1_data_68[0] += 1;
                                            } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                                lbl_1_bss_31C[0][0] = 0;
                                                lbl_1_data_68[0] = 0;
                                            }
                                        } else {
                                            lbl_1_bss_31C[0][0] = 0;
                                        }
                                    } else {
                                        lbl_1_bss_344[0] += 0x14;
                                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                        if ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[2]) {
                                            lbl_1_data_0[0] = 0;
                                        }
                                        if ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) {
                                            lbl_1_bss_168 = 0;
                                        }
                                    }
                                    if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[0]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0])) {
                                        lbl_1_bss_314[0] = lbl_1_bss_344[0];
                                    }
                                }
                            } else if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[0] <= lbl_1_rodata_58[1]))) {
                                if (((f32) lbl_1_bss_344[0] < lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] <= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                                    lbl_1_bss_344[0] += 0x14;
                                    Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                    Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                } else {
                                    if (((f32) lbl_1_bss_344[0] < lbl_1_rodata_58[0]) && ((lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) && (lbl_1_rodata_138[0] < fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1])))) {
                                        lbl_1_bss_344[0] += 0x14;
                                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                    } else {
                                        if (((f32) lbl_1_bss_344[0] < lbl_1_rodata_58[0]) && ((lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) && ((s32) lbl_1_bss_344[0] > (s32) lbl_1_bss_344[1]) && ((lbl_1_rodata_138[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))))) {
                                            lbl_1_bss_344[0] += 0x14;
                                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                        } else if (((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0]) && (lbl_1_data_0[0] == 1)) {
                                            if ((s32) lbl_1_data_4C[0] == 1) {
                                                if ((s32) lbl_1_data_68[0] == 0) {
                                                    lbl_1_data_68[0] = 1;
                                                    HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                                    lbl_1_data_68[0] += 1;
                                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                                    lbl_1_bss_31C[0][0] = 0;
                                                }
                                            } else {
                                                lbl_1_bss_31C[0][0] = 0;
                                            }
                                        } else {
                                            if (((f32) lbl_1_bss_344[1] >= -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[1] <= lbl_1_rodata_58[0])) && ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0]) && (lbl_1_data_0[0] == 0)) {
                                                lbl_1_data_0[0] = 1;
                                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                                lbl_1_bss_344[0] += 0x14;
                                            } else if (((f32) lbl_1_bss_344[0] > lbl_1_rodata_58[0]) && (lbl_1_data_0[0] == 1)) {
                                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                                lbl_1_bss_344[0] += 0x14;
                                            }
                                        }
                                    }
                                }
                                if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[0]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0])) {
                                    lbl_1_bss_314[0] = lbl_1_bss_344[0];
                                }
                            } else if (((f32) lbl_1_bss_33C[0] > -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[0] <= lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_344[0] >= lbl_1_rodata_58[0]))) {
                                lbl_1_bss_344[0] = (s32) lbl_1_rodata_58[0];
                                if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        lbl_1_data_68[0] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][0] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][0] = 0;
                                }
                            } else {
                                if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[0] >= lbl_1_rodata_58[1]))) {
                                    if ((s32) lbl_1_data_2C[0] == 0) {
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                                        lbl_1_data_2C[0] = 1;
                                        Hu3DMotionTimeSet(lbl_1_bss_380[1], lbl_1_rodata_68);
                                        Hu3DModelAttrReset(lbl_1_bss_380[1], 1U);
                                        Hu3DMotionTimeSet(lbl_1_bss_380[2], lbl_1_rodata_68);
                                        Hu3DModelAttrReset(lbl_1_bss_380[2], 1U);
                                        HuAudFXPlay(0x6AF);
                                    } else if (((s32) lbl_1_data_2C[0] >= 1) && ((s32) lbl_1_data_2C[0] <= 0x14)) {
                                        lbl_1_data_A0[0] = fn_1_2D4F4(lbl_1_bss_4AA[0], lbl_1_data_A0[0]);
                                        lbl_1_data_2C[0] += 1;
                                    } else if ((s32) lbl_1_data_2C[0] > 0x14) {
                                        lbl_1_data_A0->x = lbl_1_rodata_68;
                                        lbl_1_data_A0->y = lbl_1_rodata_B8;
                                        lbl_1_data_A0->z = lbl_1_rodata_68;
                                        Hu3DModelScaleSet(lbl_1_bss_4AA[0], lbl_1_data_A0->x, lbl_1_data_A0->y, lbl_1_data_A0->z);
                                        lbl_1_bss_344[0] = (s32) -lbl_1_rodata_58[1];
                                        lbl_1_bss_33C[0] = (s32) lbl_1_rodata_58[0];
                                        lbl_1_bss_314[0] = lbl_1_bss_344[0];
                                        lbl_1_bss_30C[0] = (s32) lbl_1_rodata_58[0];
                                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                        lbl_1_data_34[0] = 1;
                                        lbl_1_data_2C[0] = 0;
                                    }
                                } else if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        lbl_1_data_68[0] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][0]);
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][0] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][0] = 0;
                                }
                            }
                        }
                    }
                }
            }
        }
        if ((s32) lbl_1_bss_31C[1][0] == 1) {
            if (((s32) lbl_1_bss_344[1] > -0x258) && ((s32) lbl_1_bss_31C[0][1] == 1) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) && ((s32) lbl_1_bss_344[1] == (s32) lbl_1_bss_314[1]) && (240.0f > (f32) (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_344[1]) - (f32) lbl_1_bss_344[0])))) {
                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                lbl_1_bss_344[1] = lbl_1_bss_314[1];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][0] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][0] = 0;
                }
            } else if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_344[0] > lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[0][1] == 1)) {
                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                lbl_1_bss_344[1] = lbl_1_bss_314[1];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][0] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][0] = 0;
                }
            } else {
                if (((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[3])) && (((f32) lbl_1_bss_33C[0] > lbl_1_rodata_58[0])) && ((s32) lbl_1_bss_31C[0][2] == 1)) {
                    Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                    Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                    lbl_1_bss_344[1] = lbl_1_bss_314[1];
                    if ((s32) lbl_1_data_4C[1] == 1) {
                        if ((s32) lbl_1_data_68[1] == 0) {
                            lbl_1_data_68[1] = 1;
                            HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                        } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                            lbl_1_data_68[1] += 1;
                        } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                            lbl_1_bss_31C[1][0] = 0;
                            lbl_1_data_68[1] = 0;
                        }
                    } else {
                        lbl_1_bss_31C[1][0] = 0;
                    }
                } else {
                    if (((f32) ((s32) fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_344[0]))) <= 240.0f) && ((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_33C[0])) < 240.0f) && ((s32) lbl_1_bss_344[1] < (s32) lbl_1_bss_344[0])) {
                        if ((s32) lbl_1_bss_31C[0][2] == 1) {
                            if ((s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[0] - 240.0f) - (f32) lbl_1_bss_33C[0])) < (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[1]) - (f32) lbl_1_bss_344[1]))) {
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                lbl_1_bss_344[1] = lbl_1_bss_314[1];
                                if ((s32) lbl_1_data_4C[1] == 1) {
                                    if ((s32) lbl_1_data_68[1] == 0) {
                                        lbl_1_data_68[1] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                        lbl_1_data_68[1] += 1;
                                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                        lbl_1_bss_31C[1][0] = 0;
                                        lbl_1_data_68[1] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[1][0] = 0;
                                }
                            } else if ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) {
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                lbl_1_bss_344[1] = lbl_1_bss_314[1];
                                if ((s32) lbl_1_data_4C[1] == 1) {
                                    if ((s32) lbl_1_data_68[1] == 0) {
                                        HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                                        lbl_1_data_68[1] = 1;
                                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                        lbl_1_data_68[1] += 1;
                                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                        lbl_1_bss_31C[1][0] = 0;
                                        lbl_1_data_68[1] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[1][0] = 0;
                                }
                            }
                        } else if ((s32) lbl_1_bss_31C[0][3] == 1) {
                            if ((s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[0]) - (f32) lbl_1_bss_33C[0])) < (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[1]) - (f32) lbl_1_bss_344[1]))) {
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                lbl_1_bss_344[1] = lbl_1_bss_314[1];
                                if ((s32) lbl_1_data_4C[1] == 1) {
                                    if ((s32) lbl_1_data_68[1] == 0) {
                                        lbl_1_data_68[1] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                        lbl_1_data_68[1] += 1;
                                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                        lbl_1_bss_31C[1][0] = 0;
                                        lbl_1_data_68[1] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[1][0] = 0;
                                }
                            } else if ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) {
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                lbl_1_bss_344[1] = lbl_1_bss_314[1];
                                if ((s32) lbl_1_data_4C[1] == 1) {
                                    if ((s32) lbl_1_data_68[1] == 0) {
                                        lbl_1_data_68[1] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                        lbl_1_data_68[1] += 1;
                                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                        lbl_1_bss_31C[1][0] = 0;
                                        lbl_1_data_68[1] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[1][0] = 0;
                                }
                            }
                        } else if (lbl_1_bss_108.z == (f32) lbl_1_bss_33C[1]) {
                            if (240.0f >= (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_108.x - (f32) lbl_1_bss_344[1]))) {
                                if ((s32) fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_314[1])) <= (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[1]) - (f32) lbl_1_bss_344[1]))) {
                                    dist = fn_1_2D5EC((f64) (lbl_1_bss_314[1] - lbl_1_bss_344[1]));
                                    if (fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[1] - 240.0f) - (f32) lbl_1_bss_344[1])) < dist) {
                                        lbl_1_bss_314[1] -= 240.0f;
                                    }
                                    Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                    Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                    lbl_1_bss_344[1] = lbl_1_bss_314[1];
                                    if ((s32) lbl_1_data_4C[1] == 1) {
                                        if ((s32) lbl_1_data_68[1] == 0) {
                                            HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                                            lbl_1_data_68[1] = 1;
                                        } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                            lbl_1_data_68[1] += 1;
                                        } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                            lbl_1_bss_31C[1][0] = 0;
                                            lbl_1_data_68[1] = 0;
                                        }
                                    } else {
                                        lbl_1_bss_31C[1][0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_344[1] += 0x14;
                                    Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                    Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                }
                            }
                        }
                        if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[1]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0])) {
                            lbl_1_bss_314[1] = lbl_1_bss_344[1];
                        }
                    } else if (((f32) lbl_1_bss_33C[1] > -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[1] <= lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_344[1] < lbl_1_rodata_58[0]))) {
                        if (((s32) lbl_1_data_34[1] >= 1) && ((s32) lbl_1_data_34[1] <= 0x14)) {
                            lbl_1_data_A0[1] = fn_1_2D3FC(lbl_1_bss_4AA[1], lbl_1_data_A0[1]);
                            lbl_1_data_34[1] += 1;
                        } else if ((s32) lbl_1_data_34[1] > 0x14) {
                            lbl_1_bss_34E[1][0] = fn_1_2D138(0x6B0, pos[1]);
                            lbl_1_data_A0[1].x = lbl_1_rodata_80;
                            lbl_1_data_A0[1].y = lbl_1_rodata_80;
                            lbl_1_data_A0[1].z = lbl_1_rodata_80;
                            Hu3DModelScaleSet(lbl_1_bss_4AA[1], lbl_1_data_A0[1].x, lbl_1_data_A0[1].y, lbl_1_data_A0[1].z);
                            lbl_1_data_34[1] = 0;
                        } else if ((s32) lbl_1_data_34[1] == 0) {
                            if ((240.0f > (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1]))) && (((240.0f + (f32) lbl_1_bss_344[1]) == (f32) lbl_1_bss_344[0]))) {
                                if ((s32) lbl_1_data_4C[1] == 1) {
                                    if ((s32) lbl_1_data_68[1] == 0) {
                                        lbl_1_data_68[1] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                        lbl_1_data_68[1] += 1;
                                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                        lbl_1_bss_31C[1][0] = 0;
                                        lbl_1_data_68[1] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[1][0] = 0;
                                }
                            } else if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[1]) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) && (lbl_1_rodata_128[0] > fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_344[0])))) {
                                if ((s32) lbl_1_data_4C[1] == 1) {
                                    if ((s32) lbl_1_data_68[1] == 0) {
                                        HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                                        lbl_1_data_68[1] = 1;
                                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                        lbl_1_data_68[1] += 1;
                                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                        lbl_1_bss_31C[1][0] = 0;
                                        lbl_1_data_68[1] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[1][0] = 0;
                                }
                            } else {
                                lbl_1_bss_344[1] += 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                if ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[2]) {
                                    lbl_1_data_0[0] = 0;
                                }
                                if ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) {
                                    lbl_1_bss_168 = 0;
                                }
                            }
                            if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[1]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0])) {
                                lbl_1_bss_314[1] = lbl_1_bss_344[1];
                            }
                        }
                    } else if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[1] <= lbl_1_rodata_58[1]))) {
                        if (((f32) lbl_1_bss_344[1] < lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] <= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                            lbl_1_bss_344[1] += 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        } else if (((f32) lbl_1_bss_344[1] < lbl_1_rodata_58[0]) && ((lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) && (lbl_1_rodata_138[0] < fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1])))) {
                            lbl_1_bss_344[1] += 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        } else {
                            if (((f32) lbl_1_bss_344[1] < lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1]))) && ((s32) lbl_1_bss_344[1] > (s32) lbl_1_bss_344[0]) && (lbl_1_rodata_138[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1])))) {
                                lbl_1_bss_344[1] += 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            } else {
                                if (((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0]) && (lbl_1_data_0[0] == 1)) {
                                    if ((s32) lbl_1_data_4C[1] == 1) {
                                        if ((s32) lbl_1_data_68[1] == 0) {
                                            lbl_1_data_68[1] = 1;
                                            HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                                        } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                            lbl_1_data_68[1] += 1;
                                        } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                            lbl_1_bss_31C[1][0] = 0;
                                            lbl_1_data_68[1] = 0;
                                        }
                                    } else {
                                        lbl_1_bss_31C[1][0] = 0;
                                    }
                                } else {
                                    if (((f32) lbl_1_bss_344[0] >= -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[0] <= lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0])) && (lbl_1_data_0[0] == 0)) {
                                        lbl_1_data_0[0] = 1;
                                        lbl_1_bss_344[1] += 0x14;
                                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                    } else if (((f32) lbl_1_bss_344[1] > lbl_1_rodata_58[0]) && (lbl_1_data_0[0] == 1)) {
                                        lbl_1_bss_344[1] += 0x14;
                                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                    }
                                }
                            }
                        }
                        if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[1]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0])) {
                            lbl_1_bss_314[1] = lbl_1_bss_344[1];
                        }
                    } else if (((f32) lbl_1_bss_33C[1] > -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[1] <= lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_344[1] >= lbl_1_rodata_58[0]))) {
                        lbl_1_bss_344[1] = (s32) lbl_1_rodata_58[0];
                        if ((s32) lbl_1_data_4C[1] == 1) {
                            if ((s32) lbl_1_data_68[1] == 0) {
                                lbl_1_data_68[1] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                            } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                lbl_1_data_68[1] += 1;
                            } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                lbl_1_bss_31C[1][0] = 0;
                                lbl_1_data_68[1] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[1][0] = 0;
                        }
                    } else {
                        if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[1] >= lbl_1_rodata_58[1]))) {
                            if ((s32) lbl_1_data_2C[1] == 0) {
                                HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                                lbl_1_data_2C[1] = 1;
                                Hu3DMotionTimeSet(lbl_1_bss_380[1], lbl_1_rodata_68);
                                Hu3DModelAttrReset(lbl_1_bss_380[1], 1U);
                                Hu3DMotionTimeSet(lbl_1_bss_380[2], lbl_1_rodata_68);
                                Hu3DModelAttrReset(lbl_1_bss_380[2], 1U);
                                HuAudFXPlay(0x6AF);
                            } else if (((s32) lbl_1_data_2C[1] >= 1) && ((s32) lbl_1_data_2C[1] <= 0x14)) {
                                lbl_1_data_A0[1] = fn_1_2D4F4(lbl_1_bss_4AA[1], lbl_1_data_A0[1]);
                                lbl_1_data_2C[1] += 1;
                            } else if ((s32) lbl_1_data_2C[1] > 0x14) {
                                lbl_1_data_A0[1].x = lbl_1_rodata_68;
                                lbl_1_data_A0[1].y = lbl_1_rodata_B8;
                                lbl_1_data_A0[1].z = lbl_1_rodata_68;
                                Hu3DModelScaleSet(lbl_1_bss_4AA[1], lbl_1_data_A0[1].x, lbl_1_data_A0[1].y, lbl_1_data_A0[1].z);
                                lbl_1_bss_344[1] = (s32) -lbl_1_rodata_58[1];
                                lbl_1_bss_33C[1] = (s32) lbl_1_rodata_58[0];
                                lbl_1_bss_314[1] = lbl_1_bss_344[1];
                                lbl_1_bss_30C[1] = (s32) lbl_1_rodata_58[0];
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                lbl_1_data_34[1] = 1;
                                lbl_1_data_2C[1] = 0;
                            }
                        } else if ((s32) lbl_1_data_4C[1] == 1) {
                            if ((s32) lbl_1_data_68[1] == 0) {
                                lbl_1_data_68[1] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[1][0]);
                            } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                lbl_1_data_68[1] += 1;
                            } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                lbl_1_bss_31C[1][0] = 0;
                                lbl_1_data_68[1] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[1][0] = 0;
                        }
                    }
                }
            }
        }
        if ((s32) lbl_1_bss_31C[0][1] == 1) {
            if (((s32) lbl_1_bss_344[0] < 0x258) && ((s32) lbl_1_bss_31C[1][0] == 1) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) && ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_314[0]) && (240.0f > (f32) (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_344[0] - 240.0f) - (f32) lbl_1_bss_344[1])))) {
                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                lbl_1_bss_344[0] = lbl_1_bss_314[0];
                if ((s32) lbl_1_data_4C[0] == 1) {
                    if ((s32) lbl_1_data_68[0] == 0) {
                        lbl_1_data_68[0] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                        lbl_1_data_68[0] += 1;
                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                        lbl_1_bss_31C[0][1] = 0;
                        lbl_1_data_68[0] = 0;
                    }
                } else {
                    lbl_1_bss_31C[0][1] = 0;
                }
            } else if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_33C[1] < -lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[1][3] == 1)) {
                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                lbl_1_bss_344[0] = lbl_1_bss_314[0];
                if ((s32) lbl_1_data_4C[0] == 1) {
                    if ((s32) lbl_1_data_68[0] == 0) {
                        lbl_1_data_68[0] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                        lbl_1_data_68[0] += 1;
                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                        lbl_1_bss_31C[0][1] = 0;
                        lbl_1_data_68[0] = 0;
                    }
                } else {
                    lbl_1_bss_31C[0][1] = 0;
                }
            } else if (((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_344[1] < -lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[1][0] == 1)) {
                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                lbl_1_bss_344[0] = lbl_1_bss_314[0];
                if ((s32) lbl_1_data_4C[0] == 1) {
                    if ((s32) lbl_1_data_68[0] == 0) {
                        lbl_1_data_68[0] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                        lbl_1_data_68[0] += 1;
                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                        lbl_1_bss_31C[0][1] = 0;
                        lbl_1_data_68[0] = 0;
                    }
                } else {
                    lbl_1_bss_31C[0][1] = 0;
                }
            } else {
                if (((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_344[0])) <= 240.0f) && ((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_33C[0])) < 240.0f) && ((s32) lbl_1_bss_344[0] > (s32) lbl_1_bss_344[1])) {
                    if ((s32) lbl_1_bss_31C[1][2] == 1) {
                        if ((s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[1] - 240.0f) - (f32) lbl_1_bss_33C[1])) < (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[0] - 240.0f) - (f32) lbl_1_bss_344[0]))) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            lbl_1_bss_344[0] = lbl_1_bss_314[0];
                            if ((s32) lbl_1_data_4C[0] == 1) {
                                if ((s32) lbl_1_data_68[0] == 0) {
                                    lbl_1_data_68[0] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                    lbl_1_data_68[0] += 1;
                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                    lbl_1_bss_31C[0][1] = 0;
                                    lbl_1_data_68[0] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[0][1] = 0;
                            }
                        } else if ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            lbl_1_bss_344[0] = lbl_1_bss_314[0];
                            if ((s32) lbl_1_data_4C[0] == 1) {
                                if ((s32) lbl_1_data_68[0] == 0) {
                                    lbl_1_data_68[0] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                    lbl_1_data_68[0] += 1;
                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                    lbl_1_bss_31C[0][1] = 0;
                                    lbl_1_data_68[0] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[0][1] = 0;
                            }
                        }
                    } else if ((s32) lbl_1_bss_31C[1][3] == 1) {
                        if ((s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[1]) - (f32) lbl_1_bss_33C[1])) < (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[0] - 240.0f) - (f32) lbl_1_bss_344[0]))) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            lbl_1_bss_344[0] = lbl_1_bss_314[0];
                            if ((s32) lbl_1_data_4C[0] == 1) {
                                if ((s32) lbl_1_data_68[0] == 0) {
                                    lbl_1_data_68[0] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                    lbl_1_data_68[0] += 1;
                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                    lbl_1_bss_31C[0][1] = 0;
                                    lbl_1_data_68[0] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[0][1] = 0;
                            }
                        } else if ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            lbl_1_bss_344[0] = lbl_1_bss_314[0];
                            if ((s32) lbl_1_data_4C[0] == 1) {
                                if ((s32) lbl_1_data_68[0] == 0) {
                                    lbl_1_data_68[0] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                    lbl_1_data_68[0] += 1;
                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                    lbl_1_bss_31C[0][1] = 0;
                                    lbl_1_data_68[0] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[0][1] = 0;
                            }
                        }
                    } else if (lbl_1_bss_114.z == (f32) lbl_1_bss_33C[0]) {
                        if (240.0f >= (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_114.x - (f32) lbl_1_bss_344[0]))) {
                            if ((s32) fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_314[0])) <= (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[0] - 240.0f) - (f32) lbl_1_bss_344[0]))) {
                                dist = fn_1_2D5EC((f64) (lbl_1_bss_314[0] - lbl_1_bss_344[0]));
                                if (fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[0]) - (f32) lbl_1_bss_344[0])) < dist) {
                                    lbl_1_bss_314[0] += 240.0f;
                                }
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                lbl_1_bss_344[0] = lbl_1_bss_314[0];
                                if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                                        lbl_1_data_68[0] = 1;
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][1] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][1] = 0;
                                }
                            } else {
                                lbl_1_bss_344[0] -= 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            }
                        }
                    }
                    if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[0]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[1])) {
                        lbl_1_bss_314[0] = lbl_1_bss_344[0];
                    }
                } else if (((f32) lbl_1_bss_33C[0] < lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[0] >= -lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_344[0] > -lbl_1_rodata_58[0]))) {
                    if (((s32) lbl_1_data_34[0] >= 1) && ((s32) lbl_1_data_34[0] <= 0x14)) {
                        lbl_1_data_A0[0] = fn_1_2D3FC(lbl_1_bss_4AA[0], lbl_1_data_A0[0]);
                        lbl_1_data_34[0] += 1;
                    } else if ((s32) lbl_1_data_34[0] > 0x14) {
                        lbl_1_bss_34E[0][1] = fn_1_2D138(0x6B0, pos[0]);
                        lbl_1_data_A0->x = lbl_1_rodata_80;
                        lbl_1_data_A0->y = lbl_1_rodata_80;
                        lbl_1_data_A0->z = lbl_1_rodata_80;
                        Hu3DModelScaleSet(lbl_1_bss_4AA[0], lbl_1_data_A0->x, lbl_1_data_A0->y, lbl_1_data_A0->z);
                        lbl_1_data_34[0] = 0;
                    } else if ((s32) lbl_1_data_34[0] == 0) {
                        if ((240.0f > (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1]))) && ((((f32) lbl_1_bss_344[0] - 240.0f) == (f32) lbl_1_bss_344[1]))) {
                            if ((s32) lbl_1_data_4C[0] == 1) {
                                if ((s32) lbl_1_data_68[0] == 0) {
                                    lbl_1_data_68[0] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                    lbl_1_data_68[0] += 1;
                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                    lbl_1_bss_31C[0][1] = 0;
                                    lbl_1_data_68[0] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[0][1] = 0;
                            }
                        } else {
                            if (((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[1]) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) && (lbl_1_rodata_128[0] > fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1])))) {
                                if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        lbl_1_data_68[0] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][1] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][1] = 0;
                                }
                            } else {
                                lbl_1_bss_344[0] -= 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                if ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[2]) {
                                    lbl_1_data_0[0] = 0;
                                }
                                if ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0]) {
                                    lbl_1_bss_168 = 0;
                                }
                            }
                        }
                        if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[0]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[1])) {
                            lbl_1_bss_314[0] = lbl_1_bss_344[0];
                        }
                    }
                } else if (((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[0] >= -lbl_1_rodata_58[1]))) {
                    if (((f32) lbl_1_bss_344[0] > -lbl_1_rodata_58[0]) && ((lbl_1_rodata_130[0] <= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1]))))) {
                        lbl_1_bss_344[0] -= 0x14;
                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                    } else if (((f32) lbl_1_bss_344[0] > -lbl_1_rodata_58[0]) && (lbl_1_rodata_138[0] < fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && (lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                        lbl_1_bss_344[0] -= 0x14;
                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                    } else {
                        if (((f32) lbl_1_bss_344[0] > -lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1]))) && ((s32) lbl_1_bss_344[1] > (s32) lbl_1_bss_344[0]) && (lbl_1_rodata_138[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1])))) {
                            lbl_1_bss_344[0] -= 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                        } else {
                            if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) && (lbl_1_data_0[0] == 1)) {
                                if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        lbl_1_data_68[0] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][1] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][1] = 0;
                                }
                            } else {
                                if (((f32) lbl_1_bss_344[1] <= lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[1] >= -lbl_1_rodata_58[0])) && ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) && (lbl_1_data_0[0] == 0)) {
                                    lbl_1_data_0[0] = 1;
                                    lbl_1_bss_344[0] -= 0x14;
                                    Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                    Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                } else if (((f32) lbl_1_bss_344[0] < -lbl_1_rodata_58[0]) && (lbl_1_data_0[0] == 1)) {
                                    lbl_1_bss_344[0] -= 0x14;
                                    Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                    Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                }
                            }
                        }
                    }
                    if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[0]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[1])) {
                        lbl_1_bss_314[0] = lbl_1_bss_344[0];
                    }
                } else if (((f32) lbl_1_bss_33C[0] < lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[0] >= -lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_344[0] <= -lbl_1_rodata_58[0]))) {
                    lbl_1_bss_344[0] = (s32) -lbl_1_rodata_58[0];
                    if ((s32) lbl_1_data_4C[0] == 1) {
                        if ((s32) lbl_1_data_68[0] == 0) {
                            lbl_1_data_68[0] = 1;
                            HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                            lbl_1_data_68[0] += 1;
                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                            lbl_1_bss_31C[0][1] = 0;
                            lbl_1_data_68[0] = 0;
                        }
                    } else {
                        lbl_1_bss_31C[0][1] = 0;
                    }
                } else if (((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[0] <= -lbl_1_rodata_58[1]))) {
                    if ((s32) lbl_1_data_2C[0] == 0) {
                        HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                        lbl_1_data_2C[0] = 1;
                        Hu3DMotionTimeSet(lbl_1_bss_380[2], lbl_1_rodata_68);
                        Hu3DModelAttrReset(lbl_1_bss_380[2], 1U);
                        Hu3DMotionTimeSet(lbl_1_bss_380[1], lbl_1_rodata_68);
                        Hu3DModelAttrReset(lbl_1_bss_380[1], 1U);
                        HuAudFXPlay(0x6AF);
                    } else if (((s32) lbl_1_data_2C[0] >= 1) && ((s32) lbl_1_data_2C[0] <= 0x14)) {
                        lbl_1_data_A0[0] = fn_1_2D4F4(lbl_1_bss_4AA[0], lbl_1_data_A0[0]);
                        lbl_1_data_2C[0] += 1;
                    } else if ((s32) lbl_1_data_2C[0] > 0x14) {
                        lbl_1_data_A0->x = lbl_1_rodata_68;
                        lbl_1_data_A0->y = lbl_1_rodata_B8;
                        lbl_1_data_A0->z = lbl_1_rodata_68;
                        Hu3DModelScaleSet(lbl_1_bss_4AA[0], lbl_1_data_A0->x, lbl_1_data_A0->y, lbl_1_data_A0->z);
                        lbl_1_bss_344[0] = (s32) lbl_1_rodata_58[1];
                        lbl_1_bss_33C[0] = (s32) -lbl_1_rodata_58[0];
                        lbl_1_bss_314[0] = lbl_1_bss_344[0];
                        lbl_1_bss_30C[0] = (s32) -lbl_1_rodata_58[0];
                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                        lbl_1_data_34[0] = 1;
                        lbl_1_data_2C[0] = 0;
                    }
                } else if ((s32) lbl_1_data_4C[0] == 1) {
                    if ((s32) lbl_1_data_68[0] == 0) {
                        lbl_1_data_68[0] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                        lbl_1_data_68[0] += 1;
                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                        lbl_1_bss_31C[0][1] = 0;
                        lbl_1_data_68[0] = 0;
                    }
                } else {
                    lbl_1_bss_31C[0][1] = 0;
                }
            }
        }
        if ((s32) lbl_1_bss_31C[1][1] == 1) {
            if (((s32) lbl_1_bss_344[1] < 0x258) && ((s32) lbl_1_bss_31C[0][0] == 1) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) && ((s32) lbl_1_bss_344[1] == (s32) lbl_1_bss_314[1]) && (240.0f > (f32) (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_344[1] - 240.0f) - (f32) lbl_1_bss_344[0]))) && ((s32) lbl_1_bss_344[1] > (s32) lbl_1_bss_344[0])) {
                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                lbl_1_bss_344[1] = lbl_1_bss_314[1];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[0][1]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][1] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][1] = 0;
                }
            } else if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_33C[0] < -lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[0][3] == 1)) {
                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                lbl_1_bss_344[1] = lbl_1_bss_314[1];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                        lbl_1_data_68[1] = 1;
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][1] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][1] = 0;
                }
            } else if (((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_344[0] < -lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[0][0] == 1)) {
                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                lbl_1_bss_344[1] = lbl_1_bss_314[1];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][1] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][1] = 0;
                }
            } else {
                if (((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_344[0])) <= 240.0f) && ((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_33C[0])) < 240.0f) && ((s32) lbl_1_bss_344[1] > (s32) lbl_1_bss_344[0])) {
                    if ((s32) lbl_1_bss_31C[0][2] == 1) {
                        if ((s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[0] - 240.0f) - (f32) lbl_1_bss_33C[0])) < (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[1] - 240.0f) - (f32) lbl_1_bss_344[1]))) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            lbl_1_bss_344[1] = lbl_1_bss_314[1];
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][1] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][1] = 0;
                            }
                        } else if ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            lbl_1_bss_344[1] = lbl_1_bss_314[1];
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][1] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][1] = 0;
                            }
                        }
                    } else if ((s32) lbl_1_bss_31C[0][3] == 1) {
                        if ((s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[0]) - (f32) lbl_1_bss_33C[0])) < (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[1] - 240.0f) - (f32) lbl_1_bss_344[1]))) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            lbl_1_bss_344[1] = lbl_1_bss_314[1];
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][1] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][1] = 0;
                            }
                        } else if ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            lbl_1_bss_344[1] = lbl_1_bss_314[1];
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][1] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][1] = 0;
                            }
                        }
                    } else if (lbl_1_bss_108.z == (f32) lbl_1_bss_33C[1]) {
                        if (240.0f >= (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_108.x - (f32) lbl_1_bss_344[1]))) {
                            if ((s32) fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_314[1])) <= (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[1] - 240.0f) - (f32) lbl_1_bss_344[1]))) {
                                dist = fn_1_2D5EC((f64) (lbl_1_bss_314[1] - lbl_1_bss_344[1]));
                                if (fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[1]) - (f32) lbl_1_bss_344[1])) < dist) {
                                    lbl_1_bss_314[1] += 240.0f;
                                }
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                lbl_1_bss_344[1] = lbl_1_bss_314[1];
                                if ((s32) lbl_1_data_4C[1] == 1) {
                                    if ((s32) lbl_1_data_68[1] == 0) {
                                        lbl_1_data_68[1] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                        lbl_1_data_68[1] += 1;
                                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                        lbl_1_bss_31C[1][1] = 0;
                                        lbl_1_data_68[1] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[1][1] = 0;
                                }
                            } else {
                                lbl_1_bss_344[1] -= 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            }
                        }
                    }
                    if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[1]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[1])) {
                        lbl_1_bss_314[1] = lbl_1_bss_344[1];
                    }
                } else if (((f32) lbl_1_bss_33C[1] < lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[1] >= -lbl_1_rodata_58[0])) && ((f32) lbl_1_bss_344[1] > -lbl_1_rodata_58[0])) {
                    if (((s32) lbl_1_data_34[1] >= 1) && ((s32) lbl_1_data_34[1] <= 0x14)) {
                        lbl_1_data_A0[1] = fn_1_2D3FC(lbl_1_bss_4AA[1], lbl_1_data_A0[1]);
                        lbl_1_data_34[1] += 1;
                    } else if ((s32) lbl_1_data_34[1] > 0x14) {
                        lbl_1_bss_34E[1][1] = fn_1_2D138(0x6B0, pos[1]);
                        lbl_1_data_A0[1].x = lbl_1_rodata_80;
                        lbl_1_data_A0[1].y = lbl_1_rodata_80;
                        lbl_1_data_A0[1].z = lbl_1_rodata_80;
                        Hu3DModelScaleSet(lbl_1_bss_4AA[1], lbl_1_data_A0[1].x, lbl_1_data_A0[1].y, lbl_1_data_A0[1].z);
                        lbl_1_data_34[1] = 0;
                    } else if ((s32) lbl_1_data_34[1] == 0) {
                        if ((240.0f > (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1]))) && (((f32) lbl_1_bss_344[1] - 240.0f) == (f32) lbl_1_bss_344[0])) {
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][1] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][1] = 0;
                            }
                        } else {
                            if (((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[1]) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_33C[1]) && (lbl_1_rodata_128[0] > fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_344[0])))) {
                                if ((s32) lbl_1_data_4C[1] == 1) {
                                    if ((s32) lbl_1_data_68[1] == 0) {
                                        lbl_1_data_68[1] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                        lbl_1_data_68[1] += 1;
                                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                        lbl_1_bss_31C[1][1] = 0;
                                        lbl_1_data_68[1] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[1][1] = 0;
                                }
                            } else {
                                lbl_1_bss_344[1] -= 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                if ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[2]) {
                                    lbl_1_data_0[0] = 0;
                                }
                                if ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0]) {
                                    lbl_1_bss_168 = 0;
                                }
                            }
                        }
                        if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[1]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[1])) {
                            lbl_1_bss_314[1] = lbl_1_bss_344[1];
                        }
                    }
                } else if (((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[1] >= -lbl_1_rodata_58[1]))) {
                    if (((f32) lbl_1_bss_344[1] > -lbl_1_rodata_58[0]) && ((lbl_1_rodata_130[0] <= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1]))))) {
                        lbl_1_bss_344[1] -= 0x14;
                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                    } else {
                        if (((f32) lbl_1_bss_344[1] > -lbl_1_rodata_58[0]) && (lbl_1_rodata_138[0] < fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && ((lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1]))))) {
                            lbl_1_bss_344[1] -= 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        } else if (((f32) lbl_1_bss_344[1] > -lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1]))) && ((s32) lbl_1_bss_344[0] > (s32) lbl_1_bss_344[1]) && (lbl_1_rodata_138[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1])))) {
                            lbl_1_bss_344[1] -= 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        } else {
                            if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) && (lbl_1_data_0[0] == 1)) {
                                if ((s32) lbl_1_data_4C[1] == 1) {
                                    if ((s32) lbl_1_data_68[1] == 0) {
                                        lbl_1_data_68[1] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                        lbl_1_data_68[1] += 1;
                                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                        lbl_1_bss_31C[1][1] = 0;
                                        lbl_1_data_68[1] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[1][1] = 0;
                                }
                            } else {
                                if (((f32) lbl_1_bss_344[0] <= lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[0] >= -lbl_1_rodata_58[0])) && ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) && (lbl_1_data_0[0] == 0)) {
                                    lbl_1_data_0[0] = 1;
                                    lbl_1_bss_344[1] -= 0x14;
                                    Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                    Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                } else if (((f32) lbl_1_bss_344[1] < -lbl_1_rodata_58[0]) && (lbl_1_data_0[0] == 1)) {
                                    lbl_1_bss_344[1] -= 0x14;
                                    Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                    Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                }
                            }
                        }
                    }
                    if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_344[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_344[1]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[1])) {
                        lbl_1_bss_314[1] = lbl_1_bss_344[1];
                    }
                } else {
                    if (((f32) lbl_1_bss_33C[1] < lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[1] >= -lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_344[1] <= -lbl_1_rodata_58[0]))) {
                        lbl_1_bss_344[1] = (s32) -lbl_1_rodata_58[0];
                        if ((s32) lbl_1_data_4C[1] == 1) {
                            if ((s32) lbl_1_data_68[1] == 0) {
                                lbl_1_data_68[1] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                            } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                lbl_1_data_68[1] += 1;
                            } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                lbl_1_bss_31C[1][1] = 0;
                                lbl_1_data_68[1] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[1][1] = 0;
                        }
                    } else {
                        if (((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[1] <= -lbl_1_rodata_58[1]))) {
                            if ((s32) lbl_1_data_2C[1] == 0) {
                                HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                                lbl_1_data_2C[1] = 1;
                                Hu3DMotionTimeSet(lbl_1_bss_380[2], lbl_1_rodata_68);
                                Hu3DModelAttrReset(lbl_1_bss_380[2], 1U);
                                Hu3DMotionTimeSet(lbl_1_bss_380[1], lbl_1_rodata_68);
                                Hu3DModelAttrReset(lbl_1_bss_380[1], 1U);
                                HuAudFXPlay(0x6AF);
                            } else if (((s32) lbl_1_data_2C[1] >= 1) && ((s32) lbl_1_data_2C[1] <= 0x14)) {
                                lbl_1_data_A0[1] = fn_1_2D4F4(lbl_1_bss_4AA[1], lbl_1_data_A0[1]);
                                lbl_1_data_2C[1] += 1;
                            } else if ((s32) lbl_1_data_2C[1] > 0x14) {
                                lbl_1_data_A0[1].x = lbl_1_rodata_68;
                                lbl_1_data_A0[1].y = lbl_1_rodata_B8;
                                lbl_1_data_A0[1].z = lbl_1_rodata_68;
                                Hu3DModelScaleSet(lbl_1_bss_4AA[1], lbl_1_data_A0[1].x, lbl_1_data_A0[1].y, lbl_1_data_A0[1].z);
                                lbl_1_bss_344[1] = (s32) lbl_1_rodata_58[1];
                                lbl_1_bss_33C[1] = (s32) -lbl_1_rodata_58[0];
                                lbl_1_bss_314[1] = lbl_1_bss_344[1];
                                lbl_1_bss_30C[1] = (s32) -lbl_1_rodata_58[0];
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                lbl_1_data_34[1] = 1;
                                lbl_1_data_2C[1] = 0;
                            }
                        } else if ((s32) lbl_1_data_4C[1] == 1) {
                            if ((s32) lbl_1_data_68[1] == 0) {
                                lbl_1_data_68[1] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[1][1]);
                            } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                lbl_1_data_68[1] += 1;
                            } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                lbl_1_bss_31C[1][1] = 0;
                                lbl_1_data_68[1] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[1][1] = 0;
                        }
                    }
                }
            }
        }
        if ((s32) lbl_1_bss_31C[0][2] == 1) {
            if (((s32) lbl_1_bss_33C[0] < 0x258) && ((s32) lbl_1_bss_31C[1][3] == 1) && ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_30C[0]) && (240.0f > (f32) (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_33C[0] - 240.0f) - (f32) lbl_1_bss_33C[1])))) {
                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                if ((s32) lbl_1_data_4C[0] == 1) {
                    if ((s32) lbl_1_data_68[0] == 0) {
                        lbl_1_data_68[0] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                        lbl_1_data_68[0] += 1;
                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                        lbl_1_bss_31C[0][2] = 0;
                        lbl_1_data_68[0] = 0;
                    }
                } else {
                    lbl_1_bss_31C[0][2] = 0;
                }
            } else if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_33C[1] < -lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[1][3] == 1)) {
                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                if ((s32) lbl_1_data_4C[0] == 1) {
                    if ((s32) lbl_1_data_68[0] == 0) {
                        lbl_1_data_68[0] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                        lbl_1_data_68[0] += 1;
                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                        lbl_1_bss_31C[0][2] = 0;
                        lbl_1_data_68[0] = 0;
                    }
                } else {
                    lbl_1_bss_31C[0][2] = 0;
                }
            } else {
                if (((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_344[1] > lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[1][1] == 1)) {
                    Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                    Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                    lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                    if ((s32) lbl_1_data_4C[0] == 1) {
                        if ((s32) lbl_1_data_68[0] == 0) {
                            lbl_1_data_68[0] = 1;
                            HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                            lbl_1_data_68[0] += 1;
                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                            lbl_1_bss_31C[0][2] = 0;
                            lbl_1_data_68[0] = 0;
                        }
                    } else {
                        lbl_1_bss_31C[0][2] = 0;
                    }
                } else if (((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_344[0])) < 240.0f) && ((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_33C[0])) <= 240.0f) && ((s32) lbl_1_bss_33C[0] > (s32) lbl_1_bss_33C[1])) {
                    if ((s32) lbl_1_bss_31C[1][1] == 1) {
                        if ((s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[1] - 240.0f) - (f32) lbl_1_bss_344[1])) < (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[0] - 240.0f) - (f32) lbl_1_bss_33C[0]))) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                            if ((s32) lbl_1_data_4C[0] == 1) {
                                if ((s32) lbl_1_data_68[0] == 0) {
                                    lbl_1_data_68[0] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                    lbl_1_data_68[0] += 1;
                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                    lbl_1_bss_31C[0][2] = 0;
                                    lbl_1_data_68[0] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[0][2] = 0;
                            }
                        } else if ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                            if ((s32) lbl_1_data_4C[0] == 1) {
                                if ((s32) lbl_1_data_68[0] == 0) {
                                    lbl_1_data_68[0] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                    lbl_1_data_68[0] += 1;
                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                    lbl_1_bss_31C[0][2] = 0;
                                    lbl_1_data_68[0] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[0][2] = 0;
                            }
                        }
                    } else if ((s32) lbl_1_bss_31C[1][0] == 1) {
                        if ((s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[1]) - (f32) lbl_1_bss_344[1])) < (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[0] - 240.0f) - (f32) lbl_1_bss_33C[0]))) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                            if ((s32) lbl_1_data_4C[0] == 1) {
                                if ((s32) lbl_1_data_68[0] == 0) {
                                    lbl_1_data_68[0] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                    lbl_1_data_68[0] += 1;
                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                    lbl_1_bss_31C[0][2] = 0;
                                    lbl_1_data_68[0] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[0][2] = 0;
                            }
                        } else if ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                            lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                            if ((s32) lbl_1_data_4C[0] == 1) {
                                if ((s32) lbl_1_data_68[0] == 0) {
                                    lbl_1_data_68[0] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                    lbl_1_data_68[0] += 1;
                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                    lbl_1_bss_31C[0][2] = 0;
                                    lbl_1_data_68[0] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[0][2] = 0;
                            }
                        }
                    } else if (lbl_1_bss_114.x == (f32) lbl_1_bss_344[0]) {
                        if (240.0f >= (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_114.z - (f32) lbl_1_bss_33C[0]))) {
                            if ((s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_30C[0])) <= (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[0] - 240.0f) - (f32) lbl_1_bss_33C[0]))) {
                                dist = fn_1_2D5EC((f64) (lbl_1_bss_30C[0] - lbl_1_bss_33C[0]));
                                if (fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[0]) - (f32) lbl_1_bss_33C[0])) < dist) {
                                    lbl_1_bss_30C[0] += 240.0f;
                                }
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                                if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        lbl_1_data_68[0] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][2] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][2] = 0;
                                }
                            } else {
                                lbl_1_bss_33C[0] -= 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            }
                        }
                    }
                    if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[0]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[1])) {
                        lbl_1_bss_30C[0] = lbl_1_bss_33C[0];
                    }
                } else if (((f32) lbl_1_bss_344[0] > -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[0] <= lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_33C[0] > -lbl_1_rodata_58[0]))) {
                    if (((s32) lbl_1_data_34[0] >= 1) && ((s32) lbl_1_data_34[0] <= 0x14)) {
                        lbl_1_data_A0[0] = fn_1_2D3FC(lbl_1_bss_4AA[0], lbl_1_data_A0[0]);
                        lbl_1_data_34[0] += 1;
                    } else if ((s32) lbl_1_data_34[0] > 0x14) {
                        lbl_1_bss_34E[0][2] = fn_1_2D138(0x6B0, pos[0]);
                        lbl_1_data_A0->x = lbl_1_rodata_80;
                        lbl_1_data_A0->y = lbl_1_rodata_80;
                        lbl_1_data_A0->z = lbl_1_rodata_80;
                        Hu3DModelScaleSet(lbl_1_bss_4AA[0], lbl_1_data_A0->x, lbl_1_data_A0->y, lbl_1_data_A0->z);
                        lbl_1_data_34[0] = 0;
                    } else if ((s32) lbl_1_data_34[0] == 0) {
                        if ((240.0f > (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && ((((f32) lbl_1_bss_33C[0] - 240.0f) == (f32) lbl_1_bss_33C[1]))) {
                            if ((s32) lbl_1_data_4C[0] == 1) {
                                if ((s32) lbl_1_data_68[0] == 0) {
                                    lbl_1_data_68[0] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                    lbl_1_data_68[0] += 1;
                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                    lbl_1_bss_31C[0][2] = 0;
                                    lbl_1_data_68[0] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[0][2] = 0;
                            }
                        } else if (((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[1]) && ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) && (lbl_1_rodata_128[0] > fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                            if ((s32) lbl_1_data_4C[0] == 1) {
                                if ((s32) lbl_1_data_68[0] == 0) {
                                    lbl_1_data_68[0] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                                } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                    lbl_1_data_68[0] += 1;
                                } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                    lbl_1_bss_31C[0][2] = 0;
                                    lbl_1_data_68[0] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[0][2] = 0;
                            }
                        } else {
                            lbl_1_bss_33C[0] -= 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            if ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[2]) {
                                lbl_1_data_0[1] = 0;
                            }
                            if ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0]) {
                                lbl_1_bss_168 = 0;
                            }
                        }
                        if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[0]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[1])) {
                            lbl_1_bss_30C[0] = lbl_1_bss_33C[0];
                        }
                    }
                } else if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[0] >= -lbl_1_rodata_58[1]))) {
                    if (((f32) lbl_1_bss_33C[0] > -lbl_1_rodata_58[0]) && ((lbl_1_rodata_130[0] <= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))))) {
                        lbl_1_bss_33C[0] -= 0x14;
                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                    } else if (((f32) lbl_1_bss_33C[0] > -lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && (lbl_1_rodata_138[0] < fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                        lbl_1_bss_33C[0] -= 0x14;
                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                    } else if (((f32) lbl_1_bss_33C[0] > -lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && ((s32) lbl_1_bss_33C[1] > (s32) lbl_1_bss_33C[0]) && (lbl_1_rodata_138[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                        lbl_1_bss_33C[0] -= 0x14;
                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                    } else if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 1)) {
                        if ((s32) lbl_1_data_4C[0] == 1) {
                            if ((s32) lbl_1_data_68[0] == 0) {
                                lbl_1_data_68[0] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                            } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                lbl_1_data_68[0] += 1;
                            } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                lbl_1_bss_31C[0][2] = 0;
                                lbl_1_data_68[0] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[0][2] = 0;
                        }
                    } else {
                        if (((f32) lbl_1_bss_33C[1] <= lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[1] >= -lbl_1_rodata_58[0])) && ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 0)) {
                            lbl_1_data_0[1] = 1;
                            lbl_1_bss_33C[0] -= 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                        } else if (((f32) lbl_1_bss_33C[0] < -lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 1)) {
                            lbl_1_bss_33C[0] -= 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                        }
                    }
                    if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[0]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[1])) {
                        lbl_1_bss_30C[0] = lbl_1_bss_33C[0];
                    }
                } else if (((f32) lbl_1_bss_344[0] > -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[0] <= lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_33C[0] <= -lbl_1_rodata_58[0]))) {
                    lbl_1_bss_33C[0] = (s32) -lbl_1_rodata_58[0];
                    if ((s32) lbl_1_data_4C[0] == 1) {
                        if ((s32) lbl_1_data_68[0] == 0) {
                            lbl_1_data_68[0] = 1;
                            HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                            lbl_1_data_68[0] += 1;
                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                            lbl_1_bss_31C[0][2] = 0;
                            lbl_1_data_68[0] = 0;
                        }
                    } else {
                        lbl_1_bss_31C[0][2] = 0;
                    }
                } else {
                    if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[0] <= -lbl_1_rodata_58[1]))) {
                        if ((s32) lbl_1_data_2C[0] == 0) {
                            HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                            lbl_1_data_2C[0] = 1;
                            Hu3DMotionTimeSet(lbl_1_bss_380[0], lbl_1_rodata_68);
                            Hu3DModelAttrReset(lbl_1_bss_380[0], 1U);
                            Hu3DMotionTimeSet(lbl_1_bss_380[3], lbl_1_rodata_68);
                            Hu3DModelAttrReset(lbl_1_bss_380[3], 1U);
                            HuAudFXPlay(0x6AF);
                        } else if (((s32) lbl_1_data_2C[0] >= 1) && ((s32) lbl_1_data_2C[0] <= 0x14)) {
                            lbl_1_data_A0[0] = fn_1_2D4F4(lbl_1_bss_4AA[0], lbl_1_data_A0[0]);
                            lbl_1_data_2C[0] += 1;
                        } else if ((s32) lbl_1_data_2C[0] > 0x14) {
                            lbl_1_data_A0->x = lbl_1_rodata_68;
                            lbl_1_data_A0->y = lbl_1_rodata_B8;
                            lbl_1_data_A0->z = lbl_1_rodata_68;
                            Hu3DModelScaleSet(lbl_1_bss_4AA[0], lbl_1_data_A0->x, lbl_1_data_A0->y, lbl_1_data_A0->z);
                            lbl_1_bss_344[0] = (s32) lbl_1_rodata_58[0];
                            lbl_1_bss_33C[0] = (s32) lbl_1_rodata_58[1];
                            lbl_1_bss_30C[0] = lbl_1_bss_33C[0];
                            lbl_1_bss_314[0] = (s32) lbl_1_rodata_58[0];
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            lbl_1_data_34[0] = 1;
                            lbl_1_data_2C[0] = 0;
                        }
                    } else if ((s32) lbl_1_data_4C[0] == 1) {
                        if ((s32) lbl_1_data_68[0] == 0) {
                            lbl_1_data_68[0] = 1;
                            HuAudFXStop((s32) lbl_1_bss_34E[0][2]);
                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                            lbl_1_data_68[0] += 1;
                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                            lbl_1_bss_31C[0][2] = 0;
                            lbl_1_data_68[0] = 0;
                        }
                    } else {
                        lbl_1_bss_31C[0][2] = 0;
                    }
                }
            }
        }
        if ((s32) lbl_1_bss_31C[1][2] == 1) {
            if (((s32) lbl_1_bss_33C[1] < 0x258) && ((s32) lbl_1_bss_31C[0][3] == 1) && ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) && ((s32) lbl_1_bss_33C[1] == (s32) lbl_1_bss_30C[1]) && (240.0f > (f32) (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_33C[1] - 240.0f) - (f32) lbl_1_bss_33C[0])))) {
                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][2] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][2] = 0;
                }
            } else if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_33C[0] < -lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[0][3] == 1)) {
                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][2] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][2] = 0;
                }
            } else if (((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[3]) && (((f32) lbl_1_bss_344[0] > lbl_1_rodata_58[0])) && ((s32) lbl_1_bss_31C[0][1] == 1)) {
                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][2] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][2] = 0;
                }
            } else if (((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_344[0])) < 240.0f) && (((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_33C[0])) <= 240.0f)) && ((s32) lbl_1_bss_33C[1] > (s32) lbl_1_bss_33C[0])) {
                if ((s32) lbl_1_bss_31C[0][1] == 1) {
                    if ((s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[0] - 240.0f) - (f32) lbl_1_bss_344[0])) < (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[1] - 240.0f) - (f32) lbl_1_bss_33C[1]))) {
                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                        lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                        if ((s32) lbl_1_data_4C[1] == 1) {
                            if ((s32) lbl_1_data_68[1] == 0) {
                                lbl_1_data_68[1] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                            } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                lbl_1_data_68[1] += 1;
                            } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                lbl_1_bss_31C[1][2] = 0;
                                lbl_1_data_68[1] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[1][2] = 0;
                        }
                    } else if ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) {
                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                        lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                        if ((s32) lbl_1_data_4C[1] == 1) {
                            if ((s32) lbl_1_data_68[1] == 0) {
                                lbl_1_data_68[1] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                            } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                lbl_1_data_68[1] += 1;
                            } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                lbl_1_bss_31C[1][2] = 0;
                                lbl_1_data_68[1] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[1][2] = 0;
                        }
                    }
                } else if ((s32) lbl_1_bss_31C[0][0] == 1) {
                    if ((s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[0]) - (f32) lbl_1_bss_344[0])) < (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[1] - 240.0f) - (f32) lbl_1_bss_33C[1]))) {
                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                        lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                        if ((s32) lbl_1_data_4C[1] == 1) {
                            if ((s32) lbl_1_data_68[1] == 0) {
                                lbl_1_data_68[1] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                            } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                lbl_1_data_68[1] += 1;
                            } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                lbl_1_bss_31C[1][2] = 0;
                                lbl_1_data_68[1] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[1][2] = 0;
                        }
                    } else if ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) {
                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                        lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                        if ((s32) lbl_1_data_4C[1] == 1) {
                            if ((s32) lbl_1_data_68[1] == 0) {
                                lbl_1_data_68[1] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                            } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                lbl_1_data_68[1] += 1;
                            } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                lbl_1_bss_31C[1][2] = 0;
                                lbl_1_data_68[1] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[1][2] = 0;
                        }
                    }
                } else if (lbl_1_bss_108.x == (f32) lbl_1_bss_344[1]) {
                    if (240.0f >= (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_108.z - (f32) lbl_1_bss_33C[1]))) {
                        if ((s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_30C[1])) <= (s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[1] - 240.0f) - (f32) lbl_1_bss_33C[1]))) {
                            dist = fn_1_2D5EC((f64) (lbl_1_bss_30C[1] - lbl_1_bss_33C[1]));
                            if (fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[1]) - (f32) lbl_1_bss_33C[1])) < dist) {
                                lbl_1_bss_30C[1] += 240.0f;
                            }
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][2] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][2] = 0;
                            }
                        } else {
                            lbl_1_bss_33C[1] -= 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        }
                    }
                }
                if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[1]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[1])) {
                    lbl_1_bss_30C[1] = lbl_1_bss_33C[1];
                }
            } else if (((f32) lbl_1_bss_344[1] > -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[1] <= lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_33C[1] > -lbl_1_rodata_58[0]))) {
                if (((s32) lbl_1_data_34[1] >= 1) && ((s32) lbl_1_data_34[1] <= 0x14)) {
                    lbl_1_data_A0[1] = fn_1_2D3FC(lbl_1_bss_4AA[1], lbl_1_data_A0[1]);
                    lbl_1_data_34[1] += 1;
                } else if ((s32) lbl_1_data_34[1] > 0x14) {
                    lbl_1_bss_34E[1][2] = fn_1_2D138(0x6B0, pos[1]);
                    lbl_1_data_A0[1].x = lbl_1_rodata_80;
                    lbl_1_data_A0[1].y = lbl_1_rodata_80;
                    lbl_1_data_A0[1].z = lbl_1_rodata_80;
                    Hu3DModelScaleSet(lbl_1_bss_4AA[1], lbl_1_data_A0[1].x, lbl_1_data_A0[1].y, lbl_1_data_A0[1].z);
                    lbl_1_data_34[1] = 0;
                } else if ((s32) lbl_1_data_34[1] == 0) {
                    if ((240.0f > (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && ((((f32) lbl_1_bss_33C[1] - 240.0f) == (f32) lbl_1_bss_33C[0]))) {
                        if ((s32) lbl_1_data_4C[1] == 1) {
                            if ((s32) lbl_1_data_68[1] == 0) {
                                lbl_1_data_68[1] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                            } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                lbl_1_data_68[1] += 1;
                            } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                lbl_1_bss_31C[1][2] = 0;
                                lbl_1_data_68[1] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[1][2] = 0;
                        }
                    } else if (((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[1]) && ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) && (lbl_1_rodata_128[0] > fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_33C[0])))) {
                        if ((s32) lbl_1_data_4C[1] == 1) {
                            if ((s32) lbl_1_data_68[1] == 0) {
                                lbl_1_data_68[1] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                            } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                lbl_1_data_68[1] += 1;
                            } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                lbl_1_bss_31C[1][2] = 0;
                                lbl_1_data_68[1] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[1][2] = 0;
                        }
                    } else {
                        lbl_1_bss_33C[1] -= 0x14;
                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        if ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[2]) {
                            lbl_1_data_0[1] = 0;
                        }
                        if ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0]) {
                            lbl_1_bss_168 = 0;
                        }
                    }
                    if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[1]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[1])) {
                        lbl_1_bss_30C[1] = lbl_1_bss_33C[1];
                    }
                }
            } else if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[1] >= -lbl_1_rodata_58[1]))) {
                if (((f32) lbl_1_bss_33C[1] > -lbl_1_rodata_58[0]) && ((lbl_1_rodata_130[0] <= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))))) {
                    lbl_1_bss_33C[1] -= 0x14;
                    Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                    Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                } else if (((f32) lbl_1_bss_33C[1] > -lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && (lbl_1_rodata_138[0] < fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                    lbl_1_bss_33C[1] -= 0x14;
                    Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                    Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                } else if (((f32) lbl_1_bss_33C[1] > -lbl_1_rodata_58[0]) && ((lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1])))) && ((s32) lbl_1_bss_33C[0] > (s32) lbl_1_bss_33C[1]) && (lbl_1_rodata_138[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                    lbl_1_bss_33C[1] -= 0x14;
                    Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                    Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                } else {
                    if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 1)) {
                        if ((s32) lbl_1_data_4C[1] == 1) {
                            if ((s32) lbl_1_data_68[1] == 0) {
                                lbl_1_data_68[1] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                            } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                lbl_1_data_68[1] += 1;
                            } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                lbl_1_bss_31C[1][2] = 0;
                                lbl_1_data_68[1] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[1][2] = 0;
                        }
                    } else {
                        if (((f32) lbl_1_bss_33C[0] <= lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[0] >= -lbl_1_rodata_58[0])) && ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 0)) {
                            lbl_1_data_0[1] = 1;
                            lbl_1_bss_33C[1] -= 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        } else if (((f32) lbl_1_bss_33C[1] < -lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 1)) {
                            lbl_1_bss_33C[1] -= 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        }
                    }
                }
                if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[1]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[1])) {
                    lbl_1_bss_30C[1] = lbl_1_bss_33C[1];
                }
            } else if (((f32) lbl_1_bss_344[1] > -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[1] <= lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_33C[1] <= -lbl_1_rodata_58[0]))) {
                lbl_1_bss_33C[1] = (s32) -lbl_1_rodata_58[0];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][2] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][2] = 0;
                }
            } else {
                if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[1] <= -lbl_1_rodata_58[1]))) {
                    if ((s32) lbl_1_data_2C[1] == 0) {
                        HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                        lbl_1_data_2C[1] = 1;
                        Hu3DMotionTimeSet(lbl_1_bss_380[0], lbl_1_rodata_68);
                        Hu3DModelAttrReset(lbl_1_bss_380[0], 1U);
                        Hu3DMotionTimeSet(lbl_1_bss_380[3], lbl_1_rodata_68);
                        Hu3DModelAttrReset(lbl_1_bss_380[3], 1U);
                        HuAudFXPlay(0x6AF);
                    } else if (((s32) lbl_1_data_2C[1] >= 1) && ((s32) lbl_1_data_2C[1] <= 0x14)) {
                        lbl_1_data_A0[1] = fn_1_2D4F4(lbl_1_bss_4AA[1], lbl_1_data_A0[1]);
                        lbl_1_data_2C[1] += 1;
                    } else if ((s32) lbl_1_data_2C[1] > 0x14) {
                        lbl_1_data_A0[1].x = lbl_1_rodata_68;
                        lbl_1_data_A0[1].y = lbl_1_rodata_B8;
                        lbl_1_data_A0[1].z = lbl_1_rodata_68;
                        Hu3DModelScaleSet(lbl_1_bss_4AA[1], lbl_1_data_A0[1].x, lbl_1_data_A0[1].y, lbl_1_data_A0[1].z);
                        lbl_1_bss_344[1] = (s32) lbl_1_rodata_58[0];
                        lbl_1_bss_33C[1] = (s32) lbl_1_rodata_58[1];
                        lbl_1_bss_30C[1] = lbl_1_bss_33C[1];
                        lbl_1_bss_314[1] = (s32) lbl_1_rodata_58[0];
                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        lbl_1_data_34[1] = 1;
                        lbl_1_data_2C[1] = 0;
                    }
                } else if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[1][2]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][2] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][2] = 0;
                }
            }
        }
        if ((s32) lbl_1_bss_31C[0][3] == 1) {
            if (((s32) lbl_1_bss_33C[0] > -0x258) && ((s32) lbl_1_bss_31C[1][2] == 1) && ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) && ((s32) lbl_1_bss_33C[0] == (s32) lbl_1_bss_30C[0]) && (240.0f > (f32) (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_33C[0]) - (f32) lbl_1_bss_33C[1])))) {
                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                if ((s32) lbl_1_data_4C[0] == 1) {
                    if ((s32) lbl_1_data_68[0] == 0) {
                        lbl_1_data_68[0] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                        lbl_1_data_68[0] += 1;
                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                        lbl_1_bss_31C[0][3] = 0;
                        lbl_1_data_68[0] = 0;
                    }
                } else {
                    lbl_1_bss_31C[0][3] = 0;
                }
            } else {
                if (((f32) lbl_1_bss_344[0] == -lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_344[1] < -lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[1][0] == 1)) {
                    Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                    Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                    lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                    if ((s32) lbl_1_data_4C[0] == 1) {
                        if ((s32) lbl_1_data_68[0] == 0) {
                            lbl_1_data_68[0] = 1;
                            HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                            lbl_1_data_68[0] += 1;
                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                            lbl_1_bss_31C[0][3] = 0;
                            lbl_1_data_68[0] = 0;
                        }
                    } else {
                        lbl_1_bss_31C[0][3] = 0;
                    }
                } else if (((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_33C[1] > lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[1][2] == 1)) {
                    Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                    Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                    lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                    if ((s32) lbl_1_data_4C[0] == 1) {
                        if ((s32) lbl_1_data_68[0] == 0) {
                            lbl_1_data_68[0] = 1;
                            HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                            lbl_1_data_68[0] += 1;
                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                            lbl_1_bss_31C[0][3] = 0;
                            lbl_1_data_68[0] = 0;
                        }
                    } else {
                        lbl_1_bss_31C[0][3] = 0;
                    }
                } else {
                    if (((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_344[0])) < 240.0f) && (((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_33C[0])) <= 240.0f)) && ((s32) lbl_1_bss_33C[0] < (s32) lbl_1_bss_33C[1])) {
                        if ((s32) lbl_1_bss_31C[1][1] == 1) {
                            if ((s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[1] - 240.0f) - (f32) lbl_1_bss_344[1])) < (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[0]) - (f32) lbl_1_bss_33C[0]))) {
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                                if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        lbl_1_data_68[0] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][3] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][3] = 0;
                                }
                            } else if ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) {
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                                if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        lbl_1_data_68[0] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][3] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][3] = 0;
                                }
                            }
                        } else if ((s32) lbl_1_bss_31C[1][0] == 1) {
                            if ((s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[1]) - (f32) lbl_1_bss_344[1])) < (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[0]) - (f32) lbl_1_bss_33C[0]))) {
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                                if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        lbl_1_data_68[0] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][3] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][3] = 0;
                                }
                            } else if ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) {
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                                if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        lbl_1_data_68[0] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][3] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][3] = 0;
                                }
                            }
                        } else {
                            if (lbl_1_bss_114.x == (f32) lbl_1_bss_344[0]) {
                                if (240.0f >= (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_114.z - (f32) lbl_1_bss_33C[0]))) {
                                    if ((s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_30C[0])) <= (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[0]) - (f32) lbl_1_bss_33C[0]))) {
                                        dist = fn_1_2D5EC((f64) (lbl_1_bss_30C[0] - lbl_1_bss_33C[0]));
                                        if (fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[0] - 240.0f) - (f32) lbl_1_bss_33C[0])) < dist) {
                                            lbl_1_bss_30C[0] -= 240.0f;
                                        }
                                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_314[0], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[0]);
                                        lbl_1_bss_33C[0] = lbl_1_bss_30C[0];
                                        if ((s32) lbl_1_data_4C[0] == 1) {
                                            if ((s32) lbl_1_data_68[0] == 0) {
                                                lbl_1_data_68[0] = 1;
                                                HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                                            } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                                lbl_1_data_68[0] += 1;
                                            } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                                lbl_1_bss_31C[0][3] = 0;
                                                lbl_1_data_68[0] = 0;
                                            }
                                        } else {
                                            lbl_1_bss_31C[0][3] = 0;
                                        }
                                    } else {
                                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                        lbl_1_bss_33C[0] += 0x14;
                                    }
                                }
                            }
                        }
                        if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[0]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0])) {
                            lbl_1_bss_30C[0] = lbl_1_bss_33C[0];
                        }
                    } else if (((f32) lbl_1_bss_344[0] < lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[0] >= -lbl_1_rodata_58[0])) && ((f32) lbl_1_bss_33C[0] < lbl_1_rodata_58[0])) {
                        if (((s32) lbl_1_data_34[0] >= 1) && ((s32) lbl_1_data_34[0] <= 0x14)) {
                            lbl_1_data_A0[0] = fn_1_2D3FC(lbl_1_bss_4AA[0], lbl_1_data_A0[0]);
                            lbl_1_data_34[0] += 1;
                        } else if ((s32) lbl_1_data_34[0] > 0x14) {
                            lbl_1_bss_34E[0][3] = fn_1_2D138(0x6B0, pos[0]);
                            lbl_1_data_A0->x = lbl_1_rodata_80;
                            lbl_1_data_A0->y = lbl_1_rodata_80;
                            lbl_1_data_A0->z = lbl_1_rodata_80;
                            Hu3DModelScaleSet(lbl_1_bss_4AA[0], lbl_1_data_A0->x, lbl_1_data_A0->y, lbl_1_data_A0->z);
                            lbl_1_data_34[0] = 0;
                        } else if ((s32) lbl_1_data_34[0] == 0) {
                            if ((240.0f > (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && (((240.0f + (f32) lbl_1_bss_33C[0]) == (f32) lbl_1_bss_33C[1]))) {
                                if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        lbl_1_data_68[0] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][3] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][3] = 0;
                                }
                            } else if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[1]) && ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) && (lbl_1_rodata_128[0] > fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                                if ((s32) lbl_1_data_4C[0] == 1) {
                                    if ((s32) lbl_1_data_68[0] == 0) {
                                        lbl_1_data_68[0] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                                    } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                        lbl_1_data_68[0] += 1;
                                    } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                        lbl_1_bss_31C[0][3] = 0;
                                        lbl_1_data_68[0] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[0][3] = 0;
                                }
                            } else {
                                lbl_1_bss_33C[0] += 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                if ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[2]) {
                                    lbl_1_data_0[1] = 0;
                                }
                                if ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) {
                                    lbl_1_bss_168 = 0;
                                }
                            }
                            if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[0]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0])) {
                                lbl_1_bss_30C[0] = lbl_1_bss_33C[0];
                            }
                        }
                    } else if (((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[0] <= lbl_1_rodata_58[1]))) {
                        if (((f32) lbl_1_bss_33C[0] < lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] <= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1])))) {
                            lbl_1_bss_33C[0] += 0x14;
                            Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                        } else {
                            if (((f32) lbl_1_bss_33C[0] < lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && (lbl_1_rodata_138[0] < fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                                lbl_1_bss_33C[0] += 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            } else if (((f32) lbl_1_bss_33C[0] < lbl_1_rodata_58[0]) && ((lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1])))) && ((s32) lbl_1_bss_33C[0] > (s32) lbl_1_bss_33C[1]) && ((lbl_1_rodata_138[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1]))))) {
                                lbl_1_bss_33C[0] += 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                            } else {
                                if (((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 1)) {
                                    if ((s32) lbl_1_data_4C[0] == 1) {
                                        if ((s32) lbl_1_data_68[0] == 0) {
                                            lbl_1_data_68[0] = 1;
                                            HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                                        } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                            lbl_1_data_68[0] += 1;
                                        } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                            lbl_1_bss_31C[0][3] = 0;
                                            lbl_1_data_68[0] = 0;
                                        }
                                    } else {
                                        lbl_1_bss_31C[0][3] = 0;
                                    }
                                } else {
                                    if (((f32) lbl_1_bss_33C[1] >= -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[1] <= lbl_1_rodata_58[0])) && ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 0)) {
                                        lbl_1_data_0[1] = 1;
                                        lbl_1_bss_33C[0] += 0x14;
                                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                    } else if (((f32) lbl_1_bss_33C[0] > lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 1)) {
                                        lbl_1_bss_33C[0] += 0x14;
                                        Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                        Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                    }
                                }
                            }
                        }
                        if (((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[0] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[0]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[0]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[0] == lbl_1_rodata_58[0])) {
                            lbl_1_bss_30C[0] = lbl_1_bss_33C[0];
                        }
                    } else if (((f32) lbl_1_bss_344[0] < lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[0] >= -lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_33C[0] >= lbl_1_rodata_58[0]))) {
                        lbl_1_bss_33C[0] = (s32) lbl_1_rodata_58[0];
                        if ((s32) lbl_1_data_4C[0] == 1) {
                            if ((s32) lbl_1_data_68[0] == 0) {
                                lbl_1_data_68[0] = 1;
                                HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                            } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                lbl_1_data_68[0] += 1;
                            } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                lbl_1_bss_31C[0][3] = 0;
                                lbl_1_data_68[0] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[0][3] = 0;
                        }
                    } else {
                        if (((f32) lbl_1_bss_344[0] == lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[0] >= lbl_1_rodata_58[1]))) {
                            if ((s32) lbl_1_data_2C[0] == 0) {
                                HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                                lbl_1_data_2C[0] = 1;
                                Hu3DMotionTimeSet(lbl_1_bss_380[3], lbl_1_rodata_68);
                                Hu3DModelAttrReset(lbl_1_bss_380[3], 1U);
                                Hu3DMotionTimeSet(lbl_1_bss_380[0], lbl_1_rodata_68);
                                Hu3DModelAttrReset(lbl_1_bss_380[0], 1U);
                                HuAudFXPlay(0x6AF);
                            } else if (((s32) lbl_1_data_2C[0] >= 1) && ((s32) lbl_1_data_2C[0] <= 0x14)) {
                                lbl_1_data_A0[0] = fn_1_2D4F4(lbl_1_bss_4AA[0], lbl_1_data_A0[0]);
                                lbl_1_data_2C[0] += 1;
                            } else if ((s32) lbl_1_data_2C[0] > 0x14) {
                                lbl_1_data_A0->x = lbl_1_rodata_68;
                                lbl_1_data_A0->y = lbl_1_rodata_B8;
                                lbl_1_data_A0->z = lbl_1_rodata_68;
                                Hu3DModelScaleSet(lbl_1_bss_4AA[0], lbl_1_data_A0->x, lbl_1_data_A0->y, lbl_1_data_A0->z);
                                lbl_1_bss_344[0] = (s32) -lbl_1_rodata_58[0];
                                lbl_1_bss_33C[0] = (s32) -lbl_1_rodata_58[1];
                                lbl_1_bss_30C[0] = lbl_1_bss_33C[0];
                                lbl_1_bss_314[0] = (s32) -lbl_1_rodata_58[0];
                                Hu3DModelPosSet(lbl_1_bss_4AA[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                Hu3DModelPosSet(lbl_1_bss_366[0], (f32) lbl_1_bss_344[0], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[0]);
                                lbl_1_data_34[0] = 1;
                                lbl_1_data_2C[0] = 0;
                            }
                        } else if ((s32) lbl_1_data_4C[0] == 1) {
                            if ((s32) lbl_1_data_68[0] == 0) {
                                HuAudFXStop((s32) lbl_1_bss_34E[0][3]);
                                lbl_1_data_68[0] = 1;
                            } else if (((s32) lbl_1_data_68[0] >= 1) && ((s32) lbl_1_data_68[0] < (s32) lbl_1_bss_2A8[0])) {
                                lbl_1_data_68[0] += 1;
                            } else if ((s32) lbl_1_data_68[0] >= (s32) lbl_1_bss_2A8[0]) {
                                lbl_1_bss_31C[0][3] = 0;
                                lbl_1_data_68[0] = 0;
                            }
                        } else {
                            lbl_1_bss_31C[0][3] = 0;
                        }
                    }
                }
            }
        }
        if ((s32) lbl_1_bss_31C[1][3] == 1) {
            if (((s32) lbl_1_bss_33C[1] > -0x258) && ((s32) lbl_1_bss_31C[0][2] == 1) && ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) && ((s32) lbl_1_bss_33C[1] == (s32) lbl_1_bss_30C[1]) && (240.0f > (f32) (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_33C[1]) - (f32) lbl_1_bss_33C[0])))) {
                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][3] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][3] = 0;
                }
            } else if (((f32) lbl_1_bss_344[1] == -lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_344[0] < -lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[0][0] == 1)) {
                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][3] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][3] = 0;
                }
            } else if (((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0]) && ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[3]) && ((f32) lbl_1_bss_33C[0] > lbl_1_rodata_58[0]) && ((s32) lbl_1_bss_31C[0][2] == 1)) {
                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                if ((s32) lbl_1_data_4C[1] == 1) {
                    if ((s32) lbl_1_data_68[1] == 0) {
                        lbl_1_data_68[1] = 1;
                        HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < 4) && ((s32) lbl_1_bss_2A8[1] != 0)) {
                        lbl_1_data_68[1] += 1;
                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                        lbl_1_bss_31C[1][3] = 0;
                        lbl_1_data_68[1] = 0;
                    }
                } else {
                    lbl_1_bss_31C[1][3] = 0;
                }
            } else {
                if (((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_344[1] - lbl_1_bss_344[0])) < 240.0f) && ((f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_33C[0])) <= 240.0f) && ((s32) lbl_1_bss_33C[1] < (s32) lbl_1_bss_33C[0])) {
                    if ((s32) lbl_1_bss_31C[0][1] == 1) {
                        if ((s32) fn_1_2D5EC((f64) (((f32) lbl_1_bss_314[0] - 240.0f) - (f32) lbl_1_bss_344[0])) < (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[1]) - (f32) lbl_1_bss_33C[1]))) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][3] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][3] = 0;
                            }
                        } else if ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][3] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][3] = 0;
                            }
                        }
                    } else if ((s32) lbl_1_bss_31C[0][0] == 1) {
                        if ((s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_314[0]) - (f32) lbl_1_bss_344[0])) < (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[1]) - (f32) lbl_1_bss_33C[1]))) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][3] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][3] = 0;
                            }
                        } else if ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) {
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                            lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][3] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][3] = 0;
                            }
                        }
                    } else if (lbl_1_bss_108.x == (f32) lbl_1_bss_344[1]) {
                        if (240.0f >= (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_108.z - (f32) lbl_1_bss_33C[1]))) {
                            if ((s32) fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_30C[1])) <= (s32) fn_1_2D5EC((f64) ((240.0f + (f32) lbl_1_bss_30C[1]) - (f32) lbl_1_bss_33C[1]))) {
                                dist = fn_1_2D5EC((f64) (lbl_1_bss_30C[1] - lbl_1_bss_33C[1]));
                                if (fn_1_2D5EC((f64) (((f32) lbl_1_bss_30C[1] - 240.0f) - (f32) lbl_1_bss_33C[1])) < dist) {
                                    lbl_1_bss_30C[1] -= 240.0f;
                                }
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_314[1], lbl_1_rodata_B4, (f32) lbl_1_bss_30C[1]);
                                lbl_1_bss_33C[1] = lbl_1_bss_30C[1];
                                if ((s32) lbl_1_data_4C[1] == 1) {
                                    if ((s32) lbl_1_data_68[1] == 0) {
                                        lbl_1_data_68[1] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                        lbl_1_data_68[1] += 1;
                                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                        lbl_1_bss_31C[1][3] = 0;
                                        lbl_1_data_68[1] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[1][3] = 0;
                                }
                            } else {
                                lbl_1_bss_33C[1] += 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            }
                        }
                    }
                    if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[1]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0])) {
                        lbl_1_bss_30C[1] = lbl_1_bss_33C[1];
                    }
                } else if (((f32) lbl_1_bss_344[1] < lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[1] >= -lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_33C[1] < lbl_1_rodata_58[0]))) {
                    if (((s32) lbl_1_data_34[1] >= 1) && ((s32) lbl_1_data_34[1] <= 0x14)) {
                        lbl_1_data_A0[1] = fn_1_2D3FC(lbl_1_bss_4AA[1], lbl_1_data_A0[1]);
                        lbl_1_data_34[1] += 1;
                    } else if ((s32) lbl_1_data_34[1] > 0x14) {
                        lbl_1_bss_34E[1][3] = fn_1_2D138(0x6B0, pos[1]);
                        lbl_1_data_A0[1].x = lbl_1_rodata_80;
                        lbl_1_data_A0[1].y = lbl_1_rodata_80;
                        lbl_1_data_A0[1].z = lbl_1_rodata_80;
                        Hu3DModelScaleSet(lbl_1_bss_4AA[1], lbl_1_data_A0[1].x, lbl_1_data_A0[1].y, lbl_1_data_A0[1].z);
                        lbl_1_data_34[1] = 0;
                    } else if ((s32) lbl_1_data_34[1] == 0) {
                        if ((240.0f > (f32) (s32) fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && (((240.0f + (f32) lbl_1_bss_33C[1]) == (f32) lbl_1_bss_33C[0]))) {
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][3] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][3] = 0;
                            }
                        } else {
                            if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[1]) && ((s32) lbl_1_bss_344[0] == (s32) lbl_1_bss_344[1]) && (lbl_1_rodata_128[0] > fn_1_2D5EC((f64) (lbl_1_bss_33C[1] - lbl_1_bss_33C[0])))) {
                                if ((s32) lbl_1_data_4C[1] == 1) {
                                    if ((s32) lbl_1_data_68[1] == 0) {
                                        lbl_1_data_68[1] = 1;
                                        HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                                    } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                        lbl_1_data_68[1] += 1;
                                    } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                        lbl_1_bss_31C[1][3] = 0;
                                        lbl_1_data_68[1] = 0;
                                    }
                                } else {
                                    lbl_1_bss_31C[1][3] = 0;
                                }
                            } else {
                                lbl_1_bss_33C[1] += 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                if ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[2]) {
                                    lbl_1_data_0[1] = 0;
                                }
                                if ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) {
                                    lbl_1_bss_168 = 0;
                                }
                            }
                        }
                        if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[1]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0])) {
                            lbl_1_bss_30C[1] = lbl_1_bss_33C[1];
                        }
                    }
                } else if (((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[1] <= lbl_1_rodata_58[1]))) {
                    if (((f32) lbl_1_bss_33C[1] < lbl_1_rodata_58[0]) && ((lbl_1_rodata_130[0] <= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))))) {
                        lbl_1_bss_33C[1] += 0x14;
                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                    } else if (((f32) lbl_1_bss_33C[1] < lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && (lbl_1_rodata_138[0] < fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                        lbl_1_bss_33C[1] += 0x14;
                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                    } else if (((f32) lbl_1_bss_33C[1] < lbl_1_rodata_58[0]) && (lbl_1_rodata_130[0] >= fn_1_2D5EC((f64) (lbl_1_bss_344[0] - lbl_1_bss_344[1]))) && ((s32) lbl_1_bss_33C[1] > (s32) lbl_1_bss_33C[0]) && (lbl_1_rodata_138[0] >= fn_1_2D5EC((f64) (lbl_1_bss_33C[0] - lbl_1_bss_33C[1])))) {
                        lbl_1_bss_33C[1] += 0x14;
                        Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                        Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                    } else {
                        if (((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 1)) {
                            if ((s32) lbl_1_data_4C[1] == 1) {
                                if ((s32) lbl_1_data_68[1] == 0) {
                                    lbl_1_data_68[1] = 1;
                                    HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                                } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                                    lbl_1_data_68[1] += 1;
                                } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                                    lbl_1_bss_31C[1][3] = 0;
                                    lbl_1_data_68[1] = 0;
                                }
                            } else {
                                lbl_1_bss_31C[1][3] = 0;
                            }
                        } else {
                            if (((f32) lbl_1_bss_33C[0] >= -lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[0] <= lbl_1_rodata_58[0])) && ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 0)) {
                                lbl_1_data_0[1] = 1;
                                lbl_1_bss_33C[1] += 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            } else if (((f32) lbl_1_bss_33C[1] > lbl_1_rodata_58[0]) && (lbl_1_data_0[1] == 1)) {
                                lbl_1_bss_33C[1] += 0x14;
                                Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                                Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            }
                        }
                    }
                    if (((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[1]) || ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[0]) || ((f32) lbl_1_bss_33C[1] == -lbl_1_rodata_58[3]) || (lbl_1_rodata_B0 == (f32) lbl_1_bss_33C[1]) || (lbl_1_rodata_A8 == (f32) lbl_1_bss_33C[1]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[3]) || ((f32) lbl_1_bss_33C[1] == lbl_1_rodata_58[0])) {
                        lbl_1_bss_30C[1] = lbl_1_bss_33C[1];
                    }
                } else if (((f32) lbl_1_bss_344[1] < lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_344[1] >= -lbl_1_rodata_58[0])) && (((f32) lbl_1_bss_33C[1] >= lbl_1_rodata_58[0]))) {
                    lbl_1_bss_33C[1] = (s32) lbl_1_rodata_58[0];
                    if ((s32) lbl_1_data_4C[1] == 1) {
                        if ((s32) lbl_1_data_68[1] == 0) {
                            lbl_1_data_68[1] = 1;
                            HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                        } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                            lbl_1_data_68[1] += 1;
                        } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                            lbl_1_bss_31C[1][3] = 0;
                            lbl_1_data_68[1] = 0;
                        }
                    } else {
                        lbl_1_bss_31C[1][3] = 0;
                    }
                } else {
                    if (((f32) lbl_1_bss_344[1] == lbl_1_rodata_58[0]) && (((f32) lbl_1_bss_33C[1] >= lbl_1_rodata_58[1]))) {
                        if ((s32) lbl_1_data_2C[1] == 0) {
                            HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                            lbl_1_data_2C[1] = 1;
                            Hu3DMotionTimeSet(lbl_1_bss_380[3], lbl_1_rodata_68);
                            Hu3DModelAttrReset(lbl_1_bss_380[3], 1U);
                            Hu3DMotionTimeSet(lbl_1_bss_380[0], lbl_1_rodata_68);
                            Hu3DModelAttrReset(lbl_1_bss_380[0], 1U);
                            HuAudFXPlay(0x6AF);
                        } else if (((s32) lbl_1_data_2C[1] >= 1) && ((s32) lbl_1_data_2C[1] <= 0x14)) {
                            lbl_1_data_A0[1] = fn_1_2D4F4(lbl_1_bss_4AA[1], lbl_1_data_A0[1]);
                            lbl_1_data_2C[1] += 1;
                        } else if ((s32) lbl_1_data_2C[1] > 0x14) {
                            lbl_1_data_A0[1].x = lbl_1_rodata_68;
                            lbl_1_data_A0[1].y = lbl_1_rodata_B8;
                            lbl_1_data_A0[1].z = lbl_1_rodata_68;
                            Hu3DModelScaleSet(lbl_1_bss_4AA[1], lbl_1_data_A0[1].x, lbl_1_data_A0[1].y, lbl_1_data_A0[1].z);
                            lbl_1_bss_344[1] = (s32) -lbl_1_rodata_58[0];
                            lbl_1_bss_33C[1] = (s32) -lbl_1_rodata_58[1];
                            lbl_1_bss_30C[1] = lbl_1_bss_33C[1];
                            lbl_1_bss_314[1] = (s32) -lbl_1_rodata_58[0];
                            Hu3DModelPosSet(lbl_1_bss_4AA[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            Hu3DModelPosSet(lbl_1_bss_366[1], (f32) lbl_1_bss_344[1], lbl_1_rodata_B4, (f32) lbl_1_bss_33C[1]);
                            lbl_1_data_34[1] = 1;
                            lbl_1_data_2C[1] = 0;
                        }
                    } else if ((s32) lbl_1_data_4C[1] == 1) {
                        if ((s32) lbl_1_data_68[1] == 0) {
                            lbl_1_data_68[1] = 1;
                            HuAudFXStop((s32) lbl_1_bss_34E[1][3]);
                        } else if (((s32) lbl_1_data_68[1] >= 1) && ((s32) lbl_1_data_68[1] < (s32) lbl_1_bss_2A8[1])) {
                            lbl_1_data_68[1] += 1;
                        } else if ((s32) lbl_1_data_68[1] >= (s32) lbl_1_bss_2A8[1]) {
                            lbl_1_bss_31C[1][3] = 0;
                            lbl_1_data_68[1] = 0;
                        }
                    } else {
                        lbl_1_bss_31C[1][3] = 0;
                    }
                }
            }
        }
    }
    for (i = 0; i < 0x24; i++) {
        Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
        if ((lbl_1_bss_FC.x == lbl_1_bss_108.x) && (lbl_1_bss_FC.z == lbl_1_bss_108.z)) {
            Hu3DModelAttrSet(lbl_1_bss_3D0[0][i], 1U);
            Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1U);
            Hu3DModelPosSet(lbl_1_bss_3D0[1][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
            Hu3DModelAttrReset(lbl_1_bss_3D0[1][i], 1U);
            if ((s32) lbl_1_bss_16C[0] != i) {
                Hu3DMotionTimeSet(lbl_1_bss_388[i], lbl_1_rodata_68);
                Hu3DModelAttrReset(lbl_1_bss_388[i], 1U);
                lbl_1_bss_16C[0] = i;
            }
        }
        if ((lbl_1_bss_FC.x == lbl_1_bss_114.x) && (lbl_1_bss_FC.z == lbl_1_bss_114.z)) {
            Hu3DModelAttrSet(lbl_1_bss_3D0[0][i], 1U);
            Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1U);
            Hu3DModelPosSet(lbl_1_bss_3D0[2][i], lbl_1_bss_FC.x, lbl_1_rodata_68, lbl_1_bss_FC.z);
            Hu3DModelAttrReset(lbl_1_bss_3D0[2][i], 1U);
            if ((s32) lbl_1_bss_16C[1] != i) {
                Hu3DMotionTimeSet(lbl_1_bss_388[i], lbl_1_rodata_68);
                Hu3DModelAttrReset(lbl_1_bss_388[i], 1U);
                lbl_1_bss_16C[1] = i;
            }
        }
    }
}

void fn_1_26FA4(s16 mode, s16 frame)
{
    s32 i;

    if (frame == 0) {
        HuAudFXAllStop();
    }
    for (i = 0; i < 2; i++) {
        if (lbl_1_data_2C[i] > 0 && lbl_1_data_A0[i].x > lbl_1_rodata_140[0]) {
            lbl_1_data_A0[i] = fn_1_2D4F4(lbl_1_bss_4AA[i], lbl_1_data_A0[i]);
        } else if (lbl_1_data_2C[i] > 0 && lbl_1_data_A0[i].x < lbl_1_rodata_140[0]) {
            if (lbl_1_bss_344[i] < -600) {
                lbl_1_data_A0[i].x = lbl_1_rodata_68;
                lbl_1_data_A0[i].y = lbl_1_rodata_B8;
                lbl_1_data_A0[i].z = lbl_1_rodata_68;
                lbl_1_bss_344[i] = lbl_1_rodata_58[1];
                lbl_1_bss_33C[i] = -lbl_1_rodata_58[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_data_34[i] = 1;
                lbl_1_data_2C[i] = 0;
            } else if (lbl_1_bss_344[i] > 600) {
                lbl_1_data_A0[i].x = lbl_1_rodata_68;
                lbl_1_data_A0[i].y = lbl_1_rodata_B8;
                lbl_1_data_A0[i].z = lbl_1_rodata_68;
                lbl_1_bss_344[i] = -lbl_1_rodata_58[1];
                lbl_1_bss_33C[i] = lbl_1_rodata_58[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_data_34[i] = 1;
                lbl_1_data_2C[i] = 0;
            } else if (lbl_1_bss_33C[i] > 600) {
                lbl_1_data_A0[i].x = lbl_1_rodata_68;
                lbl_1_data_A0[i].y = lbl_1_rodata_B8;
                lbl_1_data_A0[i].z = lbl_1_rodata_68;
                lbl_1_bss_33C[i] = -lbl_1_rodata_58[1];
                lbl_1_bss_344[i] = -lbl_1_rodata_58[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_data_34[i] = 1;
                lbl_1_data_2C[i] = 0;
            } else if (lbl_1_bss_33C[i] < -600) {
                lbl_1_bss_33C[i] = lbl_1_rodata_58[1];
                lbl_1_bss_344[i] = lbl_1_rodata_58[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_data_34[i] = 1;
                lbl_1_data_2C[i] = 0;
            }
        }
        if (lbl_1_data_34[i] > 0 && lbl_1_data_A0[i].x <= lbl_1_rodata_148[0]) {
            lbl_1_data_A0[i] = fn_1_2D3FC(lbl_1_bss_4AA[i], lbl_1_data_A0[i]);
        }
    }
    if (lbl_1_data_74 != -1 && (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10)) {
        HuAudSStreamFadeOut(lbl_1_data_74, 1000);
        lbl_1_data_74 = -1;
    }
}
#pragma dont_inline reset

#define DEG2RAD(a) (lbl_1_rodata_1D0[0] * (a) / lbl_1_rodata_1D8[0])

/* Debug camera: pad 0 moves Center/CZoom/CRot, prints the camera vectors, then rebuilds the camera from Center/CRot/CZoom with the up vector rolled by CRot.z. */
void fn_1_2C644(void)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec eye;
    Vec ctr;
    Vec res;
    Vec upBase;
    Vec dir;
    f32 rz;
    f32 rx;
    f32 ry;
    s32 i;

    for (i = 0; i < 2; i++) {
        Center.x += lbl_1_rodata_1B8[0] * (((HuPadBtn[0] & PAD_BUTTON_RIGHT) != 0) - ((HuPadBtn[0] & PAD_BUTTON_LEFT) != 0));
        Center.y += lbl_1_rodata_1B8[0] * (((HuPadBtn[0] & PAD_BUTTON_UP) != 0) - ((HuPadBtn[0] & PAD_BUTTON_DOWN) != 0));
        CZoom += lbl_1_rodata_1B8[0] * (((HuPadBtn[0] & PAD_BUTTON_X) != 0) - ((HuPadBtn[0] & PAD_BUTTON_Y) != 0));
        CRot.y += HuPadSubStkX[0] * lbl_1_rodata_1C0[0];
        CRot.x += HuPadSubStkY[0] / lbl_1_rodata_1C8[0];
    }
    fontcolor = 15;
    Hu3DCameraPosGet(1, &camPos, &camUp, &camTarget);
    print8(64, 392, lbl_1_rodata_B8, lbl_1_data_26F, camPos.x, camPos.y, camPos.z);
    print8(64, 408, lbl_1_rodata_B8, lbl_1_data_26F, camUp.x, camUp.y, camUp.z);
    print8(64, 424, lbl_1_rodata_B8, lbl_1_data_26F, camTarget.x, camTarget.y, camTarget.z);
    rx = CRot.x;
    ry = CRot.y;
    rz = CRot.z;
    eye.x = Center.x + CZoom * (sin(DEG2RAD(ry)) * cos(DEG2RAD(rx)));
    eye.y = Center.y + CZoom * -sin(DEG2RAD(rx));
    eye.z = Center.z + CZoom * (cos(DEG2RAD(ry)) * cos(DEG2RAD(rx)));
    ctr.x = Center.x;
    ctr.y = Center.y;
    ctr.z = Center.z;
    upBase.x = sin(DEG2RAD(ry)) * sin(DEG2RAD(rx));
    upBase.y = cos(DEG2RAD(rx));
    upBase.z = cos(DEG2RAD(ry)) * sin(DEG2RAD(rx));
    PSVECSubtract(&eye, &ctr, &dir);
    if (lbl_1_rodata_140[0] == dir.x && lbl_1_rodata_140[0] == dir.y && lbl_1_rodata_140[0] == dir.z) {
        dir.z = lbl_1_rodata_80;
    }
    PSVECNormalize(&dir, &dir);
    res.x = upBase.x * (dir.x * dir.x + (lbl_1_rodata_80 - dir.x * dir.x) * cos(DEG2RAD(rz)))
        + upBase.y * (dir.x * dir.y * (lbl_1_rodata_148[0] - cos(DEG2RAD(rz))) - dir.z * sin(DEG2RAD(rz)))
        + upBase.z * (dir.x * dir.z * (lbl_1_rodata_148[0] - cos(DEG2RAD(rz))) + dir.y * sin(DEG2RAD(rz)));
    res.y = upBase.y * (dir.y * dir.y + (lbl_1_rodata_80 - dir.y * dir.y) * cos(DEG2RAD(rz)))
        + upBase.x * (dir.x * dir.y * (lbl_1_rodata_148[0] - cos(DEG2RAD(rz))) + dir.z * sin(DEG2RAD(rz)))
        + upBase.z * (dir.y * dir.z * (lbl_1_rodata_148[0] - cos(DEG2RAD(rz))) - dir.x * sin(DEG2RAD(rz)));
    res.z = upBase.z * (dir.z * dir.z + (lbl_1_rodata_80 - dir.z * dir.z) * cos(DEG2RAD(rz)))
        + (upBase.x * (dir.x * dir.z * (lbl_1_rodata_148[0] - cos(DEG2RAD(rz))) - dir.y * sin(DEG2RAD(rz)))
        + upBase.y * (dir.y * dir.z * (lbl_1_rodata_148[0] - cos(DEG2RAD(rz))) + dir.x * sin(DEG2RAD(rz))));
    PSVECNormalize(&res, &res);
    Hu3DCameraPosSet(1, eye.x, eye.y, eye.z, res.x, res.y, res.z, ctr.x, ctr.y, ctr.z);
}

#pragma dont_inline on
/* Moves team model i one row step when its side's input flag is set (lbl_1_bss_14: x axis, lbl_1_bss_18: z axis); at the field edge it shrinks the model, wraps it to the opposite edge and resets the step state. */
void fn_1_2AA18(s32 i)
{
    if (lbl_1_data_2C[i] == 0 && lbl_1_bss_14 == 1) {
        if (lbl_1_bss_344[i] < lbl_1_rodata_110[0] && lbl_1_bss_168 != 2) {
            if (lbl_1_bss_344[i] >= lbl_1_rodata_190[0]) {
                lbl_1_bss_344[i] -= lbl_1_rodata_198[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_bss_120[i] = lbl_1_rodata_F8;
                lbl_1_data_54[i] = 1;
                lbl_1_bss_168 = 1;
            } else {
                lbl_1_data_2C[i] = 1;
            }
        } else if (lbl_1_bss_344[i] > lbl_1_rodata_118[0] && lbl_1_bss_168 != 1) {
            if (lbl_1_bss_344[i] <= lbl_1_rodata_1A0[0]) {
                lbl_1_bss_344[i] += lbl_1_rodata_198[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_bss_120[i] = lbl_1_rodata_E8;
                lbl_1_data_54[i] = 1;
                lbl_1_bss_168 = 2;
            } else {
                lbl_1_data_2C[i] = 1;
            }
        }
    } else if (lbl_1_data_2C[i] == 0 && lbl_1_bss_18 == 1) {
        if (lbl_1_bss_33C[i] < lbl_1_rodata_110[0] && lbl_1_bss_168 != 4) {
            if (lbl_1_bss_33C[i] >= lbl_1_rodata_190[0]) {
                lbl_1_bss_33C[i] -= lbl_1_rodata_198[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_bss_120[i] = lbl_1_rodata_FC;
                lbl_1_data_54[i] = 1;
                lbl_1_bss_168 = 3;
            } else {
                lbl_1_data_2C[i] = 1;
            }
        } else if (lbl_1_bss_33C[i] > lbl_1_rodata_118[0] && lbl_1_bss_168 != 3) {
            if (lbl_1_bss_33C[i] <= lbl_1_rodata_1A0[0]) {
                lbl_1_bss_33C[i] += lbl_1_rodata_198[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_bss_120[i] = lbl_1_rodata_68;
                lbl_1_data_54[i] = 1;
                lbl_1_bss_168 = 4;
            } else {
                lbl_1_data_2C[i] = 1;
            }
        }
    }
    if (lbl_1_data_2C[i] == 1) {
        lbl_1_data_2C[i] = 2;
        if (lbl_1_bss_14 == 1) {
            Hu3DMotionTimeSet(lbl_1_bss_380[1], lbl_1_rodata_68);
            Hu3DModelAttrReset(lbl_1_bss_380[1], 1);
            Hu3DMotionTimeSet(lbl_1_bss_380[2], lbl_1_rodata_68);
            Hu3DModelAttrReset(lbl_1_bss_380[2], 1);
            HuAudFXPlay(0x6AF);
        } else if (lbl_1_bss_18 == 1) {
            Hu3DMotionTimeSet(lbl_1_bss_380[0], lbl_1_rodata_68);
            Hu3DModelAttrReset(lbl_1_bss_380[0], 1);
            Hu3DMotionTimeSet(lbl_1_bss_380[3], lbl_1_rodata_68);
            Hu3DModelAttrReset(lbl_1_bss_380[3], 1);
            HuAudFXPlay(0x6AF);
        }
    } else if (lbl_1_data_2C[i] >= 2 && lbl_1_data_2C[i] <= 21) {
        lbl_1_data_A0[i] = fn_1_2D4F4(lbl_1_bss_4AA[i], lbl_1_data_A0[i]);
        lbl_1_data_2C[i]++;
    } else if (lbl_1_data_2C[i] > 21) {
        if (lbl_1_bss_344[i] > lbl_1_rodata_58[0]) {
            lbl_1_bss_344[i] = -lbl_1_rodata_58[1];
            lbl_1_bss_33C[i] = lbl_1_rodata_58[0];
            lbl_1_bss_314[i] = lbl_1_bss_344[i];
            lbl_1_bss_30C[i] = lbl_1_rodata_58[0];
            lbl_1_bss_31C[i][0] = 1;
            lbl_1_bss_31C[i][1] = 0;
            lbl_1_bss_31C[i][2] = 0;
            lbl_1_bss_31C[i][3] = 0;
        } else if (lbl_1_bss_344[i] < -lbl_1_rodata_58[0]) {
            lbl_1_bss_344[i] = lbl_1_rodata_58[1];
            lbl_1_bss_33C[i] = -lbl_1_rodata_58[0];
            lbl_1_bss_314[i] = lbl_1_bss_344[i];
            lbl_1_bss_30C[i] = -lbl_1_rodata_58[0];
            lbl_1_bss_31C[i][0] = 0;
            lbl_1_bss_31C[i][1] = 1;
            lbl_1_bss_31C[i][2] = 0;
            lbl_1_bss_31C[i][3] = 0;
        } else if (lbl_1_bss_33C[i] > lbl_1_rodata_58[0]) {
            lbl_1_bss_33C[i] = -lbl_1_rodata_58[1];
            lbl_1_bss_344[i] = -lbl_1_rodata_58[0];
            lbl_1_bss_30C[i] = lbl_1_bss_33C[i];
            lbl_1_bss_314[i] = -lbl_1_rodata_58[0];
            lbl_1_bss_31C[i][0] = 0;
            lbl_1_bss_31C[i][1] = 0;
            lbl_1_bss_31C[i][2] = 0;
            lbl_1_bss_31C[i][3] = 1;
        } else if (lbl_1_bss_33C[i] < -lbl_1_rodata_58[0]) {
            lbl_1_bss_33C[i] = lbl_1_rodata_58[1];
            lbl_1_bss_344[i] = lbl_1_rodata_58[0];
            lbl_1_bss_30C[i] = lbl_1_bss_33C[i];
            lbl_1_bss_314[i] = lbl_1_rodata_58[0];
            lbl_1_bss_31C[i][0] = 0;
            lbl_1_bss_31C[i][1] = 0;
            lbl_1_bss_31C[i][2] = 1;
            lbl_1_bss_31C[i][3] = 0;
        }
        Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
        Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
        lbl_1_data_34[i] = 1;
        lbl_1_data_2C[i] = 0;
        lbl_1_data_0[i] = 0;
        lbl_1_bss_14 = 0;
        lbl_1_bss_18 = 0;
        lbl_1_bss_90[i].x = lbl_1_rodata_68;
        lbl_1_bss_90[i].y = lbl_1_rodata_68;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* MgSeq init callback: shadow and camera setup, picks one player per team, loads the team characters, the 6x6 floor tiles, team models and markers, and the 16 linked decoration models. */
void fn_1_184(s16 mode, s16 frame)
{
    s32 i;
    HU3D_MODELID mdl;
    s32 j;
    s32 found1 = 0;
    s32 found0 = 0;
    HU3D_MOTIONID mot;
    HU3D_MODELID base;
    M759HookNames hook = lbl_1_rodata_74;
    Vec shadowPos;
    Vec shadowUp;
    Vec shadowTarget;
    Mtx mtx;

    shadowPos.x = lbl_1_rodata_68;
    shadowPos.y = lbl_1_rodata_7C;
    shadowPos.z = lbl_1_rodata_68;
    shadowUp.x = lbl_1_rodata_68;
    shadowUp.y = lbl_1_rodata_80;
    shadowUp.z = lbl_1_rodata_68;
    shadowTarget.x = lbl_1_rodata_68;
    shadowTarget.y = lbl_1_rodata_68;
    shadowTarget.z = lbl_1_rodata_84;
    Hu3DShadowCreate(lbl_1_rodata_88, lbl_1_rodata_8C, lbl_1_rodata_90);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    for (i = 0; i < 2; i++) {
        lbl_1_bss_344[i] = lbl_1_rodata_40[i].x;
        lbl_1_bss_33C[i] = lbl_1_rodata_40[i].z;
        lbl_1_bss_314[i] = lbl_1_rodata_40[i].x;
        lbl_1_bss_30C[i] = lbl_1_rodata_40[i].z;
    }
    for (j = 0; j < 4; j++) {
        if (GwPlayerConf[j].grp == 0 && found0 == 0) {
            lbl_1_bss_35E[0] = GwPlayerConf[j].padNo;
            lbl_1_bss_362[0] = GwPlayerConf[j].charNo;
            lbl_1_bss_174[0] = j;
            found0 = 1;
        } else if (GwPlayerConf[j].grp == 1 && found1 == 0) {
            lbl_1_bss_35E[1] = GwPlayerConf[j].padNo;
            lbl_1_bss_362[1] = GwPlayerConf[j].charNo;
            lbl_1_bss_174[1] = j;
            found1 = 1;
        }
    }
    for (i = 0; i < 2; i++) {
        lbl_1_bss_4C2[i] = CharModelMotListCreate(lbl_1_bss_362[i], 4, lbl_1_data_24C, lbl_1_bss_4AE[i]);
        CharMotionSet(lbl_1_bss_362[i], lbl_1_bss_4AE[i][0]);
        Hu3DModelAttrSet(lbl_1_bss_4C2[i], 0x40000001);
    }
    lbl_1_bss_4A8 = Hu3DModelCreate(HuDataSelHeapReadNum(0x890000, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(lbl_1_bss_4A8, 2);
    Hu3DModelAttrSet(lbl_1_bss_4A8, 0x40000001);
    Hu3DModelShadowMapSet(lbl_1_bss_4A8);
    Hu3DModelCameraInfoSet(lbl_1_bss_4A8, 1);
    Hu3DCameraPosGet(1, &lbl_1_bss_F0, &lbl_1_bss_E4, &lbl_1_bss_D8);
    Hu3DCameraPerspectiveGet(1, &lbl_1_bss_74, &lbl_1_bss_70, &lbl_1_bss_6C);
    Hu3DCameraPerspectiveSet(1, lbl_1_bss_74, lbl_1_bss_70, lbl_1_bss_6C, lbl_1_rodata_94);
    Hu3DCameraViewportSet(1, lbl_1_rodata_68, lbl_1_rodata_68, lbl_1_rodata_98, lbl_1_rodata_9C, lbl_1_rodata_68, lbl_1_rodata_80);
    Hu3DCameraPosSetV(1, &lbl_1_bss_F0, &lbl_1_bss_E4, &lbl_1_bss_D8);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    for (i = 0; i < 36; i++) {
        lbl_1_bss_0 = lbl_1_rodata_A0 + lbl_1_rodata_A4 * (i % 6);
        lbl_1_bss_2 = lbl_1_rodata_A0 + lbl_1_rodata_A4 * (i / 6);
        lbl_1_bss_3D0[0][i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890001, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelPosSet(lbl_1_bss_3D0[0][i], lbl_1_bss_0, lbl_1_rodata_68, lbl_1_bss_2);
        Hu3DModelShadowMapSet(lbl_1_bss_3D0[0][i]);
        lbl_1_bss_3D0[1][i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890002, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
        Hu3DModelShadowMapSet(lbl_1_bss_3D0[1][i]);
        lbl_1_bss_3D0[2][i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890003, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
        Hu3DModelShadowMapSet(lbl_1_bss_3D0[2][i]);
        lbl_1_bss_388[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890009, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelPosSet(lbl_1_bss_388[i], lbl_1_bss_0, lbl_1_rodata_68, lbl_1_bss_2);
        Hu3DModelAttrSet(lbl_1_bss_388[i], 1);
    }
    lbl_1_bss_4AA[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890004, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(lbl_1_bss_4AA[0], 0x40000001);
    Hu3DModelAttrSet(lbl_1_bss_4AA[0], 1);
    Hu3DModelShadowSet(lbl_1_bss_4AA[0]);
    lbl_1_bss_4AA[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890005, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(lbl_1_bss_4AA[1], 0x40000001);
    Hu3DModelAttrSet(lbl_1_bss_4AA[1], 1);
    Hu3DModelShadowSet(lbl_1_bss_4AA[1]);
    lbl_1_bss_366[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890006, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(lbl_1_bss_366[0], 3);
    Hu3DModelAttrSet(lbl_1_bss_366[0], 0x40000001);
    Hu3DModelAttrSet(lbl_1_bss_366[0], 1);
    lbl_1_bss_366[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890006, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(lbl_1_bss_366[1], 3);
    Hu3DModelAttrSet(lbl_1_bss_366[1], 0x40000001);
    Hu3DModelAttrSet(lbl_1_bss_366[1], 1);
    i = 0;
    lbl_1_bss_380[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890007, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSetV(lbl_1_bss_380[0], (HuVecF *)&lbl_1_rodata_10[i]);
    Hu3DModelLayerSet(lbl_1_bss_380[0], 4);
    Hu3DModelAttrSet(lbl_1_bss_380[0], 1);
    i++;
    lbl_1_bss_380[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890007, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSetV(lbl_1_bss_380[1], (HuVecF *)&lbl_1_rodata_10[i]);
    Hu3DModelLayerSet(lbl_1_bss_380[1], 4);
    Hu3DModelAttrSet(lbl_1_bss_380[1], 1);
    i++;
    lbl_1_bss_380[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890007, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSetV(lbl_1_bss_380[2], (HuVecF *)&lbl_1_rodata_10[i]);
    Hu3DModelLayerSet(lbl_1_bss_380[2], 4);
    Hu3DModelAttrSet(lbl_1_bss_380[2], 1);
    i++;
    lbl_1_bss_380[3] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890007, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSetV(lbl_1_bss_380[3], (HuVecF *)&lbl_1_rodata_10[i]);
    Hu3DModelLayerSet(lbl_1_bss_380[3], 4);
    Hu3DModelAttrSet(lbl_1_bss_380[3], 1);
    i = 0;
    lbl_1_bss_370[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890008, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSetV(lbl_1_bss_370[0], (HuVecF *)&lbl_1_rodata_10[i]);
    Hu3DModelScaleSetV(lbl_1_bss_370[0], &lbl_1_data_B8);
    Hu3DModelLayerSet(lbl_1_bss_370[0], 4);
    Hu3DModelAttrSet(lbl_1_bss_370[0], 1);
    i++;
    lbl_1_bss_370[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890008, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSetV(lbl_1_bss_370[1], (HuVecF *)&lbl_1_rodata_10[i]);
    Hu3DModelScaleSetV(lbl_1_bss_370[1], &lbl_1_data_B8);
    Hu3DModelLayerSet(lbl_1_bss_370[1], 4);
    Hu3DModelAttrSet(lbl_1_bss_370[1], 1);
    i++;
    lbl_1_bss_370[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890008, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSetV(lbl_1_bss_370[2], (HuVecF *)&lbl_1_rodata_10[i]);
    Hu3DModelScaleSetV(lbl_1_bss_370[2], &lbl_1_data_B8);
    Hu3DModelLayerSet(lbl_1_bss_370[2], 4);
    Hu3DModelAttrSet(lbl_1_bss_370[2], 1);
    i++;
    lbl_1_bss_370[3] = Hu3DModelCreate(HuDataSelHeapReadNum(0x890008, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSetV(lbl_1_bss_370[3], (HuVecF *)&lbl_1_rodata_10[i]);
    Hu3DModelScaleSetV(lbl_1_bss_370[3], &lbl_1_data_B8);
    Hu3DModelLayerSet(lbl_1_bss_370[3], 4);
    Hu3DModelAttrSet(lbl_1_bss_370[3], 1);
    lbl_1_bss_36A[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x89000B, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSet(lbl_1_bss_36A[0], lbl_1_rodata_A0, lbl_1_rodata_68, lbl_1_rodata_A8);
    Hu3DModelLayerSet(lbl_1_bss_36A[0], 4);
    Hu3DModelAttrSet(lbl_1_bss_36A[0], 1);
    lbl_1_bss_36A[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x89000B, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSet(lbl_1_bss_36A[1], lbl_1_rodata_AC, lbl_1_rodata_68, lbl_1_rodata_B0);
    Hu3DModelLayerSet(lbl_1_bss_36A[1], 4);
    Hu3DModelAttrSet(lbl_1_bss_36A[1], 1);
    for (i = 0; i < 2; i++) {
        Hu3DModelHookSet(lbl_1_bss_4AA[i], hook.name[i], lbl_1_bss_4C2[i]);
        Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
        Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
        Hu3DModelLayerSet(lbl_1_bss_4AA[i], 3);
    }
    base = Hu3DModelCreate(HuDataSelHeapReadNum(0x89000C, HU_MEMNUM_OVL, HEAP_DATA));
    for (i = 0; i < 16; i++) {
        if (i == 0) {
            mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x89000D, HU_MEMNUM_OVL, HEAP_DATA));
            mot = Hu3DJointMotion(mdl, HuDataSelHeapReadNum(0x89000E, HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DMotionSet(mdl, mot);
        } else {
            mdl = Hu3DModelLink(mdl);
        }
        Hu3DModelLayerSet(mdl, 3);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DMotionTimeSet(mdl, lbl_1_rodata_B8 * i);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelAttrReset(mdl, 0x40000002);
        Hu3DModelShadowSet(mdl);
        Hu3DModelObjMtxGet(base, lbl_1_data_20C[i], mtx);
        Hu3DModelMtxSet(mdl, &mtx);
        lbl_1_bss_48[i] = mdl;
    }
    MgSeqModeNext();
}
#pragma dont_inline reset

#pragma dont_inline on
/* MgSeq preWin callback: finishes the team model shrink/wrap, counts each team's painted tiles on frame 0, flips them one pair at a time, then shows the winning team (or a tie) and moves to the winner mode. */
void fn_1_27A84(s16 mode, s16 frame)
{
    s32 i;
    s32 n1;
    s32 n0;
    Vec tilePos1;
    Vec tilePos0;
    M759Table4 tblA = lbl_1_rodata_150;
    M759Table4 tblB = lbl_1_rodata_160;

    MgSeqModeChangeOff();
    for (i = 0; i < 2; i++) {
        if (lbl_1_data_2C[i] > 0 && lbl_1_data_A0[i].x > lbl_1_rodata_140[0]) {
            lbl_1_data_A0[i] = fn_1_2D4F4(lbl_1_bss_4AA[i], lbl_1_data_A0[i]);
        } else if (lbl_1_data_2C[i] > 0 && lbl_1_data_A0[i].x < lbl_1_rodata_140[0]) {
            if (lbl_1_bss_344[i] < -600) {
                lbl_1_data_A0[i].x = lbl_1_rodata_68;
                lbl_1_data_A0[i].y = lbl_1_rodata_B8;
                lbl_1_data_A0[i].z = lbl_1_rodata_68;
                lbl_1_bss_344[i] = lbl_1_rodata_58[1];
                lbl_1_bss_33C[i] = -lbl_1_rodata_58[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_data_34[i] = 1;
                lbl_1_data_2C[i] = 0;
            } else if (lbl_1_bss_344[i] > 600) {
                lbl_1_data_A0[i].x = lbl_1_rodata_68;
                lbl_1_data_A0[i].y = lbl_1_rodata_B8;
                lbl_1_data_A0[i].z = lbl_1_rodata_68;
                lbl_1_bss_344[i] = -lbl_1_rodata_58[1];
                lbl_1_bss_33C[i] = lbl_1_rodata_58[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_data_34[i] = 1;
                lbl_1_data_2C[i] = 0;
            } else if (lbl_1_bss_33C[i] > 600) {
                lbl_1_data_A0[i].x = lbl_1_rodata_68;
                lbl_1_data_A0[i].y = lbl_1_rodata_B8;
                lbl_1_data_A0[i].z = lbl_1_rodata_68;
                lbl_1_bss_33C[i] = -lbl_1_rodata_58[1];
                lbl_1_bss_344[i] = -lbl_1_rodata_58[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_data_34[i] = 1;
                lbl_1_data_2C[i] = 0;
            } else if (lbl_1_bss_33C[i] < -600) {
                lbl_1_data_A0[i].x = lbl_1_rodata_68;
                lbl_1_data_A0[i].y = lbl_1_rodata_B8;
                lbl_1_data_A0[i].z = lbl_1_rodata_68;
                lbl_1_bss_33C[i] = lbl_1_rodata_58[1];
                lbl_1_bss_344[i] = lbl_1_rodata_58[0];
                Hu3DModelPosSet(lbl_1_bss_4AA[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                Hu3DModelPosSet(lbl_1_bss_366[i], lbl_1_bss_344[i], lbl_1_rodata_B4, lbl_1_bss_33C[i]);
                lbl_1_data_34[i] = 1;
                lbl_1_data_2C[i] = 0;
            }
        }
        if (lbl_1_data_34[i] > 0 && lbl_1_data_A0[i].x <= lbl_1_rodata_148[0]) {
            lbl_1_data_A0[i] = fn_1_2D3FC(lbl_1_bss_4AA[i], lbl_1_data_A0[i]);
        }
    }
    if (lbl_1_data_70 > 0 && frame == (s16)(lbl_1_data_70 + 30) && lbl_1_bss_8 != lbl_1_bss_C) {
        WipeCreate(2, 0, 60);
    } else if (lbl_1_data_70 > 0 && frame == (s16)(lbl_1_data_70 + 120) && lbl_1_bss_8 != lbl_1_bss_C) {
        WipeCreate(1, 5, 60);
    }
    if (frame == 0) {
        n0 = 0;
        n1 = 0;
        for (i = 0; i < 36; i++) {
            Hu3DModelPosGet(lbl_1_bss_3D0[0][i], &lbl_1_bss_FC);
            if (Hu3DModelAttrGet(lbl_1_bss_3D0[1][i]) != 1) {
                lbl_1_data_3C[0] > lbl_1_data_3C[1];
                lbl_1_bss_184[n0] = i;
                n0++;
                lbl_1_bss_8++;
            } else if (Hu3DModelAttrGet(lbl_1_bss_3D0[0][i]) != 1) {
                lbl_1_bss_4++;
            } else if (Hu3DModelAttrGet(lbl_1_bss_3D0[2][i]) != 1) {
                lbl_1_data_3C[0] < lbl_1_data_3C[1];
                lbl_1_bss_214[n1] = i;
                n1++;
                lbl_1_bss_C++;
            }
        }
        lbl_1_bss_184[n0] = 100;
        lbl_1_bss_214[n1] = 100;
    }
    if (frame > 0) {
        if (frame == 1) {
            lbl_1_bss_180 = 0;
        }
        if (lbl_1_bss_184[lbl_1_bss_180] == 100 || lbl_1_bss_214[lbl_1_bss_180] == 100) {
            if (lbl_1_bss_2C == 0) {
                lbl_1_data_70 = frame;
                lbl_1_bss_2C = 1;
            }
        } else if (lbl_1_bss_20[0] == 0) {
            Hu3DModelAttrSet(lbl_1_bss_3D0[1][lbl_1_bss_184[lbl_1_bss_180]], 1);
            Hu3DModelAttrReset(lbl_1_bss_3D0[0][lbl_1_bss_184[lbl_1_bss_180]], 1);
            Hu3DModelAttrSet(lbl_1_bss_3D0[2][lbl_1_bss_214[lbl_1_bss_180]], 1);
            Hu3DModelAttrReset(lbl_1_bss_3D0[0][lbl_1_bss_214[lbl_1_bss_180]], 1);
            Hu3DModelPosGet(lbl_1_bss_3D0[1][lbl_1_bss_184[lbl_1_bss_180]], &tilePos0);
            lbl_1_bss_34C = fn_1_2D138(0x6B1, tilePos0);
            Hu3DModelPosGet(lbl_1_bss_3D0[2][lbl_1_bss_214[lbl_1_bss_180]], &tilePos1);
            lbl_1_bss_34C = fn_1_2D138(0x6B1, tilePos1);
            lbl_1_bss_180++;
            lbl_1_bss_20[0] = 1;
        } else if (lbl_1_bss_20[0] > 0 && lbl_1_bss_20[0] <= 15) {
            lbl_1_bss_20[0]++;
        } else if (lbl_1_bss_20[0] > 15) {
            lbl_1_bss_20[0] = 0;
        }
    }
    if (lbl_1_data_70 > 0 && frame == (s16)(lbl_1_data_70 + 100)) {
        lbl_1_bss_1C = 1;
    }
    if (lbl_1_bss_1C == 1) {
        if (lbl_1_bss_8 > lbl_1_bss_C) {
            Vec pos;
            Vec up;
            Vec target;

            Hu3DCameraPosSet(1, lbl_1_bss_F0.x, lbl_1_bss_F0.y - lbl_1_rodata_170, lbl_1_bss_F0.z - lbl_1_rodata_170,
                             lbl_1_bss_E4.x, lbl_1_bss_E4.y, lbl_1_bss_E4.z, lbl_1_rodata_68, lbl_1_rodata_68, lbl_1_rodata_174);
            Hu3DModelHookReset(lbl_1_bss_4AA[0]);
            Hu3DModelPosSet(lbl_1_bss_4C2[0], lbl_1_rodata_68, lbl_1_rodata_68, lbl_1_rodata_178);
            Hu3DModelScaleSet(lbl_1_bss_4C2[0], lbl_1_rodata_80, lbl_1_rodata_80, lbl_1_rodata_80);
            Hu3DModelScaleSet(lbl_1_bss_4AA[0], lbl_1_rodata_80, lbl_1_rodata_80, lbl_1_rodata_80);
            Hu3DModelShadowSet(lbl_1_bss_4C2[0]);
            CharMotionSet(lbl_1_bss_362[0], lbl_1_bss_4AE[0][1]);
            Hu3DModelPosSet(lbl_1_bss_4AA[0], lbl_1_rodata_68, lbl_1_rodata_68, lbl_1_rodata_17C);
            Hu3DModelPosSet(lbl_1_bss_366[0], lbl_1_rodata_68, lbl_1_rodata_68, lbl_1_rodata_17C);
            Hu3DModelRotSet(lbl_1_bss_4AA[0], lbl_1_rodata_68, lbl_1_rodata_68, lbl_1_rodata_68);
            Hu3DModelAttrSet(lbl_1_bss_4AA[1], 1);
            Hu3DModelAttrSet(lbl_1_bss_366[1], 1);
            pos.x = lbl_1_rodata_68;
            pos.y = lbl_1_rodata_180;
            pos.z = lbl_1_rodata_68;
            up.x = lbl_1_rodata_68;
            up.y = lbl_1_rodata_80;
            up.z = lbl_1_rodata_68;
            target.x = lbl_1_rodata_68;
            target.y = lbl_1_rodata_68;
            target.z = lbl_1_rodata_84;
            Hu3DShadowPosSet(&pos, &up, &target);
            for (i = 0; i < 36; i++) {
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[1][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[1][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[0][i], 1);
                }
                Hu3DModelAttrSet(lbl_1_bss_388[i], 1);
            }
            if (lbl_1_bss_34[0] == 0) {
                lbl_1_bss_17C = frame;
            }
            lbl_1_bss_34[0] = 1;
        } else if (lbl_1_bss_C > lbl_1_bss_8) {
            Vec pos;
            Vec up;
            Vec target;

            Hu3DCameraPosSet(1, lbl_1_bss_F0.x, lbl_1_bss_F0.y - lbl_1_rodata_170, lbl_1_bss_F0.z - lbl_1_rodata_170,
                             lbl_1_bss_E4.x, lbl_1_bss_E4.y, lbl_1_bss_E4.z, lbl_1_rodata_68, lbl_1_rodata_68, lbl_1_rodata_174);
            Hu3DModelHookReset(lbl_1_bss_4AA[1]);
            Hu3DModelPosSet(lbl_1_bss_4C2[1], lbl_1_rodata_68, lbl_1_rodata_68, lbl_1_rodata_178);
            Hu3DModelScaleSet(lbl_1_bss_4C2[1], lbl_1_rodata_80, lbl_1_rodata_80, lbl_1_rodata_80);
            Hu3DModelScaleSet(lbl_1_bss_4AA[1], lbl_1_rodata_80, lbl_1_rodata_80, lbl_1_rodata_80);
            Hu3DModelShadowSet(lbl_1_bss_4C2[1]);
            CharMotionSet(lbl_1_bss_362[1], lbl_1_bss_4AE[1][1]);
            Hu3DModelPosSet(lbl_1_bss_4AA[1], lbl_1_rodata_68, lbl_1_rodata_68, lbl_1_rodata_17C);
            Hu3DModelPosSet(lbl_1_bss_366[1], lbl_1_rodata_68, lbl_1_rodata_68, lbl_1_rodata_17C);
            Hu3DModelRotSet(lbl_1_bss_4AA[1], lbl_1_rodata_68, lbl_1_rodata_68, lbl_1_rodata_68);
            Hu3DModelAttrSet(lbl_1_bss_4AA[0], 1);
            Hu3DModelAttrSet(lbl_1_bss_366[0], 1);
            pos.x = lbl_1_rodata_68;
            pos.y = lbl_1_rodata_180;
            pos.z = lbl_1_rodata_68;
            up.x = lbl_1_rodata_68;
            up.y = lbl_1_rodata_80;
            up.z = lbl_1_rodata_68;
            target.x = lbl_1_rodata_68;
            target.y = lbl_1_rodata_68;
            target.z = lbl_1_rodata_84;
            Hu3DShadowPosSet(&pos, &up, &target);
            for (i = 0; i < 36; i++) {
                if (Hu3DModelAttrGet(lbl_1_bss_3D0[2][i]) != 1) {
                    Hu3DModelAttrSet(lbl_1_bss_3D0[2][i], 1);
                    Hu3DModelAttrReset(lbl_1_bss_3D0[0][i], 1);
                }
                Hu3DModelAttrSet(lbl_1_bss_388[i], 1);
            }
            if (lbl_1_bss_34[0] == 0) {
                lbl_1_bss_17C = frame;
            }
            lbl_1_bss_34[0] = 1;
        } else {
            if (lbl_1_bss_34[0] == 0) {
                lbl_1_bss_17C = frame;
            }
            lbl_1_bss_34[0] = 2;
        }
        if (lbl_1_bss_34[0] == 1) {
            if (lbl_1_bss_17C + 90 == frame) {
                MgSeqModeNext();
            }
        } else if (lbl_1_bss_34[0] == 2) {
            MgSeqModeNext();
            return;
        }
    }
}
#pragma dont_inline reset


const u32 pad_03_00000000_rodata[4] = { 0x3fe00000, 0x0, 0x40080000, 0x0 };
const HuVecF lbl_1_rodata_10[4] = { { -600.0f, 0.0f, -900.0f }, { 900.0f, 0.0f, -600.0f }, { -900.0f, 0.0f, 600.0f }, { 600.0f, 0.0f, 900.0f } };
const HuVecF lbl_1_rodata_40[2] = { { -600.0f, 50.0f, 120.0f }, { 600.0f, 50.0f, -120.0f } };
const f32 lbl_1_rodata_58[4] = { 600.0f, 900.0f, 880.0f, 360.0f };
const f32 lbl_1_rodata_68 = 0.0f;
const f32 lbl_1_rodata_6C = 1000.0f;
const f32 lbl_1_rodata_70 = -1.0f;
const f32 lbl_1_rodata_7C = 20000.0f;
const f32 lbl_1_rodata_80 = 1.0f;
const f32 lbl_1_rodata_84 = -0.10000000149011612f;
const f32 lbl_1_rodata_88 = 8.5f;
const f32 lbl_1_rodata_8C = 5000.0f;
const f32 lbl_1_rodata_90 = 23000.0f;
const f32 lbl_1_rodata_94 = 1.2000000476837158f;
const f32 lbl_1_rodata_98 = 640.0f;
const f32 lbl_1_rodata_9C = 480.0f;
const f32 lbl_1_rodata_A0 = -600.0f;
const f32 lbl_1_rodata_A4 = 240.0f;
const f32 lbl_1_rodata_A8 = 120.0f;
const f32 lbl_1_rodata_AC = 600.0f;
const f32 lbl_1_rodata_B0 = -120.0f;
const f32 lbl_1_rodata_B4 = 50.0f;
const f32 lbl_1_rodata_B8 = 2.0f;
const f64 lbl_1_rodata_C0[1] = { 4503601774854144.0 };
const M759Angles lbl_1_rodata_C8 = { { 90.0f, 270.0f, 180.0f, 0.0f } };
const f64 lbl_1_rodata_D8[1] = { 0.1 };
const f64 lbl_1_rodata_E0[1] = { 50.0 };
const f32 lbl_1_rodata_E8 = 90.0f;
const f64 lbl_1_rodata_F0[1] = { -50.0 };
const f32 lbl_1_rodata_F8 = 270.0f;
const f32 lbl_1_rodata_FC = 180.0f;
const f64 lbl_1_rodata_100[1] = { -840.0 };
const f64 lbl_1_rodata_108[1] = { 840.0 };
const f64 lbl_1_rodata_110[1] = { -600.0 };
const f64 lbl_1_rodata_118[1] = { 600.0 };
const f64 lbl_1_rodata_120[1] = { 480.0 };
const f64 lbl_1_rodata_128[1] = { 540.0 };
const f64 lbl_1_rodata_130[1] = { 120.0 };
const f64 lbl_1_rodata_138[1] = { 240.0 };
const f64 lbl_1_rodata_140[1] = { 0.0 };
const f64 lbl_1_rodata_148[1] = { 1.0 };
const M759Table4 lbl_1_rodata_150 = { { 10, 70, 130, 190 } };
const M759Table4 lbl_1_rodata_160 = { { 40, 100, 160, 220 } };
const f32 lbl_1_rodata_170 = 1400.0f;
const f32 lbl_1_rodata_174 = 100.0f;
const f32 lbl_1_rodata_178 = 150.0f;
const f32 lbl_1_rodata_17C = -150.0f;
const f32 lbl_1_rodata_180 = 10000.0f;
const f32 lbl_1_rodata_184 = 8.0f;
const f64 lbl_1_rodata_188[1] = { 5.0 };
const f64 lbl_1_rodata_190[1] = { -900.0 };
const f64 lbl_1_rodata_198[1] = { 20.0 };
const f64 lbl_1_rodata_1A0[1] = { 900.0 };
const f32 lbl_1_rodata_1A8 = 360.0f;
const f32 lbl_1_rodata_1AC = 450.0f;
const f64 lbl_1_rodata_1B0[1] = { 10.0 };
const f64 lbl_1_rodata_1B8[1] = { 25.0 };
const f64 lbl_1_rodata_1C0[1] = { 0.03125 };
const f64 lbl_1_rodata_1C8[1] = { -32.0 };
const f64 lbl_1_rodata_1D0[1] = { 3.141592653589793 };
const f64 lbl_1_rodata_1D8[1] = { 180.0 };
const f32 lbl_1_rodata_1E0 = 127.0f;
const f32 lbl_1_rodata_1E4 = 0.5f;
const f64 lbl_1_rodata_1E8[1] = { 0.5 };
const f64 lbl_1_rodata_1F0[1] = { 3.0 };
const f64 lbl_1_rodata_1F8[1] = { 0.05 };
const f64 lbl_1_rodata_200[1] = { 2.0 };
const f64 lbl_1_rodata_208[3] = { 0.0, 4294967296.0, 2147483648.0 };
