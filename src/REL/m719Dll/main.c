#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/memory.h"
#include "game/charman.h"
#include "game/mgactor.h"
#include "game/gamework.h"
#include "game/hsfformat.h"
#include "game/hu3d.h"
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/mic.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/window.h"
#include "game/wipe.h"

/* m719: four players; each steers a character model while score boxes track a per-player float score.
   Work structs are guesses from field use. */

extern void OSReport(const char *fmt, ...);

/* Queued sound with a short history of x/z positions used for panning (bss_24[8]). */
typedef struct M719Sound_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ f32 posX[3];
    /* 0x10 */ f32 posZ[3];
    /* 0x1C */ s32 seNo;
} M719SOUND; /* size 0x20 */

/* COM decision tree node (size 0x10); only the allocation shape is known. */
typedef struct M719ComNode_s {
    /* 0x00 */ f32 val;
    /* 0x04 */ struct M719ComNode_s *child[3];
} M719COMNODE;

/* Per-player work (bss_128[i]->data). */
typedef struct M719Player_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s32 charNo;
    /* 0x08 */ s32 grp;
    /* 0x0C */ s32 padNo;
    /* 0x10 */ s16 model;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 *mot;
    /* 0x18 */ s16 curMot;
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec vel;
    /* 0x34 */ Vec rot;
    /* 0x40 */ s16 hiliteModel;
    /* 0x42 */ u8 unk42[0x48 - 0x42];
    /* 0x48 */ s16 unk48;
    /* 0x4A */ s16 unk4A;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ s32 side;
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
    /* 0x60 */ s32 unk60;
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 unk68;
    /* 0x6C */ s16 unk6C;
    /* 0x6E */ s16 unk6E;
    /* 0x70 */ f32 unk70;
    /* 0x74 */ s32 unk74;
    /* 0x78 */ s32 unk78;
    /* 0x7C */ f32 unk7C;
    /* 0x80 */ f32 unk80;
    /* 0x84 */ f32 unk84;
    /* 0x88 */ s16 hookModelA;
    /* 0x8A */ s16 hookModelB;
    /* 0x8C */ s16 parA;
    /* 0x8E */ s16 parB;
    /* 0x90 */ u8 unk90;
    /* 0x91 */ u8 unk91;
    /* 0x92 */ s16 unk92;
    /* 0x94 */ s16 unk94;
    /* 0x96 */ u8 unk96[0x98 - 0x96];
    /* 0x98 */ f32 score;
    /* 0x9C */ s16 box;
    /* 0xA0 */ MGSCORE *scoreDisp;
    /* 0xA4 */ f32 boxX;
    /* 0xA8 */ f32 boxY;
    /* 0xAC */ f32 scoreX;
    /* 0xB0 */ f32 scoreY;
    /* 0xB4 */ f32 slideX;
    /* 0xB8 */ s32 iscom;
    /* 0xBC */ s32 dif;
    /* 0xC0 */ s16 unkC0;
    /* 0xC2 */ s16 unkC2;
    /* 0xC4 */ s32 unkC4;
    /* 0xC8 */ struct M719ComNode_s *comData;
    /* 0xCC */ f32 unkCC;
    /* 0xD0 */ f32 unkD0;
    /* 0xD4 */ f32 unkD4;
    /* 0xD8 */ f32 unkD8;
    /* 0xDC */ s32 state;
} M719PLAYER; /* size 0xE0 */

/* One spark (crowd/firefly) record; 120 of them in bss_1D8->data->sparks. */
typedef struct M719Spark_s {
    /* 0x00 */ s16 no;
    /* 0x02 */ s16 model;
    /* 0x04 */ s16 *mot;
    /* 0x08 */ s16 timer;
    /* 0x0A */ s16 timerMax;
    /* 0x0C */ Vec pos;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
} M719SPARK; /* size 0x24 */

typedef struct M719SparkWork_s {
    /* 0x00 */ M719SPARK *sparks;
} M719SPARKWORK;

/* Stage work (bss_20C->data). */
typedef struct M719Stage_s {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 model2;
    /* 0x04 */ s16 *unk4;
    /* 0x08 */ s16 *unk8;
    /* 0x0C */ s16 *unkC;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ u8 unk1A[2];
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ f32 unk28;
    /* 0x2C */ s32 colorNum;
    /* 0x30 */ u8 *colors;
} M719STAGE; /* size 0x34 */

/* Intro/prompt window work (bss_13C->data). */
typedef struct M719Intro_s {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s32 state;
} M719INTRO; /* size 8 */

void fn_1_73C(void);
void fn_1_87C(void);
void fn_1_9BC(void);
void fn_1_AFC(void);
void fn_1_6FA4(s16 mode, s16 frame);
void fn_1_6FC4(s16 mode, s16 frame);
void fn_1_6FC8(s16 mode, s16 frame);
void fn_1_7008(s16 mode, s16 frame);
void fn_1_700C(s16 mode, s16 frame);
void fn_1_704C(s16 mode, s16 frame);
void fn_1_7050(s16 mode, s16 frame);
void fn_1_7054(s16 mode, s16 frame);
void fn_1_70BC(s16 mode, s16 frame);
void fn_1_13F0(OMOBJ *obj);
void fn_1_1828(OMOBJ *obj);
void fn_1_5008(HSF_OBJECT *obj, HSF_TRANSFORM *t, Mtx *prev, Mtx *curr);
void fn_1_5154(HSF_OBJECT *obj, HSF_TRANSFORM *t, Mtx *prev, Mtx *curr);
void fn_1_52B4(HSF_OBJECT *obj, HSF_TRANSFORM *t, Mtx *prev, Mtx *curr);
void fn_1_6204(OMOBJ *obj);
void fn_1_689C(OMOBJ *obj);
void fn_1_68F8(OMOBJ *obj);
void fn_1_7D9C(void);
void fn_1_9104(void);
void fn_1_9214(void);
void fn_1_11E4(OMOBJ *obj);
void fn_1_3BC0(M719PLAYER *player);
void fn_1_4394(M719PLAYER *player);
void fn_1_36F0(M719PLAYER *player, s32 state);
void fn_1_5414(M719PLAYER *player, s32 arg);
s16 fn_1_74EC(void);
void fn_1_9444(s32 on);
void fn_1_94F4(void);
void fn_1_76F0(s16 parId, f32 x, f32 y, f32 z);
void fn_1_4B44(M719PLAYER *player);
void fn_1_9538(f32 a, f32 b);
void fn_1_932C(s32 on);
void fn_1_96E0(M719STAGE *stage);
void fn_1_9A1C(M719STAGE *stage);
void fn_1_AAEC(void);
void fn_1_8FB4(void);
void fn_1_7300(void);
void fn_1_71F0(M719PLAYER *player, s32 mode);
void fn_1_71A0(void);
void fn_1_70FC(void);
void fn_1_77CC(void);
void fn_1_AA7C(void);
void fn_1_E24(s32 on);
void fn_1_2AAC(OMOBJ *obj);
s32 fn_1_55F0(M719PLAYER *player, s32 (*lanes)[4]);
void fn_1_90AC(void);
void fn_1_A4C8(OMOBJ *obj);
void fn_1_9FD0(OMOBJ *obj);
void fn_1_8134(M719SPARK *spark);
void fn_1_8D10(OMOBJ *obj);
void fn_1_8EB8(OMOBJ *obj);
void fn_1_7FB4(M719SPARK *spark);
void fn_1_7328(MCResponse_s *response);
void fn_1_7434(MCResponse_s *response);
void fn_1_4B0(OMOBJ *obj);
void fn_1_769C(s16 parId);
void fn_1_7778(s16 parId);

/* Data */
s32 lbl_1_data_0 = -1;
u32 lbl_1_data_4[12][4] = {
    { 0xB00000, 0xB00006, 0xAA005C, 0xAA005A }, { 0x4F0000, 0x4F0006, 0x49005C, 0x49005A },
    { 0xE10000, 0xE10006, 0xDB005C, 0xDB005A }, { 0x10D0000, 0x10D0006, 0x107005C, 0x107005A },
    { 0x1050000, 0x1050006, 0xFF005C, 0xFF005A }, { 0x240000, 0x240006, 0x1E005C, 0x1E005A },
    { 0xFE0000, 0xFE0006, 0xF8005C, 0xF8005A }, { 0x480000, 0x480006, 0x42005C, 0x42005A },
    { 0xEE0000, 0xEE0006, 0xE8005C, 0xE8005A }, { 0x410000, 0x410006, 0x3B005C, 0x3B005A },
    { 0x1D0000, 0x1D0006, 0x17005C, 0x17005A }, { 0x3A0000, 0x3A0006, 0x34005C, 0x34005A },
};
u8 lbl_1_data_C4[8] = { 1, 2, 4, 7, 0, 0, 0, 0 };
f32 lbl_1_data_CC[4][2] = { { 100.0f, 60.0f }, { 100.0f, 110.0f }, { 100.0f, 160.0f }, { 100.0f, 210.0f } };
OMCAMERAVIEW lbl_1_data_EC[5] = {
    { { 0.0f, 150.0f, -20000.0f }, { -40.0f, 0.0f, 0.0f }, 6000.0f },
    { { 0.0f, 0.0f, 0.0f }, { -18.0f, 0.0f, 0.0f }, 3625.0f },
    { { 0.0f, 750.0f, 500.0f }, { -33.0f, 0.0f, 0.0f }, 3675.0f },
    { { 0.0f, 425.0f, -20000.0f }, { -24.204556f, 0.0f, 0.0f }, 4725.0f },
    { { 0.0f, 100.0f, -21500.0f }, { -5.0f, 0.0f, 0.0f }, 6025.0f },
};
s32 lbl_1_data_178[4] = { 0, 0, 0, 0 };
MGSEQPARAM lbl_1_data_188
    = { 0, 0, fn_1_6FA4, fn_1_6FC4, fn_1_6FC8, fn_1_7008, fn_1_700C, fn_1_704C, fn_1_7050, fn_1_7054, fn_1_70BC };
s32 lbl_1_data_1B0 = 300;
s32 lbl_1_data_1B4 = -2;
s32 lbl_1_data_1B8 = 300;
s32 lbl_1_data_1BC = -4;
s32 lbl_1_data_1C0 = 300;
s32 lbl_1_data_1C4 = -6;
s32 lbl_1_data_1C8 = 300;
s32 lbl_1_data_1CC[12] = { 0x10000, 0x10001, 0x10002, 0x10003, 0x10004, 0x10005, 0x10006, 0x10007, 0x10008, 0x10009, 0x1000A, 0x1000B };

extern s32 lbl_1_data_298[2][2];
extern HU3DPARMANPARAM lbl_1_data_2D0;
extern HU3DPARMANPARAM lbl_1_data_320;
extern Vec lbl_1_data_370[30];
extern Vec lbl_1_data_4D8[30];
extern Vec lbl_1_data_640[19];
extern Vec lbl_1_data_724[9];
extern f32 lbl_1_data_790[4];
extern s32 lbl_1_data_7A0;
extern s32 lbl_1_data_7A4;

/* Bss, declared in reverse so it is emitted in address order. */
s32 lbl_1_bss_280[39][4];
s32 lbl_1_bss_234[19];
s32 lbl_1_bss_210[9];
OMOBJ *lbl_1_bss_20C;
Vec lbl_1_bss_200;
Vec lbl_1_bss_1F4;
Vec lbl_1_bss_1E8;
s32 lbl_1_bss_1E4;
s32 lbl_1_bss_1E0;
s32 lbl_1_bss_1DC;
OMOBJ *lbl_1_bss_1D8;
s16 lbl_1_bss_158[0x40];
s32 lbl_1_bss_154;
s16 lbl_1_bss_150[2];
MCResponseCallback lbl_1_bss_148[2];
s32 lbl_1_bss_144;
OMOBJMAN *lbl_1_bss_140;
OMOBJ *lbl_1_bss_13C;
OMOBJ *lbl_1_bss_138;
OMOBJ *lbl_1_bss_128[4];
OMOBJ *lbl_1_bss_124;
M719SOUND lbl_1_bss_24[8];
s32 lbl_1_bss_20;
s32 lbl_1_bss_1C;
s32 lbl_1_bss_18;
s16 lbl_1_bss_14;
f32 lbl_1_bss_10;
s32 lbl_1_bss_C;
s32 lbl_1_bss_8;
s32 lbl_1_bss_4;
s32 lbl_1_bss_0;

/* Debug camera: d-pad pans, c-stick rotates, L/R zoom. */
void fn_1_A0(void)
{
    f32 stkX;
    f32 stkY;
    f32 subX = HuPadSubStkXf[0];
    f32 subY = HuPadSubStkYf[0];

    stkX = ((HuPadBtn[0] & 2) != 0) - ((HuPadBtn[0] & 1) != 0);
    stkY = ((HuPadBtn[0] & 8) != 0) - ((HuPadBtn[0] & 4) != 0);
    Center.x += 25.0 * stkX * cos(3.141592653589793 * CRot.y / 180.0);
    Center.y += 25.0 * stkY;
    Center.z += 25.0 * -stkX * sin(3.141592653589793 * CRot.y / 180.0);
    CZoom += 25.0 * (-((HuPadBtn[0] & 0x400) != 0) + ((HuPadBtn[0] & 0x800) != 0));
    CRot.x += -subY;
    CRot.y += subX;
}

void fn_1_384(s32 n)
{
    CZoom = lbl_1_data_EC[n].zoom;
    Center.x = lbl_1_data_EC[n].center.x;
    Center.y = lbl_1_data_EC[n].center.y;
    Center.z = lbl_1_data_EC[n].center.z;
    CRot.x = lbl_1_data_EC[n].rot.x;
    CRot.y = lbl_1_data_EC[n].rot.y;
    CRot.z = lbl_1_data_EC[n].rot.z;
}

void fn_1_468(s32 n, s16 interp)
{
    omCameraViewMove(&lbl_1_data_EC[n], 60, interp);
}

void fn_1_4AC(void) { }

/* Play the queued sounds, panned by the x position of the latest queued event. */
void fn_1_4B0(OMOBJ *obj)
{
    s32 i;
    s32 seNo;

    for (i = 0; i < 8; i++) {
        s32 seId[8] = { 0x589, 0x58A, 0x58B, 0x58C, 0x58D, 0x58E, 0x58F, 0x590 };
        if (lbl_1_bss_24[i].count > 3) {
            lbl_1_bss_24[i].count = 3;
        }
        if (lbl_1_bss_24[i].count > 0) {
            if (seId[i] != -1) {
                seNo = HuAudFXPlay(seId[i]);
                lbl_1_bss_24[i].seNo = seNo;
                HuAudFXPanning(seNo,
                    0.5 + (64.0f + 63.0f * (0.25f * (lbl_1_bss_24[i].posX[lbl_1_bss_24[i].count - 1] / 440.0f))));
            }
            lbl_1_bss_24[i].count--;
        }
    }
}

void fn_1_678(s32 i, s32 on)
{
    if (on) {
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[i]->data)->box, 1);
        MgScoreDispOn(((M719PLAYER *)lbl_1_bss_128[i]->data)->scoreDisp);
    } else {
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[i]->data)->box, 0);
        MgScoreDispOff(((M719PLAYER *)lbl_1_bss_128[i]->data)->scoreDisp);
    }
}

/* Slide a player score box in from the left, easing with a sine. */
void fn_1_73C(void)
{
    M719PLAYER *p = lbl_1_bss_128[0]->data;

    while (1) {
        HuPrcVSleep();
        p->slideX *= 1.0 - sin(1.5707963267948966 * ((f32)lbl_1_bss_8 / (f32)lbl_1_data_1B0));
        MgScoreBoxPosSet(p->box, p->boxX + p->slideX, p->boxY);
        MgScorePosSet(p->scoreDisp, p->scoreX + p->slideX, p->scoreY);
        lbl_1_bss_8++;
        if (lbl_1_bss_8 == lbl_1_data_1B0) {
            lbl_1_bss_8 = 0;
            HuPrcEnd();
        }
    }
}

