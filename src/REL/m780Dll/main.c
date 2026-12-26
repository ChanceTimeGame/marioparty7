#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/wipe.h"
#include "game/hu3d.h"
#include "game/hsfformat.h"
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "REL/m780dll.h"

/* m780: 8 players (4 teams of 2 in TAG MATCH mode, or single) each slide a character down a lane.
   Press the button at the right time to launch; the lane that travels furthest (smallest remaining
   distance) wins. Work structs are guesses from field use. */

extern void OSReport(const char *fmt, ...);

/* Per-player work, attached to each of the 8 player objects. */
typedef struct M780Player_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s32 partner;
    /* 0x08 */ s32 charNo;
    /* 0x0C */ s32 grp;
    /* 0x10 */ s32 padNo;
    /* 0x14 */ s32 btnMask;
    /* 0x18 */ s16 model;
    /* 0x1A */ s16 charModel;
    /* 0x1C */ s16 mot[3];
    /* 0x22 */ s16 curMot;
    /* 0x24 */ s16 slot;
    /* 0x28 */ s32 pressed;
    /* 0x2C */ Vec pos;
    /* 0x38 */ u8 unk38[0x60 - 0x38];
    /* 0x60 */ Vec rot;
    /* 0x6C */ f32 dist;
    /* 0x70 */ s16 box;
    /* 0x74 */ MGSCORE *score1;
    /* 0x78 */ MGSCORE *score2;
    /* 0x7C */ u8 unk7C[0xA0 - 0x7C];
    /* 0xA0 */ s32 iscom;
    /* 0xA4 */ s32 dif;
    /* 0xA8 */ f32 comPower;
    /* 0xAC */ f32 comBias;
    /* 0xB0 */ f32 comBias2;
    /* 0xB4 */ s32 stopped;
    /* 0xB8 */ s32 landed;
} M780PLAYER; /* size 0xBC */

/* Per-lane work (8 lanes, one per player slot). */
typedef struct M780Lane_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s16 *mot;
    /* 0x08 */ s16 state;
    /* 0x0C */ char *hook;
    /* 0x10 */ s16 slot;
    /* 0x12 */ u8 unk12[6];
    /* 0x18 */ Vec pos;
    /* 0x24 */ f32 velX;
    /* 0x28 */ f32 velY;
    /* 0x2C */ f32 velZ;
    /* 0x30 */ u8 unk30[0x48 - 0x30];
    /* 0x48 */ Vec rot;
    /* 0x54 */ u8 unk54[4];
    /* 0x58 */ s16 par;
    /* 0x5A */ s16 model2;
} M780LANE; /* size 0x80 */

/* Camera object work. */
typedef struct M780Cam_s {
    /* 0x00 */ OMCAMERAVIEW view;
    /* 0x1C */ u8 launched;
    /* 0x20 */ s32 follow;
    /* 0x24 */ u8 stopped;
    /* 0x28 */ f32 maxZ;
    /* 0x2C */ f32 maxVel;
} M780CAM; /* size 0x30 */

/* Stage work (road models and rain effects). */
typedef struct M780Stage_s {
    /* 0x00 */ s16 road;
    /* 0x02 */ s16 roadObj;
    /* 0x04 */ s16 mdl4;
    /* 0x06 */ s16 mdl6;
    /* 0x08 */ s16 mdl8;
    /* 0x0A */ s16 hook;
    /* 0x0C */ s16 *rain;
} M780STAGE;

/* Queued sound with a short history of x/z positions used for panning. */
typedef struct M780Sound_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ f32 posX[8];
    /* 0x24 */ f32 posZ[8];
    /* 0x44 */ s32 seNo;
} M780SOUND; /* size 0x48 */


#define M780_PAN(x) (0.5 + (64.0f + 63.0f * (0.25f * (2.0f * ((x) / 576.0f) - 1.0f))))

void fn_1_2484(OMOBJ *obj);
void fn_1_2BD0(OMOBJ *obj);
void fn_1_2C94(OMOBJ *obj);
void fn_1_2EBC(OMOBJ *obj);
void fn_1_2F38(OMOBJ *obj);
void fn_1_3368(OMOBJ *obj);
void fn_1_362C(OMOBJ *obj);
void fn_1_3B9C(OMOBJ *obj);
void fn_1_3EA8(OMOBJ *obj);
void fn_1_43E8(OMOBJ *obj);
void fn_1_4858(OMOBJ *obj);
void fn_1_49B4(OMOBJ *obj);
void fn_1_4A58(OMOBJ *obj);
void fn_1_4C38(OMOBJ *obj);
void fn_1_4F44(OMOBJ *obj);
void fn_1_98C(OMOBJ *obj);
void fn_1_C08(OMOBJ *obj);
void fn_1_CF0(OMOBJ *obj);
void fn_1_ED8(OMOBJ *obj);

void fn_1_5CA8(s16 mode, s16 frame);
void fn_1_5CC8(s16 mode, s16 frame);
void fn_1_5EE4(s16 mode, s16 frame);
void fn_1_5F24(s16 mode, s16 frame);
void fn_1_5F28(s16 mode, s16 frame);
void fn_1_5F68(s16 mode, s16 frame);
void fn_1_5F6C(s16 mode, s16 frame);
void fn_1_5F70(s16 mode, s16 frame);
void fn_1_5FA0(s16 mode, s16 frame);

/* Data */
const f32 lbl_1_rodata_10[3] = { 20.0f, 30.0f, 40.0f };
const f32 lbl_1_rodata_1C[4] = { 20.0f, 15.0f, 10.0f, 5.0f };
const f32 lbl_1_rodata_2C[3] = { 10.0f, 6.6666665f, 5.0f };

MGSEQPARAM lbl_1_data_0
    = { 0, 0, fn_1_5CA8, fn_1_5CC8, fn_1_5EE4, fn_1_5F24, fn_1_5F28, fn_1_5F68, fn_1_5F6C, fn_1_5F70, fn_1_5FA0 };
s32 lbl_1_data_28[8] = { 0 };
Vec lbl_1_data_48 = { 0.0f, 5000.0f, 0.0f };
Vec lbl_1_data_54 = { -0.1f, -1.0f, -0.4f };
s32 lbl_1_data_60[12] = { 0xAF0000, 0x4E0000, 0xE00000, 0x10C0000, 0x1040000, 0x230000, 0xFD0000, 0x470000, 0xED0000,
    0x400000, 0x1C0000, 0x390000 };
s32 lbl_1_data_90[12]
    = { 0x9E0000, 0x9E0001, 0x9E0002, 0x9E0003, 0x9E0004, 0x9E0005, 0x9E0006, 0x9E0007, 0x9E0008, 0x9E0009, 0x9E000A,
          0x9E000B };
Vec lbl_1_data_C0[8] = {
    { -700.0f, 0.0f, 0.0f }, { -500.0f, 0.0f, 0.0f }, { -300.0f, 0.0f, 0.0f }, { -100.0f, 0.0f, 0.0f },
    { 100.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f }, { 500.0f, 0.0f, 0.0f }, { 700.0f, 0.0f, 0.0f },
};
s32 lbl_1_data_120[12][3] = {
    { 0xB00000, 0xB00006, 0xAA0031 }, { 0x4F0000, 0x4F0006, 0x490031 }, { 0xE10000, 0xE10006, 0xDB0031 },
    { 0x10D0000, 0x10D0006, 0x1070031 }, { 0x1050000, 0x1050006, 0xFF0031 }, { 0x240000, 0x240006, 0x1E0031 },
    { 0xFE0000, 0xFE0006, 0xF80031 }, { 0x480000, 0x480006, 0x420031 }, { 0xEE0000, 0xEE0006, 0xE80031 },
    { 0x410000, 0x410006, 0x3B0031 }, { 0x1D0000, 0x1D0006, 0x170031 }, { 0x3A0000, 0x3A0006, 0x340031 },
};
f32 lbl_1_data_1B0[4] = { 25.0f, 35.0f, 40.0f, 40.0f };
f32 lbl_1_data_1C0[4] = { 95.0f, 95.0f, 95.0f, 95.0f };
f32 lbl_1_data_1D0[8][2] = {
    { 100.0f, 414.0f }, { 100.0f, 364.0f }, { 100.0f, 314.0f }, { 100.0f, 264.0f },
    { 100.0f, 214.0f }, { 100.0f, 164.0f }, { 100.0f, 114.0f }, { 100.0f, 64.0f },
};
char *lbl_1_data_258[8] = { "m780_01-charahook", "m780_01-charahook", "m780_02-charahook", "m780_02-charahook",
    "m780_03-charahook", "m780_03-charahook", "m780_04-charahook", "m780_04-charahook" };
