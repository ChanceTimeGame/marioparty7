#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/sprite.h"
#include "game/wipe.h"

/* m755: two team hopping race. Each team runner hops along a track of
 * 21 button tiles; pressing the displayed button advances one tile. First
 * team to x = 3200 wins; no winner when the 5 minute timer runs out.
 * Team = GwPlayerConf.grp (0 or 1); one pad and char per team is tracked.
 * Globals keep their lbl_1_* names; meanings are in the comments. */

extern double sin(double x);

#define HU_DATA_ID(n) (0x850000 + (n))
#define MODEL_READ(n) Hu3DModelCreate(HuDataSelHeapReadNum(HU_DATA_ID(n), HU_MEMNUM_OVL, HEAP_DATA))
#define NUM_TILES 21

void fn_1_7F4(s16 mode, s16 frame);
void fn_1_22C8(s16 mode, s16 frame);
void fn_1_2EDC(s16 mode, s16 frame);
void fn_1_2F40(s16 mode, s16 frame);
void fn_1_3410(s16 mode, s16 frame);
void fn_1_35B0(s16 mode, s16 frame);
void fn_1_450C(s16 mode, s16 frame);
void fn_1_4878(OMOBJ *obj);
void fn_1_66A8(void);
void fn_1_7AA8(void);
void fn_1_8B18(OMOBJ *obj);
void fn_1_8B1C(s32 side, s32 slot);
void fn_1_9158(s32 slot);
void fn_1_9DEC(void);
void fn_1_9F3C(void);

/* Data */
s16 lbl_1_data_0[2] = { -1, -1 }; /* per team: hop frame counter, -1 idle */
s32 lbl_1_data_4 = 0x4650; /* best record (frames) */
s32 lbl_1_data_8[2] = { 0, 0 }; /* per team: 0 idle, 1 hopping, 2 finished */
s32 lbl_1_data_10[2] = { 0, 0 }; /* per team: hop landed, advance tile */
s32 lbl_1_data_18[2] = { 0, 0 }; /* per team: fail SE played */
s32 lbl_1_data_20[2] = { 0, 0 }; /* per team: SE state (1 ready, 2 play hop SE) */
s32 lbl_1_data_28[2] = { 0, 0 }; /* per team: fail SE flag (hop phase) */
s32 lbl_1_data_30[2] = { -1475, -1400 }; /* per team: runner x */
s32 lbl_1_data_38[2] = { -100, -100 }; /* per team: runner y */
s32 lbl_1_data_40[2] = { 0, 0 }; /* per team: runner z */
s32 lbl_1_data_48[2] = { 0, 0 }; /* per team: missed a button */
s32 lbl_1_data_50[2] = { 0, 0 }; /* per team: y offset while falling */
s32 lbl_1_data_58[2] = { 0, 0 }; /* per team: current tile index */
s32 lbl_1_data_60[4] = { 0, 0, 0, 0 }; /* per team: COM wait counter */
s32 lbl_1_data_70[2] = { 3, -800 }; /* [0] winning team, 3 = none */
s32 lbl_1_data_78[2] = { -800, -800 }; /* per team: next track piece x */
s32 lbl_1_data_80 = 400;
s32 lbl_1_data_84[2] = { 8, 8 }; /* per team: next track piece index */
s32 lbl_1_data_8C[2] = { 0, 0 }; /* per team: spawn next piece */
s32 lbl_1_data_94 = -800;
s32 lbl_1_data_98 = 1200;
s32 lbl_1_data_9C[2] = { 0, 0 };
s32 lbl_1_data_A4[2] = { -400, -400 };
s32 lbl_1_data_AC = -1; /* side of the first model of each tile type */
s32 lbl_1_data_B0 = -1;
s32 lbl_1_data_B4 = -1;
s32 lbl_1_data_B8 = -1;
s32 lbl_1_data_BC = -1;
s32 lbl_1_data_C0 = -1;
s32 lbl_1_data_C4[4] = { 0, 0, -800, -800 };
s32 lbl_1_data_D4[2] = { -200, -200 }; /* x at which the passed piece is freed */
s32 lbl_1_data_DC[2] = { 0, 0 };
s32 lbl_1_data_E4[2] = { 0, 0 };
s32 lbl_1_data_EC[6] = { 0x100, 0x200, 0x400, 0x800, 0x40, 0x20 }; /* A, B, X, Y, L, R */
s32 lbl_1_data_104 = -1; /* BGM stream */
s32 lbl_1_data_108 = -1; /* winning team, -1 none */
f32 lbl_1_data_10C = 640.0f;
f32 lbl_1_data_110 = 480.0f;
f32 lbl_1_data_114[2] = { 60.0f, 60.0f };
f32 lbl_1_data_11C[2] = { 225.0f, 255.0f };
f32 lbl_1_data_124 = 480.0f;
f32 lbl_1_data_128 = 640.0f;
char lbl_1_data_12C[] = "mg755_all-kuri-null1";
char lbl_1_data_141[] = "mg755_all-kuri-null2";
char lbl_1_data_156[] = "mg755_all-kuri-null3";
char *lbl_1_data_16C[3] = { lbl_1_data_12C, lbl_1_data_141, lbl_1_data_156 };
char lbl_1_data_178[] = "mg755_all-kuri-null8";
char lbl_1_data_18D[] = "mg755_all-kuri-null9";
char *lbl_1_data_1A4[2] = { lbl_1_data_178, lbl_1_data_18D };
char lbl_1_data_1AC[] = "mg755_all-kuri-null10";
char lbl_1_data_1C2[] = "mg755_all-kuri-null11";
char lbl_1_data_1D8[] = "mg755_all-kuri-null12";
char lbl_1_data_1EE[] = "mg755_all-kuri-null13";
char lbl_1_data_204[] = "mg755_all-kuri-null14";
char lbl_1_data_21A[] = "mg755_all-kuri-null15";
char lbl_1_data_230[] = "mg755_all-kuri-null16";
char lbl_1_data_246[] = "mg755_all-kuri-null17";
char lbl_1_data_25C[] = "mg755_all-kuri-null18";
char lbl_1_data_272[] = "mg755_all-kuri-null19";
char lbl_1_data_288[] = "mg755_all-kuri-null20";
char *lbl_1_data_2A0[11] = { lbl_1_data_1AC, lbl_1_data_1C2, lbl_1_data_1D8, lbl_1_data_1EE, lbl_1_data_204,
    lbl_1_data_21A, lbl_1_data_230, lbl_1_data_246, lbl_1_data_25C, lbl_1_data_272, lbl_1_data_288 };
MGSEQPARAM lbl_1_data_2CC = { 0, 2, fn_1_7F4, fn_1_22C8, fn_1_2EDC, fn_1_2F40, fn_1_3410, fn_1_35B0, fn_1_450C, NULL, NULL };
u32 lbl_1_data_2F4[6] = { 0xAA0099, 0xAA009A, 0xAA008F, 0xAA000B, 0xAA0031, 0 }; /* char motion data nums */
char lbl_1_data_30C[] = "m755-hoping-null3";
char lbl_1_data_31E[] = "m755-hoping-null5";
char lbl_1_data_330[] = "mg755-hoping-null2";
char lbl_1_data_343[] = "mg755-hoping_null1";

/* BSS */
OMOBJMAN *lbl_1_bss_420;
OMOBJ *lbl_1_bss_41C;
MGTIMER *lbl_1_bss_418; /* race timer, counts up */
MGTIMER *lbl_1_bss_414; /* countdown shown before the race */
s16 lbl_1_bss_40E[3]; /* runner models per team */
s16 lbl_1_bss_3FA[2][5]; /* char motion ids, 5 per team */
s16 lbl_1_bss_3F8;
s16 lbl_1_bss_3F6;
s16 lbl_1_bss_3E8[7];
s16 lbl_1_bss_3E4[2]; /* hop effect/hook models per team */
s16 lbl_1_bss_3DC[4];
s16 lbl_1_bss_3D8[2];
s16 lbl_1_bss_3D4[2];
s16 lbl_1_bss_3AA[NUM_TILES];
s16 lbl_1_bss_380[NUM_TILES];
s16 lbl_1_bss_356[NUM_TILES];
s16 lbl_1_bss_32C[NUM_TILES];
s16 lbl_1_bss_32A;
s16 lbl_1_bss_326[2];
s16 lbl_1_bss_324;
s16 lbl_1_bss_322;
s16 lbl_1_bss_2F8[NUM_TILES];
s16 lbl_1_bss_2CE[NUM_TILES];
s16 lbl_1_bss_2A4[NUM_TILES];
s16 lbl_1_bss_27A[NUM_TILES];
s16 lbl_1_bss_226[2][NUM_TILES]; /* tile button models per side */
s16 lbl_1_bss_1FE[20];
s16 lbl_1_bss_1FC;
s16 lbl_1_bss_1FA;
s16 lbl_1_bss_1D2[20];
s16 lbl_1_bss_1CE[2];
s16 lbl_1_bss_1CC;
s16 lbl_1_bss_1C8[2]; /* char no per team */
s16 lbl_1_bss_1C4[2]; /* pad no per team */
s16 lbl_1_bss_1C2;
s16 lbl_1_bss_1C0;
s16 lbl_1_bss_1BC[2];
s16 lbl_1_bss_1BA;
s16 lbl_1_bss_1B8;
s16 lbl_1_bss_1B2[3];
s16 lbl_1_bss_1AE[2];
s16 lbl_1_bss_1AA[2];
s16 lbl_1_bss_1A8;
s32 lbl_1_bss_1A0[2];
s32 lbl_1_bss_198[2]; /* per team: COM controlled */
s32 lbl_1_bss_190[2]; /* per team: COM wait frames */
s32 lbl_1_bss_184[3];
s32 lbl_1_bss_17C[2]; /* per team: COM miss window */
s32 lbl_1_bss_D4[2][NUM_TILES]; /* tile type per side and slot */
s32 lbl_1_bss_CC[2];
s32 lbl_1_bss_C4[2]; /* player no per team */
Vec lbl_1_bss_A0[3];
Vec lbl_1_bss_94;
Vec lbl_1_bss_88;
Vec lbl_1_bss_7C;
Vec lbl_1_bss_70;
Vec lbl_1_bss_64;
f32 lbl_1_bss_60;
f32 lbl_1_bss_5C;
f32 lbl_1_bss_58;
f32 lbl_1_bss_54;
f32 lbl_1_bss_50;
s32 lbl_1_bss_4C;
s32 lbl_1_bss_48;
s32 lbl_1_bss_44;
s32 lbl_1_bss_40;
s32 lbl_1_bss_3C;
s32 lbl_1_bss_38;
s32 lbl_1_bss_34;
s32 lbl_1_bss_2C[2];
s32 lbl_1_bss_28;
s32 lbl_1_bss_24;
s32 lbl_1_bss_20;
s32 lbl_1_bss_1C;
s32 lbl_1_bss_18;
s32 lbl_1_bss_14;
s32 lbl_1_bss_10;
s32 lbl_1_bss_C; /* 0 racing, 1 team finished, 2 after results */
s32 lbl_1_bss_8; /* race started */
s32 lbl_1_bss_4; /* record already saved */
s32 lbl_1_bss_0;

