#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/wipe.h"
#include "game/hu3d.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/gamemes.h"
#include "game/sprite.h"

/*
 * m744: 2v2 cooperative minigame. Players are paired into two teams; each team runs a lane of
 * five "slots" (fn_1_B078 entries) and its score is shown on a coin counter. Both members of a
 * team get the team score as their minigame coins; MgSeqWinSet is never called.
 * Work structs are guesses from field use.
 */

extern void *memset(void *dst, int val, u32 n);
extern char *strcpy(char *dst, const char *src);

#define M744_ATTR_A 0x40000002
#define M744_ATTR_B 0x40000080

typedef struct M744Player_s M744PLAYER;
typedef struct M744Team_s M744TEAM;

typedef void (*M744BODYFUNC)(void *owner);
typedef s32 (*M744BODYCHK)(void *owner);
typedef struct M744Body_s M744BODY;
typedef void (*M744BODYHIT)(M744BODY *self, M744BODY *other, f32 overlap);

/* Circle collision body kept in the global body list (lbl_1_bss_678); size 0x50. */
struct M744Body_s {
    /* 0x00 */ Vec *pos;
    /* 0x04 */ Vec last;
    /* 0x10 */ Vec vel;
    /* 0x1C */ u8 unk1C[0x28 - 0x1C];
    /* 0x28 */ f32 radius;
    /* 0x2C */ u32 flags; /* bit 0: disabled */
    /* 0x30 */ u32 kind;
    /* 0x34 */ void *owner;
    /* 0x38 */ M744BODYFUNC update;
    /* 0x3C */ M744BODYCHK check; /* nonzero removes the body */
    /* 0x40 */ M744BODYHIT hit;
    /* 0x44 */ M744BODY *prev;
    /* 0x48 */ M744BODY *next;
    /* 0x4C */ s32 group; /* bodies of the same group do not collide; -1 = none */
};

/* Particle emitter (0x20). */
typedef struct M744Emitter_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ s16 on;
    /* 0x04 */ f32 f4[6];
    /* 0x1C */ s16 rnd;
    /* 0x1E */ s16 unk1E;
} M744EMITTER;

/* Per-player object data (0x10C). */
struct M744Player_s {
    /* 0x00 */ s16 no;
    /* 0x02 */ s16 charNo;
    /* 0x04 */ s16 grp;
    /* 0x06 */ s16 padNo;
    /* 0x08 */ s16 iscom;
    /* 0x0A */ s16 dif;
    /* 0x0C */ s16 active;
    /* 0x0E */ u8 unkE[0x10 - 0x0E];
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec rot;
    /* 0x28 */ f32 stickX;
    /* 0x2C */ u8 unk2C[4];
    /* 0x30 */ f32 stickZ;
    /* 0x34 */ s16 model;
    /* 0x36 */ s16 motions[6];
    /* 0x42 */ s16 state;
    /* 0x44 */ M744EMITTER emitter;
    /* 0x64 */ s16 aiTimer;
    /* 0x66 */ s16 aiMode;
    /* 0x68 */ s16 aiWait;
    /* 0x6A */ u8 unk6A[2];
    /* 0x6C */ f32 aimX;
    /* 0x70 */ u8 unk70[4];
    /* 0x74 */ f32 aimZ;
    /* 0x78 */ Vec aiPos;
    /* 0x84 */ M744BODY *aiTarget;
    /* 0x88 */ char hookA[0x40];
    /* 0xC8 */ char hookB[0x40];
    /* 0x108 */ s16 moving;
    /* 0x10A */ u8 pad10A[2];
};


/* Pooled node list (0x10 header, 0x18 per node). */
typedef struct M744PoolNode_s M744POOLNODE;
typedef struct M744Pool_s {
    /* 0x00 */ M744POOLNODE *base;
    /* 0x04 */ M744POOLNODE *freeHead;
    /* 0x08 */ M744POOLNODE *activeHead;
    /* 0x0C */ s32 count;
} M744POOL;

struct M744PoolNode_s {
    /* 0x00 */ M744POOL *pool;
    /* 0x04 */ M744POOLNODE *prev;
    /* 0x08 */ M744POOLNODE *next;
    /* 0x0C */ s32 id;
    /* 0x10 */ void *data;
    /* 0x14 */ s32 (*func)(void *data); /* nonzero frees the node */
};

/* Falling coin (0x9C); pool 0x460 holds 1-coins, pool 0x470 holds 5-coins. */
typedef struct M744Item_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 mdlShadow;
    /* 0x04 */ Vec pos;
    /* 0x10 */ Vec rot;
    /* 0x1C */ M744BODY body;
    /* 0x6C */ s16 timer;
    /* 0x6E */ s16 state; /* 0 falling, 1 landed, 2 sinking, 3 caught */
    /* 0x70 */ f32 motMax;
    /* 0x74 */ f32 overlap;
    /* 0x78 */ s32 team;
    /* 0x7C */ s32 done;
    /* 0x80 */ s16 value;
    /* 0x82 */ u8 pad82[2];
    /* 0x84 */ Vec start;
    /* 0x90 */ Vec end;
} M744ITEM;

/* Dust puff burst kept in pool 0x480 (0x18). */
typedef struct M744Dust_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s16 model;
    /* 0x0E */ s16 emit;
    /* 0x10 */ s16 timer;
    /* 0x12 */ s16 active;
    /* 0x14 */ s32 big;
} M744DUST;

/* Score pop effect in pool 0x654 (0x08). */
typedef struct M744Pop_s {
    /* 0x00 */ M744TEAM *team;
    /* 0x04 */ s16 mdl;
    /* 0x06 */ u8 pad6[2];
} M744POP;

/* Ring effect in pool 0x5B4 (0x0C). */
typedef struct M744Ring_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 timer;
    /* 0x04 */ s16 total;
    /* 0x06 */ u8 pad6[2];
    /* 0x08 */ f32 motMax;
} M744RING;

/* Glow particle controller (0x0C). */
typedef struct M744Glow_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ s16 on;
    /* 0x04 */ s16 timer;
    /* 0x06 */ u8 pad6[2];
    /* 0x08 */ f32 size;
} M744GLOW;

/* Rising emitter state (0x2C). */
typedef struct M744Ent_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ s16 on;
    /* 0x04 */ s16 rate;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ f32 f8[6];
    /* 0x20 */ s32 counter;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ f32 unk28;
} M744ENT;

/* Score box and digit sprites of a team (0x0C). */
typedef struct M744Score_s {
    /* 0x00 */ s16 box;
    /* 0x02 */ s16 grp;
    /* 0x04 */ M744TEAM *team;
    /* 0x08 */ s16 shown;
    /* 0x0A */ u8 padA[2];
} M744SCORE;

/* Team data (0x200). */
struct M744Team_s {
    /* 0x000 */ s16 no;
    /* 0x002 */ u8 unk2[2];
    /* 0x004 */ M744PLAYER *members[2];
    /* 0x00C */ s16 mdlC;
    /* 0x00E */ s16 mdlE;
    /* 0x010 */ s16 mdlCoin;
    /* 0x012 */ u8 unk12[0x14 - 0x12];
    /* 0x014 */ Vec pos;
    /* 0x020 */ Vec rot;
    /* 0x02C */ s16 score;
    /* 0x02E */ u8 unk2E[2];
    /* 0x030 */ M744BODY slots[5];
    /* 0x1C0 */ s16 unk1C0;
    /* 0x1C2 */ u8 unk1C2[2];
    /* 0x1C4 */ Vec slotPos[5];
    /* 0x200 */ u8 end[0];
};

/* Task queue node (0x14). */
typedef struct M744Task_s M744TASK;
struct M744Task_s {
    /* 0x00 */ M744TASK *prev;
    /* 0x04 */ M744TASK *next;
    /* 0x08 */ s32 (*func)(void *arg);
    /* 0x0C */ void *arg;
    /* 0x10 */ s32 id;
};

/* Camera slot (0x48). */
typedef struct M744Cam_s {
    /* 0x00 */ u32 flags; /* 1 angles changed, 2 needs push, 4 in use, 8 callback running, 0x10 loop */
    /* 0x04 */ s32 camBit;
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec target;
    /* 0x20 */ Vec up;
    /* 0x2C */ f32 dist;
    /* 0x30 */ f32 rotX;
    /* 0x34 */ f32 rotY;
    /* 0x38 */ s32 elapsed;
    /* 0x3C */ s32 total;
    /* 0x40 */ void (*func)(s32 cam, s32 elapsed, s32 total, s32 arg);
    /* 0x44 */ s32 arg;
} M744CAM;

typedef struct M744Game_s {
    /* 0x000 */ s16 mdl[18]; /* [10] 0x14, [12] 0x18, [13] 0x1A */
    /* 0x024 */ s16 mot[1];
    /* 0x026 */ u8 unk26[2];
    /* 0x028 */ ANIMDATA *anim[6];
    /* 0x040 */ s16 step[8];
    /* 0x050 */ M744PLAYER *players[4];
    /* 0x060 */ M744TEAM teams[2];
    /* 0x460 */ M744POOL pool460;
    /* 0x470 */ M744POOL pool470;
    /* 0x480 */ M744POOL pool480;
    /* 0x490 */ s32 timer;
    /* 0x494 */ s16 orderPos;
    /* 0x496 */ s16 order[4];
    /* 0x49E */ u8 sched[36];
    /* 0x4C2 */ s16 unk4C2;
    /* 0x4C4 */ M744EMITTER emitters[6];
    /* 0x584 */ M744SCORE scores[2];
    /* 0x59C */ s32 showScores;
    /* 0x5A0 */ s32 count;
    /* 0x5A4 */ s32 count2;
    /* 0x5A8 */ f32 motStart;
    /* 0x5AC */ s32 teamTask[2];
    /* 0x5B4 */ M744POOL pool5B4;
    /* 0x5C4 */ M744GLOW glow;
    /* 0x5D0 */ M744ENT ents[3];
    /* 0x654 */ M744POOL pool654;
} M744GAME;

void fn_1_1C0(s16 mode, s16 frame);
void fn_1_368(s16 mode, s16 frame);
void fn_1_680(s16 mode, s16 frame);
void fn_1_71C(s16 mode, s16 frame);
void fn_1_87C(s16 mode, s16 frame);
void fn_1_938(s16 mode, s16 frame);
void fn_1_F98(s16 mode, s16 frame);
void fn_1_1148(s16 mode, s16 frame);
void fn_1_114C(s16 mode, s16 frame);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 30, 0, fn_1_1C0, fn_1_368, fn_1_680, fn_1_71C, fn_1_87C, fn_1_938, fn_1_F98, fn_1_1148, fn_1_114C };
s32 lbl_1_data_28[18] = { 0x7A0000, 0x7A0001, 0x7A0002, 0x7A0003, 0x7A0004, 0x7A0005, 0x7A0006, 0x7A0007, 0x7A000F,
    0x7A0008, 0x7A0009, 0x7A0010, 0x7A0011, 0x7A0012, 0x7A000A, 0x7A000B, 0x7A000C, 0x7A0014 };
s32 lbl_1_data_70 = 0x7A0013;
s32 lbl_1_data_74[6] = { 0x7A0015, 0x7A0017, 0x7A0016, 0x7A0018, 0x7A0019, 0x7A001A };
Vec lbl_1_data_8C[2] = { { 1.6e-05f, 204.57527f, 302.95502f }, { 1.6e-05f, 204.57527f, 302.95502f } };
Vec lbl_1_data_A4[2] = { { -2e-06f, 251.0927f, -78.850494f }, { -2e-06f, 361.0927f, -78.850494f } };

/* Bss, declared in reverse so it is emitted in address order. */
M744TASK *lbl_1_bss_7BC;
M744TASK *lbl_1_bss_7B8;
M744TASK *lbl_1_bss_7B4;
M744TASK *lbl_1_bss_7B0;
M744POOLNODE *lbl_1_bss_7A8;
M744CAM lbl_1_bss_684[4];
OMOBJ *lbl_1_bss_680;
M744BODY *lbl_1_bss_678;
M744BODY *lbl_1_bss_674;
s32 lbl_1_bss_670;
OMOBJMAN *lbl_1_bss_668;
M744GAME lbl_1_bss_4;
s32 lbl_1_bss_0;

void fn_1_14B0(void);
void fn_1_1840(void);
void fn_1_1994(void);
void fn_1_18B8(void);
void fn_1_1E80(void);
void fn_1_2A0C(void);
void fn_1_3A84(void);
void fn_1_50E4(void);
void fn_1_6050(void);
void fn_1_7FB8(void);
void fn_1_11A4(void);
void fn_1_1260(void);
void fn_1_1348(void);
void fn_1_13FC(void);
void fn_1_1484(void);
void fn_1_AC58(void);
void fn_1_31F8(s32 show);
void fn_1_363C(void);
s32 fn_1_3058(void *arg);
s32 fn_1_5344(void *arg);
s32 fn_1_5D40(void *arg);
s32 fn_1_81A4(void *arg);
s32 fn_1_8238(void *arg);
s32 fn_1_8C0C(void *arg);
void fn_1_8A30(M744TEAM *team, s32 idx);
void fn_1_6224(void);
void fn_1_B078(M744BODY *slot);
void fn_1_B16C(OMOBJMAN *objman, s32 prio);
s32 fn_1_B1F4(s32 idx, Vec *pos, Vec *target);
void fn_1_B36C(s32 idx, Vec *pos);
void fn_1_B488(s32 idx, Vec *target);
void fn_1_BF70(s32 idx, f32 fov, f32 near, f32 far, f32 aspect);
void fn_1_BFFC(s32 idx, s32 total, void (*func)(s32, s32, s32, s32), s32 arg);
void fn_1_33F8(s32 cam, s32 time, s32 total, s32 arg);
s32 fn_1_C040(s32 idx);
void fn_1_C4E4(s32 count);
s32 fn_1_C5E0(s32 (*func)(void *), void *arg);
void fn_1_C1F4(M744POOLNODE *node);
void fn_1_C6E4(M744TASK *node);
void fn_1_BB38(OMOBJ *obj);
void fn_1_BAF8(s32 idx, u32 mask);
void fn_1_BB18(s32 idx, u32 mask);
void fn_1_B72C(s32 idx);
void fn_1_B578(Vec *out, s32 idx);
void fn_1_CAA0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_D04C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_D6F0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_BA08(s32 idx);
void fn_1_C69C(s32 id);
void fn_1_C774(void);
void fn_1_C870(void);
void fn_1_C2FC(M744POOL *pool);
void fn_1_C064(M744POOL *pool, s32 count, s32 size);
s32 fn_1_C148(M744POOL *pool);
void *fn_1_C25C(M744POOL *pool, s32 id);
void fn_1_C434(M744POOL *pool, s32 id, s32 (*func)(void *));
void fn_1_20FC(void *arg);
void fn_1_2DCC(void *arg);
s32 fn_1_23D0(void *arg);
void fn_1_2440(M744BODY *self, M744BODY *other, f32 overlap);
s32 fn_1_2674(void *arg);
void fn_1_C364(M744POOL *pool);
s16 fn_1_C89C(M744EMITTER *em, ANIMDATA *anim);
void fn_1_CE70(M744EMITTER *em, s16 on);
s16 fn_1_CE78(M744EMITTER *em, ANIMDATA *anim);
void fn_1_AFB8(M744BODY *body, void *owner, M744BODYFUNC update, M744BODYCHK check, M744BODYHIT hit, Vec *pos);
void fn_1_B0C0(M744BODY *body, f32 radius, s32 kind);
void fn_1_B164(M744BODY *body, s32 group);
s32 fn_1_BFD4(s32 idx);
void fn_1_5578(void);
void fn_1_5BFC(void);
Vec fn_1_5DC0(void);
void fn_1_41E4(Vec *pos);
void fn_1_42C4(Vec *pos);
void fn_1_80F4(M744TEAM *team);
s32 fn_1_51C8(void *arg);
void fn_1_571C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
s16 fn_1_D4D0(M744ENT *ent, ANIMDATA *anim);
f32 fn_1_A89C(s32 a, s32 b);
void fn_1_2934(void);
f32 fn_1_AA44(s32 a, s32 b);
void fn_1_53BC(Vec *pos);
s32 fn_1_3984(void *arg);
void fn_1_3B0C(M744DUST *dust, ANIMDATA *anim);
void fn_1_3CD8(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
s32 fn_1_43A4(void *arg);
f32 fn_1_A8F4(s32 a, s32 b);
void fn_1_AC7C(void);
void fn_1_30B0(void);
f32 fn_1_A9A4(s32 a, s32 b);
Vec fn_1_A824(f32 t, Vec *a, Vec *b);
void fn_1_43CC(M744PLAYER *self);
void fn_1_857C(OMOBJ *obj);
void fn_1_8714(M744PLAYER *player);
void fn_1_8A08(M744PLAYER *player);
void fn_1_9978(M744PLAYER *player);
void fn_1_918C(void *arg);
s32 fn_1_9448(void *arg);
void fn_1_963C(M744BODY *self, M744BODY *other, f32 overlap);
void fn_1_D250(M744EMITTER *em, Vec *pos, Vec *vel);
void fn_1_525C(Vec *pos, f32 rotY, s16 charNo);
M744BODY *fn_1_B110(void);
M744BODY *fn_1_B138(void);
s32 fn_1_B0CC(M744BODY *body);
s32 fn_1_8080(void *arg);
void fn_1_8378(OMOBJ *obj);

void ObjectSetup(void)
{
    M744GAME *game = &lbl_1_bss_4;
    OMOBJ *obj;
    s32 i;

    fn_1_13FC();
    lbl_1_bss_668 = omInitObjMan(10, 0x2002);
    omGameSysInit(lbl_1_bss_668);
    for (i = 0; i < 4; i++) {
        obj = omAddObjEx(lbl_1_bss_668, 0x100, 0, 0, 0, fn_1_8378);
        obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M744PLAYER), HU_MEMNUM_OVL);
        obj->work[0] = i;
        game->players[i] = obj->data;
    }
    Hu3DBGColorSet(0, 0, 0);
    Hu3DNoSyncSet(1);
    fn_1_B16C(lbl_1_bss_668, 0x7E00);
    fn_1_11A4();
    fn_1_1260();
    fn_1_1348();
    fn_1_AC58();
    fn_1_C4E4(100);
    MgSeqCreate(&lbl_1_data_0);
}

