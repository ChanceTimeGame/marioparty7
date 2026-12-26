#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/wipe.h"

/* m703: 4-player foot race over a field of obstacles. Players run along +z, finish order decides the result.
 * Work structs are guesses from field use. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

/* Per-player work (obj->data of the objects in bss_C3C). */
typedef struct M703Player_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 charNo;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 mdlId;
    /* 0x14 */ s32 inAir;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 timer;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 eliminated;
    /* 0x28 */ s32 rank;
    /* 0x2C */ s32 landed;
    /* 0x30 */ s32 baseTime;
    /* 0x34 */ Vec pos;
    /* 0x40 */ Vec unk40;
    /* 0x4C */ Vec spawnPos;
    /* 0x58 */ f32 motTime;
    /* 0x5C */ s16 motId;
    /* 0x5E */ s16 pad5E;
    /* 0x60 */ f32 gravity;
    /* 0x64 */ s32 isCom;
    /* 0x68 */ s32 comType;
    /* 0x6C */ f32 nextDist;
    /* 0x70 */ f32 jumpRange;
    /* 0x74 */ f32 comA;
    /* 0x78 */ f32 comB;
    /* 0x7C */ f32 unk7C[4];
    /* 0x8C */ f32 unk8C[4];
    /* 0x9C */ f32 comTimer;
    /* 0xA0 */ s16 comCount;
    /* 0xA2 */ s16 padA2;
    /* 0xA4 */ s32 comDash;
    /* 0xA8 */ s16 comWait;
    /* 0xAA */ s16 comLimit;
} M703PLAYER; /* size 0xAC */

/* Obstacle (bss_210). */
typedef struct M703Obj_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 dir;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ f32 x;
    /* 0x2C */ f32 y;
    /* 0x30 */ f32 z;
    /* 0x34 */ f32 unk34;
    /* 0x38 */ f32 unk38;
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ s16 mdl[5];
    /* 0x4A */ s16 pad4A;
} M703OBJ; /* size 0x4C */

/* Looping sound slot (bss_D0). */
typedef struct M703Sound_s {
    /* 0x00 */ s32 cnt;
    /* 0x04 */ f32 x[3];
    /* 0x10 */ f32 z[3];
    /* 0x1C */ s32 se;
    /* 0x20 */ s16 pitch;
    /* 0x22 */ s16 pad22;
} M703SOUND; /* size 0x24 */

/* Race state (bss_C1C). */
typedef struct M703Race_s {
    /* 0x0 */ s32 started;
    /* 0x4 */ f32 unk4;
    /* 0x8 */ f32 speed;
} M703RACE;

/* bss_C00 */
typedef struct M703C00_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ s32 unk18;
} M703C00; /* size 0x1C */

typedef struct M703B90_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ u8 unk8[0xC];
    /* 0x14 */ s16 mdlId;
    /* 0x16 */ s16 pad16;
} M703B90; /* size 0x18 */

typedef struct M703Anim_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ f32 time;
    /* 0x08 */ f32 maxTime;
    /* 0x0C */ s16 mdlId;
    /* 0x0E */ s16 pad0E;
} M703ANIM; /* size 0x10 */

void fn_1_5FC(M703PLAYER *work, MGPLAYER *player);
void fn_1_1484(OMOBJ *obj);
void fn_1_1AFC(OMOBJ *obj);
void fn_1_2064(OMOBJ *obj);
void fn_1_22F8(OMOBJ *obj);
void fn_1_4454(OMOBJ *obj);
void fn_1_26D8(OMOBJ *obj);
void fn_1_3C74(OMOBJ *obj);
void fn_1_104C(OMOBJ *obj);
void fn_1_570C(OMOBJ *obj);
void fn_1_60C4(MGPLAYER *player);
void fn_1_6210(MGPLAYER *player);
void fn_1_6694(OMOBJ *obj);
void fn_1_69E4(s16 mode, s16 frame);
void fn_1_6B38(s16 mode, s16 frame);
void fn_1_6D84(s16 mode, s16 frame);
void fn_1_6DC4(s16 mode, s16 frame);
void fn_1_73BC(s16 mode, s16 frame);
void fn_1_74DC(s16 mode, s16 frame);
void fn_1_7E98(s16 mode, s16 frame);
void fn_1_7E9C(s16 mode, s16 frame);
void fn_1_7ECC(s16 mode, s16 frame);
void fn_1_7F10(s16 mode, s16 frame);
void fn_1_7F44(OMOBJMAN *man);
void fn_1_7FB0(void);
s32 fn_1_8054(void);
void fn_1_8090(void);
BOOL fn_1_80CC(void);
s32 fn_1_8108(s32 no);
void fn_1_8154(s32 no);
BOOL fn_1_81B8(s32 no);
void fn_1_8204(OMOBJ *obj);
void fn_1_8350(void);

typedef struct M703Phase_s {
    f32 speed;
    s32 start;
    s32 end;
} M703PHASE;

typedef struct M703Com_s {
    s32 frame;
    s32 end;
    s32 a;
    s32 b;
    f32 c;
} M703COM;

/* Speed phases of the race: speed, first frame, last frame. */
const M703PHASE lbl_1_rodata_10[6] = { { 4.0f, 1, 300 }, { 5.0f, 301, 600 }, { 6.0f, 601, 900 }, { 7.0f, 901, 1200 },
    { 8.0f, 1201, 1500 }, { 9.0f, 1501, 1800 } };
const M703COM lbl_1_rodata_58[4] = { { 0, 600, 90, 120, 0.3f }, { 601, 1200, 60, 90, 0.3f }, { 1201, 1500, 30, 60, 0.5f },
    { 1501, 1740, 30, 40, 0.6f } };
const f32 lbl_1_rodata_A8[7] = { 25.0f, 85.0f, 120.0f, 80.0f, 70.0f, 60.0f, 50.0f };

/* Data */
f32 lbl_1_data_0[4] = { -300.0f, -100.0f, 100.0f, 300.0f };
f32 lbl_1_data_10[4] = { -1100.0f, -1100.0f, -1100.0f, -1100.0f };
OMCAMERAVIEW lbl_1_data_20[3] = {
    { { 0.0f, 275.0f, 0.0f }, { -4.6825f, 1.5625f, 0.0f }, 1500.0f },
    { { 325.0f, 400.0f, 0.0f }, { -38.1575f, 40.4375f, 0.0f }, 3725.0f },
    { { -300.0f, 100.0f, -435.0f }, { -17.1875f, 90.0f, 0.0f }, 2375.0f },
};
Vec lbl_1_data_74[4] = { { -900.0f, 100.0f, -750.0f }, { -900.0f, 100.0f, -540.0f },
    { -900.0f, 100.0f, -330.0f }, { -900.0f, 100.0f, -120.0f } };
Vec lbl_1_data_A4[4] = { { -665.0f, -60.0f, -750.0f }, { -665.0f, -60.0f, -540.0f },
    { -665.0f, -60.0f, -330.0f }, { -665.0f, -60.0f, -120.0f } };
Vec lbl_1_data_D4[1] = { { -100.0f, 0.0f, -435.0f } };
Vec lbl_1_data_E0[2] = { { -100.0f, 0.0f, -335.0f }, { -100.0f, 0.0f, -535.0f } };
Vec lbl_1_data_F8[3] = { { -100.0f, 0.0f, -235.0f }, { -100.0f, 0.0f, -435.0f }, { -100.0f, 0.0f, -635.0f } };
Vec lbl_1_data_11C[4] = { { -100.0f, 0.0f, -135.0f }, { -100.0f, 0.0f, -335.0f }, { -100.0f, 0.0f, -535.0f },
    { -100.0f, 0.0f, -735.0f } };
s32 lbl_1_data_14C = -1;
s32 lbl_1_data_150 = -1;
s32 lbl_1_data_154 = -1;
MGSEQPARAM lbl_1_data_158
    = { 30, 3, fn_1_69E4, fn_1_6B38, fn_1_6D84, fn_1_6DC4, fn_1_73BC, fn_1_74DC, fn_1_7E98, fn_1_7E9C, fn_1_7ECC };
s32 lbl_1_data_180 = 30;
s32 lbl_1_data_184 = 30;
s32 lbl_1_data_188 = 30;
s32 lbl_1_data_18C = 30;
/* Bss, declared in reverse so it is emitted in address order. */
s32 lbl_1_bss_C58;
OMOBJMAN *lbl_1_bss_C54;
OMOBJ *lbl_1_bss_C50;
OMOBJ *lbl_1_bss_C4C;
OMOBJ *lbl_1_bss_C3C[4];
OMOBJ *lbl_1_bss_C38;
MGPLAYER *lbl_1_bss_C28[4];
M703RACE lbl_1_bss_C1C;
M703C00 lbl_1_bss_C00;
M703ANIM lbl_1_bss_BF0;
M703B90 lbl_1_bss_B90[4];
M703OBJ lbl_1_bss_210[0x20];
M703ANIM lbl_1_bss_1D0[4];
s32 lbl_1_bss_1CC;
M703SOUND lbl_1_bss_D0[7];
u8 lbl_1_bss_48[0x88];
s32 lbl_1_bss_44;
s32 lbl_1_bss_40;
s32 lbl_1_bss_3C;
s32 lbl_1_bss_38;
s32 lbl_1_bss_34;
s32 lbl_1_bss_28[3];
s32 lbl_1_bss_24;
s32 lbl_1_bss_20;
s32 lbl_1_bss_1C;
s32 lbl_1_bss_14[2];
s32 lbl_1_bss_10;
s32 lbl_1_bss_C;
s32 lbl_1_bss_8;
s32 lbl_1_bss_4;
s32 lbl_1_bss_0;

/* Debug camera control on pad 0. */
void fn_1_A0(void)
{
    Center.x += 25.0 * (((HuPadBtn[0] & 0x2) != 0) - ((HuPadBtn[0] & 0x1) != 0));
    Center.y += 25.0 * (((HuPadBtn[0] & 0x8) != 0) - ((HuPadBtn[0] & 0x4) != 0));
    CZoom += 25.0 * (((HuPadBtn[0] & 0x400) != 0) - ((HuPadBtn[0] & 0x800) != 0));
    CRot.y += HuPadSubStkX[0] / 32.0;
    CRot.x += HuPadSubStkY[0] / -32.0;
}

/* Sets the camera to preset no. */
void fn_1_314(s32 no)
{
    CZoom = lbl_1_data_20[no].zoom;
    Center.x = lbl_1_data_20[no].center.x;
    Center.y = lbl_1_data_20[no].center.y;
    Center.z = lbl_1_data_20[no].center.z;
    CRot.x = lbl_1_data_20[no].rot.x;
    CRot.y = lbl_1_data_20[no].rot.y;
    CRot.z = lbl_1_data_20[no].rot.z;
}

