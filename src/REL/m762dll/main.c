#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/hsfex.h"
#include "game/memory.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/wipe.h"

/*
 * m762: two players (one per group) race down a long course in a straight line, dodging
 * hazards (gates and bars, positions in lbl_1_data_*), splitting the screen in two cameras.
 * The first one to cross the finish line wins; the timer (0x708 = 30 s) ends the round as a draw.
 * Work structs are guesses from field use.
 */

extern double atan2(double y, double x);

/* Per-player work (bss_1EC[2]). */
typedef struct M762Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 charNo;
    /* 0x06 */ s16 mdl;
    /* 0x08 */ s16 mot[6];
    /* 0x14 */ s16 shifted;
    /* 0x16 */ s16 defMot;
    /* 0x18 */ s32 no;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ u8 unk2C[0x38 - 0x2C];
    /* 0x38 */ Vec camPos;
    /* 0x44 */ Vec respawn;
    /* 0x50 */ f32 lastY;
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s32 padNo;
    /* 0x60 */ s16 shadowMdl;
    /* 0x62 */ s16 shadowMot;
    /* 0x64 */ Vec shadowPos;
    /* 0x70 */ s16 unk70[2];
    /* 0x74 */ s16 mark[5];
    /* 0x7E */ s16 unk7E;
    /* 0x80 */ s32 unk80;
    /* 0x84 */ s32 camMode;
    /* 0x88 */ s32 timer;
    /* 0x8C */ s32 done;
    /* 0x90 */ s32 stage;
} M762PLAYER; /* size 0x94 */

/* COM state (bss_15C[2]). */
typedef struct M762Com_s {
    /* 0x00 */ s32 dif;
    /* 0x04 */ s32 iscom;
    /* 0x08 */ s32 tgtState; /* 0 none, 1 lane picked, 2 target computed */ 
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 lane;
    /* 0x14 */ s32 section;
    /* 0x18 */ s32 step;
    /* 0x1C */ s32 skips;
    /* 0x20 */ s32 stkX;
    /* 0x24 */ s32 stkY;
    /* 0x28 */ s32 btnDown;
    /* 0x2C */ s32 btn;
    /* 0x30 */ u8 unk30[0x38 - 0x30];
    /* 0x38 */ f32 speed;
    /* 0x3C */ f32 tgtX;
    /* 0x40 */ f32 unk40;
    /* 0x44 */ f32 tgtZ;
} M762COM; /* size 0x48 */

/* Rolling decoration model pair (bss_EC[28]). */
typedef struct M762Pair_s {
    s16 mdl[2];
} M762PAIR;

/* Spectator (bss_64[3]). */
typedef struct M762Spec_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 mot[3];
    /* 0x08 */ u8 unk8[0x24 - 0x8];
    /* 0x24 */ s32 timer;
    /* 0x28 */ s32 unk28;
} M762SPEC; /* size 0x2C */

void fn_1_D8(s16 mode, s16 frame);
void fn_1_150(s16 mode, s16 frame);
void fn_1_184(s16 mode, s16 frame);
void fn_1_1A4(s16 mode, s16 frame);
void fn_1_1E0(s16 mode, s16 frame);
void fn_1_200(s16 mode, s16 frame);
void fn_1_234(s16 mode, s16 frame);
void fn_1_254(s16 mode, s16 frame);
void fn_1_274(s16 mode, s16 frame);
void fn_1_2B0(void);
s32 fn_1_3C0(void);
s32 fn_1_53C(void);
void fn_1_8E4(void);
void fn_1_9BC(void);
s32 fn_1_B00(void);
void fn_1_1604(void);
void fn_1_1608(void);
void fn_1_1638(void);
void fn_1_1664(void);
void fn_1_1838(void);
void fn_1_183C(void);
void fn_1_18AC(void);
void fn_1_19B0(void);
void fn_1_1A20(void);
void fn_1_1B1C(s32 mode, s32 idx);
s32 fn_1_24BC(s32 mode);
void fn_1_2AEC(void);
void fn_1_338C(void);
void fn_1_39E4(M762PLAYER *p, s32 idx);
void fn_1_4A1C(M762PLAYER *p, s32 idx);
void fn_1_518C(void);
void fn_1_51D8(void);
s32 fn_1_51F8(s16 *list);
void fn_1_60DC(void);
void fn_1_6344(void);
void fn_1_6348(s32 idx);
void fn_1_9244(M762COM *com, s32 stkX, s32 stkY, s32 btnDown, s32 btn);
s32 fn_1_9258(s32 se, s16 model, s16 cam, s32 handle, s32 side);
s32 fn_1_92E8(s32 se, s16 model, s16 cam, s32 handle);
void fn_1_9480(void);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, MGTIMER_POS_TOP, fn_1_D8, fn_1_150, fn_1_184, fn_1_1A4, fn_1_1E0, fn_1_200, fn_1_234, fn_1_254, fn_1_274 };
s32 lbl_1_data_28[2] = { 1, 2 };
u32 lbl_1_data_30[6] = { 0xB00000, 0xB00001, 0xB00006, 0xAA0031, 0xB00022, 0xAA00BB };

