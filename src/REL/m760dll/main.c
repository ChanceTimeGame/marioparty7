#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/esprite.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/wipe.h"

/*
 * m760: 2 player minigame. Each player is a character (MgPlayer) on a stage with ten MgActor "props"
 * (the first three are placed at fixed spots, the rest are spawned by fn_1_5060/fn_1_3A9C and fly around).
 * Work structs are guesses from field use.
 */

int sprintf(); /* declared without a prototype: the original calls it with no crclr */

/* Per-player work (bss_540[2]); two players only. */
typedef struct M760Char_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 charNo;
    /* 0x06 */ s16 mdl;
    /* 0x08 */ s16 mot[8]; /* CharMotionCreate ids for data_88 */
    /* 0x18 */ s16 state;
    /* 0x1A */ s16 pad1A;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 timer;
    /* 0x28 */ u8 unk28[0x58 - 0x28];
    /* 0x58 */ f32 rotY;
    /* 0x5C */ s32 padNo;
    /* 0x60 */ s16 esp;
    /* 0x62 */ s16 pad62;
    /* 0x64 */ s32 unk64;
    /* 0x68 */ s32 result; /* 0 = won, -1 = lost, 1 = undecided */
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ s16 fxMdl[2];
    /* 0x74 */ s16 handMdl;
    /* 0x76 */ s16 pad76;
} M760CHAR; /* size 0x78 */

/* COM state, one per player (bss_4B0[2]). */
typedef struct M760Com_s {
    /* 0x00 */ s32 dif;
    /* 0x04 */ s32 iscom;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ u8 unk18[0x1C - 0x18];
    /* 0x1C */ s32 stkX;
    /* 0x20 */ s32 stkY;
    /* 0x24 */ s32 btnDown;
    /* 0x28 */ s32 btn;
    /* 0x2C */ u8 unk2C[0x30 - 0x2C];
    /* 0x30 */ f32 angle;
} M760COM; /* size 0x34 */

/* Prop (bss_118[10]). */
typedef struct M760Prop_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 mot[11];
    /* 0x18 */ u8 unk18[0x1C - 0x18];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8 unk20[0x24 - 0x20];
    /* 0x24 */ s32 motIdx;
    /* 0x28 */ MGACTOR *actor;
    /* 0x2C */ Vec pos;
    /* 0x38 */ Vec target;
    /* 0x44 */ f32 rotY;
    /* 0x48 */ f32 radius;
    /* 0x4C */ s32 owner;
    /* 0x50 */ s32 timer;
    /* 0x54 */ s32 rank;
    /* 0x58 */ s32 unk58;
} M760PROP; /* size 0x5C */

typedef struct M760GraphNode_s {
    /* 0x00 */ s32 nb[10];
    /* 0x28 */ s32 count;
} M760GRAPHNODE; /* size 0x2C */

typedef struct M760CamPreset_s {
    /* 0x00 */ Vec eye;
    /* 0x0C */ Vec target;
} M760CAMPRESET;

void fn_1_27C(s16 mode, s16 frame);
void fn_1_2B0(s16 mode, s16 frame);
void fn_1_2D0(s16 mode, s16 frame);
void fn_1_30C(s16 mode, s16 frame);
void fn_1_32C(s16 mode, s16 frame);
void fn_1_360(s16 mode, s16 frame);
void fn_1_380(s16 mode, s16 frame);
void fn_1_3A0(s16 mode, s16 frame);
void fn_1_D8(s16 mode, s16 frame);
void fn_1_3D4(void);
s32 fn_1_4A8(void);
s32 fn_1_644(void);
void fn_1_1580(void);
void fn_1_1704(void);
s32 fn_1_18B4(void);
void fn_1_21B8(void);
void fn_1_21F8(void);
void fn_1_224C(void);
void fn_1_2420(void);
void fn_1_2424(void);
void fn_1_2454(void);
void fn_1_2458(s32 idx);
void fn_1_27EC(void);
void fn_1_3124(void);
void fn_1_31D4(void);
int fn_1_3388(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
void fn_1_33C0(void);
void fn_1_3984(void);
void fn_1_3A9C(void);
void fn_1_432C(void);
void fn_1_47C4(void);
void fn_1_5060(s32 arg);
void fn_1_5364(void);
void fn_1_55C0(s32 arg);
int fn_1_59F0(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
void fn_1_5BE8(void);
void fn_1_5C5C(s16 mode, s16 frame);
s32 fn_1_5C7C(s16 *list);
void fn_1_646C(void);
void fn_1_6470(void);
void fn_1_6474(s32 idx);
void fn_1_7A20(M760COM *com, s32 stkX, s32 stkY, s32 btnDown, s32 btn);
s32 fn_1_7A34(s32 se, s16 mdl, s16 cam, s32 handle);
s32 fn_1_7BCC(s32 se, s16 mdl, s16 cam, s32 handle);
void fn_1_7D64(s16 mode, s16 frame);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, MGTIMER_POS_RIGHT, fn_1_D8, fn_1_27C, fn_1_2B0, fn_1_2D0, fn_1_30C, fn_1_32C, fn_1_360, fn_1_380, fn_1_3A0 };
s32 lbl_1_data_88[8] = { 0xB00000, 0xB00001, 0xAA00A3, 0xB00017, 0xAA0054, 0xAA003C, 0xB00006, 0xB0001B };
M760CAMPRESET lbl_1_data_28[4] = {
    { { 3.7f, 2896.263f, 3388.529f }, { 3.7f, 137.398f, -86.821f } },
    { { 0.0f, 457.247f, 1499.52f }, { 0.0f, 0.0f, 0.0f } },
    { { -289.098f, 850.056f, 831.084f }, { -289.098f, 545.878f, -166.453f } },
    { { 1.77f, 574.475f, 1997.394f }, { 1.77f, 37.115f, -55.85f } },
};
s32 lbl_1_data_A8[15] = { 30, 30, 40, 70, 37, 35, 30, -1, 50, -1, 55, -1, 0, 0, 0 };
Vec lbl_1_data_E4[7] = {
    { -900.0f, 900.0f, -449.101f },
    { -900.0f, 900.0f, 28.4176f },
    { -900.0f, 900.0f, 490.4747f },
    { 900.0f, 900.0f, -402.577f },
    { 900.0f, 900.0f, 305.8253f },
    { 900.0f, 900.0f, 625.0046f },
    { -298.431f, 900.0f, -800.0f },
};
Vec lbl_1_data_138[7] = {
    { -750.0f, 0.0f, -415.0f },
    { -730.0f, -135.0f, 0.0f },
    { -712.0f, -80.0f, 555.0f },
    { 840.0f, -50.0f, -375.0f },
    { 752.0f, -50.0f, 230.0f },
    { 688.0f, -70.0f, 650.0f },
    { -280.0f, 0.0f, -735.0f },
};
char lbl_1_data_18C[] = "ske_head";

/* Bss, declared in reverse so it is emitted in address order. */
MGTIMER *lbl_1_bss_678;
s16 lbl_1_bss_674;
Vec lbl_1_bss_668;
Vec lbl_1_bss_65C;
GXColor lbl_1_bss_658;
s32 lbl_1_bss_64C[3];
OMCAMERAVIEW lbl_1_bss_630;
M760CHAR lbl_1_bss_540[2];
s32 lbl_1_bss_538[2];
char lbl_1_bss_518[0x20];
M760COM lbl_1_bss_4B0[2];
M760PROP lbl_1_bss_118[10];
s16 lbl_1_bss_114;
s16 lbl_1_bss_106[7];
s16 lbl_1_bss_104;
s32 lbl_1_bss_100;
Vec lbl_1_bss_AC[7];
Vec lbl_1_bss_58[7];
s32 lbl_1_bss_54;
s32 lbl_1_bss_50;
s32 lbl_1_bss_4C;
s32 lbl_1_bss_48;
s32 lbl_1_bss_44;
s32 lbl_1_bss_40;
s32 lbl_1_bss_3C;
s32 lbl_1_bss_14[10];
s32 lbl_1_bss_10;
s32 lbl_1_bss_C;
s32 lbl_1_bss_8;
HUPROCESS *lbl_1_bss_4;
s32 lbl_1_bss_0;

void ObjectSetup(void)
{
    lbl_1_bss_4 = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_0);
}

/* Mode 0: camera, shadow, build the scene. */
void fn_1_D8(s16 mode, s16 frame)
{
    Vec pos = { 0.0f, 5000.0f, 1.0f };
    Vec up = { 0.0f, 1.0f, 0.0f };
    Vec target = { 0.0f, 0.0f, 0.0f };

    Hu3DCameraCreate(1);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraPerspectiveSet(1, 20.0f, 20.0f, 30000.0f, 1.2f);
    omAddObjEx(lbl_1_bss_4, 0x7FDA, 0, 0, -1, omOutView);
    Hu3DShadowCreate(30.0f, 20.0f, 10000.0f);
    Hu3DShadowColSet(0, 0, 0);
    Hu3DShadowTPLvlSet(0.4f);
    Hu3DShadowPosSet(&pos, &up, &target);
    fn_1_3D4();
    lbl_1_bss_0 = 0;
    MgSeqModeNext();
}

const GXColor lbl_1_rodata_60 = { 0xFF, 0xFF, 0xFF, 0x00 };
const Vec lbl_1_rodata_64 = { 0.8f, 0.8f, 0.8f };

void fn_1_27C(s16 mode, s16 frame)
{
    if (fn_1_644()) {
        MgSeqModeNext();
    } else {
        MgSeqModeChangeOff();
    }
}

void fn_1_2B0(s16 mode, s16 frame)
{
    fn_1_1580();
}

void fn_1_2D0(s16 mode, s16 frame)
{
    if (fn_1_4A8()) {
        lbl_1_bss_0 = 0;
        MgSeqModeNext();
    }
}