void fn_1_3F8(s32 no)
{
    omCameraViewMove(&lbl_1_data_20[no], 60, 3);
}

/* Steers the actor's forward speed from the race speed and tracks whether it is airborne. */
void fn_1_438(M703PLAYER *work, MGPLAYER *player)
{
    Vec pos;
    int mode;

    MgActorPosGet(player->actor, &pos);
    work->pos = pos;
    if (work->inAir != 0 || (pos.y > -1000.0 && pos.y <= 1.0)) {
        player->actor->vel.z = 0.016666667f * (100.0 * (lbl_1_bss_C1C.speed + (work->eliminated ? 0.5 : 0.0)));
    } else {
        player->actor->vel.z = 0.0f;
    }
    if (MgActorModeSet(player->actor, &mode) && mode != 0 && mode != 1 && mode != 0x42U) {
        player->actor->vel.z = 0.016666668f * (100.0f * lbl_1_bss_C1C.speed);
        if ((mode - 2) % 2 == 0) {
            work->inAir = 0;
        } else {
            work->inAir = 1;
        }
    }
}

/* Logistic curve used to ease the COM stick in. */
static inline f32 fn_1_5FC_Sigmoid(f32 x)
{
    return 1.0 / (1.0 + exp(-x));
}

/* COM player brain: decides stick and button input from the obstacles ahead. */
void fn_1_5FC(M703PLAYER *work, MGPLAYER *player)
{
    s32 sinv = 56.0 * sin(3.141592653589793 * CRot.y / 180.0);
    s32 cosv = 56.0 * cos(3.141592653589793 * CRot.y / 180.0);
    s32 stkX = 0;
    s32 stkY = 0;
    s32 btnDown = 0;
    s32 btn = 0;
    s32 i;
    s32 hazard;
    s32 idx;
    Vec pos;
    f32 narr[8];
    f32 farr[8];

    MgActorPosGet(player->actor, &pos);
    work->pos = pos;
    if (work->eliminated != 0) {
        stkX = 0;
        stkY = 0;
        btnDown = 0;
        btn = 0;
    } else {
        work->nextDist = 2000.0f;
        for (i = 0; i < 32; i++) {
            if (i % 4 == 0) {
                narr[i / 4] = lbl_1_data_10[work->no];
                farr[i / 4] = -1.0 * lbl_1_data_10[work->no];
            }
            if (lbl_1_bss_210[i].active != 0) {
                f32 dist = work->pos.z - lbl_1_bss_210[i].z;

                if (i % 4 == 0) {
                    narr[i / 4] = -(f64)lbl_1_bss_210[i].z;
                }
                if (dist > 0.0 && dist < work->nextDist) {
                    work->nextDist = dist;
                    hazard = lbl_1_bss_210[i].type != 0 ? 1 : 0;
                }
            }
        }
        if (0.0 == player->actor->velY) {
            if (lbl_1_bss_C1C.speed < 8.0) {
                f32 s = fn_1_5FC_Sigmoid(4.0 * (pos.z + work->jumpRange) / work->jumpRange);
                f32 fx = sinv * s;
                f32 fy = cosv * s;

                stkX = fx;
                stkY = fy;
            } else {
                stkX = sinv;
                stkY = cosv;
            }
            work->comCount++;
        }
        if (player->actor->velY < 0.0) {
            if (lbl_1_bss_C1C.speed < 6.0) {
                f32 s = fn_1_5FC_Sigmoid(4.0 * (pos.z + work->jumpRange) / work->jumpRange);
                f32 fx = sinv * s;
                f32 fy = cosv * s;

                stkX = fx;
                stkY = fy;
            } else if ((work->comType == 2 || work->comType == 3) && 6.0 <= lbl_1_bss_C1C.speed
                && lbl_1_bss_C1C.speed < 8.0) {
                f32 dist = work->nextDist;
                f32 hi = work->comA + work->comB;
                f32 lo = work->comA - work->comB / 3.0f;
                f32 fx;
                f32 fy;

                if (dist > hi) {
                    dist = hi;
                }
                if (dist < lo) {
                    dist = lo;
                }
                fx = 2.0 * sinv / (hi - lo) * (dist - lo) - sinv;
                fy = 2.0 * cosv / (hi - lo) * (dist - lo) - cosv;
                stkX = (fx < 0.0f) ? 0.0f : fx;
                stkY = (fy < 0.0f) ? 0.0f : fy;
            } else {
                if (hazard != 0) {
                    stkX = 0;
                    stkY = 0;
                } else {
                    stkX = sinv / 4;
                    stkY = cosv / 4;
                }
            }
        }
        if (player->actor->velY > 0.0) {
            stkX = (f64)sinv / ((1.0 + lbl_1_bss_C1C.speed) / 2.0);
            stkY = (f64)cosv / ((1.0 + lbl_1_bss_C1C.speed) / 2.0);
            if (lbl_1_bss_C1C.speed <= 8.0) {
                idx = 2;
            } else {
                idx = 1;
            }
            if (work->comTimer >= work->unk8C[idx]) {
                btnDown = btn = 0;
                work->comTimer = 0.0f;
                work->comCount = 0;
            } else {
                btnDown = btn = 0x100;
                work->comTimer += 1.0f;
            }
        }
        if (0.0 == player->actor->velY) {
            if (work->nextDist < work->comA
                || ((work->comType == 0 || work->comType == 1) && work->pos.z > -20.0 + 20.0 * frandf()
                    && work->comCount >= 180)) {
                if (work->comDash == 0 || work->comCount >= work->comLimit) {
                    work->comTimer = 1.0f;
                    btn = btnDown = 0x100;
                    work->comCount = 0;
                }
            }
        }
        MgPlayerPadSet(player, stkX, stkY, btnDown | (HuPadBtnDown[player->padNo] & ~0x100),
            btn | (HuPadBtn[player->padNo] & ~0x100));
    }
}

/* Player intro: waits for the start gate, then drops the player in. */
void fn_1_104C(OMOBJ *obj)
{
    M703PLAYER *work = obj->data;
    MGPLAYER *player = lbl_1_bss_C28[work->no];
    Vec pos;

    lbl_1_bss_1CC = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    if (lbl_1_bss_1CC == 2) {
        MgPlayerAttrSet(player, 1);
        if (lbl_1_bss_4 == 140) {
            lbl_1_bss_C1C.speed = 4.0f;
            lbl_1_bss_C1C.started = 1;
            Hu3DMotionSpeedSet(lbl_1_bss_C38->mdlId[6], lbl_1_bss_C1C.speed);
            if (work->no == 0 && lbl_1_bss_D0[4].cnt < 3) {
                lbl_1_bss_D0[4].x[lbl_1_bss_D0[4].cnt] = 0.0f;
                lbl_1_bss_D0[4].z[lbl_1_bss_D0[4].cnt] = 0.0f;
                lbl_1_bss_D0[4].cnt++;
            }
        }
        if (lbl_1_bss_4 >= 0 && lbl_1_bss_4 < 140) {
            MgActorColMapMaskSet(1, 0);
        } else if (lbl_1_bss_4 == 140) {
            MgActorColMapMaskSet(1, -1);
            CharMotionShiftSet(player->charNo, player->omObj->mtnId[2], 0.0f, 4.0f, 0x40000001);
        } else if (lbl_1_bss_4 > 140 && lbl_1_bss_4 < 230) {
            MgActorPosGet(player->actor, &pos);
            if (pos.z > -350.0f) {
                pos.z = pos.z - 7.4074077937338085;
                MgActorPosSetRaw(player->actor, &pos);
            }
        } else if (lbl_1_bss_4 == 230) {
            CharMotionShiftSet(player->charNo, player->omObj->mtnId[0], 0.0f, 4.0f, 0x40000001);
            MgPlayerModeSet(player, 1);
        }
    } else if (lbl_1_bss_1CC == 3) {
        if (0.0 == player->actor->velY) {
            MgPlayerPadSet(player, 0, 0, 0, 0);
            if (Hu3DMotionIDGet(obj->mdlId[0]) == player->omObj->mtnId[4]
                && Hu3DMotionTimeGet(obj->mdlId[0]) == 6.0f) {
                CharMotionShiftSet(player->charNo, player->omObj->mtnId[2], 16.0f, 16.0f, 0x40000001);
                MgActorPosGet(player->actor, &work->spawnPos);
                MgPlayerDespawn(player);
            }
        }
    } else if (lbl_1_bss_1CC == 5) {
        if (lbl_1_bss_4 == 0) {
            CharMotionShiftSet(player->charNo, player->omObj->mtnId[0], 0.0f, 4.0f, 0x40000001);
            MgPlayerSpawn(player, &work->spawnPos);
            MgPlayerAttrReset(player, 1);
            obj->objFunc = fn_1_22F8;
        }
    }
}