Vec lbl_1_data_48[11][3] = {
    {
        { -150.0f, 0.0f, 400.0f },
        { 150.0f, 0.0f, 400.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { -300.0f, 0.0f, 600.0f },
        { 0.0f, 0.0f, 600.0f },
        { 300.0f, 0.0f, 600.0f },
    },
    {
        { -150.0f, 0.0f, 800.0f },
        { 150.0f, 0.0f, 800.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { -300.0f, 0.0f, 1000.0f },
        { 0.0f, 0.0f, 1000.0f },
        { 300.0f, 0.0f, 1000.0f },
    },
    {
        { -150.0f, 0.0f, 1200.0f },
        { 150.0f, 0.0f, 1200.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { -225.0f, 0.0f, 1600.0f },
        { 225.0f, 0.0f, 1600.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { 0.0f, 0.0f, 1850.0f },
        { 300.0f, 0.0f, 1850.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { -300.0f, 0.0f, 2100.0f },
        { 0.0f, 0.0f, 2100.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { -300.0f, 0.0f, 2350.0f },
        { 300.0f, 0.0f, 2350.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { 150.0f, 0.0f, 2600.0f },
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { 0.0f, 0.0f, 2850.0f },
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f },
    },
};
Vec lbl_1_data_1D4[10] = {
    { 0.0f, 0.0f, 5160.0f },
    { 0.0f, 0.0f, 4825.0f },
    { 0.0f, 0.0f, 4475.0f },
    { 0.0f, 0.0f, 4150.0f },
    { 0.0f, 0.0f, 3950.0f },
    { 0.0f, 0.0f, 3625.0f },
    { 0.0f, 0.0f, 3275.0f },
    { 0.0f, 0.0f, 2925.0f },
    { 0.0f, 0.0f, 2575.0f },
    { 0.0f, 0.0f, 2250.0f },
};
Vec lbl_1_data_24C = { 0.0f, 0.0f, 1900.0f };
Vec lbl_1_data_258[11] = {
    { 0.0f, 0.0f, -2090.0f },
    { 0.0f, 0.0f, -2400.0f },
    { 0.0f, 0.0f, -3100.0f },
    { 0.0f, 0.0f, -3350.0f },
    { 0.0f, 0.0f, -3800.0f },
    { 0.0f, 0.0f, -4050.0f },
    { 0.0f, 0.0f, -4350.0f },
    { 0.0f, 0.0f, -4700.0f },
    { 0.0f, 0.0f, -4950.0f },
    { 0.0f, 0.0f, -5150.0f },
    { 0.0f, 0.0f, -5950.0f },
};
Vec lbl_1_data_2DC[12][2] = {
    {
        { -225.0f, 0.0f, -5970.0f },
        { 225.0f, 0.0f, -5970.0f },
    },
    {
        { -225.0f, 0.0f, -6275.0f },
        { 225.0f, 0.0f, -6275.0f },
    },
    {
        { -225.0f, 0.0f, -6325.0f },
        { 225.0f, 0.0f, -6325.0f },
    },
    {
        { -225.0f, 0.0f, -6675.0f },
        { 225.0f, 0.0f, -6675.0f },
    },
    {
        { -225.0f, 0.0f, -6725.0f },
        { 225.0f, 0.0f, -6725.0f },
    },
    {
        { -225.0f, 0.0f, -7100.0f },
        { 225.0f, 0.0f, -7100.0f },
    },
    {
        { -225.0f, 0.0f, -7300.0f },
        { 225.0f, 0.0f, -7300.0f },
    },
    {
        { -225.0f, 0.0f, -7625.0f },
        { 225.0f, 0.0f, -7625.0f },
    },
    {
        { -225.0f, 0.0f, -7675.0f },
        { 225.0f, 0.0f, -7675.0f },
    },
    {
        { -225.0f, 0.0f, -8025.0f },
        { 225.0f, 0.0f, -8025.0f },
    },
    {
        { -225.0f, 0.0f, -8075.0f },
        { 225.0f, 0.0f, -8075.0f },
    },
    {
        { -225.0f, 0.0f, -8450.0f },
        { 225.0f, 0.0f, -8450.0f },
    },
};
Vec lbl_1_data_3FC[28] = {
    { -300.0f, 0.0f, 400.0f },
    { 0.0f, 0.0f, 400.0f },
    { 300.0f, 0.0f, 400.0f },
    { -150.0f, 0.0f, 600.0f },
    { 150.0f, 0.0f, 600.0f },
    { -300.0f, 0.0f, 800.0f },
    { 0.0f, 0.0f, 800.0f },
    { 300.0f, 0.0f, 800.0f },
    { -150.0f, 0.0f, 1000.0f },
    { 150.0f, 0.0f, 1000.0f },
    { -300.0f, 0.0f, 1200.0f },
    { 0.0f, 0.0f, 1200.0f },
    { 300.0f, 0.0f, 1200.0f },
    { -75.0f, 0.0f, 1600.0f },
    { 75.0f, 0.0f, 1600.0f },
    { -300.0f, 0.0f, 1850.0f },
    { -150.0f, 0.0f, 1850.0f },
    { 150.0f, 0.0f, 1850.0f },
    { -150.0f, 0.0f, 2100.0f },
    { 150.0f, 0.0f, 2100.0f },
    { 300.0f, 0.0f, 2100.0f },
    { -150.0f, 0.0f, 2350.0f },
    { 0.0f, 0.0f, 2350.0f },
    { 150.0f, 0.0f, 2350.0f },
    { -300.0f, 0.0f, 2600.0f },
    { -150.0f, 0.0f, 2600.0f },
    { 0.0f, 0.0f, 2600.0f },
    { 300.0f, 0.0f, 2600.0f },
};
Vec lbl_1_data_54C[6][3] = {
    {
        { 0.0f, 0.0f, 8450.0f },
        { 0.0f, 0.0f, -9250.0f },
        { 0.0f, 40.0f, -9450.0f },
    },
    {
        { 0.0f, 0.0f, 8350.0f },
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { 0.0f, 0.0f, 5100.0f },
        { 0.0f, 0.0f, 3950.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { 0.0f, 0.0f, 1850.0f },
        { -100.0f, -100.0f, -1950.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { 0.0f, 0.0f, -2850.0f },
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f },
    },
    {
        { 0.0f, 0.0f, -6050.0f },
        { 0.0f, 0.0f, -7300.0f },
        { 0.0f, 0.0f, -8600.0f },
    },
};
Vec lbl_1_data_624[5] = {
    { 0.0f, 0.0f, 8750.0f },
    { 0.0f, 0.0f, 5400.0f },
    { 0.0f, 0.0f, 2100.0f },
    { 0.0f, 0.0f, -2550.0f },
    { 0.0f, 0.0f, -5750.0f },
};
char lbl_1_data_660[] = "itemhook_I";
char lbl_1_data_66B[] = "itemhook1";

const GXColor lbl_1_rodata_10 = { 0xFF, 0xFF, 0xFF, 0x00 };
const Vec lbl_1_rodata_14 = { 0.8f, 0.8f, 0.8f };

/* Bss, declared in reverse so it is emitted in address order. */
HUPROCESS *lbl_1_bss_380;
MGTIMER *lbl_1_bss_37C;
s16 lbl_1_bss_378;
Vec lbl_1_bss_36C;
Vec lbl_1_bss_360;
GXColor lbl_1_bss_35C;
s32 lbl_1_bss_350[3];
OMCAMERAVIEW lbl_1_bss_318[2];
f32 lbl_1_bss_314;
M762PLAYER lbl_1_bss_1EC[2];
M762COM lbl_1_bss_15C[2];
M762PAIR lbl_1_bss_EC[28];
s32 lbl_1_bss_E8;
M762SPEC lbl_1_bss_64[3];
s32 lbl_1_bss_60;
s32 lbl_1_bss_5C;
s32 lbl_1_bss_58;
s32 lbl_1_bss_54;
s32 lbl_1_bss_50;
s32 lbl_1_bss_4C;
f32 lbl_1_bss_44[2];
s16 lbl_1_bss_36[2][3];
s16 lbl_1_bss_34;
s16 lbl_1_bss_20[2][5];
s32 lbl_1_bss_1C;
s32 lbl_1_bss_18;
s32 lbl_1_bss_8[4];
HUPROCESS *lbl_1_bss_4;
s32 lbl_1_bss_0;

#pragma dont_inline on
void ObjectSetup(void)
{
    lbl_1_bss_4 = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_0);
}
#pragma dont_inline reset

void fn_1_D8(s16 mode, s16 frame)
{
    OMOBJ *obj;

    Hu3DCameraCreate(3);
    obj = omAddObjEx(lbl_1_bss_4, 0x7FDA, 0, 0, -1, omOutViewMulti);
    obj->work[0] = 2;
    fn_1_2B0();
    lbl_1_bss_0 = 0;
    MgSeqModeNext();
}

void fn_1_150(s16 mode, s16 frame)
{
    if (fn_1_53C()) {
        MgSeqModeNext();
    } else {
        MgSeqModeChangeOff();
    }
}

void fn_1_184(s16 mode, s16 frame)
{
    fn_1_8E4();
}

void fn_1_1A4(s16 mode, s16 frame)
{
    if (fn_1_3C0()) {
        lbl_1_bss_0 = 0;
        MgSeqModeNext();
    }
}

void fn_1_1E0(s16 mode, s16 frame)
{
    fn_1_9BC();
}

void fn_1_200(s16 mode, s16 frame)
{
    if (fn_1_B00()) {
        MgSeqModeNext();
    } else {
        MgSeqModeChangeOff();
    }
}

void fn_1_234(s16 mode, s16 frame)
{
    fn_1_1604();
}

void fn_1_254(s16 mode, s16 frame)
{
    fn_1_1608();
}

void fn_1_274(s16 mode, s16 frame)
{
    fn_1_1638();
    HuAudAllStop();
    Hu3DParManAllKill();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}

void fn_1_2B0(void)
{
    fn_1_1664();
    fn_1_183C();
    fn_1_18AC();
    Hu3DBGColorSet(0, 0, 0);
    lbl_1_bss_314 = 0.0f;
    fn_1_24BC(0);
    fn_1_19B0();
    fn_1_518C();
    fn_1_2AEC();
    lbl_1_bss_60 = 0;
    lbl_1_bss_5C = 0;
    lbl_1_bss_54 = 0;
    lbl_1_bss_50 = 0;
    lbl_1_bss_58 = 0;
    lbl_1_bss_37C = NULL;
    lbl_1_bss_18 = -1;
    lbl_1_bss_1C = -1;
    lbl_1_bss_380 = HuPrcChildCreate(fn_1_9480, 100, 0x2000, 0, HuPrcCurrentGet());
}

s32 fn_1_3C0(void)
{
    s32 done = 0;
    s32 i;

    if (lbl_1_bss_58 == 0x3F48) {
        lbl_1_bss_37C = MgTimerCreate(0);
        MgTimerParamSet(lbl_1_bss_37C, 0x708, 0, 0);
        MgTimerModeOnSet(lbl_1_bss_37C, 0);
    }
    for (i = 0; i < 2; i++) {
        MgPlayerAttrReset(lbl_1_bss_1EC[i].mg, 1);
    }
    fn_1_338C();
    fn_1_1A20();
    fn_1_18AC();
    fn_1_51D8();
    MgActorExec();
    lbl_1_bss_58 = lbl_1_bss_58 + 1;
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_1EC[i].done != 0) {
            done = 1;
        }
    }
    if (lbl_1_bss_37C) {
        if (MgTimerDoneCheck(lbl_1_bss_37C)) {
            HuPrcVSleep();
            done = 1;
        }
        if (done) {
            MgTimerModeOffSet(lbl_1_bss_37C);
            MgTimerRecordDispOff(lbl_1_bss_37C);
        }
    }
    return done;
}

/* Intro: waits for the wipe, pans both cameras to the start, then walks the players to the start line. */
s32 fn_1_53C(void)
{
    s32 ready = 0;
    s32 i;

    if (lbl_1_bss_5C == 0 && lbl_1_bss_18 == -1) {
        lbl_1_bss_18 = HuAudFXPlay(0x6C2);
    }
    if (WipeCheckEnd()) {
        return 0;
    }
    lbl_1_bss_5C = lbl_1_bss_5C + 1;
    for (i = 0; i < 2; i++) {
        MgPlayerAttrSet(lbl_1_bss_1EC[i].mg, 1);
    }
    if (lbl_1_bss_60 == 0) {
        if (lbl_1_bss_5C == 0x3C) {
            for (i = 0; i < 2; i++) {
                fn_1_1B1C(1, i);
                omCameraViewMoveSimpleMulti(lbl_1_data_28[i], &lbl_1_bss_318[i], 0x14A);
            }
        }
        if (lbl_1_bss_5C > 0x3C && lbl_1_bss_5C >= 0x145) {
            if (lbl_1_bss_5C == 0x145) {
                HuAudFXFadeOut(lbl_1_bss_18, 0x3E8);
            }
            if (fn_1_24BC(1) && omCameraViewCheck(3)) {
                lbl_1_bss_5C = 0;
                lbl_1_bss_60 = 1;
            }
        }
    } else {
        for (i = 0; i < 2; i++) {
            MgPlayerComStkOn(lbl_1_bss_1EC[i].mg);
            if (MgActorVecChase(lbl_1_bss_1EC[i].mg, &lbl_1_data_54C[0][0], 8.0f, 3.0f)) {
                Hu3DModelAttrReset(lbl_1_bss_1EC[i].mark[0], 0x40000002);
                lbl_1_bss_5C = 0;
                lbl_1_bss_60 = 0;
                ready = 1;
                HuAudFXPlay(0x6BC);
            }
        }
    }
    if (lbl_1_bss_5C == 0x8C) {
        Hu3DModelAttrReset(lbl_1_bss_36[0][0], 1);
        Hu3DModelAttrSet(lbl_1_bss_36[0][2], 1);
        for (i = 0; i < 0x1C; i++) {
            Hu3DModelAttrReset(lbl_1_bss_EC[i].mdl[0], 1);
            Hu3DModelAttrReset(lbl_1_bss_EC[i].mdl[1], 1);
        }
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrSet(lbl_1_bss_64[i].mdl, 1);
        }
    } else if (lbl_1_bss_5C == 0x140) {
        Hu3DModelAttrReset(lbl_1_bss_36[1][0], 1);
        Hu3DModelAttrReset(lbl_1_bss_36[1][1], 1);
        Hu3DModelAttrSet(lbl_1_bss_34, 1);
    }
    fn_1_18AC();
    MgActorExec();
    return ready;
}

void fn_1_8E4(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        MgPlayerAttrSet(lbl_1_bss_1EC[i].mg, 1);
    }
    if (++lbl_1_bss_5C >= 0x77) {
        for (i = 0; i < 2; i++) {
            MgPlayerAttrReset(lbl_1_bss_1EC[i].mg, 1);
        }
    }
    fn_1_18AC();
    MgActorExec();
    if (lbl_1_bss_1C == -1) {
        lbl_1_bss_1C = HuAudBGMPlay(0x3C);
    }
}

void fn_1_9BC(void)
{
    s32 i;

    lbl_1_bss_50 == 0;
    lbl_1_bss_50 = 1;
    lbl_1_bss_4C = 0;
    lbl_1_bss_60 = 0;
    lbl_1_bss_5C = 0;
    if (lbl_1_bss_1C != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_1C, 0x3E8);
        lbl_1_bss_1C = -1;
    }
    fn_1_338C();
    fn_1_1A20();
    fn_1_18AC();
    fn_1_51D8();
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_1EC[i].unk1C == -1 || lbl_1_bss_1EC[i].unk1C > 5) {
            MgPlayerAttrSet(lbl_1_bss_1EC[i].mg, 1);
        }
        lbl_1_bss_15C[i].iscom = 0;
    }
    MgActorExec();
}

