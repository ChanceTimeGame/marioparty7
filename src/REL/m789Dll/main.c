#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/wipe.h"
#include "game/flag.h"

/*
 * m789: Hot Bob-omb style bomb passing minigame. 8 characters (two per controller) stand in a ring, a bomb is
 * passed to the next character with the A/X buttons. When the fuse runs out the holder and both neighbours explode.
 * Round 0 has 8 players, round 1 has 5, round 2 has 2 (or 5 -> 2 left early when both remaining pairs are on one team).
 */

#define M789_MOTATTR_LOOP 0x40000001

/* Per-character work, attached to each of the 8 player objects. */
typedef struct M789Player_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s32 partner; /* other character sharing the pad */
    /* 0x08 */ s32 charNo;
    /* 0x0C */ s32 grp;
    /* 0x10 */ s32 padNo;
    /* 0x14 */ s32 padMask; /* pad bits owned by this character */
    /* 0x18 */ s16 mdl;
    /* 0x1A */ s16 mot[15]; /* indexed like lbl_1_data_2E4 columns */
    /* 0x38 */ s16 curMot;
    /* 0x3C */ Vec pos;
    /* 0x48 */ u8 unk48[0x54 - 0x48];
    /* 0x54 */ Vec rot;
    /* 0x60 */ Vec target; /* walk target */
    /* 0x6C */ Vec aim; /* point to turn towards */
    /* 0x78 */ f32 turnTotal;
    /* 0x7C */ f32 turnStep;
    /* 0x80 */ f32 turnDir;
    /* 0x84 */ Vec vel;
    /* 0x90 */ s32 slot; /* seat in the ring */
    /* 0x94 */ Vec bez0;
    /* 0xA0 */ Vec bez1;
    /* 0xAC */ Vec bez2;
    /* 0xB8 */ Vec bez3;
    /* 0xC4 */ s16 turnCnt;
    /* 0xC6 */ s16 turnMax;
    /* 0xC8 */ s16 frame;
    /* 0xCA */ s16 frameMax;
    /* 0xCC */ s16 light;
    /* 0xCE */ u8 unkCE[0xDC - 0xCE];
    /* 0xDC */ s32 dead; /* eliminated by an explosion */
    /* 0xE0 */ s32 iscom;
    /* 0xE4 */ s32 dif;
    /* 0xE8 */ s16 comTimer;
    /* 0xEA */ s16 comWait;
    /* 0xEC */ s32 state;
    /* 0xF0 */ s32 hasBomb;
    /* 0xF4 */ s32 ready;
    /* 0xF8 */ struct M789Bomb_s *bomb;
    /* 0xFC */ struct M789Player_s *next;
    /* 0x100 */ struct M789Player_s *prev;
    /* 0x104 */ s32 moving;
    /* 0x108 */ s32 turning;
} M789PLAYER; /* size 0x10C */

/* Bomb work (lbl_1_bss_268). */
typedef struct M789Bomb_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 sparkMdl;
    /* 0x04 */ s16 blastMdl;
    /* 0x06 */ s16 mot[2];
    /* 0x0A */ s16 curMot;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec rot;
    /* 0x24 */ Vec to;
    /* 0x30 */ Vec bez0;
    /* 0x3C */ Vec bez1;
    /* 0x48 */ Vec bez2;
    /* 0x54 */ Vec bez3;
    /* 0x60 */ s16 t;
    /* 0x62 */ s16 tMax;
    /* 0x64 */ Vec face;
    /* 0x70 */ Quaternion q0;
    /* 0x80 */ Quaternion q1;
    /* 0x90 */ s16 qt;
    /* 0x92 */ s16 qtMax;
    /* 0x94 */ s32 moving;
    /* 0x98 */ s32 turning;
    /* 0x9C */ s16 blastTimer;
    /* 0x9E */ s16 blastMax;
    /* 0xA0 */ s16 timer;
    /* 0xA2 */ s16 time1;
    /* 0xA4 */ s16 time2;
    /* 0xA6 */ s16 padA6;
    /* 0xA8 */ s32 state;
} M789BOMB; /* size 0xAC */

/* Camera work, one per view (omOutViewMulti). */
typedef struct M789Cam_s {
    /* 0x00 */ s32 bit;
    /* 0x04 */ f32 fov;
    /* 0x08 */ f32 near;
    /* 0x0C */ f32 far;
    /* 0x10 */ f32 aspect;
    /* 0x14 */ f32 vpX;
    /* 0x18 */ f32 vpY;
    /* 0x1C */ f32 vpW;
    /* 0x20 */ f32 vpH;
    /* 0x24 */ f32 vpNear;
    /* 0x28 */ f32 vpFar;
    /* 0x2C */ Vec center;
    /* 0x38 */ Vec rot;
    /* 0x44 */ f32 zoom;
} M789CAM; /* size 0x48 */

typedef struct M789CamWork_s {
    /* 0x00 */ M789CAM *cam;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
} M789CAMWORK;

/* Sound effect slot: positions of the sound sources queued this frame. */
typedef struct M789Sfx_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ f32 x[3];
    /* 0x10 */ f32 z[3];
    /* 0x1C */ s32 handle;
} M789SFX; /* size 0x20 */

/* Confetti particle. */
typedef struct M789Conf_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 landed;
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec vel;
    /* 0x20 */ Vec rot;
    /* 0x2C */ Vec rotVel;
    /* 0x38 */ u8 col[4];
    /* 0x3C */ s32 unk3C;
} M789CONF; /* size 0x40 */

/* Confetti draw state. */
typedef struct M789ConfWork_s {
    /* 0x0 */ s16 mdl;
    /* 0x2 */ s16 hookMdl;
    /* 0x4 */ f32 floorY;
    /* 0x8 */ s32 count;
} M789CONFWORK;

void fn_1_61C(s16 mode, s16 frame);
void fn_1_6BC(s16 mode, s16 frame);
void fn_1_8A8(s16 mode, s16 frame);
void fn_1_8E4(s16 mode, s16 frame);
void fn_1_16AC(s16 mode, s16 frame);
void fn_1_16E8(s16 mode, s16 frame);
void fn_1_20C4(s16 mode, s16 frame);
void fn_1_21EC(s16 mode, s16 frame);
void fn_1_221C(s16 mode, s16 frame);
void fn_1_3164(OMOBJ *obj);
void fn_1_33C8(OMOBJ *obj);
void fn_1_4AF0(OMOBJ *obj);
void fn_1_4D04(OMOBJ *obj);
void fn_1_5950(OMOBJ *obj);
void fn_1_5990(OMOBJ *obj);
void fn_1_174(OMOBJ *obj);
void fn_1_2DB4(OMOBJ *obj);
void fn_1_6314(HU3D_MODEL *model, Mtx mtx);
void fn_1_2AE4(M789PLAYER *p, s32 state);
void fn_1_35A8(void);
void fn_1_52F4(void);
void fn_1_4828(void);
void fn_1_5738(void);
void fn_1_446C(s32 mode);
void fn_1_6584(void);
void fn_1_46CC(s32 mode, s16 camMode, s16 frames);
s16 fn_1_5540(s16 mdl);
s16 fn_1_5624(s16 mdl);
void fn_1_5708(s16 mdl, s16 light);
void fn_1_6708(Vec *center, s32 num);
void fn_1_64A8(void);
void fn_1_66CC(void);
void fn_1_5F0C(M789BOMB *b, s32 state);
void fn_1_5CD4(M789BOMB *b, Vec *target);
void fn_1_4370(M789PLAYER *p, Vec *out);
void fn_1_60AC(M789BOMB *b, Vec *from, Vec *to, s32 frames);
void fn_1_4118(M789PLAYER *p, M789BOMB *bomb);
void fn_1_3F20(M789PLAYER *p);
void fn_1_4220(M789PLAYER *p);
void fn_1_40C8(M789PLAYER *p);
void fn_1_40EC(M789PLAYER *p);
void fn_1_3A30(M789PLAYER *p, Vec *target);
s32 fn_1_3CDC(M789PLAYER *p);
void fn_1_3CEC(M789PLAYER *p, Vec *target);
s32 fn_1_3E84(M789PLAYER *p);
void fn_1_3F14(M789PLAYER *p);
s32 fn_1_3A54(M789PLAYER *p);
void fn_1_3CA4(M789PLAYER *p);
void fn_1_A0(Vec *p0, Vec *p1, Vec *p2, Vec *p3, f32 t, Vec *out);
void fn_1_6308(M789BOMB *b);
s32 fn_1_6220(M789BOMB *b);
s32 fn_1_5E38(M789BOMB *b);
void fn_1_5F00(M789BOMB *b);
void fn_1_5C24(M789BOMB *b, s32 i);
void fn_1_2258(M789PLAYER *p);
extern Vec lbl_1_data_A50;
extern s32 lbl_1_data_A5C[2];
extern f32 lbl_1_data_A64;
extern char lbl_1_data_A68[16];
extern s32 lbl_1_data_2E4[15][15];
extern Vec lbl_1_data_7D4;
extern const Vec lbl_1_rodata_78;

/* Data */
s32 lbl_1_data_0 = -1;
s16 lbl_1_data_4[3][2] = { { 0x168, 0x258 }, { 0xF0, 0x1E0 }, { 0xB4, 0x168 } };
s16 lbl_1_data_10[3][2] = { { 0xB4, 0x168 }, { 0xB4, 0x168 }, { 0xB4, 0x168 } };
Vec lbl_1_data_1C[2] = { { -80.0f, 0.0f, 0.0f }, { 80.0f, 0.0f, 0.0f } };
Vec lbl_1_data_34[6] = { { -400.0f, 60.0f, -630.0f }, { -240.0f, 60.0f, -630.0f }, { -80.0f, 60.0f, -630.0f },
    { 80.0f, 60.0f, -630.0f }, { 240.0f, 60.0f, -630.0f }, { 400.0f, 60.0f, -630.0f } };
Vec lbl_1_data_7C[7] = { { -445.0f, 60.0f, -630.0f }, { -315.0f, 60.0f, -630.0f }, { -180.0f, 60.0f, -630.0f },
    { -40.0f, 60.0f, -630.0f }, { 120.0f, 60.0f, -630.0f }, { 260.0f, 60.0f, -630.0f }, { 400.0f, 60.0f, -630.0f } };
MGSEQPARAM lbl_1_data_D0
    = { 0, 0, fn_1_61C, fn_1_6BC, fn_1_8A8, fn_1_8E4, fn_1_16AC, fn_1_16E8, fn_1_20C4, fn_1_21EC, fn_1_221C };

/* Bss, declared in reverse so it is emitted in address order. */
M789CONF lbl_1_bss_27C[300];
#define M789_CONF_NUM ((s32)(sizeof(lbl_1_bss_27C) / sizeof(lbl_1_bss_27C[0])))
M789CONFWORK lbl_1_bss_270;
OMOBJ *lbl_1_bss_268[2];
s16 lbl_1_bss_264_pad;
OMOBJ *lbl_1_bss_264;
s16 lbl_1_bss_260;
OMOBJ *lbl_1_bss_258[2];
OMOBJ *lbl_1_bss_234[9];
Vec lbl_1_bss_1D4[8];
Vec lbl_1_bss_198[5];
Vec lbl_1_bss_180[2];
OMOBJ *lbl_1_bss_17C;
M789SFX lbl_1_bss_7C[8];
s32 lbl_1_bss_5C[8];
s32 lbl_1_bss_58;
HUPROCESS *lbl_1_bss_54;
s32 lbl_1_bss_50;
s32 lbl_1_bss_4C;
s16 lbl_1_bss_4A;
s16 lbl_1_bss_48;
M789PLAYER *lbl_1_bss_28[8];
M789PLAYER *lbl_1_bss_14[5];
M789PLAYER *lbl_1_bss_C[2];
M789PLAYER *lbl_1_bss_8;
s32 lbl_1_bss_4;
s32 lbl_1_bss_0;

/* Cubic bezier point: t is the interpolation factor. */
#pragma dont_inline on
#pragma optimization_level 4
void fn_1_A0(Vec *p0, Vec *p1, Vec *p2, Vec *p3, f32 t, Vec *out)
{
    out->x = p3->x * (t * (t * t)) + (p2->x * ((1.0f - t) * ((3.0f * t) * t))
        + (p0->x * ((1.0f - t) * ((1.0f - t) * (1.0f - t))) + p1->x * ((1.0f - t) * ((3.0f * t) * (1.0f - t)))));
    out->y = p3->y * (t * (t * t)) + (p2->y * ((1.0f - t) * ((3.0f * t) * t))
        + (p0->y * ((1.0f - t) * ((1.0f - t) * (1.0f - t))) + p1->y * ((1.0f - t) * ((3.0f * t) * (1.0f - t)))));
    out->z = p3->z * (t * (t * t)) + (p2->z * ((1.0f - t) * ((3.0f * t) * t))
        + (p0->z * ((1.0f - t) * ((1.0f - t) * (1.0f - t))) + p1->z * ((1.0f - t) * ((3.0f * t) * (1.0f - t)))));
}
#pragma optimization_level reset
#pragma dont_inline reset

