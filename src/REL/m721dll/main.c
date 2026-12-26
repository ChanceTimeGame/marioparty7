#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/pad.h"
#include "game/sprite.h"

/*
 * m721: 1 vs 3 on a stage of three lanes of sliding platform segments (10 per lane, lane 1 runs the other way).
 * The player of group 0 (the "solo") stands on the lanes and jumps from segment to segment; the other three
 * (the "chasers") are knocked out when they fall (ground attribute 0x200) and each knock-out bumps game->state.
 * Props ("fx", 24 of them) spawn on decorated segments, wander or chase a chaser and fall again.
 * state == 3 (all three chasers out) means the solo wins; running out of time (30 s) means the chasers win.
 * All state lives in one struct (lbl_1_bss_8) that every routine takes as its first argument.
 * Work structs and field names are guesses from use.
 */

extern void OSReport(const char *fmt, ...);
extern s16 print8(s16 x, s16 y, f32 scale, const char *fmt, ...);
extern s32 fontcolor;
s32 fn_1_6AD8(s32 se, s16 model, s16 cam);


#define M721_ATTR_MODEL_A 0x40000001
#define M721_ATTR_MODEL_B 0x40000002

/* Wraps an angle into [-180, 180). */
#define M721_ANG_NORM(a) \
    do { \
        while ((a) >= 180.0f) { \
            (a) -= 360.0f; \
        } \
        while ((a) < -180.0f) { \
            (a) += 360.0f; \
        } \
    } while (0)

typedef struct M721Player_s M721PLAYER;
typedef struct M721Com_s M721COM;
typedef struct M721Game_s M721GAME;

/* A nearby thing the chaser AI has to steer around. */
typedef struct M721Threat_s {
    /* 0x0 */ f32 dist;
    /* 0x4 */ f32 ang;
} M721THREAT;

/* AI brain / stick source for one player (0x214). */
struct M721Com_s {
    /* 0x000 */ s32 iscom;
    /* 0x004 */ s32 dif;
    /* 0x008 */ M721PLAYER *player;
    /* 0x00C */ Vec pos[4];
    /* 0x03C */ f32 dist[4];
    /* 0x04C */ s32 unk4C;
    /* 0x050 */ s32 unk50;
    /* 0x054 */ s32 unk54;
    /* 0x058 */ s32 unk58;
    /* 0x05C */ s32 unk5C;
    /* 0x060 */ s32 mode;
    /* 0x064 */ s32 sub;
    /* 0x068 */ s16 unk68;
    /* 0x06C */ M721THREAT fxThr[24];
    /* 0x12C */ s16 fxId[24];
    /* 0x15C */ s32 fxCount;
    /* 0x160 */ f32 fxRadius;
    /* 0x164 */ M721THREAT nearThr[2];
    /* 0x174 */ s32 nearCount;
    /* 0x178 */ f32 nearRadius;
    /* 0x17C */ M721THREAT spotThr[3];
    /* 0x194 */ s32 spotCount;
    /* 0x198 */ f32 spotRadius;
    /* 0x19C */ u16 wall;
    /* 0x19E */ s16 order[4];
    /* 0x1A6 */ u8 unk1A6[0x1C0 - 0x1A6];
    /* 0x1C0 */ f32 orderDist[4];
    /* 0x1D0 */ u8 unk1D0[0x200 - 0x1D0];
    /* 0x200 */ s32 orderCount;
    /* 0x204 */ s32 stkX;
    /* 0x208 */ s32 stkY;
    /* 0x20C */ s32 btnDown;
    /* 0x210 */ s32 btn;
}; /* size 0x214 */

/* Per-player work (0x4C). */
struct M721Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 no;
    /* 0x06 */ s16 charNo;
    /* 0x08 */ s16 model;
    /* 0x0A */ s16 motion[6];
    /* 0x16 */ u8 unk16[2];
    /* 0x18 */ s32 padNo;
    /* 0x1C */ MGPLAYERFUNC savedFunc;
    /* 0x20 */ M721COM *com;
    /* 0x24 */ s32 out; /* -1 when knocked out */
    /* 0x28 */ s16 lane; /* lane the player stands on */
    /* 0x2A */ u8 unk2A[2];
    /* 0x2C */ s32 phase; /* knock-out animation step */
    /* 0x30 */ s32 timer;
    /* 0x34 */ Vec from;
    /* 0x40 */ Vec to;
};

/* One lane of segments (0x54). */
typedef struct M721Lane_s M721LANE;
/* One platform segment (0x24). */
typedef struct M721Seg_s {
    /* 0x00 */ u16 flags; /* 2 anim, 4 has deco, 8 follow, 0x10 timer */
    /* 0x02 */ u16 id;
    /* 0x04 */ M721LANE *lane;
    /* 0x08 */ s16 mdl[4];
    /* 0x10 */ f32 pos;
    /* 0x14 */ Vec world;
    /* 0x20 */ u16 deco;
    /* 0x22 */ u16 timer;
} M721SEG;

struct M721Lane_s {
    /* 0x00 */ u16 idx;
    /* 0x04 */ f32 x;
    /* 0x08 */ f32 y;
    /* 0x0C */ f32 z;
    /* 0x10 */ Vec ofs;
    /* 0x1C */ f32 speed;
    /* 0x20 */ f32 dir;
    /* 0x24 */ f32 phase;
    /* 0x28 */ M721SEG *seg[10];
    /* 0x50 */ s32 wrap;
}; /* size 0x54 */

/* Effect object (0x28): a three-model prop that can be launched at the solo player. */
typedef struct M721Fx_s {
    /* 0x00 */ s16 id;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ MGACTOR *actor; /* collision body while standing */
    /* 0x08 */ MGACTOR *actor2; /* collision body while falling */
    /* 0x0C */ s16 mdl[3];
    /* 0x12 */ u8 unk12[0x14 - 0x12];
    /* 0x14 */ M721SEG *seg;
    /* 0x18 */ u16 state; /* 0 = free */
    /* 0x1A */ u16 unk1A;
    /* 0x1C */ u16 unk1C;
    /* 0x1E */ s16 target;
    /* 0x20 */ f32 ang;
    /* 0x24 */ u16 flags;
    /* 0x26 */ s16 unk26;
} M721FX; /* size 0x28 */

typedef struct M721Spot_s {
    /* 0x00 */ s16 id;
    /* 0x04 */ Vec pos;
} M721SPOT; /* size 0x10 */

typedef struct M721Seq_s {
    /* 0x00 */ s32 timer;
    /* 0x04 */ s32 step;
    /* 0x08 */ s32 sub;
    /* 0x0C */ s32 flag;
    /* 0x10 */ Vec rot[4];
} M721SEQ; /* size 0x40 */

struct M721Game_s {
    /* 0x0000 */ HUPROCESS *objman;
    /* 0x0004 */ M721PLAYER players[4];
    /* 0x0134 */ M721PLAYER *solo;
    /* 0x0138 */ M721PLAYER *chaser[3];
    /* 0x0144 */ M721FX fx[24];
    /* 0x0504 */ M721LANE lane[3];
    /* 0x0600 */ M721SEG seg[30];
    /* 0x0A38 */ M721SPOT spot[3];
    /* 0x0A68 */ s16 hookOn;
    /* 0x0A6C */ s32 hookWait;
    /* 0x0A70 */ s16 hookMdl[3];
    /* 0x0A78 */ HUPROCESS *hookPrc;
    /* 0x0A7C */ M721SEQ seq;
    /* 0x0ABC */ M721COM com[4];
    /* 0x130C */ s32 state;
    /* 0x1310 */ s16 light;
    /* 0x1314 */ Vec lightPos;
    /* 0x1320 */ Vec lightDir;
    /* 0x132C */ GXColor lightCol;
    /* 0x1330 */ OMCAMERAVIEW cam;
    /* 0x134C */ s16 models[12];
    /* 0x1364 */ u8 unk1364[0x1394 - 0x1364];
    /* 0x1394 */ s16 motion[4];
    /* 0x139C */ s16 colMdl[3];
    /* 0x13A2 */ u8 pad13A2[2];
}; /* size 0x13A4 */

void fn_1_D8(s16 mode, s16 frame);
void fn_1_18C(s16 mode, s16 frame);
void fn_1_96C(s16 mode, s16 frame);
void fn_1_A74(s16 mode, s16 frame);
void fn_1_AD4(s16 mode, s16 frame);
void fn_1_C68(s16 mode, s16 frame);
void fn_1_15F4(s16 mode, s16 frame);
void fn_1_1748(s16 mode, s16 frame);
void fn_1_174C(s16 mode, s16 frame);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 30, MGTIMER_POS_RIGHT, fn_1_D8, fn_1_18C, fn_1_96C, fn_1_A74, fn_1_AD4, fn_1_C68, fn_1_15F4, fn_1_1748,
          fn_1_174C };
s32 lbl_1_data_48[12] = { 0x630000, 0x630001, 0x630002, 0x630003, 0x630004, 0x630005, 0x630006, 0x630007, 0x63000E,
    0x630013, 0x630014, 0x630015 };
u32 lbl_1_data_A4[6] = { 0xB00000, 0xB0001F, 0xAA0031, 0xB00018, 0xAA0035, 0xB00001 };

/* Bss, declared in reverse so it is emitted in address order. */
M721GAME lbl_1_bss_8;
s32 lbl_1_bss_4;
s32 lbl_1_bss_0;

void fn_1_1780(M721GAME *game);
void fn_1_1C9C(M721GAME *game);
void fn_1_1DCC(M721GAME *game);
void fn_1_1FC0(M721GAME *game);
M721LANE *fn_1_20EC(M721GAME *game, s32 idx);
M721SEG *fn_1_22B4(M721GAME *game, M721LANE *lane, s32 j);
void fn_1_24F0(M721GAME *game);
void fn_1_26D4(M721GAME *game);
void fn_1_278C(M721GAME *game);
void fn_1_2B10(M721GAME *game);
void fn_1_2C34(M721GAME *game);
void fn_1_2CE4(void);
s32 fn_1_2E4C(COL_NARROW_PARAM *self, COL_NARROW_PARAM *other);
void fn_1_2EF4(M721GAME *game);
void fn_1_34E4(M721GAME *game);
void fn_1_38C0(M721GAME *game);
void fn_1_384C(MGPLAYER *player);
void fn_1_3AF4(M721GAME *game);
void fn_1_3C0C(M721GAME *game, M721SEG *seg);
void fn_1_4504(M721GAME *game, M721FX *fx);
void fn_1_58A8(M721GAME *game);
void fn_1_71AC(M721GAME *game, M721COM *com);
s32 fn_1_9110(M721GAME *game, M721COM *com, f32 radius);
s32 fn_1_9360(M721GAME *game, M721COM *com, f32 radius);
s32 fn_1_9540(M721GAME *game, M721COM *com, f32 radius);
u16 fn_1_96D0(M721GAME *game, M721COM *com);
s32 fn_1_9F8C(M721GAME *game, M721COM *com, f32 ang, f32 *out);
s32 fn_1_A338(M721GAME *game, M721COM *com, f32 ang, f32 *out);
s32 fn_1_A7CC(M721GAME *game, M721COM *com, f32 ang, f32 *out);
void fn_1_9044(M721COM *com, f32 ang);
Vec fn_1_87F4(M721GAME *game, M721COM *com, s16 idx);
void fn_1_8580(M721GAME *game, M721COM *com);
void fn_1_73D4(M721GAME *game, M721COM *com);
void fn_1_7800(M721GAME *game, M721COM *com);
void fn_1_7B28(M721GAME *game, M721COM *com);
void fn_1_7D44(M721GAME *game, M721COM *com);
void fn_1_8158(M721GAME *game, M721COM *com);
s16 fn_1_871C(M721GAME *game, M721COM *com, s32 deco);
s32 fn_1_8A60(M721GAME *game, s16 idx);
void fn_1_7208(M721GAME *game, M721COM *com);
void fn_1_8BCC(M721GAME *game, M721COM *com);
void fn_1_3740(M721GAME *game);
void fn_1_3AD0(M721GAME *game, M721PLAYER *player);
void fn_1_9104(M721COM *com, s32 x, s32 y);
f32 fn_1_89A0(M721GAME *game, M721COM *com, Vec *target, f32 *ang);
void fn_1_8AE0(M721GAME *game, M721COM *com);
void fn_1_6EB0(M721GAME *game);
f32 fn_1_62D4(s32 a, s32 b);
f32 fn_1_63DC(s32 a, s32 b);
f32 fn_1_647C(s32 a, s32 b);
Vec fn_1_653C(f32 t, Vec *a, Vec *b);

#pragma dont_inline on
void ObjectSetup(void)
{
    lbl_1_bss_8.objman = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_0);
}
#pragma dont_inline reset

/* Mode 0: build everything. */
void fn_1_D8(s16 mode, s16 frame)
{
    M721GAME *game = &lbl_1_bss_8;
    s32 i;

    fn_1_1780(game);
    fn_1_1C9C(game);
    fn_1_1DCC(game);
    fn_1_1FC0(game);
    fn_1_2EF4(game);
    fn_1_3AF4(game);
    for (i = 0; i < 4; i++) {
        MgPlayerAttrSet(game->players[i].mg, 1);
    }
    game->seq.step = 0;
    game->seq.timer = 0;
    lbl_1_bss_4 = -1;
    MgActorExec();
    MgSeqModeNext();
}

