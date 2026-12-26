#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"

/*
 * m710: 30 second minigame. Four characters run around a stage (stick = move, A = swing) while ten collectable
 * items pop up at fixed spots. A character that is close enough to a popped item when it is ready gets it and
 * scores one point (max 99). A flock of 185 birds flies along hermite paths, sometimes diving at a character,
 * and an airship crosses the sky. Most items wins; ties share the win.
 * Names are guesses from field use.
 */

#pragma optimization_level 4

#define FLT_MIN 1.17549435e-38f
#define M710_MOTATTR_LOOP 0x40000001
#define M710_ITEM_NUM 10
#define M710_FLIGHT_NUM 185

/* Per-character work (OMOBJ.data of bss_E0[i]). */
typedef struct M710Player_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s32 charNo;
    /* 0x08 */ s32 grp;
    /* 0x0C */ s32 padNo;
    /* 0x10 */ s16 mdl;
    /* 0x12 */ s16 mot[9];
    /* 0x24 */ s16 curMot;
    /* 0x28 */ Vec pos;
    /* 0x34 */ Vec vel;
    /* 0x40 */ Vec rot;
    /* 0x4C */ Vec center; /* between the body and the hand hook, used for pushing */
    /* 0x58 */ Vec move;
    /* 0x64 */ Vec push;
    /* 0x70 */ Vec tmp;
    /* 0x7C */ u8 touch; /* bit n: touching player n, bit 4: outside the stage */
    /* 0x7E */ s16 timer;
    /* 0x80 */ s16 timerMax;
    /* 0x82 */ s16 mdlB;
    /* 0x84 */ s16 mdlC;
    /* 0x88 */ s32 score;
    /* 0x8C */ s16 scoreBox;
    /* 0x90 */ MGSCORE *scoreDisp;
    /* 0x94 */ s32 iscom;
    /* 0x98 */ s32 dif;
    /* 0x9C */ s16 comTimer;
    /* 0x9E */ s16 comWait;
    /* 0xA0 */ s16 atkTimer;
    /* 0xA2 */ s16 atkWait;
    /* 0xA4 */ Vec target;
    /* 0xB0 */ s16 targetItem;
    /* 0xB4 */ s32 comState;
    /* 0xB8 */ s32 unkB8;
    /* 0xBC */ s32 stunned;
    /* 0xC0 */ s32 state;
} M710PLAYER; /* size 0xC4 */

/* Game manager work (OMOBJ.data of bss_F4). */
typedef struct M710Game_s {
    /* 0x00 */ s32 rumble;
    /* 0x04 */ s32 allCom;
    /* 0x08 */ s16 timer;
    /* 0x0A */ s16 timerMax;
    /* 0x0C */ s16 eventChance;
    /* 0x0E */ s16 eventChance2;
    /* 0x10 */ s32 state;
} M710GAME; /* size 0x14 */

/* Rumble parameters (bss_C). */
typedef struct M710Rumble_s {
    /* 0x0 */ s16 maxTime;
    /* 0x2 */ s16 offTime;
    /* 0x4 */ s16 onTime;
} M710RUMBLE;

/* One bird, moving along a hermite path (OMOBJ.data of bss_100 is an array of 185). */
typedef struct M710Flight_s {
    /* 0x00 */ s16 mdl;
    /* 0x04 */ Vec pos;
    /* 0x10 */ Vec p0;
    /* 0x1C */ Vec p1;
    /* 0x28 */ Vec cur;
    /* 0x34 */ Vec m0;
    /* 0x40 */ Vec m1;
    /* 0x4C */ Vec rot;
    /* 0x58 */ s16 t;
    /* 0x5A */ s16 tMax;
    /* 0x5C */ s16 wait;
    /* 0x5E */ s16 waitMax;
    /* 0x60 */ s32 state;
    /* 0x64 */ u8 side;
    /* 0x65 */ u8 lane;
    /* 0x68 */ s32 victim; /* player the bird dives at, -1 for none */
    /* 0x6C */ u8 pad6C[4];
} M710FLIGHT; /* size 0x70 */

/* Item slot: three models and a timer. */
typedef struct M710Item_s {
    /* 0x00 */ s16 mdl[3];
    /* 0x08 */ Vec pos;
    /* 0x14 */ s16 timer;
    /* 0x16 */ s16 timerMax;
    /* 0x18 */ s32 state;
} M710ITEM; /* size 0x1C */

typedef struct M710ItemWork_s {
    /* 0x000 */ M710ITEM item[10];
    /* 0x118 */ s16 stageMdl;
} M710ITEMWORK; /* size 0x11C */

/* Stage model work (bss_9D0). */
typedef struct M710Stage_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 mdlB;
    /* 0x04 */ s16 pad4;
    /* 0x06 */ s16 mdlC;
    /* 0x08 */ s16 fade;
    /* 0x0A */ s16 fadeMax;
    /* 0x0C */ s16 onTime;
    /* 0x0E */ s16 offTime;
    /* 0x10 */ s16 flashMax;
} M710STAGE; /* size 0x12 */

/* Airship work (bss_9C8). */
typedef struct M710Ship_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 mot;
    /* 0x04 */ s16 curMot;
    /* 0x06 */ s16 mdlB;
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec delta;
    /* 0x20 */ Vec rot;
    /* 0x2C */ Vec posB;
    /* 0x38 */ Vec from;
    /* 0x44 */ Vec to;
    /* 0x50 */ s16 t;
    /* 0x52 */ s16 tMax;
    /* 0x54 */ s32 state;
    /* 0x58 */ s16 parMan;
} M710SHIP; /* size 0x5C */

/* Smoke particle control (bss_9B0). */
typedef struct M710ParCtl_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 count;
    /* 0x04 */ f32 *speed;
    /* 0x08 */ s16 timer;
    /* 0x0A */ s16 timerMax;
    /* 0x0C */ f32 scaleMax;
    /* 0x10 */ f32 scaleMin;
} M710PARCTL;

/* Sound effect slot: positions of the sound sources queued this frame. */
typedef struct M710Sfx_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ f32 x[3];
    /* 0x10 */ f32 z[3];
    /* 0x1C */ s32 handle;
} M710SFX; /* size 0x20 */