/* Finish: players stop and turn to the camera, then the winner is announced. */
s32 fn_1_B00(void)
{
    s32 ret = 0;
    f32 lim = 4.0f;
    s32 stopped = 0;
    s32 winner0;
    s32 winner1;
    s32 cnt;
    s32 i;
    f32 rot[2];
    f32 hi;
    MGPLAYER *mg;

    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_1EC[i].done != 0) {
            lbl_1_bss_5C = 3;
            break;
        }
    }
    if (lbl_1_bss_5C == 0) {
        while (1) {
            cnt = 0;
            fn_1_338C();
            fn_1_1A20();
            fn_1_18AC();
            fn_1_51D8();
            for (i = 0; i < 2; i++) {
                mg = lbl_1_bss_1EC[i].mg;
                if (lbl_1_bss_1EC[i].unk1C == -1 || lbl_1_bss_1EC[i].unk1C > 5) {
                    MgPlayerAttrSet(mg, 1);
                }
                if ((mg->actor->colGroundAttr & 0x407F) != 0 && mg->mode == 0) {
                    if (lbl_1_bss_1EC[i].unk1C == -1 || lbl_1_bss_1EC[i].unk1C > 5) {
                        cnt++;
                    }
                }
            }
            if (cnt == 2) {
                break;
            }
            MgActorExec();
            HuPrcVSleep();
        }
        for (i = 0; i < 2; i++) {
            rot[i] = lbl_1_bss_1EC[i].mg->actor->rotY;
            hi = 155.0f;
            if (rot[i] > hi && rot[i] <= 180.0f) {
                lbl_1_bss_1EC[i].mg->actor->rotY = -180.0f - (180.0f - rot[i]);
                rot[i] = lbl_1_bss_1EC[i].mg->actor->rotY;
            }
            if (rot[i] <= -22.0f && rot[i] >= -28.0f) {
                lbl_1_bss_44[i] = 0.0f;
            } else if (rot[i] > -22.0f && rot[i] <= hi) {
                lbl_1_bss_44[i] = -lim;
            } else {
                lbl_1_bss_44[i] = lim;
            }
            if (lbl_1_bss_44[i] <= -lim || lbl_1_bss_44[i] >= lim) {
                CharMotionShiftSet(lbl_1_bss_1EC[i].charNo, lbl_1_bss_1EC[i].mot[1], 0.0f, 8.0f, 0);
                lbl_1_bss_1EC[i].shifted = 1;
                lbl_1_bss_60 = lbl_1_bss_60 + 1;
            }
        }
        lbl_1_bss_5C = 1;
    } else if (lbl_1_bss_5C == 1) {
        if (lbl_1_bss_60 != 0) {
            for (i = 0; i < 2; i++) {
                lbl_1_bss_1EC[i].mg->actor->rotY += lbl_1_bss_44[i];
                if (lbl_1_bss_44[i] <= -lim) {
                    if (lbl_1_bss_1EC[i].mg->actor->rotY <= -25.0f) {
                        lbl_1_bss_1EC[i].mg->actor->rotY = -25.0f;
                        if (lbl_1_bss_1EC[i].shifted != 0) {
                            CharMotionShiftSet(lbl_1_bss_1EC[i].charNo, lbl_1_bss_1EC[i].mot[0], 0.0f, 8.0f, 0x40000001);
                            lbl_1_bss_1EC[i].shifted = 0;
                        }
                    }
                } else if (lbl_1_bss_44[i] >= lim) {
                    if (lbl_1_bss_1EC[i].mg->actor->rotY >= -25.0f) {
                        lbl_1_bss_1EC[i].mg->actor->rotY = -25.0f;
                        if (lbl_1_bss_1EC[i].shifted != 0) {
                            CharMotionShiftSet(lbl_1_bss_1EC[i].charNo, lbl_1_bss_1EC[i].mot[0], 0.0f, 8.0f, 0x40000001);
                            lbl_1_bss_1EC[i].shifted = 0;
                        }
                    }
                }
            }
        }
        for (i = 0; i < 2; i++) {
            if (lbl_1_bss_1EC[i].shifted == 0) {
                stopped++;
            }
        }
        if (stopped == 2) {
            lbl_1_bss_5C = 2;
        }
    } else {
        if (lbl_1_bss_5C == 3) {
            WipeColorSet(0, 0, 0);
            WipeCreate(2, 0, 0x3C);
            while (1) {
                for (i = 0; i < 2; i++) {
                    if (lbl_1_bss_8[i] != -1) {
                        HuAudFXFadeOut(lbl_1_bss_8[i], 0x3E8);
                        lbl_1_bss_8[i] = -1;
                    }
                }
                fn_1_338C();
                fn_1_1A20();
                fn_1_18AC();
                fn_1_51D8();
                if (!WipeCheckEnd()) {
                    break;
                }
                MgActorExec();
                HuPrcVSleep();
            }
            fn_1_24BC(-1);
            for (i = 0; i < 2; i++) {
                fn_1_1B1C(-1, i);
                omCameraViewSetMulti(lbl_1_data_28[i], &lbl_1_bss_318[i]);
                mg = lbl_1_bss_1EC[i].mg;
                MgPlayerDespawn(mg);
                Hu3DModelPosSetV(lbl_1_bss_1EC[i].mdl, &lbl_1_data_54C[0][2]);
                Hu3DModelRotSet(lbl_1_bss_1EC[i].mdl, 0.0f, 0.0f, 0.0f);
            }
            fn_1_18AC();
            MgActorExec();
            lbl_1_bss_18 = HuAudFXPlay(0x6C2);
            WipeCreate(1, 0, 0x3C);
            while (WipeCheckEnd()) {
                HuPrcVSleep();
            }
            if (lbl_1_bss_1EC[0].done != 0) {
                CharMotionShiftSet(lbl_1_bss_1EC[0].charNo, lbl_1_bss_1EC[0].mot[2], 0.0f, 8.0f, 0);
                MgSeqWinSet(GwPlayerConf[lbl_1_bss_1EC[0].no].charNo, -1, -1, -1);
                winner0 = lbl_1_bss_1EC[0].no;
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[winner0].mgCoinBonus = 10;
                }
            } else {
                CharMotionShiftSet(lbl_1_bss_1EC[1].charNo, lbl_1_bss_1EC[1].mot[2], 0.0f, 8.0f, 0);
                MgSeqWinSet(GwPlayerConf[lbl_1_bss_1EC[1].no].charNo, -1, -1, -1);
                winner1 = lbl_1_bss_1EC[1].no;
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[winner1].mgCoinBonus = 10;
                }
            }
        } else {
            CharMotionShiftSet(lbl_1_bss_1EC[0].charNo, lbl_1_bss_1EC[0].mot[3], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_1EC[1].charNo, lbl_1_bss_1EC[1].mot[3], 0.0f, 8.0f, 0);
            MgSeqWinSet(-1, -1, -1, -1);
        }
        ret = 1;
    }
    fn_1_338C();
    fn_1_18AC();
    for (i = 0; i < 2; i++) {
        mg = lbl_1_bss_1EC[i].mg;
        MgPlayerAttrSet(mg, 1);
    }
    MgActorExec();
    return ret;
}

void fn_1_1604(void)
{
}

void fn_1_1608(void)
{
    HuAudFXFadeOut(lbl_1_bss_18, 0x3E8);
}

void fn_1_1638(void)
{
    HuPrcKill(lbl_1_bss_380);
}

void fn_1_1664(void)
{
    Hu3DAmbColorSet(lbl_1_rodata_14.x, lbl_1_rodata_14.y, lbl_1_rodata_14.z);
    lbl_1_bss_36C = (Vec) { 0.0f, 3000.0f, 0.1f };
    lbl_1_bss_360 = (Vec) { 0.0f, -1.0f, -0.7f };
    lbl_1_bss_35C.r = lbl_1_rodata_10.r;
    lbl_1_bss_35C.g = lbl_1_rodata_10.g;
    lbl_1_bss_35C.b = lbl_1_rodata_10.b;
    lbl_1_bss_35C.a = 0xFF;
    lbl_1_bss_378 = Hu3DGLightCreateV(&lbl_1_bss_36C, &lbl_1_bss_360, &lbl_1_bss_35C);
    lbl_1_bss_350[0] = lbl_1_bss_35C.r;
    lbl_1_bss_350[1] = lbl_1_bss_35C.g;
    lbl_1_bss_350[2] = lbl_1_bss_35C.b;
    Hu3DGLightStaticSet(lbl_1_bss_378, 1);
    Hu3DGLightInfinitytSet(lbl_1_bss_378);
}

void fn_1_1838(void)
{
}

void fn_1_183C(void)
{
    Hu3DShadowMultiCreate(10.0f, 20.0f, 10000.0f, 3);
    Hu3DShadowMultiColSet(0, 0, 0, -1);
    Hu3DShadowMultiTPLvlSet(0.4f, -1);
}

void fn_1_18AC(void)
{
    Vec pos;
    Vec target;
    Vec up = { 0.0f, 1.0f, 0.0f };
    s32 i;

    for (i = 0; i < 2; i++) {
        Hu3DModelPosGet(lbl_1_bss_1EC[i].mdl, &pos);
        pos.y = 5000.0f;
        pos.z += 1.0f;
        target = pos;
        target.y = 0.0f;
        target.z -= 1.0f;
        Hu3DShadowMultiPosSet(&pos, &up, &target, lbl_1_data_28[i]);
    }
}

void fn_1_19B0(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        fn_1_1B1C(0, i);
        omCameraViewSetMulti(lbl_1_data_28[i], &lbl_1_bss_318[i]);
    }
}

void fn_1_1A20(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_1EC[i].camMode == 0) {
            fn_1_1B1C(2, i);
            omCameraViewSetMulti(lbl_1_data_28[i], &lbl_1_bss_318[i]);
        } else if (lbl_1_bss_1EC[i].camMode == 1) {
            fn_1_1B1C(3, i);
            omCameraViewMoveSimpleMulti(lbl_1_data_28[i], &lbl_1_bss_318[i], 0x3C);
            lbl_1_bss_1EC[i].camMode = 2;
        }
    }
}

/* Camera `mode`: 0 and 1 fly-in, 2 follow, 3 follow after finishing, -1 results. Fills the camera of player `idx`. */
void fn_1_1B1C(s32 mode, s32 idx)
{
    Vec tgtFlat;
    Vec eyeFlat;
    Vec eye;
    Vec target;
    Vec d;
    Vec rot;
    Vec mpos;
    Vec cam;
    Vec delta;
    Vec flatDelta;
    f32 dist;
    f32 zoom;
    f32 flatDist;
    f32 diff;
    f32 off;
    f32 ang;

    if (mode == 0) {
        target = lbl_1_data_54C[0][1];
        target.y = 200.0f;
        eye = target;
        eye.y += 4500.0f;
        eye.z += 5500.0f;
        lbl_1_bss_1EC[idx].lastY = 200.0f;
    } else if (mode == 1) {
        target = lbl_1_data_54C[0][0];
        target.y = 200.0f;
        eye = target;
        eye.y += 4000.0f;
        eye.z += 5000.0f;
    } else if (mode == 2) {
        Hu3DModelPosGet(lbl_1_bss_1EC[idx].mdl, &mpos);
        mpos.y += 200.0f;
        if (mpos.y < 200.0f) {
            mpos.y = 200.0f;
        }
        cam = *(Vec *)&lbl_1_bss_318[idx];
        cam.y = mpos.y;
        PSVECSubtract(&mpos, &cam, &delta);
        dist = PSVECMag(&delta);
        PSVECNormalize(&delta, &delta);
        PSVECScale(&delta, &delta, dist / 12.0f);
        PSVECAdd(&delta, &cam, &cam);
        target.x = cam.x;
        target.z = cam.z;
        diff = (mpos.y - lbl_1_bss_1EC[idx].lastY) * (mpos.y - lbl_1_bss_1EC[idx].lastY);
        dist = sqrtf(diff);
        if (mpos.y < lbl_1_bss_1EC[idx].lastY) {
            dist *= -1.0f;
        }
        target.y = dist / 4.0f + lbl_1_bss_318[idx].center.y;
        eye = target;
        eye.y += 4000.0f;
        eye.z += 5000.0f;
        lbl_1_bss_1EC[idx].lastY = mpos.y;
    } else if (mode == 3) {
        target = lbl_1_bss_1EC[idx].camPos;
        target.y = 200.0f;
        target.z += 100.0f;
        eye = target;
        eye.y += 4000.0f;
        eye.z += 5000.0f;
    } else if (mode == -1) {
        eye.x = 0.0f;
        eye.y = 632.423f;
        eye.z = -7227.925f;
        target.x = 0.0f;
        target.y = 159.18f;
        target.z = -9529.265f;
    }
    if (mode != -1) {
        eyeFlat = eye;
        tgtFlat = target;
        eyeFlat.y = tgtFlat.y = 0.0f;
        PSVECSubtract(&eyeFlat, &tgtFlat, &flatDelta);
        flatDist = PSVECMag(&flatDelta);
        ang = -25.0f;
        off = (flatDist * sin(M_PI * ang / 180.0)) / cos(M_PI * ang / 180.0);
        eye.x += off;
    }
    d.x = eye.x - target.x;
    d.y = eye.y - target.y;
    d.z = eye.z - target.z;
    rot.x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / M_PI);
    rot.y = 180.0 * (atan2(d.x, d.z) / M_PI);
    rot.z = 0.0f;
    zoom = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
    lbl_1_bss_318[idx].center = target;
    lbl_1_bss_318[idx].rot = rot;
    lbl_1_bss_318[idx].zoom = zoom;
}