s32 lbl_1_data_278[8] = { 0x9E000C, 0x9E000C, 0x9E0011, 0x9E0011, 0x9E0016, 0x9E0016, 0x9E001B, 0x9E001B };
s32 lbl_1_data_298[8][4] = {
    { 0x9E000D, 0x9E000E, 0x9E000F, 0x9E0010 }, { 0x9E000D, 0x9E000E, 0x9E000F, 0x9E0010 },
    { 0x9E0012, 0x9E0013, 0x9E0014, 0x9E0015 }, { 0x9E0012, 0x9E0013, 0x9E0014, 0x9E0015 },
    { 0x9E0017, 0x9E0018, 0x9E0019, 0x9E001A }, { 0x9E0017, 0x9E0018, 0x9E0019, 0x9E001A },
    { 0x9E001C, 0x9E001D, 0x9E001E, 0x9E001F }, { 0x9E001C, 0x9E001D, 0x9E001E, 0x9E001F },
};
M780RAIN lbl_1_data_318[5] = {
    { { -900.0f, 0.0f, 0.0f }, { 900.0f, 3000.0f, 10000.0f }, 5000.0f, 0.0f, 0.0f, -0.5f, 750, 0, NULL, 5000.0f, 0x20, { 0 }, 1 },
    { { 1000.0f, -850.0f, -2500.0f }, { 3000.0f, 3000.0f, 12500.0f }, 5000.0f, 0.0f, 0.0f, -0.5f, 500, 0, NULL, 5000.0f, 0x20, { 0 }, 1 },
    { { -1000.0f, -850.0f, 10000.0f }, { 1000.0f, 3000.0f, 12500.0f }, 5000.0f, 0.0f, 0.0f, -0.5f, 250, 0, NULL, 5000.0f, 0x20, { 0 }, 1 },
    { { -900.0f, 0.0f, -2500.0f }, { 900.0f, 3000.0f, 0.0f }, 5000.0f, 0.0f, 0.0f, -0.5f, 750, 0, NULL, 5000.0f, 0x20, { 0 }, 0 },
    { { -1200.0f, -850.0f, -2500.0f }, { -900.0f, 3000.0f, 12500.0f }, 5000.0f, 0.0f, 0.0f, -0.5f, 250, 0, NULL, 5000.0f, 0x20, { 0 }, 0 },
};
M780RAIN lbl_1_data_444[5] = {
    { { -900.0f, 0.0f, 0.0f }, { 900.0f, 3000.0f, 10000.0f }, 800.0f, 0.0f, 0.0f, 1.0f, 750, 0, NULL, 800.0f, 0x80, { 0 }, 0 },
    { { 1000.0f, -850.0f, -2500.0f }, { 3000.0f, 3000.0f, 12500.0f }, 800.0f, 0.0f, 0.0f, 1.0f, 500, 0, NULL, 800.0f, 0x80, { 0 }, 0 },
    { { -1000.0f, -850.0f, 10000.0f }, { 1000.0f, 3000.0f, 12500.0f }, 800.0f, 0.0f, 0.0f, 1.0f, 250, 0, NULL, 800.0f, 0x80, { 0 }, 0 },
    { { -900.0f, 0.0f, -2500.0f }, { 900.0f, 3000.0f, 0.0f }, 800.0f, 0.0f, 0.0f, 1.0f, 750, 0, NULL, 800.0f, 0x80, { 0 }, 0 },
    { { -1200.0f, -850.0f, -2500.0f }, { -900.0f, 3000.0f, 12500.0f }, 800.0f, 0.0f, 0.0f, 1.0f, 250, 0, NULL, 800.0f, 0x80, { 0 }, 0 },
};
u8 lbl_1_data_570[8] = { 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80 };
OMCAMERAVIEW lbl_1_data_578[8] = {
    { { 820.0f, -219.0f, 3896.0f }, { -38.0f, -47.0f, 0.0f }, 29000.0f },
    { { 544.64325f, -835.71533f, 9337.123f }, { -38.72727f, -44.88623f, 0.0f }, 7450.0f },
    { { 185.0f, 1700.0f, -1713.0f }, { -28.0f, -35.0f, 0.0f }, 5000.0f },
    { { 800.0f, -800.0f, -1300.0f }, { -42.0f, -35.0f, 0.0f }, 7150.0f },
    { { 800.0f, -800.0f, 10000.0f }, { -42.0f, -90.0f, 0.0f }, 7150.0f },
    { { 800.0f, -800.0f, 0.0f }, { -42.0f, -90.0f, 0.0f }, 7000.0f },
    { { 800.0f, -800.0f, 10000.0f }, { -42.0f, -90.0f, 0.0f }, 7000.0f },
    { { 0.0f, 0.0f, 10000.0f }, { 0.0f, 0.0f, 0.0f }, 7200.0f },
};
s32 lbl_1_data_658 = 250;
extern void (*lbl_1_data_780)(HU3D_MODEL *model, Mtx *mtx);

/* Bss, declared in reverse so it is emitted in address order. */
s32 lbl_1_bss_374;
OMOBJMAN *lbl_1_bss_370;
s32 lbl_1_bss_36C;
OMOBJ *lbl_1_bss_368;
OMOBJ *lbl_1_bss_364;
OMOBJ *lbl_1_bss_344[8];
OMOBJ *lbl_1_bss_324[8];
OMOBJ *lbl_1_bss_320;
s32 lbl_1_bss_31C;
s32 lbl_1_bss_318;
s32 lbl_1_bss_314;
s32 lbl_1_bss_310;
s32 lbl_1_bss_2F0[8];
f32 lbl_1_bss_2D0[8];
s32 lbl_1_bss_2CC;
M780SOUND lbl_1_bss_44[9];
OMOBJ *lbl_1_bss_40;
s32 lbl_1_bss_3C;
Vec lbl_1_bss_30;
Vec lbl_1_bss_24;
Vec lbl_1_bss_18;
u8 lbl_1_bss_14;
s32 lbl_1_bss_10;
s32 lbl_1_bss_C;
s32 lbl_1_bss_8;
s32 lbl_1_bss_4;
s32 lbl_1_bss_0;

void fn_1_0(Vec v)
{
    lbl_1_bss_30.x = v.x;
    lbl_1_bss_30.y = v.y;
    lbl_1_bss_30.z = v.z;
}

void fn_1_34(Vec v)
{
    lbl_1_bss_24.x = v.x;
    lbl_1_bss_24.y = v.y;
    lbl_1_bss_24.z = v.z;
}

void fn_1_68(Vec v)
{
    lbl_1_bss_18.x = v.x;
    lbl_1_bss_18.y = v.y;
    lbl_1_bss_18.z = v.z;
}

void fn_1_9C(void)
{
    Hu3DShadowPosSet(&lbl_1_bss_30, &lbl_1_bss_24, &lbl_1_bss_18);
}

/* Place the shadow camera above pos and aim it straight down in front of it. */
void fn_1_D4(Vec pos)
{
    lbl_1_bss_30.x = pos.x;
    lbl_1_bss_30.y = pos.y;
    lbl_1_bss_30.z = pos.z;
    lbl_1_bss_18.x = pos.x;
    lbl_1_bss_18.y = -100.0f;
    lbl_1_bss_18.z = pos.z - 150.0;
    Hu3DShadowPosSet(&lbl_1_bss_30, &lbl_1_bss_24, &lbl_1_bss_18);
}

#pragma dont_inline on
void fn_1_194(s32 *arr, s32 a, s32 b)
{
    s32 tmp = arr[a];
    arr[a] = arr[b];
    arr[b] = tmp;
}

void fn_1_1C8(f32 *arr, s32 a, s32 b)
{
    f32 tmp = arr[a];
    arr[a] = arr[b];
    arr[b] = tmp;
}
#pragma dont_inline reset

void fn_1_204(s32 *arr, f32 *keys, s32 n);

/* One partition step of the quicksort below; recurses into fn_1_204. */
static inline void M780SortPart(s32 *arr, f32 *keys, s32 n)
{
    s32 pivot;
    s32 i;
    s32 j;

    pivot = rand8() % n;
    if (n > 1) {
        fn_1_194(arr, 0, pivot);
        fn_1_1C8(keys, 0, pivot);
        i = 0;
        for (j = 1; j < n; j++) {
            if (keys[j] < keys[0]) {
                i++;
                fn_1_194(arr, i, j);
                fn_1_1C8(keys, i, j);
            }
        }
        fn_1_194(arr, 0, i);
        fn_1_1C8(keys, 0, i);
        fn_1_204(arr, keys, i);
        fn_1_204(arr + i + 1, keys + i + 1, n - i - 1);
    }
}

