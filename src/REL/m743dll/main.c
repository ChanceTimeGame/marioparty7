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
#include "game/sprite.h"

/*
 * m743: 2v2 team minigame. Each team owns a cannon pair, a big board and a field of up to 17 targets ("items").
 * A player aims a reticle with the stick and fires with A; hits remove targets from the other side.
 * The first team to clear its own side (or the more advanced team when time runs out) wins the round;
 * best of 5 rounds, first to 3.
 * All work lives in one big struct (lbl_1_bss_4) that every routine takes as its first argument.
 * Field names are guesses from use.
 */

#define HU3D_ATTR_DISPOFF 1
#define M743_MOTATTR_4 0x40000004

extern s32 fontcolor;
extern u8 HuPadTrigL[4];
extern s16 print8(s16 x, s16 y, f32 scale, const char *fmt, ...);

typedef struct M743Com_s M743COM;
typedef struct M743Cannon_s M743CANNON;

/* Per-player data (0xCC). */
typedef struct M743Char_s {
    /* 0x00 */ s16 no;
    /* 0x02 */ s16 charNo;
    /* 0x04 */ s32 padNo;
    /* 0x08 */ s16 model;
    /* 0x0C */ s16 *motions;
    /* 0x10 */ s16 team;
    /* 0x12 */ s16 slot;
    /* 0x14 */ M743COM *com;
} M743CHAR; /* size 0x18 */

/* Stick/button source and COM brain (0x12C). */
struct M743Com_s {
    /* 0x00 */ s32 iscom;
    /* 0x04 */ s32 dif;
    /* 0x08 */ s32 stkX;
    /* 0x0C */ s32 stkY;
    /* 0x10 */ s32 btn;
    /* 0x14 */ M743CHAR *chr;
    /* 0x18 */ M743CANNON *cannon;
    /* 0x1C */ M743COM *partner;
    /* 0x20 */ s32 state;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 wait;
    /* 0x2C */ f32 dist[17];
    /* 0x70 */ s16 itemId[17];
    /* 0x92 */ s16 skip[17];
    /* 0xB4 */ s32 count;
    /* 0xB8 */ s32 hasTarget;
    /* 0xBC */ s32 target;
    /* 0xC0 */ Vec targetPos;
    /* 0xCC */ f32 ang;
    /* 0xD0 */ f32 dist2;
    /* 0xD4 */ s32 timer;
}; /* size 0xD8 */

/* One cannonball (0x4C into the cannon). */
typedef struct M743Shot_s {
    /* 0x00 */ u16 id;
    /* 0x02 */ s16 mdl2;
    /* 0x04 */ s16 mdl4;
    /* 0x06 */ s16 mdl6;
    /* 0x08 */ s16 mdl8;
    /* 0x0A */ s16 pad;
    /* 0x0C */ s32 state; /* 0 free, 1 flying, 2 landed, 3 splat */
    /* 0x10 */ s32 sub;
    /* 0x14 */ Vec pos;
    /* 0x20 */ f32 t;
    /* 0x24 */ f32 dt;
    /* 0x28 */ f32 knot[3];
    /* 0x34 */ Vec p0;
    /* 0x40 */ Vec p1;
    /* 0x4C */ Vec p2;
    /* 0x58 */ u8 unk58[0x7C - 0x58];
    /* 0x7C */ Vec vel;
    /* 0x88 */ MGACTOR *actor;
    /* 0x8C */ M743CANNON *cannon;
} M743SHOT; /* size 0x90 */

struct M743Cannon_s {
    /* 0x00 */ s16 no;
    /* 0x02 */ s16 team;
    /* 0x04 */ s16 slot;
    /* 0x06 */ s16 pad6;
    /* 0x08 */ Vec base;
    /* 0x14 */ s16 mdl14;
    /* 0x16 */ s16 mdl16;
    /* 0x18 */ s16 mdl18;
    /* 0x1A */ s16 mdl1A;
    /* 0x1C */ s16 particle;
    /* 0x1E */ s16 pad1E;
    /* 0x20 */ f32 angle;
    /* 0x24 */ f32 pitch;
    /* 0x28 */ f32 prevAngle;
    /* 0x2C */ s16 aimMdl;
    /* 0x2E */ s16 pad2E;
    /* 0x30 */ Vec aimPos;
    /* 0x3C */ Vec aimRot;
    /* 0x48 */ M743CHAR *owner;
    /* 0x4C */ M743SHOT shots[2];
    /* 0x16C */ s32 shotCount;
    /* 0x170 */ s16 cooldown;
    /* 0x172 */ s16 pad172;
    /* 0x174 */ s32 aimDir;
    /* 0x178 */ s32 phase;
    /* 0x17C */ f32 leverTime;
}; /* size 0x180 */

/* A target on the field (17 per side). */
typedef struct M743Item_s {
    /* 0x00 */ s16 id;
    /* 0x02 */ s16 mdl;
    /* 0x04 */ s16 mdl4;
    /* 0x06 */ s16 mdl6;
    /* 0x08 */ s16 *motions;
    /* 0x0C */ s16 type; /* 0 normal, 1 bonus */
    /* 0x0E */ s16 pad;
    /* 0x10 */ s32 state;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 timer;
    /* 0x1C */ s16 slot;
    /* 0x1E */ s16 team;
    /* 0x20 */ MGACTOR *actor;
    /* 0x24 */ Vec pos;
    /* 0x30 */ s32 wait;
} M743ITEM; /* size 0x34 */

typedef struct M743Team_s {
    /* 0x00 */ s16 no;
    /* 0x02 */ s16 mdl;
    /* 0x04 */ s16 mdl4;
    /* 0x06 */ s16 pad6;
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec shake;
    /* 0x20 */ s32 flags; /* 2 shaking, 4 animating */
    /* 0x24 */ s16 shakeTimer;
    /* 0x26 */ s16 pad26;
    /* 0x28 */ s32 locked;
    /* 0x2C */ s16 scoreBox;
    /* 0x2E */ s16 animMode;
    /* 0x30 */ s32 loops;
    /* 0x34 */ s16 score;
    /* 0x36 */ s16 sprA[3];
    /* 0x3C */ s16 sprB[3];
    /* 0x42 */ s16 sprGrp;
    /* 0x44 */ s16 scoreAnim;
    /* 0x46 */ s16 scoreTimer;
    /* 0x48 */ M743CANNON *cannons[2];
    /* 0x50 */ M743CHAR *members[2];
    /* 0x58 */ s16 slotFlag[17];
    /* 0x7A */ s16 bonusCount;
    /* 0x7C */ s16 count; /* targets left on this side */
    /* 0x7E */ s16 pad7E;
} M743TEAM; /* size 0x80 */

/* Step counters shared by the mode functions. */
typedef struct M743Seq_s {
    /* 0x00 */ s32 step;
    /* 0x04 */ s32 timer;
    /* 0x08 */ s32 sub;
    /* 0x0C */ s32 row;
    /* 0x10 */ s32 ease;
} M743SEQ; /* size 0x14 */

typedef struct M743Game_s {
    /* 0x0000 */ HUPROCESS *objman;
    /* 0x0004 */ s16 light;
    /* 0x0006 */ s16 pad6;
    /* 0x0008 */ Vec lightPos;
    /* 0x0014 */ Vec lightDir;
    /* 0x0020 */ GXColor lightCol;
    /* 0x0024 */ OMCAMERAVIEW cam;
    /* 0x0040 */ s16 models[28];
    /* 0x0078 */ s16 colMdl[2];
    /* 0x007C */ s16 motions[4][7];
    /* 0x00B4 */ s16 itemMot[6];
    /* 0x00C0 */ ANIMDATA *anim[3];
    /* 0x00CC */ M743CHAR chars[4];
    /* 0x012C */ M743COM com[4];
    /* 0x048C */ M743CANNON cannons[4];
    /* 0x0A8C */ M743ITEM items[34];
    /* 0x1174 */ M743TEAM teams[2];
    /* 0x1274 */ M743SEQ seq;
    /* 0x1288 */ s32 round;
    /* 0x128C */ s32 phase;
    /* 0x1290 */ MGTIMER *mgTimer;
    /* 0x1294 */ s32 active;
    /* 0x1298 */ s16 cfg[5][2];
    /* 0x12AC */ s32 winner;
    /* 0x12B0 */ s32 roundWinner;
} M743GAME; /* size 0x12B4 */

/* Particles spawned when a cannon fires. */
typedef struct M743Spark_s {
    /* 0x00 */ s16 on;
    /* 0x02 */ s16 age;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ Vec vel;
    /* 0x14 */ u8 pad14[0x2C - 0x14];
    /* 0x2C */ f32 size;
    /* 0x30 */ u8 pad30[4];
    /* 0x34 */ f32 unk34;
    /* 0x38 */ Vec accel;
    /* 0x44 */ u8 pad44[3];
    /* 0x47 */ u8 alpha;
} M743SPARK; /* size 0x48 */

typedef struct M743ParticleObj_s {
    /* 0x00 */ u8 unk0[0x1C];
    /* 0x1C */ void *user;
    /* 0x20 */ u8 unk20[0x30 - 0x20];
    /* 0x30 */ s16 count;
    /* 0x32 */ u8 unk32[0x48 - 0x32];
    /* 0x48 */ M743SPARK *sparks;
} M743PARTICLEOBJ;

void fn_1_D8(s16 mode, s16 frame);
void fn_1_180(s16 mode, s16 frame);
void fn_1_54C(s16 mode, s16 frame);
void fn_1_7CC(s16 mode, s16 frame);
void fn_1_F24(s16 mode, s16 frame);
void fn_1_13AC(s16 mode, s16 frame);
void fn_1_14CC(s16 mode, s16 frame);
void fn_1_1A3C(s16 mode, s16 frame);
void fn_1_1CBC(s16 mode, s16 frame);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, 0, fn_1_D8, fn_1_180, fn_1_54C, fn_1_7CC, fn_1_F24, fn_1_13AC, fn_1_14CC, fn_1_1A3C, fn_1_1CBC };
s32 lbl_1_data_28[28] = { 0x790000, 0x790001, 0x790002, 0x790003, 0x790004, 0x790005, 0x790006, 0x790007, 0x790008,
    0x790009, 0x79000A, 0x79000B, 0x79000C, 0x79000D, 0x79000E, 0x79000F, 0x790010, 0x790011, 0x790012, 0x790013,
    0x790014, 0x790015, 0x790016, 0x790017, 0x790018, 0x790019, 0x79001A, 0x790021 };
s32 lbl_1_data_98[6] = { 0x79001B, 0x79001D, 0x79001D, 0x79001E, 0x79001F, 0x790020 };
s32 lbl_1_data_B0[7] = { 0xB00000, 0xAA007E, 0xB0001D, 0xB0001E, 0xB0001F, 0xAA0031, 0xB00001 };

/* Bss, declared in reverse so it is emitted in address order. */
M743GAME lbl_1_bss_4;
s32 lbl_1_bss_0;

#pragma dont_inline on
void ObjectSetup(void)
{
    lbl_1_bss_4.objman = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_0);
}
#pragma dont_inline reset

void fn_1_1CF0(M743GAME *game);
void fn_1_2028(M743GAME *game);
void fn_1_2158(M743GAME *game);
void fn_1_2448(M743GAME *game);
void fn_1_26BC(M743GAME *game);
void fn_1_2C38(M743GAME *game, s16 idx);
void fn_1_2C78(M743GAME *game, M743TEAM *team, s16 mode);
void fn_1_2EE8(M743GAME *game, s16 team, s16 score);
void fn_1_2F5C(M743GAME *game);
void fn_1_329C(M743GAME *game);
void fn_1_37F0(M743GAME *game, M743CANNON *c);
Vec fn_1_3C5C(s16 team, Vec pos);
void fn_1_3D78(M743GAME *game, M743CANNON *c);
void fn_1_402C(M743GAME *game, M743CANNON *c);
void fn_1_4148(M743GAME *game, M743CANNON *c, Vec *pos);
void fn_1_4490(void *model, M743PARTICLEOBJ *obj);
void fn_1_45DC(M743GAME *game);
int fn_1_4668(COL_NARROW_PARAM *self, COL_NARROW_PARAM *other);
s32 fn_1_49B4(M743GAME *game, M743CANNON *c);
void fn_1_51D0(M743GAME *game, M743SHOT *shot);
void fn_1_5288(M743GAME *game);
void fn_1_5484(M743GAME *game, M743SHOT *shot, M743ITEM *item);
void fn_1_55C4(M743GAME *game, M743SHOT *shot, M743ITEM *item);
void fn_1_5668(M743GAME *game, M743SHOT *shot);
void fn_1_5978(M743GAME *game);
void fn_1_5D54(M743GAME *game);
M743ITEM *fn_1_5E48(M743GAME *game);
Vec fn_1_5EA4(s16 team, s16 slot);
M743ITEM *fn_1_6138(M743GAME *game, s16 team, s16 slot);
void fn_1_6524(M743GAME *game, s16 team, s16 slot);
void fn_1_6930(M743GAME *game, M743ITEM *item);
void fn_1_69C4(M743GAME *game, M743ITEM *item);
void fn_1_6AB8(M743GAME *game, M743ITEM *item);
M743ITEM *fn_1_6B44(M743GAME *game, s16 team, s16 slot);
void fn_1_6EF0(M743GAME *game, s16 team, s16 slot);
void fn_1_72A8(M743GAME *game, M743ITEM *item);
void fn_1_72F4(M743GAME *game, M743ITEM *item);
void fn_1_7364(M743GAME *game, M743ITEM *item);
void fn_1_748C(M743GAME *game);
void fn_1_75BC(M743GAME *game, s32 round);
s32 fn_1_778C(s32 *bag, s32 n);
void fn_1_7804(M743GAME *game, s16 team, s16 type);
void fn_1_78D0(M743GAME *game);
void fn_1_7A70(M743GAME *game);
f32 fn_1_8B34(s32 a, s32 b);
f32 fn_1_8B8C(s32 a, s32 b);
f32 fn_1_8C3C(s32 a, s32 b);
f32 fn_1_8CDC(s32 a, s32 b);
Vec fn_1_8D9C(f32 t, Vec *a, Vec *b);
s32 fn_1_94C8(s32 se, s16 model, s16 cam);
void fn_1_9710(M743GAME *game);
void fn_1_9A0C(M743GAME *game, M743COM *com);
void fn_1_9A4C(M743GAME *game, M743COM *com);
void fn_1_9A7C(M743GAME *game, M743COM *com);
void fn_1_9DA8(M743COM *com, s32 btn);
void fn_1_9DB0(M743COM *com, s32 x, s32 y);
void fn_1_9DBC(M743COM *com, f32 ang);
void fn_1_9E88(M743GAME *game, M743COM *com);
s32 fn_1_9FC4(M743GAME *game, M743COM *com, s32 idx);
s32 fn_1_A008(M743GAME *game, M743COM *com);
void fn_1_A2C4(M743GAME *game, M743COM *com);
s32 fn_1_A444(M743GAME *game, M743COM *com);
f32 fn_1_A4B4(M743GAME *game, M743COM *com);
M743SHOT *fn_1_A5DC(M743GAME *game, M743COM *com);
extern s16 lbl_1_data_124[5][2];
void fn_1_8210(f32 *t, Vec *pts, Vec *coef, s32 n);
Vec fn_1_883C(f32 x, f32 *t, Vec *pts, Vec *coef, s32 n);
void fn_1_8E14(M743GAME *game);

