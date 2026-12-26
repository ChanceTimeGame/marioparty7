#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"

/*
 * m758: two players (one per group) stand on a square arena ringed by 4x4 border cells and
 * knock/pick up wandering critters. 25 critters (bss_4F8[0..24]) plus one boss (bss_4F8[25]) enter
 * from the edges along preset paths (bss_30), walk around, turn when they hit the edge or a wall.
 * Hitting a critter during an attack motion despawns it and gives the player 1 point (boss: 3).
 * MgSeq runs the 15 s timer; when it runs out, the finish mode scatters the critters and the
 * pre-win mode compares the two scores. Work structs are guesses from field use.
 */

extern double sin(double x);
extern double cos(double x);

typedef struct M758CamPreset_s {
    /* 0x00 */ Vec eye;
    /* 0x0C */ Vec target;
} M758CAMPRESET; /* size 0x18 */

/* Critter spawn path (bss_30[26]). */
typedef struct M758Slot_s {
    /* 0x00 */ s32 used;
    /* 0x04 */ Vec start;
    /* 0x10 */ Vec target;
    /* 0x1C */ Vec target2;
    /* 0x28 */ f32 rotY;
} M758SLOT; /* size 0x2C */

/* Critter work (bss_4F8[26]). */
typedef struct M758Critter_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 mot[4];
    /* 0x0A */ u8 unkA[0x10 - 0x0A];
    /* 0x10 */ s32 turnTime;
    /* 0x14 */ u8 unk14[0x18 - 0x14];
    /* 0x18 */ s32 mode;
    /* 0x1C */ MGACTOR *actor;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec target;
    /* 0x38 */ Vec target2;
    /* 0x44 */ s32 timer;
    /* 0x48 */ s32 turnCnt;
    /* 0x4C */ s32 active;
    /* 0x50 */ s32 state;
    /* 0x54 */ s32 kind; /* what touched it last: 1 player, 2 critter, -1 hit */
    /* 0x58 */ s32 dir;
    /* 0x5C */ s32 flashStep;
    /* 0x60 */ s32 hitFlag;
    /* 0x64 */ s32 flashTimer;
    /* 0x68 */ s32 group;
    /* 0x6C */ f32 rotY;
    /* 0x70 */ f32 anim;
    /* 0x74 */ f32 rotSpd;
    /* 0x78 */ s16 fxMdl;
    /* 0x7A */ s16 pad7A;
    /* 0x7C */ s32 slot;
    /* 0x80 */ s32 cellA;
    /* 0x84 */ s32 cellB;
    /* 0x88 */ s32 onField;
    /* 0x8C */ s32 dead;
} M758CRITTER; /* size 0x90 */

/* Per-player work (bss_1408[2]). */
typedef struct M758Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 charNo;
    /* 0x06 */ s16 mdl;
    /* 0x08 */ s16 mot[6];
    /* 0x14 */ s16 shifted;
    /* 0x16 */ s16 pad16;
    /* 0x18 */ s32 hit;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u8 unk24[0x58 - 0x24];
    /* 0x58 */ s32 padNo;
    /* 0x5C */ s32 unk5C;
    /* 0x60 */ s32 score;
    /* 0x64 */ s32 unk64;
} M758PLAYER; /* size 0x68 */

/* COM state, one per player (bss_1398[2]). */
typedef struct M758Com_s {
    /* 0x00 */ s32 dif;
    /* 0x04 */ s32 iscom;
    /* 0x08 */ s32 retarget;
    /* 0x0C */ s32 wait;
    /* 0x10 */ s32 target;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ u8 unk18[0x1C - 0x18];
    /* 0x1C */ s32 stkX;
    /* 0x20 */ s32 stkY;
    /* 0x24 */ s32 btnDown;
    /* 0x28 */ s32 btn;
    /* 0x2C */ u8 unk2C[0x30 - 0x2C];
    /* 0x30 */ f32 angle;
} M758COM; /* size 0x34 */

void fn_1_D8(s16 mode, s16 frame);
void fn_1_27C(s16 mode, s16 frame);
void fn_1_2B0(s16 mode, s16 frame);
void fn_1_2D0(s16 mode, s16 frame);
void fn_1_30C(s16 mode, s16 frame);
void fn_1_32C(s16 mode, s16 frame);
void fn_1_360(s16 mode, s16 frame);
void fn_1_380(s16 mode, s16 frame);
void fn_1_3A0(s16 mode, s16 frame);
void fn_1_3D8(void);
s32 fn_1_46C(void);
s32 fn_1_4F8(void);
void fn_1_A34(void);
void fn_1_BE8(void);
s32 fn_1_DA0(void);
void fn_1_16D0(void);
void fn_1_1724(void);
void fn_1_1728(void);
void fn_1_1900(void);
void fn_1_1934(s32 idx);
void fn_1_1CC8(void);
void fn_1_24DC(void);
int fn_1_272C(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
void fn_1_2B1C(void);
void fn_1_3D30(void);
void fn_1_45D0(M758CRITTER *c);
void fn_1_564C(M758CRITTER *c);
s32 fn_1_63AC(M758CRITTER *c);
void fn_1_653C(s32 slot, M758CRITTER *c);
void fn_1_6674(void);
int fn_1_70FC(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
void fn_1_7490(void);
void fn_1_74DC(void);
s32 fn_1_74FC(s16 *list);
void fn_1_7C80(void);
void fn_1_7C84(void);
void fn_1_7C88(s32 idx);
void fn_1_938C(M758COM *com, s32 stkX, s32 stkY, s32 btnDown, s32 btn);
s32 fn_1_93A0(s32 idx);
s32 fn_1_9540(s32 se, s16 model, s16 cam, s32 seNo);
s32 fn_1_9684(s32 se, s16 model, s16 cam, s32 seNo);
void fn_1_97C8(void);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 15, MGTIMER_POS_TOP, fn_1_D8, fn_1_27C, fn_1_2B0, fn_1_2D0, fn_1_30C, fn_1_32C, fn_1_360, fn_1_380, fn_1_3A0 };
/* Camera preset (eye, target). */
M758CAMPRESET lbl_1_data_28[1] = {
    { { 0.0f, 2711.135f, 3017.465f }, { 0.0f, 112.414f, -0.014f } },
};
u32 lbl_1_data_40[6] = { 0xB00000, 0xB00001, 0xB0001F, 0xAA0031, 0xB00017, 0xB00018 };
/* Particle parameters for the boss dust (raw words; layout is HU3D_PARMAN_PARAM). */
u32 lbl_1_data_58[20] = { 0x00190000, 0x3F800000, 0x42340000, 0x00000000, 0x00000000, 0xBCF5C28F, 0x00000000,
    0x40000000, 0x3F000000, 0x420C0000, 0x3F7D70A4, 0x0002FFFF, 0xFFFFFFFF, 0x40FF0000, 0x00000000, 0x0000FF80,
    0x8000FF40, 0x20000000, 0x00000000, 0x00000000 };
char lbl_1_data_144[] = "itemhook";

/* Bss, declared in reverse so it is emitted in address order. */
s16 lbl_1_bss_151C;
Vec lbl_1_bss_1510;
Vec lbl_1_bss_1504;
GXColor lbl_1_bss_1500;
s32 lbl_1_bss_14F4[3];
OMCAMERAVIEW lbl_1_bss_14D8;
M758PLAYER lbl_1_bss_1408[2];
s32 lbl_1_bss_1400[2];
M758COM lbl_1_bss_1398[2];
M758CRITTER lbl_1_bss_4F8[26];
s32 lbl_1_bss_4F4;
s32 lbl_1_bss_4F0;
s32 lbl_1_bss_4EC;
s32 lbl_1_bss_4E8;
s32 lbl_1_bss_4E4;
s16 lbl_1_bss_4E0;
s16 lbl_1_bss_4DE;
s16 lbl_1_bss_4DC;
s32 lbl_1_bss_4D8;
s32 lbl_1_bss_4D4;
s32 lbl_1_bss_4D0;
s32 lbl_1_bss_4CC;
s32 lbl_1_bss_4C8;
s32 lbl_1_bss_4C4;
f32 lbl_1_bss_4BC[2];
f32 lbl_1_bss_4B8;
s16 lbl_1_bss_4B4[2];
MGSCORE *lbl_1_bss_4AC[2];
s16 lbl_1_bss_4A8;
M758SLOT lbl_1_bss_30[26];
s16 lbl_1_bss_10[4][4];
s32 lbl_1_bss_C;
s32 lbl_1_bss_8;
HUPROCESS *lbl_1_bss_4;
s32 lbl_1_bss_0;

const GXColor lbl_1_rodata_60 = { 0xFF, 0xFF, 0xFF, 0x00 };
const Vec lbl_1_rodata_64 = { 0.8f, 0.8f, 0.8f };

void ObjectSetup(void)
{
    lbl_1_bss_4 = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_0);
}

/* Init: camera, shadow, build the scene. */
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
    fn_1_3D8();
    lbl_1_bss_0 = 0;
    MgSeqModeNext();
}

void fn_1_27C(s16 mode, s16 frame)
{
    if (fn_1_4F8()) {
        MgSeqModeNext();
    } else {
        MgSeqModeChangeOff();
    }
}

void fn_1_2B0(s16 mode, s16 frame)
{
    fn_1_A34();
}

void fn_1_2D0(s16 mode, s16 frame)
{
    if (fn_1_46C()) {
        lbl_1_bss_0 = 0;
        MgSeqModeNext();
    }
}

void fn_1_30C(s16 mode, s16 frame)
{
    fn_1_BE8();
}

void fn_1_32C(s16 mode, s16 frame)
{
    if (fn_1_DA0()) {
        MgSeqModeNext();
    } else {
        MgSeqModeChangeOff();
    }
}

void fn_1_360(s16 mode, s16 frame)
{
    fn_1_16D0();
}

void fn_1_380(s16 mode, s16 frame)
{
    fn_1_1724();
}

void fn_1_3A0(s16 mode, s16 frame)
{
    HuAudAllStop();
    Hu3DParManAllKill();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}

void fn_1_3D8(void)
{
    fn_1_1728();
    fn_1_1900();
    fn_1_7490();
    fn_1_1CC8();
    fn_1_2B1C();
    MgActorExec();
    lbl_1_bss_4D8 = 0;
    lbl_1_bss_4D4 = 0;
    lbl_1_bss_4CC = 0;
    lbl_1_bss_4C8 = 0;
    lbl_1_bss_4D0 = 0;
    lbl_1_bss_C = -1;
}

/* Main mode tick. Never reports "done"; the MgSeq timer ends the mode. */
s32 fn_1_46C(void)
{
    s32 done = 0;
    s32 i;

    for (i = 0; i < 2; i++) {
        MgPlayerAttrReset(lbl_1_bss_1408[i].mg, 1);
    }
    fn_1_24DC();
    fn_1_3D30();
    MgActorExec();
    lbl_1_bss_4D0 = lbl_1_bss_4D0 + 1;
    return done;
}