/* Random-pivot quicksort of ids (arr) by key (keys). */
void fn_1_204(s32 *arr, f32 *keys, s32 n)
{
    s32 pivot;
    s32 i;
    s32 j;

    pivot = rand8() % n;
    if (n > 1) {
        s32 tmp1;
        f32 ftmp1;

        tmp1 = arr[0];
        arr[0] = arr[pivot];
        arr[pivot] = tmp1;
        ftmp1 = keys[0];
        keys[0] = keys[pivot];
        keys[pivot] = ftmp1;
        i = 0;
        for (j = 1; j < n; j++) {
            if (keys[j] < keys[0]) {
                s32 tmp2;
                f32 ftmp2;

                i++;
                tmp2 = arr[i];
                arr[i] = arr[j];
                arr[j] = tmp2;
                ftmp2 = keys[i];
                keys[i] = keys[j];
                keys[j] = ftmp2;
            }
        }
        {
            s32 tmp3;
            f32 ftmp3;

            tmp3 = arr[0];
            arr[0] = arr[i];
            arr[i] = tmp3;
            ftmp3 = keys[0];
            keys[0] = keys[i];
            keys[i] = ftmp3;
        }
        M780SortPart(arr, keys, i);
        M780SortPart(arr + i + 1, keys + i + 1, n - i - 1);
    }
}

/* Debug camera: d-pad pans, main stick/sub stick zoom and rotate. */
void fn_1_598(void)
{
    f32 stkX = HuPadStkXf[0];
    f32 stkY = HuPadStkYf[0];
    f32 subX = HuPadSubStkXf[0];
    f32 subY = HuPadSubStkYf[0];

    if ((HuPadBtn[0] & 1) || (HuPadBtn[0] & 2)) {
        stkX = ((HuPadBtn[0] & 2) != 0) - ((HuPadBtn[0] & 1) != 0);
    }
    Center.x += 25.0 * stkX * cos(3.141592653589793 * CRot.y / 180.0);
    Center.y += 25.0 * stkY;
    Center.z += 25.0 * -stkX * sin(3.141592653589793 * CRot.y / 180.0);
    CZoom += 25.0 * (-((HuPadBtn[0] & 8) != 0) + ((HuPadBtn[0] & 4) != 0));
    CRot.x += -subY;
    CRot.y += subX;
}

void fn_1_864(s32 n)
{
    CZoom = lbl_1_data_578[n].zoom;
    Center.x = lbl_1_data_578[n].center.x;
    Center.y = lbl_1_data_578[n].center.y;
    Center.z = lbl_1_data_578[n].center.z;
    CRot.x = lbl_1_data_578[n].rot.x;
    CRot.y = lbl_1_data_578[n].rot.y;
    CRot.z = lbl_1_data_578[n].rot.z;
}

void fn_1_948(s32 n)
{
    omCameraViewMove(&lbl_1_data_578[n], 60, 3);
}

void fn_1_988(void) { }

/* Play the queued sounds, panned by the x/z position of the latest queued event. */
void fn_1_98C(OMOBJ *obj)
{
    s32 i;
    int seNo;
    s16 pan;

    for (i = 0; i < 9; i++) {
        s32 seId[9] = { 0x78D, 0x78E, 0x78F, 0x791, 0x792, 0x13, 0x17, 0x14, 0x793 };
        if (lbl_1_bss_44[i].count > 8) {
            lbl_1_bss_44[i].count = 8;
        }
        if (lbl_1_bss_44[i].count > 0) {
            if (seId[i] != -1) {
                seNo = HuAudFXPlay(seId[i]);
                lbl_1_bss_44[i].seNo = seNo;
                if (i == 3 || i == 4) {
                    Vec pos = { 0.0f, 0.0f, 0.0f };
                    Vec out;
                    pos.x = lbl_1_bss_44[i].posX[lbl_1_bss_44[i].count - 1];
                    pos.z = lbl_1_bss_44[i].posZ[lbl_1_bss_44[i].count - 1];
                    Hu3D3Dto2D(&pos, 1, &out);
                    pan = M780_PAN(out.x);
                    HuAudFXPanning(seNo, pan);
                }
            }
            lbl_1_bss_44[i].count--;
        }
    }
}

void fn_1_C08(OMOBJ *obj)
{
    fn_1_864(0);
    lbl_1_bss_318 = 0;
    lbl_1_bss_314 = 0;
    lbl_1_bss_310 = 0;
    obj->objFunc = fn_1_CF0;
}

void fn_1_CF0(OMOBJ *obj)
{
    s32 i;
    M780CAM *cam;
    M780LANE *lanes[8];
    M780PLAYER *players[8];

    cam = lbl_1_bss_364->data;
    for (i = 0; i < 8; i++) {
        players[i] = lbl_1_bss_344[i]->data;
        lanes[i] = lbl_1_bss_324[players[i]->slot]->data;
    }
    lbl_1_bss_31C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    if (lbl_1_bss_31C == 5) {
        cam->maxZ = -1.0f;
        cam->maxVel = -1.0f;
        for (i = 0; i < 8; i++) {
            if (players[i]->stopped == 0) {
                cam->maxZ = cam->maxZ < lanes[i]->pos.z ? lanes[i]->pos.z : cam->maxZ;
                cam->maxVel = cam->maxVel < lanes[i]->velZ ? lanes[i]->velZ : cam->maxVel;
            }
        }
        if (lbl_1_bss_318 == 8) {
            MgSeqModeNext();
            obj->objFunc = fn_1_ED8;
        }
    }
}

static inline void M780CoinBonusSet(s32 no)
{
    if (!_CheckFlag(0x10010)) {
        GwPlayer[no].mgCoinBonus = 10;
    }
}