void fn_1_818(void);
void fn_1_924(s32 mode, s16 maxTime, s16 offTime, s16 onTime);
void fn_1_BB8(M710PLAYER *p);
void fn_1_C58(OMOBJ *obj);
void fn_1_EBC(OMOBJ *obj);
void fn_1_16EC(OMOBJ *obj);
void fn_1_1D64(OMOBJ *obj);
void fn_1_223C(OMOBJ *obj);
void fn_1_2528(OMOBJ *obj);
void fn_1_30FC(OMOBJ *obj);
void fn_1_3368(OMOBJ *obj);
void fn_1_3768(OMOBJ *obj);
void fn_1_3844(OMOBJ *obj);
void fn_1_3968(OMOBJ *obj);
void fn_1_4CC(OMOBJ *obj);
void fn_1_460C(OMOBJ *obj);
void fn_1_4C5C(OMOBJ *obj);
void fn_1_63E4(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_6634(OMOBJ *obj);
void fn_1_681C(OMOBJ *obj);
void fn_1_6EBC(OMOBJ *obj);
void fn_1_7108(OMOBJ *obj);
void fn_1_72FC(OMOBJ *obj);
void fn_1_7544(OMOBJ *obj);
void fn_1_3C6C(s16 mode, s16 frame);
void fn_1_3CA8(s16 mode, s16 frame);
void fn_1_3DB8(s16 mode, s16 frame);
void fn_1_3E0C(s16 mode, s16 frame);
void fn_1_3E10(s16 mode, s16 frame);
void fn_1_3E64(s16 mode, s16 frame);
void fn_1_3E68(s16 mode, s16 frame);
void fn_1_3E6C(s16 mode, s16 frame);
void fn_1_3E98(s16 mode, s16 frame);
void fn_1_3F1C(s16 mode, s16 frame);
void fn_1_728C(void);
void fn_1_7F08(void);
void fn_1_5FAC(void);
void fn_1_6E4C(void);
void fn_1_601C(void);
void fn_1_61FC(void);
void fn_1_6240(s32 parManId, s16 time);

/* Data */
s32 lbl_1_data_0[12][9] = {
    { 0x00AA0090, 0x00AA0091, 0x00AA0092, 0x00AA0095, 0x00AA0093, 0x00AA0094, 0x00B00000, 0x00B00006, 0x00B00007 },
    { 0x00490090, 0x00490091, 0x00490092, 0x00490095, 0x00490093, 0x00490094, 0x004F0000, 0x004F0006, 0x004F0007 },
    { 0x00DB0090, 0x00DB0091, 0x00DB0092, 0x00DB0095, 0x00DB0093, 0x00DB0094, 0x00E10000, 0x00E10006, 0x00E10007 },
    { 0x01070090, 0x01070091, 0x01070092, 0x01070095, 0x01070093, 0x01070094, 0x010D0000, 0x010D0006, 0x010D0007 },
    { 0x00FF0090, 0x00FF0091, 0x00FF0092, 0x00FF0095, 0x00FF0093, 0x00FF0094, 0x01050000, 0x01050006, 0x01050007 },
    { 0x001E0090, 0x001E0091, 0x001E0092, 0x001E0095, 0x001E0093, 0x001E0094, 0x00240000, 0x00240006, 0x00240007 },
    { 0x00F80090, 0x00F80091, 0x00F80092, 0x00F80095, 0x00F80093, 0x00F80094, 0x00FE0000, 0x00FE0006, 0x00FE0007 },
    { 0x00420090, 0x00420091, 0x00420092, 0x00420095, 0x00420093, 0x00420094, 0x00480000, 0x00480006, 0x00480007 },
    { 0x00E80090, 0x00E80091, 0x00E80092, 0x00E80095, 0x00E80093, 0x00E80094, 0x00EE0000, 0x00EE0006, 0x00EE0007 },
    { 0x003B0090, 0x003B0091, 0x003B0092, 0x003B0095, 0x003B0093, 0x003B0094, 0x00410000, 0x00410006, 0x00410007 },
    { 0x00170090, 0x00170091, 0x00170092, 0x00170095, 0x00170093, 0x00170094, 0x001D0000, 0x001D0006, 0x001D0007 },
    { 0x00340090, 0x00340091, 0x00340092, 0x00340095, 0x00340093, 0x00340094, 0x003A0000, 0x003A0006, 0x003A0007 },
};
/* Score box position per player (x, y). */
f32 lbl_1_data_1B0[4][2] = { { 64.0f, 60.0f }, { 180.0f, 60.0f }, { 397.0f, 60.0f }, { 513.0f, 60.0f } };
u8 lbl_1_data_1D0[8] = { 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F, 0x00, 0x00 };
OMCAMERAVIEW lbl_1_data_1D8[2] = {
    { { 0.0f, 375.0f, 0.0f }, { -14.545f, 0.0f, 0.0f }, 4450.0f },
    { { 0.0f, 135.0f, 0.0f }, { -14.545f, 0.0f, 0.0f }, 2250.0f },
};
s32 lbl_1_data_210 = -1;
s32 lbl_1_data_214[4] = { 0, 0, 0, 0 };
MGSEQPARAM lbl_1_data_224
    = { 30, 0, fn_1_3C6C, fn_1_3CA8, fn_1_3DB8, fn_1_3E0C, fn_1_3E10, fn_1_3E64, fn_1_3E68, fn_1_3E6C, fn_1_3E98 };
char lbl_1_data_24C[] = "c000m2-itemhook-r";
Vec lbl_1_data_260[14] = {
    { -877.0f, 536.0f, -238.0f }, { -833.0f, 522.0f, -327.0f }, { -891.0f, 476.0f, -185.0f },
    { -858.0f, 462.0f, -271.0f }, { -825.0f, 449.0f, -359.0f }, { -905.0f, 416.0f, -131.0f },
    { -873.0f, 402.0f, -217.0f }, { -840.0f, 388.0f, -304.0f }, { -807.0f, 375.0f, -390.0f },
    { -887.0f, 342.0f, -162.0f }, { -854.0f, 328.0f, -249.0f }, { -821.0f, 315.0f, -336.0f },
    { -869.0f, 268.0f, -194.0f }, { -836.0f, 254.0f, -283.0f },
};
Vec lbl_1_data_308[14] = {
    { 877.0f, 536.0f, -238.0f }, { 833.0f, 522.0f, -327.0f }, { 891.0f, 476.0f, -185.0f },
    { 858.0f, 462.0f, -271.0f }, { 825.0f, 449.0f, -359.0f }, { 905.0f, 416.0f, -131.0f },
    { 873.0f, 402.0f, -217.0f }, { 840.0f, 388.0f, -304.0f }, { 807.0f, 375.0f, -390.0f },
    { 887.0f, 342.0f, -162.0f }, { 854.0f, 328.0f, -249.0f }, { 821.0f, 315.0f, -336.0f },
    { 869.0f, 268.0f, -194.0f }, { 836.0f, 254.0f, -283.0f },
};
Vec lbl_1_data_3B0 = { 1150.0f, 0.0f, -1400.0f };
Vec lbl_1_data_3BC = { -1150.0f, 0.0f, -1400.0f };
HU3D_PARMAN_PARAM lbl_1_data_3C8 = {
    10, { 0, 0 }, 0.5f, 30.0f, 30.0f, { 0.0f, -0.5f, 0.0f }, 2.5f, 0.8f, 12.5f, 0.95f, 1,
    { { 255, 255, 255, 128 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 128, 128, 128, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
};
char lbl_1_data_418[] = "g002m2-itemhook-c";
char lbl_1_data_430[] = "m710_01-stage01";
char lbl_1_data_440[] = "m710_01-back";
char lbl_1_data_450[] = "m710_01-stage_side1";
char lbl_1_data_464[] = "m710_01-syrop1";
char lbl_1_data_474[] = "m710_01-syrop2";
char lbl_1_data_484[] = "m710_01-syrop3";
char lbl_1_data_494[] = "m710_01-syrop4";
char lbl_1_data_4A4[] = "m710_01-syrop5";
char lbl_1_data_4B4[] = "m710_01-syrop6";
char lbl_1_data_4C4[] = "m710_01-syrop7";
char lbl_1_data_4D4[] = "m710_01-syrop8";
char lbl_1_data_4E4[] = "m710_01-syrop9";
char lbl_1_data_4F4[] = "m710_01-syrop10";
char lbl_1_data_508[] = "itemhook1";
char lbl_1_data_514[] = "itemhook2";
char lbl_1_data_520[] = "itemhook3";
char lbl_1_data_52C[] = "itemhook4";
char lbl_1_data_538[] = "itemhook5";
char lbl_1_data_544[] = "itemhook6";
char lbl_1_data_550[] = "itemhook7";
char lbl_1_data_55C[] = "itemhook8";
char lbl_1_data_568[] = "itemhook9";
char lbl_1_data_574[] = "itemhook10";
char *lbl_1_data_580[10] = { lbl_1_data_508, lbl_1_data_514, lbl_1_data_520, lbl_1_data_52C, lbl_1_data_538,
    lbl_1_data_544, lbl_1_data_550, lbl_1_data_55C, lbl_1_data_568, lbl_1_data_574 };
Vec lbl_1_data_5A8[10] = {
    { 69.0f, 0.0f, 468.0f },
    { -205.0f, 0.0f, 338.0f },
    { 279.0f, 0.0f, 164.0f },
    { 520.0f, 0.0f, 237.0f },
    { -358.0f, 0.0f, 135.0f },
    { 426.0f, 0.0f, -171.0f },
    { -124.0f, 0.0f, -134.0f },
    { -539.0f, 0.0f, -162.0f },
    { 2.0f, 0.0f, -510.0f },
    { 220.0f, 0.0f, -361.0f },
};
f32 lbl_1_data_620[10][10] = {
    { 0.0f, 303.27545f, 369.4807f, 506.7169f, 541.4961f, 731.9631f, 632.18115f, 875.53644f, 980.2924f, 842.6399f },
    { 303.27545f, 0.0f, 514.3268f, 732.00134f, 254.2007f, 810.7046f, 478.89978f, 601.2952f, 872.89923f, 818.06226f },
    { 369.4807f, 514.3268f, 0.0f, 251.8134f, 637.65985f, 365.8333f, 501.21155f, 880.568f, 728.70087f, 528.3048f },
    { 506.7169f, 732.00134f, 251.8134f, 0.0f, 883.905f, 418.68842f, 743.2207f, 1131.6721f, 909.02856f, 669.0321f },
    { 541.4961f, 254.2007f, 637.65985f, 883.905f, 0.0f, 841.6008f, 356.53473f, 347.80743f, 738.6643f, 761.64294f },
    { 731.9631f, 810.7046f, 365.8333f, 418.68842f, 841.6008f, 0.0f, 551.2431f, 965.04193f, 542.86f, 280.24277f },
    { 632.18115f, 478.89978f, 501.21155f, 743.2207f, 356.53473f, 551.2431f, 0.0f, 415.9435f, 396.55008f, 412.14682f },
    { 875.53644f, 601.2952f, 880.568f, 1131.6721f, 347.80743f, 965.04193f, 415.9435f, 0.0f, 643.26117f, 784.65405f },
    { 980.2924f, 872.89923f, 728.70087f, 909.02856f, 738.6643f, 542.86f, 396.55008f, 643.26117f, 0.0f, 264.0549f },
    { 842.6399f, 818.06226f, 528.3048f, 669.0321f, 761.64294f, 280.24277f, 412.14682f, 784.65405f, 264.0549f, 0.0f },
};
s16 lbl_1_data_7B0 = 30;

/* Bss, declared in reverse so it is emitted in address order. */
OMOBJ *lbl_1_bss_A54;
Vec lbl_1_bss_9DC[10];
s16 lbl_1_bss_9D8;
OMOBJ *lbl_1_bss_9D0;
OMOBJ *lbl_1_bss_9C8;
M710PARCTL lbl_1_bss_9B0;
Vec lbl_1_bss_104[185];
OMOBJ *lbl_1_bss_100;
OMOBJMAN *lbl_1_bss_F8;
OMOBJ *lbl_1_bss_F4;
OMOBJ *lbl_1_bss_F0;
OMOBJ *lbl_1_bss_E0[4];
OMOBJ *lbl_1_bss_DC;
M710SFX lbl_1_bss_5C[4];
s32 lbl_1_bss_58;
s32 lbl_1_bss_54;
u8 lbl_1_bss_34[0x20];
Vec lbl_1_bss_28;
Vec lbl_1_bss_1C;
Vec lbl_1_bss_10;
M710RUMBLE *lbl_1_bss_C;
HUPROCESS *lbl_1_bss_8;
s32 lbl_1_bss_4;
s32 lbl_1_bss_0;

/* Shadow camera: position, up and target (bss_28 / bss_1C / bss_10). */
void fn_1_A0(Vec *v)
{
    lbl_1_bss_28.x = v->x;
    lbl_1_bss_28.y = v->y;
    lbl_1_bss_28.z = v->z;
}

void fn_1_C4(Vec *v)
{
    lbl_1_bss_1C.x = v->x;
    lbl_1_bss_1C.y = v->y;
    lbl_1_bss_1C.z = v->z;
}

void fn_1_E8(Vec *v)
{
    lbl_1_bss_10.x = v->x;
    lbl_1_bss_10.y = v->y;
    lbl_1_bss_10.z = v->z;
}

void fn_1_10C(void)
{
    Hu3DShadowPosSet(&lbl_1_bss_28, &lbl_1_bss_1C, &lbl_1_bss_10);
}

/* Looks at v from above and behind. */
void fn_1_144(Vec *v)
{
    lbl_1_bss_28.x = v->x;
    lbl_1_bss_28.y = v->y;
    lbl_1_bss_28.z = v->z;
    lbl_1_bss_10.x = v->x;
    lbl_1_bss_10.y = -100.0f;
    lbl_1_bss_10.z = v->z - 150.0;
    Hu3DShadowPosSet(&lbl_1_bss_28, &lbl_1_bss_1C, &lbl_1_bss_10);
}

/* Debug camera: d-pad/buttons move the view, sub stick rotates it. Not hooked up. */
void fn_1_1C4(void)
{
    f32 dx;
    f32 stickX = HuPadSubStkXf[0];
    f32 stickY = HuPadSubStkYf[0];
    u16 btn = HuPadBtn[0];
    f32 dy;

    dx = ((btn & 0x2) != 0) - ((btn & 0x1) != 0);
    Center.x = Center.x + 25.0 * dx * cos(M_PI * CRot.y / 180.0);
    dy = ((btn & 0x8) != 0) - ((btn & 0x4) != 0);
    Center.y = Center.y + 25.0 * dy;
    Center.z += 25.0 * -dx * sin(M_PI * CRot.y / 180.0);
    CZoom = CZoom + 25.0 * (((HuPadBtn[0] & 0x800) != 0) - ((HuPadBtn[0] & 0x400) != 0));
    CRot.x = CRot.x - stickY;
    CRot.y = CRot.y + stickX;
}

/* Applies camera preset i. */
void fn_1_42C(s32 i)
{
    CZoom = lbl_1_data_1D8[i].zoom;
    Center.x = lbl_1_data_1D8[i].center.x;
    Center.y = lbl_1_data_1D8[i].center.y;
    Center.z = lbl_1_data_1D8[i].center.z;
    CRot.x = lbl_1_data_1D8[i].rot.x;
    CRot.y = lbl_1_data_1D8[i].rot.y;
    CRot.z = lbl_1_data_1D8[i].rot.z;
}

/* Moves the camera to preset i over 60 frames. */
void fn_1_490(s32 i)
{
    omCameraViewMove(&lbl_1_data_1D8[i], 60, 3);
}

void fn_1_4C8(void)
{
}

/* Plays the queued sound effects, panned/attenuated by position, and updates character voices. */
void fn_1_4CC(OMOBJ *obj)
{
    s32 i;
    s32 h;
    s32 vol;
    s32 tmp;
    f32 px;
    M710PLAYER *p;

    for (i = 0; i < 4; i++) {
        s32 se[4] = { 1348, 1349, 1350, 1351 };
        M710SFX *sfx = &lbl_1_bss_5C[i];

        if (sfx->count > 3) {
            sfx->count = 3;
        }
        if (sfx->count > 0) {
            if (se[i] != -1) {
                f32 sx = sfx->x[sfx->count - 1];
                f32 sz = sfx->z[sfx->count - 1];

                h = HuAudFXPlay(se[i]);
                sfx->handle = h;
                HuAudFXPanning(h, (0.5 + (64.0f + 63.0f * (0.25f * (sx / 400.0f)))));
                tmp = 0.5 + (104.0f + 23.0f * (1.0f + sz / 400.0f));
                HuAudFXVolSet(h, tmp < 0 ? 0 : (tmp >= 127 ? 127 : tmp));
            }
            sfx->count--;
        }
    }
    for (i = 0; i < 4; i++) {
        Vec pos;

        p = lbl_1_bss_E0[i]->data;
        Hu3DModelPosGet(p->mdl, &pos);
        px = pos.x;
        tmp = 0.5 + (104.0f + 23.0f * (1.0f + pos.z / 400.0f));
        if (tmp < 0) {
            vol = 0;
        } else vol = (tmp >= 127) ? 127 : tmp;
        CharModelVoicePanSet(p->charNo, (0.5 + (64.0f + 63.0f * (0.25f * (px / 400.0f)))));
        CharModelVoiceVolSet(p->charNo, vol);
    }
}

/* Rumble process: pulses the pads of all human players. */
void fn_1_818(void)
{
    M710PLAYER *p[4];
    s32 i;
    M710RUMBLE *r = lbl_1_bss_8->property;
    s32 j;

    for (i = 0; i < 4; i++) {
        p[i] = lbl_1_bss_E0[i]->data;
    }
    for (i = 0; i < r->onTime; i++) {
        for (j = 0; j < 4; j++) {
            if (p[j]->iscom == 0) {
                HuPadRumbleSet(GwPlayerConf[p[j]->no].padNo, r->maxTime + r->offTime, r->maxTime, r->offTime);
            }
        }
        if (i == r->onTime - 1) {
            HuPrcEnd();
        } else {
            HuPrcSleep(r->maxTime + r->offTime);
        }
    }
}

/* Starts a shake event: rumble (or smoke) plus stage flashing. mode 0 is the long warning, mode 1 the strike. */
void fn_1_924(s32 mode, s16 maxTime, s16 offTime, s16 onTime)
{
    M710GAME *g = lbl_1_bss_F4->data;
    M710STAGE *stage = lbl_1_bss_9D0->data;
    M710PLAYER *p[4];
    s32 i;

    for (i = 0; i < 4; i++) {
        p[i] = lbl_1_bss_E0[i]->data;
    }
    switch (mode) {
        case 0:
            if (g->rumble != 0) {
                lbl_1_bss_8 = HuPrcChildCreate(fn_1_818, 15, 0x4000, 0, lbl_1_bss_F8);
                lbl_1_bss_C->maxTime = maxTime;
                lbl_1_bss_C->offTime = offTime;
                lbl_1_bss_C->onTime = onTime;
                lbl_1_bss_8->property = lbl_1_bss_C;
            } else {
                if (g->allCom == 0) {
                    for (i = 0; i < 4; i++) {
                        p[i]->stunned = 1;
                    }
                }
                lbl_1_bss_9B0.timer = 0;
                lbl_1_bss_9B0.timerMax = onTime * (maxTime + offTime);
                lbl_1_bss_9B0.scaleMax = 100.0f;
                lbl_1_bss_9B0.scaleMin = 70.0f;
            }
            stage->fade = 0;
            stage->onTime = maxTime;
            stage->offTime = offTime;
            stage->flashMax = onTime * (maxTime + offTime);
            break;
        case 1:
            if (g->rumble != 0) {
                lbl_1_bss_8 = HuPrcChildCreate(fn_1_818, 15, 0x4000, 0, lbl_1_bss_F8);
                lbl_1_bss_C->maxTime = maxTime;
                lbl_1_bss_C->offTime = offTime;
                lbl_1_bss_C->onTime = onTime;
                lbl_1_bss_8->property = lbl_1_bss_C;
            } else {
                if (g->allCom == 0) {
                    for (i = 0; i < 4; i++) {
                        p[i]->stunned = 1;
                    }
                }
                lbl_1_bss_9B0.timer = 0;
                lbl_1_bss_9B0.timerMax = onTime * (maxTime + offTime);
                lbl_1_bss_9B0.scaleMax = 150.0f;
                lbl_1_bss_9B0.scaleMin = 120.0f;
            }
            stage->fade = 0;
            stage->onTime = maxTime;
            stage->offTime = offTime;
            stage->flashMax = onTime * (maxTime + offTime);
            break;
    }
}

/* Updates the centre point of a character (halfway between the body and the hand hook). */
void fn_1_BB8(M710PLAYER *p)
{
    Vec pos;
    Vec hook;
    Vec half;

    Hu3DModelPosGet(p->mdl, &pos);
    pos.y = 0.0f;
    Hu3DModelObjPosGet(p->mdl, lbl_1_data_24C, &hook);
    hook.y = 0.0f;
    PSVECSubtract(&hook, &pos, &half);
    PSVECScale(&half, &half, 0.5f);
    PSVECAdd(&pos, &half, &p->center);
}

/* Game manager init: camera preset, rumble capability, first timers. */
void fn_1_C58(OMOBJ *obj)
{
    s32 padMask[4] = { 0x80000000, 0x40000000, 0x20000000, 0x10000000 };
    M710GAME *g = obj->data;

    CZoom = lbl_1_data_1D8[0].zoom;
    Center.x = lbl_1_data_1D8[0].center.x;
    Center.y = lbl_1_data_1D8[0].center.y;
    Center.z = lbl_1_data_1D8[0].center.z;
    CRot.x = lbl_1_data_1D8[0].rot.x;
    CRot.y = lbl_1_data_1D8[0].rot.y;
    CRot.z = lbl_1_data_1D8[0].rot.z;
    lbl_1_bss_54 = 0;
    if (GwPlayerConf[0].iscom == 1 && GwPlayerConf[1].iscom == 1 && GwPlayerConf[2].iscom == 1
        && GwPlayerConf[3].iscom == 1) {
        g->allCom = 1;
        g->rumble = 0;
    } else {
        g->allCom = 0;
        if (GWVibrateGet() == 0) {
            g->rumble = 0;
        } else if (!(((HuPadRumbleGet() & padMask[GwPlayerConf[0].padNo]) != 0 || GwPlayerConf[0].iscom != 0)
            && ((HuPadRumbleGet() & padMask[GwPlayerConf[1].padNo]) != 0 || GwPlayerConf[1].iscom != 0)
            && ((HuPadRumbleGet() & padMask[GwPlayerConf[2].padNo]) != 0 || GwPlayerConf[2].iscom != 0)
            && ((HuPadRumbleGet() & padMask[GwPlayerConf[3].padNo]) != 0 || GwPlayerConf[3].iscom != 0))) {
            g->rumble = 0;
        } else {
            g->rumble = 1;
        }
    }
    g->timer = 0;
    g->timerMax = 240;
    g->eventChance = 3;
    g->eventChance2 = 2;
    g->state = 4;
    MgSeqModeHookAdd(4, fn_1_3F1C);
    obj->objFunc = fn_1_EBC;
}

/* Game manager, runs every frame during MAIN and FINISH. Pushes characters apart, moves them, and runs the
 * event schedule (wait -> warning -> strike -> recover). */
void fn_1_EBC(OMOBJ *obj)
{
    M710GAME *g = obj->data;
    M710PLAYER *p[4];
    f32 dist;
    s32 i;
    s32 j;
    M710PLAYER *q;

    for (i = 0; i < 4; i++) {
        p[i] = lbl_1_bss_E0[i]->data;
    }
    lbl_1_bss_58 = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    if (lbl_1_bss_58 >= 5) {
        for (i = 0; i < 4; i++) {
            for (j = i; j < 4; j++) {
                if (j != i) {
                    Vec a;
                    Vec b;
                    Vec d;

                    q = lbl_1_bss_E0[j]->data;
                    PSVECAdd(&p[i]->center, &p[i]->vel, &a);
                    PSVECAdd(&q->center, &q->vel, &b);
                    PSVECSubtract(&a, &b, &d);
                    if (PSVECSquareMag(&d) < 15625.0f) {
                        p[i]->touch |= lbl_1_data_1D0[j];
                        q->touch |= lbl_1_data_1D0[i];
                    } else {
                        p[i]->touch &= ~lbl_1_data_1D0[j];
                        q->touch &= ~lbl_1_data_1D0[i];
                    }
                }
            }
        }
        for (i = 0; i < 4; i++) {
            Vec a;

            PSVECAdd(&p[i]->center, &p[i]->vel, &a);
            if (PSVECSquareMag(&a) > 438906.25f) {
                p[i]->touch |= 0x10;
            } else {
                p[i]->touch &= ~0x10;
            }
        }
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 4; j++) {
                if (j != p[i]->no && (lbl_1_data_1D0[j] & p[i]->touch)) {
                    Vec d;

                    q = lbl_1_bss_E0[j]->data;
                    PSVECSubtract(&q->center, &p[i]->center, &d);
                    dist = PSVECMag(&d);
                    PSVECNormalize(&d, &d);
                    PSVECScale(&d, &d, 125.0f - dist);
                    PSVECScale(&d, &d, 0.3f);
                    PSVECAdd(&d, &q->push, &q->push);
                }
            }
        }
        for (i = 0; i < 4; i++) {
            if (p[i]->touch & 0x10) {
                Vec d;

                PSVECAdd(&p[i]->center, &p[i]->vel, &d);
                dist = PSVECMag(&d) - 662.5f;
                PSVECNormalize(&d, &d);
                PSVECScale(&d, &d, dist);
                PSVECScale(&d, &d, -1.0f);
                PSVECScale(&d, &d, 0.3f);
                PSVECAdd(&d, &p[i]->push, &p[i]->push);
            }
        }
        for (i = 0; i < 4; i++) {
            p[i]->tmp = p[i]->move;
            PSVECAdd(&p[i]->tmp, &p[i]->push, &p[i]->tmp);
            p[i]->tmp.y = 0.0f;
            p[i]->vel = p[i]->tmp;
            PSVECAdd(&p[i]->pos, &p[i]->tmp, &p[i]->pos);
            Hu3DModelPosSetV(p[i]->mdl, &p[i]->pos);
            fn_1_BB8(p[i]);
            p[i]->tmp.x = p[i]->tmp.y = p[i]->tmp.z = 0.0f;
            p[i]->push.x = p[i]->push.y = p[i]->push.z = 0.0f;
            p[i]->move.x = p[i]->move.y = p[i]->move.z = 0.0f;
        }
    }
    switch (lbl_1_bss_58) {
        case 5:
            switch (g->state) {
                case 1:
                    if (g->timer < g->timerMax) {
                        g->timer++;
                    } else if (g->timer == g->timerMax) {
                        s32 n = frandmod(5) + 3;

                        fn_1_924(0, 10, 10, n);
                        g->state = 2;
                        g->timer = 0;
                        g->timerMax = n * 20;
                    }
                    break;
                case 2:
                    if (g->timer < g->timerMax) {
                        g->timer++;
                    } else if (g->timer == g->timerMax) {
                        if ((u32)frandmod(g->eventChance) < g->eventChance2
                            || (g->eventChance == 0 && g->eventChance2 == 0 && frandf() < 0.6666666666666666)) {
                            fn_1_924(1, 1, 1, 40);
                            g->state = 3;
                            g->eventChance2 -= (g->eventChance2 >= 1) ? 1 : 0;
                            g->eventChance -= (g->eventChance >= 1) ? 1 : 0;
                            g->timer = 0;
                            g->timerMax = 30;
                            if (lbl_1_bss_5C[1].count < 3) {
                                lbl_1_bss_5C[1].x[lbl_1_bss_5C[1].count] = 0.0f;
                                lbl_1_bss_5C[1].z[lbl_1_bss_5C[1].count] = 0.0f;
                                lbl_1_bss_5C[1].count++;
                            }
                        } else {
                            g->state = 1;
                            g->eventChance -= (g->eventChance >= 1) ? 1 : 0;
                            g->timer = 0;
                            g->timerMax = 240;
                        }
                    }
                    break;
                case 3:
                    if (g->timer < g->timerMax) {
                        g->timer++;
                    } else if (g->timer == g->timerMax) {
                        g->state = 4;
                        g->timerMax = 80 - g->timer;
                        g->timer = 0;
                    }
                    break;
                case 4:
                case 5:
                    if (g->timer == g->timerMax - 10) {
                        g->state = 5;
                        g->timer++;
                    } else if (g->timer == g->timerMax) {
                        g->timer = 0;
                        g->timerMax = 240;
                        g->state = 1;
                        for (i = 0; i < 4; i++) {
                            q = lbl_1_bss_E0[i]->data;
                            if (q->state == 7) {
                                break;
                            }
                        }
                        if (i == 4 && lbl_1_bss_5C[1].handle != -1) {
                            HuAudFXStop(lbl_1_bss_5C[1].handle);
                        }
                    } else {
                        g->timer++;
                    }
                    break;
            }
            break;
        case 6:
            g->state = 6;
            obj->objFunc = fn_1_16EC;
            break;
    }
}

/* Minigame coin bonus for a winner, unless the bonus is disabled. */
static inline void M710CoinSet(s32 playerNo, s16 coin)
{
    if (!_CheckFlag(0x10010)) {
        GwPlayer[playerNo].mgCoinBonus = coin;
    }
}

/* Post game: decides the winners (most items, ties share) and reports them to the sequencer. */
void fn_1_16EC(OMOBJ *obj)
{
    M710PLAYER *p[4];
    s32 i;
    s32 max;

    lbl_1_bss_58 = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    for (i = 0; i < 4; i++) {
        p[i] = lbl_1_bss_E0[i]->data;
    }
    if (lbl_1_bss_58 >= 7) {
        HuPadBtn[p[0]->padNo] &= ~0x100;
        HuPadBtnDown[p[0]->padNo] &= ~0x100;
        HuPadBtn[p[1]->padNo] &= ~0x100;
        HuPadBtnDown[p[1]->padNo] &= ~0x100;
        HuPadBtn[p[2]->padNo] &= ~0x100;
        HuPadBtnDown[p[2]->padNo] &= ~0x100;
        HuPadBtn[p[3]->padNo] &= ~0x100;
        HuPadBtnDown[p[3]->padNo] &= ~0x100;
    }
    if (lbl_1_bss_58 == 7) {
        if (lbl_1_bss_4 == 0) {
            WipeCreate(2, 0, 60);
        }
        if (lbl_1_bss_4 == 60) {
            max = -1;
            for (i = 0; i < 4; i++) {
                if (max < p[i]->score) {
                    max = p[i]->score;
                }
            }
            for (i = 0; i < 4; i++) {
                if (max == p[i]->score) {
                    lbl_1_bss_54++;
                    lbl_1_data_214[i] = 1;
                }
            }
            for (i = 0; i < 4; i++) {
                p[i]->pos.x = p[i]->no * 200 - 300;
                p[i]->pos.y = 0.0f;
                p[i]->pos.z = 0.0f;
                Hu3DModelPosSetV(p[i]->mdl, &p[i]->pos);
                p[i]->rot.x = p[i]->rot.y = p[i]->rot.z = 0.0f;
                Hu3DModelRotSetV(p[i]->mdl, &p[i]->rot);
                Hu3DModelHookObjReset(p[i]->mdl, lbl_1_data_24C);
                Hu3DModelRotSet(p[i]->mdlB, p[i]->rot.x - 90.0f, p[i]->rot.y, p[i]->rot.z);
                Hu3DModelPosSet(p[i]->mdlB, p[i]->pos.x, 40.0f + p[i]->pos.y, 200.0f + p[i]->pos.z);
                Hu3DModelAttrSet(p[i]->mdl, 0x40000001);
                CharMotionSet(p[i]->charNo, p[i]->mot[6]);
                p[i]->curMot = p[i]->mot[6];
            }
            CZoom = lbl_1_data_1D8[1].zoom;
            Center.x = lbl_1_data_1D8[1].center.x;
            Center.y = lbl_1_data_1D8[1].center.y;
            Center.z = lbl_1_data_1D8[1].center.z;
            CRot.x = lbl_1_data_1D8[1].rot.x;
            CRot.y = lbl_1_data_1D8[1].rot.y;
            CRot.z = lbl_1_data_1D8[1].rot.z;
        } else if (lbl_1_bss_4 == 120) {
            WipeCreate(1, 5, 60);
        } else if (lbl_1_bss_4 == 180) {
            if (lbl_1_bss_54 != 0 && lbl_1_bss_54 != 4) {
                MgSeqModeNext();
                MgSeqWinSet(lbl_1_data_214[0] ? p[0]->charNo : -1, lbl_1_data_214[1] ? p[1]->charNo : -1,
                    lbl_1_data_214[2] ? p[2]->charNo : -1, lbl_1_data_214[3] ? p[3]->charNo : -1);
                for (i = 0; i < 4; i++) {
                    s32 m = lbl_1_data_214[i] ? 7 : 8;

                    CharMotionShiftSet(p[i]->charNo, p[i]->mot[m], 0.0f, 4.0f, 0);
                    if (lbl_1_data_214[i]) {
                        M710CoinSet(p[i]->no, 10);
                    }
                }
            } else {
                MgSeqModeNext();
                MgSeqWinSet(-1, -1, -1, -1);
                for (i = 0; i < 4; i++) {
                    CharMotionShiftSet(p[i]->charNo, p[i]->mot[8], 0.0f, 4.0f, 0);
                }
            }
        }
    }
}

/* Character init: models, motions, score display. */
void fn_1_1D64(OMOBJ *obj)
{
    M710PLAYER *p = obj->data;
    Vec hook;
    Vec pos;
    s32 i;

    p->unkB8 = 0;
    p->stunned = 0;
    p->mdl = CharModelCreate(p->charNo, 4);
    p->mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0x590005 + p->no, HU_MEMNUM_OVL, HEAP_DATA));
    p->mdlC = Hu3DModelCreate(HuDataSelHeapReadNum(0x59000A, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(p->mdl, 0);
    CharEffectLayerSet(7);
    Hu3DModelShadowSet(p->mdl);
    Hu3DModelShadowSet(p->mdlB);
    for (i = 0; i < 9; i++) {
        p->mot[i] = CharMotionCreate(p->charNo, lbl_1_data_0[p->charNo][i]);
    }
    CharMotionSet(p->charNo, p->mot[0]);
    p->curMot = p->mot[0];
    Hu3DModelAttrSet(p->mdlB, 0x40000002);
    Hu3DModelAttrSet(p->mdlC, 0x40000002);
    Hu3DModelAttrSet(p->mdlC, 1);
    p->pos.x = 350.0 * ((p->no % 2) == 0 ? -1.0 : 1.0);
    p->pos.y = 0.0f;
    p->pos.z = 350.0 * (p->no < 2 ? -1.0 : 1.0);
    Hu3DModelPosSetV(p->mdl, &p->pos);
    p->vel.x = p->vel.y = p->vel.z = 0.0f;
    p->rot.x = p->rot.z = 0.0f;
    p->rot.y = -45.0f;
    Hu3DModelRotSetV(p->mdl, &p->rot);
    Hu3DModelObjPosGet(p->mdl, lbl_1_data_24C, &hook);
    hook.y += 25.0;
    Hu3DModelPosSetV(p->mdlC, &hook);
    Hu3DModelScaleSet(p->mdlC, 0.75f, 0.75f, 0.75f);
    Hu3DModelHookSet(p->mdl, lbl_1_data_24C, p->mdlB);
    fn_1_BB8(p);
    p->push.x = p->push.y = p->push.z = 0.0f;
    p->touch = 0;
    p->state = 0;
    if (p->iscom != 0) {
        Vec zero = { 0.0f, 0.0f, 0.0f };

        p->comTimer = 0;
        p->comWait = (4 - p->dif) * 20 + frandmod(30);
        p->atkTimer = 0;
        p->atkWait = 120 - p->dif * 20 + frandmod(10);
        if (p->dif == 0) {
            p->atkWait += 20;
        }
        p->target = zero;
        p->comState = 0;
    }
    p->score = 0;
    p->scoreBox = MgScoreBoxCreateChar(90, 48, p->charNo);
    MgScoreBoxPosSet(p->scoreBox, lbl_1_data_1B0[p->no][0], lbl_1_data_1B0[p->no][1]);
    MgScoreBoxCharColorSet(p->scoreBox, p->grp);
    MgScoreBoxTPLvlSet(p->scoreBox, 1.0f);
    MgScoreBoxDispSet(p->scoreBox, 0);
    p->scoreDisp = MgScoreCreate(0xBA001A, -1, 1);
    MgScoreDigitNumSet(p->scoreDisp, 2);
    MgScorePosSet(p->scoreDisp, 4.0f + lbl_1_data_1B0[p->no][0], lbl_1_data_1B0[p->no][1]);
    MgScoreColorSet(p->scoreDisp, 255, 216, 21);
    MgScoreValueIntSet(p->scoreDisp, p->score);
    MgScoreDispOff(p->scoreDisp);
    obj->objFunc = fn_1_223C;
}

/* Character, intro phases. */
void fn_1_223C(OMOBJ *obj)
{
    M710PLAYER *p = obj->data;
    Vec hook;
    s16 mdl;
    f32 max;

    lbl_1_bss_58 = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    switch (lbl_1_bss_58) {
        case 2:
            if (lbl_1_bss_4 == 120) {
                CharMotionShiftSet(p->charNo, p->mot[3], 0.0f, 4.0f, 0);
                p->curMot = p->mot[3];
            } else if (lbl_1_bss_4 > 60) {
                mdl = p->mdl;
                max = Hu3DMotionMaxTimeGet(mdl);
                if (Hu3DData[mdl].motWork.speed + Hu3DMotionTimeGet(mdl) >= max) {
                    Hu3DModelAttrSet(p->mdl, 0x40000004);
                    Hu3DModelAttrSet(p->mdl, 0x40000002);
                }
            }
            break;
        case 3:
            if (lbl_1_bss_4 == 0) {
                CharMotionShiftSet(p->charNo, p->mot[0], 0.0f, 15.0f, 0);
                p->curMot = p->mot[0];
                obj->objFunc = fn_1_2528;
            }
            break;
    }
    Hu3DModelObjPosGet(p->mdl, lbl_1_data_24C, &hook);
    hook.y += 25.0;
    Hu3DModelPosSetV(p->mdlC, &hook);
}

/* Builds the camera-relative basis used to turn stick input into world movement. */
void fn_1_23F4(s32 cam, Mtx out)
{
    Vec cross = { 1.0f, 0.0f, 0.0f };
    Vec up = { 0.0f, 1.0f, 0.0f };
    Vec fwd = { 0.0f, 0.0f, 1.0f };
    Vec camPos;
    Vec camUp;
    Vec camTarget;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    PSVECSubtract(&camTarget, &camPos, &fwd);
    fwd.y = 0.0f;
    PSVECNormalize(&fwd, &fwd);
    PSVECCrossProduct(&fwd, &up, &cross);
    out[0][0] = cross.x;
    out[0][1] = cross.y;
    out[0][2] = cross.z;
    out[0][3] = 0.0f;
    out[1][0] = up.x;
    out[1][1] = up.y;
    out[1][2] = up.z;
    out[1][3] = 0.0f;
    out[2][0] = fwd.x;
    out[2][1] = fwd.y;
    out[2][2] = fwd.z;
    out[2][3] = 0.0f;
}

/* Character main: stick/COM movement and state selection. States: 0 idle, 1 walk, 2 run, 3/4/5 swing,
 * 6/7/8 knocked down. */
void fn_1_2528(OMOBJ *obj)
{
    M710PLAYER *p = obj->data;
    M710GAME *g = lbl_1_bss_F4->data;
    Vec stick = { 0.0f, 0.0f, 0.0f };
    Vec d0;
    Vec d;
    Vec d1;
    Vec dir;
    Vec hook;
    Mtx mtx;
    M710ITEMWORK *items;
    f32 best;
    f32 minDist;
    f32 dist;
    f32 near;
    f32 len;
    f32 ang;
    f32 attract;
    f32 attractExp;
    f32 repel;
    f32 repelExp;
    s32 i;
    s16 idx;
    s16 sel;

    lbl_1_bss_58 = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    Hu3DModelPosGet(p->mdl, &p->pos);
    Hu3DModelRotGet(p->mdl, &p->rot);
    switch (lbl_1_bss_58) {
        case 3:
            Hu3DModelAttrSet(p->mdl, 0x40000001);
            break;
        case 5:
            if (g->state == 4 && g->timer + 20 < g->timerMax && p->state != 3 && p->state != 4) {
                p->state = 6;
                p->stunned = 0;
                break;
            }
            if (p->iscom == 0) {
                stick.x = HuPadStkX[p->padNo] / 5.6;
                stick.y = 0.0f;
                stick.z = HuPadStkY[p->padNo] / 5.6;
                fn_1_23F4(1, mtx);
                PSMTXMultVec(mtx, &stick, &stick);
            } else {
                switch (p->comState) {
                    case 0:
                        if (p->comTimer == p->comWait) {
                            best = 10000.0f;
                            for (i = 0, idx = -1; i < M710_ITEM_NUM; i++) {
                                if (i != p->targetItem) {
                                    PSVECSubtract(&lbl_1_data_5A8[i], &p->pos, &d0);
                                    dist = PSVECMag(&d0) < FLT_MIN ? FLT_MIN : PSVECMag(&d0);
                                    if (dist < best) {
                                        best = dist;
                                        idx = i;
                                    }
                                }
                            }
                            p->targetItem = idx == -1 ? p->targetItem : idx;
                            p->target = lbl_1_data_5A8[p->targetItem];
                            p->comState = 1;
                            p->comTimer = 0;
                            p->comWait = 180;
                        } else {
                            stick.x = stick.y = stick.z = 0.0f;
                            p->comTimer++;
                        }
                        break;
                    case 1:
                        items = lbl_1_bss_A54->data;
                        minDist = 10000.0f;
                        for (i = 0, sel = -1; i < M710_ITEM_NUM; i++) {
                            if (items->item[i].state == 1 || items->item[i].state == 2) {
                                PSVECSubtract(&lbl_1_data_5A8[i], &p->pos, &d1);
                                dist = PSVECMag(&d1) < FLT_MIN ? FLT_MIN : PSVECMag(&d1);
                                if (dist < minDist) {
                                    minDist = dist;
                                    sel = i;
                                }
                            }
                        }
                        p->targetItem = sel == -1 ? p->targetItem : sel;
                        p->target = lbl_1_data_5A8[p->targetItem];
                        PSVECSubtract(&p->target, &p->pos, &d);
                        if (PSVECMag(&d) < 31.25f) {
                            p->comState = 0;
                            p->comTimer = 0;
                            p->comWait = (3 - p->dif) * 60
                                + ((p->dif == 3) ? 0 : 30)
                                + ((p->dif == 2 || p->dif == 3) ? 0 : 25)
                                + ((p->dif == 1 || p->dif == 2 || p->dif == 3) ? 0 : 25)
                                + frandmod(20);
                            stick.x = stick.y = stick.z = 0.0f;
                        } else {
                            attract = 0.0f;
                            attractExp = 1.0f;
                            repel = 13000.0f;
                            repelExp = 2.5f;
                            for (i = 0; i < M710_ITEM_NUM; i++) {
                                if (items->item[i].state == 1 || items->item[i].state == 2) {
                                    PSVECSubtract(&lbl_1_data_5A8[i], &p->pos, &d);
                                    near = PSVECMag(&d) / 100.0f;
                                    near = -attract / pow(near, attractExp) + repel / pow(near, repelExp);
                                    PSVECScale(&d, &d, near);
                                    PSVECAdd(&stick, &d, &stick);
                                }
                            }
                            attract = 1000.0f;
                            attractExp = 1.5f;
                            repel = 1000.0f;
                            repelExp = 3.0f;
                            for (i = 0; i < 4; i++) {
                                M710PLAYER *q = lbl_1_bss_E0[i]->data;

                                if (i != p->no) {
                                    PSVECSubtract(&q->pos, &p->pos, &d);
                                    near = PSVECMag(&d) / 100.0f;
                                    near = -attract / pow(near, attractExp) + repel / pow(near, repelExp);
                                    PSVECScale(&d, &d, near);
                                    PSVECAdd(&stick, &d, &stick);
                                }
                            }
                            if (fabs(stick.x) < 1.1754943508222875e-41 && fabs(stick.z) < 1.1754943508222875e-41) {
                                stick.x = stick.y = stick.z = 0.0f;
                            } else {
                                PSVECNormalize(&stick, &stick);
                                PSVECScale(&stick, &stick, 10.0f);
                            }
                        }
                        break;
                }
            }
            p->move = stick;
            len = stick.x * stick.x + stick.z * stick.z;
            if (len >= FLT_MIN) {
                PSVECNormalize(&stick, &dir);
                if (dir.z > 1.0f) {
                    dir.z = 1.0f;
                } else if (dir.z < -1.0f) {
                    dir.z = -1.0f;
                }
                ang = acos(dir.z);
                if (dir.x < 0.0f) {
                    ang = -ang;
                }
                p->rot.y = 57.29578f * ang;
            }
            if (FLT_MIN <= len && len < 25.0) {
                p->state = 1;
            } else if (len >= 25.0) {
                p->state = 2;
            } else {
                p->state = 0;
            }
            if (p->iscom == 0) {
                if (HuPadBtn[p->padNo] & 0x100) {
                    p->state = 3;
                }
            } else if (g->state == 2) {
                if (p->atkTimer == p->atkWait) {
                    p->state = 3;
                    p->atkTimer = 0;
                    p->atkWait = (3 - p->dif) * 20 + frandmod(15);
                } else {
                    p->atkTimer++;
                }
            } else if (g->state == 1) {
                p->atkTimer = 0;
            }
            break;
        case 6:
        case 7:
            if (p->curMot != p->mot[0]) {
                p->state = 0;
            }
            obj->objFunc = fn_1_3768;
            break;
    }
    MgScoreValueIntSet(p->scoreDisp, p->score);
    switch (p->state) {
        case 0:
            if (p->curMot != p->mot[0]) {
                CharMotionShiftSet(p->charNo, p->mot[0], 0.0f, 4.0f, M710_MOTATTR_LOOP);
                p->curMot = p->mot[0];
            }
            break;
        case 1:
            if (p->curMot != p->mot[1]) {
                CharMotionShiftSet(p->charNo, p->mot[1], 0.0f, 4.0f, M710_MOTATTR_LOOP);
                p->curMot = p->mot[1];
            }
            break;
        case 2:
            if (p->curMot != p->mot[2]) {
                CharMotionShiftSet(p->charNo, p->mot[2], 0.0f, 4.0f, M710_MOTATTR_LOOP);
                p->curMot = p->mot[2];
            }
            break;
        case 3:
            obj->objFunc = fn_1_3368;
            break;
        case 6:
            p->timer = 0;
            obj->objFunc = fn_1_30FC;
            break;
    }
    if (p->state != 3) {
        Hu3DModelRotSetV(p->mdl, &p->rot);
    }
    Hu3DModelObjPosGet(p->mdl, lbl_1_data_24C, &hook);
    hook.y += 25.0;
    Hu3DModelPosSetV(p->mdlC, &hook);
}

/* Character knocked down: 6 stumble, 7 lie on the ground, 8 get up. */
void fn_1_30FC(OMOBJ *obj)
{
    M710PLAYER *p = obj->data;
    M710GAME *g = lbl_1_bss_F4->data;
    Vec hook;

    switch (p->state) {
        case 6:
            if (p->timer == 10) {
                p->state = 7;
                p->timer = 0;
                p->timerMax = 130;
                if (p->curMot != p->mot[4]) {
                    CharMotionShiftSet(p->charNo, p->mot[4], 0.0f, 4.0f, M710_MOTATTR_LOOP);
                    p->curMot = p->mot[4];
                }
                _CharFXPlay(p->charNo, 510, 0);
            } else if (p->timer == 0) {
                if (p->curMot != p->mot[0]) {
                    CharMotionShiftSet(p->charNo, p->mot[0], 0.0f, 4.0f, M710_MOTATTR_LOOP);
                    p->curMot = p->mot[0];
                }
                p->timer++;
            } else {
                p->timer++;
            }
            break;
        case 7:
            if (g->state != 4 && g->state != 3) {
                if (p->timer >= p->timerMax) {
                    p->timer = 0;
                    p->timerMax = 120;
                    p->state = 8;
                    CharMotionShiftSet(p->charNo, p->mot[5], 0.0f, 8.0f, M710_MOTATTR_LOOP);
                    p->curMot = p->mot[5];
                } else {
                    p->timer++;
                }
            }
            break;
        case 8:
            if (p->timer == p->timerMax) {
                p->timer = 0;
                p->state = 0;
                p->atkTimer = 0;
                p->atkWait = 120 - p->dif * 20 + frandmod(10);
                obj->objFunc = fn_1_2528;
            } else {
                p->timer++;
            }
            break;
    }
    Hu3DModelObjPosGet(p->mdl, lbl_1_data_24C, &hook);
    hook.y += 25.0;
    Hu3DModelPosSetV(p->mdlC, &hook);
}

/* Character swinging (A button): COM characters press A by script. */
void fn_1_3368(OMOBJ *obj)
{
    M710PLAYER *p = obj->data;
    M710GAME *g = lbl_1_bss_F4->data;
    Vec hook;
    s16 mdl;
    f32 max;
    s16 old;

    lbl_1_bss_58 = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    if (p->iscom != 0) {
        if (g->state == 2 || g->state == 3 || g->state == 4) {
            HuPadBtn[p->padNo] |= 0x100;
        } else if (p->atkTimer < p->atkWait) {
            HuPadBtn[p->padNo] |= 0x100;
            p->atkTimer++;
        } else {
            HuPadBtn[p->padNo] &= ~0x100;
        }
    }
    if (lbl_1_bss_58 >= 6) {
        HuPadBtn[p->padNo] &= ~0x100;
    }
    switch (p->state) {
        case 3:
            p->timer = 0;
            p->state = 4;
            if (p->curMot != p->mot[3]) {
                CharMotionShiftSet(p->charNo, p->mot[3], 0.0f, 4.0f, M710_MOTATTR_LOOP);
                p->curMot = p->mot[3];
            }
            Hu3DModelAttrReset(p->mdl, 0x40000005);
            break;
        case 4:
            max = Hu3DMotionMaxTimeGet(p->mdl);
            old = p->timer++;
            if ((f32)old <= max || (HuPadBtn[p->padNo] & 0x100)) {
                mdl = p->mdl;
                max = Hu3DMotionMaxTimeGet(mdl);
                if (Hu3DData[mdl].motWork.speed + Hu3DMotionTimeGet(mdl) >= max) {
                    Hu3DModelAttrSet(p->mdl, 0x40000002);
                }
            } else if (g->state == 4) {
                p->timerMax = 0;
                p->timer = 0;
                p->state = 0;
                p->atkTimer = 0;
                p->atkWait = 120 - p->dif * 20 + frandmod(10);
                obj->objFunc = fn_1_2528;
            } else {
                p->timer = 0;
                p->timerMax = Hu3DMotionMaxTimeGet(p->mdl);
                p->state = 5;
                Hu3DModelAttrSet(p->mdl, 0x40000004);
                Hu3DModelAttrReset(p->mdl, 0x40000003);
            }
            break;
        case 5:
            old = p->timer++;
            if (old >= p->timerMax) {
                p->timerMax = 0;
                p->timer = 0;
                p->state = 0;
                p->atkTimer = 0;
                p->atkWait = 120 - p->dif * 20 + frandmod(10);
                obj->objFunc = fn_1_2528;
            } else if (HuPadBtn[p->padNo] & 0x100) {
                p->state = 3;
            }
            break;
    }
    Hu3DModelObjPosGet(p->mdl, lbl_1_data_24C, &hook);
    hook.y += 25.0;
    Hu3DModelPosSetV(p->mdlC, &hook);
}

static inline void M710MotSet(M710PLAYER *p, s32 no)
{
    if (p->curMot != p->mot[no]) {
        CharMotionSet(p->charNo, p->mot[no]);
        p->curMot = p->mot[no];
    }
}

/* Character after the game ended: winner/loser motion. */
void fn_1_3768(OMOBJ *obj)
{
    M710PLAYER *p = obj->data;
    Vec hook;

    lbl_1_bss_58 = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    if (lbl_1_bss_58 == 7 && lbl_1_bss_4 >= 60 && p->curMot != p->mot[6]) {
        M710MotSet(p, 6);
    }
    if (lbl_1_bss_58 <= 6) {
        Hu3DModelObjPosGet(p->mdl, lbl_1_data_24C, &hook);
        hook.y += 25.0;
        Hu3DModelPosSetV(p->mdlC, &hook);
    }
}

/* Camera object init. */
void fn_1_3844(OMOBJ *obj)
{
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 20.0f, 20.0f, 40000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    CZoom = lbl_1_data_1D8[0].zoom;
    Center.x = lbl_1_data_1D8[0].center.x;
    Center.y = lbl_1_data_1D8[0].center.y;
    Center.z = lbl_1_data_1D8[0].center.z;
    CRot.x = lbl_1_data_1D8[0].rot.x;
    CRot.y = lbl_1_data_1D8[0].rot.y;
    CRot.z = lbl_1_data_1D8[0].rot.z;
    omOutView(NULL);
    obj->objFunc = fn_1_3968;
}

void fn_1_3968(OMOBJ *obj)
{
    omOutView(NULL);
}

/* Builds every object of the game. */
void ObjectSetup(void)
{
    Vec lightPos = { 0.0f, 1000.0f, 1000.0f };
    Vec lightAim = { 0.0f, -1.0f, -1.0f };
    OMOBJ *obj;
    M710PLAYER *p;
    HU3D_LIGHTID light;
    s32 i;

    lbl_1_bss_F8 = omInitObjMan(200, 0x2000);
    omGameSysInit(lbl_1_bss_F8);
    lbl_1_bss_F4 = omAddObjEx(lbl_1_bss_F8, 101, 0, 0, 1, fn_1_C58);
    lbl_1_bss_F4->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M710GAME), HU_MEMNUM_OVL);
    for (i = 0; i < 4; i++) {
        obj = omAddObjEx(lbl_1_bss_F8, 100, 0, 0, 4, fn_1_1D64);
        lbl_1_bss_E0[i] = obj;
        obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M710PLAYER), HU_MEMNUM_OVL);
        p = obj->data;
        p->no = i;
        obj->work[0] = i;
        p->charNo = GwPlayerConf[p->no].charNo;
        p->grp = GwPlayerConf[p->no].grp;
        p->padNo = GwPlayerConf[p->no].padNo;
        p->iscom = GwPlayerConf[p->no].iscom;
        p->dif = GwPlayerConf[p->no].dif;
    }
    fn_1_728C();
    lbl_1_bss_F0 = omAddObjEx(lbl_1_bss_F8, 0x7FDA, 0, 0, -1, fn_1_3844);
    lbl_1_bss_F0->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x1C, HU_MEMNUM_OVL);
    fn_1_7F08();
    fn_1_5FAC();
    fn_1_6E4C();
    lbl_1_bss_DC = omAddObjEx(lbl_1_bss_F8, 106, 0, 0, -1, fn_1_4CC);
    fn_1_601C();
    fn_1_61FC();
    Hu3DLighInit();
    light = Hu3DGLightCreate(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    Hu3DGLightPosAimSetV(light, &lightPos, &lightAim);
    Hu3DGLightStaticSet(light, 1);
    Hu3DGLightInfinitytSet(light);
    Hu3DGLightColorSet(light, 192, 192, 192, 255);
    frandom(OSGetTime() & 0xFFFFFFFF);
    MgSeqCreate(&lbl_1_data_224);
}