/* Splits or merges the two viewports. mode 1 widens the split step by step (returns 1 when done), -1 shows one full screen. */
s32 fn_1_24BC(s32 mode)
{
    s32 ret = 0;
    s32 one = 1;
    s32 two = one * 2;
    s32 i;
    f32 w;
    f32 h;
    f32 asp;
    f32 vp[4];

    if (mode == -1) {
        w = 640.0f;
        h = 480.0f;
        asp = 1.2f;
        if (lbl_1_bss_1EC[0].done != 0) {
            vp[2] = 0.0f;
            vp[0] = 0.0f;
            vp[3] = 16.0f + w;
            vp[1] = 40.0f + h;
            Hu3DCameraScissorSet(lbl_1_data_28[0], one, 0, (u32)(w - two), (u32)h);
            Hu3DCameraPerspectiveSet(lbl_1_data_28[0], 20.0f, 20.0f, 30000.0f, asp);
            Hu3DCameraViewportSet(lbl_1_data_28[0], vp[2], vp[0], vp[3], vp[1], 0.0f, 1.0f);
            Hu3DCameraKill(lbl_1_data_28[1]);
        } else {
            vp[2] = 0.0f;
            vp[0] = 0.0f;
            vp[3] = 16.0f + w;
            vp[1] = 40.0f + h;
            Hu3DCameraScissorSet(lbl_1_data_28[1], one, 0, (u32)(w - two), (u32)h);
            Hu3DCameraPerspectiveSet(lbl_1_data_28[1], 20.0f, 20.0f, 30000.0f, asp);
            Hu3DCameraViewportSet(lbl_1_data_28[1], vp[2], vp[0], vp[3], vp[1], 0.0f, 1.0f);
            Hu3DCameraKill(lbl_1_data_28[0]);
        }
    } else {
        w = 640.0f - 5.3333335f * lbl_1_bss_314;
        h = 480.0f;
        asp = 1.2f - 0.010000001f * lbl_1_bss_314;
        for (i = 0; i < 2; i++) {
            if (lbl_1_data_28[i] == 1) {
                vp[2] = 0.0f;
                vp[0] = 0.0f;
                vp[3] = 16.0f + w;
                vp[1] = 40.0f + h;
                Hu3DCameraScissorSet(lbl_1_data_28[i], one, 0, (u32)(w - two), (u32)h);
            } else if (lbl_1_data_28[i] == 2) {
                vp[2] = w - 16.0f;
                vp[0] = 0.0f;
                vp[3] = 16.0f + (640.0f - w);
                vp[1] = 40.0f + h;
                Hu3DCameraScissorSet(lbl_1_data_28[i], (u32)(w + one), 0, (u32)(640.0f - w - two), (u32)h);
            }
            Hu3DCameraPerspectiveSet(lbl_1_data_28[i], 10.0f, 20.0f, 30000.0f, asp);
            Hu3DCameraViewportSet(lbl_1_data_28[i], vp[2], vp[0], vp[3], vp[1], 0.0f, 1.0f);
        }
        if (mode == 1) {
            if (++lbl_1_bss_314 > 60.0f) {
                lbl_1_bss_314 = 60.0f;
                ret = 1;
            }
        }
    }
    return ret;
}

/* Creates both players (first slot of group 0 and group 1), their shadow models and the COM state. */
void fn_1_2AEC(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 8; i++) {
        if (GwPlayerConf[i].grp == 0) {
            lbl_1_bss_1EC[0].no = i;
            break;
        }
    }
    for (i = 0; i < 8; i++) {
        if (GwPlayerConf[i].grp == 1) {
            lbl_1_bss_1EC[1].no = i;
            break;
        }
    }
    for (i = 0; i < 2; i++) {
        MGACTOR_PARAM param;

        param.height = 150.0f;
        param.radius = 40.0f;
        param.param = i;
        param.type = 0;
        param.attr = 4;
        param.narrowHook = NULL;
        param.correctHookParam = 0;
        param.correctHook = NULL;
        lbl_1_bss_1EC[i].charNo = GwPlayerConf[lbl_1_bss_1EC[i].no].charNo;
        lbl_1_bss_1EC[i].padNo = GwPlayerConf[lbl_1_bss_1EC[i].no].padNo;
        lbl_1_bss_15C[i].dif = GwPlayerConf[lbl_1_bss_1EC[i].no].dif;
        lbl_1_bss_15C[i].iscom = GwPlayerConf[lbl_1_bss_1EC[i].no].iscom;
        lbl_1_bss_15C[i].tgtState = 0;
        lbl_1_bss_15C[i].unkC = 0;
        lbl_1_bss_15C[i].lane = -1;
        lbl_1_bss_15C[i].section = 0;
        lbl_1_bss_15C[i].step = 0;
        lbl_1_bss_15C[i].skips = 0;
        lbl_1_bss_1EC[i].mg = MgPlayerCreate(lbl_1_bss_1EC[i].no, &param, 2, lbl_1_data_28[i], 3, NULL);
        MgPlayerAttrSet(lbl_1_bss_1EC[i].mg, 1);
        lbl_1_bss_1EC[i].mg->actor->pos.x = lbl_1_data_54C[0][0].x;
        lbl_1_bss_1EC[i].mg->actor->pos.y = lbl_1_data_54C[0][0].y;
        lbl_1_bss_1EC[i].mg->actor->pos.z = 850.0f + lbl_1_data_54C[0][0].z;
        lbl_1_bss_1EC[i].mg->actor->rotY = 180.0f;
        lbl_1_bss_1EC[i].mdl = lbl_1_bss_1EC[i].mg->actor->mdlId;
        Hu3DModelCameraSet(lbl_1_bss_1EC[i].mdl, lbl_1_data_28[i]);
        Hu3DModelShadowSet(lbl_1_bss_1EC[i].mdl);
        Hu3DModelShadowDispOn(lbl_1_bss_1EC[i].mdl);
        Hu3DModelLayerSet(lbl_1_bss_1EC[i].mdl, 1);
        CharEffectLayerSet(5);
        for (j = 0; j < 6; j++) {
            lbl_1_bss_1EC[i].mot[j] = CharMotionCreate(lbl_1_bss_1EC[i].charNo, lbl_1_data_30[j]);
        }
        CharMotionDataClose(lbl_1_bss_1EC[i].charNo);
        Hu3DModelAttrSet(lbl_1_bss_1EC[i].mdl, 0x40000001);
        lbl_1_bss_1EC[i].defMot = lbl_1_bss_1EC[i].mg->omObj->mtnId[2];
        lbl_1_bss_1EC[i].shifted = 0;
        lbl_1_bss_1EC[i].unk1C = -1;
        lbl_1_bss_1EC[i].unk20 = 0;
        lbl_1_bss_1EC[i].unk24 = 0;
        lbl_1_bss_1EC[i].unk28 = 0;
        lbl_1_bss_1EC[i].unk80 = 0;
        lbl_1_bss_1EC[i].camMode = 0;
        lbl_1_bss_1EC[i].timer = 0x10;
        lbl_1_bss_1EC[i].done = 0;
        lbl_1_bss_1EC[i].stage = 0;
        if (i == 0) {
            lbl_1_bss_1EC[i].shadowMdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0015, 0x10000000, 2));
        } else {
            lbl_1_bss_1EC[i].shadowMdl = Hu3DModelLink(lbl_1_bss_1EC[0].shadowMdl);
        }
        Hu3DModelCameraSet(lbl_1_bss_1EC[i].shadowMdl, lbl_1_data_28[i]);
        Hu3DModelShadowSet(lbl_1_bss_1EC[i].shadowMdl);
        Hu3DModelShadowDispOff(lbl_1_bss_1EC[i].shadowMdl);
        lbl_1_bss_1EC[i].shadowPos = *(Vec *)&lbl_1_bss_1EC[i].mg->actor->pos;
        lbl_1_bss_1EC[i].shadowPos.y = 2000.0f;
        Hu3DModelPosSetV(lbl_1_bss_1EC[i].shadowMdl, &lbl_1_bss_1EC[i].shadowPos);
        Hu3DModelRotSet(lbl_1_bss_1EC[i].shadowMdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrSet(lbl_1_bss_1EC[i].shadowMdl, 0x40000001);
        Hu3DModelLayerSet(lbl_1_bss_1EC[i].shadowMdl, 2);
        Hu3DModelAttrSet(lbl_1_bss_1EC[i].shadowMdl, 1);
        lbl_1_bss_1EC[i].shadowMot = Hu3DJointMotion(lbl_1_bss_1EC[i].shadowMdl, HuDataSelHeapReadNum(0x8C0016, 0x10000000, 2));
        Hu3DMotionSet(lbl_1_bss_1EC[i].shadowMdl, lbl_1_bss_1EC[i].shadowMot);
        MgPlayerVibrateCreate(lbl_1_bss_1EC[i].mg);
        lbl_1_bss_8[i] = -1;
    }
    MgActorExec();
}

/* Per-frame player update: speed markers, lane limits, finish check, run animation and COM. */
void fn_1_338C(void)
{
    s32 cnt = 0;
    s32 i;
    s32 pick;
    s32 isPick;
    f32 limZ;
    MGPLAYER *mg;

    for (i = 0; i < 2; i++) {
        mg = lbl_1_bss_1EC[i].mg;
        if (lbl_1_bss_15C[i].iscom != 0) {
            fn_1_6348(i);
        }
        if (lbl_1_bss_1EC[i].stage == 0 && lbl_1_bss_1EC[i].timer == 0x20) {
            Hu3DModelAttrReset(lbl_1_bss_1EC[i].mark[1], 0x40000002);
            lbl_1_bss_1EC[i].stage = 1;
            HuAudFXPlay(0x6BC);
        } else if (lbl_1_bss_1EC[i].stage == 1 && lbl_1_bss_1EC[i].timer == 0x30) {
            Hu3DModelAttrReset(lbl_1_bss_1EC[i].mark[2], 0x40000002);
            lbl_1_bss_1EC[i].stage = 2;
            HuAudFXPlay(0x6BC);
        } else if (lbl_1_bss_1EC[i].stage == 2 && lbl_1_bss_1EC[i].timer == 0x40) {
            Hu3DModelAttrReset(lbl_1_bss_1EC[i].mark[3], 0x40000002);
            lbl_1_bss_1EC[i].stage = 3;
            HuAudFXPlay(0x6BC);
        } else if (lbl_1_bss_1EC[i].stage == 3 && lbl_1_bss_1EC[i].timer == 0x50) {
            Hu3DModelAttrReset(lbl_1_bss_1EC[i].mark[4], 0x40000002);
            lbl_1_bss_1EC[i].stage = 4;
            HuAudFXPlay(0x6BC);
        }
        limZ = lbl_1_data_624[lbl_1_bss_1EC[i].stage].z - 100.0f;
        if (lbl_1_bss_1EC[i].stage == 0) {
            limZ -= 180.0f;
        }
        if (mg->actor->pos.z > limZ) {
            mg->actor->pos.z = limZ;
        }
        if (mg->actor->pos.x < -350.0f || mg->actor->pos.x > 350.0f) {
            if (mg->actor->pos.z < -8650.0f) {
                mg->actor->pos.z = -8650.0f;
            }
        }
        if ((mg->actor->colGroundAttr & 0x40) != 0 || mg->actor->pos.z < -8700.0f) {
            lbl_1_bss_1EC[i].done = 1;
            cnt++;
        }
        fn_1_39E4(&lbl_1_bss_1EC[i], i);
        fn_1_4A1C(&lbl_1_bss_1EC[i], i);
        if (mg->actor->pos.z > 5590.0f && lbl_1_bss_1EC[i].charNo == 6) {
            if ((lbl_1_bss_1EC[i].mg->actor->colGroundAttr & 0xBF80) != 0) {
                if (lbl_1_bss_1EC[i].shifted == 0) {
                    if (HuPadStkX[lbl_1_bss_1EC[i].padNo] != 0 || HuPadStkY[lbl_1_bss_1EC[i].padNo] != 0) {
                        lbl_1_bss_1EC[i].mg->omObj->mtnId[2] = lbl_1_bss_1EC[i].mot[1];
                        CharMotionShiftSet(lbl_1_bss_1EC[i].charNo, lbl_1_bss_1EC[i].mot[1], 0.0f, 5.0f, 0x40000001);
                        lbl_1_bss_1EC[i].shifted = 1;
                    }
                }
            } else if (lbl_1_bss_1EC[i].shifted == 1) {
                lbl_1_bss_1EC[i].mg->omObj->mtnId[2] = lbl_1_bss_1EC[i].defMot;
                lbl_1_bss_1EC[i].shifted = 0;
                HuPadStkX[lbl_1_bss_1EC[i].padNo] = 0;
                HuPadStkY[lbl_1_bss_1EC[i].padNo] = 0;
            }
        }
    }
    if (cnt > 1) {
        pick = frandmod(cnt);
        for (i = 0; i < 2; i++) {
            if (i == pick) {
                isPick = 1;
            } else {
                isPick = 0;
            }
            lbl_1_bss_1EC[i].done = isPick;
        }
    }
}

