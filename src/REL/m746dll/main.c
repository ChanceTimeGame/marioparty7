#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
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
 * m746: two teams race down a tower of holes. Each team is represented by one player (the first
 * player of group 0 / group 1) who walks onto one of a few holes per row, drops through and
 * re-emerges in the next row; the pairing of the holes is shuffled at the start (fn_1_6124).
 * The first one to reach the centre hole wins; if nobody gets there in 4.5 minutes plus a 30
 * second timer the round is a draw. Work structs are guesses from field use.
 */

extern double atan2(double y, double x);

/* Per-team player work (bss_210[2]). */
typedef struct M746Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 charNo;
    /* 0x06 */ s16 mdl;
    /* 0x08 */ s16 mot[6]; /* idle, ?, walk, drop, win, lose */
    /* 0x14 */ s16 shifted;
    /* 0x16 */ s16 defMot;
    /* 0x18 */ s32 state; /* 0 on the floor, -1 dropping into a hole, 1 rising out of one */
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8 unk20[0x50 - 0x20];
    /* 0x50 */ f32 scale;
    /* 0x54 */ s32 padNo;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s32 unk5C;
    /* 0x60 */ s32 reachedGoal; /* 1 reached the centre first, -1 reached it second, 0 not yet */
    /* 0x64 */ s32 inGoal; /* standing in the goal tunnel */
    /* 0x68 */ s32 row; /* hole row 0..6 the player is in */
} M746PLAYER; /* size 0x6C */

/* COM state and fake pad, one per team (bss_170[2]). */
typedef struct M746Ctrl_s {
    /* 0x00 */ s32 dif;
    /* 0x04 */ s32 iscom;
    /* 0x08 */ s32 moving;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 target; /* hole the COM walks to */
    /* 0x14 */ s32 stepping;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 stkX;
    /* 0x20 */ s32 stkY;
    /* 0x24 */ s32 btnDown;
    /* 0x28 */ s32 btn;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 replay; /* COM replays the holes it learned */
    /* 0x34 */ s32 hintCount;
    /* 0x38 */ s32 hintFlag;
    /* 0x3C */ s32 hint[4];
} M746CTRL; /* size 0x4C */

/* Hole models of one team: 16 holes, the goal hole and the goal cover. */
typedef struct M746Holes_s {
    /* 0x00 */ s16 mdl[18];
} M746HOLES; /* size 0x24 */

/* Spectator (bss_88[4]). */
typedef struct M746Spec_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 mot[3];
    /* 0x08 */ u8 unk8[0x14 - 0x8];
    /* 0x14 */ s32 timer;
} M746SPEC; /* size 0x18 */

typedef struct M746CamPreset_s {
    /* 0x00 */ Vec eye;
    /* 0x0C */ Vec target;
} M746CAMPRESET;

void fn_1_D8(s16 mode, s16 frame);
void fn_1_27C(s16 mode, s16 frame);
void fn_1_29C(s16 mode, s16 frame);
void fn_1_2BC(s16 mode, s16 frame);
void fn_1_2F8(s16 mode, s16 frame);
void fn_1_318(s16 mode, s16 frame);
void fn_1_34C(s16 mode, s16 frame);
void fn_1_36C(s16 mode, s16 frame);
void fn_1_38C(s16 mode, s16 frame);
void fn_1_3C4(void);
s32 fn_1_4A0(void);
void fn_1_638(void);
void fn_1_73C(void);
void fn_1_850(void);
s32 fn_1_AE8(void);
void fn_1_1370(void);
void fn_1_1374(void);
void fn_1_1378(void);
void fn_1_13A4(void);
void fn_1_157C(void);
void fn_1_15B0(s32 idx);
void fn_1_1944(void);
void fn_1_1FB4(void);
s32 fn_1_3A28(s32 no, s32 wide);
void fn_1_3BB8(s32 no);
void fn_1_408C(void);
s32 fn_1_40F8(s16 *list);
void fn_1_50F8(void);
void fn_1_5100(s32 no);
void fn_1_5CB4(M746CTRL *ctrl, s32 x, s32 y, s32 btnDown, s32 btn);
s32 fn_1_5CC8(s32 se, s16 model, s16 cam, s32 seNo);
s32 fn_1_5E60(s32 se, s16 model, s16 cam, s32 seNo);
void fn_1_5FF8(void);
void fn_1_6124(void);
void fn_1_71C0(s32 *a, s32 *b);
void fn_1_7294(s32 *a, s32 *b);
void fn_1_746C(s32 *a, s32 *b);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, MGTIMER_POS_RIGHT, fn_1_D8, fn_1_27C, fn_1_29C, fn_1_2BC, fn_1_2F8, fn_1_318, fn_1_34C, fn_1_36C, fn_1_38C };

M746CAMPRESET lbl_1_data_28[4] = {
    { { 0.0f, 5213.91309f, 2827.2749f }, { 0.0f, 10.9119997f, 45.0270004f } },
    { { 0.0f, 2700.0f, 1500.0f }, { 0.0f, 300.0f, -1300.0f } },
    { { 0.0f, 6824.83008f, 3956.41504f }, { 0.0f, 121.063004f, -117.362999f } },
    { { 0.0f, 1124.71802f, 1074.81702f }, { 0.0f, 409.947998f, -1322.52502f } },
};
s32 lbl_1_data_88[6] = { 0xB00000, 0xB00017, 0xB00001, 0xB00004, 0xB00006, 0xAA0031 };

/* Hole positions for team 0; team 1 mirrors x and z. Entry 16 is the goal hole, 17 its cover. */
Vec lbl_1_data_A0[18] = {
    { -787.5f, 0.0f, -562.5f },
    { -562.5f, 0.0f, -337.5f },
    { -337.5f, 0.0f, -337.5f },
    { -112.5f, 0.0f, -562.5f },
    { -112.5f, 0.0f, -787.5f },
    { 112.5f, 0.0f, -562.5f },
    { 562.5f, 0.0f, -787.5f },
    { 337.5f, 0.0f, -562.5f },
    { 787.5f, 0.0f, -787.5f },
    { -787.5f, 0.0f, -337.5f },
    { -562.5f, 0.0f, -112.5f },
    { -787.5f, 0.0f, 112.5f },
    { -787.5f, 0.0f, 337.5f },
    { -562.5f, 0.0f, 112.5f },
    { -337.5f, 0.0f, 337.5f },
    { -337.5f, 0.0f, -112.5f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 300.0f, -1275.0f },
};
/* Hole pairing. Entry n is the hole connected to hole n; the last two entries are the goal. */
s32 lbl_1_data_178[18] = { 8, 11, 9, 13, 12, 10, 15, 14, 0, 2, 5, 1, 4, 3, 7, 6, 17, -1 };
/* Per hole: which side the exit faces (bit 0 / 1 / 2 / 3). */
u8 lbl_1_data_1C0[20] = { 1, 1, 1, 4, 8, 1, 4, 8, 2, 2, 4, 1, 8, 2, 4, 2, 0xFF, 2, 0, 0 };

/* Bss, declared in reverse so it is emitted in address order. */
HUPROCESS *lbl_1_bss_334;
MGTIMER *lbl_1_bss_330;
s16 lbl_1_bss_32C;
Vec lbl_1_bss_320;
Vec lbl_1_bss_314;
GXColor lbl_1_bss_310;
s32 lbl_1_bss_304[3];
OMCAMERAVIEW lbl_1_bss_2E8;
M746PLAYER lbl_1_bss_210[2];
s32 lbl_1_bss_208[2];
M746CTRL lbl_1_bss_170[2];
s32 lbl_1_bss_F0[2][16];
s32 lbl_1_bss_E8[2];
M746SPEC lbl_1_bss_88[4];
s32 lbl_1_bss_84;
s32 lbl_1_bss_80;
s32 lbl_1_bss_7C;
s32 lbl_1_bss_78;
s32 lbl_1_bss_74;
s32 lbl_1_bss_70;
M746HOLES lbl_1_bss_28[2];
s32 lbl_1_bss_20[2];
f32 lbl_1_bss_18[2];
s32 lbl_1_bss_14;
s32 lbl_1_bss_10;
s32 lbl_1_bss_8[2];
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
    Vec pos = { 0.0f, 7500.0f, 1.0f };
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
    fn_1_3C4();
    lbl_1_bss_0 = 0;
    MgSeqModeNext();
}

void fn_1_27C(s16 mode, s16 frame)
{
    fn_1_638();
}

void fn_1_29C(s16 mode, s16 frame)
{
    fn_1_73C();
}

void fn_1_2BC(s16 mode, s16 frame)
{
    if (fn_1_4A0()) {
        lbl_1_bss_0 = 0;
        MgSeqModeNext();
    }
}

void fn_1_2F8(s16 mode, s16 frame)
{
    fn_1_850();
}

void fn_1_318(s16 mode, s16 frame)
{
    if (fn_1_AE8()) {
        MgSeqModeNext();
    } else {
        MgSeqModeChangeOff();
    }
}