/* Fade-in mode: players pose, critters walk to their start spots. Returns 1 when all arrived. */
s32 fn_1_4F8(void)
{
    s32 done = 0;
    s32 arrived;
    s32 i;
    s32 j;
    s32 chase;
    s32 a;
    s32 b;

    lbl_1_bss_4D4 = lbl_1_bss_4D4 + 1;
    for (i = 0; i < 2; i++) {
        MgPlayerAttrSet(lbl_1_bss_1408[i].mg, 1);
        if (lbl_1_bss_4D4 == 0x8C) {
            CharMotionShiftSet(lbl_1_bss_1408[i].charNo, lbl_1_bss_1408[i].mot[5], 0.0f, 8.0f, 0);
        }
        if (lbl_1_bss_4D4 > 0x8C && Hu3DMotionEndCheck(lbl_1_bss_1408[i].mdl) && lbl_1_bss_1408[i].shifted == 0) {
            CharMotionShiftSet(lbl_1_bss_1408[i].charNo, lbl_1_bss_1408[i].mot[0], 0.0f, 8.0f, 0x40000001);
            lbl_1_bss_1408[i].shifted = 1;
        }
    }
    if (lbl_1_bss_4D4 == 100) {
        for (a = 0; a < 4; a++) {
            for (b = 0; b < 4; b++) {
                Hu3DModelAttrReset(lbl_1_bss_10[a][b], 0x40000002);
                Hu3DMotionTimeSet(lbl_1_bss_10[a][b], 0.0f);
            }
        }
        HuAudFXPlay(0x6AB);
    }
    if (lbl_1_bss_4D4 >= 120) {
        arrived = 0;
        for (i = 0; i < lbl_1_bss_4F4; i++) {
            chase = MgActorVecChaseAlways(lbl_1_bss_4F8[i].actor, &lbl_1_bss_4F8[i].target, 20.0f / 3.0f, 10.0f);
            if (chase) {
                if (lbl_1_bss_4F8[i].mode == 0) {
                    Hu3DMotionShiftSet(lbl_1_bss_4F8[i].mdl, lbl_1_bss_4F8[i].mot[3], (u32)frandmod(17), 8.0f,
                        0x40000001);
                    lbl_1_bss_4F8[i].mode = 1;
                    lbl_1_bss_4F8[i].rotSpd = ((u32)frandmod(2) != 0) ? 1 : -1;
                    if (lbl_1_bss_4F8[i].actor->pos.x >= 540.0f || lbl_1_bss_4F8[i].actor->pos.x <= -540.0f
                        || lbl_1_bss_4F8[i].actor->pos.z >= 540.0f || lbl_1_bss_4F8[i].actor->pos.z <= -540.0f) {
                        lbl_1_bss_4F8[i].rotSpd = 0.0f;
                    }
                } else {
                    lbl_1_bss_4F8[i].rotY += lbl_1_bss_4F8[i].rotSpd;
                    lbl_1_bss_4F8[i].actor->rotY = lbl_1_bss_4F8[i].rotY;
                }
                arrived++;
                lbl_1_bss_30[lbl_1_bss_4F8[i].slot].used = 0;
            }
        }
    }
    if (arrived == lbl_1_bss_4F4) { // MATCH HACK
        lbl_1_bss_4D4 = 0;
        done = 1;
    }
    MgActorExec();
    return done;
}

/* Start mode: critters spin in place, then everything is released. */
void fn_1_A34(void)
{
    s32 i;

    if (lbl_1_bss_4D4 <= 0x76) {
        for (i = 0; i < lbl_1_bss_4F4; i++) {
            lbl_1_bss_4F8[i].rotY += lbl_1_bss_4F8[i].rotSpd;
            lbl_1_bss_4F8[i].actor->rotY = lbl_1_bss_4F8[i].rotY;
            if (lbl_1_bss_4D4 == 0x76) {
                lbl_1_bss_4F8[i].rotSpd = 1.0f;
                lbl_1_bss_4F8[i].state = 5;
            }
        }
    }
    if (++lbl_1_bss_4D4 >= 0x77) {
        for (i = 0; i < 2; i++) {
            MgPlayerAttrReset(lbl_1_bss_1408[i].mg, 1);
        }
        Hu3DModelPosSet(lbl_1_bss_4E0, 0.0f, 0.0f, 0.0f);
    }
    MgActorExec();
    if (lbl_1_bss_C == -1) {
        lbl_1_bss_C = HuAudBGMPlay(0x3A);
    }
}

/* Finish mode: stop COM, start scattering the critters. */
void fn_1_BE8(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        MgPlayerAttrSet(lbl_1_bss_1408[i].mg, 1);
        MgPlayerAttrSet(lbl_1_bss_1408[i].mg, 2);
        lbl_1_bss_1398[i].iscom = 0;
        lbl_1_bss_1408[i].shifted = 0;
    }
    if (lbl_1_bss_4C8 == 0) {
        Hu3DModelPosSet(lbl_1_bss_4E0, 0.0f, 150.0f, 0.0f);
        Hu3DModelPosSet(lbl_1_bss_4DC, 0.0f, -500.0f, 0.0f);
    }
    lbl_1_bss_4C8 = 1;
    lbl_1_bss_4C4 = 0;
    lbl_1_bss_4B8 = 0.0f;
    lbl_1_bss_4D8 = 0;
    lbl_1_bss_4D4 = 0;
    if (lbl_1_bss_C != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_C, 1000);
        lbl_1_bss_C = -1;
    }
    fn_1_24DC();
    fn_1_3D30();
    MgActorExec();
}

/*
 * Pre-win mode, a small state machine on bss_4D4:
 * 0 wait for both players to land, work out which way they must turn to face the camera,
 * 1 turn them, 2 once the critters are gone (bss_4C8 == 2) compare scores and report the winner.
 * Returns 1 when the result has been reported.
 */
s32 fn_1_DA0(void)
{
    s32 ret = 0;
    f32 lim = 4.0f;
    s32 stopped = 0;
    s32 cnt;
    s32 i;
    MGPLAYER *mg;
    f32 rot[2];

    if (lbl_1_bss_4D4 == 0) {
        while (1) {
            cnt = 0;
            fn_1_24DC();
            fn_1_3D30();
            for (i = 0; i < 2; i++) {
                mg = lbl_1_bss_1408[i].mg;
                if ((lbl_1_bss_1408[i].mg->actor->colGroundAttr & 0x407F) != 0 && mg->mode == 0) {
                    cnt++;
                }
            }
            if (cnt == 2) {
                break;
            }
            MgActorExec();
            HuPrcVSleep();
        }
        for (i = 0; i < 2; i++) {
            if (lbl_1_bss_1408[i].mg->actor->rotY > 180.0f) {
                lbl_1_bss_1408[i].mg->actor->rotY -= 360.0f;
            } else if (lbl_1_bss_1408[i].mg->actor->rotY < -180.0f) {
                lbl_1_bss_1408[i].mg->actor->rotY += 360.0f;
            }
            rot[i] = lbl_1_bss_1408[i].mg->actor->rotY;
            if (rot[i] <= 3.0f && rot[i] >= -3.0f) {
                lbl_1_bss_4BC[i] = 0.0f;
            } else if (rot[i] > 3.0f && rot[i] <= 180.0f) {
                lbl_1_bss_4BC[i] = -lim;
            } else {
                lbl_1_bss_4BC[i] = lim;
            }
            if (lbl_1_bss_4BC[i] <= -lim || lbl_1_bss_4BC[i] >= lim) {
                CharMotionShiftSet(lbl_1_bss_1408[i].charNo, lbl_1_bss_1408[i].mot[1], 0.0f, 8.0f, 0);
                lbl_1_bss_1408[i].shifted = 1;
                lbl_1_bss_4D8 = lbl_1_bss_4D8 + 1;
            }
        }
        lbl_1_bss_4D4 = 1;
    } else if (lbl_1_bss_4D4 == 1) {
        if (lbl_1_bss_4D8 != 0) {
            for (i = 0; i < 2; i++) {
                MgPlayerAttrSet(lbl_1_bss_1408[i].mg, 1);
                lbl_1_bss_1408[i].mg->actor->rotY += lbl_1_bss_4BC[i];
                if (lbl_1_bss_4BC[i] <= -lim) {
                    if (lbl_1_bss_1408[i].mg->actor->rotY <= 0.0f) {
                        lbl_1_bss_1408[i].mg->actor->rotY = 0.0f;
                        if (lbl_1_bss_1408[i].shifted != 0) {
                            CharMotionShiftSet(lbl_1_bss_1408[i].charNo, lbl_1_bss_1408[i].mot[0], 0.0f, 8.0f, 0x40000001);
                            lbl_1_bss_1408[i].shifted = 0;
                        }
                    }
                } else if (lbl_1_bss_4BC[i] >= lim) {
                    if (lbl_1_bss_1408[i].mg->actor->rotY >= 0.0f) {
                        lbl_1_bss_1408[i].mg->actor->rotY = 0.0f;
                        if (lbl_1_bss_1408[i].shifted != 0) {
                            CharMotionShiftSet(lbl_1_bss_1408[i].charNo, lbl_1_bss_1408[i].mot[0], 0.0f, 8.0f, 0x40000001);
                            lbl_1_bss_1408[i].shifted = 0;
                        }
                    }
                }
            }
        }
        for (i = 0; i < 2; i++) {
            if (lbl_1_bss_1408[i].shifted == 0) {
                stopped++;
            }
        }
        if (stopped == 2) {
            lbl_1_bss_4D4 = 2;
        }
    } else if (lbl_1_bss_4C8 == 2) {
        lbl_1_bss_4D4 = 0;
        ret = 1;
        if (lbl_1_bss_1408[0].score > lbl_1_bss_1408[1].score) {
            s32 winner;

            CharMotionShiftSet(lbl_1_bss_1408[0].charNo, lbl_1_bss_1408[0].mot[2], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_1408[1].charNo, lbl_1_bss_1408[1].mot[3], 0.0f, 8.0f, 0);
            MgSeqWinSet(GwPlayerConf[lbl_1_bss_1400[0]].charNo, -1, -1, -1);
            winner = lbl_1_bss_1400[0];
            if (!_CheckFlag(0x10010)) {
                GwPlayer[winner].mgCoinBonus = 10;
            }
        } else if (lbl_1_bss_1408[1].score > lbl_1_bss_1408[0].score) {
            s32 winner;

            CharMotionShiftSet(lbl_1_bss_1408[1].charNo, lbl_1_bss_1408[1].mot[2], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_1408[0].charNo, lbl_1_bss_1408[0].mot[3], 0.0f, 8.0f, 0);
            MgSeqWinSet(GwPlayerConf[lbl_1_bss_1400[1]].charNo, -1, -1, -1);
            winner = lbl_1_bss_1400[1];
            if (!_CheckFlag(0x10010)) {
                GwPlayer[winner].mgCoinBonus = 10;
            }
        } else {
            CharMotionShiftSet(lbl_1_bss_1408[0].charNo, lbl_1_bss_1408[0].mot[3], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_1408[1].charNo, lbl_1_bss_1408[1].mot[3], 0.0f, 8.0f, 0);
            MgSeqWinSet(-1, -1, -1, -1);
        }
    }
    fn_1_24DC();
    fn_1_3D30();
    MgActorExec();
    return ret;
}

/* Winner mode: show the players again. */
void fn_1_16D0(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        Hu3DModelAttrReset(lbl_1_bss_1408[i].mdl, 1);
    }
}

void fn_1_1724(void)
{
}

/* Lights. */
void fn_1_1728(void)
{
    Hu3DAmbColorSet(lbl_1_rodata_64.x, lbl_1_rodata_64.y, lbl_1_rodata_64.z);
    lbl_1_bss_1510 = (Vec) { 0.0f, 3000.0f, 0.1f };
    lbl_1_bss_1504 = (Vec) { 0.0f, -1.0f, -0.1f };
    lbl_1_bss_1500.r = lbl_1_rodata_60.r;
    lbl_1_bss_1500.g = lbl_1_rodata_60.g;
    lbl_1_bss_1500.b = lbl_1_rodata_60.b;
    lbl_1_bss_1500.a = 0xFF;
    lbl_1_bss_151C = Hu3DGLightCreateV(&lbl_1_bss_1510, &lbl_1_bss_1504, &lbl_1_bss_1500);
    lbl_1_bss_14F4[0] = lbl_1_bss_1500.r;
    lbl_1_bss_14F4[1] = lbl_1_bss_1500.g;
    lbl_1_bss_14F4[2] = lbl_1_bss_1500.b;
    Hu3DGLightStaticSet(lbl_1_bss_151C, 1);
    Hu3DGLightInfinitytSet(lbl_1_bss_151C);
}