/* Mode 1: fade-in. Intro: the solo player is held, the camera pans over the field, lanes start moving. */
void fn_1_18C(s16 mode, s16 frame)
{
    M721GAME *game = &lbl_1_bss_8;
    M721SEQ *seq = &game->seq;
    Vec eye[3];
    Vec at[3];
    Vec dir;
    Vec axisX = { 1.0f, 0.0f, 0.0f };
    Vec axisY = { 0.0f, 1.0f, 0.0f };
    s32 i;

    switch (seq->step) {
        case 0:
            if (seq->timer == 0) {
                MgSeqModeChangeOff();
            }
            if (seq->timer++ > 60) {
                seq->step++;
                seq->timer = 0;
            }
            break;
        case 1:
            if (seq->timer == 0) {
                MgPlayerAttrReset(game->solo->mg, 1);
            }
            if (seq->timer < 5) {
                MgPlayerPadSet(game->solo->mg, 0, 0, 0x100, 0x100);
            } else if (seq->timer < 14) {
                MgPlayerPadSet(game->solo->mg, 0, 0, 0, 0);
            }
            if (seq->timer == 14) {
                MgPlayerPadSet(game->solo->mg, 0, 0, 0x100, 0);
                seq->step++;
                seq->timer = 0;
            } else {
                seq->timer++;
            }
            break;
        case 2:
            if (seq->timer == 0) {
                MgPlayerPadSet(game->solo->mg, 0, 0, 0, 0);
                MgPlayerAttrSet(game->solo->mg, 1);
            }
            seq->timer++;
            fn_1_38C0(game);
            fn_1_278C(game);
            fn_1_58A8(game);
            if (game->fx[0].state == 6) {
                Hu3DModelAttrReset(game->models[3], M721_ATTR_MODEL_B);
                Hu3DModelAttrReset(game->models[3], M721_ATTR_MODEL_A);
                Hu3DModelAttrReset(game->models[0], M721_ATTR_MODEL_B);
                Hu3DModelAttrSet(game->models[0], M721_ATTR_MODEL_A);
                Hu3DModelAttrReset(game->models[2], M721_ATTR_MODEL_B);
                Hu3DModelAttrSet(game->models[2], M721_ATTR_MODEL_A);
                HuAudFXPlay(0x595);
                seq->step++;
                seq->timer = 0;
            }
            break;
        case 3: {
            {
                Vec init = { 0.0f, 945.0f, 2380.0f };
                Vec *p = &init;

                eye[0] = *p;
            }
            {
                Vec init = { 0.0f, 655.0f, 0.0f };
                Vec *p = &init;

                at[0] = *p;
            }
            {
                Vec init = { 0.0f, 2255.0f, 4255.0f };
                Vec *p = &init;

                eye[1] = *p;
            }
            {
                Vec init = { 0.0f, 365.0f, 0.0f };
                Vec *p = &init;

                at[1] = *p;
            }
            eye[2] = fn_1_653C(fn_1_647C(seq->timer, 60), &eye[0], &eye[1]);
            at[2] = fn_1_653C(fn_1_647C(seq->timer, 60), &at[0], &at[1]);
            PSVECSubtract(&eye[2], &at[2], &dir);
            game->cam.zoom = PSVECMag(&dir);
            PSVECNormalize(&dir, &dir);
            game->cam.center = at[2];
            game->cam.rot.x = 180.0f * acosf(PSVECDotProduct(&axisY, &dir)) / M_PI - 90.0;
            game->cam.rot.y = 180.0f * acosf(PSVECDotProduct(&axisX, &dir)) / M_PI - 90.0;
            game->cam.rot.z = 0.0f;
            omCameraViewSetMulti(3, &game->cam);
            fn_1_278C(game);
            fn_1_58A8(game);
            if (seq->timer++ > 60) {
                seq->step++;
                seq->timer = 0;
            }
            break;
        }
        case 4:
            fn_1_278C(game);
            fn_1_58A8(game);
            if (seq->timer == 0) {
                game->lane[0].speed = 17.777779f;
                game->lane[2].speed = 17.777779f;
                lbl_1_bss_0 = HuAudFXPlay(0x59a);
            }
            if (seq->timer++ >= 90) {
                game->lane[0].speed = 0.0f;
                game->lane[2].speed = 0.0f;
                seq->step++;
                seq->timer = 0;
                HuAudFXStop(lbl_1_bss_0);
            }
            if (seq->flag != 0) {
                for (i = 0; i < 3; i++) {
                    if (Hu3DMotionEndCheck(game->chaser[i]->model) == 1) {
                        if (game->chaser[i]->motion[0] != Hu3DMotionIDGet(game->chaser[i]->model)) {
                            CharMotionShiftSet(game->chaser[i]->charNo, game->chaser[i]->motion[0], 0.0f, 8.0f,
                                M721_ATTR_MODEL_A);
                        }
                    }
                }
            }
            if (game->fx[0].state == 5 && seq->flag == 0) {
                for (i = 0; i < 3; i++) {
                    CharMotionShiftSet(game->chaser[i]->charNo, game->chaser[i]->motion[3], 0.0f, 8.0f, 0);
                    omVibrate(game->chaser[i]->no, 20, 7, 3);
                }
                seq->flag = 1;
            }
            break;
        case 5:
        case 99:
            seq->timer = 90;
            seq->step = 0;
            MgSeqModeChangeOn();
            MgSeqModeNext();
            break;
    }
    if (seq->step == 1 || seq->step == 2 || seq->step == 3) {
        MgActorExec();
    }
    fn_1_6EB0(game);
}

/* Mode 2: start. Plays the BGM, releases the players and begins the lane sound. */
void fn_1_96C(s16 mode, s16 frame)
{
    M721GAME *game = &lbl_1_bss_8;
    M721SEQ *seq = &game->seq;
    s32 i;

    if (lbl_1_bss_4 == -1) {
        lbl_1_bss_4 = HuAudBGMPlay(0x34);
    }
    if (seq->timer != 0) {
        seq->timer--;
        if (seq->timer == 0) {
            for (i = 0; i < 4; i++) {
                MgPlayerAttrReset(game->players[i].mg, 1);
            }
            game->lane[0].speed = 4.1666665f;
            game->lane[1].speed = 4.1666665f;
            game->lane[2].speed = 4.1666665f;
            fn_1_2C34(game);
            lbl_1_bss_0 = HuAudFXPlay(0x599);
        }
    }
    fn_1_6EB0(game);
}

/* Mode 3: main. Ends when the state becomes 3. */
void fn_1_A74(s16 mode, s16 frame)
{
    M721GAME *game = &lbl_1_bss_8;

    fn_1_278C(game);
    fn_1_34E4(game);
    fn_1_58A8(game);
    if (game->state == 3) {
        MgSeqModeNext();
    }
    MgActorExec();
    fn_1_6EB0(game);
}

/* Mode 4: finish. Freezes everything and flushes the effect objects. */
void fn_1_AD4(s16 mode, s16 frame)
{
    M721GAME *game = &lbl_1_bss_8;
    s32 i;
    M721SEQ *seq = &game->seq;

    if (lbl_1_bss_4 != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_4, 1000);
        lbl_1_bss_4 = -1;
    }
    for (i = 0; i < 4; i++) {
        MgPlayerAttrSet(game->players[i].mg, 1);
    }
    game->lane[0].speed = 0.0f;
    game->lane[1].speed = 0.0f;
    game->lane[2].speed = 0.0f;
    HuAudFXStop(lbl_1_bss_0);
    for (i = 0; i < 24; i++) {
        u16 state = game->fx[i].state;

        if (state == 2 || state == 3 || state == 1 || state == 4) {
            fn_1_4504(game, &game->fx[i]);
            game->fx[i].state = 5;
        }
    }
    seq->timer = 0;
    seq->step = 0;
    fn_1_278C(game);
    fn_1_34E4(game);
    fn_1_58A8(game);
    MgActorExec();
    MgSeqModeNext();
    fn_1_6EB0(game);
}

/* Mode 5: pre-win. Poses the players, then ends the round. state 3 = the solo player reached the goal. */
void fn_1_C68(s16 mode, s16 frame)
{
    M721GAME *game = &lbl_1_bss_8;
    M721SEQ *seq = &game->seq;
    s16 winners[3] = { -1, -1, -1 };
    Vec eye[3];
    Vec at[3];
    Vec pos;
    Vec dir;
    Vec axisX = { 1.0f, 0.0f, 0.0f };
    Vec axisY = { 0.0f, 1.0f, 0.0f };
    s32 i;
    f32 t;

    switch (seq->step) {
        case 0:
            if (game->state < 3) {
                MgSeqModeChangeOff();
                seq->step = 2;
            } else {
                seq->step = 6;
                seq->timer = 120;
            }
            break;
        case 2:
            seq->step = 3;
            for (i = 0; i < 4; i++) {
                if (game->players[i].out == 0 && game->players[i].mg->mode != 0) {
                    seq->step = 2;
                    break;
                }
            }
            break;
        case 3:
            MgPlayerColDisable(game->solo->mg->actor);
            MgPlayerColDisable(game->chaser[0]->mg->actor);
            MgPlayerColDisable(game->chaser[1]->mg->actor);
            MgPlayerColDisable(game->chaser[2]->mg->actor);
            for (i = 0; i < 4; i++) {
                Hu3DModelRotGet(game->players[i].model, &seq->rot[i]);
                if (game->players[i].out == 0 && !(fabs(seq->rot[i].y) < 3.0)) {
                    CharMotionShiftSet(game->players[i].charNo, game->players[i].motion[5], 0.0f, 8.0f,
                        M721_ATTR_MODEL_A);
                }
            }
            seq->timer = 0;
            seq->step++;
            /* fallthrough */
        case 4:
            t = fn_1_647C(seq->timer, 30);
            for (i = 0; i < 4; i++) {
                if (game->players[i].out == 0) {
                    Hu3DModelRotSet(game->players[i].model, 0.0f, seq->rot[i].y - seq->rot[i].y * t, 0.0f);
                }
            }
            seq->timer++;
            if (seq->timer > 30) {
                seq->step++;
            }
            break;
        case 5:
            for (i = 0; i < 4; i++) {
                if (game->players[i].out == 0 && !(fabs(seq->rot[i].y) < 3.0)) {
                    CharMotionShiftSet(game->players[i].charNo, game->players[i].motion[0], 0.0f, 8.0f,
                        M721_ATTR_MODEL_A);
                }
            }
            MgSeqModeChangeOn();
            seq->timer = 90;
            seq->step++;
            break;
        case 6:
            seq->timer--;
            if (seq->timer == 0) {
                seq->step = 7;
                seq->sub = 1;
            }
            break;
        case 7:
            break;
    }
    if (seq->step < 7) {
        fn_1_278C(game);
        fn_1_34E4(game);
        fn_1_58A8(game);
        MgActorExec();
        return;
    }
    if (game->state == 3) {
        switch (seq->sub) {
            case 1:
                MgSeqModeChangeOff();
                MgPlayerComStkOn(game->solo->mg);
                seq->sub++;
                MgActorExec();
                break;
            case 2: {
                MgActorPosGet(game->solo->mg->actor, &pos);
                pos.x = 0.0f;
                pos.z = 0.0f;
                if (MgActorVecChase(game->solo->mg, &pos, 10.0f, 5.0f) == 1) {
                    seq->timer = 0;
                    seq->sub++;
                }
                MgActorExec();
                break;
            }
            case 3: {
                if (seq->timer == 0) {
                    Hu3DModelRotSet(game->solo->model, 0.0f, 0.0f, 0.0f);
                }
                seq->timer++;
                {
                    Vec init = { 0.0f, 2255.0f, 4255.0f };
                    Vec *p = &init;

                    eye[0] = *p;
                }
                {
                    Vec init = { 0.0f, 365.0f, 0.0f };
                    Vec *p = &init;

                    at[0] = *p;
                }
                {
                    Vec init = { 0.0f, 1135.0f, 1795.0f };
                    Vec *p = &init;

                    eye[1] = *p;
                }
                {
                    Vec init = { 0.0f, 715.0f, 0.0f };
                    Vec *p = &init;

                    at[1] = *p;
                }
                eye[2] = fn_1_653C(fn_1_647C(seq->timer, 30), &eye[0], &eye[1]);
                at[2] = fn_1_653C(fn_1_647C(seq->timer, 30), &at[0], &at[1]);
                PSVECSubtract(&eye[2], &at[2], &dir);
                game->cam.zoom = PSVECMag(&dir);
                PSVECNormalize(&dir, &dir);
                game->cam.center = at[2];
                game->cam.rot.x = 180.0f * acosf(PSVECDotProduct(&axisY, &dir)) / M_PI - 90.0;
                game->cam.rot.y = 180.0f * acosf(PSVECDotProduct(&axisX, &dir)) / M_PI - 90.0;
                game->cam.rot.z = 0.0f;
                omCameraViewSetMulti(3, &game->cam);
                if (seq->timer == 30) {
                    seq->sub++;
                }
                break;
            }
            case 4: {
                s32 soloNo;

                seq->step = 0;
                MgSeqWinSet(game->solo->charNo, -1, -1, -1);
                soloNo = game->solo->no;
                if (_CheckFlag(0x10010) == 0) {
                    GwPlayer[soloNo].mgCoinBonus = 10;
                }
                MgSeqModeChangeOn();
                MgSeqModeNext();
                break;
            }
        }
    } else {
        s32 no0;
        s32 no1;
        s32 no2;

        seq->step = 0;
        MgSeqWinSet(game->chaser[0]->charNo, game->chaser[1]->charNo, game->chaser[2]->charNo, -1);
        no0 = game->chaser[0]->no;
        if (_CheckFlag(0x10010) == 0) {
            GwPlayer[no0].mgCoinBonus = 10;
        }
        no1 = game->chaser[1]->no;
        if (_CheckFlag(0x10010) == 0) {
            GwPlayer[no1].mgCoinBonus = 10;
        }
        no2 = game->chaser[2]->no;
        if (_CheckFlag(0x10010) == 0) {
            GwPlayer[no2].mgCoinBonus = 10;
        }
        MgSeqModeNext();
    }
    fn_1_6EB0(game);
}

/* Mode 6: winner. Plays the win/lose motions. */
void fn_1_15F4(s16 mode, s16 frame)
{
    M721GAME *game = &lbl_1_bss_8;
    M721SEQ *seq = &game->seq;
    s32 i;

    if (game->state == 3) {
        if (seq->step == 0) {
            CharMotionShiftSet(game->solo->charNo, game->solo->motion[1], 0.0f, 8.0f, 0);
            seq->step++;
        }
    } else if (seq->step == 0) {
        CharMotionShiftSet(game->solo->charNo, game->solo->motion[2], 0.0f, 8.0f, 0);
        for (i = 0; i < 3; i++) {
            if (game->chaser[i]->out == 0) {
                CharMotionShiftSet(game->chaser[i]->charNo, game->chaser[i]->motion[1], 0.0f, 8.0f, 0);
            }
        }
        seq->step++;
    }
    fn_1_6EB0(game);
}

/* Mode 7: fade-out. */
void fn_1_1748(s16 mode, s16 frame)
{
}

