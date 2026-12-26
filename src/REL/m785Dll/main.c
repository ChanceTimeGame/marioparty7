#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/wipe.h"
#include "game/hu3d.h"
#include "game/mgseq.h"
#include "game/mic.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/window.h"

/* m785: voice recognition minigame. Say the name of the item shown before time runs out. */

extern void OSReport(const char *fmt, ...);
extern int printf(const char *fmt, ...);
extern void *memset(void *dst, int val, u32 n);
extern double sin(double x);

/* Per-player work, attached to the player object. */
typedef struct M785Player_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s32 playerNo;
    /* 0x08 */ s32 charNoCopy;
    /* 0x0C */ s32 charNo;
    /* 0x10 */ s32 padNo;
    /* 0x14 */ s32 dif;
    /* 0x18 */ s32 level;
    /* 0x1C */ u8 unk1C[0x58 - 0x1C];
} M785PLAYER; /* size 0x58 */

typedef struct M785Slot_s {
    /* 0x00 */ s32 used;
    /* 0x04 */ s32 unk4[3];
    /* 0x10 */ s32 unk10;
} M785SLOT; /* size 0x14 */

typedef struct M785Value_s {
    /* 0x0 */ s32 used;
    /* 0x4 */ f32 val;
} M785VALUE;

/* Data */
s32 lbl_1_data_0[14] = { 0xAC0000, 0x4B0000, 0xDD0000, 0x1090000, 0x1010000, 0x200000, 0xFA0000, 0x440000, 0xEA0000,
    0xD60000, 0x3D0000, 0xD60000, 0xD60000, 0xD60000 };
s32 lbl_1_data_38[6] = { 0xB00000, 0xAA007B, 0xB0001D, 0xB0001E, 0xB0001D, 0xB0001E };
s32 lbl_1_data_50[6] = { 0, 1, 1, 1, 0, 0 };
u8 lbl_1_data_68[6] = { 3, 3, 3, 3, 3, 3 };
u8 lbl_1_data_6E[6] = { 0, 1, 1, 1, 1, 1 };
u8 lbl_1_data_74[6] = { 8, 8, 8, 8, 8, 8 };
s32 lbl_1_data_7C[6] = { 0, 0, 0, 0, 0, 0 };
s16 lbl_1_data_94 = -1;
s32 lbl_1_data_98 = -1;
s32 lbl_1_data_9C = -1;
s32 lbl_1_data_A0 = -1;
s32 lbl_1_data_A4 = 1;
s32 lbl_1_data_A8[2] = { -1, 300 };
s32 lbl_1_data_B0 = -1;
s32 lbl_1_data_B4[6] = { 5, 0, 1, 2, 3, 4 };
s32 lbl_1_data_CC[5] = { 0, 1, 2, 3, 4 };
s32 lbl_1_data_E0[5] = { 0 };

void fn_1_3BF8(s16 mode, s16 frame);
void fn_1_3BFC(s16 mode, s16 frame);
void fn_1_3C00(s16 mode, s16 frame);
void fn_1_3C04(s16 mode, s16 frame);
void fn_1_3C08(s16 mode, s16 frame);
void fn_1_3C0C(s16 mode, s16 frame);
void fn_1_3C10(s16 mode, s16 frame);
void fn_1_4D50(s16 mode, s16 frame);
void fn_1_4E94(s16 mode, s16 frame);

MGSEQPARAM lbl_1_data_F4
    = { 0, 0, fn_1_4D50, fn_1_3BF8, fn_1_3BFC, fn_1_3C00, fn_1_3C04, fn_1_3C08, fn_1_3C0C, fn_1_3C10, fn_1_4E94 };
Vec lbl_1_data_11C = { 0.0f, 5000.0f, 0.0f };
Vec lbl_1_data_128 = { 0.0f, -0.5f, -1.0f };
GXColor lbl_1_data_134 = { 0xB0, 0xB0, 0xFF, 0xFF };

/* Bss, declared in reverse so it is emitted in address order. */
M785VALUE lbl_1_bss_110[4][16];
M785SLOT lbl_1_bss_70[8];
OMOBJ *lbl_1_bss_6C;
OMOBJ *lbl_1_bss_68;
OMOBJ *lbl_1_bss_64;
OMOBJ *lbl_1_bss_60;
s32 lbl_1_bss_5C;
HUPROCESS *lbl_1_bss_58;
s16 lbl_1_bss_54;
s32 lbl_1_bss_50;
s16 lbl_1_bss_4E;
s16 lbl_1_bss_4C;
HUMCLISTENER lbl_1_bss_48;
s32 lbl_1_bss_44;
s32 lbl_1_bss_40;
s32 lbl_1_bss_3C;
HUMCRESULT *lbl_1_bss_28[5];
s32 lbl_1_bss_24;
s32 lbl_1_bss_20;
s32 lbl_1_bss_1C;
s32 lbl_1_bss_18;
s32 lbl_1_bss_14;
s32 lbl_1_bss_10;
s32 lbl_1_bss_C;
MGTIMER *lbl_1_bss_8;
HUPROCESS *lbl_1_bss_4;
s32 lbl_1_bss_0;