void fn_1_87C(void)
{
    M719PLAYER *p = lbl_1_bss_128[1]->data;

    while (1) {
        HuPrcVSleep();
        p->slideX *= 1.0 - sin(1.5707963267948966 * ((f32)lbl_1_data_1B4 / (f32)lbl_1_data_1B8));
        MgScoreBoxPosSet(p->box, p->boxX + p->slideX, p->boxY);
        MgScorePosSet(p->scoreDisp, p->scoreX + p->slideX, p->scoreY);
        lbl_1_data_1B4++;
        if (lbl_1_data_1B4 == lbl_1_data_1B8) {
            lbl_1_data_1B4 = -2;
            HuPrcEnd();
        }
    }
}

void fn_1_9BC(void)
{
    M719PLAYER *p = lbl_1_bss_128[2]->data;

    while (1) {
        HuPrcVSleep();
        p->slideX *= 1.0 - sin(1.5707963267948966 * ((f32)lbl_1_data_1BC / (f32)lbl_1_data_1C0));
        MgScoreBoxPosSet(p->box, p->boxX + p->slideX, p->boxY);
        MgScorePosSet(p->scoreDisp, p->scoreX + p->slideX, p->scoreY);
        lbl_1_data_1BC++;
        if (lbl_1_data_1BC == lbl_1_data_1C0) {
            lbl_1_data_1BC = -4;
            HuPrcEnd();
        }
    }
}

void fn_1_AFC(void)
{
    M719PLAYER *p = lbl_1_bss_128[3]->data;

    while (1) {
        HuPrcVSleep();
        p->slideX *= 1.0 - sin(1.5707963267948966 * ((f32)lbl_1_data_1C4 / (f32)lbl_1_data_1C8));
        MgScoreBoxPosSet(p->box, p->boxX + p->slideX, p->boxY);
        MgScorePosSet(p->scoreDisp, p->scoreX + p->slideX, p->scoreY);
        lbl_1_data_1C4++;
        if (lbl_1_data_1C4 == lbl_1_data_1C8) {
            lbl_1_data_1C4 = -6;
            HuPrcEnd();
        }
    }
}

/* Show or hide the score boxes and start the slide-in process for one player. */
void fn_1_C3C(s32 i, s32 on)
{
    M719PLAYER *p = lbl_1_bss_128[i]->data;

    if (on) {
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[i]->data)->box, 1);
        MgScoreDispOn(((M719PLAYER *)lbl_1_bss_128[i]->data)->scoreDisp);
        p->slideX = -150.0f;
        MgScoreBoxPosSet(p->box, p->boxX + p->slideX, p->boxY);
        MgScorePosSet(p->scoreDisp, p->scoreX + p->slideX, p->scoreY);
        switch (i) {
            case 0:
                HuPrcChildCreate(fn_1_73C, 15, 0x4000, 0, lbl_1_bss_140);
                break;
            case 1:
                HuPrcChildCreate(fn_1_87C, 15, 0x4000, 0, lbl_1_bss_140);
                break;
            case 2:
                HuPrcChildCreate(fn_1_9BC, 15, 0x4000, 0, lbl_1_bss_140);
                break;
            case 3:
                HuPrcChildCreate(fn_1_AFC, 15, 0x4000, 0, lbl_1_bss_140);
                break;
        }
    } else {
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[i]->data)->box, 0);
        MgScoreDispOff(((M719PLAYER *)lbl_1_bss_128[i]->data)->scoreDisp);
    }
}

void fn_1_E24(s32 on)
{
    M719PLAYER *p0;
    M719PLAYER *p1;
    M719PLAYER *p2;
    M719PLAYER *p3;

    if (on) {
        p0 = lbl_1_bss_128[0]->data;
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[0]->data)->box, 1);
        MgScoreDispOn(((M719PLAYER *)lbl_1_bss_128[0]->data)->scoreDisp);
        p0->slideX = -150.0f;
        MgScoreBoxPosSet(p0->box, p0->boxX + p0->slideX, p0->boxY);
        MgScorePosSet(p0->scoreDisp, p0->scoreX + p0->slideX, p0->scoreY);
        HuPrcChildCreate(fn_1_73C, 15, 0x4000, 0, lbl_1_bss_140);
        p1 = lbl_1_bss_128[1]->data;
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[1]->data)->box, 1);
        MgScoreDispOn(((M719PLAYER *)lbl_1_bss_128[1]->data)->scoreDisp);
        p1->slideX = -150.0f;
        MgScoreBoxPosSet(p1->box, p1->boxX + p1->slideX, p1->boxY);
        MgScorePosSet(p1->scoreDisp, p1->scoreX + p1->slideX, p1->scoreY);
        HuPrcChildCreate(fn_1_87C, 15, 0x4000, 0, lbl_1_bss_140);
        p2 = lbl_1_bss_128[2]->data;
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[2]->data)->box, 1);
        MgScoreDispOn(((M719PLAYER *)lbl_1_bss_128[2]->data)->scoreDisp);
        p2->slideX = -150.0f;
        MgScoreBoxPosSet(p2->box, p2->boxX + p2->slideX, p2->boxY);
        MgScorePosSet(p2->scoreDisp, p2->scoreX + p2->slideX, p2->scoreY);
        HuPrcChildCreate(fn_1_9BC, 15, 0x4000, 0, lbl_1_bss_140);
        p3 = lbl_1_bss_128[3]->data;
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[3]->data)->box, 1);
        MgScoreDispOn(((M719PLAYER *)lbl_1_bss_128[3]->data)->scoreDisp);
        p3->slideX = -150.0f;
        MgScoreBoxPosSet(p3->box, p3->boxX + p3->slideX, p3->boxY);
        MgScorePosSet(p3->scoreDisp, p3->scoreX + p3->slideX, p3->scoreY);
        HuPrcChildCreate(fn_1_AFC, 15, 0x4000, 0, lbl_1_bss_140);
    } else {
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[0]->data)->box, 0);
        MgScoreDispOff(((M719PLAYER *)lbl_1_bss_128[0]->data)->scoreDisp);
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[1]->data)->box, 0);
        MgScoreDispOff(((M719PLAYER *)lbl_1_bss_128[1]->data)->scoreDisp);
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[2]->data)->box, 0);
        MgScoreDispOff(((M719PLAYER *)lbl_1_bss_128[2]->data)->scoreDisp);
        MgScoreBoxDispSet(((M719PLAYER *)lbl_1_bss_128[3]->data)->box, 0);
        MgScoreDispOff(((M719PLAYER *)lbl_1_bss_128[3]->data)->scoreDisp);
    }
}

void fn_1_11E4(OMOBJ *obj)
{
    M719INTRO *work = obj->data;
    f32 x0;
    f32 y0;
    f32 cx;
    f32 cy;

    CZoom = lbl_1_data_EC[0].zoom;
    Center.x = lbl_1_data_EC[0].center.x;
    Center.y = lbl_1_data_EC[0].center.y;
    Center.z = lbl_1_data_EC[0].center.z;
    CRot.x = lbl_1_data_EC[0].rot.x;
    CRot.y = lbl_1_data_EC[0].rot.y;
    CRot.z = lbl_1_data_EC[0].rot.z;
    lbl_1_bss_18 = 0;
    lbl_1_bss_20 = 0;
    work->unk0 = work->unk2 = 0;
    work->state = 0;
    x0 = 544.0f;
    y0 = 94.0f;
    cx = (576.0f - x0) / 2.0f;
    cy = (480.0f - y0) / 2.0f;
    lbl_1_bss_14 = HuWinExCreateFrame(cx, 346.0f, x0, y0, -1, 1);
    HuWinAttrSet(lbl_1_bss_14, 0x4000);
    HuWinDispOff(lbl_1_bss_14);
    obj->objFunc = fn_1_13F0;
}

/* Fade-in sequence: spawn intro effects, pan the camera, start the music. */
void fn_1_13F0(OMOBJ *obj)
{
    void *work = obj->data;
    M719PLAYER *players[4];
    void *stage;
    s32 i;

    stage = lbl_1_bss_20C->data;
    for (i = 0; i < 4; i++) {
        players[i] = lbl_1_bss_128[i]->data;
    }
    switch (lbl_1_bss_1C) {
        case 2:
            if (lbl_1_bss_0 == 0) {
                MgSeqModeChangeOff();
                if (lbl_1_bss_24[7].count < 3) {
                    lbl_1_bss_24[7].posX[lbl_1_bss_24[7].count] = 0.0f;
                    lbl_1_bss_24[7].posZ[lbl_1_bss_24[7].count] = 0.0f;
                    lbl_1_bss_24[7].count++;
                }
                for (i = 0; i < 4; i++) {
                    fn_1_36F0(players[i], 1);
                }
                HuPrcChildCreate(fn_1_7D9C, 15, 0x4000, 0, lbl_1_bss_140);
            } else if (lbl_1_bss_0 == 60) {
                omCameraViewMove(&lbl_1_data_EC[1], 120, 3);
            } else if (lbl_1_bss_0 == 180) {
                for (i = 0; i < 4; i++) {
                    Hu3DMotionAttrSet(players[i]->mot[2], 1);
                    if (players[i]->curMot != players[i]->mot[2]) {
                        CharMotionShiftSet(players[i]->charNo, players[i]->mot[2], 0.0f, 4.0f, 0x40000001);
                        players[i]->curMot = players[i]->mot[2];
                    }
                }
                HuAudBGMPlay(0x6B);
            } else if (lbl_1_bss_0 == 270) {
                WipeCreate(2, 0, 60);
            } else if (lbl_1_bss_0 == 330) {
                if (lbl_1_bss_24[7].seNo != -1) {
                    HuAudFXStop(lbl_1_bss_24[7].seNo);
                }
                CZoom = lbl_1_data_EC[2].zoom;
                Center.x = lbl_1_data_EC[2].center.x;
                Center.y = lbl_1_data_EC[2].center.y;
                Center.z = lbl_1_data_EC[2].center.z;
                CRot.x = lbl_1_data_EC[2].rot.x;
                CRot.y = lbl_1_data_EC[2].rot.y;
                CRot.z = lbl_1_data_EC[2].rot.z;
                WipeCreate(1, 5, 60);
                fn_1_96E0(stage);
                fn_1_9A1C(stage);
                fn_1_AAEC();
                for (i = 0; i < 4; i++) {
                    if (players[i]->no == 0) {
                        fn_1_36F0(players[i], 3);
                    } else {
                        fn_1_36F0(players[i], 2);
                    }
                }
                obj->objFunc = fn_1_1828;
            }
            break;
    }
}

/* Main loop. Each player takes a turn running the course by voice command (or COM input).
   work->state: 0 intro run-in, 1 wait for ready, 2 countdown, 3 playing, 4 time up, 5 goal, 6 turn end,
   7 wait for wipe then set up next player, 8 all turns done. */