/* MgSeq init. */
void fn_1_3C6C(s16 mode, s16 frame)
{
    lbl_1_bss_C = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M710RUMBLE), HU_MEMNUM_OVL);
    MgSeqModeNext();
}

/* MgSeq fade in: scripted intro of the game manager. */
void fn_1_3CA8(s16 mode, s16 frame)
{
    M710GAME *g = lbl_1_bss_F4->data;

    if (frame == 0) {
        g->state = 0;
    } else if (frame == 60) {
        fn_1_924(0, 10, 10, 3);
        g->state = 2;
    } else if (frame == 120) {
        fn_1_924(1, 1, 1, 30);
        g->state = 4;
        if (lbl_1_bss_5C[1].count < 3) {
            lbl_1_bss_5C[1].x[lbl_1_bss_5C[1].count] = 0.0f;
            lbl_1_bss_5C[1].z[lbl_1_bss_5C[1].count] = 0.0f;
            lbl_1_bss_5C[1].count++;
        }
    } else if (frame == 180) {
        g->state = 1;
    } else if (frame == 179) {
        g->timer = 0;
        g->timerMax = 240;
    }
}

/* MgSeq start. */
void fn_1_3DB8(s16 mode, s16 frame)
{
    if (frame == 0) {
        if (lbl_1_bss_5C[1].handle != -1) {
            HuAudFXStop(lbl_1_bss_5C[1].handle);
        }
        lbl_1_data_210 = HuAudBGMPlay(53);
    }
}