void fn_1_18FC(void)
{
}

void fn_1_1900(void)
{
    fn_1_1934(0);
    omCameraViewSet(&lbl_1_bss_14D8);
}

void fn_1_1930(void)
{
}

/* Fills the camera view from camera preset `idx` (eye/target pair). */
void fn_1_1934(s32 idx)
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
    lbl_1_bss_14D8.center = target;
    lbl_1_bss_14D8.rot = rot;
    lbl_1_bss_14D8.zoom = dist;
}

/* Creates both players (group 0 and 1 of the player config), their score boxes and numbers. */
void fn_1_1CC8(void)
{
    MGACTOR_PARAM param;
    f32 sx;
    f32 sy;
    f32 boxX;
    f32 boxY;
    f32 xPos;
    f32 zPos;
    f32 rotY;
    s32 i;
    s32 j;

    for (i = 0; i < 8; i++) {
        if (GwPlayerConf[i].grp == 0) {
            lbl_1_bss_1400[0] = i;
            break;
        }
    }
    for (i = 0; i < 8; i++) {
        if (GwPlayerConf[i].grp == 1) {
            lbl_1_bss_1400[1] = i;
            break;
        }
    }
    for (i = 0; i < 2; i++) {
        param.height = 150.0f;
        param.radius = 40.0f;
        param.param = i;
        param.type = 0;
        param.attr = 0;
        param.narrowHook = fn_1_272C;
        param.correctHookParam = 0;
        param.correctHook = NULL;
        lbl_1_bss_1408[i].charNo = GwPlayerConf[lbl_1_bss_1400[i]].charNo;
        lbl_1_bss_1408[i].padNo = GwPlayerConf[lbl_1_bss_1400[i]].padNo;
        lbl_1_bss_1398[i].dif = GwPlayerConf[lbl_1_bss_1400[i]].dif;
        lbl_1_bss_1398[i].iscom = GwPlayerConf[lbl_1_bss_1400[i]].iscom;
        lbl_1_bss_1398[i].retarget = 0;
        lbl_1_bss_1398[i].wait = 0;
        lbl_1_bss_1398[i].target = -1;
        lbl_1_bss_1398[i].unk14 = 0;
        lbl_1_bss_1408[i].mg = MgPlayerCreate(lbl_1_bss_1400[i], &param, 2, 1, 0x33, NULL);
        MgPlayerAttrSet(lbl_1_bss_1408[i].mg, 1);
        if (i == 0) {
            xPos = -540.0f;
        } else {
            xPos = 540.0f;
        }
        lbl_1_bss_1408[i].mg->actor->pos.x = xPos;
        if (i == 0) {
            zPos = -540.0f;
        } else {
            zPos = 540.0f;
        }
        lbl_1_bss_1408[i].mg->actor->pos.z = zPos;
        if (i == 0) {
            rotY = 0.0f;
        } else {
            rotY = 180.0f;
        }
        lbl_1_bss_1408[i].mg->actor->rotY = rotY;
        lbl_1_bss_1408[i].mdl = lbl_1_bss_1408[i].mg->actor->mdlId;
        Hu3DModelCameraSet(lbl_1_bss_1408[i].mdl, 1);
        Hu3DModelShadowSet(lbl_1_bss_1408[i].mdl);
        Hu3DModelLayerSet(lbl_1_bss_1408[i].mdl, 1);
        CharEffectLayerSet(5);
        for (j = 0; j < 6; j++) {
            lbl_1_bss_1408[i].mot[j] = CharMotionCreate(lbl_1_bss_1408[i].charNo, lbl_1_data_40[j]);
        }
        CharMotionSet(lbl_1_bss_1408[i].charNo, lbl_1_bss_1408[i].mot[4]);
        CharMotionDataClose(lbl_1_bss_1408[i].charNo);
        Hu3DModelAttrSet(lbl_1_bss_1408[i].mdl, 0x40000001);
        lbl_1_bss_1408[i].shifted = 0;
        lbl_1_bss_1408[i].hit = 0;
        lbl_1_bss_1408[i].unk1C = 0;
        lbl_1_bss_1408[i].unk20 = 0;
        lbl_1_bss_1408[i].score = 0;
        lbl_1_bss_1408[i].unk64 = 0;
        MgPlayerVibrateCreate(lbl_1_bss_1408[i].mg);
        sx = 96.0f;
        sy = 48.0f;
        boxX = (i == 0) ? 16.0f + sx / 2.0f : 560.0f - sx / 2.0f;
        boxY = 40.0f + sy / 2.0f - 4.0f;
        lbl_1_bss_4B4[i] = MgScoreBoxCreateChar((s16)sx, (s16)sy, lbl_1_bss_1408[i].charNo);
        MgScoreBoxPosSet(lbl_1_bss_4B4[i], boxX, boxY);
        MgScoreBoxDispSet(lbl_1_bss_4B4[i], 0);
        if (i == 0) {
            MgScoreBoxColorSet(lbl_1_bss_4B4[i], 250, 0, 30);
        } else {
            MgScoreBoxColorSet(lbl_1_bss_4B4[i], 0, 50, 250);
        }
        lbl_1_bss_4AC[i] = MgScoreCreate(0xBA001A, -1, 1);
        MgScoreDigitNumSet(lbl_1_bss_4AC[i], 2);
        MgScorePosSet(lbl_1_bss_4AC[i], 4.0f + boxX, boxY);
        MgScoreValueIntSet(lbl_1_bss_4AC[i], lbl_1_bss_1408[i].score);
        MgScoreDispOff(lbl_1_bss_4AC[i]);
    }
}

/* Per-tick player housekeeping: COM, score display, keep the players inside the arena. */
void fn_1_24DC(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_1398[i].iscom) {
            fn_1_7C88(i);
        }
        if (lbl_1_bss_4D0 == 0) {
            MgScoreBoxDispSet(lbl_1_bss_4B4[i], 1);
            MgScoreDispOn(lbl_1_bss_4AC[i]);
        }
        MgScoreValueIntSet(lbl_1_bss_4AC[i], lbl_1_bss_1408[i].score);
        if (lbl_1_bss_1408[i].mg->actor->pos.x > 540.0f) {
            lbl_1_bss_1408[i].mg->actor->pos.x = 540.0f;
        } else if (lbl_1_bss_1408[i].mg->actor->pos.x < -540.0f) {
            lbl_1_bss_1408[i].mg->actor->pos.x = -540.0f;
        }
        if (lbl_1_bss_1408[i].mg->actor->pos.z > 540.0f) {
            lbl_1_bss_1408[i].mg->actor->pos.z = 540.0f;
        } else if (lbl_1_bss_1408[i].mg->actor->pos.z < -540.0f) {
            lbl_1_bss_1408[i].mg->actor->pos.z = -540.0f;
        }
        lbl_1_bss_1408[i].hit = 0;
    }
}

/* Player narrow-phase hook: a critter bumping the player gets it knocked back. */
int fn_1_272C(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    MGPLAYER *mg;
    Mtx m;
    Vec dir;
    f32 t;
    f32 vel;
    f32 mag;

    mg = lbl_1_bss_1408[a->paramB].mg;
    if (b->type == 5) {
        lbl_1_bss_1408[a->paramB].hit = 1;
    }
    if (mg->mode == 5) {
        return 1;
    }
    if (b->colResult == 1) {
        return 1;
    }
    if (b->type == 5) {
        dir = *(Vec *)&a->normPos;
        if (mg->actor->velY > 0.0f || !MgPlayerModeAttrCheck(mg, 0x10)) {
            return 1;
        }
        dir.y = 0.0f;
        if (mg->actor->gravity) {
            t = 1.0f + 8.0f * (15000.0f / mg->actor->gravity);
            vel = mg->actor->gravity + mg->actor->gravity * ((-1.0f + sqrtf(t)) / 2.0f);
        } else {
            vel = 0.0f;
        }
        mg->actor->velY = vel;
        mg->actor->rotY += (f32)(u32)frandmod(90) - 45.0f;
        if (!MgPlayerModeAttrCheck(mg, 0xC)) {
            mag = PSVECMag(&dir) / 2.0f;
        } else {
            mag = PSVECMag(&mg->actor->forceB);
        }
        if (mag < 4.0f) {
            mag = 4.0f;
        }
        mg->actor->forceB.x = mg->actor->forceB.y = 0.0f;
        mg->actor->forceB.z = mag;
        PSMTXRotRad(m, 'Y', 0.017453292f * mg->actor->rotY);
        PSMTXMultVec(m, &mg->actor->forceB, &mg->actor->forceB);
        MgPlayerAttrSet(mg, 0x300);
        MgPlayerModeAttrSet(mg, 0xC);
        MgPlayerColAttrSet(mg, 2);
    }
    return 1;
}