void fn_1_34C(s16 mode, s16 frame)
{
    fn_1_1370();
}

void fn_1_36C(s16 mode, s16 frame)
{
    fn_1_1374();
}

void fn_1_38C(s16 mode, s16 frame)
{
    fn_1_1378();
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}

void fn_1_3C4(void)
{
    fn_1_13A4();
    fn_1_157C();
    fn_1_408C();
    fn_1_1944();
    fn_1_6124();
    lbl_1_bss_84 = 0;
    lbl_1_bss_80 = 0;
    lbl_1_bss_78 = 0;
    lbl_1_bss_74 = 0;
    lbl_1_bss_70 = -1;
    lbl_1_bss_7C = 0;
    lbl_1_bss_330 = NULL;
    lbl_1_bss_14 = -1;
    lbl_1_bss_334 = HuPrcChildCreate(fn_1_5FF8, 100, 0x2000, 0, HuPrcCurrentGet());
}

/* Mode 3 frame: returns nonzero once somebody reached the goal or the 30 second timer ran out. */
s32 fn_1_4A0(void)
{
    s32 done = 0;
    s32 i;

    if (lbl_1_bss_7C == 0x3F48) {
        lbl_1_bss_330 = MgTimerCreate(0);
        MgTimerParamSet(lbl_1_bss_330, 0x708, 0, 0);
        MgTimerPosSet(lbl_1_bss_330, 524.0f, 61.0f);
        MgTimerModeOnSet(lbl_1_bss_330, 0);
    }
    for (i = 0; i < 2; i++) {
        MgPlayerAttrReset(lbl_1_bss_210[i].mg, 1);
    }
    fn_1_1FB4();
    MgActorExec();
    lbl_1_bss_7C = lbl_1_bss_7C + 1;
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_210[i].reachedGoal != 0) {
            done = 1;
        }
    }
    if (lbl_1_bss_330) {
        if (MgTimerDoneCheck(lbl_1_bss_330)) {
            HuPrcVSleep();
            done = 1;
        }
        if (done) {
            MgTimerModeOffSet(lbl_1_bss_330);
            MgTimerRecordDispOff(lbl_1_bss_330);
        }
    }
    return done;
}

/* Mode 1 frame: intro sound, camera swoop. */
void fn_1_638(void)
{
    s32 i;

    if (lbl_1_bss_80 == 0) {
        lbl_1_bss_10 = HuAudFXPlay(0x664);
    }
    lbl_1_bss_80 = lbl_1_bss_80 + 1;
    if (lbl_1_bss_80 == 0x5A) {
        fn_1_15B0(0);
        omCameraViewMove(&lbl_1_bss_2E8, 0x3C, 0);
    }
    if (lbl_1_bss_80 > 0x5A && omCameraViewCheck(1)) {
        lbl_1_bss_80 = 0;
        MgSeqModeNext();
    }
    for (i = 0; i < 2; i++) {
        MgPlayerAttrSet(lbl_1_bss_210[i].mg, 1);
    }
    MgActorExec();
}

/* Mode 2 frame: players blink awake, music starts. */
void fn_1_73C(void)
{
    s32 i;

    if ((lbl_1_bss_80 = lbl_1_bss_80 + 1) >= 0x77) {
        for (i = 0; i < 2; i++) {
            MgPlayerAttrReset(lbl_1_bss_210[i].mg, 1);
        }
    }
    if (lbl_1_bss_80 == 10) {
        for (i = 0; i < 2; i++) {
            CharMotionShiftSet(lbl_1_bss_210[i].charNo, lbl_1_bss_210[i].mot[0], 0.0f, 20.0f, 0);
        }
    }
    MgActorExec();
    if (lbl_1_bss_14 == -1) {
        lbl_1_bss_14 = HuAudBGMPlay(0x35);
    }
}

/* Mode 4: finish. Freezes the players, lets them settle, then moves the camera in. */
void fn_1_850(void)
{
    s32 i;
    s32 won;

    if (lbl_1_bss_14 != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_14, 1000);
        lbl_1_bss_14 = -1;
    }
    if (lbl_1_bss_74 == 0) {
        won = 0;
        for (i = 0; i < 2; i++) {
            if (lbl_1_bss_210[i].reachedGoal != 0) {
                won = 1;
            }
        }
        if (won) {
            fn_1_15B0(2);
            omCameraViewMove(&lbl_1_bss_2E8, 0x5A, 0);
        }
        lbl_1_bss_80 = 0;
        while (1) {
            for (i = 0; i < 2; i++) {
                MgPlayerAttrSet(lbl_1_bss_210[i].mg, 1);
                lbl_1_bss_170[i].iscom = 0;
            }
            fn_1_1FB4();
            if ((lbl_1_bss_80 = lbl_1_bss_80 + 1) == 0x3C) {
                break;
            }
            MgActorExec();
            HuPrcVSleep();
        }
        if (won == 0) {
            won = 0;
            for (i = 0; i < 2; i++) {
                if (lbl_1_bss_210[i].reachedGoal != 0) {
                    won = 1;
                }
            }
            if (won) {
                fn_1_15B0(2);
                omCameraViewMove(&lbl_1_bss_2E8, 0x5A, 0);
            }
        }
        while (1) {
            won = 0;
            for (i = 0; i < 2; i++) {
                MgPlayerAttrSet(lbl_1_bss_210[i].mg, 1);
                lbl_1_bss_170[i].iscom = 0;
                if (lbl_1_bss_210[i].state == 0) {
                    won++;
                }
            }
            fn_1_1FB4();
            if (won == 2) {
                break;
            }
            MgActorExec();
            HuPrcVSleep();
        }
        while (1) {
            if (omCameraViewCheck(1)) {
                break;
            }
            MgActorExec();
            HuPrcVSleep();
        }
    }
    lbl_1_bss_74 = 1;
    lbl_1_bss_84 = 0;
    lbl_1_bss_80 = 0;
    MgActorExec();
}

/* Mode 5 frame: wipe, winner pose and result. Returns nonzero when finished. */
s32 fn_1_AE8(void)
{
    s32 done = 0;
    s32 i;
    s32 turning;
    s32 winner;
    s32 frame;
    f32 turn[2];
    f32 rot[2];
    f32 limit;

    if (lbl_1_bss_80 == 0) {
        lbl_1_bss_84 = 2;
        for (i = 0; i < 2; i++) {
            if (lbl_1_bss_210[i].reachedGoal != 0) {
                lbl_1_bss_84 = 0;
                break;
            }
        }
        lbl_1_bss_80 = (lbl_1_bss_84 == 2) ? -1 : 1;
        if (lbl_1_bss_84 == 2) {
            turning = 0;
            frame = 0;
            limit = 4.0f;
            for (i = 0; i < 2; i++) {
                rot[i] = lbl_1_bss_210[i].mg->actor->rotY;
                if (rot[i] <= 3.0f && rot[i] >= -3.0f) {
                    turn[i] = 0.0f;
                } else if (rot[i] > 3.0f && rot[i] <= 180.0f) {
                    turn[i] = -limit;
                } else {
                    turn[i] = limit;
                }
                if (turn[i] <= -limit || turn[i] >= limit) {
                    CharMotionShiftSet(lbl_1_bss_210[i].charNo, lbl_1_bss_210[i].mot[2], 0.0f, 8.0f, 0);
                    lbl_1_bss_210[i].shifted = 1;
                    turning++;
                }
            }
            if (turning != 0) {
                while (1) {
                    for (i = 0; i < 2; i++) {
                        MgPlayerAttrSet(lbl_1_bss_210[i].mg, 1);
                        lbl_1_bss_210[i].mg->actor->rotY += turn[i];
                        if (turn[i] <= -limit) {
                            if (lbl_1_bss_210[i].mg->actor->rotY <= 0.0f) {
                                lbl_1_bss_210[i].mg->actor->rotY = 0.0f;
                                if (lbl_1_bss_210[i].shifted != 0) {
                                    CharMotionShiftSet(lbl_1_bss_210[i].charNo, lbl_1_bss_210[i].mot[0], 0.0f, 8.0f, 0);
                                    lbl_1_bss_210[i].shifted = 0;
                                }
                            }
                        } else if (turn[i] >= limit) {
                            if (lbl_1_bss_210[i].mg->actor->rotY >= 0.0f) {
                                lbl_1_bss_210[i].mg->actor->rotY = 0.0f;
                                if (lbl_1_bss_210[i].shifted != 0) {
                                    CharMotionShiftSet(lbl_1_bss_210[i].charNo, lbl_1_bss_210[i].mot[0], 0.0f, 8.0f, 0);
                                    lbl_1_bss_210[i].shifted = 0;
                                }
                            }
                        }
                    }
                    if (++frame == 0x3C) {
                        for (i = 0; i < 2; i++) {
                            lbl_1_bss_210[i].mg->actor->rotY = 0.0f;
                        }
                        break;
                    }
                    MgActorExec();
                    HuPrcVSleep();
                }
            }
        }
    }
    if (lbl_1_bss_84 == 0) {
        WipeColorSet(255, 255, 255);
        WipeCreate(2, 0, 0x3C);
        lbl_1_bss_84 = 1;
    }
    if (WipeCheckEnd() == 0) {
        if (lbl_1_bss_84 == 1) {
            WipeColorSet(255, 255, 255);
            WipeCreate(1, 0, 0x3C);
            lbl_1_bss_84 = 2;
            fn_1_15B0(3);
            omCameraViewSet(&lbl_1_bss_2E8);
            if (lbl_1_bss_80 != -1) {
                for (i = 0; i < 2; i++) {
                    Hu3DModelAttrReset(lbl_1_bss_210[i].mdl, 1);
                    Hu3DModelScaleSet(lbl_1_bss_210[i].mdl, 1.0f, 1.0f, 1.0f);
                    if (lbl_1_bss_210[i].reachedGoal == 0) {
                        Hu3DModelAttrSet(lbl_1_bss_210[i].mdl, 1);
                    }
                }
            }
        } else if (lbl_1_bss_84 == 2) {
            winner = -1;
            MgSeqWinSet(-1, -1, -1, -1);
            for (i = 0; i < 2; i++) {
                if (lbl_1_bss_210[i].reachedGoal > 0) {
                    CharMotionShiftSet(lbl_1_bss_210[i].charNo, lbl_1_bss_210[i].mot[4], 0.0f, 8.0f, 0);
                    MgSeqWinSet(GwPlayerConf[lbl_1_bss_208[i]].charNo, -1, -1, -1);
                    winner = lbl_1_bss_208[i];
                } else {
                    CharMotionShiftSet(lbl_1_bss_210[i].charNo, lbl_1_bss_210[i].mot[5], 0.0f, 8.0f, 0);
                }
            }
            if (winner != -1 && !_CheckFlag(0x10010)) {
                GwPlayer[winner].mgCoinBonus = 10;
            }
            done = 1;
        }
    } else if (lbl_1_bss_84 == 1) {
        for (i = 0; i < 2; i++) {
            MgPlayerAttrSet(lbl_1_bss_210[i].mg, 1);
        }
        MgActorExec();
    }
    if (lbl_1_bss_84 < 2) {
        return 0;
    }
    return done;
}