void fn_1_30C(s16 mode, s16 frame)
{
    fn_1_1704();
}

void fn_1_32C(s16 mode, s16 frame)
{
    if (fn_1_18B4()) {
        MgSeqModeNext();
    } else {
        MgSeqModeChangeOff();
    }
}

void fn_1_360(s16 mode, s16 frame)
{
    fn_1_21B8();
}

void fn_1_380(s16 mode, s16 frame)
{
    fn_1_21F8();
}

void fn_1_3A0(s16 mode, s16 frame)
{
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}

void fn_1_3D4(void)
{
    fn_1_224C();
    fn_1_2424();
    fn_1_5BE8();
    fn_1_27EC();
    fn_1_33C0();
    MgActorExec();
    lbl_1_bss_54 = 0;
    lbl_1_bss_50 = 0;
    lbl_1_bss_48 = 0;
    lbl_1_bss_44 = 0;
    lbl_1_bss_40 = 0;
    lbl_1_bss_3C = 0;
    lbl_1_bss_10 = 0;
    lbl_1_bss_4C = 0;
    lbl_1_bss_678 = NULL;
    lbl_1_bss_C = -1;
}

/* Main mode tick: returns 1 when the round is over. */
s32 fn_1_4A8(void)
{
    s32 done = 0;
    s32 i;

    if (lbl_1_bss_4C == 0x3F48) {
        lbl_1_bss_678 = MgTimerCreate(0);
        MgTimerParamSet(lbl_1_bss_678, 0x708, 0, 0);
        MgTimerPosSet(lbl_1_bss_678, 524.0f, 61.0f);
        MgTimerModeOnSet(lbl_1_bss_678, 0);
    }
    for (i = 0; i < 2; i++) {
        MgPlayerAttrReset(lbl_1_bss_540[i].mg, 1);
    }
    fn_1_3124();
    fn_1_3984();
    MgActorExec();
    lbl_1_bss_4C = lbl_1_bss_4C + 1;
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_540[i].result == -1) {
            done = 1;
        }
    }
    if (lbl_1_bss_678) {
        if (MgTimerDoneCheck(lbl_1_bss_678)) {
            HuPrcVSleep();
            done = 1;
        }
        if (done) {
            MgTimerModeOffSet(lbl_1_bss_678);
            MgTimerRecordDispOff(lbl_1_bss_678);
        }
    }
    return done;
}

/* Intro: a scripted showcase of both characters, then the three bystanders. Returns 1 when finished. */
s32 fn_1_644(void)
{
    s32 done = 0;
    s32 i;
    s32 hit;
    s32 ready;
    Vec pos;
    Vec screen;
    Vec ofs;

    if (lbl_1_bss_50 == 0) {
        lbl_1_bss_8 = HuAudFXPlay(0x6B6);
    }
    lbl_1_bss_50 = lbl_1_bss_50 + 1;
    if (lbl_1_bss_50 == 30) {
        for (i = 0; i < 2; i++) {
            CharMotionShiftSet(lbl_1_bss_540[i].charNo, lbl_1_bss_540[i].mot[2], 0.0f, 8.0f, 0x40000001);
            if (lbl_1_bss_540[i].charNo == 3) {
                Hu3DModelHookSet(lbl_1_bss_540[i].mdl, CharModelItemHookGet(lbl_1_bss_540[i].charNo, 2, 4),
                    lbl_1_bss_540[i].handMdl);
            }
        }
    } else if (lbl_1_bss_50 == 35) {
        for (i = 0; i < 2; i++) {
            if (lbl_1_bss_540[i].charNo == 3) {
                Hu3DModelAttrReset(lbl_1_bss_540[i].handMdl, 1);
            }
        }
    } else if (lbl_1_bss_50 == 175) {
        HuAudFXPlay(0x376);
    } else if (lbl_1_bss_50 == 195) {
        fn_1_2458(2);
        omCameraViewMove(&lbl_1_bss_630, 45, 0);
    } else if (lbl_1_bss_50 == 315) {
        fn_1_2458(1);
        omCameraViewMove(&lbl_1_bss_630, 45, 0);
        for (i = 0; i < 2; i++) {
            if (lbl_1_data_A8[lbl_1_bss_540[i].charNo] != -1) {
                Hu3DModelHookReset(lbl_1_bss_540[i].mdl);
            }
            Hu3DModelKill(lbl_1_bss_540[i].fxMdl[0]);
            Hu3DModelKill(lbl_1_bss_540[i].fxMdl[1]);
            if (lbl_1_bss_540[i].charNo == 3) {
                Hu3DModelHookReset(lbl_1_bss_540[i].mdl);
                Hu3DModelKill(lbl_1_bss_540[i].handMdl);
            }
            CharMotionSet(lbl_1_bss_540[i].charNo, lbl_1_bss_540[i].mot[0]);
            Hu3DModelAttrSet(lbl_1_bss_540[i].mdl, 0x40000002);
            MgActorRotYSet(lbl_1_bss_540[i].mg->actor, 180.0f);
        }
    } else if (lbl_1_bss_50 == 500) {
        fn_1_2458(0);
        omCameraViewMove(&lbl_1_bss_630, 45, 0);
        for (i = 0; i < 3; i++) {
            Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[7], (u32)frandmod(20), 8.0f, 0x40000001);
            lbl_1_bss_118[i].motIdx = 7;
            lbl_1_bss_118[i].rotY = 0.0f;
            MgActorRotYSet(lbl_1_bss_118[i].actor, lbl_1_bss_118[i].rotY);
            lbl_1_bss_118[i].timer = (i + 1) * frandmod(15);
        }
        Hu3DModelKill(lbl_1_bss_114);
        lbl_1_bss_54 = -1;
        HuAudFXFadeOut(lbl_1_bss_8, 1000);
    }
    for (i = 0; i < 2; i++) {
        if (lbl_1_data_A8[lbl_1_bss_540[i].charNo] != -1 && lbl_1_bss_50 == lbl_1_data_A8[lbl_1_bss_540[i].charNo] + 30) {
            if (lbl_1_bss_540[i].charNo == 8) {
                sprintf(lbl_1_bss_518, CharModelItemHookGet(lbl_1_bss_540[i].charNo, 2, 2));
            } else if (lbl_1_bss_540[i].charNo == 10) {
                sprintf(lbl_1_bss_518, CharModelItemHookGet(lbl_1_bss_540[i].charNo, 2, 4));
            } else if (lbl_1_bss_540[i].charNo == 4) {
                sprintf(lbl_1_bss_518, CharModelItemHookGet(lbl_1_bss_540[i].charNo, 2, 1));
            } else {
                sprintf(lbl_1_bss_518, CharModelItemHookGet(lbl_1_bss_540[i].charNo, 2, 0));
            }
            Hu3DModelHookSet(lbl_1_bss_540[i].mdl, lbl_1_bss_518, lbl_1_bss_540[i].fxMdl[1]);
            Hu3DModelAttrReset(lbl_1_bss_540[i].fxMdl[1], 1);
            Hu3DModelAttrSet(lbl_1_bss_540[i].fxMdl[0], 1);
        }
        hit = 0;
        if (lbl_1_bss_540[i].charNo == 0 && lbl_1_bss_50 == 105) {
            hit = 1;
        }
        if (lbl_1_bss_540[i].charNo == 1 && lbl_1_bss_50 == 95) {
            hit = 1;
        }
        if (lbl_1_bss_540[i].charNo == 2 && lbl_1_bss_50 == 112) {
            hit = 1;
        }
        if (lbl_1_bss_540[i].charNo == 3 && lbl_1_bss_50 == 117) {
            hit = 1;
        }
        if (lbl_1_bss_540[i].charNo == 4 && lbl_1_bss_50 == 100) {
            hit = 1;
        }
        if (lbl_1_bss_540[i].charNo == 5 && lbl_1_bss_50 == 104) {
            hit = 1;
        }
        if (lbl_1_bss_540[i].charNo == 6 && lbl_1_bss_50 == 99) {
            hit = 1;
        }
        if (lbl_1_bss_540[i].charNo == 7 && lbl_1_bss_50 == 118) {
            hit = 1;
        }
        if (lbl_1_bss_540[i].charNo == 8 && lbl_1_bss_50 == 106) {
            hit = 1;
        }
        if (lbl_1_bss_540[i].charNo == 9 && lbl_1_bss_50 == 103) {
            hit = 1;
        }
        if (lbl_1_bss_540[i].charNo == 10 && lbl_1_bss_50 == 125) {
            hit = 1;
        }
        if (lbl_1_bss_540[i].charNo == 11 && lbl_1_bss_50 == 70) {
            hit = 1;
        }
        if (hit) {
            fn_1_7A34(0x6B3, lbl_1_bss_540[i].mdl, 1, -1);
        }
    }
    if (lbl_1_bss_50 > 420) {
        if (lbl_1_bss_50 == 425) {
            HuAudFXPlay(0x6B5);
        }
        if (lbl_1_bss_54 == 0 && omCameraViewCheck(1)) {
            ready = 0;
            for (i = 0; i < 2; i++) {
                if (lbl_1_bss_540[i].charNo == 11) {
                    pos = lbl_1_bss_540[i].mg->actor->pos;
                } else {
                    Hu3DModelObjPosGet(lbl_1_bss_540[i].mdl, lbl_1_data_18C, &pos);
                }
                Hu3D3Dto2D(&pos, 1, &screen);
                ofs.x = 30.0f;
                ofs.y = 0.0f;
                if (lbl_1_bss_540[i].charNo == 3) {
                    ofs.y -= 20.0f;
                } else if (lbl_1_bss_540[i].charNo == 4) {
                    ofs.x += 10.0f;
                    ofs.y -= 10.0f;
                } else if (lbl_1_bss_540[i].charNo == 6) {
                    ofs.x += 5.0f;
                    ofs.x -= 10.0f;
                } else if (lbl_1_bss_540[i].charNo == 8) {
                    ofs.x += 5.0f;
                } else if (lbl_1_bss_540[i].charNo == 10) {
                    ofs.x += 5.0f;
                    ofs.y -= 30.0f;
                } else if (lbl_1_bss_540[i].charNo == 11) {
                    ofs.y -= 50.0f;
                }
                espPosSet(lbl_1_bss_540[i].esp, screen.x + ofs.x, screen.y + ofs.y);
                espDispOn(lbl_1_bss_540[i].esp);
                espAttrReset(lbl_1_bss_540[i].esp, 1);
                espSpeedSet(lbl_1_bss_540[i].esp, 1.0f);
                if (lbl_1_bss_540[i].timer <= 10) {
                    espTPLvlSet(lbl_1_bss_540[i].esp, 0.1f * lbl_1_bss_540[i].timer);
                } else if (lbl_1_bss_540[i].timer >= 60 && lbl_1_bss_540[i].timer <= 70) {
                    espTPLvlSet(lbl_1_bss_540[i].esp, 0.1f * (70 - lbl_1_bss_540[i].timer));
                }
                if (++lbl_1_bss_540[i].timer >= 70) {
                    ready++;
                    lbl_1_bss_540[i].timer = 70;
                    if (lbl_1_bss_540[i].esp != -1) {
                        espKill(lbl_1_bss_540[i].esp);
                        lbl_1_bss_540[i].esp = -1;
                    }
                }
            }
            if (ready == 2) {
                lbl_1_bss_54 = 1;
            }
        }
    }
    if (lbl_1_bss_54 == -1 && omCameraViewCheck(1)) {
        lbl_1_bss_50 = 0;
        lbl_1_bss_54 = 0;
        done = 1;
    }
    for (i = 0; i < 2; i++) {
        MgPlayerAttrSet(lbl_1_bss_540[i].mg, 1);
    }
    MgActorExec();
    return done;
}