void fn_1_1828(OMOBJ *obj)
{
    M719INTRO *work = obj->data;
    M719STAGE *stage = lbl_1_bss_20C->data;
    M719PLAYER *players[4];
    M719PLAYER *player;
    f32 progress;
    f32 laneHalf;
    s32 i;

    for (i = 0; i < 4; i++) {
        players[i] = lbl_1_bss_128[i]->data;
    }
    lbl_1_bss_1C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    switch (lbl_1_bss_1C) {
        case 2:
            if (WipeCheckEnd() == 0) {
                MgSeqModeChangeOn();
            }
            break;
        case 4:
            break;
        case 5:
            player = players[lbl_1_bss_20];
            switch (work->state) {
                case 0:
                    if (WipeCheckEnd() != 0 && omSysExitReq == 0) {
                        break;
                    }
                    if (player->state != 3) {
                        fn_1_36F0(player, 3);
                        break;
                    }
                    if (player->unk92 == 0 && lbl_1_bss_24[0].count < 3) {
                        lbl_1_bss_24[0].posX[lbl_1_bss_24[0].count] = player->pos.x;
                        lbl_1_bss_24[0].posZ[lbl_1_bss_24[0].count] = player->pos.z;
                        lbl_1_bss_24[0].count++;
                    }
                    if (player->unk92 > player->unk94) {
                        if (player->iscom == 0) {
                            HuWinDispOn(lbl_1_bss_14);
                            HuWinMesSet(lbl_1_bss_14, 0x2B0000);
                            HuWinInsertMesSet(lbl_1_bss_14, lbl_1_data_1CC[player->charNo], 0);
                            fn_1_71F0(player, 0);
                        }
                        work->state = 1;
                        break;
                    }
                    progress = (f32)player->unk92 / (f32)player->unk94;
                    player->pos.z = 1150.0f;
                    player->pos.z -= 1000.0 * sin(1.5707963267948966 * progress);
                    Hu3DModelPosSetV(player->model, &player->pos);
                    Hu3DModelPosSetV(player->hiliteModel, &player->pos);
                    player->unk64 = 10.0 * cos(1.5707963267948966 * progress);
                    player->unk92++;
                    break;
                case 1:
                    if (player->iscom != 0) {
                        work->unk0 = 0;
                        work->unk2 = 210;
                        work->state = 2;
                    } else if (lbl_1_bss_154 & 0x100) {
                        HuWinDispOff(lbl_1_bss_14);
                        HuMCSelWinKill();
                        work->unk0 = 0;
                        work->unk2 = 210;
                        work->state = 2;
                    }
                    break;
                case 2:
                    if (work->unk0 > work->unk2) {
                        work->unk0 = work->unk2 = 0;
                        fn_1_71F0(player, 1);
                        fn_1_932C(1);
                        fn_1_E24(1);
                        work->state = 3;
                    } else if (work->unk0 == 0) {
                        Hu3DModelAttrReset(stage->model2, 0x40000002);
                        work->unk0++;
                    } else {
                        if (work->unk0 == 60 && lbl_1_bss_24[2].count < 3) {
                            lbl_1_bss_24[2].posX[lbl_1_bss_24[2].count] = 0.0f;
                            lbl_1_bss_24[2].posZ[lbl_1_bss_24[2].count] = 0.0f;
                            lbl_1_bss_24[2].count++;
                        }
                        if (work->unk0 == 120 && lbl_1_bss_24[2].count < 3) {
                            lbl_1_bss_24[2].posX[lbl_1_bss_24[2].count] = 0.0f;
                            lbl_1_bss_24[2].posZ[lbl_1_bss_24[2].count] = 0.0f;
                            lbl_1_bss_24[2].count++;
                        }
                        if (work->unk0 == 180) {
                            if (lbl_1_bss_24[0].seNo != -1) {
                                HuAudFXStop(lbl_1_bss_24[0].seNo);
                            }
                            if (lbl_1_bss_24[3].count < 3) {
                                lbl_1_bss_24[3].posX[lbl_1_bss_24[3].count] = 0.0f;
                                lbl_1_bss_24[3].posZ[lbl_1_bss_24[3].count] = 0.0f;
                                lbl_1_bss_24[3].count++;
                            }
                            if (lbl_1_bss_24[1].count < 3) {
                                lbl_1_bss_24[1].posX[lbl_1_bss_24[1].count] = player->pos.x;
                                lbl_1_bss_24[1].posZ[lbl_1_bss_24[1].count] = player->pos.z;
                                lbl_1_bss_24[1].count++;
                            }
                        }
                        work->unk0++;
                    }
                    break;
                case 3:
                    player->state = 4;
                    HuAudFXPanning(lbl_1_bss_24[1].seNo,
                        0.5 + (64.0f + 63.0f * (0.25f * (player->pos.x / 440.0f))));
                    if (player->iscom != 0) {
                        lbl_1_bss_154 = fn_1_55F0(player, lbl_1_bss_280);
                    }
                    switch (lbl_1_bss_154) {
                        case 3:
                            if (player->unk74 != 0 && player->unk78 != 3) {
                                player->unk78 = 2;
                                if (lbl_1_bss_24[6].count < 3) {
                                    lbl_1_bss_24[6].posX[lbl_1_bss_24[6].count] = player->pos.x;
                                    lbl_1_bss_24[6].posZ[lbl_1_bss_24[6].count] = player->pos.z;
                                    lbl_1_bss_24[6].count++;
                                }
                            }
                            break;
                        case 2:
                            if (player->unk4C == 2) {
                                player->unk4C = 0;
                                player->unk48 = 0;
                                player->unk4A = 15;
                            }
                            if (player->unk60 == 0) {
                                if (player->side == 3) {
                                    player->unk60 = 4;
                                    player->unk5C = 0;
                                    player->unk5E = 45;
                                } else {
                                    player->unk60 = 2;
                                    player->unk5C = 0;
                                    player->unk5E = 45;
                                }
                            }
                            break;
                        case 1:
                            if (player->unk4C == 2) {
                                player->unk4C = 1;
                                player->unk48 = 0;
                                player->unk4A = 15;
                            }
                            if (player->unk60 == 0) {
                                if (player->side == 0) {
                                    player->unk60 = 3;
                                    player->unk5C = 0;
                                    player->unk5E = 45;
                                } else {
                                    player->unk60 = 1;
                                    player->unk5C = 0;
                                    player->unk5E = 45;
                                }
                            }
                            break;
                    }
                    laneHalf = (lbl_1_data_790[1] - lbl_1_data_790[0]) / 2.0f;
                    for (i = 0; i < 19; i++) {
                        player->unk90 &= ~1;
                        if (lbl_1_data_640[i].z > player->pos.z) {
                            continue;
                        }
                        if (fabs(lbl_1_data_640[i].x - player->pos.x) > laneHalf) {
                            continue;
                        }
                        if (player->pos.z - 150.0 - 30.494087096407146 - (30.0 + lbl_1_data_640[i].z) < 0.001f) {
                            player->unk90 |= 1;
                            if (lbl_1_bss_234[i] == 0) {
                                player->unk70 += 90.0f;
                                lbl_1_bss_234[i] = 1;
                                if (lbl_1_bss_24[4].count < 3) {
                                    lbl_1_bss_24[4].posX[lbl_1_bss_24[4].count] = lbl_1_data_640[i].x;
                                    lbl_1_bss_24[4].posZ[lbl_1_bss_24[4].count] = lbl_1_data_640[i].z;
                                    lbl_1_bss_24[4].count++;
                                }
                            }
                            if (player->unk70 > 420.0f) {
                                player->unk70 = 420.0f;
                            }
                            break;
                        }
                    }
                    if (player->unk78 != 2) {
                        for (i = 0; i < 9; i++) {
                            player->unk90 &= ~2;
                            if (lbl_1_data_724[i].z > player->pos.z) {
                                continue;
                            }
                            if (fabs(lbl_1_data_724[i].x - player->pos.x) > laneHalf) {
                                continue;
                            }
                            if (player->pos.z - 150.0 - 30.494087096407146 - (50.0 + lbl_1_data_724[i].z) < 0.001f) {
                                player->unk90 |= 2;
                                player->unk78 = 1;
                                if (lbl_1_bss_210[i] == 0) {
                                    lbl_1_bss_210[i] = 1;
                                    if (lbl_1_bss_24[5].count < 3) {
                                        lbl_1_bss_24[5].posX[lbl_1_bss_24[5].count] = lbl_1_data_724[i].x;
                                        lbl_1_bss_24[5].posZ[lbl_1_bss_24[5].count] = lbl_1_data_724[i].z;
                                        lbl_1_bss_24[5].count++;
                                    }
                                }
                                break;
                            }
                        }
                    }
                    if (player->unk70 <= 0.0f) {
                        player->unk70 = 0.0f;
                        player->unk78 = 3;
                    } else {
                        player->unk70 -= 1.0f;
                    }
                    if (player->score >= 200.0) {
                        work->state = 5;
                        player->unk92 = 0;
                        player->unk94 = 120;
                        player->state = 5;
                        if (lbl_1_bss_24[7].count < 3) {
                            lbl_1_bss_24[7].posX[lbl_1_bss_24[7].count] = 0.0f;
                            lbl_1_bss_24[7].posZ[lbl_1_bss_24[7].count] = 0.0f;
                            lbl_1_bss_24[7].count++;
                        }
                        if (lbl_1_bss_24[1].seNo != -1) {
                            HuAudFXStop(lbl_1_bss_24[1].seNo);
                        }
                    } else if (0.0 == player->unk70 && 0.0 == player->unk64) {
                        work->state = 4;
                        player->unk92 = 0;
                        player->unk94 = 60;
                        player->state = 5;
                        if (lbl_1_bss_24[1].seNo != -1) {
                            HuAudFXStop(lbl_1_bss_24[1].seNo);
                        }
                    }
                    break;
                case 4:
                    if (player->unk92 > player->unk94) {
                        work->unk0 = 0;
                        work->unk2 = 0;
                        work->state = 6;
                    } else {
                        player->unk92++;
                    }
                    break;
                case 5:
                    if (player->unk92 > player->unk94) {
                        work->unk0 = 0;
                        work->unk2 = 0;
                        work->state = 6;
                        player->unk64 = 0.0f;
                    } else {
                        if (player->unk92 == 0) {
                            fn_1_932C(0);
                            fn_1_5414(player, 0);
                            stage->unk24 = 0.0f;
                        }
                        player->pos.z = player->pos.z - 0.016666668f * (100.0f * player->unk64);
                        if (300.0 + player->pos.z < -20000.0) {
                            player->unk64 *= 0.95;
                        }
                        Hu3DModelPosSetV(player->model, &player->pos);
                        Hu3DModelPosSetV(player->hiliteModel, &player->pos);
                        Hu3DModelRotSetV(player->model, &player->rot);
                        Hu3DModelRotSet(player->hiliteModel, player->rot.x, 180.0 + player->rot.y, player->rot.z);
                        player->unk92++;
                    }
                    break;
                case 6:
                    fn_1_7300();
                    if (lbl_1_bss_20 < 3) {
                        WipeCreate(2, 0, 60);
                        work->state = 7;
                    } else {
                        work->state = 8;
                    }
                    break;
                case 7:
                    if (WipeCheckEnd() == 0) {
                        CZoom = lbl_1_data_EC[2].zoom;
                        Center.x = lbl_1_data_EC[2].center.x;
                        Center.y = lbl_1_data_EC[2].center.y;
                        Center.z = lbl_1_data_EC[2].center.z;
                        CRot.x = lbl_1_data_EC[2].rot.x;
                        CRot.y = lbl_1_data_EC[2].rot.y;
                        CRot.z = lbl_1_data_EC[2].rot.z;
                        lbl_1_bss_200.z = 0.0f;
                        lbl_1_bss_1E8.z = -800.0f;
                        fn_1_8FB4();
                        Hu3DMotionTimeSet(stage->model2, 0.0f);
                        Hu3DModelAttrSet(stage->model2, 0x40000002);
                        fn_1_E24(0);
                        fn_1_9444(0);
                        fn_1_90AC();
                        fn_1_36F0(player, 6);
                        if (lbl_1_bss_24[7].seNo != -1) {
                            HuAudFXStop(lbl_1_bss_24[7].seNo);
                        }
                        lbl_1_bss_20++;
                        WipeCreate(1, 5, 60);
                        fn_1_96E0(stage);
                        fn_1_9A1C(stage);
                        fn_1_AAEC();
                        fn_1_5414(player, 0);
                        lbl_1_bss_154 = 0;
                        work->state = 0;
                    }
                    break;
                case 8:
                    MgSeqModeNext();
                    break;
            }
            break;
        case 6:
            if (lbl_1_bss_0 == 0) {
                fn_1_7300();
            }
            obj->objFunc = fn_1_2AAC;
            break;
    }
}

/* Pre-win phase: line the winners up in the goal, report the winners and award the bonus. */
void fn_1_2AAC(OMOBJ *obj)
{
    M719STAGE *stage;
    M719PLAYER *players[4];
    f32 maxScore;
    f32 posX;
    f32 posZ;
    s32 winChar3;
    s32 winChar2;
    s32 winChar1;
    s32 winChar0;
    s32 winIdx;
    s32 playerNo;
    s32 i;
    s32 j;

    lbl_1_bss_1C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    stage = lbl_1_bss_20C->data;
    for (i = 0; i < 4; i++) {
        players[i] = lbl_1_bss_128[i]->data;
    }
    if (lbl_1_bss_1C >= 7) {
        for (i = 0; i < 4; i++) {
            HuPadBtn[players[i]->padNo] &= ~0x100;
            HuPadBtnDown[players[i]->padNo] &= ~0x100;
        }
    }
    if (lbl_1_bss_1C == 7) {
        if (lbl_1_bss_0 == 0) {
            WipeCreate(2, 0, 60);
        }
        if (lbl_1_bss_0 == 60) {
            maxScore = -1.0f;
            for (i = 0; i < 4; i++) {
                if (maxScore < players[i]->score) {
                    maxScore = players[i]->score;
                }
            }
            for (i = 0; i < 4; i++) {
                if (maxScore == players[i]->score) {
                    lbl_1_bss_18++;
                    lbl_1_data_178[i] = 1;
                }
            }
            if (lbl_1_bss_24[7].seNo != -1) {
                HuAudFXStop(lbl_1_bss_24[7].seNo);
            }
            switch (lbl_1_bss_18) {
                case 1:
                    for (i = 0; i < 4; i++) {
                        if (lbl_1_data_178[i]) {
                            players[i]->pos.x = 0.0f;
                            players[i]->pos.y = 0.0f;
                            players[i]->pos.z = -19400.0f;
                        } else {
                            players[i]->pos.x = i * 100;
                            players[i]->pos.y = 0.0f;
                            players[i]->pos.z = 1150.0f;
                            Hu3DModelAttrSet(players[i]->model, 1);
                        }
                    }
                    break;
                case 2:
                    for (i = 0, j = 0; i < 4; i++) {
                        if (lbl_1_data_178[i]) {
                            players[i]->pos.x = -150.0 + j * 300;
                            players[i]->pos.y = 0.0f;
                            players[i]->pos.z = -19400.0f;
                            j++;
                        } else {
                            players[i]->pos.x = i * 100;
                            players[i]->pos.y = 0.0f;
                            players[i]->pos.z = 1150.0f;
                            Hu3DModelAttrSet(players[i]->model, 1);
                        }
                    }
                    break;
                case 3:
                    for (i = 0, j = 0; i < 4; i++) {
                        if (lbl_1_data_178[i]) {
                            players[i]->pos.x = j * 300 - 300;
                            players[i]->pos.y = 0.0f;
                            players[i]->pos.z = -19400.0f;
                            j++;
                        } else {
                            players[i]->pos.x = i * 100;
                            players[i]->pos.y = 0.0f;
                            players[i]->pos.z = 1150.0f;
                            Hu3DModelAttrSet(players[i]->model, 1);
                        }
                    }
                    break;
                case 4:
                    for (i = 0; i < 4; i++) {
                        players[i]->pos.x = -450.0 + players[i]->no * 300;
                        players[i]->pos.y = 0.0f;
                        players[i]->pos.z = -19400.0f;
                    }
                    break;
            }
            for (i = 0; i < 4; i++) {
                Hu3DModelPosSetV(players[i]->model, &players[i]->pos);
                fn_1_36F0(players[i], 7);
                posX = players[i]->pos.x;
                posZ = players[i]->pos.z;
                CharModelVoicePanSet(players[i]->charNo, 0.5 + (64.0f + 63.0f * (0.25f * (posX / 400.0f))));
                Hu3DModelAttrReset(players[i]->hiliteModel, 1);
                Hu3DModelPosSet(players[i]->hiliteModel, players[i]->pos.x, players[i]->pos.y, players[i]->pos.z - 200.0);
                Hu3DModelRotSet(players[i]->hiliteModel, 0.0f, 135.0f, 0.0f);
                fn_1_5414(players[i], 0);
                fn_1_9444(0);
                MgScoreBoxDispSet(players[i]->box, 0);
                MgScoreDispOff(players[i]->scoreDisp);
            }
            CZoom = lbl_1_data_EC[4].zoom;
            Center.x = lbl_1_data_EC[4].center.x;
            Center.y = lbl_1_data_EC[4].center.y;
            Center.z = lbl_1_data_EC[4].center.z;
            CRot.x = lbl_1_data_EC[4].rot.x;
            CRot.y = lbl_1_data_EC[4].rot.y;
            CRot.z = lbl_1_data_EC[4].rot.z;
            lbl_1_bss_200.z = -19400.0f;
            lbl_1_bss_1E8.z = -19700.0f;
            fn_1_8FB4();
            for (i = 0; i < 19; i++) {
                Hu3DModelAttrSet(stage->unk4[i], 1);
                Hu3DModelAttrSet(stage->unk8[i], 1);
            }
            for (i = 0; i < 9; i++) {
                Hu3DModelAttrSet(stage->unkC[i], 1);
            }
        } else if (lbl_1_bss_0 == 120) {
            WipeCreate(1, 5, 60);
            Hu3DModelAttrReset(stage->unk10, 1);
            Hu3DModelAttrReset(stage->unk10, 0x40000002);
        } else if (lbl_1_bss_0 == 180) {
            MgSeqModeNext();
            if (lbl_1_data_178[3]) {
                winChar3 = players[3]->charNo;
            } else {
                winChar3 = -1;
            }
            if (lbl_1_data_178[2]) {
                winChar2 = players[2]->charNo;
            } else {
                winChar2 = -1;
            }
            if (lbl_1_data_178[1]) {
                winChar1 = players[1]->charNo;
            } else {
                winChar1 = -1;
            }
            if (lbl_1_data_178[0]) {
                winChar0 = players[0]->charNo;
            } else {
                winChar0 = -1;
            }
            MgSeqWinSet(winChar0, winChar1, winChar2, winChar3);
            for (i = 0; i < 4; i++) {
                if (lbl_1_data_178[i]) {
                    winIdx = 1;
                } else {
                    winIdx = 0;
                }
                CharMotionShiftSet(players[i]->charNo, players[i]->mot[winIdx], 0.0f, 4.0f, 0);
                if (lbl_1_data_178[i]) {
                    playerNo = players[i]->no;
                    if (_CheckFlag(0x10010) == 0) {
                        GwPlayer[playerNo].mgCoinBonus = 10;
                    }
                }
            }
            if (lbl_1_bss_24[7].count < 3) {
                lbl_1_bss_24[7].posX[lbl_1_bss_24[7].count] = 0.0f;
                lbl_1_bss_24[7].posZ[lbl_1_bss_24[7].count] = 0.0f;
                lbl_1_bss_24[7].count++;
            }
        }
    }
}