/* Per-player course logic: checkpoint states in timer, rescue after falling off the course (unk20). */
void fn_1_39E4(M762PLAYER *p, s32 idx)
{
    Vec pos;
    Vec delta;
    MGPLAYER *mg = p->mg;
    f32 mag;
    f32 limA;
    f32 limB;
    s32 se;

    if ((mg->actor->colGroundAttr & 0x2) != 0) {
        if (mg->actor->pos.z < 0.0f && p->timer == 0x30) {
            p->timer = 0x31;
        }
    } else if ((mg->actor->colGroundAttr & 0x4) != 0) {
        if (mg->actor->pos.z >= 0.0f) {
            if (p->timer == 0x10) {
                p->timer = 0x20;
            }
        } else if (p->timer == 0x31) {
            p->timer = 0x40;
        }
    } else if ((mg->actor->colGroundAttr & 0x8) != 0) {
        if (mg->actor->pos.z >= 0.0f) {
            if (p->timer == 0x20) {
                p->timer = 0x21;
            }
        } else if (p->timer == 0x40) {
            p->timer = 0x50;
        }
    } else if ((mg->actor->colGroundAttr & 0x10) != 0) {
        if (mg->actor->pos.z >= 0.0f) {
            if (p->timer == 0x21) {
                p->timer = 0x30;
            }
        } else if (p->timer == 0x50) {
            p->timer = 0x51;
        }
    } else if ((mg->actor->colGroundAttr & 0x20) != 0) {
        if (mg->actor->pos.z < 0.0f && p->timer == 0x51) {
            p->timer = 0x52;
        }
    }
    if (p->stage == 0) {
        if (mg->actor->pos.z < lbl_1_data_624[1].z - 100.0f && p->timer == 0x10) {
            p->timer = 0x20;
        }
    } else if (p->stage == 1) {
        if (mg->actor->pos.z < lbl_1_data_624[2].z - 100.0f && p->timer == 0x21) {
            p->timer = 0x30;
        }
    } else if (p->stage == 2) {
        if (mg->actor->pos.z < lbl_1_data_624[3].z - 100.0f && p->timer == 0x31) {
            p->timer = 0x40;
        }
    } else if (p->stage == 3) {
        if (mg->actor->pos.z < lbl_1_data_624[4].z - 100.0f && p->timer == 0x40) {
            p->timer = 0x50;
        }
    }
    Hu3DModelPosGet(p->mdl, &pos);
    if (p->unk20 != 0) {
        if ((mg->actor->colGroundAttr & 0x100) != 0) {
            p->unk80 = 1;
        } else if (p->unk20 == 1 && p->unk80 == 0) {
            mg->actor->pos.z += 7.0f;
        }
        if (p->unk80 != 0) {
            pos.z -= 130.0f;
        }
        if (p->stage == 1) {
            if (mg->actor->pos.z <= 5100.0f && mg->actor->pos.z >= 4900.0f) {
                pos.z = 4950.0f;
            } else if (mg->actor->pos.z <= 4750.0f && mg->actor->pos.z >= 4550.0f) {
                pos.z = 4600.0f;
            } else if (mg->actor->pos.z <= 4400.0f && mg->actor->pos.z >= 4200.0f) {
                pos.z = 4250.0f;
            } else if (mg->actor->pos.z <= 3900.0f && mg->actor->pos.z >= 3700.0f) {
                pos.z = 3750.0f;
            } else if (mg->actor->pos.z <= 3550.0f && mg->actor->pos.z >= 3350.0f) {
                pos.z = 3400.0f;
            } else if (mg->actor->pos.z <= 3200.0f && mg->actor->pos.z >= 3000.0f) {
                pos.z = 3050.0f;
            } else if (mg->actor->pos.z <= 2850.0f && mg->actor->pos.z >= 2650.0f) {
                pos.z = 2700.0f;
            } else if (mg->actor->pos.z <= 2500.0f && mg->actor->pos.z >= 2300.0f) {
                pos.z = 2350.0f;
            }
        } else if (p->stage == 4) {
            if (mg->actor->pos.z <= -6000.0f && mg->actor->pos.z >= -6250.0f) {
                pos.z = -6150.0f;
            } else if (mg->actor->pos.z <= -6400.0f && mg->actor->pos.z >= -6650.0f) {
                pos.z = -6550.0f;
            } else if (mg->actor->pos.z <= -6800.0f && mg->actor->pos.z >= -7050.0f) {
                pos.z = -6950.0f;
            } else if (mg->actor->pos.z <= -7350.0f && mg->actor->pos.z >= -7600.0f) {
                pos.z = -7500.0f;
            } else if (mg->actor->pos.z <= -7750.0f && mg->actor->pos.z >= -8000.0f) {
                pos.z = -7900.0f;
            } else if (mg->actor->pos.z <= -8150.0f && mg->actor->pos.z >= -8400.0f) {
                pos.z = -8300.0f;
            }
        }
    }
    if (p->unk20 == 0) {
        p->shadowPos = pos;
        p->shadowPos.y = 2000.0f;
        Hu3DModelPosSetV(p->shadowMdl, &p->shadowPos);
        if (p->timer != 0x31) {
            limA = -100.0f;
        } else {
            limA = -200.0f;
        }
        limB = limA;
        if (pos.y < limB) {
            p->unk20 = 1;
            p->camMode = -1;
            MgPlayerAttrSet(mg, 1);
            Hu3DModelShadowDispOff(p->mdl);
            omVibrate(p->no, 0x14, 7, 3);
            p->unk80 = 0;
            se = (p->charNo == 0) ? 0x1FE
                : (p->charNo == 1) ? 0x1E6
                : (p->charNo == 2) ? 0x246
                : (p->charNo == 3) ? 0x2A6
                : (p->charNo == 4) ? 0x276
                : (p->charNo == 5) ? 0x19E
                : (p->charNo == 6) ? 0x28E
                : (p->charNo == 7) ? 0x1B6
                : (p->charNo == 8) ? 0x25E
                : (p->charNo == 9) ? 0x1CE
                : (p->charNo == 10) ? 0x216
                : (p->charNo == 11) ? 0x22E
                : 0;
            fn_1_9258(se, p->mdl, lbl_1_data_28[idx], -1, idx);
        }
    } else if (p->unk20 == 1) {
        MgPlayerAttrSet(mg, 1);
        if (pos.y < -1000.0f) {
            MgPlayerDespawn(mg);
            mg->actor->rotY = -25.0f;
            p->unk20 = 2;
            p->unk24 = 0;
            Hu3DModelAttrReset(p->shadowMdl, 1);
            p->shadowPos = pos;
            p->shadowPos.y = 2000.0f;
        }
    } else if (p->unk20 == 2) {
        p->shadowPos.y = 2000.0 - 3000.0 * sin(M_PI * (f32)p->unk24 / 180.0);
        Hu3DModelPosSetV(p->shadowMdl, &p->shadowPos);
        if (++p->unk24 >= 0x5A) {
            p->unk20 = 3;
            p->unk24 = 0;
            CharMotionShiftSet(p->charNo, p->mot[4], 0.0f, 8.0f, 0x40000001);
            Hu3DModelRotSet(p->mdl, 0.0f, -25.0f, 0.0f);
        }
    } else if (p->unk20 == 3) {
        p->shadowPos.y = -1000.0 + 1550.0 * sin(M_PI * (f32)p->unk24 / 180.0);
        Hu3DModelPosSetV(p->shadowMdl, &p->shadowPos);
        Hu3DModelObjPosGet(p->shadowMdl, lbl_1_data_660, &pos);
        pos.y -= 130.0f;
        if (p->charNo == 6) {
            pos.y += 80.0f;
        } else {
            pos.y += 60.0f;
        }
        pos.z = 100.0f + p->shadowPos.z;
        Hu3DModelPosSetV(p->mdl, &pos);
        if (++p->unk24 >= 0x5A) {
            p->unk20 = 4;
            p->unk24 = 0;
            p->camMode = 1;
            Hu3DModelShadowDispOn(p->mdl);
            Hu3DModelShadowDispOn(p->shadowMdl);
            p->camPos = lbl_1_data_54C[(p->timer & 0xF0) >> 4][p->timer & 0xF];
        }
    } else if (p->unk20 == 4) {
        p->camPos.y = p->shadowPos.y;
        PSVECSubtract(&p->camPos, &p->shadowPos, &delta);
        mag = PSVECMag(&delta);
        PSVECNormalize(&delta, &delta);
        PSVECScale(&delta, &delta, mag / 15.0f);
        PSVECAdd(&delta, &p->shadowPos, &p->shadowPos);
        Hu3DModelPosSetV(p->shadowMdl, &p->shadowPos);
        Hu3DModelObjPosGet(p->shadowMdl, lbl_1_data_660, &pos);
        pos.y -= 130.0f;
        if (p->charNo == 6) {
            pos.y += 80.0f;
        } else {
            pos.y += 60.0f;
        }
        pos.z = 100.0f + p->shadowPos.z;
        Hu3DModelPosSetV(p->mdl, &pos);
        if (mag < 1.0f) {
            p->unk20 = 5;
            pos.x = p->camPos.x;
            MgPlayerSpawn(mg, &pos);
            MgPlayerAttrSet(mg, 1);
            p->respawn = p->shadowPos;
            p->respawn.x -= 900.0f;
        }
    } else if (p->unk20 == 5) {
        PSVECSubtract(&p->respawn, &p->shadowPos, &delta);
        mag = PSVECMag(&delta);
        PSVECNormalize(&delta, &delta);
        PSVECScale(&delta, &delta, mag / 15.0f);
        PSVECAdd(&delta, &p->shadowPos, &p->shadowPos);
        Hu3DModelPosSetV(p->shadowMdl, &p->shadowPos);
        MgPlayerAttrSet(mg, 1);
        if ((mg->actor->colGroundAttr & 0x407F) != 0) {
            MgPlayerAttrReset(mg, 1);
            p->camMode = 0;
        }
        if (mag < 100.0f) {
            p->unk20 = 0;
            p->unk80 = 0;
            Hu3DModelAttrSet(p->shadowMdl, 1);
            Hu3DModelShadowDispOff(p->shadowMdl);
        }
    }
}