/* Mode 0: build everything. */
void fn_1_D8(s16 mode, s16 frame)
{
    M743GAME *game = &lbl_1_bss_4;

    fn_1_1CF0(game);
    fn_1_2028(game);
    fn_1_2158(game);
    fn_1_2448(game);
    fn_1_26BC(game);
    fn_1_329C(game);
    fn_1_5D54(game);
    fn_1_748C(game);
    game->mgTimer = MgTimerCreate(0);
    lbl_1_bss_0 = -1;
    game->seq.step = 0;
    game->seq.timer = 0;
    game->seq.sub = 0;
    MgActorExec();
    MgSeqModeNext();
}

/* Mode 1: cannons rise out of the floor, targets pop up. */
void fn_1_180(s16 mode, s16 frame)
{
    M743GAME *game = &lbl_1_bss_4;
    M743SEQ *seq = &game->seq;
    s32 tbl[5][7] = { { 0, 0, 3, 1, 2, 1, 0 }, { 0, 3, 4, 1, 2, 1, 2 }, { 0, 7, 3, 2, 1, 2, 0 },
        { 0, 10, 4, 2, 1, 2, 1 }, { 0, 14, 3, 1, 2, 1, 0 } };
    s32 i;
    s32 j;
    s32 base;
    f32 y;

    switch (seq->step) {
        case 0:
            if (seq->timer == 0) {
                MgSeqModeChangeOff();
                for (i = 0; i < 4; i++) {
                    game->cannons[i].base.y = -750.0f;
                    Hu3DModelPosSet(game->cannons[i].mdl14, game->cannons[i].base.x, -900.0f, game->cannons[i].base.z);
                    Hu3DModelPosSet(game->cannons[i].mdl16, game->cannons[i].base.x, -900.0f, game->cannons[i].base.z);
                }
                fn_1_2C78(game, &game->teams[0], 1);
                fn_1_2C78(game, &game->teams[1], 1);
                game->active = 1;
            }
            if (seq->timer++ <= 30) {
                break;
            }
            seq->step++;
            seq->timer = 0;
        case 1:
            y = -900.0f + 900.0f * fn_1_8C3C(seq->timer, 90);
            for (i = 0; i < 4; i++) {
                game->cannons[i].base.y = 150.0f + y;
                Hu3DModelPosSet(game->cannons[i].mdl14, game->cannons[i].base.x, y, game->cannons[i].base.z);
                Hu3DModelPosSet(game->cannons[i].mdl16, game->cannons[i].base.x, y, game->cannons[i].base.z);
            }
            if (seq->timer == 15) {
                HuAudFXPlay(0x644);
            }
            if (seq->timer++ > 90) {
                Hu3DMotionTimeSet(game->teams[0].mdl, 0.0f);
                Hu3DModelAttrSet(game->teams[0].mdl, HU3D_MOTATTR_PAUSE);
                seq->timer = 0;
                seq->step = 0;
                MgSeqModeNext();
            }
            break;
        case 2:
            break;
    }
    for (i = 0; i < 5; i++) {
        if (seq->sub == tbl[i][0]) {
            base = tbl[i][1];
            for (j = 0; j < tbl[i][2]; j++) {
                switch (tbl[i][3 + j]) {
                    case 0:
                        break;
                    case 1:
                        fn_1_6524(game, 0, (s16)(base + j));
                        fn_1_6524(game, 1, (s16)(base + j));
                        break;
                    case 2:
                        fn_1_6EF0(game, 0, (s16)(base + j));
                        fn_1_6EF0(game, 1, (s16)(base + j));
                        break;
                }
            }
        }
    }
    seq->sub++;
    fn_1_2F5C(game);
    fn_1_45DC(game);
    fn_1_5978(game);
    fn_1_7A70(game);
    fn_1_9710(game);
    MgActorExec();
}

/* Mode 2: score boxes fade in while waiting for the start. */
void fn_1_54C(s16 mode, s16 frame)
{
    M743GAME *game = &lbl_1_bss_4;
    M743SEQ *seq = &game->seq;
    s32 i;
    f32 f;

    if (lbl_1_bss_0 == -1) {
        lbl_1_bss_0 = HuAudBGMPlay(0x3B);
    }
    switch (seq->step) {
        case 0:
            for (i = 0; i < 34; i++) {
                if (game->items[i].state == 2) {
                    fn_1_6930(game, &game->items[i]);
                } else if (game->items[i].state == 6) {
                    fn_1_72A8(game, &game->items[i]);
                }
            }
            seq->timer = 0;
            MgScoreBoxDispSet(game->teams[0].scoreBox, 1);
            MgScoreBoxDispSet(game->teams[1].scoreBox, 1);
            MgScoreBoxTPLvlSet(game->teams[0].scoreBox, 0.0f);
            MgScoreBoxTPLvlSet(game->teams[1].scoreBox, 0.0f);
            for (i = 0; i < 3; i++) {
                HuSprAttrReset(game->teams[0].sprGrp, i + 3, 4);
                HuSprAttrReset(game->teams[1].sprGrp, i + 3, 4);
                HuSprTPLvlSet(game->teams[0].sprGrp, i + 3, 0.0f);
                HuSprTPLvlSet(game->teams[1].sprGrp, i + 3, 0.0f);
            }
            game->round = 0;
            game->phase = 0;
            seq->step++;
            break;
        case 1:
            if (seq->timer < 15) {
                seq->timer++;
                f = fn_1_8B34(seq->timer, 15);
                MgScoreBoxTPLvlSet(game->teams[0].scoreBox, f);
                MgScoreBoxTPLvlSet(game->teams[1].scoreBox, f);
                for (i = 0; i < 3; i++) {
                    HuSprTPLvlSet(game->teams[0].sprGrp, i + 3, f);
                    HuSprTPLvlSet(game->teams[1].sprGrp, i + 3, f);
                }
            }
            break;
    }
    fn_1_2F5C(game);
    fn_1_45DC(game);
    fn_1_5978(game);
    fn_1_7A70(game);
    fn_1_9710(game);
    MgActorExec();
}

/*
 * Mode 3: the rounds. phase 0 starts a round, 1 plays it, 2 and 3 show the result, 4 waits and loops.
 * Ends (MgSeqModeNext) once a team has 3 wins or no team can catch up in 5 rounds.
 */
void fn_1_7CC(s16 mode, s16 frame)
{
    M743GAME *game = &lbl_1_bss_4;
    s32 roundDone = 0;
    s32 gameDone = 0;
    s32 i;
    f32 f;

    switch (game->phase) {
        case 0:
            MgTimerParamSet(game->mgTimer, 600, 0, 0);
            MgTimerModeOnSet(game->mgTimer, 1);
            fn_1_75BC(game, game->round);
            fn_1_7804(game, 0, -1);
            fn_1_7804(game, 1, -1);
            fn_1_7804(game, 0, 1);
            fn_1_7804(game, 1, 1);
            HuAudFXPlay(0x646);
            fn_1_2C78(game, &game->teams[0], 2);
            fn_1_2C78(game, &game->teams[1], 2);
            for (i = 0; i < 4; i++) {
                Hu3DModelAttrReset(game->cannons[i].aimMdl, HU3D_ATTR_DISPOFF);
                Hu3DModelScaleSet(game->cannons[i].aimMdl, 0.001f, 1.0f, 0.001f);
            }
            game->teams[0].locked = game->teams[1].locked = 0;
            game->seq.ease = 0;
            game->roundWinner = -1;
            game->phase++;
            break;
        case 1:
            for (i = 0; i < 4; i++) {
                if (game->com[i].iscom != 0) {
                    fn_1_9A7C(game, &game->com[i]);
                }
            }
            if (game->seq.ease < 15) {
                game->seq.ease++;
                f = fn_1_8C3C(game->seq.ease, 15);
                for (i = 0; i < 4; i++) {
                    Hu3DModelScaleSet(game->cannons[i].aimMdl, f, 1.0f, f);
                }
            }
            if (game->teams[0].count == 0 || game->teams[1].count == 0) {
                MgTimerModeOffSet(game->mgTimer);
                MgTimerRecordDispOff(game->mgTimer);
                if (game->teams[0].count == 0 && game->teams[1].count == 0) {
                    game->roundWinner = (u32)frandmod(10) < 5 ? 0 : 1;
                } else if (game->teams[0].count == 0) {
                    game->roundWinner = 0;
                } else {
                    game->roundWinner = 1;
                }
                game->teams[game->roundWinner].score++;
                fn_1_2EE8(game, game->roundWinner, game->teams[game->roundWinner].score);
                roundDone = 1;
            } else if (MgTimerDoneCheck(game->mgTimer) == 1) {
                roundDone = 1;
            }
            if (roundDone == 1) {
                for (i = 0; i < 4; i++) {
                    fn_1_9A4C(game, &game->com[i]);
                }
                game->round++;
                game->teams[0].locked = game->teams[1].locked = 1;
                fn_1_5288(game);
                if (game->teams[0].score == 3 || game->teams[1].score == 3) {
                    gameDone = 1;
                }
                if (game->teams[0].score + 5 - game->round < 3 && game->teams[1].score + 5 - game->round < 3) {
                    gameDone = 1;
                }
                if (gameDone == 0) {
                    game->seq.timer = 60;
                    game->phase++;
                } else {
                    if (game->teams[0].score == 3 && game->teams[1].score < 3) {
                        game->winner = 0;
                    } else if (game->teams[1].score == 3 && game->teams[0].score < 3) {
                        game->winner = 1;
                    } else {
                        game->winner = -1;
                    }
                    game->seq.step = 0;
                    game->seq.timer = 60;
                    MgSeqModeNext();
                }
                game->seq.ease = 0;
            }
            break;
        case 2:
            if (game->seq.ease < 15) {
                game->seq.ease++;
                f = fn_1_8C3C(game->seq.ease, 15);
                for (i = 0; i < 4; i++) {
                    Hu3DModelScaleSet(game->cannons[i].aimMdl, 1.001 - f, 1.0f, 1.001 - f);
                }
                if (game->seq.ease == 15) {
                    for (i = 0; i < 4; i++) {
                        Hu3DModelAttrSet(game->cannons[i].aimMdl, HU3D_ATTR_DISPOFF);
                    }
                }
            }
            game->seq.timer--;
            if (game->seq.timer == 0) {
                for (i = 0; i < 2; i++) {
                    CharMotionShiftSet(game->teams[i].members[0]->charNo,
                        game->teams[i].members[0]->motions[game->roundWinner == i ? 2 : 3], 0.0f, 8.0f, 0);
                    CharMotionShiftSet(game->teams[i].members[1]->charNo,
                        game->teams[i].members[1]->motions[game->roundWinner == i ? 2 : 3], 0.0f, 8.0f, 0);
                }
                game->active = 0;
                if (game->roundWinner == 0) {
                    fn_1_2C78(game, &game->teams[0], 5);
                }
                if (game->roundWinner == 1) {
                    fn_1_2C78(game, &game->teams[1], 5);
                }
                fn_1_78D0(game);
                game->seq.timer = 120;
                game->phase++;
            }
            break;
        case 3:
            for (i = 0; i < 4; i++) {
                if (Hu3DMotionEndCheck(game->chars[i].model) == 1) {
                    CharMotionSet(game->chars[i].charNo, game->chars[i].motions[0]);
                    game->phase = 4;
                }
            }
            game->seq.timer--;
            break;
        case 4:
            if (game->seq.timer == 16) {
                for (i = 0; i < 4; i++) {
                    CharMotionShiftSet(game->chars[i].charNo, game->chars[i].motions[1], game->cannons[i].leverTime,
                        16.0f, HU3D_MOTATTR_PAUSE);
                }
            }
            if (game->seq.timer != 0) {
                game->seq.timer--;
            } else {
                game->active = 1;
                game->phase = 0;
            }
            break;
    }
    fn_1_2F5C(game);
    fn_1_45DC(game);
    fn_1_5978(game);
    fn_1_7A70(game);
    fn_1_9710(game);
    MgActorExec();
}