void fn_1_1370(void)
{
}

void fn_1_1374(void)
{
}

void fn_1_1378(void)
{
    HuPrcKill(lbl_1_bss_334);
}

const GXColor lbl_1_rodata_60 = { 0xFF, 0xFF, 0xFF, 0x00 };
const Vec lbl_1_rodata_64 = { 0.8f, 0.8f, 0.8f };

/* Ambient color and the one directional light. */
void fn_1_13A4(void)
{
    Hu3DAmbColorSet(lbl_1_rodata_64.x, lbl_1_rodata_64.y, lbl_1_rodata_64.z);
    lbl_1_bss_320 = (Vec) { 0.0f, 1000.0f, 1000.0f };
    lbl_1_bss_314 = (Vec) { 0.0f, -1.0f, -1.0f };
    lbl_1_bss_310.r = lbl_1_rodata_60.r;
    lbl_1_bss_310.g = lbl_1_rodata_60.g;
    lbl_1_bss_310.b = lbl_1_rodata_60.b;
    lbl_1_bss_310.a = 0xFF;
    lbl_1_bss_32C = Hu3DGLightCreateV(&lbl_1_bss_320, &lbl_1_bss_314, &lbl_1_bss_310);
    lbl_1_bss_304[0] = lbl_1_bss_310.r;
    lbl_1_bss_304[1] = lbl_1_bss_310.g;
    lbl_1_bss_304[2] = lbl_1_bss_310.b;
    Hu3DGLightStaticSet(lbl_1_bss_32C, 1);
    Hu3DGLightInfinitytSet(lbl_1_bss_32C);
}

void fn_1_1578(void)
{
}

void fn_1_157C(void)
{
    fn_1_15B0(1);
    omCameraViewSet(&lbl_1_bss_2E8);
}

void fn_1_15AC(void)
{
}

/* Fills the camera view from camera preset `idx` (eye/target pair). */
void fn_1_15B0(s32 idx)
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
    lbl_1_bss_2E8.center = target;
    lbl_1_bss_2E8.rot = rot;
    lbl_1_bss_2E8.zoom = dist;
}

/* Creates the two team players (one per group) and their work. */
void fn_1_1944(void)
{
    MGPLAYERPARAM param;
    s32 i;
    s32 j;

    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = 0;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = NULL;
    param.correctHookParam = 0;
    param.correctHook = NULL;
    for (i = 0; i < 8; i++) {
        if (GwPlayerConf[i].grp == 0) {
            lbl_1_bss_208[0] = i;
            break;
        }
    }
    for (i = 0; i < 8; i++) {
        if (GwPlayerConf[i].grp == 1) {
            lbl_1_bss_208[1] = i;
            break;
        }
    }
    for (i = 0; i < 2; i++) {
        lbl_1_bss_210[i].charNo = GwPlayerConf[lbl_1_bss_208[i]].charNo;
        lbl_1_bss_210[i].padNo = GwPlayerConf[lbl_1_bss_208[i]].padNo;
        lbl_1_bss_170[i].dif = GwPlayerConf[lbl_1_bss_208[i]].dif;
        lbl_1_bss_170[i].iscom = GwPlayerConf[lbl_1_bss_208[i]].iscom;
        lbl_1_bss_170[i].moving = 0;
        lbl_1_bss_170[i].unkC = 0;
        lbl_1_bss_170[i].target = -1;
        lbl_1_bss_170[i].stepping = 0;
        lbl_1_bss_170[i].replay = 0;
        lbl_1_bss_170[i].hintCount = 0;
        lbl_1_bss_170[i].hintFlag = 0;
        for (j = 0; j < 4; j++) {
            lbl_1_bss_170[i].hint[j] = -1;
        }
        lbl_1_bss_210[i].mg = MgPlayerCreate(lbl_1_bss_208[i], &param, 2, 1, 3, 0);
        MgPlayerAttrSet(lbl_1_bss_210[i].mg, 1);
        lbl_1_bss_210[i].mg->actor->pos.x = (i == 0) ? -800.0f : 800.0f;
        lbl_1_bss_210[i].mg->actor->pos.z = (i == 0) ? -800.0f : 800.0f;
        lbl_1_bss_210[i].mg->actor->rotY = (i == 0) ? 0.0f : 180.0f;
        lbl_1_bss_210[i].mdl = lbl_1_bss_210[i].mg->actor->mdlId;
        Hu3DModelCameraSet(lbl_1_bss_210[i].mdl, 1);
        Hu3DModelShadowSet(lbl_1_bss_210[i].mdl);
        Hu3DModelLayerSet(lbl_1_bss_210[i].mdl, 1);
        CharEffectLayerSet(5);
        for (j = 0; j < 6; j++) {
            lbl_1_bss_210[i].mot[j] = CharMotionCreate(lbl_1_bss_210[i].charNo, lbl_1_data_88[j]);
        }
        CharMotionSet(lbl_1_bss_210[i].charNo, lbl_1_bss_210[i].mot[1]);
        CharMotionDataClose(lbl_1_bss_210[i].charNo);
        lbl_1_bss_210[i].defMot = lbl_1_bss_210[i].mg->omObj->mtnId[2];
        lbl_1_bss_210[i].shifted = 0;
        lbl_1_bss_210[i].state = 0;
        lbl_1_bss_210[i].unk1C = 0;
        lbl_1_bss_210[i].unk5C = 0;
        lbl_1_bss_210[i].scale = 1.0f;
        lbl_1_bss_210[i].reachedGoal = 0;
        lbl_1_bss_210[i].row = 0;
        lbl_1_bss_210[i].inGoal = 0;
        MgPlayerVibrateCreate(lbl_1_bss_210[i].mg);
    }
    MgActorExec();
}