/* MgSeq main: empty, the objects run the game and the 30 second timer ends it. */
void fn_1_3E0C(s16 mode, s16 frame)
{
}

/* MgSeq finish. */
void fn_1_3E10(s16 mode, s16 frame)
{
    if (frame == 0) {
        HuAudSStreamFadeOut(lbl_1_data_210, 1000);
        if (lbl_1_bss_5C[1].handle != -1) {
            HuAudFXStop(lbl_1_bss_5C[1].handle);
        }
    }
}

void fn_1_3E64(s16 mode, s16 frame)
{
}

void fn_1_3E68(s16 mode, s16 frame)
{
}

/* MgSeq fade out. */
void fn_1_3E6C(s16 mode, s16 frame)
{
    if (frame >= 60) {
        MgSeqModeNext();
    }
}

/* MgSeq close: stops audio and leaves the minigame. */
void fn_1_3E98(s16 mode, s16 frame)
{
    s32 i;

    HuAudSStreamFadeOut(lbl_1_data_210, 1000);
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_5C[i].handle != -1) {
            HuAudFXFadeOut(lbl_1_bss_5C[i].handle, 1000);
        }
    }
    HuPadRumbleAllStop();
    MgSeqModeNext();
    omOvlReturnEx(1, 1);
}

/* Mode hook (MGSEQ_MODE_START_END): shows the score boxes. */
void fn_1_3F1C(s16 mode, s16 frame)
{
    MgScoreBoxDispSet(((M710PLAYER *)lbl_1_bss_E0[0]->data)->scoreBox, 1);
    MgScoreBoxDispSet(((M710PLAYER *)lbl_1_bss_E0[1]->data)->scoreBox, 1);
    MgScoreBoxDispSet(((M710PLAYER *)lbl_1_bss_E0[2]->data)->scoreBox, 1);
    MgScoreBoxDispSet(((M710PLAYER *)lbl_1_bss_E0[3]->data)->scoreBox, 1);
    MgScoreDispOn(((M710PLAYER *)lbl_1_bss_E0[0]->data)->scoreDisp);
    MgScoreDispOn(((M710PLAYER *)lbl_1_bss_E0[1]->data)->scoreDisp);
    MgScoreDispOn(((M710PLAYER *)lbl_1_bss_E0[2]->data)->scoreDisp);
    MgScoreDispOn(((M710PLAYER *)lbl_1_bss_E0[3]->data)->scoreDisp);
}