/* Mode 8: close. Tears everything down and returns to the board. */
void fn_1_174C(s16 mode, s16 frame)
{
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}

/* Cameras, the multi-view shadow and the first camera view. */
void fn_1_1780(M721GAME *game)
{
    Vec shadowPos;
    Vec shadowTarget;
    Vec shadowUp;
    Vec dir;
    Vec axisX = { 1.0f, 0.0f, 0.0f };
    Vec axisY = { 0.0f, 1.0f, 0.0f };
    OMOBJ *obj;
    Vec camPos;
    Vec camAt;

    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(1, 20.0f, 20.0f, 30000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    Hu3DCameraPerspectiveSet(2, 20.0f, 20.0f, 30000.0f, 1.2f);
    Hu3DCameraViewportSet(2, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(2, 0, 0, 640, 480);
    obj = omAddObjEx(game->objman, 0x7FDA, 0, 0, -1, omOutViewMulti);
    obj->work[0] = 2;
    {
        Vec p = { 0.0f, 945.0f, 2380.0f };
        Vec *pp = &p;

        camPos = *pp;
    }
    {
        Vec p = { 0.0f, 655.0f, 0.0f };
        Vec *pp = &p;

        camAt = *pp;
    }
    PSVECSubtract(&camPos, &camAt, &dir);
    game->cam.zoom = PSVECMag(&dir);
    PSVECNormalize(&dir, &dir);
    game->cam.center = camAt;
    game->cam.rot.x = 180.0f * acosf(PSVECDotProduct(&axisY, &dir)) / M_PI - 90.0;
    game->cam.rot.y = 180.0f * acosf(PSVECDotProduct(&axisX, &dir)) / M_PI - 90.0;
    game->cam.rot.z = 0.0f;
    omCameraViewSetMulti(3, &game->cam);
    Hu3DShadowMultiCreate(15.0f, 4000.0f, 5000.0f, 3);
    Hu3DShadowMultiTPLvlSet(0.3f, 1);
    Hu3DShadowMultiTPLvlSet(0.8f, 2);
    {
        Vec p = { 0.0f, 4900.0f, 1.0f };
        Vec *pp = &p;

        shadowPos = *pp;
    }
    {
        Vec p = { 0.0f, 1.0f, 0.0f };
        Vec *pp = &p;

        shadowUp = *pp;
    }
    {
        Vec p = { 0.0f, 0.0f, 0.0f };
        Vec *pp = &p;

        shadowTarget = *pp;
    }
    Hu3DShadowMultiPosSet(&shadowPos, &shadowUp, &shadowTarget, 1);
    shadowPos.y += 700.0f;
    Hu3DShadowMultiPosSet(&shadowPos, &shadowUp, &shadowTarget, 2);
    Hu3DShadowMultiSizeSet(480, 3);
}

/* Light. */
void fn_1_1C9C(M721GAME *game)
{
    {
        Vec pos = { 0.0f, 3200.0f, 4000.0f };
        Vec *p = &pos;

        game->lightPos = *p;
    }
    {
        Vec dir = { 0.0f, -1.6f, -2.0f };
        Vec *p = &dir;

        game->lightDir = *p;
    }
    {
        GXColor col = { 0xFF, 0xFF, 0xFF, 0x00 };
        GXColor *p = &col;

        game->lightCol = *p;
    }
    PSVECNormalize(&game->lightDir, &game->lightDir);
    game->light = Hu3DGLightCreateV(&game->lightPos, &game->lightDir, &game->lightCol);
    Hu3DGLightStaticSet(game->light, 1);
}

/* Loads the stage models, the joint motions and the collision models. */
void fn_1_1DCC(M721GAME *game)
{
    s32 i;
    s16 mdl;

    for (i = 0; i < 12; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_48[i], 0x10000000, 2));
        game->models[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, M721_ATTR_MODEL_B);
        Hu3DModelAttrSet(mdl, M721_ATTR_MODEL_A);
    }
    for (i = 0; i < 4; i++) {
        game->motion[i] = Hu3DJointMotion(game->models[8], HuDataSelHeapReadNum(0x63000F + i, 0x10000000, 2));
    }
    for (i = 0; i < 3; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x63000B + i, 0x10000000, 2));
        game->colMdl[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelAttrSet(mdl, 1);
    }
    MgActorColMapInit(game->colMdl, 3, 0x40);
}

/* Sets up the models' cameras, then builds the lanes and their segments. */
void fn_1_1FC0(M721GAME *game)
{
    M721LANE *lanes = game->lane;
    s32 i;
    s32 j;
    M721LANE *lane;

    Hu3DModelCameraSet(game->models[0], 1);
    Hu3DModelAttrReset(game->models[0], 1);
    Hu3DModelCameraSet(game->models[1], 1);
    Hu3DModelAttrReset(game->models[1], 1);
    Hu3DModelAttrReset(game->models[1], M721_ATTR_MODEL_B);
    Hu3DModelShadowMapSet(game->models[1]);
    Hu3DModelCameraSet(game->models[2], 1);
    Hu3DModelAttrReset(game->models[2], 1);
    Hu3DModelCameraSet(game->models[3], 1);
    Hu3DModelAttrReset(game->models[3], 1);
    for (i = 0; i < 3; i++) {
        lane = fn_1_20EC(game, i);
        for (j = 0; j < 10; j++) {
            lane->seg[j] = fn_1_22B4(game, lane, j);
        }
    }
    fn_1_24F0(game);
    fn_1_26D4(game);
    fn_1_2B10(game);
}

/* Builds lane idx. Lane 1 runs the other way. */
M721LANE *fn_1_20EC(M721GAME *game, s32 idx)
{
    M721LANE *lanes = game->lane;
    M721LANE *lane = &lanes[idx];
    f32 off;
    s32 dir;

    lane->idx = idx;
    if (idx == 1) {
        off = 1200.0f;
    } else {
        off = 0.0f;
    }
    lane->x = -600.0f + off;
    lane->y = 700.0f;
    lane->z = 600.0f - 400.0f * idx;
    lane->phase = 0.0f;
    if (idx == 1) {
        dir = -1;
    } else {
        dir = 1;
    }
    lane->dir = dir;
    lane->speed = 0.0f;
    lane->wrap = 0;
    switch (idx) {
        case 0:
        case 2:
            lane->x -= 500.0f;
            break;
        case 1:
            lane->x += 300.0f;
            break;
    }
    lane->ofs.x = 100.0f;
    lane->ofs.y = 0.0f;
    lane->ofs.z = -200.0f;
    return lane;
}

/* Builds segment j of a lane: four linked models (the platform and three decorations). */
M721SEG *fn_1_22B4(M721GAME *game, M721LANE *lane, s32 j)
{
    M721SEG *seg = &game->seg[lane->idx * 10 + j];
    s32 k;
    f32 side;
    f32 rotY;
    Vec pos;

    seg->flags = 0;
    seg->id = lane->idx * 10 + j;
    seg->lane = lane;
    seg->deco = 0;
    for (k = 0; k < 4; k++) {
        seg->mdl[k] = Hu3DModelLink(game->models[k + 4]);
        if (k >= 1 && k <= 3) {
            Hu3DModelCameraSet(seg->mdl[k], 1);
            Hu3DModelShadowSet(seg->mdl[k]);
        }
    }
    seg->pos = 200.0f * j + lane->phase;
    if (lane->dir > 0.0f) {
        side = seg->pos;
    } else {
        side = -seg->pos;
    }
    seg->world.x = lane->x + side;
    seg->world.y = lane->y;
    seg->world.z = lane->z;
    pos.x = seg->world.x + lane->ofs.x;
    pos.y = seg->world.y + lane->ofs.y;
    pos.z = seg->world.z + lane->ofs.z;
    Hu3DModelPosSetV(seg->mdl[0], &pos);
    if (lane->dir > 0.0f) {
        rotY = 0.0f;
    } else {
        rotY = 180.0f;
    }
    Hu3DModelRotSet(seg->mdl[0], 0.0f, rotY, 0.0f);
    Hu3DModelAttrReset(seg->mdl[0], 1);
    Hu3DModelCameraSet(seg->mdl[0], 2);
    Hu3DModelShadowMapSet(seg->mdl[0]);
    return seg;
}

/* Puts the initial decorations on the lanes. */
void fn_1_24F0(M721GAME *game)
{
    s32 decoTbl[3][5] = { { 0, 0, 0, 0, 0 }, { 1, 1, 1, 1, 1 }, { 0, 0, 0, 0, 0 } };
    s32 order[5] = { 1, 3, 5, 7, 9 };
    s32 i;
    s32 j;
    M721LANE *lane;
    M721SEG *seg;
    Vec pos;

    for (i = 0; i < 3; i++) {
        lane = &game->lane[i];
        for (j = 0; j < 5; j++) {
            if (decoTbl[i][j] != 0) {
                seg = lane->seg[order[j]];
                seg->flags |= 4;
                seg->deco = decoTbl[i][j];
                Hu3DModelAttrReset(seg->mdl[decoTbl[i][j]], 1);
                Hu3DModelPosGet(seg->mdl[0], &pos);
                Hu3DModelPosSetV(seg->mdl[decoTbl[i][j]], &pos);
            }
        }
    }
}

/* Marker positions. */
void fn_1_26D4(M721GAME *game)
{
    Vec tbl[3] = { { 0.0f, 0.0f, -250.0f }, { -350.0f, 0.0f, 250.0f }, { 350.0f, 0.0f, 250.0f } };
    s32 i;

    for (i = 0; i < 3; i++) {
        game->spot[i].pos = tbl[i];
        game->spot[i].id = -1;
    }
}

/* Scrolls the lanes and updates their segments. */
void fn_1_278C(M721GAME *game)
{
    s32 i;
    s32 j;
    M721LANE *lane;
    M721SEG *seg;
    f32 side;
    Vec pos;
    s32 r;

    for (i = 0; i < 3; i++) {
        lane = &game->lane[i];
        lane->phase += lane->speed;
        if (lane->phase > 200.0f) {
            lane->phase -= 200.0f;
        }
        for (j = 0; j < 10; j++) {
            seg = lane->seg[j];
            seg->pos += lane->speed;
            if (seg->pos > 2000.0f) {
                seg->pos -= 2000.0f;
                lane->wrap = 1;
            }
            if (lane->dir > 0.0f) {
                side = seg->pos;
            } else {
                side = -seg->pos;
            }
            seg->world.x = lane->x + side;
            pos.x = seg->world.x + lane->ofs.x;
            pos.y = seg->world.y + lane->ofs.y;
            pos.z = seg->world.z + lane->ofs.z;
            Hu3DModelPosSetV(seg->mdl[0], &pos);
            if (seg->flags & 4) {
                Hu3DModelPosSetV(seg->mdl[seg->deco], &pos);
            }
            if (seg->flags & 2) {
                if (Hu3DMotionEndCheck(seg->mdl[0]) == 1) {
                    seg->flags &= ~2;
                    Hu3DMotionTimeSet(seg->mdl[0], 0.0f);
                    Hu3DModelAttrSet(seg->mdl[0], M721_ATTR_MODEL_B);
                }
            }
            if (seg->flags & 0x10) {
                seg->timer--;
                if (seg->timer == 0 && MgSeqModeGet() < 6) {
                    fn_1_3C0C(game, seg);
                    seg->flags &= ~0x10;
                }
            }
        }
        if (lane->wrap == 1) {
            seg = lane->seg[9];
            for (j = 9; j > 0; j--) {
                lane->seg[j] = lane->seg[j - 1];
            }
            lane->seg[0] = seg;
            lane->wrap = 0;
            if (seg->flags & 4) {
                Hu3DModelAttrSet(seg->mdl[seg->deco], 1);
                Hu3DModelAttrSet(seg->mdl[seg->deco], M721_ATTR_MODEL_B);
                Hu3DMotionTimeSet(seg->mdl[seg->deco], 0.0f);
                seg->deco = 0;
                seg->flags &= ~0xC;
            }
            if (!(lane->seg[1]->flags & 4)) {
                seg->flags |= 4;
                r = frandmod(100);
                if (r < 55) {
                    seg->deco = 1;
                } else if (r < 85) {
                    seg->deco = 2;
                } else {
                    seg->deco = 3;
                }
                Hu3DModelAttrReset(seg->mdl[seg->deco], 1);
            }
        }
    }
}

/* Hook models on the second stage model. */
void fn_1_2B10(M721GAME *game)
{
    u8 *ln = (u8 *)&game->lane[0];

    *(s16 *)(ln + 0x56C) = Hu3DModelLink(game->models[8]);
    *(s16 *)(ln + 0x56E) = Hu3DModelLink(game->models[8]);
    *(s16 *)(ln + 0x570) = game->models[11];
    Hu3DModelHookSet(game->models[2], "hook1", *(s16 *)(ln + 0x56C));
    Hu3DModelHookSet(game->models[2], "hook2", *(s16 *)(ln + 0x56E));
    Hu3DModelRotSet(*(s16 *)(ln + 0x56C), 0.0f, -90.0f, 0.0f);
    Hu3DModelRotSet(*(s16 *)(ln + 0x56E), 0.0f, -90.0f, 0.0f);
    Hu3DModelRotSet(*(s16 *)(ln + 0x570), 0.0f, 90.0f, 0.0f);
    Hu3DModelAttrReset(*(s16 *)(ln + 0x56C), 1);
    Hu3DModelAttrReset(*(s16 *)(ln + 0x56E), 1);
    Hu3DModelAttrSet(*(s16 *)(ln + 0x570), 1);
}

/* Randomly (30%) schedules the swinging hook sequence. */
void fn_1_2C34(M721GAME *game)
{
    u8 *base = (u8 *)game + 0x504;
    s32 on;

    OSReport(" check \n");
    if ((u32)frandmod(10) < 3) {
        on = 1;
    } else {
        on = 0;
    }
    *(s16 *)(base + 0x564) = (s16)on;
    *(s32 *)(base + 0x568) = (frandmod(8) + 10) * 60;
    if (*(s16 *)(base + 0x564) != 0) {
        *(HUPROCESS **)(base + 0x574) = HuPrcChildCreate(fn_1_2CE4, 0x2000, 0x2000, 0, game->objman);
    }
}