/* Start mode tick: players pose, then the props begin their timers. */
void fn_1_1580(void)
{
    s32 i;

    fn_1_432C();
    lbl_1_bss_50 = lbl_1_bss_50 + 1;
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_50 == 15) {
            CharMotionShiftSet(lbl_1_bss_540[i].charNo, lbl_1_bss_540[i].mot[3], 0.0f, 8.0f, 0x40000001);
            Hu3DModelAttrReset(lbl_1_bss_540[i].mdl, 0x40000002);
        } else if (lbl_1_bss_50 >= 119) {
            MgPlayerAttrReset(lbl_1_bss_540[i].mg, 1);
        }
    }
    if (lbl_1_bss_50 >= 119) {
        for (i = 0; i < 3; i++) {
            lbl_1_bss_118[i].timer = (i + 1) * frandmod(15);
        }
    }
    MgActorExec();
    if (lbl_1_bss_C == -1) {
        lbl_1_bss_C = HuAudBGMPlay(0x3B);
    }
}

/* Finish mode: wait for both players to land, then play out the last 150 frames of props. */
void fn_1_1704(void)
{
    s32 i;
    s32 landed;

    for (i = 0; i < 2; i++) {
        MgPlayerAttrSet(lbl_1_bss_540[i].mg, 1);
        lbl_1_bss_4B0[i].iscom = 0;
    }
    lbl_1_bss_44 == 0; /* no-effect compare in the original (cntlzw result discarded), likely a typo for = */
    lbl_1_bss_44 = 1;
    lbl_1_bss_54 = 0;
    lbl_1_bss_50 = 0;
    if (lbl_1_bss_C != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_C, 1000);
        lbl_1_bss_C = -1;
    }
    while (1) {
        landed = 0;
        for (i = 0; i < 2; i++) {
            if ((lbl_1_bss_540[i].mg->actor->colGroundAttr & 0x407F) && lbl_1_bss_540[i].mg->mode == 0) {
                landed++;
            }
        }
        if (landed == 2) {
            break;
        }
        MgActorExec();
        HuPrcVSleep();
    }
    while (1) {
        fn_1_31D4();
        fn_1_47C4();
        MgActorExec();
        if (++lbl_1_bss_50 == 150) {
            break;
        }
        HuPrcVSleep();
    }
    lbl_1_bss_50 = 0;
}

/* PreWin mode: decide the outcome, turn the winner toward the loser and fade through to the result view. */
s32 fn_1_18B4(void)
{
    s32 done = 0;
    s32 i;
    s32 k;
    s32 winner;
    s32 steps;
    s32 cnt[2];
    f32 stepY;
    f32 target;
    f32 cur;
    f32 diff;
    Vec otherPos;
    Vec winPos;
    Vec delta;
    s32 idx;

    if (lbl_1_bss_50 == 0) {
        fn_1_5364();
        lbl_1_bss_54 = 2;
        winner = -1;
        cnt[0] = cnt[1] = 0;
        for (i = 0; i < 2; i++) {
            if (lbl_1_bss_540[i].result == 0) {
                lbl_1_bss_54 = 0;
                winner = i;
                cnt[0]++;
            }
            if (lbl_1_bss_540[i].result == -1) {
                cnt[1]++;
            }
        }
        if (cnt[0] == 2 || cnt[1] == 2) {
            lbl_1_bss_54 = 2;
            for (i = 0; i < 2; i++) {
                lbl_1_bss_540[i].result = 1;
            }
        }
        lbl_1_bss_50 = (lbl_1_bss_54 == 2) ? -1 : 1;
        lbl_1_bss_44 = (lbl_1_bss_54 == 2) ? 0 : 1;
        if (lbl_1_bss_54 == 0) {
            stepY = 0.0f;
            winPos = lbl_1_bss_540[winner].mg->actor->pos;
            otherPos = lbl_1_bss_540[winner ^ 1].mg->actor->pos;
            PSVECSubtract(&otherPos, &winPos, &delta);
            target = 180.0 * (atan2(delta.x, delta.z) / M_PI);
            cur = lbl_1_bss_540[winner].mg->actor->rotY;
            if (target < 0.0f) {
                target += 360.0f;
            }
            if (cur < 0.0f) {
                cur += 360.0f;
            }
            if (cur > target) {
                diff = 360.0f - cur;
                target += diff;
            } else {
                diff = cur;
                target -= diff;
            }
            steps = 30;
            if (target < 180.0f) {
                stepY = target / steps;
            } else {
                stepY = -(360.0f - target) / steps;
            }
            CharMotionShiftSet(lbl_1_bss_540[winner].charNo, lbl_1_bss_540[winner].mot[1], 0.0f, 8.0f, 0x40000001);
            k = 0;
            while (1) {
                for (i = 0; i < 2; i++) {
                    MgPlayerAttrSet(lbl_1_bss_540[i].mg, 1);
                }
                k++;
                if (k <= steps) {
                    lbl_1_bss_540[winner].mg->actor->rotY += stepY;
                    if (k == steps) {
                        CharMotionShiftSet(lbl_1_bss_540[winner].charNo, lbl_1_bss_540[winner].mot[5], 0.0f, 16.0f,
                            0x40000001);
                    }
                } else {
                    if (k == steps + 30) {
                        break;
                    }
                }
                MgActorExec();
                HuPrcVSleep();
            }
        }
    }
    if (lbl_1_bss_54 == 0) {
        WipeColorSet(255, 255, 255);
        WipeCreate(2, 0, 60);
        lbl_1_bss_54 = 1;
    }
    if (!WipeCheckEnd()) {
        if (lbl_1_bss_54 == 1) {
            WipeColorSet(255, 255, 255);
            WipeCreate(1, 0, 60);
            lbl_1_bss_54 = 2;
            fn_1_2458(3);
            omCameraViewSet(&lbl_1_bss_630);
            if (lbl_1_bss_50 != -1) {
                for (i = 0; i < 2; i++) {
                    Hu3DModelAttrReset(lbl_1_bss_540[i].mdl, 1);
                    Hu3DModelScaleSet(lbl_1_bss_540[i].mdl, 1.0f, 1.0f, 1.0f);
                    if (lbl_1_bss_540[i].result == 0) {
                        Hu3DModelPosSet(lbl_1_bss_540[i].mdl, 0.0f, 0.0f, 550.0f);
                        Hu3DModelRotSet(lbl_1_bss_540[i].mdl, 0.0f, 0.0f, 0.0f);
                        CharMotionSet(lbl_1_bss_540[i].charNo, lbl_1_bss_540[i].mot[0]);
                    }
                }
            }
            if (lbl_1_bss_44) {
                fn_1_55C0(0);
            }
            lbl_1_bss_8 = HuAudFXPlay(0x6B6);
        } else if (lbl_1_bss_54 == 2) {
            MgSeqWinSet(-1, -1, -1, -1);
            for (i = 0; i < 2; i++) {
                if (lbl_1_bss_540[i].result == 0) {
                    CharMotionShiftSet(lbl_1_bss_540[i].charNo, lbl_1_bss_540[i].mot[6], 0.0f, 8.0f, 0);
                    MgSeqWinSet(GwPlayerConf[lbl_1_bss_538[i]].charNo, -1, -1, -1);
                    idx = lbl_1_bss_538[i];
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[idx].mgCoinBonus = 10;
                    }
                } else if (lbl_1_bss_540[i].result <= 0) {
                    CharMotionShiftSet(lbl_1_bss_540[i].charNo, lbl_1_bss_540[i].mot[7], 0.0f, 8.0f, 0x40000001);
                }
            }
            done = 1;
        }
    } else {
        if (lbl_1_bss_54 == 1) {
            for (i = 0; i < 2; i++) {
                MgPlayerAttrSet(lbl_1_bss_540[i].mg, 1);
            }
            MgActorExec();
        } else if (lbl_1_bss_54 == 2) {
            if (lbl_1_bss_44) {
                fn_1_55C0(1);
            }
        }
    }
    if (lbl_1_bss_54 < 2) {
        return 0;
    }
    return done;
}