/* Builds the scene objects: 26 spawn paths, 26 critters, boss shadow and boss particles. */
void fn_1_2B1C(void)
{
    MGACTOR_PARAM param;
    s32 i;
    s32 j;
    s32 range;
    s32 data;

    lbl_1_bss_4F4 = 25;
    lbl_1_bss_4F0 = lbl_1_bss_4EC = 0;
    lbl_1_bss_4E8 = lbl_1_bss_4E4 = 0;
    for (i = 0; i < 26; i++) {
        if (i < 6) {
            lbl_1_bss_30[i].start.x = 130.0f * (i - 3);
            lbl_1_bss_30[i].start.x += 50.0f + (u32)frandmod(30);
            lbl_1_bss_30[i].start.z = -800.0f - (u32)frandmod(100);
            lbl_1_bss_30[i].target.x = lbl_1_bss_30[i].start.x;
            lbl_1_bss_30[i].target2.x = lbl_1_bss_30[i].start.x;
            if (i == 0 || i == 5) {
                range = 150;
            } else if (i == 1 || i == 4) {
                range = 300;
            } else {
                range = 450;
            }
            lbl_1_bss_30[i].target.z = -630.0f + (u32)frandmod(range);
            lbl_1_bss_30[i].target2.z = -630.0f;
            lbl_1_bss_30[i].rotY = 0.0f;
        } else if (i < 12) {
            lbl_1_bss_30[i].start.x = 130.0f * (i - 9);
            lbl_1_bss_30[i].start.x += 50.0f + (u32)frandmod(30);
            lbl_1_bss_30[i].start.z = 800.0f + (u32)frandmod(100);
            lbl_1_bss_30[i].target.x = lbl_1_bss_30[i].start.x;
            lbl_1_bss_30[i].target2.x = lbl_1_bss_30[i].start.x;
            if (i == 6 || i == 11) {
                range = 150;
            } else if (i == 7 || i == 10) {
                range = 300;
            } else {
                range = 450;
            }
            lbl_1_bss_30[i].target.z = 630.0f - (u32)frandmod(range);
            lbl_1_bss_30[i].target2.z = 630.0f;
            lbl_1_bss_30[i].rotY = 180.0f;
        } else if (i < 18) {
            lbl_1_bss_30[i].start.x = -800.0f - (u32)frandmod(100);
            lbl_1_bss_30[i].start.z = 130.0f * (i - 15);
            lbl_1_bss_30[i].start.z += 50.0f + (u32)frandmod(30);
            if (i == 12 || i == 17) {
                range = 150;
            } else if (i == 13 || i == 16) {
                range = 300;
            } else {
                range = 450;
            }
            lbl_1_bss_30[i].target.x = -630.0f + (u32)frandmod(range);
            lbl_1_bss_30[i].target2.x = -630.0f;
            lbl_1_bss_30[i].target.z = lbl_1_bss_30[i].start.z;
            lbl_1_bss_30[i].target2.z = lbl_1_bss_30[i].start.z;
            lbl_1_bss_30[i].rotY = 90.0f;
        } else if (i < 24) {
            lbl_1_bss_30[i].start.x = 800.0f + (u32)frandmod(100);
            lbl_1_bss_30[i].start.z = 130.0f * (i - 21);
            lbl_1_bss_30[i].start.z += 50.0f + (u32)frandmod(30);
            if (i == 18 || i == 23) {
                range = 150;
            } else if (i == 19 || i == 22) {
                range = 300;
            } else {
                range = 450;
            }
            lbl_1_bss_30[i].target.x = 630.0f - (u32)frandmod(range);
            lbl_1_bss_30[i].target2.x = 630.0f;
            lbl_1_bss_30[i].target.z = lbl_1_bss_30[i].start.z;
            lbl_1_bss_30[i].target2.z = lbl_1_bss_30[i].start.z;
            lbl_1_bss_30[i].rotY = -90.0f;
        } else if (i == 24) {
            lbl_1_bss_30[i].start.x = 800.0f;
            lbl_1_bss_30[i].start.z = -800.0f;
            lbl_1_bss_30[i].target.x = 630.0f;
            lbl_1_bss_30[i].target.z = -630.0f;
            lbl_1_bss_30[i].target2.x = 630.0f;
            lbl_1_bss_30[i].target2.z = -630.0f;
            lbl_1_bss_30[i].rotY = -45.0f;
        } else if (i == 25) {
            lbl_1_bss_30[i].start.x = -800.0f;
            lbl_1_bss_30[i].start.z = 800.0f;
            lbl_1_bss_30[i].target.x = -630.0f;
            lbl_1_bss_30[i].target.z = 630.0f;
            lbl_1_bss_30[i].target2.x = -630.0f;
            lbl_1_bss_30[i].target2.z = 630.0f;
            lbl_1_bss_30[i].rotY = 135.0f;
        }
        lbl_1_bss_30[i].used = 0;
    }
    for (i = 0; i < 26; i++) {
        if (i < 25) {
            data = 0x88000E;
        } else {
            data = 0x880013;
        }
        lbl_1_bss_4F8[i].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(data, 0x10000000, 2));
        Hu3DModelCameraSet(lbl_1_bss_4F8[i].mdl, 1);
        if (i < 25) {
            for (j = 0; j < 4; j++) {
                lbl_1_bss_4F8[i].mot[j] = Hu3DJointMotion(lbl_1_bss_4F8[i].mdl,
                    HuDataSelHeapReadNum(0x88000F + j, 0x10000000, 2));
            }
            Hu3DMotionSet(lbl_1_bss_4F8[i].mdl, lbl_1_bss_4F8[i].mot[2]);
            Hu3DModelShadowSet(lbl_1_bss_4F8[i].mdl);
        } else {
            for (j = 0; j < 4; j++) {
                lbl_1_bss_4F8[i].mot[j] = Hu3DJointMotion(lbl_1_bss_4F8[i].mdl,
                    HuDataSelHeapReadNum(0x880014 + j, 0x10000000, 2));
            }
            Hu3DMotionSet(lbl_1_bss_4F8[i].mdl, lbl_1_bss_4F8[i].mot[2]);
            Hu3DModelAttrSet(lbl_1_bss_4F8[i].mdl, 1);
        }
        Hu3DModelAttrSet(lbl_1_bss_4F8[i].mdl, 0x40000001);
        param.height = 70.0f;
        param.radius = 50.0f;
        param.param = i;
        param.type = 5;
        param.attr = 0;
        param.narrowHook = fn_1_70FC;
        param.correctHookParam = 0;
        param.correctHook = NULL;
        lbl_1_bss_4F8[i].actor = MgActorCreate(&param, lbl_1_bss_4F8[i].mdl);
        lbl_1_bss_4F8[i].actor->gravity = 150.0f;
        fn_1_653C(fn_1_63AC(&lbl_1_bss_4F8[i]), &lbl_1_bss_4F8[i]);
        lbl_1_bss_4F8[i].pos.y = 50.0f;
        lbl_1_bss_4F8[i].target.y = 0.0f;
        MgActorPosSetRaw(lbl_1_bss_4F8[i].actor, &lbl_1_bss_4F8[i].pos);
        MgActorRotYSet(lbl_1_bss_4F8[i].actor, lbl_1_bss_4F8[i].rotY);
        lbl_1_bss_4F8[i].turnTime = 0;
        lbl_1_bss_4F8[i].mode = 0;
        lbl_1_bss_4F8[i].timer = 0;
        lbl_1_bss_4F8[i].active = 0;
        lbl_1_bss_4F8[i].state = 0;
        lbl_1_bss_4F8[i].kind = 0;
        lbl_1_bss_4F8[i].dir = 0;
        lbl_1_bss_4F8[i].flashStep = 0;
        lbl_1_bss_4F8[i].hitFlag = 0;
        lbl_1_bss_4F8[i].group = -1;
        lbl_1_bss_4F8[i].onField = 0;
        lbl_1_bss_4F8[i].dead = 0;
        lbl_1_bss_4F8[i].fxMdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x880018, 0x10000000, 2));
        Hu3DModelCameraSet(lbl_1_bss_4F8[i].fxMdl, 1);
        Hu3DModelAttrSet(lbl_1_bss_4F8[i].fxMdl, 1);
        Hu3DModelAttrSet(lbl_1_bss_4F8[i].fxMdl, 0x40000002);
        Hu3DModelLayerSet(lbl_1_bss_4F8[i].fxMdl, 5);
    }
    lbl_1_bss_4F8[25].timer = 0x1A4 + frandmod(0xB5);
    lbl_1_bss_4F8[25].active = -1;
    lbl_1_bss_4F8[25].state = -1;
    lbl_1_bss_4DE = Hu3DModelCreate(HuDataSelHeapReadNum(0x88000E, 0x10000000, 2));
    Hu3DModelCameraSet(lbl_1_bss_4DE, 1);
    Hu3DModelPosSet(lbl_1_bss_4DE, lbl_1_bss_4F8[25].actor->pos.x, lbl_1_bss_4F8[25].actor->pos.y - 300.0f,
        lbl_1_bss_4F8[25].actor->pos.z);
    Hu3DModelRotSet(lbl_1_bss_4DE, 0.0f, lbl_1_bss_4F8[25].actor->rotY, 0.0f);
    Hu3DModelShadowSet(lbl_1_bss_4DE);
    Hu3DParManInit();
    lbl_1_bss_4A8 = Hu3DParManCreate(HuSprAnimRead(HuDataSelHeapReadNum(0x2B0001, 0x10000000, 2)), 100,
        (HU3D_PARMAN_PARAM *)lbl_1_data_58);
    Hu3DParManAttrSet(lbl_1_bss_4A8, 0x65);
    Hu3DParticleBlendModeSet(Hu3DParManModelIDGet(lbl_1_bss_4A8), 1);
    Hu3DParManRotSet(lbl_1_bss_4A8, 90.0f, 0.0f, 0.0f);
    Hu3DParManPosSet(lbl_1_bss_4A8, lbl_1_bss_4F8[25].actor->pos.x, 20.0f + lbl_1_bss_4F8[25].actor->pos.y,
        lbl_1_bss_4F8[25].actor->pos.z);
    Hu3DModelCameraSet(Hu3DParManModelIDGet(lbl_1_bss_4A8), 1);
    Hu3DModelLayerSet(Hu3DParManModelIDGet(lbl_1_bss_4A8), 7);
}

/* Critter tick. */
void fn_1_3D30(void)
{
    s32 waiting = 0;
    s32 offscreen;
    s32 i;

    if (lbl_1_bss_4C8 != 0) {
        offscreen = 0;
        if (++lbl_1_bss_4C4 >= 0x1A4) {
            lbl_1_bss_4C8 = 2;
        }
        fn_1_6674();
        for (i = 0; i < 26; i++) {
            lbl_1_bss_4F8[i].onField = 0;
            if (lbl_1_bss_4F8[i].actor->pos.x < -750.0f || lbl_1_bss_4F8[i].actor->pos.x > 750.0f
                || lbl_1_bss_4F8[i].actor->pos.z < -750.0f || lbl_1_bss_4F8[i].actor->pos.z > 750.0f) {
                Hu3DModelAttrSet(lbl_1_bss_4F8[i].mdl, 0x40000002);
                Hu3DModelAttrSet(lbl_1_bss_4F8[i].mdl, 1);
                MgPlayerDespawnSet(lbl_1_bss_4F8[i].actor);
                offscreen++;
            } else if (lbl_1_bss_4C8 == 2) {
                if (i < 25) {
                    Hu3DMotionShiftSet(lbl_1_bss_4F8[i].mdl, lbl_1_bss_4F8[i].mot[3], 0.0f, 8.0f, 0x40000001);
                } else {
                    Hu3DMotionShiftSet(lbl_1_bss_4F8[i].mdl, lbl_1_bss_4F8[i].mot[3], 0.0f, 8.0f, 0x40000001);
                }
                MgPlayerDespawnSet(lbl_1_bss_4F8[i].actor);
            }
        }
        if (offscreen == 26) {
            lbl_1_bss_4C8 = 2;
        }
        lbl_1_bss_4B8 += 0.01f;
        if (lbl_1_bss_4B8 > 5.0f) {
            lbl_1_bss_4B8 = 5.0f;
        }
    }
    if (lbl_1_bss_4C8 != 2) {
        for (i = 0; i < lbl_1_bss_4F4; i++) {
            if (lbl_1_bss_4E4 == lbl_1_bss_4F8[i].group && lbl_1_bss_4F8[i].active < 0) {
                waiting++;
            }
        }
        for (i = 0; i < lbl_1_bss_4F4; i++) {
            if (i < 25) {
                if (waiting == 5 && lbl_1_bss_4E4 == lbl_1_bss_4F8[i].group && lbl_1_bss_4F8[i].active < 0) {
                    s32 j;
                    s32 k;
                    s32 row[2];
                    s32 col[2];

                    lbl_1_bss_4F8[i].active = 0;
                    for (j = 0; j < 4; j++) {
                        for (k = 0; k < 4; k++) {
                            row[0] = (lbl_1_bss_4F8[i].cellA & 0xF0) >> 4;
                            col[0] = lbl_1_bss_4F8[i].cellA & 0xF;
                            row[1] = (lbl_1_bss_4F8[i].cellB & 0xF0) >> 4;
                            col[1] = lbl_1_bss_4F8[i].cellB & 0xF;
                            if ((row[0] == j && col[0] == k) || (row[1] == j && col[1] == k)) {
                                Hu3DModelAttrReset(lbl_1_bss_10[j][k], 0x40000002);
                                Hu3DMotionTimeSet(lbl_1_bss_10[j][k], 0.0f);
                                lbl_1_bss_8 = fn_1_9540(0x6AA, lbl_1_bss_10[j][k], 1, -1);
                                fn_1_9684(-1, lbl_1_bss_10[j][k], 1, lbl_1_bss_8);
                            }
                        }
                    }
                }
                fn_1_45D0(&lbl_1_bss_4F8[i]);
            } else {
                fn_1_564C(&lbl_1_bss_4F8[i]);
            }
            if (lbl_1_bss_4F8[i].actor->pos.x < 540.0f && lbl_1_bss_4F8[i].actor->pos.x > -540.0f
                && lbl_1_bss_4F8[i].actor->pos.z < 540.0f && lbl_1_bss_4F8[i].actor->pos.z > -540.0f) {
                lbl_1_bss_4F8[i].onField = 1;
            }
        }
        if (lbl_1_bss_4F8[25].state == -1 && lbl_1_bss_4F8[25].timer == lbl_1_bss_4D0) {
            s32 j;
            s32 k;
            s32 row[2];
            s32 col[2];

            lbl_1_bss_4F8[25].active = 0;
            lbl_1_bss_4F8[i].timer = 0;
            lbl_1_bss_4F4 = lbl_1_bss_4F4 + 1;
            for (j = 0; j < 4; j++) {
                for (k = 0; k < 4; k++) {
                    row[0] = (lbl_1_bss_4F8[25].cellA & 0xF0) >> 4;
                    col[0] = lbl_1_bss_4F8[25].cellA & 0xF;
                    row[1] = (lbl_1_bss_4F8[25].cellB & 0xF0) >> 4;
                    col[1] = lbl_1_bss_4F8[25].cellB & 0xF;
                    if ((row[0] == j && col[0] == k) || (row[1] == j && col[1] == k)) {
                        Hu3DModelAttrReset(lbl_1_bss_10[j][k], 0x40000002);
                        Hu3DMotionTimeSet(lbl_1_bss_10[j][k], 0.0f);
                        lbl_1_bss_8 = fn_1_9540(0x6AA, lbl_1_bss_10[j][k], 1, -1);
                        fn_1_9684(-1, lbl_1_bss_10[j][k], 1, lbl_1_bss_8);
                    }
                }
            }
            Hu3DModelAttrReset(lbl_1_bss_4F8[25].mdl, 1);
            Hu3DParManAttrReset(lbl_1_bss_4A8, 1);
        }
    }
}