void fn_1_ED8(OMOBJ *obj)
{
    s32 i;
    s32 j;
    s32 matNum;
    s32 g;
    s16 count;
    u8 mask;
    s32 vol;
    s16 pan;
    f32 minDist;
    f32 x;
    f32 f;
    HSF_MATERIAL *mat;
    Vec pos;
    Vec v;
    Vec w;
    M780PLAYER *players[8];
    M780LANE *lanes[8];
    M780PLAYER *p;
    M780LANE *lane;
    s16 n;
    s32 onScreen;
    M780STAGE *stage;
    s16 winners2[7];

    lbl_1_bss_31C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    for (i = 0; i < 8; i++) {
        players[i] = lbl_1_bss_344[i]->data;
        lanes[i] = lbl_1_bss_324[players[i]->slot]->data;
        if (players[i]->landed != 0) {
            mat = Hu3DData[players[i]->charModel].hsf->material;
            matNum = Hu3DData[players[i]->charModel].hsf->materialNum;
            for (j = 0; j < matNum; j++, mat++) {
                mat->color[0] = 0xC0;
                mat->color[1] = 0xC0;
                mat->color[2] = 0x00;
                mat->litColor[0] = 0x40;
                mat->litColor[1] = 0x40;
                mat->litColor[2] = 0x00;
                mat->shadowColor[0] = 0x10;
                mat->shadowColor[1] = 0x10;
                mat->shadowColor[2] = 0x00;
            }
        }
    }
    stage = lbl_1_bss_320->data;
    if (lbl_1_bss_31C == 7) {
        if (lbl_1_bss_314 == 8) {
            if (lbl_1_bss_0 == 0) {
                MgSeqModeNext();
                MgSeqWinSet(-1, -1, -1, -1);
            }
        }
        else if (lbl_1_bss_0 == 0) {
            WipeCreate(2, 0, 60);
            switch (lbl_1_bss_3C) {
                case 1:
                    if (lbl_1_bss_44[1].seNo != -1) {
                        HuAudFXFadeOut(lbl_1_bss_44[1].seNo, 1000);
                    }
                    break;
                case 2:
                    if (lbl_1_bss_44[2].seNo != -1) {
                        HuAudFXFadeOut(lbl_1_bss_44[2].seNo, 1000);
                    }
                    break;
            }
        }
        else if (lbl_1_bss_0 == 60) {
            for (i = 0; i < 8; i++) {
                Hu3DModelPosSetV(players[i]->charModel, &lanes[i]->pos);
                players[i]->rot.y = -90.0f;
                Hu3DModelRotSetV(players[i]->charModel, &players[i]->rot);
                Hu3DModelAttrReset(players[i]->charModel, 1);
                Hu3DModelAttrSet(players[i]->model, 1);
                Hu3DModelAttrSet(lanes[i]->model, 1);
                MgScoreBoxDispSet(players[i]->box, 1);
                if (players[i]->landed != 0) {
                    MgScoreBoxTPLvlSet(players[i]->box, 0.35f);
                }
                lbl_1_bss_2D0[i] = floor(100.0 * (0.005 + players[i]->dist));
                players[i]->dist = lbl_1_bss_2D0[i] / 100.0;
                lbl_1_bss_2F0[i] = players[i]->no;
            }
            fn_1_204(lbl_1_bss_2F0, lbl_1_bss_2D0, 8);
            fn_1_864(5);
        }
        else if (lbl_1_bss_0 == 120) {
            minDist = 10100.0f;
            for (i = 0; i < 8; i++) {
                if (minDist > lbl_1_bss_2D0[i]) {
                    minDist = lbl_1_bss_2D0[i];
                }
            }
            for (i = 0; i < 8; i++) {
                if (10100.0 != minDist && minDist == lbl_1_bss_2D0[i]) {
                    if (lbl_1_data_28[players[lbl_1_bss_2F0[i]]->no] == 0) {
                        lbl_1_data_28[players[lbl_1_bss_2F0[i]]->no] = 1;
                        if (lbl_1_bss_374) {
                            lbl_1_data_28[players[lbl_1_bss_2F0[i]]->partner] = 1;
                            lbl_1_bss_310 += 2;
                        }
                        else {
                            lbl_1_bss_310 += 1;
                        }
                    }
                }
            }
            WipeCreate(1, 5, 60);
        }
        else if (lbl_1_bss_0 == 180) {
            MgSeqModeChangeOff();
            if (lbl_1_bss_44[5].count < 8) {
                lbl_1_bss_44[5].posX[lbl_1_bss_44[5].count] = 0.0f;
                lbl_1_bss_44[5].posZ[lbl_1_bss_44[5].count] = 0.0f;
                lbl_1_bss_44[5].count++;
            }
            if (lbl_1_bss_314 != 8) {
                f = 1.0 + players[lbl_1_bss_2F0[0]]->pos.z;
                lbl_1_data_658
                    = (1.0 - (lbl_1_data_578[6].center.z - f) / lbl_1_data_578[6].center.z) * lbl_1_data_658;
                if (lbl_1_data_658 < 60) {
                    lbl_1_data_658 = 60;
                }
                lbl_1_data_578[6].center.z = f;
            }
            omCameraViewMove(&lbl_1_data_578[6], lbl_1_data_658, 0);
            return;
        }
        else if (lbl_1_bss_0 > 180 && lbl_1_bss_0 <= lbl_1_data_658 + 180) {
            mask = 0;
            for (i = 0; i < 8; i++) {
                if (100.0 * (100.0 - players[i]->dist) <= Center.z && players[i]->dist < 101.0) {
                    pos = players[i]->pos;
                    pos.y += CharModelHeightGet(players[i]->charNo);
                    Hu3D3Dto2D(&pos, 1, &pos);
                    MgScorePosSet(players[i]->score2, pos.x, pos.y);
                    MgScoreValueSet(players[i]->score2, players[i]->dist > 99.99 ? 99.99 : players[i]->dist);
                    MgScoreDispOn(players[i]->score2);
                    MgScoreValueSet(players[i]->score1, players[i]->dist > 99.99 ? 99.99 : players[i]->dist);
                    MgScoreDispOn(players[i]->score1);
                    if (lbl_1_bss_2F0[0] != players[i]->no) {
                        mask = mask | (1 << i);
                    }
                    else {
                        lbl_1_bss_C = 1;
                    }
                }
                else if (players[i]->landed == 0) {
                    MgScoreValueSet(players[i]->score1,
                        100.0 - Center.z / 100.0f > 99.99 ? 99.99 : 100.0 - Center.z / 100.0f);
                    MgScoreDispOn(players[i]->score1);
                }
            }
            if (mask != lbl_1_bss_14) {
                if (lbl_1_bss_44[6].count < 8) {
                    lbl_1_bss_44[6].posX[lbl_1_bss_44[6].count] = 0.0f;
                    lbl_1_bss_44[6].posZ[lbl_1_bss_44[6].count] = 0.0f;
                    lbl_1_bss_44[6].count++;
                }
                lbl_1_bss_14 = mask;
            }
            if (lbl_1_bss_C != 0 && lbl_1_bss_10 == 0) {
                if (lbl_1_bss_44[7].count < 8) {
                    lbl_1_bss_44[7].posX[lbl_1_bss_44[7].count] = 0.0f;
                    lbl_1_bss_44[7].posZ[lbl_1_bss_44[7].count] = 0.0f;
                    lbl_1_bss_44[7].count++;
                }
                if (lbl_1_bss_44[5].seNo != -1) {
                    HuAudFXStop(lbl_1_bss_44[5].seNo);
                }
                lbl_1_bss_10 = 1;
            }
        }
        else if (lbl_1_bss_0 == lbl_1_data_658 + 210) {
            for (i = 0; i < 8; i++) {
                p = lbl_1_bss_344[i]->data;
                lane = lbl_1_bss_324[p->slot]->data;
                vol = -1;
                Hu3DModelPosGet(lane->model, &v);
                Hu3D3Dto2D(&v, 1, &w);
                x = w.x;
                onScreen = 1;
                if (!(x < 0.0f) && !(x > 576.0f)) {
                    onScreen = 0;
                }
                vol = (onScreen) ? 88 : -1;
                pan = M780_PAN(x);
                CharModelVoicePanSet(p->charNo, pan);
                if (vol != -1) {
                    CharModelVoiceVolSet(p->charNo, vol);
                }
            }
            MgSeqModeChangeOn();
            if (lbl_1_bss_0 < 240) {
                MgSeqModeNext();
            }
            if (lbl_1_bss_310 == 8 || lbl_1_bss_310 == 0) {
                MgSeqWinSet(-1, -1, -1, -1);
                for (i = 0; i < 8; i++) {
                    CharMotionShiftSet(players[i]->charNo, players[i]->mot[2], 0.0f, 4.0f, 0);
                    players[i]->curMot = players[i]->mot[2];
                }
            }
            else if (lbl_1_bss_374) {
                count = 0;
                for (i = 0; i < 8; i++) {
                    if (lbl_1_data_28[players[i]->no]) {
                        CharMotionShiftSet(players[i]->charNo, players[i]->mot[1], 0.0f, 4.0f, 0);
                        players[i]->curMot = players[i]->mot[1];
                        M780CoinBonusSet(players[i]->no);
                    }
                    else {
                        CharMotionShiftSet(players[i]->charNo, players[i]->mot[2], 0.0f, 4.0f, 0);
                        players[i]->curMot = players[i]->mot[2];
                    }
                }
                for (g = 0; g < 4; g++) {
                    for (i = 0; i < 8; i++) {
                        if (g == players[i]->grp) {
                            if (lbl_1_data_28[players[i]->no] == 0) {
                                break;
                            }
                            if (players[i]->no < players[i]->partner) {
                                winners2[count++] = players[i]->charNo;
                                winners2[count++] = players[players[i]->partner]->charNo;
                            }
                            else {
                                winners2[count++] = players[players[i]->partner]->charNo;
                                winners2[count++] = players[i]->charNo;
                            }
                            break;
                        }
                    }
                }
                switch (count) {
                    case 2:
                        MgSeq8PWinSet(winners2[0], winners2[1], -1, -1, -1, -1, -1, -1);
                        break;
                    case 4:
                        MgSeq8PWinSet(winners2[0], winners2[1], winners2[2], winners2[3], -1, -1, -1, -1);
                        break;
                    case 6:
                        MgSeq8PWinSet(
                            winners2[0], winners2[1], winners2[2], winners2[3], winners2[4], winners2[5], -1, -1);
                        break;
                }
            }
            else {
                s16 winners[7] = { -1, -1, -1, -1, -1, -1, -1 };
                n = 0;
                for (i = 0; i < 8; i++) {
                    if (lbl_1_data_28[players[i]->no]) {
                        CharMotionShiftSet(players[i]->charNo, players[i]->mot[1], 0.0f, 4.0f, 0);
                        players[i]->curMot = players[i]->mot[1];
                        M780CoinBonusSet(players[i]->no);
                    }
                    else {
                        CharMotionShiftSet(players[i]->charNo, players[i]->mot[2], 0.0f, 4.0f, 0);
                        players[i]->curMot = players[i]->mot[2];
                    }
                }
                for (g = 0; g < 4; g++) {
                    for (i = 0; i < 8; i++) {
                        if (players[i]->grp == g && lbl_1_data_28[i]) {
                            winners[n++] = players[i]->charNo;
                        }
                    }
                }
                MgSeq8PWinSet(winners[0], winners[1], winners[2], winners[3], winners[4], winners[5], winners[6], -1);
            }
        }
    }
}

/* Remaining distance from the lane z: 100 at the start, 0 at z = 10000. */
static inline void M780PlayerDistSet(M780PLAYER *pl, f32 z)
{
    f32 d2;
    f32 d;

    d = 100.0 - z / 100.0f;
    d2 = d;
    pl->dist = d2;
}

/* Copy the lane position to its player and derive the remaining distance. */
#define M780_PLAYER_SYNC(pl, ln) \
    { \
        f32 z; \
        (pl)->pos = (ln)->pos; \
        z = (ln)->pos.z; \
        M780PlayerDistSet(pl, z); \
    }