/* Cubic hermite blend of four vectors with weight t. */
void fn_1_4008(Vec *a, Vec *b, Vec *c, Vec *d, f32 t, Vec *out)
{
    Vec tmp;
    f32 tt = t * t;
    f32 s = tt * (3.0f - 2.0f * t);
    f32 u = tt - t;

    PSVECScale(a, out, 1.0f - s);
    PSVECScale(b, &tmp, s);
    PSVECAdd(out, &tmp, out);
    PSVECScale(c, &tmp, (t - 1.0f) * u);
    PSVECAdd(out, &tmp, out);
    PSVECScale(d, &tmp, t * u);
    PSVECAdd(out, &tmp, out);
}

/* Creates count bird models: the first loaded, the rest linked to it. */
void fn_1_413C(M710FLIGHT *list, s16 count)
{
    s32 i;

    for (i = 0; i < count; i++) {
        if (i == 0) {
            list[i].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x590003, HU_MEMNUM_OVL, HEAP_DATA));
        } else {
            list[i].mdl = Hu3DModelLink(list[0].mdl);
        }
        Hu3DModelScaleSet(list[i].mdl, 1.15f, 1.15f, 1.0f);
    }
}

/* Starts a flight from p0 to p1 with end tangents m0/m1 over frames. */
void fn_1_41E4(M710FLIGHT *f, Vec *p0, Vec *p1, Vec *m0, Vec *m1, s16 frames)
{
    Hu3DModelAttrSet(f->mdl, 0x40000001);
    Hu3DMotionTimeSet(f->mdl, (u32)frandmod(4));
    f->state = 1;
    f->p0 = *p0;
    f->p1 = *p1;
    f->m0 = *m0;
    f->m1 = *m1;
    f->pos = f->p0;
    f->cur = f->m0;
    Hu3DModelPosSetV(f->mdl, &f->pos);
    f->rot.x = f->rot.z = 0.0f;
    f->rot.y = (p1->x - p0->x > 0.0) ? 0.0 : 180.0;
    Hu3DModelRotSetV(f->mdl, &f->rot);
    f->t = 0;
    f->tMax = frames;
    f->wait = 0;
    f->waitMax = 0;
}