/* Per frame player update for both teams: hole falling/rising state machine and walk animation. */
void fn_1_1FB4(void)
{
    s32 i;
    s32 j;
    s32 slot;
    s32 cnt;
    s32 sx;
    s32 sy;
    Vec v;
    Vec pos;
    Vec unused;
    f32 lm[3];

    if (lbl_1_bss_70 == -1 && lbl_1_bss_210[0].inGoal != 0 && lbl_1_bss_210[1].inGoal != 0) {
        cnt = 0;
        for (i = 0; i < 2; i++) {
            pos = lbl_1_bss_210[i].mg->actor->pos;
            if (i == 0) {
                if (pos.x > -65.0f && pos.z < 65.0f && pos.z > -65.0f) {
                    cnt++;
                }
            } else {
                if (pos.x < 65.0f && pos.z < 65.0f && pos.z > -65.0f) {
                    cnt++;
                }
            }
        }
        if (cnt == 2) {
            lbl_1_bss_70 = frandmod(2);
        }
    }
    if (lbl_1_bss_70 > -1) {
        Vec zero = { 0.0f, 0.0f, 0.0f };
        Vec *pz = &zero;

        unused = *pz;

        for (i = 0; i < 2; i++) {
            MgPlayerAttrSet(lbl_1_bss_210[i].mg, 1);
            if (i == lbl_1_bss_70) {
                lbl_1_bss_210[i].mg->actor->pos.x = (i == 0) ? -10.0f : 10.0f;
            } else {
                lbl_1_bss_210[i].mg->actor->pos.x = (i == 0) ? -90.0f : 90.0f;
                CharMotionShiftSet(lbl_1_bss_210[i].charNo, lbl_1_bss_210[i].mot[0], 0.0f, 8.0f, 0);
            }
        }
        lbl_1_bss_70 = -2;
    }
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_170[i].iscom != 0) {
            fn_1_5100(i);
        }
        if (lbl_1_bss_210[i].state != 0) {
            MgPlayerAttrSet(lbl_1_bss_210[i].mg, 1);
        }
        if (lbl_1_bss_210[i].state == 0) {
            fn_1_3BB8(i);
            if ((lbl_1_bss_210[i].mg->actor->colGroundAttr & 0x407F) == 0) {
                slot = fn_1_3A28(i, 0);
                if (slot != -1 && lbl_1_bss_210[i].mg->actor->pos.y < 125.0f) {
                    lbl_1_bss_210[i].state = -1;
                    MgPlayerAttrSet(lbl_1_bss_210[i].mg, 1);
                    if (slot == 0x10) {
                        lbl_1_bss_210[i].reachedGoal = 1;
                        for (j = 0; j < 2; j++) {
                            if (j != i && lbl_1_bss_210[j].reachedGoal == 1) {
                                lbl_1_bss_210[i].reachedGoal = -1;
                                MgActorColAttrSet(lbl_1_bss_210[i].mg->actor, 4);
                            }
                        }
                    }
                    if (lbl_1_bss_210[i].reachedGoal != -1) {
                        omVibrate(lbl_1_bss_208[i], 0x14, 4, 4);
                    }
                    Hu3DModelShadowReset(lbl_1_bss_210[i].mdl);
                    lbl_1_bss_F0[i][slot] = 1;
                    lbl_1_bss_210[i].mg->omObj->mtnId[0] = lbl_1_bss_210[i].mot[3];
                    CharMotionSet(lbl_1_bss_210[i].charNo, lbl_1_bss_210[i].mot[3]);
                    CharMotionSpeedSet(lbl_1_bss_210[i].charNo, 0.0f);
                    if (lbl_1_bss_210[i].reachedGoal != -1) {
                        lbl_1_bss_8[i] = fn_1_5CC8(0x663, lbl_1_bss_210[i].mdl, 1, -1);
                        fn_1_5E60(-1, lbl_1_bss_210[i].mdl, 1, lbl_1_bss_8[i]);
                        lbl_1_bss_8[i] = -1;
                    }
                }
            }
        } else if (lbl_1_bss_210[i].state == -1) {
            slot = fn_1_3A28(i, 1);
            v.x = lbl_1_data_A0[slot].x;
            v.z = lbl_1_data_A0[slot].z;
            if (i != 0 && slot != 0x10) {
                v.x *= -1.0f;
                v.z *= -1.0f;
            }
            lbl_1_bss_210[i].mg->actor->pos.x = v.x;
            lbl_1_bss_210[i].mg->actor->pos.z = v.z;
            Hu3DModelScaleSet(lbl_1_bss_210[i].mdl, lbl_1_bss_210[i].scale, lbl_1_bss_210[i].scale, lbl_1_bss_210[i].scale);
            lbl_1_bss_210[i].scale -= 0.05f;
            if (lbl_1_bss_210[i].scale < 0.0f) {
                lbl_1_bss_210[i].scale = 0.0f;
            }
            if ((lbl_1_bss_210[i].mg->actor->colGroundAttr & 0x407F) != 0 && lbl_1_bss_210[i].mg->actor->pos.y < 0.0f) {
                slot = fn_1_3A28(i, 1);
                if (lbl_1_data_178[slot] == 0xF) {
                    lbl_1_bss_210[i].inGoal = 1;
                } else {
                    lbl_1_bss_210[i].inGoal = 0;
                }
                v.x = lbl_1_data_A0[lbl_1_data_178[slot]].x;
                v.z = lbl_1_data_A0[lbl_1_data_178[slot]].z;
                if (i != 0 && slot != 0x10) {
                    v.x *= -1.0f;
                    v.z *= -1.0f;
                }
                v.y = lbl_1_bss_210[i].mg->actor->pos.y;
                if (slot == 0x10) {
                    v.y -= -300.0f;
                }
                MgActorPosSetHit(lbl_1_bss_210[i].mg, &v);
                lbl_1_bss_210[i].mg->actor->rotY = (lbl_1_data_1C0[lbl_1_data_178[slot]] & 1)   ? 180.0f
                    : (lbl_1_data_1C0[lbl_1_data_178[slot]] & 4)                                ? -90.0f
                    : (lbl_1_data_1C0[lbl_1_data_178[slot]] & 8)                                ? 90.0f
                                                                               : 0.0f;
                lbl_1_bss_20[i] = lbl_1_data_178[slot];
                lbl_1_bss_18[i] = -300.0f;
                if (slot == 0x10) {
                    lbl_1_bss_18[i] -= -300.0f;
                }
                lbl_1_bss_210[i].state = 1;
                lbl_1_bss_210[i].mg->omObj->mtnId[0] = lbl_1_bss_210[i].mot[0];
                CharMotionSet(lbl_1_bss_210[i].charNo, lbl_1_bss_210[i].mot[0]);
                CharMotionSpeedSet(lbl_1_bss_210[i].charNo, 1.0f);
            }
        } else if (lbl_1_bss_210[i].state == 1) {
            if (lbl_1_bss_210[i].reachedGoal == -1) {
                lbl_1_bss_210[i].state = 0;
                MgPlayerDespawn(lbl_1_bss_210[i].mg);
                continue;
            }
            if ((lbl_1_bss_210[i].mg->actor->colGroundAttr & 0x407F) != 0) {
                if (lbl_1_bss_210[i].mg->actor->colGroundAttr & 1) {
                    v = lbl_1_data_A0[lbl_1_bss_20[i]];
                    if (i != 0 && lbl_1_bss_20[i] != 0x11) {
                        v.x *= -1.0f;
                        v.z *= -1.0f;
                    }
                    v.y = -300.0f;
                    if (lbl_1_bss_20[i] == 0x11) {
                        v.y -= -300.0f;
                    }
                    Hu3DModelPosSetV(lbl_1_bss_28[i].mdl[lbl_1_bss_20[i]], &v);
                    lbl_1_bss_210[i].state = 0;
                } else {
                    lm[0] = (lbl_1_bss_20[i] != 0x11) ? 0.0f : 300.0f;
                    if (lbl_1_bss_210[i].mg->actor->pos.y >= lm[0]) {
                        v = lbl_1_data_A0[lbl_1_bss_20[i]];
                        if (i != 0 && lbl_1_bss_20[i] != 0x11) {
                            v.x *= -1.0f;
                            v.z *= -1.0f;
                        }
                        v.y = -300.0f;
                        if (lbl_1_bss_20[i] == 0x11) {
                            v.y -= -300.0f;
                        }
                        Hu3DModelPosSetV(lbl_1_bss_28[i].mdl[lbl_1_bss_20[i]], &v);
                        lbl_1_bss_210[i].state = 0;
                    } else {
                        lm[1] = (lbl_1_bss_20[i] != 0x11) ? -50.0f : 250.0f;
                        v = lbl_1_data_A0[lbl_1_bss_20[i]];
                        if (i != 0 && lbl_1_bss_20[i] != 0x11) {
                            v.x *= -1.0f;
                            v.z *= -1.0f;
                        }
                        v.y = lbl_1_bss_18[i];
                        Hu3DModelPosSetV(lbl_1_bss_28[i].mdl[lbl_1_bss_20[i]], &v);
                        lbl_1_bss_18[i] += 10.0f;
                        if (lbl_1_bss_18[i] > lm[1]) {
                            lbl_1_bss_18[i] = lm[1];
                        }
                        if (lbl_1_bss_18[i] >= lm[1]) {
                            MgPlayerAttrReset(lbl_1_bss_210[i].mg, 1);
                            MgPlayerPadSet(lbl_1_bss_210[i].mg, 0, 0, 0x100, 0);
                            omVibrate(lbl_1_bss_208[i], 0x14, 4, 4);
                            Hu3DModelShadowSet(lbl_1_bss_210[i].mdl);
                            lbl_1_bss_F0[i][lbl_1_bss_20[i]] = -1;
                            lbl_1_bss_E8[i] = lbl_1_bss_20[i];
                            if (lbl_1_bss_8[i] == -1) {
                                lbl_1_bss_8[i] = fn_1_5CC8(0x663, lbl_1_bss_210[i].mdl, 1, -1);
                                fn_1_5E60(-1, lbl_1_bss_210[i].mdl, 1, lbl_1_bss_8[i]);
                            }
                        }
                    }
                }
                if (lbl_1_bss_20[i] == 0 || lbl_1_bss_20[i] == 1) {
                    lbl_1_bss_210[i].row = 0;
                } else if (lbl_1_bss_20[i] == 2 || lbl_1_bss_20[i] == 3) {
                    lbl_1_bss_210[i].row = 1;
                } else if (lbl_1_bss_20[i] == 4 || lbl_1_bss_20[i] == 5 || lbl_1_bss_20[i] == 6) {
                    lbl_1_bss_210[i].row = 2;
                } else if (lbl_1_bss_20[i] == 7 || lbl_1_bss_20[i] == 8) {
                    lbl_1_bss_210[i].row = 3;
                } else if (lbl_1_bss_20[i] == 9 || lbl_1_bss_20[i] == 10 || lbl_1_bss_20[i] == 11) {
                    lbl_1_bss_210[i].row = 4;
                } else if (lbl_1_bss_20[i] == 12 || lbl_1_bss_20[i] == 13 || lbl_1_bss_20[i] == 14) {
                    lbl_1_bss_210[i].row = 5;
                } else {
                    lbl_1_bss_210[i].row = 6;
                }
            } else {
                sx = (lbl_1_data_1C0[lbl_1_bss_20[i]] & 4) ? -40 : (lbl_1_data_1C0[lbl_1_bss_20[i]] & 8) ? 40 : 0;
                sy = (lbl_1_data_1C0[lbl_1_bss_20[i]] & 1) ? 40 : (lbl_1_data_1C0[lbl_1_bss_20[i]] & 2) ? -40 : 0;
                if (i != 0 && lbl_1_bss_20[i] != 0x11) {
                    sx *= -1;
                    sy *= -1;
                }
                lm[2] = (lbl_1_bss_20[i] != 0x11) ? 100.0f : 400.0f;
                if (lbl_1_bss_210[i].mg->actor->pos.y < lm[2]) {
                    sx = sy = 0;
                }
                MgPlayerAttrReset(lbl_1_bss_210[i].mg, 1);
                MgPlayerPadSet(lbl_1_bss_210[i].mg, sx, sy, 0, 0x100);
                Hu3DModelScaleSet(lbl_1_bss_210[i].mdl, lbl_1_bss_210[i].scale, lbl_1_bss_210[i].scale, lbl_1_bss_210[i].scale);
                lbl_1_bss_210[i].scale += 0.05f;
                if (lbl_1_bss_210[i].scale > 1.0f) {
                    lbl_1_bss_210[i].scale = 1.0f;
                }
            }
        }
        if (lbl_1_bss_210[i].inGoal != 0) {
            if (i == 0) {
                if (lbl_1_bss_210[i].mg->actor->pos.x > 5.0f) {
                    lbl_1_bss_210[i].mg->actor->pos.x = 5.0f;
                }
            } else {
                if (lbl_1_bss_210[i].mg->actor->pos.x < -5.0f) {
                    lbl_1_bss_210[i].mg->actor->pos.x = -5.0f;
                }
            }
        }
        if ((lbl_1_bss_210[i].mg->actor->colGroundAttr & 0xBF80) != 0) {
            if (lbl_1_bss_210[i].shifted == 0) {
                if (HuPadStkX[lbl_1_bss_210[i].padNo] != 0 || HuPadStkY[lbl_1_bss_210[i].padNo] != 0) {
                    lbl_1_bss_210[i].mg->omObj->mtnId[2] = lbl_1_bss_210[i].mot[2];
                    CharMotionShiftSet(lbl_1_bss_210[i].charNo, lbl_1_bss_210[i].mot[2], 0.0f, 5.0f, 0x40000001);
                    lbl_1_bss_210[i].shifted = 1;
                }
            }
        } else if (lbl_1_bss_210[i].shifted == 1) {
            lbl_1_bss_210[i].mg->omObj->mtnId[2] = lbl_1_bss_210[i].defMot;
            lbl_1_bss_210[i].shifted = 0;
            HuPadStkX[lbl_1_bss_210[i].padNo] = 0;
            HuPadStkY[lbl_1_bss_210[i].padNo] = 0;
        }
    }
}