void ObjectSetup(void)
{
    s16 i;
    HU3D_LIGHTID light;

    lbl_1_bss_420 = omInitObjMan(50, 0x2000);
    omGameSysInit(lbl_1_bss_420);
    Hu3DCameraCreate(1);
    Hu3DCameraCreate(2);
    Hu3DCameraPerspectiveSet(3, 20.0f, 20.0f, 25000.0f, lbl_1_data_10C / lbl_1_data_110);
    lbl_1_bss_A0[0].x = -800.0f;
    lbl_1_bss_A0[0].y = 8000.0f;
    lbl_1_bss_A0[0].z = 0.0f;
    lbl_1_bss_94.x = -800.0f;
    lbl_1_bss_94.y = 8000.0f;
    lbl_1_bss_94.z = 0.0f;
    lbl_1_bss_88.x = 0.0f;
    lbl_1_bss_88.y = 1.0f;
    lbl_1_bss_88.z = 0.0f;
    lbl_1_bss_7C.x = 0.0f;
    lbl_1_bss_7C.y = 1.0f;
    lbl_1_bss_7C.z = 0.0f;
    lbl_1_bss_70.x = -800.1f;
    lbl_1_bss_70.y = 0.0f;
    lbl_1_bss_70.z = -0.1f;
    lbl_1_bss_64.x = -800.1f;
    lbl_1_bss_64.y = 0.0f;
    lbl_1_bss_64.z = -0.1f;
    Hu3DShadowMultiCreate(8.5f, 100.0f, 20000.0f, 3);
    Hu3DShadowMultiTPLvlSet(0.5f, 3);
    Hu3DShadowMultiPosSet(lbl_1_bss_A0, &lbl_1_bss_88, &lbl_1_bss_70, 1);
    Hu3DShadowMultiPosSet(&lbl_1_bss_94, &lbl_1_bss_7C, &lbl_1_bss_64, 2);
    Hu3DShadowMultiColSet(0, 0, 0, 3);
    Hu3DCameraViewportSet(1, lbl_1_bss_50, lbl_1_bss_54, lbl_1_data_10C, lbl_1_data_110, 0.0f, 1.0f);
    Hu3DCameraViewportSet(2, lbl_1_bss_58, lbl_1_data_124, lbl_1_data_128, lbl_1_bss_5C, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, lbl_1_bss_50, lbl_1_bss_54, lbl_1_data_10C, lbl_1_data_110);
    Hu3DCameraScissorSet(2, lbl_1_bss_58, lbl_1_data_124, lbl_1_data_128, lbl_1_bss_5C);
    lbl_1_bss_41C = omAddObjEx(lbl_1_bss_420, 0x7FDA, 0, 0, -1, omOutViewMulti);
    lbl_1_bss_41C->work[0] = 2;
    for (i = 0; i < 2; i++) {
        CenterM[i].x = 3195.0f;
        CenterM[i].z = 0.0f;
        CenterM[i].y = 150.0f;
        CRotM[i].x = -25.0f;
        CRotM[i].y = -70.0f;
        CRotM[i].z = 0.0f;
        CZoomM[i] = 1586.0f;
    }
    lbl_1_data_4 = GWMgRecordGet(10);
    lbl_1_bss_418 = MgTimerCreate(1);
    MgTimerParamSet(lbl_1_bss_418, 0, 0x4650, lbl_1_data_4);
    MgTimerPosSet(lbl_1_bss_418, 104.0f, 76.0f);
    lbl_1_bss_414 = MgTimerCreate(0);
    MgTimerParamSet(lbl_1_bss_414, 0x708, 0, 0);
    MgTimerPosSet(lbl_1_bss_414, 524.0f, 416.0f);
    MgTimerRecordDispOn(lbl_1_bss_418);
    omAddObjEx(lbl_1_bss_420, 0x7FDA, 0, 0, -1, fn_1_8B18);
    light = Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, 0.0f, -1.0f, -1.0f, 255, 255, 255);
    Hu3DGLightInfinitytSet(light);
    omAddObjEx(lbl_1_bss_420, 0x7FDA, 0, 0, -1, fn_1_4878);
    MgSeqCreate(&lbl_1_data_2CC);
}