/* Critter AI (bss_4F8[0..24]). State bss .state: -1 spawn drop, 0 idle, 1 look around, 2 walk,
 * 3 turn, 10/11 despawn. */
void fn_1_45D0(M758CRITTER *c)
{
    s32 clamped = 0;
    s32 r;

    if (c->active < 0) {
        return;
    }
    if (c->kind == -1) {
        c->state = 10;
    }
    if (c->timer == 0 && c->state != -1 && c->state < 10) {
        if (c->state == 5) {
            r = 2;
        } else {
            r = frandmod(3);
            if (lbl_1_bss_4C8 != 0) {
                r = 2;
            }
        }
        if (r == 0) {
            if (c->state != 0) {
                c->state = 0;
            } else {
                c->state = ((u32)frandmod(2) != 0) ? 1 : 2;
            }
        } else if (r == 1) {
            if (c->state != 1) {
                c->state = 1;
            } else {
                c->state = ((u32)frandmod(2) != 0) ? 0 : 2;
            }
        } else {
            if (c->state != 2) {
                c->state = 2;
            } else {
                c->state = ((u32)frandmod(2) != 0) ? 0 : 1;
            }
            if (lbl_1_bss_4C8 != 0) {
                c->state = 2;
            }
        }
    }
    switch (c->state) {
        case -1:
            MgActorColAttrSet(c->actor, 2);
            c->actor->velY = 0.0f;
            c->actor->pos.y = 100.0f;
            if (++c->timer >= 20) {
                if (MgActorVecChaseAlways(c->actor, &c->target2, 10.0f, 10.0f)) {
                    c->state = 0;
                    c->timer = 0;
                    c->onField = 0;
                    c->dead = 0;
                    MgActorColAttrReset(c->actor, 2);
                    if (++lbl_1_bss_4E8 == 5) {
                        lbl_1_bss_4E4 = lbl_1_bss_4E4 + 1;
                        lbl_1_bss_4E8 = 0;
                    }
                    lbl_1_bss_30[c->slot].used = 0;
                }
            }
            break;
        case 0:
            if (c->timer == 0) {
                Hu3DMotionShiftSet(c->mdl, c->mot[0], 0.0f, 8.0f, 0x40000001);
                c->timer = 45;
            } else {
                c->timer = c->timer - 1;
            }
            break;
        case 1:
            if (c->timer == 0) {
                Hu3DMotionShiftSet(c->mdl, c->mot[3], 0.0f, 8.0f, 0x40000001);
                c->timer = 60 + frandmod(121);
                c->rotSpd = ((u32)frandmod(2) != 0) ? 1 : -1;
            } else {
                c->rotY = c->rotY + c->rotSpd;
                c->actor->rotY = c->rotY;
                c->timer = c->timer - 1;
                if (c->timer == 0) {
                    c->rotSpd = 1.0f;
                }
            }
            break;
        case 2:
            if (c->timer == 0) {
                c->mode = frandmod(2);
                if (c->mode != 0) {
                    Hu3DMotionShiftSet(c->mdl, c->mot[1], 0.0f, 8.0f, 0x40000001);
                    c->anim = 2.0f;
                } else {
                    Hu3DMotionShiftSet(c->mdl, c->mot[2], 0.0f, 8.0f, 0x40000001);
                    c->anim = 4.0f;
                }
                if (c->rotSpd == 0.0f) {
                    c->dir = ((u32)frandmod(2) != 0) ? 1 : -1;
                    c->state = 3;
                    c->turnCnt = 10;
                    c->rotSpd = 30.0f + (u32)frandmod(150);
                    c->rotSpd = c->rotSpd / c->turnCnt;
                }
                c->timer = 120 + frandmod(181);
                c->turnTime = 0;
                if ((u32)frandmod(2) != 0) {
                    c->turnTime = 30 + frandmod(c->timer - 60);
                }
                if (lbl_1_bss_4C8 != 0) {
                    Hu3DMotionShiftSet(c->mdl, c->mot[2], 0.0f, 8.0f, 0x40000001);
                    c->timer = 0x34BC0;
                    c->turnTime = 0;
                    c->state = 2;
                    c->rotSpd = 0.0f;
                }
            } else {
                c->timer = c->timer - 1;
                if (c->onField != 0) {
                    if (c->actor->pos.x > 540.0f) {
                        c->actor->pos.x = 540.0f;
                        clamped = 1;
                    }
                    if (c->actor->pos.x < -540.0f) {
                        c->actor->pos.x = -540.0f;
                        clamped = 1;
                    }
                    if (c->actor->pos.z > 540.0f) {
                        c->actor->pos.z = 540.0f;
                        clamped = 1;
                    }
                    if (c->actor->pos.z < -540.0f) {
                        c->actor->pos.z = -540.0f;
                        clamped = 1;
                    }
                }
                if ((c->actor->colGroundAttr & 0xBF80) || c->kind != 0 || clamped) {
                    if (c->rotY >= -45.0f && c->rotY < 45.0f) {
                        if (c->rotY < 0.0f) {
                            c->dir = -1;
                        } else {
                            c->dir = 1;
                        }
                    } else if (c->rotY >= 45.0f && c->rotY < 135.0f) {
                        if (c->rotY < 90.0f) {
                            c->dir = -1;
                        } else {
                            c->dir = 1;
                        }
                    } else if (c->rotY < -45.0f && c->rotY >= -135.0f) {
                        if (c->rotY < -90.0f) {
                            c->dir = -1;
                        } else {
                            c->dir = 1;
                        }
                    } else {
                        if (c->rotY > 0.0f) {
                            c->dir = -1;
                        } else {
                            c->dir = 1;
                        }
                    }
                    c->state = 3;
                    c->turnCnt = (c->kind == 2) ? 40 : 20;
                    if (lbl_1_bss_4C8 != 0) {
                        c->turnCnt = 8;
                    }
                    c->rotSpd = 90.0f + (u32)frandmod(90);
                    c->rotSpd = c->rotSpd / c->turnCnt;
                } else {
                    c->dir = 0;
                }
                if (c->turnTime > 0 && c->timer == c->turnTime) {
                    if (c->mode != 0) {
                        Hu3DMotionShiftSet(c->mdl, c->mot[2], 0.0f, 8.0f, 0x40000001);
                        c->anim = 4.0f;
                    } else {
                        Hu3DMotionShiftSet(c->mdl, c->mot[1], 0.0f, 8.0f, 0x40000001);
                        c->anim = 2.0f;
                    }
                    c->turnTime = -1;
                }
            }
            break;
        case 3:
            if (c->dir < 0) {
                c->rotY = c->rotY - c->rotSpd;
                if (c->rotY < -180.0f) {
                    c->rotY += 360.0f;
                }
            } else {
                c->rotY = c->rotY + c->rotSpd;
                if (c->rotY > 180.0f) {
                    c->rotY -= 360.0f;
                }
            }
            if (--c->turnCnt == 0) {
                c->state = 2;
                c->rotSpd = 0.0f;
                if (c->kind == 2) {
                    c->timer = 0;
                }
            }
            c->actor->rotY = c->rotY;
            break;
        case 10:
            Hu3DModelAttrSet(c->mdl, 0x40000002);
            Hu3DModelAttrReset(c->mdl, 1);
            c->flashTimer = 0;
            c->flashStep = 0;
            c->timer = 45;
            c->state = c->state + 1;
            break;
        case 11:
            Hu3DModelAttrSet(c->mdl, 0x40000002);
            c->timer = c->timer - 1;
            if (c->timer == 2) {
                Vec fx;

                Hu3DModelAttrReset(c->fxMdl, 1);
                Hu3DModelAttrReset(c->fxMdl, 0x40000002);
                Hu3DMotionTimeSet(c->fxMdl, 0.0f);
                fx = *(Vec *)&c->actor->pos;
                fx.y -= 30.0f;
                fx.z += 30.0f;
                Hu3DModelPosSetV(c->fxMdl, &fx);
            } else if (c->timer == 0) {
                fn_1_653C(fn_1_63AC(c), c);
                MgPlayerSpawnSet(c->actor, &c->pos);
                Hu3DModelScaleSet(c->mdl, 1.0f, 1.0f, 1.0f);
                Hu3DModelAttrReset(c->mdl, 0x40000002);
                Hu3DModelAttrSet(c->mdl, 1);
            } else if (c->timer == -15) {
                Hu3DMotionSet(c->mdl, c->mot[2]);
                Hu3DModelAttrReset(c->mdl, 1);
                c->timer = 0;
                c->active = -1;
                c->state = -1;
                c->group = lbl_1_bss_4EC;
                if (++lbl_1_bss_4F0 == 5) {
                    lbl_1_bss_4EC = lbl_1_bss_4EC + 1;
                    lbl_1_bss_4F0 = 0;
                }
            }
            break;
    }
    if (c->state < 10) {
        switch (c->flashStep) {
            case 0:
                if (c->hitFlag == -2) {
                    Hu3DMotionShiftSet(c->mdl, c->mot[1], 0.0f, 8.0f, 0x40000001);
                    c->flashTimer = 8;
                    c->hitFlag = 0;
                    c->flashStep = c->flashStep + 1;
                }
                break;
            case 1:
                if (c->flashTimer % 2 == 0) {
                    Hu3DModelAttrSet(c->mdl, 1);
                } else {
                    Hu3DModelAttrReset(c->mdl, 1);
                }
                Hu3DModelScaleSet(c->mdl, 1.0f, 0.5f + 0.0625f * c->flashTimer, 1.0f);
                if (--c->flashTimer < 0) {
                    c->flashTimer = 90;
                    c->flashStep = c->flashStep + 1;
                }
                break;
            case 2:
                if (c->flashTimer % 2 == 0) {
                    Hu3DModelAttrSet(c->mdl, 1);
                } else {
                    Hu3DModelAttrReset(c->mdl, 1);
                }
                if (--c->flashTimer == 0) {
                    c->flashTimer = 8;
                    c->flashStep = c->flashStep + 1;
                }
                break;
            case 3:
                if (c->flashTimer % 2 == 0) {
                    Hu3DModelAttrSet(c->mdl, 1);
                } else {
                    Hu3DModelAttrReset(c->mdl, 1);
                }
                Hu3DModelScaleSet(c->mdl, 1.0f, 1.0f - 0.0625f * c->flashTimer, 1.0f);
                if (--c->flashTimer < 0) {
                    Hu3DModelAttrReset(c->mdl, 1);
                    c->flashTimer = 0;
                    c->hitFlag = 0;
                    c->flashStep = 0;
                    if (c->mode != 0) {
                        Hu3DMotionShiftSet(c->mdl, c->mot[1], 0.0f, 8.0f, 0x40000001);
                        c->anim = 2.0f;
                    } else {
                        Hu3DMotionShiftSet(c->mdl, c->mot[2], 0.0f, 8.0f, 0x40000001);
                        c->anim = 4.0f;
                    }
                }
                break;
        }
        if (c->flashStep > 0) {
            c->anim = 1.0f;
        }
    }
    if (c->state == 2) {
        c->actor->rotY = c->rotY;
        c->actor->push.x = c->actor->push.y = 0.0f;
        if (lbl_1_bss_4C8 != 0) {
            c->anim = 10.0f + lbl_1_bss_4B8;
        }
        c->actor->push.z = c->anim;
    }
    c->kind = 0;
}