void fn_1_1C0(s16 mode, s16 frame)
{
    M744GAME *game = &lbl_1_bss_4;
    s32 grp;
    s32 i;

    fn_1_14B0();
    fn_1_1840();
    fn_1_1E80();
    fn_1_2A0C();
    fn_1_3A84();
    fn_1_50E4();
    fn_1_7FB8();
    fn_1_C5E0(fn_1_3058, game);
    fn_1_18B8();
    game->teams[0].members[0] = NULL;
    game->teams[0].members[1] = NULL;
    game->teams[1].members[0] = NULL;
    game->teams[1].members[1] = NULL;
    for (i = 0; i < 4; i++) {
        grp = game->players[i]->grp;
        if (game->teams[grp].members[0] == NULL) {
            game->teams[grp].members[0] = game->players[i];
            continue;
        }
        game->teams[grp].members[1] = game->players[i];
        Hu3DModelRotSet(game->players[i]->model, 0.0f, 180.0f, 0.0f);
    }
    fn_1_8A30(&game->teams[0], 0);
    fn_1_8A30(&game->teams[1], 1);
    fn_1_1994();
    game->teamTask[0] = fn_1_C5E0(fn_1_8C0C, &game->teams[0]);
    game->teamTask[1] = fn_1_C5E0(fn_1_8C0C, &game->teams[1]);
    HuPrcChildCreate(fn_1_1484, 0x2001, 0x8000, 0, lbl_1_bss_668);
    fn_1_6050();
    MgSeqModeNext();
}

void fn_1_368(s16 mode, s16 frame)
{
    M744GAME *game = &lbl_1_bss_4;

    switch (game->step[0]) {
        case 0:
            MgSeqModeChangeOff();
            game->timer = 0;
            game->count = 0;
            game->count2 = 0;
            game->step[0]++;
            break;
        case 1:
            if (WipeCheckEnd() == 0) {
                game->step[0]++;
            }
            break;
        case 2:
            Hu3DModelAttrReset(game->mdl[12], M744_ATTR_A);
            Hu3DModelAttrReset(game->mdl[13], M744_ATTR_B);
            fn_1_C5E0(fn_1_5344, game);
            fn_1_C5E0(fn_1_81A4, game);
            Hu3DModelAttrReset(game->mdl[10], M744_ATTR_A);
            HuAudFXPlay(0x654);
            game->step[0]++;
        case 3:
            if (Hu3DMotionTimeGet(game->mdl[12]) >= 66.0f) {
                HuAudFXPlay(0x655);
                game->glow.on = 1;
                Hu3DModelAttrReset(game->glow.model, 1);
                omVibrate(0, 60, 7, 3);
                omVibrate(1, 60, 7, 3);
                omVibrate(2, 60, 7, 3);
                omVibrate(3, 60, 7, 3);
                game->step[0]++;
            }
            break;
        case 4:
            game->timer++;
            if (game->timer <= 15) {
                Vec v = fn_1_A824(fn_1_A9A4(game->timer, 15), &lbl_1_data_A4[0], &lbl_1_data_A4[1]);
                Vec *pv = &v;
                fn_1_B488(0, pv);
            }
            if (game->timer < 30) {
                fn_1_363C();
            } else {
                game->count++;
                if (game->count > game->timer / 10) {
                    fn_1_363C();
                    game->count = 0;
                }
            }
            if (game->timer >= 60) {
                game->timer = 0;
                game->step[0]++;
            }
            break;
        case 5:
            game->timer++;
            if (game->timer >= 30) {
                game->glow.on = 0;
                fn_1_BFFC(0, 120, fn_1_33F8, 0);
                game->count = 0;
                game->step[0]++;
            }
            break;
        case 6:
            if (fn_1_C040(0) != 0) {
                game->timer = 0;
                game->step[0]++;
            }
            break;
        case 7:
            game->timer++;
            if (game->timer >= 30) {
                MgSeqModeNext();
            }
            break;
    }
}

void fn_1_680(s16 mode, s16 frame)
{
    M744GAME *game = &lbl_1_bss_4;

    switch (game->step[1]) {
        case 0:
            game->timer = 0;
            fn_1_31F8(1);
            game->step[1]++;
        case 1:
            game->timer++;
            if (game->timer >= 15) {
                lbl_1_bss_0 = HuAudBGMPlay(0x35);
                game->step[1]++;
            }
            break;
    }
}

void fn_1_71C(s16 mode, s16 frame)
{
    M744GAME *game = &lbl_1_bss_4;
    s32 tbl[3] = { 300, 900, 1500 };

    switch (game->step[2]) {
        case 0:
            game->timer = 0;
            game->unk4C2 = 0;
            game->teams[0].members[0]->active = 1;
            game->teams[0].members[1]->active = 1;
            game->teams[1].members[0]->active = 1;
            game->teams[1].members[1]->active = 1;
            game->count = 0;
            game->step[2]++;
        case 1:
            game->timer++;
            fn_1_6224();
            if (game->count < 3 && game->timer >= (s32)(f64)tbl[game->count]) {
                fn_1_C5E0(fn_1_5D40, &game->ents[game->count]);
                game->ents[game->count].on = 1;
                game->count++;
            }
            break;
    }
}

void fn_1_87C(s16 mode, s16 frame)
{
    M744GAME *game = &lbl_1_bss_4;

    switch (game->step[3]) {
        case 0:
            game->teams[0].members[0]->active = 0;
            game->teams[0].members[1]->active = 0;
            game->teams[1].members[0]->active = 0;
            game->teams[1].members[1]->active = 0;
            game->teams[0].members[0]->state = 0;
            game->teams[0].members[1]->state = 0;
            game->teams[1].members[0]->state = 0;
            game->teams[1].members[1]->state = 0;
            HuAudSStreamFadeOut(lbl_1_bss_0, 1000);
            game->step[3]++;
            break;
    }
}

void fn_1_938(s16 mode, s16 frame)
{
    M744GAME *game = &lbl_1_bss_4;
    Vec camPos = { 4.4e-05f, 436.08618f, 904.55304f };
    Vec camTarget = { -0.0f, 207.16833f, -43.745316f };
    Vec spawn[4] = { { -315.0f, 0.0f, -150.0f }, { -115.0f, 0.0f, -150.0f }, { 115.0f, 0.0f, -150.0f },
        { 315.0f, 0.0f, -150.0f } };
    Vec coinPos[2] = { { -185.0f, -63.0f, 125.0f }, { 185.0f, -63.0f, 125.0f } };
    M744PLAYER *p;
    f32 fill;
    f32 fx;
    f32 fz;
    s32 i;
    s16 pan;
    s16 vol;

    switch (game->step[4]) {
        case 0:
            MgSeqModeChangeOff();
            if (WipeCheckEnd() == 0) {
                WipeColorSet(255, 255, 255);
                WipeCreate(2, 0, 60);
            }
            game->step[4]++;
            break;
        case 1:
            if (WipeCheckEnd() == 0) {
                game->step[4]++;
            }
            break;
        case 2:
            {
                Vec a = camPos;
                Vec *pa = &a;
                Vec b;
                Vec *pb;
                fn_1_B36C(0, pa);
                b = camTarget;
                pb = &b;
                fn_1_B488(0, pb);
            }
            for (i = 0; i < 5; i++) {
                fn_1_B078(&game->teams[0].slots[i]);
                fn_1_B078(&game->teams[1].slots[i]);
            }
            for (i = 0; i < 2; i++) {
                fn_1_C69C(game->teamTask[i]);
                Hu3DModelPosSetV(game->teams[i].mdlC, &coinPos[i]);
                Hu3DModelRotSet(game->teams[i].mdlC, 0.0f, 90.0f, 0.0f);
            }
            for (i = 0; i < 4; i++) {
                p = game->teams[i / 2].members[i & 1];
                p->pos = spawn[i];
                Hu3DModelPosSetV(p->model, &p->pos);
                Hu3DModelRotSet(p->model, 0.0f, 0.0f, 0.0f);
                CharMotionSet(p->charNo, p->motions[0]);
                p->state = 3;
                fx = p->pos.x / 450.0f;
                pan = 64.0f + 16.0f * fx;
                if (pan < 0x30) {
                    pan = 0x30;
                } else if (pan > 0x50) {
                    pan = 0x50;
                }
                fz = p->pos.z / 450.0f;
                vol = 116.0f + 12.0f * fz;
                if (vol < 0x68) {
                    vol = 0x68;
                } else if (vol > 0x7F) {
                    vol = 0x7F;
                }
                CharModelVoicePanSet(p->charNo, pan);
                CharModelVoiceVolSet(p->charNo, vol);
            }
            Hu3DModelAttrSet(game->glow.model, 1);
            Hu3DModelHookReset(game->teams[0].mdlC);
            Hu3DModelHookReset(game->teams[1].mdlC);
            Hu3DModelHookSet(game->teams[0].mdlC, "hook_coin", game->teams[0].mdlCoin);
            Hu3DModelHookSet(game->teams[1].mdlC, "hook_coin", game->teams[1].mdlCoin);
            Hu3DModelAttrSet(game->teams[0].mdlE, 1);
            Hu3DModelAttrSet(game->teams[1].mdlE, 1);
            if (game->teams[0].score > 0) {
                Hu3DModelAttrReset(game->teams[0].mdlCoin, 1);
            }
            if (game->teams[1].score > 0) {
                Hu3DModelAttrReset(game->teams[1].mdlCoin, 1);
            }
            fill = game->teams[0].score / 20.0f;
            if (fill > 1.0f) {
                fill = 1.0f;
            }
            Hu3DModelPosSet(game->teams[0].mdlCoin, 0.0f, 70.0f * fill, 0.0f);
            fill = game->teams[1].score / 20.0f;
            if (fill > 1.0f) {
                fill = 1.0f;
            }
            Hu3DModelPosSet(game->teams[1].mdlCoin, 0.0f, 70.0f * fill, 0.0f);
            Hu3DMotionSet(game->mdl[12], game->mot[0]);
            Hu3DModelAttrReset(game->mdl[12], M744_ATTR_A);
            fn_1_C5E0(fn_1_8238, game);
            game->count = 0;
            game->count2 = 0;
            WipeCreate(1, 0, 60);
            game->step[4]++;
            break;
        case 3:
            if (WipeCheckEnd() == 0) {
                MgSeqModeNext();
            }
            break;
    }
}

void fn_1_F98(s16 mode, s16 frame)
{
    M744GAME *game = &lbl_1_bss_4;
    s32 motIdx[2] = { 4, 5 };
    M744PLAYER *p;
    s32 i;

    s32 no;
    s16 score;
    s32 no2;
    s16 score2;

    switch (game->step[5]) {
        case 0:
            if (game->teams[0].score == 0 && game->teams[1].score == 0) {
                HuAudJinglePlay(0x69);
            } else {
                HuAudJinglePlay(0x68);
            }
            for (i = 0; i < 2; i++) {
                p = game->teams[i].members[0];
                CharMotionShiftSet(p->charNo, p->motions[motIdx[game->teams[i].score == 0]], 0.0f, 10.0f, 0);
                score = game->teams[i].score;
                no = p->no;
                GwPlayer[no].mgCoin = score;
                p = game->teams[i].members[1];
                CharMotionShiftSet(p->charNo, p->motions[motIdx[game->teams[i].score == 0]], 0.0f, 10.0f, 0);
                score2 = game->teams[i].score;
                no2 = p->no;
                GwPlayer[no2].mgCoin = score2;
            }
            game->step[5]++;
            break;
    }
}

void fn_1_1148(s16 mode, s16 frame)
{
}

void fn_1_114C(s16 mode, s16 frame)
{
    M744GAME *game = &lbl_1_bss_4;

    fn_1_C870();
    fn_1_C2FC(&game->pool460);
    fn_1_C2FC(&game->pool470);
    fn_1_C2FC(&game->pool480);
    fn_1_C2FC(&game->pool5B4);
    fn_1_C2FC(&game->pool654);
}

void fn_1_11A4(void)
{
    Vec posV;
    Vec lookAtV;
    Vec *lookAt;
    Vec *pos;

    lookAtV = lbl_1_data_A4[0];
    lookAt = &lookAtV;
    posV = lbl_1_data_8C[0];
    pos = &posV;
    fn_1_B1F4(0, pos, lookAt);
    fn_1_BF70(0, 40.0f, 100.0f, 10000.0f, 1.2f);
}

void fn_1_1260(void)
{
    Vec pos = { 0.0f, 8000.0f, 2000.0f };
    Vec target = { 0.0f, 0.0f, 0.0f };
    Vec dir;
    HU3D_LIGHTID light;

    PSVECSubtract(&target, &pos, &dir);
    PSVECNormalize(&dir, &dir);
    light = Hu3DGLightCreate(pos.x, pos.y, pos.z, dir.x, dir.y, dir.z, 0xEF, 0xAF, 0x9F);
    Hu3DGLightStaticSet(light, 1);
    Hu3DGLightInfinitytSet(light);
    Hu3DAmbColorSet(1.0f, 1.0f, 1.0f);
}

void fn_1_1348(void)
{
    Vec pos = { 0.0f, 1500.0f, 150.0f };
    Vec up = { 0.0f, 0.0f, 0.0f };
    Vec target = { 0.0f, 1.0f, 0.0f };

    Hu3DShadowCreate(40.0f, 100.0f, 5000.0f);
    Hu3DShadowPosSet(&pos, &target, &up);
}

void fn_1_13FC(void)
{
    M744GAME *game = &lbl_1_bss_4;
    s32 i;

    memset(game, 0, sizeof(M744GAME));
    for (i = 0; i < 18; i++) {
        game->mdl[i] = -1;
    }
    for (i = 0; i < 1; i++) {
        game->mot[i] = -1;
    }
}

void fn_1_1484(void)
{
    M744GAME *game = &lbl_1_bss_4;

    while (1) {
        fn_1_AC7C();
        fn_1_C774();
        fn_1_30B0();
        HuPrcVSleep();
    }
}
/* Load a model for slot (create it the first time, link to it afterwards) and leave its id in id. */
#define M744_MODEL(id, slot, num)                                                                                      \
    if ((slot) < 0) {                                                                                                  \
        id = (slot) = Hu3DModelCreate(HuDataSelHeapReadNum((num), HU_MEMNUM_OVL, HEAP_DATA));                          \
    } else {                                                                                                           \
        id = Hu3DModelLink((slot));                                                                                    \
    }