/* Returns the first hole within reach of team `no`'s player, or -1. `wide` widens the reach. */
s32 fn_1_3A28(s32 no, s32 wide)
{
    s32 found = -1;
    s32 i;
    Vec ppos;
    Vec hole;
    Vec d;
    f32 dist;
    f32 reach;

    ppos = lbl_1_bss_210[no].mg->actor->pos;
    ppos.y = 0.0f;
    for (i = 0; i < 17; i++) {
        hole = lbl_1_data_A0[i];
        if (no != 0) {
            hole.x *= -1.0f;
            hole.z *= -1.0f;
        }
        hole.y = 0.0f;
        PSVECSubtract(&ppos, &hole, &d);
        dist = PSVECMag(&d);
        reach = wide ? 100.0f : 60.0f;
        if (dist < reach) {
            found = i;
            break;
        }
    }
    return found;
}

/* Returns the hole within 60 units of team `no`'s player, or -1. */
inline s32 M746HoleNear(s32 no)
{
    s32 found = -1;
    s32 i;
    Vec ppos;
    Vec hole;
    Vec d;
    f32 dist;
    f32 reach;

    ppos = lbl_1_bss_210[no].mg->actor->pos;
    ppos.y = 0.0f;
    for (i = 0; i < 17; i++) {
        hole = lbl_1_data_A0[i];
        if (no != 0) {
            hole.x *= -1.0f;
            hole.z *= -1.0f;
        }
        hole.y = 0.0f;
        PSVECSubtract(&ppos, &hole, &d);
        dist = PSVECMag(&d);
        reach = 60.0f;
        if (dist < reach) {
            found = i;
            break;
        }
    }
    return found;
}

/* Raises or lowers the hole covers depending on where the players stand. */
void fn_1_3BB8(s32 no)
{
    s32 i;
    s32 cur;
    s32 goalNear;
    Vec hole;
    f32 y;
    f32 y2;

    cur = M746HoleNear(no);
    for (i = 0; i < 16; i++) {
        hole = lbl_1_data_A0[i];
        if (no != 0) {
            hole.x *= -1.0f;
            hole.z *= -1.0f;
        }
        if (cur != -1) {
            y = -300.0f;
        } else {
            y = 125.0f;
        }
        hole.y = y;
        Hu3DModelPosSetV(lbl_1_bss_28[no].mdl[i], &hole);
    }
    goalNear = 0;
    cur = M746HoleNear(0);
    if (cur == 0x10) {
        goalNear = 1;
    }
    cur = M746HoleNear(1);
    if (cur == 0x10) {
        goalNear = 1;
    }
    hole = lbl_1_data_A0[16];
    if (goalNear) {
        y2 = -300.0f;
    } else {
        y2 = 125.0f;
    }
    hole.y = y2;
    /* i is 16 here */
    Hu3DModelPosSetV(lbl_1_bss_28[0].mdl[i], &hole);
    Hu3DModelPosSetV(lbl_1_bss_28[1].mdl[i], &hole);
}

/* Registers the stage models as collision. */
void fn_1_408C(void)
{
    s16 models[104];
    s32 n = 0;

    n += fn_1_40F8(&models[n]);
    MgActorColMapInit(models, n, 6);
}

void fn_1_40D8(void)
{
    fn_1_50F8();
}

#define M746_DATA(n) HuDataSelHeapReadNum(0x7C0000 + (n), HU_MEMNUM_OVL, HEAP_DATA)