/* Put a player into one of the display states (1 intro, 2 wait, 3 run-in, 4 playing, 6 hidden, 7 goal). */
void fn_1_36F0(M719PLAYER *player, s32 state)
{
    switch (state) {
        case 1:
            if (player->state != 1) {
                player->state = 1;
                player->pos.x = -450.0 + player->no * 300;
                player->pos.y = 0.0f;
                player->pos.z = 0.0f;
                Hu3DModelPosSetV(player->hiliteModel, &player->pos);
                Hu3DModelPosSet(player->model, player->pos.x, player->pos.y, 200.0 + player->pos.z);
                player->vel.x = player->vel.y = player->vel.z = 0.0f;
                player->rot.x = player->rot.z = 0.0f;
                player->rot.y = -45.0f;
                Hu3DModelRotSet(player->hiliteModel, player->rot.x, 180.0 + player->rot.y, player->rot.z);
                Hu3DModelAttrSet(player->model, 0x40000001);
                if (player->curMot != player->mot[0]) {
                    CharMotionSet(player->charNo, player->mot[0]);
                    player->curMot = player->mot[0];
                }
            }
            break;
        case 2:
            if (player->state != 2) {
                player->state = 2;
                player->vel.x = player->vel.y = player->vel.z = 0.0f;
                player->pos.x = lbl_1_data_790[1];
                player->pos.z = 1150.0f;
                Hu3DModelPosSetV(player->model, &player->pos);
                Hu3DModelPosSetV(player->hiliteModel, &player->pos);
                Hu3DModelAttrSet(player->model, 1);
                Hu3DModelAttrSet(player->hiliteModel, 1);
            }
            break;
        case 3:
            if (player->state != 3) {
                player->state = 3;
                player->side = 1;
                player->pos.x = lbl_1_data_790[player->side];
                player->pos.y = 0.0f;
                player->pos.z = 1150.0f;
                Hu3DModelPosSetV(player->model, &player->pos);
                Hu3DModelPosSetV(player->hiliteModel, &player->pos);
                player->vel.x = player->vel.y = player->vel.z = 0.0f;
                player->rot.x = player->rot.z = 0.0f;
                player->rot.y = 180.0f;
                Hu3DModelRotSetV(player->model, &player->rot);
                Hu3DModelRotSet(player->hiliteModel, player->rot.x, 180.0 + player->rot.y, player->rot.z);
                Hu3DModelAttrReset(player->model, 1);
                Hu3DModelAttrReset(player->hiliteModel, 1);
                Hu3DModelShadowReset(player->model);
                if (player->curMot != player->mot[3]) {
                    CharMotionSet(player->charNo, player->mot[3]);
                    player->curMot = player->mot[3];
                }
                Hu3DMotionTimeSet(player->model, Hu3DMotionMaxTimeGet(player->model) / 2.0 - 1.0);
                Hu3DModelAttrSet(player->model, 0x40000002);
                player->unk92 = 0;
                player->unk94 = 60;
            }
            break;
        case 4:
            if (player->state != 4) {
                player->state = 4;
            }
            break;
        case 6:
            if (player->state != 6) {
                player->state = 6;
                player->vel.x = player->vel.y = player->vel.z = 0.0f;
                player->pos.x = lbl_1_data_790[1];
                player->pos.z = 1150.0f;
                Hu3DModelPosSetV(player->model, &player->pos);
                Hu3DModelPosSetV(player->hiliteModel, &player->pos);
                Hu3DModelAttrSet(player->model, 1);
                Hu3DModelAttrSet(player->hiliteModel, 1);
            }
            break;
        case 7:
            if (player->state != 7) {
                player->state = 7;
                Hu3DModelAttrReset(player->model, 1);
                Hu3DModelShadowSet(player->model);
                player->rot.x = player->rot.y = player->rot.z = 0.0f;
                Hu3DModelRotSetV(player->model, &player->rot);
                Hu3DModelAttrSet(player->model, 0x40000001);
                CharMotionSet(player->charNo, player->mot[0]);
                player->curMot = player->mot[0];
            }
            break;
    }
}

/* Jump/duck animation: blends the model and its highlight model through the motion by timer, state in unk4C. */
void fn_1_3BC0(M719PLAYER *player)
{
    f32 t1;
    f32 t0;
    f32 t5;
    f32 t4;
    f32 t6;
    f32 t7;
    f32 r1;
    f32 r0;
    f32 r5;
    f32 r4;
    f32 r6;
    f32 r7;

    switch (player->unk4C) {
        case 2:
            Hu3DMotionTimeSet(player->hiliteModel, 9.0f);
            break;
        case 1:
            if (player->unk48 > player->unk4A) {
                lbl_1_bss_154 = 0;
                player->unk48 = 0;
                player->unk4A = 0;
                player->unk4C = 3;
            } else {
                r1 = (f32)player->unk48 / (f32)player->unk4A;
                t1 = (1.0 + r1) / 2.0 * Hu3DMotionMaxTimeGet(player->model);
                Hu3DMotionTimeSet(player->model, t1);
                t1 = (1.0 + r1) / 2.0 * Hu3DMotionMaxTimeGet(player->hiliteModel);
                Hu3DMotionTimeSet(player->hiliteModel, t1);
                player->unk48++;
            }
            break;
        case 0:
            if (player->unk48 > player->unk4A) {
                lbl_1_bss_154 = 0;
                player->unk48 = 0;
                player->unk4A = 0;
                player->unk4C = 3;
            } else {
                r0 = -1.0 * (f32)player->unk48 / (f32)player->unk4A;
                t0 = (1.0 + r0) / 2.0 * Hu3DMotionMaxTimeGet(player->model);
                Hu3DMotionTimeSet(player->model, t0);
                t0 = (1.0 + r0) / 2.0 * Hu3DMotionMaxTimeGet(player->hiliteModel);
                Hu3DMotionTimeSet(player->hiliteModel, t0);
                player->unk48++;
            }
            break;
        case 3:
            if (player->unk48 > player->unk4A) {
                player->unk48 = 0;
                player->unk4A = 15;
                if (Hu3DMotionTimeGet(player->hiliteModel) < 10.0) {
                    player->unk4C = 4;
                } else {
                    player->unk4C = 5;
                }
            } else {
                player->unk48++;
            }
            break;
        case 5:
            if (player->unk48 > player->unk4A) {
                player->unk48 = 0;
                player->unk4A = 15;
                player->unk4C = 6;
            } else {
                r5 = (f32)player->unk48 / (f32)player->unk4A;
                t5 = (1.0 - r5) * Hu3DMotionMaxTimeGet(player->model);
                Hu3DMotionTimeSet(player->model, t5);
                t5 = (1.0 - r5) * Hu3DMotionMaxTimeGet(player->hiliteModel);
                Hu3DMotionTimeSet(player->hiliteModel, t5);
                player->unk48++;
            }
            break;
        case 4:
            if (player->unk48 > player->unk4A) {
                player->unk48 = 0;
                player->unk4A = 15;
                player->unk4C = 7;
            } else {
                r4 = (f32)player->unk48 / (f32)player->unk4A;
                t4 = r4 * Hu3DMotionMaxTimeGet(player->model);
                Hu3DMotionTimeSet(player->model, t4);
                t4 = r4 * Hu3DMotionMaxTimeGet(player->hiliteModel);
                Hu3DMotionTimeSet(player->hiliteModel, t4);
                player->unk48++;
            }
            break;
        case 6:
            if (player->unk48 > player->unk4A) {
                player->unk48 = 0;
                player->unk4A = 0;
                player->unk4C = 2;
            } else {
                r6 = -1.0 * (1.0 - (f32)player->unk48 / (f32)player->unk4A);
                t6 = (1.0 + r6) / 2.0 * Hu3DMotionMaxTimeGet(player->model);
                Hu3DMotionTimeSet(player->model, t6);
                t6 = (1.0 + r6) / 2.0 * Hu3DMotionMaxTimeGet(player->hiliteModel);
                Hu3DMotionTimeSet(player->hiliteModel, t6);
                player->unk48++;
            }
            break;
        case 7:
            if (player->unk48 > player->unk4A) {
                player->unk48 = 0;
                player->unk4A = 0;
                player->unk4C = 2;
            } else {
                r7 = 1.0 - (f32)player->unk48 / (f32)player->unk4A;
                t7 = (1.0 + r7) / 2.0 * Hu3DMotionMaxTimeGet(player->model);
                Hu3DMotionTimeSet(player->model, t7);
                t7 = (1.0 + r7) / 2.0 * Hu3DMotionMaxTimeGet(player->hiliteModel);
                Hu3DMotionTimeSet(player->hiliteModel, t7);
                player->unk48++;
            }
            break;
    }
}

/* Lane-change animation: unk60 1 = left, 2 = right, 3 = bump the left wall, 4 = bump the right wall. */
void fn_1_4394(M719PLAYER *player)
{
    f32 ratio1;
    f32 ratio2;
    f32 ang1;
    f32 ang2;
    f32 ang3;
    f32 ang4;
    f32 span1;
    f32 span2;
    f32 ratio3;
    f32 amp3;
    f32 ratio4;
    f32 amp4;

    switch (player->unk60) {
        case 0:
            break;
        case 1:
            if (player->unk5C > player->unk5E) {
                player->unk5C = 0;
                player->unk5E = 0;
                player->unk60 = 0;
            } else {
                ratio1 = (f32)player->unk5C / (f32)player->unk5E;
                ang1 = 1.5707963267948966 + 3.141592653589793 * ratio1;
                if (player->unk5C == 0) {
                    lbl_1_bss_10 = 0.0f;
                    lbl_1_bss_C = player->side;
                }
                span1 = lbl_1_data_790[lbl_1_bss_C] - lbl_1_data_790[lbl_1_bss_C - 1];
                if (lbl_1_bss_10 < 0.5 && ratio1 >= 0.5) {
                    player->side--;
                }
                player->pos.x = lbl_1_data_790[lbl_1_bss_C - 1] + span1 * (1.0 + sin(ang1)) / 2.0;
                player->rot.y = 180.0 + -20.0 * cos(ang1);
                player->unk5C++;
                lbl_1_bss_10 = ratio1;
            }
            break;
        case 2:
            if (player->unk5C > player->unk5E) {
                player->unk5C = 0;
                player->unk5E = 0;
                player->unk60 = 0;
            } else {
                ratio2 = (f32)player->unk5C / (f32)player->unk5E;
                ang2 = 3.141592653589793 * ratio2 - 1.5707963267948966;
                if (player->unk5C == 0) {
                    lbl_1_bss_10 = 0.0f;
                    lbl_1_bss_C = player->side;
                }
                span2 = lbl_1_data_790[lbl_1_bss_C + 1] - lbl_1_data_790[lbl_1_bss_C];
                if (lbl_1_bss_10 < 0.5 && ratio2 >= 0.5) {
                    player->side++;
                }
                player->pos.x = lbl_1_data_790[lbl_1_bss_C] + span2 * (1.0 + sin(ang2)) / 2.0;
                player->rot.y = 180.0 + -20.0 * cos(ang2);
                player->unk5C++;
                lbl_1_bss_10 = ratio2;
            }
            break;
        case 3:
            if (player->unk5C > player->unk5E) {
                player->side = 0;
                player->unk5C = 0;
                player->unk5E = 0;
                player->unk60 = 0;
            } else {
                ratio3 = (f32)player->unk5C / (f32)player->unk5E;
                ang3 = 1.5707963267948966 + 6.283185307179586 * ratio3;
                amp3 = 62.5f;
                player->pos.x = lbl_1_data_790[0] + amp3 * (sin(ang3) - 1.0) / 2.0;
                player->rot.y = 180.0 + -10.0 * cos(ang3);
                player->unk5C++;
            }
            break;
        case 4:
            if (player->unk5C > player->unk5E) {
                player->side = 3;
                player->unk5C = 0;
                player->unk5E = 0;
                player->unk60 = 0;
            } else {
                ratio4 = (f32)player->unk5C / (f32)player->unk5E;
                ang4 = 6.283185307179586 * ratio4 - 1.5707963267948966;
                amp4 = 62.5f;
                player->pos.x = lbl_1_data_790[3] + amp4 * (1.0 + sin(ang4)) / 2.0;
                player->rot.y = 180.0 + -10.0 * cos(ang4);
                player->unk5C++;
            }
            break;
    }
}

/* Jump state machine (unk78) and run speed (unk64 chases the target unk68). */
void fn_1_4B44(M719PLAYER *player)
{
    switch (player->unk78) {
        case 0:
            player->unk68 = 10.0f;
            break;
        case 1:
            if (player->unk90 & 2) {
                player->unk6C = 0;
                player->unk6E = 240;
                player->unk68 = 6.0f;
                player->unk90 &= ~2;
            } else if (player->unk6C == player->unk6E) {
                player->unk78 = 0;
                player->unk6C = player->unk6E = 0;
            } else {
                player->unk6C++;
            }
            break;
        case 2:
            if (player->unk74 != 0) {
                player->unk6C = 0;
                player->unk6E = 180;
                player->unk68 = 16.0f;
                fn_1_5414(player, 1);
                fn_1_94F4();
                player->unk74 = 0;
            } else if (player->unk6C == player->unk6E) {
                player->unk78 = 0;
                player->unk6C = player->unk6E = 0;
                fn_1_5414(player, 0);
            } else {
                Mtx mtx;
                Vec rot;
                Vec offA = { -33.0f, 12.5f, 105.5f };
                Vec offB = { 33.0f, 12.5f, 105.5f };
                f32 rotY;

                Hu3DModelRotGet(player->hiliteModel, &rot);
                rotY = rot.y;
                if (rotY >= 360.0) {
                    rotY -= 360.0;
                } else if (rotY <= -360.0f) {
                    rotY += 360.0;
                }
                PSMTXRotRad(mtx, 'y', 0.017453292f * rotY);
                PSMTXMultVecSR(mtx, &offA, &offA);
                PSMTXMultVecSR(mtx, &offB, &offB);
                fn_1_76F0(player->parA, player->pos.x + offA.x, player->pos.y + offA.y, player->pos.z + offA.z);
                fn_1_76F0(player->parB, player->pos.x + offB.x, player->pos.y + offB.y, player->pos.z + offB.z);
                player->unk6C++;
            }
            break;
        case 3:
            player->unk68 = 0.0f;
            fn_1_5414(player, 0);
            if (player->unk70 > 0.0) {
                player->unk78 = 0;
            }
            break;
    }
    switch (player->unk78) {
        case 0:
            if (player->unk64 < 0.0) {
                player->unk64 = 0.0f;
            } else if (player->unk64 < player->unk68) {
                player->unk64 = player->unk64 + player->unk68 / 90.0;
            } else {
                player->unk64 = player->unk64 - player->unk68 / 90.0;
            }
            break;
        case 1:
            if (player->unk64 < 0.0) {
                player->unk64 = 0.0f;
            } else if (player->unk64 < player->unk68) {
                player->unk64 = player->unk64 + player->unk68 / 90.0;
            } else {
                player->unk64 = player->unk68;
            }
            break;
        case 2:
            if (player->unk64 < 0.0) {
                player->unk64 = 0.0f;
            } else if (player->unk64 < player->unk68) {
                player->unk64 = player->unk68;
            } else {
                player->unk64 = player->unk68;
            }
            break;
        case 3:
            player->unk64 = player->unk64 - 0.16666666666666666;
            if (player->unk64 < 0.0) {
                player->unk64 = 0.0f;
            }
            break;
    }
}

/* Hilite-map hook: spins the front wheels as the player runs. */
void fn_1_5008(HSF_OBJECT *obj, HSF_TRANSFORM *t, Mtx *prev, Mtx *curr)
{
    M719PLAYER *player;
    Mtx mtx;

    player = lbl_1_bss_128[lbl_1_bss_20]->data;
    if (omPauseChk() + omUPauseFlag == 0) {
        t->rot.x = player->unk7C - 100.0 * (0.5322222222222222 * player->unk64) / 60.0;
        if (t->rot.x <= -360.0) {
            t->rot.x += 360.0;
        }
    }
    PSMTXScale(mtx, t->scale.x, t->scale.y, t->scale.z);
    mtxRotCat(mtx, t->rot.x, t->rot.y, t->rot.z);
    mtxTransCat(mtx, t->pos.x, t->pos.y, t->pos.z);
    PSMTXConcat(*prev, mtx, *curr);
    player->unk7C = t->rot.x;
}