void fn_1_2484(OMOBJ *obj)
{
    M780PLAYER *player;
    M780PLAYER *other;
    s32 i;
    Vec pos;
    f32 range;
    f32 r;
    f32 r2;

    player = obj->data;
    player->stopped = 0;
    player->landed = 0;
    player->pressed = 0;
    player->model = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_90[player->charNo], HU_MEMNUM_OVL, HEAP_DATA));
    player->charModel = CharModelCreate(player->charNo, 16);
    CharEffectLayerSet(7);
    Hu3DModelAttrSet(player->charModel, 0x4000);
    for (i = 0; i < 3; i++) {
        player->mot[i] = CharMotionCreate(player->charNo, lbl_1_data_120[player->charNo][i]);
    }
    CharMotionSet(player->charNo, player->mot[0]);
    Hu3DModelAttrSet(player->charModel, 1);
    for (i = 0; i < 8; i++) {
        other = lbl_1_bss_344[i]->data;
        if (player->no != other->no && player->grp == other->grp) {
            player->partner = other->no;
            other->partner = player->no;
            if (player->no < other->no) {
                player->btnMask = 0x4000;
                other->btnMask = 0x2000;
            }
            else {
                player->btnMask = 0x2000;
                other->btnMask = 0x4000;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (player->grp == i) {
            if (player->no < player->partner) {
                player->slot = player->grp * 2;
            }
            else {
                player->slot = player->grp * 2 + 1;
            }
            player->pos = lbl_1_data_C0[player->slot];
            break;
        }
    }
    player->rot.x = player->rot.y = player->rot.z = 0.0f;
    Hu3DModelLayerSet(player->model, 0);
    Hu3DModelAttrSet(player->model, HU3D_MOTATTR_LOOP);
    Hu3DModelShadowSet(player->model);
    Hu3DModelShadowSet(player->charModel);
    if (player->iscom != 0) {
        switch (player->dif) {
            case 0:
            case 1:
            case 2:
                do {
                    player->comPower = 100.0 * frandf();
                } while ((100.0 - lbl_1_rodata_1C[player->dif] - lbl_1_rodata_10[lbl_1_bss_3C] <= player->comPower
                             && player->comPower <= 100.0 - lbl_1_rodata_1C[player->dif])
                    || player->comPower < lbl_1_data_1B0[player->dif] || player->comPower > lbl_1_data_1C0[player->dif]);
                player->comPower *= 100.0f;
                player->comBias = 0.0f;
                player->comBias2 = 0.0f;
                break;
            case 3:
                player->comPower = 100.0 * (100.0 - lbl_1_rodata_10[lbl_1_bss_3C]);
                range = lbl_1_rodata_10[lbl_1_bss_3C] / 2.0f;
                r = range * (frandf() - 0.5);
                r2 = r;
                player->comBias = 100.0f * r2;
                player->comBias2 = 100.0 * -(9.0 * (lbl_1_rodata_10[lbl_1_bss_3C] / 4.0f) / 10.0);
                break;
        }
    }
    player->dist = 100.0f;
    player->box = MgScoreBoxCreateChar(0x9B, 0x30, player->charNo);
    MgScoreBoxPosSet(player->box, lbl_1_data_1D0[player->slot][0], lbl_1_data_1D0[player->slot][1]);
    MgScoreBoxCharColorSet(player->box, player->grp);
    MgScoreBoxTPLvlSet(player->box, 1.0f);
    MgScoreBoxDispSet(player->box, 0);
    player->score1 = MgScoreCreate(0xBA0019, 0xBA001E, 0);
    MgScoreDigitNumSet(player->score1, 4);
    MgScorePosSet(player->score1, lbl_1_data_1D0[player->slot][0] - 28.0f, lbl_1_data_1D0[player->slot][1]);
    MgScoreSpeedSet(player->score1, 2);
    MgScoreColorSet(player->score1, 255, 216, 21);
    MgScoreValueSet(player->score1, player->dist);
    MgScoreDispOff(player->score1);
    player->score2 = MgScoreCreate(0xBA001C, 0xBA0020, 0);
    MgScoreDigitNumSet(player->score2, 4);
    MgScoreSpeedSet(player->score2, 2);
    MgScoreScaleSet(player->score2, 0.75f, 0.75f);
    MgScoreValueSet(player->score2, player->dist);
    MgScoreColorSet(player->score2, 255, 255, 255);
    MgScoreDigitWidthSet(player->score2, 18.0f);
    MgScorePriSet(player->score2, player->slot + 0x7FF7);
    MgScoreDispOff(player->score2);
    pos = player->pos;
    pos.y += CharModelHeightGet(player->charNo);
    Hu3D3Dto2D(&pos, 1, &pos);
    MgScorePosSet(player->score2, pos.x, pos.y);
    obj->objFunc = fn_1_2BD0;
}

void fn_1_2BD0(OMOBJ *obj)
{
    M780PLAYER *player;
    M780LANE *lane;

    player = obj->data;
    lane = lbl_1_bss_324[player->slot]->data;
    lbl_1_bss_31C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    if (lbl_1_bss_31C == 2 && lbl_1_bss_0 == 0) {
        Hu3DModelHookSet(lane->model, lane->hook, player->model);
        lane->slot = player->slot;
        obj->objFunc = NULL;
    }
}

void fn_1_2C90(OMOBJ *obj) { }

void fn_1_2C94(OMOBJ *obj)
{
    M780LANE *lane;
    s32 idx;
    s32 i;

    lane = obj->data;
    idx = obj->work[0];
    lane->model = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_278[idx], HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelShadowSet(lane->model);
    lane->mot = HuMemDirectMallocNum(HEAP_SYSTEM, 8, HU_MEMNUM_OVL);
    for (i = 0; i < 4; i++) {
        lane->mot[i]
            = Hu3DJointMotion(lane->model, HuDataSelHeapReadNum(lbl_1_data_298[idx][i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    Hu3DMotionSet(lane->model, lane->mot[0]);
    Hu3DModelAttrSet(lane->model, HU3D_MOTATTR_PAUSE);
    lane->hook = lbl_1_data_258[idx];
    lane->pos = lbl_1_data_C0[idx];
    Hu3DModelPosSetV(lane->model, &lane->pos);
    lane->velX = lane->velY = 0.0f;
    lane->velZ = 2000.0f;
    lane->rot.x = lane->rot.y = lane->rot.z = 0.0f;
    switch (lbl_1_bss_3C) {
        case 0:
            lane->par = fn_1_7910(0);
            break;
        case 1:
            lane->par = fn_1_7910(1);
            break;
        case 2:
            lane->par = fn_1_7910(2);
            break;
    }
    lane->model2 = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E0030, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(lane->model2, 1);
    Hu3DModelAttrSet(lane->model2, HU3D_MOTATTR_PAUSE);
    obj->objFunc = fn_1_2EBC;
}

void fn_1_2EBC(OMOBJ *obj)
{
    M780LANE *lane;

    lane = obj->data;
    lbl_1_bss_31C = MgSeqModeGet();
    if (lbl_1_bss_31C == 5) {
        Hu3DModelAttrReset(lane->model, HU3D_MOTATTR_PAUSE);
        lane->state = 0;
        obj->objFunc = fn_1_2F38;
    }
}

void fn_1_2F38(OMOBJ *obj)
{
    s32 i;
    M780LANE *lane;
    M780PLAYER *player;
    f32 z;
    f32 dist;
    f32 d2;

    lane = obj->data;
    for (i = 0; i < 8; i++) {
        if (lane->slot == ((M780PLAYER *)lbl_1_bss_344[i]->data)->slot) {
            player = lbl_1_bss_344[i]->data;
        }
    }
    if (lane->state == 0) {
        Hu3DMotionCalc(lane->model);
        if (Hu3DMotionEndCheck(lane->model)) {
            Hu3DMotionSet(lane->model, lane->mot[1]);
            lane->state = 1;
        }
        if (player->iscom == 0 && (player->btnMask & HuPadBtnDown[player->padNo])) {
            M780CAM *cam = lbl_1_bss_364->data;
            cam->launched |= lbl_1_data_570[lane->slot];
            cam->stopped |= lbl_1_data_570[lane->slot];
            player->pressed = 1;
            if (lbl_1_bss_44[3].count < 8) {
                lbl_1_bss_44[3].posX[lbl_1_bss_44[3].count] = lane->pos.x;
                lbl_1_bss_44[3].posZ[lbl_1_bss_44[3].count] = lane->pos.z;
                lbl_1_bss_44[3].count++;
            }
            obj->objFunc = fn_1_3368;
        }
    }
    else if (lane->state == 1) {
        lane->pos.z += (1.0f / 60.0f) * lane->velZ;
        Hu3DModelPosSetV(lane->model, &lane->pos);
        player->pos = lane->pos;
        z = lane->pos.z;
        dist = 100.0 - z / 100.0f;
        d2 = dist;
        player->dist = d2;
    }
    if ((player->iscom == 0 && lane->state == 1 && (player->btnMask & HuPadBtnDown[player->padNo]))
        || (player->iscom != 0 && lane->pos.z >= player->comBias2 + (player->comPower + player->comBias))) {
        Hu3DMotionShiftSet(lane->model, lane->mot[2], 0.0f, 4.0f, 0);
        lane->state = 2;
        {
            M780CAM *cam = lbl_1_bss_364->data;
            cam->launched |= lbl_1_data_570[lane->slot];
        }
        if (lbl_1_bss_44[3].count < 8) {
            lbl_1_bss_44[3].posX[lbl_1_bss_44[3].count] = lane->pos.x;
            lbl_1_bss_44[3].posZ[lbl_1_bss_44[3].count] = lane->pos.z;
            lbl_1_bss_44[3].count++;
        }
        obj->objFunc = fn_1_362C;
    }
    if (lane->pos.z > 10000.0) {
        Hu3DMotionShiftSet(lane->model, lane->mot[2], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
        lane->state = 2;
        obj->objFunc = fn_1_3B9C;
    }
}

/* False start: the lane creeps to a stop. */
void fn_1_3368(OMOBJ *obj)
{
    s32 i;
    M780LANE *lane;
    M780PLAYER *player;
    s16 mdl;
    s32 ended;
    s32 ended2;

    lane = obj->data;
    for (i = 0; i < 8; i++) {
        if (lane->slot == ((M780PLAYER *)lbl_1_bss_344[i]->data)->slot) {
            player = lbl_1_bss_344[i]->data;
        }
    }
    Hu3DMotionCalc(lane->model);
    mdl = lane->model;
    ended = Hu3DData[mdl].motWork.speed + Hu3DMotionTimeGet(mdl) >= Hu3DMotionMaxTimeGet(mdl);
    ended2 = ended;
    if (!ended2) {
        if (Hu3DData[lane->model].motWork.speed > 0.1) {
            Hu3DData[lane->model].motWork.speed -= 0.015000000000000001;
        }
        else {
            Hu3DData[lane->model].motWork.speed = 0.0f;
            lane->velZ = 0.0f;
            M780_PLAYER_SYNC(player, lane);
            lane->state = 3;
            obj->objFunc = fn_1_3EA8;
        }
    }
    else {
        lane->velZ = 800.0f;
        M780_PLAYER_SYNC(player, lane);
        lane->state = 3;
        obj->objFunc = fn_1_3EA8;
    }
}

/* Launched: the lane slides forward with friction (fourth order Runge-Kutta step). */
void fn_1_362C(OMOBJ *obj)
{
    s32 i;
    M780LANE *lane;
    M780PLAYER *player;
    f32 dt = 1.0f / 60.0f;
    f32 dt2 = 1.0f / 120.0f;
    f32 dt6 = 1.0f / 360.0f;
    f32 k1;
    f32 k2;
    f32 k3;
    f32 k4;
    f32 a1;
    f32 a2;
    f32 a3;
    f32 a4;
    f32 v;
    f32 z;
    f64 av;
    f64 av2;
    f32 dist;
    f32 d2;

    lane = obj->data;
    for (i = 0; i < 8; i++) {
        if (lane->slot == ((M780PLAYER *)lbl_1_bss_344[i]->data)->slot) {
            player = lbl_1_bss_344[i]->data;
        }
    }
    k1 = (1.0f / 60.0f) * lane->velZ;
    a1 = (1.0f / 60.0f) * (100.0f * -lbl_1_rodata_2C[lbl_1_bss_3C]);
    k2 = (1.0f / 60.0f) * (lane->velZ + 0.5 * a1);
    a2 = (1.0f / 60.0f) * (100.0f * -lbl_1_rodata_2C[lbl_1_bss_3C]);
    k3 = (1.0f / 60.0f) * (lane->velZ + 0.5 * a2);
    a3 = (1.0f / 60.0f) * (100.0f * -lbl_1_rodata_2C[lbl_1_bss_3C]);
    k4 = (1.0f / 60.0f) * (lane->velZ + a3);
    a4 = (1.0f / 60.0f) * (100.0f * -lbl_1_rodata_2C[lbl_1_bss_3C]);
    lane->velZ
        = lane->velZ + ((1.0f / 6.0f) * a1 + (1.0f / 3.0f) * a2 + (1.0f / 3.0f) * a3 + (1.0f / 6.0f) * a4);
    v = lane->velZ;
    av = __fabs(v);
    av2 = av;
    if (av2 <= (1.0f / 60.0f) * (100.0f * lbl_1_rodata_2C[lbl_1_bss_3C])) {
        lane->velZ = 0.0f;
        obj->objFunc = fn_1_3EA8;
        fn_1_7B6C(lane->par);
    } else {
        lane->pos.z
            = lane->pos.z + ((1.0f / 6.0f) * k1 + (1.0f / 3.0f) * k2 + (1.0f / 3.0f) * k3 + (1.0f / 6.0f) * k4);
        Hu3DModelPosSetV(lane->model, &lane->pos);
        fn_1_7B18(lane->par, lane->pos.x, lane->pos.y,
            lane->pos.z);
    }
    if (lane->pos.z > 10000.0) {
        if (lane->state != 2) {
            Hu3DMotionShiftSet(lane->model, lane->mot[2], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            lane->state = 2;
        }
        if (lane->velZ < 700.0) {
            lane->velZ = 700.0f;
        }
        fn_1_7B6C(lane->par);
        obj->objFunc = fn_1_3B9C;
    }
    player->pos = lane->pos;
    z = lane->pos.z;
    dist = 100.0 - z / 100.0f;
    d2 = dist;
    player->dist = d2;
}

/* Slid off the end: the lane falls out of the stage. */
void fn_1_3B9C(OMOBJ *obj)
{
    s32 i;
    M780LANE *lane;
    M780PLAYER *player;
    s16 mdl;

    lane = obj->data;
    for (i = 0; i < 8; i++) {
        if (lane->slot == ((M780PLAYER *)lbl_1_bss_344[i]->data)->slot) {
            player = lbl_1_bss_344[i]->data;
        }
    }
    if (lane->state != 2) {
        Hu3DMotionShiftSet(lane->model, lane->mot[2], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
        lane->state = 2;
    }
    else {
        mdl = lane->model;
        if (Hu3DData[mdl].motWork.speed + Hu3DMotionTimeGet(mdl) >= Hu3DMotionMaxTimeGet(mdl)) {
            Hu3DModelAttrSet(lane->model, HU3D_MOTATTR_PAUSE);
        }
    }
    lane->velY += -133.33334028720856;
    lane->pos.y += (1.0f / 60.0f) * lane->velY;
    lane->pos.z += (1.0f / 60.0f) * lane->velZ;
    Hu3DModelPosSetV(lane->model, &lane->pos);
    player->pos = lane->pos;
    player->dist = 101.0f;
    if (lane->pos.y < -1000.0) {
        lane->velX = lane->velY = lane->velZ = 0.0f;
        lane->pos.y = -1000.0f;
        Hu3DModelPosSet(lane->model2, lane->pos.x, -950.0f, lane->pos.z);
        Hu3DModelAttrReset(lane->model2, 1);
        Hu3DModelAttrReset(lane->model2, HU3D_MOTATTR_PAUSE);
        Hu3DModelShadowReset(lane->model);
        Hu3DModelShadowReset(player->model);
        if (lbl_1_bss_44[4].count < 8) {
            lbl_1_bss_44[4].posX[lbl_1_bss_44[4].count] = lane->pos.x;
            lbl_1_bss_44[4].posZ[lbl_1_bss_44[4].count] = lane->pos.z;
            lbl_1_bss_44[4].count++;
        }
        player->landed = 1;
        lbl_1_bss_314++;
        lane->rot.z = 1.0f;
        Hu3DModelRotSetV(lane->model, &lane->rot);
        obj->objFunc = fn_1_3EA8;
    }
}

/* Stopped: wait for the others, creeping forward with friction. */
void fn_1_3EA8(OMOBJ *obj)
{
    s32 i;
    s32 j;
    M780LANE *lane;
    M780PLAYER *player;
    s32 matNum;
    s16 mdl;
    s32 ended;
    s32 ended2;
    Vec v;
    HSF_MATERIAL *mat;

    lane = obj->data;
    for (i = 0; i < 8; i++) {
        if (lane->slot == ((M780PLAYER *)lbl_1_bss_344[i]->data)->slot) {
            player = lbl_1_bss_344[i]->data;
        }
    }
    lbl_1_bss_31C = MgSeqModeGet();
    if (player->stopped == 0) {
        if (lane->state != 3) {
            Hu3DMotionShiftSet(lane->model, lane->mot[3], 0.0f, 4.0f, 0);
            lane->state = 3;
        }
        player->stopped = 1;
        lbl_1_bss_318++;
    }
    if (player->landed != 0) {
        Hu3DModelPosGet(lane->model, &v);
        v.y -= v.y <= -1065.0 ? 0.0 : 0.5;
        Hu3DModelPosSetV(lane->model, &v);
        if (Hu3DMotionTimeGet(lane->model2) >= Hu3DMotionMaxTimeGet(lane->model2) / 3.0) {
            mat = Hu3DData[player->model].hsf->material;
            matNum = Hu3DData[player->model].hsf->materialNum;
            for (j = 0; j < matNum; j++, mat++) {
                mat->color[0] = 0xC0;
                mat->color[1] = 0xC0;
                mat->color[2] = 0x00;
                mat->litColor[0] = 0x40;
                mat->litColor[1] = 0x40;
                mat->litColor[2] = 0x00;
                mat->shadowColor[0] = 0x10;
                mat->shadowColor[1] = 0x10;
                mat->shadowColor[2] = 0x00;
            }
        }
    }
    if (player->pressed != 0) {
        if (lane->state == 3) {
            lane->state = 0;
        }
        if (lane->state == 0) {
            mdl = lane->model;
            ended = Hu3DData[mdl].motWork.speed + Hu3DMotionTimeGet(mdl) >= Hu3DMotionMaxTimeGet(mdl);
            ended2 = ended;
            if (!ended2) {
                if (Hu3DData[lane->model].motWork.speed < 0.4) {
                    Hu3DData[lane->model].motWork.speed += 0.004166666666666667;
                }
            }
            else {
                Hu3DMotionSet(lane->model, lane->mot[1]);
                lane->state = 1;
                lane->velZ = 800.0f;
            }
        }
        else if (lane->state == 1) {
            if (lbl_1_bss_31C == 5 || lbl_1_bss_31C == 6 || (lbl_1_bss_31C == 7 && WipeCheckEnd())) {
                if (lane->velZ > 0.1) {
                    lane->pos.z += (1.0f / 60.0f) * lane->velZ;
                    Hu3DModelPosSetV(lane->model, &lane->pos);
                    M780_PLAYER_SYNC(player, lane);
                    lane->velZ *= 0.875;
                }
                else {
                    Hu3DModelPosSetV(lane->model, &lane->pos);
                    M780_PLAYER_SYNC(player, lane);
                    lane->velZ = 0.0f;
                }
            }
        }
    }
}

/* Stage setup: pick the road models and rain effects for the chosen course. */
void fn_1_43E8(OMOBJ *obj)
{
    M780STAGE *stage;
    u32 i;

    stage = obj->data;
    switch (lbl_1_bss_3C) {
        case 0:
            stage->road = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E0022, HU_MEMNUM_OVL, HEAP_DATA));
            stage->roadObj = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E0020, HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DModelShadowMapObjSet(stage->roadObj, "m780_05a-road01");
            Hu3DModelShadowMapObjSet(stage->roadObj, "m780_05a-yajirushi");
            stage->mdl4 = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E0021, HU_MEMNUM_OVL, HEAP_DATA));
            stage->mdl8 = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E0023, HU_MEMNUM_OVL, HEAP_DATA));
            break;
        case 1:
            stage->road = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E0026, HU_MEMNUM_OVL, HEAP_DATA));
            stage->roadObj = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E0024, HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DModelShadowMapObjSet(stage->roadObj, "m780_05b-road01");
            Hu3DModelShadowMapObjSet(stage->roadObj, "m780_05b-yajirushi");
            stage->mdl4 = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E0025, HU_MEMNUM_OVL, HEAP_DATA));
            stage->mdl8 = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E0027, HU_MEMNUM_OVL, HEAP_DATA));
            break;
        case 2:
            stage->road = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E002A, HU_MEMNUM_OVL, HEAP_DATA));
            stage->roadObj = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E0028, HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DModelShadowMapObjSet(stage->roadObj, "m780_05c-road01");
            Hu3DModelShadowMapObjSet(stage->roadObj, "m780_05c-shirushi");
            stage->mdl4 = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E0029, HU_MEMNUM_OVL, HEAP_DATA));
            stage->mdl8 = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E002B, HU_MEMNUM_OVL, HEAP_DATA));
            break;
    }
    Hu3DModelAttrSet(stage->mdl4, HU3D_MOTATTR_PAUSE);
    stage->mdl6 = Hu3DModelCreate(HuDataSelHeapReadNum(0x9E002C, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(stage->mdl6, 8);
    Hu3DModelAttrSet(stage->mdl6, HU3D_MOTATTR_PAUSE);
    Hu3DModelShadowSet(stage->mdl6);
    Hu3DModelShadowMapObjSet(stage->mdl8, "doronuma1");
    switch (lbl_1_bss_3C) {
        case 0:
            break;
        case 1:
            stage->hook = Hu3DHookFuncCreate(lbl_1_data_780);
            stage->rain = HuMemDirectMallocNum(HEAP_SYSTEM, 10, HU_MEMNUM_OVL);
            for (i = 0; i < 5; i++) {
                stage->rain[i] = fn_1_67DC(lbl_1_data_318[i]);
            }
            break;
        case 2:
            stage->hook = Hu3DHookFuncCreate(lbl_1_data_780);
            stage->rain = HuMemDirectMallocNum(HEAP_SYSTEM, 10, HU_MEMNUM_OVL);
            for (i = 0; i < 5; i++) {
                stage->rain[i] = fn_1_67DC(lbl_1_data_444[i]);
            }
            break;
    }
    obj->objFunc = fn_1_4858;
}

void fn_1_4858(OMOBJ *obj)
{
    M780STAGE *stage;
    s32 i;

    stage = obj->data;
    lbl_1_bss_31C = MgSeqModeGet();
    if (lbl_1_bss_31C == 5) {
        if (lbl_1_bss_44[0].count < 8) {
            lbl_1_bss_44[0].posX[lbl_1_bss_44[0].count] = 0.0f;
            lbl_1_bss_44[0].posZ[lbl_1_bss_44[0].count] = 0.0f;
            lbl_1_bss_44[0].count++;
        }
        Hu3DModelAttrReset(stage->mdl4, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(stage->mdl6, HU3D_MOTATTR_PAUSE);
        obj->objFunc = fn_1_49B4;
    }
    switch (lbl_1_bss_3C) {
        case 0:
            break;
        case 1:
        case 2:
            for (i = 0; i < 5; i++) {
                fn_1_6CF4(stage->rain[i]);
            }
            break;
    }
}

void fn_1_49B4(OMOBJ *obj)
{
    M780STAGE *stage;
    s32 i;

    stage = obj->data;
    lbl_1_bss_31C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    switch (lbl_1_bss_3C) {
        case 0:
            break;
        case 1:
        case 2:
            for (i = 0; i < 5; i++) {
                fn_1_6CF4(stage->rain[i]);
            }
            break;
    }
}

void fn_1_4A58(OMOBJ *obj)
{
    M780CAM *cam;

    cam = obj->data;
    cam->launched &= ~0xFF;
    cam->stopped &= ~0xFF;
    cam->follow = 1;
    cam->maxZ = -1.0f;
    cam->maxVel = -1.0f;
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 20.0f, 20.0f, 40000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    fn_1_864(3);
    omOutView(NULL);
    obj->objFunc = fn_1_4C38;
}

void fn_1_4C38(OMOBJ *obj)
{
    M780CAM *cam;
    Vec v;

    cam = obj->data;
    lbl_1_bss_31C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    if (lbl_1_bss_31C == 2) {
        if (lbl_1_bss_0 == 0) {
            fn_1_864(1);
        }
        else if (lbl_1_bss_0 == 60) {
            omCameraViewMove(&lbl_1_data_578[3], 120, 1);
        }
        else if (lbl_1_bss_0 == 180) {
            omCameraViewMove(&lbl_1_data_578[2], 50, 0);
        }
        else if (lbl_1_bss_0 >= 230) {
            if (omCameraViewCheck(1) && lbl_1_bss_4 == 0) {
                MgSeqModeNext();
            }
        }
    }
    else {
        if (lbl_1_bss_4 != 0) {
            omCameraViewMove(&lbl_1_data_578[3], 90, 2);
        }
        obj->objFunc = fn_1_4F44;
    }
    if (lbl_1_bss_31C == 2 && lbl_1_bss_0 == 0) {
        v.x = 0.0f;
        v.y = 9000.0f;
        v.z = -1500.0f;
        fn_1_D4(v);
    }
    omOutView(NULL);
}

void fn_1_4F44(OMOBJ *obj)
{
    M780CAM *cam;
    f32 f;

    cam = obj->data;
    lbl_1_bss_31C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    if (lbl_1_bss_31C == 5) {
        if (lbl_1_bss_0 == 0 && lbl_1_bss_4 == 0) {
            omCameraViewMove(&lbl_1_data_578[3], 90, 2);
        }
        if (cam->stopped != 0xFF) {
            if (lbl_1_bss_0 == 89) {
                omCameraViewMove(&lbl_1_data_578[4], 270, 2);
            }
            if (cam->launched == 0xFF) {
                if (cam->follow != 0) {
                    cam->follow = 0;
                    cam->view.center = Center;
                    cam->view.rot = CRot;
                    cam->view.zoom = CZoom;
                    omCameraViewMove(&cam->view, 0, 2);
                }
                else {
                    cam->view.center.z += (1.0f / 60.0f) * cam->maxVel;
                    if (cam->view.center.z >= 10000.0) {
                        cam->view.center.z = 10000.0f;
                    }
                    Center.z = cam->view.center.z;
                }
            }
        }
    }
    if (lbl_1_bss_31C == 5) {
        Vec target;

        f = 0.12 * cam->maxZ - 1000.0;
        if (lbl_1_bss_0 > 0 && lbl_1_bss_0 < 90) {
            lbl_1_bss_30.z += 16.66666753590107;
            lbl_1_bss_18.z += 16.66666753590107;
            Hu3DShadowPosSet(&lbl_1_bss_30, &lbl_1_bss_24, &lbl_1_bss_18);
        }
        else if (lbl_1_bss_0 == 90) {
            Vec v;

            v.x = 0.0f;
            v.y = 14000.0f;
            v.z = 0.0f;
            fn_1_D4(v);
        }
        if (cam->stopped != 0xFF && lbl_1_bss_0 > 90 && (f64)lbl_1_bss_0 <= 390.0) {
            if (cam->follow != 0) {
                lbl_1_bss_30.z += 33.33333507180214;
                lbl_1_bss_18.z += 33.33333507180214;
                target = lbl_1_bss_18;
                target.z += f;
            }
            else {
                lbl_1_bss_30.z += (1.0f / 60.0f) * cam->maxVel;
                lbl_1_bss_18.z = 200.0 + cam->view.center.z;
                target = lbl_1_bss_18;
            }
            Hu3DShadowPosSet(&lbl_1_bss_30, &lbl_1_bss_24, &target);
        }
    }
    else if (lbl_1_bss_31C == 7) {
        if (lbl_1_bss_0 == 60) {
            Vec v;

            v.x = 0.0f;
            v.y = 14000.0f;
            v.z = 200.0f;
            fn_1_D4(v);
        }
        else if (lbl_1_bss_0 > 60) {
            Vec v;

            v.x = 0.0f;
            v.y = 14000.0f;
            v.z = 200.0 + Center.z;
            fn_1_D4(v);
        }
    }
    omOutView(NULL);
}

void ObjectSetup(void)
{
    s32 i;
    s16 light;
    OMOBJ *obj;
    M780PLAYER *player;
    void *unused;
    Vec shadowPos;
    Vec shadowUp;
    Vec shadowTarget;
    s32 tag;
    char *modeName;

    lbl_1_bss_370 = omInitObjMan(200, 0x2000);
    omGameSysInit(lbl_1_bss_370);
    if (!_CheckFlag(0x30005)) {
        tag = 1;
    }
    else {
        tag = 0;
    }
    lbl_1_bss_374 = tag;
    if (lbl_1_bss_374) {
        modeName = "TAG MATCH";
    }
    else {
        modeName = "SINGLE";
    }
    OSReport("***\n*** M780 : Running as %s mode.\n***\n", modeName);
    lbl_1_bss_368 = omAddObjEx(lbl_1_bss_370, 103, 0, 0, -1, fn_1_C08);
    for (i = 0; i < 8; i++) {
        obj = lbl_1_bss_344[i] = omAddObjEx(lbl_1_bss_370, 102, 0, 0, -1, fn_1_2484);
        obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M780PLAYER), HU_MEMNUM_OVL);
        player = obj->data;
        player->no = i;
        obj->work[0] = i;
        player->charNo = GwPlayerConf[player->no].charNo;
        player->grp = GwPlayerConf[player->no].grp;
        player->padNo = GwPlayerConf[player->no].padNo;
        player->iscom = GwPlayerConf[player->no].iscom;
        player->dif = GwPlayerConf[player->no].dif;
    }
    for (i = 0; i < 8; i++) {
        obj = lbl_1_bss_324[i] = omAddObjEx(lbl_1_bss_370, 101, 0, 0, -1, fn_1_2C94);
        obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x80, HU_MEMNUM_OVL);
        unused = obj->data;
        obj->work[0] = i;
    }
    lbl_1_bss_320 = omAddObjEx(lbl_1_bss_370, 100, 0, 0, -1, fn_1_43E8);
    lbl_1_bss_320->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x10, HU_MEMNUM_OVL);
    lbl_1_bss_364 = omAddObjEx(lbl_1_bss_370, 32730, 0, 0, -1, fn_1_4A58);
    lbl_1_bss_364->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M780CAM), HU_MEMNUM_OVL);
    shadowPos.x = shadowPos.y = shadowPos.z = 0.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTarget.x = shadowTarget.y = shadowTarget.z = 0.0f;
    fn_1_0(shadowPos);
    fn_1_34(shadowUp);
    fn_1_68(shadowTarget);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    Hu3DShadowCreate(15.0f, 1.0f, 15300.0f);
    Hu3DShadowSizeSet(0x1E0);
    Hu3DShadowTPLvlSet(0.4f);
    switch (frandmod(3)) {
        case 0:
            lbl_1_bss_3C = 0;
            break;
        case 1:
            lbl_1_bss_3C = 1;
            break;
        case 2:
            lbl_1_bss_3C = 2;
            break;
    }
    Hu3DLighInit();
    light = Hu3DGLightCreate(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    Hu3DGLightPosAimSetV(light, &lbl_1_data_48, &lbl_1_data_54);
    Hu3DGLightStaticSet(light, 1);
    Hu3DGLightInfinitytSet(light);
    switch (lbl_1_bss_3C) {
        case 0:
        case 2:
            Hu3DGLightColorSet(light, 255, 255, 255, 255);
            break;
        case 1:
            Hu3DGLightColorSet(light, 127, 127, 127, 255);
            break;
    }
    frandom(OSGetTime() & 0xFFFFFFFF);
    lbl_1_bss_40 = omAddObjEx(lbl_1_bss_370, 104, 0, 0, -1, fn_1_98C);
    MgSeqCreate(&lbl_1_data_0);
}