void fn_1_14B0(void)
{
    M744GAME *game = &lbl_1_bss_4;
    s32 *models = lbl_1_data_28;
    s32 *jointData = &lbl_1_data_70;
    s16 id;
    s16 mot;

    M744_MODEL(id, game->mdl[5], models[5]);
    Hu3DModelShadowMapSet(id);
    Hu3DModelLayerSet(id, 1);
    M744_MODEL(id, game->mdl[6], models[6]);
    Hu3DModelLayerSet(id, 1);
    M744_MODEL(id, game->mdl[7], models[7]);
    Hu3DModelLayerSet(id, 1);
    M744_MODEL(id, game->mdl[10], models[10]);
    Hu3DModelLayerSet(id, 6);
    Hu3DModelAttrSet(id, M744_ATTR_A);
    M744_MODEL(id, game->mdl[11], models[11]);
    Hu3DModelLayerSet(id, 1);
    M744_MODEL(id, game->mdl[12], models[12]);
    Hu3DModelPosSet(id, 0.0f, 110.0f, -640.0f);
    Hu3DModelAttrSet(id, M744_ATTR_A);
    Hu3DModelLayerSet(id, 1);
    if (game->mot[0] < 0) {
        mot = game->mot[0] = Hu3DJointMotion(id, HuDataSelHeapReadNum(*jointData, HU_MEMNUM_OVL, HEAP_DATA));
    } else {
        mot = game->mot[0];
    }
    M744_MODEL(id, game->mdl[13], models[13]);
    Hu3DModelPosSet(id, 0.0f, 110.0f, -640.0f);
    Hu3DModelAttrSet(id, M744_ATTR_B);
    Hu3DModelAttrSet(id, 0x40000040);
    Hu3DModelLayerSet(id, 1);
    M744_MODEL(id, game->mdl[9], models[9]);
    Hu3DModelAttrSet(id, 0x40000001);
    Hu3DModelLayerSet(id, 1);
    M744_MODEL(id, game->mdl[8], models[8]);
    Hu3DModelLayerSet(id, 1);
}

void fn_1_1840(void)
{
    M744GAME *game = &lbl_1_bss_4;
    s32 i;

    for (i = 0; i < 6; i++) {
        game->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_74[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
}

void fn_1_18B8(void)
{
    M744GAME *game = &lbl_1_bss_4;
    Vec pos[6] = { { -310.0f, 182.0f, -580.0f }, { 310.0f, 182.0f, -580.0f }, { -606.0f, 346.0f, -165.0f },
        { 606.0f, 346.0f, -165.0f }, { -606.0f, 346.0f, 165.0f }, { 606.0f, 346.0f, 165.0f } };
    s16 id;
    s32 i;

    for (i = 0; i < 6; i++) {
        id = fn_1_C89C(&game->emitters[i], game->anim[0]);
        Hu3DModelPosSetV(id, &pos[i]);
        Hu3DModelAttrReset(id, 1);
        Hu3DModelLayerSet(id, 6);
        fn_1_CE70(&game->emitters[i], 1);
    }
    fn_1_5578();
    fn_1_5BFC();
}

void fn_1_1994(void)
{
    M744GAME *game = &lbl_1_bss_4;
    f32 unused[5] = { 1.4f, 1.0f, 1.0f, 1.2f, 1.2f };
    f32 posX[2] = { 102.0f, 476.0f };
    u8 charNo[2];
    s32 *models = lbl_1_data_28;
    M744SCORE *score;
    s16 id;
    s16 spr;
    s16 box;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        M744_MODEL(id, game->mdl[i], models[i]);
        game->teams[i].mdlC = id;
        Hu3DModelAttrReset(id, 1);
        Hu3DModelPosSetV(id, &game->teams[i].pos);
        Hu3DModelRotSetV(id, &game->teams[i].rot);
        Hu3DModelShadowSet(id);
        Hu3DModelLayerSet(id, 4);
        M744_MODEL(id, game->mdl[2], models[2]);
        game->teams[i].mdlE = id;
        Hu3DModelLayerSet(id, 4);
        Hu3DModelAttrSet(id, M744_ATTR_A);
        Hu3DMotionTimeSet(id, 0.0f);
        M744_MODEL(id, game->mdl[3], models[3]);
        game->teams[i].mdlCoin = id;
        Hu3DModelAttrSet(id, 1);
        Hu3DModelLayerSet(id, 4);
    }
    Hu3DModelHookSet(game->teams[0].mdlC, "hook_coin", game->teams[0].mdlE);
    Hu3DModelHookSet(game->teams[1].mdlC, "hook_coin", game->teams[1].mdlE);
    for (i = 0; i < 2; i++) {
        charNo[0] = game->teams[i].members[0]->charNo;
        charNo[1] = game->teams[i].members[1]->charNo;
        score = &game->scores[i];
        score->team = &game->teams[i];
        box = MgScoreBoxCreateCharMulti(0xA4, 0x38, 2, charNo);
        score->box = box;
        if (i == 0) {
            MgScoreBoxCharColorSet(box, 0);
        } else {
            MgScoreBoxCharColorSet(box, 1);
        }
        MgScoreBoxPosSet(box, posX[i], 60.0f);
        MgScoreBoxDispSet(box, 0);
        score->grp = HuSprGrpCreate(4);
        j = 0;
        spr = HuSprCreate(game->anim[2], 0x63, 0);
        HuSprGrpMemberSet(score->grp, j, spr);
        HuSprPosSet(score->grp, j, 0.0f, 0.0f);
        j++;
        spr = HuSprCreate(game->anim[1], 0x63, 15);
        HuSprGrpMemberSet(score->grp, j, spr);
        HuSprPosSet(score->grp, j, 20.0f, 0.0f);
        j++;
        while (j < 4) {
            spr = HuSprCreate(game->anim[1], 0x63, 0);
            HuSprGrpMemberSet(score->grp, j, spr);
            HuSprPosSet(score->grp, j, 20.0f + 20.0f * (j - 1), 0.0f);
            HuSprColorSet(score->grp, j, 255, 255, 0);
            j++;
        }
        HuSprGrpPosSet(score->grp, 8.0f + posX[i], 60.0f);
        HuSprGrpDrawNoSet(score->grp, 0);
        HuSprGrpAttrSet(score->grp, 4);
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            id = fn_1_CE78(&game->teams[i].members[j]->emitter, game->anim[3]);
            Hu3DModelLayerSet(id, 6);
        }
    }
}