/* Hilite-map hook: spins the front wheels as the player runs. */
void fn_1_5154(HSF_OBJECT *obj, HSF_TRANSFORM *t, Mtx *prev, Mtx *curr)
{
    M719PLAYER *player;
    Mtx mtx;

    player = lbl_1_bss_128[lbl_1_bss_20]->data;
    if (omPauseChk() + omUPauseFlag == 0 && lbl_1_bss_1C < 6) {
        t->rot.x = player->unk80 - 100.0 * (0.5322222222222222 * player->unk64) / 60.0;
        if (t->rot.x <= -360.0) {
            t->rot.x += 360.0;
        }
    }
    PSMTXScale(mtx, t->scale.x, t->scale.y, t->scale.z);
    mtxRotCat(mtx, t->rot.x, t->rot.y, t->rot.z);
    mtxTransCat(mtx, t->pos.x, t->pos.y, t->pos.z);
    PSMTXConcat(*prev, mtx, *curr);
    player->unk80 = t->rot.x;
}

/* Hilite-map hook: spins the rear wheel as the player runs. */
void fn_1_52B4(HSF_OBJECT *obj, HSF_TRANSFORM *t, Mtx *prev, Mtx *curr)
{
    M719PLAYER *player;
    Mtx mtx;

    player = lbl_1_bss_128[lbl_1_bss_20]->data;
    if (omPauseChk() + omUPauseFlag == 0 && lbl_1_bss_1C < 6) {
        t->rot.x = player->unk84 - 100.0 * (0.5933333333333333 * player->unk64) / 60.0;
        if (t->rot.x <= -360.0) {
            t->rot.x += 360.0;
        }
    }
    PSMTXScale(mtx, t->scale.x, t->scale.y, t->scale.z);
    mtxRotCat(mtx, t->rot.x, t->rot.y, t->rot.z);
    mtxTransCat(mtx, t->pos.x, t->pos.y, t->pos.z);
    PSMTXConcat(*prev, mtx, *curr);
    player->unk84 = t->rot.x;
}

/* Show or hide the wheel-hook models and effects; when shown, place the effects around the car by its heading. */
void fn_1_5414(M719PLAYER *player, s32 on)
{
    if (on) {
        Mtx mtx;
        Vec rot;
        Vec offA = { -33.0f, 12.5f, 105.5f };
        Vec offB = { 33.0f, 12.5f, 105.5f };
        f32 rotY;

        Hu3DModelRotGet(player->hiliteModel, &rot);
        rotY = rot.y;
        if (rotY >= 360.0) {
            rotY -= 360.0;
        } else if (rotY <= -360.0f) {
            rotY += 360.0;
        }
        PSMTXRotRad(mtx, 'y', 0.017453292f * rotY);
        PSMTXMultVecSR(mtx, &offA, &offA);
        PSMTXMultVecSR(mtx, &offB, &offB);
        fn_1_76F0(player->parA, player->pos.x + offA.x, player->pos.y + offA.y, player->pos.z + offA.z);
        fn_1_76F0(player->parB, player->pos.x + offB.x, player->pos.y + offB.y, player->pos.z + offB.z);
        Hu3DModelAttrReset(player->hookModelA, 1);
        Hu3DModelAttrReset(player->hookModelB, 1);
        fn_1_769C(player->parA);
        fn_1_769C(player->parB);
    } else {
        Hu3DModelAttrSet(player->hookModelA, 1);
        Hu3DModelAttrSet(player->hookModelB, 1);
        fn_1_7778(player->parA);
        fn_1_7778(player->parB);
    }
}

/* Player creation: model, motions, hilite wheels, hook effects, COM data and score display. */
#define COM_MAX(a, b) ((a) > (b) ? (a) : (b))

/* Store the obstacle values of lanes lane, lane-1, lane+1 in a row into node's three leaves. */
#define COM_ROW_FILL(node, row, lane)                                                                  {                                                                                                      node->child[1]->val = ((lane) >= 0 && (lane) <= 3) ? lbl_1_bss_280[row][lane] : 0.0;                node->child[0]->val = ((lane) <= 0) ? 0.0 : lbl_1_bss_280[row][(lane) - 1];                         node->child[2]->val = ((lane) >= 3) ? 0.0 : lbl_1_bss_280[row][(lane) + 1];                     }

/* ComDecide: scores 3 lanes over the next two rows, picks the best lane (0..3 = left/right/jump words). */
s32 fn_1_55F0(M719PLAYER *player, s32 (*lanes)[4])
{
    s32 cmd = 0;
    s32 row;
    M719COMNODE *node;
    s32 lane;
    M719COMNODE *flip;
    f32 best;

    if (player->unkC0 >= player->unkC2) {
        row = player->unk54 + 1;
        if (row >= 39) {
            node = player->comData;
            node->child[1]->val = 0.0f;
            node->child[0]->val = 0.0f;
            node->child[2]->val = 0.0f;
        }
        else {
            node = player->comData;
            lane = player->side;
            COM_ROW_FILL(node, row, lane);
        }
        row = player->unk54 + 2;
        if (row >= 39) {
            node = player->comData->child[0];
            node->child[1]->val = node->child[0]->val = node->child[2]->val = 0.0f;
            node = player->comData->child[1];
            node->child[1]->val = node->child[0]->val = node->child[2]->val = 0.0f;
            node = player->comData->child[2];
            node->child[1]->val = node->child[0]->val = node->child[2]->val = 0.0f;
        }
        else {
            node = player->comData->child[0];
            lane = player->side - 1;
            COM_ROW_FILL(node, row, lane);
            node = player->comData->child[1];
            lane = player->side;
            COM_ROW_FILL(node, row, lane);
            node = player->comData->child[2];
            lane = player->side + 1;
            COM_ROW_FILL(node, row, lane);
        }
        if ((player->dif == 0 && player->score >= 80.0) || (player->dif == 1 && player->score >= 100.0)
            || (player->dif == 2 && player->score >= 155.0)) {
            flip = player->comData;
            flip->child[1]->val *= -1.0;
            flip->child[0]->val *= -1.0;
            flip->child[2]->val *= -1.0;
            flip = player->comData->child[0];
            flip->child[1]->val *= -1.0;
            flip->child[0]->val *= -1.0;
            flip->child[2]->val *= -1.0;
            flip = player->comData->child[1];
            flip->child[1]->val *= -1.0;
            flip->child[0]->val *= -1.0;
            flip->child[2]->val *= -1.0;
            flip = player->comData->child[2];
            flip->child[1]->val *= -1.0;
            flip->child[0]->val *= -1.0;
            flip->child[2]->val *= -1.0;
        }
        player->unkD0 = player->comData->child[0]->val
            + player->unkCC * (player->comData->child[0]->child[2]->val
                + (player->comData->child[0]->child[0]->val + player->comData->child[0]->child[1]->val));
        player->unkD4 = player->comData->child[1]->val
            + player->unkCC * (player->comData->child[1]->child[2]->val
                + (player->comData->child[1]->child[0]->val + player->comData->child[1]->child[1]->val));
        player->unkD8 = player->comData->child[2]->val
            + player->unkCC * (player->comData->child[2]->child[2]->val
                + (player->comData->child[2]->child[0]->val + player->comData->child[2]->child[1]->val));
        best = COM_MAX(player->unkD4, COM_MAX(player->unkD0, player->unkD8));
        if (best == player->unkD4) {
            cmd = 0;
        }
        else if (best == player->unkD0) {
            cmd = 1;
        }
        else if (best == player->unkD8) {
            cmd = 2;
        }
        if (player->unk74 != 0 && player->unk78 == 1) {
            if (player->dif == 3 || (player->dif == 2 && player->score <= 107.0)) {
                cmd = 3;
            }
        }
        player->unkC0 = 0;
        switch (player->dif) {
            case 0:
                player->unkC2 = 90;
                break;
            case 1:
                player->unkC2 = 45;
                break;
            case 2:
                player->unkC2 = 15;
                break;
            case 3:
                player->unkC2 = 0;
                break;
        }
    }
    else {
        player->unkC0++;
    }
    return cmd;
}

void fn_1_6204(OMOBJ *obj)
{
    s32 modelIds[4] = { 0x610000, 0x610001, 0x610002, 0x610003 };
    M719PLAYER *player = obj->data;
    s32 i;
    f32 boxY;
    f32 scoreY;

    player->model = CharModelCreate(player->charNo, 8);
    Hu3DModelLayerSet(player->model, 1);
    Hu3DModelShadowSet(player->model);
    player->mot = HuMemDirectMallocNum(HEAP_SYSTEM, 8, HU_MEMNUM_OVL);
    for (i = 0; i < 4; i++) {
        player->mot[i] = CharMotionCreate(player->charNo, lbl_1_data_4[player->charNo][i]);
    }
    CharMotionSet(player->charNo, player->mot[0]);
    player->curMot = player->mot[0];
    player->hiliteModel = Hu3DModelCreate(HuDataSelHeapReadNum(modelIds[player->no], HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(player->hiliteModel, 0x40000002);
    Hu3DMotionTimeSet(player->hiliteModel, 9.0f);
    player->unk4C = 2;
    player->unk60 = 0;
    player->unk54 = player->unk58 = 0;
    Hu3DObjHiliteMapSet(player->hiliteModel, "wheel_fl", fn_1_5008);
    Hu3DObjHiliteMapSet(player->hiliteModel, "wheel_fr", fn_1_5154);
    Hu3DObjHiliteMapSet(player->hiliteModel, "rear_wheel", fn_1_52B4);
    player->unk64 = 0.0f;
    player->unk68 = 10.0f;
    player->unk6C = player->unk6E = 0;
    player->unk78 = 0;
    player->unk7C = player->unk80 = player->unk84 = 0.0f;
    player->unk70 = 420.0f;
    player->unk74 = 1;
    if (player->no == 0) {
        player->hookModelA = Hu3DModelCreate(HuDataSelHeapReadNum(0x61000D, HU_MEMNUM_OVL, HEAP_DATA));
        player->hookModelB = Hu3DModelLink(player->hookModelA);
    } else {
        M719PLAYER *first = lbl_1_bss_128[0]->data;
        player->hookModelA = first->hookModelA;
        player->hookModelB = first->hookModelB;
    }
    Hu3DModelHookSet(player->hiliteModel, "fx_itemhook2", player->hookModelA);
    Hu3DModelHookSet(player->hiliteModel, "fx_itemhook1", player->hookModelB);
    Hu3DModelAttrSet(player->hookModelA, 0x40000001);
    Hu3DModelAttrSet(player->hookModelB, 0x40000001);
    Hu3DModelAttrSet(player->hookModelA, 1);
    Hu3DModelAttrSet(player->hookModelB, 1);
    if (player->no == 0) {
        player->parA = fn_1_74EC();
        player->parB = fn_1_74EC();
    } else {
        M719PLAYER *first = lbl_1_bss_128[0]->data;
        player->parA = first->parA;
        player->parB = first->parB;
    }
    player->state = 0;
    fn_1_36F0(player, 1);
    player->unk90 = 0;
    if (player->iscom != 0) {
        player->unkC4 = 0;
        player->unkCC = 0.33333334f;
        player->unkD0 = player->unkD4 = player->unkD8 = 0.0f;
        player->comData = player->comData;
        player->comData = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[0] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[1] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[2] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[0] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[0]->child[0] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[0]->child[1] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[0]->child[2] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[1] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[1]->child[0] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[1]->child[1] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[1]->child[2] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[2] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[2]->child[0] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[2]->child[1] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->comData->child[2]->child[2] = HuMemDirectMallocNum(HEAP_SYSTEM, 16, HU_MEMNUM_OVL);
        player->unkC0 = 0;
        player->unkC2 = 0;
        switch (player->dif) {
            case 0:
                break;
            case 1:
                break;
            case 2:
                break;
            case 3:
                break;
        }
    }
    player->score = 0.0f;
    boxY = lbl_1_data_CC[player->no][1];
    scoreY = lbl_1_data_CC[player->no][1];
    player->box = MgScoreBoxCreateChar(164, 48, player->charNo);
    player->boxX = 98.0f;
    player->boxY = boxY;
    MgScoreBoxPosSet(player->box, 98.0f, boxY);
    MgScoreBoxCharColorSet(player->box, player->grp);
    MgScoreBoxTPLvlSet(player->box, 1.0f);
    MgScoreBoxDispSet(player->box, 0);
    player->scoreDisp = MgScoreCreate(0xBA0019, 0xBA001E, 0);
    MgScoreDigitNumSet(player->scoreDisp, 5);
    player->scoreX = 64.0f;
    player->scoreY = scoreY;
    MgScorePosSet(player->scoreDisp, 64.0f, scoreY);
    MgScoreSpeedSet(player->scoreDisp, 2);
    MgScoreColorSet(player->scoreDisp, 0xFF, 0xD8, 0x15);
    MgScoreValueSet(player->scoreDisp, player->score);
    MgScoreDispOff(player->scoreDisp);
    obj->objFunc = fn_1_689C;
}

void fn_1_689C(OMOBJ *obj)
{
    void *work = obj->data;

    lbl_1_bss_1C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    obj->objFunc = fn_1_68F8;
}

/* Per-frame update of one player: run animation, advance along the track, update the distance score. */
void fn_1_68F8(OMOBJ *obj)
{
    M719PLAYER *player = obj->data;
    f32 markZ;
    s32 i;

    lbl_1_bss_1C = MgSeqModeGet();
    Hu3DModelPosGet(player->model, &player->pos);
    Hu3DModelRotGet(player->model, &player->rot);
    switch (lbl_1_bss_1C) {
        case 3:
            break;
        case 4:
            return;
        case 5:
        case 6:
            if (player->state == 4) {
                fn_1_3BC0(player);
                fn_1_4394(player);
                fn_1_4B44(player);
                player->pos.z = player->pos.z - 0.016666668f * (100.0f * player->unk64);
                player->score = (player->pos.z - 150.0 < -20000.0) ? 200.0 : -1.0 * (player->pos.z - 150.0) / 100.0;
                player->score = floor(100.0 * (0.005 + player->score)) / 100.0;
                MgScoreValueSet(player->scoreDisp, player->score);
                player->unk58 = player->unk54;
                for (i = 0; i < 39; i++) {
                    markZ = 100.0f * (-(i + 1) * 5);
                    if (fabs(markZ - player->pos.z) < 250.0) {
                        player->unk54 = i;
                        break;
                    }
                    if (player->pos.z < -19500.0f) {
                        player->unk54 = 38;
                        break;
                    }
                }
                Hu3DModelPosSetV(player->model, &player->pos);
                Hu3DModelPosSetV(player->hiliteModel, &player->pos);
                Hu3DModelRotSetV(player->model, &player->rot);
                Hu3DModelRotSet(player->hiliteModel, player->rot.x, 180.0 + player->rot.y, player->rot.z);
            } else if (player->state == 5) {
                fn_1_3BC0(player);
                fn_1_4394(player);
            }
            break;
        case 7:
            obj->objFunc = NULL;
            break;
    }
}

s32 lbl_1_data_298[2][2] = { { 0x2D0029, 1 }, { 0x2D0005, 3 } };

void fn_1_6C14(void) { }

void ObjectSetup(void)
{
    OMOBJ *obj;
    s32 i;
    M719PLAYER *player;

    lbl_1_bss_140 = omInitObjMan(20, 0x4000);
    omGameSysInit(lbl_1_bss_140);
    lbl_1_bss_13C = omAddObjEx(lbl_1_bss_140, 101, 0, 0, -1, fn_1_11E4);
    lbl_1_bss_13C->data = HuMemDirectMallocNum(HEAP_SYSTEM, 8, HU_MEMNUM_OVL);
    for (i = 0; i < 4; i++) {
        obj = lbl_1_bss_128[i] = omAddObjEx(lbl_1_bss_140, 100, 0, 0, -1, fn_1_6204);
        obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M719PLAYER), HU_MEMNUM_OVL);
        player = obj->data;
        player->no = i;
        obj->work[0] = i;
        player->charNo = GwPlayerConf[player->no].charNo;
        player->grp = GwPlayerConf[player->no].grp;
        player->padNo = GwPlayerConf[player->no].padNo;
        player->iscom = GwPlayerConf[player->no].iscom;
        player->dif = GwPlayerConf[player->no].dif;
    }
    fn_1_AA7C();
    fn_1_77CC();
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 20.0f, 20.0f, 20000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    lbl_1_bss_138 = omAddObjEx(lbl_1_bss_140, 0x7FDA, 0, 0, -1, omOutView);
    lbl_1_bss_124 = omAddObjEx(lbl_1_bss_140, 104, 0, 0, -1, fn_1_4B0);
    {
        Vec lightPos = { 0.0f, 300.0f, 500.0f };
        Vec lightDir = { 0.0f, -1.0f, -1.0f };
        GXColor lightCol = { 0xFF, 0xFF, 0xFF, 0xFF };
        HU3D_LIGHTID light;

        light = Hu3DGLightCreateV(&lightPos, &lightDir, &lightCol);
        Hu3DGLightStaticSet(light, 1);
        Hu3DGLightInfinitytSet(light);
    }
    fn_1_70FC();
    frandom(OSGetTime() & 0xFFFFFFFF);
    MgSeqCreate(&lbl_1_data_188);
}