void fn_1_5CA8(s16 mode, s16 frame)
{
    MgSeqModeNext();
}

void fn_1_5CC8(s16 mode, s16 frame)
{
    if (frame == 0) {
        switch (lbl_1_bss_3C) {
            case 1:
                if (lbl_1_bss_44[1].count < 8) {
                    lbl_1_bss_44[1].posX[lbl_1_bss_44[1].count] = 0.0f;
                    lbl_1_bss_44[1].posZ[lbl_1_bss_44[1].count] = 0.0f;
                    lbl_1_bss_44[1].count++;
                }
                break;
            case 2:
                if (lbl_1_bss_44[2].count < 8) {
                    lbl_1_bss_44[2].posX[lbl_1_bss_44[2].count] = 0.0f;
                    lbl_1_bss_44[2].posZ[lbl_1_bss_44[2].count] = 0.0f;
                    lbl_1_bss_44[2].count++;
                }
                break;
        }
        if (lbl_1_bss_44[8].count < 8) {
            lbl_1_bss_44[8].posX[lbl_1_bss_44[8].count] = 0.0f;
            lbl_1_bss_44[8].posZ[lbl_1_bss_44[8].count] = 0.0f;
            lbl_1_bss_44[8].count++;
        }
    }
    if (lbl_1_bss_4 != 0) {
        if (frame == 230) {
            MgSeqModeChangeOff();
        }
        else if (frame == 480) {
            MgSeqModeChangeOn();
            MgSeqModeSet(5);
        }
    }
}