/* Process: waits, then swaps the hook model on the stage model twice (swing out, swing back). */
void fn_1_2CE4(void)
{
    M721GAME *game = &lbl_1_bss_8;
    u8 *ln = (u8 *)&game->lane[0];
    f32 t;

    OSReport(" process , cnt %d \n", *(s32 *)(ln + 0x568));
    while (*(s32 *)(ln + 0x568) != 0) {
        (*(s32 *)(ln + 0x568))--;
        HuPrcVSleep();
    }
    for (;;) {
        t = Hu3DMotionTimeGet(game->models[2]);
        if (0.0f == t || 300.0f == t) {
            break;
        }
        HuPrcVSleep();
    }
    Hu3DModelHookReset(*(s16 *)(ln + 0x56C));
    Hu3DModelHookSet(game->models[2], "hook1", *(s16 *)(ln + 0x570));
    Hu3DModelAttrSet(*(s16 *)(ln + 0x56C), 1);
    Hu3DModelAttrReset(*(s16 *)(ln + 0x570), 1);
    HuPrcSleep(60);
    for (;;) {
        t = Hu3DMotionTimeGet(game->models[2]);
        if (0.0f == t || 300.0f == t) {
            break;
        }
        HuPrcVSleep();
    }
    Hu3DModelHookReset(*(s16 *)(ln + 0x570));
    Hu3DModelHookSet(game->models[2], "hook1", *(s16 *)(ln + 0x56C));
    Hu3DModelAttrSet(*(s16 *)(ln + 0x570), 1);
    Hu3DModelAttrReset(*(s16 *)(ln + 0x56C), 1);
    HuPrcEnd();
}

/* Collision hook: marks the owner as knocked out when a "kill" id touches it (mode 5 only). */
s32 fn_1_2E4C(COL_NARROW_PARAM *self, COL_NARROW_PARAM *other)
{
    M721PLAYER *player = &lbl_1_bss_8.players[self->paramB];

    if (other->paramB >= 4) {
        other->paramB < 0x1c;
    }
    if (other->paramB == 0x1c) {
        if (MgSeqModeGet() == 5) {
            player->out = -1;
        }
        return 0;
    }
    return 1;
}

/* Creates the four players and the AI, and splits them into the solo player and three chasers. */
void fn_1_2EF4(M721GAME *game)
{
    Vec startPos[4] = { { 0.0f, 700.0f, 0.0f }, { -400.0f, 0.0f, -400.0f }, { 0.0f, 0.0f, 400.0f },
        { 400.0f, 0.0f, -400.0f } };
    f32 startRot[4] = { 0.0f, 45.0f, 180.0f, -45.0f };
    MGACTOR_PARAM param;
    s32 startOrder[5] = { 1, 2, 3, 1, 2 };
    s16 i;
    s32 k;
    s32 n;
    s32 type;
    s32 actionFlag;
    s32 camBit;
    s32 model;

    param.height = 150.0f;
    param.radius = 55.0f;
    param.param = 0;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_2E4C;
    param.correctHookParam = 0;
    param.correctHook = NULL;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].grp == 0) {
            type = 0;
        } else {
            type = 0;
        }
        param.type = type;
        param.param = i;
        game->players[i].no = i;
        game->players[i].charNo = GwPlayerConf[i].charNo;
        game->players[i].padNo = GwPlayerConf[i].padNo;
        game->players[i].out = 0;
        game->players[i].lane = 0;
        game->players[i].com = &game->com[i];
        game->players[i].com->iscom = GwPlayerConf[i].iscom;
        game->players[i].com->dif = GwPlayerConf[i].dif;
        game->players[i].com->player = &game->players[i];
        /* The original passes the address of the com field, not the COM itself. */
        if (GwPlayerConf[i].grp == 0) {
            fn_1_71AC(game, (M721COM *)&game->players[i].com);
        } else {
            fn_1_8AE0(game, (M721COM *)&game->players[i].com);
        }
        if (GwPlayerConf[i].grp == 0) {
            actionFlag = 0x13;
        } else {
            actionFlag = 0x21;
        }
        if (GwPlayerConf[i].grp == 0) {
            camBit = 2;
        } else {
            camBit = 1;
        }
        if (GwPlayerConf[i].grp == 0) {
            model = 2;
        } else {
            model = 4;
        }
        game->players[i].mg = MgPlayerCreate(i, &param, model, camBit, actionFlag, 0);
        game->players[i].model = game->players[i].mg->actor->mdlId;
        Hu3DModelShadowSet(game->players[i].model);
        MgPlayerVibrateCreate(game->players[i].mg);
        for (k = 0; k < 6; k++) {
            game->players[i].motion[k] = CharMotionCreate(game->players[i].charNo, lbl_1_data_A4[k]);
        }
        CharMotionDataClose(game->players[i].charNo);
    }
    k = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].grp == 0) {
            game->solo = &game->players[i];
        } else {
            game->chaser[k++] = &game->players[i];
        }
    }
    game->solo->mg->actor->pos = startPos[0];
    game->solo->lane = 1;
    for (i = 0, n = 0; i < 3; i++, n++) {
        game->chaser[i]->mg->actor->pos = startPos[startOrder[n]];
        game->chaser[i]->mg->actor->rotY = startRot[startOrder[n]];
    }
    game->solo->savedFunc = game->solo->mg->modeFunc[5];
    game->solo->mg->modeFunc[5] = fn_1_384C;
    game->state = 0;
}

/* Per-frame player logic: the solo player's COM, then each chaser (active, or being knocked out). */
void fn_1_34E4(M721GAME *game)
{
    M721PLAYER *player;
    Vec pos;
    Vec rot;
    s32 i;

    player = game->solo;
    if (player->com->iscom == 1) {
        fn_1_7208(game, player->com);
    }
    fn_1_3740(game);
    fn_1_38C0(game);
    for (i = 0; i < 3; i++) {
        player = game->chaser[i];
        switch (player->out) {
            case 0:
                if (player->com->iscom == 1) {
                    fn_1_8BCC(game, player->com);
                }
                fn_1_3AD0(game, player);
                break;
            case -1:
                if (player->phase == 0) {
                    game->state++;
                    MgPlayerColDisable(player->mg->actor);
                    CharMotionShiftSet(player->charNo, player->motion[4], 0.0f, 8.0f, M721_ATTR_MODEL_A);
                    Hu3DModelPosGet(player->model, &player->from);
                    player->to = player->from;
                    player->to.z = 2000.0f;
                    player->to.x *= 1.5;
                    player->timer = 0;
                    player->phase++;
                    break;
                }
                if (player->phase == 1) {
                    omVibrate(player->no, 20, 20, 0);
                    player->phase++;
                }
                pos = fn_1_653C(fn_1_62D4(player->timer, 45), &player->from, &player->to);
                pos.y = 700.0f * fn_1_63DC(player->timer, 45);
                Hu3DModelPosSetV(player->model, &pos);
                Hu3DModelRotGet(player->model, &rot);
                rot.y += 20.0f;
                Hu3DModelRotSetV(player->model, &rot);
                if (player->timer < 45) {
                    player->timer++;
                } else {
                    Hu3DModelAttrSet(player->model, 1);
                    player->out = -2;
                }
                break;
        }
    }
}

/* Carries the solo player along with the lane it stands on. */
void fn_1_3740(M721GAME *game)
{
    MGACTOR *actor = game->solo->mg->actor;
    Vec vel;

    if (actor->colGroundAttr & 0x407F) {
        vel.x = vel.y = vel.z = 0.0f;
        if (actor->pos.z > 200.0f) {
            vel.x = game->lane[0].speed;
        } else if (actor->pos.z > -200.0f) {
            vel.x = -game->lane[1].speed;
        } else {
            vel.x = game->lane[2].speed;
        }
    } else {
        Vec zero = { 0.0f, 0.0f, 0.0f };
        Vec *p = &zero;

        vel = *p;
    }
    MgActorVelSet(actor, &vel);
}

/* Wraps the solo player's mode 5 function: flags work[2] when the sub mode goes 2 -> 3. */
void fn_1_384C(MGPLAYER *player)
{
    M721GAME *game = &lbl_1_bss_8;
    s32 oldSub = player->subMode;

    game->solo->savedFunc(player);
    if (oldSub == 2 && player->subMode == 3) {
        player->work[2] = 1;
    }
}

/* Finds the lane segment under the solo player when it lands and starts it animating. */
void fn_1_38C0(M721GAME *game)
{
    MGPLAYER *mg = game->solo->mg;
    M721SEG *seg = NULL;
    M721LANE *lane;
    s32 laneNo;
    s32 j;
    Vec pos;

    MgActorPosGet(mg->actor, &pos);
    if (pos.z > 200.0f) {
        laneNo = 0;
    } else if (pos.z > -200.0f) {
        laneNo = 1;
    } else {
        laneNo = 2;
    }
    game->solo->lane = laneNo;
    if (mg->work[2] != 0) {
        mg->work[2] = 0;
        lane = &game->lane[laneNo];
        for (j = 0; j < 10; j++) {
            if (lane->seg[j]->world.x <= pos.x && 200.0f + lane->seg[j]->world.x > pos.x) {
                seg = lane->seg[j];
                break;
            }
        }
        seg->flags |= 2;
        seg->timer = 0;
        Hu3DMotionTimeSet(seg->mdl[0], 0.0f);
        Hu3DModelAttrReset(seg->mdl[0], M721_ATTR_MODEL_B);
        Hu3DModelAttrReset(seg->mdl[0], M721_ATTR_MODEL_A);
        if (seg->flags & 4) {
            Hu3DModelAttrReset(seg->mdl[seg->deco], M721_ATTR_MODEL_B);
            Hu3DModelAttrReset(seg->mdl[seg->deco], M721_ATTR_MODEL_A);
            fn_1_6AD8(0x596, seg->mdl[seg->deco], 1);
            if (!(seg->flags & 8)) {
                seg->timer = 4;
                seg->flags |= 0x10;
            }
            seg->flags |= 8;
        }
    }
}

/* Knocks the player out when it stands on a "kill" ground attribute. */
void fn_1_3AD0(M721GAME *game, M721PLAYER *player)
{
    if (player->mg->actor->colGroundAttr & 0x200) {
        player->out = -1;
    }
}

/* Creates the models of the 24 effect objects. */
void fn_1_3AF4(M721GAME *game)
{
    s32 i;
    M721FX *fx;

    for (i = 0; i < 24; i++) {
        fx = &game->fx[i];
        fx->mdl[0] = Hu3DModelLink(game->models[8]);
        fx->mdl[1] = Hu3DModelLink(game->models[9]);
        fx->mdl[2] = Hu3DModelLink(game->models[10]);
        Hu3DModelAttrSet(fx->mdl[0], 1);
        Hu3DModelHookSet(fx->mdl[0], "itemhook_C", fx->mdl[1]);
        fx->id = i;
        fx->state = 0;
        fx->unk1C = 0;
    }
}

/* Returns the first free effect object, or NULL. */
M721FX *fn_1_3BA8(M721GAME *game)
{
    s32 i;
    M721FX *fx;

    for (i = 0; i < 24; i++) {
        if (game->fx[i].state == 0) {
            break;
        }
    }
    if (i < 24) {
        fx = &game->fx[i];
    } else {
        fx = NULL;
    }
    return fx;
}

#pragma dont_inline on
/* a / b as a float. */
f32 fn_1_62D4(s32 a, s32 b)
{
    return (f32)a / (f32)b;
}

/* 1 - cos(quarter turn * a/b). */
f32 fn_1_632C(s32 a, s32 b)
{
    return 1.0 - cos(M_PI * (0.5f * a) / b);
}

/* sin(quarter turn * a/b). */
f32 fn_1_63DC(s32 a, s32 b)
{
    return sin(M_PI * (0.5f * a) / b);
}

/* Smooth step: 1 - (1 + cos(pi * a/b)) / 2. */
f32 fn_1_647C(s32 a, s32 b)
{
    return 1.0 - 0.5 * (1.0 + cos(M_PI * a / b));
}

/* Lerp between two points. */
Vec fn_1_653C(f32 t, Vec *a, Vec *b)
{
    Vec out;

    out.x = a->x + t * (b->x - a->x);
    out.y = a->y + t * (b->y - a->y);
    out.z = a->z + t * (b->z - a->z);
    return out;
}

/* Debug camera driven by pad 4 (prints its values on screen). Not called. */
void fn_1_65B4(M721GAME *game)
{
    Vec v;

    fontcolor = 3;
    if (HuPadTrigL[3] == 0) {
        game->cam.rot.x -= HuPadStkY[3] / 56.0f;
        game->cam.rot.y += HuPadStkX[3] / 56.0f;
        print8(16, 60, 1.5f, "RotX (L-stk) : %.1f", game->cam.rot.x);
        print8(16, 75, 1.5f, "RotY (L-stk) : %.1f", game->cam.rot.y);
    } else {
        game->cam.center.x += HuPadStkX[3] / 56.0f;
        game->cam.center.z -= HuPadStkY[3] / 56.0f;
        if (HuPadBtn[3] & 0x800) {
            game->cam.center.y += 1.0f;
        }
        if (HuPadBtn[3] & 0x400) {
            game->cam.center.y -= 1.0f;
        }
        print8(16, 60, 1.5f, "PosX (L-trg+L-stkLR) : %.1f", game->cam.center.x);
        print8(16, 75, 1.5f, "PosZ (L-trg+L-stkUD) : %.1f", game->cam.center.z);
        print8(16, 90, 1.5f, "PosY (L-trg+Y/X-btn) : %.1f", game->cam.center.y);
    }
    game->cam.zoom = game->cam.zoom - 10.0 * (HuPadSubStkY[3] / 44.0f);
    omCameraViewSetMulti(3, &game->cam);
    print8(16, 105, 1.5f, "Zoom (C-stk) : %.1f", game->cam.zoom);
    v.x = game->cam.center.x + game->cam.zoom * (sin(M_PI * game->cam.rot.y / 180.0) * cos(M_PI * game->cam.rot.x / 180.0));
    v.y = game->cam.center.y + game->cam.zoom * -sin(M_PI * game->cam.rot.x / 180.0);
    v.z = game->cam.center.z + game->cam.zoom * (cos(M_PI * game->cam.rot.y / 180.0) * cos(M_PI * game->cam.rot.x / 180.0));
    fontcolor = 15;
    print8(16, 140, 1.5f, "CamPosX : %.1f", v.x);
    print8(16, 155, 1.5f, "CamPosY : %.1f", v.y);
    print8(16, 170, 1.5f, "CamPosZ : %.1f", v.z);
    v.z -= 100.0f;
}