/* Plays the queued sound effects, panned/attenuated by position, and updates character voices. */
#pragma optimization_level 4
void fn_1_174(OMOBJ *obj)
{
    s32 i;
    s32 h;
    s32 vol;
    s32 tmp;
    f32 px;
    M789PLAYER *p;
    Vec pos;

    for (i = 0; i < 8; i++) {
        s32 se[8] = { 2002, 2003, 804, 2004, 2005, 803, 2007, 2008 };
        M789SFX *sfx = &lbl_1_bss_7C[i];

        if (sfx->count > 3) {
            sfx->count = 3;
        }
        if (sfx->count > 0) {
            if (se[i] != -1) {
                h = HuAudFXPlay(se[i]);
                sfx->handle = h;
                HuAudFXPanning(h, 0.5 + (64.0f + 63.0f * (0.5f * (sfx->x[sfx->count - 1] / 350.0f))));
                tmp = 0.5 + (104.0f + 23.0f * (1.0f + sfx->z[sfx->count - 1] / 550.0f));
                HuAudFXVolSet(h, tmp < 0 ? 0 : (tmp >= 127 ? 127 : tmp));
            }
            sfx->count--;
        }
    }
    for (i = 0; i < 8; i++) {
        p = lbl_1_bss_234[i]->data;
        Hu3DModelPosGet(p->mdl, &pos);
        px = pos.x;
        tmp = 0.5 + (104.0f + 23.0f * (1.0f + pos.z / 350.0f));
        if (tmp < 0) {
            vol = 0;
        } else {
            vol = tmp >= 127 ? 127 : tmp;
        }
        CharModelVoicePanSet(p->charNo, 0.5 + (64.0f + 63.0f * (0.5f * (px / 350.0f))));
        CharModelVoiceVolSet(p->charNo, vol);
    }
}
#pragma optimization_level reset

#pragma optimization_level 4
void ObjectSetup(void)
{
    omGameSysInit(lbl_1_bss_54 = omInitObjMan(200, 0x2000));
    lbl_1_bss_4 = _CheckFlag(0x30005) == 0 ? 1 : 0;
    fn_1_35A8();
    fn_1_52F4();
    fn_1_4828();
    fn_1_5738();
    lbl_1_bss_17C = omAddObjEx(lbl_1_bss_54, 104, 0, 0, -1, fn_1_174);
    MgSeqCreate(&lbl_1_data_D0);
    frandom(OSGetTime() & 0xFFFFFFFF);
}
#pragma optimization_level reset

#pragma optimization_level 4
void fn_1_5B0(M789PLAYER **out)
{
    out[0] = lbl_1_bss_234[0]->data;
    out[1] = lbl_1_bss_234[1]->data;
    out[2] = lbl_1_bss_234[2]->data;
    out[3] = lbl_1_bss_234[3]->data;
    out[4] = lbl_1_bss_234[4]->data;
    out[5] = lbl_1_bss_234[5]->data;
    out[6] = lbl_1_bss_234[6]->data;
    out[7] = lbl_1_bss_234[7]->data;
}
#pragma optimization_level reset

/* MgSeq init. */
#pragma optimization_level 4
void fn_1_61C(s16 mode, s16 frame)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        lbl_1_bss_5C[i] = 0;
    }
    lbl_1_bss_58 = 8;
    lbl_1_bss_50 = 0;
    lbl_1_bss_4C = 0;
    lbl_1_bss_48 = 0;
    lbl_1_bss_4A = 0;
    fn_1_446C(lbl_1_bss_0);
    fn_1_6584();
    MgSeqModeNext();
}
#pragma optimization_level reset

/* MgSeq fade in. Builds the seat ring: next/prev links between the 8 characters. */
#pragma optimization_level 4
void fn_1_6BC(s16 mode, s16 frame)
{
    M789PLAYER *p[8];
    M789PLAYER **pp;

    pp = p;
    if (frame == 0) {
        pp[0] = lbl_1_bss_234[0]->data;
        pp[1] = lbl_1_bss_234[1]->data;
        pp[2] = lbl_1_bss_234[2]->data;
        pp[3] = lbl_1_bss_234[3]->data;
        pp[4] = lbl_1_bss_234[4]->data;
        pp[5] = lbl_1_bss_234[5]->data;
        pp[6] = lbl_1_bss_234[6]->data;
        pp[7] = lbl_1_bss_234[7]->data;
        lbl_1_bss_28[pp[0]->slot] = pp[0];
        lbl_1_bss_28[pp[1]->slot] = pp[1];
        lbl_1_bss_28[pp[2]->slot] = pp[2];
        lbl_1_bss_28[pp[3]->slot] = pp[3];
        lbl_1_bss_28[pp[4]->slot] = pp[4];
        lbl_1_bss_28[pp[5]->slot] = pp[5];
        lbl_1_bss_28[pp[6]->slot] = pp[6];
        lbl_1_bss_28[pp[7]->slot] = pp[7];
        lbl_1_bss_28[0]->next = lbl_1_bss_28[1];
        lbl_1_bss_28[0]->prev = lbl_1_bss_28[7];
        lbl_1_bss_28[1]->next = lbl_1_bss_28[2];
        lbl_1_bss_28[1]->prev = lbl_1_bss_28[0];
        lbl_1_bss_28[2]->next = lbl_1_bss_28[3];
        lbl_1_bss_28[2]->prev = lbl_1_bss_28[1];
        lbl_1_bss_28[3]->next = lbl_1_bss_28[4];
        lbl_1_bss_28[3]->prev = lbl_1_bss_28[2];
        lbl_1_bss_28[4]->next = lbl_1_bss_28[5];
        lbl_1_bss_28[4]->prev = lbl_1_bss_28[3];
        lbl_1_bss_28[5]->next = lbl_1_bss_28[6];
        lbl_1_bss_28[5]->prev = lbl_1_bss_28[4];
        lbl_1_bss_28[6]->next = lbl_1_bss_28[7];
        lbl_1_bss_28[6]->prev = lbl_1_bss_28[5];
        lbl_1_bss_28[7]->next = lbl_1_bss_28[0];
        lbl_1_bss_28[7]->prev = lbl_1_bss_28[6];
        MgSeqModeChangeOff();
    } else if (frame == 140) {
        fn_1_46CC(1, 3, 60);
    } else if (frame == 280) {
        MgSeqModeChangeOn();
        MgSeqModeNext();
    }
}
#pragma optimization_level reset

/* MgSeq start. */
#pragma optimization_level 4
void fn_1_8A8(s16 mode, s16 frame)
{
    if (frame == 0) {
        lbl_1_data_0 = HuAudBGMPlay(56);
    }
}
#pragma optimization_level reset

#define M789_SFX_ADD(k, xv, zv) if (lbl_1_bss_7C[k].count < 3) { lbl_1_bss_7C[k].x[lbl_1_bss_7C[k].count] = xv; lbl_1_bss_7C[k].z[lbl_1_bss_7C[k].count] = zv; lbl_1_bss_7C[k].count++; }

/*
 * MgSeq main. lbl_1_bss_50 is the phase inside a round:
 * 0 pick the first holder, 1 wait for the catch, 2 pass the bomb until the fuse ends, 3 explosion and next round setup,
 * 4 wait for everyone to settle. lbl_1_bss_4C is the round (0: 8 players, 1: 5 players, 2: 2 players).
 */