void fn_1_6FA4(s16 mode, s16 frame)
{
    MgSeqModeNext();
}

void fn_1_6FC4(s16 mode, s16 frame) { }

void fn_1_6FC8(s16 mode, s16 frame)
{
    if (frame == 0) {
        lbl_1_data_0 = HuAudBGMPlay(0x49);
    }
}

void fn_1_7008(s16 mode, s16 frame) { }

void fn_1_700C(s16 mode, s16 frame)
{
    if (frame == 0) {
        HuAudSStreamFadeOut(lbl_1_data_0, 1000);
    }
}

void fn_1_704C(s16 mode, s16 frame) { }

void fn_1_7050(s16 mode, s16 frame) { }

void fn_1_7054(s16 mode, s16 frame)
{
    if (frame == 0 && lbl_1_bss_24[7].seNo != -1) {
        HuAudFXStop(lbl_1_bss_24[7].seNo);
    }
    if (frame >= 60) {
        MgSeqModeNext();
    }
}

/* Close phase: shut down the mic session, stop everything and return to the previous overlay. */
void fn_1_70BC(s16 mode, s16 frame)
{
    fn_1_71A0();
    MgSeqModeNext();
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}

void fn_1_70F8(void) { }

/* Initialise the microphone / voice recognition and create the two recognition contexts. */
void fn_1_70FC(void)
{
    s32 language = GwCommon.language;

    HuMCInit(language);
    HuMCConfThresholdSet(100);
    lbl_1_bss_150[0] = HuMCContextCreate("/mic/ctx/mg_yes");
    lbl_1_bss_150[1] = HuMCContextCreate("/mic/ctx/m719_words");
    lbl_1_bss_148[0] = fn_1_7434;
    lbl_1_bss_148[1] = fn_1_7328;
    HuMCThreadPriSet(17);
}

void fn_1_71A0(void)
{
    HuMCSessionClose();
    HuMCSelWinKill();
    HuMCResponseGet();
    HuMCListenerKill();
    HuMCContextKill(lbl_1_bss_150[0]);
    HuMCContextKill(lbl_1_bss_150[1]);
    HuMCClose();
}

/* Open the voice prompt window for a player (0 = ready prompt, 1 = command words) and start listening. */
void fn_1_71F0(M719PLAYER *player, s32 i)
{
    HuMCListenerKill();
    switch (i) {
        case 0:
            HuMCSelWinCreate(-10001.0f, -10003.0f);
            break;
        case 1:
            HuMCSelWinCreate(-10000.0f, -10003.0f);
            break;
    }
    HuMCSessionSet(player->padNo);
    if (player->iscom == 0) {
        HuMCListenerCreate(lbl_1_bss_150[i], lbl_1_bss_148[i], player->padNo);
        HuMCSelWinItemSet(lbl_1_data_298[i][0], lbl_1_data_298[i][1], player->padNo);
    }
}

void fn_1_7300(void)
{
    HuMCSelWinKill();
    HuMCResponseGet();
    HuMCListenerKill();
}

/* Recognition callback for the command words: left/right/jump/duck map to bss_154 = 1..3. */
void fn_1_7328(MCResponse_s *response)
{
    if (((M719PLAYER *)lbl_1_bss_128[lbl_1_bss_20]->data)->iscom != 0) {
        lbl_1_bss_154 = 0;
        return;
    }
    if (response->status != 0 || response->count == 0) {
        lbl_1_bss_154 = 0;
        return;
    }
    if (response->score < 3000) {
        lbl_1_bss_154 = 0;
        return;
    }
    switch (response->result[0]) {
        case 0:
            lbl_1_bss_154 = 2;
            break;
        case 1:
            lbl_1_bss_154 = 1;
            break;
        case 2:
            lbl_1_bss_154 = 3;
            break;
        default:
            lbl_1_bss_154 = 0;
            break;
    }
}

/* Recognition callback for the ready prompt: "yes" sets the confirm bit (0x100) in bss_154. */
void fn_1_7434(MCResponse_s *response)
{
    if (((M719PLAYER *)lbl_1_bss_128[lbl_1_bss_20]->data)->iscom != 0) {
        lbl_1_bss_154 = 0;
        return;
    }
    if (response->status != 0 || response->count == 0) {
        lbl_1_bss_154 = 0;
        return;
    }
    if (response->score < 3000) {
        lbl_1_bss_154 = 0;
        return;
    }
    switch (response->result[0]) {
        case 0:
            lbl_1_bss_154 = 0x100;
            break;
    }
}

HU3DPARMANPARAM lbl_1_data_2D0 __attribute__((aligned(8))) = { 15, { 0, 0 }, 1.5f, 0.0f, 10.0f, { 0.0f, -0.05f, 0.0f }, 10.0f, 1.0f, 50.0f, 1.05f, 1,
    { { 0x40, 0x40, 0x80, 0x10 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0x40, 0x40, 0x40, 0xFF }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } } };
HU3DPARMANPARAM lbl_1_data_320 = { 180, { 0, 0 }, 12.5f, 10.0f, 36.0f, { 0.0f, -0.75f, 0.0f }, 50.0f, 0.9f, 30.0f, 0.99f, 4,
    { { 0xFF, 0x10, 0x00, 0xFF }, { 0xFF, 0x20, 0x00, 0xFF }, { 0xFF, 0x40, 0x00, 0xFF }, { 0xFF, 0x80, 0x00, 0xFF } },
    { { 0xFF, 0x10, 0x00, 0x00 }, { 0xFF, 0x20, 0x00, 0x00 }, { 0xFF, 0x40, 0x00, 0x00 }, { 0xFF, 0x80, 0x00, 0x00 } } };
Vec lbl_1_data_370[30] = {
    { 940.0f, 70.0f, -500.0f }, { 1070.0f, 140.0f, -500.0f }, { 1200.0f, 210.0f, -500.0f },
    { 940.0f, 70.0f, -2400.0f }, { 1070.0f, 140.0f, -2400.0f }, { 1200.0f, 210.0f, -2400.0f },
    { 940.0f, 70.0f, -10000.0f }, { 1070.0f, 140.0f, -10000.0f }, { 1200.0f, 210.0f, -10000.0f },
    { -900.0f, 70.0f, -18360.0f }, { -1030.0f, 140.0f, -18360.0f }, { -1160.0f, 210.0f, -18360.0f },
    { 900.0f, 70.0f, -18360.0f }, { 1030.0f, 140.0f, -18360.0f }, { 1160.0f, 210.0f, -18360.0f },
    { -1080.0f, 70.0f, -20700.0f }, { -1210.0f, 140.0f, -20700.0f }, { -1340.0f, 210.0f, -20700.0f },
    { 1080.0f, 70.0f, -20700.0f }, { 1210.0f, 140.0f, -20700.0f }, { 1340.0f, 210.0f, -20700.0f },
    { -740.0f, 70.0f, -22135.0f }, { -740.0f, 140.0f, -22265.0f }, { -740.0f, 210.0f, -22395.0f },
    { 0.0f, 70.0f, -22220.0f }, { 0.0f, 140.0f, -22350.0f }, { 0.0f, 210.0f, -22480.0f },
    { 740.0f, 70.0f, -22135.0f }, { 740.0f, 140.0f, -22265.0f }, { 740.0f, 210.0f, -22395.0f },
};
Vec lbl_1_data_4D8[30] = {
    { 0.0f, 0.0f, 500.0f }, { 0.0f, 0.0f, 500.0f }, { 0.0f, 0.0f, 500.0f },
    { 0.0f, 0.0f, 1000.0f }, { 0.0f, 0.0f, 1000.0f }, { 0.0f, 0.0f, 1000.0f },
    { 0.0f, 0.0f, 1000.0f }, { 0.0f, 0.0f, 1000.0f }, { 0.0f, 0.0f, 1000.0f },
    { 0.0f, 0.0f, 1020.0f }, { 0.0f, 0.0f, 1020.0f }, { 0.0f, 0.0f, 1020.0f },
    { 0.0f, 0.0f, 1020.0f }, { 0.0f, 0.0f, 1020.0f }, { 0.0f, 0.0f, 1020.0f },
    { 0.0f, 0.0f, 1000.0f }, { 0.0f, 0.0f, 1000.0f }, { 0.0f, 0.0f, 1000.0f },
    { 0.0f, 0.0f, 1000.0f }, { 0.0f, 0.0f, 1000.0f }, { 0.0f, 0.0f, 1000.0f },
    { 290.0f, 0.0f, 75.0f }, { 290.0f, 0.0f, 75.0f }, { 290.0f, 0.0f, 75.0f },
    { 350.0f, 0.0f, 0.0f }, { 350.0f, 0.0f, 0.0f }, { 350.0f, 0.0f, 0.0f },
    { 290.0f, 0.0f, 75.0f }, { 290.0f, 0.0f, 75.0f }, { 290.0f, 0.0f, 75.0f },
};
Vec lbl_1_data_640[19] = {
    { 0.0f, 0.5f, -2000.0f }, { 0.0f, 0.5f, -3500.0f }, { 0.0f, 0.5f, -4000.0f },
    { 0.0f, 0.5f, -5000.0f }, { 0.0f, 0.5f, -5000.0f }, { 0.0f, 0.5f, -6000.0f },
    { 0.0f, 0.5f, -7000.0f }, { 0.0f, 0.5f, -8000.0f }, { 0.0f, 0.5f, -9000.0f },
    { 0.0f, 0.5f, -9000.0f }, { 0.0f, 0.5f, -10000.0f }, { 0.0f, 0.5f, -12000.0f },
    { 0.0f, 0.5f, -14000.0f }, { 0.0f, 0.5f, -15000.0f }, { 0.0f, 0.5f, -15000.0f },
    { 0.0f, 0.5f, -16000.0f }, { 0.0f, 0.5f, -17500.0f }, { 0.0f, 0.5f, -18000.0f },
    { 0.0f, 0.5f, -19500.0f },
};
Vec lbl_1_data_724[9] = {
    { 0.0f, 0.0f, -4500.0f }, { 0.0f, 0.0f, -7500.0f }, { 0.0f, 0.0f, -10500.0f },
    { 0.0f, 0.0f, -13000.0f }, { 0.0f, 0.0f, -13000.0f }, { 0.0f, 0.0f, -14500.0f },
    { 0.0f, 0.0f, -17000.0f }, { 0.0f, 0.0f, -17000.0f }, { 0.0f, 0.0f, -18500.0f },
};
f32 lbl_1_data_790[4] = { -450.0f, -150.0f, 150.0f, 450.0f };

s32 lbl_1_data_7A0 = 300;
s32 lbl_1_data_7A4 = 30;

/* Create the two particle managers (exhaust/dust and trail) for a car; returns the main id. */
s16 fn_1_74EC(void)
{
    s16 id = 0;

    id = Hu3DParManCreate(HuSprAnimRead(HuDataSelHeapReadNum(0x61000C, HU_MEMNUM_OVL, HEAP_DATA)), 300, &lbl_1_data_2D0);
    Hu3DParManAttrSet(id, 0x109);
    Hu3DParticleBlendModeSet(Hu3DParManModelIDGet(id), 1);
    Hu3DParManLayerSet(id, 4);
    Hu3DParManVecSet(id, 0.0f, 6.0f, 6.0f);
    lbl_1_bss_158[id] = Hu3DParManCreate(HuSprAnimRead(HuDataSelHeapReadNum(0x61000E, HU_MEMNUM_OVL, HEAP_DATA)), 50, &lbl_1_data_320);
    Hu3DParManAttrSet(lbl_1_bss_158[id], 0x149);
    Hu3DParticleBlendModeSet(Hu3DParManModelIDGet(lbl_1_bss_158[id]), 1);
    Hu3DParManRotSet(lbl_1_bss_158[id], 0.0f, 0.0f, 0.0f);
    Hu3DParManVecSet(lbl_1_bss_158[id], 0.0f, 1.0f, 1.0f);
    return id;
}

void fn_1_769C(s16 parId)
{
    Hu3DParManAttrReset(parId, 1);
    Hu3DParManAttrReset(lbl_1_bss_158[parId], 1);
}

void fn_1_76F0(s16 parId, f32 x, f32 y, f32 z)
{
    Hu3DParManPosSet(parId, x, y, z);
    Hu3DParManPosSet(lbl_1_bss_158[parId], x, y, z);
}

void fn_1_7778(s16 parId)
{
    Hu3DParManAttrSet(parId, 1);
    Hu3DParManAttrSet(lbl_1_bss_158[parId], 1);
}

/* Create the 120 spark (crowd/firefly) records and scatter them over the 30 regions of data_370/data_4D8. */
void fn_1_77CC(void)
{
    M719SPARKWORK *work;
    M719SPARK *spark;
    u32 i;
    s32 group;
    f32 loZ;
    f32 randZ;
    f32 loX;
    f32 hiZ;
    f32 margin;
    f32 hiX;
    f32 hiX2;
    f32 spanX;
    f32 randX;
    f32 spanZ;
    f32 loX2;
    f32 deadX;
    f32 deadZ;

    lbl_1_bss_1D8 = omAddObjEx(lbl_1_bss_140, 103, 0, 0, -1, fn_1_8D10);
    lbl_1_bss_1D8->data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    ((M719SPARKWORK *)lbl_1_bss_1D8->data)->sparks = HuMemDirectMallocNum(HEAP_SYSTEM, 120 * sizeof(M719SPARK), HU_MEMNUM_OVL);
    for (i = 0; i < 120; i++) {
        spark = &((M719SPARKWORK *)lbl_1_bss_1D8->data)->sparks[i];
        work = lbl_1_bss_1D8->data;
        spark->no = i;
        group = (spark->no - spark->no % 4) / 4;
        margin = 40.0f;
        spark->pos = lbl_1_data_370[group];
        if (0.0 != lbl_1_data_4D8[group].x) {
            loX = lbl_1_data_370[group].x - lbl_1_data_4D8[group].x;
            hiX = lbl_1_data_370[group].x + lbl_1_data_4D8[group].x;
            randX = 0.5 * frandf();
            spanX = (hiX - loX) / 4.0f;
            loX += margin + spanX * (spark->no % 4);
            hiX = loX + spanX - margin;
            spark->pos.x = randX * loX + (1.0f - randX) * hiX;
            deadX = fabs((spark->pos.x - work->sparks[spark->no - 1].pos.x));
        }
        if (0.0 != lbl_1_data_4D8[group].z) {
            loZ = lbl_1_data_370[group].z - lbl_1_data_4D8[group].z;
            hiZ = lbl_1_data_370[group].z + lbl_1_data_4D8[group].z;
            if (0.0 == lbl_1_data_4D8[group].x) {
                randZ = 0.75 * frandf();
                spanZ = (hiZ - loZ) / 4.0f;
                loZ += margin + spanZ * (spark->no % 4);
                hiZ = loZ + spanZ - margin;
                spark->pos.z = randZ * loZ + (1.0f - randZ) * hiZ;
                deadZ = fabs((spark->pos.z - work->sparks[spark->no - 1].pos.z));
            } else {
                loX2 = lbl_1_data_370[group].x - lbl_1_data_4D8[group].x;
                hiX2 = lbl_1_data_370[group].x + lbl_1_data_4D8[group].x;
                randZ = (hiX2 - spark->pos.x) / (hiX2 - loX2);
                if (hiX2 >= 0.0f) {
                    spark->pos.z = randZ * loZ + (1.0f - randZ) * hiZ;
                } else {
                    spark->pos.z = randZ * hiZ + (1.0f - randZ) * loZ;
                }
            }
        }
    }
}