/* Plays a sound panned by the on-screen position of a model. */
s32 fn_1_6AD8(s32 se, s16 model, s16 cam)
{
    s32 h;
    s32 panMin = 0x30;
    s32 pan;
    s32 panMax = 0x50;
    f32 scale = 576.0f / (panMax - panMin);
    Vec pos = *(Vec *)((u8 *)Hu3DData + model * sizeof(HU3DMODEL) + 0xCC);
    Vec scr;
    f32 x;

    Hu3D3Dto2D(&pos, cam, &scr);
    if (scr.x < 0.0f || scr.x > 576.0f) {
        return -1;
    }
    if (scr.y < 0.0f || scr.y > 480.0f) {
        return -1;
    }
    x = scr.x;
    pan = panMin + (s32)(x / scale);
    h = HuAudFXPlay(se);
    HuAudFXPanning(h, pan);
    return h;
}

/* Same with a distance based volume. */
s32 fn_1_6C68(s32 se, s16 model, s16 cam)
{
    s32 h;
    s32 panMin = 0x30;
    s32 pan;
    s32 vol;
    s32 panMax = 0x50;
    f32 scale = 576.0f / (panMax - panMin);
    Vec pos = *(Vec *)((u8 *)Hu3DData + model * sizeof(HU3DMODEL) + 0xCC);
    Vec scr;
    f32 sx;
    f32 depth;

    Hu3D3Dto2D(&pos, cam, &scr);
    if (scr.x < 0.0f || scr.x > 576.0f) {
        return -1;
    }
    if (scr.y < 0.0f || scr.y > 480.0f) {
        return -1;
    }
    sx = scr.x;
    pan = panMin + (s32)(sx / scale);
    h = HuAudFXPlay(se);
    HuAudFXPanning(h, pan);
    {
        s32 volMin = 0x68;
        s32 volMax = 0x7F;

        scale = 1200.0f / (volMax - volMin);
        depth = 600.0f + pos.z;
        if (depth < 0.0f) {
            depth = 0.0f;
        } else if (depth > 1200.0f) {
            depth = 1200.0f;
        }
        vol = volMin + (s32)(depth / scale);
        HuAudFXVolSet(h, vol);
    }
    return h;
}

#pragma dont_inline reset

/* Pans and fades the character voices by on-screen position. */
void fn_1_6EB0(M721GAME *game)
{
    s32 pan;
    s32 vol;
    s32 panMin = 0x30;
    s32 panMax = 0x50;
    f32 panScale = 576.0f / (panMax - panMin);
    s32 volMin = 0x68;
    s32 volMax = 0x7F;
    f32 volScale = 1200.0f / (volMax - volMin);
    s32 i;
    Vec pos;
    Vec scr;
    f32 depth;
    f32 sx;

    for (i = 0; i < 4; i++) {
        pos = *(Vec *)((u8 *)Hu3DData + game->players[i].model * sizeof(HU3DMODEL) + 0xCC);
        Hu3D3Dto2D(&pos, 1, &scr);
        scr.x = scr.x < 0.0f ? 0.0f : scr.x;
        scr.x = scr.x > 576.0f ? 576.0f : scr.x;
        scr.y = scr.y < 0.0f ? 0.0f : scr.y;
        scr.y = scr.y > 480.0f ? 480.0f : scr.y;
        sx = scr.x;
        pan = panMin + (s32)(sx / panScale);
        CharModelVoicePanSet(game->players[i].charNo, pan);
        depth = 600.0f + pos.z;
        if (depth < 0.0f) {
            depth = 0.0f;
        } else if (depth > 1200.0f) {
            depth = 1200.0f;
        }
        vol = volMin + (s32)(depth / volScale);
        CharModelVoiceVolSet(game->players[i].charNo, vol);
    }
}

/* Resets the solo player's stick source. */
void fn_1_71AC(M721GAME *game, M721COM *com)
{
    com->mode = 0;
    com->sub = 0;
    com->unk4C = 0;
    com->unk50 = 0;
    com->unk54 = 0;
    com->unk58 = 0;
    com->unk68 = -1;
    com->stkX = 0;
    com->stkY = 0;
    com->btnDown = 0;
    com->btn = 0;
}

void fn_1_72E0(M721COM *com, s32 mode)
{
    com->mode = mode;
    com->sub = 0;
}

/* Sets the COM buttons. */
void fn_1_72F0(M721COM *com, s32 btnDown, s32 btn)
{
    com->btnDown = btnDown;
    com->btn = btn;
}

/* Sets the COM stick. */
void fn_1_72FC(M721COM *com, s32 x, s32 y)
{
    com->stkX = x;
    com->stkY = y;
}

/* COM: turns the stick towards angle ang (degrees). */
void fn_1_7308(M721COM *com, f32 ang)
{
    fn_1_72FC(com, 56.0 * sin(M_PI * ang / 180.0), -56.0 * cos(M_PI * ang / 180.0));
}

#pragma dont_inline on
/* Picks the lane segment with the best (smallest) distance from the COM's sorted list. */
s16 fn_1_871C(M721GAME *game, M721COM *com, s32 deco)
{
    M721LANE *lane = game->lane;
    f32 best = 0.0f;
    s32 bestIdx = -1;
    s32 k;
    M721SEG *seg;

    (void)&lane;
    for (k = 0; k < com->orderCount; k++) {
        if (best > com->orderDist[k] || bestIdx == -1) {
            seg = &game->seg[com->order[k]];
            if (!(seg->flags & 8)) {
                if (deco == 0 || seg->deco == deco) {
                    best = com->orderDist[k];
                    bestIdx = com->order[k];
                }
            }
        }
    }
    return (s16)bestIdx;
}

/* Returns 0 when the segment is out past the lane's edge. */
s32 fn_1_8A60(M721GAME *game, s16 idx)
{
    M721SEG *seg = &game->seg[idx];
    s32 ok = 1;

    if (seg->lane->idx == 1) {
        if (seg->world.x < -400.0f) {
            ok = 0;
        }
    } else if (seg->world.x > 400.0f) {
        ok = 0;
    }
    return ok;
}

/* Distance and heading (degrees) from the COM's player to a point on the ground. */
f32 fn_1_89A0(M721GAME *game, M721COM *com, Vec *target, f32 *ang)
{
    MGACTOR *actor = com->player->mg->actor;
    Vec diff;
    f32 dist;

    PSVECSubtract(target, &actor->pos, &diff);
    diff.y = 0.0f;
    dist = PSVECMag(&diff);
    *ang = 180.0 * (atan2(diff.x, diff.z) / M_PI);
    return dist;
}

#pragma dont_inline reset

/* Resets the chasers' stick source. */
void fn_1_8AE0(M721GAME *game, M721COM *com)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        com->unk4C = 0;
        {
            Vec zero = { 0.0f, 0.0f, 0.0f };
            Vec *p = &zero;

            com->pos[i] = *p;
        }
        com->dist[i] = 0.0f;
    }
    com->fxCount = 0;
    com->nearCount = 0;
    com->spotCount = 0;
    com->wall = 0;
    com->unk5C = 0;
    fn_1_9104(com, 0, 0);
}

#pragma dont_inline on
/* COM: turns the stick towards angle ang (degrees). */
void fn_1_9044(M721COM *com, f32 ang)
{
    s32 y = -56.0 * cos(M_PI * ang / 180.0);

    fn_1_9104(com, 56.0 * sin(M_PI * ang / 180.0), y);
}

void fn_1_9104(M721COM *com, s32 x, s32 y)
{
    com->stkX = x;
    com->stkY = y;
}

#pragma dont_inline reset

/* Collision hook for the effect objects: ids 0-3 are players (flag 1), 4-0x1B are scenery (flag 2). */
s32 fn_1_4710(COL_NARROW_PARAM *self, COL_NARROW_PARAM *other)
{
    M721FX *fx = &lbl_1_bss_8.fx[self->paramB - 4];

    if (other->paramB >= 0 && other->paramB < 4) {
        fx->flags |= 1;
        return 1;
    }
    if (other->paramB == 0x1c) {
        return 0;
    }
    if (other->paramB >= 4 && other->paramB < 0x1c) {
        fx->flags |= 2;
    }
    return 1;
}

s32 fn_1_52F8(M721GAME *game, M721FX *fx);

/* Effect object: idle motion. */
void fn_1_4898(M721GAME *game, M721FX *fx)
{
    fx->target = -1;
    fx->unk1C = 0;
    Hu3DMotionShiftSet(fx->mdl[0], game->motion[1], 0.0f, 8.0f, M721_ATTR_MODEL_A);
}

/* Effect object: aim at a random chaser. */
void fn_1_5278(M721GAME *game, M721FX *fx)
{
    fx->target = fn_1_52F8(game, fx);
    if (fx->target != -1) {
        Hu3DMotionShiftSet(fx->mdl[0], game->motion[2], 0.0f, 8.0f, M721_ATTR_MODEL_A);
    }
}

/* Picks a random chaser that is still in the game. */
s32 fn_1_52F8(M721GAME *game, M721FX *fx)
{
    s32 list[3];
    s32 unused = (s32)fx->actor;
    s32 i;
    s32 pick = -1;
    s32 n = 0;

    for (i = 0; i < 3; i++) {
        if (game->chaser[i]->out == 0) {
            list[n] = i;
            n++;
        }
    }
    if (n != 0) {
        pick = list[frandmod(n)];
    }
    return pick;
}

/* Spawns the effect objects for a decoration on a segment (1, 2 or 4 of them). */
void fn_1_3C0C(M721GAME *game, M721SEG *seg)
{
    Vec offs[7] = { { 0.0f, -220.0f, 0.0f }, { -50.0f, -220.0f, 0.0f }, { 50.0f, -220.0f, 0.0f },
        { -50.0f, -220.0f, 50.0f }, { 50.0f, -220.0f, 50.0f }, { -50.0f, -220.0f, -50.0f },
        { 50.0f, -220.0f, -50.0f } };
    f32 rots[7] = { 0.0f, -90.0f, 90.0f, -45.0f, 45.0f, -135.0f, 135.0f };
    s32 cnt[3] = { 1, 2, 4 };
    s32 j;
    M721FX *fx;
    Vec pos;

    for (j = 0; j < cnt[seg->deco - 1]; j++) {
        fx = fn_1_3BA8(game);
        if (fx == NULL) {
            continue;
        }
        fx->seg = seg;
        fx->state = (MgSeqModeGet() == 5) ? 1 : 6;
        fx->actor = NULL;
        fx->actor2 = NULL;
        fx->unk1A = 0;
        pos.x = seg->world.x + seg->lane->ofs.x + offs[cnt[seg->deco - 1] - 1 + j].x;
        pos.y = seg->world.y + seg->lane->ofs.y + offs[cnt[seg->deco - 1] - 1 + j].y;
        pos.z = seg->world.z + seg->lane->ofs.z + offs[cnt[seg->deco - 1] - 1 + j].z;
        if (pos.x <= -550.0f || pos.x >= 550.0f) {
            fx->state = 0;
            continue;
        }
        Hu3DMotionSet(fx->mdl[0], game->motion[0]);
        Hu3DModelPosSetV(fx->mdl[0], &pos);
        Hu3DModelRotSet(fx->mdl[0], 0.0f, rots[cnt[seg->deco - 1] - 1 + j], 0.0f);
        Hu3DModelScaleSet(fx->mdl[0], 1.0f, 1.0f, 1.0f);
        Hu3DModelAttrReset(fx->mdl[0], 1);
        Hu3DModelAttrReset(fx->mdl[0], M721_ATTR_MODEL_B);
        Hu3DModelAttrSet(fx->mdl[0], M721_ATTR_MODEL_A);
        Hu3DModelCameraSet(fx->mdl[0], 1);
        Hu3DModelAttrReset(fx->mdl[1], 1);
        Hu3DModelAttrReset(fx->mdl[1], M721_ATTR_MODEL_B);
        Hu3DModelAttrSet(fx->mdl[1], M721_ATTR_MODEL_A);
        Hu3DModelShadowSet(fx->mdl[0]);
    }
}