#pragma optimization_level 4
void fn_1_8E4(s16 mode, s16 frame)
{
    M789BOMB *bomb = lbl_1_bss_268[0]->data;
    s32 i;
    s32 j;
    M789PLAYER *h;
    Vec shPos;
    Vec shUp;
    Vec shTarget;
    Vec v20;
    Vec v14;
    Vec v8;

    switch (lbl_1_bss_50) {
        case 0:
            switch (lbl_1_bss_4C) {
                case 0:
                    lbl_1_bss_8 = lbl_1_bss_28[frandmod(8)];
                    Hu3DModelShadowSet(bomb->mdl);
                    M789_SFX_ADD(2, bomb->pos.x, bomb->pos.z);
                    break;
                case 1:
                    lbl_1_bss_8 = lbl_1_bss_14[frandmod(5)];
                    shPos.x = 0.0f;
                    shPos.y = 15000.0f;
                    shPos.z = 0.0f;
                    shUp.x = 0.0f;
                    shUp.y = 1.0f;
                    shUp.z = 0.0f;
                    shTarget.x = 0.0f;
                    shTarget.y = 0.0f;
                    shTarget.z = 5.0f;
                    Hu3DShadowCreate(2.631579f, 8000.0f, 18000.0f);
                    Hu3DShadowPosSet(&shPos, &shUp, &shTarget);
                    Hu3DShadowTPLvlSet(0.4f);
                    break;
                case 2:
                    lbl_1_bss_8 = lbl_1_bss_C[frandmod(2)];
                    break;
            }
            fn_1_5F0C(bomb, 0);
            bomb->pos = lbl_1_data_A50;
            fn_1_5CD4(bomb, &lbl_1_bss_8->pos);
            fn_1_2AE4(lbl_1_bss_8, 1);
            fn_1_4370(lbl_1_bss_8, &v20);
            fn_1_60AC(bomb, &lbl_1_data_A50, &v20, 40);
            lbl_1_bss_4A = 0;
            lbl_1_bss_48 = 120;
            lbl_1_bss_50++;
            break;
        case 1:
            if (lbl_1_bss_8->ready) {
                bomb->timer = 0;
                bomb->time1 = lbl_1_data_4[lbl_1_bss_4C][0] + frandmod(lbl_1_data_4[lbl_1_bss_4C][1] - lbl_1_data_4[lbl_1_bss_4C][0]);
                bomb->time2 = lbl_1_data_10[lbl_1_bss_4C][0] + frandmod(lbl_1_data_10[lbl_1_bss_4C][1] - lbl_1_data_10[lbl_1_bss_4C][0]) + bomb->time1;
                fn_1_4118(lbl_1_bss_8, bomb);
                lbl_1_bss_50++;
            }
            break;
        case 2:
            if (lbl_1_bss_8->hasBomb && lbl_1_bss_8->state == 3 && lbl_1_bss_8->next->state != 4) {
                fn_1_3F20(lbl_1_bss_8->next);
            }
            if (!lbl_1_bss_8->ready && lbl_1_bss_8->hasBomb) {
                fn_1_4220(lbl_1_bss_8);
                fn_1_4370(lbl_1_bss_8->next, &v14);
                fn_1_4370(lbl_1_bss_8, &v8);
                fn_1_60AC(bomb, &v8, &v14, 40);
                fn_1_5CD4(bomb, &v14);
                fn_1_40C8(lbl_1_bss_8->next);
            }
            if (lbl_1_bss_8->next->ready) {
                lbl_1_bss_8 = lbl_1_bss_8->next;
                fn_1_4118(lbl_1_bss_8, bomb);
            }
            if (bomb->timer < bomb->time1) {
                fn_1_5F0C(bomb, 0);
            } else if (bomb->timer < bomb->time2) {
                fn_1_5F0C(bomb, 1);
            } else if (lbl_1_bss_8->hasBomb) {
                fn_1_5F0C(bomb, 2);
                lbl_1_bss_50++;
                lbl_1_bss_4A = 0;
                lbl_1_bss_48 = 120;
            }
            bomb->timer++;
            break;
        case 3:
            if (lbl_1_bss_4A == 0) {
                if (lbl_1_bss_4C == 0) {
                    fn_1_2AE4(lbl_1_bss_8, 7);
                    fn_1_2AE4(lbl_1_bss_8->next, 7);
                    fn_1_2AE4(lbl_1_bss_8->prev, 7);
                    lbl_1_bss_58 -= 3;
                } else if (lbl_1_bss_4C == 1) {
                    fn_1_2AE4(lbl_1_bss_8, 7);
                    fn_1_2AE4(lbl_1_bss_8->next, 7);
                    fn_1_2AE4(lbl_1_bss_8->prev, 7);
                    lbl_1_bss_58 -= 3;
                    if (lbl_1_bss_4) {
                        if (lbl_1_bss_8->next->next->grp == lbl_1_bss_8->prev->prev->grp) {
                            MgSeqModeNext();
                        }
                    }
                } else {
                    fn_1_2AE4(lbl_1_bss_8, 7);
                    lbl_1_bss_58--;
                    MgSeqModeNext();
                }
                fn_1_4220(lbl_1_bss_8);
                lbl_1_bss_4A++;
            } else if (lbl_1_bss_4A >= lbl_1_bss_48) {
                if (lbl_1_bss_4C == 0) {
                    switch (lbl_1_bss_8->slot) {
                        case 0:
                            lbl_1_bss_14[0] = lbl_1_bss_28[2];
                            lbl_1_bss_14[1] = lbl_1_bss_28[3];
                            lbl_1_bss_14[2] = lbl_1_bss_28[4];
                            lbl_1_bss_14[3] = lbl_1_bss_28[5];
                            lbl_1_bss_14[4] = lbl_1_bss_28[6];
                            break;
                        case 1:
                            lbl_1_bss_14[0] = lbl_1_bss_28[7];
                            lbl_1_bss_14[1] = lbl_1_bss_28[3];
                            lbl_1_bss_14[2] = lbl_1_bss_28[4];
                            lbl_1_bss_14[3] = lbl_1_bss_28[5];
                            lbl_1_bss_14[4] = lbl_1_bss_28[6];
                            break;
                        case 2:
                            lbl_1_bss_14[0] = lbl_1_bss_28[0];
                            lbl_1_bss_14[1] = lbl_1_bss_28[4];
                            lbl_1_bss_14[2] = lbl_1_bss_28[5];
                            lbl_1_bss_14[3] = lbl_1_bss_28[6];
                            lbl_1_bss_14[4] = lbl_1_bss_28[7];
                            break;
                        case 3:
                            lbl_1_bss_14[0] = lbl_1_bss_28[0];
                            lbl_1_bss_14[1] = lbl_1_bss_28[1];
                            lbl_1_bss_14[2] = lbl_1_bss_28[5];
                            lbl_1_bss_14[3] = lbl_1_bss_28[6];
                            lbl_1_bss_14[4] = lbl_1_bss_28[7];
                            break;
                        case 4:
                            lbl_1_bss_14[0] = lbl_1_bss_28[0];
                            lbl_1_bss_14[1] = lbl_1_bss_28[1];
                            lbl_1_bss_14[2] = lbl_1_bss_28[2];
                            lbl_1_bss_14[3] = lbl_1_bss_28[6];
                            lbl_1_bss_14[4] = lbl_1_bss_28[7];
                            break;
                        case 5:
                            lbl_1_bss_14[0] = lbl_1_bss_28[0];
                            lbl_1_bss_14[1] = lbl_1_bss_28[1];
                            lbl_1_bss_14[2] = lbl_1_bss_28[2];
                            lbl_1_bss_14[3] = lbl_1_bss_28[3];
                            lbl_1_bss_14[4] = lbl_1_bss_28[7];
                            break;
                        case 6:
                            lbl_1_bss_14[0] = lbl_1_bss_28[0];
                            lbl_1_bss_14[1] = lbl_1_bss_28[1];
                            lbl_1_bss_14[2] = lbl_1_bss_28[2];
                            lbl_1_bss_14[3] = lbl_1_bss_28[3];
                            lbl_1_bss_14[4] = lbl_1_bss_28[4];
                            break;
                        case 7:
                            lbl_1_bss_14[0] = lbl_1_bss_28[1];
                            lbl_1_bss_14[1] = lbl_1_bss_28[2];
                            lbl_1_bss_14[2] = lbl_1_bss_28[3];
                            lbl_1_bss_14[3] = lbl_1_bss_28[4];
                            lbl_1_bss_14[4] = lbl_1_bss_28[5];
                            break;
                    }
                    for (i = 0; i < 5; i++) {
                        lbl_1_bss_14[i]->slot = i;
                        fn_1_3A30(lbl_1_bss_14[i], &lbl_1_bss_198[i]);
                        fn_1_2AE4(lbl_1_bss_14[i], 8);
                    }
                    for (i = 0; i < 5; i++) {
                        lbl_1_bss_14[i]->next = lbl_1_bss_14[(i + 1) % 5u];
                        lbl_1_bss_14[i]->prev = lbl_1_bss_14[(i + 4) % 5u];
                    }
                    lbl_1_bss_4C++;
                    fn_1_46CC(2, 3, 120);
                } else if (lbl_1_bss_4C == 1) {
                    switch (lbl_1_bss_8->slot) {
                        case 0:
                            lbl_1_bss_C[0] = lbl_1_bss_14[3];
                            lbl_1_bss_C[1] = lbl_1_bss_14[2];
                            break;
                        case 1:
                            lbl_1_bss_C[0] = lbl_1_bss_14[4];
                            lbl_1_bss_C[1] = lbl_1_bss_14[3];
                            break;
                        case 2:
                            lbl_1_bss_C[0] = lbl_1_bss_14[4];
                            lbl_1_bss_C[1] = lbl_1_bss_14[0];
                            break;
                        case 3:
                            lbl_1_bss_C[0] = lbl_1_bss_14[0];
                            lbl_1_bss_C[1] = lbl_1_bss_14[1];
                            break;
                        case 4:
                            lbl_1_bss_C[0] = lbl_1_bss_14[2];
                            lbl_1_bss_C[1] = lbl_1_bss_14[1];
                            break;
                    }
                    for (i = 0; i < 2; i++) {
                        lbl_1_bss_C[i]->slot = i;
                        fn_1_3A30(lbl_1_bss_C[i], &lbl_1_bss_180[i]);
                        fn_1_2AE4(lbl_1_bss_C[i], 8);
                    }
                    for (i = 0; i < 2; i++) {
                        lbl_1_bss_C[i]->next = lbl_1_bss_C[(i + 1) % 2u];
                        lbl_1_bss_C[i]->prev = lbl_1_bss_C[(i + 1) % 2u];
                    }
                    lbl_1_bss_4C++;
                    fn_1_46CC(3, 3, 120);
                }
                lbl_1_bss_4A = 0;
                lbl_1_bss_48 = 120;
                lbl_1_bss_50++;
            } else {
                lbl_1_bss_4A++;
            }
            break;
        case 4:
            switch (lbl_1_bss_4C) {
                case 1:
                    if (fn_1_3CDC(lbl_1_bss_14[0]) && fn_1_3CDC(lbl_1_bss_14[1]) && fn_1_3CDC(lbl_1_bss_14[2])
                        && fn_1_3CDC(lbl_1_bss_14[3]) && fn_1_3CDC(lbl_1_bss_14[4]) && lbl_1_bss_4A >= lbl_1_bss_48) {
                        lbl_1_bss_50 = 0;
                        for (j = 0; j < 5; j++) {
                            h = lbl_1_bss_14[j];
                            h->hasBomb = 0;
                            h->bomb = NULL;
                            h->ready = 0;
                            h->frameMax = 0;
                            h->frame = 0;
                            fn_1_5708(h->mdl, h->light);
                            h->light = (s16)fn_1_5540(h->mdl); // MATCH HACK
                        }
                    } else {
                        lbl_1_bss_4A++;
                    }
                    break;
                case 2:
                    if (fn_1_3CDC(lbl_1_bss_C[0]) && fn_1_3CDC(lbl_1_bss_C[1]) && lbl_1_bss_4A >= lbl_1_bss_48) {
                        lbl_1_bss_50 = 0;
                        for (i = 0; i < 2; i++) {
                            h = lbl_1_bss_C[i];
                            h->hasBomb = 0;
                            h->bomb = NULL;
                            h->ready = 0;
                            h->frameMax = 0;
                            h->frame = 0;
                            h->light = (s16)fn_1_5540(h->mdl); // MATCH HACK
                        }
                    } else {
                        lbl_1_bss_4A++;
                    }
                    break;
            }
            break;
    }
}
#pragma optimization_level reset

/* Debug name tables (unused). */
char *lbl_1_data_118[12] = { "MA", "LU", "PE", "YO", "WR", "DA", "WL", "KN", "TE", "KP", "CA", "KA" };
char *lbl_1_data_178[16] = {
    "M789_MOT_STAND",
    "M789_MOT_WALK",
    "M789_MOT_RUN",
    "M789_MOT_SURPRISE",
    "M789_MOT_EXPLODE",
    "M789_MOT_OPEN_WAIT",
    "M789_MOT_OPEN_RAISE_HAND",
    "M789_MOT_OPEN_JUMP",
    "M789_MOT_BOM_CATCH",
    "M789_MOT_BOM_STAND",
    "M789_MOT_BOM_WALK",
    "M789_MOT_BOM_THROW",
    "M789_MOT_GUARD",
    "M789_MOT_WIN",
    "M789_MOT_LOSE",
    "M789_MOT_MAX",
};