void fn_1_21B8(void)
{
    if (lbl_1_bss_44) {
        fn_1_55C0(1);
    } else {
        MgActorExec();
    }
}

void fn_1_21F8(void)
{
    if (lbl_1_bss_44) {
        HuAudFXFadeOut(lbl_1_bss_8, 1000);
        fn_1_55C0(1);
    } else {
        MgActorExec();
    }
}

/* Ambient color and the one directional light. */
void fn_1_224C(void)
{
    Hu3DAmbColorSet(lbl_1_rodata_64.x, lbl_1_rodata_64.y, lbl_1_rodata_64.z);
    lbl_1_bss_668 = (Vec) { 0.0f, 1000.0f, 1000.0f };
    lbl_1_bss_65C = (Vec) { 0.0f, -1.0f, -1.0f };
    lbl_1_bss_658.r = lbl_1_rodata_60.r;
    lbl_1_bss_658.g = lbl_1_rodata_60.g;
    lbl_1_bss_658.b = lbl_1_rodata_60.b;
    lbl_1_bss_658.a = 0xFF;
    lbl_1_bss_674 = Hu3DGLightCreateV(&lbl_1_bss_668, &lbl_1_bss_65C, &lbl_1_bss_658);
    lbl_1_bss_64C[0] = lbl_1_bss_658.r;
    lbl_1_bss_64C[1] = lbl_1_bss_658.g;
    lbl_1_bss_64C[2] = lbl_1_bss_658.b;
    Hu3DGLightStaticSet(lbl_1_bss_674, 1);
    Hu3DGLightInfinitytSet(lbl_1_bss_674);
}

void fn_1_2420(void)
{
}

void fn_1_2424(void)
{
    fn_1_2458(1);
    omCameraViewSet(&lbl_1_bss_630);
}

void fn_1_2454(void)
{
}

/* Fills the camera view from camera preset `idx` (eye/target pair). */
void fn_1_2458(s32 idx)
{
    Vec eye;
    Vec target;
    Vec d;
    Vec rot;
    f32 dist;

    eye = lbl_1_data_28[idx].eye;
    target = lbl_1_data_28[idx].target;
    d.x = eye.x - target.x;
    d.y = eye.y - target.y;
    d.z = eye.z - target.z;
    rot.x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / M_PI);
    rot.y = 180.0 * (atan2(d.x, d.z) / M_PI);
    rot.z = 0.0f;
    dist = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
    lbl_1_bss_630.center = target;
    lbl_1_bss_630.rot = rot;
    lbl_1_bss_630.zoom = dist;
}

/* Creates both players (picked by group 0 / 1 from the player config) with their effect models and name tags. */
void fn_1_27EC(void)
{
    MGACTOR_PARAM param;
    Vec pos;
    f32 rot;
    f32 xPos;
    f32 radius;
    f32 rotTmp;
    s32 i;
    s32 j;

    for (i = 0; i < 8; i++) {
        if (GwPlayerConf[i].grp == 0) {
            lbl_1_bss_538[0] = i;
            break;
        }
    }
    for (i = 0; i < 8; i++) {
        if (GwPlayerConf[i].grp == 1) {
            lbl_1_bss_538[1] = i;
            break;
        }
    }
    for (i = 0; i < 2; i++) {
        param.height = 150.0f;
        param.radius = 40.0f;
        param.param = i;
        param.type = 0;
        param.attr = 0;
        param.narrowHook = fn_1_3388;
        param.correctHookParam = 0;
        param.correctHook = NULL;
        lbl_1_bss_540[i].charNo = GwPlayerConf[lbl_1_bss_538[i]].charNo;
        lbl_1_bss_540[i].padNo = GwPlayerConf[lbl_1_bss_538[i]].padNo;
        lbl_1_bss_4B0[i].dif = GwPlayerConf[lbl_1_bss_538[i]].dif;
        lbl_1_bss_4B0[i].iscom = GwPlayerConf[lbl_1_bss_538[i]].iscom;
        lbl_1_bss_4B0[i].unk8 = 0;
        lbl_1_bss_4B0[i].unkC = 0;
        lbl_1_bss_4B0[i].unk10 = -1;
        lbl_1_bss_4B0[i].unk14 = 0;
        lbl_1_bss_540[i].mg = MgPlayerCreate(lbl_1_bss_538[i], &param, 2, 1, 0x23, NULL);
        MgPlayerAttrSet(lbl_1_bss_540[i].mg, 1);
        if (i == 0) {
            xPos = -120.0f;
        } else {
            xPos = 120.0f;
        }
        lbl_1_bss_540[i].mg->actor->pos.x = xPos;
        lbl_1_bss_540[i].mg->actor->pos.z = 300.0f;
        if (lbl_1_bss_540[i].charNo == 11) {
            if (i == 0) {
                rotTmp = 45.0f;
            } else {
                rotTmp = -45.0f;
            }
            rot = rotTmp;
            lbl_1_bss_540[i].mg->actor->rotY = rot;
        } else {
            lbl_1_bss_540[i].mg->actor->rotY = 0.0f;
        }
        lbl_1_bss_540[i].mdl = lbl_1_bss_540[i].mg->actor->mdlId;
        Hu3DModelCameraSet(lbl_1_bss_540[i].mdl, 1);
        Hu3DModelShadowSet(lbl_1_bss_540[i].mdl);
        Hu3DModelLayerSet(lbl_1_bss_540[i].mdl, 1);
        CharEffectLayerSet(5);
        for (j = 0; j < 8; j++) {
            lbl_1_bss_540[i].mot[j] = CharMotionCreate(lbl_1_bss_540[i].charNo, lbl_1_data_88[j]);
        }
        CharMotionSet(lbl_1_bss_540[i].charNo, lbl_1_bss_540[i].mot[0]);
        CharMotionDataClose(lbl_1_bss_540[i].charNo);
        Hu3DMotionAttrSet(lbl_1_bss_540[i].mot[2], 1);
        lbl_1_bss_540[i].mg->omObj->mtnId[0] = lbl_1_bss_540[i].mot[3];
        lbl_1_bss_540[i].state = 0;
        lbl_1_bss_540[i].unk1C = 0;
        lbl_1_bss_540[i].unk20 = 0;
        lbl_1_bss_540[i].unk64 = 0;
        lbl_1_bss_540[i].result = 0;
        lbl_1_bss_540[i].unk6C = 0;
        lbl_1_bss_540[i].timer = 0;
        MgPlayerVibrateCreate(lbl_1_bss_540[i].mg);
        for (j = 0; j < 2; j++) {
            lbl_1_bss_540[i].fxMdl[j] = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A001D, 0x10000000, 2));
            if (j == 0) {
                pos = lbl_1_bss_540[i].mg->actor->pos;
                radius = 75.0f;
                if (lbl_1_bss_540[i].charNo == 11) {
                    pos.x = pos.x - radius * sin(M_PI * -rot / 180.0);
                    pos.z = pos.z + radius * cos(M_PI * -rot / 180.0);
                } else {
                    pos.z = pos.z + radius;
                }
                Hu3DModelPosSetV(lbl_1_bss_540[i].fxMdl[j], &pos);
            }
            Hu3DModelCameraSet(lbl_1_bss_540[i].fxMdl[j], 1);
            Hu3DModelLayerSet(lbl_1_bss_540[i].fxMdl[j], 4);
            if (j != 0) {
                Hu3DModelAttrSet(lbl_1_bss_540[i].fxMdl[j], 1);
            }
        }
        if (lbl_1_bss_540[i].charNo == 3) {
            lbl_1_bss_540[i].handMdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A001F, 0x10000000, 2));
            Hu3DModelCameraSet(lbl_1_bss_540[i].handMdl, 1);
            Hu3DModelLayerSet(lbl_1_bss_540[i].handMdl, 4);
            Hu3DModelAttrSet(lbl_1_bss_540[i].handMdl, 1);
        }
        lbl_1_bss_540[i].esp = espEntry(0x8A0020, 0, 0);
        espDrawNoSet(lbl_1_bss_540[i].esp, 0);
        espDispOff(lbl_1_bss_540[i].esp);
        espTPLvlSet(lbl_1_bss_540[i].esp, 0.0f);
        espAttrSet(lbl_1_bss_540[i].esp, 3);
    }
}

/* Per-tick COM / player housekeeping. */
void fn_1_3124(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_4B0[i].iscom) {
            fn_1_6474(i);
        }
        if (lbl_1_bss_540[i].unk1C) {
            MgPlayerAttrSet(lbl_1_bss_540[i].mg, 1);
        }
        lbl_1_bss_540[i].unk1C == 0;
    }
}

/* After the round: players who lost (or everyone, on a draw) drop into their idle pose once landed. */
void fn_1_31D4(void)
{
    s32 draw = 0;
    s32 i;
    s32 cnt[2];

    cnt[1] = draw;
    cnt[0] = draw;
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_540[i].result == 0) {
            cnt[0]++;
        }
        if (lbl_1_bss_540[i].result == -1) {
            cnt[1]++;
        }
    }
    if (cnt[0] == 2 || cnt[1] == 2) {
        draw = 1;
    }
    for (i = 0; i < 2; i++) {
        if (draw || lbl_1_bss_540[i].result == -1) {
            if (lbl_1_bss_540[i].state == 0 && (lbl_1_bss_540[i].mg->actor->colGroundAttr & 0x407F)
                && lbl_1_bss_540[i].mg->motNo == 0) {
                CharMotionShiftSet(lbl_1_bss_540[i].charNo, lbl_1_bss_540[i].mot[4], 0.0f, 8.0f, 0);
                lbl_1_bss_540[i].state = 4;
            }
        }
    }
}