/* Seq init: pick the tracked pad and char per team, build every model and sprite. */
void fn_1_7F4(s16 mode, s16 frame)
{
    s32 team1Found = 0;
    s32 team0Found = 0;
    s32 hopOrder[7] = { 1, 2, 3, 4, 5, 6, 7 };
    f32 hopX[7] = { -300.0f, 300.0f, 900.0f, 1500.0f, 2100.0f, 2700.0f, 3300.0f };
    Vec pos;
    char *hookNameB[2] = { lbl_1_data_30C, lbl_1_data_31E };
    char *hookNameA[2] = { lbl_1_data_330, lbl_1_data_343 };
    s32 i;
    s32 j;
    s32 k;
    s32 p;
    ANIMDATA *animA;
    ANIMDATA *animB;
    ANIMDATA *animC;

    for (p = 0; p < 4; p++) {
        if (GwPlayerConf[p].grp == 0 && team0Found == 0) {
            lbl_1_bss_1C4[0] = GwPlayerConf[p].padNo;
            lbl_1_bss_1C8[0] = GwPlayerConf[p].charNo;
            lbl_1_bss_C4[0] = p;
            team0Found = 1;
        } else if (GwPlayerConf[p].grp == 1 && team1Found == 0) {
            lbl_1_bss_1C4[1] = GwPlayerConf[p].padNo;
            lbl_1_bss_1C8[1] = GwPlayerConf[p].charNo;
            lbl_1_bss_C4[1] = p;
            team1Found = 1;
        }
    }
    for (i = 0; i < 2; i++) {
        lbl_1_bss_40E[i] = CharModelMotListCreate(lbl_1_bss_1C8[i], 4, lbl_1_data_2F4, lbl_1_bss_3FA[i]);
        CharModelVoiceFlagSet(lbl_1_bss_1C8[i], 0);
        CharMotionSet(lbl_1_bss_1C8[i], lbl_1_bss_3FA[i][0]);
        Hu3DModelAttrSet(lbl_1_bss_40E[i], 0x40000001);
        Hu3DModelShadowSet(lbl_1_bss_40E[i]);
        Hu3DModelCameraSet(lbl_1_bss_40E[0], 1);
        Hu3DModelCameraSet(lbl_1_bss_40E[1], 2);
    }
    lbl_1_bss_1FC = MODEL_READ(0x2A);
    lbl_1_bss_1FA = MODEL_READ(0x2B);
    lbl_1_bss_322 = MODEL_READ(0x2C);
    for (i = 0; i < 20; i++) {
        if (i == 0) {
            lbl_1_bss_1FE[0] = MODEL_READ(0x2E);
            lbl_1_bss_1D2[0] = MODEL_READ(0x2D);
            Hu3DModelAttrSet(lbl_1_bss_1FE[0], 1);
            Hu3DModelAttrSet(lbl_1_bss_1D2[0], 1);
            Hu3DModelLayerSet(lbl_1_bss_1D2[0], 7);
            lbl_1_bss_1B2[0] = Hu3DJointMotion(lbl_1_bss_1FE[0], HuDataSelHeapReadNum(HU_DATA_ID(0x2F), HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_1B2[1] = Hu3DJointMotion(lbl_1_bss_1FE[0], HuDataSelHeapReadNum(HU_DATA_ID(0x30), HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_1B2[2] = Hu3DJointMotion(lbl_1_bss_1FE[0], HuDataSelHeapReadNum(HU_DATA_ID(0x31), HU_MEMNUM_OVL, HEAP_DATA));
        } else {
            lbl_1_bss_1FE[i] = Hu3DModelLink(lbl_1_bss_1FE[0]);
            lbl_1_bss_1D2[i] = Hu3DModelLink(lbl_1_bss_1D2[0]);
            Hu3DModelLayerSet(lbl_1_bss_1D2[i], 7);
            Hu3DModelAttrSet(lbl_1_bss_1FE[i], 1);
            Hu3DModelAttrSet(lbl_1_bss_1D2[i], 1);
        }
        if (i % 2 == 0) {
            Hu3DMotionSet(lbl_1_bss_1FE[i], lbl_1_bss_1B2[2]);
        } else {
            Hu3DMotionSet(lbl_1_bss_1FE[i], lbl_1_bss_1B2[1]);
        }
        Hu3DModelAttrSet(lbl_1_bss_1FE[i], 0x40000001);
        Hu3DModelCameraSet(lbl_1_bss_1FE[i], 3);
        Hu3DModelCameraSet(lbl_1_bss_1D2[i], 3);
    }
    for (i = 0; i < 1; i++) {
        Hu3DModelObjPosGet(lbl_1_bss_1FC, lbl_1_data_16C[i], &pos);
        pos.x -= 400.0;
        Hu3DModelPosSetV(lbl_1_bss_1FE[i], &pos);
        Hu3DModelRotSet(lbl_1_bss_1FE[i], 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrReset(lbl_1_bss_1FE[i], 1);
        Hu3DModelPosSetV(lbl_1_bss_1D2[i], &pos);
        Hu3DModelAttrReset(lbl_1_bss_1D2[i], 1);
    }
    for (j = 0; j < 7; j++) {
        Hu3DModelObjPosGet(lbl_1_bss_1FA, lbl_1_data_1A4[i], &pos);
        pos.x += hopX[j];
        Hu3DModelPosSetV(lbl_1_bss_1FE[hopOrder[j]], &pos);
        Hu3DModelRotSet(lbl_1_bss_1FE[hopOrder[j]], 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrReset(lbl_1_bss_1FE[hopOrder[j]], 1);
        Hu3DModelPosSetV(lbl_1_bss_1D2[hopOrder[j]], &pos);
        Hu3DModelAttrReset(lbl_1_bss_1D2[hopOrder[j]], 1);
    }
    for (i = 1; i < 11; i++) {
        if (i % 4 == 0) {
            Hu3DModelObjPosGet(lbl_1_bss_322, lbl_1_data_2A0[i], &pos);
            pos.x += 2400.0;
            Hu3DModelPosSetV(lbl_1_bss_1FE[i + 9], &pos);
            Hu3DModelPosSetV(lbl_1_bss_1D2[i + 9], &pos);
            if (i == 4) {
                Hu3DModelRotSet(lbl_1_bss_1FE[i + 9], 0.0f, -45.0f, 0.0f);
                Hu3DModelRotSet(lbl_1_bss_1D2[i + 9], 0.0f, -45.0f, 0.0f);
                Hu3DMotionSet(lbl_1_bss_1FE[i + 9], lbl_1_bss_1B2[2]);
            } else {
                Hu3DModelRotSet(lbl_1_bss_1FE[i + 9], 0.0f, -90.0f, 0.0f);
                Hu3DModelRotSet(lbl_1_bss_1D2[i + 9], 0.0f, -90.0f, 0.0f);
                Hu3DMotionSet(lbl_1_bss_1FE[i + 9], lbl_1_bss_1B2[1]);
            }
            Hu3DModelAttrReset(lbl_1_bss_1FE[i + 9], 1);
            Hu3DModelAttrReset(lbl_1_bss_1D2[i + 9], 1);
        }
    }
    lbl_1_bss_3F8 = MODEL_READ(0);
    Hu3DModelLayerSet(lbl_1_bss_3F8, 2);
    Hu3DModelAttrSet(lbl_1_bss_3F8, 0x40000001);
    Hu3DModelShadowMapSet(lbl_1_bss_3F8);
    lbl_1_bss_32A = MODEL_READ(7);
    Hu3DModelLayerSet(lbl_1_bss_32A, 2);
    Hu3DModelShadowSet(lbl_1_bss_32A);
    Hu3DModelAttrSet(lbl_1_bss_32A, 0x40000002);
    Hu3DModelPosSet(lbl_1_bss_32A, 0.0f, 0.0f, 0.0f);
    lbl_1_bss_1AE[0] = MODEL_READ(0xA);
    Hu3DModelLayerSet(lbl_1_bss_1AE[0], 2);
    lbl_1_bss_1AE[1] = MODEL_READ(0xB);
    Hu3DModelLayerSet(lbl_1_bss_1AE[1], 2);
    lbl_1_bss_1AA[0] = MODEL_READ(0xC);
    Hu3DModelLayerSet(lbl_1_bss_1AA[0], 2);
    Hu3DModelPosSet(lbl_1_bss_1AA[0], 2400.0f, 0.0f, 0.0f);
    lbl_1_bss_1AA[1] = MODEL_READ(0xD);
    Hu3DModelLayerSet(lbl_1_bss_1AA[1], 2);
    Hu3DModelPosSet(lbl_1_bss_1AA[1], 2400.0f, 0.0f, 0.0f);
    lbl_1_bss_1A8 = MODEL_READ(0xE);
    Hu3DModelLayerSet(lbl_1_bss_1A8, 2);
    Hu3DModelPosSet(lbl_1_bss_1A8, 2400.0f, 0.0f, 0.0f);
    if (lbl_1_bss_44 == 0) {
        lbl_1_bss_3F6 = MODEL_READ(1);
        Hu3DModelLayerSet(lbl_1_bss_3F6, 3);
        Hu3DModelAttrSet(lbl_1_bss_3F6, 0x40000001);
        Hu3DModelShadowMapSet(lbl_1_bss_3F6);
        Hu3DModelPosSet(lbl_1_bss_3F6, 2400.0f, 0.0f, 0.0f);
        for (j = 0; j < 2; j++) {
            lbl_1_bss_326[j] = MODEL_READ(8);
            Hu3DModelLayerSet(lbl_1_bss_326[j], 2);
            Hu3DModelShadowSet(lbl_1_bss_326[j]);
            Hu3DModelAttrSet(lbl_1_bss_326[j], 0x40000002);
            Hu3DModelPosSet(lbl_1_bss_326[j], 2400.0f, 0.0f, 0.0f);
        }
        lbl_1_bss_324 = MODEL_READ(9);
        Hu3DModelLayerSet(lbl_1_bss_324, 2);
        Hu3DModelAttrSet(lbl_1_bss_324, 0x40000001);
        Hu3DModelPosSet(lbl_1_bss_324, 2400.0f, 0.0f, 0.0f);
        lbl_1_bss_44 = 1;
    }
    for (i = 0; i < 3; i++) {
        if (i == 0) {
            lbl_1_bss_3E8[i] = MODEL_READ(2);
        } else {
            lbl_1_bss_3E8[i] = Hu3DModelLink(lbl_1_bss_3E8[0]);
        }
        Hu3DModelLayerSet(lbl_1_bss_3E8[i], 4);
        Hu3DModelAttrSet(lbl_1_bss_3E8[i], 0x40000001);
        Hu3DModelPosSet(lbl_1_bss_3E8[i], lbl_1_data_80, lbl_1_bss_10, 0.0f);
        lbl_1_data_80 += 800;
        Hu3DModelCameraSet(lbl_1_bss_3E8[i], 3);
    }
    for (i = 0; i < NUM_TILES; i++) {
        fn_1_9158(i);
    }
    for (i = 0; i < NUM_TILES; i++) {
        for (k = 0; k < 2; k++) {
            fn_1_8B1C(k, i);
        }
        Hu3DModelLayerSet(lbl_1_bss_226[0][i], 5);
        Hu3DModelAttrSet(lbl_1_bss_226[0][i], 1);
        Hu3DModelPosSet(lbl_1_bss_226[0][i], lbl_1_data_94, lbl_1_bss_48, 0.0f);
        Hu3DModelLayerSet(lbl_1_bss_226[1][i], 5);
        Hu3DModelAttrSet(lbl_1_bss_226[1][i], 1);
        Hu3DModelPosSet(lbl_1_bss_226[1][i], lbl_1_data_94, lbl_1_bss_48, 0.0f);
        lbl_1_data_94 += 200;
        Hu3DModelCameraSet(lbl_1_bss_226[0][i], 1);
        Hu3DModelCameraSet(lbl_1_bss_226[1][i], 2);
    }
    lbl_1_bss_3DC[0] = MODEL_READ(0x17);
    lbl_1_bss_3DC[1] = Hu3DModelLink(lbl_1_bss_3DC[0]);
    Hu3DModelLayerSet(lbl_1_bss_3DC[0], 6);
    Hu3DModelLayerSet(lbl_1_bss_3DC[1], 6);
    Hu3DModelAttrSet(lbl_1_bss_3DC[0], 1);
    Hu3DModelAttrSet(lbl_1_bss_3DC[1], 1);
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_1C8[i] == 7 || lbl_1_bss_1C8[i] == 11 || lbl_1_bss_1C8[i] == 9) {
            if (i == 0) {
                lbl_1_bss_3E4[0] = MODEL_READ(0x24);
            } else {
                lbl_1_bss_3E4[1] = MODEL_READ(0x25);
            }
        } else {
            if (i == 0) {
                lbl_1_bss_3E4[0] = MODEL_READ(0x1C);
            } else {
                lbl_1_bss_3E4[1] = MODEL_READ(0x1D);
            }
        }
    }
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_1C8[i] == 7 || lbl_1_bss_1C8[i] == 11 || lbl_1_bss_1C8[i] == 9) {
            Hu3DModelHookSet(lbl_1_bss_3E4[i], hookNameA[i], lbl_1_bss_40E[i]);
        } else {
            Hu3DModelHookSet(lbl_1_bss_3E4[i], hookNameB[i], lbl_1_bss_40E[i]);
        }
        Hu3DModelPosSet(lbl_1_bss_3E4[i], lbl_1_data_30[i], lbl_1_data_38[i], lbl_1_data_40[i]);
        Hu3DModelLayerSet(lbl_1_bss_3E4[i], 7);
        Hu3DModelRotSet(lbl_1_bss_3E4[i], 0.0f, 90.0f, 0.0f);
        Hu3DModelAttrSet(lbl_1_bss_3E4[i], 0x40000001);
        Hu3DModelShadowSet(lbl_1_bss_3E4[i]);
    }
    CharEffectLayerSet(7);
    animA = HuSprAnimRead(HuDataSelHeapReadNum(HU_DATA_ID(0x32), HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_1C2 = HuSprCreate(animA, 100, 0);
    lbl_1_bss_1C0 = HuSprGrpCreate(1);
    HuSprGrpMemberSet(lbl_1_bss_1C0, 0, lbl_1_bss_1C2);
    HuSprPosSet(lbl_1_bss_1C0, 0, 320.0f, 240.0f);
    HuSprScaleSet(lbl_1_bss_1C0, 0, 1.0f, lbl_1_bss_60);
    animB = HuSprAnimRead(HuDataSelHeapReadNum(0xBA0000 + lbl_1_bss_1C8[0], HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_1BA = HuSprCreate(animB, 50, 0);
    lbl_1_bss_1BC[0] = HuSprGrpCreate(1);
    HuSprGrpMemberSet(lbl_1_bss_1BC[0], 0, lbl_1_bss_1BA);
    HuSprPosSet(lbl_1_bss_1BC[0], 0, lbl_1_data_114[0], lbl_1_data_11C[0]);
    HuSprScaleSet(lbl_1_bss_1BC[0], 0, 1.0f, lbl_1_bss_60);
    animC = HuSprAnimRead(HuDataSelHeapReadNum(0xBA0000 + lbl_1_bss_1C8[1], HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_1B8 = HuSprCreate(animC, 50, 0);
    lbl_1_bss_1BC[1] = HuSprGrpCreate(1);
    HuSprGrpMemberSet(lbl_1_bss_1BC[1], 0, lbl_1_bss_1B8);
    HuSprPosSet(lbl_1_bss_1BC[1], 0, lbl_1_data_114[1], lbl_1_data_11C[1]);
    HuSprScaleSet(lbl_1_bss_1BC[1], 0, 1.0f, lbl_1_bss_60);
    Hu3DModelCameraSet(lbl_1_bss_3F8, 3);
    Hu3DModelCameraSet(lbl_1_bss_32A, 3);
    Hu3DModelCameraSet(lbl_1_bss_3F6, 1);
    Hu3DModelCameraSet(lbl_1_bss_1AE[0], 1);
    Hu3DModelCameraSet(lbl_1_bss_1AE[1], 2);
    Hu3DModelCameraSet(lbl_1_bss_1AA[0], 1);
    Hu3DModelCameraSet(lbl_1_bss_1AA[1], 2);
    Hu3DModelCameraSet(lbl_1_bss_1A8, 3);
    Hu3DModelCameraSet(lbl_1_bss_3E4[0], 1);
    Hu3DModelCameraSet(lbl_1_bss_3E4[1], 2);
    Hu3DModelCameraSet(lbl_1_bss_3DC[0], 1);
    Hu3DModelCameraSet(lbl_1_bss_3DC[1], 2);
    MgSeqModeNext();
}

/* Seq fade in: pick COM settings, then play the intro camera and sprite pop. */
void fn_1_22C8(s16 mode, s16 frame)
{
    s32 i;
    s32 j;
    s32 dif;
    s32 pad;

    MgSeqModeChangeOff();
    if (frame == 0) {
        lbl_1_bss_1CC = HuAudFXPlay(0x6A1);
    }
    if (frame >= 30 && frame < 150) {
        for (i = 0; i < 2; i++) {
            CenterM[i].x -= 40.416666666666664;
            CenterM[i].z = 0.0f;
            CenterM[i].y = 150.0f;
            CRotM[i].x = -25.0f;
            CRotM[i].y = -70.0f;
            CRotM[i].z = 0.0f;
            CZoomM[i] = 1586.0f;
        }
    }
    if (frame == 150) {
        for (i = 0; i < 2; i++) {
            if (GwPlayerConf[lbl_1_bss_C4[i]].iscom != 0) {
                pad = -1;
            } else {
                pad = GwPlayerConf[lbl_1_bss_C4[i]].padNo;
            }
            lbl_1_bss_184[0] = pad;
            if (lbl_1_bss_184[0] == -1 && i == 0) {
                lbl_1_bss_1A0[0] = lbl_1_bss_C4[0];
                lbl_1_bss_198[0] = 1;
            } else if (lbl_1_bss_184[0] == -1 && i == 1) {
                lbl_1_bss_1A0[1] = lbl_1_bss_C4[1];
                lbl_1_bss_198[1] = 1;
            }
            if (lbl_1_bss_184[0] == -1) {
                dif = GwPlayerConf[lbl_1_bss_1A0[i]].dif;
                if (i == 0) {
                    lbl_1_bss_1A0[i] = 0;
                } else if (i == 1) {
                    lbl_1_bss_1A0[i] = 1;
                }
            }
            if (dif == 0) {
                lbl_1_bss_190[i] = 60;
                lbl_1_bss_17C[i] = 3;
            } else if (dif == 1) {
                lbl_1_bss_190[i] = 60;
                lbl_1_bss_17C[i] = 2;
            } else if (dif == 2) {
                lbl_1_bss_190[i] = 20;
                lbl_1_bss_17C[i] = 3;
            } else if (dif == 3) {
                lbl_1_bss_190[i] = 20;
                lbl_1_bss_17C[i] = 1;
            }
        }
        lbl_1_data_20[0] = 1;
    } else if (frame == 190) {
        lbl_1_bss_2C[0] = 1;
        for (i = 0; i < 2; i++) {
            lbl_1_data_20[0] = 2;
            lbl_1_data_38[i] += 60;
            lbl_1_data_0[i] = 0;
            Hu3DMotionTimeSet(lbl_1_bss_3E4[i], 0.0f);
            CharMotionShiftSet(lbl_1_bss_1C8[0], lbl_1_bss_3FA[0][1], 0.0f, 8.0f, 0);
        }
    } else if (frame == 230) {
        lbl_1_bss_2C[0] = 0;
        for (i = 0; i < 2; i++) {
            lbl_1_data_20[0] = 2;
            lbl_1_data_38[i] += 60;
            lbl_1_data_0[i] = 0;
            Hu3DMotionTimeSet(lbl_1_bss_3E4[i], 0.0f);
            CharMotionShiftSet(lbl_1_bss_1C8[0], lbl_1_bss_3FA[0][1], 0.0f, 8.0f, 0);
        }
    }
    if (frame >= 290 && frame < 330) {
        for (i = 0; i < 2; i++) {
            CenterM[i].x += 6.375;
            CenterM[i].z = 0.0f;
            CenterM[i].y += 1.25;
            CRotM[i].x -= 0.5;
            CRotM[i].y += 0.75;
            CRotM[i].z = 0.0f;
            CZoomM[i] += 12.85;
        }
    }
    if (frame <= 370 && frame >= 330) {
        CZoomM[0] -= 18.0;
        CZoomM[1] -= 18.0;
        Hu3DCameraPerspectiveSet(3, 20.0f, 20.0f, 25000.0f, lbl_1_data_10C / lbl_1_data_110);
        Hu3DCameraViewportSet(1, lbl_1_bss_50, lbl_1_bss_54, lbl_1_data_10C, lbl_1_data_110, 0.0f, 1.0f);
        Hu3DCameraViewportSet(2, lbl_1_bss_58, lbl_1_data_124, lbl_1_data_128, lbl_1_bss_5C, 0.0f, 1.0f);
        Hu3DCameraScissorSet(1, lbl_1_bss_50, lbl_1_bss_54, lbl_1_data_10C, lbl_1_data_110);
        Hu3DCameraScissorSet(2, lbl_1_bss_58, lbl_1_data_124, lbl_1_data_128, lbl_1_bss_5C);
        if (lbl_1_data_110 > 238.0f) {
            lbl_1_data_110 -= 6.05;
        }
        if (lbl_1_data_124 > 242.0f) {
            lbl_1_data_124 -= 5.95;
        }
        if (lbl_1_bss_5C < 238.0f) {
            lbl_1_bss_5C += 5.95;
        }
        if (frame == 420) {
            for (j = 8; j < 21; j++) {
                Hu3DModelCameraSet(lbl_1_bss_2F8[j], 0);
                Hu3DModelCameraSet(lbl_1_bss_2CE[j], 0);
                Hu3DModelCameraSet(lbl_1_bss_3AA[j], 0);
                Hu3DModelCameraSet(lbl_1_bss_356[j], 0);
                Hu3DModelCameraSet(lbl_1_bss_380[j], 0);
                Hu3DModelCameraSet(lbl_1_bss_32C[j], 0);
                Hu3DModelCameraSet(lbl_1_bss_2A4[j], 0);
                Hu3DModelCameraSet(lbl_1_bss_27A[j], 0);
            }
        }
    }
    if (frame >= 370 && frame <= 390) {
        lbl_1_bss_60 += 0.05;
        HuSprScaleSet(lbl_1_bss_1C0, 0, 1.0f, lbl_1_bss_60);
        HuSprScaleSet(lbl_1_bss_1BC[0], 0, 1.0f, lbl_1_bss_60);
        HuSprScaleSet(lbl_1_bss_1BC[1], 0, 1.0f, lbl_1_bss_60);
    }
    if (frame >= 410) {
        MgSeqModeNext();
        HuAudFXFadeOut(lbl_1_bss_1CC, 1000);
        for (i = 0; i < 2; i++) {
            Hu3DModelAttrSet(lbl_1_bss_3E4[i], 0x40000001);
        }
    }
}

/* Seq start: begin the BGM. */
void fn_1_2EDC(s16 mode, s16 frame)
{
    if (lbl_1_data_104 == -1 && frame == 0) {
        lbl_1_data_104 = HuAudBGMPlay(0x3D);
        lbl_1_data_20[1] = 1;
    }
}

/* Seq main: end the race when a team reaches x = 3200 or the timer runs out. */
void fn_1_2F40(s16 mode, s16 frame)
{
    s32 i;

    lbl_1_bss_8 = 1;
    MgTimerModeOnSet(lbl_1_bss_418, 0);
    HuSprPosSet(lbl_1_bss_1BC[0], 0, lbl_1_data_114[0], lbl_1_data_11C[0]);
    HuSprPosSet(lbl_1_bss_1BC[1], 0, lbl_1_data_114[1], lbl_1_data_11C[1]);
    if (frame == 0) {
        Hu3DModelAttrReset(lbl_1_bss_226[0][0], 1);
        Hu3DModelAttrReset(lbl_1_bss_226[1][0], 1);
        Hu3DModelAttrReset(lbl_1_bss_32A, 0x40000002);
        HuAudFXPlay(0x69E);
        for (i = 0; i < 2; i++) {
            Hu3DModelPosSet(lbl_1_bss_3DC[i], lbl_1_data_30[i] + 200, lbl_1_data_38[i], lbl_1_data_40[i]);
            Hu3DMotionTimeSet(lbl_1_bss_3DC[i], 0.0f);
            Hu3DModelAttrReset(lbl_1_bss_3DC[i], 1);
        }
    }
    if (MgTimerValueGet(lbl_1_bss_418) == 0x3F48) {
        MgTimerModeOnSet(lbl_1_bss_414, 0);
    }
    if (MgTimerDoneCheck(lbl_1_bss_418) == 1) {
        MgSeqModeNext();
    }
    for (i = 0; i < 2; i++) {
        if (lbl_1_data_30[0] == 0xC80 && lbl_1_data_30[1] == 0xC80 && lbl_1_bss_C != 1) {
            MgTimerModeOffSet(lbl_1_bss_418);
            lbl_1_data_108 = frandmod(2);
            lbl_1_data_70[0] = lbl_1_data_108;
            if (lbl_1_data_108 == 2) {
                lbl_1_data_108 = 1;
                lbl_1_data_70[0] = 1;
            }
            lbl_1_bss_C = 1;
            if (lbl_1_bss_198[lbl_1_data_70[0]] == 0 && lbl_1_data_4 > MgTimerValueGet(lbl_1_bss_418) && lbl_1_bss_4 == 0) {
                lbl_1_data_4 = MgTimerValueGet(lbl_1_bss_418);
                MgSeqRecordSet(lbl_1_data_4);
                lbl_1_bss_4 = 1;
            }
            MgSeqModeNext();
        }
        if (lbl_1_data_30[i] == 0xC80 && lbl_1_data_108 < 0) {
            MgTimerModeOffSet(lbl_1_bss_418);
            lbl_1_data_108 = i;
            lbl_1_data_70[0] = i;
            lbl_1_bss_C = 1;
            if (lbl_1_bss_198[lbl_1_data_70[0]] == 0 && lbl_1_data_4 > MgTimerValueGet(lbl_1_bss_418) && lbl_1_bss_4 == 0) {
                lbl_1_data_4 = MgTimerValueGet(lbl_1_bss_418);
                MgSeqRecordSet(lbl_1_data_4);
                lbl_1_bss_4 = 1;
            }
            MgSeqModeNext();
        }
    }
}

/* Seq finish: hide the timer, keep the winner on screen. */
void fn_1_3410(s16 mode, s16 frame)
{
    if (Hu3DMotionTimeGet(lbl_1_bss_3E4[0]) == 0.0f) {
        HuAudFXPlay(0x69C);
    }
    if (Hu3DMotionTimeGet(lbl_1_bss_3E4[1]) == 0.0f) {
        HuAudFXPlay(0x69C);
    }
    if (frame == 0) {
        MgTimerRecordDispOff(lbl_1_bss_414);
        lbl_1_data_20[0] = 0;
        lbl_1_data_20[1] = 0;
    }
    if (lbl_1_data_108 < 3) {
        lbl_1_bss_CC[0] = lbl_1_data_30[0];
        lbl_1_bss_CC[1] = lbl_1_data_30[1];
        Hu3DModelAttrReset(lbl_1_bss_326[lbl_1_data_70[0]], 0x40000002);
        if (lbl_1_bss_3C == 0) {
            HuAudFXPlay(0x69E);
            lbl_1_bss_3C = 1;
        }
    }
    if (lbl_1_data_104 != -1 && (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10)) {
        HuAudSStreamFadeOut(lbl_1_data_104, 1000);
        lbl_1_data_104 = -1;
    }
}

/* Seq pre-win: winner closeup, then fade out. */
void fn_1_35B0(s16 mode, s16 frame)
{
    s32 i;

    lbl_1_data_20[0] = 0;
    lbl_1_data_20[1] = 0;
    if (frame >= 0 && frame <= 60) {
        if (lbl_1_data_70[0] < 3) {
            HuSprPosSet(lbl_1_bss_1BC[lbl_1_data_70[0]], 0, lbl_1_data_114[lbl_1_data_70[0]], lbl_1_data_11C[lbl_1_data_70[0]]);
        }
        if (frame == 0) {
            if (lbl_1_data_70[0] < 3) {
                HuAudFXPlay(0x69D);
                Hu3DMotionTimeSet(lbl_1_bss_3E4[lbl_1_data_70[0]], 0.0f);
                CharMotionShiftSet(lbl_1_bss_1C8[lbl_1_data_70[0]], lbl_1_bss_3FA[lbl_1_data_70[0]][1], 0.0f, 8.0f, 0);
                lbl_1_data_0[lbl_1_data_70[0]] = 0;
            }
        } else if (frame == 1) {
            WipeCreate(2, 0, 60);
            lbl_1_bss_C = 2;
        }
        if (Hu3DMotionTimeGet(lbl_1_bss_3E4[0]) == 0.0f) {
            HuAudFXPlay(0x69C);
        }
        if (Hu3DMotionTimeGet(lbl_1_bss_3E4[1]) == 0.0f) {
            HuAudFXPlay(0x69C);
        }
    } else if (frame == 61) {
        if (lbl_1_data_70[0] < 3) {
            HuSprGrpKill(lbl_1_bss_1C0);
            HuSprKill(lbl_1_bss_1C2);
            HuSprGrpKill(lbl_1_bss_1BC[0]);
            HuSprKill(lbl_1_bss_1BA);
            HuSprGrpKill(lbl_1_bss_1BC[1]);
            HuSprKill(lbl_1_bss_1B8);
        }
        if (lbl_1_bss_4C == 0) {
            for (i = 0; i <= 1; i++) {
                Hu3DModelHookReset(lbl_1_bss_3E4[i]);
            }
            lbl_1_bss_4C = 1;
            Hu3DModelCameraSet(lbl_1_bss_40E[0], 1);
            Hu3DModelCameraSet(lbl_1_bss_40E[1], 2);
        }
        if (lbl_1_data_70[0] == 0) {
            Hu3DCameraPerspectiveSet(3, 20.0f, 20.0f, 25000.0f, 1.2f);
            Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
            Hu3DCameraViewportSet(2, 0.0f, 640.0f, 640.0f, 0.0f, 0.0f, 1.0f);
            Hu3DCameraScissorSet(1, 0, 0, 640, 480);
            Hu3DCameraScissorSet(2, 0, 640, 640, 0);
        } else if (lbl_1_data_70[0] == 1) {
            Hu3DCameraPerspectiveSet(3, 20.0f, 20.0f, 25000.0f, 1.2f);
            Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 0.0f, 0.0f, 1.0f);
            Hu3DCameraViewportSet(2, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
            Hu3DCameraScissorSet(1, 0, 0, 640, 0);
            Hu3DCameraScissorSet(2, 0, 0, 640, 480);
        }
        if (lbl_1_data_70[0] < 3) {
            for (i = 0; i <= 1; i++) {
                CenterM[i].x = 3375.0f;
                CenterM[i].y = 75.0f;
                CenterM[i].z = 0.0f;
                CRotM[i].x = -21.8125f;
                CRotM[i].y = -70.0f;
                CRotM[i].z = 0.0f;
                CZoomM[i] = 1250.0f;
                Hu3DModelCameraSet(lbl_1_bss_3E4[i], 0);
            }
            if (lbl_1_data_70[0] == 0) {
                if (lbl_1_bss_1C8[0] == 7 || lbl_1_bss_1C8[0] == 11 || lbl_1_bss_1C8[0] == 9) {
                    lbl_1_bss_3D8[0] = MODEL_READ(0x26);
                    Hu3DModelPosSet(lbl_1_bss_3D8[0], 2400.0f, 0.0f, 0.0f);
                    Hu3DModelLayerSet(lbl_1_bss_3D8[0], 7);
                    Hu3DModelShadowSet(lbl_1_bss_3D8[0]);
                    Hu3DModelCameraSet(lbl_1_bss_3D8[0], 1);
                } else {
                    lbl_1_bss_3D8[0] = MODEL_READ(0x20);
                    Hu3DModelPosSet(lbl_1_bss_3D8[0], 2400.0f, 0.0f, 0.0f);
                    Hu3DModelLayerSet(lbl_1_bss_3D8[0], 7);
                    Hu3DModelShadowSet(lbl_1_bss_3D8[0]);
                    Hu3DModelCameraSet(lbl_1_bss_3D8[0], 1);
                }
            } else if (lbl_1_data_70[0] == 1) {
                if (lbl_1_bss_1C8[1] == 7 || lbl_1_bss_1C8[1] == 11 || lbl_1_bss_1C8[1] == 9) {
                    lbl_1_bss_3D8[1] = MODEL_READ(0x27);
                    Hu3DModelPosSet(lbl_1_bss_3D8[1], 2400.0f, 0.0f, 0.0f);
                    Hu3DModelLayerSet(lbl_1_bss_3D8[1], 7);
                    Hu3DModelShadowSet(lbl_1_bss_3D8[1]);
                    Hu3DModelCameraSet(lbl_1_bss_3D8[1], 2);
                } else {
                    lbl_1_bss_3D8[1] = MODEL_READ(0x21);
                    Hu3DModelPosSet(lbl_1_bss_3D8[1], 2400.0f, 0.0f, 0.0f);
                    Hu3DModelLayerSet(lbl_1_bss_3D8[1], 7);
                    Hu3DModelShadowSet(lbl_1_bss_3D8[1]);
                    Hu3DModelCameraSet(lbl_1_bss_3D8[1], 2);
                }
            }
            Hu3DModelPosSet(lbl_1_bss_40E[lbl_1_data_70[0]], 3390.0f, 5.0f, 0.0f);
            Hu3DModelRotSet(lbl_1_bss_40E[lbl_1_data_70[0]], 0.0f, -70.0f, 0.0f);
            CharMotionSet(lbl_1_bss_1C8[lbl_1_data_70[0]], CharMotionCreate(lbl_1_bss_1C8[lbl_1_data_70[0]], 0xB00000));
        }
        if (lbl_1_data_70[0] == 3) {
            for (i = 0; i < 2; i++) {
                Hu3DModelCameraSet(lbl_1_bss_3E4[i], 0);
                Hu3DModelPosSet(lbl_1_bss_40E[i], lbl_1_bss_CC[i], lbl_1_data_38[i], lbl_1_data_40[i]);
                Hu3DModelRotSet(lbl_1_bss_40E[i], 0.0f, -45.0f, 0.0f);
                CharMotionSet(lbl_1_bss_1C8[i], CharMotionCreate(lbl_1_bss_1C8[i], 0xB00000));
                CenterM[i].x -= 120.0;
            }
            if (lbl_1_bss_1C8[0] == 7 || lbl_1_bss_1C8[0] == 11 || lbl_1_bss_1C8[0] == 9) {
                lbl_1_bss_3D4[0] = MODEL_READ(0x28);
                Hu3DModelLayerSet(lbl_1_bss_3D4[0], 7);
                Hu3DModelShadowSet(lbl_1_bss_3D4[0]);
            } else {
                lbl_1_bss_3D4[0] = MODEL_READ(0x22);
                Hu3DModelLayerSet(lbl_1_bss_3D4[0], 7);
                Hu3DModelShadowSet(lbl_1_bss_3D4[0]);
            }
            Hu3DModelPosSet(lbl_1_bss_3D4[0], lbl_1_bss_CC[0] - 200, 0.0f, 0.0f);
            if (lbl_1_bss_1C8[1] == 7 || lbl_1_bss_1C8[1] == 11 || lbl_1_bss_1C8[1] == 9) {
                lbl_1_bss_3D4[1] = MODEL_READ(0x29);
                Hu3DModelLayerSet(lbl_1_bss_3D4[1], 7);
                Hu3DModelShadowSet(lbl_1_bss_3D4[1]);
            } else {
                lbl_1_bss_3D4[1] = MODEL_READ(0x23);
                Hu3DModelLayerSet(lbl_1_bss_3D4[1], 7);
                Hu3DModelShadowSet(lbl_1_bss_3D4[1]);
            }
            Hu3DModelPosSet(lbl_1_bss_3D4[1], lbl_1_bss_CC[1] - 200, 0.0f, 0.0f);
            Hu3DModelCameraSet(lbl_1_bss_3D4[0], 1);
            Hu3DModelCameraSet(lbl_1_bss_3D4[1], 2);
        }
    } else if (frame == 62) {
        WipeCreate(1, 5, 60);
        if (lbl_1_bss_4 == 1) {
            MgTimerRecordSet(lbl_1_bss_418, -1);
        }
    }
    if (lbl_1_bss_4 == 1 && frame > 240) {
        MgSeqModeNext();
    } else if (lbl_1_bss_4 == 0 && frame > 180) {
        MgSeqModeNext();
    }
}

/* Seq winner: celebrate and award the 10 coin bonus to the winning team. */
void fn_1_450C(s16 mode, s16 frame)
{
    s16 none = -1;
    s32 i;

    if (frame == 1) {
        if (lbl_1_data_70[0] == 0) {
            CharFXPlay(lbl_1_bss_1C8[0], 0x1FF);
            CharMotionShiftSet(lbl_1_bss_1C8[0], lbl_1_bss_3FA[0][3], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_1C8[1], lbl_1_bss_3FA[1][4], 0.0f, 8.0f, 0);
            for (i = 0; i < 4; i++) {
                if (GwPlayerConf[i].grp == 0) {
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[i].mgCoinBonus = 10;
                    }
                    GMesCreate(4, 3, GwPlayerConf[i].charNo, none, none, none, none, none, none, none);
                }
            }
            HuAudJinglePlay(0x68);
        } else if (lbl_1_data_70[0] == 1) {
            CharFXPlay(lbl_1_bss_1C8[1], 0x1FF);
            CharMotionShiftSet(lbl_1_bss_1C8[1], lbl_1_bss_3FA[1][3], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_1C8[0], lbl_1_bss_3FA[0][4], 0.0f, 8.0f, 0);
            for (i = 0; i < 4; i++) {
                if (GwPlayerConf[i].grp == 1) {
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[i].mgCoinBonus = 10;
                    }
                    GMesCreate(4, 3, GwPlayerConf[i].charNo, none, none, none, none, none, none, none);
                }
            }
            HuAudJinglePlay(0x68);
        } else {
            GMesCreate(2, 2);
            CharMotionShiftSet(lbl_1_bss_1C8[0], lbl_1_bss_3FA[0][4], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_1C8[1], lbl_1_bss_3FA[1][4], 0.0f, 8.0f, 0);
            HuAudJinglePlay(0x6A);
        }
        GWMgRecordSet(10, lbl_1_data_4);
    }
}

/* Team t pressed the right button: start the hop and mark the tile used. */
#define TEAM_HOP_OK(t, tileHide)                                                                  \
    do {                                                                                          \
        lbl_1_data_8[t] = 1;                                                                      \
        Hu3DModelAttrSet(lbl_1_bss_226[t][lbl_1_data_58[t]], 1);                                  \
        Hu3DModelAttrReset(tileHide[lbl_1_data_58[t]], 1);                                        \
        Hu3DModelPosSet(lbl_1_bss_3DC[t], lbl_1_data_30[t] + 200, lbl_1_data_38[t], lbl_1_data_40[t]); \
        Hu3DMotionTimeSet(lbl_1_bss_3DC[t], 0.0f);                                                \
        Hu3DModelAttrReset(lbl_1_bss_3DC[t], 1);                                                  \
        lbl_1_data_10[t] = 1;                                                                     \
        lbl_1_data_8C[t] = 1;                                                                     \
        lbl_1_data_20[t] = 2;                                                                     \
    } while (0)

/* Team t pressed a wrong button: the runner stumbles. */
#define TEAM_HOP_MISS(t)                                                                          \
    do {                                                                                          \
        lbl_1_data_8[t] = 1;                                                                      \
        lbl_1_data_48[t] = 1;                                                                     \
        Hu3DModelAttrSet(lbl_1_bss_226[t][lbl_1_data_58[t]], 1);                                  \
        lbl_1_data_20[t] = 2;                                                                     \
    } while (0)

/* Per frame object: input for both teams, COM presses, hop bookkeeping, camera masks. */
void fn_1_4878(OMOBJ *obj)
{
    s32 rnd;
    s32 i;

    if (Hu3DMotionTimeGet(lbl_1_bss_3E4[0]) == 0.0f && lbl_1_data_20[0] == 1) {
        HuAudFXPlay(0x69C);
    }
    if (Hu3DMotionTimeGet(lbl_1_bss_3E4[1]) == 0.0f && lbl_1_data_20[1] == 1) {
        HuAudFXPlay(0x69C);
    }
    /* Team 0, human */
    if (lbl_1_data_8[0] == 0 && lbl_1_bss_C == 0 && lbl_1_bss_198[0] == 0 && lbl_1_data_0[0] == -1
        && MgSeqModeGet() == MGSEQ_MODE_MAIN && !(HuPadBtnDown[lbl_1_bss_1C4[0]] & 8)
        && !(HuPadBtnDown[lbl_1_bss_1C4[0]] & 4) && !(HuPadBtnDown[lbl_1_bss_1C4[0]] & 0x10)
        && !(HuPadBtnDown[lbl_1_bss_1C4[0]] & 1) && !(HuPadBtnDown[lbl_1_bss_1C4[0]] & 2)
        && !(HuPadBtnDown[lbl_1_bss_1C4[0]] & 0x1000)) {
        if ((lbl_1_data_EC[lbl_1_bss_D4[0][lbl_1_data_58[0]]] & 0x40) && (HuPadBtnDown[lbl_1_bss_1C4[0]] & 0x4000)) {
            TEAM_HOP_OK(0, lbl_1_bss_2A4);
        } else if ((lbl_1_data_EC[lbl_1_bss_D4[0][lbl_1_data_58[0]]] & 0x20) && (HuPadBtnDown[lbl_1_bss_1C4[0]] & 0x2000)) {
            TEAM_HOP_OK(0, lbl_1_bss_2A4);
        } else if (HuPadBtnDown[lbl_1_bss_1C4[0]] != 0
            && HuPadBtnDown[lbl_1_bss_1C4[0]] != lbl_1_data_EC[lbl_1_bss_D4[0][lbl_1_data_58[0]]]) {
            TEAM_HOP_MISS(0);
        } else if (HuPadBtnDown[lbl_1_bss_1C4[0]] & lbl_1_data_EC[lbl_1_bss_D4[0][lbl_1_data_58[0]]]) {
            TEAM_HOP_OK(0, lbl_1_bss_2A4);
        }
    }
    /* Team 1, human */
    if (lbl_1_data_8[1] == 0 && lbl_1_bss_C == 0 && lbl_1_bss_198[1] == 0 && lbl_1_data_0[1] == -1
        && MgSeqModeGet() == MGSEQ_MODE_MAIN && !(HuPadBtnDown[lbl_1_bss_1C4[1]] & 8)
        && !(HuPadBtnDown[lbl_1_bss_1C4[1]] & 4) && !(HuPadBtnDown[lbl_1_bss_1C4[1]] & 0x10)
        && !(HuPadBtnDown[lbl_1_bss_1C4[1]] & 1) && !(HuPadBtnDown[lbl_1_bss_1C4[1]] & 2)
        && !(HuPadBtnDown[lbl_1_bss_1C4[1]] & 0x1000)) {
        if ((lbl_1_data_EC[lbl_1_bss_D4[1][lbl_1_data_58[1]]] & 0x40) && (HuPadBtnDown[lbl_1_bss_1C4[1]] & 0x4000)) {
            TEAM_HOP_OK(1, lbl_1_bss_27A);
        } else if ((lbl_1_data_EC[lbl_1_bss_D4[1][lbl_1_data_58[1]]] & 0x20) && (HuPadBtnDown[lbl_1_bss_1C4[1]] & 0x2000)) {
            TEAM_HOP_OK(1, lbl_1_bss_27A);
        } else if (HuPadBtnDown[lbl_1_bss_1C4[1]] != 0
            && HuPadBtnDown[lbl_1_bss_1C4[1]] != lbl_1_data_EC[lbl_1_bss_D4[1][lbl_1_data_58[1]]]) {
            TEAM_HOP_MISS(1);
        } else if (HuPadBtnDown[lbl_1_bss_1C4[1]] & lbl_1_data_EC[lbl_1_bss_D4[1][lbl_1_data_58[1]]]) {
            TEAM_HOP_OK(1, lbl_1_bss_27A);
        }
    }
    /* Team 0, COM */
    if (lbl_1_data_8[0] == 0 && lbl_1_bss_C == 0 && lbl_1_bss_198[0] == 1 && lbl_1_data_0[0] == -1
        && MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        if (lbl_1_data_60[0] == 0) {
            lbl_1_data_60[0] = 1;
        } else if (lbl_1_data_60[0] < lbl_1_bss_190[0]) {
            lbl_1_data_60[0]++;
        } else if (lbl_1_data_60[0] >= lbl_1_bss_190[0]) {
            rnd = frandmod(20);
            if (rnd < 6 || rnd >= lbl_1_bss_17C[0] + 6) {
                TEAM_HOP_OK(0, lbl_1_bss_2A4);
                lbl_1_data_60[0] = 0;
            } else {
                TEAM_HOP_MISS(0);
                lbl_1_data_60[0] = 20;
            }
        }
    }
    /* Team 1, COM */
    if (lbl_1_data_8[1] == 0 && lbl_1_bss_C == 0 && lbl_1_bss_198[1] == 1 && lbl_1_data_0[1] == -1
        && MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        if (lbl_1_data_60[1] == 0) {
            lbl_1_data_60[1] = 1;
        } else if (lbl_1_data_60[1] < lbl_1_bss_190[1]) {
            lbl_1_data_60[1]++;
        } else if (lbl_1_data_60[1] >= lbl_1_bss_190[1]) {
            rnd = frandmod(20);
            if (rnd < 6 || rnd >= lbl_1_bss_17C[1] + 6) {
                TEAM_HOP_OK(1, lbl_1_bss_27A);
                lbl_1_data_60[1] = 0;
            } else {
                TEAM_HOP_MISS(1);
                lbl_1_data_60[1] = 20;
            }
        }
    }
    /* A hop animation that reached its end releases the team. */
    if (lbl_1_data_8[0] == 1) {
        if (Hu3DMotionMotionMaxTimeGet(lbl_1_bss_3E4[0]) == Hu3DMotionTimeGet(lbl_1_bss_3E4[0])) {
            lbl_1_data_0[0] = 0;
            lbl_1_data_8[0]++;
            CharMotionShiftSet(lbl_1_bss_1C8[0], lbl_1_bss_3FA[0][1], 0.0f, 8.0f, 0);
        }
    }
    if (lbl_1_data_8[1] == 1) {
        if (Hu3DMotionMotionMaxTimeGet(lbl_1_bss_3E4[1]) == Hu3DMotionTimeGet(lbl_1_bss_3E4[1])) {
            lbl_1_data_0[1] = 0;
            lbl_1_data_8[1]++;
            CharMotionShiftSet(lbl_1_bss_1C8[1], lbl_1_bss_3FA[1][1], 0.0f, 8.0f, 0);
        }
    }
    if (lbl_1_data_0[0] >= 0) {
        fn_1_66A8();
        if (lbl_1_data_20[0] == 2) {
            HuAudFXPlay(0x69D);
            lbl_1_data_20[0] = 0;
        }
    }
    if (lbl_1_data_0[1] >= 0) {
        fn_1_7AA8();
        if (lbl_1_data_20[1] == 2) {
            HuAudFXPlay(0x69D);
            lbl_1_data_20[1] = 0;
        }
    }
    /* Show the finish models only to the camera of the team that got there first. */
    if (lbl_1_data_30[0] == 600) {
        if (lbl_1_data_C4[1] != 1) {
            Hu3DModelCameraSet(lbl_1_bss_32A, 2);
            Hu3DModelCameraSet(lbl_1_bss_3F8, 2);
            Hu3DModelCameraSet(lbl_1_bss_1CE[0], 0);
        } else {
            Hu3DModelCameraSet(lbl_1_bss_32A, 0);
            Hu3DModelCameraSet(lbl_1_bss_3F8, 0);
            Hu3DModelCameraSet(lbl_1_bss_1CE[0], 0);
        }
        lbl_1_data_C4[0] = 1;
    }
    if (lbl_1_data_30[1] == 600) {
        if (lbl_1_data_C4[0] != 1) {
            Hu3DModelCameraSet(lbl_1_bss_32A, 1);
            Hu3DModelCameraSet(lbl_1_bss_3F8, 1);
            Hu3DModelCameraSet(lbl_1_bss_1CE[1], 0);
        } else {
            Hu3DModelCameraSet(lbl_1_bss_32A, 0);
            Hu3DModelCameraSet(lbl_1_bss_3F8, 0);
            Hu3DModelCameraSet(lbl_1_bss_1CE[1], 0);
        }
        lbl_1_data_C4[1] = 1;
    }
    if (lbl_1_data_30[0] == 2000 && lbl_1_data_E4[1] != 0) {
        for (i = 0; i < 3; i++) {
            Hu3DModelCameraSet(lbl_1_bss_3E8[i], 2);
        }
        lbl_1_data_E4[0] = 0;
    } else {
        for (i = 0; i < 3; i++) {
            Hu3DModelCameraSet(lbl_1_bss_3E8[i], 3);
        }
    }
    if (lbl_1_data_30[1] == 2000 && lbl_1_data_E4[0] != 0) {
        for (rnd = 0; rnd < 3; rnd++) {
            Hu3DModelCameraSet(lbl_1_bss_3E8[rnd], 1);
        }
        lbl_1_data_E4[1] = 0;
    } else {
        for (rnd = 0; rnd < 3; rnd++) {
            Hu3DModelCameraSet(lbl_1_bss_3E8[rnd], 3);
        }
    }
    /* Free the track piece a runner has passed. */
    if (lbl_1_data_30[0] == lbl_1_data_D4[0] && lbl_1_data_30[0] < 3000) {
        Hu3DModelKill(lbl_1_bss_2F8[lbl_1_data_DC[0]]);
        Hu3DModelKill(lbl_1_bss_2A4[lbl_1_data_DC[0]]);
        if (lbl_1_data_DC[0] % 2 == 0) {
            Hu3DModelCameraSet(lbl_1_bss_3AA[lbl_1_data_DC[0]], 0);
        } else if (lbl_1_data_DC[0] % 2 == 1) {
            Hu3DModelCameraSet(lbl_1_bss_380[lbl_1_data_DC[0]], 0);
        }
        lbl_1_data_DC[0]++;
        lbl_1_data_D4[0] += 200;
    }
    if (lbl_1_data_30[1] == lbl_1_data_D4[1] && lbl_1_data_30[1] < 3000) {
        Hu3DModelKill(lbl_1_bss_2CE[lbl_1_data_DC[1]]);
        Hu3DModelKill(lbl_1_bss_27A[lbl_1_data_DC[1]]);
        if (lbl_1_data_DC[1] % 2 == 0) {
            Hu3DModelCameraSet(lbl_1_bss_356[lbl_1_data_DC[1]], 0);
        } else if (lbl_1_data_DC[1] % 2 == 1) {
            Hu3DModelCameraSet(lbl_1_bss_32C[lbl_1_data_DC[1]], 0);
        }
        lbl_1_data_DC[1]++;
        lbl_1_data_D4[1] += 200;
    }
    if (lbl_1_data_30[0] == lbl_1_data_98 && lbl_1_data_9C[1] != 1) {
        lbl_1_data_9C[0] = 1;
    } else {
        Hu3DModelCameraSet(lbl_1_bss_3F6, 3);
        Hu3DModelCameraSet(lbl_1_bss_326[0], 1);
        Hu3DModelCameraSet(lbl_1_bss_326[1], 2);
        Hu3DModelCameraSet(lbl_1_bss_324, 3);
    }
    if (lbl_1_data_30[1] == lbl_1_data_98 && lbl_1_data_9C[0] != 1) {
        lbl_1_data_9C[1] = 1;
    } else {
        Hu3DModelCameraSet(lbl_1_bss_3F6, 3);
        Hu3DModelCameraSet(lbl_1_bss_326[1], 2);
        Hu3DModelCameraSet(lbl_1_bss_326[0], 1);
        Hu3DModelCameraSet(lbl_1_bss_324, 3);
    }
}

/* Hop animation of team 0: arc during the first 30 frames, then land or stumble. */
void fn_1_66A8(void)
{

    if (lbl_1_data_30[0] <= 3200 && lbl_1_bss_8 == 1 && 15.0 <= Hu3DMotionTimeGet(lbl_1_bss_3DC[0])
        && lbl_1_data_8C[0] == 1 && lbl_1_data_10[0] == 1) {
        lbl_1_data_10[0] = 0;
        lbl_1_data_58[0]++;
    }
    if (lbl_1_data_0[0] >= 0) {
        if (lbl_1_data_0[0] < 30) {
            if (lbl_1_data_48[0] == 1) {
                Hu3DModelAttrReset(lbl_1_bss_2F8[lbl_1_data_58[0]], 0x40000002);
                if (lbl_1_data_28[0] == 0) {
                    HuAudFXPlay(0x69F);
                    lbl_1_data_28[0] = 1;
                }
            }
            if (lbl_1_bss_2C[0] == 1) {
                Hu3DModelPosSet(lbl_1_bss_3E4[0],
                    lbl_1_data_30[0] + 275.0 * sin(M_PI * (90.0 * (lbl_1_data_0[0] / 30.0)) / 180.0), (lbl_1_data_38[0] + 110.0 * sin(M_PI * (180.0 * (lbl_1_data_0[0] / 30.0)) / 180.0)),
                    lbl_1_data_40[0]);
            } else if (lbl_1_bss_C == 1) {
                Hu3DModelPosSet(lbl_1_bss_3E4[0],
                    lbl_1_data_30[0] + 200.0 * sin(M_PI * (90.0 * (lbl_1_data_0[0] / 30.0)) / 180.0), (lbl_1_data_38[0] + 50.0 * sin(M_PI * (180.0 * (lbl_1_data_0[0] / 30.0)) / 180.0)),
                    lbl_1_data_40[0]);
            } else {
                Hu3DModelPosSet(lbl_1_bss_3E4[0],
                    lbl_1_data_30[0] + 200.0 * sin(M_PI * (90.0 * (lbl_1_data_0[0] / 30.0)) / 180.0), (lbl_1_data_38[0] + 110.0 * sin(M_PI * (180.0 * (lbl_1_data_0[0] / 30.0)) / 180.0)),
                    lbl_1_data_40[0]);
            }
            CenterM[0].x += 7.0;
            if (lbl_1_data_48[0] == 0 && lbl_1_bss_8 == 1) {
                lbl_1_data_114[0] += 0.6;
            }
            if (lbl_1_data_48[0] == 1 && lbl_1_data_0[0] == 15) {
                CharMotionShiftSet(lbl_1_bss_1C8[0], lbl_1_bss_3FA[0][2], 0.0f, 8.0f, 0);
            }
        }
        lbl_1_data_0[0]++;
        if (lbl_1_data_0[0] >= 30) {
            if (lbl_1_data_48[0] == 0) {
                if (lbl_1_bss_2C[0] == 1) {
                    lbl_1_data_30[0] += 275;
                } else {
                    lbl_1_data_30[0] += 200;
                }
                CharMotionShiftSet(lbl_1_bss_1C8[0], lbl_1_bss_3FA[0][0], 0.0f, 8.0f, 0);
                Hu3DModelPosSet(lbl_1_bss_3E4[0], lbl_1_data_30[0], lbl_1_data_38[0], lbl_1_data_40[0]);
                if (lbl_1_data_30[0] >= -800) {
                    Hu3DMotionTimeSet(lbl_1_bss_3E4[0], 30.0f);
                    Hu3DModelAttrReset(lbl_1_bss_3E4[0], 0x40000002);
                    Hu3DModelAttrReset(lbl_1_bss_226[0][lbl_1_data_58[0]], 1);
                    if (lbl_1_data_30[0] < 3200) {
                        Hu3DModelPosSet(lbl_1_bss_3DC[0], lbl_1_data_30[0] + 200, lbl_1_data_38[0], lbl_1_data_40[0]);
                        Hu3DMotionTimeSet(lbl_1_bss_3DC[0], 0.0f);
                        Hu3DModelAttrReset(lbl_1_bss_3DC[0], 1);
                    }
                    if (lbl_1_bss_8 == 1) {
                        lbl_1_data_114[0] += 2.0;
                        lbl_1_bss_A0[0].x += 200.0;
                        lbl_1_bss_A0[0].y = 8000.0f;
                        lbl_1_bss_A0[0].z = -200.0f;
                        lbl_1_bss_88.x = 0.0f;
                        lbl_1_bss_88.y = 1.0f;
                        lbl_1_bss_88.z = 0.0f;
                        lbl_1_bss_70.x += 200.0;
                        lbl_1_bss_70.y = 0.0f;
                        lbl_1_bss_70.z = -0.1f;
                        Hu3DShadowMultiPosSet(lbl_1_bss_A0, &lbl_1_bss_88, &lbl_1_bss_70, 1);
                    }
                    CenterM[0].x -= 10.0;
                }
                lbl_1_data_0[0] = -1;
                lbl_1_data_8[0] = 0;
                lbl_1_data_20[0] = 1;
                if (lbl_1_data_30[0] >= lbl_1_data_A4[0] && lbl_1_data_8C[0] == 1 && lbl_1_data_84[0] < 21) {
                    fn_1_9DEC();
                }
                if (lbl_1_data_8C[0] == 1) {
                    lbl_1_data_8C[0] = 0;
                }
            } else {
                if (lbl_1_data_18[0] == 0) {
                    CharFXPlay(lbl_1_bss_1C8[0], 0x1FE);
                    lbl_1_data_18[0] = 1;
                }
                if (lbl_1_data_0[0] >= 150) {
                    lbl_1_data_28[0] = 0;
                    lbl_1_data_18[0] = 0;
                    lbl_1_data_50[0] = 0;
                    lbl_1_data_48[0] = 0;
                    lbl_1_data_38[0] = 20;
                    Hu3DModelPosSet(lbl_1_bss_3E4[0], lbl_1_data_30[0], lbl_1_data_38[0], lbl_1_data_40[0]);
                    Hu3DMotionTimeSet(lbl_1_bss_3E4[0], 0.0f);
                    Hu3DModelAttrReset(lbl_1_bss_3E4[0], 0x40000002);
                    lbl_1_data_0[0] = -1;
                    lbl_1_data_8[0] = 0;
                    Hu3DModelAttrReset(lbl_1_bss_2F8[lbl_1_data_58[0]], 0x40000004);
                    Hu3DMotionTimeSet(lbl_1_bss_2F8[lbl_1_data_58[0]], 0.0f);
                    Hu3DModelAttrSet(lbl_1_bss_2F8[lbl_1_data_58[0]], 0x40000002);
                    Hu3DModelAttrReset(lbl_1_bss_226[0][lbl_1_data_58[0]], 1);
                    if (lbl_1_data_30[0] < 3200) {
                        Hu3DModelPosSet(lbl_1_bss_3DC[0], lbl_1_data_30[0] + 200, lbl_1_data_38[0], lbl_1_data_40[0]);
                        Hu3DMotionTimeSet(lbl_1_bss_3DC[0], 0.0f);
                        Hu3DModelAttrReset(lbl_1_bss_3DC[0], 1);
                    }
                    lbl_1_bss_34 = 0;
                } else if (lbl_1_data_0[0] < 90) {
                    lbl_1_data_50[0] -= 40;
                    Hu3DModelPosSet(lbl_1_bss_3E4[0], lbl_1_data_30[0] + 200, lbl_1_data_38[0] + lbl_1_data_50[0],
                        lbl_1_data_40[0]);
                    if (lbl_1_bss_198[0] == 0 && lbl_1_data_0[0] < 60) {
                        omVibrate(lbl_1_bss_C4[0], 20, 7, 3);
                    }
                } else if (lbl_1_data_0[0] == 120) {
                    Hu3DModelShadowDispOn(lbl_1_bss_3E4[0]);
                    lbl_1_data_20[0] = 1;
                    lbl_1_data_50[0] = 0;
                    lbl_1_data_38[0] = 900;
                    Hu3DModelPosSet(lbl_1_bss_3E4[0], lbl_1_data_30[0], lbl_1_data_38[0], lbl_1_data_40[0]);
                    if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
                        CenterM[0].x += 3.0;
                    }
                } else if (lbl_1_data_0[0] >= 89 && lbl_1_data_0[0] <= 119) {
                    Hu3DModelShadowDispOff(lbl_1_bss_3E4[0]);
                    CharMotionShiftSet(lbl_1_bss_1C8[0], lbl_1_bss_3FA[0][0], 0.0f, 8.0f, 0);
                    Hu3DModelAttrSet(lbl_1_bss_2F8[lbl_1_data_58[0]], 0x40000004);
                    CenterM[0].x -= 7.0;
                } else if (lbl_1_data_0[0] > 120 && lbl_1_data_0[0] < 150) {
                    lbl_1_data_50[0] -= 30;
                    Hu3DModelPosSet(lbl_1_bss_3E4[0], lbl_1_data_30[0], lbl_1_data_38[0] + lbl_1_data_50[0],
                        lbl_1_data_40[0]);
                }
            }
        }
    }
}

/* Hop animation of team 1: arc during the first 30 frames, then land or stumble. */
void fn_1_7AA8(void)
{

    if (lbl_1_data_30[1] <= 3200 && lbl_1_bss_8 == 1 && 15.0 <= Hu3DMotionTimeGet(lbl_1_bss_3DC[1])
        && lbl_1_data_8C[1] == 1 && lbl_1_data_10[1] == 1) {
        lbl_1_data_10[1] = 0;
        lbl_1_data_58[1]++;
    }
    if (lbl_1_data_0[1] >= 0) {
        if (lbl_1_data_0[1] < 30) {
            if (lbl_1_data_48[1] == 1) {
                Hu3DModelAttrReset(lbl_1_bss_2CE[lbl_1_data_58[1]], 0x40000002);
                if (lbl_1_data_28[1] == 0) {
                    HuAudFXPlay(0x69F);
                    lbl_1_data_28[1] = 1;
                }
            }
            Hu3DModelPosSet(lbl_1_bss_3E4[1],
                lbl_1_data_30[1] + 200.0 * sin(M_PI * (90.0 * (lbl_1_data_0[1] / 30.0)) / 180.0), (lbl_1_data_38[1] + 110.0 * sin(M_PI * (180.0 * (lbl_1_data_0[1] / 30.0)) / 180.0)),
                lbl_1_data_40[1]);
            CenterM[1].x += 7.0;
            if (lbl_1_data_48[1] == 0 && lbl_1_bss_8 == 1) {
                lbl_1_data_114[1] += 0.6;
            }
            if (lbl_1_data_48[1] == 1 && lbl_1_data_0[1] == 15) {
                CharMotionShiftSet(lbl_1_bss_1C8[1], lbl_1_bss_3FA[1][2], 0.0f, 8.0f, 0);
            }
        }
        lbl_1_data_0[1]++;
        if (lbl_1_data_0[1] >= 30) {
            if (lbl_1_data_48[1] == 0) {
                lbl_1_data_30[1] += 200;
                CharMotionShiftSet(lbl_1_bss_1C8[1], lbl_1_bss_3FA[1][0], 0.0f, 8.0f, 0);
                lbl_1_data_0[1] = -1;
                lbl_1_data_8[1] = 0;
                if (lbl_1_data_30[1] >= -800) {
                    Hu3DModelPosSet(lbl_1_bss_3E4[1], lbl_1_data_30[1], lbl_1_data_38[1], lbl_1_data_40[1]);
                    Hu3DMotionTimeSet(lbl_1_bss_3E4[1], 30.0f);
                    Hu3DModelAttrReset(lbl_1_bss_3E4[1], 0x40000002);
                    Hu3DModelAttrReset(lbl_1_bss_226[1][lbl_1_data_58[1]], 1);
                    if (lbl_1_data_30[1] < 3200) {
                        Hu3DModelPosSet(lbl_1_bss_3DC[1], lbl_1_data_30[1] + 200, lbl_1_data_38[1], lbl_1_data_40[1]);
                        Hu3DMotionTimeSet(lbl_1_bss_3DC[1], 0.0f);
                        Hu3DModelAttrReset(lbl_1_bss_3DC[1], 1);
                    }
                    CenterM[1].x -= 10.0;
                    lbl_1_data_20[1] = 1;
                    if (lbl_1_bss_8 == 1) {
                        lbl_1_data_114[1] += 2.0;
                        lbl_1_bss_94.x += 200.0;
                        lbl_1_bss_94.y = 8000.0f;
                        lbl_1_bss_94.z = -200.0f;
                        lbl_1_bss_88.x = 0.0f;
                        lbl_1_bss_88.y = 1.0f;
                        lbl_1_bss_88.z = 0.0f;
                        lbl_1_bss_64.x += 200.0;
                        lbl_1_bss_64.y = 0.0f;
                        lbl_1_bss_64.z = -0.1f;
                        Hu3DShadowMultiPosSet(&lbl_1_bss_94, &lbl_1_bss_88, &lbl_1_bss_64, 2);
                    }
                    if (lbl_1_data_30[1] >= lbl_1_data_A4[1] && lbl_1_data_8C[1] == 1 && lbl_1_data_84[1] < 21) {
                        fn_1_9F3C();
                    }
                    if (lbl_1_data_8C[1] == 1) {
                        lbl_1_data_8C[1] = 0;
                    }
                }
            } else {
                if (lbl_1_data_18[1] == 0) {
                    CharFXPlay(lbl_1_bss_1C8[1], 0x1FE);
                    lbl_1_data_18[1] = 1;
                }
                if (lbl_1_data_0[1] >= 150) {
                    lbl_1_data_28[1] = 0;
                    lbl_1_data_18[1] = 0;
                    lbl_1_data_0[1] = -1;
                    lbl_1_data_8[1] = 0;
                    lbl_1_data_50[1] = 0;
                    lbl_1_data_48[1] = 0;
                    lbl_1_data_38[1] = 20;
                    Hu3DModelPosSet(lbl_1_bss_3E4[1], lbl_1_data_30[1], lbl_1_data_38[1], lbl_1_data_40[1]);
                    Hu3DMotionTimeSet(lbl_1_bss_3E4[1], 0.0f);
                    Hu3DModelAttrReset(lbl_1_bss_3E4[1], 0x40000002);
                    Hu3DModelAttrReset(lbl_1_bss_2CE[lbl_1_data_58[1]], 0x40000004);
                    Hu3DMotionTimeSet(lbl_1_bss_2CE[lbl_1_data_58[1]], 0.0f);
                    Hu3DModelAttrSet(lbl_1_bss_2CE[lbl_1_data_58[1]], 0x40000002);
                    Hu3DModelAttrReset(lbl_1_bss_226[1][lbl_1_data_58[1]], 1);
                    if (lbl_1_data_30[1] < 3200) {
                        Hu3DModelPosSet(lbl_1_bss_3DC[1], lbl_1_data_30[1] + 200, lbl_1_data_38[1], lbl_1_data_40[1]);
                        Hu3DMotionTimeSet(lbl_1_bss_3DC[1], 0.0f);
                        Hu3DModelAttrReset(lbl_1_bss_3DC[1], 1);
                    }
                    lbl_1_bss_38 = 0;
                } else if (lbl_1_data_0[1] < 90) {
                    lbl_1_data_50[1] -= 40;
                    Hu3DModelPosSet(lbl_1_bss_3E4[1], lbl_1_data_30[1] + 200, lbl_1_data_38[1] + lbl_1_data_50[1],
                        lbl_1_data_40[1]);
                    if (lbl_1_bss_198[1] == 0 && lbl_1_data_0[1] < 60) {
                        omVibrate(lbl_1_bss_C4[1], 20, 7, 3);
                    }
                } else if (lbl_1_data_0[1] == 120) {
                    Hu3DModelShadowDispOn(lbl_1_bss_3E4[1]);
                    lbl_1_data_20[1] = 1;
                    lbl_1_data_50[1] = 0;
                    lbl_1_data_38[1] = 900;
                    Hu3DModelPosSet(lbl_1_bss_3E4[1], lbl_1_data_30[1], lbl_1_data_38[1], lbl_1_data_40[1]);
                    if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
                        CenterM[1].x += 3.0;
                    }
                } else if (lbl_1_data_0[1] >= 89 && lbl_1_data_0[1] <= 119) {
                    Hu3DModelShadowDispOff(lbl_1_bss_3E4[1]);
                    CharMotionShiftSet(lbl_1_bss_1C8[1], lbl_1_bss_3FA[1][0], 0.0f, 8.0f, 0);
                    Hu3DModelAttrSet(lbl_1_bss_2CE[lbl_1_data_58[1]], 0x40000004);
                    CenterM[1].x -= 7.0;
                } else if (lbl_1_data_0[1] > 120 && lbl_1_data_0[1] < 150) {
                    lbl_1_data_50[1] -= 30;
                    Hu3DModelPosSet(lbl_1_bss_3E4[1], lbl_1_data_30[1], lbl_1_data_38[1] + lbl_1_data_50[1],
                        lbl_1_data_40[1]);
                }
            }
        }
    }
}

/* Unused: hide a tile model at its track x. */
void fn_1_8A78(s16 model, s32 idx)
{
    Hu3DModelLayerSet(model, 5);
    Hu3DModelAttrSet(model, 1);
    Hu3DModelPosSet(model, lbl_1_data_78[idx], 1.0f, 0.0f);
}

void fn_1_8B18(OMOBJ *obj)
{
}

/* Create the button tile model for a side and slot; the first of each type is loaded, the rest are links. */
#define TILE_CASE(type_, flag, firstSide, dataId)                                                    \
    if (type == (type_)) {                                                                           \
        if (flag == 0) {                                                                             \
            lbl_1_bss_226[side][slot] = MODEL_READ(dataId);                                          \
            lbl_1_bss_D4[side][slot] = type;                                                         \
            firstSide = side;                                                                        \
            flag = slot;                                                                             \
        } else {                                                                                     \
            lbl_1_bss_226[side][slot] = Hu3DModelLink(lbl_1_bss_226[firstSide][flag]);               \
            lbl_1_bss_D4[side][slot] = type;                                                         \
        }                                                                                            \
    }

void fn_1_8B1C(s32 side, s32 slot)
{
    s32 type = frandmod(6);

    TILE_CASE(0, lbl_1_bss_14, lbl_1_data_AC, 0xF)
    else TILE_CASE(1, lbl_1_bss_18, lbl_1_data_B0, 0x10)
    else TILE_CASE(2, lbl_1_bss_1C, lbl_1_data_B4, 0x13)
    else TILE_CASE(3, lbl_1_bss_20, lbl_1_data_B8, 0x14)
    else TILE_CASE(4, lbl_1_bss_24, lbl_1_data_BC, 0x11)
    else TILE_CASE(5, lbl_1_bss_28, lbl_1_data_C0, 0x12)
}

/* Build track piece slot for both teams. */
void fn_1_9158(s32 slot)
{
    s16 tileA;
    s16 tileB;

    if (lbl_1_bss_8 == 0) {
        lbl_1_bss_2F8[slot] = MODEL_READ(0x15);
        Hu3DModelAttrSet(lbl_1_bss_2F8[slot], 0x40000002);
        lbl_1_bss_2CE[slot] = MODEL_READ(0x16);
        Hu3DModelAttrSet(lbl_1_bss_2CE[slot], 0x40000002);
        if (slot == 0) {
            lbl_1_bss_3AA[slot] = MODEL_READ(3);
            lbl_1_bss_356[slot] = MODEL_READ(5);
            Hu3DModelPosSet(lbl_1_bss_3AA[slot], lbl_1_data_78[0], lbl_1_bss_48, 0.0f);
            Hu3DModelPosSet(lbl_1_bss_356[slot], lbl_1_data_78[1], lbl_1_bss_48, 0.0f);
        } else if (slot == 1) {
            lbl_1_bss_380[slot] = MODEL_READ(4);
            lbl_1_bss_32C[slot] = MODEL_READ(6);
            Hu3DModelPosSet(lbl_1_bss_380[slot], lbl_1_data_78[0], lbl_1_bss_48, 0.0f);
            Hu3DModelPosSet(lbl_1_bss_32C[slot], lbl_1_data_78[1], lbl_1_bss_48, 0.0f);
        } else if (slot % 2 == 0) {
            lbl_1_bss_3AA[slot] = Hu3DModelLink(lbl_1_bss_3AA[0]);
            lbl_1_bss_356[slot] = Hu3DModelLink(lbl_1_bss_356[0]);
            Hu3DModelPosSet(lbl_1_bss_3AA[slot], lbl_1_data_78[0], lbl_1_bss_48, 0.0f);
            Hu3DModelPosSet(lbl_1_bss_356[slot], lbl_1_data_78[1], lbl_1_bss_48, 0.0f);
        } else if (slot % 2 != 0) {
            lbl_1_bss_380[slot] = Hu3DModelLink(lbl_1_bss_380[1]);
            lbl_1_bss_32C[slot] = Hu3DModelLink(lbl_1_bss_32C[1]);
            Hu3DModelPosSet(lbl_1_bss_380[slot], lbl_1_data_78[0], lbl_1_bss_48, 0.0f);
            Hu3DModelPosSet(lbl_1_bss_32C[slot], lbl_1_data_78[1], lbl_1_bss_48, 0.0f);
        }
        Hu3DModelLayerSet(lbl_1_bss_3AA[slot], 4);
        Hu3DModelAttrSet(lbl_1_bss_3AA[slot], 0x40000001);
        Hu3DModelLayerSet(lbl_1_bss_356[slot], 4);
        Hu3DModelAttrSet(lbl_1_bss_356[slot], 0x40000001);
        Hu3DModelLayerSet(lbl_1_bss_380[slot], 4);
        Hu3DModelAttrSet(lbl_1_bss_380[slot], 0x40000001);
        Hu3DModelLayerSet(lbl_1_bss_32C[slot], 4);
        Hu3DModelAttrSet(lbl_1_bss_32C[slot], 0x40000001);
        lbl_1_bss_2A4[slot] = MODEL_READ(0x1A);
        lbl_1_bss_27A[slot] = MODEL_READ(0x1B);
        Hu3DModelShadowMapSet(lbl_1_bss_2A4[slot]);
        Hu3DModelShadowMapSet(lbl_1_bss_27A[slot]);
        if (lbl_1_bss_40 == 0) {
            lbl_1_bss_1CE[0] = MODEL_READ(0x18);
            lbl_1_bss_1CE[1] = MODEL_READ(0x19);
            Hu3DModelLayerSet(lbl_1_bss_1CE[0], 5);
            Hu3DModelLayerSet(lbl_1_bss_1CE[1], 5);
            Hu3DModelShadowMapSet(lbl_1_bss_1CE[0]);
            Hu3DModelShadowMapSet(lbl_1_bss_1CE[1]);
            Hu3DModelCameraSet(lbl_1_bss_1CE[0], 1);
            Hu3DModelCameraSet(lbl_1_bss_1CE[1], 2);
            lbl_1_bss_40 = 1;
            Hu3DModelPosSet(lbl_1_bss_1CE[0], 0.0f, 0.0f, 0.0f);
            Hu3DModelPosSet(lbl_1_bss_1CE[1], 0.0f, 0.0f, 0.0f);
        }
        tileA = lbl_1_bss_2A4[slot];
        Hu3DModelLayerSet(tileA, 5);
        Hu3DModelAttrSet(tileA, 1);
        Hu3DModelPosSet(tileA, lbl_1_data_78[0], 1.0f, 0.0f);
        tileB = lbl_1_bss_27A[slot];
        Hu3DModelLayerSet(tileB, 5);
        Hu3DModelAttrSet(tileB, 1);
        Hu3DModelPosSet(tileB, lbl_1_data_78[1], 1.0f, 0.0f);
        Hu3DModelPosSet(lbl_1_bss_2F8[slot], lbl_1_data_78[0], lbl_1_bss_48, 0.0f);
        Hu3DModelPosSet(lbl_1_bss_2CE[slot], lbl_1_data_78[1], lbl_1_bss_48, 0.0f);
        lbl_1_data_78[0] += 200;
        lbl_1_data_78[1] += 200;
        Hu3DModelCameraSet(lbl_1_bss_2F8[slot], 1);
        Hu3DModelCameraSet(lbl_1_bss_2CE[slot], 2);
        Hu3DModelCameraSet(lbl_1_bss_2A4[slot], 1);
        Hu3DModelCameraSet(lbl_1_bss_27A[slot], 2);
        Hu3DModelCameraSet(lbl_1_bss_3AA[slot], 1);
        Hu3DModelCameraSet(lbl_1_bss_356[slot], 2);
        Hu3DModelCameraSet(lbl_1_bss_380[slot], 1);
        Hu3DModelCameraSet(lbl_1_bss_32C[slot], 2);
    }
}

/* Team 0: bring the next track piece into view. */
void fn_1_9DEC(void)
{
    if (lbl_1_data_84[0] % 2 == 0) {
        Hu3DModelCameraSet(lbl_1_bss_3AA[lbl_1_data_84[0]], 1);
    } else if (lbl_1_data_84[0] % 2 != 0) {
        Hu3DModelCameraSet(lbl_1_bss_380[lbl_1_data_84[0]], 1);
    }
    lbl_1_data_78[0] += 200;
    Hu3DModelCameraSet(lbl_1_bss_2F8[lbl_1_data_84[0]], 1);
    Hu3DModelCameraSet(lbl_1_bss_2A4[lbl_1_data_84[0]], 1);
    lbl_1_data_8C[0] = 0;
    lbl_1_data_84[0]++;
}

/* Team 1: bring the next track piece into view. */
void fn_1_9F3C(void)
{
    if (lbl_1_data_84[1] % 2 == 0) {
        Hu3DModelCameraSet(lbl_1_bss_356[lbl_1_data_84[1]], 2);
    } else if (lbl_1_data_84[1] % 2 != 0) {
        Hu3DModelCameraSet(lbl_1_bss_32C[lbl_1_data_84[1]], 2);
    }
    lbl_1_data_78[1] += 200;
    Hu3DModelCameraSet(lbl_1_bss_2CE[lbl_1_data_84[1]], 2);
    Hu3DModelCameraSet(lbl_1_bss_27A[lbl_1_data_84[1]], 2);
    lbl_1_data_8C[1] = 0;
    lbl_1_data_84[1]++;
}