/* Continues a flight from the current position to a new point. */
void fn_1_4378(M710FLIGHT *f, Vec *p1, Vec *m1, s16 frames)
{
    f->p0 = f->pos;
    f->m0 = f->m1;
    f->p1 = *p1;
    f->m1 = *m1;
    f->t = 0;
    f->tMax = frames;
    f->pos = f->p0;
    f->cur = f->m0;
    Hu3DModelPosSetV(f->mdl, &f->pos);
    f->rot.x = f->rot.z = 0.0f;
    f->rot.y = (f->p1.x - f->p0.x > 0.0) ? 0.0 : 180.0;
    Hu3DModelRotSetV(f->mdl, &f->rot);
}

/* One step along the hermite path. */
static inline void M710FlightStep(M710FLIGHT *f)
{
    Vec tmp;
    f32 t;
    f32 s;
    f32 tt;
    f32 u;

    t = (f32)f->t / (f32)f->tMax;
    tt = t * t;
    s = tt * (3.0f - 2.0f * t);
    u = tt - t;

    PSVECScale(&f->p0, &f->pos, 1.0f - s);
    PSVECScale(&f->p1, &tmp, s);
    PSVECAdd(&f->pos, &tmp, &f->pos);
    PSVECScale(&f->m0, &tmp, (t - 1.0f) * u);
    PSVECAdd(&f->pos, &tmp, &f->pos);
    PSVECScale(&f->m1, &tmp, t * u);
    PSVECAdd(&f->pos, &tmp, &f->pos);
    Hu3DModelPosSetV(f->mdl, &f->pos);
    f->t++;
}

void fn_1_44A0(M710FLIGHT *f)
{
    M710FlightStep(f);
}

/* Bird flock init: random sky points, bird models and flight paths. Keeps rolling until every character is
 * the victim of at least 8 birds. */
void fn_1_460C(OMOBJ *obj)
{
    s32 i;
    s32 cnt[4];
    M710FLIGHT *f;
    s32 n;
    M710FLIGHT *flights = obj->data;

    for (i = 0; i < M710_FLIGHT_NUM; i++) {
        lbl_1_bss_104[i].x = 1400.0f * frandf() - 700.0f;
        lbl_1_bss_104[i].y = 500.0f + 350.0f * frandf();
        lbl_1_bss_104[i].z = 500.0f + -1000.0f * frandf();
    }
    fn_1_413C(flights, M710_FLIGHT_NUM);
    do {
        cnt[0] = cnt[1] = cnt[2] = cnt[3] = n = 0;
        for (i = 0; i < M710_FLIGHT_NUM; i++) {
            Vec zeroA = { 0.0f, 0.0f, 0.0f };
            Vec zeroB = { 0.0f, 0.0f, 0.0f };

            f = &flights[i];

            f->side = i % 2;
            f->lane = frandmod(14);
            if (f->side == 0) {
                f->p0 = lbl_1_data_260[f->lane];
                f->p1 = lbl_1_data_260[f->lane];
            } else {
                f->p0 = lbl_1_data_308[f->lane];
                f->p1 = lbl_1_data_308[f->lane];
            }
            fn_1_41E4(f, &f->p0, &f->p1, &zeroA, &zeroB, frandmod(60) + 30);
            f->state = 0;
            if ((u32)frandmod(M710_FLIGHT_NUM) < 40) {
                f->victim = frandmod(4);
                cnt[f->victim]++;
            } else {
                f->victim = -1;
            }
            if ((u32)frandmod(M710_FLIGHT_NUM) < 10 && f->victim != -1) {
                f->p0 = lbl_1_data_3BC;
                f->p1 = lbl_1_data_3BC;
                f->p1.x -= frandf();
                fn_1_41E4(f, &f->p0, &f->p1, &zeroA, &zeroB, frandmod(60) + 30);
                f->state = 4;
                n++;
            }
        }
    } while (cnt[0] < 8 || cnt[1] < 8 || cnt[2] < 8 || cnt[3] < 8 || n < 5);
    for (i = 0; i < M710_FLIGHT_NUM; flights++, i++) {
        if (flights->state == 4) {
            Hu3DModelAttrSet(flights->mdl, 1);
        }
    }
    obj->objFunc = fn_1_4C5C;
}

/* Random offset in [-range/2, range/2). */
static inline f32 M710RandOfs(f64 range)
{
    return range * (frandf() - 0.5);
}

/* Bird flock update. States: 0 hidden, 1 flying about, 2 flying home, 3 diving at a character, 4 end flyby. */
void fn_1_4C5C(OMOBJ *obj)
{
    s16 frames;
    M710PLAYER *p[4];
    M710FLIGHT *f;
    s32 i;
    s32 j;
    M710FLIGHT *flights = obj->data;
    M710GAME *g = lbl_1_bss_F4->data;
    s32 idx;

    for (j = 0; j < 4; j++) {
        p[j] = lbl_1_bss_E0[j]->data;
    }
    lbl_1_bss_58 = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    for (i = 0; i < M710_FLIGHT_NUM; i++) {
        f = &flights[i];
        switch (f->state) {
            case 1:
                if (f->t < f->tMax) {
                    fn_1_44A0(f);
                } else {
                    Vec d;

                    PSVECSubtract(&lbl_1_bss_104[frandmod(M710_FLIGHT_NUM)], &f->p1, &d);
                    frames = frandmod(60) + 30;
                    fn_1_4378(f, &lbl_1_bss_104[frandmod(M710_FLIGHT_NUM)], &d, frames);
                }
                if (f->victim != -1) {
                    for (j = 0; j < 4; j++) {
                        idx = frandmod(10) + 10;
                        if (p[j]->state == 6 && j == f->victim) {
                            Vec tgt;
                            Vec d;

                            Hu3DModelPosGet(((M710PLAYER *)lbl_1_bss_E0[f->victim]->data)->mdl, &tgt);
                            tgt.y += CharModelHeightGet(((M710PLAYER *)lbl_1_bss_E0[f->victim]->data)->charNo);
                            tgt.x += M710RandOfs(50.0);
                            tgt.y += M710RandOfs(50.0);
                            PSVECSubtract(&tgt, &f->p1, &d);
                            f->state = 3;
                            fn_1_4378(f, &tgt, &d, idx);
                        }
                    }
                }
                if (g->state != 4 && g->state != 3) {
                    Vec home;
                    Vec d;

                    {
                        Vec v;

                        if (f->side == 0) {
                            v = lbl_1_data_260[f->lane];
                        } else {
                            v = lbl_1_data_308[f->lane];
                        }
                        home = v;
                    }
                    PSVECSubtract(&home, &f->p1, &d);
                    f->state = 2;
                    frames = frandmod(60) + 30;
                    fn_1_4378(f, &home, &d, frames);
                }
                break;
            case 3:
                if (f->t < f->tMax) {
                    fn_1_44A0(f);
                } else {
                    Vec tgt;
                    Vec d;

                    Hu3DModelPosGet(((M710PLAYER *)lbl_1_bss_E0[f->victim]->data)->mdl, &tgt);
                    tgt.y += CharModelHeightGet(((M710PLAYER *)lbl_1_bss_E0[f->victim]->data)->charNo);
                    tgt.x += M710RandOfs(200.0);
                    tgt.y += M710RandOfs(200.0);
                    tgt.z += M710RandOfs(200.0);
                    PSVECSubtract(&tgt, &f->p1, &d);
                    frames = frandmod(10) + 10;
                    fn_1_4378(f, &tgt, &d, frames);
                }
                if (g->state != 4 && g->state != 3 && f->wait == 0) {
                    f->waitMax = 130;
                }
                if (g->state != 4 && g->state != 3) {
                    if (f->wait >= f->waitMax) {
                        Vec home;
                        Vec d;

                        f->wait = 0;
                        {
                        Vec v;

                        if (f->side == 0) {
                            v = lbl_1_data_260[f->lane];
                        } else {
                            v = lbl_1_data_308[f->lane];
                        }
                        home = v;
                    }
                        PSVECSubtract(&home, &f->p1, &d);
                        f->state = 2;
                        frames = frandmod(60) + 30;
                        fn_1_4378(f, &home, &d, frames);
                        if (lbl_1_bss_5C[1].handle != -1) {
                            HuAudFXStop(lbl_1_bss_5C[1].handle);
                        }
                    } else {
                        f->wait++;
                    }
                }
                break;
            case 2:
                if (f->t < f->tMax) {
                    fn_1_44A0(f);
                } else {
                    Hu3DModelAttrSet(f->mdl, 1);
                    f->p0 = f->pos;
                    f->m0 = f->m1;
                    f->t = 0;
                    f->tMax = 0;
                    f->pos = f->p0;
                    f->cur = f->m0;
                    Hu3DModelPosSetV(f->mdl, &f->pos);
                    f->rot.x = f->rot.z = 0.0f;
                    f->rot.y = (f->p1.x - f->p0.x > 0.0) ? 0.0 : 180.0;
                    Hu3DModelRotSetV(f->mdl, &f->rot);
                    f->state = 0;
                }
                break;
            case 0:
                if (g->state == 4 || g->state == 3) {
                    Vec d;

                    PSVECSubtract(&lbl_1_bss_104[frandmod(M710_FLIGHT_NUM)], &f->p1, &d);
                    Hu3DModelAttrReset(f->mdl, 1);
                    frames = frandmod(60) + 30;
                    fn_1_4378(f, &lbl_1_bss_104[frandmod(M710_FLIGHT_NUM)], &d, frames);
                    f->m0 = d;
                    f->state = 1;
                }
                break;
            case 4:
                if (lbl_1_bss_58 == 7 && lbl_1_bss_4 == 60) {
                    Hu3DModelAttrReset(f->mdl, 1);
                    Hu3DModelScaleSet(f->mdl, 0.9f, 0.9f, 0.9f);
                }
                if (f->t < f->tMax) {
                    if (lbl_1_bss_58 >= 7) {
                        fn_1_44A0(f);
                    }
                } else {
                    Vec tgt;
                    Vec d;
                    s32 n;

                    n = frandmod(12) + 12;
                    Hu3DModelPosGet(((M710SHIP *)lbl_1_bss_9C8->data)->mdlB, &tgt);
                    tgt.y = tgt.y + (50.0f + M710RandOfs(200.0));
                    PSVECSubtract(&tgt, &f->p1, &d);
                    fn_1_4378(f, &tgt, &d, n);
                }
                break;
        }
    }
}