/* Narrow-phase hook: remembers that something touched the player. */
int fn_1_3388(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    if (lbl_1_bss_10 == 0 && b->type == 0) {
        lbl_1_bss_10 = 1;
    }
    return 0;
}

/* Builds the ten props. The first three are bystanders, the other seven fly in along bss_AC. */
void fn_1_33C0(void)
{
    MGACTOR_PARAM param;
    s32 i;
    s32 j;
    s32 mot;
    s32 motB;
    s32 motC;

    lbl_1_bss_100 = 3;
    for (i = 0; i < 10; i++) {
        lbl_1_bss_118[i].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A0011, 0x10000000, 2));
        Hu3DModelCameraSet(lbl_1_bss_118[i].mdl, 1);
        Hu3DModelShadowSet(lbl_1_bss_118[i].mdl);
        for (j = 0; j < 11; j++) {
            lbl_1_bss_118[i].mot[j] = Hu3DJointMotion(lbl_1_bss_118[i].mdl, HuDataSelHeapReadNum(0x8A0012 + j, 0x10000000, 2));
        }
        if (i < 3) {
            if (i == 0) {
                motB = 8;
            } else {
                if (i == 1) {
                    motC = 9;
                } else {
                    motC = 7;
                }
                motB = motC;
            }
            mot = motB;
            Hu3DMotionSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[mot]);
            lbl_1_bss_118[i].motIdx = mot;
            Hu3DModelShadowDispOn(lbl_1_bss_118[i].mdl);
            if (i == 0) {
                Hu3DModelPosGet(lbl_1_bss_114, &lbl_1_bss_118[i].pos);
                lbl_1_bss_118[i].pos.x -= 90.0f;
                lbl_1_bss_118[i].pos.y -= 30.0f;
                lbl_1_bss_118[i].rotY = 90.0f;
            } else if (i == 1) {
                Hu3DModelPosGet(lbl_1_bss_114, &lbl_1_bss_118[i].pos);
                lbl_1_bss_118[i].pos.x += 90.0f;
                lbl_1_bss_118[i].pos.y -= 30.0f;
                lbl_1_bss_118[i].rotY = -90.0f;
            } else if (i == 2) {
                lbl_1_bss_118[i].pos = ((Vec) { -140.0f, 330.0f, -570.0f });
                lbl_1_bss_118[i].rotY = 0.0f;
            }
            lbl_1_bss_118[i].unk1C = -1;
        } else {
            Hu3DMotionSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[7]);
            lbl_1_bss_118[i].motIdx = 7;
            Hu3DModelShadowDispOff(lbl_1_bss_118[i].mdl);
            lbl_1_bss_118[i].pos = lbl_1_bss_AC[i - 3];
            lbl_1_bss_118[i].rotY = 0.0f;
            lbl_1_bss_118[i].unk1C = 0;
        }
        Hu3DModelAttrSet(lbl_1_bss_118[i].mdl, 0x40000001);
        param.height = 100.0f;
        param.radius = 50.0f;
        param.param = i;
        param.type = 5;
        param.attr = 0;
        param.narrowHook = fn_1_59F0;
        param.correctHookParam = 0;
        param.correctHook = NULL;
        lbl_1_bss_118[i].actor = MgActorCreate(&param, lbl_1_bss_118[i].mdl);
        lbl_1_bss_118[i].actor->gravity = 150.0f;
        MgActorColAttrSet(lbl_1_bss_118[i].actor, 0x40);
        MgActorPosSetRaw(lbl_1_bss_118[i].actor, &lbl_1_bss_118[i].pos);
        MgActorRotYSet(lbl_1_bss_118[i].actor, lbl_1_bss_118[i].rotY);
        lbl_1_bss_118[i].timer = 0;
        lbl_1_bss_118[i].unk58 = 0;
        lbl_1_bss_14[i] = 0;
    }
}

/* Props tick for the main mode: spawn the next prop every 600 frames. */
void fn_1_3984(void)
{
    fn_1_5060(0);
    fn_1_3A9C();
    if (++lbl_1_bss_118[lbl_1_bss_100].timer == 600 && lbl_1_bss_100 < 10) {
        Hu3DModelShadowDispOn(lbl_1_bss_118[lbl_1_bss_100].mdl);
        lbl_1_bss_100 = lbl_1_bss_100 + 1;
    }
    if (lbl_1_bss_118[lbl_1_bss_100].timer == 510 && lbl_1_bss_100 < 10) {
        Hu3DModelAttrReset(lbl_1_bss_106[lbl_1_bss_100 - 3], 0x40000002);
    }
}

/* Prop behavior: bounce on pads, otherwise chase the owner (or a waypoint after a bounce). */
void fn_1_3A9C(void)
{
    MGACTOR *actor;
    s32 i;
    s32 dir;
    s32 height;
    s32 chase;
    f32 speed;
    f32 vel;
    f32 t;

    for (i = 0; i < lbl_1_bss_100; i++) {
        actor = lbl_1_bss_118[i].actor;
        if (lbl_1_bss_118[i].unk1C == 0) {
            dir = (actor->colGroundAttr & 0x4)      ? 2
                : (actor->colGroundAttr & 0x100)    ? 1
                : (actor->colGroundAttr & 0x200)    ? -1
                : (actor->colGroundAttr & 0x400)    ? 3
                : (actor->colGroundAttr & 0x800)    ? 4
                : (actor->colGroundAttr & 0x1000)   ? 5
                : (actor->colGroundAttr & 0x2000)   ? 6
                : (actor->colGroundAttr & 0x40)     ? -1
                : (actor->colGroundAttr & 0x80)     ? 0
                                                    : 0;
            if (dir == 3 || dir == 4 || dir == 5 || dir == 6) {
                if (!(actor->colGroundAttr & 1) && !(actor->colGroundAttr & 2)) {
                    dir = 0;
                }
            }
            if (dir != 0 && lbl_1_bss_118[i].motIdx == 2) {
                height = (dir == -1) ? 80 : (dir == 3) ? 250 : (dir == 4) ? 340 : (dir == 5) ? 330 : 300;
                if (dir == 6 && (actor->colGroundAttr & 1)) {
                    height = (s32)lbl_1_bss_540[lbl_1_bss_118[i].owner].mg->actor->pos.y;
                }
                if (actor->gravity) {
                    t = 1.0f + 8.0f * (100.0f * height / actor->gravity);
                    vel = actor->gravity + actor->gravity * ((-1.0f + sqrtf(t)) / 2.0f);
                } else {
                    vel = 0.0f;
                }
                MgActorVelYSet(actor, vel);
                Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[5], 0.0f, 8.0f, 0);
                lbl_1_bss_118[i].motIdx = 5;
                lbl_1_bss_118[i].unk1C = dir;
            }
        }
        if (lbl_1_bss_118[i].unk1C != 2 && lbl_1_bss_118[i].unk1C != -2) {
            lbl_1_bss_118[i].target = lbl_1_bss_540[lbl_1_bss_118[i].owner].mg->actor->pos;
        } else if (lbl_1_bss_118[i].unk1C == 2) {
            Hu3DModelPosGet(lbl_1_bss_118[i].mdl, &lbl_1_bss_118[i].target);
            if (lbl_1_bss_118[i].target.z < -700.0f) {
                lbl_1_bss_118[i].target.z = 0.0f;
            } else {
                lbl_1_bss_118[i].target.x = 0.0f;
            }
            lbl_1_bss_118[i].unk1C = -2;
        }
        speed = (lbl_1_bss_118[i].unk1C == -2) ? 10.0f : (lbl_1_bss_118[i].unk1C == -1) ? 4 : 6;
        chase = MgActorVecChaseAlways(actor, &lbl_1_bss_118[i].target, speed, lbl_1_bss_118[i].radius);
        if (lbl_1_bss_118[i].unk1C == 0) {
            if (chase) {
                if (lbl_1_bss_118[i].motIdx != 0) {
                    Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[0], 0.0f, 8.0f, 0x40000001);
                    lbl_1_bss_118[i].motIdx = 0;
                }
            } else if (lbl_1_bss_118[i].motIdx != 2) {
                Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[2], 0.0f, 8.0f, 0x40000001);
                lbl_1_bss_118[i].motIdx = 2;
            }
        } else if (Hu3DMotionEndCheck(lbl_1_bss_118[i].mdl) && (actor->colGroundAttr & 0x407F)) {
            lbl_1_bss_118[i].unk1C = 0;
            lbl_1_bss_118[i].unk58 = 0;
        }
    }
}

/* Start mode: the three bystander props hop to their spots in front of the stage. */
void fn_1_432C(void)
{
    MGACTOR *actor;
    s32 i;
    s32 chase;
    f32 t;
    f32 vel;

    for (i = 0; i < 3; i++) {
        if (lbl_1_bss_118[i].timer == 0) {
            actor = lbl_1_bss_118[i].actor;
            if (lbl_1_bss_118[i].unk1C == -1) {
                if (actor->gravity) {
                    t = 1.0f + 8.0f * (30000.0f / actor->gravity);
                    vel = actor->gravity + actor->gravity * ((-1.0f + sqrtf(t)) / 2.0f);
                } else {
                    vel = 0.0f;
                }
                MgActorVelYSet(actor, vel);
                Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[5], 0.0f, 8.0f, 0);
                lbl_1_bss_118[i].motIdx = 5;
                lbl_1_bss_118[i].unk1C = 1;
            }
            lbl_1_bss_118[i].target.x = -265.0f + i * 265;
            lbl_1_bss_118[i].target.y = 0.0f;
            lbl_1_bss_118[i].target.z = -300.0f;
            chase = MgActorVecChaseAlways(actor, &lbl_1_bss_118[i].target, 10.0f, 5.0f);
            if (lbl_1_bss_118[i].unk1C == 0) {
                if (lbl_1_bss_118[i].motIdx != 7) {
                    Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[7], 0.0f, 8.0f, 0x40000001);
                    lbl_1_bss_118[i].motIdx = 7;
                    lbl_1_bss_118[i].rotY = 0.0f;
                    MgActorRotYSet(actor, lbl_1_bss_118[i].rotY);
                }
            } else if (Hu3DMotionEndCheck(lbl_1_bss_118[i].mdl) && (actor->colGroundAttr & 0x407F)) {
                lbl_1_bss_118[i].unk1C = 0;
            }
        } else {
            lbl_1_bss_118[i].timer--;
        }
    }
}