/* Boss AI (bss_4F8[25]); same shape as fn_1_45D0 with fewer states, and it drags its shadow and dust. */
void fn_1_564C(M758CRITTER *c)
{
    s32 clamped = 0;
    s32 r;

    if (c->active < 0) {
        return;
    }
    if (c->kind == -1) {
        c->state = 10;
    }
    switch (c->state) {
        case -1:
            MgActorColAttrSet(c->actor, 2);
            c->actor->velY = 0.0f;
            c->actor->pos.y = 100.0f;
            if (++c->timer >= 20) {
                if (c->timer == 20) {
                    lbl_1_bss_8 = fn_1_9540(0x6AD, c->mdl, 1, -1);
                    fn_1_9684(-1, c->mdl, 1, lbl_1_bss_8);
                }
                if (MgActorVecChaseAlways(c->actor, &c->target2, 10.0f, 10.0f)) {
                    c->state = 0;
                    c->timer = 0;
                    c->onField = 0;
                    c->dead = 0;
                    MgActorColAttrReset(c->actor, 2);
                    lbl_1_bss_30[c->slot].used = 0;
                    c->rotSpd = 1.0f;
                }
            }
            break;
        case 0:
            if (c->timer == 0) {
                Hu3DMotionShiftSet(c->mdl, c->mot[2], 0.0f, 8.0f, 0x40000001);
                c->anim = 4.0f;
                if (c->rotSpd == 0.0f) {
                    c->dir = ((u32)frandmod(2) != 0) ? 1 : -1;
                    c->state = 1;
                    c->turnCnt = (c->kind == 2) ? 40 : 20;
                    if (lbl_1_bss_4C8 != 0) {
                        c->turnCnt = 8;
                    }
                    c->rotSpd = 30.0f + (u32)frandmod(150);
                    c->rotSpd = c->rotSpd / c->turnCnt;
                }
                c->timer = 120 + frandmod(181);
                if (lbl_1_bss_4C8 != 0) {
                    c->timer = 0x34BC0;
                    c->state = 0;
                    c->rotSpd = 0.0f;
                }
            } else {
                c->timer = c->timer - 1;
                if (c->onField != 0) {
                    if (c->actor->pos.x > 540.0f) {
                        c->actor->pos.x = 540.0f;
                        clamped = 1;
                    }
                    if (c->actor->pos.x < -540.0f) {
                        c->actor->pos.x = -540.0f;
                        clamped = 1;
                    }
                    if (c->actor->pos.z > 540.0f) {
                        c->actor->pos.z = 540.0f;
                        clamped = 1;
                    }
                    if (c->actor->pos.z < -540.0f) {
                        c->actor->pos.z = -540.0f;
                        clamped = 1;
                    }
                }
                if ((c->actor->colGroundAttr & 0xBF80) || c->kind != 0 || clamped) {
                    if (c->rotY >= -45.0f && c->rotY < 45.0f) {
                        if (c->rotY < 0.0f) {
                            c->dir = -1;
                        } else {
                            c->dir = 1;
                        }
                    } else if (c->rotY >= 45.0f && c->rotY < 135.0f) {
                        if (c->rotY < 90.0f) {
                            c->dir = -1;
                        } else {
                            c->dir = 1;
                        }
                    } else if (c->rotY < -45.0f && c->rotY >= -135.0f) {
                        if (c->rotY < -90.0f) {
                            c->dir = -1;
                        } else {
                            c->dir = 1;
                        }
                    } else {
                        if (c->rotY > 0.0f) {
                            c->dir = -1;
                        } else {
                            c->dir = 1;
                        }
                    }
                    c->state = 1;
                    c->turnCnt = 10;
                    c->rotSpd = 90.0f + (u32)frandmod(90);
                    c->rotSpd = c->rotSpd / c->turnCnt;
                } else {
                    c->dir = 0;
                }
            }
            break;
        case 1:
            if (c->dir < 0) {
                c->rotY = c->rotY - c->rotSpd;
                if (c->rotY < -180.0f) {
                    c->rotY += 360.0f;
                }
            } else {
                c->rotY = c->rotY + c->rotSpd;
                if (c->rotY > 180.0f) {
                    c->rotY -= 360.0f;
                }
            }
            if (--c->turnCnt == 0) {
                c->state = 0;
                c->rotSpd = 0.0f;
                if (c->kind == 2) {
                    c->timer = 0;
                }
            }
            c->actor->rotY = c->rotY;
            break;
        case 10:
            Hu3DModelAttrSet(c->mdl, 0x40000002);
            Hu3DModelAttrReset(c->mdl, 1);
            c->flashTimer = 0;
            c->flashStep = 0;
            c->timer = 45;
            c->state = c->state + 1;
            break;
        case 11:
            Hu3DModelAttrSet(c->mdl, 0x40000002);
            c->timer = c->timer - 1;
            if (c->timer == 2) {
                Vec fx;

                Hu3DModelAttrReset(c->fxMdl, 1);
                Hu3DModelAttrReset(c->fxMdl, 0x40000002);
                Hu3DMotionTimeSet(c->fxMdl, 0.0f);
                fx = *(Vec *)&c->actor->pos;
                fx.y -= 30.0f;
                fx.z += 30.0f;
                Hu3DModelPosSetV(c->fxMdl, &fx);
            } else if (c->timer == 0) {
                fn_1_63AC(c);
                MgPlayerSpawnSet(c->actor, &c->pos);
                Hu3DModelScaleSet(c->mdl, 1.0f, 1.0f, 1.0f);
                Hu3DModelAttrReset(c->mdl, 0x40000002);
                Hu3DModelAttrSet(c->mdl, 1);
            } else if (c->timer == -15) {
                Hu3DMotionSet(c->mdl, c->mot[2]);
                Hu3DModelAttrReset(c->mdl, 1);
                c->timer = 0;
                c->active = -1;
                c->state = -1;
            }
            break;
    }
    if (c->state < 10) {
        switch (c->flashStep) {
            case 0:
                if (c->hitFlag == -2) {
                    Hu3DMotionShiftSet(c->mdl, c->mot[1], 0.0f, 8.0f, 0x40000001);
                    c->flashTimer = 8;
                    c->hitFlag = 0;
                    c->flashStep = c->flashStep + 1;
                }
                break;
            case 1:
                if (c->flashTimer % 2 == 0) {
                    Hu3DModelAttrSet(c->mdl, 1);
                } else {
                    Hu3DModelAttrReset(c->mdl, 1);
                }
                Hu3DModelScaleSet(c->mdl, 1.0f, 0.5f + 0.0625f * c->flashTimer, 1.0f);
                if (--c->flashTimer < 0) {
                    c->flashTimer = 90;
                    c->flashStep = c->flashStep + 1;
                }
                break;
            case 2:
                if (c->flashTimer % 2 == 0) {
                    Hu3DModelAttrSet(c->mdl, 1);
                } else {
                    Hu3DModelAttrReset(c->mdl, 1);
                }
                if (--c->flashTimer == 0) {
                    c->flashTimer = 8;
                    c->flashStep = c->flashStep + 1;
                }
                break;
            case 3:
                if (c->flashTimer % 2 == 0) {
                    Hu3DModelAttrSet(c->mdl, 1);
                } else {
                    Hu3DModelAttrReset(c->mdl, 1);
                }
                Hu3DModelScaleSet(c->mdl, 1.0f, 1.0f - 0.0625f * c->flashTimer, 1.0f);
                if (--c->flashTimer < 0) {
                    Hu3DMotionShiftSet(c->mdl, c->mot[2], 0.0f, 8.0f, 0x40000001);
                    Hu3DModelAttrReset(c->mdl, 1);
                    c->flashTimer = 0;
                    c->hitFlag = 0;
                    c->flashStep = 0;
                    c->anim = 4.0f;
                }
                break;
        }
        if (c->flashStep > 0) {
            c->anim = 2.0f;
        }
    }
    if (c->state == 0) {
        if (c->timer % 5 == 0) {
            r = frandmod(3);
            if (r == 1) {
                c->rotY = c->rotY + (u32)frandmod(30);
            } else if (r == 2) {
                c->rotY = c->rotY - (u32)frandmod(30);
            }
        }
        c->actor->rotY = c->rotY;
        c->actor->push.x = c->actor->push.y = 0.0f;
        if (lbl_1_bss_4C8 != 0) {
            c->anim = 10.0f + lbl_1_bss_4B8;
        }
        c->actor->push.z = c->anim;
    }
    c->kind = 0;
    Hu3DModelPosSet(lbl_1_bss_4DE, c->actor->pos.x, c->actor->pos.y - 300.0f, c->actor->pos.z);
    Hu3DModelRotSet(lbl_1_bss_4DE, 0.0f, c->actor->rotY, 0.0f);
    Hu3DParManPosSet(lbl_1_bss_4A8, c->actor->pos.x, 20.0f + c->actor->pos.y, c->actor->pos.z);
}

/* Picks a free spawn path at random and copies it into the critter. Returns the path index. */
s32 fn_1_63AC(M758CRITTER *c)
{
    s32 free[26];
    s32 n = 0;
    s32 i;
    s32 pick;

    for (i = 0; i < 26; i++) {
        if (lbl_1_bss_30[i].used == 0) {
            free[n] = i;
            n++;
        }
    }
    pick = frandmod(n);
    c->pos = lbl_1_bss_30[free[pick]].start;
    c->target = lbl_1_bss_30[free[pick]].target;
    c->target2 = lbl_1_bss_30[free[pick]].target2;
    c->rotY = lbl_1_bss_30[free[pick]].rotY;
    lbl_1_bss_30[free[pick]].used = 1;
    c->slot = free[pick];
    return free[pick];
}