/* Motion ids per character (rows) and motion (columns, see M789PLAYER.mot). */
s32 lbl_1_data_2E4[15][15] = {
    { 0xB00000, 0xB00001, 0xB00002, 0xB00019, 0xB0001B, 0xAA00B7, 0xAA00B8, 0xAA00B9, 0xB00025, 0xAA00B2, 0xAA00B3, 0xAA00B4, 0xAA005C, 0xB00006, 0xAA0031 },
    { 0x4F0000, 0x4F0001, 0x4F0002, 0x4F0019, 0x4F001B, 0x4900B7, 0x4900B8, 0x4900B9, 0x4F0025, 0x4900B2, 0x4900B3, 0x4900B4, 0x49005C, 0x4F0006, 0x490031 },
    { 0xE10000, 0xE10001, 0xE10002, 0xE10019, 0xE1001B, 0xDB00B7, 0xDB00B8, 0xDB00B9, 0xE10025, 0xDB00B2, 0xDB00B3, 0xDB00B4, 0xDB005C, 0xE10006, 0xDB0031 },
    { 0x10D0000, 0x10D0001, 0x10D0002, 0x10D0019, 0x10D001B, 0x10700B7, 0x10700B8, 0x10700B9, 0x10D0025, 0x10700B2, 0x10700B3, 0x10700B4, 0x107005C, 0x10D0006, 0x1070031 },
    { 0x1050000, 0x1050001, 0x1050002, 0x1050019, 0x105001B, 0xFF00B7, 0xFF00B8, 0xFF00B9, 0x1050025, 0xFF00B2, 0xFF00B3, 0xFF00B4, 0xFF005C, 0x1050006, 0xFF0031 },
    { 0x240000, 0x240001, 0x240002, 0x240019, 0x24001B, 0x1E00B7, 0x1E00B8, 0x1E00B9, 0x240025, 0x1E00B2, 0x1E00B3, 0x1E00B4, 0x1E005C, 0x240006, 0x1E0031 },
    { 0xFE0000, 0xFE0001, 0xFE0002, 0xFE0019, 0xFE001B, 0xF800B7, 0xF800B8, 0xF800B9, 0xFE0025, 0xF800B2, 0xF800B3, 0xF800B4, 0xF8005C, 0xFE0006, 0xF80031 },
    { 0x480000, 0x480001, 0x480002, 0x480019, 0x48001B, 0x4200B7, 0x4200B8, 0x4200B9, 0x480025, 0x4200B2, 0x4200B3, 0x4200B4, 0x42005C, 0x480006, 0x420031 },
    { 0xEE0000, 0xEE0001, 0xEE0002, 0xEE0019, 0xEE001B, 0xE800B7, 0xE800B8, 0xE800B9, 0xEE0025, 0xE800B2, 0xE800B3, 0xE800B4, 0xE8005C, 0xEE0006, 0xE80031 },
    { 0x410000, 0x410001, 0x410002, 0x410019, 0x41001B, 0x3B00B7, 0x3B00B8, 0x3B00B9, 0x410025, 0x3B00B2, 0x3B00B3, 0x3B00B4, 0x3B005C, 0x410006, 0x3B0031 },
    { 0x1D0000, 0x1D0001, 0x1D0002, 0x1D0019, 0x1D001B, 0x1700B7, 0x1700B8, 0x1700B9, 0x1D0025, 0x1700B2, 0x1700B3, 0x1700B4, 0x17005C, 0x1D0006, 0x170031 },
    { 0x3A0000, 0x3A0001, 0x3A0002, 0x3A0019, 0x3A001B, 0x3400B7, 0x3400B8, 0x3400B9, 0x3A0025, 0x3400B2, 0x3400B3, 0x3400B4, 0x34005C, 0x3A0006, 0x340031 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};
char *lbl_1_data_668[12] = {
    "M789PLAYER_STATE_STAND",
    "M789PLAYER_STATE_FIRSTCATCH",
    "M789PLAYER_STATE_HAVING",
    "M789PLAYER_STATE_THROWING",
    "M789PLAYER_STATE_READY_TO_CATCH",
    "M789PLAYER_STATE_CATCHING",
    "M789PLAYER_STATE_SURPRISE",
    "M789PLAYER_STATE_EXPLODE",
    "M789PLAYER_STATE_MOVE",
    "M789PLAYER_STATE_ROTATE",
    "M789PLAYER_STATE_GUARD",
    "M789PLAYER_STATE_MAX",
};
Vec lbl_1_data_7D4 = { 0.0f, 0.0f, 0.0f };

/* MgSeq finish. */
#pragma optimization_level 4
void fn_1_16AC(s16 mode, s16 frame)
{
    if (frame == 0) {
        HuAudSStreamFadeOut(lbl_1_data_0, 1000);
    }
}
#pragma optimization_level reset

/*
 * MgSeq prewin: the surviving characters are lined up for the result. MgSeqWinSet gets the char numbers of the
 * survivors, and each survivor gets 10 bonus coins (unless practice).
 */
#pragma optimization_level 4
void fn_1_16E8(s16 mode, s16 frame)
{
    M789PLAYER *p[8];
    M789PLAYER *a;
    s32 i;
    s32 j;
    s32 k;
    s32 cnt;
    s32 grp;
    Vec shPos;
    Vec shUp;
    Vec shTarget;

    for (i = 0; i < 8; i++) {
        p[i] = lbl_1_bss_234[i]->data;
    }
    if (frame == 0) {
        WipeCreate(2, 0, 60);
    } else if (frame == 60) {
        fn_1_446C(3);
        switch (lbl_1_bss_58) {
            case 2:
                for (i = 0; i < 8; i++) {
                    if (p[i]->dead == 0) {
                        a = p[i];
                        grp = a->grp;
                        if (a->no < a->partner) {
                            a->pos = lbl_1_data_1C[0];
                            p[a->partner]->pos = lbl_1_data_1C[1];
                        } else {
                            p[a->partner]->pos = lbl_1_data_1C[0];
                            a->pos = lbl_1_data_1C[1];
                        }
                        break;
                    }
                }
                for (k = 0, cnt = 0; k < 4; k++) {
                    if (k == grp) {
                        continue;
                    }
                    for (j = 0; j < 8; j++) {
                        if (k == p[j]->grp) {
                            a = p[j];
                            if (a->no < a->partner) {
                                a->pos = lbl_1_data_34[cnt++];
                                p[a->partner]->pos = lbl_1_data_34[cnt++];
                            } else {
                                p[a->partner]->pos = lbl_1_data_34[cnt++];
                                a->pos = lbl_1_data_34[cnt++];
                            }
                            break;
                        }
                    }
                }
                break;
            case 1:
                if (lbl_1_bss_4) {
                    for (i = 0; i < 8; i++) {
                        if (p[i]->dead == 0) {
                            p[p[i]->partner]->dead = 0;
                            break;
                        }
                    }
                    for (i = 0; i < 8; i++) {
                        if (p[i]->dead == 0) {
                            a = p[i];
                            grp = a->grp;
                            if (a->no < a->partner) {
                                a->pos = lbl_1_data_1C[0];
                                p[a->partner]->pos = lbl_1_data_1C[1];
                            } else {
                                p[a->partner]->pos = lbl_1_data_1C[0];
                                a->pos = lbl_1_data_1C[1];
                            }
                            break;
                        }
                    }
                    for (k = 0, cnt = 0; k < 4; k++) {
                        if (k == grp) {
                            continue;
                        }
                        for (j = 0; j < 8; j++) {
                            if (k == p[j]->grp) {
                                a = p[j];
                                if (a->no < a->partner) {
                                    a->pos = lbl_1_data_34[cnt++];
                                    p[a->partner]->pos = lbl_1_data_34[cnt++];
                                } else {
                                    p[a->partner]->pos = lbl_1_data_34[cnt++];
                                    a->pos = lbl_1_data_34[cnt++];
                                }
                                break;
                            }
                        }
                    }
                } else {
                    for (i = 0, cnt = 0; i < 8; i++) {
                        if (p[i]->dead != 0) {
                            p[i]->pos = lbl_1_data_7C[cnt++];
                        } else {
                            p[i]->pos = lbl_1_rodata_78;
                        }
                    }
                }
                break;
        }
        for (i = 0; i < 8; i++) {
            CharModelKill(p[i]->charNo);
            if (p[i]->dead != 0) {
                p[i]->mdl = CharModelCreate(p[i]->charNo, 8);
            } else {
                p[i]->mdl = CharModelCreate(p[i]->charNo, 2);
            }
            p[i]->mot[0] = CharMotionCreate(p[i]->charNo, lbl_1_data_2E4[p[i]->charNo][0]);
            p[i]->mot[13] = CharMotionCreate(p[i]->charNo, lbl_1_data_2E4[p[i]->charNo][13]);
            p[i]->mot[14] = CharMotionCreate(p[i]->charNo, lbl_1_data_2E4[p[i]->charNo][14]);
            CharMotionDataClose(p[i]->charNo);
            fn_1_2AE4(p[i], 0);
            CharMotionSet(p[i]->charNo, p[i]->mot[0]);
            p[i]->curMot = p[i]->mot[0];
            Hu3DModelAttrSet(p[i]->mdl, M789_MOTATTR_LOOP);
            Hu3DModelShadowSet(p[i]->mdl);
            Hu3DModelLightBitReset(p[i]->mdl, lbl_1_bss_260);
            Hu3DModelPosSetV(p[i]->mdl, &p[i]->pos);
        }
        shPos.x = 0.0f;
        shPos.y = 12000.0f;
        shPos.z = 0.0f;
        shUp.x = 0.0f;
        shUp.y = 1.0f;
        shUp.z = 0.0f;
        shTarget.x = 0.0f;
        shTarget.y = 0.0f;
        shTarget.z = -400.0f;
        Hu3DShadowCreate(5.0f, 8000.0f, 13000.0f);
        Hu3DShadowPosSet(&shPos, &shUp, &shTarget);
        for (i = 0; i < 8; i++) {
            p[i]->rot.z = 0.0f;
            p[i]->rot.y = 0.0f;
            p[i]->rot.x = 0.0f;
            Hu3DModelRotSetV(p[i]->mdl, &p[i]->rot);
            Hu3DModelAttrReset(p[i]->mdl, 1);
            CharMotionSet(p[i]->charNo, p[i]->mot[0]);
            fn_1_5708(p[i]->mdl, p[i]->light);
            p[i]->light = (s16)fn_1_5540(p[i]->mdl); // MATCH HACK
        }
        {
            s16 win[4] = { -1, -1, -1, -1 };

            for (j = 0, cnt = 0; j < 8; j++) {
                if (p[j]->dead == 0) {
                    win[cnt++] = p[j]->charNo;
                    k = p[j]->no;
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[k].mgCoinBonus = 10;
                    }
                }
            }
            MgSeqWinSet(win[0], win[1], win[2], win[3]);
        }
        {
            Vec confPos = { 0.0f, 600.0f, 0.0f };

            fn_1_6708(&confPos, 200);
        }
    } else if (frame == 120) {
        WipeCreate(1, 5, 60);
    } else if (frame == 180) {
        fn_1_46CC(4, 3, 60);
    } else if (frame == 240) {
        MgSeqModeNext();
    }
}
#pragma optimization_level reset

/* MgSeq winner. */
#pragma optimization_level 4
void fn_1_20C4(s16 mode, s16 frame)
{
    M789PLAYER *p[8];
    M789PLAYER **pp;
    s32 i;

    (pp = p)[0] = lbl_1_bss_234[0]->data;
    p[1] = lbl_1_bss_234[1]->data;
    p[2] = lbl_1_bss_234[2]->data;
    p[3] = lbl_1_bss_234[3]->data;
    p[4] = lbl_1_bss_234[4]->data;
    p[5] = lbl_1_bss_234[5]->data;
    p[6] = lbl_1_bss_234[6]->data;
    p[7] = lbl_1_bss_234[7]->data;
    if (frame == 0) {
        for (i = 0; i < 8; pp++, i++) {
            if ((*pp)->dead != 0) {
                CharMotionShiftSet((*pp)->charNo, (*pp)->mot[14], 0.0f, 4.0f, 0);
            } else {
                CharMotionShiftSet((*pp)->charNo, (*pp)->mot[13], 0.0f, 4.0f, 0);
            }
        }
    }
    fn_1_64A8();
}
#pragma optimization_level reset

/* MgSeq fade out. */
#pragma optimization_level 4
void fn_1_21EC(s16 mode, s16 frame)
{
    if (frame >= 60) {
        MgSeqModeNext();
    }
    fn_1_64A8();
}
#pragma optimization_level reset

/* MgSeq close. */
void fn_1_221C(s16 mode, s16 frame)
{
    MgSeqModeNext();
    fn_1_66CC();
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}

#define M789_SHIFT(p, m, a, b, attr) CharMotionShiftSet((p)->charNo, (p)->mot[m], a, b, attr)