/* Finish mode: every prop turns on the loser (or both players on a draw) and cheers/jeers. */
void fn_1_47C4(void)
{
    s32 i;
    MGACTOR *actor;
    s32 j;
    s32 draw;
    s32 pick;
    s32 chase;
    s32 count[2];
    f32 vel;
    f32 t;

    if (lbl_1_bss_40 == 0) {
        fn_1_5060(1);
        count[0] = count[1] = draw = 0;
        for (i = 0; i < 2; i++) {
            if (lbl_1_bss_540[i].result == 0) {
                count[0]++;
            }
            if (lbl_1_bss_540[i].result == -1) {
                count[1]++;
            }
        }
        if (count[0] == 2 || count[1] == 2) {
            draw = 1;
        }
        if (!draw) {
            for (i = 0; i < lbl_1_bss_100; i++) {
                for (j = 0; j < 2; j++) {
                    if (lbl_1_bss_540[j].result == -1) {
                        lbl_1_bss_118[i].owner = j;
                    }
                }
            }
        } else {
            count[0] = count[1] = 0;
            for (i = 0; i < lbl_1_bss_100; i++) {
                for (j = 0; j < 2; j++) {
                    if (j == lbl_1_bss_118[i].owner) {
                        count[j]++;
                    }
                }
            }
            if (count[0] >= lbl_1_bss_100 / 2) {
                for (i = 0; i < lbl_1_bss_100; i++) {
                    if (lbl_1_bss_118[i].owner == 0 && lbl_1_bss_118[i].rank >= lbl_1_bss_100 / 2) {
                        lbl_1_bss_118[i].owner = 1;
                    }
                }
            } else {
                for (i = 0; i < lbl_1_bss_100; i++) {
                    if (lbl_1_bss_118[i].owner == 1 && lbl_1_bss_118[i].rank >= lbl_1_bss_100 / 2) {
                        lbl_1_bss_118[i].owner = 0;
                    }
                }
            }
        }
        lbl_1_bss_40 = 1;
    }
    for (i = 0; i < lbl_1_bss_100; i++) {
        if (lbl_1_bss_14[i] == 1) {
            pick = frandmod(3);
            if (pick == 0) {
                if (lbl_1_bss_118[i].motIdx != 7) {
                    Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[7], (u32)frandmod(20), 10.0f,
                        0x40000001);
                    lbl_1_bss_118[i].motIdx = 7;
                }
            } else if (pick == 1) {
                if (lbl_1_bss_118[i].motIdx != 4) {
                    Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[4], (u32)frandmod(20), 10.0f,
                        0x40000001);
                    lbl_1_bss_118[i].motIdx = 4;
                }
            } else if (pick == 2) {
                if (lbl_1_bss_118[i].motIdx != 6) {
                    Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[6], (u32)frandmod(20), 10.0f,
                        0x40000001);
                    lbl_1_bss_118[i].motIdx = 6;
                }
            }
            lbl_1_bss_14[i] = -1;
        } else if (lbl_1_bss_14[i] != -1) {
            actor = lbl_1_bss_118[i].actor;
            lbl_1_bss_118[i].target = lbl_1_bss_540[lbl_1_bss_118[i].owner].mg->actor->pos;
            chase = MgActorVecChaseAlways(actor, &lbl_1_bss_118[i].target, 10.0f, lbl_1_bss_118[i].radius);
            if (lbl_1_bss_118[i].unk1C == 0) {
                if (actor->gravity) {
                    t = 1.0f + 8.0f * (30000.0f / actor->gravity);
                    vel = actor->gravity + actor->gravity * ((-1.0f + sqrtf(t)) / 2.0f);
                } else {
                    vel = 0.0f;
                }
                MgActorVelYSet(actor, vel);
                Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[5], 0.0f, 8.0f, 0);
                lbl_1_bss_118[i].motIdx = 5;
                lbl_1_bss_118[i].unk1C = 1;
            } else if (Hu3DMotionEndCheck(lbl_1_bss_118[i].mdl) && (actor->colGroundAttr & 0x407F)) {
                lbl_1_bss_118[i].unk1C = 0;
                lbl_1_bss_118[i].unk58 = 0;
            }
        }
    }
}

/* Assigns each prop the nearer player as its target and ranks props that share a target by distance. */
void fn_1_5060(s32 arg)
{
    Vec propPos;
    Vec plPos;
    Vec diff;
    f32 dist[10][2];
    s32 i;
    s32 j;

    for (i = 0; i < lbl_1_bss_100; i++) {
        Hu3DModelPosGet(lbl_1_bss_118[i].mdl, &propPos);
        propPos.y = 0.0f;
        lbl_1_bss_118[i].owner = 0;
        for (j = 0; j < 2; j++) {
            plPos = lbl_1_bss_540[j].mg->actor->pos;
            plPos.y = 0.0f;
            PSVECSubtract(&plPos, &propPos, &diff);
            dist[i][j] = PSVECMag(&diff);
            if (j > 0 && dist[i][lbl_1_bss_118[i].owner] > dist[i][j]) {
                lbl_1_bss_118[i].owner = j;
            }
        }
    }
    for (i = 0; i < lbl_1_bss_100; i++) {
        lbl_1_bss_118[i].rank = 0;
        for (j = 0; j < lbl_1_bss_100; j++) {
            if (i != j && lbl_1_bss_118[i].owner == lbl_1_bss_118[j].owner
                && dist[i][lbl_1_bss_118[i].owner] > dist[j][lbl_1_bss_118[j].owner]) {
                lbl_1_bss_118[i].rank++;
            }
        }
        if (arg == 0) {
            lbl_1_bss_118[i].radius = 90.0f + lbl_1_bss_118[i].rank;
        } else {
            lbl_1_bss_118[i].radius = 200.0f;
        }
    }
}

/* Every prop picks a random cheer pose. */
void fn_1_5364(void)
{
    s32 i;
    s32 pick;

    for (i = 0; i < 10; i++) {
        MgActorColAttrSet(lbl_1_bss_118[i].actor, 4);
        pick = frandmod(3);
        if (pick == 0) {
            if (lbl_1_bss_118[i].motIdx != 7) {
                Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[7], (u32)frandmod(20), 10.0f, 0x40000001);
                lbl_1_bss_118[i].motIdx = 7;
            }
        } else if (pick == 1) {
            if (lbl_1_bss_118[i].motIdx != 4) {
                Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[4], (u32)frandmod(20), 10.0f, 0x40000001);
                lbl_1_bss_118[i].motIdx = 4;
            }
        } else if (pick == 2) {
            if (lbl_1_bss_118[i].motIdx != 6) {
                Hu3DMotionShiftSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[6], (u32)frandmod(20), 10.0f, 0x40000001);
                lbl_1_bss_118[i].motIdx = 6;
            }
        }
    }
}

/* Result view: arg 0 lines the props up in a row, arg 1 scrolls them; the loser is placed on the first prop. */
void fn_1_55C0(s32 arg)
{
    Vec loserPos;
    s16 mot;
    s32 i;

    for (i = 0; i < lbl_1_bss_100; i++) {
        if (arg == 0) {
            Vec posInit = { 480.0f, 0.0f, 300.0f };
            Vec *pos = &posInit;
            lbl_1_bss_118[i].pos = *pos;
            lbl_1_bss_118[i].pos.x += 200.0f * i;
            Hu3DModelPosSetV(lbl_1_bss_118[i].mdl, &lbl_1_bss_118[i].pos);
            Hu3DModelRotSet(lbl_1_bss_118[i].mdl, 0.0f, -90.0f, 0.0f);
            mot = (i == 1) ? 10 : 1;
            Hu3DMotionSet(lbl_1_bss_118[i].mdl, lbl_1_bss_118[i].mot[mot]);
            Hu3DModelAttrSet(lbl_1_bss_118[i].mdl, 0x40000001);
            Hu3DMotionSpeedSet(lbl_1_bss_118[i].mdl, 1.32f);
        } else {
            lbl_1_bss_118[i].pos.x -= 2.5f;
            Hu3DModelPosSetV(lbl_1_bss_118[i].mdl, &lbl_1_bss_118[i].pos);
        }
    }
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_540[i].result == -1) {
            Hu3DModelPosGet(lbl_1_bss_118[1].mdl, &loserPos);
            loserPos.y += 70.0f;
            if (lbl_1_bss_540[i].charNo == 3) {
                loserPos.x += 30.0f;
            } else if (lbl_1_bss_540[i].charNo == 4) {
                loserPos.y += 10.0f;
            } else if (lbl_1_bss_540[i].charNo == 7 || lbl_1_bss_540[i].charNo == 9) {
                loserPos.y += 2.0f;
                loserPos.z += 10.0f;
            }
            Hu3DModelPosSetV(lbl_1_bss_540[i].mdl, &loserPos);
            if (arg == 0) {
                CharMotionSet(lbl_1_bss_540[i].charNo, lbl_1_bss_540[i].mot[7]);
                lbl_1_bss_540[i].rotY = 90.0f;
            }
            Hu3DModelRotSet(lbl_1_bss_540[i].mdl, 0.0f, lbl_1_bss_540[i].rotY, 0.0f);
        }
    }
}