/* Scripted section (unk1C = step): COM-style run up the ramps, then a ride to the end of the course. */
void fn_1_4A1C(M762PLAYER *p, s32 idx)
{
    Vec steps[5] = { { 0.0f, 100.0f, 1780.0f }, { 0.0f, 200.0f, 1680.0f }, { 0.0f, 300.0f, 1580.0f }, { 0.0f, 400.0f, 1480.0f },
        { 0.0f, 400.0f, 1260.2f } };
    Vec tgt;
    Vec cur;
    Vec pos;
    Vec delta;
    Mtx mtx;
    MGPLAYER *mg = p->mg;
    f32 ang;
    f32 dist;
    s32 speed;

    if (p->unk20 == 0 && p->unk1C <= 5) {
        Hu3DModelPosGet(p->mdl, &pos);
        if (p->unk1C == -1) {
            if (pos.y >= 0.0f && pos.z < lbl_1_data_24C.z && p->timer == 0x30) {
                p->unk1C = 0;
                p->unk80 = 0;
            }
        } else if (p->unk1C < 5) {
            ang = 0.0f;
            speed = 0;
            if (p->unk80 == 0) {
                cur = pos;
                tgt = steps[p->unk1C];
                cur.y = tgt.y = 0.0f;
                PSVECSubtract(&tgt, &cur, &delta);
                dist = PSVECMag(&delta);
                if (dist > 6.0f) {
                    ang = 180.0 * (atan2(delta.x, delta.z) / M_PI);
                    ang += 25.0f;
                    speed = 0x23;
                } else {
                    p->unk80 = 1;
                }
            }
            if (p->unk1C < 4) {
                MgPlayerAttrReset(mg, 1);
                if ((mg->actor->colGroundAttr & 0x407F) != 0) {
                    MgPlayerPadSet(mg, (s32)(speed * sin(M_PI * ang / 180.0)), (s32)(speed * -cos(M_PI * ang / 180.0)),
                        0x100, 0);
                    if (pos.y < 500.0f) {
                        p->unk1C = 4;
                    }
                    if (pos.y < 400.0f) {
                        p->unk1C = 3;
                    }
                    if (pos.y < 300.0f) {
                        p->unk1C = 2;
                    }
                    if (pos.y < 200.0f) {
                        p->unk1C = 1;
                    }
                    if (pos.y < 100.0f) {
                        p->unk1C = 0;
                    }
                    p->unk80 = 0;
                } else {
                    MgPlayerPadSet(mg, (s32)(speed * sin(M_PI * ang / 180.0)), (s32)(speed * -cos(M_PI * ang / 180.0)),
                        0, 0x100);
                }
            } else if (p->unk1C == 4) {
                MgPlayerComStkOn(mg);
                if (MgActorVecChase(mg, &steps[p->unk1C], 8.0f, 6.0f)) {
                    mg->actor->pos = steps[p->unk1C];
                    p->unk1C++;
                    p->unk24 = -15;
                }
            }
        } else {
            MgPlayerAttrSet(mg, 1);
            p->unk24++;
            if (p->unk24 == 0) {
                CharMotionShiftSet(p->charNo, p->mot[5], 0.0f, 8.0f, 0);
                MgPlayerDespawn(mg);
            } else if (p->unk24 == 5) {
                Hu3DModelAttrReset(p->unk70[0], 0x40000002);
                Hu3DModelAttrReset(p->unk70[1], 0x40000002);
            } else if (p->unk24 == 0x23) {
                if (idx == 0) {
                    lbl_1_bss_8[0] = HuAudFXPlay(0x6BE);
                } else {
                    lbl_1_bss_8[1] = HuAudFXPlay(0x6BF);
                }
            } else if (p->unk24 == 0x10E) {
                if (idx == 0) {
                    if (lbl_1_bss_8[0] != -1) {
                        HuAudFXStop(lbl_1_bss_8[0]);
                        lbl_1_bss_8[0] = -1;
                    }
                    HuAudFXPlay(0x6C0);
                } else {
                    if (lbl_1_bss_8[1] != -1) {
                        HuAudFXStop(lbl_1_bss_8[1]);
                        lbl_1_bss_8[1] = -1;
                    }
                    HuAudFXPlay(0x6C1);
                }
            } else if (p->unk24 == 0x13A) {
                p->unk1C++;
                p->unk24 = 0;
                pos = *(Vec *)&mg->actor->pos;
                MgPlayerSpawn(mg, &pos);
                MgPlayerAttrReset(mg, 1);
            }
            Hu3DMotionCalc(p->unk70[1]);
            Hu3DModelObjMtxGet(p->unk70[1], lbl_1_data_66B, mtx);
            Hu3DMtxTransGet(mtx, &pos);
            Hu3DModelPosSetV(p->mdl, &pos);
            mg->actor->pos = *(HuVecF *)&pos;
            Hu3DMtxRotGet(mtx, &delta);
            Hu3DModelRotSetV(p->mdl, &delta);
        }
    }
}

/* Registers the course models as collision. */
void fn_1_518C(void)
{
    s16 models[34];
    s32 n = 0;

    n += fn_1_51F8(&models[n]);
    MgActorColMapInit(models, n, n);
}

void fn_1_51D8(void)
{
    fn_1_60DC();
}

/* Builds the course: sky, scenery, hazards, speed markers and spectators. Returns the number of collision models. */
s32 fn_1_51F8(s16 *list)
{
    s32 n = 0;
    Vec spectatorPos[3] = { { -250.0f, 0.0f, -9500.0f }, { 250.0f, 0.0f, -9500.0f }, { 115.0f, 350.0f, -9665.0f } };
    s16 link[6];
    Vec pos;
    s32 i;
    s32 j;
    s16 mdl;
    s32 r;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            if (i == 0) {
                lbl_1_bss_36[i][j] = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0000 + j, 0x10000000, 2));
            } else {
                lbl_1_bss_36[i][j] = Hu3DModelLink(lbl_1_bss_36[0][j]);
            }
            Hu3DModelCameraSet(lbl_1_bss_36[i][j], lbl_1_data_28[i]);
            Hu3DModelPosSet(lbl_1_bss_36[i][j], 0.0f, 0.0f, 0.0f);
            Hu3DModelLayerSet(lbl_1_bss_36[i][j], 4);
            if (i == 1 || j == 0) {
                Hu3DModelAttrSet(lbl_1_bss_36[i][j], 1);
            }
        }
    }
    lbl_1_bss_34 = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0003, 0x10000000, 2));
    Hu3DModelCameraSet(lbl_1_bss_34, lbl_1_data_28[0]);
    Hu3DModelPosSet(lbl_1_bss_34, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(lbl_1_bss_34, 4);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 5; j++) {
            if (i == 0) {
                lbl_1_bss_20[i][j] = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0004 + j, 0x10000000, 2));
            } else {
                lbl_1_bss_20[i][j] = Hu3DModelLink(lbl_1_bss_20[0][j]);
            }
            Hu3DModelCameraSet(lbl_1_bss_20[i][j], lbl_1_data_28[i]);
            Hu3DModelPosSet(lbl_1_bss_20[i][j], 0.0f, 0.0f, 0.0f);
            Hu3DModelLayerSet(lbl_1_bss_20[i][j], 4);
            Hu3DModelShadowMapSet(lbl_1_bss_20[i][j]);
            if (i == 0) {
                mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0009 + j, 0x10000000, 2));
                link[j] = mdl;
            } else {
                mdl = Hu3DModelLink(link[j]);
            }
            Hu3DModelCameraSet(mdl, lbl_1_data_28[i]);
            Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
            Hu3DModelLayerSet(mdl, 4);
            if (j == 2) {
                Hu3DModelAttrSet(mdl, 0x40000002);
                lbl_1_bss_1EC[i].unk70[0] = mdl;
            }
            if (i == 0 && j == 0) {
                lbl_1_bss_1EC[i].mark[j] = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C000F, 0x10000000, 2));
            } else {
                lbl_1_bss_1EC[i].mark[j] = Hu3DModelLink(lbl_1_bss_1EC[0].mark[0]);
            }
            Hu3DModelCameraSet(lbl_1_bss_1EC[i].mark[j], lbl_1_data_28[i]);
            Hu3DModelPosSetV(lbl_1_bss_1EC[i].mark[j], &lbl_1_data_624[j]);
            Hu3DModelLayerSet(lbl_1_bss_1EC[i].mark[j], 4);
            Hu3DModelAttrSet(lbl_1_bss_1EC[i].mark[j], 0x40000002);
        }
        if (i == 0) {
            lbl_1_bss_1EC[i].unk70[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C000E, 0x10000000, 2));
        } else {
            lbl_1_bss_1EC[i].unk70[1] = Hu3DModelLink(lbl_1_bss_1EC[0].unk70[1]);
        }
        Hu3DModelCameraSet(lbl_1_bss_1EC[i].unk70[1], lbl_1_data_28[i]);
        Hu3DModelPosSet(lbl_1_bss_1EC[i].unk70[1], 0.0f, 0.0f, 0.0f);
        Hu3DModelLayerSet(lbl_1_bss_1EC[i].unk70[1], 4);
        Hu3DModelAttrSet(lbl_1_bss_1EC[i].unk70[1], 0x40000002);
    }
    for (i = 0; i < 2; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0010 + i, 0x10000000, 2));
        Hu3DModelCameraSet(mdl, 3);
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrSet(mdl, 1);
        *list = mdl;
        list++;
        n++;
    }
    link[0] = link[1] = link[2] = -1;
    for (i = 0; i < 0x1C; i++) {
        r = frandmod(3);
        if (r == 0) {
            if (link[0] == -1) {
                lbl_1_bss_EC[i].mdl[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0018, 0x10000000, 2));
                link[0] = lbl_1_bss_EC[i].mdl[0];
            } else {
                lbl_1_bss_EC[i].mdl[0] = Hu3DModelLink(link[0]);
            }
        } else if (r == 1) {
            if (link[1] == -1) {
                lbl_1_bss_EC[i].mdl[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0019, 0x10000000, 2));
                link[1] = lbl_1_bss_EC[i].mdl[0];
            } else {
                lbl_1_bss_EC[i].mdl[0] = Hu3DModelLink(link[1]);
            }
        } else {
            if (link[2] == -1) {
                lbl_1_bss_EC[i].mdl[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C001A, 0x10000000, 2));
                link[2] = lbl_1_bss_EC[i].mdl[0];
            } else {
                lbl_1_bss_EC[i].mdl[0] = Hu3DModelLink(link[2]);
            }
        }
        Hu3DModelCameraSet(lbl_1_bss_EC[i].mdl[0], 3);
        lbl_1_data_3FC[i].x += lbl_1_data_54C[1][0].x;
        lbl_1_data_3FC[i].z = lbl_1_data_54C[1][0].z - lbl_1_data_3FC[i].z;
        Hu3DModelPosSetV(lbl_1_bss_EC[i].mdl[0], &lbl_1_data_3FC[i]);
        Hu3DModelRotSet(lbl_1_bss_EC[i].mdl[0], 0.0f, (u32)frandmod(0x168), 0.0f);
        Hu3DModelScaleSet(lbl_1_bss_EC[i].mdl[0], 0.7f, 1.0f, 0.7f);
        Hu3DModelLayerSet(lbl_1_bss_EC[i].mdl[0], 4);
        Hu3DModelAttrSet(lbl_1_bss_EC[i].mdl[0], 1);
        if (i == 0) {
            lbl_1_bss_EC[i].mdl[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0017, 0x10000000, 2));
        } else {
            lbl_1_bss_EC[i].mdl[1] = Hu3DModelLink(lbl_1_bss_EC[0].mdl[1]);
        }
        Hu3DModelCameraSet(lbl_1_bss_EC[i].mdl[1], 3);
        pos = lbl_1_data_3FC[i];
        pos.y += 0.3f;
        Hu3DModelPosSetV(lbl_1_bss_EC[i].mdl[1], &pos);
        Hu3DModelScaleSet(lbl_1_bss_EC[i].mdl[1], 0.93f, 1.0f, 0.93f);
        Hu3DModelLayerSet(lbl_1_bss_EC[i].mdl[1], 5);
        Hu3DModelAttrSet(lbl_1_bss_EC[i].mdl[1], 1);
        if (i != 0xE && i != 0x10 && i != 0x14 && i != 0x16 && i != 0x17 && i != 0x19 && i != 0x1A) {
            pos = lbl_1_data_3FC[i];
            if (i == 0xD || i == 0xF || i == 0x13) {
                if (i == 0xD) {
                    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0013, 0x10000000, 2));
                    link[3] = mdl;
                } else {
                    mdl = Hu3DModelLink(link[3]);
                }
                pos.x += 75.0f;
            } else if (i == 0x15 || i == 0x18) {
                if (i == 0x15) {
                    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0014, 0x10000000, 2));
                    link[4] = mdl;
                } else {
                    mdl = Hu3DModelLink(link[4]);
                }
                pos.x += 150.0f;
            } else {
                if (i == 0) {
                    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C0012, 0x10000000, 2));
                    link[5] = mdl;
                } else {
                    mdl = Hu3DModelLink(link[5]);
                }
            }
            Hu3DModelCameraSet(mdl, 3);
            Hu3DModelPosSetV(mdl, &pos);
            Hu3DModelAttrSet(mdl, 1);
            *list = mdl;
            list++;
            n++;
        }
    }
    lbl_1_bss_E8 = 3;
    for (i = 0; i < 3; i++) {
        lbl_1_bss_64[i].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8C001B, 0x10000000, 2));
        Hu3DModelCameraSet(lbl_1_bss_64[i].mdl, 3);
        Hu3DModelPosSetV(lbl_1_bss_64[i].mdl, &spectatorPos[i]);
        Hu3DModelLayerSet(lbl_1_bss_64[i].mdl, 4);
        for (j = 0; j < 3; j++) {
            lbl_1_bss_64[i].mot[j] = Hu3DJointMotion(lbl_1_bss_64[i].mdl, HuDataSelHeapReadNum(0x8C001C + j, 0x10000000, 2));
        }
        Hu3DMotionSet(lbl_1_bss_64[i].mdl, lbl_1_bss_64[i].mot[0]);
        Hu3DModelAttrSet(lbl_1_bss_64[i].mdl, 0x40000001);
        lbl_1_bss_64[i].timer = 0;
    }
    return n;
}