void fn_1_5EE4(s16 mode, s16 frame)
{
    if (frame == 0) {
        lbl_1_bss_2CC = HuAudBGMPlay(65);
    }
}

void fn_1_5F24(s16 mode, s16 frame) { }

void fn_1_5F28(s16 mode, s16 frame)
{
    if (frame == 0) {
        HuAudSStreamFadeOut(lbl_1_bss_2CC, 1000);
    }
}

void fn_1_5F68(s16 mode, s16 frame) { }

void fn_1_5F6C(s16 mode, s16 frame) { }

void fn_1_5F70(s16 mode, s16 frame)
{
    if (frame >= 60) {
        MgSeqModeNext();
    }
}

void fn_1_5FA0(s16 mode, s16 frame)
{
    s32 i;

    HuAudSStreamFadeOut(lbl_1_bss_2CC, 1000);
    for (i = 0; i < 9; i++) {
        if (lbl_1_bss_44[i].seNo != -1) {
            HuAudFXFadeOut(lbl_1_bss_44[i].seNo, 1000);
        }
    }
    MgSeqModeNext();
    omOvlReturnEx(1, 1);
}

M780RAIN lbl_1_data_708[2] = {
    { { -2000.0f, 0.0f, -2500.0f }, { 2000.0f, 3000.0f, 12500.0f }, 5000.0f, 0.0f, 0.0f, -0.5f, 1000, 0, NULL, 5000.0f, 0x20, { 0 }, 1 },
    { { -2000.0f, 0.0f, -2500.0f }, { 2000.0f, 3000.0f, 12500.0f }, 800.0f, 0.0f, 0.0f, 1.0f, 1000, 0, NULL, 800.0f, 0x80, { 0 }, 0 },
};
void (*lbl_1_data_780)(HU3D_MODEL *model, Mtx *mtx) = fn_1_7274;