/* Creates the bird flock object. */
void fn_1_5FAC(void)
{
    lbl_1_bss_100 = omAddObjEx(lbl_1_bss_F8, 104, 0, 0, 3, fn_1_460C);
    lbl_1_bss_100->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M710FLIGHT) * M710_FLIGHT_NUM, HU_MEMNUM_OVL);
}

#pragma optimization_level 0
/* Smoke particles shown while characters are shaken. */
void fn_1_601C(void)
{
    HU3D_PARTICLE *par;
    HU3D_PARTICLE_DATA *data;
    ANIMDATA *anim;
    s32 i;

    lbl_1_bss_9B0.timer = lbl_1_bss_9B0.timerMax = 0;
    lbl_1_bss_9B0.count = 4;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x59000F, HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_9B0.speed = HuMemDirectMallocNum(HEAP_SYSTEM, lbl_1_bss_9B0.count * 4, HU_MEMNUM_OVL);
    lbl_1_bss_9B0.mdl = Hu3DParticleCreate(anim, lbl_1_bss_9B0.count);
    Hu3DParticleHookSet(lbl_1_bss_9B0.mdl, fn_1_63E4);
    Hu3DParticleBlendModeSet(lbl_1_bss_9B0.mdl, 0);
    lbl_1_bss_9B0.scaleMax = 100.0f;
    lbl_1_bss_9B0.scaleMin = 70.0f;
    Hu3DModelLayerSet(lbl_1_bss_9B0.mdl, 0);
    Hu3DModelCameraSet(lbl_1_bss_9B0.mdl, 1);
    Hu3DModelAttrSet(lbl_1_bss_9B0.mdl, 2);
    par = *(HU3D_PARTICLE **)((u8 *)Hu3DData + lbl_1_bss_9B0.mdl * sizeof(HU3D_MODEL) + 0x120);
    par->emitCnt = 0;
    par->work = lbl_1_bss_9B0.speed;
    par->count = 0;
    for (i = 0, data = par->data; i < par->maxCnt; i++, data++) {
        data->scale = 0.0f;
        data->time = 0;
    }
}
#pragma optimization_level 4

#pragma optimization_level 0
void fn_1_61FC(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        fn_1_6240(i, 1);
    }
}
#pragma optimization_level 4

#pragma optimization_level 0
/* Spawns the smoke particle that follows character parManId. */
void fn_1_6240(s32 parManId, s16 time)
{
    f32 *speed;
    Vec zeroA = { 0.0f, 0.0f, 0.0f };
    Vec zeroB = { 0.0f, 0.0f, 0.0f };
    f32 zero = 0.0f;
    GXColor col = { 255, 255, 255, 255 };
    HU3D_MODEL *model;
    HU3D_PARTICLE *par;
    HU3D_PARTICLE_DATA *data;
    s32 i;

    model = &Hu3DData[lbl_1_bss_9B0.mdl];
    par = (HU3D_PARTICLE *)*(void **)((u8 *)model + 0x120);
    speed = par->work; /* unused; the original loads it too (copied from fn_1_63E4) */
    for (i = 0, data = par->data; i < par->maxCnt; i++, data++) {
        if (data->time == 0) {
            data->pos = zeroB;
            data->vel = zeroA;
            data->accel = zeroB;
            data->scaleBase = data->colorIdx = data->speedDecay = 0.0f;
            data->color = col;
            data->scale = zero;
            data->time = time;
            data->parManId = parManId;
            par->emitCnt = i;
            break;
        }
    }
}
#pragma optimization_level 4

#pragma optimization_level 0
/* Particle hook: keeps the smoke on its character and pulses its size. */
void fn_1_63E4(HU3D_MODEL *model, HU3D_PARTICLE *par, Mtx mtx)
{
    f32 *speed = par->work;
    M710GAME *g = lbl_1_bss_F4->data;
    M710PLAYER *p;
    HU3D_PARTICLE_DATA *data;
    s32 i;

    if (g->rumble == 0) {
        for (i = 0, data = par->data; i < par->maxCnt; i++, data++) {
            p = lbl_1_bss_E0[data->parManId]->data;
            data->pos = p->pos;
            data->pos.y = 50.0 + CharModelHeightGet(p->charNo);
            if (p->stunned != 0 && lbl_1_bss_9B0.timer < lbl_1_bss_9B0.timerMax) {
                if (data->color.a + 16 >= 255) {
                    data->color.a = 255;
                } else {
                    data->color.a += 16;
                }
                if (data->time == 1) {
                    data->time = 2;
                }
            } else {
                data->time = 1;
                if (data->color.a - 48 <= 0) {
                    data->color.a = 0;
                } else {
                    data->color.a -= 48;
                }
            }
            data->scale += speed[0];
            if (data->scale <= lbl_1_bss_9B0.scaleMin) {
                data->scale = lbl_1_bss_9B0.scaleMin;
                speed[i] = 3.0f;
            }
            if (data->scale >= lbl_1_bss_9B0.scaleMax) {
                data->scale = lbl_1_bss_9B0.scaleMax;
                speed[i] = -3.0f;
            }
            data->color.r = data->color.g = data->color.b = 255;
        }
        lbl_1_bss_9B0.timer += (lbl_1_bss_9B0.timer < lbl_1_bss_9B0.timerMax) ? 1 : 0;
    }
}
#pragma optimization_level 4

/* Airship init. */
void fn_1_6634(OMOBJ *obj)
{
    M710SHIP *s = obj->data;

    s->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x59000C, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelShadowSet(s->mdl);
    s->mot = Hu3DJointMotion(s->mdl, HuDataSelHeapReadNum(0x59000E, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(s->mdl, s->mot);
    s->curMot = s->mot;
    Hu3DModelAttrSet(s->mdl, 0x40000001);
    s->pos = lbl_1_data_3B0;
    Hu3DModelPosSetV(s->mdl, &s->pos);
    s->state = 1;
    s->mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0x59000D, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelShadowSet(s->mdlB);
    Hu3DModelObjPosGet(s->mdl, lbl_1_data_418, &s->posB);
    s->posB.y += 90.0;
    Hu3DModelRotSet(s->mdlB, -20.0f, 0.0f, 0.0f);
    Hu3DModelPosSetV(s->mdlB, &s->posB);
    s->tMax = 0;
    s->t = 0;
    s->parMan = Hu3DParManCreate(HuSprAnimRead(HuDataSelHeapReadNum(0x2B0009, HU_MEMNUM_OVL, HEAP_DATA)), 30,
        &lbl_1_data_3C8);
    Hu3DParManAttrSet(s->parMan, 0x109);
    Hu3DParticleBlendModeSet(Hu3DParManModelIDGet(s->parMan), 1);
    Hu3DParManLayerSet(s->parMan, 4);
    Hu3DParManVecSet(s->parMan, -1.0f, 0.0f, 0.0f);
    obj->objFunc = fn_1_681C;
}

/* Airship update: crosses the sky left to right and back, again during the ending. */
void fn_1_681C(OMOBJ *obj)
{
    M710SHIP *s = obj->data;
    f32 bob;

    lbl_1_bss_58 = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    if ((u32)(lbl_1_bss_58 - 5) <= 1 || (lbl_1_bss_58 == 7 && lbl_1_bss_4 < 60)) {
        switch (s->state) {
            case 1:
                Hu3DModelRotGet(s->mdlB, &s->rot);
                s->rot.y = -90.0f;
                Hu3DModelRotSetV(s->mdlB, &s->rot);
                Hu3DModelRotGet(s->mdl, &s->rot);
                s->rot.y = -90.0f;
                Hu3DModelRotSetV(s->mdl, &s->rot);
                s->from = lbl_1_data_3B0;
                s->to = lbl_1_data_3BC;
                PSVECSubtract(&s->to, &s->from, &s->delta);
                s->t = 0;
                s->tMax = 360;
                s->state = 0;
                break;
            case 2:
                Hu3DModelRotGet(s->mdlB, &s->rot);
                s->rot.y = 90.0f;
                Hu3DModelRotSetV(s->mdlB, &s->rot);
                Hu3DModelRotGet(s->mdl, &s->rot);
                s->rot.y = 90.0f;
                Hu3DModelRotSetV(s->mdl, &s->rot);
                s->from = lbl_1_data_3BC;
                s->to = lbl_1_data_3B0;
                PSVECSubtract(&s->to, &s->from, &s->delta);
                s->t = 0;
                s->tMax = 360;
                s->state = 0;
                break;
            case 0:
                s->pos.x = s->posB.x = s->from.x + s->delta.x * ((f32)s->t / (f32)s->tMax);
                Hu3DModelPosSetV(s->mdl, &s->pos);
                Hu3DModelPosSetV(s->mdlB, &s->posB);
                s->t++;
                if (s->t == s->tMax) {
                    if (s->delta.x < 0.0) {
                        s->t = 0;
                        s->state = 2;
                    } else {
                        s->t = 0;
                        s->state = 1;
                    }
                }
                break;
        }
    }
    if ((lbl_1_bss_58 == 7 && lbl_1_bss_4 >= 60) || lbl_1_bss_58 >= 8) {
        if (lbl_1_bss_58 == 7 && lbl_1_bss_4 == 60) {
            s->from = lbl_1_data_3BC;
            s->to = lbl_1_data_3B0;
            PSVECSubtract(&s->to, &s->from, &s->delta);
            Hu3DModelPosSetV(s->mdl, &s->from);
            Hu3DModelObjPosGet(s->mdl, lbl_1_data_418, &s->posB);
            s->posB.y += 60.0;
            Hu3DModelRotSet(s->mdlB, -20.0f, 0.0f, 0.0f);
            Hu3DModelPosSetV(s->mdlB, &s->posB);
            Hu3DModelRotGet(s->mdlB, &s->rot);
            s->rot.y = 90.0f;
            Hu3DModelRotSetV(s->mdlB, &s->rot);
            Hu3DModelRotGet(s->mdl, &s->rot);
            s->rot.y = 90.0f;
            Hu3DModelRotSetV(s->mdl, &s->rot);
            s->t = 0;
            s->tMax = 240;
            s->state = 3;
        }
        if (lbl_1_bss_58 == 7 && lbl_1_bss_4 == 120) {
            s->state = 0;
        }
        if (s->state == 0) {
            s->pos.x = s->posB.x = s->from.x + s->delta.x * ((f32)s->t / (f32)s->tMax);
            Hu3DModelPosSetV(s->mdl, &s->pos);
            Hu3DModelPosSetV(s->mdlB, &s->posB);
            Hu3DParManPosSet(s->parMan, s->pos.x - 20.0, 80.0 + s->pos.y, s->pos.z);
            Hu3DParManAttrReset(s->parMan, 1);
            s->t++;
            if (s->t == s->tMax) {
                if (s->delta.x < 0.0) {
                    s->t = 0;
                    s->state = 2;
                } else {
                    s->t = 0;
                    s->state = 1;
                }
            }
        }
    }
    Hu3DModelPosGet(s->mdlB, &s->posB);
    bob = 4.0 * sin(2.0f * (f32)(M_PI * (2.0f * (Hu3DMotionTimeGet(s->mdl) / Hu3DMotionMaxTimeGet(s->mdl)))) - 1.5707963267948966);
    s->posB.y += bob;
    Hu3DModelPosSetV(s->mdlB, &s->posB);
}

void fn_1_6E4C(void)
{
    lbl_1_bss_9C8 = omAddObjEx(lbl_1_bss_F8, 105, 0, 0, 5, fn_1_6634);
    lbl_1_bss_9C8->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M710SHIP), HU_MEMNUM_OVL);
}