/* Shows the scenery group near each player and hides the one behind; flips the hazard visibility by camera. */
void fn_1_60DC(void)
{
    MGPLAYER *mg;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        mg = lbl_1_bss_1EC[i].mg;
        if (mg->actor->pos.z < 300.0f) {
            Hu3DModelAttrSet(lbl_1_bss_20[i][0], 1);
            Hu3DModelAttrSet(lbl_1_bss_20[i][1], 1);
            Hu3DModelAttrReset(lbl_1_bss_20[i][3], 1);
            Hu3DModelAttrReset(lbl_1_bss_20[i][4], 1);
            Hu3DModelAttrSet(lbl_1_bss_36[i][0], 1);
            Hu3DModelAttrReset(lbl_1_bss_36[i][2], 1);
            for (j = 0; j < 3; j++) {
                Hu3DModelAttrReset(lbl_1_bss_64[j].mdl, 1);
            }
            for (j = 0; j < 0x1C; j++) {
                if (lbl_1_bss_E8 == 3) {
                    if (i == 0) {
                        lbl_1_bss_E8 = 2;
                    } else {
                        lbl_1_bss_E8 = 1;
                    }
                    Hu3DModelCameraSet(lbl_1_bss_EC[j].mdl[0], lbl_1_bss_E8);
                    Hu3DModelCameraSet(lbl_1_bss_EC[j].mdl[1], lbl_1_bss_E8);
                } else if ((lbl_1_bss_E8 == 1 && i == 0) || (lbl_1_bss_E8 == 2 && i == 1)) {
                    Hu3DModelAttrSet(lbl_1_bss_EC[j].mdl[0], 1);
                    Hu3DModelAttrSet(lbl_1_bss_EC[j].mdl[1], 1);
                }
            }
        }
    }
}

void fn_1_6344(void)
{
}

#define COM (lbl_1_bss_15C[idx])
#define PLR (lbl_1_bss_1EC[idx])

/* x target jitter: +/- frandmod(range) around `base`. */
#define JITTER_X(base, range)                                                                                          \
    if ((u32)frandmod(2) != 0) {                                                                                       \
        COM.tgtX = (base) + (f32)(u32)frandmod(range);                                                                 \
    } else {                                                                                                           \
        COM.tgtX = (base) - (f32)(u32)frandmod(range);                                                                 \
    }

/* z target: usually the waypoint, sometimes a point half way to the previous/next one (limited by skips). */
#define JITTER_Z(tbl, cur, prev, next, last, freq, maxSkips)                                                           \
    if ((u32)frandmod(freq) == 0) {                                                                                      \
        if (step != 0 && step != (last) && COM.skips < (maxSkips)) {                                                   \
            if ((u32)frandmod(2) != 0) {                                                                               \
                COM.tgtZ = (cur).z - ((cur).z - (prev).z) / 2.0f;                                                      \
            } else {                                                                                                   \
                COM.tgtZ = (cur).z + ((next).z - (cur).z) / 2.0f;                                                      \
            }                                                                                                          \
            COM.skips++;                                                                                               \
        } else {                                                                                                       \
            COM.tgtZ = (cur).z;                                                                                        \
        }                                                                                                              \
    } else {                                                                                                           \
        COM.tgtZ = (cur).z;                                                                                            \
    }

/* Steers the fake pad towards `tgt` (stick at full tilt, A held on the ground / pressed in the air). */
#define STEER_PAD()                                                                                                    \
    if ((mg->actor->colGroundAttr & 0x407F) != 0) {                                                                    \
        fn_1_9244(&COM, (s32)(speed * sin(M_PI * ang / 180.0)), (s32)(speed * -cos(M_PI * ang / 180.0)), 0x100, 0);   \
    } else {                                                                                                           \
        fn_1_9244(&COM, (s32)(speed * sin(M_PI * ang / 180.0)), (s32)(speed * -cos(M_PI * ang / 180.0)), 0, 0x100);   \
    }

/* COM for player `idx`. Follows a fixed set of waypoint sections (COM.section 0..5) with difficulty (COM.dif 0..3)
 * dependent randomness. Odd steps steer with the stick, the others use MgActorVecChase. */