/* Prop narrow-phase hook: a player touching a prop loses the round. */
int fn_1_59F0(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    if (lbl_1_bss_678 && MgTimerDoneCheck(lbl_1_bss_678)) {
        return 1;
    }
    if (lbl_1_bss_3C == 0 || lbl_1_bss_3C == lbl_1_bss_4C) {
        if (b->type == 0) {
            if (lbl_1_bss_540[b->paramB].result == 0) {
                if (lbl_1_bss_540[b->paramB].result != -1) {
                    omVibrate(lbl_1_bss_538[b->paramB], 20, 20, 0);
                }
                lbl_1_bss_540[b->paramB].result = -1;
                lbl_1_bss_3C = lbl_1_bss_4C;
                lbl_1_bss_14[a->paramB] = 1;
                lbl_1_bss_8 = fn_1_7A34(0x376, lbl_1_bss_540[b->paramB].mdl, 1, -1);
                fn_1_7BCC(-1, lbl_1_bss_540[b->paramB].mdl, 1, lbl_1_bss_8);
            }
        } else if (b->type == 5) {
            lbl_1_bss_118[a->paramB].unk58 = 1;
        }
    }
    return 1;
}

/* Builds the collision map from the stage models. */
void fn_1_5BE8(void)
{
    s16 colList[16]; /* fn_1_5C7C fills 12; any size up to 22 gives the original frame */
    COL_ATTRPARAM colParam;
    s32 n = 0;

    n += fn_1_5C7C(&colList[n]);
    MgActorColMapInit(colList, n, n + 12);
    MgActorColMapAttrParamGet(&colParam, 0x40);
    colParam.yDeviate = 0.0f;
    MgActorColMapAttrParamSet(&colParam, 0x40);
}

void fn_1_5C5C(s16 mode, s16 frame)
{
    fn_1_646C();
}

/* Creates the stage models. Returns the number of collision models written to list. */
s32 fn_1_5C7C(s16 *list)
{
    s32 i;
    s16 mdl;
    s32 n;
    s32 j;
    s32 left;
    s32 r;
    s32 id;

    n = 0;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A0000, 0x10000000, 2));
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(mdl, 4);
    Hu3DModelShadowMapSet(mdl);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A0001, 0x10000000, 2));
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(mdl, 4);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A0002, 0x10000000, 2));
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(mdl, 4);
    for (i = 0; i < 4; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A0003 + i, 0x10000000, 2));
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelLayerSet(mdl, 4);
        Hu3DModelAttrSet(mdl, 0x40000001);
    }
    for (i = 0; i < 3; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A0008 + i, 0x10000000, 2));
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelAttrSet(mdl, 1);
        *list = mdl;
        list++;
        n++;
    }
    {
        s32 order[7];
        s32 pool[7] = { 0, 1, 2, 3, 4, 5, 6 };

        i = 0;
        left = 7;
        do {
            r = frandmod(left);
            order[i] = pool[r];
            for (j = r; j < 6; j++) {
                pool[j] = pool[j + 1];
            }
            i++;
            left--;
        } while (left != 0);
        for (i = 0; i < 7; i++) {
            lbl_1_bss_AC[i] = lbl_1_data_E4[order[i]];
            lbl_1_bss_58[i] = lbl_1_data_138[order[i]];
        }
    }
    for (i = 0; i < 7; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A000B, 0x10000000, 2));
        Hu3DModelPosSetV(mdl, &lbl_1_bss_AC[i]);
        Hu3DModelScaleSet(mdl, 0.5f, 1.0f, 0.5f);
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelAttrSet(mdl, 1);
        *list = mdl;
        list++;
        n++;
    }
    for (i = 0; i < 7; i++) {
        lbl_1_bss_106[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A0007, 0x10000000, 2));
        Hu3DModelCameraSet(lbl_1_bss_106[i], 1);
        Hu3DModelPosSetV(lbl_1_bss_106[i], &lbl_1_bss_58[i]);
        Hu3DModelLayerSet(lbl_1_bss_106[i], 4);
        Hu3DModelAttrSet(lbl_1_bss_106[i], 0x40000002);
    }
    for (i = 0; i < 3; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A000C + i, 0x10000000, 2));
        Hu3DModelPosSet(mdl, 180.0f, 0.0f, -580.0f);
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
        if (i == 0) {
            Hu3DModelShadowMapSet(mdl);
            lbl_1_bss_104 = mdl;
        } else if (i == 2) {
            Hu3DModelTPLvlSet(mdl, 0.0f);
            *list = mdl;
            list++;
            n++;
        }
    }
    for (i = 0; i < 3; i++) {
        if (i < 2) {
            id = 0x8A000F;
        } else {
            id = 0x8A0010;
        }
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(id, 0x10000000, 2));
        if (i == 0) {
            Hu3DModelPosSet(mdl, -175.0f, 0.0f, 560.0f);
            Hu3DModelRotSet(mdl, 0.0f, -15.0f, 0.0f);
        } else if (i == 1) {
            Hu3DModelPosSet(mdl, -400.0f, 0.0f, 560.0f);
            Hu3DModelRotSet(mdl, 0.0f, -30.0f, 0.0f);
        } else {
            Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
            Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        }
        Hu3DModelCameraSet(mdl, 1);
        if (i < 2) {
            Hu3DModelShadowMapSet(mdl);
        } else {
            Hu3DModelAttrSet(mdl, 1);
            *list = mdl;
            list++;
            n++;
        }
    }
    lbl_1_bss_114 = Hu3DModelCreate(HuDataSelHeapReadNum(0x8A001E, 0x10000000, 2));
    Hu3DModelCameraSet(lbl_1_bss_114, 1);
    Hu3DModelPosSet(lbl_1_bss_114, -340.0f, 360.0f, -570.0f);
    Hu3DModelLayerSet(lbl_1_bss_114, 4);
    Hu3DModelShadowSet(lbl_1_bss_114);
    return n;
}

void fn_1_646C(void)
{
}

void fn_1_6470(void)
{
}

/* Sets the Y velocity that makes the actor jump to height num (0 without gravity). */
#define M760_JUMP_VEL(actor, num)                                                                  \
    MgActorVelYSet(actor,                                                                          \
        (actor)->gravity                                                                           \
            ? (actor)->gravity + (actor)->gravity * ((-1.0f + sqrtf(1.0f + 8.0f * ((num) / (actor)->gravity))) / 2.0f) \
            : 0.0f)