/* Which two border cells (row << 4 | col) a critter coming in along path `slot` sets off. */
void fn_1_653C(s32 slot, M758CRITTER *c)
{
    switch (slot) {
        case 0:
        case 1:
            c->cellA = 0x00;
            c->cellB = 0x01;
            break;
        case 2:
        case 3:
            c->cellA = 0x01;
            c->cellB = 0x02;
            break;
        case 4:
        case 5:
            c->cellA = 0x02;
            c->cellB = 0x03;
            break;
        case 6:
        case 7:
            c->cellA = 0x23;
            c->cellB = 0x22;
            break;
        case 8:
        case 9:
            c->cellA = 0x23;
            c->cellB = 0x21;
            break;
        case 10:
        case 11:
            c->cellA = 0x21;
            c->cellB = 0x20;
            break;
        case 12:
        case 13:
            c->cellA = 0x13;
            c->cellB = 0x12;
            break;
        case 14:
        case 15:
            c->cellA = 0x13;
            c->cellB = 0x11;
            break;
        case 16:
        case 17:
            c->cellA = 0x11;
            c->cellB = 0x10;
            break;
        case 18:
        case 19:
            c->cellA = 0x30;
            c->cellB = 0x31;
            break;
        case 20:
        case 21:
            c->cellA = 0x31;
            c->cellB = 0x32;
            break;
        case 22:
        case 23:
            c->cellA = 0x32;
            c->cellB = 0x33;
            break;
        case 24:
            c->cellA = 0x03;
            c->cellB = 0x30;
            break;
        case 25:
            c->cellA = 0x10;
            c->cellB = 0x23;
            break;
    }
}

/* Plays the border cells' bump animation (and a panned sound) when a critter walks over them. */
void fn_1_6674(void)
{
    Vec pos;
    s32 row;
    s32 col;
    s32 i;

    for (i = 0; i < 26; i++) {
        pos = *(Vec *)&lbl_1_bss_4F8[i].actor->pos;
        row = col = -1;
        if (pos.z < -640.0f && pos.z > -660.0f) {
            if (pos.x >= -650.0f && pos.x < -325.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[0][0])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[0][0], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[0][0], 0.0f);
                    row = 0;
                    col = 0;
                }
            } else if (pos.x >= -325.0f && pos.x < 0.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[0][1])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[0][1], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[0][1], 0.0f);
                    row = 0;
                    col = 1;
                }
            } else if (pos.x >= 0.0f && pos.x < 325.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[0][2])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[0][2], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[0][2], 0.0f);
                    row = 0;
                    col = 2;
                }
            } else if (pos.x >= 325.0f && pos.x <= 650.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[0][3])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[0][3], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[0][3], 0.0f);
                    row = 0;
                    col = 3;
                }
            }
        } else if (pos.z > 640.0f && pos.z < 660.0f) {
            if (pos.x >= -650.0f && pos.x < -325.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[2][3])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[2][3], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[2][3], 0.0f);
                    row = 2;
                    col = 3;
                }
            } else if (pos.x >= -325.0f && pos.x < 0.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[2][2])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[2][2], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[2][2], 0.0f);
                    row = 2;
                    col = 2;
                }
            } else if (pos.x >= 0.0f && pos.x < 325.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[2][1])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[2][1], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[2][1], 0.0f);
                    row = 2;
                    col = 1;
                }
            } else if (pos.x >= 325.0f && pos.x <= 650.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[2][0])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[2][0], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[2][0], 0.0f);
                    row = 2;
                    col = 0;
                }
            }
        }
        if (pos.x < -640.0f && pos.x > -660.0f) {
            if (pos.z >= -650.0f && pos.z < -325.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[1][3])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[1][3], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[1][3], 0.0f);
                    row = 1;
                    col = 3;
                }
            } else if (pos.z >= -325.0f && pos.z < 0.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[1][2])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[1][2], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[1][2], 0.0f);
                    row = 1;
                    col = 2;
                }
            } else if (pos.z >= 0.0f && pos.z < 325.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[1][1])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[1][1], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[1][1], 0.0f);
                    row = 1;
                    col = 1;
                }
            } else if (pos.z >= 325.0f && pos.z <= 650.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[1][0])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[1][0], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[1][0], 0.0f);
                    row = 1;
                    col = 0;
                }
            }
        } else if (pos.x > 640.0f && pos.x < 660.0f) {
            if (pos.z >= -650.0f && pos.z < -325.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[3][0])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[3][0], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[3][0], 0.0f);
                    row = 3;
                    col = 0;
                }
            } else if (pos.z >= -325.0f && pos.z < 0.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[3][1])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[3][1], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[3][1], 0.0f);
                    row = 3;
                    col = 1;
                }
            } else if (pos.z >= 0.0f && pos.z < 325.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[3][2])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[3][2], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[3][2], 0.0f);
                    row = 3;
                    col = 2;
                }
            } else if (pos.z >= 325.0f && pos.z <= 650.0f) {
                if (Hu3DMotionEndCheck(lbl_1_bss_10[3][3])) {
                    Hu3DModelAttrReset(lbl_1_bss_10[3][3], 0x40000002);
                    Hu3DMotionTimeSet(lbl_1_bss_10[3][3], 0.0f);
                    row = 3;
                    col = 3;
                }
            }
        }
        if (row >= 0 && col >= 0) {
            lbl_1_bss_8 = fn_1_9540(0x6AA, lbl_1_bss_10[row][col], 1, -1);
            fn_1_9684(-1, lbl_1_bss_10[row][col], 1, lbl_1_bss_8);
        }
    }
}

/* Critter narrow-phase hook: blends the contact normal into the critter, scores a hit by a player. */
int fn_1_70FC(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    Vec sum;
    s32 kind;
    s16 motId;
    s32 se;

    PSVECAdd(&a->normPos, &b->normPos, &sum);
    PSVECScale(&sum, &sum, 0.3f);
    sum.y = a->normPos.y;
    a->normPos = sum;
    if (b->type != 0) {
        kind = 1;
    } else {
        kind = 2;
    }
    lbl_1_bss_4F8[a->paramB].kind = kind;
    if (b->type == 0) {
        if (lbl_1_bss_1408[b->paramB].mg->mode == 5) {
            motId = (b->paramB == 0) ? 30 : 53;
            if (Hu3DMotionIDGet(lbl_1_bss_1408[b->paramB].mdl) == motId
                && Hu3DMotionTimeGet(lbl_1_bss_1408[b->paramB].mdl) >= 12.0f
                && lbl_1_bss_1408[b->paramB].mg->actor->pos.y > 10.0f) {
                if (lbl_1_bss_4F8[a->paramB].dead == 0) {
                    se = (a->paramB == 25) ? 0x6AE : 0x6AC;
                    lbl_1_bss_8 = fn_1_9540(se, lbl_1_bss_4F8[a->paramB].mdl, 1, -1);
                    fn_1_9684(-1, lbl_1_bss_4F8[a->paramB].mdl, 1, lbl_1_bss_8);
                }
                lbl_1_bss_4F8[a->paramB].kind = -1;
                lbl_1_bss_4F8[a->paramB].dead = 1;
                Hu3DModelScaleSet(lbl_1_bss_4F8[a->paramB].mdl, 1.0f, 0.1f, 1.0f);
                Hu3DModelAttrSet(lbl_1_bss_4F8[a->paramB].mdl, 0x40000002);
                MgPlayerDespawnSet(lbl_1_bss_4F8[a->paramB].actor);
                lbl_1_bss_1408[b->paramB].score += (a->paramB < 25) ? 1 : 3;
            }
        } else if (lbl_1_bss_1408[b->paramB].mg->mode == 1 || lbl_1_bss_1408[b->paramB].mg->mode == 2) {
            if (a->colResult == 1) {
                lbl_1_bss_4F8[a->paramB].hitFlag = -2;
            }
        }
    }
    return 1;
}

void fn_1_7490(void)
{
    s16 models[16];
    s32 n = 0;

    n += fn_1_74FC(&models[n]);
    MgActorColMapInit(models, n, n + 30);
}

void fn_1_74DC(void)
{
    fn_1_7C80();
}

/* Creates the arena models: border cells, walls, floor decorations. Returns how many are collidable. */
s32 fn_1_74FC(s16 *list)
{
    s32 count = 0;
    s32 i;
    s32 j;
    s16 mdl;
    s16 hook;
    f32 speed;
    Vec cellPos[4][4] = {
        { { -555.0f, 0.0f, -730.0f }, { -185.0f, 0.0f, -730.0f }, { 185.0f, 0.0f, -730.0f }, { 555.0f, 0.0f, -730.0f } },
        { { -740.0f, 0.0f, 645.0f }, { -740.0f, 0.0f, 255.0f }, { -740.0f, 0.0f, -155.0f }, { -740.0f, 0.0f, -545.0f } },
        { { 555.0f, 0.0f, 830.0f }, { 185.0f, 0.0f, 830.0f }, { -185.0f, 0.0f, 830.0f }, { -555.0f, 0.0f, 830.0f } },
        { { 740.0f, 0.0f, -545.0f }, { 740.0f, 0.0f, -155.0f }, { 740.0f, 0.0f, 255.0f }, { 740.0f, 0.0f, 645.0f } },
    };
    for (i = 0; i < 4; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x880000 + i, 0x10000000, 2));
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelLayerSet(mdl, 4);
        if (i == 1) {
            Hu3DModelShadowMapSet(mdl);
        }
        if (i >= 2) {
            Hu3DModelAttrSet(mdl, 0x40000001);
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (j == 0) {
                lbl_1_bss_10[i][j] = Hu3DModelCreate(HuDataSelHeapReadNum(0x880005, 0x10000000, 2));
            } else if (j == 1) {
                lbl_1_bss_10[i][j] = Hu3DModelCreate(HuDataSelHeapReadNum(0x880004, 0x10000000, 2));
                if (i == 1 || i == 3) {
                    Hu3DModelScaleSet(lbl_1_bss_10[i][j], 1.1081f, 1.0f, 1.0f);
                }
            } else if (j == 2) {
                lbl_1_bss_10[i][j] = Hu3DModelCreate(HuDataSelHeapReadNum(0x880004, 0x10000000, 2));
                if (i == 1 || i == 3) {
                    Hu3DModelScaleSet(lbl_1_bss_10[i][j], 1.1081f, 1.0f, 1.0f);
                }
            } else if (j == 3) {
                lbl_1_bss_10[i][j] = Hu3DModelCreate(HuDataSelHeapReadNum(0x880006, 0x10000000, 2));
            }
            Hu3DModelPosSetV(lbl_1_bss_10[i][j], &cellPos[i][j]);
            Hu3DModelRotSet(lbl_1_bss_10[i][j], 0.0f, 90.0f * i, 0.0f);
            Hu3DModelCameraSet(lbl_1_bss_10[i][j], 1);
            Hu3DModelLayerSet(lbl_1_bss_10[i][j], 3);
            Hu3DModelAttrSet(lbl_1_bss_10[i][j], 0x40000002);
        }
    }
    for (i = 0; i < 3; i++) {
        if (i < 2) {
            mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x880007 + i, 0x10000000, 2));
            Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
            if (i != 0) {
                lbl_1_bss_4DC = mdl;
            }
        } else {
            mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x880009, 0x10000000, 2));
            Hu3DModelPosSet(mdl, 0.0f, 150.0f, 0.0f);
            lbl_1_bss_4E0 = mdl;
        }
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelAttrSet(mdl, 1);
        *list = mdl;
        list++;
        count++;
    }
    for (i = 0; i < 2; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x88000A, 0x10000000, 2));
        Hu3DModelCameraSet(mdl, 1);
        if (i == 0) {
            Hu3DModelPosSet(mdl, -733.379f, 0.0f, -663.62f);
        } else {
            Hu3DModelPosSet(mdl, -636.62f, 0.0f, -733.379f);
        }
        Hu3DMotionTimeSet(mdl, (u32)frandmod(180));
        speed = 1.0f + (u32)frandmod(2);
        Hu3DMotionSpeedSet(mdl, speed);
        Hu3DModelRotSet(mdl, 0.0f, 45.0f, 0.0f);
        Hu3DModelLayerSet(mdl, 4);
        Hu3DModelAttrSet(mdl, 0x40000001);
        hook = Hu3DModelCreate(HuDataSelHeapReadNum(0x88000B, 0x10000000, 2));
        Hu3DModelHookSet(mdl, lbl_1_data_144, hook);
        Hu3DMotionSpeedSet(hook, speed);
        Hu3DModelAttrSet(hook, 0x40000001);
    }
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x88000D, 0x10000000, 2));
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelPosSet(mdl, 700.0f, 300.0f, -680.0f);
    Hu3DModelScaleSet(mdl, 1.5f, 1.5f, 1.5f);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x88000C, 0x10000000, 2));
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelPosSet(mdl, 730.0f, 300.0f, -540.0f);
    Hu3DModelScaleSet(mdl, 1.3f, 1.3f, 1.3f);
    return count;
}