void fn_1_6348(s32 idx)
{
    Vec pos;
    Vec tgt;
    Vec d;
    MGPLAYER *mg = PLR.mg;
    s32 step;
    s32 lane;
    s32 moving;
    s32 speed;
    f32 ang;
    f32 dist;

    if (PLR.unk20 != 0) {
        switch (PLR.timer) {
        case 0x10:
            COM.step = 0;
            COM.section = 0;
            break;
        case 0x20:
            COM.step = 0;
            COM.section = 1;
            break;
        case 0x21:
            COM.step = 4;
            COM.section = 1;
            break;
        case 0x30:
            COM.step = 0;
            COM.section = 2;
            break;
        case 0x31:
            COM.step = 0;
            COM.section = 3;
            break;
        case 0x40:
            COM.step = 2;
            COM.section = 3;
            break;
        case 0x50:
            COM.step = 0;
            COM.section = 4;
            break;
        case 0x51:
            COM.step = 6;
            COM.section = 4;
            break;
        case 0x52:
            COM.step = 0;
            COM.section = 5;
            break;
        }
        COM.tgtState = 0;
        return;
    }
    fn_1_9244(&COM, 0, 0, 0, 0);
    pos = *(Vec *)&mg->actor->pos;
    pos.y = 0.0f;
    moving = 0;
    COM.speed = (COM.dif == 3) ? 10.0f : (COM.dif == 2) ? 10.0f - (f32)(u32)frandmod(2) : 8.0f;
    if (COM.section == 0) {
        step = COM.step;
        if (COM.tgtState == 0) {
            if (step < 5) {
                if (step % 2 == 0) {
                    if (COM.lane == -1) {
                        COM.lane = frandmod(2);
                    } else {
                        COM.lane = (COM.lane == 0) ? 0 : (COM.lane == 1) ? frandmod(2) : 1;
                    }
                } else {
                    COM.lane = (COM.lane == 0) ? frandmod(2) : frandmod(2) + 1;
                }
            } else if (step != 5) {
                if (step == 6 || step == 8) {
                    COM.lane = (COM.lane == 0) ? 0 : frandmod(2);
                } else if (step == 7) {
                    COM.lane = (COM.lane == 0) ? frandmod(2) : 1;
                } else {
                    COM.lane = 0;
                }
            }
            COM.tgtState = 1;
        }
        lane = COM.lane;
        tgt.x = lbl_1_data_48[step][lane].x;
        tgt.y = 0.0f;
        tgt.z = lbl_1_data_54C[1][0].z - lbl_1_data_48[step][lane].z;
        moving = 1;
        MgPlayerComStkOn(mg);
        if (MgActorVecChase(mg, &tgt, COM.speed, 5.0f)) {
            MgPlayerComStkOff(mg);
            moving = 0;
            COM.step++;
            COM.tgtState = 0;
            if (step == 10) {
                COM.step = 0;
                COM.section++;
            }
        }
    } else if (COM.section == 1) {
        step = COM.step;
        if (step == 0 || step == 4) {
            tgt.x = lbl_1_data_1D4[step].x;
            tgt.y = 0.0f;
            tgt.z = lbl_1_data_1D4[step].z;
            moving = 1;
            MgPlayerComStkOn(mg);
            if (MgActorVecChase(mg, &tgt, COM.speed, 5.0f)) {
                MgPlayerComStkOff(mg);
                moving = 0;
                COM.step++;
                COM.tgtState = 0;
            }
        } else {
            if (COM.tgtState == 0) {
                if (COM.dif == 3) {
                    COM.tgtX = lbl_1_data_1D4[step].x;
                    COM.tgtZ = lbl_1_data_1D4[step].z;
                } else if (COM.dif == 2) {
                    if (step == 5 || step == 7) {
                        COM.tgtX = 20.0f + lbl_1_data_1D4[step].x;
                    } else if (step == 6 || step == 8) {
                        COM.tgtX = lbl_1_data_1D4[step].x - 20.0f;
                    } else {
                        JITTER_X(lbl_1_data_1D4[step].x, 10)
                    }
                    JITTER_Z(lbl_1_data_1D4, lbl_1_data_1D4[step], lbl_1_data_1D4[step - 1], lbl_1_data_1D4[step + 1], 9,
                        15, 1)
                } else if (COM.dif == 1) {
                    if (step == 5 || step == 7) {
                        COM.tgtX = 50.0f + lbl_1_data_1D4[step].x;
                    } else if (step == 6 || step == 8) {
                        COM.tgtX = lbl_1_data_1D4[step].x - 50.0f;
                    } else {
                        JITTER_X(lbl_1_data_1D4[step].x, 10)
                    }
                    JITTER_Z(lbl_1_data_1D4, lbl_1_data_1D4[step], lbl_1_data_1D4[step - 1], lbl_1_data_1D4[step + 1], 9,
                        5, 2)
                } else {
                    if (step == 5 || step == 7) {
                        COM.tgtX = 70.0f + lbl_1_data_1D4[step].x;
                    } else if (step == 6 || step == 8) {
                        COM.tgtX = lbl_1_data_1D4[step].x - 70.0f;
                    } else {
                        JITTER_X(lbl_1_data_1D4[step].x, 10)
                    }
                    JITTER_Z(lbl_1_data_1D4, lbl_1_data_1D4[step], lbl_1_data_1D4[step - 1], lbl_1_data_1D4[step + 1], 9,
                        3, 3)
                }
                COM.tgtState = 1;
            }
            tgt.x = COM.tgtX;
            tgt.y = 0.0f;
            tgt.z = COM.tgtZ;
            PSVECSubtract(&tgt, &pos, &d);
            dist = PSVECMag(&d);
            if (dist > 5.0f) {
                ang = 180.0 * (atan2(d.x, d.z) / M_PI);
                ang += 25.0f;
                speed = 0x38;
            } else {
                ang = 0.0f;
                speed = 0;
                if ((mg->actor->colGroundAttr & 0x407F) != 0) {
                    COM.step++;
                    COM.tgtState = 0;
                    if (step == 9) {
                        COM.step = 0;
                        COM.section++;
                        COM.skips = 0;
                    }
                    return;
                }
            }
            STEER_PAD()
        }
    } else if (COM.section == 2) {
        step = COM.step;
        tgt.x = lbl_1_data_24C.x;
        tgt.y = 0.0f;
        tgt.z = lbl_1_data_24C.z - 100.0f;
        if (PLR.unk1C == -1) {
            moving = 1;
            MgPlayerComStkOn(mg);
            MgActorVecChase(mg, &tgt, COM.speed, 5.0f);
        } else {
            moving = 0;
            COM.step = 0;
            COM.tgtState = 0;
            COM.section++;
        }
    } else if (COM.section == 3) {
        if (PLR.unk1C < 6) {
            return;
        }
        step = COM.step;
        if (step == 0 || step == 2 || step == 4 || step == 7 || step == 10 || (step == 1 && COM.dif == 0)) {
            tgt.x = lbl_1_data_258[step].x;
            tgt.y = 0.0f;
            tgt.z = lbl_1_data_258[step].z;
            moving = 1;
            MgPlayerComStkOn(mg);
            if (MgActorVecChase(mg, &tgt, COM.speed, 5.0f)) {
                MgPlayerComStkOff(mg);
                moving = 0;
                COM.step++;
                COM.tgtState = 0;
                if (step == 10) {
                    COM.step = 0;
                    COM.section++;
                    COM.lane = -1;
                }
                return;
            }
        } else {
            tgt.x = lbl_1_data_258[step].x;
            tgt.y = 0.0f;
            tgt.z = lbl_1_data_258[step].z;
            PSVECSubtract(&tgt, &pos, &d);
            dist = PSVECMag(&d);
            if (dist > 5.0f) {
                ang = 180.0 * (atan2(d.x, d.z) / M_PI);
                ang += 25.0f;
                speed = 0x38;
            } else {
                ang = 0.0f;
                speed = 0;
                if ((mg->actor->colGroundAttr & 0x407F) != 0) {
                    COM.step++;
                    COM.tgtState = 0;
                    return;
                }
            }
            STEER_PAD()
        }
    } else if (COM.section == 4) {
        step = COM.step;
        if (COM.tgtState == 0) {
            if (step == 0 || step == 6) {
                COM.lane = frandmod(2);
            }
            COM.tgtState = 1;
        }
        lane = COM.lane;
        if (step % 2 == 0) {
            if (((step == 2 || step == 4) && lane == 0) || ((step == 8 || step == 10) && lane == 1)) {
                if (COM.tgtState == 1) {
                    if (COM.dif == 3) {
                        COM.tgtX = lbl_1_data_2DC[step][lane].x;
                        COM.tgtZ = lbl_1_data_2DC[step][lane].z;
                    } else if (COM.dif == 2) {
                        JITTER_X(lbl_1_data_2DC[step][lane].x, 20)
                        COM.tgtZ = lbl_1_data_2DC[step][lane].z;
                    } else if (COM.dif == 1) {
                        JITTER_X(lbl_1_data_2DC[step][lane].x, 50)
                        COM.tgtZ = lbl_1_data_2DC[step][lane].z;
                    } else {
                        JITTER_X(lbl_1_data_2DC[step][lane].x, 70)
                        COM.tgtZ = lbl_1_data_2DC[step][lane].z;
                    }
                    COM.tgtState = 2;
                }
                tgt.x = COM.tgtX;
                tgt.y = 0.0f;
                tgt.z = COM.tgtZ;
            } else {
                tgt.x = lbl_1_data_2DC[step][lane].x;
                tgt.y = 0.0f;
                tgt.z = lbl_1_data_2DC[step][lane].z;
            }
            moving = 1;
            MgPlayerComStkOn(mg);
            if (MgActorVecChase(mg, &tgt, COM.speed, 5.0f)) {
                MgPlayerComStkOff(mg);
                moving = 0;
                COM.step++;
                COM.tgtState = 0;
            }
        } else {
            if (((step == 1 || step == 3) && lane == 0) || ((step == 7 || step == 9) && lane == 1)) {
                if (COM.tgtState == 1) {
                    if (COM.dif == 3) {
                        COM.tgtX = lbl_1_data_2DC[step][lane].x;
                        COM.tgtZ = lbl_1_data_2DC[step][lane].z;
                    } else if (COM.dif == 2) {
                        JITTER_X(lbl_1_data_2DC[step][lane].x, 20)
                        JITTER_Z(lbl_1_data_2DC, lbl_1_data_2DC[step][lane], lbl_1_data_2DC[step - 1][lane],
                            lbl_1_data_2DC[step + 1][lane], 0xB, 15, 1)
                    } else if (COM.dif == 1) {
                        JITTER_X(lbl_1_data_2DC[step][lane].x, 50)
                        JITTER_Z(lbl_1_data_2DC, lbl_1_data_2DC[step][lane], lbl_1_data_2DC[step - 1][lane],
                            lbl_1_data_2DC[step + 1][lane], 0xB, 5, 2)
                    } else {
                        JITTER_X(lbl_1_data_2DC[step][lane].x, 70)
                        JITTER_Z(lbl_1_data_2DC, lbl_1_data_2DC[step][lane], lbl_1_data_2DC[step - 1][lane],
                            lbl_1_data_2DC[step + 1][lane], 0xB, 3, 3)
                    }
                    COM.tgtState = 2;
                }
                tgt.x = COM.tgtX;
                tgt.y = 0.0f;
                tgt.z = COM.tgtZ;
            } else {
                tgt.x = lbl_1_data_2DC[step][lane].x;
                tgt.y = 0.0f;
                tgt.z = lbl_1_data_2DC[step][lane].z;
            }
            PSVECSubtract(&tgt, &pos, &d);
            dist = PSVECMag(&d);
            if (dist > 5.0f) {
                ang = 180.0 * (atan2(d.x, d.z) / M_PI);
                ang += 25.0f;
                speed = 0x38;
            } else {
                ang = 0.0f;
                speed = 0;
                if ((mg->actor->colGroundAttr & 0x407F) != 0) {
                    COM.step++;
                    COM.tgtState = 0;
                    if (step == 0xB) {
                        COM.step = 0;
                        COM.section++;
                        COM.lane = -1;
                        COM.skips = 0;
                    }
                    return;
                }
            }
            STEER_PAD()
        }
    } else if (COM.section == 5) {
        tgt.x = pos.x;
        tgt.y = 0.0f;
        tgt.z = -9250.0f;
        moving = 1;
        MgPlayerComStkOn(mg);
        MgActorVecChase(mg, &tgt, COM.speed, 5.0f);
    }
    if (moving == 0) {
        MgPlayerPadSet(mg, COM.stkX, COM.stkY, COM.btnDown, COM.btn);
    }
}

#pragma dont_inline on
void fn_1_9244(M762COM *com, s32 stkX, s32 stkY, s32 btnDown, s32 btn)
{
    com->stkX = stkX;
    com->stkY = stkY;
    com->btnDown = btnDown;
    com->btn = btn;
}

s32 fn_1_9258(s32 se, s16 model, s16 cam, s32 handle, s32 side)
{
    s32 v;
    s16 pan;
    s32 h;

    if (side == 0) {
        v = 0x38;
    } else {
        v = 0x48;
    }
    pan = v;
    if (se == -1) {
        h = handle;
    } else {
        h = HuAudFXPlay(se);
    }
    HuAudFXPanning(h, pan);
    return h;
}
#pragma dont_inline reset

s32 fn_1_92E8(s32 se, s16 model, s16 cam, s32 handle)
{
    s16 vol;
    s32 volMin = 0x68;
    s32 h;
    s32 volMax = 0x7F;
    f32 scale = 480.0f / (volMax - volMin);
    Vec pos = *(Vec *)((u8 *)Hu3DData + model * sizeof(HU3D_MODEL) + 0xCC);
    Vec scr;
    f32 y;

    Hu3D3Dto2D(&pos, cam, &scr);
    if (scr.x < 0.0f || scr.x > 576.0f) {
        return -1;
    }
    if (scr.y < 0.0f || scr.y > 480.0f) {
        return -1;
    }
    y = scr.y;
    vol = volMin + (s32)(y / scale);
    if (se == -1) {
        h = handle;
    } else {
        h = HuAudFXPlay(se);
    }
    HuAudFXVolSet(h, vol);
    return h;
}

/* Spectator process: picks a random idle motion for each spectator whenever its timer runs out. */
void fn_1_9480(void)
{
    s32 i;
    s32 r;

    for (i = 0; i < 3; i++) {
        if (lbl_1_bss_64[i].timer == 0) {
            r = frandmod(3);
            Hu3DMotionShiftSet(lbl_1_bss_64[i].mdl, lbl_1_bss_64[i].mot[r], 0.0f, 8.0f, 0x40000001);
            lbl_1_bss_64[i].timer = (r == 0) ? 0x34 : (r == 1) ? 0x34 : 0x20;
        } else {
            lbl_1_bss_64[i].timer--;
        }
    }
    HuPrcVSleep();
}

#undef COM
#undef PLR