/* COM brain: walks a graph of waypoints around the stage, avoids props when it is good at it and fakes pad input. */
void fn_1_6474(s32 idx)
{
    MGPLAYER *mg = lbl_1_bss_540[idx].mg;
    Vec nodes[15] = {
        { 0.0f, 0.0f, 500.0f },
        { -600.0f, 0.0f, 500.0f },
        { 600.0f, 0.0f, 500.0f },
        { -600.0f, 0.0f, 80.0f },
        { 500.0f, 0.0f, 80.0f },
        { -500.0f, 1.0f, -500.0f },
        { 500.0f, 1.0f, -500.0f },
        { -110.0f, 1.0f, -500.0f },
        { 185.0f, 1.0f, -500.0f },
        { -200.0f, 0.0f, 90.0f },
        { 160.0f, 1.0f, 80.0f },
        { -110.0f, 1.0f, -130.0f },
        { 200.0f, 0.0f, -130.0f },
        { -600.0f, 1.0f, -130.0f },
        { 500.0f, 1.0f, -130.0f },
    };
    M760GRAPHNODE graph[16] = {
        { { 1, 2, 3, 4, 9, 10, -1, -1, -1, -1 }, 6 },
        { { 0, 3, 9, -1, -1, -1, -1, -1, -1, -1 }, 3 },
        { { 0, 4, 10, -1, -1, -1, -1, -1, -1, -1 }, 3 },
        { { 0, 1, 9, 13, -1, -1, -1, -1, -1, -1 }, 4 },
        { { 0, 2, 10, 14, -1, -1, -1, -1, -1, -1 }, 4 },
        { { 7, 9, 13, -1, -1, -1, -1, -1, -1, -1 }, 3 },
        { { 8, 12, 14, -1, -1, -1, -1, -1, -1, -1 }, 3 },
        { { 5, 8, 11, 12, -1, -1, -1, -1, -1, -1 }, 4 },
        { { 6, 7, 11, 12, -1, -1, -1, -1, -1, -1 }, 4 },
        { { 0, 1, 3, 10, 11, -1, -1, -1, -1, -1 }, 5 },
        { { 0, 2, 4, 9, 11, 12, -1, -1, -1, -1 }, 6 },
        { { 7, 9, 10, 12, 13, -1, -1, -1, -1, -1 }, 5 },
        { { 8, 10, 11, 14, -1, -1, -1, -1, -1, -1 }, 4 },
        { { 3, 5, 9, 11, -1, -1, -1, -1, -1, -1 }, 4 },
        { { 4, 6, 10, 12, -1, -1, -1, -1, -1, -1 }, 4 },
        { { 0, 1, 2, 3, 4, 9, 10, -1, -1, -1 }, 7 },
    };
    Vec v3;
    Vec v1;
    Vec diff;
    Vec pos;
    f32 dist[10];
    f32 ang[10];
    f32 angN[10];
    f32 delta;
    f32 best;
    s32 cand[10];
    s32 hits[10];
    s32 i;
    s32 j;
    s32 k;
    s32 near;
    s32 cur;
    s32 nc;
    s32 flag;

    fn_1_7A20(&lbl_1_bss_4B0[idx], 0, 0, 0, 0);
    pos = mg->actor->pos;
    flag = 0;
    for (j = 0; j < lbl_1_bss_100; j++) {
        v1 = pos;
        Hu3DModelPosGet(lbl_1_bss_118[j].mdl, &v3);
        v1.y = v3.y = 0.0f;
        PSVECSubtract(&v3, &v1, &diff);
        ang[j] = 180.0 * (atan2(diff.x, diff.z) / M_PI);
        if (ang[j] < 0.0f) {
            ang[j] += 360.0f;
        }
        dist[j] = PSVECMag(&diff);
        if (j == 0) {
            near = 0;
        } else if (dist[j] < dist[near]) {
            near = j;
        }
    }
    if (lbl_1_bss_4B0[idx].unk8 == 0) {
        if (lbl_1_bss_4B0[idx].dif != 0 && dist[near] > 460.0f) {
            return;
        }
        for (k = 0; k < 10; k++) {
            hits[k] = 0;
        }
        cur = (lbl_1_bss_4B0[idx].unk10 == -1) ? 15 : lbl_1_bss_4B0[idx].unk10;
        for (j = 0; j < lbl_1_bss_100; j++) {
            for (k = 0; k < graph[cur].count; k++) {
                v1 = pos;
                v3 = nodes[graph[cur].nb[k]];
                v1.y = v3.y = 0.0f;
                PSVECSubtract(&v3, &v1, &diff);
                angN[k] = 180.0 * (atan2(diff.x, diff.z) / M_PI);
                if (angN[k] < 0.0f) {
                    angN[k] += 360.0f;
                }
                if (angN[k] > ang[j]) {
                    delta = angN[k] - ang[j];
                } else {
                    delta = ang[j] - angN[k];
                }
                if (delta > 180.0f) {
                    delta -= 360.0f;
                }
                if (fabs(delta) < 45.0) {
                    hits[k]++;
                }
            }
        }
        nc = 0;
        for (k = 0; k < graph[cur].count; k++) {
            if (lbl_1_bss_4B0[idx].dif == 3 || (lbl_1_bss_4B0[idx].dif == 2 && lbl_1_bss_100 < 6)
                || (lbl_1_bss_4B0[idx].dif == 1 && lbl_1_bss_100 < 5)
                || (lbl_1_bss_4B0[idx].dif == 0 && lbl_1_bss_100 < 4)) {
                if (hits[k] == 0) {
                    cand[nc] = k;
                    nc++;
                }
            } else {
                cand[nc] = k;
                nc++;
            }
        }
        if (nc == 0) {
            for (j = 0; j < lbl_1_bss_100; j++) {
                if (j == near) {
                    for (k = 0; k < graph[cur].count; k++) {
                        if (angN[k] > ang[j]) {
                            delta = angN[k] - ang[j];
                        } else {
                            delta = ang[j] - angN[k];
                        }
                        if (delta > 180.0f) {
                            delta -= 360.0f;
                        }
                        if (k == 0) {
                            cand[0] = 0;
                            nc = 1;
                            best = fabsf(delta);
                        } else if (delta > best) {
                            cand[0] = 1; /* the original stores 1 here, not k */
                            best = delta;
                        }
                    }
                    break;
                } else {
                    if (lbl_1_bss_4B0[idx].dif == 3 || lbl_1_bss_4B0[idx].dif == 2) {
                        flag = -1;
                    } else if (lbl_1_bss_4B0[idx].dif == 1) {
                        flag = frandmod(2) * -1;
                    }
                }
            }
        }
        i = frandmod(nc);
        lbl_1_bss_4B0[idx].unk10 = graph[cur].nb[cand[i]];
        if (lbl_1_bss_4B0[idx].unk10 == -1) {
            if (idx == 0 && lbl_1_bss_4B0[idx].unk10 == 2) {
                lbl_1_bss_4B0[idx].unk10 = 1;
            }
            if (idx == 1 && lbl_1_bss_4B0[idx].unk10 == 1) {
                lbl_1_bss_4B0[idx].unk10 = 2;
            }
        } else {
            if (cur == 8 && (lbl_1_bss_4B0[idx].unk10 == 6 || lbl_1_bss_4B0[idx].unk10 == 7)) {
                flag = 1;
            }
            if ((cur == 7 || cur == 10) && lbl_1_bss_4B0[idx].unk10 == 11) {
                flag = 1;
            }
            if (cur == 11 && (lbl_1_bss_4B0[idx].unk10 == 7 || lbl_1_bss_4B0[idx].unk10 == 10)) {
                flag = 1;
            }
            if ((cur == 4 || cur == 14) && lbl_1_bss_4B0[idx].unk10 == 10) {
                flag = 1;
            }
        }
        lbl_1_bss_4B0[idx].unk8 = 1;
    } else {
        if (lbl_1_bss_4B0[idx].dif == 3 || lbl_1_bss_4B0[idx].dif == 2) {
            if (dist[near] < 100.0f) {
                flag = 1;
            }
        }
        if (lbl_1_bss_10 == 1) {
            if ((u32)frandmod(2) != 0 && (mg->actor->colGroundAttr & 0x407F)) {
                flag = 1;
                lbl_1_bss_10 = 2;
            }
        }
    }
    v1 = pos;
    v3 = nodes[lbl_1_bss_4B0[idx].unk10];
    v1.y = v3.y = 0.0f;
    PSVECSubtract(&v3, &v1, &diff);
    if (PSVECMag(&diff) < 10.0f) {
        if (flag == -1) {
            lbl_1_bss_4B0[idx].unk8 = 0;
        }
        if (mg->actor->colGroundAttr & 0x407F) {
            lbl_1_bss_4B0[idx].unk8 = 0;
        }
        return;
    }
    lbl_1_bss_4B0[idx].angle = 180.0 * (atan2(diff.x, diff.z) / M_PI);
    if ((mg->actor->colGroundAttr & 0x100) && (mg->actor->colGroundAttr & 1)) {
        flag = 1;
    }
    if (mg->actor->colGroundAttr & 0x200) {
        flag = 2;
    }
    if (mg->actor->colGroundAttr & 0x400) {
        flag = 3;
    }
    if (mg->actor->colGroundAttr & 0x800) {
        flag = 4;
    }
    if (mg->actor->colGroundAttr & 0x1000) {
        flag = 5;
    }
    if (mg->actor->colGroundAttr & 0x407F) {
        if (flag != 0) {
            if (flag == 2) {
                M760_JUMP_VEL(mg->actor, 8000.0f);
            } else if (flag == 3) {
                if (lbl_1_bss_4B0[idx].unk10 == 10) {
                    M760_JUMP_VEL(mg->actor, 12000.0f);
                } else if (lbl_1_bss_4B0[idx].unk10 == 11) {
                    M760_JUMP_VEL(mg->actor, 22000.0f);
                }
            } else if (lbl_1_bss_4B0[idx].dif == 0 || lbl_1_bss_4B0[idx].dif == 1) {
                M760_JUMP_VEL(mg->actor, 100.0f + 100.0f * (u32)frandmod(200));
            } else {
                M760_JUMP_VEL(mg->actor, 25000.0f);
            }
        }
        if (flag == 0 && lbl_1_bss_10 == 2) {
            lbl_1_bss_10 = 0;
        }
    }
    fn_1_7A20(&lbl_1_bss_4B0[idx], (s32)(56.0 * sin(M_PI * lbl_1_bss_4B0[idx].angle / 180.0)),
        (s32)(56.0 * -cos(M_PI * lbl_1_bss_4B0[idx].angle / 180.0)), 0, 0);
    MgPlayerPadSet(mg, lbl_1_bss_4B0[idx].stkX, lbl_1_bss_4B0[idx].stkY, lbl_1_bss_4B0[idx].btnDown,
        lbl_1_bss_4B0[idx].btn);
}

void fn_1_7A20(M760COM *com, s32 stkX, s32 stkY, s32 btnDown, s32 btn)
{
    com->stkX = stkX;
    com->stkY = stkY;
    com->btnDown = btnDown;
    com->btn = btn;
}

/* Plays (or reuses) a sound effect, panned by the model's screen X. Returns the SE handle, or -1 if off screen. */
s32 fn_1_7A34(s32 se, s16 model, s16 cam, s32 handle)
{
    s32 panMin = 0x30;
    s16 pan;
    s32 panMax = 0x50;
    f32 scale = 576.0f / (panMax - panMin);
    Vec pos = *(Vec *)((u8 *)Hu3DData + model * sizeof(HU3D_MODEL) + 0xCC);
    Vec scr;
    f32 sx;
    s32 h;

    Hu3D3Dto2D(&pos, cam, &scr);
    if (scr.x < 0.0f || scr.x > 576.0f) {
        return -1;
    }
    if (scr.y < 0.0f || scr.y > 480.0f) {
        return -1;
    }
    sx = scr.x;
    pan = panMin + (s32)(sx / scale);
    if (se == -1) {
        h = handle;
    } else {
        h = HuAudFXPlay(se);
    }
    HuAudFXPanning(h, pan);
    return h;
}

/* Same as fn_1_7A34 but drives the volume from the screen Y. */
s32 fn_1_7BCC(s32 se, s16 mdl, s16 cam, s32 handle)
{
    s32 volMin = 0x68;
    s16 vol;
    s32 volMax = 0x7F;
    f32 scale = 480.0f / (volMax - volMin);
    Vec pos = *(Vec *)((u8 *)Hu3DData + mdl * sizeof(HU3D_MODEL) + 0xCC);
    Vec scr;
    f32 y;
    s32 h;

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

void fn_1_7D64(s16 mode, s16 frame)
{
    HuPrcVSleep();
}