/* Creates the stage models. Writes the collision model ids to `list` and returns how many. */
s32 fn_1_40F8(s16 *list)
{
    s16 m;
    s32 k;
    s32 i;
    Vec p;
    Vec rot;
    s32 n = 0;

    m = Hu3DModelCreate(M746_DATA(0));
    Hu3DModelCameraSet(m, 1);
    Hu3DModelPosSet(m, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(m, 4);
    Hu3DModelShadowMapSet(m);
    m = Hu3DModelCreate(M746_DATA(1));
    Hu3DModelCameraSet(m, 1);
    Hu3DModelPosSet(m, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(m, 4);
    Hu3DModelAttrSet(m, 0x40000001);
    m = Hu3DModelCreate(M746_DATA(2));
    Hu3DModelCameraSet(m, 1);
    Hu3DModelPosSet(m, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(m, 4);
    Hu3DModelAttrSet(m, 0x40000001);
    m = Hu3DModelCreate(M746_DATA(3));
    Hu3DModelCameraSet(m, 1);
    Hu3DModelPosSet(m, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(m, 4);
    Hu3DModelAttrSet(m, 0x40000001);
    m = Hu3DModelCreate(M746_DATA(4));
    Hu3DModelCameraSet(m, 1);
    Hu3DModelPosSet(m, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(m, 4);
    Hu3DModelAttrSet(m, 0x40000001);
    m = Hu3DModelCreate(M746_DATA(5));
    Hu3DModelCameraSet(m, 1);
    Hu3DModelPosSet(m, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(m, 4);
    for (i = 0; i < 4; i++) {
        lbl_1_bss_88[i].mdl = Hu3DModelCreate(M746_DATA(0x10));
        Hu3DModelCameraSet(lbl_1_bss_88[i].mdl, 1);
        if (i < 2) {
            Vec v1 = { -175.0f, 300.0f, -1225.0f };
            Vec *pv1 = &v1;
            p = *pv1;
            if (i != 0) {
                p.x *= -1.0f;
            }
        } else {
            Vec v2 = { 0.0f, 455.0f, -1600.0f };
            Vec *pv2 = &v2;
            p = *pv2;
            p.x = (i == 2) ? -281.0f : 305.0f;
        }
        Hu3DModelPosSetV(lbl_1_bss_88[i].mdl, &p);
        Hu3DModelShadowSet(lbl_1_bss_88[i].mdl);
        for (k = 0; k < 3; k++) {
            lbl_1_bss_88[i].mot[k] = Hu3DJointMotion(lbl_1_bss_88[i].mdl, M746_DATA(k + 0x11));
        }
        Hu3DMotionSet(lbl_1_bss_88[i].mdl, lbl_1_bss_88[i].mot[0]);
        Hu3DModelAttrSet(lbl_1_bss_88[i].mdl, 0x40000001);
        lbl_1_bss_88[i].timer = 0;
    }
    m = Hu3DModelCreate(M746_DATA(6));
    Hu3DModelPosSet(m, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(m, 1);
    Hu3DModelAttrSet(m, 1);
    *list = m;
    list++;
    n++;
    m = Hu3DModelCreate(M746_DATA(7));
    Hu3DModelPosSet(m, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(m, 1);
    Hu3DModelAttrSet(m, 1);
    *list = m;
    list++;
    n++;
    for (i = 0; i < 2; i++) {
        for (k = 0; k < 16; k++) {
            lbl_1_bss_28[i].mdl[k] = Hu3DModelCreate(M746_DATA(9));
            p = lbl_1_data_A0[k];
            if (i != 0) {
                p.x *= -1.0f;
                p.z *= -1.0f;
            }
            p.y = -300.0f;
            Hu3DModelPosSetV(lbl_1_bss_28[i].mdl[k], &p);
            Hu3DModelScaleSet(lbl_1_bss_28[i].mdl[k], 0.7f, 1.0f, 0.7f);
            Hu3DModelCameraSet(lbl_1_bss_28[i].mdl[k], 1);
            Hu3DModelAttrSet(lbl_1_bss_28[i].mdl[k], 1);
            *list = lbl_1_bss_28[i].mdl[k];
            list++;
            n++;
            m = Hu3DModelCreate(M746_DATA(0xA));
            p = lbl_1_data_A0[k];
            if (i != 0) {
                p.x *= -1.0f;
                p.z *= -1.0f;
            }
            Hu3DModelPosSetV(m, &p);
            Hu3DModelScaleSet(m, 1.0f, 1.0f, 1.0f);
            Hu3DModelCameraSet(m, 1);
            Hu3DModelAttrSet(m, 1);
            *list = m;
            list++;
            n++;
            if (k != 0 && k != 15) {
                m = Hu3DModelCreate(M746_DATA(0xB));
                p = lbl_1_data_A0[k];
                {
                    Vec v3 = { 0.0f, 0.0f, 0.0f };
                    Vec *pv3 = &v3;
                    rot = *pv3;
                }
                if (lbl_1_data_1C0[k] & 2) {
                    p.z += 100.0f;
                } else if (lbl_1_data_1C0[k] & 1) {
                    p.z -= 100.0f;
                    rot.y = 180.0f;
                } else if (lbl_1_data_1C0[k] & 4) {
                    p.x -= 100.0f;
                    rot.y = -90.0f;
                } else {
                    p.x += 100.0f;
                    rot.y = 90.0f;
                }
                if (i != 0) {
                    p.x *= -1.0f;
                    p.z *= -1.0f;
                    rot.y += 180.0f;
                }
                Hu3DModelPosSetV(m, &p);
                Hu3DModelRotSetV(m, &rot);
                Hu3DModelScaleSet(m, 1.2f, 1.0f, 1.0f);
                Hu3DModelCameraSet(m, 1);
                Hu3DModelAttrSet(m, 1);
                *list = m;
                list++;
                n++;
                lbl_1_bss_F0[i][k] = 0;
            }
        }
        if ((u32)frandmod(2) != 0) {
            lbl_1_bss_F0[i][0] = -1;
            lbl_1_bss_E8[i] = 0;
        } else {
            lbl_1_bss_F0[i][1] = -1;
            lbl_1_bss_E8[i] = 1;
        }
        lbl_1_bss_28[i].mdl[16] = Hu3DModelCreate(M746_DATA(9));
        p = lbl_1_data_A0[16];
        p.y = -300.0f;
        Hu3DModelPosSetV(lbl_1_bss_28[i].mdl[16], &p);
        Hu3DModelScaleSet(lbl_1_bss_28[i].mdl[16], 0.7f, 1.0f, 0.7f);
        Hu3DModelCameraSet(lbl_1_bss_28[i].mdl[16], 1);
        Hu3DModelAttrSet(lbl_1_bss_28[i].mdl[16], 1);
        *list = lbl_1_bss_28[i].mdl[16];
        list++;
        n++;
        lbl_1_bss_28[i].mdl[17] = Hu3DModelCreate(M746_DATA(9));
        p = lbl_1_data_A0[17];
        p.y = 0.0f;
        Hu3DModelPosSetV(lbl_1_bss_28[i].mdl[17], &p);
        Hu3DModelScaleSet(lbl_1_bss_28[i].mdl[17], 0.7f, 1.0f, 0.7f);
        Hu3DModelCameraSet(lbl_1_bss_28[i].mdl[17], 1);
        Hu3DModelAttrSet(lbl_1_bss_28[i].mdl[17], 1);
        *list = lbl_1_bss_28[i].mdl[17];
        list++;
        n++;
    }
    for (i = 0; i < 4; i++) {
        m = Hu3DModelCreate(M746_DATA(i + 0xC));
        if (i % 2 == 0) {
            p = lbl_1_data_A0[0];
        } else {
            p = lbl_1_data_A0[15];
        }
        if (i > 1) {
            p.x *= -1.0f;
            p.z *= -1.0f;
        }
        Hu3DModelPosSetV(m, &p);
        Hu3DModelScaleSet(m, 1.0f, 1.0f, 1.0f);
        Hu3DModelCameraSet(m, 1);
        Hu3DModelAttrSet(m, 1);
        *list = m;
        list++;
        n++;
    }
    m = Hu3DModelCreate(M746_DATA(0xA));
    {
        Vec v4 = { 0.0f, 0.0f, 0.0f };
        Vec *pv4 = &v4;

        p = *pv4;
    }
    {
        Vec v5 = { 0.0f, 0.0f, 0.0f };
        Vec *pv5 = &v5;

        rot = *pv5;
    }
    Hu3DModelPosSetV(m, &p);
    Hu3DModelRotSetV(m, &rot);
    Hu3DModelScaleSet(m, 1.0f, 1.0f, 1.0f);
    Hu3DModelCameraSet(m, 1);
    Hu3DModelAttrSet(m, 1);
    *list = m;
    list++;
    n++;
    m = Hu3DModelCreate(M746_DATA(8));
    Hu3DModelPosSet(m, 0.0f, 300.0f, -1100.0f);
    Hu3DModelScaleSet(m, 1.0f, 1.0f, 0.5f);
    Hu3DModelCameraSet(m, 1);
    Hu3DModelAttrSet(m, 1);
    *list = m;
    list++;
    n++;
    return n;
}

void fn_1_50F8(void)
{
}

void fn_1_50FC(void)
{
}

/* COM brain for team `no`: picks a hole in the current row, walks there and steps onto it. */
void fn_1_5100(s32 no)
{
    s32 walking;
    s32 arrived;
    s32 first;
    s32 num;
    s32 cnt;
    s32 j;
    Vec cur;
    Vec dst;
    Vec d;
    s32 cand[3];
    f32 dist;

    if (lbl_1_bss_210[no].state == 0 && lbl_1_bss_70 == -1) {
        fn_1_5CB4(&lbl_1_bss_170[no], 0, 0, 0, 0);
        cur = lbl_1_bss_210[no].mg->actor->pos;
        cur.y = 0.0f;
        arrived = 0;
        walking = 0;
        if ((lbl_1_bss_210[no].mg->actor->colGroundAttr & 0x407F) != 0) {
            if (lbl_1_bss_170[no].moving == 0) {
                if (lbl_1_bss_170[no].dif == 0) {
                    switch (lbl_1_bss_210[no].row) {
                    case 0:
                        lbl_1_bss_170[no].target = frandmod(2);
                        break;
                    case 1:
                        lbl_1_bss_170[no].target = frandmod(2) + 2;
                        break;
                    case 2:
                        lbl_1_bss_170[no].target = frandmod(3) + 4;
                        break;
                    case 3:
                        lbl_1_bss_170[no].target = frandmod(2) + 7;
                        break;
                    case 4:
                        lbl_1_bss_170[no].target = frandmod(3) + 9;
                        break;
                    case 5:
                        lbl_1_bss_170[no].target = frandmod(3) + 12;
                        break;
                    case 6:
                        lbl_1_bss_170[no].target = 0x10;
                        break;
                    }
                } else {
                    if (lbl_1_bss_170[no].replay == 0) {
                        switch (lbl_1_bss_210[no].row) {
                        case 0:
                            first = 0;
                            num = 2;
                            break;
                        case 1:
                            first = 2;
                            num = 2;
                            break;
                        case 2:
                            first = 4;
                            num = 3;
                            break;
                        case 3:
                            first = 7;
                            num = 2;
                            break;
                        case 4:
                            first = 9;
                            num = 3;
                            break;
                        case 5:
                            first = 12;
                            num = 3;
                            break;
                        case 6:
                            lbl_1_bss_170[no].target = 0x10;
                            break;
                        }
                        if (lbl_1_bss_210[no].row < 6) {
                            cnt = 0;
                            if (lbl_1_bss_170[no].dif != 1) {
                                for (j = 0; j < num; j++) {
                                    if (lbl_1_bss_F0[no][first + j] == 0) {
                                        cand[cnt] = j;
                                        cnt++;
                                    }
                                }
                            }
                            if (cnt != 0) {
                                lbl_1_bss_170[no].target = first + cand[frandmod(cnt)];
                                if (cnt > 1) {
                                    lbl_1_bss_170[no].hintFlag = 1;
                                }
                            } else {
                                cnt = 0;
                                for (j = 0; j < num; j++) {
                                    if (lbl_1_bss_F0[no][first + j] != -1 || j + first != lbl_1_bss_E8[no]) {
                                        cand[cnt] = j;
                                        cnt++;
                                    }
                                }
                                lbl_1_bss_170[no].target = first + cand[frandmod(cnt)];
                            }
                            for (j = 0; j < num; j++) {
                                if (lbl_1_bss_F0[no][first + j] == -1 && first + j == lbl_1_bss_E8[no]) {
                                    break;
                                }
                            }
                            if (lbl_1_bss_170[no].dif == 3 && lbl_1_bss_170[no].hintFlag != 0) {
                                lbl_1_bss_170[no].hint[lbl_1_bss_170[no].hintCount] = first + j;
                                if (++lbl_1_bss_170[no].hintCount == 4) {
                                    lbl_1_bss_170[no].hintCount = 3;
                                    lbl_1_bss_170[no].replay = 1;
                                    lbl_1_bss_170[no].target = lbl_1_bss_170[no].hint[lbl_1_bss_170[no].hintCount];
                                    lbl_1_bss_170[no].hintCount--;
                                }
                            }
                        }
                    } else {
                        lbl_1_bss_170[no].target = lbl_1_bss_170[no].hint[lbl_1_bss_170[no].hintCount];
                        lbl_1_bss_170[no].hintCount--;
                        if (lbl_1_bss_170[no].dif == 3 && lbl_1_bss_170[no].hintCount == 0) {
                            lbl_1_bss_170[no].hintCount = 0;
                            lbl_1_bss_170[no].replay = 0;
                            lbl_1_bss_170[no].hintFlag = 0;
                        }
                    }
                }
                lbl_1_bss_170[no].moving = 1;
            } else {
                if (arrived == 0) {
                    dst = lbl_1_data_A0[lbl_1_bss_170[no].target];
                    if (lbl_1_bss_170[no].target == 1) {
                        dst.x += 100.0f;
                        dst.z -= 120.0f;
                    } else if (lbl_1_bss_170[no].target == 7) {
                        dst.x += 100.0f;
                        dst.z += 200.0f;
                    } else if (lbl_1_bss_170[no].target == 8) {
                        dst.x += 120.0f;
                    }
                    if (no != 0) {
                        dst.x *= -1.0f;
                        dst.z *= -1.0f;
                    }
                    dst.y = 0.0f;
                    walking = 1;
                    MgPlayerComStkOn(lbl_1_bss_210[no].mg);
                    arrived = MgActorVecChase(lbl_1_bss_210[no].mg, &dst, 10.0f, 220.0f);
                }
                if (arrived) {
                    MgPlayerComStkOff(lbl_1_bss_210[no].mg);
                    walking = 0;
                    dst = lbl_1_data_A0[lbl_1_bss_170[no].target];
                    if (no != 0) {
                        dst.x *= -1.0f;
                        dst.z *= -1.0f;
                    }
                    dst.y = 0.0f;
                    PSVECSubtract(&dst, &cur, &d);
                    fn_1_5CB4(&lbl_1_bss_170[no], (s32)d.x, (s32)-d.z, 0x100, 0);
                    lbl_1_bss_170[no].stepping = 1;
                }
            }
        } else if (lbl_1_bss_170[no].stepping != 0) {
            dst = lbl_1_data_A0[lbl_1_bss_170[no].target];
            if (no != 0) {
                dst.x *= -1.0f;
                dst.z *= -1.0f;
            }
            dst.y = 0.0f;
            PSVECSubtract(&dst, &cur, &d);
            PSVECNormalize(&d, &d);
            PSVECScale(&d, &d, 56.0f);
            fn_1_5CB4(&lbl_1_bss_170[no], (s32)d.x, (s32)-d.z, 0, 0x100);
            PSVECSubtract(&dst, &cur, &d);
            dist = PSVECMag(&d);
            if (dist < 30.0f) {
                lbl_1_bss_170[no].stepping = 0;
                lbl_1_bss_170[no].moving = 0;
            }
        }
        if (walking == 0) {
            MgPlayerPadSet(lbl_1_bss_210[no].mg, lbl_1_bss_170[no].stkX, lbl_1_bss_170[no].stkY,
                lbl_1_bss_170[no].btnDown, lbl_1_bss_170[no].btn);
        }
    }
}

/* Sets the fake pad of a COM. */
void fn_1_5CB4(M746CTRL *ctrl, s32 x, s32 y, s32 btnDown, s32 btn)
{
    ctrl->stkX = x;
    ctrl->stkY = y;
    ctrl->btnDown = btnDown;
    ctrl->btn = btn;
}

/* Plays a sound panned by the on-screen position of a model; -1 if it is off screen. */
s32 fn_1_5CC8(s32 se, s16 model, s16 cam, s32 seNo)
{
    s16 pan;
    s32 lo = 0x30;
    s32 id;
    s32 hi = 0x50;
    f32 scale = 576.0f / (hi - lo);
    Vec pos = *(Vec *)((u8 *)Hu3DData + model * sizeof(HU3D_MODEL) + 0xCC);
    Vec scr;
    f32 ox;

    Hu3D3Dto2D(&pos, cam, &scr);
    if (scr.x < 0.0f || scr.x > 576.0f) {
        return -1;
    }
    if (scr.y < 0.0f || scr.y > 480.0f) {
        return -1;
    }
    ox = scr.x;
    pan = lo + (s32)(ox / scale);
    if (se == -1) {
        id = seNo;
    } else {
        id = HuAudFXPlay(se);
    }
    HuAudFXPanning(id, pan);
    return id;
}

/* Same with a volume from the on-screen y. */
s32 fn_1_5E60(s32 se, s16 model, s16 cam, s32 seNo)
{
    s16 vol;
    s32 lo = 0x68;
    s32 id;
    s32 hi = 0x7F;
    f32 scale = 480.0f / (hi - lo);
    Vec pos = *(Vec *)((u8 *)Hu3DData + model * sizeof(HU3D_MODEL) + 0xCC);
    Vec scr;
    f32 oy;

    Hu3D3Dto2D(&pos, cam, &scr);
    if (scr.x < 0.0f || scr.x > 576.0f) {
        return -1;
    }
    if (scr.y < 0.0f || scr.y > 480.0f) {
        return -1;
    }
    oy = scr.y;
    vol = lo + (s32)(oy / scale);
    if (se == -1) {
        id = seNo;
    } else {
        id = HuAudFXPlay(se);
    }
    HuAudFXVolSet(id, vol);
    return id;
}

/* Process: spectators pick a new random motion when their timer runs out. */
void fn_1_5FF8(void)
{
    s32 i;
    s32 r;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_88[i].timer == 0) {
            r = frandmod(3);
            Hu3DMotionShiftSet(lbl_1_bss_88[i].mdl, lbl_1_bss_88[i].mot[r], 0.0f, 8.0f, 0x40000001);
            lbl_1_bss_88[i].timer = (r == 0) ? 0x34 : (r == 1) ? 0x34 : 0x20;
        } else {
            lbl_1_bss_88[i].timer--;
        }
    }
    HuPrcVSleep();
}

/* Swaps the partners of holes i and j in the pairing; a holds the old partners, b the old partners of the partners. */
#define M746_SWAP(i, j)                                                                                                \
    do {                                                                                                               \
        lbl_1_data_178[i] = lbl_1_data_178[j];                                                                         \
        lbl_1_data_178[a[i]] = b[j];                                                                                   \
        lbl_1_data_178[j] = a[i];                                                                                      \
        lbl_1_data_178[a[j]] = b[i];                                                                                   \
    } while (0)

/* Shuffles the hole pairing so every game plays differently. */
void fn_1_6124(void)
{
    s32 a[18];
    s32 b[18];
    s32 idx[3];
    s32 k;

    fn_1_71C0(a, b);
    if ((u32)frandmod(2) != 0) {
        lbl_1_data_178[2] = lbl_1_data_178[7];
        lbl_1_data_178[3] = lbl_1_data_178[8];
        lbl_1_data_178[a[2]] = b[7];
        lbl_1_data_178[a[3]] = b[8];
        lbl_1_data_178[7] = a[2];
        lbl_1_data_178[8] = a[3];
        lbl_1_data_178[a[7]] = b[2];
        lbl_1_data_178[a[8]] = b[3];
    }
    fn_1_7294(a, b);
    switch (frandmod(6)) {
    case 0:
        break;
    case 1:
        lbl_1_data_178[9] = lbl_1_data_178[12];
        lbl_1_data_178[10] = lbl_1_data_178[13];
        lbl_1_data_178[11] = lbl_1_data_178[14];
        lbl_1_data_178[a[9]] = b[12];
        lbl_1_data_178[a[10]] = b[13];
        lbl_1_data_178[a[11]] = b[14];
        lbl_1_data_178[12] = a[9];
        lbl_1_data_178[13] = a[10];
        lbl_1_data_178[14] = a[11];
        lbl_1_data_178[a[12]] = b[9];
        lbl_1_data_178[a[13]] = b[10];
        lbl_1_data_178[a[14]] = b[11];
        break;
    case 2:
        lbl_1_data_178[4] = lbl_1_data_178[9];
        lbl_1_data_178[6] = lbl_1_data_178[11];
        lbl_1_data_178[a[4]] = b[9];
        lbl_1_data_178[a[6]] = b[11];
        lbl_1_data_178[9] = a[4];
        lbl_1_data_178[11] = a[6];
        lbl_1_data_178[a[9]] = b[4];
        lbl_1_data_178[a[11]] = b[6];
        break;
    case 3:
        lbl_1_data_178[4] = lbl_1_data_178[9];
        lbl_1_data_178[6] = lbl_1_data_178[11];
        lbl_1_data_178[a[4]] = b[9];
        lbl_1_data_178[a[6]] = b[11];
        lbl_1_data_178[9] = a[4];
        lbl_1_data_178[11] = a[6];
        lbl_1_data_178[a[9]] = b[4];
        lbl_1_data_178[a[11]] = b[6];
        fn_1_7294(a, b);
        lbl_1_data_178[10] = lbl_1_data_178[13];
        lbl_1_data_178[11] = lbl_1_data_178[14];
        lbl_1_data_178[a[10]] = b[13];
        lbl_1_data_178[a[11]] = b[14];
        lbl_1_data_178[13] = a[10];
        lbl_1_data_178[14] = a[11];
        lbl_1_data_178[a[13]] = b[10];
        lbl_1_data_178[a[14]] = b[11];
        break;
    case 4:
        lbl_1_data_178[5] = lbl_1_data_178[13];
        lbl_1_data_178[6] = lbl_1_data_178[14];
        lbl_1_data_178[a[5]] = b[13];
        lbl_1_data_178[a[6]] = b[14];
        lbl_1_data_178[13] = a[5];
        lbl_1_data_178[14] = a[6];
        lbl_1_data_178[a[13]] = b[5];
        lbl_1_data_178[a[14]] = b[6];
        fn_1_7294(a, b);
        lbl_1_data_178[9] = lbl_1_data_178[12];
        lbl_1_data_178[11] = lbl_1_data_178[14];
        lbl_1_data_178[a[9]] = b[12];
        lbl_1_data_178[a[11]] = b[14];
        lbl_1_data_178[12] = a[9];
        lbl_1_data_178[14] = a[11];
        lbl_1_data_178[a[12]] = b[9];
        lbl_1_data_178[a[14]] = b[11];
        break;
    case 5:
        lbl_1_data_178[5] = lbl_1_data_178[13];
        lbl_1_data_178[6] = lbl_1_data_178[14];
        lbl_1_data_178[a[5]] = b[13];
        lbl_1_data_178[a[6]] = b[14];
        lbl_1_data_178[13] = a[5];
        lbl_1_data_178[14] = a[6];
        lbl_1_data_178[a[13]] = b[5];
        lbl_1_data_178[a[14]] = b[6];
        break;
    }
    idx[0] = 0;
    idx[1] = 2;
    idx[2] = 7;
    for (k = 0; k < 3; k++) {
        fn_1_746C(a, b);
        if ((u32)frandmod(2) != 0) {
            M746_SWAP(idx[k], idx[k] + 1);
        }
    }
    idx[0] = 4;
    idx[1] = 9;
    idx[2] = 12;
    for (k = 0; k < 3; k++) {
        fn_1_7294(a, b);
        switch (frandmod(6)) {
        case 0:
            break;
        case 1:
            M746_SWAP(idx[k] + 1, idx[k] + 2);
            break;
        case 2:
            M746_SWAP(idx[k], idx[k] + 1);
            break;
        case 3:
            M746_SWAP(idx[k], idx[k] + 1);
            fn_1_7294(a, b);
            M746_SWAP(idx[k] + 1, idx[k] + 2);
            break;
        case 4:
            M746_SWAP(idx[k], idx[k] + 2);
            fn_1_7294(a, b);
            M746_SWAP(idx[k] + 1, idx[k] + 2);
            break;
        case 5:
            M746_SWAP(idx[k], idx[k] + 2);
            break;
        }
    }
}

/* Snapshots the partners (a) and partners of partners (b) of holes 2, 3, 7, 8. */
void fn_1_71C0(s32 *a, s32 *b)
{
    a[2] = lbl_1_data_178[2];
    b[2] = lbl_1_data_178[lbl_1_data_178[2]];
    a[3] = lbl_1_data_178[3];
    b[3] = lbl_1_data_178[lbl_1_data_178[3]];
    a[7] = lbl_1_data_178[7];
    b[7] = lbl_1_data_178[lbl_1_data_178[7]];
    a[8] = lbl_1_data_178[8];
    b[8] = lbl_1_data_178[lbl_1_data_178[8]];
}

/* Same for holes 4, 5, 6 and 9 to 14. */
void fn_1_7294(s32 *a, s32 *b)
{
    a[4] = lbl_1_data_178[4];
    b[4] = lbl_1_data_178[lbl_1_data_178[4]];
    a[5] = lbl_1_data_178[5];
    b[5] = lbl_1_data_178[lbl_1_data_178[5]];
    a[6] = lbl_1_data_178[6];
    b[6] = lbl_1_data_178[lbl_1_data_178[6]];
    a[9] = lbl_1_data_178[9];
    b[9] = lbl_1_data_178[lbl_1_data_178[9]];
    a[10] = lbl_1_data_178[10];
    b[10] = lbl_1_data_178[lbl_1_data_178[10]];
    a[11] = lbl_1_data_178[11];
    b[11] = lbl_1_data_178[lbl_1_data_178[11]];
    a[12] = lbl_1_data_178[12];
    b[12] = lbl_1_data_178[lbl_1_data_178[12]];
    a[13] = lbl_1_data_178[13];
    b[13] = lbl_1_data_178[lbl_1_data_178[13]];
    a[14] = lbl_1_data_178[14];
    b[14] = lbl_1_data_178[lbl_1_data_178[14]];
}

/* Same for holes 0, 1, 2, 3, 7 and 8. */
void fn_1_746C(s32 *a, s32 *b)
{
    a[0] = lbl_1_data_178[0];
    b[0] = lbl_1_data_178[lbl_1_data_178[0]];
    a[1] = lbl_1_data_178[1];
    b[1] = lbl_1_data_178[lbl_1_data_178[1]];
    a[2] = lbl_1_data_178[2];
    b[2] = lbl_1_data_178[lbl_1_data_178[2]];
    a[3] = lbl_1_data_178[3];
    b[3] = lbl_1_data_178[lbl_1_data_178[3]];
    a[7] = lbl_1_data_178[7];
    b[7] = lbl_1_data_178[lbl_1_data_178[7]];
    a[8] = lbl_1_data_178[8];
    b[8] = lbl_1_data_178[lbl_1_data_178[8]];
}