/* 1 when no active chaser is close to the effect object. */
s32 fn_1_3F94(M721GAME *game, M721FX *fx)
{
    s32 ok = 1;
    s32 i;
    Vec a;
    Vec b;
    Vec d;
    f32 dist;

    for (i = 0; i < 3; i++) {
        if (game->chaser[i]->out == 0) {
            Hu3DModelPosGet(game->chaser[i]->model, &a);
            Hu3DModelPosGet(fx->mdl[0], &b);
            PSVECSubtract(&a, &b, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            if (dist < 105.0f) {
                if (fabs(a.y - b.y) < 150.0) {
                    ok = 0;
                }
            }
        }
    }
    return ok;
}

/* 1 when no other live effect object is close to this one. */
s32 fn_1_40DC(M721GAME *game, M721FX *fx)
{
    s32 ok = 1;
    s32 i;
    Vec a;
    Vec b;
    Vec d;
    f32 dist;

    for (i = 0; i < 24; i++) {
        if (game->fx[i].state != 0 && game->fx[i].state != 5 && game->fx[i].state != 1 && fx->id != i) {
            Hu3DModelPosGet(game->fx[i].mdl[0], &a);
            Hu3DModelPosGet(fx->mdl[0], &b);
            PSVECSubtract(&a, &b, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            if (dist < 70.0f) {
                if (fabs(a.y - b.y) < 100.0) {
                    ok = 0;
                }
            }
        }
    }
    return ok;
}

s32 fn_1_4250(M721GAME *game, M721FX *fx)
{
    return 1;
}

/* 1 when the effect object can be placed here. */
s32 fn_1_4258(M721GAME *game, M721FX *fx)
{
    s32 ok = 1;

    if ((ok = fn_1_3F94(game, fx)) == 0) {
        return ok;
    }
    if ((ok = fn_1_40DC(game, fx)) == 0) {
        return ok;
    }
    if ((ok = fn_1_4250(game, fx)) == 0) {
        return ok;
    }
    return ok;
}

/* Effect object: turns it into a falling object (second collision body) and plays a sound. */
void fn_1_4504(M721GAME *game, M721FX *fx)
{
    MGACTOR_PARAM param;
    Vec pos;

    param.height = 200.0f;
    param.radius = 100.0f;
    param.param = 0x1c;
    param.type = 6;
    param.attr = 2;
    param.narrowHook = NULL;
    param.correctHookParam = 0;
    param.correctHook = NULL;
    if (fx->actor != NULL) {
        MgPlayerColDisable(fx->actor);
        fx->actor = NULL;
    }
    Hu3DModelPosGet(fx->mdl[0], &pos);
    Hu3DModelPosSetV(fx->mdl[2], &pos);
    Hu3DModelScaleSet(fx->mdl[2], 1.0f, 1.0f, 0.75f);
    Hu3DModelAttrReset(fx->mdl[2], 1);
    Hu3DModelAttrReset(fx->mdl[2], M721_ATTR_MODEL_B);
    Hu3DModelAttrReset(fx->mdl[2], M721_ATTR_MODEL_A);
    Hu3DMotionTimeSet(fx->mdl[2], 0.0f);
    fx->actor2 = MgActorCreate(&param, fx->mdl[2]);
    MgActorPosSet(fx->actor2, &pos);
    MgActorGravitySet(fx->actor2, 0.0f);
    fx->unk1A = 0;
    fn_1_6C68(0x323, fx->mdl[2], 1);
}

/* Effect object: runs the fall animation; returns 0 when it is finished. */
s32 fn_1_4668(M721GAME *game, M721FX *fx)
{
    if (fx->unk1A == 6) {
        Hu3DModelAttrSet(fx->mdl[0], 1);
        Hu3DModelAttrSet(fx->mdl[0], M721_ATTR_MODEL_B);
    }
    if (fx->unk1A == 0x19) {
        MgPlayerColDisable(fx->actor2);
    }
    if (Hu3DMotionEndCheck(fx->mdl[2]) == 1) {
        Hu3DModelAttrSet(fx->mdl[2], 1);
        Hu3DModelAttrSet(fx->mdl[2], M721_ATTR_MODEL_B);
        return 0;
    }
    fx->unk1A++;
    return 1;
}

/* Effect object: creates the collision body that the solo player can touch. */
void fn_1_47B0(M721GAME *game, M721FX *fx)
{
    MGACTOR_PARAM param;
    Vec pos;
    Vec rot;

    param.height = 100.0f;
    param.radius = 50.0f;
    param.param = fx->id + 4;
    param.type = 6;
    param.attr = 0;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_4710;
    param.correctHookParam = 0;
    param.correctHook = NULL;
    Hu3DModelPosGet(fx->mdl[0], &pos);
    Hu3DModelRotGet(fx->mdl[0], &rot);
    fx->actor = MgActorCreate(&param, fx->mdl[0]);
    MgActorColAttrSet(fx->actor, 0x40);
    MgActorPosSet(fx->actor, &pos);
    MgActorRotYSet(fx->actor, rot.y);
    fx->actor->gravity = 0.0f;
    fx->flags = 0;
}

/* Effect object: finds a heading (+-180 degrees around the current one) that keeps clear of nearby objects. */
s32 fn_1_4DB8(M721GAME *game, M721FX *fx)
{
    f32 near[24];
    s32 n = 0;
    s32 left;
    s32 right;
    s32 i;
    s32 delta;
    f32 diff;
    f32 ang;
    Vec d;
    M721FX *other;

    for (i = 0; i < 24; i++) {
        other = &game->fx[i];
        if (i != fx->id && other->state != 0 && other->state != 1 && other->state != 5) {
            PSVECSubtract(&other->actor->pos, &fx->actor->pos, &d);
            d.y = 0.0f;
            if (PSVECMag(&d) < 105.0f) {
                ang = 180.0 * (atan2(d.x, d.z) / M_PI);
                M721_ANG_NORM(ang);
                near[n++] = ang;
            }
        }
    }
    for (left = 0; left < 180; left++) {
        ang = fx->actor->rotY;
        ang -= left;
        M721_ANG_NORM(ang);
        for (i = 0; i < n; i++) {
            diff = near[i] - ang;
            M721_ANG_NORM(diff);
            if (fabs(diff) < 90.0) {
                break;
            }
        }
        if (i == n) {
            break;
        }
    }
    for (right = 0; right < 180; right++) {
        ang = fx->actor->rotY;
        ang += right;
        M721_ANG_NORM(ang);
        for (i = 0; i < n; i++) {
            diff = near[i] - ang;
            M721_ANG_NORM(diff);
            if (fabs(diff) < 90.0) {
                break;
            }
        }
        if (i == n) {
            break;
        }
    }
    if (left != 180 || right != 180) {
        if (right < left) {
            delta = right;
        } else {
            delta = -left;
        }
        diff = delta;
        ang = fx->actor->rotY + diff;
        M721_ANG_NORM(ang);
        fx->ang = ang;
        return 1;
    }
    return 0;
}

/* Effect object: wandering. Picks a heading, turns towards it and walks. */
void fn_1_4908(M721GAME *game, M721FX *fx)
{
    MGACTOR *actor = fx->actor;
    f32 rot;
    f32 diff;

    if (fx->unk1C == 0) {
        fx->ang = (u32)frandmod(360) - 180.0f;
        fx->unk1C = (u32)frandmod(60) + 30;
    }
    if (actor->rotY != fx->ang) {
        rot = actor->rotY;
        M721_ANG_NORM(rot);
        diff = fx->ang - rot;
        M721_ANG_NORM(diff);
        if (diff > 6.0f) {
            diff = 6.0f;
        }
        if (diff < -6.0f) {
            diff = -6.0f;
        }
        rot += diff;
        actor->rotY = rot;
        return;
    }
    if (actor->colGroundAttr & 0x80) {
        if (actor->pos.x <= -500.0f) {
            fx->ang = (u32)frandmod(180);
        }
        if (actor->pos.x >= 500.0f) {
            fx->ang = (u32)frandmod(180) - 180.0f;
        }
        if (actor->pos.z >= 500.0f) {
            rot = 90.0f + (u32)frandmod(180);
            M721_ANG_NORM(rot);
            fx->ang = rot;
        }
        if (actor->pos.z <= -500.0f) {
            fx->ang = (u32)frandmod(180) - 90.0f;
        }
        fx->unk1C = (u32)frandmod(60) + 30;
    } else if (fx->flags & 2) {
        if (fn_1_4DB8(game, fx) == 0) {
            fx->unk1C--;
            {
                Vec push = { 0.0f, 0.0f, 5.0f };
                Vec *p = &push;

                actor->push = *p;
            }
        } else if (fx->actor->rotY == fx->ang) {
            fx->unk1C--;
            {
                Vec push = { 0.0f, 0.0f, 5.0f };
                Vec *p = &push;

                actor->push = *p;
            }
        }
    } else {
        fx->unk1C--;
        {
            Vec push = { 0.0f, 0.0f, 5.0f };
            Vec *p = &push;

            actor->push = *p;
        }
    }
    fx->flags = 0;
}

/* Effect object: chases a chaser (fx->target); turns and walks towards it. */
void fn_1_5398(M721GAME *game, M721FX *fx)
{
    MGACTOR *actor = fx->actor;
    MGACTOR *targetActor;
    Vec pos;
    Vec targetPos;
    Vec d;
    f32 rot;
    f32 diff;

    if (fx->flags & 2) {
        fn_1_4DB8(game, fx);
        rot = actor->rotY;
        M721_ANG_NORM(rot);
        diff = fx->ang - rot;
        M721_ANG_NORM(diff);
        if (diff > 6.0f) {
            diff = 6.0f;
        }
        if (diff < -6.0f) {
            diff = -6.0f;
        }
        rot += diff;
        actor->rotY = rot;
        {
            Vec push = { 0.0f, 0.0f, 10.0f };
            Vec *p = &push;

            actor->push = *p;
        }
    } else if (fx->target != -1) {
        if (game->chaser[fx->target]->out != 0) {
            fx->target = -1;
            Hu3DMotionShiftSet(fx->mdl[0], game->motion[0], 0.0f, 8.0f, M721_ATTR_MODEL_A);
        } else if (fx->flags & 2) {
            fn_1_4DB8(game, fx);
            {
                Vec push = { 0.0f, 0.0f, 10.0f };
                Vec *p = &push;

                actor->push = *p;
            }
        } else {
            targetActor = game->chaser[fx->target]->mg->actor;
            MgActorPosGet(targetActor, &targetPos);
            MgActorPosGet(actor, &pos);
            PSVECSubtract(&targetPos, &pos, &d);
            d.y = 0.0f;
            if (PSVECMag(&d) > 107.0f) {
                if (Hu3DMotionShiftIDGet(fx->mdl[0]) == -1 && game->motion[2] != Hu3DMotionIDGet(fx->mdl[0])) {
                    Hu3DMotionShiftSet(fx->mdl[0], game->motion[2], 0.0f, 8.0f, M721_ATTR_MODEL_A);
                }
                fx->ang = 180.0 * (atan2(d.x, d.z) / M_PI);
                rot = actor->rotY;
                M721_ANG_NORM(rot);
                diff = fx->ang - rot;
                M721_ANG_NORM(diff);
                if (diff > 6.0f) {
                    diff = 6.0f;
                }
                if (diff < -6.0f) {
                    diff = -6.0f;
                }
                rot += diff;
                actor->rotY = rot;
                if (!(actor->colGroundAttr & 0x80)) {
                    Vec push = { 0.0f, 0.0f, 10.0f };
                    Vec *p = &push;

                    actor->push = *p;
                }
            } else if (Hu3DMotionShiftIDGet(fx->mdl[0]) == -1 && game->motion[0] != Hu3DMotionIDGet(fx->mdl[0])) {
                Hu3DMotionShiftSet(fx->mdl[0], game->motion[0], 0.0f, 8.0f, M721_ATTR_MODEL_A);
            }
        }
    }
    fx->flags = 0;
}

/*
 * Effect object state machine. States: 1/6 = dropping in (6 when spawned before the start), 2 = wandering,
 * 3 = chasing a chaser, 4 = waiting to fall, 5 = falling, 0 = free.
 */
void fn_1_58A8(M721GAME *game)
{
    s32 i;
    M721FX *fx;
    Vec pos;

    for (i = 0; i < 24; i++) {
        fx = &game->fx[i];
        switch (fx->state) {
            case 1:
            case 6:
                if (fx->unk1A < 24) {
                    fx->unk1A++;
                    Hu3DModelPosGet(fx->mdl[0], &pos);
                    pos.y = 480.0f - 479.0f * fn_1_632C(fx->unk1A, 24);
                    Hu3DModelPosSetV(fx->mdl[0], &pos);
                    if (fn_1_4258(game, fx) == 0) {
                        fn_1_4504(game, fx);
                        fx->state = 5;
                    }
                } else if (fx->state == 6) {
                    Hu3DMotionSet(fx->mdl[0], game->motion[3]);
                    fx->unk1A = 60;
                    fx->state = 4;
                } else {
                    if ((u32)frandmod(11) < 5) {
                        fn_1_47B0(game, fx);
                        fn_1_4898(game, fx);
                        fx->state = 2;
                        fx->unk1A = (u32)frandmod(60) + 120;
                    } else {
                        fn_1_47B0(game, fx);
                        fn_1_5278(game, fx);
                        fx->state = 3;
                        fx->unk1A = (u32)frandmod(60) + 120;
                    }
                    fn_1_6C68(0x324, fx->mdl[0], 1);
                }
                break;
            case 2:
                if (fx->unk1A != 0) {
                    fx->unk1A--;
                    fn_1_4908(game, fx);
                } else {
                    Hu3DMotionSet(fx->mdl[0], game->motion[3]);
                    fx->unk1A = 60;
                    fx->state = 4;
                }
                break;
            case 3:
                if (fx->unk1A != 0) {
                    fx->unk1A--;
                    fn_1_5398(game, fx);
                } else {
                    Hu3DMotionSet(fx->mdl[0], game->motion[3]);
                    fx->unk1A = 60;
                    fx->state = 4;
                }
                break;
            case 4:
                if (fx->unk1A != 0) {
                    fx->unk1A--;
                } else {
                    fn_1_4504(game, fx);
                    fx->state = 5;
                }
                break;
            case 5:
                if (fn_1_4668(game, fx) == 0) {
                    fx->state = 0;
                }
                break;
        }
    }
}

/* Solo COM: refresh the segment list, run the current mode, then feed the pad. */
void fn_1_7208(M721GAME *game, M721COM *com)
{
    fn_1_8580(game, com);
    switch (com->mode) {
        case 0:
            fn_1_73D4(game, com);
            break;
        case 1:
            fn_1_7800(game, com);
            break;
        case 2:
            fn_1_7B28(game, com);
            break;
        case 3:
            fn_1_7D44(game, com);
            break;
        case 4:
            fn_1_8158(game, com);
            break;
    }
    MgPlayerPadSet(com->player->mg, com->stkX, com->stkY, com->btnDown, com->btn);
}

/* Solo COM, mode 0: decide what to do next. */
void fn_1_73D4(M721GAME *game, M721COM *com)
{
    s32 list[3];
    s32 n;
    s32 i;
    Vec pos;

    switch (com->sub) {
        case 0:
            if (com->unk50 != 0) {
                com->unk50--;
                com->mode = 2;
                com->sub = 0;
                break;
            }
            if ((u32)frandmod(3) != 0) {
                if (com->dif == 0) {
                    com->unk4C = frandmod(30) + 30;
                    com->unk50 = frandmod(2) + 1;
                    com->unk54 = 1;
                } else if (com->dif == 1) {
                    com->unk4C = frandmod(30) + 30;
                    com->unk50 = frandmod(2) + 1;
                    com->unk54 = 1;
                } else if (com->dif == 2) {
                    com->unk4C = frandmod(30) + 30;
                    com->unk50 = frandmod(2) + 1;
                    com->unk54 = 0;
                } else if (com->dif == 3) {
                    com->unk4C = 1;
                    com->unk50 = frandmod(3) + 2;
                    com->unk54 = 0;
                }
                com->sub = 1;
            } else if (com->dif == 0) {
                if ((u32)frandmod(6) != 0) {
                    com->sub = 3;
                } else {
                    com->sub = 2;
                }
            } else if (com->dif == 1) {
                if ((u32)frandmod(4) != 0) {
                    com->sub = 3;
                } else {
                    com->sub = 2;
                }
            } else if (com->dif == 2) {
                if ((u32)frandmod(2) != 0) {
                    com->sub = 3;
                } else {
                    com->sub = 2;
                }
            } else if (com->dif == 3) {
                com->sub = 2;
            }
            break;
        case 1:
            if (--com->unk4C == 0) {
                com->mode = 2;
                com->sub = 0;
            }
            break;
        case 2:
            n = 0;
            for (i = 0; i < 3; i++) {
                if (game->chaser[i]->out == 0) {
                    list[n++] = game->chaser[i]->no;
                }
            }
            if (n != 0) {
                Hu3DModelPosGet(game->players[list[frandmod(n)]].model, &pos);
                com->pos[0] = pos;
                com->pos[0].y = 700.0f;
                com->unk4C = frandmod(2);
                com->mode = 1;
                com->sub = 0;
            } else {
                com->mode = 0;
                com->sub = 0;
            }
            break;
        case 3:
            com->pos[0].x = 110.0f + (-600.0f + (u32)frandmod(980));
            com->pos[0].z = (600.0f - (u32)frandmod(980)) - 110.0f;
            com->pos[0].y = 700.0f;
            com->unk4C = frandmod(2);
            com->mode = 1;
            com->sub = 0;
            break;
    }
    com->btnDown = 0;
    com->btn = 0;
    com->stkX = 0;
    com->stkY = 0;
}

/* Solo COM, mode 1: walk to the target point. */
void fn_1_7800(M721GAME *game, M721COM *com)
{
    f32 dist;

    if (com->pos[0].x < -490.0f) {
        com->mode = 0;
        com->sub = 0;
        return;
    }
    if (com->pos[0].x > 490.0f) {
        com->mode = 0;
        com->sub = 0;
        return;
    }
    if (com->unk4C == 0) {
        dist = fn_1_89A0(game, com, &com->pos[0], &com->dist[0]);
        fn_1_7308(com, com->dist[0]);
        com->btnDown = 0;
        com->btn = 0;
    } else {
        dist = fn_1_89A0(game, com, &com->pos[0], &com->dist[0]);
        fn_1_7308(com, com->dist[0]);
        fn_1_72F0(com, com->player->mg->mode == 1 ? 0 : 0x100, 0x100);
    }
    if (dist < 20.0f) {
        com->unk4C = 0;
        com->unk50 = 0;
        if (com->dif == 0) {
            if ((u32)frandmod(5) != 0) {
                com->mode = 0;
                com->sub = 0;
            } else {
                com->unk54 = 1;
                com->mode = 2;
                com->sub = 0;
            }
        } else if (com->dif == 1) {
            if ((u32)frandmod(3) != 0) {
                com->mode = 0;
                com->sub = 0;
            } else {
                com->unk54 = 1;
                com->mode = 2;
                com->sub = 0;
            }
        } else {
            com->unk54 = 1;
            com->mode = 2;
            com->sub = 0;
        }
    }
}

/* Solo COM, mode 2: pick a segment to jump to. */
void fn_1_7B28(M721GAME *game, M721COM *com)
{
    s32 deco;
    f32 dist;
    Vec pos;

    if (com->unk54 == 1) {
        com->unk68 = fn_1_871C(game, com, 0);
        com->unk54 = 0;
    } else {
        for (deco = 3; deco >= 0; deco--) {
            com->unk68 = fn_1_871C(game, com, deco);
            if (com->unk68 != -1) {
                break;
            }
        }
    }
    if (com->dif == 0) {
        if ((u32)frandmod(2) == 0 && com->unk58 < 3) {
            if (com->unk68 != 0) {
                com->unk68--;
            } else {
                com->unk68++;
            }
            com->unk58++;
        } else {
            com->unk58 = 0;
        }
    } else if (com->dif == 1) {
        if ((u32)frandmod(3) == 0 && com->unk58 < 3) {
            if (com->unk68 != 0) {
                com->unk68--;
            } else {
                com->unk68++;
            }
            com->unk58++;
        } else {
            com->unk58 = 0;
        }
    }
    if (com->unk68 != -1) {
        pos = fn_1_87F4(game, com, com->unk68);
        com->pos[0] = pos;
        dist = fn_1_89A0(game, com, &com->pos[0], &com->dist[0]);
        if (dist < 300.0f) {
            com->mode = 4;
            com->sub = 0;
        } else {
            com->mode = 3;
            com->sub = 0;
        }
    } else {
        com->mode = 0;
        com->sub = 0;
    }
}

/* Solo COM, mode 3: run to the chosen segment. */
void fn_1_7D44(M721GAME *game, M721COM *com)
{
    s32 tbl[4] = { 5, 4, 3, 2 };
    M721SEG *seg;
    f32 dist;

    switch (com->sub) {
        case 0:
            seg = &game->seg[com->unk68];
            if (seg->lane->idx == com->player->lane) {
                dist = fn_1_89A0(game, com, &com->pos[0], &com->dist[0]);
                if (com->player->lane == 1) {
                    if (com->dist[0] < 0.0f) {
                        com->sub = 10;
                    } else {
                        com->sub = 20;
                    }
                } else if (com->dist[0] > 0.0f) {
                    com->sub = 10;
                } else {
                    com->sub = 20;
                }
            } else if ((u32)frandmod(tbl[com->dif]) != 0) {
                com->sub = 10;
            } else {
                com->sub = 20;
            }
            break;
        case 10:
            if (fn_1_8A60(game, com->unk68) == 0) {
                com->mode = 0;
                com->sub = 0;
                break;
            }
            com->pos[0] = fn_1_87F4(game, com, com->unk68);
            dist = fn_1_89A0(game, com, &com->pos[0], &com->dist[0]);
            com->btnDown = 0;
            com->btn = 0;
            fn_1_7308(com, com->dist[0]);
            if (dist < 300.0f) {
                com->mode = 4;
                com->sub = 0;
            }
            break;
        case 20: {
            if (fn_1_8A60(game, com->unk68) == 0) {
                com->mode = 0;
                com->sub = 0;
                break;
            }
            com->pos[0] = fn_1_87F4(game, com, com->unk68);
            dist = fn_1_89A0(game, com, &com->pos[0], &com->dist[0]);
            fn_1_7308(com, com->dist[0]);
            fn_1_72F0(com, com->player->mg->mode == 1 ? 0 : 0x100, 0x100);
            if (dist < 300.0f) {
                com->mode = 4;
                com->sub = 0;
            }
            break;
        }
    }
}

/* Solo COM, mode 4: jump onto the segment. */
void fn_1_8158(M721GAME *game, M721COM *com)
{
    f32 dist;

    switch (com->sub) {
        case 0:
            if (fn_1_8A60(game, com->unk68) == 0) {
                com->mode = 0;
                com->sub = 0;
                break;
            }
            com->pos[0] = fn_1_87F4(game, com, com->unk68);
            dist = fn_1_89A0(game, com, &com->pos[0], &com->dist[0]);
            fn_1_7308(com, com->dist[0]);
            if (com->player->mg->motNo != 3) {
                com->btnDown = 0x100;
                com->btn = 0x100;
                com->unk4C = 4;
                com->sub++;
            } else {
                com->btnDown = 0;
                com->btn = 0x100;
                com->sub = 10;
            }
            break;
        case 1:
            if (--com->unk4C == 0) {
                com->btnDown = 0;
                com->btn = 0x100;
                com->sub = 10;
            }
            break;
        case 10:
            if (fn_1_8A60(game, com->unk68) == 0) {
                com->mode = 0;
                com->sub = 0;
                break;
            }
            if (com->player->mg->mode != 1) {
                com->stkX = 0;
                com->stkY = 0;
                com->btnDown = 0;
                com->btn = 0;
                com->sub = 0;
                break;
            }
            com->pos[0] = fn_1_87F4(game, com, com->unk68);
            dist = fn_1_89A0(game, com, &com->pos[0], &com->dist[0]);
            if (dist < 50.0f) {
                com->btnDown = 0;
                com->btn = 0;
                com->sub++;
            } else {
                if (dist > 150.0f) {
                    com->btnDown = 0;
                    com->btn = 0x100;
                } else {
                    com->btnDown = 0;
                    com->btn = 0;
                }
                fn_1_7308(com, com->dist[0]);
            }
            break;
        case 11:
            com->btnDown = 0x100;
            com->btn = 0;
            com->sub++;
            break;
        case 12:
            com->btnDown = 0;
            com->btn = 0;
            com->stkX = 0;
            com->stkY = 0;
            if (com->player->mg->motNo == 0) {
                com->mode = 0;
                com->sub = 0;
            }
            break;
    }
}

/* Lists the decorated, not yet taken segments of each lane with their distance from the player. */
void fn_1_8580(M721GAME *game, M721COM *com)
{
    MGACTOR *actor = com->player->mg->actor;
    M721LANE *lane = game->lane;
    s32 i;
    s32 j;
    Vec pos;
    Vec d;

    com->orderCount = 0;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 6; j++) {
            if ((lane[i].seg[j + 2]->flags & 4) && !(lane[i].seg[j + 2]->flags & 8)) {
                pos = lane[i].seg[j + 2]->world;
                pos.x += lane[i].ofs.x;
                pos.z += lane[i].ofs.z;
                PSVECSubtract(&pos, &actor->pos, &d);
                d.y = 0.0f;
                com->orderDist[com->orderCount] = PSVECMag(&d);
                com->order[com->orderCount] = lane[i].seg[j + 2]->id;
                com->orderCount++;
            }
        }
    }
}