/* Per-frame state behaviour of a character (state in p->state, see fn_1_2AE4). */
#pragma optimization_level 4
void fn_1_2258(M789PLAYER *p)
{
    Vec v;

    switch (p->state) {
        case 0:
            if (p->curMot != p->mot[0]) {
                M789_SHIFT(p, 0, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                p->curMot = p->mot[0];
            }
            break;
        case 1:
            if (p->frame >= p->frameMax) {
                if (p->charNo != 1) {
                    if (p->curMot != p->mot[9]) {
                        M789_SHIFT(p, 9, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                        p->curMot = p->mot[9];
                    }
                } else {
                    if (p->curMot != p->mot[9]) {
                        CharMotionSet(p->charNo, p->mot[9]);
                        p->curMot = p->mot[9];
                    }
                    Hu3DModelAttrSet(p->mdl, M789_MOTATTR_LOOP);
                }
                fn_1_2AE4(p, 2);
            } else if (p->frame >= 0 && p->frame < 10) {
                if (p->curMot != p->mot[3]) {
                    M789_SHIFT(p, 3, 0.0f, 4.0f, 0);
                    p->curMot = p->mot[3];
                }
            } else if (p->frame >= 10 && p->frame < 41) {
                if (p->curMot != p->mot[8]) {
                    M789_SHIFT(p, 8, 10.0f, 4.0f, 0);
                    p->curMot = p->mot[8];
                }
                if (p->frame == 40) {
                    p->ready = 1;
                }
            }
            p->frame++;
            break;
        case 2:
            if (p->curMot != p->mot[9]) {
                M789_SHIFT(p, 9, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                p->curMot = p->mot[9];
            }
            break;
        case 3:
            if (fn_1_3E84(p)) {
                fn_1_3F14(p);
                if (p->frame >= p->frameMax) {
                    if (lbl_1_bss_4C != 2) {
                        fn_1_3CEC(p, &lbl_1_data_7D4);
                        fn_1_2AE4(p, 9);
                    } else {
                        fn_1_2AE4(p, 0);
                    }
                } else if (p->frame == 15) {
                    p->ready = 0;
                } else if (p->curMot != p->mot[11]) {
                    M789_SHIFT(p, 11, 0.0f, 4.0f, 0);
                    p->curMot = p->mot[11];
                }
                p->frame++;
            } else if (p->curMot != p->mot[10]) {
                M789_SHIFT(p, 10, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                p->curMot = p->mot[10];
            }
            break;
        case 4:
            if (fn_1_3E84(p)) {
                fn_1_3F14(p);
                if (p->curMot != p->mot[0]) {
                    M789_SHIFT(p, 0, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                    p->curMot = p->mot[0];
                }
            } else if (p->curMot != p->mot[1]) {
                M789_SHIFT(p, 1, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                p->curMot = p->mot[1];
            }
            break;
        case 5:
            if (p->frame >= p->frameMax) {
                if (lbl_1_bss_4C != 2) {
                    fn_1_2AE4(p, 9);
                    fn_1_3CEC(p, &lbl_1_data_7D4);
                } else {
                    fn_1_2AE4(p, 2);
                    if (p->charNo != 1) {
                        if (p->curMot != p->mot[9]) {
                            M789_SHIFT(p, 9, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                            p->curMot = p->mot[9];
                        }
                    } else {
                        if (p->curMot != p->mot[9]) {
                            CharMotionSet(p->charNo, p->mot[9]);
                            p->curMot = p->mot[9];
                        }
                        Hu3DModelAttrSet(p->mdl, M789_MOTATTR_LOOP);
                    }
                }
            } else {
                if (p->curMot != p->mot[8]) {
                    M789_SHIFT(p, 8, 0.0f, 4.0f, 0);
                    p->curMot = p->mot[8];
                }
                if (p->frame == 40) {
                    p->ready = 1;
                }
                p->frame++;
            }
            break;
        case 6:
            break;
        case 7:
            if (p->frame >= p->frameMax / 2) {
                fn_1_2AE4(p, 0);
                Hu3DModelAttrSet(p->mdl, 1);
            } else {
                fn_1_A0(&p->bez0, &p->bez1, &p->bez2, &p->bez3, (f32)p->frame / (f32)p->frameMax, &v);
                p->pos = v;
                Hu3DModelPosSetV(p->mdl, &v);
                p->rot.y += 20.0;
                Hu3DModelRotSetV(p->mdl, &p->rot);
                if (p->curMot != p->mot[4]) {
                    M789_SHIFT(p, 4, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                    p->curMot = p->mot[4];
                }
                p->frame++;
            }
            break;
        case 8:
            if (fn_1_3A54(p)) {
                fn_1_3CA4(p);
                fn_1_2AE4(p, 9);
                fn_1_3CEC(p, &lbl_1_data_7D4);
            } else if (p->curMot != p->mot[2]) {
                M789_SHIFT(p, 2, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                p->curMot = p->mot[2];
            }
            break;
        case 9:
            if (fn_1_3E84(p)) {
                fn_1_3F14(p);
                if (p->hasBomb) {
                    fn_1_2AE4(p, 2);
                } else {
                    fn_1_2AE4(p, 0);
                }
            } else if (p->hasBomb) {
                if (p->curMot != p->mot[10]) {
                    M789_SHIFT(p, 10, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                    p->curMot = p->mot[10];
                }
            } else if (p->curMot != p->mot[1]) {
                M789_SHIFT(p, 1, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                p->curMot = p->mot[1];
            }
            break;
        case 10:
            if (p->frame > p->frameMax) {
                Hu3DModelAttrReset(p->mdl, 0x40000004);
                fn_1_2AE4(p, 0);
                if (p->curMot != p->mot[0]) {
                    CharMotionSet(p->charNo, p->mot[0]);
                    p->curMot = p->mot[0];
                }
                Hu3DModelAttrSet(p->mdl, M789_MOTATTR_LOOP);
            } else {
                if (p->frame == 60) {
                    Hu3DModelAttrSet(p->mdl, 0x40000004);
                } else {
                    if (p->curMot != p->mot[12]) {
                        M789_SHIFT(p, 12, 0.0f, 4.0f, M789_MOTATTR_LOOP);
                        p->curMot = p->mot[12];
                    }
                    Hu3DModelAttrReset(p->mdl, M789_MOTATTR_LOOP);
                }
            }
            p->frame++;
            break;
    }
}
#pragma optimization_level reset

/* Switch character state. */
#pragma optimization_level 4
void fn_1_2AE4(M789PLAYER *p, s32 state)
{
    Vec v14;
    Vec v8;
    f32 mag;

    if (p->state == state) {
        return;
    }
    switch (state) {
        case 0:
            p->frame = 0;
            p->frameMax = 0;
            break;
        case 1:
            p->frame = 0;
            p->frameMax = 60;
            break;
        case 2:
            p->frame = 0;
            p->frameMax = 0;
            break;
        case 3:
            p->frame = 0;
            p->frameMax = 25;
            break;
        case 4:
            p->frame = 0;
            p->frameMax = 0;
            break;
        case 5:
            p->frame = 0;
            p->frameMax = 60;
            break;
        case 7:
            p->bez0 = p->pos;
            if (p->hasBomb) {
                PSVECSubtract(&p->bez0, &lbl_1_data_7D4, &v14);
            } else if (p->next->hasBomb) {
                PSVECSubtract(&p->bez0, &p->next->pos, &v14);
            } else if (p->prev->hasBomb) {
                PSVECSubtract(&p->bez0, &p->prev->pos, &v14);
            }
            if (lbl_1_bss_4C == 0 && (p->slot == 3 || p->slot == 4 || p->slot == 5)) {
                PSVECScale(&v14, &v14, 3.0f);
            } else {
                PSVECScale(&v14, &v14, 5.0f);
            }
            PSVECAdd(&p->bez0, &v14, &p->bez3);
            PSVECSubtract(&p->bez3, &p->bez0, &v8);
            mag = PSVECMag(&v8);
            PSVECNormalize(&v8, &v8);
            PSVECScale(&v8, &v14, mag / 3.0);
            PSVECAdd(&p->bez0, &v14, &p->bez1);
            p->bez1.y += 800.0;
            PSVECScale(&v8, &v14, (2.0 * mag) / 3.0);
            PSVECAdd(&p->bez0, &v14, &p->bez2);
            p->bez2.y += 1000.0;
            p->frame = 0;
            p->frameMax = 120;
            p->dead = 1;
            break;
        case 10:
            p->frame = 0;
            p->frameMax = 120;
            break;
    }
    p->state = state;
}
#pragma optimization_level reset

/* Character object init: model, motions, pad sharing with the partner character. */
#pragma optimization_level 4
void fn_1_2DB4(OMOBJ *obj)
{
    s32 i;
    M789PLAYER *o;
    M789PLAYER *p = obj->data;
    f32 acosv;
    Vec v8;

    p->mdl = CharModelCreate(p->charNo, 4);
    for (i = 0; i < 8; i++) {
        o = lbl_1_bss_234[i]->data;
        if (p->no != o->no && p->padNo == o->padNo) {
            p->partner = o->no;
            o->partner = p->no;
            if (p->no < o->no) {
                p->padMask = 0x4000;
                o->padMask = 0x2000;
            } else {
                p->padMask = 0x2000;
                o->padMask = 0x4000;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (p->grp == i) {
            p->slot = p->grp + (p->no < p->partner ? 0 : 4);
            p->pos = lbl_1_bss_1D4[p->slot];
            Hu3DModelPosSetV(p->mdl, &p->pos);
            break;
        }
    }
    Hu3DModelPosGet(p->mdl, &p->pos);
    PSVECSubtract(&p->pos, &lbl_1_data_7D4, &v8);
    PSVECNormalize(&v8, &v8);
    if (v8.z > 1.0f) {
        v8.z = 1.0f;
    } else if (v8.z < -1.0f) {
        v8.z = -1.0f;
    }
    acosv = acos(v8.z);
    if (v8.x < 0.0f) {
        acosv = -acosv;
    }
    p->rot.y = 57.29577951308232 * acosv;
    p->rot.z = 0.0f;
    p->rot.x = 0.0f;
    Hu3DModelRotSetV(p->mdl, &p->rot);
    for (i = 0; i < 15; i++) {
        p->mot[i] = CharMotionCreate(p->charNo, lbl_1_data_2E4[p->charNo][i]);
    }
    CharMotionDataClose(p->charNo);
    fn_1_2AE4(p, 0);
    CharMotionSet(p->charNo, p->mot[5]);
    p->curMot = p->mot[5];
    Hu3DModelAttrSet(p->mdl, M789_MOTATTR_LOOP);
    Hu3DModelLayerSet(p->mdl, 0);
    CharEffectLayerSet(7);
    Hu3DModelShadowSet(p->mdl);
    p->comTimer = 0;
    p->comWait = frandmod(60);
    p->target = p->pos;
    p->aim = lbl_1_data_7D4;
    p->hasBomb = 0;
    p->ready = 0;
    p->bomb = NULL;
    p->dead = 0;
    Hu3DModelLightBitReset(p->mdl, lbl_1_bss_260);
    p->light = fn_1_5624(p->mdl);
    obj->objFunc = fn_1_3164;
}
#pragma optimization_level reset

/* Intro behaviour (frames of the sequencer), then hands over to fn_1_33C8. */
#pragma optimization_level 4
void fn_1_3164(OMOBJ *obj)
{
    M789PLAYER *p = obj->data;
    u32 frame = MgSeqFrameNoGet();

    if (frame == 170) {
        Hu3DMotionAttrSet(p->mot[6], 1);
        if (p->curMot != p->mot[6]) {
            M789_SHIFT(p, 6, 0.0f, 4.0f, M789_MOTATTR_LOOP);
            p->curMot = p->mot[6];
        }
    } else if (frame == 210) {
        if (p->curMot != p->mot[7]) {
            M789_SHIFT(p, 7, 0.0f, 4.0f, 0);
            p->curMot = p->mot[7];
        }
    } else if (frame > 210 && frame < 229) {
        if (10.0f == Hu3DMotionTimeGet(p->mdl)) {
            Hu3DMotionSpeedSet(p->mdl, 0.5f);
        }
        if (frame == 225) {
            Hu3DMotionSpeedSet(p->mdl, 1.0f);
        }
    } else if (frame > 230 && frame <= 257) {
        p->rot.y -= 20.0;
        Hu3DModelRotSetV(p->mdl, &p->rot);
        if (frame >= 251) {
            s32 k;
            s32 idx = frame - 251;
            s8 tbl[12][2] = { { 2, 4 }, { 3, 5 }, { 2, 3 }, { 3, -1 }, { 2, 3 }, { 4, 5 }, { 2, 4 }, { 1, 2 },
                { 4, -1 }, { 2, 4 }, { 3, -1 }, { 3, -1 } };

            for (k = 0; k < 2; k++) {
                if (idx == tbl[p->charNo][k]) {
                    CharFXPlayPos(p->charNo, 179, &p->pos);
                    break;
                }
            }
        }
    } else if (frame == 267) {
        fn_1_2AE4(p, 0);
        if (p->curMot != p->mot[0]) {
            CharMotionSet(p->charNo, p->mot[0]);
            p->curMot = p->mot[0];
        }
        Hu3DModelAttrSet(p->mdl, M789_MOTATTR_LOOP);
        obj->objFunc = fn_1_33C8;
    }
}
#pragma optimization_level reset

/* Per-frame controller handling for a character. */
#pragma optimization_level 4
void fn_1_33C8(OMOBJ *obj)
{
    M789PLAYER *p = obj->data;

    if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
        HuPadBtnDown[p->padNo] = HuPadBtnDown[p->padNo] & ~p->padMask;
        HuPadBtn[p->padNo] = HuPadBtn[p->padNo] & ~p->padMask;
    } else if (p->iscom != 0) {
        if (p->dead == 0 && p->hasBomb != 0) {
            if (p->comTimer >= p->comWait) {
                if (lbl_1_bss_4C != 2) {
                    fn_1_3CEC(p, &p->next->pos);
                }
                fn_1_40EC(p);
                p->comTimer = 0;
                p->comWait = frandmod(60);
            } else {
                p->comTimer++;
            }
        }
    } else if (p->dead == 0) {
        if (p->hasBomb != 0) {
            if (p->padMask & HuPadBtnDown[p->padNo]) {
                if (lbl_1_bss_4C != 2) {
                    fn_1_3CEC(p, &p->next->pos);
                }
                fn_1_40EC(p);
            }
        } else if (p->padMask & HuPadBtnDown[p->padNo]) {
            if (lbl_1_bss_4C != 2 && lbl_1_bss_50 == 2 && p->state == 0) {
                fn_1_2AE4(p, 10);
            }
        }
    }
    fn_1_2258(p);
}
#pragma optimization_level reset

/* Creates the 8 character objects and the seat positions for each round size. */
#pragma optimization_level 4
void fn_1_35A8(void)
{
    s32 i;
    M789PLAYER *p;
    f32 ang;
    f32 rad;
    s32 dir;
    f32 rad2;

    for (i = 0; i < 8; i++) {
        lbl_1_bss_234[i] = omAddObjEx(lbl_1_bss_54, 100, 0, 0, -1, fn_1_2DB4);
        lbl_1_bss_234[i]->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M789PLAYER), HU_MEMNUM_OVL);
        p = lbl_1_bss_234[i]->data;
        p->no = i;
        lbl_1_bss_234[i]->work[0] = i;
        p->charNo = GwPlayerConf[p->no].charNo;
        p->grp = GwPlayerConf[p->no].grp;
        p->padNo = GwPlayerConf[p->no].padNo;
        p->iscom = GwPlayerConf[p->no].iscom;
        p->dif = GwPlayerConf[p->no].dif;
    }
    for (i = 0; i < 8; i++) {
        ang = 22.5 + (270.0 + 45.0 * i);
        if (ang > 360.0) {
            ang = ang - 360.0;
        }
        rad = (3.141592653589793 * ang) / 180.0;
        lbl_1_bss_1D4[i].x = 350.0 * cos(rad);
        lbl_1_bss_1D4[i].y = 0.0f;
        lbl_1_bss_1D4[i].z = 350.0 * sin(rad);
    }
    for (i = 0; i < 5; i++) {
        ang = 90.0 + (180.0 + 72.0 * i);
        if (ang > 360.0) {
            ang = ang - 360.0;
        }
        rad2 = (3.141592653589793 * ang) / 180.0;
        lbl_1_bss_198[i].x = 230.0 * cos(rad2);
        lbl_1_bss_198[i].y = 0.0f;
        lbl_1_bss_198[i].z = 230.0 * sin(rad2);
        if (i == 2) {
            lbl_1_bss_198[i].x -= 25.0;
        }
        if (i == 3) {
            lbl_1_bss_198[i].x += 25.0;
        }
    }
    for (i = 0; i < 2; i++) {
        dir = i == 0 ? -1 : 1;
        lbl_1_bss_180[i].x = dir * 150;
        lbl_1_bss_180[i].y = 0.0f;
        lbl_1_bss_180[i].z = 0.0f;
    }
}
#pragma optimization_level reset

void fn_1_3A30(M789PLAYER *p, Vec *target)
{
    p->target = *target;
    p->moving = 1;
}

/* Walk towards p->target. Returns 1 when there (or not walking). */
#pragma optimization_level 4
s32 fn_1_3A54(M789PLAYER *p)
{
    Vec v;
    Vec n;
    f32 sq;

    if (p->moving == 0) {
        return 1;
    }
    PSVECSubtract(&p->target, &p->pos, &v);
    sq = PSVECSquareMag(&v);
    if (sq < sqrtf(50.0)) {
        p->vel.z = 0.0f;
        p->vel.y = 0.0f;
        p->vel.x = 0.0f;
        return 1;
    }
    fn_1_2AE4(p, 8);
    PSVECNormalize(&v, &p->vel);
    if (fabs(p->vel.x) < 0.000001 && fabs(p->vel.z) < 0.000001) {
        p->vel.z = 0.0f;
        p->vel.y = 0.0f;
        p->vel.x = 0.0f;
    } else {
        PSVECScale(&p->vel, &p->vel, 5.0f);
    }
    if (p->vel.x * p->vel.x + p->vel.z * p->vel.z >= 0.001) {
        f32 a;

        PSVECNormalize(&p->vel, &n);
        if (n.z > 1.0f) {
            n.z = 1.0f;
        } else if (n.z < -1.0f) {
            n.z = -1.0f;
        }
        a = acos(n.z);
        if (n.x < 0.0f) {
            a = -a;
        }
        p->rot.y = 57.29578f * a;
    }
    PSVECAdd(&p->pos, &p->vel, &p->pos);
    Hu3DModelPosSetV(p->mdl, &p->pos);
    Hu3DModelRotSet(p->mdl, 0.0f, p->rot.y, 0.0f);
    return 0;
}
#pragma optimization_level reset

#pragma optimization_level 4
void fn_1_3CA4(M789PLAYER *p)
{
    fn_1_2AE4(p, 0);
    p->moving = 0;
}
#pragma optimization_level reset

s32 fn_1_3CDC(M789PLAYER *p)
{
    return p->moving == 0;
}

/* Start turning towards a point. */
#pragma optimization_level 4
void fn_1_3CEC(M789PLAYER *p, Vec *target)
{
    Vec toTarget;
    Vec dir;
    Vec cross;

    p->aim = *target;
    dir.x = sin(0.017453292f * p->rot.y);
    dir.y = 0.0f;
    dir.z = cos(0.017453292f * p->rot.y);
    PSVECSubtract(&p->aim, &p->pos, &toTarget);
    PSVECNormalize(&toTarget, &toTarget);
    p->turnTotal = 57.29578f * (f32)acos(PSVECDotProduct(&dir, &toTarget));
    p->turnCnt = 0;
    p->turnMax = 15.0 * (p->turnTotal / 180.0);
    p->turnStep = p->turnTotal / p->turnMax;
    PSVECCrossProduct(&dir, &toTarget, &cross);
    if (cross.y > 0.0) {
        p->turnDir = 1.0f;
    } else {
        p->turnDir = -1.0f;
    }
    p->turning = 1;
}
#pragma optimization_level reset

/* Advance the turn. Returns 1 when done. */
#pragma optimization_level 4
s32 fn_1_3E84(M789PLAYER *p)
{
    if (p->turning == 0) {
        return 1;
    }
    if (p->turnCnt >= p->turnMax) {
        return 1;
    }
    p->rot.y = p->rot.y + p->turnDir * p->turnStep;
    p->turnCnt++;
    Hu3DModelRotSet(p->mdl, 0.0f, p->rot.y, 0.0f);
    return 0;
}
#pragma optimization_level reset

void fn_1_3F14(M789PLAYER *p)
{
    p->turning = 0;
}

/* Turn towards the previous character in the ring (the one who threw the bomb). */
#pragma optimization_level 4
void fn_1_3F20(M789PLAYER *p)
{
    Vec cross;
    Vec dir;
    Vec toTarget;

    p->aim = p->prev->pos;
    dir.x = sin(0.017453292f * p->rot.y);
    dir.y = 0.0f;
    dir.z = cos(0.017453292f * p->rot.y);
    PSVECSubtract(&p->aim, &p->pos, &toTarget);
    PSVECNormalize(&toTarget, &toTarget);
    p->turnTotal = 57.29578f * (f32)acos(PSVECDotProduct(&dir, &toTarget));
    p->turnCnt = 0;
    p->turnMax = 15.0 * (p->turnTotal / 180.0);
    p->turnStep = p->turnTotal / p->turnMax;
    PSVECCrossProduct(&dir, &toTarget, &cross);
    if (cross.y > 0.0) {
        p->turnDir = 1.0f;
    } else {
        p->turnDir = -1.0f;
    }
    p->turning = 1;
    fn_1_2AE4(p, 4);
}
#pragma optimization_level reset

#pragma optimization_level 4
void fn_1_40C8(M789PLAYER *p)
{
    fn_1_2AE4(p, 5);
}
#pragma optimization_level reset

#pragma optimization_level 4
void fn_1_40EC(M789PLAYER *p)
{
    fn_1_2AE4(p, 3);
}
#pragma optimization_level reset

s32 fn_1_4110(M789PLAYER *p)
{
    return p->hasBomb;
}

/* Put the bomb in the character's hand. */
#pragma optimization_level 4
void fn_1_4118(M789PLAYER *p, M789BOMB *bomb)
{
    Mtx m;

    p->hasBomb = 1;
    p->bomb = bomb;
    Hu3DModelHookSet(p->mdl, CharModelItemHookGet(p->charNo, 4, 0), bomb->mdl);
    fn_1_6308(bomb);
    mtxRot(m, 0.0f, 180.0f, 0.0f);
    Hu3DModelMtxSet(p->bomb->mdl, &m);
    bomb->pos.z = 0.0f;
    bomb->pos.y = 0.0f;
    bomb->pos.x = 0.0f;
    Hu3DModelPosSetV(bomb->mdl, &bomb->pos);
    M789_SFX_ADD(4, p->pos.x, p->pos.z);
}
#pragma optimization_level reset

/* Take the bomb out of the character's hand (it keeps the world position of the hand). */
#pragma optimization_level 4
void fn_1_4220(M789PLAYER *p)
{
    Mtx m2;
    Mtx m;

    PSMTXCopy(Hu3DData[p->bomb->mdl].mtx, m);
    Hu3DModelObjMtxGet(p->mdl, CharModelItemHookGet(p->charNo, 4, 0), m2);
    p->bomb->pos.x = m2[0][3];
    p->bomb->pos.y = m2[1][3];
    p->bomb->pos.z = m2[2][3];
    Hu3DModelPosSetV(p->bomb->mdl, &p->bomb->pos);
    m2[0][3] = 0.0f;
    m2[1][3] = 0.0f;
    m2[2][3] = 0.0f;
    PSMTXConcat(m, m2, m2);
    Hu3DModelMtxSet(p->bomb->mdl, &m2);
    p->bomb = NULL;
    p->hasBomb = 0;
    Hu3DModelHookObjReset(p->mdl, CharModelItemHookGet(p->charNo, 4, 0));
    M789_SFX_ADD(3, p->pos.x, p->pos.z);
}
#pragma optimization_level reset

/* Hand position of the character, sampled from the throw/catch motion. */
#pragma optimization_level 4
void fn_1_4370(M789PLAYER *p, Vec *out)
{
    Mtx m;
    HU3D_MODEL *model = &Hu3DData[p->mdl];
    f32 t = model->motWork.time;
    s16 mot = model->motId;

    if (model->motId == p->mot[11]) {
        Hu3DMotionExec(p->mdl, p->mot[11], 14.0f, 0);
    } else {
        Hu3DMotionExec(p->mdl, p->mot[8], 39.0f, 0);
    }
    Hu3DModelObjMtxGet(p->mdl, CharModelItemHookGet(p->charNo, 4, 0), m);
    out->x = m[0][3];
    out->y = m[1][3];
    out->z = m[2][3];
    Hu3DMotionExec(p->mdl, mot, t, 0);
}
#pragma optimization_level reset

/* Camera views (look from pos at target) used by the 5 camera modes. */
typedef struct M789View_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M789VIEW; /* size 0x24 */

OMCAMERAVIEW lbl_1_data_838[5] = {
    { { 0.0f, 150.0f, 150.0f }, { -30.0f, 0.0f, 0.0f }, 1100.0f },
    { { 0.0f, 150.0f, 150.0f }, { -30.0f, 0.0f, 0.0f }, 1100.0f },
    { { 0.0f, 150.0f, 150.0f }, { -30.0f, 0.0f, 0.0f }, 1100.0f },
    { { 0.0f, 150.0f, 150.0f }, { -30.0f, 0.0f, 0.0f }, 1100.0f },
    { { 0.0f, 150.0f, 150.0f }, { -30.0f, 0.0f, 0.0f }, 1100.0f },
};
M789VIEW lbl_1_data_8C4[5] = {
    { { 0.0f, 200.0f, 1050.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 150.0f, 150.0f } },
    { { 0.0f, 600.0f, 1000.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
    { { 0.0f, 420.0f, 690.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 50.0f, 0.0f } },
    { { 0.0f, 250.0f, 600.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 100.0f, 0.0f } },
    { { 0.0f, 200.0f, 630.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 120.0f, 0.0f } },
};

/* Sets the camera view for a mode (0: intro, 1: 8 players, 2: 5 players, 3: 2 players, 4: result). */
#pragma optimization_level 0
void fn_1_446C(s32 mode)
{
    M789CAMWORK *w = lbl_1_bss_258[0]->data;
    s32 j;
    Vec v;
    f32 mag;

    for (j = 0; j < 1; j++) {
        PSVECSubtract(&lbl_1_data_8C4[mode].target, &lbl_1_data_8C4[mode].pos, &v);
        mag = PSVECMag(&v);
        lbl_1_data_838[mode].zoom = mag;
        lbl_1_data_838[mode].center = lbl_1_data_8C4[mode].target;
        lbl_1_data_838[mode].rot.y = lbl_1_data_838[mode].rot.z = 0.0f;
        lbl_1_data_838[mode].rot.x = 57.295780181884766 * acos(v.z / mag) - 180.0;
        w->cam[j].zoom = CZoomM[j] = lbl_1_data_838[mode].zoom;
        w->cam[j].center = CenterM[j] = lbl_1_data_838[mode].center;
        w->cam[j].rot = CRotM[j] = lbl_1_data_838[mode].rot;
    }
}

/* Moves the camera to a view over time. */
#pragma optimization_level 0
void fn_1_46CC(s32 mode, s16 camMode, s16 frames)
{
    f32 mag;
    Vec v;

    PSVECSubtract(&lbl_1_data_8C4[mode].target, &lbl_1_data_8C4[mode].pos, &v);
    mag = PSVECMag(&v);
    lbl_1_data_838[mode].zoom = mag;
    lbl_1_data_838[mode].center = lbl_1_data_8C4[mode].target;
    lbl_1_data_838[mode].rot.y = lbl_1_data_838[mode].rot.z = 0.0f;
    lbl_1_data_838[mode].rot.x = 57.295780181884766 * acos(v.z / mag) - 180.0;
    omCameraViewMoveMulti(1, &lbl_1_data_838[mode], frames, camMode);
}

#pragma optimization_level 0
void fn_1_4828(void)
{
    M789CAMWORK *w;
    M789CAM *c;
    s32 i;

    lbl_1_bss_258[0] = omAddObjEx(lbl_1_bss_54, 32730, 0, 0, -1, omOutViewMulti);
    lbl_1_bss_258[0]->work[0] = 1;
    lbl_1_bss_258[0]->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M789CAMWORK), HU_MEMNUM_OVL);
    w = lbl_1_bss_258[0]->data;
    w->cam = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M789CAM), HU_MEMNUM_OVL);
    w->unk4 = w->unk6 = 0;
    w->cam->bit = 1;
    for (i = 0; i < 1; i++) {
        c = &w->cam[i];
        c->fov = 40.0f;
        c->near = 20.0f;
        c->far = 25000.0f;
        c->aspect = 1.2f;
        c->center = CenterM[i];
        c->rot = CRotM[i];
        c->zoom = CZoomM[i];
        c->vpNear = 0.0f;
        c->vpFar = 1.0f;
        if (i == 0) {
            c->vpX = 0.0f;
            c->vpY = 0.0f;
            c->vpW = 640.0f;
            c->vpH = 480.0f;
        } else {
            c->vpX = 0.0f;
            c->vpY = 0.0f;
            c->vpW = 0.0f;
            c->vpH = 0.0f;
        }
        Hu3DCameraCreate(c->bit);
        Hu3DCameraPerspectiveSet(c->bit, c->fov, c->near, c->far, c->aspect);
        Hu3DCameraViewportSet(c->bit, c->vpX, c->vpY, c->vpW, c->vpH, c->vpNear, c->vpFar);
        Hu3DCameraScissorSet(c->bit, (u32)c->vpX, (u32)c->vpY, (u32)c->vpW, (u32)c->vpH);
    }
}

/* Stage object init: arena models (set and boxes) with shadow maps. */
void fn_1_4AF0(OMOBJ *obj)
{
    s16 *mdl = lbl_1_bss_264->data;

    mdl[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA70000, HU_MEMNUM_OVL, HEAP_DATA));
    mdl[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA70001, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelShadowMapSet(mdl[0]);
    Hu3DModelShadowMapObjReset(mdl[0], "set01.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "drum01.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "drum02.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "drum03.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "drum04.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "drum05.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "drum06.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "drum07.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "spotlight.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "set02a.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "set02b.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "box01.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "box02.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "box03.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "box04.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "box05.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "box06.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "box07.obj");
    Hu3DModelShadowMapObjReset(mdl[0], "box08.obj");
    Hu3DModelShadowMapSet(mdl[1]);
    Hu3DModelShadowMapObjReset(mdl[1], "kumo.obj");
    Hu3DModelLayerSet(mdl[0], 0);
    Hu3DModelLayerSet(mdl[1], 0);
    Hu3DModelAttrSet(mdl[0], 0x40000002);
    Hu3DModelAttrSet(mdl[1], 0x40000002);
    Hu3DModelAttrSet(mdl[1], 1);
    obj->objFunc = fn_1_4D04;
}

/* Stage object: animates the stage motion per sequencer mode and round. */
#pragma optimization_level 0
void fn_1_4D04(OMOBJ *obj)
{
    s16 *mdl = obj->data;
    u32 mode = MgSeqModeGet();
    u32 frame = MgSeqFrameNoGet();
    s32 i;

    switch (mode) {
        case MGSEQ_MODE_FADEIN:
            if (frame == 60) {
                Hu3DModelAttrReset(mdl[0], 0x40000002);
                M789_SFX_ADD(0, 0.0f, 0.0f);
            } else if (frame == 139) {
                Hu3DModelAttrSet(mdl[0], 0x40000002);
            } else if (frame == 199) {
                M789PLAYER *p;
                Hu3DModelAttrReset(mdl[0], 0x40000002);
                Hu3DMotionTimeSet(mdl[0], 80.0f);
                M789_SFX_ADD(7, 0.0f, 0.0f);
                for (i = 0; i < 8; i++) {
                    p = lbl_1_bss_234[i]->data;
                    p->light = fn_1_5540(p->mdl);
                }
            }
            break;
        case MGSEQ_MODE_START_END:
            break;
        case MGSEQ_MODE_START:
        case MGSEQ_MODE_MAIN:
        case MGSEQ_MODE_FINISH:
            switch (lbl_1_bss_4C) {
                case 0:
                    if (Hu3DMotionTimeGet(mdl[0]) > 179.0) {
                        Hu3DMotionTimeSet(mdl[0], 179.0f);
                        Hu3DModelAttrSet(mdl[0], 0x40000002);
                    }
                    break;
                case 1:
                    if (Hu3DMotionTimeGet(mdl[0]) < 180.0) {
                        M789PLAYER *p;
                        M789_SFX_ADD(6, 0.0f, 0.0f);
                        Hu3DModelAttrReset(mdl[0], 0x40000002);
                        for (i = 0; i < 8; i++) {
                            p = lbl_1_bss_234[i]->data;
                            fn_1_5708(p->mdl, p->light);
                            p->light = fn_1_5624(p->mdl);
                        }
                    } else if (Hu3DMotionTimeGet(mdl[0]) > 299.0) {
                        Hu3DMotionTimeSet(mdl[0], 299.0f);
                        Hu3DModelAttrSet(mdl[0], 0x40000002);
                    }
                    break;
                case 2:
                    if (Hu3DMotionTimeGet(mdl[0]) < 300.0) {
                        M789PLAYER *p;
                        M789_SFX_ADD(6, 0.0f, 0.0f);
                        Hu3DModelAttrReset(mdl[0], 0x40000002);
                        for (i = 0; i < 8; i++) {
                            p = lbl_1_bss_234[i]->data;
                            fn_1_5708(p->mdl, p->light);
                            p->light = fn_1_5624(p->mdl);
                        }
                    } else if (Hu3DMotionTimeGet(mdl[0]) >= 509.0) {
                        Hu3DMotionTimeSet(mdl[0], 420.0f);
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_PREWIN: {
            f32 t = Hu3DMotionTimeGet(mdl[1]);
            if (frame == 60) {
                Hu3DModelAttrSet(mdl[0], 1);
                Hu3DModelAttrReset(mdl[1], 1);
            } else if (frame == 180) {
                Hu3DModelAttrReset(mdl[1], 0x40000002);
                Hu3DModelAttrSet(mdl[1], 0x40000001);
            }
            if (t >= Hu3DMotionMaxTimeGet(mdl[1]) - 1.0f) {
                Hu3DMotionTimeSet(mdl[1], 60.0f);
            }
            break;
        }
        case MGSEQ_MODE_WINNER:
        case MGSEQ_MODE_FADEOUT: {
            f32 t = Hu3DMotionTimeGet(mdl[1]);
            if (t >= Hu3DMotionMaxTimeGet(mdl[1]) - 1.0f) {
                Hu3DMotionTimeSet(mdl[1], 60.0f);
            }
            break;
        }
    }
}

/* Lights and shadow. */
#pragma optimization_level 0
void fn_1_52F4(void)
{
    lbl_1_bss_264 = omAddObjEx(lbl_1_bss_54, 101, 0, 0, -1, fn_1_4AF0);
    lbl_1_bss_264->data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    {
        Vec lightPos = { 0.0f, 1000.0f, 1000.0f };
        Vec lightDir = { 0.0f, -1.0f, -1.0f };
        Vec shPos;
        Vec shUp;
        Vec shTarget;

    Hu3DLighInit();
    lbl_1_bss_260 = Hu3DGLightCreate(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    Hu3DGLightPosAimSetV(lbl_1_bss_260, &lightPos, &lightDir);
    Hu3DGLightStaticSet(lbl_1_bss_260, 1);
    Hu3DGLightInfinitytSet(lbl_1_bss_260);
    Hu3DGLightColorSet(lbl_1_bss_260, 127, 127, 127, 255);
    shPos.x = 0.0f;
    shPos.y = 15000.0f;
    shPos.z = 0.0f;
    shUp.x = 0.0f;
    shUp.y = 1.0f;
    shUp.z = 0.0f;
    shTarget.x = 0.0f;
    shTarget.y = 0.0f;
    shTarget.z = 5.0f;
    Hu3DShadowCreate(5.0f, 8000.0f, 18000.0f);
    Hu3DShadowPosSet(&shPos, &shUp, &shTarget);
    Hu3DShadowTPLvlSet(0.4f);
    }
}

/* Per-model infinite light (gray). */
#pragma optimization_level 0
#pragma dont_inline on
s16 fn_1_5540(s16 mdl)
{
    Vec pos = { 0.0f, 1000.0f, 1000.0f };
    Vec dir = { 0.0f, -1.0f, -1.0f };
    GXColor col = { 0xC0, 0xC0, 0xC0, 0xFF };
    s32 id;

    id = Hu3DLLightCreateV(mdl, &pos, &dir, &col);
    Hu3DLLightPosAimSetV(mdl, id, &pos, &dir);
    Hu3DLLightInfinitytSet(mdl, id);
    Hu3DLLightStaticSet(mdl, id, 1);
    return id;
}
#pragma dont_inline reset

/* Per-model infinite light (dark). */
#pragma optimization_level 0
#pragma dont_inline on
s16 fn_1_5624(s16 mdl)
{
    Vec pos = { 0.0f, 1000.0f, 1000.0f };
    Vec dir = { 0.0f, -1.0f, -1.0f };
    GXColor col = { 0x28, 0x28, 0x28, 0xFF };
    s32 id;

    id = Hu3DLLightCreateV(mdl, &pos, &dir, &col);
    Hu3DLLightPosAimSetV(mdl, id, &pos, &dir);
    Hu3DLLightInfinitytSet(mdl, id);
    Hu3DLLightStaticSet(mdl, id, 1);
    return id;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_5708(s16 mdl, s16 light)
{
    Hu3DLLightKill(mdl, light);
}
#pragma dont_inline reset

/* Creates the bomb object. */
#pragma optimization_level 4
void fn_1_5738(void)
{
    M789BOMB *b;
    s32 i;

    lbl_1_bss_268[0] = omAddObjEx(lbl_1_bss_54, 102, 0, 0, -1, fn_1_5950);
    lbl_1_bss_268[0]->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M789BOMB), HU_MEMNUM_OVL);
    b = lbl_1_bss_268[0]->data;
    b->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA70002, HU_MEMNUM_OVL, HEAP_DATA));
    b->pos = lbl_1_data_A50;
    b->rot.z = 0.0f;
    b->rot.y = 0.0f;
    b->rot.x = 0.0f;
    Hu3DModelPosSetV(b->mdl, &b->pos);
    Hu3DModelRotSetV(b->mdl, &b->rot);
    Hu3DModelScaleSet(b->mdl, lbl_1_data_A64, lbl_1_data_A64, lbl_1_data_A64);
    for (i = 0; i < 2; i++) {
        b->mot[i] = Hu3DJointMotion(b->mdl, HuDataSelHeapReadNum(lbl_1_data_A5C[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    b->state = 0;
    Hu3DModelAttrSet(b->mdl, 0x40000001);
    b->sparkMdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA70006, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelHookSet(b->mdl, lbl_1_data_A68, b->sparkMdl);
    Hu3DModelAttrSet(b->sparkMdl, 0x40000001);
    b->blastMdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA70005, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSetV(b->blastMdl, &b->pos);
    Hu3DModelAttrSet(b->blastMdl, 0x40000002);
    Hu3DModelAttrSet(b->blastMdl, 1);
    Hu3DModelAttrReset(b->blastMdl, 0x40000001);
    fn_1_5540(b->mdl);
}
#pragma optimization_level reset

#pragma optimization_level 4
void fn_1_5950(OMOBJ *obj)
{
    M789BOMB *b = (M789BOMB *)obj->data;

    b->blastTimer = 0;
    b->blastMax = 240;
    b->tMax = 0;
    b->t = 0;
    b->moving = 0;
    b->turning = 0;
    b->time2 = 0;
    b->time1 = 0;
    b->timer = 0;
    obj->objFunc = fn_1_5990;
}
#pragma optimization_level reset

/* Bomb object: follows its path and rotation, shows the fuse state and the blast. */
#pragma optimization_level 4
void fn_1_5990(OMOBJ *obj)
{
    M789BOMB *b = obj->data;
    u32 mode = MgSeqModeGet();
    u32 frame = MgSeqFrameNoGet();

    if (fn_1_6220(b)) {
        fn_1_6308(b);
    }
    if (fn_1_5E38(b)) {
        fn_1_5F00(b);
    }
    switch (b->state) {
        case 0:
            Hu3DModelAttrReset(b->mdl, 1);
            Hu3DModelAttrReset(b->sparkMdl, 1);
            Hu3DMotionSpeedSet(b->sparkMdl, 1.0f);
            Hu3DModelScaleSet(b->sparkMdl, 1.0f, 1.0f, 1.0f);
            fn_1_5C24(b, 0);
            break;
        case 1:
            fn_1_5C24(b, 1);
            Hu3DMotionSpeedSet(b->sparkMdl, 1.25f);
            Hu3DModelScaleSet(b->sparkMdl, 1.0 / lbl_1_data_A64, 1.0 / lbl_1_data_A64, 1.0 / lbl_1_data_A64);
            break;
        case 2:
            if (b->blastTimer == 0) {
                Hu3DModelAttrSet(b->mdl, 1);
                Hu3DModelAttrSet(b->sparkMdl, 1);
                Hu3DMotionTimeSet(b->blastMdl, 0.0f);
                Hu3DModelAttrReset(b->blastMdl, 0x40000002);
                Hu3DModelAttrReset(b->blastMdl, 1);
                Hu3DModelPosSetV(b->mdl, &b->pos);
                Hu3DModelPosSetV(b->blastMdl, &b->pos);
                if (lbl_1_bss_4C == 0 && lbl_1_bss_8->slot != 3 && lbl_1_bss_8->slot != 4) {
                    Hu3DModelScaleSet(b->blastMdl, 1.4f, 1.4f, 1.4f);
                } else {
                    Hu3DModelScaleSet(b->blastMdl, 1.0f, 1.0f, 1.0f);
                }
                if (b->pos.z >= 0.0) {
                    Hu3DModelAttrSet(b->blastMdl, 0x400000);
                } else {
                    Hu3DModelAttrReset(b->blastMdl, 0x400000);
                }
            } else if (b->blastTimer >= b->blastMax) {
                Hu3DModelAttrSet(b->blastMdl, 0x40000002);
                Hu3DModelAttrSet(b->blastMdl, 1);
                Hu3DMotionTimeSet(b->blastMdl, 0.0f);
            }
            b->blastTimer++;
            break;
    }
}
#pragma optimization_level reset

#pragma optimization_level 4
void fn_1_5C24(M789BOMB *b, s32 i)
{
    if (b->curMot != b->mot[i]) {
        b->curMot = b->mot[i];
        Hu3DMotionSet(b->mdl, b->curMot);
    }
}
#pragma optimization_level reset

#pragma optimization_level 4
void fn_1_5C6C(M789BOMB *b, s32 i)
{
    if (b->curMot != b->mot[i]) {
        b->curMot = b->mot[i];
        Hu3DMotionShiftSet(b->mdl, b->curMot, 0.0f, 4.0f, 0x40000001);
    }
}
#pragma optimization_level reset

/* Start turning the bomb towards a point (quaternion slerp from the current orientation). */
#pragma optimization_level 4
void fn_1_5CD4(M789BOMB *b, Vec *target)
{
    Mtx m;
    Mtx m2;
    Vec v;
    f32 a;

    b->face = *target;
    b->turning = 1;
    b->qt = 0;
    b->qtMax = 30;
    PSMTXCopy(Hu3DData[b->mdl].mtx, m);
    m[0][3] = 0.0f;
    m[1][3] = 0.0f;
    m[2][3] = 0.0f;
    C_QUATMtx(&b->q0, m);
    PSVECSubtract(&b->face, &b->pos, &v);
    v.y = 0.0f;
    PSVECNormalize(&v, &v);
    if (v.z > 1.0f) {
        v.z = 1.0f;
    } else if (v.z < -1.0f) {
        v.z = -1.0f;
    }
    a = acos(v.z);
    if (v.x < 0.0f) {
        a = -a;
    }
    mtxRot(m2, 0.0f, 57.29577951308232 * a, 0.0f);
    C_QUATMtx(&b->q1, m2);
}
#pragma optimization_level reset

/* Advance the bomb turn. Returns 1 when done. */
#pragma optimization_level 4
s32 fn_1_5E38(M789BOMB *b)
{
    Quaternion q;
    Mtx m;

    if (b->turning == 0) {
        return 1;
    }
    if (b->qt > b->qtMax) {
        return 1;
    }
    C_QUATSlerp(&b->q0, &b->q1, &q, (f32)b->qt / (f32)b->qtMax);
    PSMTXQuat(m, &q);
    Hu3DModelMtxSet(b->mdl, &m);
    b->qt++;
    return 0;
}
#pragma optimization_level reset

void fn_1_5F00(M789BOMB *b)
{
    b->turning = 0;
}

/* Switch fuse state: 0 idle, 1 fast fuse, 2 explode. */
#pragma optimization_level 4
void fn_1_5F0C(M789BOMB *b, s32 state)
{
    if (b->state == state) {
        return;
    }
    switch (state) {
        case 0:
            b->blastTimer = 0;
            b->blastMax = 0;
            M789_SFX_ADD(2, b->pos.x, b->pos.z);
            break;
        case 1:
            b->blastTimer = 0;
            b->blastMax = 0;
            M789_SFX_ADD(2, b->pos.x, b->pos.z);
            break;
        case 2:
            b->blastTimer = 0;
            b->blastMax = 60;
            M789_SFX_ADD(5, b->pos.x, b->pos.z);
            Hu3DModelObjPosGet(lbl_1_bss_8->mdl, CharModelItemHookGet(lbl_1_bss_8->charNo, 4, 0), &b->pos);
            break;
    }
    b->state = state;
}
#pragma optimization_level reset

/* Start the bomb flying along a bezier path from `from` to `to`. */
#pragma optimization_level 4
void fn_1_60AC(M789BOMB *b, Vec *from, Vec *to, s32 frames)
{
    Vec v14;
    Vec v8;
    f32 mag;

    b->to = *to;
    b->bez0 = *from;
    b->bez3 = b->to;
    PSVECSubtract(&b->bez3, &b->bez0, &v8);
    mag = PSVECMag(&v8);
    PSVECNormalize(&v8, &v8);
    PSVECScale(&v8, &v14, mag / 3.0);
    PSVECAdd(&b->bez0, &v14, &b->bez1);
    b->bez1.y += 200.0;
    PSVECScale(&v8, &v14, (2.0 * mag) / 3.0);
    PSVECAdd(&b->bez0, &v14, &b->bez2);
    b->bez2.y += 200.0;
    b->t = 1;
    b->tMax = frames + 1;
    b->moving = 1;
}
#pragma optimization_level reset

/* Advance the bomb along its path. Returns 1 when done. */
#pragma optimization_level 4
s32 fn_1_6220(M789BOMB *b)
{
    Vec v;

    if (b->moving == 0) {
        return 1;
    }
    if (b->t > b->tMax) {
        return 1;
    }
    fn_1_A0(&b->bez0, &b->bez1, &b->bez2, &b->bez3, (f32)b->t / (f32)b->tMax, &v);
    b->pos = v;
    Hu3DModelPosSetV(b->mdl, &v);
    Hu3DModelPosSetV(b->blastMdl, &v);
    b->t++;
    return 0;
}
#pragma optimization_level reset

void fn_1_6308(M789BOMB *b)
{
    b->moving = 0;
}

/* Hook that draws the confetti particles. */
#pragma optimization_level 4
void fn_1_6314(HU3D_MODEL *model, Mtx mtx)
{
    extern char lbl_1_data_A88[];
    Mtx m;
    M789CONF *c;
    s32 i;
    s32 j;
    HSF_DATA *hsf;
    HSF_OBJECT *obj;
    HSF_MATERIAL *mat;
    f32 scale = 1.0f;

    Hu3DModelObjDrawInit();
    hsf = *(HSF_DATA **)((u8 *)Hu3DData + lbl_1_bss_270.mdl * 0x134 + 0xC4);
    obj = Hu3DModelObjPtrGet(lbl_1_bss_270.mdl, lbl_1_data_A88);
    for (i = 0; i < 300; i++) {
        c = &lbl_1_bss_27C[i];
        if (c->active != 0) {
            mtxRot(m, c->rot.x, c->rot.y, c->rot.z);
            mtxTransCat(m, c->pos.x, c->pos.y, c->pos.z);
            PSMTXConcat(mtx, m, m);
            Hu3DModelObjPtrDraw(lbl_1_bss_270.mdl, obj, m);
            for (j = 0, mat = hsf->material; j < hsf->materialNum; j++, mat++) {
                mat->color[0] = (u8)((f32)c->col[0] * scale);
                mat->color[1] = (u8)((f32)c->col[1] * scale);
                mat->color[2] = (u8)((f32)c->col[2] * scale);
            }
        }
    }
}
#pragma optimization_level reset

/* Falling confetti update. */
#pragma optimization_level 4
void fn_1_64A8(void)
{
    s32 i;

    if (lbl_1_bss_270.count != 0) {
        for (i = 0; i < 300; i++) {
            if (lbl_1_bss_27C[i].active != 0) {
                if (lbl_1_bss_27C[i].landed == 0) {
                    PSVECAdd(&lbl_1_bss_27C[i].pos, &lbl_1_bss_27C[i].vel, &lbl_1_bss_27C[i].pos);
                    PSVECAdd(&lbl_1_bss_27C[i].rot, &lbl_1_bss_27C[i].rotVel, &lbl_1_bss_27C[i].rot);
                }
                if (lbl_1_bss_27C[i].pos.y <= lbl_1_bss_270.floorY) {
                    lbl_1_bss_27C[i].pos.y = lbl_1_bss_270.floorY;
                    lbl_1_bss_27C[i].rot.x = -90.0f;
                    lbl_1_bss_27C[i].rot.z = 0.0f;
                    lbl_1_bss_27C[i].landed = 1;
                }
            }
        }
    }
}
#pragma optimization_level reset

#pragma optimization_level 4
void fn_1_6584(void)
{
    s32 i;

    lbl_1_bss_270.mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xBF0017, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(lbl_1_bss_270.mdl, 1);
    Hu3DModelAttrSet(lbl_1_bss_270.mdl, 1);
    lbl_1_bss_270.hookMdl = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)fn_1_6314);
    Hu3DModelCameraSet(lbl_1_bss_270.hookMdl, 1);
    Hu3DModelLayerSet(lbl_1_bss_270.hookMdl, 1);
    lbl_1_bss_270.floorY = 1.0f;
    lbl_1_bss_270.count = 0;
    for (i = 0; i < M789_CONF_NUM; i++) {
        lbl_1_bss_27C[i].active = 0;
        lbl_1_bss_27C[i].landed = 0;
    }
}
#pragma optimization_level reset

void fn_1_66CC(void)
{
    Hu3DModelKill(lbl_1_bss_270.mdl);
    Hu3DModelKill(lbl_1_bss_270.hookMdl);
}

/* Spawns `num` confetti particles around a point. */
#pragma optimization_level 4
void fn_1_6708(Vec *center, s32 num)
{
    s32 i;
    s32 n;
    M789CONF *c;
    f32 r;
    double radA;
    double radB;
    f32 angA;
    f32 angB;

    n = 0;
    for (i = 0; i < 300; i++) {
        c = &lbl_1_bss_27C[i];
        if (n == num) {
            break;
        }
        if (c->active == 0) {
            c->active = 1;
            n++;
            lbl_1_bss_270.count++;
            r = (f32)(u32)frandmod(30000) / 100.0f;
            angA = (u32)frandmod(360);
            angB = (u32)frandmod(360);
            radA = (3.141592653589793 * angA) / 180.0;
            c->pos.x = center->x + r * (sin(radB = (3.141592653589793 * angB) / 180.0) * cos(radA));
            c->pos.y = center->y + r * -sin(radA);
            c->pos.z = center->z + r * (cos(radB) * cos(radA));
            c->vel.x = 0.8f * (((f32)(u32)frandmod(201) - 100.0) / 100.0);
            c->vel.y = -6.5f * ((f32)(u32)frandmod(100) / 100.0f);
            if (c->vel.y > -2.6000001f) {
                c->vel.y = -2.6000001f;
            }
            c->vel.z = 0.5 * (((f32)(u32)frandmod(201) - 100.0) / 100.0);
            c->rot.z = 0.0f;
            c->rot.y = 0.0f;
            c->rot.x = 0.0f;
            c->rotVel.x = 14.0 * (((f32)(u32)frandmod(201) - 100.0) / 100.0);
            c->rotVel.y = 14.0 * (((f32)(u32)frandmod(201) - 100.0) / 100.0);
            c->rotVel.z = 14.0 * (((f32)(u32)frandmod(201) - 100.0) / 100.0);
            c->col[0] = frandmod(192) + 64;
            c->col[1] = frandmod(192) + 64;
            c->col[2] = frandmod(192) + 64;
            c->col[3] = 255;
            c->unk3C = 0;
        }
    }
}
#pragma optimization_level reset

Vec lbl_1_data_A50 = { 0.0f, 1000.0f, 0.0f };
s32 lbl_1_data_A5C[2] = { 0xA70003, 0xA70004 };
f32 lbl_1_data_A64 = 0.6f;
char lbl_1_data_A68[16] = "itemhook_C";
GXColor lbl_1_data_A78[4] = { { 0xFF, 0x40, 0x40, 0xFF }, { 0xFF, 0xFF, 0x00, 0xFF }, { 0x00, 0x80, 0xFF, 0xFF },
    { 0x40, 0xFF, 0x40, 0xFF } };