void fn_1_1E80(void)
{
    M744GAME *game = &lbl_1_bss_4;
    M744POOL *pool = &game->pool460;
    M744ITEM *item;
    s16 id;
    s32 id1;
    s32 id2;
    s32 i;
    s32 a;
    s32 b;
    s32 tmp;
    s32 *models = lbl_1_data_28;

    fn_1_C064(pool, 30, sizeof(M744ITEM));
    for (i = 0; i < 30; i++) {
        item = fn_1_C25C(pool, i);
        M744_MODEL(id, game->mdl[14], models[14]);
        Hu3DModelAttrSet(id, 1);
        item->mdl = id;
        item->pos.x = 0.0f;
        item->pos.y = 1000.0f;
        item->pos.z = 0.0f;
        item->rot.x = 0.0f;
        item->rot.y = 0.0f;
        item->rot.z = 0.0f;
        item->value = 1;
        Hu3DModelLayerSet(id, 4);
        id = Hu3DModelCreate(HuDataSelHeapReadNum(0x7A000D, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelAttrSet(id, 1);
        item->mdlShadow = id;
        Hu3DModelAttrSet(id, M744_ATTR_A);
        item->motMax = Hu3DMotionMaxTimeGet(id);
        Hu3DModelLayerSet(id, 3);
        Hu3DModelPosSetV(item->mdl, &item->pos);
        Hu3DModelRotSetV(item->mdl, &item->rot);
        Hu3DModelPosSet(item->mdlShadow, item->pos.x, 0.2f, item->pos.z);
        Hu3DModelRotSetV(item->mdlShadow, &item->rot);
        Hu3DModelScaleSet(item->mdlShadow, 2.0f, 1.0f, 1.0f);
    }
    game->orderPos = 0;
    for (i = 0; i < 4; i++) {
        game->order[i] = i;
    }
    for (i = 0; i < 8; i++) {
        a = frandmod(4);
        b = frandmod(4);
        tmp = game->order[a];
        game->order[a] = game->order[b];
        game->order[b] = tmp;
    }
}

void fn_1_20FC(void *arg)
{
    M744ITEM *item = arg;
    Vec v;
    Vec *pv;
    f32 t;
    f32 fx;
    f32 fz;
    s16 pan;
    s16 vol;

    switch (item->state) {
        case 0:
            item->timer++;
            t = fn_1_A8F4(item->timer, 0xC3);
            item->rot.y -= 5.0f;
            if (item->rot.y < 180.0f) {
                item->rot.y += 180.0f;
            }
            item->pos.y = 1500.0 - 1500.0f * t;
            Hu3DMotionTimeSet(item->mdlShadow, item->motMax * t);
            if (item->timer >= 0xC3) {
                fx = item->pos.x / 450.0f;
                pan = 64.0f + 16.0f * fx;
                if (pan < 0x30) {
                    pan = 0x30;
                } else if (pan > 0x50) {
                    pan = 0x50;
                }
                fz = item->pos.z / 450.0f;
                vol = 116.0f + 12.0f * fz;
                if (vol < 0x68) {
                    vol = 0x68;
                } else if (vol > 0x7F) {
                    vol = 0x7F;
                }
                HuAudFXPlayVolPan(0x656, vol, pan);
                Hu3DModelAttrSet(item->mdlShadow, 1);
                item->state = 1;
                item->timer = 0;
                v = item->pos;
                pv = &v;
                fn_1_41E4(pv);
            }
            break;
        case 1:
            item->timer++;
            if (item->timer >= 15) {
                item->state = 2;
                item->timer = 0;
            }
            break;
        case 2:
            item->timer++;
            t = fn_1_A8F4(item->timer, 15);
            item->pos.y = -(50.0f * t);
            if (item->timer >= 15) {
                item->done = 1;
            }
            break;
    }
}

s32 fn_1_23D0(void *arg)
{
    M744ITEM *item = arg;
    Hu3DModelPosSetV(item->mdl, &item->pos);
    Hu3DModelRotSetV(item->mdl, &item->rot);
    Hu3DModelPosSet(item->mdlShadow, item->pos.x, 0.2f, item->pos.z);
    Hu3DModelRotSetV(item->mdlShadow, &item->rot);
    return item->done;
}

void fn_1_2440(M744BODY *self, M744BODY *other, f32 overlap)
{
    M744ITEM *item = self->owner;
    f32 fx;
    f32 fz;
    s16 pan;
    s16 vol;

    if (self->pos->y <= 150.0f && self->pos->y >= 0.0f) {
        switch (other->kind) {
            case 1:
            case 2:
                if (item->state == 0 || item->state == 1) {
                    fx = item->pos.x / 450.0f;
                    pan = 64.0f + 16.0f * fx;
                    if (pan < 0x30) {
                        pan = 0x30;
                    } else if (pan > 0x50) {
                        pan = 0x50;
                    }
                    fz = item->pos.z / 450.0f;
                    vol = 116.0f + 12.0f * fz;
                    if (vol < 0x68) {
                        vol = 0x68;
                    } else if (vol > 0x7F) {
                        vol = 0x7F;
                    }
                    if (item->value == 1) {
                        HuAudFXPlayVolPan(2, vol, pan);
                    } else {
                        HuAudFXPlayVolPan(6, vol, pan);
                    }
                    CharEffectCoinGlowCreate(fn_1_BFD4(0), self->pos);
                    item->team = other->kind - 1;
                    item->overlap = overlap;
                    item->state = 3;
                    item->done = 1;
                } else if (item->state == 3) {
                    if (overlap > item->overlap) {
                        item->team = other->kind - 1;
                        item->overlap = overlap;
                    }
                }
                break;
        }
    }
}

s32 fn_1_2674(void *arg)
{
    M744ITEM *item = arg;
    M744GAME *game = &lbl_1_bss_4;

    if (item->done) {
        if (item->state == 3) {
            game->teams[item->team].score += item->value;
            omVibrate(game->teams[item->team].members[0]->no, 20, 4, 4);
            omVibrate(game->teams[item->team].members[1]->no, 20, 4, 4);
            fn_1_80F4(&game->teams[item->team]);
        }
        Hu3DModelAttrSet(item->mdl, 1);
        Hu3DModelAttrSet(item->mdlShadow, 1);
        return 1;
    }
    return 0;
}

void fn_1_2764(void)
{
    M744GAME *game = &lbl_1_bss_4;
    M744POOL *pool = &game->pool460;
    M744ITEM *item;
    s32 id;

    id = fn_1_C148(pool);
    if (id != -1) {
        item = fn_1_C25C(pool, id);
        item->pos = fn_1_5DC0();
        item->rot.y = 180.0f * (frandmod(10001) / 10000.0f);
        Hu3DModelPosSetV(item->mdl, &item->pos);
        Hu3DModelRotSetV(item->mdl, &item->rot);
        Hu3DModelPosSet(item->mdlShadow, item->pos.x, 0.2f, item->pos.z);
        Hu3DModelRotSetV(item->mdlShadow, &item->rot);
        Hu3DMotionTimeSet(item->mdlShadow, 0.0f);
        Hu3DModelAttrReset(item->mdl, 1);
        Hu3DModelAttrReset(item->mdlShadow, 1);
        fn_1_C434(pool, id, fn_1_2674);
        fn_1_AFB8(&item->body, item, fn_1_20FC, fn_1_23D0, fn_1_2440, &item->pos);
        fn_1_B0C0(&item->body, 50.0f, 3);
        fn_1_B164(&item->body, 2);
        item->timer = 0;
        item->done = 0;
        item->state = 0;
        item->overlap = 0.0f;
    }
}

void fn_1_2934(void)
{
    M744GAME *game = &lbl_1_bss_4;
    s32 i;
    s32 a;
    s32 b;
    s32 tmp;

    a = frandmod(3);
    b = 0;
    tmp = game->order[a];
    game->order[a] = game->order[b];
    game->order[b] = tmp;
    for (i = 0; i < 4; i++) {
        a = frandmod(3) + 1;
        b = frandmod(3) + 1;
        tmp = game->order[a];
        game->order[a] = game->order[b];
        game->order[b] = tmp;
    }
}

void fn_1_2A0C(void)
{
    M744GAME *game = &lbl_1_bss_4;
    M744POOL *pool = &game->pool470;
    s32 *models = lbl_1_data_28;
    M744ITEM *item;
    s16 id;
    s32 i;

    fn_1_C064(pool, 5, sizeof(M744ITEM));
    for (i = 0; i < 5; i++) {
        item = fn_1_C25C(pool, i);
        M744_MODEL(id, game->mdl[15], models[15]);
        Hu3DModelAttrSet(id, 1);
        item->mdl = id;
        item->pos.x = 0.0f;
        item->pos.y = 1500.0f;
        item->pos.z = 0.0f;
        item->rot.x = 0.0f;
        item->rot.y = 0.0f;
        item->rot.z = 0.0f;
        item->value = 5;
        Hu3DModelLayerSet(id, 4);
        id = Hu3DModelCreate(HuDataSelHeapReadNum(0x7A000E, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelAttrSet(id, 1);
        item->mdlShadow = id;
        Hu3DModelAttrSet(id, M744_ATTR_A);
        item->motMax = Hu3DMotionMaxTimeGet(id);
        Hu3DModelLayerSet(id, 3);
        Hu3DModelPosSetV(item->mdl, &item->pos);
        Hu3DModelRotSetV(item->mdl, &item->rot);
        Hu3DModelPosSet(item->mdlShadow, item->pos.x, 0.2f, item->pos.z);
        Hu3DModelRotSetV(item->mdlShadow, &item->rot);
        Hu3DModelScaleSet(item->mdlShadow, 2.0f, 1.0f, 2.0f);
    }
}

void fn_1_2BFC(void)
{
    M744GAME *game = &lbl_1_bss_4;
    M744POOL *pool = &game->pool470;
    M744ITEM *item;
    s32 id;

    id = fn_1_C148(pool);
    if (id != -1) {
        item = fn_1_C25C(pool, id);
        item->pos = fn_1_5DC0();
        item->rot.y = 180.0f * (frandmod(10001) / 10000.0f);
        item->timer = 0;
        Hu3DModelPosSetV(item->mdl, &item->pos);
        Hu3DModelRotSetV(item->mdl, &item->rot);
        Hu3DModelPosSet(item->mdlShadow, item->pos.x, 0.2f, item->pos.z);
        Hu3DModelRotSetV(item->mdlShadow, &item->rot);
        Hu3DMotionTimeSet(item->mdlShadow, 0.0f);
        Hu3DModelAttrReset(item->mdl, 1);
        Hu3DModelAttrReset(item->mdlShadow, 1);
        fn_1_C434(pool, id, fn_1_2674);
        fn_1_AFB8(&item->body, item, fn_1_2DCC, fn_1_23D0, fn_1_2440, &item->pos);
        fn_1_B0C0(&item->body, 50.0f, 3);
        fn_1_B164(&item->body, 2);
        item->done = 0;
        item->state = 0;
        item->overlap = 0.0f;
    }
}

void fn_1_2DCC(void *arg)
{
    M744ITEM *item = arg;
    Vec v;
    Vec *pv;
    f32 t;
    f32 fx;
    f32 fz;
    s16 pan;
    s16 vol;

    switch (item->state) {
        case 0:
            item->timer++;
            t = fn_1_A8F4(item->timer, 0xC3);
            item->pos.y = 1500.0 - 1500.0f * t;
            Hu3DMotionTimeSet(item->mdlShadow, item->motMax * t);
            if (item->timer >= 0xC3) {
                fx = item->pos.x / 450.0f;
                pan = 64.0f + 16.0f * fx;
                if (pan < 0x30) {
                    pan = 0x30;
                } else if (pan > 0x50) {
                    pan = 0x50;
                }
                fz = item->pos.z / 450.0f;
                vol = 116.0f + 12.0f * fz;
                if (vol < 0x68) {
                    vol = 0x68;
                } else if (vol > 0x7F) {
                    vol = 0x7F;
                }
                HuAudFXPlayVolPan(0x656, vol, pan);
                Hu3DModelAttrSet(item->mdlShadow, 1);
                item->state = 1;
                item->timer = 0;
                v = item->pos;
                pv = &v;
                fn_1_42C4(pv);
            }
            break;
        case 1:
            item->timer++;
            if (item->timer >= 15) {
                item->state = 2;
                item->timer = 0;
            }
            break;
        case 2:
            item->timer++;
            t = fn_1_A8F4(item->timer, 15);
            item->pos.y = -(110.0f * t);
            if (item->timer >= 15) {
                item->done = 1;
            }
            break;
    }
}

s32 fn_1_3058(void *arg)
{
    M744GAME *game = arg;

    fn_1_C364(&game->pool460);
    fn_1_C364(&game->pool470);
    fn_1_C364(&game->pool480);
    fn_1_C364(&game->pool5B4);
    fn_1_C364(&game->pool654);
    return 0;
}

void fn_1_30B0(void)
{
    M744GAME *game = &lbl_1_bss_4;
    s32 digits[10];
    s32 value;
    s16 grp;
    s32 i;
    s32 j;

    if (game->showScores != 0) {
        for (i = 0; i < 2; i++) {
            if (game->scores[i].shown < game->scores[i].team->score) {
                game->scores[i].shown++;
            }
            value = game->scores[i].shown;
            grp = game->scores[i].grp;
            for (j = 1; j >= 0; j--) {
                digits[j] = value % 10;
                value /= 10;
            }
            for (j = 0; j < 2; j++) {
                HuSprBankSet(grp, j + 2, digits[j]);
                HuSprAttrReset(grp, j + 2, 4);
            }
        }
    }
}
void fn_1_31F8(s32 show)
{
    M744GAME *game = &lbl_1_bss_4;
    s32 digitsA[10];
    s32 digitsB[10];
    s32 valueA;
    s32 valueB;
    s16 grpA;
    s16 grpB;
    s32 i;
    s32 j;

    game->showScores = show;
    if (game->showScores != 0) {
        HuSprGrpAttrReset(game->scores[0].grp, 4);
        valueA = game->scores[0].shown;
        grpA = game->scores[0].grp;
        for (i = 1; i >= 0; i--) {
            digitsA[i] = valueA % 10;
            valueA /= 10;
        }
        for (i = 0; i < 2; i++) {
            HuSprBankSet(grpA, i + 2, digitsA[i]);
            HuSprAttrReset(grpA, i + 2, 4);
        }
        HuSprGrpAttrReset(game->scores[1].grp, 4);
        valueB = game->scores[1].shown;
        grpB = game->scores[1].grp;
        for (j = 1; j >= 0; j--) {
            digitsB[j] = valueB % 10;
            valueB /= 10;
        }
        for (j = 0; j < 2; j++) {
            HuSprBankSet(grpB, j + 2, digitsB[j]);
            HuSprAttrReset(grpB, j + 2, 4);
        }
        MgScoreBoxDispSet(game->scores[0].box, 1);
        MgScoreBoxDispSet(game->scores[1].box, 1);
    } else {
        HuSprGrpAttrSet(game->scores[0].grp, 4);
        HuSprGrpAttrSet(game->scores[1].grp, 4);
        MgScoreBoxDispSet(game->scores[0].box, 0);
        MgScoreBoxDispSet(game->scores[1].box, 0);
    }
}

void fn_1_33F8(s32 cam, s32 time, s32 total, s32 arg)
{
    Vec camPos[2] = { { 1.7e-05f, 173.52715f, 324.03796f }, { 5.2e-05f, 1576.4031f, 1076.1704f } };
    Vec camTarget[2] = { { -1e-06f, 243.39124f, -60.59085f }, { 0.0f, 94.0f, -42.0f } };
    Vec spawn[4] = { { -149.0f, 1500.0f, 47.0f }, { -31.0f, 1500.0f, -89.0f }, { 53.0f, 1500.0f, 210.0f },
        { 176.0f, 1500.0f, 131.0f } };
    s32 times[4] = { 0, 10, 25, 30 };
    M744GAME *game = &lbl_1_bss_4;
    f32 t;
    Vec pc;
    Vec rc;
    Vec tc;
    Vec rt;
    Vec p;
    Vec *pcam;
    Vec *tcam;
    Vec *pp;

    t = fn_1_AA44(time, total);
    rc = fn_1_A824(t, &lbl_1_data_8C[1], &camPos[1]);
    pc = rc;
    pcam = &pc;
    fn_1_B36C(cam, pcam);
    rt = fn_1_A824(t, &lbl_1_data_A4[1], &camTarget[1]);
    tc = rt;
    tcam = &tc;
    fn_1_B488(cam, tcam);
    if (game->count < 4 && time >= times[game->count]) {
        p = spawn[game->count];
        pp = &p;
        fn_1_53BC(pp);
        game->count++;
    }
}

void fn_1_363C(void)
{
    M744GAME *game = &lbl_1_bss_4;
    M744POOL *pool = &game->pool460;
    M744ITEM *item;
    f32 r;
    f32 a;
    s32 id;

    id = fn_1_C148(pool);
    if (id != -1) {
        item = fn_1_C25C(pool, id);
        r = 10.0f * (frandmod(10001) / 10000.0f);
        a = M_PI * (10.0f * frandmod(36)) / 180.0;
        item->start.x = r * sin(a);
        item->start.y = 200.0f;
        item->start.z = -640.0 + r * cos(a);
        r = 120.0f * (frandmod(10001) / 10000.0f);
        a = M_PI * (10.0f * frandmod(36)) / 180.0;
        item->end.x = r * sin(a);
        item->end.y = 1200.0f;
        item->end.z = -640.0 + r * cos(a);
        item->rot.y = 360.0f * (frandmod(10001) / 10000.0f);
        item->timer = 0;
        item->pos = item->start;
        Hu3DModelPosSetV(item->mdl, &item->pos);
        Hu3DModelRotSetV(item->mdl, &item->rot);
        Hu3DModelAttrReset(item->mdl, 1);
        Hu3DModelScaleSet(item->mdl, 0.75f, 0.75f, 0.75f);
        fn_1_C434(pool, id, fn_1_3984);
    }
}

s32 fn_1_3984(void *arg)
{
    M744ITEM *item = arg;
    f32 t;

    item->timer++;
    t = fn_1_A9A4(item->timer, 30);
    item->rot.y -= 5.0f;
    if (item->rot.y < 180.0f) {
        item->rot.y += 180.0f;
    }
    item->pos = fn_1_A824(t, &item->start, &item->end);
    Hu3DModelPosSetV(item->mdl, &item->pos);
    Hu3DModelRotSetV(item->mdl, &item->rot);
    return t >= 1.0f;
}

void fn_1_3A84(void)
{
    M744GAME *game = &lbl_1_bss_4;
    M744POOL *pool = &game->pool480;
    M744DUST *dust;
    s32 i;

    fn_1_C064(pool, 30, sizeof(M744DUST));
    for (i = 0; i < 30; i++) {
        dust = fn_1_C25C(pool, i);
        fn_1_3B0C(dust, game->anim[3]);
    }
}

void fn_1_3B0C(M744DUST *dust, ANIMDATA *anim)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s32 i;

    dust->model = Hu3DParticleCreate(anim, 12);
    particle = Hu3DData[dust->model].hookData;
    particle->work = dust;
    data = particle->data;
    for (i = 0; i < 12; i++, data++) {
        data->scale = 0.0f;
        data->time = 0;
        data->parManId = 0;
    }
    particle->dataCnt = 0;
    particle->emitCnt = 0;
    dust->pos.x = 0.0f;
    dust->pos.y = 0.0f;
    dust->pos.z = 0.0f;
    dust->emit = 0;
    dust->active = 0;
    Hu3DParticleHookSet(dust->model, fn_1_3CD8);
    Hu3DParticleBlendModeSet(dust->model, 0);
    Hu3DParticleColSet(dust->model, 255, 255, 255);
    Hu3DModelAttrSet(dust->model, 1);
    Hu3DModelPosSet(dust->model, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(dust->model, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(dust->model, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(dust->model, 6);
}

void fn_1_3CD8(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M744DUST *dust = particle->work;
    HU3D_PARTICLE_DATA *data;
    f32 spread;
    f32 ang;
    f32 t;
    s32 alpha;
    s32 i;

    if (dust->emit != 0) {
        data = particle->data;
        for (i = 0; i < 12; i++, data++) {
            data->time = 1;
            data->parManId = 0;
            data->pos.x = 0.0f;
            data->pos.y = 0.0f;
            data->pos.z = 0.0f;
            data->time = 1;
            if (dust->big != 0) {
                data->scale = 80.0f;
            } else {
                data->scale = 40.0f;
            }
            spread = 1.0f + 0.2f * (frandmod(10001) / 10000.0f);
            ang = M_PI * (360.0f * i / 12.0f + 15.0f * (frandmod(10001) / 10000.0f)) / 180.0;
            data->pos.x = 20.0 * sin(ang);
            data->pos.y = 0.0f;
            data->pos.z = 20.0 * cos(ang);
            data->vel.x = spread * sin(ang);
            data->vel.z = spread * cos(ang);
            data->vel.y = 0.5f;
            data->zRot = 360.0f * (frandmod(10001) / 10000.0f);
        }
        dust->emit = 0;
        dust->timer = 0;
    }
    data = particle->data;
    for (i = 0; i < 12; i++, data++) {
        if (data->time != 0) {
            data->parManId++;
            t = fn_1_A9A4(data->parManId, 60);
            if (dust->big != 0) {
                data->scale = 80.0f + 60.0f * t;
            } else {
                data->scale = 40.0f + 30.0f * t;
            }
            data->pos.x += data->vel.x;
            data->pos.y += data->vel.y;
            data->pos.z += data->vel.z;
            data->vel.x *= 0.995f;
            data->vel.y *= 0.995f;
            data->vel.z *= 0.995f;
            alpha = 255.0f * (1.0f - t);
            if (alpha > 255) {
                alpha = 255;
            }
            if (alpha < 0) {
                alpha = 0;
            }
            data->color.a = alpha;
            data->zRot += 0.01f;
            while (data->zRot > 180.0f) {
                data->zRot -= 360.0f;
            }
            if (data->parManId >= 60) {
                data->scale = 0.0f;
                data->time = 0;
            }
        }
    }
    if (dust->active != 0) {
        dust->timer++;
        if (dust->timer >= 60) {
            dust->active = 0;
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_41E4(Vec *pos)
{
    M744GAME *game = &lbl_1_bss_4;
    M744POOL *pool = &game->pool480;
    M744DUST *dust;
    s32 id;

    id = fn_1_C148(pool);
    if (id != -1) {
        dust = fn_1_C25C(pool, id);
        fn_1_C434(pool, id, fn_1_43A4);
        dust->emit = 1;
        dust->active = 1;
        Hu3DModelAttrReset(dust->model, 1);
        Hu3DModelPosSetV(dust->model, pos);
        Hu3DModelScaleSet(dust->model, 1.0f, 1.0f, 1.0f);
        dust->big = 0;
    }
}

void fn_1_42C4(Vec *pos)
{
    M744GAME *game = &lbl_1_bss_4;
    M744POOL *pool = &game->pool480;
    M744DUST *dust;
    s32 id;

    id = fn_1_C148(pool);
    if (id != -1) {
        dust = fn_1_C25C(pool, id);
        fn_1_C434(pool, id, fn_1_43A4);
        dust->emit = 1;
        dust->active = 1;
        Hu3DModelAttrReset(dust->model, 1);
        Hu3DModelPosSetV(dust->model, pos);
        Hu3DModelScaleSet(dust->model, 1.5f, 1.0f, 1.5f);
        dust->big = 1;
    }
}

s32 fn_1_43A4(void *arg)
{
    M744DUST *dust = arg;

    return dust->active == 0;
}
void fn_1_50E4(void)
{
    M744GAME *game = &lbl_1_bss_4;
    s32 *models;
    M744POOL *pool = &game->pool5B4;
    M744RING *ring;
    s16 id;
    s32 i;

    models = lbl_1_data_28;
    fn_1_C064(pool, 128, sizeof(M744RING));
    for (i = 0; i < 128; i++) {
        ring = fn_1_C25C(pool, i);
        M744_MODEL(id, game->mdl[17], models[17]);
        ring->mdl = id;
        ring->motMax = Hu3DMotionMaxTimeGet(id);
        Hu3DModelAttrSet(id, 1);
        Hu3DModelAttrSet(id, M744_ATTR_A);
        Hu3DModelLayerSet(id, 2);
    }
}

s32 fn_1_51C8(void *arg)
{
    M744RING *ring = arg;
    f32 t;

    ring->timer++;
    t = fn_1_A8F4(ring->timer, ring->total);
    Hu3DMotionTimeSet(ring->mdl, ring->motMax * t);
    if ((s16)ring->timer >= ring->total) {
        Hu3DModelAttrSet(ring->mdl, 1);
        return 1;
    }
    return 0;
}

#pragma dont_inline on
void fn_1_525C(Vec *pos, f32 rotY, s16 charNo)
{
    M744GAME *game = &lbl_1_bss_4;
    M744POOL *pool = &game->pool5B4;
    M744RING *ring;
    s32 id;

    id = fn_1_C148(pool);
    if (id != -1) {
        ring = fn_1_C25C(pool, id);
        fn_1_C434(pool, id, fn_1_51C8);
        pos->y = 0.1f;
        Hu3DModelPosSetV(ring->mdl, pos);
        Hu3DModelRotSet(ring->mdl, 0.0f, rotY, 0.0f);
        Hu3DMotionTimeSet(ring->mdl, 0.0f);
        Hu3DModelAttrReset(ring->mdl, 1);
        ring->timer = 0;
        ring->total = 180;
    }
}
#pragma dont_inline reset

s32 fn_1_5344(void *arg)
{
    M744GAME *game = arg;

    if (Hu3DMotionShapeTimeGet(game->mdl[13]) >= 180.0f) {
        Hu3DMotionShapeStartEndSet(game->mdl[13], 180.0f, Hu3DMotionShapeMaxTimeGet(game->mdl[13]));
        return 1;
    }
    return 0;
}

void fn_1_53BC(Vec *pos)
{
    M744GAME *game = &lbl_1_bss_4;
    M744POOL *pool = &game->pool460;
    M744ITEM *item;
    s32 id;

    id = fn_1_C148(pool);
    if (id != -1) {
        item = fn_1_C25C(pool, id);
        item->pos = *pos;
        item->rot.y = 180.0f * (frandmod(10001) / 10000.0f);
        Hu3DModelPosSetV(item->mdl, &item->pos);
        Hu3DModelRotSetV(item->mdl, &item->rot);
        Hu3DModelPosSet(item->mdlShadow, item->pos.x, 0.2f, item->pos.z);
        Hu3DModelRotSetV(item->mdlShadow, &item->rot);
        Hu3DMotionTimeSet(item->mdlShadow, 0.0f);
        Hu3DModelAttrReset(item->mdl, 1);
        Hu3DModelAttrReset(item->mdlShadow, 1);
        fn_1_C434(pool, id, fn_1_2674);
        fn_1_AFB8(&item->body, item, fn_1_20FC, fn_1_23D0, fn_1_2440, &item->pos);
        fn_1_B0C0(&item->body, 50.0f, 4);
        fn_1_B164(&item->body, 2);
        item->timer = 0;
        item->done = 0;
        item->state = 0;
        item->overlap = 0.0f;
    }
}

void fn_1_5578(void)
{
    M744GAME *game = &lbl_1_bss_4;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s16 id;
    s32 i;

    id = Hu3DParticleCreate(game->anim[4], 32);
    game->glow.model = id;
    particle = Hu3DData[id].hookData;
    particle->work = &game->glow;
    data = particle->data;
    for (i = 0; i < 32; i++, data++) {
        data->scale = 0.0f;
        data->time = 0;
        data->parManId = 0;
    }
    particle->dataCnt = 0;
    particle->emitCnt = 0;
    game->glow.on = 0;
    game->glow.timer = 0;
    game->glow.size = 25.0f;
    Hu3DParticleHookSet(id, fn_1_571C);
    Hu3DParticleBlendModeSet(id, 1);
    Hu3DParticleColSet(id, 255, 255, 255);
    Hu3DModelAttrSet(id, 1);
    Hu3DModelPosSet(id, 0.0f, 110.0f, -640.0f);
    Hu3DModelRotSet(id, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(id, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(id, 6);
}

void fn_1_571C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M744GLOW *glow = particle->work;
    HU3D_PARTICLE_DATA *data;
    f32 r;
    f32 a;
    f32 t;
    s32 alpha;
    s32 i;

    if (glow->on != 0) {
        if (glow->size < 50.0f) {
            glow->size += 0.25f;
        }
        glow->timer++;
        glow->timer = 0;
        data = particle->data;
        for (i = 0; i < 32; i++, data++) {
            if (data->time == 0) {
                data->time = 1;
                data->parManId = 0;
                r = glow->size * (frandmod(10001) / 10000.0f);
                a = 2.0 * (M_PI * (frandmod(10001) / 10000.0f));
                data->pos.x = r * sin(a);
                data->pos.y = 200.0f;
                data->pos.z = r * cos(a);
                r = glow->size * (5.0f * (frandmod(10001) / 10000.0f)) / 50.0f;
                data->vel.x = r * sin(a);
                data->vel.z = r * cos(a);
                data->vel.y = 40.0f - 20.0f * glow->size / 50.0f;
                data->zRot = 360.0f * (frandmod(10001) / 10000.0f);
                data->scale = 30.0f + 50.0f * (frandmod(10001) / 10000.0f);
                break;
            }
        }
    }
    data = particle->data;
    for (i = 0; i < 32; i++, data++) {
        if (data->time != 0) {
            data->parManId++;
            t = fn_1_A9A4(data->parManId, 30);
            data->pos.x += data->vel.x;
            data->pos.y += data->vel.y;
            data->pos.z += data->vel.z;
            data->vel.x *= 1.01f;
            data->vel.y *= 0.95f;
            data->vel.z *= 1.01f;
            alpha = 255.0 * sin(M_PI * fn_1_A89C(data->parManId, 30));
            if (alpha > 255) {
                alpha = 255;
            }
            if (alpha < 0) {
                alpha = 0;
            }
            data->color.a = alpha;
            if (data->parManId & 1) {
                data->color.a = 0;
            }
            data->zRot += 0.25f;
            while (data->zRot > 180.0f) {
                data->zRot -= 360.0f;
            }
            if (data->parManId > 30) {
                data->scale = 0.0f;
                data->time = 0;
            }
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_5BFC(void)
{
    M744GAME *game = &lbl_1_bss_4;
    Vec pos[8] = { { -451.0f, 40.0f, -592.0f }, { 454.0f, 40.0f, -503.0f }, { 350.0f, 40.0f, -442.0f },
        { -651.0f, 40.0f, -49.0f }, { -570.0f, 40.0f, 52.0f }, { 602.0f, 40.0f, -53.0f },
        { -456.0f, 40.0f, 471.0f }, { 457.0f, 40.0f, 340.0f } };
    Vec tmp;
    s32 a;
    s32 b;
    s16 id;
    s32 i;

    for (i = 0; i < 8; i++) {
        a = frandmod(8);
        b = frandmod(8);
        tmp = pos[a];
        pos[a] = pos[b];
        pos[b] = tmp;
    }
    for (i = 0; i < 3; i++) {
        id = fn_1_D4D0(&game->ents[i], game->anim[5]);
        Hu3DModelPosSetV(id, &pos[i]);
    }
}

s32 fn_1_5D40(void *arg)
{
    M744ENT *ent = arg;

    if (ent->counter < 0x20) {
        ent->rate = 1;
    } else if (ent->counter < 0x80) {
        ent->rate = 4;
    } else if (ent->counter < 0x380) {
        ent->rate = 10;
    } else {
        ent->rate = 1;
    }
    if (ent->counter >= 0x400) {
        return 1;
    }
    return 0;
}

Vec fn_1_5DC0(void)
{
    M744GAME *game = &lbl_1_bss_4;
    Vec out;
    f32 r;
    f32 a;

    r = 450.0 * sin(M_PI * (0.5f * (frandmod(10001) / 10000.0f)));
    a = M_PI * (90.0f * game->order[game->orderPos] + 6.0f * frandmod(15)) / 180.0;
    out.x = r * sin(a);
    out.y = 1500.0f;
    out.z = r * cos(a);
    game->orderPos++;
    if (game->orderPos > 3) {
        game->orderPos = 0;
        fn_1_2934();
    }
    return out;
}

void fn_1_6050(void)
{
    M744GAME *game = &lbl_1_bss_4;
    u8 buf[36];
    s32 tbl[9] = { 7, 0, 3, 10, 1, 2, 11, 1, 1 };
    s32 i;
    s32 n;
    s32 phase;
    s32 a;
    s32 b;
    s32 base = 0;
    u8 tmp;

    for (phase = 0; phase < 3; phase++) {
        for (i = 0, n = 0; i < tbl[phase * 3]; i++, n++) {
            buf[n] = 1;
        }
        for (i = 0; i < tbl[phase * 3 + 1]; i++, n++) {
            buf[n] = 2;
        }
        for (i = 0; i < tbl[phase * 3 + 2]; i++, n++) {
            buf[n] = 0;
        }
        for (i = 0; i < n * 2; i++) {
            a = frandmod(n);
            b = frandmod(n);
            tmp = buf[a];
            buf[a] = buf[b];
            buf[b] = tmp;
        }
        for (i = 0; i < n; i++) {
            game->sched[i + base] = buf[i];
        }
        base += n;
    }
    if (game->sched[35] == 0) {
        game->sched[35] = 1;
    }
}
static inline f32 M744_Angle(f32 x, f32 z)
{
    if (z == 0.0f) {
        if (x >= 0.0f) {
            return 1.5707964f;
        } else {
            return -1.5707964f;
        }
    }
    return atan2f(x, z);
}

/* COM brain: picks a coin to run to and writes the stick vector (0x28, 0x30) the player object follows. */
void fn_1_43CC(M744PLAYER *self)
{
    M744GAME *game = &lbl_1_bss_4;
    Vec origin;
    s32 waitMin[4] = { 60, 30, 20, 15 };
    s32 waitRand[4] = { 60, 30, 20, 15 };
    s32 pickSecond[4] = { 55, 40, 25, 10 };
    s32 keepWandering[4] = { 75, 50, 25, 0 };
    M744BODY *body;
    M744BODY *bestBody;
    M744BODY *secondBody;
    M744ITEM *item;
    M744ITEM *best;
    M744ITEM *second;
    f32 bestDist;
    f32 secondDist;
    f32 reach;
    f32 dx;
    f32 dz;
    f32 dist;
    f32 ang;
    f32 speed;
    s32 left;

    self->state = 0;
    switch (self->aiMode) {
        case 0:
            self->aiMode = 0x30;
            self->aiWait = frandmod(30) + 30;
        case 0x30:
            self->aiTimer = 0;
            self->aiMode++;
        case 0x31:
            self->aiTimer++;
            if (self->aiTimer < self->aiWait) {
                break;
            }
            if (frandmod(100) < keepWandering[self->dif]) {
                self->aiMode = 0x50;
            } else {
                self->aiMode = 0x10;
            }
            break;
        case 0x10:
            if (self->dif < 2) {
                Hu3DModelPosGet(self->model, &origin);
            } else {
                Hu3DModelPosGet(game->teams[self->grp].mdlC, &origin);
            }
            secondDist = 1000000.0f;
            bestDist = 1000000.0f;
            best = NULL;
            second = NULL;
            bestBody = NULL;
            secondBody = NULL;
            for (body = fn_1_B110(); body; body = fn_1_B138()) {
                if (body->kind != 3) {
                    continue;
                }
                item = body->owner;
                dist = (item->pos.x - origin.x) * (item->pos.x - origin.x)
                    + (item->pos.z - origin.z) * (item->pos.z - origin.z);
                if (item->state == 0) {
                    left = 210 - item->timer;
                    reach = 10.0f * left;
                    if (reach * reach < dist) {
                        continue;
                    }
                } else if (item->state == 1) {
                    left = 15 - item->timer;
                    reach = 10.0f * left;
                    if (reach * reach < dist) {
                        continue;
                    }
                } else {
                    continue;
                }
                if (dist < bestDist) {
                    second = best;
                    best = item;
                    secondDist = bestDist;
                    bestDist = dist;
                    secondBody = bestBody;
                    bestBody = body;
                }
            }
            if (best == NULL) {
                self->aiWait = waitMin[self->dif] + frandmod(waitRand[self->dif]);
                self->aiMode = 0x30;
                break;
            }
            item = best;
            body = bestBody;
            if (second) {
                if (best->value == 1) {
                    if (frandmod(100) < pickSecond[self->dif]) {
                        item = second;
                        body = secondBody;
                    }
                }
                if (second->value == 5) {
                    item = second;
                    body = secondBody;
                }
            }
            dx = item->pos.x - origin.x;
            dz = item->pos.z - origin.z;
            dist = sqrtf(dx * dx + dz * dz);
            self->aiTarget = body;
            if (dist < 75.0f) {
                self->aiMode = 0x40;
                break;
            }
            ang = M744_Angle(dx, dz);
            speed = 5.0f;
            self->aimX = speed * sin(ang);
            self->aimZ = speed * cos(ang);
            self->aiPos = item->pos;
            self->aiWait = dist / speed;
            self->aiMode = 0x20;
            break;
        case 0x20:
            self->aiTimer = 0;
            self->aiMode++;
        case 0x21:
            self->aiTimer++;
            self->stickX = self->aimX;
            self->stickZ = self->aimZ;
            self->state = 2;
            if (self->aiTimer >= self->aiWait) {
                self->aiWait = waitMin[self->dif] + frandmod(waitRand[self->dif]);
                self->aiMode = 0x30;
                break;
            }
            if (fn_1_B0CC(self->aiTarget) == 0) {
                self->aiWait = waitMin[self->dif] + frandmod(waitRand[self->dif]);
                self->aiMode = 0x30;
                break;
            }
            if (self->dif < 2) {
                Hu3DModelPosGet(self->model, &origin);
            } else {
                Hu3DModelPosGet(game->teams[self->grp].mdlC, &origin);
            }
            item = self->aiTarget->owner;
            dist = (item->pos.x - origin.x) * (item->pos.x - origin.x)
                + (item->pos.z - origin.z) * (item->pos.z - origin.z);
            if (dist < 5625.0f) {
                self->aiMode = 0x40;
            }
            break;
        case 0x40:
            self->aiTimer = 0;
            self->aiWait = 90;
            self->aiMode++;
        case 0x41:
            self->aiTimer++;
            if (self->aiTimer >= self->aiWait) {
                self->aiWait = waitMin[self->dif] + frandmod(waitRand[self->dif]);
                self->aiMode = 0x30;
                break;
            }
            if (fn_1_B0CC(self->aiTarget) == 0) {
                self->aiWait = waitMin[self->dif] + frandmod(waitRand[self->dif]);
                self->aiMode = 0x30;
            }
            break;
        case 0x50:
            Hu3DModelPosGet(self->model, &origin);
            dist = 450.0 * sin(M_PI * (0.5f * (frandmod(10001) / 10000.0f)));
            ang = M_PI * (12.0f * frandmod(30)) / 180.0;
            dx = dist * sin(ang) - origin.x;
            dz = dist * cos(ang) - origin.z;
            dist = sqrtf(dx * dx + dz * dz);
            if (dist > 450.0f) {
                dist = 450.0f;
            }
            ang = M744_Angle(dx, dz);
            speed = 5.0f;
            self->aimX = speed * sin(ang);
            self->aimZ = speed * cos(ang);
            self->aiWait = dist / speed;
            self->aiTimer = 0;
            self->aiMode++;
            break;
        case 0x51:
            self->aiTimer++;
            self->stickX = self->aimX;
            self->stickZ = self->aimZ;
            self->state = 2;
            if (self->aiTimer >= self->aiWait) {
                self->aiWait = waitMin[self->dif] + frandmod(waitRand[self->dif]);
                self->aiMode = 0x30;
            }
            break;
        case 0x60:
            self->aiWait = frandmod(5) + 5;
            self->aiTimer = 0;
            self->aiMode++;
        case 0x61:
            self->aiTimer++;
            if (self->aiTimer >= self->aiWait) {
                self->aiMode = 0x10;
            }
            break;
    }
}

void fn_1_7FB8(void)
{
    M744GAME *game = &lbl_1_bss_4;
    s32 i;
    s16 id;
    M744POP *pop;
    s32 *models;
    M744POOL *pool = &game->pool654;

    models = lbl_1_data_28;
    fn_1_C064(pool, 10, sizeof(M744POP));
    for (i = 0; i < 10; i++) {
        pop = fn_1_C25C(pool, i);
        M744_MODEL(id, game->mdl[4], models[4]);
        pop->mdl = id;
        Hu3DModelAttrSet(id, 1);
        Hu3DModelLayerSet(id, 6);
    }
}

s32 fn_1_8080(void *arg)
{
    M744POP *pop = arg;

    Hu3DModelPosSetV(pop->mdl, &pop->team->pos);
    Hu3DModelRotSetV(pop->mdl, &pop->team->rot);
    if (Hu3DMotionEndCheck(pop->mdl)) {
        Hu3DModelAttrSet(pop->mdl, 1);
        return 1;
    }
    return 0;
}

void fn_1_80F4(M744TEAM *team)
{
    M744GAME *game = &lbl_1_bss_4;
    M744POOL *pool = &game->pool654;
    M744POP *pop;
    s32 id;

    id = fn_1_C148(pool);
    if (id != -1) {
        pop = fn_1_C25C(pool, id);
        fn_1_C434(pool, id, fn_1_8080);
        Hu3DModelPosSetV(pop->mdl, &team->pos);
        Hu3DModelRotSetV(pop->mdl, &team->rot);
        Hu3DMotionTimeSet(pop->mdl, 0.0f);
        Hu3DModelAttrReset(pop->mdl, 1);
        pop->team = team;
    }
}

s32 fn_1_81A4(void *arg)
{
    M744GAME *game = arg;
    s16 mdl = game->mdl[10];

    if (Hu3DMotionTimeGet(mdl) >= 180.0) {
        Hu3DMotionStartEndSet(mdl, 180.0f, Hu3DMotionMaxTimeGet(mdl));
        Hu3DModelAttrSet(mdl, 0x40000001);
        return 1;
    }
    return 0;
}
s32 fn_1_8238(void *arg)
{
    M744GAME *game = arg;
    s32 done = 0;
    f32 t;

    switch (game->count) {
        case 0:
            if (Hu3DMotionTimeGet(game->mdl[12]) > 55.0f) {
                Hu3DModelAttrSet(game->mdl[13], 1);
                Hu3DModelAttrSet(game->mdl[10], M744_ATTR_A);
                game->motStart = Hu3DMotionTimeGet(game->mdl[10]);
                HuAudFXPlay(0x659);
                game->count++;
            }
            break;
        case 1:
            game->count2++;
            t = game->count2 / 60.0f;
            Hu3DMotionTimeSet(game->mdl[10], game->motStart + (279.0f - game->motStart) * t);
            if (game->count2 >= 60) {
                done = 1;
            }
            break;
    }
    return done;
}

void fn_1_8378(OMOBJ *obj)
{
    static s32 motionData[6] = { 0xB00000, 0xAA0089, 0xAA008A, 0xAA008B, 0xB00006, 0xB00007 };
    M744PLAYER *player = obj->data;
    s32 i;

    player->no = obj->work[0];
    player->charNo = GwPlayerConf[player->no].charNo;
    player->grp = GwPlayerConf[player->no].grp;
    player->padNo = GwPlayerConf[player->no].padNo;
    player->iscom = GwPlayerConf[player->no].iscom;
    player->dif = GwPlayerConf[player->no].dif;
    player->active = 0;
    player->state = 0;
    player->model = CharModelCreate(player->charNo, 2);
    for (i = 0; i < 6; i++) {
        player->motions[i] = CharMotionCreate(player->charNo, motionData[i]);
    }
    CharMotionSet(player->charNo, player->motions[1]);
    CharModelAttrReset(player->charNo, M744_ATTR_A);
    CharModelAttrSet(player->charNo, 0x40000001);
    CharModelAttrReset(player->charNo, 1);
    CharModelStepSet(player->charNo, 2);
    Hu3DModelLayerSet(player->model, 4);
    CharEffectLayerSet(6);
    Hu3DModelShadowSet(player->model);
    strcpy(player->hookA, CharModelItemHookGet(player->charNo, 2, 3));
    strcpy(player->hookB, CharModelItemHookGet(player->charNo, 2, 2));
    CharMotionDataClose(player->charNo);
    player->aiMode = 0;
    player->stickX = 0.0f;
    player->stickZ = 0.0f;
    obj->objFunc = fn_1_857C;
}

void fn_1_857C(OMOBJ *obj)
{
    M744PLAYER *player = obj->data;
    f32 fx;
    f32 fz;
    s16 pan;
    s16 vol;

    player->stickX = 0.0f;
    player->stickZ = 0.0f;
    fx = player->pos.x / 450.0f;
    pan = 64.0f + 16.0f * fx;
    if (pan < 0x30) {
        pan = 0x30;
    } else if (pan > 0x50) {
        pan = 0x50;
    }
    fz = player->pos.z / 450.0f;
    vol = 116.0f + 12.0f * fz;
    if (vol < 0x68) {
        vol = 0x68;
    } else if (vol > 0x7F) {
        vol = 0x7F;
    }
    CharModelVoicePanSet(player->charNo, pan);
    CharModelVoiceVolSet(player->charNo, vol);
    if (player->active != 0) {
        if (player->iscom != 0) {
            fn_1_8A08(player);
        } else {
            fn_1_8714(player);
        }
    }
    fn_1_9978(player);
}

/* Human control: stick to push vector. */
void fn_1_8714(M744PLAYER *player)
{
    f32 stkX;
    f32 stkY;
    f32 dir;
    f32 ang;
    f32 mag;

    player->state = 0;
    stkX = HuPadStkX[player->padNo];
    stkY = -HuPadStkY[player->padNo];
    mag = stkX * stkX + stkY * stkY;
    if (mag > 0.010000001f) {
        if (stkY == 0.0f) {
            if (stkX >= 0.0f) {
                dir = 1.5707964f;
            } else {
                dir = -1.5707964f;
            }
        } else {
            dir = atan2f(stkX, stkY);
        }
        ang = dir;
        mag = sqrtf(mag) / 56.0f;
        player->stickX += 5.0f * mag * sin(ang);
        player->stickZ += 5.0f * mag * cos(ang);
        if (mag > 0.1f) {
            player->state = 2;
        } else {
            player->state = 1;
        }
    }
}

void fn_1_8A08(M744PLAYER *player)
{
    fn_1_43CC(player);
}

void fn_1_8A30(M744TEAM *team, s32 idx)
{
    f32 tbl[5] = { 70.0f, 50.0f, 50.0f, 60.0f, 60.0f };
    f32 x;
    s32 i;

    team->no = idx;
    if (idx == 0) {
        x = -300.0f;
    } else {
        x = 300.0f;
    }
    team->pos.x = x;
    team->pos.y = 0.0f;
    team->pos.z = 0.0f;
    team->rot.x = 0.0f;
    team->rot.y = 0.0f;
    team->rot.z = 0.0f;
    team->unk1C0 = 0;
    team->score = 0;
    for (i = 4; i >= 0; i--) {
        fn_1_AFB8(&team->slots[i], team, fn_1_918C, fn_1_9448, fn_1_963C, &team->slotPos[i]);
        if (idx == 0) {
            fn_1_B0C0(&team->slots[i], tbl[i], 1);
        } else {
            fn_1_B0C0(&team->slots[i], tbl[i], 2);
        }
        fn_1_B164(&team->slots[i], idx);
        team->slotPos[i] = team->pos;
    }
}
/* Keeps the team's lane slots inside the arena and snaps the two players onto the team model's hooks. */
s32 fn_1_8C0C(void *arg)
{
    M744TEAM *team = arg;
    Vec hookA;
    Vec hookB;
    f32 dist2;
    f32 ang;
    f32 t;
    s32 i;

    for (i = 0; i < 5; i++) {
        dist2 = team->slotPos[i].x * team->slotPos[i].x + team->slotPos[i].z * team->slotPos[i].z;
        if (dist2 > 202500.0f) {
            dist2 = sqrtf(dist2);
            ang = M744_Angle(team->slotPos[i].x, team->slotPos[i].z);
            team->pos.x -= (dist2 - 450.0f) * sin(ang);
            team->pos.z -= (dist2 - 450.0f) * cos(ang);
            Hu3DModelPosSetV(team->mdlC, &team->pos);
        }
    }
    Hu3DModelObjPosGet(team->mdlC, "hook_a", &hookA);
    Hu3DModelObjPosGet(team->mdlC, "hook_b", &hookB);
    Hu3DModelPosSetV(team->members[0]->model, &hookA);
    Hu3DModelPosSetV(team->members[1]->model, &hookB);
    team->members[0]->pos = hookA;
    team->members[1]->pos = hookB;
    team->members[0]->rot = team->rot;
    team->members[1]->rot = team->rot;
    team->members[1]->rot.y += 180.0f;
    Hu3DModelRotSet(team->members[0]->model, 0.0f, team->rot.y, 0.0f);
    Hu3DModelRotSet(team->members[1]->model, 0.0f, 180.0f + team->rot.y, 0.0f);
    t = Hu3DMotionTimeGet(team->mdlE);
    if (team->score >= 20) {
        if (t < 40.0f) {
            t += 1.0f;
            if (t > 40.0f) {
                t = 40.0f;
            }
            Hu3DMotionTimeSet(team->mdlE, t);
        }
    } else if (team->score >= 15) {
        if (t < 30.0f) {
            t += 1.0f;
            if (t > 30.0f) {
                t = 30.0f;
            }
            Hu3DMotionTimeSet(team->mdlE, t);
        }
    } else if (team->score >= 8) {
        if (t < 20.0f) {
            t += 1.0f;
            if (t > 20.0f) {
                t = 20.0f;
            }
            Hu3DMotionTimeSet(team->mdlE, t);
        }
    } else if (team->score > 0) {
        if (t < 10.0f) {
            t += 1.0f;
            if (t > 10.0f) {
                t = 10.0f;
            }
            Hu3DMotionTimeSet(team->mdlE, t);
        }
    }
    return 0;
}

/* Lane slot update: runs once per frame for the first slot and lays out the five slot positions. */
void fn_1_918C(void *arg)
{
    M744TEAM *team = arg;
    M744PLAYER *playerA;
    M744PLAYER *playerB;
    Vec a;
    Vec b;
    f32 dx;
    f32 dz;
    f32 dir;
    f32 ang;

    if (team->unk1C0 == 0) {
        team->unk1C0 = 1;
        playerA = team->members[0];
        playerB = team->members[1];
        Hu3DModelObjPosGet(team->mdlC, "hook_a", &a);
        Hu3DModelObjPosGet(team->mdlC, "hook_b", &b);
        a.x += playerA->stickX;
        a.z += playerA->stickZ;
        b.x += playerB->stickX;
        b.z += playerB->stickZ;
        dz = b.z - a.z;
        dx = b.x - a.x;
        if (dz == 0.0f) {
            if (dx >= 0.0f) {
                dir = 1.5707964f;
            } else {
                dir = -1.5707964f;
            }
        } else {
            dir = atan2f(dx, dz);
        }
        ang = dir;
        team->rot.y = 180.0f * ang / M_PI;
        team->pos.x = 0.5f * (a.x + b.x);
        team->pos.z = 0.5f * (a.z + b.z);
        team->slotPos[0] = team->pos;
        team->slotPos[1] = a;
        team->slotPos[2] = b;
        team->slotPos[3].x = 0.5f * (team->pos.x + a.x);
        team->slotPos[3].z = 0.5f * (team->pos.z + a.z);
        team->slotPos[4].x = 0.5f * (team->pos.x + b.x);
        team->slotPos[4].z = 0.5f * (team->pos.z + b.z);
    }
}

s32 fn_1_9448(void *arg)
{
    M744TEAM *team = arg;
    Vec v;
    Vec hookA;
    Vec hookB;
    Vec posA;
    Vec velA;
    Vec posB;
    Vec velB;
    Vec *pVelA;
    Vec *pPosA;
    Vec *pVelB;
    Vec *pPosB;
    f32 speed2;

    if (team->unk1C0 == 1) {
        team->pos = team->slotPos[0];
        Hu3DModelRotSetV(team->mdlC, &team->rot);
        Hu3DModelPosSetV(team->mdlC, &team->pos);
        team->unk1C0 = 0;
        v = team->slots[0].vel;
        speed2 = v.x * v.x + v.z * v.z;
        team->members[0]->moving = 0;
        team->members[1]->moving = 0;
        if (speed2 > 0.0001f) {
            v.x *= -0.3f;
            v.z *= -0.3f;
            Hu3DModelObjPosGet(team->mdlC, "hook_a", &hookA);
            Hu3DModelObjPosGet(team->mdlC, "hook_b", &hookB);
            velA = v;
            pVelA = &velA;
            posA = hookA;
            pPosA = &posA;
            fn_1_D250(&team->members[0]->emitter, pPosA, pVelA);
            velB = v;
            pVelB = &velB;
            posB = hookB;
            pPosB = &posB;
            fn_1_D250(&team->members[1]->emitter, pPosB, pVelB);
            team->members[0]->moving = 1;
            team->members[1]->moving = 1;
        }
    }
    return 0;
}

void fn_1_963C(M744BODY *self, M744BODY *other, f32 overlap)
{
    M744TEAM *team = self->owner;
    f32 ang;
    s32 i;

    switch (other->kind) {
        case 1:
            if (self->kind == 2) {
                f32 dx;
                f32 dz;
                f32 dir;

                dz = other->pos->z - self->pos->z;
                dx = other->pos->x - self->pos->x;
                if (dz == 0.0f) {
                    if (dx >= 0.0f) {
                        dir = 1.5707964f;
                    } else {
                        dir = -1.5707964f;
                    }
                } else {
                    dir = atan2f(dx, dz);
                }
                ang = dir;
                for (i = 0; i < 5; i++) {
                    team->slots[i].vel.x -= 0.5f * overlap * sin(ang);
                    team->slots[i].vel.z -= 0.5f * overlap * cos(ang);
                }
            }
            break;
        case 2:
            if (self->kind == 1) {
                f32 dx;
                f32 dz;
                f32 dir;

                dz = other->pos->z - self->pos->z;
                dx = other->pos->x - self->pos->x;
                if (dz == 0.0f) {
                    if (dx >= 0.0f) {
                        dir = 1.5707964f;
                    } else {
                        dir = -1.5707964f;
                    }
                } else {
                    dir = atan2f(dx, dz);
                }
                ang = dir;
                for (i = 0; i < 5; i++) {
                    team->slots[i].vel.x -= 0.5f * overlap * sin(ang);
                    team->slots[i].vel.z -= 0.5f * overlap * cos(ang);
                }
            }
            break;
        case 3:
            break;
    }
}

/* Switches the character motion by pose and spawns the footstep rings on the stepping frames. */
void fn_1_9978(M744PLAYER *player)
{
    f32 stepA[30] = { 10.0f, 32.0f, 10.0f, 32.0f, 10.0f, 32.0f, 10.0f, 32.0f, 10.0f, 32.0f, 10.0f, 32.0f, 10.0f, 32.0f,
        10.0f, 32.0f, 10.0f, 32.0f, 10.0f, 32.0f, 10.0f, 32.0f, 10.0f, 32.0f, 10.0f, 32.0f, 10.0f, 32.0f, 10.0f,
        32.0f };
    f32 stepB[30] = { 15.0f, 31.0f, 15.0f, 31.0f, 15.0f, 31.0f, 15.0f, 31.0f, 15.0f, 31.0f, 15.0f, 31.0f, 15.0f, 31.0f,
        15.0f, 31.0f, 15.0f, 31.0f, 15.0f, 31.0f, 15.0f, 31.0f, 15.0f, 31.0f, 15.0f, 31.0f, 15.0f, 31.0f, 15.0f,
        31.0f };
    Vec hook;
    Vec p;
    Vec q;
    Vec r;
    Vec s;
    Vec u;
    Vec w;
    Vec *pp;
    Vec *pq;
    Vec *pr;
    Vec *ps;
    Vec *pu;
    Vec *pw;
    s16 motion;
    f32 t;
    s32 i;

    motion = Hu3DMotionIDGet(player->model);
    switch (player->state) {
        case 0:
            if (motion != player->motions[1] && player->motions[1] != Hu3DMotionShiftIDGet(player->model)) {
                CharMotionShiftSet(player->charNo, player->motions[1], 0.0f, 10.0f, 0x40000001);
            }
            break;
        case 1:
            if (motion != player->motions[2] && player->motions[2] != Hu3DMotionShiftIDGet(player->model)) {
                CharMotionShiftSet(player->charNo, player->motions[2], 0.0f, 10.0f, 0x40000001);
            }
            break;
        case 2:
            if (motion != player->motions[3] && player->motions[3] != Hu3DMotionShiftIDGet(player->model)) {
                CharMotionShiftSet(player->charNo, player->motions[3], 0.0f, 10.0f, 0x40000001);
            }
            break;
    }
    if (player->charNo != 8) {
        if (motion == player->motions[2]) {
            t = Hu3DMotionTimeGet(player->model);
            if (t >= stepA[player->charNo * 2] && t < 1.0f + stepA[player->charNo * 2]) {
                Hu3DModelObjPosGet(player->model, player->hookB, &hook);
                p = hook;
                pp = &p;
                fn_1_525C(pp, player->rot.y, player->charNo);
            }
            if (t >= stepA[player->charNo * 2 + 1] && t < 1.0f + stepA[player->charNo * 2 + 1]) {
                Hu3DModelObjPosGet(player->model, player->hookA, &hook);
                q = hook;
                pq = &q;
                fn_1_525C(pq, player->rot.y, player->charNo);
            }
        }
        if (motion == player->motions[3]) {
            t = Hu3DMotionTimeGet(player->model);
            if (t >= stepB[player->charNo * 2] && t < 1.0f + stepB[player->charNo * 2]) {
                Hu3DModelObjPosGet(player->model, player->hookB, &hook);
                r = hook;
                pr = &r;
                fn_1_525C(pr, player->rot.y, player->charNo);
            }
            if (t >= stepB[player->charNo * 2 + 1] && t < 1.0f + stepB[player->charNo * 2 + 1]) {
                Hu3DModelObjPosGet(player->model, player->hookA, &hook);
                s = hook;
                ps = &s;
                fn_1_525C(ps, player->rot.y, player->charNo);
            }
        }
        if (motion == player->motions[1] && player->moving != 0) {
            t = Hu3DMotionTimeGet(player->model);
            for (i = 0; i < 6; i++) {
                if (t >= 10.0f * i && t < 1.0f + 10.0f * i) {
                    Hu3DModelObjPosGet(player->model, player->hookB, &hook);
                    u = hook;
                    pu = &u;
                    fn_1_525C(pu, player->rot.y, player->charNo);
                    Hu3DModelObjPosGet(player->model, player->hookA, &hook);
                    w = hook;
                    pw = &w;
                    fn_1_525C(pw, player->rot.y, player->charNo);
                    break;
                }
            }
        }
    }
}

/* Spawn schedule: sched[] holds 36 slots (0 none, 1 coin, 2 big coin) released at fixed times. */
void fn_1_6224(void)
{
    M744GAME *game = &lbl_1_bss_4;
    f32 time;

    if (game->unk4C2 < 10) {
        time = game->unk4C2 * 600 / 10;
        if (game->timer >= time) {
            switch (game->sched[game->unk4C2]) {
                case 1:
                    fn_1_2764();
                    break;
                case 2:
                    fn_1_2BFC();
                    break;
            }
            game->unk4C2++;
        }
    } else if (game->unk4C2 < 23) {
        time = (game->unk4C2 - 10) * 600 / 13;
        if (game->timer >= 600.0f + time) {
            switch (game->sched[game->unk4C2]) {
                case 1:
                    fn_1_2764();
                    break;
                case 2:
                    fn_1_2BFC();
                    break;
            }
            game->unk4C2++;
        }
    } else if (game->unk4C2 < 36) {
        time = (game->unk4C2 - 23) * 420 / 13;
        if (game->timer >= 600.0f + (600.0f + time)) {
            switch (game->sched[game->unk4C2]) {
                case 1:
                    fn_1_2764();
                    break;
                case 2:
                    fn_1_2BFC();
                    break;
            }
            game->unk4C2++;
        }
    }
}

#pragma dont_inline on
/*
 * Natural cubic spline setup over n knots t[] with 3D points pts[]. Writes the second derivatives to coef[].
 * Not called by anything in this REL.
 */
void fn_1_9F00(f32 *t, Vec *pts, Vec *coef, s32 n)
{
    f32 *h = HuMemDirectMallocNum(HEAP_SYSTEM, n * sizeof(f32), HU_MEMNUM_OVL);
    Vec *b = HuMemDirectMallocNum(HEAP_SYSTEM, n * sizeof(Vec), HU_MEMNUM_OVL);
    s32 i;
    Vec q;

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
        q.x = h[i] / b[i].x;
        q.y = h[i] / b[i].y;
        q.z = h[i] / b[i].z;
        coef[i + 1].x = (b[i + 2].x - b[i + 1].x) - q.x * coef[i].x;
        coef[i + 1].y = (b[i + 2].y - b[i + 1].y) - q.y * coef[i].y;
        coef[i + 1].z = (b[i + 2].z - b[i + 1].z) - q.z * coef[i].z;
        b[i + 1].x = 2.0f * (t[i + 2] - t[i]) - q.x * h[i];
        b[i + 1].y = 2.0f * (t[i + 2] - t[i]) - q.y * h[i];
        b[i + 1].z = 2.0f * (t[i + 2] - t[i]) - q.z * h[i];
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

/* Evaluates the spline of fn_1_9F00 at x. */
Vec fn_1_A52C(f32 x, f32 *t, Vec *pts, Vec *coef, s32 n)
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

/* Lerp between two points. */
Vec fn_1_A824(f32 t, Vec *a, Vec *b)
{
    Vec out;

    out.x = a->x + t * (b->x - a->x);
    out.y = a->y + t * (b->y - a->y);
    out.z = a->z + t * (b->z - a->z);
    return out;
}

/* a / b as a float. */
f32 fn_1_A89C(s32 a, s32 b)
{
    return (f32)a / (f32)b;
}

/* 1 - cos(quarter turn * a/b). */
f32 fn_1_A8F4(s32 a, s32 b)
{
    return 1.0 - cos(M_PI * (0.5f * a) / b);
}

/* sin(quarter turn * a/b). */
f32 fn_1_A9A4(s32 a, s32 b)
{
    return sin(M_PI * (0.5f * a) / b);
}

/* Smooth step: 1 - (1 + cos(pi * a/b)) / 2. */
f32 fn_1_AA44(s32 a, s32 b)
{
    return 1.0 - 0.5 * (1.0 + cos(M_PI * a / b));
}

/* Lerp x and z between a and b at t; y goes through (0, a.y), (mid, midY), (1, b.y) as a parabola. */
Vec fn_1_AB04(f32 t, f32 mid, f32 midY, Vec *a, Vec *b)
{
    Vec knot = { 0.0f, 0.5f, 1.0f };
    f32 y[3];
    Vec out;

    knot.y = mid;
    y[0] = a->y;
    y[1] = midY;
    y[2] = b->y;
    out.x = a->x + t * (b->x - a->x);
    out.z = a->z + t * (b->z - a->z);
    out.y = y[2] * ((t - knot.x) / (knot.z - knot.x)) * ((t - knot.y) / (knot.z - knot.y))
        + (y[0] * ((t - knot.y) / (knot.x - knot.y)) * ((t - knot.z) / (knot.x - knot.z))
            + y[1] * ((t - knot.x) / (knot.y - knot.x)) * ((t - knot.z) / (knot.y - knot.z)));
    return out;
}

#pragma dont_inline reset

void fn_1_AC58(void)
{
    lbl_1_bss_678 = NULL;
    lbl_1_bss_670 = 0;
}

/* Moves every body, resolves circle overlaps in the XZ plane, then drops bodies whose check callback says done. */
void fn_1_AC7C(void)
{
    M744BODY *a;
    M744BODY *b;
    M744BODY *next;
    s32 count = 0;
    s32 i;
    s32 j;
    f32 radius;
    f32 dx;
    f32 dz;
    f32 dist2;
    f32 dist;

    for (a = lbl_1_bss_678; a; a = a->next, count++) {
        a->last = *a->pos;
        a->update(a->owner);
        a->vel.x = a->pos->x - a->last.x;
        a->vel.z = a->pos->z - a->last.z;
    }
    lbl_1_bss_670 = count;
    a = lbl_1_bss_678;
    for (i = 0; i < count - 1; i++, a = a->next) {
        if (a->flags & 1) {
            continue;
        }
        b = a->next;
        for (j = i + 1; j < count; j++, b = b->next) {
            if (b->flags & 1) {
                continue;
            }
            if (a->group != -1 && a->group == b->group) {
                continue;
            }
            radius = a->radius + b->radius;
            dx = b->pos->x - a->pos->x;
            dz = b->pos->z - a->pos->z;
            dist2 = dx * dx + dz * dz;
            if (dist2 < radius * radius) {
                dist = sqrtf(dist2);
                a->hit(a, b, radius - dist);
                b->hit(b, a, radius - dist);
            }
        }
    }
    for (a = lbl_1_bss_678; a; a = next) {
        next = a->next;
        a->pos->x = a->last.x + a->vel.x;
        a->pos->z = a->last.z + a->vel.z;
        if (a->check(a->owner) != 0) {
            fn_1_B078(a);
        }
    }
}

void fn_1_AFB8(M744BODY *body, void *owner, M744BODYFUNC update, M744BODYCHK check, M744BODYHIT hit, Vec *pos)
{
    body->next = lbl_1_bss_678;
    body->prev = NULL;
    lbl_1_bss_678 = body;
    if (body->next) {
        body->next->prev = body;
    }
    body->owner = owner;
    body->update = update;
    body->check = check;
    body->hit = hit;
    body->pos = pos;
    body->last = *pos;
    body->flags = 0;
    body->kind = 0;
    body->vel.x = 0.0f;
    body->vel.y = 0.0f;
    body->vel.z = 0.0f;
    body->radius = 1.0f;
    body->group = -1;
}

void fn_1_B078(M744BODY *body)
{
    if (body->prev) {
        body->prev->next = body->next;
    } else {
        lbl_1_bss_678 = body->next;
    }
    if (body->next) {
        body->next->prev = body->prev;
    }
}

void fn_1_B0C0(M744BODY *body, f32 radius, s32 kind)
{
    body->radius = radius;
    body->kind = kind;
}

s32 fn_1_B0CC(M744BODY *body)
{
    M744BODY *p;

    for (p = lbl_1_bss_678; p; p = p->next) {
        if (p == body) {
            return 1;
        }
    }
    return 0;
}

M744BODY *fn_1_B110(void)
{
    lbl_1_bss_674 = lbl_1_bss_678;
    return lbl_1_bss_674;
}

M744BODY *fn_1_B138(void)
{
    lbl_1_bss_674 = lbl_1_bss_674->next;
    return lbl_1_bss_674;
}

void fn_1_B164(M744BODY *body, s32 group)
{
    body->group = group;
}

void fn_1_B16C(OMOBJMAN *objman, s32 prio)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_684[i].flags = 0;
    }
    lbl_1_bss_680 = omAddObjEx(objman, prio, 0, 0, -1, fn_1_BB38);
}

s32 fn_1_B1F4(s32 idx, Vec *pos, Vec *target)
{
    M744CAM *cam = &lbl_1_bss_684[idx];
    Vec posCopy;
    Vec targetCopy;
    Vec *pPos;
    Vec *pTarget;

    if (cam->flags & 4) {
        return -1;
    }
    memset(cam, 0, sizeof(M744CAM));
    cam->camBit = (u16)(1 << idx);
    Hu3DCameraCreate(cam->camBit);
    Hu3DCameraScissorSet(cam->camBit, 0, 0, 640, 480);
    Hu3DCameraViewportSet(cam->camBit, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    posCopy = *pos;
    pPos = &posCopy;
    fn_1_B36C(idx, pPos);
    targetCopy = *target;
    pTarget = &targetCopy;
    fn_1_B488(idx, pTarget);
    fn_1_B72C(idx);
    fn_1_BA08(idx);
    cam->flags = 0;
    fn_1_BAF8(idx, 4);
    cam->func = NULL;
    cam->arg = 0;
    return idx;
}

void fn_1_B36C(s32 idx, Vec *pos)
{
    lbl_1_bss_684[idx].pos = *pos;
    fn_1_BAF8(idx, 2);
}

void fn_1_B3D4(s32 idx, f32 x, f32 y, f32 z)
{
    lbl_1_bss_684[idx].pos.x = x;
    lbl_1_bss_684[idx].pos.y = y;
    lbl_1_bss_684[idx].pos.z = z;
    fn_1_BAF8(idx, 2);
}

void fn_1_B45C(Vec *out, s32 idx)
{
    *out = lbl_1_bss_684[idx].pos;
}

void fn_1_B488(s32 idx, Vec *target)
{
    lbl_1_bss_684[idx].target = *target;
    fn_1_BAF8(idx, 2);
}

void fn_1_B4F0(s32 idx, f32 x, f32 y, f32 z)
{
    lbl_1_bss_684[idx].target.x = x;
    lbl_1_bss_684[idx].target.y = y;
    lbl_1_bss_684[idx].target.z = z;
    fn_1_BAF8(idx, 2);
}

void fn_1_B578(Vec *out, s32 idx)
{
    *out = lbl_1_bss_684[idx].target;
}

/* Rebuilds the camera position from distance and angles around the target. */
void fn_1_B5A4(s32 idx)
{
    M744CAM *cam = &lbl_1_bss_684[idx];

    cam->pos.x = cam->target.x + cam->dist * cos(M_PI * cam->rotX / 180.0) * sin(M_PI * cam->rotY / 180.0);
    cam->pos.y = cam->target.y + cam->dist * sin(M_PI * cam->rotX / 180.0);
    cam->pos.z = cam->target.z + cam->dist * cos(M_PI * cam->rotX / 180.0) * cos(M_PI * cam->rotY / 180.0);
    fn_1_BB18(idx, 1);
    fn_1_BAF8(idx, 2);
}

/* Derives distance and angles from the position and target. */
void fn_1_B72C(s32 idx)
{
    M744CAM *cam = &lbl_1_bss_684[idx];
    Vec dir;
    Vec axisX = { 1.0f, 0.0f, 0.0f };
    Vec axisY = { 0.0f, 1.0f, 0.0f };

    dir.x = cam->target.x - cam->pos.x;
    dir.y = cam->target.y - cam->pos.y;
    dir.z = cam->target.z - cam->pos.z;
    cam->dist = sqrtf(dir.z * dir.z + (dir.x * dir.x + dir.y * dir.y));
    PSVECNormalize(&dir, &dir);
    cam->rotX = 180.0f * acosf(PSVECDotProduct(&axisY, &dir)) / M_PI - 90.0;
    cam->rotY = 180.0f * acosf(PSVECDotProduct(&axisX, &dir)) / M_PI - 90.0;
}

/* Builds the camera basis and pushes it to the engine. */
void fn_1_BA08(s32 idx)
{
    M744CAM *cam = &lbl_1_bss_684[idx];
    Vec dir;
    Vec right;
    Vec worldUp = { 0.0f, 1.0f, 0.0f };

    PSVECSubtract(&cam->pos, &cam->target, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECCrossProduct(&worldUp, &dir, &right);
    PSVECNormalize(&right, &right);
    PSVECCrossProduct(&dir, &right, &cam->up);
    PSVECNormalize(&cam->up, &cam->up);
    Hu3DCameraPosSet(cam->camBit, cam->pos.x, cam->pos.y, cam->pos.z, cam->up.x, cam->up.y, cam->up.z,
        cam->target.x, cam->target.y, cam->target.z);
    fn_1_BB18(idx, 2);
}

void fn_1_BAF8(s32 idx, u32 mask)
{
    lbl_1_bss_684[idx].flags |= mask;
}

void fn_1_BB18(s32 idx, u32 mask)
{
    lbl_1_bss_684[idx].flags &= ~mask;
}

void fn_1_BB38(OMOBJ *obj)
{
    M744CAM *cam = lbl_1_bss_684;
    s32 i;

    for (i = 0; i < 4; i++, cam++) {
        if (!(cam->flags & 4)) {
            continue;
        }
        if (cam->flags & 8) {
            cam->elapsed++;
            cam->func(i, cam->elapsed, cam->total, cam->arg);
            if (cam->elapsed >= cam->total) {
                if (cam->flags & 0x10) {
                    cam->elapsed = 0;
                } else {
                    lbl_1_bss_684[i].flags &= ~8;
                }
            }
        }
        if (cam->flags & 1) {
            M744CAM *c = &lbl_1_bss_684[i];
            c->pos.x = c->target.x + c->dist * cos(M_PI * c->rotX / 180.0) * sin(M_PI * c->rotY / 180.0);
            c->pos.y = c->target.y + c->dist * sin(M_PI * c->rotX / 180.0);
            c->pos.z = c->target.z + c->dist * cos(M_PI * c->rotX / 180.0) * cos(M_PI * c->rotY / 180.0);
            lbl_1_bss_684[i].flags &= ~1;
            lbl_1_bss_684[i].flags |= 2;
        }
        if (cam->flags & 2) {
            M744CAM *c = &lbl_1_bss_684[i];
            Vec worldUp = { 0.0f, 1.0f, 0.0f };
            Vec right;
            Vec dir;
            PSVECSubtract(&c->pos, &c->target, &dir);
            PSVECNormalize(&dir, &dir);
            PSVECCrossProduct(&worldUp, &dir, &right);
            PSVECNormalize(&right, &right);
            PSVECCrossProduct(&dir, &right, &c->up);
            PSVECNormalize(&c->up, &c->up);
            Hu3DCameraPosSet(c->camBit, c->pos.x, c->pos.y, c->pos.z, c->up.x, c->up.y, c->up.z, c->target.x,
                c->target.y, c->target.z);
            lbl_1_bss_684[i].flags &= ~2;
        }
    }
}

f32 fn_1_BE8C(s32 idx)
{
    return lbl_1_bss_684[idx].dist;
}

void fn_1_BEA4(s32 idx, f32 value)
{
    lbl_1_bss_684[idx].dist = value;
    lbl_1_bss_684[idx].flags |= 1;
}

f32 fn_1_BED8(s32 idx)
{
    return lbl_1_bss_684[idx].rotX;
}

void fn_1_BEF0(s32 idx, f32 value)
{
    lbl_1_bss_684[idx].rotX = value;
    lbl_1_bss_684[idx].flags |= 1;
}

f32 fn_1_BF24(s32 idx)
{
    return lbl_1_bss_684[idx].rotY;
}

void fn_1_BF3C(s32 idx, f32 value)
{
    lbl_1_bss_684[idx].rotY = value;
    lbl_1_bss_684[idx].flags |= 1;
}

void fn_1_BF70(s32 idx, f32 fov, f32 near, f32 far, f32 aspect)
{
    M744CAM *cam = &lbl_1_bss_684[idx];

    Hu3DCameraPerspectiveSet(cam->camBit, fov, near, far, aspect);
}

s32 fn_1_BFD4(s32 idx)
{
    M744CAM *cam = &lbl_1_bss_684[idx];

    return cam->camBit;
}

void fn_1_BFFC(s32 idx, s32 total, void (*func)(s32, s32, s32, s32), s32 arg)
{
    M744CAM *cam = &lbl_1_bss_684[idx];

    cam->func = func;
    cam->elapsed = 0;
    cam->total = total;
    cam->arg = arg;
    cam->flags |= 8;
}

s32 fn_1_C040(s32 idx)
{
    return (lbl_1_bss_684[idx].flags & 8) == 0;
}

void fn_1_C064(M744POOL *pool, s32 count, s32 size)
{
    M744POOLNODE *node = HuMemDirectMallocNum(HEAP_SYSTEM, count * sizeof(M744POOLNODE), HU_MEMNUM_OVL);
    s32 i;

    pool->base = node;
    pool->freeHead = node;
    pool->activeHead = NULL;
    pool->count = count;
    for (i = 0; i < count - 1; i++, node++) {
        node->pool = pool;
        node->prev = NULL;
        node->next = node + 1;
        node->data = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
        node->func = NULL;
        node->id = i;
    }
    node->pool = pool;
    node->prev = NULL;
    node->next = NULL;
    node->data = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    node->func = NULL;
    node->id = i;
}

/* Takes a node from the free list and puts it on the active list; returns its id or -1. */
s32 fn_1_C148(M744POOL *pool)
{
    M744POOLNODE *node = pool->freeHead;

    if (node == NULL) {
        return -1;
    }
    pool->freeHead = node->next;
    node->next = pool->activeHead;
    if (node->next) {
        node->next->prev = node;
    }
    node->func = NULL;
    pool->activeHead = node;
    return node->id;
}

void fn_1_C1A8(M744POOL *pool, s32 id)
{
    if (id != -1) {
        fn_1_C1F4(&pool->base[id]);
    }
}

void fn_1_C1F4(M744POOLNODE *node)
{
    M744POOL *pool = node->pool;

    if (node->prev) {
        node->prev->next = node->next;
    } else {
        pool->activeHead = node->next;
    }
    if (node->next) {
        node->next->prev = node->prev;
    }
    node->prev = NULL;
    node->next = pool->freeHead;
    pool->freeHead = node;
}

void *fn_1_C25C(M744POOL *pool, s32 id)
{
    if (id == -1) {
        return NULL;
    }
    return pool->base[id].data;
}

s32 fn_1_C280(M744POOL *pool, s32 id)
{
    M744POOLNODE *node;

    for (node = pool->activeHead; node; node = node->next) {
        if (node->id == id) {
            return 1;
        }
    }
    return 0;
}

s32 fn_1_C2C0(M744POOL *pool)
{
    M744POOLNODE *node = pool->activeHead;
    s32 count = 0;

    while (node) {
        count++;
        node = node->next;
    }
    return count;
}

void fn_1_C2FC(M744POOL *pool)
{
    M744POOLNODE *node = pool->base;
    s32 i;

    for (i = 0; i < pool->count; i++, node++) {
        HuMemDirectFree(node->data);
    }
    HuMemDirectFree(pool->base);
}

/* Runs the callback of every active node; a nonzero result returns the node to the free list. */
void fn_1_C364(M744POOL *pool)
{
    M744POOLNODE *node;
    M744POOLNODE *next;

    for (node = pool->activeHead; node; node = next) {
        next = node->next;
        if (node->func && node->func(node->data) != 0) {
            fn_1_C1F4(node);
        }
    }
}

void fn_1_C434(M744POOL *pool, s32 id, s32 (*func)(void *))
{
    if (id != -1) {
        pool->base[id].func = func;
    }
}

void *fn_1_C450(M744POOL *pool)
{
    lbl_1_bss_7A8 = pool->activeHead;
    if (lbl_1_bss_7A8 == NULL) {
        return NULL;
    }
    return lbl_1_bss_7A8->data;
}

void *fn_1_C494(void)
{
    lbl_1_bss_7A8 = lbl_1_bss_7A8->next;
    if (lbl_1_bss_7A8 == NULL) {
        return NULL;
    }
    return lbl_1_bss_7A8->data;
}

void fn_1_C4E4(s32 count)
{
    M744TASK *node;
    s32 i;

    lbl_1_bss_7BC = HuMemDirectMallocNum(HEAP_SYSTEM, count * sizeof(M744TASK), HU_MEMNUM_OVL);
    lbl_1_bss_7B0 = lbl_1_bss_7BC;
    lbl_1_bss_7B8 = NULL;
    lbl_1_bss_7B4 = NULL;
    node = lbl_1_bss_7BC;
    for (i = 0; i < count - 1; i++, node++) {
        node->prev = NULL;
        node->next = node + 1;
        node->func = NULL;
        node->arg = NULL;
        node->id = i;
    }
    node->prev = NULL;
    node->next = NULL;
    node->func = NULL;
    node->arg = NULL;
    node->id = i;
}

/* Queues a task on the tail of the active list; returns its id or -1 when the pool is empty. */
s32 fn_1_C5E0(s32 (*func)(void *), void *arg)
{
    M744TASK *node = lbl_1_bss_7B0;

    if (node == NULL) {
        return -1;
    }
    lbl_1_bss_7B0 = node->next;
    if (lbl_1_bss_7B8 == NULL) {
        lbl_1_bss_7B8 = node;
    }
    node->prev = lbl_1_bss_7B4;
    if (lbl_1_bss_7B4) {
        lbl_1_bss_7B4->next = node;
    }
    lbl_1_bss_7B4 = node;
    node->next = NULL;
    node->func = func;
    node->arg = arg;
    return node->id;
}

void fn_1_C69C(s32 id)
{
    if (id != -1) {
        fn_1_C6E4(&lbl_1_bss_7BC[id]);
    }
}

void fn_1_C6E4(M744TASK *node)
{
    if (node->prev) {
        node->prev->next = node->next;
    } else {
        lbl_1_bss_7B8 = node->next;
    }
    if (node->next) {
        node->next->prev = node->prev;
    } else {
        lbl_1_bss_7B4 = node->prev;
    }
    node->prev = NULL;
    node->next = lbl_1_bss_7B0;
    lbl_1_bss_7B0 = node;
    node->func = NULL;
    node->arg = NULL;
}

/* Runs every queued task once per frame; a nonzero result removes the task. */
void fn_1_C774(void)
{
    M744TASK *node;
    M744TASK *next;

    for (node = lbl_1_bss_7B8; node; node = next) {
        next = node->next;
        if (node->func && node->func(node->arg) != 0) {
            fn_1_C6E4(node);
        }
    }
}

void fn_1_C870(void)
{
    HuMemDirectFree(lbl_1_bss_7BC);
}

s16 fn_1_C89C(M744EMITTER *em, ANIMDATA *anim)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s32 i;

    em->model = Hu3DParticleCreate(anim, 30);
    particle = Hu3DData[em->model].hookData;
    particle->work = em;
    data = particle->data;
    for (i = 0; i < 30; i++, data++) {
        data->scale = 0.0f;
        data->time = 0;
        data->parManId = 0;
    }
    particle->dataCnt = 0;
    particle->emitCnt = 0;
    em->f4[0] = 0.0f;
    em->f4[1] = 0.0f;
    em->f4[2] = 0.0f;
    em->f4[3] = 0.0f;
    em->f4[4] = 0.0f;
    em->f4[5] = 0.0f;
    em->on = 0;
    em->rnd = frandmod(12);
    em->unk1E = 0;
    Hu3DParticleHookSet(em->model, fn_1_CAA0);
    Hu3DParticleBlendModeSet(em->model, 1);
    Hu3DParticleColSet(em->model, 255, 255, 255);
    Hu3DModelAttrSet(em->model, 1);
    Hu3DModelPosSet(em->model, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(em->model, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(em->model, 1.0f, 1.0f, 1.0f);
    return em->model;
}

void fn_1_CAA0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M744EMITTER *em = particle->work;
    HU3D_PARTICLE_DATA *data;
    f32 ang;
    f32 t;
    f32 spread;
    s32 alpha;
    s32 i;

    if (em->on != 0) {
        em->unk1E++;
        if (em->unk1E > 2) {
            em->unk1E = 0;
            data = particle->data;
            for (i = 0; i < 30; i++, data++) {
                if (data->time == 0) {
                    data->parManId = 0;
                    data->pos.x = 0.0f;
                    data->pos.y = 0.0f;
                    data->pos.z = 0.0f;
                    data->time = 1;
                    data->scale = 100.0f;
                    em->rnd = 1 + frandmod(4) + em->rnd;
                    if (em->rnd >= 12) {
                        em->rnd -= 12;
                    }
                    spread = 0.5f + 0.1f * (frandmod(10001) / 10000.0f);
                    ang = M_PI * (30.0f * em->rnd) / 180.0;
                    data->vel.x = spread * sin(ang);
                    data->vel.z = spread * cos(ang);
                    data->vel.y = 7.0f + frandmod(10001) / 10000.0f;
                    data->pos.x = 5.0 * sin(ang);
                    data->pos.z = 5.0 * cos(ang);
                    break;
                }
            }
        }
    }
    data = particle->data;
    for (i = 0; i < 30; i++, data++) {
        if (data->time != 0) {
            data->parManId++;
            t = fn_1_A8F4(data->parManId, 15);
            data->scale = 100.0f + -75.0f * t;
            data->pos.x += data->vel.x;
            data->pos.y += data->vel.y;
            data->pos.z += data->vel.z;
            alpha = 255.0f * (1.0f - t);
            if (alpha > 255) {
                alpha = 255;
            }
            if (alpha < 0) {
                alpha = 0;
            }
            data->color.a = alpha;
            if (data->parManId >= 15) {
                data->scale = 0.0f;
                data->time = 0;
            }
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

s16 fn_1_CE68(M744EMITTER *em)
{
    return em->model;
}

void fn_1_CE70(M744EMITTER *em, s16 on)
{
    em->on = on;
}

s16 fn_1_CE78(M744EMITTER *em, ANIMDATA *anim)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s32 i;

    em->model = Hu3DParticleCreate(anim, 60);
    particle = Hu3DData[em->model].hookData;
    particle->work = em;
    data = particle->data;
    for (i = 0; i < 60; i++, data++) {
        data->scale = 0.0f;
        data->time = 0;
        data->parManId = 0;
    }
    particle->dataCnt = 0;
    particle->emitCnt = 0;
    em->f4[0] = 0.0f;
    em->f4[1] = 0.0f;
    em->f4[2] = 0.0f;
    em->f4[3] = 0.0f;
    em->f4[4] = 0.0f;
    em->f4[5] = 0.0f;
    Hu3DParticleHookSet(em->model, fn_1_D04C);
    Hu3DParticleBlendModeSet(em->model, 0);
    Hu3DParticleColSet(em->model, 255, 255, 255);
    Hu3DModelPosSet(em->model, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(em->model, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(em->model, 1.0f, 1.0f, 1.0f);
    // MATCH HACK
}

void fn_1_D04C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M744EMITTER *em = particle->work;
    HU3D_PARTICLE_DATA *data;
    f32 t;
    s32 alpha;
    s32 i;

    data = particle->data;
    for (i = 0; i < 60; i++, data++) {
        if (data->time != 0) {
            data->parManId++;
            t = fn_1_A9A4(data->parManId, 60);
            data->scale = 50.0f + 25.0f * t;
            data->pos.x += data->vel.x;
            data->pos.y += data->vel.y;
            data->pos.z += data->vel.z;
            data->vel.x *= 0.99f;
            data->vel.y *= 0.99f;
            data->vel.z *= 0.99f;
            alpha = 255.0f * (1.0f - t);
            if (alpha > 255) {
                alpha = 255;
            }
            if (alpha < 0) {
                alpha = 0;
            }
            data->color.a = alpha;
            data->zRot += 0.01f;
            while (data->zRot > 180.0f) {
                data->zRot -= 360.0f;
            }
            if (data->parManId >= 60) {
                data->scale = 0.0f;
                data->time = 0;
            }
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Spawns one dust puff at pos with the given velocity every 7th call. */
void fn_1_D250(M744EMITTER *em, Vec *pos, Vec *vel)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    f32 radius;
    f32 ang;
    s32 j;
    s32 i;

    em->rnd++;
    if (em->rnd > 6) {
        em->rnd = 0;
        particle = Hu3DData[em->model].hookData;
        data = particle->data;
        for (i = 0; i < 1; i++) {
            for (j = 0; j < 60; j++, data++) {
                if (data->time == 0) {
                    data->time = 1;
                    data->parManId = 0;
                    data->pos = *pos;
                    radius = 25.0 * sin(M_PI * (frandmod(10001) / 10000.0f));
                    ang = M_PI * (2.0f * (frandmod(10001) / 10000.0f));
                    data->pos.x += radius * sin(ang);
                    data->pos.y = 10.0f;
                    data->pos.z += radius * cos(ang);
                    data->scale = 50.0f;
                    data->vel = *vel;
                    data->zRot = 360.0f * (frandmod(10001) / 10000.0f);
                    break;
                }
            }
        }
    }
}

s16 fn_1_D4D0(M744ENT *ent, ANIMDATA *anim)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s32 i;

    ent->model = Hu3DParticleCreate(anim, 0x400);
    particle = Hu3DData[ent->model].hookData;
    particle->work = ent;
    data = particle->data;
    for (i = 0; i < 0x400; i++, data++) {
        data->scale = 0.0f;
        data->time = 0;
        data->parManId = 0;
    }
    particle->dataCnt = 0;
    particle->emitCnt = 0;
    ent->f8[0] = 0.0f;
    ent->f8[1] = 0.0f;
    ent->f8[2] = 0.0f;
    ent->f8[3] = 0.0f;
    ent->f8[4] = 0.0f;
    ent->f8[5] = 0.0f;
    ent->on = 0;
    ent->rate = 0;
    ent->unk6 = 0;
    Hu3DParticleHookSet(ent->model, fn_1_D6F0);
    Hu3DParticleBlendModeSet(ent->model, 0);
    Hu3DParticleColSet(ent->model, 255, 255, 255);
    Hu3DModelAttrReset(ent->model, 1);
    Hu3DModelPosSet(ent->model, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(ent->model, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(ent->model, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(ent->model, 7);
    ent->counter = 0;
    ent->unk28 = 0.0f;
    return ent->model;
}

void fn_1_D6F0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M744ENT *ent = particle->work;
    HU3D_PARTICLE_DATA *data;
    f32 ang;
    f32 floor;
    f32 spread;
    s32 i;

    if (ent->on != 0) {
        if (ent->unk6 < ent->rate) {
            ent->unk6++;
        }
        if (ent->unk6 > ent->rate) {
            ent->unk6--;
        }
        for (i = 0; i < ent->unk6; i++) {
            data = &particle->data[ent->counter];
            ent->counter++;
            if (ent->counter >= 0x400) {
                ent->on = 0;
                break;
            }
            data->time = 1;
            data->scale = 3.0f;
            spread = sin(0.5 * (M_PI * (frandmod(10001) / 10000.0f)));
            ang = M_PI * (2.0f * (frandmod(10001) / 10000.0f));
            data->pos.x = 5.0f * spread * sin(ang);
            data->pos.y = 1500.0f + 50.0f * (frandmod(10001) / 10000.0f);
            data->pos.z = 5.0f * spread * cos(ang);
            data->vel.x = 0.0f;
            data->vel.y = -0.03f;
            data->vel.z = 0.0f;
        }
    } else if (ent->rate > 0) {
        ent->rate--;
    }
    data = particle->data;
    for (i = 0; i < 0x400; i++, data++) {
        if (data->time != 0) {
            data->pos.x += data->vel.x;
            data->pos.y += data->vel.y;
            data->pos.z += data->vel.z;
            data->vel.y -= 0.1f;
            data->vel.x *= 0.995f;
            data->vel.z *= 0.9955f;
            ang = sqrtf(data->pos.x * data->pos.x + data->pos.z * data->pos.z);
            floor = (25.0f - ang) / 25.0f;
            floor = ent->unk28 * floor;
            if (floor < 0.1f) {
                floor = 0.1f;
            }
            if (data->pos.y < floor) {
                data->vel.y *= -0.1f;
                data->pos.y = floor;
                spread = frandmod(10001) / 10000.0f;
                ang = M_PI * (2.0f * (frandmod(10001) / 10000.0f));
                data->vel.x = spread * sin(ang);
                data->vel.z = spread * cos(ang);
                if (fabsf(data->vel.y) < 0.2f) {
                    data->time = 0;
                    if (ent->unk28 < 10.0f) {
                        ent->unk28 += 0.1f;
                    }
                }
            }
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

s16 fn_1_DD50(M744ENT *ent)
{
    return ent->model;
}

void fn_1_DD58(M744ENT *ent, s16 on)
{
    ent->on = on;
}