/* Mode 4: finish. The boards shrink and the cannons spin around to face the front. */
void fn_1_F24(s16 mode, s16 frame)
{
    M743GAME *game = &lbl_1_bss_4;
    M743SEQ *seq = &game->seq;
    s32 i;
    f32 f;
    f32 rot;
    f32 rot2;
    Vec v;
    Mtx m;

    if (lbl_1_bss_0 != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_0, 1000);
        lbl_1_bss_0 = -1;
    }
    switch (seq->step) {
        case 0:
            seq->sub = 0;
            for (i = 0; i < 4; i++) {
                CharMotionShiftSet(game->chars[i].charNo, game->motions[i][6], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            }
            seq->step++;
            break;
        case 1:
            if (game->seq.ease < 15) {
                game->seq.ease++;
                f = fn_1_8C3C(game->seq.ease, 15);
                for (i = 0; i < 4; i++) {
                    Hu3DModelScaleSet(game->cannons[i].aimMdl, 1.001 - f, 1.0f, 1.001 - f);
                }
                if (game->seq.ease == 15) {
                    for (i = 0; i < 4; i++) {
                        Hu3DModelAttrSet(game->cannons[i].aimMdl, HU3D_ATTR_DISPOFF);
                    }
                }
            }
            f = fn_1_8CDC(seq->sub, 60);
            for (i = 0; i < 4; i++) {
                if (game->cannons[i].angle < 0.0f) {
                    rot = game->cannons[i].angle + (-180.0f - game->cannons[i].angle) * f;
                } else {
                    rot = game->cannons[i].angle + (180.0f - game->cannons[i].angle) * f;
                }
                rot2 = game->cannons[i].angle - game->cannons[i].angle * f;
                Hu3DModelRotSet(game->cannons[i].mdl14, 0.0f, -180.0f + rot, 0.0f);
                Hu3DModelRotSet(game->cannons[i].owner->model, 0.0f, rot2, 0.0f);
                {
                    Vec off = { 0.0f, 0.0f, -60.0f };
                    Vec *src = &off;
                    v = *src;
                }
                PSMTXRotRad(m, 'Y', 0.017453292f * rot);
                PSMTXMultVec(m, &v, &v);
                PSVECAdd(&game->cannons[i].base, &v, &v);
                Hu3DModelPosSetV(game->cannons[i].owner->model, &v);
            }
            seq->sub++;
            if (seq->sub > 60) {
                seq->step++;
            }
            break;
        case 2:
            for (i = 0; i < 4; i++) {
                CharMotionShiftSet(game->chars[i].charNo, game->motions[i][0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            }
            seq->step++;
            break;
        case 3:
            break;
    }
    if (seq->timer != 0) {
        seq->timer--;
        if (seq->timer == 0) {
            fn_1_78D0(game);
        }
    }
    fn_1_2F5C(game);
    fn_1_7A70(game);
    fn_1_9710(game);
    MgActorExec();
}

/* Mode 5: report the winning team to the sequencer. */
void fn_1_13AC(s16 mode, s16 frame)
{
    M743GAME *game = &lbl_1_bss_4;
    M743SEQ *seq = &game->seq;
    s32 a;
    s32 b;

    seq->step = 0;
    if (game->winner < 0) {
        MgSeqDrawSet();
        MgSeqModeNext();
    } else {
        MgSeqWinSet(game->teams[game->winner].members[0]->charNo, game->teams[game->winner].members[1]->charNo, -1, -1);
        a = game->teams[game->winner].members[0]->no;
        if (!_CheckFlag(0x10010)) {
            GwPlayer[a].mgCoinBonus = 10;
        }
        b = game->teams[game->winner].members[1]->no;
        if (!_CheckFlag(0x10010)) {
            GwPlayer[b].mgCoinBonus = 10;
        }
        MgSeqModeNext();
    }
}

/* Mode 6: winners cheer, the losing side sinks, targets keep popping up on the winning field. */
void fn_1_14CC(s16 mode, s16 frame)
{
    M743GAME *game = &lbl_1_bss_4;
    M743SEQ *seq = &game->seq;
    s16 rows[5][4] = { { 0, 1, 2, -1 }, { 3, 4, 5, 6 }, { 7, 8, 9, -1 }, { 10, 11, 12, 13 }, { 14, 15, 16, -1 } };
    s32 i;
    s16 slot;
    f32 y;
    M743CHAR *chr;
    M743CANNON *c;
    Vec pos;

    switch (seq->step) {
        case 0:
            for (i = 0; i < 2; i++) {
                chr = game->teams[0].members[i];
                CharMotionShiftSet(chr->charNo, chr->motions[game->winner == 0 ? 4 : 5], 0.0f, 8.0f, 0);
                chr = game->teams[1].members[i];
                CharMotionShiftSet(chr->charNo, chr->motions[game->winner == 1 ? 4 : 5], 0.0f, 8.0f, 0);
            }
            if (game->winner == 0) {
                fn_1_2C78(game, &game->teams[0], 6);
            } else if (game->winner == 1) {
                fn_1_2C78(game, &game->teams[1], 6);
            }
            MgSeqModeChangeOff();
            seq->timer = 60;
            seq->sub = 0;
            seq->row = 0;
            seq->ease = 0;
            seq->step++;
            break;
        case 1:
            seq->timer--;
            if (seq->timer == 0) {
                seq->step++;
            }
            break;
        case 2:
            y = -900.0f * fn_1_8B8C(seq->timer, 90);
            for (i = 0; i < 2; i++) {
                if (game->winner != 0) {
                    c = game->teams[0].cannons[i];
                    c->base.y = 150.0f + y;
                    Hu3DModelPosSet(c->mdl14, c->base.x, y, c->base.z);
                    Hu3DModelPosSet(c->mdl16, c->base.x, y, c->base.z);
                    Hu3DModelPosGet(c->owner->model, &pos);
                    Hu3DModelPosSet(c->owner->model, pos.x, c->base.y, pos.z);
                    if (seq->timer == 0) {
                        HuAudFXPlay(0x650);
                    }
                }
                if (game->winner != 1) {
                    c = game->teams[1].cannons[i];
                    c->base.y = 150.0f + y;
                    Hu3DModelPosSet(c->mdl14, c->base.x, y, c->base.z);
                    Hu3DModelPosSet(c->mdl16, c->base.x, y, c->base.z);
                    Hu3DModelPosGet(c->owner->model, &pos);
                    Hu3DModelPosSet(c->owner->model, pos.x, c->base.y, pos.z);
                    if (seq->timer == 0) {
                        HuAudFXPlay(0x651);
                    }
                }
            }
            if (seq->timer++ > 90) {
                seq->step++;
                MgSeqModeChangeOn();
            }
            break;
        case 3:
            break;
    }
    if (game->winner >= 0) {
        switch (seq->sub) {
            case 0:
                for (i = 0; i < 4; i++) {
                    slot = rows[seq->row][i];
                    if (slot != -1) {
                        fn_1_6138(game, game->winner, slot);
                    }
                }
                seq->sub++;
                seq->ease = 45;
                break;
            case 1:
                seq->ease--;
                if (seq->ease == 0) {
                    seq->sub++;
                }
                break;
            case 2:
                for (i = 0; i < 17; i++) {
                    if (game->items[i].state == 2) {
                        fn_1_6930(game, &game->items[i]);
                    }
                }
                if (seq->row < 4) {
                    seq->row++;
                } else {
                    seq->row = 0;
                }
                for (i = 0; i < 4; i++) {
                    slot = rows[seq->row][i];
                    if (slot != -1) {
                        fn_1_6138(game, game->winner, slot);
                    }
                }
                seq->ease = 45;
                seq->sub = 1;
                break;
        }
        fn_1_7A70(game);
        fn_1_9710(game);
        MgActorExec();
    }
}

/* Mode 7: same target show without the cannon sinking. */
void fn_1_1A3C(s16 mode, s16 frame)
{
    M743GAME *game = &lbl_1_bss_4;
    M743SEQ *seq = &game->seq;
    s16 rows[5][4] = { { 0, 1, 2, -1 }, { 3, 4, 5, 6 }, { 7, 8, 9, -1 }, { 10, 11, 12, 13 }, { 14, 15, 16, -1 } };
    s32 i;
    s16 slot;

    if (game->winner >= 0) {
        switch (seq->sub) {
            case 0:
                for (i = 0; i < 4; i++) {
                    slot = rows[seq->row][i];
                    if (slot != -1) {
                        fn_1_6138(game, game->winner, slot);
                    }
                }
                seq->sub++;
                seq->ease = 45;
                break;
            case 1:
                seq->ease--;
                if (seq->ease == 0) {
                    seq->sub++;
                }
                break;
            case 2:
                for (i = 0; i < 17; i++) {
                    if (game->items[i].state == 2) {
                        fn_1_6930(game, &game->items[i]);
                    }
                }
                if (seq->row < 4) {
                    seq->row++;
                } else {
                    seq->row = 0;
                }
                for (i = 0; i < 4; i++) {
                    slot = rows[seq->row][i];
                    if (slot != -1) {
                        fn_1_6138(game, game->winner, slot);
                    }
                }
                seq->ease = 45;
                seq->sub = 1;
                break;
        }
        fn_1_7A70(game);
        fn_1_9710(game);
        MgActorExec();
    }
}

/* Mode 8: teardown. */
void fn_1_1CBC(s16 mode, s16 frame)
{
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}

/* Camera: fixed overview, rotation recovered from the eye/target direction. */
void fn_1_1CF0(M743GAME *game)
{
    Vec dir;
    Vec axisX = { 1.0f, 0.0f, 0.0f };
    Vec axisY = { 0.0f, 1.0f, 0.0f };
    Vec eye;
    Vec target;
    OMOBJ *obj;
    f32 dotY;
    f32 dotX;
    f32 tmpY;
    f32 ax;
    f32 tmpX;
    f32 ay;

    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 30.0f, 20.0f, 30000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    obj = omAddObjEx(game->objman, 0x7FDA, 0, 0, -1, omOutViewMulti);
    obj->work[0] = 1;
    {
        Vec eyeInit = { 0.0f, 2050.0f, 2380.0f };
        Vec *pe = &eyeInit;

        eye = *pe;
    }
    {
        Vec targetInit = { 0.0f, 46.0f, 168.0f };
        Vec *pt = &targetInit;

        target = *pt;
    }
    PSVECSubtract(&eye, &target, &dir);
    game->cam.zoom = PSVECMag(&dir);
    PSVECNormalize(&dir, &dir);
    game->cam.center = target;
    dotY = PSVECDotProduct(&axisY, &dir);
    tmpY = acos(dotY);
    ax = tmpY;
    game->cam.rot.x = (180.0f * ax) / M_PI - 90.0;
    dotX = PSVECDotProduct(&axisX, &dir);
    tmpX = acos(dotX);
    ay = tmpX;
    game->cam.rot.y = (180.0f * ay) / M_PI - 90.0;
    game->cam.rot.z = 0.0f;
    omCameraViewSetMulti(1, &game->cam);
}

void fn_1_2028(M743GAME *game)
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

/* Loads the stage models, the target motions and the sprite sheets. */
void fn_1_2158(M743GAME *game)
{
    s32 i;
    s16 mdl;

    for (i = 0; i < 28; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_28[i], HU_MEMNUM_OVL, HEAP_DATA));
        game->models[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    }
    for (i = 0; i < 6; i++) {
        game->itemMot[i] = Hu3DJointMotion(game->models[26], HuDataSelHeapReadNum(lbl_1_data_98[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x790022, HU_MEMNUM_OVL, HEAP_DATA));
    game->colMdl[0] = mdl;
    Hu3DModelPosSet(mdl, 400.0f, 100.0f, 0.0f);
    Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x790022, HU_MEMNUM_OVL, HEAP_DATA));
    game->colMdl[1] = mdl;
    Hu3DModelPosSet(mdl, -400.0f, 100.0f, 0.0f);
    Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
    game->anim[0] = HuSprAnimRead(HuDataSelHeapReadNum(0x790024, HU_MEMNUM_OVL, HEAP_DATA));
    game->anim[1] = HuSprAnimRead(HuDataSelHeapReadNum(0xBA000E, HU_MEMNUM_OVL, HEAP_DATA));
    game->anim[2] = HuSprAnimRead(HuDataSelHeapReadNum(0xBA000F, HU_MEMNUM_OVL, HEAP_DATA));
    MgActorColMapInit(game->colMdl, 2, 0x40);
    Hu3DZClearLayerSet(8);
}

/* Players: characters, motions, team slots and partner links. COM brains are cleared. */
void fn_1_2448(M743GAME *game)
{
    s32 count[2] = { 0, 0 };
    s32 i;
    s32 j;
    M743CHAR *chr;

    for (i = 0; i < 4; i++) {
        chr = &game->chars[i];
        chr->no = i;
        chr->charNo = GwPlayerConf[i].charNo;
        chr->padNo = GwPlayerConf[i].padNo;
        chr->team = GwPlayerConf[i].grp % 2;
        chr->slot = count[chr->team]++;
        game->teams[chr->team].members[chr->slot] = chr;
        chr->com = &game->com[i];
        chr->com->iscom = GwPlayerConf[i].iscom;
        chr->com->dif = GwPlayerConf[i].dif;
        chr->com->chr = chr;
        fn_1_9A0C(game, chr->com);
        chr->model = CharModelCreate(chr->charNo, 2);
        for (j = 0; j < 7; j++) {
            game->motions[i][j] = CharMotionCreate(chr->charNo, lbl_1_data_B0[j]);
        }
        CharMotionDataClose(chr->charNo);
        chr->motions = game->motions[i];
        CharMotionSet(chr->charNo, chr->motions[1]);
        CharModelAttrReset(chr->charNo, 1);
        CharModelAttrSet(chr->charNo, HU3D_MOTATTR_PAUSE);
        CharModelAttrReset(chr->charNo, HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(chr->model, 1);
    }
    for (i = 0; i < 4; i++) {
        chr = &game->chars[i];
        chr->com->partner = game->teams[chr->team].members[chr->slot == 0 ? 1 : 0]->com;
    }
}

/* Teams: boards, score boxes and the win markers. Also the shadow setup. */
void fn_1_26BC(M743GAME *game)
{
    Vec teamPos[2] = { { -400.0f, 0.0f, 0.0f }, { 400.0f, 0.0f, 0.0f } };
    f32 boxX[2] = { 64.0f, 512.0f };
    u8 chars[2];
    s32 i;
    s32 j;
    s16 mdl;
    f32 x;
    M743TEAM *team;
    Vec shadowPos;
    Vec up;
    Vec target;

    for (i = 0; i < 2; i++) {
        team = &game->teams[i];
        team->flags = 0;
        team->pos = teamPos[i];
        {
            Vec zero = { 0.0f, 0.0f, 0.0f };
            Vec *pz = &zero;
            team->shake = *pz;
        }
        team->locked = 1;
        team->animMode = 0;
        team->scoreAnim = 0;
        chars[0] = team->members[0]->charNo;
        chars[1] = team->members[1]->charNo;
        team->scoreBox = MgScoreBoxCreate(0x58, 0x30);
        if (i == 0) {
            MgScoreBoxColorSet(team->scoreBox, 250, 0, 30);
        } else {
            MgScoreBoxColorSet(team->scoreBox, 0, 50, 250);
        }
        MgScoreBoxPosSet(team->scoreBox, boxX[i], 60.0f);
        MgScoreBoxDispSet(team->scoreBox, 0);
        team->sprGrp = HuSprGrpCreate(6);
        for (j = 0; j < 3; j++) {
            team->sprA[j] = HuSprCreate(game->anim[1], 0x62, 0);
            team->sprB[j] = HuSprCreate(game->anim[2], 0x63, 0);
            HuSprGrpMemberSet(team->sprGrp, j, team->sprA[j]);
            HuSprGrpMemberSet(team->sprGrp, j + 3, team->sprB[j]);
            x = 60.0f + boxX[i] - 12.0f - 72.0f;
            HuSprPosSet(team->sprGrp, j, x + 24.0f * j, 60.0f);
            HuSprPosSet(team->sprGrp, j + 3, x + 24.0f * j, 60.0f);
            HuSprAttrSet(team->sprGrp, j, 4);
            HuSprAttrSet(team->sprGrp, j + 3, 4);
        }
        mdl = game->models[i + 1];
        team->mdl = mdl;
        Hu3DModelPosSetV(mdl, &team->pos);
        Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
        mdl = game->models[i + 3];
        team->mdl4 = mdl;
        Hu3DModelPosSetV(mdl, &team->pos);
        Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
    }
    mdl = game->models[0];
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DShadowMultiCreate(15.0f, 4000.0f, 5000.0f, 1);
    Hu3DShadowMultiTPLvlSet(0.3f, 1);
    {
        Vec posInit = { 0.0f, 4900.0f, 1.0f };
        Vec *pp = &posInit;
        shadowPos = *pp;
    }
    {
        Vec upInit = { 0.0f, 1.0f, 0.0f };
        Vec *pu = &upInit;
        up = *pu;
    }
    {
        Vec targetInit = { 0.0f, 0.0f, 0.0f };
        Vec *pt = &targetInit;
        target = *pt;
    }
    Hu3DShadowMultiPosSet(&shadowPos, &up, &target, 1);
    Hu3DShadowMultiSizeSet(0x1E0, 1);
    Hu3DModelShadowMapSet(game->teams[0].mdl4);
    Hu3DModelShadowMapSet(game->teams[1].mdl4);
}

/* Starts the shake of a team board. */
void fn_1_2C38(M743GAME *game, s16 idx)
{
    M743TEAM *team = &game->teams[idx];

    (void)(team->flags & 2);
    team->shakeTimer = 30;
    team->flags |= 2;
}

/* Plays one of the board animations (1 intro, 2 start, 3 hit, 4 hit big, 5 win, 6 lose). */
void fn_1_2C78(M743GAME *game, M743TEAM *team, s16 mode)
{
    team->animMode = mode;
    switch (mode) {
        case 1:
            Hu3DMotionStartEndSet(team->mdl, 0.0f, 139.0f);
            Hu3DMotionTimeSet(team->mdl, 0.0f);
            break;
        case 2:
            Hu3DMotionStartEndSet(team->mdl, 139.0f, 199.0f);
            Hu3DMotionTimeSet(team->mdl, 139.0f);
            break;
        case 3:
            Hu3DMotionStartEndSet(team->mdl, 209.0f, 239.0f);
            Hu3DMotionTimeSet(team->mdl, 209.0f);
            team->loops = 2;
            break;
        case 4:
            Hu3DMotionStartEndSet(team->mdl, 249.0f, 279.0f);
            Hu3DMotionTimeSet(team->mdl, 249.0f);
            break;
        case 5:
            Hu3DMotionStartEndSet(team->mdl, 289.0f, 349.0f);
            Hu3DMotionTimeSet(team->mdl, 289.0f);
            HuAudFXPlay(team->no == 0 ? 0x652 : 0x653);
            break;
        case 6:
            Hu3DMotionStartEndSet(team->mdl, 399.0f, 499.0f);
            Hu3DMotionTimeSet(team->mdl, 399.0f);
            break;
    }
    Hu3DModelAttrReset(team->mdl, HU3D_MOTATTR_PAUSE);
    if (mode != 6) {
        Hu3DModelAttrReset(team->mdl, HU3D_MOTATTR_LOOP);
    } else {
        Hu3DModelAttrSet(team->mdl, HU3D_MOTATTR_LOOP);
    }
    if (mode != 3) {
        Hu3DMotionSpeedSet(team->mdl, 1.0f);
    } else {
        Hu3DMotionSpeedSet(team->mdl, 2.0f);
    }
    team->flags |= 4;
}

/* Sets a team's win count and starts the win marker animation. */
void fn_1_2EE8(M743GAME *game, s16 idx, s16 score)
{
    M743TEAM *team = &game->teams[idx];

    HuSprAttrReset(team->sprGrp, score - 1, 4);
    team->score = score;
    team->scoreAnim = 1;
    team->scoreTimer = 0;
}

/* Per frame team board work: shake, animation end, win marker pop. */
void fn_1_2F5C(M743GAME *game)
{
    s32 i;
    M743TEAM *team;
    f32 f;
    Vec v;

    for (i = 0; i < 2; i++) {
        team = &game->teams[i];
        if (team->shakeTimer < 0) {
            team->flags &= ~2;
        }
        if (team->flags & 2) {
            team->shake.x = (5.0f + 5.0f * fn_1_8B34(team->shakeTimer, 30)) * sin(M_PI * (2160.0f * fn_1_8B34(team->shakeTimer, 30)) / 180.0);
            team->shake.y = 0.0f;
            team->shake.z = (10.0f + 10.0f * fn_1_8B34(team->shakeTimer, 30)) * sin(M_PI * (1080.0f * fn_1_8B34(team->shakeTimer, 30)) / 180.0);
            PSVECAdd(&team->shake, &team->pos, &v);
            Hu3DModelPosSetV(team->mdl, &v);
            Hu3DModelPosSetV(team->mdl4, &v);
            team->shakeTimer--;
        }
        if (team->flags & 4) {
            if (Hu3DMotionEndCheck(team->mdl) == 1) {
                if (team->animMode == 3) {
                    team->loops--;
                    if (team->loops != 0) {
                        Hu3DMotionTimeSet(team->mdl, 0.0f);
                    } else {
                        team->animMode = 0;
                        team->flags &= ~4;
                    }
                } else {
                    team->animMode = 0;
                    team->flags &= ~4;
                }
            }
        }
        switch (team->scoreAnim) {
            case 0:
                break;
            case 1:
                f = fn_1_8C3C(team->scoreTimer, 30);
                HuSprScaleSet(team->sprGrp, team->score - 1, 4.0 - 3.0 * f, 4.0 - 3.0 * f);
                HuSprTPLvlSet(team->sprGrp, team->score - 1, f);
                team->scoreTimer++;
                if (team->scoreTimer > 30) {
                    team->scoreAnim = 0;
                    HuAudFXPlay(i == 0 ? 0x64E : 0x64F);
                }
                break;
        }
    }
}

/* Cannons, levers and aim reticles. */
void fn_1_329C(M743GAME *game)
{
    Vec bases[4] = { { -540.0f, 150.0f, 800.0f }, { -200.0f, 150.0f, 800.0f }, { 200.0f, 150.0f, 800.0f },
        { 540.0f, 150.0f, 800.0f } };
    char *hou[4] = { "hook_hou0", "hook_hou1", "hook_hou2", "hook_hou3" };
    char *lever[4] = { "hook_lever0", "hook_lever1", "hook_lever2", "hook_lever3" };
    s32 i = 0;
    s32 j;
    M743CANNON *c;

    while (i < 4) {
        c = &game->cannons[i];
        c->no = i;
        c->team = i / 2;
        c->slot = i % 2;
        c->base = bases[i];
        c->phase = frandmod(90);
        c->aimDir = 0;
        c->leverTime = 11.0f;
        game->teams[c->team].cannons[c->slot] = c;
        c->mdl14 = game->models[i + 5];
        Hu3DModelPosSet(c->mdl14, c->base.x, 0.0f, c->base.z);
        Hu3DModelAttrReset(c->mdl14, HU3D_ATTR_DISPOFF);
        Hu3DModelLayerSet(c->mdl14, 1);
        c->mdl16 = Hu3DModelLink(game->models[14]);
        Hu3DModelPosSet(c->mdl16, c->base.x, 0.0f, c->base.z);
        Hu3DModelAttrReset(c->mdl16, HU3D_ATTR_DISPOFF);
        Hu3DModelLayerSet(c->mdl16, 1);
        c->mdl18 = Hu3DModelLink(game->models[i + 9]);
        Hu3DModelHookSet(c->mdl14, hou[i], c->mdl18);
        Hu3DModelAttrReset(c->mdl18, HU3D_ATTR_DISPOFF);
        Hu3DModelRotSet(c->mdl18, 0.0f, 0.0f, 0.0f);
        Hu3DModelLayerSet(c->mdl18, 1);
        c->mdl1A = Hu3DModelLink(game->models[13]);
        Hu3DModelHookSet(c->mdl14, lever[i], c->mdl1A);
        Hu3DModelAttrReset(c->mdl1A, HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(c->mdl1A, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(c->mdl1A, HU3D_MOTATTR_LOOP);
        c->aimMdl = Hu3DModelLink(game->models[i + 22]);
        c->aimPos.x = c->base.x;
        c->aimPos.y = 150.0f - c->slot;
        c->aimPos.z = 430.0f;
        {
            Vec zero = { 0.0f, 0.0f, 0.0f };
            Vec *zp = &zero;
            c->aimRot = *zp;
        }
        Hu3DModelLayerSet(c->aimMdl, 1);
        Hu3DModelPosSetV(c->aimMdl, &c->aimPos);
        Hu3DModelRotSetV(c->aimMdl, &c->aimRot);
        Hu3DModelShadowSet(c->aimMdl);
        c->shotCount = 0;
        for (j = 0; j < 2; j++) {
            c->shots[j].id = i * 2 + j;
            c->shots[j].state = 0;
            c->shots[j].mdl2 = Hu3DModelLink(game->models[c->team + 16]);
            c->shots[j].mdl4 = Hu3DModelLink(game->models[19]);
            c->shots[j].mdl6 = Hu3DModelLink(game->models[20]);
            c->shots[j].mdl8 = Hu3DModelLink(game->models[21]);
            Hu3DModelLayerSet(c->shots[j].mdl6, 1);
            Hu3DModelLayerSet(c->shots[j].mdl8, 1);
            Hu3DModelShadowSet(c->shots[j].mdl2);
        }
        for (j = 0; j < 4; j++) {
            if (c->team == game->chars[j].team && c->slot == game->chars[j].slot) {
                c->owner = &game->chars[j];
                game->chars[j].com->cannon = c;
            }
        }
        Hu3DModelPosSetV(c->owner->model, &c->base);
        Hu3DModelRotSet(c->owner->model, 0.0f, -180.0f, 0.0f);
        fn_1_402C(game, c);
        i++;
    }
}

static inline void fn_1_37F0_owner(M743CANNON *c, Vec *v, Mtx m)
{
    Vec back = { 0.0f, 0.0f, -60.0f };
    Vec *bp = &back;
    *v = *bp;
    PSMTXRotRad(m, 'Y', 0.017453292f * c->angle);
    PSMTXMultVec(m, v, v);
    PSVECAdd(&c->base, v, v);
    Hu3DModelPosSetV(c->owner->model, v);
    Hu3DModelRotSet(c->owner->model, 0.0f, c->angle, 0.0f);
}

/* Moves a cannon's reticle from the stick (human pad or COM) and turns the cannon and its owner. */
void fn_1_37F0(M743GAME *game, M743CANNON *c)
{
    Mtx m;
    Vec stick;
    Vec v;
    f32 ang;

    if (game->teams[c->team].locked == 0) {
        if (c->owner->com->iscom == 0) {
            stick.x = 0.17857143f * HuPadStkX[c->owner->padNo];
            stick.y = 0.0f;
            stick.z = -(0.17857143f * HuPadStkY[c->owner->padNo]);
        } else {
            stick.x = 0.17857143f * c->owner->com->stkX;
            stick.y = 0.0f;
            stick.z = -(0.17857143f * c->owner->com->stkY);
        }
    } else {
        Vec zero = { 0.0f, 0.0f, 0.0f };
        Vec *zp = &zero;
        stick = *zp;
    }
    PSVECAdd(&c->aimPos, &stick, &c->aimPos);
    c->aimPos = fn_1_3C5C(c->team, c->aimPos);
    Hu3DModelPosSetV(c->aimMdl, &c->aimPos);
    {
        PSVECSubtract(&c->aimPos, &c->base, &v);
        v.y = 0.0f;
        ang = 180.0 * (atan2(v.x, v.z) / M_PI);
    }
    while (ang >= 180.0f) {
        ang -= 360.0f;
    }
    while (ang < -180.0f) {
        ang += 360.0f;
    }
    c->angle = ang;
    Hu3DModelRotSet(c->mdl14, 0.0f, c->angle - 180.0f, 0.0f);
    fn_1_37F0_owner(c, &v, m);
    c->pitch = 25.0f * fn_1_8B34((s32)(430.0f - c->aimPos.z), 760) + 20.0f;
    Hu3DModelRotSet(c->mdl18, c->pitch, 0.0f, 0.0f);
}

#pragma dont_inline on
/* Keeps a reticle inside its team's half of the field. */
Vec fn_1_3C5C(s16 team, Vec pos)
{
    if (team == 0) {
        if (pos.x < -627.5f) {
            pos.x = -627.5f;
        }
        if (pos.x > -172.5f) {
            pos.x = -172.5f;
        }
    } else {
        if (pos.x < 172.5f) {
            pos.x = 172.5f;
        }
        if (pos.x > 627.5f) {
            pos.x = 627.5f;
        }
    }
    if (pos.z < -330.0f) {
        pos.z = -330.0f;
    }
    if (pos.z > 430.0f) {
        pos.z = 430.0f;
    }
    return pos;
}
#pragma dont_inline reset

/* Lever and cannon idle animation driven by the aim direction. */
void fn_1_3D78(M743GAME *game, M743CANNON *c)
{
    f32 delta = c->prevAngle - c->angle;
    f32 wob;

    c->prevAngle = c->angle;
    if (delta < 0.0f) {
        c->aimDir = 1;
    } else if (delta > 0.0f) {
        c->aimDir = 2;
    } else {
        c->aimDir = 0;
    }
    switch (c->aimDir) {
        case 0:
            if (c->leverTime < 11.0f) {
                c->leverTime += 1.0f;
            } else if (c->leverTime > 11.0f) {
                c->leverTime -= 1.0f;
            }
            Hu3DMotionTimeSet(c->owner->model, c->leverTime);
            Hu3DMotionTimeSet(c->mdl1A, c->leverTime);
            if (11.0f == c->leverTime) {
                wob = 0.98f - 0.02 * sin(M_PI * (360.0f * fn_1_8B34(c->phase, 90)) / 180.0);
                Hu3DModelScaleSet(c->owner->model, 1.0f, wob, 1.0f);
                if (c->phase < 90) {
                    c->phase++;
                } else {
                    c->phase = 0;
                }
            }
            break;
        case 1:
            if (c->leverTime > 0.0f) {
                c->leverTime -= 1.0f;
                Hu3DMotionTimeSet(c->owner->model, c->leverTime);
                Hu3DMotionTimeSet(c->mdl1A, c->leverTime);
            }
            break;
        case 2:
            if (c->leverTime < 20.0f) {
                c->leverTime += 1.0f;
                Hu3DMotionTimeSet(c->owner->model, c->leverTime);
                Hu3DMotionTimeSet(c->mdl1A, c->leverTime);
            }
            break;
    }
}

/* Smoke particle model for a cannon. */
void fn_1_402C(M743GAME *game, M743CANNON *c)
{
    M743PARTICLEOBJ *obj;
    M743SPARK *spark;
    s32 i;

    c->particle = Hu3DParticleCreate(game->anim[0], 16);
    Hu3DModelAttrSet(c->particle, 1);
    Hu3DModelLayerSet(c->particle, 1);
    Hu3DModelCameraSet(c->particle, 1);
    Hu3DParticleColSet(c->particle, 0xE0, 0xE0, 0xE0);
    Hu3DParticleScaleSet(c->particle, 1.0f);
    Hu3DParticleBlendModeSet(c->particle, 0);
    Hu3DParticleTPLvlSet(c->particle, 1.0f);
    Hu3DParticleHookSet(c->particle, (HU3D_PARTICLE_HOOK)fn_1_4490);
    obj = *(M743PARTICLEOBJ **)((u8 *)Hu3DData + c->particle * sizeof(HU3DMODEL) + 0x120);
    obj->user = c;
    spark = obj->sparks;
    for (i = 0; i < 16; i++, spark++) {
        spark->size = 0.0f;
        spark->on = 0;
        spark->age = 0;
    }
}

/* Resets the smoke particles of a cannon and places the emitter at pos. */
void fn_1_4148(M743GAME *game, M743CANNON *c, Vec *pos)
{
    M743PARTICLEOBJ *obj = *(M743PARTICLEOBJ **)((u8 *)Hu3DData + c->particle * sizeof(HU3DMODEL) + 0x120);
    M743SPARK *spark = obj->sparks;
    s32 i;
    f32 speed;
    f32 ang;

    for (i = 0; i < 16; i++, spark++) {
        spark->on = 1;
        spark->age = 0;
        speed = 4.0 + 0.2f * sin(M_PI * (u32)frandmod(180) / 180.0);
        ang = ((360.0f * i) / 16.0f) + 15.0 * sin(M_PI * (u32)frandmod(180) / 180.0);
        spark->accel.x = 35.0 * cos(M_PI * ang / 180.0);
        spark->accel.y = 35.0 * sin(M_PI * ang / 180.0);
        spark->accel.z = 0.0f;
        spark->vel.x = speed * cos(M_PI * ang / 180.0);
        spark->vel.y = speed * sin(M_PI * ang / 180.0);
        spark->vel.z = 1.0f;
        spark->unk34 = 0.0f;
        spark->size = 100.0f;
    }
    Hu3DModelAttrReset(c->particle, 1);
    Hu3DModelScaleSet(c->particle, 1.0f, 1.0f, 1.0f);
    Hu3DModelRotSet(c->particle, -c->pitch, c->angle, 0.0f);
    Hu3DModelPosSet(c->particle, pos->x, 35.0f + pos->y, pos->z);
}

/* Particle hook: ages the sparks and fades them out. */
void fn_1_4490(void *model, M743PARTICLEOBJ *obj)
{
    s32 done = 0;
    M743SPARK *spark = obj->sparks;
    s32 i;
    f32 f;

    for (i = 0; i < 16; i++, spark++) {
        if (spark->on != 0) {
            spark->age++;
            if (spark->age > 30) {
                spark->on = 0;
                done = 1;
            } else {
                f = fn_1_8C3C(spark->age, 30);
                PSVECAdd(&spark->accel, &spark->vel, &spark->accel);
                PSVECScale(&spark->vel, &spark->vel, 0.98f);
                spark->size *= 1.01;
                spark->alpha = 255.0f - 255.0f * fn_1_8B34(spark->age, 30);
            }
        }
    }
    DCStoreRangeNoSync(obj->sparks, obj->count * sizeof(M743SPARK));
    if (done != 0) {
        Hu3DModelAttrSet(((M743CANNON *)obj->user)->particle, 1);
    }
}

void fn_1_45DC(M743GAME *game)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        fn_1_37F0(game, &game->cannons[i]);
        if (game->active == 1) {
            fn_1_3D78(game, &game->cannons[i]);
        }
        fn_1_49B4(game, &game->cannons[i]);
    }
}

/* Cannonball hit callback. self id is cannon*2+shot, other id is 8+i (normal target) or 0x2A+i (bonus target). */
int fn_1_4668(COL_NARROW_PARAM *self, COL_NARROW_PARAM *other)
{
    M743CANNON *c;
    s32 ok;
    M743ITEM *item;
    M743GAME *game;
    M743SHOT *shot;
    s32 cIdx;
    s32 sIdx;
    s32 lim;

    game = &lbl_1_bss_4;
    ok = 1;
    cIdx = self->paramB / 2;
    sIdx = self->paramB % 2;
    c = &lbl_1_bss_4.cannons[cIdx];
    shot = &c->shots[sIdx];

    if (other->paramB >= 0x2A && shot->state == 1) {
        item = &game->items[other->paramB - 0x2A];
        if (item->state == 5 && item->timer < 6) {
            ok = 0;
        }
        if (ok != 0 && item->state != 7) {
            fn_1_5484(game, shot, item);
            fn_1_55C4(game, shot, item);
            fn_1_72F4(game, item);
            fn_1_2C38(game, item->team);
            fn_1_2C78(game, &game->teams[item->team], 4);
            fn_1_7804(game, item->team, game->teams[item->team].bonusCount + 2);
            game->teams[item->team].bonusCount++;
            omVibrate(game->teams[c->team].members[0]->no, 20, 20, 0);
            omVibrate(game->teams[c->team].members[1]->no, 20, 20, 0);
            HuAudFXPlay(0x646);
        }
    } else if (other->paramB >= 8 && shot->state == 1) {
        if ((item = &game->items[other->paramB - 8])->state == 1) {
            if (item->timer < 6) {
                ok = 0;
            } else {
                lim = 180.0f * fn_1_8C3C(item->timer - 1, 15) + -30.0f;
                if (shot->pos.y > lim) {
                    ok = 0;
                }
            }
        }
        if (ok != 0 && item->state != 3) {
            fn_1_5484(game, shot, item);
            fn_1_69C4(game, item);
            fn_1_6AB8(game, item);
            fn_1_2C78(game, &game->teams[item->team], 3);
            game->teams[item->team].count--;
        } else {
            fn_1_51D0(game, shot);
        }
    } else if (other->paramB < 8) {
        fn_1_51D0(game, shot);
        shot->sub = 1;
    }
    return 0;
}

/* Fires a cannonball if the owner pressed A. Returns 1 when a shot left the barrel. */
s32 fn_1_49B4(M743GAME *game, M743CANNON *c)
{
    M743SHOT *shot = NULL;
    s32 pressed = 0;
    s32 i;
    Vec off;
    Vec dir;
    Vec ey = { 0.0f, 1.0f, 0.0f };
    MGACTOR_PARAM param;
    Mtx m;
    f32 dist;
    f32 half;
    M743PARTICLEOBJ *obj;
    M743SPARK *spark;

    if (c->cooldown != 0) {
        c->cooldown--;
        return 0;
    }
    if (c->owner->com->iscom == 0) {
        if (HuPadBtnDown[c->owner->padNo] & 0x100) {
            pressed = 1;
        }
    } else if (c->owner->com->btn & 0x100) {
        pressed = 1;
    }
    if (c->shotCount >= 2) {
        return 0;
    }
    if (pressed == 0 || game->teams[c->team].locked == 1) {
        return 0;
    }
    for (i = 0; i < 2; i++) {
        if (c->shots[i].state == 0) {
            shot = &c->shots[i];
            break;
        }
    }
    if (shot != NULL) {
        omVibrate(c->owner->no, 20, 4, 4);
        switch (c->no) {
            case 0:
                HuAudFXPlay(0x647);
                break;
            case 1:
                HuAudFXPlay(0x648);
                break;
            case 2:
                HuAudFXPlay(0x649);
                break;
            case 3:
                HuAudFXPlay(0x64A);
                break;
        }
        c->cooldown = 45;
        shot->state = 1;
        shot->sub = 0;
        shot->cannon = c;
        {
            Vec launchInit = { 0.0f, 0.0f, 150.0f };
            Vec *pl = &launchInit;

            off = *pl;
        }
        PSMTXRotRad(m, 'Y', 0.017453292f * c->angle);
        PSMTXMultVec(m, &off, &off);
        off.y = 35.0f * fn_1_8B34((s32)(c->pitch - 20.0f), 25);
        PSVECAdd(&c->base, &off, &shot->p0);
        shot->p2 = c->aimPos;
        PSVECSubtract(&shot->p2, &shot->p0, &dir);
        dist = PSVECMag(&dir);
        half = (dist - 150.0f) / 2.0f;
        {
            Vec mid;

            mid = fn_1_8D9C(0.7f, &shot->p0, &shot->p2);
            shot->p1 = mid;
        }
        shot->p1.y = shot->p0.y + half;
        shot->knot[0] = 0.0f;
        shot->knot[1] = 0.7f;
        shot->knot[2] = 1.0f;
        dir.x = 0.0f;
        dir.y = half;
        dir.z = dist;
        PSVECNormalize(&dir, &dir);
        PSVECScale(&dir, &dir, 30.0f);
        shot->dt = 1.0f / (dist / dir.z);
        shot->t = 0.0f;
        shot->pos = shot->p0;
        param.height = 70.0f;
        param.radius = 35.0f;
        param.param = shot->id;
        param.type = 6;
        param.attr = 0;
        param.narrowHook = fn_1_4668;
        param.correctHookParam = 0;
        param.correctHook = 0;
        shot->actor = MgActorCreate(&param, shot->mdl2);
        MgActorPosSet(shot->actor, &shot->pos);
        MgActorGravitySet(shot->actor, 0.0f);
        Hu3DModelAttrReset(shot->mdl2, 1);
        Hu3DModelAttrReset(c->mdl18, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(c->mdl18, HU3D_MOTATTR_LOOP);
        Hu3DMotionTimeSet(c->mdl18, 8.0f);
        Hu3DModelAttrReset(c->aimMdl, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(c->aimMdl, HU3D_MOTATTR_LOOP);
        Hu3DMotionTimeSet(c->aimMdl, 0.0f);
        obj = *(M743PARTICLEOBJ **)((u8 *)Hu3DData + c->particle * sizeof(HU3DMODEL) + 0x120);
        spark = obj->sparks;
        {
            s32 k;
            f32 speed;
            f32 ang;

            for (k = 0; k < 16; k++, spark++) {
                spark->on = 1;
                spark->age = 0;
                speed = 4.0 + 0.2f * sin(M_PI * (u32)frandmod(180) / 180.0);
                ang = ((360.0f * k) / 16.0f) + 15.0 * sin(M_PI * (u32)frandmod(180) / 180.0);
                spark->accel.x = 35.0 * cos(M_PI * ang / 180.0);
                spark->accel.y = 35.0 * sin(M_PI * ang / 180.0);
                spark->accel.z = 0.0f;
                spark->vel.x = speed * cos(M_PI * ang / 180.0);
                spark->vel.y = speed * sin(M_PI * ang / 180.0);
                spark->vel.z = 1.0f;
                spark->unk34 = 0.0f;
                spark->size = 100.0f;
            }
        }
        Hu3DModelAttrReset(c->particle, 1);
        Hu3DModelScaleSet(c->particle, 1.0f, 1.0f, 1.0f);
        Hu3DModelRotSet(c->particle, -c->pitch, c->angle, 0.0f);
        Hu3DModelPosSet(c->particle, shot->p0.x, 35.0f + shot->p0.y, shot->p0.z);
        return 1;
    }
    return 0;
}

/* The shot hit the ground (or a wall): show the splash. */
void fn_1_51D0(M743GAME *game, M743SHOT *shot)
{
    shot->state = 2;
    Hu3DModelAttrSet(shot->mdl2, 1);
    MgPlayerColDisable(shot->actor);
    Hu3DModelPosSet(shot->mdl6, shot->pos.x, 35.0f + shot->pos.y, shot->pos.z);
    Hu3DModelAttrReset(shot->mdl6, 1);
    Hu3DModelAttrReset(shot->mdl6, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(shot->mdl6, HU3D_MOTATTR_LOOP);
    Hu3DMotionTimeSet(shot->mdl6, 0.0f);
    fn_1_94C8(0x64B, shot->mdl6, 1);
}

/* Round over: every shot still in the air splashes. */
void fn_1_5288(M743GAME *game)
{
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            if (game->cannons[i].shots[j].state == 1) {
                fn_1_51D0(game, &game->cannons[i].shots[j]);
            }
        }
    }
}

/* The shot hit a target: show the impact puff next to it. */
void fn_1_5484(M743GAME *game, M743SHOT *shot, M743ITEM *item)
{
    Vec dir;
    Vec itemPos;
    Vec shotPos;
    Vec out;

    shot->state = 3;
    Hu3DModelAttrSet(shot->mdl2, 1);
    MgPlayerColDisable(shot->actor);
    itemPos = item->pos;
    itemPos.y += 75.0f;
    shotPos = shot->pos;
    shotPos.y += 35.0f;
    PSVECSubtract(&item->pos, &shot->pos, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECScale(&dir, &dir, 35.0f);
    PSVECAdd(&shotPos, &dir, &out);
    Hu3DModelPosSetV(shot->mdl4, &out);
    Hu3DModelAttrReset(shot->mdl4, 1);
    Hu3DModelAttrReset(shot->mdl4, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(shot->mdl4, HU3D_MOTATTR_LOOP);
    Hu3DMotionTimeSet(shot->mdl4, 0.0f);
}

void fn_1_55C4(M743GAME *game, M743SHOT *shot, M743ITEM *item)
{
    s16 mdl = shot->mdl8;

    Hu3DMotionTimeSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
    Hu3DModelPosSet(mdl, item->pos.x, 100.0f + item->pos.y, item->pos.z);
}

/* Moves one flying shot along its three-point arc. */
void fn_1_5668(M743GAME *game, M743SHOT *shot)
{
    f32 y[3];
    f32 k[3];
    f32 t;
    Vec pos;

    if (shot->actor->colGroundAttr != 0) {
        shot->state = 2;
        Hu3DModelAttrSet(shot->mdl2, 1);
        MgPlayerColDisable(shot->actor);
        Hu3DModelPosSet(shot->mdl6, shot->pos.x, 35.0f + shot->pos.y, shot->pos.z);
        Hu3DModelAttrReset(shot->mdl6, 1);
        Hu3DModelAttrReset(shot->mdl6, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(shot->mdl6, HU3D_MOTATTR_LOOP);
        Hu3DMotionTimeSet(shot->mdl6, 0.0f);
        fn_1_94C8(0x64B, shot->mdl6, 1);
        return;
    }
    if (1.0f == shot->t) {
        shot->vel.y *= 1.05f;
        shot->vel.x *= 0.9f;
        shot->vel.z *= 0.9f;
        PSVECAdd(&shot->pos, &shot->vel, &shot->pos);
        MgActorPosSetRaw(shot->actor, &shot->pos);
        return;
    }
    k[0] = shot->knot[0];
    k[1] = shot->knot[1];
    k[2] = shot->knot[2];
    y[0] = shot->p0.y;
    y[1] = shot->p1.y;
    y[2] = shot->p2.y;
    t = shot->t;
    pos.x = shot->p0.x + t * (shot->p2.x - shot->p0.x);
    pos.z = shot->p0.z + t * (shot->p2.z - shot->p0.z);
    pos.y = y[2] * ((t - k[0]) / (k[2] - k[0])) * ((t - k[1]) / (k[2] - k[1]))
        + (y[0] * ((t - k[1]) / (k[0] - k[1])) * ((t - k[2]) / (k[0] - k[2]))
            + y[1] * ((t - k[0]) / (k[1] - k[0])) * ((t - k[2]) / (k[1] - k[2])));
    MgActorPosSetRaw(shot->actor, &pos);
    shot->t += shot->dt;
    if (shot->t > 1.0f) {
        shot->t = 1.0f;
        PSVECSubtract(&pos, &shot->pos, &shot->vel);
        shot->pos = pos;
    } else {
        shot->pos = pos;
    }
}

/* Per frame shot update. */
void fn_1_5978(M743GAME *game)
{
    s32 i;
    s32 j;
    M743SHOT *shot;
    Vec pos;
    f32 k[3];
    f32 y[3];
    f32 t;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            shot = &game->cannons[i].shots[j];
            switch (shot->state) {
                case 0:
                    break;
                case 1:
                    do {
                    if (shot->actor->colGroundAttr != 0) {
                        shot->state = 2;
                        Hu3DModelAttrSet(shot->mdl2, 1);
                        MgPlayerColDisable(shot->actor);
                        Hu3DModelPosSet(shot->mdl6, shot->pos.x, 35.0f + shot->pos.y, shot->pos.z);
                        Hu3DModelAttrReset(shot->mdl6, 1);
                        Hu3DModelAttrReset(shot->mdl6, HU3D_MOTATTR_PAUSE);
                        Hu3DModelAttrReset(shot->mdl6, HU3D_MOTATTR_LOOP);
                        Hu3DMotionTimeSet(shot->mdl6, 0.0f);
                        fn_1_94C8(0x64B, shot->mdl6, 1);
                        break;
                    }
                    if (1.0f == shot->t) {
                        shot->vel.y *= 1.05f;
                        shot->vel.x *= 0.9f;
                        shot->vel.z *= 0.9f;
                        PSVECAdd(&shot->pos, &shot->vel, &shot->pos);
                        MgActorPosSetRaw(shot->actor, &shot->pos);
                        break;
                    }
                    k[0] = shot->knot[0];
                    k[1] = shot->knot[1];
                    k[2] = shot->knot[2];
                    y[0] = shot->p0.y;
                    y[1] = shot->p1.y;
                    y[2] = shot->p2.y;
                    t = shot->t;
                    pos.x = shot->p0.x + t * (shot->p2.x - shot->p0.x);
                    pos.z = shot->p0.z + t * (shot->p2.z - shot->p0.z);
                    pos.y = y[2] * ((t - k[0]) / (k[2] - k[0])) * ((t - k[1]) / (k[2] - k[1]))
                        + (y[0] * ((t - k[1]) / (k[0] - k[1])) * ((t - k[2]) / (k[0] - k[2]))
                            + y[1] * ((t - k[0]) / (k[1] - k[0])) * ((t - k[2]) / (k[1] - k[2])));
                    MgActorPosSetRaw(shot->actor, &pos);
                    shot->t += shot->dt;
                    if (shot->t > 1.0f) {
                        shot->t = 1.0f;
                        PSVECSubtract(&pos, &shot->pos, &shot->vel);
                        shot->pos = pos;
                    } else {
                        shot->pos = pos;
                    }
                    } while (0);
                    break;
                case 2:
                    if (Hu3DMotionEndCheck(shot->mdl6) == 1) {
                        Hu3DModelAttrSet(shot->mdl6, 1);
                        shot->state = 0;
                    }
                    break;
                case 3:
                    if (Hu3DMotionEndCheck(shot->mdl4) == 1) {
                        Hu3DModelAttrSet(shot->mdl4, 1);
                        shot->state = 0;
                    }
                    break;
            }
        }
    }
}

/* Target models. */
void fn_1_5D54(M743GAME *game)
{
    s32 i;
    M743ITEM *item;

    for (i = 0; i < 34; i++) {
        item = &game->items[i];
        item->id = i;
        item->motions = game->itemMot;
        item->slot = -1;
        item->team = -1;
        item->state = 0;
        item->type = 0;
        item->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_28[26], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelAttrSet(item->mdl, 1);
        Hu3DModelShadowMapSet(item->mdl);
        item->mdl4 = Hu3DModelLink(game->models[18]);
        Hu3DModelAttrSet(item->mdl4, 1);
        Hu3DModelShadowMapSet(item->mdl4);
        item->mdl6 = Hu3DModelLink(game->models[15]);
        Hu3DModelAttrSet(item->mdl6, 1);
    }
}

/* First unused target slot, or NULL. */
M743ITEM *fn_1_5E48(M743GAME *game)
{
    M743ITEM *res = NULL;
    s32 i;

    for (i = 0; i < 34; i++) {
        if (game->items[i].state == 0) {
            res = &game->items[i];
            break;
        }
    }
    return res;
}

/* Field position of one of the 17 target slots on a team's side. */
Vec fn_1_5EA4(s16 team, s16 slot)
{
    Vec out;
    f32 x;

    if (slot < 3) {
        out.x = -160.0f + 160.0f * slot;
        out.z = -360.0f;
    } else if (slot < 7) {
        out.x = -240.0f + 160.0f * (slot - 3);
        out.z = -180.0f;
    } else if (slot < 10) {
        out.x = -160.0f + 160.0f * (slot - 7);
        out.z = 0.0f;
    } else if (slot < 14) {
        out.x = -240.0f + 160.0f * (slot - 10);
        out.z = 180.0f;
    } else {
        out.x = -160.0f + 160.0f * (slot - 14);
        out.z = 360.0f;
    }
    if (team == 0) {
        x = -400.0f;
    } else {
        x = 400.0f;
    }
    out.x += x;
    out.y = 0.0f;
    return out;
}

/* Spawns a normal target in a slot. */
M743ITEM *fn_1_6138(M743GAME *game, s16 team, s16 slot)
{
    M743ITEM *item = fn_1_5E48(game);

    if (item == NULL) {
        return; // MATCH HACK
    }
    item->state = 1;
    item->team = team;
    item->type = 0;
    item->timer = 0;
    item->wait = (u32)frandmod(300) + 30;
    item->slot = slot;
    item->pos = fn_1_5EA4(team, slot);
    item->pos.y = -50.0f;
    Hu3DModelPosSetV(item->mdl, &item->pos);
    Hu3DMotionSet(item->mdl, item->motions[2]);
    Hu3DMotionTimeSet(item->mdl, 15.0f);
    Hu3DModelAttrReset(item->mdl, 1);
    Hu3DModelAttrReset(item->mdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(item->mdl, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(item->mdl, M743_MOTATTR_4);
    fn_1_7364(game, item);
    return item;
}

/* Spawns a normal target that starts fully risen. */
void fn_1_6524(M743GAME *game, s16 team, s16 slot)
{
    M743ITEM *item = fn_1_6138(game, team, slot);

    Hu3DMotionTimeSet(item->mdl, 0.0f);
    item->timer = 15;
}

/* Target goes back down. */
void fn_1_6930(M743GAME *game, M743ITEM *item)
{
    MgPlayerColDisable(item->actor);
    if (item->state == 1) {
        Hu3DModelAttrReset(item->mdl, HU3D_MOTATTR_LOOP);
    } else {
        Hu3DMotionShiftSet(item->mdl, item->motions[2], 0.0f, 8.0f, 0);
    }
    Hu3DModelAttrReset(item->mdl, M743_MOTATTR_4);
    item->state = 4;
}

/* Target was hit. */
void fn_1_69C4(M743GAME *game, M743ITEM *item)
{
    if (item->state == 1) {
        fn_1_6930(game, item);
    } else {
        Hu3DMotionSet(item->mdl, item->motions[5]);
        Hu3DModelAttrReset(item->mdl, HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(item->mdl, M743_MOTATTR_4);
    }
    item->timer = 30;
    item->state = 3;
    fn_1_94C8(0x64C, item->mdl, 1);
}

void fn_1_6AB8(M743GAME *game, M743ITEM *item)
{
    Hu3DMotionTimeSet(item->mdl6, 0.0f);
    Hu3DModelAttrReset(item->mdl6, 1);
    Hu3DModelAttrReset(item->mdl6, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(item->mdl6, HU3D_MOTATTR_LOOP);
    Hu3DModelPosSet(item->mdl6, item->pos.x, 1.0f + item->pos.y, item->pos.z);
}

/* Spawns a bonus target in a slot. */
M743ITEM *fn_1_6B44(M743GAME *game, s16 team, s16 slot)
{
    M743ITEM *item = fn_1_5E48(game);

    if (item == NULL) {
        return; // MATCH HACK
    }
    item->state = 5;
    item->type = 1;
    item->team = team;
    item->timer = 0;
    item->slot = slot;
    item->pos = fn_1_5EA4(team, slot);
    item->pos.y = -50.0f;
    Hu3DModelPosSetV(item->mdl4, &item->pos);
    Hu3DMotionTimeSet(item->mdl4, 0.0f);
    Hu3DModelAttrSet(item->mdl4, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(item->mdl4, 1);
    fn_1_7364(game, item);
    return item;
}

/* Spawns a bonus target that starts fully risen. */
void fn_1_6EF0(M743GAME *game, s16 team, s16 slot)
{
    M743ITEM *item = fn_1_6B44(game, team, slot);

    item->timer = 15;
}

void fn_1_72A8(M743GAME *game, M743ITEM *item)
{
    MgPlayerColDisable(item->actor);
    (void)(item->state == 5);
    item->state = 8;
}

/* Bonus target was hit. */
void fn_1_72F4(M743GAME *game, M743ITEM *item)
{
    MgPlayerColDisable(item->actor);
    Hu3DModelAttrReset(item->mdl4, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(item->mdl4, HU3D_MOTATTR_LOOP);
    item->state = 7;
    item->timer = 6;
    fn_1_94C8(0x64D, item->mdl4, 1);
}

/* Creates the hit actor of a target. Normal targets use ids 8+n, bonus ones 0x2A+n. */
void fn_1_7364(M743GAME *game, M743ITEM *item)
{
    Vec pos;
    Vec rot;
    MGACTOR_PARAM param;

    param.height = 150.0f;
    param.radius = 50.0f;
    param.param = item->type == 0 ? item->id + 8 : item->id + 0x2A;
    param.type = 7;
    param.attr = 2;
    param.narrowHook = NULL;
    param.correctHookParam = 0;
    param.correctHook = 0;
    if (item->type == 0) {
        Hu3DModelPosGet(item->mdl, &pos);
        Hu3DModelRotGet(item->mdl, &rot);
        item->actor = MgActorCreate(&param, item->mdl);
    } else {
        Hu3DModelPosGet(item->mdl4, &pos);
        Hu3DModelRotGet(item->mdl4, &rot);
        item->actor = MgActorCreate(&param, item->mdl4);
    }
    MgActorPosSet(item->actor, &pos);
    MgActorRotYSet(item->actor, rot.y);
    item->actor->gravity = 0.0f;
}

s16 lbl_1_data_124[5][2] = { { 6, 2 }, { 5, 2 }, { 4, 2 }, { 3, 1 }, { 3, 3 } };

/* Shuffles the five round layouts. */
void fn_1_748C(M743GAME *game)
{
    s32 bag[5] = { 0, 1, 2, 3, 4 };
    s32 i;
    s32 j;
    s32 r;
    s32 k;

    for (i = 0; i < 4; i++) {
        r = frandmod(5 - i);
        k = bag[r];
        game->cfg[i][0] = lbl_1_data_124[k][0];
        game->cfg[i][1] = lbl_1_data_124[k][1];
        for (j = r; j < 4; j++) {
            bag[j] = bag[j + 1];
        }
    }
    k = bag[0];
    game->cfg[4][0] = lbl_1_data_124[k][0];
    game->cfg[4][1] = lbl_1_data_124[k][1];
}

#pragma dont_inline on
/* Draws a random pick out of a shrinking bag. */
s32 fn_1_778C(s32 *bag, s32 n)
{
    s32 r = frandmod(n);
    s32 v = bag[r];
    s32 j;

    for (j = r; j < n - 1; j++) {
        bag[j] = bag[j + 1];
    }
    return v;
}
#pragma dont_inline reset

/* Assigns what spawns in each of the 17 slots for a round (-1 bonus, 1 normal, 2.. waves of three). */
void fn_1_75BC(M743GAME *game, s32 round)
{
    s32 bag[17] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
    s32 left = 17;
    s32 i;
    s32 j;
    s32 slot;

    for (i = 0; i < 17; i++) {
        game->teams[0].slotFlag[i] = 0;
        game->teams[1].slotFlag[i] = 0;
    }
    game->teams[0].count = game->teams[1].count = 0;
    game->teams[0].bonusCount = game->teams[1].bonusCount = 0;
    for (i = 0; i < game->cfg[round][1]; i++) {
        slot = fn_1_778C(bag, left);
        game->teams[0].slotFlag[slot] = -1;
        game->teams[1].slotFlag[slot] = -1;
        left--;
    }
    for (i = 0; i < game->cfg[round][0]; i++) {
        slot = fn_1_778C(bag, left);
        game->teams[0].slotFlag[slot] = 1;
        game->teams[1].slotFlag[slot] = 1;
        left--;
    }
    for (i = 0; i < game->cfg[round][1]; i++) {
        for (j = 0; j < 3; j++) {
            slot = fn_1_778C(bag, left);
            game->teams[0].slotFlag[slot] = i + 2;
            game->teams[1].slotFlag[slot] = i + 2;
            left--;
        }
    }
}

/* Spawns all slots of a team whose flag equals type. */
void fn_1_7804(M743GAME *game, s16 team, s16 type)
{
    s32 j;

    for (j = 0; j < 17; j++) {
        if (game->teams[team].slotFlag[j] == type) {
            if (type < 0) {
                fn_1_6B44(game, team, j);
            } else {
                fn_1_6138(game, team, j);
                game->teams[team].count++;
            }
        }
    }
}

/* Round over: all live targets go down. */
void fn_1_78D0(M743GAME *game)
{
    s32 i;

    for (i = 0; i < 34; i++) {
        if (game->items[i].state == 2 || game->items[i].state == 1) {
            fn_1_6930(game, &game->items[i]);
        } else if (game->items[i].state == 6 || game->items[i].state == 5) {
            fn_1_72A8(game, &game->items[i]);
        }
    }
}

/* Per frame target state machine. */
void fn_1_7A70(M743GAME *game)
{
    s32 i;
    M743ITEM *item;
    Vec v;
    f32 s;

    for (i = 0; i < 34; i++) {
        item = &game->items[i];
        switch (item->state) {
            case 0:
                break;
            case 1:
                item->pos.y = -50.0f + 50.0f * fn_1_8B34(item->timer, 15);
                PSVECAdd(&game->teams[item->team].shake, &item->pos, &v);
                MgActorPosSetRaw(item->actor, &v);
                if (item->timer < 15) {
                    item->timer++;
                }
                if (Hu3DMotionEndCheck(item->mdl) == 1) {
                    item->state = 2;
                    if (MgSeqModeGet() == 5) {
                        Hu3DMotionShiftSet(item->mdl, item->motions[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    } else {
                        Hu3DMotionSet(item->mdl, item->motions[0]);
                    }
                    Hu3DModelAttrReset(item->mdl, M743_MOTATTR_4);
                }
                break;
            case 4:
                item->pos.y = -50.0f + 50.0f * fn_1_8B34(item->timer, 15);
                PSVECAdd(&game->teams[item->team].shake, &item->pos, &v);
                Hu3DModelPosSetV(item->mdl, &v);
                if (item->timer != 0) {
                    item->timer--;
                }
                if (item->motions[2] == Hu3DMotionIDGet(item->mdl) && Hu3DMotionEndCheck(item->mdl) == 1) {
                    item->state = 0;
                    item->team = -1;
                    Hu3DModelAttrSet(item->mdl, 1);
                }
                break;
            case 2:
                if (Hu3DMotionIDGet(item->mdl) == item->motions[0]) {
                    if (item->wait != 0) {
                        item->wait--;
                    } else if (MgSeqModeGet() == 5) {
                        if ((u32)frandmod(2) != 0) {
                            Hu3DMotionShiftSet(item->mdl, item->motions[3], 6.0f, 4.0f, HU3D_MOTATTR_LOOP);
                        } else {
                            Hu3DMotionSet(item->mdl, item->motions[4]);
                            Hu3DMotionTimeSet(item->mdl, 0.0f);
                            Hu3DModelAttrSet(item->mdl, HU3D_MOTATTR_LOOP);
                        }
                        Hu3DModelAttrReset(item->mdl, M743_MOTATTR_4);
                        item->wait = (u32)frandmod(60) + 30;
                    }
                } else if (item->wait == 0) {
                    Hu3DMotionShiftSet(item->mdl, item->motions[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    item->wait = (u32)frandmod(300) + 30;
                } else {
                    item->wait--;
                }
                if (game->teams[item->team].flags & 2) {
                    v = item->pos;
                    v.x += game->teams[item->team].shake.x;
                    v.z += game->teams[item->team].shake.z;
                    MgActorPosSetRaw(item->actor, &v);
                }
                break;
            case 3:
                item->pos.y = -50.0f + 50.0f * fn_1_8B34(item->timer, 30);
                PSVECAdd(&game->teams[item->team].shake, &item->pos, &v);
                Hu3DModelPosSetV(item->mdl, &v);
                if (item->timer != 0) {
                    item->timer--;
                }
                if (item->motions[5] == Hu3DMotionIDGet(item->mdl) && Hu3DMotionEndCheck(item->mdl) == 1) {
                    MgPlayerColDisable(item->actor);
                    item->state = 0;
                    item->team = -1;
                    Hu3DModelAttrSet(item->mdl, 1);
                }
                break;
            case 5:
                item->pos.y = -180.0f + 180.0f * fn_1_8C3C(item->timer, 15);
                PSVECAdd(&game->teams[item->team].shake, &item->pos, &v);
                MgActorPosSetRaw(item->actor, &v);
                s = 0.5f + 0.5f * fn_1_8B34(item->timer, 15);
                Hu3DModelScaleSet(item->mdl4, s, 1.0f, s);
                if (item->timer < 15) {
                    item->timer++;
                } else {
                    item->state = 6;
                }
                break;
            case 6:
                if (game->teams[item->team].flags & 2) {
                    v = item->pos;
                    v.x += game->teams[item->team].shake.x;
                    v.z += game->teams[item->team].shake.z;
                    MgActorPosSetRaw(item->actor, &v);
                }
                break;
            case 8:
                item->pos.y = -180.0f + 180.0f * fn_1_8B8C(item->timer, 15);
                PSVECAdd(&game->teams[item->team].shake, &item->pos, &v);
                Hu3DModelPosSetV(item->mdl4, &v);
                s = 0.5f + 0.5f * fn_1_8B34(item->timer, 15);
                Hu3DModelScaleSet(item->mdl4, s, 1.0f, s);
                if (item->timer != 0) {
                    item->timer--;
                } else {
                    item->state = 0;
                    Hu3DModelAttrSet(item->mdl4, 1);
                }
                break;
            case 7:
                if (game->teams[item->team].flags & 2) {
                    v = item->pos;
                    v.x += game->teams[item->team].shake.x;
                    v.z += game->teams[item->team].shake.z;
                    Hu3DModelPosSetV(item->mdl4, &v);
                }
                if (item->timer == 0) {
                    item->state = 0;
                    Hu3DModelAttrSet(item->mdl4, 1);
                    Hu3DModelTPLvlSet(item->mdl4, 1.0f);
                } else {
                    s = fn_1_8B34(item->timer, 6);
                    Hu3DModelTPLvlSet(item->mdl4, s);
                    item->timer--;
                }
                break;
        }
    }
}

/*
 * Natural cubic spline setup over n knots t[] with 3D points pts[]. Writes the second derivatives to coef[].
 * Not called by anything in this REL (leftover camera path tool).
 */
void fn_1_8210(f32 *t, Vec *pts, Vec *coef, s32 n)
{
    f32 *h = HuMemDirectMallocNum(HEAP_SYSTEM, n * sizeof(f32), HU_MEMNUM_OVL);
    Vec *b = HuMemDirectMallocNum(HEAP_SYSTEM, n * sizeof(Vec), HU_MEMNUM_OVL);
    f32 q[3];
    s32 i;

    coef[0].x = 0.0f;
    coef[0].y = 0.0f;
    coef[0].z = 0.0f;
    coef[n - 1].x = 0.0f;
    coef[n - 1].y = 0.0f;
    coef[n - 1].z = 0.0f;
    for (i = 0; i < n - 1; i++) {
        h[i] = t[i + 1] - t[i];
        b[i + 1].x = (pts[i + 1].x - pts[i].x) / h[i];
        b[i + 1].y = (pts[i + 1].y - pts[i].y) / h[i];
        b[i + 1].z = (pts[i + 1].z - pts[i].z) / h[i];
    }
    coef[1].x = (b[2].x - b[1].x) - h[0] * coef[0].x;
    coef[1].y = (b[2].y - b[1].y) - h[0] * coef[0].y;
    coef[1].z = (b[2].z - b[1].z) - h[0] * coef[0].z;
    b[1].x = 2.0f * (t[2] - t[0]);
    b[1].y = 2.0f * (t[2] - t[0]);
    b[1].z = 2.0f * (t[2] - t[0]);
    for (i = 1; i < n - 2; i++) {
        q[0] = h[i] / b[i].x;
        q[1] = h[i] / b[i].y;
        q[2] = h[i] / b[i].z;
        coef[i + 1].x = (b[i + 2].x - b[i + 1].x) - q[0] * coef[i].x;
        coef[i + 1].y = (b[i + 2].y - b[i + 1].y) - q[1] * coef[i].y;
        coef[i + 1].z = (b[i + 2].z - b[i + 1].z) - q[2] * coef[i].z;
        b[i + 1].x = 2.0f * (t[i + 2] - t[i]) - q[0] * h[i];
        b[i + 1].y = 2.0f * (t[i + 2] - t[i]) - q[1] * h[i];
        b[i + 1].z = 2.0f * (t[i + 2] - t[i]) - q[2] * h[i];
    }
    coef[n - 2].x -= h[n - 2] * coef[n - 1].x;
    coef[n - 2].y -= h[n - 2] * coef[n - 1].y;
    coef[n - 2].z -= h[n - 2] * coef[n - 1].z;
    for (i = n - 2; i > 0; i--) {
        coef[i].x = (coef[i].x - h[i] * coef[i + 1].x) / b[i].x;
        coef[i].y = (coef[i].y - h[i] * coef[i + 1].y) / b[i].y;
        coef[i].z = (coef[i].z - h[i] * coef[i + 1].z) / b[i].z;
    }
    HuMemDirectFree(b);
    HuMemDirectFree(h);
}

/* Evaluates the spline of fn_1_8210 at x. */
Vec fn_1_883C(f32 x, f32 *t, Vec *pts, Vec *coef, s32 n)
{
    s32 lo = 0;
    s32 hi = n - 1;
    s32 mid;
    f32 h;
    f32 dx;
    Vec out;

    while (lo < hi) {
        mid = (lo + hi) / 2;
        if (t[mid] < x) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    if (lo > 0) {
        lo--;
    }
    h = t[lo + 1] - t[lo];
    dx = x - t[lo];
    out.x = pts[lo].x
        + dx
            * (dx * (3.0f * coef[lo].x + dx * (coef[lo + 1].x - coef[lo].x) / h)
                + ((pts[lo + 1].x - pts[lo].x) / h - h * (2.0f * coef[lo].x + coef[lo + 1].x)));
    out.y = pts[lo].y
        + dx
            * (dx * (3.0f * coef[lo].y + dx * (coef[lo + 1].y - coef[lo].y) / h)
                + ((pts[lo + 1].y - pts[lo].y) / h - h * (2.0f * coef[lo].y + coef[lo + 1].y)));
    out.z = pts[lo].z
        + dx
            * (dx * (3.0f * coef[lo].z + dx * (coef[lo + 1].z - coef[lo].z) / h)
                + ((pts[lo + 1].z - pts[lo].z) / h - h * (2.0f * coef[lo].z + coef[lo + 1].z)));
    return out;
}

/* a / b as a float. */
f32 fn_1_8B34(s32 a, s32 b)
{
    return (f32)a / (f32)b;
}

/* 1 - cos(quarter turn * a/b). */
f32 fn_1_8B8C(s32 a, s32 b)
{
    return 1.0 - cos(M_PI * (0.5f * a) / b);
}

/* sin(quarter turn * a/b). */
f32 fn_1_8C3C(s32 a, s32 b)
{
    return sin(M_PI * (0.5f * a) / b);
}

/* Smooth step: 1 - (1 + cos(pi * a/b)) / 2. */
f32 fn_1_8CDC(s32 a, s32 b)
{
    return 1.0 - 0.5 * (1.0 + cos(M_PI * a / b));
}

/* Lerp between two points. */
Vec fn_1_8D9C(f32 t, Vec *a, Vec *b)
{
    Vec out;

    out.x = a->x + t * (b->x - a->x);
    out.y = a->y + t * (b->y - a->y);
    out.z = a->z + t * (b->z - a->z);
    return out;
}

/* Debug camera driven by pad 4 (prints its values on screen). Not called. */
void fn_1_8E14(M743GAME *game)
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
    omCameraViewSetMulti(1, &game->cam);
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
s32 fn_1_9338(s32 se, s16 model, s16 cam)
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
s32 fn_1_94C8(s32 se, s16 model, s16 cam)
{
    s32 panMin = 0x30;
    s32 pan;
    s32 vol;
    s32 panMax = 0x50;
    f32 scale = 576.0f / (panMax - panMin);
    Vec pos = *(Vec *)((u8 *)Hu3DData + model * sizeof(HU3DMODEL) + 0xCC);
    Vec scr;
    s32 h;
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
    {
        s32 volMin = 0x68;
        s32 volMax = 0x7F;
        f32 depth;

        scale = 1200.0f / (volMax - volMin);
        depth = 400.0f + pos.z;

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

/* Pans and fades the character voices by on-screen position. */
void fn_1_9710(M743GAME *game)
{
    s32 i;
    s32 panMin = 0x30;
    s32 volMin;
    s32 pan;
    s32 vol;
    f32 panScale;
    f32 volScale;
    f32 sx;
    f32 depth;
    Vec pos;
    Vec scr;

    {
        s32 panMax = 0x50;
        panScale = 576.0f / (panMax - panMin);
    }
    volMin = 0x68;
    {
        s32 volMax = 0x7F;
        volScale = 1200.0f / (volMax - volMin);
    }

    for (i = 0; i < 4; i++) {
        pos = *(Vec *)((u8 *)Hu3DData + game->chars[i].model * sizeof(HU3DMODEL) + 0xCC);
        Hu3D3Dto2D(&pos, 1, &scr);
        scr.x = scr.x < 0.0f ? 0.0f : scr.x;
        scr.x = scr.x > 576.0f ? 576.0f : scr.x;
        scr.y = scr.y < 0.0f ? 0.0f : scr.y;
        scr.y = scr.y > 480.0f ? 480.0f : scr.y;
        sx = scr.x;
        pan = panMin + (s32)(sx / panScale);
        CharModelVoicePanSet(game->chars[i].charNo, pan);
        depth = 400.0f + pos.z;
        if (depth < 0.0f) {
            depth = 0.0f;
        } else if (depth > 1200.0f) {
            depth = 1200.0f;
        }
        vol = volMin + (s32)(depth / volScale);
        CharModelVoiceVolSet(game->chars[i].charNo, vol);
    }
}

/* COM brain reset (full). */
void fn_1_9A0C(M743GAME *game, M743COM *com)
{
    com->state = 0;
    com->unk24 = 0;
    com->hasTarget = 0;
    com->count = 0;
    com->target = -1;
    com->btn = 0;
    com->stkX = com->stkY = 0;
}

/* COM brain reset between rounds. */
void fn_1_9A4C(M743GAME *game, M743COM *com)
{
    com->state = 0;
    com->count = 0;
    com->target = -1;
    com->btn = 0;
    com->stkX = com->stkY = 0;
}

/*
 * COM brain states: 0 pick delay, 1 pick target, 2 walk the reticle, 3 settle, 4 fired (wait for the ball),
 * 5 recovery delay.
 */
void fn_1_9A7C(M743GAME *game, M743COM *com)
{
    s32 waitTbl[4] = { 25, 25, 20, 10 };
    s32 probTbl[4] = { 50, 20, 20, 10 };
    s32 r;
    M743SHOT *shot;

    fn_1_9DA8(com, 0);
    fn_1_9DB0(com, 0, 0);
    switch (com->state) {
        case 0:
            com->wait = frandmod(waitTbl[com->dif]);
            com->state = 1;
        case 1:
            if (com->wait != 0) {
                com->wait--;
                break;
            }
            fn_1_9E88(game, com);
            if (fn_1_A008(game, com) == 1) {
                r = frandmod(100);
                if (probTbl[com->dif] > r) {
                    fn_1_A2C4(game, com);
                }
                com->state = 2;
            }
            break;
        case 2:
            if (com->target != -1 && fn_1_9FC4(game, com, com->target) != 2) {
                com->state = 0;
                break;
            }
            if (fn_1_A444(game, com) == 1 && com->dif >= 2) {
                com->state = 0;
                break;
            }
            if (fn_1_A4B4(game, com) < 35.0f) {
                com->state = 3;
                com->wait = frandmod(waitTbl[com->dif]);
            } else {
                fn_1_9DBC(com, com->ang);
            }
            break;
        case 3:
            if (com->wait != 0) {
                com->wait--;
                break;
            }
            r = frandmod(100);
            if (r < probTbl[com->dif]) {
                com->state = 1;
            } else {
                fn_1_9DA8(com, 0x100);
                com->state = 4;
            }
            break;
        case 4:
            shot = fn_1_A5DC(game, com);
            if (shot == NULL) {
                com->state = 3;
                break;
            }
            if (shot->state == 1) {
                break;
            }
            if (shot->sub != 0) {
                com->timer = frandmod(3) * 15 + com->cannon->cooldown;
                com->state = 5;
            } else {
                com->state = 0;
            }
            break;
        case 5:
            if (com->timer != 0) {
                com->timer--;
            } else {
                com->state = 3;
            }
            break;
    }
}

void fn_1_9DA8(M743COM *com, s32 btn)
{
    com->btn = btn;
}

void fn_1_9DB0(M743COM *com, s32 x, s32 y)
{
    com->stkX = x;
    com->stkY = y;
}

/* Stick output for a heading in degrees. */
void fn_1_9DBC(M743COM *com, f32 ang)
{
    s32 x;
    s32 y;

    y = -56.0 * cos(M_PI * ang / 180.0);
    x = 56.0 * sin(M_PI * ang / 180.0);

    com->stkX = x;
    com->stkY = y;
}

/* Lists every target on the COM's own side with its distance to the reticle. */
void fn_1_9E88(M743GAME *game, M743COM *com)
{
    s32 i;
    M743ITEM *item;
    Vec d;
    f32 dist;

    com->count = 0;
    com->target = -1;
    for (i = 0; i < 34; i++) {
        item = &game->items[i];
        if (item->state != 0 && item->state != 3 && item->state != 4 && item->type != 1
            && item->team == com->chr->team) {
            PSVECSubtract(&item->pos, &com->cannon->aimPos, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            com->dist[com->count] = dist;
            com->itemId[com->count] = item->id;
            com->skip[com->count] = 0;
            com->count++;
        }
    }
}

/* State of the item the COM is aiming at, 0 if none. */
s32 fn_1_9FC4(M743GAME *game, M743COM *com, s32 idx)
{
    s32 res = 0;

    if (com->target != -1) {
        res = game->items[com->itemId[com->target]].state;
    }
    return res;
}

/* Picks the nearest target (leaving to the partner those it is closer to on higher difficulties). */
s32 fn_1_A008(M743GAME *game, M743COM *com)
{
    M743TEAM *team = &game->teams[com->chr->team];
    f32 spill;
    s32 best;
    s32 best2;
    s32 i;
    f32 bestDist;
    f32 dist;
    Vec p;
    Vec d;

    com->hasTarget = 0;
    com->target = -1;
retry:
    best = -1;
    for (i = 0; i < com->count; i++) {
        if (best == -1 || bestDist > com->dist[i]) {
            if (com->skip[i] == 0 || com->dif < 2) {
                bestDist = com->dist[i];
                best = i;
            }
        }
    }
    if (best != -1) {
        p = game->items[com->itemId[best]].pos;
        PSVECSubtract(&p, &com->partner->cannon->aimPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (bestDist > dist && com->dif >= 2) {
            com->skip[best] = 1;
            goto retry;
        }
        com->hasTarget = 1;
        com->targetPos = game->items[com->itemId[best]].pos;
        com->target = best;
    } else if (com->count > 1) {
        best2 = -1;
        for (i = 0; i < com->count; i++) {
            if (best2 == -1 || (f32)best2 < com->dist[i]) {
                if (com->partner->target == -1
                    || com->partner->itemId[com->partner->target] != com->itemId[i]) {
                    spill = com->dist[i];
                    best2 = i;
                }
            }
        }
        if (best2 != -1) {
            com->hasTarget = 1;
            com->targetPos = game->items[com->itemId[best2]].pos;
            com->target = best2;
        }
    }
    return com->hasTarget;
}

/* Wanders the target point a bit so COM aim is not perfect. */
void fn_1_A2C4(M743GAME *game, M743COM *com)
{
    f32 ang;
    f32 radius;
    Vec p;

    com->target = -1;
    ang = (f32)((u32)frandmod(360) - 180);
    radius = (f32)((u32)frandmod(300) + 35);
    p = com->targetPos;
    p.x = p.x + radius * sin(M_PI * ang / 180.0);
    p.z = p.z - radius * cos(M_PI * ang / 180.0);
    com->targetPos = fn_1_3C5C(com->chr->team, p);
}

/* 1 when COM and partner aim at the same item. */
s32 fn_1_A444(M743GAME *game, M743COM *com)
{
    s32 res = 0;

    if (com->partner->target != -1 && com->target != -1
        && com->itemId[com->target] == com->partner->itemId[com->partner->target]) {
        res = 1;
    }
    return res;
}

/* Heading and distance from the reticle to the wanted point. */
f32 fn_1_A4B4(M743GAME *game, M743COM *com)
{
    f32 ang = 0.0f;
    f32 dist;
    Vec d;

    PSVECSubtract(&com->targetPos, &com->cannon->aimPos, &d);
    d.y = 0.0f;
    dist = PSVECMag(&d);
    if (dist > 1.0f) {
        ang = 180.0 * (atan2(d.x, d.z) / M_PI);
        while (ang >= 180.0f) {
            ang -= 360.0f;
        }
        while (ang < -180.0f) {
            ang += 360.0f;
        }
    }
    com->ang = ang;
    com->dist2 = dist;
    return dist;
}

/* The COM's cannonball that is currently out, or NULL. */
M743SHOT *fn_1_A5DC(M743GAME *game, M743COM *com)
{
    M743SHOT *res = NULL;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (com->cannon->shots[i].state != 0) {
            res = &com->cannon->shots[i];
            break;
        }
    }
    return res;
}