/* Show each spark only while its projected screen position is on (or near) the screen. */
void fn_1_7D9C(void)
{
    M719SPARKWORK *work = lbl_1_bss_1D8->data;
    M719SPARK *spark;
    Vec screen;
    f32 margin = 30.0f;
    u32 i;

    while (1) {
        HuPrcVSleep();
        for (i = 0; i < 120; i++) {
            spark = &work->sparks[i];
            Hu3D3Dto2D(&spark->pos, 1, &screen);
            if (!(-margin <= screen.x && screen.x <= 576.0f + margin && -margin <= screen.y
                    && screen.y <= 480.0f + margin)) {
                Hu3DModelAttrSet(spark->model, 1);
            } else {
                Hu3DModelAttrReset(spark->model, 1);
            }
        }
        if (MgSeqModeGet() == 7) {
            HuPrcEnd();
        }
    }
}

/* Turn a spark model to face the given point (billboard about Y). */
void fn_1_7EA4(M719SPARK *spark, Vec target)
{
    Vec dir;
    Vec up = { 0.0f, 0.0f, 1.0f };
    Vec tmp;
    f32 angle;

    PSVECSubtract(&target, &spark->pos, &dir);
    PSVECSubtract(&dir, &up, &tmp);
    PSVECNormalize(&dir, &dir);
    angle = acos(PSVECDotProduct(&dir, &up));
    if (tmp.x > 0.0f) {
        angle = -1.0 * angle;
    }
    Hu3DModelRotSet(spark->model, 0.0f, -(180.0 * (angle / 3.141592653589793)), 0.0f);
}

/* Create the model for one spark. All sparks after the first link to the first model. */
void fn_1_7FB4(M719SPARK *spark)
{
    s32 motIds[1] = { 0x610010 };
    s32 i;

    spark->mot = HuMemDirectMallocNum(HEAP_SYSTEM, 2, HU_MEMNUM_OVL);
    if (spark->no == 0) {
        spark->model = Hu3DModelCreate(HuDataSelHeapReadNum(0x61000F, HU_MEMNUM_OVL, HEAP_DATA));
        for (i = 0; i < 1; i++) {
            spark->mot[i] = Hu3DJointMotion(spark->model, HuDataSelHeapReadNum(motIds[i], HU_MEMNUM_OVL, HEAP_DATA));
        }
    } else {
        M719SPARK *first = ((M719SPARKWORK *)lbl_1_bss_1D8->data)->sparks;

        spark->model = Hu3DModelLink(first->model);
        for (i = 0; i < 1; i++) {
            spark->mot[i] = first->mot[i];
        }
    }
    Hu3DModelPosSetV(spark->model, &spark->pos);
    Hu3DModelLayerSet(spark->model, 0);
    Hu3DModelShadowSet(spark->model);
    Hu3DMotionSet(spark->model, spark->mot[0]);
    Hu3DModelAttrSet(spark->model, 0x40000002);
    Hu3DModelAttrSet(spark->model, 0x4000);
    spark->timer = 0;
    spark->timerMax = frandmod(60) + 60;
}

/* Per-spark update: animate and face the player, and in the winner phase scatter the sparks as an audience. */
void fn_1_8134(M719SPARK *spark)
{
    M719INTRO *intro = lbl_1_bss_13C->data;
    M719PLAYER *player = lbl_1_bss_128[lbl_1_bss_20]->data;
    s16 mdl;
    s32 group;
    f32 xOfs1;
    f32 xOfs0;
    f32 xOfs2;
    f32 xOfs3;
    f32 spanLoZ;
    f32 spanHiZ;
    f32 spanLoX;
    f32 spanHiX;
    f32 ratio;
    f32 maxTime;

    lbl_1_bss_1C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    if (lbl_1_bss_1C <= 6 || (lbl_1_bss_1C == 7 && lbl_1_bss_0 < 60)) {
        if (spark->timer >= spark->timerMax) {
            spark->timer = 0;
            if (intro->state == 5 || (intro->state == 6 && player->score >= 200.0)
                || (intro->state == 7 && player->score >= 200.0) || (intro->state == 8 && player->score >= 200.0)) {
                spark->timerMax = Hu3DMotionMaxTimeGet(spark->model);
            } else if (intro->state == 0 || intro->state == 2 || intro->state == 3) {
                spark->timerMax = frandmod(60) + 60;
            }
            mdl = spark->model;
            maxTime = Hu3DMotionMaxTimeGet(mdl);
            if (Hu3DData[mdl].motWork.speed + Hu3DMotionTimeGet(mdl) >= maxTime) {
                Hu3DMotionTimeSet(spark->model, 0.0f);
            }
            Hu3DModelAttrReset(spark->model, 0x40000003);
        } else {
            spark->timer++;
            if (intro->state == 5 || (intro->state == 6 && player->score >= 200.0)
                || (intro->state == 7 && player->score >= 200.0) || (intro->state == 8 && player->score >= 200.0)) {
                spark->timer = spark->timerMax;
            }
        }
        fn_1_7EA4(spark, player->pos);
    } else if (lbl_1_bss_1C == 7 && lbl_1_bss_0 >= 60) {
        if (lbl_1_bss_0 == 60) {
            Hu3DModelAttrReset(spark->model, 1);
            if (spark->no > 35) {
                Hu3DModelAttrSet(spark->model, 1);
            } else {
                switch (spark->no % 3) {
                    case 0:
                        if (spark->no < 9) {
                            group = 21;
                        } else if (spark->no < 27) {
                            group = 24;
                        } else {
                            group = 27;
                        }
                        break;
                    case 1:
                        if (spark->no < 9) {
                            group = 22;
                        } else if (spark->no < 27) {
                            group = 25;
                        } else {
                            group = 28;
                        }
                        break;
                    case 2:
                        if (spark->no < 9) {
                            group = 23;
                        } else if (spark->no < 27) {
                            group = 26;
                        } else {
                            group = 29;
                        }
                        break;
                }
                spark->pos = lbl_1_data_370[group];
                switch (group) {
                    case 21:
                    case 22:
                    case 23:
                        xOfs2 = -25.0f;
                        if (spark->no < 3) {
                            spark->pos.x = lbl_1_data_370[group].x;
                        } else if (spark->no < 6) {
                            spark->pos.x = lbl_1_data_370[group].x + lbl_1_data_4D8[group].x / 2.0;
                        } else {
                            spark->pos.x = lbl_1_data_370[group].x + lbl_1_data_4D8[group].x;
                        }
                        spark->pos.x += xOfs2;
                        switch (group) {
                            case 23:
                                spark->pos.x += 30.0;
                                break;
                            case 22:
                                spark->pos.x += 15.0;
                                break;
                        }
                        break;
                    case 24:
                    case 25:
                    case 26:
                        xOfs1 = -25.0f;
                        xOfs0 = 25.0f;
                        if (spark->no < 12) {
                            spark->pos.x = xOfs0 + (lbl_1_data_370[group].x - lbl_1_data_4D8[group].x);
                        } else if (spark->no < 15) {
                            spark->pos.x = xOfs1 + (lbl_1_data_370[group].x - lbl_1_data_4D8[group].x / 2.0);
                        } else if (spark->no < 18) {
                            spark->pos.x = xOfs0 + (lbl_1_data_370[group].x - lbl_1_data_4D8[group].x / 4.0);
                        } else if (spark->no < 21) {
                            spark->pos.x = xOfs1 + (lbl_1_data_370[group].x + lbl_1_data_4D8[group].x / 4.0);
                        } else if (spark->no < 24) {
                            spark->pos.x = xOfs0 + (lbl_1_data_370[group].x + lbl_1_data_4D8[group].x / 2.0);
                        } else {
                            spark->pos.x = xOfs1 + (lbl_1_data_370[group].x + lbl_1_data_4D8[group].x);
                        }
                        break;
                    case 27:
                    case 28:
                    case 29:
                        xOfs3 = 25.0f;
                        if (spark->no < 30) {
                            spark->pos.x = lbl_1_data_370[group].x - lbl_1_data_4D8[group].x;
                        } else if (spark->no < 33) {
                            spark->pos.x = lbl_1_data_370[group].x - lbl_1_data_4D8[group].x / 2.0;
                        } else {
                            spark->pos.x = lbl_1_data_370[group].x;
                        }
                        spark->pos.x += xOfs3;
                        switch (group) {
                            case 29:
                                spark->pos.x -= 30.0;
                                break;
                            case 28:
                                spark->pos.x -= 15.0;
                                break;
                        }
                    break;
                }
                spanLoZ = lbl_1_data_370[group].z - lbl_1_data_4D8[group].z;
                spanHiZ = lbl_1_data_370[group].z + lbl_1_data_4D8[group].z;
                spanLoX = lbl_1_data_370[group].x - lbl_1_data_4D8[group].x;
                spanHiX = lbl_1_data_370[group].x + lbl_1_data_4D8[group].x;
                ratio = (spanHiX - spark->pos.x) / (spanHiX - spanLoX);
                if (spanHiX >= 0.0f) {
                    spark->pos.z = ratio * spanLoZ + (1.0f - ratio) * spanHiZ;
                } else {
                    spark->pos.z = ratio * spanHiZ + (1.0f - ratio) * spanLoZ;
                }
                Hu3DModelPosSetV(spark->model, &spark->pos);
                Hu3DModelRotSet(spark->model, 0.0f, 0.0f, 0.0f);
                Hu3DMotionTimeSet(spark->model, 0.0f);
                Hu3DModelAttrSet(spark->model, 0x40000002);
                spark->timer = 0;
                spark->timerMax = spark->no;
            }
        }
    } else if (lbl_1_bss_1C == 8) {
        if (lbl_1_bss_0 == spark->timerMax) {
            Hu3DModelAttrReset(spark->model, 0x40000002);
            Hu3DModelAttrSet(spark->model, 0x40000001);
        }
    }
}

/* Create all sparks, then switch to the per-frame update. */
void fn_1_8D10(OMOBJ *obj)
{
    M719SPARKWORK *work = obj->data;
    M719SPARK *spark;
    u32 i;

    for (i = 0; i < 120; i++) {
        spark = &work->sparks[i];
        fn_1_7FB4(spark);
    }
    obj->objFunc = fn_1_8EB8;
}

void fn_1_8EB8(OMOBJ *obj)
{
    M719SPARKWORK *work = obj->data;
    u32 i;

    for (i = 0; i < 120; i++) {
        fn_1_8134(&work->sparks[i]);
    }
}

void fn_1_8F18(Vec v)
{
    lbl_1_bss_200.x = v.x;
    lbl_1_bss_200.y = v.y;
    lbl_1_bss_200.z = v.z;
}

void fn_1_8F4C(Vec v)
{
    lbl_1_bss_1F4.x = v.x;
    lbl_1_bss_1F4.y = v.y;
    lbl_1_bss_1F4.z = v.z;
}

void fn_1_8F80(Vec v)
{
    lbl_1_bss_1E8.x = v.x;
    lbl_1_bss_1E8.y = v.y;
    lbl_1_bss_1E8.z = v.z;
}

void fn_1_8FB4(void)
{
    Hu3DShadowPosSet(&lbl_1_bss_200, &lbl_1_bss_1F4, &lbl_1_bss_1E8);
}

/* Place the shadow camera above pos and aim it straight down in front of it. */
void fn_1_8FEC(Vec pos)
{
    lbl_1_bss_200.x = pos.x;
    lbl_1_bss_200.y = pos.y;
    lbl_1_bss_200.z = pos.z;
    lbl_1_bss_1E8.x = pos.x;
    lbl_1_bss_1E8.y = -100.0f;
    lbl_1_bss_1E8.z = pos.z - 150.0;
    Hu3DShadowPosSet(&lbl_1_bss_200, &lbl_1_bss_1F4, &lbl_1_bss_1E8);
}

void fn_1_90AC(void)
{
    M719STAGE *stage = lbl_1_bss_20C->data;

    Hu3DMotionTimeSet(stage->unk14, 0.0f);
    Hu3DModelAttrSet(stage->unk14, 0x40000002);
}

/* Slide the track marker object out. */
void fn_1_9104(void)
{
    M719STAGE *stage = lbl_1_bss_20C->data;

    while (1) {
        HuPrcVSleep();
        stage->unk28 *= 1.0 - sin(1.5707963267948966 * ((f32)lbl_1_bss_1E0 / (f32)lbl_1_data_7A0));
        lbl_1_bss_1E0++;
        if (lbl_1_bss_1E0 == lbl_1_data_7A0) {
            lbl_1_bss_1E0 = 0;
            HuPrcEnd();
        }
    }
}

/* Slide the track marker object in. */
void fn_1_9214(void)
{
    M719STAGE *stage = lbl_1_bss_20C->data;

    while (1) {
        HuPrcVSleep();
        stage->unk28 = 150.0 * (1.0 - cos(1.5707963267948966 * ((f32)lbl_1_bss_1E4 / (f32)lbl_1_data_7A4)));
        lbl_1_bss_1E4++;
        if (lbl_1_bss_1E4 == lbl_1_data_7A4) {
            lbl_1_bss_1E4 = 0;
            HuPrcEnd();
        }
    }
}

void fn_1_932C(s32 on)
{
    M719STAGE *stage = lbl_1_bss_20C->data;

    if (on) {
        if (Hu3DModelAttrGet(stage->unk12) & 1) {
            Hu3DModelAttrReset(stage->unk12, 1);
            Hu3DModelAttrReset(stage->unk14, 1);
            stage->unk28 = 150.0f;
            fn_1_9538(2400.0f, 430.0 + stage->unk28);
            HuPrcChildCreate(fn_1_9104, 15, 0x4000, 0, lbl_1_bss_140);
        }
    } else {
        if (!(Hu3DModelAttrGet(stage->unk12) & 1)) {
            stage->unk28 = 0.0f;
            HuPrcChildCreate(fn_1_9214, 15, 0x4000, 0, lbl_1_bss_140);
        }
    }
}

void fn_1_9444(s32 on)
{
    M719STAGE *stage = lbl_1_bss_20C->data;

    if (on) {
        if (Hu3DModelAttrGet(stage->unk12) & 1) {
            Hu3DModelAttrReset(stage->unk12, 1);
            Hu3DModelAttrReset(stage->unk14, 1);
            stage->unk28 = 0.0f;
        }
    } else {
        if (!(Hu3DModelAttrGet(stage->unk12) & 1)) {
            Hu3DModelAttrSet(stage->unk12, 1);
            Hu3DModelAttrSet(stage->unk14, 1);
        }
    }
}

void fn_1_94F4(void)
{
    M719STAGE *stage = lbl_1_bss_20C->data;

    Hu3DModelAttrReset(stage->unk14, 0x40000002);
}