void fn_1_7C80(void)
{
}

void fn_1_7C84(void)
{
}

/* Upward speed that makes an actor with this gravity reach `height`. */
#define M758_JUMP_VEL(actor, height)                                                                \
    ((actor)->gravity                                                                               \
            ? (actor)->gravity + (actor)->gravity * ((-1.0f + sqrtf(1.0f + 8.0f * ((height) / (actor)->gravity))) / 2.0f) \
            : 0.0f)

/* COM controller for player `idx`: chases the nearest critter on the field and attacks when close. */
void fn_1_7C88(s32 idx)
{
    Vec tPos;
    Vec pPos;
    Vec d;
    f32 stk;
    f32 dist;

    fn_1_938C(&lbl_1_bss_1398[idx], 0, 0, 0, 0);
    if (MgPlayerModeAttrCheck(lbl_1_bss_1408[idx].mg, 2)) {
        return;
    }
    if (lbl_1_bss_1408[idx].mg->mode == 0 && lbl_1_bss_1398[idx].wait > 0) {
        lbl_1_bss_1398[idx].wait--;
        return;
    }
    if (lbl_1_bss_1408[idx].mg->actor->colGroundAttr & 0x407F) {
        if (lbl_1_bss_1408[idx].mg->mode != 5) {
            if (lbl_1_bss_1398[idx].retarget == 0) {
                lbl_1_bss_1398[idx].target = fn_1_93A0(idx);
                lbl_1_bss_1398[idx].retarget = 15;
            } else {
                lbl_1_bss_1398[idx].retarget--;
            }
        }
        pPos = *(Vec *)&lbl_1_bss_1408[idx].mg->actor->pos;
        tPos = *(Vec *)&lbl_1_bss_4F8[lbl_1_bss_1398[idx].target].actor->pos;
        pPos.y = tPos.y = 0.0f;
        PSVECSubtract(&tPos, &pPos, &d);
        lbl_1_bss_1398[idx].angle = 180.0 * (atan2(d.x, d.z) / M_PI);
        if (lbl_1_bss_1408[idx].mg->mode != 5 && !MgPlayerModeAttrCheck(lbl_1_bss_1408[idx].mg, 1)) {
            dist = PSVECMag(&d);
            if (lbl_1_bss_1398[idx].dif == 3) {
                stk = 56.0f;
                fn_1_938C(&lbl_1_bss_1398[idx], (s32)(stk * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                    (s32)(stk * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0, 0);
                if (dist < 100.0f) {
                    MGPLAYER *mg3 = lbl_1_bss_1408[idx].mg;

                    MgActorVelYSet(mg3->actor, M758_JUMP_VEL(mg3->actor, 18000.0f));
                }
            } else if (lbl_1_bss_1398[idx].dif == 2) {
                stk = 46.0f;
                fn_1_938C(&lbl_1_bss_1398[idx], (s32)(stk * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                    (s32)(stk * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0, 0);
                if (dist < 110.0f) {
                    MGPLAYER *mg2 = lbl_1_bss_1408[idx].mg;

                    MgActorVelYSet(mg2->actor, M758_JUMP_VEL(mg2->actor, 20000.0f));
                }
            } else if (lbl_1_bss_1398[idx].dif == 1) {
                stk = 46.0f;
                fn_1_938C(&lbl_1_bss_1398[idx], (s32)(stk * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                    (s32)(stk * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0, 0);
                if (dist < 110.0f) {
                    MGPLAYER *mg1 = lbl_1_bss_1408[idx].mg;

                    MgActorVelYSet(mg1->actor, M758_JUMP_VEL(mg1->actor, 20000.0f));
                }
            } else {
                stk = 41.0f;
                fn_1_938C(&lbl_1_bss_1398[idx], (s32)(stk * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                    (s32)(stk * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0, 0);
                if (dist < 130.0f) {
                    MGPLAYER *mg0 = lbl_1_bss_1408[idx].mg;

                    MgActorVelYSet(mg0->actor, M758_JUMP_VEL(mg0->actor, 22000.0f));
                }
            }
        }
        if (lbl_1_bss_1408[idx].mg->actor->colGroundAttr & 0xBF80) {
            lbl_1_bss_1398[idx].retarget = 0;
        }
    } else if (!MgPlayerModeAttrCheck(lbl_1_bss_1408[idx].mg, 0xC)) {
        if (lbl_1_bss_1398[idx].dif == 3) {
            if (lbl_1_bss_1408[idx].mg->actor->pos.y > 80.0f) {
                fn_1_938C(&lbl_1_bss_1398[idx], (s32)(56.0 * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                    (s32)(56.0 * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0, 0);
                if (lbl_1_bss_1408[idx].mg->actor->pos.y > 120.0f) {
                    fn_1_938C(&lbl_1_bss_1398[idx], (s32)(56.0 * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                        (s32)(56.0 * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0x100, 0);
                    lbl_1_bss_1398[idx].retarget = 0;
                    lbl_1_bss_1398[idx].wait = 0;
                }
            }
        } else if (lbl_1_bss_1398[idx].dif == 2) {
            if (lbl_1_bss_1408[idx].mg->actor->pos.y > 85.0f) {
                fn_1_938C(&lbl_1_bss_1398[idx], (s32)(56.0 * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                    (s32)(56.0 * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0, 0);
                if (lbl_1_bss_1408[idx].mg->actor->pos.y > 120.0f) {
                    fn_1_938C(&lbl_1_bss_1398[idx], (s32)(56.0 * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                        (s32)(56.0 * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0x100, 0);
                    lbl_1_bss_1398[idx].retarget = 0;
                    lbl_1_bss_1398[idx].wait = 0;
                }
            }
        } else if (lbl_1_bss_1398[idx].dif == 1) {
            if (lbl_1_bss_1408[idx].mg->actor->pos.y > 90.0f) {
                fn_1_938C(&lbl_1_bss_1398[idx], (s32)(56.0 * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                    (s32)(56.0 * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0, 0);
                if (lbl_1_bss_1408[idx].mg->actor->pos.y > 120.0f) {
                    fn_1_938C(&lbl_1_bss_1398[idx], (s32)(56.0 * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                        (s32)(56.0 * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0x100, 0);
                    lbl_1_bss_1398[idx].retarget = 0;
                    lbl_1_bss_1398[idx].wait = 15;
                }
            }
        } else {
            if (lbl_1_bss_1408[idx].mg->actor->pos.y > 150.0f) {
                fn_1_938C(&lbl_1_bss_1398[idx], (s32)(56.0 * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                    (s32)(56.0 * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0, 0);
                if (lbl_1_bss_1408[idx].mg->actor->pos.y > 170.0f) {
                    fn_1_938C(&lbl_1_bss_1398[idx], (s32)(56.0 * sin(M_PI * lbl_1_bss_1398[idx].angle / 180.0)),
                        (s32)(56.0 * -cos(M_PI * lbl_1_bss_1398[idx].angle / 180.0)), 0x100, 0);
                    lbl_1_bss_1398[idx].retarget = 0;
                    lbl_1_bss_1398[idx].wait = 30;
                }
            }
        }
    }
    MgPlayerPadSet(lbl_1_bss_1408[idx].mg, lbl_1_bss_1398[idx].stkX, lbl_1_bss_1398[idx].stkY,
        lbl_1_bss_1398[idx].btnDown, lbl_1_bss_1398[idx].btn);
}

/* Sets the COM's pad state. */
void fn_1_938C(M758COM *com, s32 stkX, s32 stkY, s32 btnDown, s32 btn)
{
    com->stkX = stkX;
    com->stkY = stkY;
    com->btnDown = btnDown;
    com->btn = btn;
}

/* Nearest critter (on the field, not dead) to the player. Returns its index. */
s32 fn_1_93A0(s32 idx)
{
    s32 i;
    s32 pick;
    s32 found;
    f32 best;
    f32 dist;
    Vec cPos;
    Vec pPos;
    Vec d;

    pick = 0;
    pPos = *(Vec *)&lbl_1_bss_1408[idx].mg->actor->pos;
    pPos.y = 0.0f;
    found = 0;
    for (i = 0; i < lbl_1_bss_4F4; i++) {
        if (lbl_1_bss_4F8[i].active >= 0 && lbl_1_bss_4F8[i].dead != 1 && lbl_1_bss_4F8[i].onField != 0) {
            cPos = *(Vec *)&lbl_1_bss_4F8[i].actor->pos;
            cPos.y = 0.0f;
            PSVECSubtract(&cPos, &pPos, &d);
            dist = PSVECMag(&d);
            if (found == 0) {
                best = dist;
                pick = i;
                found = 1;
            } else if (dist < best) {
                best = dist;
                pick = i;
                found++;
            }
        }
    }
    return pick;
}

/* Plays a sound (or reuses `seNo` when `se` is -1) panned by the on-screen x of the model. */
s32 fn_1_9540(s32 se, s16 model, s16 cam, s32 seNo)
{
    s16 pan;
    s32 lo = 0x30;
    s32 id;
    s32 hi = 0x50;
    f32 scale = 576.0f / (hi - lo);
    Vec pos;
    Vec out;
    f32 ox;

    pos = *(Vec *)&Hu3DData[model].pos;
    Hu3D3Dto2D(&pos, cam, &out);
    ox = out.x;
    pan = lo + (s32)(ox / scale);
    if (pan < lo) {
        pan = lo;
    }
    if (pan > hi) {
        pan = hi;
    }
    if (se == -1) {
        id = seNo;
    } else {
        id = HuAudFXPlay(se);
    }
    HuAudFXPanning(id, pan);
    return id;
}

/* Same as fn_1_9540 but sets the volume from the on-screen y. */
s32 fn_1_9684(s32 se, s16 model, s16 cam, s32 seNo)
{
    s16 vol;
    s32 lo = 0x68;
    s32 id;
    s32 hi = 0x7F;
    f32 scale = 480.0f / (hi - lo);
    Vec pos;
    Vec out;
    f32 oy;

    pos = *(Vec *)&Hu3DData[model].pos;
    Hu3D3Dto2D(&pos, cam, &out);
    oy = out.y;
    vol = lo + (s32)(oy / scale);
    if (vol < lo) {
        vol = lo;
    }
    if (vol > hi) {
        vol = hi;
    }
    if (se == -1) {
        id = seNo;
    } else {
        id = HuAudFXPlay(se);
    }
    HuAudFXVolSet(id, vol);
    return id;
}

void fn_1_97C8(void)
{
    HuPrcVSleep();
}