/* Stage init: stage model, shadow maps and the flashing light models. */
void fn_1_6EBC(OMOBJ *obj)
{
    M710STAGE *s = obj->data;
    Vec shadowPos;
    Vec shadowUp;
    Vec shadowTarget;

    s->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x590000, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_430);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_440);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_450);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_464);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_474);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_484);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_494);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_4A4);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_4B4);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_4C4);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_4D4);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_4E4);
    Hu3DModelShadowMapObjSet(s->mdl, lbl_1_data_4F4);
    s->mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0x590002, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(s->mdlB, 0x40000001);
    Hu3DModelAttrSet(s->mdlB, 0x40000002);
    s->mdlC = Hu3DModelCreate(HuDataSelHeapReadNum(0x590004, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(s->mdlC, 0x40000001);
    s->fadeMax = 0;
    s->fade = 0;
    s->flashMax = 0;
    s->offTime = 0;
    s->onTime = 0;
    shadowPos.x = 0.0f;
    shadowPos.y = 10000.0f;
    shadowPos.z = 0.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTarget.x = 0.0f;
    shadowTarget.y = 0.0f;
    shadowTarget.z = -410.0f;
    Hu3DShadowCreate(13.5f, 5000.0f, 13000.0f);
    Hu3DShadowSizeSet(480);
    Hu3DShadowTPLvlSet(0.4f);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    obj->objFunc = fn_1_7108;
}

/* Stage update: flashes the light model while an event is running and queues its sound. */
void fn_1_7108(OMOBJ *obj)
{
    M710STAGE *s = obj->data;
    s32 phase;

    if (s->flashMax > 0) {
        if (s->fade >= s->flashMax) {
            Hu3DModelAttrSet(s->mdlB, 0x40000002);
            Hu3DMotionTimeSet(s->mdlB, 0.0f);
            s->flashMax = 0;
        } else {
            phase = (s16)(s->fade % (s->onTime + s->offTime));
            if (phase == 0) {
                Hu3DModelAttrReset(s->mdlB, 0x40000002);
                if (s->onTime == 10) {
                    if (lbl_1_bss_5C[0].count < 3) {
                        lbl_1_bss_5C[0].x[lbl_1_bss_5C[0].count] = 0.0f;
                        lbl_1_bss_5C[0].z[lbl_1_bss_5C[0].count] = 0.0f;
                        lbl_1_bss_5C[0].count++;
                    }
                } else if (s->onTime == 1) {
                    if (Hu3DMotionTimeGet(s->mdlB) == 0.0f) {
                        if (lbl_1_bss_5C[0].count < 3) {
                            lbl_1_bss_5C[0].x[lbl_1_bss_5C[0].count] = 0.0f;
                            lbl_1_bss_5C[0].z[lbl_1_bss_5C[0].count] = 0.0f;
                            lbl_1_bss_5C[0].count++;
                        }
                    }
                }
            } else if (phase == s->onTime) {
                Hu3DModelAttrSet(s->mdlB, 0x40000002);
            }
            s->fade++;
        }
    }
}

void fn_1_728C(void)
{
    lbl_1_bss_9D0 = omAddObjEx(lbl_1_bss_F8, 102, 0, 0, 0, fn_1_6EBC);
    lbl_1_bss_9D0->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M710STAGE), HU_MEMNUM_OVL);
}

/* Item init: ten syrup drops, each with a falling model, a shadow and a splash model. */
void fn_1_72FC(OMOBJ *obj)
{
    M710ITEM *it;
    Vec v;
    s32 i;
    M710ITEMWORK *w = obj->data;

    w->stageMdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x590001, HU_MEMNUM_OVL, HEAP_DATA));
    for (i = 0; i < M710_ITEM_NUM; i++) {
        it = &w->item[i];
        if (i == 0) {
            it->mdl[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x590009, HU_MEMNUM_OVL, HEAP_DATA));
            it->mdl[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x59000B, HU_MEMNUM_OVL, HEAP_DATA));
            it->mdl[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0x59000A, HU_MEMNUM_OVL, HEAP_DATA));
        } else {
            it->mdl[0] = Hu3DModelLink(w->item[0].mdl[0]);
            it->mdl[1] = Hu3DModelLink(w->item[0].mdl[1]);
            it->mdl[2] = Hu3DModelLink(w->item[0].mdl[2]);
        }
        it->state = 0;
        Hu3DModelAttrSet(it->mdl[0], 1);
        Hu3DModelAttrSet(it->mdl[1], 1);
        Hu3DModelObjPosGet(w->stageMdl, lbl_1_data_580[(u32)i % 10], &v);
        lbl_1_bss_9DC[i] = v;
        Hu3DModelPosSetV(it->mdl[0], &v);
        v.y = 0.0f;
        Hu3DModelPosSetV(it->mdl[2], &v);
        v.y = 2.5f;
        Hu3DModelPosSetV(it->mdl[1], &v);
        Hu3DModelAttrSet(it->mdl[0], 0x40000002);
        Hu3DModelAttrSet(it->mdl[2], 0x40000002);
        it->timer = 0;
        it->timerMax = (s16)(s32)(f64)((u32)frandmod(270) + 30); // MATCH HACK
    }
    obj->objFunc = fn_1_7544;
}

/* Item update. States: 0 wait, 1 telegraph, 2 falling (catchable), 3 landed. */
void fn_1_7544(OMOBJ *obj)
{
    M710ITEM *it;
    Vec hook;
    s32 i;
    s32 j;
    s32 k;
    M710ITEMWORK *w = obj->data;
    M710PLAYER *p[4];
    Vec d;
    s32 cnt;

    for (j = 0; j < 4; j++) {
        p[j] = lbl_1_bss_E0[j]->data;
    }
    lbl_1_bss_58 = MgSeqModeGet();
    if (lbl_1_bss_58 == 5 || lbl_1_bss_58 == 6) {
        if (lbl_1_bss_58 == 6 && lbl_1_bss_9D8 < lbl_1_data_7B0) {
            lbl_1_bss_9D8++;
        }
        for (i = 0; i < M710_ITEM_NUM; i++) {
            it = &w->item[i];
            Hu3DModelObjPosGet(w->stageMdl, lbl_1_data_580[(u32)i % 10], &hook);
            if (lbl_1_bss_58 == 6 && lbl_1_bss_9D8 <= lbl_1_data_7B0) {
                Hu3DModelTPLvlSet(it->mdl[0], 1.0 - (f32)lbl_1_bss_9D8 / (f32)lbl_1_data_7B0);
                if (lbl_1_bss_9D8 == lbl_1_data_7B0) {
                    Hu3DModelAttrSet(it->mdl[0], 1);
                }
            }
            switch (it->state) {
                case 0:
                    if (lbl_1_bss_58 < 7 && it->timer == it->timerMax) {
                        it->state = 1;
                        it->timer = 0;
                        it->timerMax = 60;
                    } else {
                        it->timer++;
                    }
                    break;
                case 1:
                    if (it->timer == 0) {
                        Hu3DModelAttrReset(it->mdl[0], 1);
                        Hu3DModelAttrReset(it->mdl[0], 0x40000002);
                        Hu3DMotionSpeedSet(it->mdl[0], 0.5f);
                        if (lbl_1_bss_58 <= 5) {
                            Hu3DModelAttrReset(it->mdl[1], 1);
                            Hu3DModelTPLvlSet(it->mdl[1], 0.5f);
                        }
                        Hu3DMotionTimeSet(it->mdl[2], 0.0f);
                        Hu3DModelAttrSet(it->mdl[2], 0x40000002);
                        Hu3DModelAttrSet(it->mdl[2], 1);
                        it->timer++;
                    } else if (it->timer == it->timerMax) {
                        it->state = 2;
                        Hu3DModelAttrSet(it->mdl[0], 0x40000002);
                        it->timer = 0;
                        it->timerMax = 75;
                    } else {
                        it->timer++;
                    }
                    break;
                case 2:
                    Hu3DModelPosGet(it->mdl[0], &it->pos);
                    if (it->pos.y >= 0.0f) {
                        if (lbl_1_bss_58 == 5 && it->pos.y <= 150.0f && (Hu3DModelAttrGet(it->mdl[0]) & 1) == 0) {
                            s32 near[4] = { 0, 0, 0, 0 };

                            cnt = 0;
                            for (j = 0; j < 4; j++) {
                                if (p[j]->state != 7 && p[j]->state != 8) {
                                    d = hook;
                                    d.y = 0.0f;
                                    PSVECSubtract(&p[j]->center, &d, &d);
                                    if (PSVECMag(&d) < 81.25) {
                                        near[j] = 1;
                                        cnt++;
                                    }
                                }
                            }
                            if ((s16)cnt == 1) {
                                for (k = 0; k < 4; k++) {
                                    if (near[k] != 0) {
                                        if (lbl_1_bss_58 == 5) {
                                            if (p[k]->score < 99) {
                                                p[k]->score++;
                                            }
                                            MgScoreValueIntSet(p[k]->scoreDisp, p[k]->score);
                                            Hu3DMotionTimeSet(p[k]->mdlB, (p[k]->score * 4 > 60) ? 60 : p[k]->score * 5);
                                            Hu3DModelAttrReset(p[k]->mdlC, 1);
                                            Hu3DMotionTimeSet(p[k]->mdlC, 0.0f);
                                            Hu3DMotionSpeedSet(p[k]->mdlC, 2.0f);
                                            Hu3DModelAttrReset(p[k]->mdlC, 0x40000002);
                                            if (lbl_1_bss_5C[3].count < 3) {
                                                lbl_1_bss_5C[3].x[lbl_1_bss_5C[3].count] = p[k]->pos.x;
                                                lbl_1_bss_5C[3].z[lbl_1_bss_5C[3].count] = p[k]->pos.z;
                                                lbl_1_bss_5C[3].count++;
                                            }
                                        }
                                        Hu3DModelAttrSet(it->mdl[0], 1);
                                        Hu3DModelAttrSet(it->mdl[1], 1);
                                        break;
                                    }
                                }
                            } else if ((s16)cnt > 1) {
                                while (near[k = frandmod(4)] == 0) {
                                }
                                if (lbl_1_bss_58 == 5) {
                                    if (p[k]->score < 99) {
                                        p[k]->score++;
                                    }
                                    MgScoreValueIntSet(p[k]->scoreDisp, p[k]->score);
                                    Hu3DMotionTimeSet(p[k]->mdlB, (p[k]->score * 4 >= 60) ? 60 : p[k]->score * 5);
                                    Hu3DModelAttrReset(p[k]->mdlC, 1);
                                    Hu3DMotionTimeSet(p[k]->mdlC, 0.0f);
                                    Hu3DMotionSpeedSet(p[k]->mdlC, 2.0f);
                                    Hu3DModelAttrReset(p[k]->mdlC, 0x40000002);
                                    if (lbl_1_bss_5C[3].count < 3) {
                                        lbl_1_bss_5C[3].x[lbl_1_bss_5C[3].count] = p[k]->pos.x;
                                        lbl_1_bss_5C[3].z[lbl_1_bss_5C[3].count] = p[k]->pos.z;
                                        lbl_1_bss_5C[3].count++;
                                    }
                                }
                                Hu3DModelAttrSet(it->mdl[0], 1);
                                Hu3DModelAttrSet(it->mdl[1], 1);
                            }
                        }
                        it->pos.y = hook.y * sin(1.5707963267948966 + 1.5707963267948966 * ((f32)it->timer / (f32)it->timerMax));
                        Hu3DModelPosSetV(it->mdl[0], &it->pos);
                        if (lbl_1_bss_58 <= 5) {
                            Hu3DModelTPLvlSet(it->mdl[1], 0.5 + 0.5 * it->timer / it->timerMax);
                        } else {
                            Hu3DModelAttrSet(it->mdl[1], 1);
                        }
                        it->timer++;
                    } else {
                        it->state = 3;
                        it->timer = 0;
                    }
                    break;
                case 3:
                    it->state = 0;
                    Hu3DModelPosSetV(it->mdl[0], &hook);
                    Hu3DMotionTimeSet(it->mdl[0], 0.0f);
                    Hu3DModelAttrSet(it->mdl[0], 0x40000002);
                    if ((Hu3DModelAttrGet(it->mdl[0]) & 1) == 0) {
                        Hu3DModelAttrReset(it->mdl[2], 1);
                        Hu3DModelAttrReset(it->mdl[2], 0x40000002);
                        Hu3DModelAttrSet(it->mdl[0], 1);
                        Hu3DModelAttrSet(it->mdl[1], 1);
                        if (lbl_1_bss_5C[2].count < 3) {
                            lbl_1_bss_5C[2].x[lbl_1_bss_5C[2].count] = it->pos.x;
                            lbl_1_bss_5C[2].z[lbl_1_bss_5C[2].count] = it->pos.z;
                            lbl_1_bss_5C[2].count++;
                        }
                    }
                    it->timer = 0;
                    it->timerMax = (s16)(s32)(f64)((u32)frandmod(270) + 30); // MATCH HACK
                    break;
            }
        }
    } else if (lbl_1_bss_58 == 7 && lbl_1_bss_4 == 0) {
        for (i = 0; i < M710_ITEM_NUM; i++) {
            Hu3DModelAttrSet(w->item[i].mdl[0], 1);
            Hu3DModelAttrSet(w->item[i].mdl[1], 1);
        }
    }
}

void fn_1_7F08(void)
{
    lbl_1_bss_A54 = omAddObjEx(lbl_1_bss_F8, 103, 0, 0, 2, fn_1_72FC);
    lbl_1_bss_A54->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M710ITEMWORK), HU_MEMNUM_OVL);
}