/* Billboard the stage marker models in front of the camera at the given forward/right offsets. */
void fn_1_9538(f32 forward, f32 right)
{
    M719STAGE *stage = lbl_1_bss_20C->data;
    Vec pos;
    Vec target;
    Vec up;
    Vec p;
    Vec dir = { 0.0f, 0.0f, -1.0f };
    Vec side;

    if ((Hu3DModelAttrGet(stage->unk12) & 1) == 0) {
        omOutView(lbl_1_bss_20C);
        Hu3DCameraPosGet(1, &pos, &up, &target);
        PSVECSubtract(&target, &pos, &dir);
        PSVECCrossProduct(&dir, &up, &side);
        PSVECNormalize(&dir, &dir);
        PSVECNormalize(&side, &side);
        PSVECScale(&dir, &dir, forward);
        PSVECScale(&side, &side, right);
        p = pos;
        PSVECAdd(&p, &dir, &p);
        PSVECAdd(&p, &side, &p);
        Hu3DModelPosSetV(stage->unk12, &p);
        Hu3DModelRotSet(stage->unk12, CRot.x, CRot.y, CRot.z);
        Hu3DModelPosGet(stage->unk12, &pos);
        Hu3DModelPosSet(stage->unk14, pos.x, pos.y, pos.z);
        Hu3DModelRotSet(stage->unk14, CRot.x, CRot.y, CRot.z);
    }
}

/* Randomise the lane of each of the 19 low obstacles; obstacles at the same z form a pair on different lanes. */
void fn_1_96E0(M719STAGE *stage)
{
    s32 laneB = -1;
    s32 prevB = -1;
    s32 paired = 0;
    s32 i;
    s32 prev;
    s32 lane;

    i = 0;
    prev = frandmod(4);
    for (; i < 19; i++) {
        if (i < 18 && lbl_1_data_640[i].z == lbl_1_data_640[i + 1].z) {
            switch (prev) {
                case 0:
                    if ((u32)frandmod(2) == 0) {
                        lane = 1;
                        laneB = 2;
                    } else {
                        lane = 2;
                        laneB = 3;
                    }
                    break;
                case 1:
                    lane = 2;
                    laneB = 3;
                    break;
                case 2:
                    lane = 0;
                    laneB = 1;
                    break;
                case 3:
                    if ((u32)frandmod(2) == 0) {
                        lane = 0;
                        laneB = 1;
                    } else {
                        lane = 1;
                        laneB = 2;
                    }
                    break;
            }
            lbl_1_data_640[i].x = lbl_1_data_790[lane];
            prev = lane;
            lbl_1_bss_234[i] = 0;
            lbl_1_data_640[i + 1].x = lbl_1_data_790[laneB];
            prevB = laneB;
            lbl_1_bss_234[i + 1] = 0;
            i++;
            paired = 1;
        } else {
            if (paired) {
                do {
                    lane = frandmod(4);
                } while (lane == prev || lane == prevB);
            } else {
                do {
                    lane = frandmod(4);
                } while (prev == lane);
            }
            lbl_1_data_640[i].x = lbl_1_data_790[lane];
            prev = lane;
            lbl_1_bss_234[i] = 0;
            paired = 0;
        }
    }
    for (i = 0; i < 19; i++) {
        Hu3DModelPosSetV(stage->unk4[i], &lbl_1_data_640[i]);
        Hu3DModelAttrReset(stage->unk4[i], 1);
        Hu3DModelAttrSet(stage->unk4[i], 0x40000001);
        Hu3DModelTPLvlSet(stage->unk4[i], 1.0f);
        Hu3DModelLayerSet(stage->unk4[i], 1);
        Hu3DModelPosSetV(stage->unk8[i], &lbl_1_data_640[i]);
        Hu3DModelAttrSet(stage->unk8[i], 0x40000002);
        Hu3DMotionTimeSet(stage->unk8[i], 0.0f);
        Hu3DModelLayerSet(stage->unk8[i], 2);
    }
}

/* Randomise the lane of each of the 9 high obstacles; pairs alternate between two lane patterns. */
void fn_1_9A1C(M719STAGE *stage)
{
    s32 laneB = -1;
    s32 prevB = -1;
    s32 paired = 0;
    s32 i;
    s32 prev;
    s32 lane;
    s32 pattern;

    pattern = ((u32)frandmod(2) == 0) ? 1 : 0;
    i = 0;
    prev = frandmod(4);
    for (; i < 9; i++) {
        if (i < 8 && lbl_1_data_724[i].z == lbl_1_data_724[i + 1].z) {
            if (pattern != 0) {
                switch (prev) {
                    case 0:
                        if ((u32)frandmod(2) == 0) {
                            lane = 1;
                            laneB = 2;
                        } else {
                            lane = 2;
                            laneB = 3;
                        }
                        break;
                    case 1:
                        lane = 2;
                        laneB = 3;
                        break;
                    case 2:
                        lane = 0;
                        laneB = 1;
                        break;
                    case 3:
                        if ((u32)frandmod(2) == 0) {
                            lane = 0;
                            laneB = 1;
                        } else {
                            lane = 1;
                            laneB = 2;
                        }
                        break;
                }
                lbl_1_data_724[i].x = lbl_1_data_790[lane];
                prev = lane;
                lbl_1_bss_210[i] = 0;
                lbl_1_data_724[i + 1].x = lbl_1_data_790[laneB];
                prevB = laneB;
                lbl_1_bss_210[i + 1] = 0;
                i++;
                paired = 1;
            } else {
                switch (prev) {
                    case 0:
                        lane = 1;
                        laneB = 3;
                        break;
                    case 1:
                        lane = 0;
                        if ((u32)frandmod(2) == 0) {
                            laneB = 2;
                        } else {
                            laneB = 3;
                        }
                        break;
                    case 2:
                        laneB = 3;
                        if ((u32)frandmod(2) == 0) {
                            lane = 0;
                        } else {
                            lane = 1;
                        }
                        break;
                    case 3:
                        lane = 0;
                        laneB = 2;
                        break;
                }
                lbl_1_data_724[i].x = lbl_1_data_790[lane];
                prev = lane;
                lbl_1_bss_210[i] = 0;
                lbl_1_data_724[i + 1].x = lbl_1_data_790[laneB];
                prevB = laneB;
                lbl_1_bss_210[i + 1] = 0;
                i++;
                paired = 1;
            }
            pattern = (pattern == 1) ? 0 : 1;
        } else {
            if (paired) {
                do {
                    lane = frandmod(4);
                } while (lane == prev || lane == prevB);
            } else {
                do {
                    lane = frandmod(4);
                } while (prev == lane);
            }
            lbl_1_data_724[i].x = lbl_1_data_790[lane];
            prev = lane;
            lbl_1_bss_210[i] = 0;
            paired = 0;
        }
    }
    for (i = 0; i < 9; i++) {
        Hu3DModelPosSetV(stage->unkC[i], &lbl_1_data_724[i]);
        Hu3DModelAttrReset(stage->unkC[i], 1);
    }
}

/* Scale the vertex colours of the meter model: each channel is the backed-up original times the factor. */
void fn_1_9E08(f32 r, f32 g, f32 b, f32 a)
{
    M719STAGE *stage = lbl_1_bss_20C->data;
    HSF_BUFFER *color;
    s32 i;

    color = Hu3DModelObjPtrGet(stage->unk12, "m719_08-meter2")->mesh.color;
    for (i = 0; i < color->count; i++) {
        ((u8 *)color->data)[i * 4] = r * stage->colors[i * 4];
        ((u8 *)color->data)[i * 4 + 1] = g * stage->colors[i * 4 + 1];
        ((u8 *)color->data)[i * 4 + 2] = b * stage->colors[i * 4 + 2];
        ((u8 *)color->data)[i * 4 + 3] = a * stage->colors[i * 4 + 3];
    }
}

/* Stage creation: course, obstacle models, meter model and the shadow camera. */
void fn_1_9FD0(OMOBJ *obj)
{
    M719STAGE *stage = obj->data;
    HSF_BUFFER *color;
    s32 i;
    s32 j;

    stage->unk0 = Hu3DModelCreate(HuDataSelHeapReadNum(0x610006, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(stage->unk0, 0);
    Hu3DModelShadowMapSet(stage->unk0);
    stage->unk10 = Hu3DModelCreate(HuDataSelHeapReadNum(0x61000A, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(stage->unk10, 1);
    Hu3DModelAttrSet(stage->unk10, 0x40000002);
    stage->model2 = Hu3DModelCreate(HuDataSelHeapReadNum(0x610009, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrReset(stage->model2, 0x40000001);
    Hu3DModelAttrSet(stage->model2, 0x40000002);
    stage->unk4 = HuMemDirectMallocNum(HEAP_SYSTEM, 38, HU_MEMNUM_OVL);
    stage->unk8 = HuMemDirectMallocNum(HEAP_SYSTEM, 38, HU_MEMNUM_OVL);
    for (i = 0; i < 19; i++) {
        if (i == 0) {
            stage->unk4[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x610004, HU_MEMNUM_OVL, HEAP_DATA));
            stage->unk8[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x61000B, HU_MEMNUM_OVL, HEAP_DATA));
        } else {
            stage->unk4[i] = Hu3DModelLink(stage->unk4[0]);
            stage->unk8[i] = Hu3DModelLink(stage->unk8[0]);
        }
        Hu3DModelAttrSet(stage->unk4[i], 0x4000);
        Hu3DModelAttrSet(stage->unk8[i], 0x4000);
    }
    fn_1_96E0(stage);
    stage->unkC = HuMemDirectMallocNum(HEAP_SYSTEM, 18, HU_MEMNUM_OVL);
    for (i = 0; i < 9; i++) {
        if (i == 0) {
            stage->unkC[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x610005, HU_MEMNUM_OVL, HEAP_DATA));
        } else {
            stage->unkC[i] = Hu3DModelLink(stage->unkC[0]);
        }
        Hu3DModelAttrSet(stage->unkC[i], 0x4000);
    }
    fn_1_9A1C(stage);
    stage->unk14 = Hu3DModelCreate(HuDataSelHeapReadNum(0x610008, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(stage->unk14, 0x40000002);
    Hu3DModelAttrSet(stage->unk14, 1);
    stage->unk12 = Hu3DModelCreate(HuDataSelHeapReadNum(0x610007, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(stage->unk12, 0x40000002);
    Hu3DModelAttrSet(stage->unk12, 1);
    color = Hu3DModelObjPtrGet(stage->unk12, "m719_08-meter2")->mesh.color;
    stage->colorNum = color->count;
    stage->colors = HuMemDirectMallocNum(HEAP_SYSTEM, color->count * 4, HU_MEMNUM_OVL);
    for (j = 0; j < color->count; j++) {
        stage->colors[j * 4] = ((u8 *)color->data)[j * 4];
        stage->colors[j * 4 + 1] = ((u8 *)color->data)[j * 4 + 1];
        stage->colors[j * 4 + 2] = ((u8 *)color->data)[j * 4 + 2];
        stage->colors[j * 4 + 3] = ((u8 *)color->data)[j * 4 + 3];
    }
    Hu3DModelLayerSet(stage->unk14, 2);
    Hu3DModelLayerSet(stage->unk12, 1);
    stage->unk16 = 0;
    stage->unk18 = 20;
    stage->unk28 = 150.0f;
    stage->unk24 = 0.0f;
    {
        Vec pos;
        Vec up;
        Vec target;

        pos.x = 0.0f;
        pos.y = 10000.0f;
        pos.z = 0.0f;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        target.x = 0.0f;
        target.y = 0.0f;
        target.z = -800.0f;
        Hu3DShadowCreate(17.0f, 5000.0f, 13000.0f);
        Hu3DShadowPosSet(&pos, &up, &target);
        lbl_1_bss_200 = pos;
        lbl_1_bss_1F4 = up;
        lbl_1_bss_1E8 = target;
    }
    obj->objFunc = fn_1_A4C8;
}

/* Stage per-frame update: scroll the camera/shadow with the player, sink hit obstacles, update the meter. */
void fn_1_A4C8(OMOBJ *obj)
{
    M719STAGE *stage = obj->data;
    M719PLAYER *player = lbl_1_bss_128[lbl_1_bss_20]->data;
    f32 camZ;
    f32 camZ2;
    f32 right;
    s32 i;
    M719STAGE *stage2;
    Vec v;

    camZ = Center.z + CZoom * (cos(0.017453292f * CRot.y) * cos(0.017453292f * CRot.x));
    stage->unk20 = player->pos.z - camZ;
    lbl_1_bss_1C = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    if (player->state == 3) {
        camZ2 = Center.z + CZoom * (cos(0.017453292f * CRot.y) * cos(0.017453292f * CRot.x));
        stage->unk1C = player->pos.z - camZ2;
        stage->unk24 = 0.0f;
    } else if (player->state == 5) {
        stage->unk16 = 0;
        stage->unk18 = 20;
    } else if (player->state == 4) {
        if (player->unk78 == 2) {
            if (stage->unk16 >= stage->unk18) {
                stage->unk24 = player->unk64 * (stage->unk20 / stage->unk1C);
            } else {
                stage->unk24 = 6.0f;
                stage->unk16++;
            }
        } else {
            stage->unk24 = player->unk64;
        }
        Center.z -= 1.6666667f * stage->unk24;
    }
    lbl_1_bss_1E8.z -= 1.6666667f * stage->unk24;
    lbl_1_bss_200.z -= 1.6666667f * stage->unk24;
    Hu3DShadowPosSet(&lbl_1_bss_200, &lbl_1_bss_1F4, &lbl_1_bss_1E8);
    right = 430.0 + stage->unk28;
    fn_1_9538(2400.0f, right);
    Hu3DMotionTimeSet(stage->unk12, Hu3DMotionMaxTimeGet(stage->unk12) - player->unk70);
    for (i = 0; i < 19; i++) {
        if (lbl_1_bss_234[i] != 0) {
            Hu3DModelAttrReset(stage->unk8[i], 0x40000002);
            Hu3DModelPosGet(stage->unk4[i], &v);
            Hu3DModelPosSet(stage->unk4[i], v.x, v.y - Hu3DMotionTimeGet(stage->unk8[i]) / 30.0f, v.z);
            Hu3DModelTPLvlSet(stage->unk4[i], 1.0 - Hu3DMotionTimeGet(stage->unk8[i]) / 30.0f);
        }
    }
    if (lbl_1_bss_1C == 7 && lbl_1_bss_0 == 60) {
        obj->objFunc = NULL;
    }
}

void fn_1_AA78(void) { }

void fn_1_AA7C(void)
{
    lbl_1_bss_20C = omAddObjEx(lbl_1_bss_140, 102, 0, 0, -1, fn_1_9FD0);
    lbl_1_bss_20C->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M719STAGE), HU_MEMNUM_OVL);
}

/* Build the COM lookup table: for each of the 39 marker rows, mark the lanes holding a low (1) or high (-1) obstacle. */
void fn_1_AAEC(void)
{
    s32 i;
    s32 j;
    s32 k;
    f32 markZ;

    for (i = 0; i < 39; i++) {
        markZ = 100.0f * (-(i + 1) * 5);
        lbl_1_bss_280[i][0] = lbl_1_bss_280[i][1] = lbl_1_bss_280[i][2] = lbl_1_bss_280[i][3] = 0;
        for (j = 0; j < 19; j++) {
            if (markZ == lbl_1_data_640[j].z) {
                for (k = 0; k < 4; k++) {
                    if (lbl_1_data_790[k] == lbl_1_data_640[j].x) {
                        lbl_1_bss_280[i][k] = 1;
                    }
                }
            }
        }
        for (j = 0; j < 9; j++) {
            if (markZ == lbl_1_data_724[j].z) {
                for (k = 0; k < 4; k++) {
                    if (lbl_1_data_790[k] == lbl_1_data_724[j].x) {
                        lbl_1_bss_280[i][k] = -1;
                    }
                }
            }
        }
    }
}

void fn_1_ACF0(void) { }