/* Player has fallen or eliminated: record the finish order and play the landing animation. */
void fn_1_1484(OMOBJ *obj)
{
    M703PLAYER *work = obj->data;
    MGPLAYER *player = lbl_1_bss_C28[work->no];
    Vec pos;
    u32 start;
    u32 end;
    u32 dur;
    u32 el;
    s32 slot;
    f32 dx;
    f32 dy;

    MgActorPosGet(player->actor, &pos);
    lbl_1_bss_1CC = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    if (work->eliminated == 0) {
        work->eliminated = 1;
        omVibrate(work->no, 20, 7, 3);
        work->rank = lbl_1_bss_C;
        lbl_1_bss_C++;
        work->baseTime = lbl_1_data_14C;
        work->timer = 0;
        Hu3DModelAttrReset(work->mdlId, 1);
        Hu3DModelShadowReset(work->mdlId);
        MgPlayerModeSet(player, 6);
        if (lbl_1_bss_C58 != 0) {
            fn_1_8154(work->no);
        }
    } else {
        if (pos.y < -1000.0) {
            {
                Vec zero = { 0.0f, 0.0f, 0.0f };

                MgActorVelSet(player->actor, &zero);
            }
            MgActorGravitySet(player->actor, 0.0f);
            MgActorVelYSet(player->actor, 0.0f);
            MgActorPosSet(player->actor, &lbl_1_data_74[work->rank]);
            MgActorRotYSet(player->actor, 90.0f);
            Hu3DModelAttrSet(lbl_1_bss_B90[work->no].mdlId, 1);
            lbl_1_bss_BF0.active = 1;
            if (lbl_1_bss_D0[2].cnt < 3) {
                lbl_1_bss_D0[2].x[lbl_1_bss_D0[2].cnt] = 0.0f;
                lbl_1_bss_D0[2].z[lbl_1_bss_D0[2].cnt] = 0.0f;
                lbl_1_bss_D0[2].cnt++;
            }
        } else if (Hu3DMotionIDGet(work->mdlId) == player->omObj->mtnId[13]) {
            CharModelCryCreate(work->charNo, 1.0f, 1.0f);
        }
        if (work->landed == 0) {
            Vec dst;

            start = work->baseTime + 120;
            end = 24.0 + start;
            dur = end - start;
            el = lbl_1_data_14C - start;
            dx = lbl_1_data_A4[0].x - lbl_1_data_74[0].x;
            dy = lbl_1_data_A4[0].y - lbl_1_data_74[0].y;
            dst.x = lbl_1_data_74[0].x + dx * ((f32)el / (f32)dur);
            dst.y = lbl_1_data_A4[0].y - dy * cos(3.141592653589793 * ((f32)el * (90.0f / (f32)dur)) / 180.0);
            dst.z = pos.z;
            if (el == 0) {
                CharMotionSet(player->charNo, player->omObj->mtnId[14]);
                Hu3DModelShadowSet(work->mdlId);
            } else if (el == 1) {
                slot = 0;
                if (dst.z == lbl_1_data_A4[0].z) {
                    slot = 0;
                } else if (dst.z == lbl_1_data_A4[1].z) {
                    slot = 1;
                } else if (dst.z == lbl_1_data_A4[2].z) {
                    slot = 2;
                } else {
                    slot = 3;
                }
                lbl_1_bss_1D0[slot].active = 1;
                Hu3DMotionSpeedSet(lbl_1_bss_1D0[slot].mdlId, 1.0f);
                Hu3DMotionTimeSet(lbl_1_bss_1D0[slot].mdlId, 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_1D0[slot].mdlId, 0x40000002);
                if (lbl_1_bss_D0[3].cnt < 3) {
                    lbl_1_bss_D0[3].x[lbl_1_bss_D0[3].cnt] = 0.0f;
                    lbl_1_bss_D0[3].z[lbl_1_bss_D0[3].cnt] = 0.0f;
                    lbl_1_bss_D0[3].cnt++;
                }
            } else if (el < dur) {
                MgActorPosSet(player->actor, &dst);
            } else if (el == dur) {
                CharModelLandDustCreate(player->charNo, &dst);
                work->landed = 1;
            }
        }
    }
    if (lbl_1_bss_1CC == 7 && work->landed != 0) {
        obj->objFunc = fn_1_1AFC;
    }
}

/* Victory/lose pose after the player has landed on the podium. */
void fn_1_1AFC(OMOBJ *obj)
{
    M703PLAYER *work = obj->data;
    MGPLAYER *player = lbl_1_bss_C28[work->no];

    lbl_1_bss_1CC = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    if (lbl_1_bss_C58 == 0) {
        if (lbl_1_bss_1CC == 7 && lbl_1_bss_4 == 120) {
            player->actor->rotY = 90.0f;
            if (lbl_1_bss_C != 4) {
                CharMotionSet(player->charNo, player->omObj->mtnId[0]);
            }
        }
        if (lbl_1_bss_1CC == 8 && lbl_1_bss_4 == 0 && lbl_1_bss_8 != 0) {
            if (work->eliminated != 0) {
                CharMotionShiftSet(player->charNo, player->omObj->mtnId[6], 0.0f, 4.0f, 0);
            } else {
                CharMotionShiftSet(player->charNo, player->omObj->mtnId[5], 0.0f, 4.0f, 0);
            }
        }
    }
}

/* Blinks player 0's model until its counter runs out. */
void fn_1_1C94(void)
{
    M703PLAYER *work = lbl_1_bss_C3C[0]->data;

    if (lbl_1_bss_1C >= lbl_1_data_180) {
        lbl_1_bss_1C = 0;
        work->unk18 = 0;
        Hu3DModelAttrReset(work->mdlId, 1);
        HuPrcEnd();
    } else {
        work->inAir = 0;
        if (lbl_1_bss_1C % 2 == 0) {
            Hu3DModelAttrSet(work->mdlId, 1);
        } else {
            Hu3DModelAttrReset(work->mdlId, 1);
        }
        lbl_1_bss_1C++;
    }
    HuPrcVSleep();
}

void fn_1_1D88(void)
{
    M703PLAYER *work = lbl_1_bss_C3C[1]->data;

    if (lbl_1_bss_20 >= lbl_1_data_184) {
        lbl_1_bss_20 = 0;
        work->unk18 = 0;
        Hu3DModelAttrReset(work->mdlId, 1);
        HuPrcEnd();
    } else {
        work->inAir = 0;
        if (lbl_1_bss_20 % 2 == 0) {
            Hu3DModelAttrSet(work->mdlId, 1);
        } else {
            Hu3DModelAttrReset(work->mdlId, 1);
        }
        lbl_1_bss_20++;
    }
    HuPrcVSleep();
}

void fn_1_1E7C(void)
{
    M703PLAYER *work = lbl_1_bss_C3C[2]->data;

    if (lbl_1_bss_24 >= lbl_1_data_188) {
        lbl_1_bss_24 = 0;
        work->unk18 = 0;
        Hu3DModelAttrReset(work->mdlId, 1);
        HuPrcEnd();
    } else {
        work->inAir = 0;
        if (lbl_1_bss_24 % 2 == 0) {
            Hu3DModelAttrSet(work->mdlId, 1);
        } else {
            Hu3DModelAttrReset(work->mdlId, 1);
        }
        lbl_1_bss_24++;
    }
    HuPrcVSleep();
}

void fn_1_1F70(void)
{
    M703PLAYER *work = lbl_1_bss_C3C[3]->data;

    if (lbl_1_bss_28[0] >= lbl_1_data_18C) {
        lbl_1_bss_28[0] = 0;
        work->unk18 = 0;
        Hu3DModelAttrReset(work->mdlId, 1);
        HuPrcEnd();
    } else {
        work->inAir = 0;
        if (lbl_1_bss_28[0] % 2 == 0) {
            Hu3DModelAttrSet(work->mdlId, 1);
        } else {
            Hu3DModelAttrReset(work->mdlId, 1);
        }
        lbl_1_bss_28[0]++;
    }
    HuPrcVSleep();
}

/* Player run, state 1: sprinting. */
void fn_1_2064(OMOBJ *obj)
{
    M703PLAYER *work = obj->data;
    MGPLAYER *player = lbl_1_bss_C28[work->no];
    Vec pos;

    MgActorPosGet(player->actor, &pos);
    lbl_1_bss_1CC = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    fn_1_438(work, player);
    if (lbl_1_bss_1CC == 5 && work->isCom != 0) {
        fn_1_5FC(work, player);
    }
    if (work->eliminated == 0 && pos.z > 200.0) {
        obj->objFunc = fn_1_1484;
    } else {
        if (work->timer == 0) {
            MgPlayerModeSet(player, 7);
        }
        work->timer++;
    }
}

/* Player run, main state. */
void fn_1_22F8(OMOBJ *obj)
{
    M703PLAYER *work = obj->data;
    MGPLAYER *player = lbl_1_bss_C28[work->no];
    Vec pos;

    MgActorPosGet(player->actor, &pos);
    lbl_1_bss_1CC = MgSeqModeGet();
    if (lbl_1_bss_0 != 0) {
        Hu3DModelAttrReset(obj->mdlId[0], 1);
        work->timer = 0;
        work->inAir = 0;
        obj->objFunc = fn_1_1AFC;
    } else {
        if ((lbl_1_bss_1CC == 5 || lbl_1_bss_1CC == 6) && work->eliminated == 0) {
            fn_1_438(work, player);
        }
        if (lbl_1_bss_1CC == 5 && work->isCom != 0) {
            fn_1_5FC(work, player);
        }
        if (work->inAir != 0 && work->unk18 == 0) {
            obj->objFunc = fn_1_2064;
        } else if (work->eliminated == 0 && lbl_1_bss_1CC != 2 && pos.y < -75.0f && pos.z > 0.0) {
            obj->objFunc = fn_1_1484;
        } else if (1.0f == player->timer && 0.0f == player->actor->velY && lbl_1_bss_1CC == 5
            && (player->actor->colGroundAttr & 1) != 0 && 1.0f != player->actor->colNorm.y) {
            player->actor->colNorm.x = 0.0f;
            player->actor->colNorm.y = 1.0f;
            player->actor->colNorm.z = 0.0f;
        }
    }
}