/* Lead position on a segment: where it will be when the player gets there. */
Vec fn_1_87F4(M721GAME *game, M721COM *com, s16 idx)
{
    MGACTOR *actor = com->player->mg->actor;
    M721SEG *seg = &game->seg[idx];
    Vec pos;
    Vec d;
    f32 ofs;
    f32 lead;
    f32 lead2;
    f32 dist;

    pos = seg->world;
    pos.x += seg->lane->ofs.x;
    pos.z += seg->lane->ofs.z;
    ofs = 100.0f;
    if (seg->lane->idx == 1) {
        lead = -ofs;
    } else {
        lead = ofs;
    }
    pos.x += lead;
    PSVECSubtract(&pos, &actor->pos, &d);
    d.y = 0.0f;
    dist = PSVECMag(&d);
    ofs = 4.1666665f * (dist / 10.0f);
    if (seg->lane->idx == 1) {
        lead2 = -ofs;
    } else {
        lead2 = ofs;
    }
    pos.x += lead2;
    return pos;
}

/* Chaser COM: scans for threats, picks a heading that avoids them and steers by it. */
void fn_1_8BCC(M721GAME *game, M721COM *com)
{
    MGACTOR *actor = com->player->mg->actor;
    s32 waitTbl[4] = { 4, 3, 2, 2 };
    f32 heading;
    f32 heading2;
    f32 rate;
    f32 rate2;

    fn_1_9110(game, com, 205.0f);
    fn_1_9360(game, com, 165.0f);
    fn_1_9540(game, com, 175.0f);
    fn_1_96D0(game, com);
    if (com->dif == 0) {
        com->fxCount = 0;
    } else if (com->dif == 1) {
        if (com->unk4C != 0) {
            com->fxCount = 0;
        } else if ((u32)frandmod(10) < 4) {
            com->fxCount = 0;
        }
    } else if (com->dif == 2) {
        if (com->fxCount > 5) {
            com->fxCount /= 2;
        }
    }
    if (com->unk5C != 0) {
        com->unk5C--;
    }
    if (com->unk4C == 0 || com->fxCount != 0) {
        if (com->fxCount != 0 || com->nearCount != 0 || com->spotCount != 0) {
            if (fn_1_A7CC(game, com, actor->rotY, &heading) == 1) {
                if (fn_1_A338(game, com, heading, &heading2) == 1 && heading != heading2) {
                    com->unk5C = 24;
                }
                if (com->unk5C == 0) {
                    fn_1_9044(com, heading);
                    com->unk4C = 10;
                    com->unk50 = 0;
                    if ((u32)frandmod(2) == 0) {
                        rate = 1.0f;
                    } else {
                        rate = -1.0f;
                    }
                    com->dist[0] = rate;
                }
            } else if (com->unk50 == 0) {
                fn_1_9044(com, 45.0f + actor->rotY);
                com->unk50 = 30;
            } else {
                com->unk50--;
            }
        } else if ((u32)frandmod(waitTbl[com->dif]) != 0) {
            fn_1_9104(com, 0, 0);
            com->dist[0] = 0.0f;
            if (com->dif < 2) {
                com->unk4C = 30;
            } else {
                com->unk4C = frandmod(60) + 30;
            }
        } else {
            fn_1_9044(com, actor->rotY + (u32)frandmod(90) - 45.0f);
            if ((u32)frandmod(2) == 0) {
                rate2 = 1.0f;
            } else {
                rate2 = -1.0f;
            }
            com->dist[0] = rate2;
            com->unk4C = frandmod(60) + 30;
        }
    } else {
        com->unk4C--;
        if (com->spotCount != 0) {
            if (fn_1_9F8C(game, com, actor->rotY, &heading) == 1) {
                fn_1_9044(com, heading);
            }
        } else if (com->nearCount != 0) {
            com->unk4C = 0;
        } else if (fn_1_A338(game, com, actor->rotY, &heading) == 1) {
            fn_1_9044(com, heading);
        } else if (0.0f != com->dist[0]) {
            actor->rotY = actor->rotY + com->dist[0];
            fn_1_9044(com, actor->rotY);
        }
    }
    MgPlayerPadSet(com->player->mg, com->stkX, com->stkY, 0, 0);
}