static inline f32 M785VecLen2D(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

f32 fn_1_0(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

void fn_1_134(f32 *x, f32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M785VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

void fn_1_2DC(s32 *x, s32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M785VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

/* The original has _prolog/_epilog inside this unit, after the math helpers (copy of REL/executor.c). */
typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

void ObjectSetup(void);

int _prolog(void)
{
    const VoidFunc *ctors = _ctors;
    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    ObjectSetup();
    return 0;
}

void _epilog(void)
{
    const VoidFunc *dtors = _dtors;
    while (*dtors != 0) {
        (**dtors)();
        dtors++;
    }
}

/* Debug camera control. */
void fn_1_5CC(void)
{
    s32 zoomOut;

    Center.x += 5.0 * (((HuPadBtn[0] & 2) != 0) - ((HuPadBtn[0] & 1) != 0));
    Center.y += 25.0 * (((HuPadBtn[0] & 8) != 0) - ((HuPadBtn[0] & 4) != 0));
    zoomOut = 0;
    if ((HuPadBtn[0] & 0x800) && CZoom > 25.0f) {
        zoomOut = 1;
    }
    CZoom += 25.0 * (((HuPadBtn[0] & 0x400) != 0) - zoomOut);
    CZoom = CZoom <= 0.0f ? 25.0f : CZoom;
    CRot.y += HuPadSubStkX[0] / 32.0;
    CRot.x += HuPadSubStkY[0] / -32.0;
}

void fn_1_8C8(s32 type, s32 padNo)
{
    HuMCSelWinContextKill();
    HuMCListenerCreate(type == 0 ? lbl_1_bss_4E : lbl_1_bss_4C, lbl_1_bss_48, padNo);
}

void fn_1_93C(s32 unused, s32 padNo)
{
    if (!lbl_1_bss_24) {
        HuMCSelWinCreate(-10001.0f, -10003.0f);
        HuMCSelWinItemSet(lbl_1_bss_20 == 0 ? MAKE_MESSID(0x29, 0xF) : MAKE_MESSID(0x29, 0xA), lbl_1_bss_20 == 0 ? 1 : 5, padNo);
        lbl_1_bss_24 = 1;
    }
}

void fn_1_A08(void)
{
    if (lbl_1_bss_24) {
        HuMCSelWinKill();
        HuMCSelWinContextKill();
        lbl_1_bss_24 = 0;
    }
}

/* Recognition listener: prints the result and maps the recognized word to data_B0. */
void fn_1_A50(HUMCRESULT *result)
{
    s32 i;
    MCResponseEntry_s *nbest;

    if (HuMCUnkResponseCheck()) {
        OSReport("nbest\n");
        lbl_1_data_B0 = -3;
        return;
    }
    printf("\nresult:%d\n", result->status);
    printf("confLvl:%d\n", result->score);
    for (i = 0; i < result->count; i++) {
        printf("wordNum %d wordNo %d\n", result->count, result->result ? *result->result : -1);
    }
    for (i = 0; i < -9; i++) {
        nbest = &result->entry[i];
        if (nbest) {
            printf("%d:confLvl %d wordNum %d wordNo %d \n", i, nbest->score, nbest->count, nbest->result ? *nbest->result : -1);
        }
    }
    if (result->status != 0 || result->count == 0) {
        return;
    }
    if (result->score < 3000) {
        lbl_1_data_B0 = -2;
        return;
    }
    switch (*result->result) {
        case 0:
            lbl_1_data_B0 = 0;
            break;
        case 1:
            lbl_1_data_B0 = 1;
            break;
        case 2:
            lbl_1_data_B0 = 2;
            break;
        case 3:
            lbl_1_data_B0 = 3;
            break;
        case 4:
            lbl_1_data_B0 = 4;
            break;
    }
}

void fn_1_C58(s32 type, f32 val)
{
    s32 i;

    for (i = 0; i < (type ? 3 : 16); i++) {
        if (lbl_1_bss_110[type][i].used == 0) {
            lbl_1_bss_110[type][i].used = 1;
            lbl_1_bss_110[type][i].val = val;
            break;
        }
    }
}

#define M785_PLAYER_MOT(i)                                                                                          \
    Hu3DMotionShiftSet(lbl_1_bss_64->mdlId[0], lbl_1_bss_64->mtnId[i], lbl_1_data_7C[i], lbl_1_data_74[i], \
        lbl_1_data_6E[i] ? 0 : HU3D_MOTATTR_LOOP)

void fn_1_D00(OMOBJ *obj)
{
    s32 unk14;
    s32 unk10;
    s32 unkC;
    s32 no;
    s32 motId;
    s32 shiftId;
    M785PLAYER *work;
    static f32 lbl_1_data_194[2] = { 90.0f, 90.0f };

    work = obj->data;
    unk14 = 0;
    unk10 = 0;
    unkC = 0;
    no = work->no;
    lbl_1_bss_5C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    motId = Hu3DMotionIDGet(lbl_1_bss_64->mdlId[0]);
    shiftId = Hu3DMotionShiftIDGet(lbl_1_bss_64->mdlId[0]);
    if (Hu3DMotionEndCheck(lbl_1_bss_64->mdlId[0]) && motId >= lbl_1_bss_64->mtnId[1] && motId <= lbl_1_bss_64->mtnId[5]
        && (shiftId == -1 || shiftId < lbl_1_bss_64->mtnId[1] || shiftId > lbl_1_bss_64->mtnId[5])) {
        M785_PLAYER_MOT(0);
    }
    if (Hu3DMotionEndCheck(lbl_1_bss_60->mdlId[0]) && lbl_1_bss_60->mtnId[1] == Hu3DMotionIDGet(lbl_1_bss_60->mdlId[0])
        && lbl_1_bss_60->mtnId[0] != Hu3DMotionShiftIDGet(lbl_1_bss_60->mdlId[0])) {
        Hu3DMotionShiftSet(lbl_1_bss_60->mdlId[0], lbl_1_bss_60->mtnId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
}

/* Ease in, hold, ease out. Returns progress in [0, 1]. */
f32 fn_1_FD0(f32 t, f32 a, f32 b, f32 c)
{
    f32 total = c / 2.0f + (a / 2.0f + b);
    return t < a ? (1.0f + t) / 2.0f * t / a / total
        : t < a + b ? (1.0f + a) / 2.0f * a / a / total + (t - a) / total
        : t < c + (a + b) - 1.0f
        ? 1.0f - (1.0f + (c + (a + b) - t - 1.0f)) / 2.0f * (c + (a + b) - 1.0f - t - 1.0f) / (c - 1.0f) / total
        : 1.0f;
}

/* Mic process: waits for a recognized word (or a pad choice) and stores it in data_B0. */
void fn_1_1194(void)
{
    M785PLAYER *work;
    s32 mode;

    work = lbl_1_bss_64->data;
    if (HuMCMicGet() == 1) {
        HuMCSelWinContextSet(lbl_1_bss_20 == 0 ? lbl_1_bss_4E : lbl_1_bss_4C, 0, work->padNo);
        lbl_1_data_B0 = HuMCSelWinChoiceGet();
        lbl_1_bss_28[0] = HuMCCurResponseGet();
        if (lbl_1_bss_28[0]->status == -1 || lbl_1_bss_28[0]->score < 3000) {
            lbl_1_data_B0 = -2;
        }
        else if (HuMCUnkResponseCheck()) {
            lbl_1_data_B0 = -3;
            lbl_1_data_B0 = HuMCNewResponseGet(MAKE_MESSID(0x29, 0xA));
            if (lbl_1_data_B0 == -1) {
                lbl_1_data_B0 = -4;
                while (lbl_1_data_B0 != -1) {
                    HuPrcVSleep();
                }
            }
        }
    }
    else {
        mode = 0;
        fn_1_93C(0, work->padNo);
        HuMCSelWinContextSet(lbl_1_bss_20 == 0 ? lbl_1_bss_4E : lbl_1_bss_4C, 0, work->padNo);
        while (TRUE) {
            lbl_1_bss_28[0] = HuMCCurResponseGet();
            if (lbl_1_bss_28[0]->status == 0) {
                lbl_1_data_B0 = *lbl_1_bss_28[0]->result;
                break;
            }
            mode = (s16)HuMCSelModeGet();
            HuPrcVSleep();
            if (mode != 0 && (HuPadBtnDown[work->padNo] & 0x20)) {
                HuMCResponseGet2();
                HuPrcVSleep();
                fn_1_93C(0, work->padNo);
                HuMCSelWinContextSet(lbl_1_bss_20 == 0 ? lbl_1_bss_4E : lbl_1_bss_4C, 0, work->padNo);
                HuPrcVSleep();
            }
        }
    }
    while (lbl_1_data_B0 != -1) {
        HuPrcVSleep();
    }
}

static inline void M785CoinSet(s32 playerNo, s16 coin)
{
    if (!_CheckFlag(0x10010)) {
        GwPlayer[playerNo].mgCoinBonus = coin;
    }
}

static inline void M785MicKill(void)
{
    fn_1_A08();
    if (lbl_1_bss_4) {
        HuMCSelWinContextKill();
        HuPrcKill(lbl_1_bss_4);
    }
    lbl_1_bss_4 = NULL;
    lbl_1_data_B0 = -1;
}

#define M785_STAGE_MOT() \
    Hu3DMotionShiftSet(lbl_1_bss_60->mdlId[0], lbl_1_bss_60->mtnId[1], 0.0f, 8.0f, 0)

/* Stage object: runs the round state machine. */
void fn_1_156C(OMOBJ *obj)
{
    s32 i;
    M785PLAYER *work;
    s32 mdl;
    s32 time;
    s32 mdl10;
    s32 mdl11;
    s32 deadNo; // MATCH HACK
    s32 mdl3;
    s32 time10;
    s32 time11;
    f32 deadA; // MATCH HACK
    f32 t;
    f32 t10;
    f32 t11;
    f32 scale;
    f32 deadB; // MATCH HACK
    f32 flip;

    work = lbl_1_bss_64->data;
    lbl_1_bss_5C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    lbl_1_data_9C++;
    lbl_1_data_9C %= 0xF0000000;
    if (lbl_1_bss_3C > 0) {
        lbl_1_bss_3C++;
        lbl_1_bss_3C = lbl_1_bss_3C >= 60 ? 0 : lbl_1_bss_3C;
        scale = 1.0 + 0.1 * (1.0 + sin(3.141592653589793 * (360.0f * (lbl_1_bss_3C / 60.0f)) / 180.0));
        Hu3DModelScaleSet(lbl_1_bss_60->mdlId[7], scale, scale, scale);
    }
    if (lbl_1_bss_5C != 5) {
        return;
        /* MATCH HACK */
        HuAudFXPlay(lbl_1_bss_10 ? 1 : 2);
        deadNo = lbl_1_bss_10 * 3;
        HuAudFXPlay(deadNo);
        HuAudFXPlay(deadNo);
        deadA = lbl_1_bss_10;
        deadB = lbl_1_bss_10;
        Hu3DModelScaleSet(0, deadA, deadA, deadA);
        Hu3DModelScaleSet(0, deadA, deadA, deadA);
        Hu3DModelScaleSet(0, deadA, deadA, deadA);
        Hu3DModelScaleSet(0, deadB, deadB, 1.0f);
    }
    lbl_1_bss_10++;
    switch (lbl_1_bss_C) {
        case 0:
            if (lbl_1_bss_10 == 1) {
                lbl_1_data_A8[0] = HuWinExCreate(16.0f, 346.0f, 0x220, 0x44, 0);
                HuWinExOpen(lbl_1_data_A8[0]);
                if (work->padNo != -1) {
                    HuWinActivePadSet(lbl_1_data_A8[0],
                        work->padNo == 0       ? 1
                            : work->padNo == 1 ? 2
                            : work->padNo == 2 ? 4
                            : work->padNo == 3 ? 8
                                               : 15);
                }
                HuWinMesSet(lbl_1_data_A8[0], MAKE_MESSID(0x29, 6));
                if (work->padNo == -1) {
                    HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, 60);
                }
                M785_STAGE_MOT();
                lbl_1_bss_10++;
            }
            if (lbl_1_bss_10 == 3) {
                HuWinMesSet(lbl_1_data_A8[0], MAKE_MESSID(0x29, 7));
                if (work->padNo == -1) {
                    HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, 60);
                }
                M785_STAGE_MOT();
                lbl_1_bss_10++;
            }
            if (lbl_1_bss_10 == 6) {
                HuWinMesSet(lbl_1_data_A8[0], MAKE_MESSID(0x29, 0));
                if (work->padNo == -1) {
                    HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, 60);
                }
                M785_STAGE_MOT();
                lbl_1_bss_C++;
                lbl_1_bss_10 = 0;
            }
            else if (HuWinStatGet(lbl_1_data_A8[0]) != 0) {
                lbl_1_bss_10--;
            }
            break;
        case 1:
            if (work->padNo == -1) {
                if (lbl_1_bss_10 >= 60) {
                    lbl_1_bss_4 = NULL;
                    lbl_1_data_B0 = -1;
                    lbl_1_bss_C++;
                    lbl_1_bss_10 = 0;
                    M785_PLAYER_MOT(1);
                    lbl_1_bss_20 = 1;
                }
                break;
            }
            if (lbl_1_bss_10 == 1) {
                lbl_1_bss_4 = HuPrcChildCreate(fn_1_1194, 0x66, 0x1800, 0, lbl_1_bss_58);
            }
            if (lbl_1_data_B0 > -1) {
                fn_1_A08();
                if (lbl_1_bss_4) {
                    HuMCSelWinContextKill();
                    HuPrcKill(lbl_1_bss_4);
                }
                lbl_1_bss_4 = NULL;
                lbl_1_data_B0 = -1;
                lbl_1_bss_C++;
                lbl_1_bss_10 = 0;
                M785_PLAYER_MOT(1);
                lbl_1_bss_20 = 1;
            }
            else if (lbl_1_data_B0 < -1) {
                lbl_1_data_B0 = -1;
            }
            break;
        case 2:
            if (lbl_1_bss_10 == 1) {
                M785_STAGE_MOT();
                HuWinMesSet(lbl_1_data_A8[0], MAKE_MESSID(0x29, 1));
            }
            if (lbl_1_bss_10 != 1 && HuWinStatGet(lbl_1_data_A8[0]) == 0) {
                lbl_1_bss_44++;
                for (i = 0; i < lbl_1_data_B4[0]; i++) {
                    mdl = lbl_1_bss_60->mdlId[i + 2];
                    if (lbl_1_bss_40 == 0) {
                        time = lbl_1_bss_44 - i * 30;
                        time = time < 0 ? 0 : time;
                        if (time == 0) {
                            Hu3DModelAttrSet(mdl, 1);
                        }
                        else {
                            t = time > 40 ? 1.0f : time / 40.0f;
                            t = 0.5f * t + 0.5f * (1.0f - (1.0f - t) * (1.0f - t));
                            Hu3DModelAttrReset(mdl, 1);
                            Hu3DModelAttrSet(mdl, 0x400000);
                            Hu3DModelPosSet(mdl, 150.0f * (i - (lbl_1_data_B4[0] - 1) / 2.0f), 275.0f + 500.0f * (1.0f - t), -120.0f);
                            Hu3DModelRotSet(mdl, 0.0f, 0.0f, 1.5f * (360.0f * (1.0f - t)));
                            if (time == 5) {
                                HuAudFXPlay(0x7B1);
                            }
                        }
                        if (lbl_1_bss_44 == lbl_1_data_B4[0] * 30 + 55) {
                            lbl_1_bss_40++;
                            lbl_1_bss_44 = 0;
                        }
                    }
                    else if (lbl_1_bss_40 == 1) {
                        flip = lbl_1_bss_44 < 15 ? lbl_1_bss_44 / 15.0f
                            : lbl_1_bss_44 < 165 ? 1.0f
                            : lbl_1_bss_44 < 180 ? 1.0f - (lbl_1_bss_44 - 165) / 15.0f
                                                 : 0.0f;
                        if (lbl_1_bss_44 == 1 || lbl_1_bss_44 == 165) {
                            HuAudFXPlay(0x7B2);
                        }
                        Hu3DModelRotSet(mdl, 0.0f, 180.0f * flip, 0.0f);
                        Hu3DModelAttrReset(mdl, 0x400000);
                        if (lbl_1_bss_44 >= 190) {
                            lbl_1_bss_40++;
                        }
                    }
                }
                if (lbl_1_bss_40 == 2) {
                    lbl_1_bss_C++;
                    lbl_1_bss_10 = 0;
                }
            }
            break;
        case 3:
            if (lbl_1_bss_10 == 1) {
                do {
                    lbl_1_bss_14 = rand8() % lbl_1_data_B4[0];
                } while (lbl_1_data_E0[lbl_1_bss_14] != 0);
                lbl_1_data_E0[lbl_1_bss_14] = 1;
                mdl3 = lbl_1_bss_60->mdlId[7];
                Hu3DModelAttrReset(mdl3, 1);
                Hu3DModelPosSet(mdl3, 150.0f * (lbl_1_bss_14 - (lbl_1_data_B4[0] - 1) / 2.0f), 275.0f, -120.0f);
                HuAudFXPlay(0x7B3);
                HuWinMesSet(lbl_1_data_A8[0], MAKE_MESSID(0x29, 2));
                M785_STAGE_MOT();
                lbl_1_data_B0 = -1;
            }
            else if (lbl_1_bss_10 == 2) {
                if (HuWinStatGet(lbl_1_data_A8[0]) == 0) {
                    if (lbl_1_bss_8) {
                        if (lbl_1_bss_8) {
                            MgTimerKill(lbl_1_bss_8);
                            lbl_1_bss_8 = NULL;
                        }
                    }
                    lbl_1_bss_8 = MgTimerCreate(0);
                    MgTimerParamSet(lbl_1_bss_8, 600, 0, 0);
                    MgTimerRecordDispOn(lbl_1_bss_8);
                    MgTimerModeOnSet(lbl_1_bss_8, 1);
                    if (work->padNo != -1) {
                        lbl_1_bss_4 = HuPrcChildCreate(fn_1_1194, 0x66, 0x1800, 0, lbl_1_bss_58);
                    }
                }
                else {
                    lbl_1_bss_10 = 1;
                }
            }
            lbl_1_bss_3C = lbl_1_bss_3C == 0 ? 1 : lbl_1_bss_3C;
            if (lbl_1_bss_10 < 2) {
                break;
            }
            if (work->padNo == -1 && lbl_1_bss_10 == 110) {
                s32 rate[4] = { 50, 50, 75, 90 };
                lbl_1_data_B0 = rand8() / 255.0f <= rate[work->dif] / 100.0f ? lbl_1_data_CC[lbl_1_bss_14]
                                                                             : (lbl_1_data_CC[lbl_1_bss_14] + 1) % 5;
            }
            if (lbl_1_data_B0 > -1) {
                M785_PLAYER_MOT(1);
                lbl_1_bss_18 = lbl_1_data_B0;
                lbl_1_bss_C++;
                lbl_1_bss_10 = 0;
            }
            if (lbl_1_data_B0 == -2) {
                MgTimerModeOffSet(lbl_1_bss_8);
                HuWinMesSet(lbl_1_data_A8[0], MAKE_MESSID(0x29, 5));
                M785_STAGE_MOT();
                lbl_1_bss_C = 7;
                break;
            }
            if (lbl_1_data_B0 == -3) {
                MgTimerModeOffSet(lbl_1_bss_8);
            }
            if (lbl_1_data_B0 == -4) {
                MgTimerModeOnSet(lbl_1_bss_8, 1);
                lbl_1_data_B0 = -1;
            }
            if (lbl_1_bss_C == 3 && lbl_1_bss_10 > 2 && MgTimerDoneCheck(lbl_1_bss_8)) {
                HuWinMesSet(lbl_1_data_A8[0], MAKE_MESSID(0x29, 9));
                M785_STAGE_MOT();
                lbl_1_bss_C = 9;
                lbl_1_bss_10 = 0;
            }
            if (lbl_1_bss_C != 3) {
                MgTimerModeOnSet(lbl_1_bss_8, 1);
                lbl_1_bss_8->stopF = TRUE;
                M785MicKill();
            }
            break;
        case 7:
            if (HuWinStatGet(lbl_1_data_A8[0]) == 0) {
                MgTimerModeOnSet(lbl_1_bss_8, 1);
                lbl_1_data_B0 = -1;
                lbl_1_bss_C = 3;
            }
            else {
                lbl_1_bss_10--;
            }
            break;
        case 4:
            Hu3DModelAttrSet(lbl_1_bss_60->mdlId[7], 1);
            if (lbl_1_bss_10 == 1) {
                if (lbl_1_bss_18 == lbl_1_data_CC[lbl_1_bss_14]) {
                    lbl_1_bss_C = 5;
                    lbl_1_bss_10 = 0;
                    lbl_1_bss_1C++;
                }
                else {
                    lbl_1_bss_C = 6;
                    lbl_1_bss_10 = 0;
                }
            }
            break;
        case 5:
            if (lbl_1_bss_10 == 1) {
                if (lbl_1_data_B4[0] <= lbl_1_bss_1C) {
                    HuWinMesSet(lbl_1_data_A8[0], MAKE_MESSID(0x29, 8));
                }
                else {
                    HuWinMesSet(lbl_1_data_A8[0], MAKE_MESSID(0x29, 3));
                }
                M785_STAGE_MOT();
                HuAudFXPlay(0xC);
            }
            if (lbl_1_bss_10 <= 45) {
                Hu3DModelRotSet(lbl_1_bss_60->mdlId[lbl_1_bss_14 + 2], 0.0f, 180.0f * (lbl_1_bss_10 / 45.0f), 0.0f);
            }
            if (lbl_1_bss_10 >= 150) {
                if (lbl_1_data_B4[0] <= lbl_1_bss_1C) {
                    lbl_1_bss_C = 10;
                    lbl_1_bss_10 = 0;
                }
                else {
                    lbl_1_bss_C = 3;
                    lbl_1_bss_10 = 0;
                }
            }
            break;
        case 6:
            if (lbl_1_bss_10 == 1) {
                HuWinMesSet(lbl_1_data_A8[0], MAKE_MESSID(0x29, 4));
                M785_STAGE_MOT();
                HuAudFXPlay(0xD);
            }
            if (lbl_1_bss_10 <= 45) {
                Hu3DModelRotSet(lbl_1_bss_60->mdlId[lbl_1_bss_14 + 2], 0.0f, 180.0f * (lbl_1_bss_10 / 45.0f), 0.0f);
            }
            if (lbl_1_bss_10 >= 55 && lbl_1_bss_10 <= 100) {
                for (i = 0; i < lbl_1_data_B4[0]; i++) {
                    if (lbl_1_data_E0[i] == 0) {
                        Hu3DModelRotSet(lbl_1_bss_60->mdlId[i + 2], 0.0f, 180.0f * ((lbl_1_bss_10 - 55) / 45.0f), 0.0f);
                    }
                }
                if (lbl_1_bss_10 == 55) {
                    HuAudFXPlay(0x7B2);
                }
            }
            if (lbl_1_bss_10 >= 150) {
                lbl_1_bss_C = 11;
                lbl_1_bss_10 = 0;
            }
            break;
        case 8:
            break;
        case 9:
            Hu3DModelAttrSet(lbl_1_bss_60->mdlId[7], 1);
            if (HuWinStatGet(lbl_1_data_A8[0]) != 0) {
                lbl_1_bss_10--;
                break;
            }
            if (lbl_1_bss_10 >= 55 && lbl_1_bss_10 <= 100) {
                for (i = 0; i < lbl_1_data_B4[0]; i++) {
                    if (lbl_1_data_E0[i] == 0 || i == lbl_1_bss_14) {
                        Hu3DModelRotSet(lbl_1_bss_60->mdlId[i + 2], 0.0f, 180.0f * ((lbl_1_bss_10 - 55) / 45.0f), 0.0f);
                    }
                }
                if (lbl_1_bss_10 == 55) {
                    HuAudFXPlay(0x7B2);
                }
            }
            if (lbl_1_bss_10 >= 150) {
                lbl_1_data_B0 = -1;
                lbl_1_bss_C = 11;
                lbl_1_bss_10 = 0;
            }
            break;
        case 10:
            if (lbl_1_bss_10 == 1 && lbl_1_data_A8[0] != -1) {
                HuAudSStreamAllFadeOut(1000);
                HuWinExClose(lbl_1_data_A8[0]);
                lbl_1_data_A8[0] = -1;
            }
            if (lbl_1_bss_10 == 40) {
                M785_PLAYER_MOT(4);
                M785CoinSet(work->playerNo, 10);
                HuAudJinglePlay(0x68);
            }
            if (lbl_1_bss_10 == 1) {
                HuAudFXPlay(0x7B1);
            }
            if (lbl_1_bss_10 > 0 && lbl_1_bss_10 < 40) {
                for (i = 0; i < lbl_1_data_B4[0]; i++) {
                    mdl10 = lbl_1_bss_60->mdlId[i + 2];
                    time10 = lbl_1_bss_10;
                    t10 = time10 > 40 ? 1.0f : time10 / 40.0f;
                    t10 = 1.0f - t10;
                    if (lbl_1_bss_10 >= 39) {
                        Hu3DModelAttrSet(mdl10, 1);
                    }
                    else {
                        Hu3DModelAttrReset(mdl10, 1);
                    }
                    Hu3DModelAttrSet(mdl10, 0x400000);
                    Hu3DModelPosSet(mdl10, 150.0f * (i - (lbl_1_data_B4[0] - 1) / 2.0f), 275.0f + 500.0f * (1.0f - t10), -120.0f);
                    Hu3DModelRotSet(mdl10, 0.0f, 180.0f, 1.5f * (360.0f * (1.0f - t10)));
                }
            }
            if (lbl_1_bss_10 >= 280) {
                lbl_1_bss_C = 12;
                lbl_1_bss_10 = 0;
            }
            break;
        case 11:
            if (lbl_1_bss_10 == 1 && lbl_1_data_A8[0] != -1) {
                HuAudSStreamAllFadeOut(1000);
                HuWinExClose(lbl_1_data_A8[0]);
                lbl_1_data_A8[0] = -1;
            }
            if (lbl_1_bss_10 == 40) {
                M785_PLAYER_MOT(5);
                M785CoinSet(work->playerNo, 0);
                HuAudJinglePlay(0x69);
            }
            if (lbl_1_bss_10 == 1) {
                HuAudFXPlay(0x7B1);
            }
            if (lbl_1_bss_10 > 0 && lbl_1_bss_10 <= 40) {
                for (i = 0; i < lbl_1_data_B4[0]; i++) {
                    mdl11 = lbl_1_bss_60->mdlId[i + 2];
                    time11 = lbl_1_bss_10;
                    t11 = time11 > 40 ? 1.0f : time11 / 40.0f;
                    t11 = 1.0f - t11;
                    if (lbl_1_bss_10 >= 40) {
                        Hu3DModelAttrSet(mdl11, 1);
                    }
                    else {
                        Hu3DModelAttrReset(mdl11, 1);
                    }
                    Hu3DModelAttrSet(mdl11, 0x400000);
                    Hu3DModelPosSet(mdl11, 150.0f * (i - (lbl_1_data_B4[0] - 1) / 2.0f), 275.0f + 500.0f * (1.0f - t11), -120.0f);
                    Hu3DModelRotSet(mdl11, 0.0f, 180.0f, 1.5f * (360.0f * (1.0f - t11)));
                }
            }
            if (lbl_1_bss_10 >= 250) {
                lbl_1_bss_C = 12;
                lbl_1_bss_10 = 0;
            }
            break;
        case 12:
            MgSeqModeSet(9);
            break;
            Hu3DModelScaleSet(0, 1.0f, 1.0f, lbl_1_bss_10 ? 1.0f : 2.0f); // MATCH HACK
            break;
    }
}

void fn_1_3BF8(s16 mode, s16 frame) { }

void fn_1_3BFC(s16 mode, s16 frame) { }

void fn_1_3C00(s16 mode, s16 frame) { }

void fn_1_3C04(s16 mode, s16 frame) { }

void fn_1_3C08(s16 mode, s16 frame) { }

void fn_1_3C0C(s16 mode, s16 frame) { }

void fn_1_3C10(s16 mode, s16 frame)
{
    if (frame >= 60) {
        MgSeqModeNext();
    }
}

/* Sequencer object: per-mode intro and outro handling. */
void fn_1_3C40(OMOBJ *obj)
{
    s32 frame;
    M785PLAYER *work;
    s32 i;

    frame = MgSeqFrameNoGet();
    work = lbl_1_bss_64->data;
    lbl_1_bss_5C = MgSeqModeGet();
    frame = MgSeqFrameNoGet();
    lbl_1_bss_5C = MgSeqModeGet();
    switch (lbl_1_bss_5C) {
        case 2:
            if (frame == 1) {
                HuAudSStreamPlay(0x3E);
            }
            if (!WipeCheckEnd() && frame >= 120) {
                MgSeqModeSet(5);
            }
            break;
        case 3:
            if (lbl_1_data_A0 == -1) {
                GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10;
            }
            break;
        case 5:
            frame == 0;
            break;
        case 6:
            lbl_1_bss_C = 2;
            frame == 1;
            if (lbl_1_data_A0 != -1 && (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10)) {
                HuAudSStreamFadeOut(lbl_1_data_A0, 100);
                lbl_1_data_A0 = -1;
            }
            if (frame >= 20 && lbl_1_bss_8) {
                MgTimerDispOff(lbl_1_bss_8);
                lbl_1_bss_8 = NULL;
            }
            break;
        case 7:
            if (frame >= 60) {
                if (lbl_1_data_98 == -1) {
                    lbl_1_data_98 = 4;
                }
                MgSeqModeNext();
            }
            break;
        case 8:
            if (frame == 0) {
                lbl_1_bss_C = 3;
                for (i = 0; i < 4; i++) {
                    lbl_1_data_98 == (i > 0);
                }
            }
            break;
        case 0:
        case 1:
        case 4:
        case 9:
        case 10:
        case 11:
            break;
    }
}

/* Player object setup. */
void fn_1_3E78(OMOBJ *obj)
{
    s32 order[4] = { 0, 1, 2, 3 };
    s32 num;
    s32 i;
    s32 j;
    s32 idx;
    M785PLAYER *work;

    num = 0;
    work = obj->data;
    memset(work, 0, sizeof(M785PLAYER));
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (i == GwPlayerConf[j].grp) {
                order[num] = j;
                num++;
            }
        }
    }
    work->no = obj->work[0];
    work->playerNo = order[work->no];
    if (work->playerNo == 4) {
        work->playerNo = work->no;
    }
    work->charNo = GwPlayerConf[work->playerNo].charNo;
    work->charNoCopy = work->charNo;
    work->padNo = GwPlayerConf[work->playerNo].iscom ? -1 : GwPlayerConf[work->playerNo].padNo;
    work->dif = work->padNo != -1 ? 0 : GwPlayerConf[work->playerNo].dif;
    work->level = 1;
    for (i = 0, idx = -1; i < (GwSystem.team ? 8 : 4); i++) {
        if (work->charNo == GwPlayer[i].charNo) {
            idx = i;
        }
    }
    if (idx != -1) {
        work->level = GwSystem.team ? GwPlayer[idx % 4].level : GwSystem.tagF ? 1 : GwPlayer[idx].level;
    }
    obj->mdlId[0] = CharModelCreate(work->charNo, 1);
    for (i = 0; i < 6; i++) {
        obj->mtnId[i] = CharMotionCreate(work->charNo, lbl_1_data_38[i]);
    }
    Hu3DMotionShiftSet(lbl_1_bss_64->mdlId[0], lbl_1_bss_64->mtnId[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    omSetTra(obj, -200.0f, 10.0f, 0.0f);
    omSetRot(obj, 0.0f, 90.0f, 0.0f);
    Hu3DModelLayerSet(obj->mdlId[0], 3);
    CharEffectLayerSet(3);
    Hu3DModelShadowSet(obj->mdlId[0]);
    Hu3DModelAmbSet(obj->mdlId[0], 1.1f, 1.1f, 1.1f);
    obj->objFunc = fn_1_D00;
}

/* Stage setup: floor, item models and props. */
void fn_1_4268(OMOBJ *obj)
{
    s32 mdl;
    s32 i;
    s32 j;
    M785PLAYER *work;

    work = lbl_1_bss_64->data;
    mdl = 0;
    obj->mdlId[mdl] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA30000, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[mdl], 3);
    obj->mtnId[0] = Hu3DJointMotion(obj->mdlId[mdl], HuDataSelHeapReadNum(0xA30001, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[1] = Hu3DJointMotion(obj->mdlId[mdl], HuDataSelHeapReadNum(0xA30002, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[2] = Hu3DJointMotion(obj->mdlId[mdl], HuDataSelHeapReadNum(0xA30003, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[3] = Hu3DJointMotion(obj->mdlId[mdl], HuDataSelHeapReadNum(0xA30004, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(obj->mdlId[mdl], obj->mtnId[0]);
    Hu3DModelAttrSet(obj->mdlId[mdl], HU3D_MOTATTR_LOOP);
    Hu3DModelShadowSet(obj->mdlId[mdl]);
    Hu3DModelAmbSet(obj->mdlId[mdl], 1.1f, 1.1f, 1.1f);
    omSetTra(obj, 200.0f, 10.0f, 0.0f);
    omSetRot(obj, 0.0f, -60.0f, 0.0f);
    mdl = 1;
    obj->mdlId[mdl] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA3000B, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[mdl], 1);
    Hu3DModelAttrSet(obj->mdlId[mdl], HU3D_MOTATTR_LOOP);
    Hu3DModelShadowMapObjSet(obj->mdlId[mdl], "m785_07-floor");
    Hu3DModelShadowMapObjSet(obj->mdlId[mdl], "m785_07-dai01");
    Hu3DModelShadowMapObjSet(obj->mdlId[mdl], "m785_07-dai02");
    Hu3DModelShadowMapObjSet(obj->mdlId[mdl], "m785_07-dai03");
    lbl_1_data_B4[0] = work->level == 0 ? 5 : work->level == 1 ? 4 : work->level == 2 ? 4 : 3;
    for (i = 0; i < lbl_1_data_B4[0]; i++) {
        s32 files[5] = { 0xA30005, 0xA30006, 0xA30007, 0xA30008, 0xA30009 };
        mdl = i + 2;
        do {
            lbl_1_data_CC[i] = rand8() % 5;
            for (j = 0; j < i; j++) {
                if (lbl_1_data_CC[i] == lbl_1_data_CC[j]) {
                    break;
                }
            }
        } while (j != i);
        obj->mdlId[mdl] = Hu3DModelCreate(HuDataSelHeapReadNum(files[lbl_1_data_CC[i]], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelLayerSet(obj->mdlId[mdl], 2);
        Hu3DModelAttrSet(obj->mdlId[mdl], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrSet(obj->mdlId[mdl], 1);
        Hu3DModelShadowSet(obj->mdlId[mdl]);
    }
    mdl = 7;
    obj->mdlId[mdl] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA3000A, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[mdl], 4);
    Hu3DModelAttrSet(obj->mdlId[mdl], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(obj->mdlId[mdl], 1);
    mdl = 8;
    obj->mdlId[mdl] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA3000C, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[mdl], 1);
    Hu3DModelAttrSet(obj->mdlId[mdl], HU3D_MOTATTR_PAUSE);
    Hu3DModelShadowSet(obj->mdlId[mdl]);
    {
        s32 times[12] = { 20, 1, 1, 20, 20, 1, 1, 30, 30, 30, 20, 20 };
        Hu3DMotionTimeSet(obj->mdlId[mdl], times[work->charNo]);
    }
    mdl = 9;
    obj->mdlId[mdl] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA3000D, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[mdl], 1);
    Hu3DModelAttrSet(obj->mdlId[mdl], HU3D_MOTATTR_LOOP);
    obj->objFunc = fn_1_156C;
}

void fn_1_48B0(OMOBJ *obj)
{
    obj->objFunc = fn_1_3C40;
}

void ObjectSetup(void)
{
    s32 i;
    s32 language;

    OSReport("******* M785 ObjectSetup *********\n");
    lbl_1_bss_58 = omInitObjMan(600, 0x2000);
    omSystemKeyCheckSetup(lbl_1_bss_58);
    omSysPauseEnable(0);
    for (i = 0; i < 8; i++) {
        lbl_1_bss_70[i].used = 0;
        lbl_1_bss_70[i].unk10 = -1;
    }
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 10.0f, 15000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    CZoom = 825.0f;
    Center.x = 0.0f;
    Center.y = 150.0f;
    Center.z = 0.0f;
    CRot.x = 0.0f;
    CRot.y = 0.0f;
    CRot.z = 0.0f;
    Hu3DLighInit();
    {
        Vec lightPos = { 0.0f, 5000.0f, 0.0f };
        Vec lightDir = { 0.125f, -1.0f, -0.5f };
        Vec lightUnk = { 0.0f, -1.0f, -1.0f };
        Vec shadowPos;
        Vec shadowUp;
        Vec shadowTarget;
        GXColor lightColor = { 0xFF, 0xFF, 0xFF, 0xFF };
        GXColor unkColor = { 0xC0, 0xC0, 0xFF, 0xFF };

        lbl_1_bss_50 = Hu3DGLightCreateV(&lightPos, &lightDir, &lightColor);
        Hu3DGLightStaticSet(lbl_1_bss_50, 1);
        Hu3DGLightInfinitytSet(lbl_1_bss_50);
        shadowPos.x = 0.0f;
        shadowPos.y = 20000.0f;
        shadowPos.z = -2500.0f;
        shadowUp.x = 0.0f;
        shadowUp.y = 1.0f;
        shadowUp.z = 0.0f;
        shadowTarget.x = 0.0f;
        shadowTarget.y = 0.0f;
        shadowTarget.z = 0.01f;
        Hu3DShadowMultiCreate(2.5f, 15000.0f, 23000.0f, 1);
        Hu3DShadowMultiTPLvlSet(0.5f, 1);
        Hu3DShadowMultiPosSet(&shadowPos, &shadowUp, &shadowTarget, 1);
        Hu3DShadowMultiColSet(0, 0, 0, 1);
    }
    lbl_1_bss_54 = -1;
    lbl_1_data_98 = -1;
    HuWinInit(0);
    language = GwCommon.language;
    HuMCInit(language);
    HuMCConfThresholdSet(100);
    lbl_1_bss_4E = HuMCContextCreate("/mic/ctx/m785_words01");
    lbl_1_bss_4C = HuMCContextCreate("/mic/ctx/m785_words02");
    lbl_1_bss_48 = fn_1_A50;
    MgSeqCreate(&lbl_1_data_F4);
}

void fn_1_4D50(s16 mode, s16 frame)
{
    s32 i;
    OMOBJ *obj;

    lbl_1_bss_60 = omAddObjEx(lbl_1_bss_58, 0x65, 10, 4, 1, fn_1_4268);
    for (i = 0; i < 1; i++) {
        obj = lbl_1_bss_64 = omAddObjEx(lbl_1_bss_58, 0x64, 2, 6, 0, fn_1_3E78);
        obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M785PLAYER), HU_MEMNUM_OVL);
        obj->work[0] = i;
    }
    lbl_1_bss_68 = omAddObjEx(lbl_1_bss_58, 0x7FDA, 0, 0, -1, omOutView);
    lbl_1_bss_68->work[0] = 1;
    lbl_1_bss_6C = omAddObjEx(lbl_1_bss_58, 0x66, 0, 0, -1, fn_1_48B0);
    MgSeqModeNext();
}

void fn_1_4E94(s16 mode, s16 frame)
{
    MgSeqModeNext();
    if (lbl_1_bss_8) {
        MgTimerKill(lbl_1_bss_8);
        lbl_1_bss_8 = NULL;
    }
    if (lbl_1_bss_4) {
        HuMCSelWinContextKill();
        HuPrcKill(lbl_1_bss_4);
    }
    lbl_1_bss_4 = NULL;
    HuMCContextKill(lbl_1_bss_4E);
    HuMCContextKill(lbl_1_bss_4C);
    HuMCClose();
    if (lbl_1_bss_54 >= 0) {
        GMesKill(lbl_1_bss_54);
    }
    GMesClose();
    HuAudAllStop();
    omOvlReturnEx(lbl_1_data_A4, 1);
}