/* Obstacle manager: spawns and animates the hurdles, scrolls the course and runs the effect animations. */
void fn_1_26D8(OMOBJ *obj)
{
    M703PLAYER *work[4];
    s32 i;
    s32 a;
    s32 b;
    s32 c;
    s16 id;
    f32 r;
    f32 spd;
    f32 maxTime;

    for (i = 0; i < 4; i++) {
        work[i] = lbl_1_bss_C3C[i]->data;
    }
    lbl_1_bss_1CC = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    lbl_1_data_14C++;
    if (lbl_1_bss_C1C.started == 1) {
        Hu3DMotionSpeedSet(obj->mdlId[6], 2.0f * lbl_1_bss_C1C.speed);
    } else {
        Hu3DMotionSpeedSet(obj->mdlId[6], 0.0f);
    }
    if (lbl_1_bss_BF0.active == 1) {
        Hu3DModelAttrReset(obj->mdlId[2], 0x40000002);
        id = obj->mdlId[2];
        maxTime = Hu3DMotionMaxTimeGet(id);
        if (Hu3DData[id].motWork.speed + Hu3DMotionTimeGet(id) >= maxTime) {
            Hu3DModelAttrSet(obj->mdlId[2], 0x40000002);
            Hu3DMotionTimeSet(obj->mdlId[2], 0.0f);
            lbl_1_bss_BF0.active = 0;
        }
    }
    if ((lbl_1_bss_1CC == 5 && lbl_1_bss_4 == (s32)lbl_1_bss_C00.unk14) || (lbl_1_bss_1CC == 2 && lbl_1_bss_4 == 10)) {
        lbl_1_bss_44 = 1;
        lbl_1_bss_C00.unk0 = 1;
        if (0.0 == lbl_1_bss_C1C.speed) {
            spd = 1.0f;
        } else {
            spd = lbl_1_bss_C1C.speed / 2.0f;
        }
        lbl_1_bss_C00.unk10 = spd;
        Hu3DMotionSpeedSet(obj->mdlId[3], lbl_1_bss_C00.unk10);
        Hu3DMotionTimeSet(obj->mdlId[3], 0.0f);
        Hu3DModelAttrReset(obj->mdlId[3], 0x40000002);
        if (lbl_1_bss_1CC != 2) {
            lbl_1_bss_C00.unk14 += lbl_1_rodata_58[lbl_1_bss_C00.unk18].a
                + (lbl_1_rodata_58[lbl_1_bss_C00.unk18].b - lbl_1_rodata_58[lbl_1_bss_C00.unk18].a) * frandf();
        }
        if (lbl_1_bss_D0[1].cnt < 3) {
            lbl_1_bss_D0[1].x[lbl_1_bss_D0[1].cnt] = 0.0f;
            lbl_1_bss_D0[1].z[lbl_1_bss_D0[1].cnt] = 0.0f;
            lbl_1_bss_D0[1].cnt++;
        }
    }
    if (lbl_1_bss_C00.unk0 == 1) {
        lbl_1_bss_C00.unk8 = Hu3DMotionTimeGet(obj->mdlId[3]);
        if (lbl_1_bss_C00.unk8 >= lbl_1_bss_C00.unkC) {
            lbl_1_bss_44 = 0;
            lbl_1_bss_C00.unk10 = 0.0f;
            lbl_1_bss_C00.unk0 = 0;
            Hu3DMotionSpeedSet(obj->mdlId[3], lbl_1_bss_C00.unk10);
        } else {
            if (lbl_1_bss_1CC == 2) {
                if ((0.0 == lbl_1_bss_C1C.speed && 15.0f == lbl_1_bss_C00.unk8)
                    || (4.0 == lbl_1_bss_C1C.speed && 16.0f == lbl_1_bss_C00.unk8)
                    || (5.0 == lbl_1_bss_C1C.speed && 15.0f == lbl_1_bss_C00.unk8)
                    || (6.0 == lbl_1_bss_C1C.speed && 12.0f == lbl_1_bss_C00.unk8)
                    || (7.0 == lbl_1_bss_C1C.speed && 14.0f == lbl_1_bss_C00.unk8)
                    || (8.0 == lbl_1_bss_C1C.speed && 16.0f == lbl_1_bss_C00.unk8)
                    || (9.0 == lbl_1_bss_C1C.speed && 18.0f == lbl_1_bss_C00.unk8)) {
                    Hu3DMotionSpeedSet(obj->mdlId[5], 1.0f);
                    Hu3DMotionTimeSet(obj->mdlId[5], 0.0f);
                    Hu3DModelAttrReset(obj->mdlId[5], 0x40000002);
                }
            }
            if ((0.0 == lbl_1_bss_C1C.speed && 25.0f == lbl_1_bss_C00.unk8)
                || (4.0 == lbl_1_bss_C1C.speed && 24.0f == lbl_1_bss_C00.unk8)
                || (5.0 == lbl_1_bss_C1C.speed && 25.0f == lbl_1_bss_C00.unk8)
                || (6.0 == lbl_1_bss_C1C.speed && 24.0f == lbl_1_bss_C00.unk8)
                || (7.0 == lbl_1_bss_C1C.speed && 21.0f == lbl_1_bss_C00.unk8)
                || (8.0 == lbl_1_bss_C1C.speed && 24.0f == lbl_1_bss_C00.unk8)
                || (9.0 == lbl_1_bss_C1C.speed && 27.0f == lbl_1_bss_C00.unk8)) {
                if (lbl_1_bss_1CC == 2 && GWVibrateGet() == 1) {
                    for (i = 0; i < 4; i++) {
                        if (work[i]->isCom == 0) {
                            HuPadRumbleSet(work[i]->unkC, 20, 7, 3);
                        }
                    }
                }
                lbl_1_bss_C00.unk4 = 1;
                if (lbl_1_bss_1CC != 2) {
                    Hu3DMotionSpeedSet(obj->mdlId[4], 1.0f);
                    Hu3DMotionTimeSet(obj->mdlId[4], 0.0f);
                    Hu3DModelAttrReset(obj->mdlId[4], 0x40000002);
                }
            }
        }
    }
    if (lbl_1_bss_C00.unk4 != 0) {
        r = (lbl_1_bss_1CC != 5) ? 1.0 : frandf();
        if (r < lbl_1_rodata_58[lbl_1_bss_C00.unk18].c) {
            for (i = 0; i < 4; i++) {
                if (lbl_1_bss_210[lbl_1_bss_34 + i].active == 0) {
                    lbl_1_bss_210[lbl_1_bss_34 + i].type = 1;
                    lbl_1_bss_210[lbl_1_bss_34 + i].active = 1;
                }
            }
        } else {
            for (i = 0; i < 4; i++) {
                if (lbl_1_bss_210[lbl_1_bss_34 + i].active == 0) {
                    lbl_1_bss_210[lbl_1_bss_34 + i].type = 0;
                    lbl_1_bss_210[lbl_1_bss_34 + i].active = 1;
                }
            }
        }
        if (lbl_1_bss_3C < 32) {
            lbl_1_bss_34 = (lbl_1_bss_34 + 4) % 32;
            lbl_1_bss_3C += 4;
            lbl_1_bss_C00.unk4 = 0;
        }
    }
    for (i = 0; i < 32; i++) {
        if (lbl_1_bss_210[i].type != 0) {
            a = lbl_1_bss_210[i].mdl[1];
            b = lbl_1_bss_210[i].mdl[3];
            c = lbl_1_bss_210[i].mdl[4];
            Hu3DModelAttrReset(c, 1);
        } else {
            a = lbl_1_bss_210[i].mdl[0];
            b = lbl_1_bss_210[i].mdl[2];
        }
        if (lbl_1_bss_210[i].active != 0) {
            if (lbl_1_bss_210[i].unk8 == 0 && lbl_1_bss_210[i].unkC == 0) {
                lbl_1_bss_210[i].unk8 = 1;
            }
            Hu3DModelAttrReset(a, 1);
            if (lbl_1_bss_C1C.started != 0 && lbl_1_bss_210[i].unk8 != 0 && lbl_1_bss_210[i].unkC == 0) {
                lbl_1_bss_210[i].unk20 = lbl_1_bss_C1C.speed;
                lbl_1_bss_210[i].z += 0.016666668f * (100.0f * lbl_1_bss_210[i].unk20);
                Hu3DModelPosSetV(a, (Vec *)&lbl_1_bss_210[i].x);
                Hu3DModelPosSetV(b, (Vec *)&lbl_1_bss_210[i].x);
                if (lbl_1_bss_210[i].type != 0) {
                    Hu3DModelPosSetV(c, (Vec *)&lbl_1_bss_210[i].x);
                }
                if (lbl_1_bss_210[i].z > 0.0f) {
                    lbl_1_bss_210[i].unk8 = 0;
                    lbl_1_bss_210[i].unkC = 1;
                }
            }
            if (lbl_1_bss_210[i].unkC != 0) {
                Hu3DModelRotGet(a, (Vec *)&lbl_1_bss_210[i].unk10);
                lbl_1_bss_210[i].unk10 += 3.0000001564621925;
                lbl_1_bss_210[i].unk18 += lbl_1_bss_210[i].dir * frandf();
                Hu3DModelRotSetV(a, (Vec *)&lbl_1_bss_210[i].unk10);
                Hu3DModelRotSetV(b, (Vec *)&lbl_1_bss_210[i].unk10);
                lbl_1_bss_210[i].y += 0.016666668f * lbl_1_bss_210[i].unk38;
                lbl_1_bss_210[i].unk38 += -33.33333507180214;
                lbl_1_bss_210[i].z += 0.016666667f * (100.0 * ((lbl_1_bss_210[i].unk20 >= 3.0) ? 3.0 : lbl_1_bss_210[i].unk20));
                Hu3DModelPosSetV(a, (Vec *)&lbl_1_bss_210[i].x);
                Hu3DModelPosSetV(b, (Vec *)&lbl_1_bss_210[i].x);
                if (lbl_1_bss_210[i].type != 0) {
                    Hu3DModelRotSetV(c, (Vec *)&lbl_1_bss_210[i].unk10);
                    Hu3DModelPosSetV(c, (Vec *)&lbl_1_bss_210[i].x);
                    lbl_1_bss_210[i].unk24 -= (lbl_1_bss_210[i].unk24 > 0.0) ? 0.03333333333333333 : 0.0;
                    Hu3DModelTPLvlSet(c, lbl_1_bss_210[i].unk24);
                }
                if (lbl_1_bss_210[i].y < -1000.0) {
                    lbl_1_bss_210[i].unk10 = lbl_1_bss_210[i].unk14 = lbl_1_bss_210[i].unk18 = 0.0f;
                    Hu3DModelRotSet(a, 0.0f, 0.0f, 0.0f);
                    Hu3DModelRotSet(b, 0.0f, 0.0f, 0.0f);
                    lbl_1_bss_210[i].unkC = 0;
                    lbl_1_bss_210[i].active = 0;
                    lbl_1_bss_210[i].unk38 = 0.0f;
                    lbl_1_bss_210[i].y = 0.0f;
                    lbl_1_bss_210[i].z = lbl_1_data_10[0];
                    Hu3DModelAttrSet(a, 1);
                    Hu3DModelPosSetV(a, (Vec *)&lbl_1_bss_210[i].x);
                    Hu3DModelPosSetV(b, (Vec *)&lbl_1_bss_210[i].x);
                    if (lbl_1_bss_210[i].type != 0) {
                        Hu3DModelRotSet(c, 0.0f, 0.0f, 0.0f);
                        Hu3DModelPosSetV(c, (Vec *)&lbl_1_bss_210[i].x);
                        Hu3DModelAttrSet(c, 1);
                        lbl_1_bss_210[i].unk24 = 1.0f;
                        Hu3DModelTPLvlSet(c, lbl_1_bss_210[i].unk24);
                    }
                    lbl_1_bss_38 = (lbl_1_bss_38 + 1) % 32;
                    lbl_1_bss_3C--;
                    lbl_1_bss_BF0.active = 1;
                    if (lbl_1_bss_D0[2].cnt < 3) {
                        lbl_1_bss_D0[2].x[lbl_1_bss_D0[2].cnt] = 0.0f;
                        lbl_1_bss_D0[2].z[lbl_1_bss_D0[2].cnt] = 0.0f;
                        lbl_1_bss_D0[2].cnt++;
                    }
                }
            }
        } else {
            Hu3DModelAttrSet(a, 1);
            Hu3DModelAttrSet(b, 1);
            if (lbl_1_bss_210[i].type != 0) {
                Hu3DModelAttrSet(c, 1);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_1D0[i].active == 1) {
            lbl_1_bss_1D0[i].time = Hu3DMotionTimeGet(lbl_1_bss_1D0[i].mdlId);
            if (lbl_1_bss_1D0[i].time >= lbl_1_bss_1D0[i].maxTime) {
                lbl_1_bss_1D0[i].active = 0;
                Hu3DMotionSpeedSet(lbl_1_bss_1D0[i].mdlId, 0.0f);
            }
        }
    }
}

/* Per-frame update: actors, model attachments, and positional sound. */
void fn_1_3C74(OMOBJ *obj)
{
    M703PLAYER *work[4];
    Vec pos[4];
    Vec mpos;
    s32 i;
    s32 vol;
    f32 x;
    f32 z;
    f32 x2;
    f32 z2;
    s32 vol2;
    s32 id;
    HU3D_MODEL *model;

    lbl_1_bss_1CC = MgSeqModeGet();
    lbl_1_bss_4 = MgSeqFrameNoGet();
    for (i = 0; i < 4; i++) {
        work[i] = lbl_1_bss_C3C[i]->data;
    }
    MgActorExec();
    for (i = 0; i < 4; i++) {
        model = &Hu3DData[lbl_1_bss_C3C[i]->mdlId[0]];
        MgActorPosGet(lbl_1_bss_C28[i]->actor, &pos[i]);
        if (pos[i].z < -910.0) {
            pos[i].z = -910.0f;
        }
        lbl_1_bss_C3C[i]->trans.x = pos[i].x;
        lbl_1_bss_C3C[i]->trans.y = pos[i].y;
        lbl_1_bss_C3C[i]->trans.z = pos[i].z;
        lbl_1_bss_C3C[i]->rot.y = lbl_1_bss_C28[i]->actor->rotY;
        lbl_1_bss_C3C[i]->scale.x = model->scale.x;
        lbl_1_bss_C3C[i]->scale.y = model->scale.y;
        lbl_1_bss_C3C[i]->scale.z = model->scale.z;
        MgActorPosSetRaw(lbl_1_bss_C28[i]->actor, &pos[i]);
    }
    for (i = 0; i < 7; i++) {
        s32 se[7] = { 0x4F9, 0x4FA, 0x4FB, 0x4FC, 0x4FD, 0x4FE, 0x4FF };

        if (lbl_1_bss_D0[i].cnt > 3) {
            lbl_1_bss_D0[i].cnt = 3;
        }
        if (lbl_1_bss_D0[i].cnt > 0) {
            if (se[i] != -1) {
                x = lbl_1_bss_D0[i].x[lbl_1_bss_D0[i].cnt - 1];
                z = lbl_1_bss_D0[i].z[lbl_1_bss_D0[i].cnt - 1];
                id = HuAudFXPlay(se[i]);
                lbl_1_bss_D0[i].se = id;
                HuAudFXPanning(id, 0.5 + (64.0f + 63.0f * (0.25f * (x / 300.0f))));
                vol = 0.5 + (104.0f + 23.0f * ((1100.0f + z) / 1100.0f));
                vol = (vol < 0) ? 0 : ((vol >= 127) ? 127 : vol);
                HuAudFXVolSet(id, vol);
            }
            lbl_1_bss_D0[i].cnt--;
        }
    }
    for (i = 0; i < 4; i++) {
        Hu3DModelPosGet(work[i]->mdlId, &mpos);
        x2 = mpos.x;
        z2 = mpos.z;
        vol2 = 0.5 + (104.0f + 23.0f * ((1100.0f + z2) / 1100.0f));
        vol2 = (vol2 < 0) ? 0 : ((vol2 >= 127) ? 127 : vol2);
        CharModelVoicePanSet(work[i]->charNo, 0.5 + (64.0f + 63.0f * (0.25f * (x2 / 300.0f))));
        CharModelVoiceVolSet(work[i]->charNo, vol2);
    }
    HuAudFXPitchSet(lbl_1_bss_D0[6].se, lbl_1_bss_D0[6].pitch);
}

/* Creates the local light on model mdl. */
void fn_1_42D4(s32 mdl)
{
    Vec pos = { 500.0f, 0.0f, -500.0f };
    Vec dir = { -1.0f, 0.0f, 0.0f };
    GXColor color = { 16, 16, 16, 255 };
    s32 light;

    light = Hu3DLLightCreateV(mdl, &pos, &dir, &color);
    Hu3DLLightInfinitytSet(mdl, light);
    Hu3DLLightStaticSet(mdl, light, 1);
}

/* Creates the global light. */
void fn_1_43A0(void)
{
    Vec pos = { 0.0f, 5000.0f, 0.0f };
    Vec dir = { -0.1f, -1.0f, -0.4f };
    GXColor color = { 255, 255, 255, 255 };
    s32 light;

    light = Hu3DGLightCreateV(&pos, &dir, &color);
    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
}

/* Builds the scene models: course, scenery, podium, hurdles and the effect models. */
void fn_1_4454(OMOBJ *obj)
{
    M703PLAYER *work[4];
    Vec mdlPos;
    s32 i;
    s32 k;
    s32 idx;
    s32 objNum;
    HSF_OBJECT *p;
    s32 j;
    HSF_OBJECT *hobj;

    for (i = 0; i < 4; i++) {
        work[i] = lbl_1_bss_C3C[i]->data;
    }
    lbl_1_bss_44 = 0;
    fn_1_43A0();
    idx = 6;
    obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x520001, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[idx], 1);
    Hu3DModelShadowMapObjSet(obj->mdlId[idx], "bc1");
    Hu3DModelAttrSet(obj->mdlId[idx], 0x40000001);
    Hu3DMotionSpeedSet(obj->mdlId[idx], 0.0f);
    lbl_1_bss_C1C.started = 0;
    lbl_1_bss_C1C.unk4 = 60.0f;
    lbl_1_bss_C1C.speed = 0.0f;
    idx = 7;
    obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x520000, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelPosSet(obj->mdlId[idx], 0.0f, -1600.0f, 0.0f);
    ((s16 *)lbl_1_bss_48)[0] = obj->mdlId[idx];
    idx = 8;
    obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x52000A, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(obj->mdlId[idx], 1);
    ((s16 *)lbl_1_bss_48)[1] = obj->mdlId[idx];
    Hu3DModelAttrSet(obj->mdlId[idx], 1);
    idx = 0;
    obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x520004, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelShadowMapSet(obj->mdlId[idx]);
    Hu3DModelLayerSet(obj->mdlId[idx], 1);
    idx = 1;
    obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x520005, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[idx], 1);
    idx = 10;
    obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x520008, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[idx], 1);
    Hu3DModelShadowMapSet(obj->mdlId[idx]);
    Hu3DModelAttrSet(obj->mdlId[idx], 0x40000002);
    idx = 9;
    obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x52000D, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[idx], 1);
    Hu3DModelTPLvlSet(obj->mdlId[idx], 0.0f);
    Hu3DModelAttrSet(obj->mdlId[idx], 0x40000002);
    Hu3DModelPosGet(obj->mdlId[idx], &mdlPos);
    mdlPos.z -= 100.0f;
    Hu3DModelPosSetV(obj->mdlId[idx], &mdlPos);
    ((s16 *)lbl_1_bss_48)[0x42] = obj->mdlId[idx];
    {
        char *hookName[4] = { "itemhook1", "itemhook2", "itemhook3", "itemhook4" };

        for (i = 0; i < 4; i++) {
            idx = i + 0xF;
            if (i == 0) {
                lbl_1_bss_1D0[i].mdlId = obj->mdlId[idx]
                    = Hu3DModelCreate(HuDataSelHeapReadNum(0x520009, HU_MEMNUM_OVL, HEAP_DATA));
            } else {
                lbl_1_bss_1D0[i].mdlId = obj->mdlId[idx] = Hu3DModelLink(obj->mdlId[15]);
            }
            Hu3DModelLayerSet(obj->mdlId[idx], 1);
            Hu3DModelAttrSet(obj->mdlId[idx], 0x40000002);
            Hu3DMotionSpeedSet(obj->mdlId[idx], 0.0f);
            Hu3DModelHookSet(obj->mdlId[1], hookName[i], obj->mdlId[idx]);
            lbl_1_bss_1D0[i].active = 0;
            lbl_1_bss_1D0[i].time = 0.0f;
            lbl_1_bss_1D0[i].maxTime = Hu3DMotionMaxTimeGet(obj->mdlId[idx]);
        }
    }
    idx = 2;
    obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x520003, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[idx], 1);
    Hu3DModelAttrSet(obj->mdlId[idx], 0x40000001);
    Hu3DModelAttrSet(obj->mdlId[idx], 0x40000002);
    lbl_1_bss_BF0.active = 0;
    lbl_1_bss_BF0.time = 0.0f;
    lbl_1_bss_BF0.maxTime = Hu3DMotionMaxTimeGet(obj->mdlId[idx]);
    idx = 3;
    obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x520002, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[idx], 1);
    Hu3DModelAttrSet(obj->mdlId[idx], 0x40000002);
    Hu3DMotionSpeedSet(obj->mdlId[idx], 0.0f);
    lbl_1_bss_C00.unk0 = 0;
    lbl_1_bss_C00.unk8 = 0.0f;
    lbl_1_bss_C00.unkC = Hu3DMotionMaxTimeGet(obj->mdlId[idx]);
    lbl_1_bss_C00.unk4 = 0;
    lbl_1_bss_C00.unk14 = lbl_1_rodata_58[0].frame;
    idx = 4;
    obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x52000F, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[idx], 1);
    Hu3DModelAttrSet(obj->mdlId[idx], 0x40000002);
    Hu3DMotionSpeedSet(obj->mdlId[idx], 0.0f);
    idx = 5;
    obj->mdlId[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(0x520010, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(obj->mdlId[idx], 1);
    Hu3DModelAttrSet(obj->mdlId[idx], 0x40000002);
    Hu3DMotionSpeedSet(obj->mdlId[idx], 0.0f);
    for (i = 0; i < 4; i++) {
        idx = i + 0xB;
        if (i == 0) {
            lbl_1_bss_B90[0].mdlId = obj->mdlId[idx]
                = Hu3DModelCreate(HuDataSelHeapReadNum(0x520011, HU_MEMNUM_OVL, HEAP_DATA));
        } else {
            lbl_1_bss_B90[i].mdlId = obj->mdlId[idx] = Hu3DModelLink(lbl_1_bss_B90[0].mdlId);
        }
        Hu3DModelLayerSet(lbl_1_bss_B90[i].mdlId, 1);
        Hu3DModelAttrSet(lbl_1_bss_B90[i].mdlId, 0x400001);
        lbl_1_bss_B90[i].unk4 = 0;
        Hu3DModelScaleSet(lbl_1_bss_B90[i].mdlId, 3.0f, 3.0f, 3.0f);
    }
    for (k = 0; k < 32; k++) {
        if (k == 0) {
            lbl_1_bss_210[0].mdl[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x520006, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_210[0].mdl[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x520007, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_210[0].mdl[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0x52000B, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_210[0].mdl[3] = Hu3DModelCreate(HuDataSelHeapReadNum(0x52000C, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_210[0].mdl[4] = Hu3DModelCreate(HuDataSelHeapReadNum(0x52000E, HU_MEMNUM_OVL, HEAP_DATA));
        } else {
            lbl_1_bss_210[k].mdl[0] = Hu3DModelLink(lbl_1_bss_210[0].mdl[0]);
            lbl_1_bss_210[k].mdl[1] = Hu3DModelLink(lbl_1_bss_210[0].mdl[1]);
            lbl_1_bss_210[k].mdl[2] = Hu3DModelLink(lbl_1_bss_210[0].mdl[2]);
            lbl_1_bss_210[k].mdl[3] = Hu3DModelLink(lbl_1_bss_210[0].mdl[3]);
            lbl_1_bss_210[k].mdl[4] = Hu3DModelLink(lbl_1_bss_210[0].mdl[4]);
        }
        Hu3DModelShadowSet(lbl_1_bss_210[k].mdl[0]);
        Hu3DModelShadowSet(lbl_1_bss_210[k].mdl[1]);
        objNum = Hu3DData[lbl_1_bss_210[0].mdl[4]].hsf->objectNum;
        p = Hu3DData[lbl_1_bss_210[0].mdl[4]].hsf->object;
        for (j = 0; j < objNum; j++, p++) {
            hobj = p;
            if (hobj->type == 2) {
                hobj->flags |= 0x400000;
            }
        }
        Hu3DBloomSet(1);
        Hu3DBloomFadeSet(1);
        Hu3DBloomPowerSet(0.45f);
        Hu3DModelPosSet(lbl_1_bss_210[k].mdl[0], lbl_1_data_0[k % 4], 0.0f, lbl_1_data_10[k % 4]);
        Hu3DModelPosSet(lbl_1_bss_210[k].mdl[1], lbl_1_data_0[k % 4], 0.0f, lbl_1_data_10[k % 4]);
        Hu3DModelPosSet(lbl_1_bss_210[k].mdl[2], lbl_1_data_0[k % 4], 0.0f, lbl_1_data_10[k % 4]);
        Hu3DModelPosSet(lbl_1_bss_210[k].mdl[3], lbl_1_data_0[k % 4], 0.0f, lbl_1_data_10[k % 4]);
        Hu3DModelPosSet(lbl_1_bss_210[k].mdl[4], lbl_1_data_0[k % 4], 0.0f, lbl_1_data_10[k % 4]);
        Hu3DModelLayerSet(lbl_1_bss_210[k].mdl[0], 3);
        Hu3DModelLayerSet(lbl_1_bss_210[k].mdl[1], 3);
        Hu3DModelLayerSet(lbl_1_bss_210[k].mdl[2], 3);
        Hu3DModelLayerSet(lbl_1_bss_210[k].mdl[3], 3);
        Hu3DModelLayerSet(lbl_1_bss_210[k].mdl[4], 3);
        Hu3DModelAttrSet(lbl_1_bss_210[k].mdl[0], 1);
        Hu3DModelAttrSet(lbl_1_bss_210[k].mdl[1], 1);
        Hu3DModelAttrSet(lbl_1_bss_210[k].mdl[2], 1);
        Hu3DModelAttrSet(lbl_1_bss_210[k].mdl[3], 1);
        Hu3DModelAttrSet(lbl_1_bss_210[k].mdl[4], 1);
        Hu3DModelAttrSet(lbl_1_bss_210[k].mdl[4], 0x40000001);
        Hu3DModelClusterAttrSet(lbl_1_bss_210[k].mdl[4], 0, 0xC0000001);
        lbl_1_bss_210[k].unk24 = 1.0f;
        lbl_1_bss_210[k].active = 0;
        lbl_1_bss_210[k].type = 0;
        lbl_1_bss_210[k].unk8 = 0;
        lbl_1_bss_210[k].unkC = 0;
        lbl_1_bss_210[k].unk20 = 1.0f;
        lbl_1_bss_210[k].x = lbl_1_data_0[k % 4];
        lbl_1_bss_210[k].y = 0.0f;
        lbl_1_bss_210[k].z = lbl_1_data_10[k % 4];
        lbl_1_bss_210[k].unk34 = 0.0f;
        lbl_1_bss_210[k].unk38 = 0.0f;
        lbl_1_bss_210[k].unk3C = 0.0f;
        lbl_1_bss_210[k].unk10 = 0.0f;
        lbl_1_bss_210[k].unk14 = 0.0f;
        lbl_1_bss_210[k].unk18 = 0.0f;
        lbl_1_bss_210[k].dir = (rand8() % 2 == 0) ? 1.0 : -1.0;
        ((s16 *)lbl_1_bss_48)[k * 2 + 2] = lbl_1_bss_210[k].mdl[2];
        ((s16 *)lbl_1_bss_48)[k * 2 + 3] = lbl_1_bss_210[k].mdl[3];
    }
    MgActorColMapInit((s16 *)lbl_1_bss_48, 0x43, 0x80);
    obj->objFunc = fn_1_26D8;
}

u32 lbl_1_data_1BC[16] = { 0xB00000, 0xB00001, 0xB00002, 0xB00003, 0xB00004, 0xB00006, 0xAA0031, 0xB00008, 0xB0000A,
    0xB00009, 0xB00018, 0xB00017, 0xB0001A, 0xB0001B, 0xB00015, 0 };
MGPLAYERFUNC lbl_1_data_1FC[18] = { NULL, NULL, NULL, NULL, NULL, NULL, fn_1_60C4, fn_1_6210 };

/* Creates one player: actor, model, light and COM parameters. */
void fn_1_570C(OMOBJ *obj)
{
    M703PLAYER *work = obj->data;
    MGACTOR_PARAM param;
    s16 id;
    s32 mdl;
    s16 type;
    f32 f0;
    f32 f1;
    f32 f2;
    f32 f3;

    memset(work, 0, sizeof(M703PLAYER));
    work->no = obj->work[0];
    work->unk4 = GwPlayerConf[work->no].grp;
    work->charNo = GwPlayerConf[work->no].charNo;
    work->unkC = GwPlayerConf[work->no].padNo;
    param.height = 150.0f;
    param.radius = 50.0f;
    param.param = work->no;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = NULL;
    param.correctHook = NULL;
    lbl_1_bss_C28[work->no] = MgPlayerCreate(work->no, &param, 4, 1, -29, lbl_1_data_1BC);
    work->mdlId = obj->mdlId[0] = lbl_1_bss_C28[work->no]->actor->mdlId;
    CharEffectLayerSet(2);
    MgPlayerModeFuncSet(lbl_1_bss_C28[work->no], lbl_1_data_1FC);
    {
        s32 xpos[4] = { -300, -100, 100, 300 };
        s32 zpos[4] = { 1050, 1050, 1050, 1050 };

        lbl_1_bss_C28[work->no]->actor->pos.x = xpos[work->no];
        lbl_1_bss_C28[work->no]->actor->pos.y = 0.0f;
        lbl_1_bss_C28[work->no]->actor->pos.z = zpos[work->no];
    }
    MgActorRotYSet(lbl_1_bss_C28[work->no]->actor, 180.0f);
    Hu3DModelLayerSet(obj->mdlId[0], 0);
    Hu3DModelShadowSet(obj->mdlId[0]);
    mdl = obj->mdlId[0];
    fn_1_42D4(mdl);
    work->eliminated = 0;
    work->landed = 0;
    work->inAir = 0;
    work->unk18 = 0;
    work->timer = 0;
    work->unk20 = 60;
    work->nextDist = 2000.0f;
    work->isCom = GwPlayerConf[work->no].iscom;
    work->comType = GwPlayerConf[work->no].dif;
    work->comCount = work->padA2 = 0;
    work->comDash = 0;
    switch (work->comType) {
        case 0:
            work->comWait = 90;
            work->comLimit = 180;
            break;
        case 1:
            work->comWait = 60;
            work->comLimit = 60;
            break;
        case 2:
            work->comWait = 60;
            work->comLimit = 45;
            break;
        case 3:
            work->comWait = 60;
            work->comLimit = 30;
            break;
    }
    switch (work->comType) {
        case 0:
            f0 = 120.0f * frandf() - 60.0f;
            work->jumpRange = 250.0f + f0;
            if ((u32)frandmod(3) == 0) {
                type = 1;
            } else {
                type = 0;
            }
            break;
        case 1:
            f1 = 200.0f * frandf() - 100.0f;
            work->jumpRange = 450.0f + f1;
            switch (frandmod(6)) {
                case 0:
                case 1:
                    type = 0;
                    break;
                case 2:
                case 3:
                case 4:
                    type = 1;
                    break;
                case 5:
                    type = 2;
                    break;
            }
            break;
        case 2:
            f2 = 200.0f * frandf() - 100.0f;
            work->jumpRange = 650.0f + f2;
            switch (frandmod(6)) {
                case 0:
                case 1:
                    type = 1;
                    break;
                case 2:
                case 3:
                case 4:
                    type = 2;
                    break;
                case 5:
                    type = 3;
                    break;
            }
            break;
        case 3:
            f3 = 200.0f * frandf() - 100.0f;
            work->jumpRange = 900.0f + f3;
            if ((u32)frandmod(2) == 0) {
                type = 2;
            } else {
                type = 3;
            }
            break;
    }
    switch (type) {
        case 0:
            work->comA = 200.0f + 120.0f * frandf();
            work->comB = 20.0f;
            work->unk7C[0] = 250.0f;
            work->unk7C[1] = 250.0f;
            work->unk7C[2] = 250.0f;
            work->unk7C[3] = 250.0f;
            work->unk8C[0] = 10.0f;
            work->unk8C[1] = 10.0f;
            work->unk8C[2] = 10.0f;
            work->unk8C[3] = 10.0f;
            break;
        case 1:
            work->comA = 200.0f + 80.0f * frandf();
            work->comB = 30.0f;
            work->unk7C[0] = 210.0f;
            work->unk7C[1] = 210.0f;
            work->unk7C[2] = 250.0f;
            work->unk7C[3] = 250.0f;
            work->unk8C[0] = 8.0f;
            work->unk8C[1] = 8.0f;
            work->unk8C[2] = 10.0f;
            work->unk8C[3] = 10.0f;
            break;
        case 2:
            work->comA = 200.0f + 35.0f * frandf();
            work->comB = 30.0f;
            work->unk7C[0] = 100.0f;
            work->unk7C[1] = 210.0f;
            work->unk7C[2] = 210.0f;
            work->unk7C[3] = 250.0f;
            work->unk8C[0] = 3.0f;
            work->unk8C[1] = 8.0f;
            work->unk8C[2] = 8.0f;
            work->unk8C[3] = 10.0f;
            break;
        case 3:
            work->comA = 200.0f;
            work->comB = 60.0f;
            work->unk7C[0] = 100.0f;
            work->unk7C[1] = 190.0f;
            work->unk7C[2] = 210.0f;
            work->unk7C[3] = 250.0f;
            work->unk8C[0] = 3.0f;
            work->unk8C[1] = 6.0f;
            work->unk8C[2] = 8.0f;
            work->unk8C[3] = 10.0f;
            break;
    }
    obj->objFunc = fn_1_104C;
}

/* Player mode 6: stunned and crying while the hit is shown. */
void fn_1_60C4(MGPLAYER *player)
{
    M703PLAYER *work = lbl_1_bss_C3C[player->playerNo]->data;
    Vec pos;
    Vec hook;

    MgActorPosGet(player->actor, &pos);
    switch (player->subMode) {
        case 0:
            if (0.0 == player->actor->gravity) {
                player->actor->gravity = work->gravity;
            }
            MgPlayerAttrSet(player, 1);
            if (player->motNo != 13) {
                CharMotionShiftSet(player->charNo, player->omObj->mtnId[13], 0.0f, 4.0f, 0x40000001);
            }
            player->timer = 1.0f;
            player->subMode = 1;
            break;
        case 1:
            Hu3DModelObjPosGet(work->mdlId, CharModelItemHookGet(work->charNo, 4, 4), &hook);
            Hu3DModelPosSetV(lbl_1_bss_B90[work->no].mdlId, &hook);
            break;
    }
}

/* Player mode 7: hit by an obstacle, stuck to the item hook for a while. */
void fn_1_6210(MGPLAYER *player)
{
    M703PLAYER *work = lbl_1_bss_C3C[player->playerNo]->data;
    Vec pos;

    MgActorPosGet(player->actor, &pos);
    switch (player->subMode) {
        case 0: {
            Vec hook;

            work->spawnPos = pos;
            work->motTime = CharMotionTimeGet(player->charNo);
            work->motId = Hu3DMotionIDGet(work->mdlId);
            work->gravity = player->actor->gravity;
            player->actor->gravity = 0.0f;
            player->actor->velY = 0.0f;
            MgPlayerAttrSet(player, 1);
            Hu3DModelAttrReset(lbl_1_bss_B90[work->no].mdlId, 1);
            Hu3DModelAttrSet(lbl_1_bss_B90[work->no].mdlId, 0x40000001);
            Hu3DModelObjPosGet(work->mdlId, CharModelItemHookGet(work->charNo, 4, 4), &hook);
            Hu3DModelPosSetV(lbl_1_bss_B90[work->no].mdlId, &hook);
            if (lbl_1_bss_D0[5].cnt < 3) {
                lbl_1_bss_D0[5].x[lbl_1_bss_D0[5].cnt] = hook.x;
                lbl_1_bss_D0[5].z[lbl_1_bss_D0[5].cnt] = hook.z;
                lbl_1_bss_D0[5].cnt++;
            }
            omVibrate(work->no, 20, 7, 3);
            if (player->motNo != 12) {
                CharMotionShiftSet(player->charNo, player->omObj->mtnId[12], 0.0f, 4.0f, 0x40000001);
            }
            player->timer = 1.0f;
            player->subMode = 1;
            break;
        }
        case 1: {
            Vec hook;

            Hu3DModelObjPosGet(work->mdlId, CharModelItemHookGet(work->charNo, 4, 4), &hook);
            Hu3DModelPosSetV(lbl_1_bss_B90[work->no].mdlId, &hook);
            if (player->timer == (f32)work->unk20) {
                player->subMode = 2;
            } else {
                player->timer += 1.0f;
            }
            break;
        }
        case 2:
            work->timer = 0;
            work->inAir = 0;
            work->unk18 = 1;
            MgPlayerAttrReset(player, 1);
            player->actor->gravity = work->gravity;
            Hu3DModelAttrSet(lbl_1_bss_B90[work->no].mdlId, 1);
            switch (work->no) {
                case 0:
                    HuPrcChildCreate(fn_1_1C94, 0x2000, 0x2000, 0, lbl_1_bss_C54);
                    break;
                case 1:
                    HuPrcChildCreate(fn_1_1D88, 0x2000, 0x2000, 0, lbl_1_bss_C54);
                    break;
                case 2:
                    HuPrcChildCreate(fn_1_1E7C, 0x2000, 0x2000, 0, lbl_1_bss_C54);
                    break;
                case 3:
                    HuPrcChildCreate(fn_1_1F70, 0x2000, 0x2000, 0, lbl_1_bss_C54);
                    break;
            }
            lbl_1_bss_C3C[player->playerNo]->objFunc = fn_1_22F8;
            CharMotionShiftSet(player->charNo, player->omObj->mtnId[player->motNo], work->motTime, 10.0f,
                0x40000001);
            MgPlayerModeSet(player, 0);
            break;
    }
}

/* Course update object: runs the per-frame update. */
void fn_1_6694(OMOBJ *obj)
{
    obj->objFunc = fn_1_3C74;
}

void ObjectSetup(void)
{
    s32 i;
    Vec pos;
    Vec up;
    Vec target;

    for (i = 0; i < 7; i++) {
        lbl_1_bss_D0[i].cnt = 0;
        lbl_1_bss_D0[i].se = -1;
    }
    lbl_1_bss_C54 = MgActorObjectSetup();
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 20.0f, 20.0f, 25000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    fn_1_314(0);
    omOutView(NULL);
    Hu3DLighInit();
    pos.x = 0.0f;
    pos.y = 10000.0f;
    pos.z = 0.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = -350.0f;
    Hu3DShadowCreate(10.0f, 5000.0f, 13000.0f);
    Hu3DShadowPosSet(&pos, &up, &target);
    lbl_1_data_150 = -1;
    lbl_1_bss_40 = 0;
    lbl_1_bss_C58 = (_CheckFlag(0x30002) == 0) ? 0 : 1;
    if (lbl_1_bss_C58 != 0) {
        lbl_1_data_158.maxTime = 0;
        fn_1_7F44(lbl_1_bss_C54);
    }
    MgSeqCreate(&lbl_1_data_158);
    MgSeqModeHookAdd(4, fn_1_7F10);
}

/* Mode INIT: creates the scene object, the four players and the output object. */
void fn_1_69E4(s16 mode, s16 frame)
{
    s32 i;
    OMOBJ *obj;

    lbl_1_bss_C38 = omAddObjEx(lbl_1_bss_C54, 100, 0x73, 2, 1, fn_1_4454);
    for (i = 0; i < 4; i++) {
        obj = lbl_1_bss_C3C[i] = omAddObjEx(lbl_1_bss_C54, 0x66, 1, 0, 0, fn_1_570C);
        obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0xAC, HU_MEMNUM_OVL);
        obj->work[0] = i;
    }
    lbl_1_bss_C4C = omAddObjEx(lbl_1_bss_C54, 0x7FDA, 0, 0, -1, omOutView);
    lbl_1_bss_C50 = omAddObjEx(lbl_1_bss_C54, 0x67, 0, 0, -1, fn_1_6694);
    frandom(OSGetTime() & 0xFFFFFFFF);
    MgSeqModeNext();
}

/* Mode FADEIN: camera move and the intro effects. */
void fn_1_6B38(s16 mode, s16 frame)
{
    if (frame == 0) {
        omCameraViewSet(&lbl_1_data_20[0]);
    }
    if (frame == 60) {
        omCameraViewMove(&lbl_1_data_20[1], 60, 1);
    }
    if (frame == 60) {
        Hu3DModelAttrReset(lbl_1_bss_C38->mdlId[10], 0x40000002);
        Hu3DModelAttrReset(lbl_1_bss_C38->mdlId[9], 0x40000002);
        if (lbl_1_bss_D0[0].cnt < 3) {
            lbl_1_bss_D0[0].x[lbl_1_bss_D0[0].cnt] = 0.0f;
            lbl_1_bss_D0[0].z[lbl_1_bss_D0[0].cnt] = 0.0f;
            lbl_1_bss_D0[0].cnt++;
        }
    }
    if (frame == 200) {
        Hu3DModelAttrReset(lbl_1_bss_C38->mdlId[10], 0x40000002);
        Hu3DModelAttrSet(lbl_1_bss_C38->mdlId[10], 0x40000004);
        Hu3DModelAttrReset(lbl_1_bss_C38->mdlId[9], 0x40000002);
        Hu3DModelAttrSet(lbl_1_bss_C38->mdlId[9], 0x40000004);
        if (lbl_1_bss_D0[0].cnt < 3) {
            lbl_1_bss_D0[0].x[lbl_1_bss_D0[0].cnt] = 0.0f;
            lbl_1_bss_D0[0].z[lbl_1_bss_D0[0].cnt] = 0.0f;
            lbl_1_bss_D0[0].cnt++;
        }
    }
}

/* Mode START: starts the BGM. */
void fn_1_6D84(s16 mode, s16 frame)
{
    if (frame == 0) {
        lbl_1_data_154 = HuAudBGMPlay(0x34);
    }
}

/* Mode MAIN: speed ramp, COM dash picks, and the end of the race. */
void fn_1_6DC4(s16 mode, s16 frame)
{
    M703PLAYER *work[4];
    s32 i;
    s32 cnt;
    s16 pick;
    f32 mul;
    f32 fi;

    for (i = 0; i < 4; i++) {
        work[i] = lbl_1_bss_C3C[i]->data;
    }
    if (lbl_1_bss_44 != 0) {
        lbl_1_bss_40++;
    } else {
        if ((u32)lbl_1_bss_10 < 6 && frame >= (lbl_1_bss_40 + lbl_1_rodata_10[lbl_1_bss_10].start) - 1) {
            lbl_1_bss_C1C.speed = lbl_1_rodata_10[lbl_1_bss_10].speed;
            lbl_1_bss_C1C.started = 1;
            lbl_1_bss_10++;
            if (lbl_1_bss_D0[4].se != -1) {
                HuAudFXStop(lbl_1_bss_D0[4].se);
            }
            if (lbl_1_bss_D0[6].se != -1) {
                HuAudFXStop(lbl_1_bss_D0[6].se);
            }
            if (lbl_1_bss_D0[6].cnt < 3) {
                lbl_1_bss_D0[6].x[lbl_1_bss_D0[6].cnt] = 0.0f;
                lbl_1_bss_D0[6].z[lbl_1_bss_D0[6].cnt] = 0.0f;
                lbl_1_bss_D0[6].cnt++;
            }
            mul = 682.0f;
            fi = lbl_1_bss_10;
            lbl_1_bss_D0[6].pitch = (s32)(mul * fi) * 2;
        }
        lbl_1_bss_40 = 0;
    }
    if ((u32)lbl_1_bss_14[0] < 4 && frame == lbl_1_rodata_58[lbl_1_bss_14[0]].frame) {
        lbl_1_bss_C00.unk18 = lbl_1_bss_14[0];
        lbl_1_bss_14[0]++;
    }
    if (frame >= 600) {
        if (work[0]->isCom != 0 || work[1]->isCom != 0 || work[2]->isCom != 0 || work[3]->isCom != 0) {
            s16 comIdx[4] = { -1, -1, -1, -1 };

            cnt = 0;
            for (i = 0; i < 4; i++) {
                if (work[i]->eliminated == 0 && work[i]->isCom != 0 && frame % work[i]->comWait == 0) {
                    comIdx[cnt++] = i;
                }
            }
            if (cnt > 0) {
                pick = comIdx[frandmod(cnt)];
                for (i = 0; i < 4; i++) {
                    if (pick == work[i]->no) {
                        work[i]->comDash = 1;
                    } else {
                        work[i]->comDash = 0;
                    }
                }
            }
        }
    }
    if (lbl_1_bss_C58 != 0) {
        if (fn_1_80CC() != 0
            || (work[0]->eliminated != 0 && work[1]->eliminated != 0 && work[2]->eliminated != 0
                && work[3]->eliminated != 0)) {
            fn_1_8090();
            MgSeqModeNext();
        }
    } else {
        if (frame == lbl_1_rodata_10[5].end - 1) {
            lbl_1_bss_C1C.speed = 0.0f;
            lbl_1_bss_C1C.started = 0;
            lbl_1_bss_C00.unk4 = 0;
            lbl_1_bss_C00.unk10 = 0.0f;
            lbl_1_bss_C00.unk0 = 0;
        }
        if (frame == lbl_1_rodata_10[5].end) {
            MgSeqModeNext();
        } else if ((work[0]->eliminated != 0 && work[1]->eliminated != 0 && work[2]->eliminated != 0
                       && work[3]->eliminated != 0)
            || lbl_1_bss_C == 3) {
            MgSeqModeNext();
        }
    }
}

/* Mode FINISH: freeze the race and stop the looping sounds. */
void fn_1_73BC(s16 mode, s16 frame)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        MgPlayerAttrSet(lbl_1_bss_C28[i], 1);
    }
    if (frame == 0) {
        HuAudSStreamFadeOut(lbl_1_data_154, 1000);
        if (lbl_1_bss_D0[4].se != -1) {
            HuAudFXStop(lbl_1_bss_D0[4].se);
        }
        if (lbl_1_bss_D0[6].se != -1) {
            HuAudFXStop(lbl_1_bss_D0[6].se);
        }
        lbl_1_bss_C1C.speed = 0.0f;
        lbl_1_bss_C1C.started = 0;
        lbl_1_bss_C00.unk4 = 0;
        lbl_1_bss_C00.unk10 = 0.0f;
        lbl_1_bss_C00.unk0 = 0;
    }
}

/* Mode PREWIN: waits for the players to settle, picks the survivors as winners and lines them up. */
void fn_1_74DC(s16 mode, s16 frame)
{
    M703PLAYER *work[4];
    s32 i;
    s32 j;
    s32 w3;
    s32 w2;
    s32 w1;
    s32 w0;
    s32 score;
    s32 id;
    f32 lim;

    for (i = 0; i < 4; i++) {
        work[i] = lbl_1_bss_C3C[i]->data;
    }
    MgSeqModeChangeOff();
    for (i = 0; i < 4; i++) {
        MgPlayerAttrSet(lbl_1_bss_C28[i], 1);
    }
    if (lbl_1_bss_C58 != 0) {
        if (frame == 0) {
            OSReport("*** Decathlon Mode Result ***\n");
            for (i = 0; i < 4; i++) {
                OSReport("*** Player %d : % 4d pts.\n", i, fn_1_8108(i));
                score = fn_1_8108(i);
                GwPlayer[i].mgScore = score;
            }
            OSReport("*** \n");
        } else if (frame == 180) {
            MgSeqModeSet(9);
            MgSeqModeChangeOn();
        }
    } else if (lbl_1_bss_0 == 0) {
        lim = 20.0f;
        if (((lbl_1_bss_C28[0]->actor->pos.z > lim && lbl_1_bss_C28[0]->actor->pos.y >= -1000.0)
            || (lbl_1_bss_C28[1]->actor->pos.z > lim && lbl_1_bss_C28[1]->actor->pos.y >= -1000.0)
            || (lbl_1_bss_C28[2]->actor->pos.z > lim && lbl_1_bss_C28[2]->actor->pos.y >= -1000.0)
            || (lbl_1_bss_C28[3]->actor->pos.z > lim && lbl_1_bss_C28[3]->actor->pos.y >= -1000.0)
            || 0.0f != lbl_1_bss_C28[0]->actor->velY || 0.0f != lbl_1_bss_C28[1]->actor->velY
            || 0.0f != lbl_1_bss_C28[2]->actor->velY || 0.0f != lbl_1_bss_C28[3]->actor->velY)
            && frame < 240) {
            MgSeqModeChangeOff();
        } else {
            MgSeqModeChangeOn();
            MgSeqFrameNoSet(0);
            lbl_1_bss_0 = 1;
        }
    } else if (frame == 60) {
        if (lbl_1_bss_C != 4) {
            WipeCreate(2, 0, 60);
        }
    } else if (frame == 120) {
        if (lbl_1_data_150 == -1) {
            s32 win[4] = { -1, -1, -1, -1 };

            lbl_1_bss_8 = 0;
            for (i = 0; i < 4; i++) {
                if (work[i]->eliminated == 0) {
                    win[lbl_1_bss_8] = i;
                    lbl_1_bss_8++;
                }
            }
            lbl_1_data_150 = lbl_1_bss_8;
            if (lbl_1_data_150 != 0) {
                if (win[3] == -1) {
                    w3 = -1;
                } else {
                    w3 = work[win[3]]->charNo;
                }
                if (win[2] == -1) {
                    w2 = -1;
                } else {
                    w2 = work[win[2]]->charNo;
                }
                if (win[1] == -1) {
                    w1 = -1;
                } else {
                    w1 = work[win[1]]->charNo;
                }
                if (win[0] == -1) {
                    w0 = -1;
                } else {
                    w0 = work[win[0]]->charNo;
                }
                MgSeqWinSet(w0, w1, w2, w3);
            } else {
                MgSeqWinSet(-1, -1, -1, -1);
            }
            if (lbl_1_data_150 != 0) {
                for (i = 0; i < 4; i++) {
                    if (win[i] != -1) {
                        id = work[win[i]]->no;
                        if (!_CheckFlag(0x10010)) {
                            GwPlayer[id].mgCoinBonus = 10;
                        }
                    }
                }
            }
        }
        if (lbl_1_bss_C != 4) {
            omCameraViewSet(&lbl_1_data_20[2]);
            for (i = 0; i < 32; i++) {
                Hu3DModelPosSet(lbl_1_bss_210[i].mdl[2], 0.0f, 0.0f, 0.0f);
                Hu3DModelPosSet(lbl_1_bss_210[i].mdl[3], 0.0f, 0.0f, 0.0f);
                lbl_1_bss_210[i].active = 0;
            }
            for (i = 0; i < 4; i++) {
                if (work[i]->eliminated != 0) {
                    Hu3DModelPosSetV(lbl_1_bss_C28[i]->omObj->mdlId[0], &lbl_1_data_A4[work[i]->rank]);
                }
                CharMotionShiftSet(lbl_1_bss_C28[i]->charNo, lbl_1_bss_C28[i]->omObj->mtnId[0], 0.0f, 0.0f,
                    0x40000001);
                Hu3DModelAttrSet(lbl_1_bss_1D0[i].mdlId, 0x40000002);
                Hu3DMotionTimeSet(lbl_1_bss_1D0[i].mdlId, 0.0f);
            }
        }
    } else if (frame == 121) {
        switch (lbl_1_bss_8) {
            case 1:
                for (i = 0; i < 4; i++) {
                    if (work[i]->eliminated == 0) {
                        MgActorPosSet(lbl_1_bss_C28[i]->actor, &lbl_1_data_D4[0]);
                        break;
                    }
                }
                break;
            case 2:
                for (i = 0, j = 0; i < 4; i++) {
                    if (work[i]->eliminated == 0) {
                        MgActorPosSet(lbl_1_bss_C28[i]->actor, &lbl_1_data_E0[j]);
                        j++;
                    }
                }
                break;
            case 3:
                for (i = 0, j = 0; i < 4; i++) {
                    if (work[i]->eliminated == 0) {
                        MgActorPosSet(lbl_1_bss_C28[i]->actor, &lbl_1_data_F8[j]);
                        j++;
                    }
                }
                break;
            case 4:
                for (i = 0, j = 0; i < 4; i++) {
                    if (work[i]->eliminated == 0) {
                        MgActorPosSet(lbl_1_bss_C28[i]->actor, &lbl_1_data_11C[j]);
                        j++;
                    }
                }
                break;
        }
        if (lbl_1_bss_C != 4) {
            WipeCreate(1, 5, 60);
        }
    } else if (frame == 180) {
        MgSeqModeChangeOn();
        MgSeqModeNext();
    }
}

void fn_1_7E98(s16 mode, s16 frame)
{
}

/* Mode FADEOUT. */
void fn_1_7E9C(s16 mode, s16 frame)
{
    if (frame >= 60) {
        MgSeqModeNext();
    }
}

/* Mode CLOSE: tears everything down and returns to the caller overlay. */
void fn_1_7ECC(s16 mode, s16 frame)
{
    s32 hisOfs = 1;

    MgSeqModeNext();
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(hisOfs, 1);
}

/* Mode hook (START_END): shows the timers in decathlon mode. */
void fn_1_7F10(s16 mode, s16 frame)
{
    if (lbl_1_bss_C58 != 0) {
        fn_1_7FB0();
    }
}