/* Chaser COM: lists the effect objects within radius (distance and bearing). */
s32 fn_1_9110(M721GAME *game, M721COM *com, f32 radius)
{
    MGACTOR *actor = com->player->mg->actor;
    M721FX *fx;
    Vec d;
    Vec p;
    f32 dist;
    f32 ang;
    f32 limit;
    s32 i;

    com->fxCount = 0;
    com->fxRadius = radius;
    for (i = 0; i < 24; i++) {
        fx = &game->fx[i];
        if (fx->state != 0) {
            if (fx->state != 1 && fx->state != 5) {
                PSVECSubtract(&fx->actor->pos, &actor->pos, &d);
            } else {
                Hu3DModelPosGet(fx->mdl[0], &p);
                PSVECSubtract(&p, &actor->pos, &d);
            }
            d.y = 0.0f;
            dist = PSVECMag(&d);
            ang = 180.0 * (atan2(d.x, d.z) / M_PI);
            M721_ANG_NORM(ang);
            if (fx->state == 5) {
                limit = 355.0f;
            } else if (fx->state == 4) {
                if (fx->unk1A < 12) {
                    limit = 355.0f;
                }
            } else {
                limit = radius;
            }
            if (dist < limit) {
                com->fxThr[com->fxCount].dist = dist;
                com->fxThr[com->fxCount].ang = ang;
                com->fxId[com->fxCount] = fx->id;
                com->fxCount++;
            }
        }
    }
    return com->fxCount;
}

/* Chaser COM: lists the other chasers within radius. */
s32 fn_1_9360(M721GAME *game, M721COM *com, f32 radius)
{
    MGACTOR *actor = com->player->mg->actor;
    MGACTOR *other;
    Vec d;
    f32 dist;
    f32 ang;
    s32 i;

    com->nearCount = 0;
    com->nearRadius = radius;
    for (i = 0; i < 4; i++) {
        if (com->player->no != game->players[i].no && game->players[i].out == 0
            && game->solo->no != game->players[i].no) {
            other = game->players[i].mg->actor;
            PSVECSubtract(&other->pos, &actor->pos, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            ang = 180.0 * (atan2(d.x, d.z) / M_PI);
            M721_ANG_NORM(ang);
            if (dist < radius) {
                com->nearThr[com->nearCount].dist = dist;
                com->nearThr[com->nearCount].ang = ang;
                com->nearCount++;
            }
        }
    }
    return com->nearCount;
}

/* Chaser COM: lists the marker spots within radius. */
s32 fn_1_9540(M721GAME *game, M721COM *com, f32 radius)
{
    MGACTOR *actor = com->player->mg->actor;
    Vec d;
    f32 dist;
    f32 ang;
    s32 i;

    com->spotCount = 0;
    com->spotRadius = radius;
    for (i = 0; i < 3; i++) {
        PSVECSubtract(&game->spot[i].pos, &actor->pos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        ang = 180.0 * (atan2(d.x, d.z) / M_PI);
        M721_ANG_NORM(ang);
        if (dist < radius) {
            com->spotThr[com->spotCount].dist = dist;
            com->spotThr[com->spotCount].ang = ang;
            com->spotCount++;
        }
    }
    return com->spotCount;
}

/* Chaser COM: flags the arena edges the chaser is close to (1 left, 0x10 right, 0x100 front, 0x1000 back). */
u16 fn_1_96D0(M721GAME *game, M721COM *com)
{
    MGACTOR *actor = com->player->mg->actor;

    com->wall = 0;
    if (actor->pos.x < -525.0f) {
        com->wall |= 0x1;
    }
    if (actor->pos.x > 525.0f) {
        com->wall |= 0x10;
    }
    if (actor->pos.z > 525.0f) {
        com->wall |= 0x100;
    }
    if (actor->pos.z < -525.0f) {
        com->wall |= 0x1000;
    }
    return com->wall;
}

/* Searches the nearest heading to ang that keeps clear of the effect objects. Unused. */
s32 fn_1_979C(M721GAME *game, M721COM *com, f32 ang, f32 *out)
{
    s32 left;
    s32 right;
    s32 i;
    s32 delta;
    f32 h;
    f32 diff;
    f32 limit;
    f32 rel;
    f32 span;

    for (left = 0; left < 180; left++) {
        h = ang;
        h -= left;
        M721_ANG_NORM(h);
        for (i = 0; i < com->fxCount; i++) {
            diff = com->fxThr[i].ang - h;
            M721_ANG_NORM(diff);
            rel = com->fxThr[i].dist - 105.0f;
            span = com->fxRadius - 105.0f;
            limit = 60.0f - 30.0f * rel / span;
            if (fabs(diff) < limit) {
                break;
            }
        }
        if (i == com->fxCount) {
            break;
        }
    }
    for (right = 0; right < 180; right++) {
        h = ang;
        h += right;
        M721_ANG_NORM(h);
        for (i = 0; i < com->fxCount; i++) {
            diff = com->fxThr[i].ang - h;
            M721_ANG_NORM(diff);
            rel = com->fxThr[i].dist - 105.0f;
            span = com->fxRadius - 105.0f;
            limit = 60.0f - 30.0f * rel / span;
            if (fabs(diff) < limit) {
                break;
            }
        }
        if (i == com->fxCount) {
            break;
        }
    }
    if (left != 180 || right != 180) {
        if (right < left) {
            delta = right;
        } else {
            delta = -left;
        }
        diff = delta;
        h = ang + diff;
        M721_ANG_NORM(h);
        *out = h;
        return 1;
    }
    return 0;
}

/* Same for the other chasers. Unused. */
s32 fn_1_9BE0(M721GAME *game, M721COM *com, f32 ang, f32 *out)
{
    MGACTOR *actor = com->player->mg->actor;
    s32 left;
    s32 right;
    s32 i;
    s32 delta;
    f32 h;
    f32 diff;
    f32 limit;
    f32 rel;
    f32 span;

    for (left = 0; left < 180; left++) {
        h = ang;
        h -= left;
        for (i = 0; i < com->nearCount; i++) {
            diff = com->nearThr[i].ang - h;
            M721_ANG_NORM(diff);
            rel = com->nearThr[i].dist - 110.0f;
            span = com->nearRadius - 110.0f;
            limit = 90.0f - 45.0f * rel / span;
            if (fabs(diff) < limit) {
                break;
            }
        }
        if (i == com->nearCount) {
            break;
        }
    }
    for (right = 0; right < 180; right++) {
        h = ang;
        h += right;
        for (i = 0; i < com->nearCount; i++) {
            diff = com->nearThr[i].ang - h;
            M721_ANG_NORM(diff);
            rel = com->nearThr[i].dist - 110.0f;
            span = com->nearRadius - 110.0f;
            limit = 90.0f - 45.0f * rel / span;
            if (fabs(diff) < limit) {
                break;
            }
        }
        if (i == com->nearCount) {
            break;
        }
    }
    if (left != 180 || right != 180) {
        if (right < left) {
            delta = right;
        } else {
            delta = -left;
        }
        diff = delta;
        h = ang + diff;
        M721_ANG_NORM(h);
        *out = h;
        return 1;
    }
    return 0;
}

/* Same for the marker spots. */
s32 fn_1_9F8C(M721GAME *game, M721COM *com, f32 ang, f32 *out)
{
    MGACTOR *actor = com->player->mg->actor;
    s32 left;
    s32 right;
    s32 i;
    s32 delta;
    f32 h;
    f32 diff;
    f32 limit;
    f32 rel;
    f32 span;

    for (left = 0; left < 180; left++) {
        h = ang;
        h -= left;
        for (i = 0; i < com->spotCount; i++) {
            diff = com->spotThr[i].ang - h;
            M721_ANG_NORM(diff);
            rel = com->spotThr[i].dist - 115.0f;
            span = com->spotRadius - 115.0f;
            limit = 90.0f - 45.0f * rel / span;
            if (fabs(diff) < limit) {
                break;
            }
        }
        if (i == com->spotCount) {
            break;
        }
    }
    for (right = 0; right < 180; right++) {
        h = ang;
        h += right;
        for (i = 0; i < com->spotCount; i++) {
            diff = com->spotThr[i].ang - h;
            M721_ANG_NORM(diff);
            rel = com->spotThr[i].dist - 115.0f;
            span = com->spotRadius - 115.0f;
            limit = 90.0f - 45.0f * rel / span;
            if (fabs(diff) < limit) {
                break;
            }
        }
        if (i == com->spotCount) {
            break;
        }
    }
    if (left != 180 || right != 180) {
        if (right < left) {
            delta = right;
        } else {
            delta = -left;
        }
        diff = delta;
        h = ang + diff;
        M721_ANG_NORM(h);
        *out = h;
        return 1;
    }
    return 0;
}

/* Chaser COM: picks a heading away from the arena edge (ang is the current heading). */
s32 fn_1_A338(M721GAME *game, M721COM *com, f32 ang, f32 *out)
{
    MGACTOR *actor = com->player->mg->actor;
    s32 quad;
    f32 r;
    f32 res;

    M721_ANG_NORM(ang);
    if (ang < -90.0f) {
        quad = 2;
    } else if (ang >= 90.0f) {
        quad = 3;
    } else if (ang < 0.0f) {
        quad = 0;
    } else {
        quad = 1;
    }
    r = (u32)frandmod(45);
    switch (com->wall) {
        case 0:
            break;
        case 0x1:
            if (quad == 0) {
                res = r;
            } else if (quad == 2) {
                res = 180.0f - r;
            } else {
                res = ang;
            }
            break;
        case 0x10:
            if (quad == 1) {
                res = -r;
            } else if (quad == 3) {
                res = -180.0f + r;
            } else {
                res = ang;
            }
            break;
        case 0x100:
            if (quad == 0) {
                res = -90.0f - r;
            } else if (quad == 1) {
                res = 90.0f + r;
            } else {
                res = ang;
            }
            break;
        case 0x1000:
            if (quad == 2) {
                res = -90.0f + r;
            } else if (quad == 3) {
                res = 90.0f - r;
            } else {
                res = ang;
            }
            break;
        case 0x101:
            if (quad == 0) {
                if (ang < -45.0f) {
                    res = -180.0f;
                } else {
                    res = 90.0f;
                }
            } else if (quad == 1) {
                res = 90.0f;
            } else if (quad == 2) {
                res = -180.0f;
            } else {
                res = ang;
            }
            break;
        case 0x1001:
            if (quad == 2) {
                if (ang < -135.0f) {
                    res = 90.0f;
                } else {
                    res = 0.0f;
                }
            } else if (quad == 0) {
                res = 0.0f;
            } else if (quad == 3) {
                res = 90.0f;
            } else {
                res = ang;
            }
            break;
        case 0x110:
            if (quad == 1) {
                if (ang > 45.0f) {
                    res = -180.0f;
                } else {
                    res = -90.0f;
                }
            } else if (quad == 0) {
                res = -90.0f;
            } else if (quad == 3) {
                res = -180.0f;
            } else {
                res = ang;
            }
            break;
        case 0x1010:
            if (quad == 3) {
                if (ang > 135.0f) {
                    res = -90.0f;
                } else {
                    res = 0.0f;
                }
            } else if (quad == 1) {
                res = 0.0f;
            } else if (quad == 2) {
                res = -90.0f;
            } else {
                res = ang;
            }
            break;
    }
    if (com->wall != 0) {
        *out = res;
        return 1;
    }
    return 0;
}

/* Chaser COM: the full heading search. Tries ang +- n degrees (n < 180) for a heading that clears the edge
 * flags and all three threat lists; returns 0 when none exists. */
s32 fn_1_A7CC(M721GAME *game, M721COM *com, f32 ang, f32 *out)
{
    s32 cnt[2];
    s32 dir;
    s32 k;
    s32 delta;
    f32 h;
    f32 diff;
    f32 limit;
    f32 rel;
    f32 span;
    M721FX *fx;
    f32 unused;

    for (dir = 0; dir < 2; dir++) {
        for (cnt[dir] = 0; cnt[dir] < 180; cnt[dir]++) {
            h = ang;
            if (dir == 0) {
                h -= cnt[0];
            } else {
                h += cnt[1];
            }
            M721_ANG_NORM(h);
            if (com->wall != 0
                && (((com->wall & 0x1) && h < 0.0f && 180.0f != h) || ((com->wall & 0x10) && h > 0.0f)
                    || ((com->wall & 0x100) && h > -90.0f && h < 90.0f)
                    || ((com->wall & 0x1000) && (h < -90.0f || h > 90.0f)))) {
                continue;
            }
            for (k = 0; k < com->fxCount; k++) {
                diff = com->fxThr[k].ang - h;
                M721_ANG_NORM(diff);
                fx = &game->fx[com->fxId[k]];
                if (fx->state == 5 || (fx->state == 4 && fx->unk1A < 12)) {
                    rel = com->fxThr[k].dist - 155.0f;
                    span = com->fxRadius - 155.0f;
                    limit = 120.0f - 30.0f * rel / span;
                    if (com->dif < 2) {
                        limit = 0.0f;
                    } else if (com->dif == 2) {
                        if ((u32)frandmod(4) == 0) {
                            limit = 0.0f;
                        }
                    } else if (com->fxCount > 3) {
                        limit = 0.0f;
                    }
                } else {
                    rel = com->fxThr[k].dist - 105.0f;
                    span = com->fxRadius - 105.0f;
                    limit = 60.0f - 30.0f * rel / span;
                }
                if (fabs(diff) < limit) {
                    break;
                }
            }
            if (k == com->fxCount) {
                for (k = 0; k < com->nearCount; k++) {
                    diff = com->nearThr[k].ang - h;
                    M721_ANG_NORM(diff);
                    unused = com->nearThr[k].dist;
                    rel = com->nearThr[k].dist - 110.0f;
                    span = com->nearRadius - 110.0f;
                    limit = 90.0f - 45.0f * rel / span;
                    if (fabs(diff) < limit) {
                        break;
                    }
                }
                if (k == com->nearCount) {
                    for (k = 0; k < com->spotCount; k++) {
                        diff = com->spotThr[k].ang - h;
                        M721_ANG_NORM(diff);
                        rel = com->spotThr[k].dist - 115.0f;
                        span = com->spotRadius - 115.0f;
                        limit = 90.0f - 45.0f * rel / span;
                        if (fabs(diff) < limit) {
                            break;
                        }
                    }
                    if (k == com->spotCount) {
                        break;
                    }
                }
            }
        }
    }
    if (cnt[0] != 180 || cnt[1] != 180) {
        if (cnt[1] < cnt[0]) {
            delta = cnt[1];
        } else {
            delta = -cnt[0];
        }
        diff = delta;
        h = ang + diff;
        M721_ANG_NORM(h);
        *out = h;
        return 1;
    }
    return 0;
}
